#include "stdafx.h"
#include <memory>
#include "MuLua.h"
#include "MuCrypto.h"
#include "LuaConsole.h"
#include <algorithm>

// S22 IGC_dump.dll sub_10D6D700: state and initialized flag start empty.
MULua::MULua()
{
	this->m_lpLua = NULL;
	this->m_bInitialized = false;
	this->m_bDevMode = false;
	this->m_bHasScriptKey = false;

	memset(this->m_ScriptKey, 0, sizeof(this->m_ScriptKey));
}

// S22 IGC_dump.dll sub_10D6D750 -> sub_10D6F710: release the owned state.
MULua::~MULua()
{
	this->Close();
}

// Local SDK state creation for native sub_10D6DCB0. Library opening and
// module registration now reproduce sub_10D6F000 / sub_10D6EF40 and the
// require contract of sub_10D6F410; UI/Game bindings are separate owners.
bool MULua::Initialize()
{
	if (this->m_bInitialized)
	{
		return true;
	}

	this->m_lpLua = luaL_newstate();

	if (this->m_lpLua == NULL)
	{
		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[Lua] Could not create the LuaJIT state");
		return false;
	}

	this->OpenLibraries();
	this->InitializeRequire();

	this->m_bInitialized = true;
	return true;
}

// S22 IGC_dump.dll sub_10D6F710: close only a non-null state, then clear
// state/initialized. No pointer into the original DLL or its Lua VM is used.
void MULua::Close()
{
	if (this->m_lpLua != NULL)
	{
		lua_close(this->m_lpLua);
		this->m_lpLua = NULL;
	}

	this->m_bInitialized = false;
}

// Local accessor for the state read at +4 by sub_10D6F750 / sub_10D6D880.
lua_State* MULua::GetLua()
{
	return this->m_lpLua;
}

// S22 IGC_dump.dll sub_10D6F000, library table 10E89FA8: base, table,
// string and math only. The original removes these six base entry points
// (10EDFAAC) before installing its own require; this is not luaL_openlibs.
void MULua::OpenLibraries()
{
	const luaL_Reg Library[] =
	{
		{ "", luaopen_base },
		{ LUA_TABLIBNAME, luaopen_table },
		{ LUA_STRLIBNAME, luaopen_string },
		{ LUA_MATHLIBNAME, luaopen_math },
		{ NULL, NULL },
	};

	for (int i = 0; Library[i].name != NULL; i++)
	{
		lua_pushcfunction(this->m_lpLua, Library[i].func);
		lua_pushstring(this->m_lpLua, Library[i].name);
		lua_call(this->m_lpLua, 1, 0);
	}

	const char* lpszDisabled[] =
	{
		"dofile", "loadfile", "load", "loadstring", "require", "collectgarbage",
	};

	for (int i = 0; i < _countof(lpszDisabled); i++)
	{
		lua_pushnil(this->m_lpLua);
		lua_setglobal(this->m_lpLua, lpszDisabled[i]);
	}

	this->OpenOSLibrary();
}

// S22 IGC_dump.dll sub_10D6EF40 / table 10EDFA98: replace the OS table
// with only time, clock, date and difftime, then remove the original table.
void MULua::OpenOSLibrary()
{
	lua_pushcfunction(this->m_lpLua, luaopen_os);
	lua_pushliteral(this->m_lpLua, LUA_OSLIBNAME);
	lua_call(this->m_lpLua, 1, 0);
	lua_getglobal(this->m_lpLua, LUA_OSLIBNAME);
	lua_newtable(this->m_lpLua);

	const char* lpszAllowed[] =
	{
		"time", "clock", "date", "difftime",
	};

	for (int i = 0; i < _countof(lpszAllowed); i++)
	{
		lua_getfield(this->m_lpLua, -2, lpszAllowed[i]);
		lua_setfield(this->m_lpLua, -2, lpszAllowed[i]);
	}

	lua_setglobal(this->m_lpLua, LUA_OSLIBNAME);
	lua_pop(this->m_lpLua, 1);
}

