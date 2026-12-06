#ifndef LUAMANAGER_H
#define LUAMANAGER_H

#include "MuLua.h"
#include "LuaNet.h"
#include "LuaEvent.h"
#include "LuaInput.h"
#include "LuaUIManager.h"

// IGC_dump.dll RTTI .?AVLuaManager@@ at 10EE8AD8; original owner 10F9B2E8.
// One client LuaJIT state owns EXP, modules, Net, Event, Input and the window
// collection and its controls. Windows are selected from the original UI root;
// configuration and dev F9 reload release registry references before the VM.
class LuaManager
{
public:
	LuaManager();
	virtual ~LuaManager();

	bool InitializeExp();
	bool InitializeUIBase(bool bEnabled, const BYTE* lpKey, bool bDevMode, bool bReload = false);
	void QueueNetPacket(const BYTE* lpMsg, int iSize);
	void FrameTick(int iScene);
	void AddMouseWheel(WPARAM wParam);
	int GetInputWheel() const;
	void ConsumeInputWheel();
	void GameWindowRender(BYTE* lpWindow, bool bRendered);
	void WindowOpenRecv(const BYTE* lpMsg, int iSize);
	bool Generic_Call(const char* lpszFunction, const char* lpszSignature, ...);

private:
	void LoadWindows();

	MULua m_Lua;
	CLuaNet m_Net;
	CLuaEvent m_Event;
	CLuaInput m_Input;
	CLuaUIManager m_UI;
	int m_iScene;	// Last observed scene; -1 before the first update, 6 in game.
	bool m_bInGame;	// ingame was emitted for the current continuous game-scene visit.
	bool m_bExpLoaded;
	bool m_bExpRequested;
	bool m_bUIBaseReady;
	bool m_bUIConfigKnown;
	bool m_bUIRequested;
	bool m_bUIDevMode;
	BYTE m_UIScriptKey[32];
	CRITICAL_SECTION m_Lock;
};

extern LuaManager gLuaManager;

#endif
