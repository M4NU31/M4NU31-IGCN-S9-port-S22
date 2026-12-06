#ifndef LUAINPUT_H
#define LUAINPUT_H

#include "MuLua.h"
#include <functional>

// Native input arrays10FA32B0/10FA33B0 cover the Win32 virtual-key byte.
// Polling observes the high bit only, independently of key-repeat messages.
enum eLuaInputLimit
{
	MAX_LUA_INPUT_KEYS = 256,
};

// Named VK entries registered by IGC_dump.dll10D5A1E9..10D5A3B3.
// Values are Win32 VK_*; digit/letter/F1..12/N0..9 entries follow.
struct LUA_VIRTUAL_KEY
{
	const char* lpszName;
	int iKey;
};

// Local component of LuaManager for the native global Input table. State
// ownership is external; keyboard/wheel snapshots persist across VM reloads.
// The Lua-window owner installs its capture query during initialization;
// without registered Lua windows the native collection reports no capture.
class CLuaInput
{
public:
	CLuaInput();
	void Initialize(lua_State* lpLua);
	void Reset();
	void FrameTick(HWND hWnd);
	void AddMouseWheel(WPARAM wParam);
	int GetWheelDelta() const;
	void ConsumeWheel();
	void SetKeyboardCaptureQuery(std::function<bool()> Query);
	bool IsKeyboardCaptured() const;
	bool IsKeyDown(unsigned int iKey) const;
	bool IsKeyPressed(unsigned int iKey) const;

private:
	static CLuaInput* GetOwner(lua_State* lpLua);
	static void RegisterKeys(lua_State* lpLua);
	static int MouseX(lua_State* lpLua);
	static int MouseY(lua_State* lpLua);
	static int CheckMousePos(lua_State* lpLua);
	static int KeyDown(lua_State* lpLua);
	static int KeyPressed(lua_State* lpLua);
	static int WheelDelta(lua_State* lpLua);
	static int IsChatOpen(lua_State* lpLua);
	static int KeyboardCaptured(lua_State* lpLua);
	static int GameState(lua_State* lpLua);

	BYTE m_KeyDown[MAX_LUA_INPUT_KEYS];
	BYTE m_PreviousKeyDown[MAX_LUA_INPUT_KEYS];
	int m_iPendingWheel;	// Whole120-unit steps accumulated by WndProc this frame.
	int m_iWheel;	// Last frame's snapshot; reads do not consume it.
	std::function<bool()> m_KeyboardCaptureQuery;
};

#endif