// Local SDK registration for S22 IGC_dump.dll sub_10D6F3B0 (protected)
// and native callback sub_10D6F410. The closure carries this state owner;
// package/ffi/jit are removed as in the table at 10EDFAC8.
void MULua::InitializeRequire()
{
	const char* lpszDisabled[] =
	{
		"package", "ffi", "jit", "io", "debug",
	};

	for (int i = 0; i < _countof(lpszDisabled); i++)
	{
		lua_pushnil(this->m_lpLua);
		lua_setglobal(this->m_lpLua, lpszDisabled[i]);
	}

	lua_pushlightuserdata(this->m_lpLua, this);
	lua_pushcclosure(this->m_lpLua, MULua::RequireScript, 1);
	lua_setglobal(this->m_lpLua, "require");
}

// S22 IGC_dump.dll sub_10D6D790: append a search root only once, retaining
// exact spelling and insertion order. No absolute path or overlay is added.
void MULua::AddSearchPath(const std::string& strPath)
{
	if (std::find(this->m_SearchPaths.begin(), this->m_SearchPaths.end(), strPath) == this->m_SearchPaths.end())
	{
		this->m_SearchPaths.push_back(strPath);
	}
}

// Local explicit-key integration of S22 IGC_dump.dll sub_10D6EE00 and
// the keyed reader sub_10D6F1F0. Caller selects the original usc/gsc suffix;
// keyless lsc remains the fallback. No key is exposed to the Lua state.
void MULua::SetScriptKey(const BYTE* lpKey, const char* lpszExtension)
{
	this->m_bHasScriptKey = lpKey != NULL;
	this->m_strScriptExtension = (lpszExtension != NULL) ? lpszExtension : "";

	if (lpKey != NULL)
	{
		memcpy(this->m_ScriptKey, lpKey, sizeof(this->m_ScriptKey));
	}
	else
	{
		memset(this->m_ScriptKey, 0, sizeof(this->m_ScriptKey));
	}
}

// Local accessor for the original dev-file branch in sub_10D6ECE0 /
// sub_10D6EE00: only an enabled server setting permits a plain .lua first.
void MULua::SetDevMode(bool bEnabled)
{
	this->m_bDevMode = bEnabled;
}

// S22 IGC_dump.dll sub_10D6EB40: read an explicitly selected plain file,
// then use the same protected compiler/executor as encrypted chunks.
bool MULua::LoadPlainFile(const std::string& strPath, int iResults)
{
	if (!this->m_bInitialized)
	{
		return false;
	}

	std::vector<char> vtData;

	// End FILE ownership before LoadBuffer can enter Lua or raise a Lua error.
	{
		FILE* lpFile = NULL;

		if (fopen_s(&lpFile, strPath.c_str(), "rb") != 0 || lpFile == NULL)
		{
			return false;
		}

		std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(lpFile, &fclose);

		fseek(lpFile, 0, SEEK_END);

		long iSize = ftell(lpFile);

		rewind(lpFile);

		vtData.resize((iSize > 0) ? iSize : 0);

		vtData.resize(fread(vtData.data(), 1, vtData.size(), lpFile));
		FileOwner.reset();
	}

	return this->LoadBuffer(vtData.data(), vtData.size(), strPath.c_str(), iResults);
}

// S22 IGC_dump.dll sub_10D6E230: dotted module name -> relative path,
// ordered roots, one result; 0=loaded, 1=missing, 2=found but failed.
// File selection corresponds to sub_10D6ECE0 / sub_10D6EE00: dev .lua,
// configured keyed suffix, then common-key .lsc. Errors do not fall through.
int MULua::LoadModule(const char* lpszModule)
{
	std::string strModule = lpszModule;

	std::replace(strModule.begin(), strModule.end(), '.', '\\');

	for (size_t i = 0; i < this->m_SearchPaths.size(); i++)
	{
		std::string strBase = this->m_SearchPaths[i] + "\\" + strModule;
		int iResult = this->LoadScript(strBase, true, 1);

		if (iResult != MULUA_MODULE_NOT_FOUND)
		{
			return iResult;
		}
	}

	return MULUA_MODULE_NOT_FOUND;
}

