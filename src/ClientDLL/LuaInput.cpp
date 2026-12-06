#include "stdafx.h"
#include "LuaInput.h"
#include "CharacterInfo.h"
#include "UIRender.h"

// Local owner of the native CRT-zeroed input storage10FA32B0..10FA34B4.
CLuaInput::CLuaInput()
{
	memset(this->m_KeyDown, 0, sizeof(this->m_KeyDown));
	memset(this->m_PreviousKeyDown, 0, sizeof(this->m_PreviousKeyDown));
	this->m_iPendingWheel = 0;
	this->m_iWheel = 0;
}

// S22 IGC_dump.dll sub_10D59980, Input registration10D5A12C..10D5A1D7.
// Local closures select this component instead of the original global arrays.
void CLuaInput::Initialize(lua_State* lpLua)
{
	const luaL_Reg Methods[] =
	{
		{ "MouseX", CLuaInput::MouseX },
		{ "MouseY", CLuaInput::MouseY },
		{ "CheckMousePos", CLuaInput::CheckMousePos },
		{ "KeyDown", CLuaInput::KeyDown },
		{ "KeyPressed", CLuaInput::KeyPressed },
		{ "WheelDelta", CLuaInput::WheelDelta },
		{ "IsChatOpen", CLuaInput::IsChatOpen },
		{ "KeyboardCaptured", CLuaInput::KeyboardCaptured },
		{ "GameState", CLuaInput::GameState },
		{ NULL, NULL },
	};

	lua_newtable(lpLua);
	lua_pushlightuserdata(lpLua, this);
	luaL_setfuncs(lpLua, Methods, 1);
	lua_setglobal(lpLua, "Input");
	CLuaInput::RegisterKeys(lpLua);
}

// Local lifecycle integration: release a visual-owner query before its owner
// is removed. Native input arrays and wheel globals are not reset by reload.
void CLuaInput::Reset()
{
	this->m_KeyboardCaptureQuery = nullptr;
}

// S22 IGC_dump.dll sub_10D59980, VK portion10D5A1DC..10D5A4AB.
void CLuaInput::RegisterKeys(lua_State* lpLua)
{
	const LUA_VIRTUAL_KEY Keys[] =
	{
		{ "LBUTTON", VK_LBUTTON },
		{ "RBUTTON", VK_RBUTTON },
		{ "MBUTTON", VK_MBUTTON },
		{ "BACK", VK_BACK },
		{ "TAB", VK_TAB },
		{ "RETURN", VK_RETURN },
		{ "SHIFT", VK_SHIFT },
		{ "CONTROL", VK_CONTROL },
		{ "MENU", VK_MENU },
		{ "PAUSE", VK_PAUSE },
		{ "CAPITAL", VK_CAPITAL },
		{ "ESCAPE", VK_ESCAPE },
		{ "SPACE", VK_SPACE },
		{ "PRIOR", VK_PRIOR },
		{ "NEXT", VK_NEXT },
		{ "END", VK_END },
		{ "HOME", VK_HOME },
		{ "LEFT", VK_LEFT },
		{ "UP", VK_UP },
		{ "RIGHT", VK_RIGHT },
		{ "DOWN", VK_DOWN },
		{ "INSERT", VK_INSERT },
		{ "DELETE", VK_DELETE },
	};

	lua_newtable(lpLua);

	for (int i = 0; i < _countof(Keys); i++)
	{
		lua_pushinteger(lpLua, Keys[i].iKey);
		lua_setfield(lpLua, -2, Keys[i].lpszName);
	}

	char szName[16]{};

	for (int i = '0'; i <= '9'; i++)
	{
		szName[0] = static_cast<char>(i);
		lua_pushinteger(lpLua, i);
		lua_setfield(lpLua, -2, szName);
	}

	for (int i = 'A'; i <= 'Z'; i++)
	{
		szName[0] = static_cast<char>(i);
		lua_pushinteger(lpLua, i);
		lua_setfield(lpLua, -2, szName);
	}

	for (int i = 1; i <= 12; i++)
	{
		sprintf_s(szName, "F%d", i);
		lua_pushinteger(lpLua, VK_F1 + i - 1);
		lua_setfield(lpLua, -2, szName);
	}

	for (int i = 0; i <= 9; i++)
	{
		sprintf_s(szName, "N%d", i);
		lua_pushinteger(lpLua, VK_NUMPAD0 + i);
		lua_setfield(lpLua, -2, szName);
	}

	lua_setglobal(lpLua, "VK");
}

// S22 IGC_dump.dll sub_10D59220, key/wheel prefix10D59220..10D59292.
// Its tail processes deferred UI resources and is owned by the visual system.
void CLuaInput::FrameTick(HWND hWnd)
{
	memcpy(this->m_PreviousKeyDown, this->m_KeyDown, sizeof(this->m_KeyDown));

	if (GetForegroundWindow() == hWnd)
	{
		for (int i = 0; i < MAX_LUA_INPUT_KEYS; i++)
		{
			this->m_KeyDown[i] = (GetAsyncKeyState(i) & 0x8000) != 0;
		}
	}
	else
	{
		memset(this->m_KeyDown, 0, sizeof(this->m_KeyDown));
	}

	this->m_iWheel = this->m_iPendingWheel;
	this->m_iPendingWheel = 0;
}

// S22 IGC_dump.dll sub_10D593A0: accumulate signed WM_MOUSEWHEEL steps.
void CLuaInput::AddMouseWheel(WPARAM wParam)
{
	DWORD dwWheel = static_cast<DWORD>(this->m_iPendingWheel) + static_cast<DWORD>(static_cast<short>(HIWORD(wParam)) / WHEEL_DELTA);

	memcpy(&this->m_iPendingWheel, &dwWheel, sizeof(dwWheel));
}

