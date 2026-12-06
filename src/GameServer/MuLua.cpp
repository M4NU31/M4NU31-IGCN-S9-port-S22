//////////////////////////////////////////////////////////////////////
// MuLua.cpp
// ------------------------------
// Decompiled by Hybrid
// 1.01.00
// ------------------------------

#include "stdafx.h"
#include "LuaApi.h"
#include "MuLua.h"
#include <set>
#include <string>
#include <random>
#include "TLog.h"
#include "configread.h"
#include "LuaExport.h"

int IncludeLuaQuest(lua_State* state);

MULua::MULua(bool UseSync)
{
	memset(this->m_Context, 0, sizeof(this->m_Context));
	this->m_iContextCount = 0;
	this->m_iSelectMode = MULUA_SELECT_ROUND_ROBIN;
	this->m_lRoundRobin = 0;
	this->m_bUseSync = UseSync;
	this->Create();
}

MULua::~MULua()
{
	this->Release();
}

// the file in one context, under its lock
static bool MULua_LoadFile(MULUA_CONTEXT * lpContext, bool bUseSync, const char * szFileName, char * szBuff, size_t size, bool bReport)
{
	lua_State * L = lpContext->lpState;
	bool bResult = true;

	if (bUseSync == true)
	{
		EnterCriticalSection(&lpContext->Critical);
	}

	int iLoad = (szBuff != NULL) ? luaL_loadbuffer(L, szBuff, size, "loadfilemem") : luaL_loadfile(L, szFileName);

	if (iLoad != 0)
	{
		if (bReport == true)
		{
			g_Log.MsgBox("Error!!, : %s\n", lua_tolstring(L, -1, 0));
		}

		lua_pop(L, 1);
		bResult = false;
	}
	else
	{
		int iState = lua_pcall(L, 0, -1, 0);

		if (iState != 0)
		{
			if (bReport == true)
			{
				g_Log.MsgBox("Error!!, : %s : State = %d\n", lua_tolstring(L, -1, 0), iState);
			}

			lua_pop(L, 1);
			bResult = false;
		}
	}

	if (bUseSync == true)
	{
		LeaveCriticalSection(&lpContext->Critical);
	}

	return bResult;
}

// every context loads the file; the errors of context 0 are shown, the other contexts are logged (dump 140A032C0)
bool MULua::DoFile(const char* szFileName)
{
	bool bResult = true;

	for (int i = 0; i < this->m_iContextCount; i++)
	{
		if (MULua_LoadFile(&this->m_Context[i], this->m_bUseSync, szFileName, NULL, 0, i == 0) == false)
		{
			if (i != 0)
			{
				g_Log.AddC(TColor::Red, "[LuaManager] Warning: Some scripts failed to load in context %d", i);
			}

			bResult = (i == 0) ? false : bResult;
		}
	}

	return bResult;
}

bool MULua::DoFile(char* szBuff, size_t size)
{
	bool bResult = true;

	for (int i = 0; i < this->m_iContextCount; i++)
	{
		if (MULua_LoadFile(&this->m_Context[i], this->m_bUseSync, NULL, szBuff, size, i == 0) == false)
		{
			if (i != 0)
			{
				g_Log.AddC(TColor::Red, "[LuaManager] Warning: Some scripts failed to load in context %d", i);
			}

			bResult = (i == 0) ? false : bResult;
		}
	}

	return bResult;
}

// Local supplied-state adapter for native script loading1400C5DA0.
// This SDK overload had an unconditional success stub; use the same loader,
// reporting and real return value as the existing owned-context overload.
bool MULua::DoFile(lua_State* lpLua, const char* lpszFileName)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (lpLua == NULL)
	{
		return false;
	}

	MULUA_CONTEXT Context{};

	Context.lpState = lpLua;
	return MULua_LoadFile(&Context, false, lpszFileName, NULL, 0, true);
	#else
	return false;
	#endif
}

lua_State* MULua::GetLua()
{
	return this->m_Context[0].lpState;
}