// S22 IGC_dump.dll sub_10D6ECE0 (common .lsc) / sub_10D6EE00 (keyed
// .usc/.gsc), file-selection portion also used by sub_10D6E230. The base
// has no suffix. A present file that fails stops this selection; dev .lua
// takes precedence, and a missing keyed file can fall back to common .lsc.
int MULua::LoadScript(const std::string& strBase, bool bKeyed, int iResults)
{
	std::string strPath = strBase + ".lua";

	if (this->m_bDevMode && GetFileAttributesA(strPath.c_str()) != INVALID_FILE_ATTRIBUTES)
	{
		return this->LoadPlainFile(strPath, iResults) ? MULUA_MODULE_LOADED : MULUA_MODULE_ERROR;
	}

	if (bKeyed && this->m_bHasScriptKey && this->m_strScriptExtension.empty() == false)
	{
		strPath = strBase + "." + this->m_strScriptExtension;

		if (GetFileAttributesA(strPath.c_str()) != INVALID_FILE_ATTRIBUTES)
		{
			return this->LoadFile(strPath, this->m_ScriptKey, iResults) ? MULUA_MODULE_LOADED : MULUA_MODULE_ERROR;
		}
	}

	strPath = strBase + ".lsc";

	if (GetFileAttributesA(strPath.c_str()) != INVALID_FILE_ATTRIBUTES)
	{
		return this->LoadFile(strPath, NULL, iResults) ? MULUA_MODULE_LOADED : MULUA_MODULE_ERROR;
	}

	return MULUA_MODULE_NOT_FOUND;
}

// S22 IGC_dump.dll sub_10D6F410: private registry cache, loading sentinel,
// circular/name checks, failed-load eviction and nil-result -> true.
// No C++ owning local survives a luaL_error longjmp in this binding.
int MULua::RequireScript(lua_State* lpLua)
{
	MULua* lpScript = static_cast<MULua*>(lua_touserdata(lpLua, lua_upvalueindex(1)));
	const char* lpszModule = luaL_checkstring(lpLua, 1);

	if (lpScript == NULL)
	{
		return luaL_error(lpLua, "require is not available in this state");
	}

	if (*lpszModule == 0 || strstr(lpszModule, "..") != NULL || strpbrk(lpszModule, "\\/:*?\"<>|") != NULL)
	{
		return luaL_error(lpLua, "bad module name '%s'", lpszModule);
	}

	lua_getfield(lpLua, LUA_REGISTRYINDEX, "IGCLoadedModules");

	if (lua_istable(lpLua, -1) == false)
	{
		lua_pop(lpLua, 1);
		lua_newtable(lpLua);
		lua_pushvalue(lpLua, -1);
		lua_setfield(lpLua, LUA_REGISTRYINDEX, "IGCLoadedModules");
	}

	lua_getfield(lpLua, -1, lpszModule);

	if (lua_type(lpLua, -1) == LUA_TLIGHTUSERDATA)
	{
		return luaL_error(lpLua, "circular require: '%s' is already being loaded", lpszModule);
	}

	if (lua_isnil(lpLua, -1) == false)
	{
		return 1;
	}

	lua_pop(lpLua, 1);
	lua_pushlightuserdata(lpLua, lpScript);
	lua_setfield(lpLua, -2, lpszModule);

	int iResult = lpScript->LoadModule(lpszModule);

	if (iResult != MULUA_MODULE_LOADED)
	{
		lua_pushnil(lpLua);
		lua_setfield(lpLua, -2, lpszModule);

		if (iResult == MULUA_MODULE_ERROR)
		{
			return luaL_error(lpLua, "module '%s' failed to load - see the Lua console for the error", lpszModule);
		}

		return luaL_error(lpLua, "module '%s' not found", lpszModule);
	}

	if (lua_isnil(lpLua, -1))
	{
		lua_pop(lpLua, 1);
		lua_pushboolean(lpLua, 1);
	}

	lua_pushvalue(lpLua, -1);
	lua_setfield(lpLua, -3, lpszModule);
	return 1;
}

