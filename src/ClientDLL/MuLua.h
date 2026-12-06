#ifndef MULUA_H
#define MULUA_H

#include <cstdarg>
#include <string>
#include <vector>
extern "C"
{
#include "..\Library\LuaJIT\src\lua.h"
#include "..\Library\LuaJIT\src\lualib.h"
#include "..\Library\LuaJIT\src\lauxlib.h"
}

// Native sub_10D6E230 reports these module-search outcomes. A found script
// with an error stops the search; it must not fall through to another root.
enum eMULuaModuleResult
{
	MULUA_MODULE_LOADED = 0,
	MULUA_MODULE_NOT_FOUND = 1,
	MULUA_MODULE_ERROR = 2,
};

// IGC_dump.dll, RTTI .?AVMULua@@ at 10EE8DFC, vtable 10E89FA4.
// Owns one LuaJIT state. The client SDK uses Lua 5.1 numbers (double) and a
// 32-bit lua_Integer; this state must never be passed to the server Lua 5.4.
// Script files retain their original names, relative paths and cipher bytes.
class MULua
{
public:
	MULua();
	virtual ~MULua();

	bool Initialize();
	static void RegisterCommonGlobals(lua_State* lpLua);	// Original4C290: RGBA and Log, for UI/Game only.
	void Close();
	lua_State* GetLua();
	void AddSearchPath(const std::string& strPath);
	void SetScriptKey(const BYTE* lpKey, const char* lpszExtension);
	void SetDevMode(bool bEnabled);
	bool Require(const char* lpszModule, bool bKeepResult = false);
	int LoadScript(const std::string& strBase, bool bKeyed, int iResults = 0);

	// lpFileKey: NULL for the original common cipher key, otherwise exactly
	// 32 bytes from the corresponding server script-key setting. Never logged.
	bool LoadFile(const std::string& strPath, const BYTE* lpFileKey = NULL, int iResults = 0);
	bool LoadBuffer(const char* lpData, size_t iSize, const char* lpszName, int iResults = 0);

	// Native 10D6D880 signature: inputs > outputs. b/i=int, d=double,
	// l=unsigned 64-bit, s=const char*, w=DWORD; output b writes one BYTE.
	// Outputs are pointers. Missing/non-numeric numeric results become zero.
	// Failed calls leave output pointers unchanged and restore the Lua stack.
	bool Generic_Call(const char* lpszFunction, const char* lpszSignature, ...);
	bool Generic_CallV(const char* lpszFunction, const char* lpszSignature, va_list lpArgs);

private:
	MULua(const MULua&) = delete;
	MULua& operator=(const MULua&) = delete;
	void OpenLibraries();
	void OpenOSLibrary();
	void InitializeRequire();
	int LoadModule(const char* lpszModule);
	bool LoadPlainFile(const std::string& strPath, int iResults);
	static int RequireScript(lua_State* lpLua);
	static int RGBA(lua_State* lpLua);
	static int LogAdd(lua_State* lpLua);
	static int LogAddC(lua_State* lpLua);

	lua_State* m_lpLua;
	bool m_bInitialized;
	bool m_bDevMode;
	bool m_bHasScriptKey;
	BYTE m_ScriptKey[32];
	std::string m_strScriptExtension;
	std::vector<std::string> m_SearchPaths;
};

#endif