lua_State * MULua::CreateState()
{
	lua_State * L = luaL_newstate();

	luaL_openlibs(L);
	lua_pushcclosure(L, IncludeLuaQuest, 0);
	lua_setglobal(L, "QuestInclude");
	lua_gc(L, LUA_GCCOLLECT, 0);

	gLuaExport.AddGlobal(L);
	gLuaExport.AddTable(L);
	LuaApi_RegisterCommon(L);	// S22 scripts: Server, Log, Utility, Item

	return L;
}

bool MULua::Create()
{
	if (this->m_bUseSync == true)
	{
		InitializeCriticalSection(&this->m_Context[0].Critical);
	}

	this->m_Context[0].lpState = this->CreateState();
	this->m_iContextCount = 1;

	return true;
}

// contexts 1..iCount-1 (dump LuaManager, 7 for Generic_Call); without UseSync the pool stays at one context (the contexts are
// chosen by the calling threads, each needs its lock)
void MULua::SetContextPool(int iCount, int iSelectMode)
{
	if (this->m_bUseSync == false || this->m_iContextCount <= 0)
	{
		return;
	}

	iCount = max(1, min(iCount, MULUA_MAX_CONTEXT));

	for (int i = this->m_iContextCount; i < iCount; i++)
	{
		InitializeCriticalSection(&this->m_Context[i].Critical);
		this->m_Context[i].lpState = this->CreateState();
	}

	this->m_iContextCount = max(this->m_iContextCount, iCount);
	this->m_iSelectMode = iSelectMode;
}

// S22 IGC.GameServer_R_dump.exe sub_14034E0F0 (and sub_14034D630, error rate): the context of a call, 0..count-1 here (1..7 in
// the dump, its context 0 being the plugin one). An unknown mode takes the first context, as the dump
int MULua::SelectContext()
{
	if (this->m_iContextCount <= 1)
	{
		return 0;
	}

	int iBest = 0;

	switch (this->m_iSelectMode)
	{
		case MULUA_SELECT_ROUND_ROBIN:
			{
				return (int)((unsigned int)(InterlockedIncrement(&this->m_lRoundRobin) - 1) % (unsigned int)this->m_iContextCount);
			}

		case MULUA_SELECT_RANDOM:
			{
				static thread_local std::mt19937 Random((unsigned int)(GetTickCount() ^ GetCurrentThreadId()));
				std::uniform_int_distribution<int> Range(0, this->m_iContextCount - 1);

				return Range(Random);
			}

		case MULUA_SELECT_LEAST_CALLS:
			{
				for (int i = 1; i < this->m_iContextCount; i++)
				{
					if (this->m_Context[i].i64Calls < this->m_Context[iBest].i64Calls)
					{
						iBest = i;
					}
				}

				return iBest;
			}

		case MULUA_SELECT_LEAST_ERRORS:
			{
				double dBest = 0.0;

				for (int i = 0; i < this->m_iContextCount; i++)
				{
					LONG64 i64Calls = this->m_Context[i].i64Calls;
					double dRate = (i64Calls > 0) ? (double)this->m_Context[i].i64Errors / (double)i64Calls * 100.0 : 0.0;

					if (i == 0 || dRate < dBest)
					{
						dBest = dRate;
						iBest = i;
					}
				}

				return iBest;
			}
	}

	return 0;
}

static void MULua_ReportMissing(const char * func)	// S22 scripts lack most 9.5 functions: reported once
{
	static std::set<std::string> setMissing;
	static SRWLOCK MissingLock = SRWLOCK_INIT;

	AcquireSRWLockExclusive(&MissingLock);
	bool bFirst = setMissing.insert(func).second;
	ReleaseSRWLockExclusive(&MissingLock);

	if (bFirst == true)
	{
		g_Log.AddC(TColor::Red, "[Lua] Function %s not found (reported once)", func);
	}
}