// Global lookup can invoke a user __index metamethod. Resolve it inside pcall
// before C++ callers inspect the function; this helper owns no C++ resources.
static int LookupGlobalForCall(lua_State* lpLua)
{
	lua_getglobal(lpLua, lua_tostring(lpLua, 1));
	return 1;
}

// Local protected C++ entry to native sub_10D6F410. Keep exactly one
// result only when requested by a binding owner; failures restore the stack.
bool MULua::Require(const char* lpszModule, bool bKeepResult)
{
	if (this->m_bInitialized == false)
	{
		return false;
	}

	int iTop = lua_gettop(this->m_lpLua);

	lua_pushcfunction(this->m_lpLua, LookupGlobalForCall);
	lua_pushliteral(this->m_lpLua, "require");
	int iStatus = lua_pcall(this->m_lpLua, 1, 1, 0);

	if (iStatus == 0)
	{
		lua_pushstring(this->m_lpLua, lpszModule);
		iStatus = lua_pcall(this->m_lpLua, 1, bKeepResult ? 1 : 0, 0);
	}

	if (iStatus != 0)
	{
		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[Lua] require %s: %s", lpszModule, lua_tostring(this->m_lpLua, -1));
		lua_settop(this->m_lpLua, iTop);
		return false;
	}

	return true;
}

// Local keyed-file integration of native sub_10D6DE40 / sub_10D6F090 and
// sub_10D6F750. The original common-key reader is reused; script-specific
// keys are explicit here so they cannot change another reader's key.
bool MULua::LoadFile(const std::string& strPath, const BYTE* lpFileKey, int iResults)
{
	if (this->m_bInitialized == false)
	{
		return false;
	}

	std::vector<BYTE> vtData;

	if (ReadEncryptedFile(strPath, vtData, lpFileKey) == false)
	{
		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[Lua] File does not exist: %s", strPath.c_str());
		return false;
	}

	return this->LoadBuffer(reinterpret_cast<const char*>(vtData.data()), vtData.size(), strPath.c_str(), iResults);
}

// S22 IGC_dump.dll sub_10D6F750: compile and protected execution, distinct
// compile/run diagnostics and error removal. Preserve the entry stack on
// failure; successful calls leave exactly the requested script results.
bool MULua::LoadBuffer(const char* lpData, size_t iSize, const char* lpszName, int iResults)
{
	if (this->m_bInitialized == false)
	{
		return false;
	}

	int iTop = lua_gettop(this->m_lpLua);

	if (luaL_loadbuffer(this->m_lpLua, lpData, iSize, lpszName) != 0)
	{
		const char* lpszError = lua_tostring(this->m_lpLua, -1);

		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[Lua] %s - compile error: %s", lpszName, (lpszError != NULL) ? lpszError : "unknown");
		lua_settop(this->m_lpLua, iTop);
		return false;
	}

	if (lua_pcall(this->m_lpLua, 0, iResults, 0) != 0)
	{
		const char* lpszError = lua_tostring(this->m_lpLua, -1);

		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[Lua] %s - error while running: %s", lpszName, (lpszError != NULL) ? lpszError : "unknown");
		lua_settop(this->m_lpLua, iTop);
		return false;
	}

	return true;
}

// Local varargs entry for S22 IGC_dump.dll sub_10D6D880, whose original
// signature takes the caller's va_list (LuaManager sub_10D4A060).
bool MULua::Generic_Call(const char* lpszFunction, const char* lpszSignature, ...)
{
	va_list lpArgs;

	va_start(lpArgs, lpszSignature);

	bool bResult = this->Generic_CallV(lpszFunction, lpszSignature, lpArgs);

	va_end(lpArgs);
	return bResult;
}