// S22 IGC_dump.dll sub_10D5A660: snapshot used by scrolling windows.
int CLuaInput::GetWheelDelta() const
{
	return this->m_iWheel;
}

// S22 IGC_dump.dll sub_10D59030: the window that scrolls consumes snapshot.
void CLuaInput::ConsumeWheel()
{
	this->m_iWheel = 0;
}

// Local connection point for native sub_10D54960: any visible Lua window
// with an active input captures keys. Its visual owner supplies that query.
void CLuaInput::SetKeyboardCaptureQuery(std::function<bool()> Query)
{
	this->m_KeyboardCaptureQuery = Query;
}

// Local collection accessor serving native sub_10D54960. An empty visual
// collection has no capture; no main-chat or other-window flag is substituted.
bool CLuaInput::IsKeyboardCaptured() const
{
	return this->m_KeyboardCaptureQuery && this->m_KeyboardCaptureQuery();
}

// S22 IGC_dump.dll sub_10D591C0: reject outside0..255, then test capture.
bool CLuaInput::IsKeyDown(unsigned int iKey) const
{
	return iKey < MAX_LUA_INPUT_KEYS && this->m_KeyDown[iKey] != 0 && this->IsKeyboardCaptured() == false;
}

// S22 IGC_dump.dll sub_10D591F0: down now, up on the previous poll, no capture.
bool CLuaInput::IsKeyPressed(unsigned int iKey) const
{
	return iKey < MAX_LUA_INPUT_KEYS && this->m_KeyDown[iKey] != 0 && this->m_PreviousKeyDown[iKey] == 0 && this->IsKeyboardCaptured() == false;
}

// Local closure access for native Input C functions10D5B8D0..10D5BAC0.
CLuaInput* CLuaInput::GetOwner(lua_State* lpLua)
{
	return static_cast<CLuaInput*>(lua_touserdata(lpLua, lua_upvalueindex(1)));
}

// S22 IGC_dump.dll sub_10D5BA60: mouse X as a Lua number in640x480 space.
int CLuaInput::MouseX(lua_State* lpLua)
{
	lua_pushnumber(lpLua, static_cast<double>(static_cast<float>(gCharacterInfo.m_iMouseX)));
	return 1;
}

// S22 IGC_dump.dll sub_10D5BA90: mouse Y as a Lua number.
int CLuaInput::MouseY(lua_State* lpLua)
{
	lua_pushnumber(lpLua, static_cast<double>(static_cast<float>(gCharacterInfo.m_iMouseY)));
	return 1;
}

// S22 IGC_dump.dll sub_10D5B8D0: inclusive rectangle. Origin is already in
// mouse space; width/height use native sub_10D72F00 scale0.5, not aspect scale.
int CLuaInput::CheckMousePos(lua_State* lpLua)
{
	float fX = static_cast<float>(lua_tonumber(lpLua, 1));
	float fY = static_cast<float>(lua_tonumber(lpLua, 2));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 3));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 4));
	float fScale = CUIRender::GetScale();
	float fMouseX = static_cast<float>(gCharacterInfo.m_iMouseX);
	float fMouseY = static_cast<float>(gCharacterInfo.m_iMouseY);

	bool bInside = fMouseX >= fX && fMouseX <= fX + fWidth * fScale && fMouseY >= fY && fMouseY <= fY + fHeight * fScale;

	lua_pushboolean(lpLua, bInside);
	return 1;
}

// S22 IGC_dump.dll sub_10D5B9E0: required integer VK index, boolean result.
int CLuaInput::KeyDown(lua_State* lpLua)
{
	CLuaInput* lpInput = CLuaInput::GetOwner(lpLua);
	unsigned int iKey = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));

	lua_pushboolean(lpLua, lpInput->IsKeyDown(iKey));
	return 1;
}

// S22 IGC_dump.dll sub_10D5BA10: required integer VK index, rising edge.
int CLuaInput::KeyPressed(lua_State* lpLua)
{
	CLuaInput* lpInput = CLuaInput::GetOwner(lpLua);
	unsigned int iKey = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));

	lua_pushboolean(lpLua, lpInput->IsKeyPressed(iKey));
	return 1;
}

// S22 IGC_dump.dll sub_10D5BAC0: repeated reads return the same last snapshot.
int CLuaInput::WheelDelta(lua_State* lpLua)
{
	CLuaInput* lpInput = CLuaInput::GetOwner(lpLua);

	lua_pushinteger(lpLua, lpInput->GetWheelDelta());
	return 1;
}

// S22 IGC_dump.dll sub_10D5B9C0 itself always pushes false. Preserve this
// original result; do not claim that it reads the main chat's actual state.
int CLuaInput::IsChatOpen(lua_State* lpLua)
{
	lua_pushboolean(lpLua, false);
	return 1;
}

// S22 IGC_dump.dll sub_10D5BA40: report only the Lua-window capture query.
int CLuaInput::KeyboardCaptured(lua_State* lpLua)
{
	CLuaInput* lpInput = CLuaInput::GetOwner(lpLua);

	lua_pushboolean(lpLua, lpInput->IsKeyboardCaptured());
	return 1;
}

// S22 IGC_dump.dll sub_10D5B9A0: main SceneFlag, unchanged integer value.
int CLuaInput::GameState(lua_State* lpLua)
{
	lua_pushinteger(lpLua, *(int*)MAIN_SCENE);
	return 1;
}