// the call in one context: the arguments of sig up to '>', the results after it. The 9.5 code left the function (invalid option)
// or the results (a result of another type) on the stack and skipped va_end on those exits; the stack is restored on every exit
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_1400C65E0; input pushers sub_1400BDFD0 (i), sub_1400DF6A0 (w), sub_1400DF6C0 (l).
// Preserve legacy unsigned-QWORD l: integer through INT64_MAX, number above it; output still converts the native double to unsigned QWORD.
static bool MULua_CallFunction(lua_State* lpLua, const char* lpszFunction, const char* lpszSignature, va_list lpArguments)
{
	int iTop = lua_gettop(lpLua);
	int nArg = 0;

	lua_getglobal(lpLua, lpszFunction);

	if (lua_isfunction(lpLua, -1) == 0)
	{
		lua_settop(lpLua, iTop);
		MULua_ReportMissing(lpszFunction);
		return false;
	}

	while (*lpszSignature)
	{
		switch (*lpszSignature++)
		{
			case 'd':
			{
				lua_pushnumber(lpLua, va_arg(lpArguments, double));
			}
			break;

			case 'i':
			{
				lua_pushinteger(lpLua, va_arg(lpArguments, int));
			}
			break;

			case 's':
			{
				char* pszString = va_arg(lpArguments, char*);
				lua_pushlstring(lpLua, pszString, strlen(pszString));
			}
			break;

			case 'w':
			{
				lua_pushinteger(lpLua, (lua_Integer)va_arg(lpArguments, unsigned int));
			}
			break;

			case 'l':
			{
				unsigned long long ullValue = va_arg(lpArguments, unsigned long long);

				if (ullValue <= 0x7FFFFFFFFFFFFFFFULL)
				{
					lua_pushinteger(lpLua, (lua_Integer)ullValue);
				}
				else
				{
					lua_pushnumber(lpLua, (lua_Number)ullValue);
				}
			}
			break;

			case '>':
			{
				goto endwhile;
			}

			default:
			{
				g_Log.Add("luacall_Generic_Call invalid option (%c)", *(lpszSignature - 1));
				lua_settop(lpLua, iTop);
				return false;
			}
		}

		nArg++;
		luaL_checkstack(lpLua, 1, "too many arguments");
	}
endwhile:

	int nRes = (int)strlen(lpszSignature);

	if (lua_pcall(lpLua, nArg, nRes, 0) != 0)
	{
		g_Log.Add("luacall_Generic_Call error running function '%s': '%s'", lpszFunction, lua_tolstring(lpLua, -1, 0));
		lua_settop(lpLua, iTop);
		return false;
	}

	int iIndex = -nRes;
	bool bResult = true;

	while (*lpszSignature && bResult == true)
	{
		switch (*lpszSignature++)
		{
			case 'd':
			{
				if (!lua_isnumber(lpLua, iIndex))
				{
					bResult = false;
					break;
				}

				*va_arg(lpArguments, double*) = lua_tonumber(lpLua, iIndex);
			}
			break;

			case 'i':
			{
				if (!lua_isnumber(lpLua, iIndex))
				{
					bResult = false;
					break;
				}

				*va_arg(lpArguments, int*) = (int)lua_tonumber(lpLua, iIndex);
			}
			break;

			case 's':
			{
				if (!lua_isstring(lpLua, iIndex))
				{
					bResult = false;
					break;
				}

				*va_arg(lpArguments, const char**) = lua_tostring(lpLua, iIndex);
			}
			break;

			case 'w':
			{
				if (!lua_isnumber(lpLua, iIndex))
				{
					bResult = false;
					break;
				}

				*va_arg(lpArguments, unsigned int*) = (unsigned int)lua_tonumber(lpLua, iIndex);
			}
			break;

			case 'l':
			{
				if (!lua_isnumber(lpLua, iIndex))
				{
					bResult = false;
					break;
				}

				*va_arg(lpArguments, unsigned long long*) = (unsigned long long)lua_tonumber(lpLua, iIndex);
			}
			break;

			default:
			{
				bResult = false;
			}
			break;
		}

		iIndex++;
	}

	lua_settop(lpLua, iTop);
	return bResult;
}