// S22 IGC_dump.dll sub_10D6D880..sub_10D6DC40: the six input/output types
// are verified at jump tables 10D6DC44/10D6DC5C and 10D6DC74/10D6DC90.
// b is numeric in this API, not Lua truthiness; strings keep the native
// lua_tostring lifetime. Unsupported input restores the pre-call stack.
bool MULua::Generic_CallV(const char* lpszFunction, const char* lpszSignature, va_list lpArgs)
{
	if (this->m_bInitialized == false)
	{
		return false;
	}

	int iTop = lua_gettop(this->m_lpLua);

	lua_pushcfunction(this->m_lpLua, LookupGlobalForCall);
	lua_pushstring(this->m_lpLua, lpszFunction);

	if (lua_pcall(this->m_lpLua, 1, 1, 0) != 0 || lua_isfunction(this->m_lpLua, -1) == false)
	{
		lua_settop(this->m_lpLua, iTop);
		return false;
	}

	int iArguments = 0;
	const char* lpszType = lpszSignature;

	for (; *lpszType != 0 && *lpszType != '>'; lpszType++)
	{
		switch (*lpszType)
		{
			case 'b':
			case 'i':
				lua_pushinteger(this->m_lpLua, va_arg(lpArgs, int));
				break;

			case 'd':
				lua_pushnumber(this->m_lpLua, va_arg(lpArgs, double));
				break;

			case 'l':
				lua_pushnumber(this->m_lpLua, static_cast<lua_Number>(va_arg(lpArgs, ULONGLONG)));
				break;

			case 's':
				lua_pushstring(this->m_lpLua, va_arg(lpArgs, const char*));
				break;

			case 'w':
				lua_pushnumber(this->m_lpLua, va_arg(lpArgs, DWORD));
				break;

			default:
				lua_settop(this->m_lpLua, iTop);
				return false;
		}

		iArguments++;
	}

	if (*lpszType == '>')
	{
		lpszType++;
	}

	int iResults = static_cast<int>(strlen(lpszType));

	if (lua_pcall(this->m_lpLua, iArguments, iResults, 0) != 0)
	{
		lua_settop(this->m_lpLua, iTop);
		return false;
	}

	for (int i = 0; i < iResults; i++)
	{
		int iIndex = iTop + i + 1;
		bool bNumber = lua_isnumber(this->m_lpLua, iIndex) != 0;

		switch (lpszType[i])
		{
			case 'b':
			{
				int iValue = 0;

				if (bNumber)
				{
					double dValue = lua_tonumber(this->m_lpLua, iIndex);
					iValue = (-2147483647 - 1);

					if (dValue >= -2147483648.0 && dValue < 2147483648.0)
					{
						iValue = static_cast<int>(dValue);
					}
				}

				*va_arg(lpArgs, BYTE*) = static_cast<BYTE>(iValue);
				break;
			}

			case 'i':
			{
				int iValue = 0;

				if (bNumber)
				{
					double dValue = lua_tonumber(this->m_lpLua, iIndex);
					iValue = (-2147483647 - 1);

					if (dValue >= -2147483648.0 && dValue < 2147483648.0)
					{
						iValue = static_cast<int>(dValue);
					}
				}

				*va_arg(lpArgs, int*) = iValue;
				break;
			}

			case 'd':
				*va_arg(lpArgs, double*) = bNumber ? lua_tonumber(this->m_lpLua, iIndex) : 0.0;
				break;

			case 'l':
			{
				ULONGLONG qwValue = 0;

				if (bNumber)
				{
					double dValue = lua_tonumber(this->m_lpLua, iIndex);
					qwValue = 0x8000000000000000ULL;

					if (dValue >= 0.0 && dValue < 18446744073709551616.0)
					{
						qwValue = static_cast<ULONGLONG>(dValue);
					}
					else if (dValue >= -9223372036854775808.0 && dValue < 0.0)
					{
						LONGLONG iValue = static_cast<LONGLONG>(dValue);
						memcpy(&qwValue, &iValue, sizeof(qwValue));
					}
				}

				*va_arg(lpArgs, ULONGLONG*) = qwValue;
				break;
			}

			case 's':
				*va_arg(lpArgs, const char**) = (lua_isstring(this->m_lpLua, iIndex) != 0) ? lua_tostring(this->m_lpLua, iIndex) : "";
				break;

			case 'w':
			{
				DWORD dwValue = 0;

				if (bNumber)
				{
					double dValue = lua_tonumber(this->m_lpLua, iIndex);
					dwValue = 0xFFFFFFFFu;

					if (dValue > -1.0 && dValue < 4294967296.0)
					{
						dwValue = (dValue < 0.0) ? 0 : static_cast<DWORD>(dValue);
					}
				}

				*va_arg(lpArgs, DWORD*) = dwValue;
				break;
			}
		}
	}

	lua_settop(this->m_lpLua, iTop);
	return true;
}

