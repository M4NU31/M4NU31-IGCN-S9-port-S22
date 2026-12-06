//////////////////////////////////////////////////////////////////////
// MuLua.h
// ------------------------------
// Decompiled by Hybrid
// 1.01.00
// ------------------------------

#ifndef MULUA_H
#define MULUA_H


#pragma once

// S22 LuaManager (dump 1412D8BD8, sub_14034E0F0 / 14034F9A0): the calls of the shared scripts go to one of 7 contexts (0x80 bytes
// each: mutex +0x10, lua_State +0x08, calls +0x60, errors +0x68, busy retries +0x70, time ms +0x78), chosen by the mode at
// +0x5C4; the chosen context is tried up to 100 times (another one chosen after each busy try) before waiting on it.
// Here every MULua owns its context 0 (GetLua / Lock / Unlock / the plugin, skill and bag calls) and SetContextPool adds the
// others for Generic_Call. Default: one context (the previous behaviour). The dump writes no mode natively (0 = round robin) and
// reads no configuration for it.
// Threads: Generic_Call runs on the calling thread (IOCP workers, MuTimer, DataServer receive); one context lock is held per
// call, so there is no lock order between contexts. A pool is only correct for scripts without state of their own (the
// calculation scripts): each context has its own globals, and a script that keeps tables (the Lua plugin, ItemBag LoadItemBag,
// the skill scripts) must stay on one context.
#define MULUA_MAX_CONTEXT		7
#define MULUA_MAX_TRY_LOCK		100	// dump 14034F9F6

enum MULUA_SELECT_MODE	// dump LuaManager +0x5C4 (sub_14034E0F0)
{
	MULUA_SELECT_ROUND_ROBIN = 0,	// counter +0x408, (n++ % 7) + 1
	MULUA_SELECT_RANDOM = 1,	// thread local mt19937, 1..7
	MULUA_SELECT_LEAST_CALLS = 2,	// fewest calls (+0x60)
	MULUA_SELECT_LEAST_ERRORS = 3,	// lowest error rate (+0x68 * 100 / +0x60, sub_14034D630)
};

struct MULUA_CONTEXT
{
	lua_State * lpState;
	CRITICAL_SECTION Critical;
	volatile LONG64 i64Calls;
	volatile LONG64 i64Errors;
	volatile LONG64 i64Retries;	// busy tries before the call
	volatile LONG64 i64TotalTime;	// ms
};

class MULua
{
public:
	MULua(bool UseSync = false);
	~MULua();

private:
	bool Create();
	lua_State * CreateState();
	int SelectContext();

public:
	void Release();
	void Reinitialize();	// Local plugin reload after its executor/timers stop.

	bool DoFile(const char* szFileName);
	bool DoFile(char* szBuff, size_t buffSize);
	bool DoFile(lua_State* L, const char* szFileName);

	// contexts 1..iCount-1 for Generic_Call, before DoFile; needs UseSync (one context otherwise)
	void SetContextPool(int iCount, int iSelectMode);
	int GetContextCount() { return this->m_iContextCount; }

	lua_State* GetLua();


	// Native i/w arguments are Lua integers. Legacy l arguments are unsigned QWORD: Lua integer through INT64_MAX, otherwise number; l outputs retain double conversion.
	bool Generic_Call(const char* func, const char* sig, ...);
	void Lock() { if (this->m_bUseSync == true) EnterCriticalSection(&this->m_Context[0].Critical); }
	void Unlock() { if (this->m_bUseSync == true) LeaveCriticalSection(&this->m_Context[0].Critical); }

private:
	MULUA_CONTEXT		m_Context[MULUA_MAX_CONTEXT];
	int					m_iContextCount;
	int					m_iSelectMode;
	volatile LONG		m_lRoundRobin;
	bool				m_bUseSync;
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