// S22 IGC.GameServer_R_dump.exe sub_14034F9A0 (LuaManager call, wrapper sub_14034E320): the context of SelectContext, retried on
// another one while busy (up to 100 tries, then waited); calls, failed calls, busy tries and ms per context. With one context
// (the default) it is the previous MULua call under the lock
bool MULua::Generic_Call(const char* func, const char* sig, ...)
{
	if (this->m_iContextCount <= 0 || this->m_Context[0].lpState == NULL)
	{
		return false;
	}

	int iContext = this->SelectContext();
	MULUA_CONTEXT * lpContext = &this->m_Context[iContext];

	if (this->m_bUseSync == true)
	{
		bool bLocked = false;

		for (int i = 0; i < MULUA_MAX_TRY_LOCK && this->m_iContextCount > 1; i++)
		{
			if (TryEnterCriticalSection(&lpContext->Critical) != FALSE)
			{
				bLocked = true;
				break;
			}

			InterlockedIncrement64(&lpContext->i64Retries);
			iContext = this->SelectContext();
			lpContext = &this->m_Context[iContext];
		}

		if (bLocked == false)
		{
			EnterCriticalSection(&lpContext->Critical);
		}
	}

	DWORD64 dwStartTick = GetTickCount64();
	va_list VA_LIST;

	va_start(VA_LIST, sig);
	bool bResult = MULua_CallFunction(lpContext->lpState, func, sig, VA_LIST);
	va_end(VA_LIST);

	InterlockedIncrement64(&lpContext->i64Calls);

	if (bResult == false)
	{
		InterlockedIncrement64(&lpContext->i64Errors);
	}

	InterlockedExchangeAdd64(&lpContext->i64TotalTime, (LONG64)(GetTickCount64() - dwStartTick));

	if (this->m_bUseSync == true)
	{
		LeaveCriticalSection(&lpContext->Critical);
	}

	return bResult;
}

void MULua::Release()
{
	for (int i = 0; i < this->m_iContextCount; i++)
	{
		if (this->m_bUseSync == true)
		{
			DeleteCriticalSection(&this->m_Context[i].Critical);
		}

		if (this->m_Context[i].lpState != NULL)
		{
			lua_close(this->m_Context[i].lpState);
			this->m_Context[i].lpState = NULL;
		}
	}

	this->m_iContextCount = 0;
	this->m_bUseSync = false;
}

static const int sentinel_ = 0;
#define sentinel	((void *)&sentinel_)

int IncludeLuaQuest(lua_State* L)
{
	//char *name = NULL;
	char name[MAX_PATH] = { 0 };
	sprintf(name, g_ConfigRead.GetPath("\\Scripts\\Quests\\%s"), (LPCSTR)luaL_checklstring(L, 1, 0));
	lua_settop(L, 1);

	lua_getfield(L, LUA_REGISTRYINDEX, "_LOADED");
	lua_getfield(L, 2, name);

	if ( lua_toboolean(L, -1) )
	{
		if ( lua_touserdata(L, -1) == sentinel )
			luaL_error(L, "loop or previous error loading module '%s'", name);

		return 1;
	}

	if ( luaL_loadfile(L, name) )
	{
		luaL_error(L, "error loading module '%s' from file '%s':\n\t%s",
			lua_tolstring(L, 1, 0), name, lua_tolstring(L, -1, 0));
	}

	lua_pushlightuserdata(L, sentinel);
	lua_setfield(L, 2, name);
	lua_pushstring(L, name);
	lua_call(L, 1, 1);

	if ( lua_type(L, -1) )
		lua_setfield(L, 2, name);

	lua_getfield(L, 2, name);

	if ( lua_touserdata(L, -1) == sentinel )
	{
		lua_pushboolean(L, 1);
		lua_pushvalue(L, -1);
		lua_setfield(L, 2, name);
	}

	return 1;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////


// Local plugin-reload integration for native LuaManager context recreation.
// The caller stopped asynchronous users and released all old registry refs.
void MULua::Reinitialize()
{
	#if(GAMESERVER_UPDATE>=2201)
	bool bUseSync = this->m_bUseSync;

	this->Release();
	this->m_bUseSync = bUseSync;
	this->Create();
	#endif
}