// S22 IGC_dump.dll sub_10D4C290: shared RGBA and Log table for UI/Game.
// The SDK keeps one definition of these C bindings in its existing VM owner.
void MULua::RegisterCommonGlobals(lua_State* lpLua)
{
	lua_pushcfunction(lpLua, MULua::RGBA);
	lua_setglobal(lpLua, "RGBA");
	lua_newtable(lpLua);
	lua_pushcfunction(lpLua, MULua::LogAdd);
	lua_setfield(lpLua, -2, "Add");
	lua_pushcfunction(lpLua, MULua::LogAddC);
	lua_setfield(lpLua, -2, "AddC");
	lua_setglobal(lpLua, "Log");
}

// S22 IGC_dump.dll sub_10D4C380: four checked integer channels, packed
// RGBA with low-byte wrap and returned as an unsigned32-bit Lua number.
int MULua::RGBA(lua_State* lpLua)
{
	DWORD dwRed = static_cast<DWORD>(luaL_checkinteger(lpLua, 1));
	DWORD dwGreen = static_cast<BYTE>(luaL_checkinteger(lpLua, 2));
	DWORD dwBlue = static_cast<BYTE>(luaL_checkinteger(lpLua, 3));
	DWORD dwAlpha = static_cast<BYTE>(luaL_checkinteger(lpLua, 4));
	DWORD dwColor = (dwRed << 24) | (dwGreen << 16) | (dwBlue << 8) | dwAlpha;

	lua_pushnumber(lpLua, dwColor);
	return 1;
}

// S22 IGC_dump.dll sub_10D4C310: required text and original gray COLORREF.
int MULua::LogAdd(lua_State* lpLua)
{
	gLuaConsole.Add(LUA_CONSOLE_COLOR_TEXT, "%s", luaL_checkstring(lpLua, 1));
	return 0;
}

// S22 IGC_dump.dll sub_10D4C340/10D4C240: color1 is packed RGBA,
// text2 is required. E41F70 masked-FP numeric results are modeled here;
// floating exception flags/traps remain a provider/integration boundary.
int MULua::LogAddC(lua_State* lpLua)
{
	const char* lpszText = luaL_checkstring(lpLua, 2);
	double dRGBA = lua_tonumber(lpLua, 1);
	DWORD dwRGBA = 0xFFFFFFFFu;

	if (dRGBA > -1.0 && dRGBA < 4294967296.0)
	{
		dwRGBA = (dRGBA < 0.0) ? 0 : static_cast<DWORD>(dRGBA);
	}

	COLORREF Color = RGB(static_cast<BYTE>(dwRGBA >> 24), static_cast<BYTE>(dwRGBA >> 16), static_cast<BYTE>(dwRGBA >> 8));

	gLuaConsole.Add(Color, "%s", lpszText);
	return 0;
}
