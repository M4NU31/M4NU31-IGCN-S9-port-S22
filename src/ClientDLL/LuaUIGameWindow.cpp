#include "stdafx.h"
#include "LuaUIManager.h"
#include "LuaManager.h"
#include "UIItemRender.h"
#include "UIRender.h"
#include <algorithm>

// S22 IGC_dump.dll sub_10D61020: replace one named callback, nil unregisters.
// Hook requests are deduplicated and retried until main creates that window.
int CLuaUIManager::OnGameWindowRender(lua_State* lpLua)
{
	CLuaUIManager* lpUI = CLuaUIManager::GetOwner(lpLua);

	if (lpUI == NULL || lpUI->m_lpLua == NULL)
	{
		return luaL_error(lpLua, "UI is not available in this state");
	}
	std::string strName = luaL_checkstring(lpLua, 1);
	std::map<std::string, int>::iterator it = lpUI->m_GameWindowRenderRefs.find(strName);

	if (it != lpUI->m_GameWindowRenderRefs.end())
	{
		luaL_unref(lpLua, LUA_REGISTRYINDEX, it->second);
		lpUI->m_GameWindowRenderRefs.erase(it);
	}

	if (lua_isnoneornil(lpLua, 2))
	{
		return 0;
	}

	luaL_checktype(lpLua, 2, LUA_TFUNCTION);
	lpUI->m_GameWindowRenderRefs[strName] = CLuaUIManager::NewReference(lpLua, 2);

	if (std::find(lpUI->m_PendingGameWindows.begin(), lpUI->m_PendingGameWindows.end(), strName) == lpUI->m_PendingGameWindows.end())
	{
		lpUI->m_PendingGameWindows.push_back(strName);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D59040, called after input polling10D59220.
// Main vtables remain owned by CUIItemRender, which deduplicates callbacks.
void CLuaUIManager::ProcessGameWindowHooks()
{
	for (std::vector<std::string>::iterator it = this->m_PendingGameWindows.begin(); it != this->m_PendingGameWindows.end();)
	{
		BYTE* lpWindow = gUIItemRender.FindGameWindow(it->c_str());

		if (lpWindow == NULL)
		{
			it++;
			continue;
		}

		gUIItemRender.AddWindowCallback(lpWindow, reinterpret_cast<DWORD>(&CLuaUIManager::MainWindowRender));
		it = this->m_PendingGameWindows.erase(it);
	}
}

// Local cleanup of original map10FA3298 and pending-name vector10FA32A0.
void CLuaUIManager::ResetGameWindows()
{
	if (this->m_lpLua != NULL)
	{
		for (std::map<std::string, int>::iterator it = this->m_GameWindowRenderRefs.begin(); it != this->m_GameWindowRenderRefs.end(); it++)
		{
			luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, it->second);
		}
	}

	this->m_GameWindowRenderRefs.clear();
	this->m_PendingGameWindows.clear();
	this->m_lpGameWindow = NULL;
}

// S22 IGC_dump.dll sub_10D592A0, existing CUIItemRender callback ABI.
void __cdecl CLuaUIManager::MainWindowRender(BYTE* lpWindow, bool bRendered)
{
	gLuaManager.GameWindowRender(lpWindow, bRendered);
}

// S22 IGC_dump.dll sub_10D592A0: one userdata argument, no return, errors
// consumed. Does not enable global UI drawing; the handle exposes its own APIs.
void CLuaUIManager::RenderGameWindow(BYTE* lpWindow, bool bRendered)
{
	if (bRendered == false || this->m_lpLua == NULL || this->m_GameWindowRenderRefs.empty())
	{
		return;
	}

	const char* lpszName = gUIItemRender.GetWindowName(lpWindow);

	if (lpszName == NULL)
	{
		return;
	}

	std::map<std::string, int>::iterator it = this->m_GameWindowRenderRefs.find(lpszName);

	if (it == this->m_GameWindowRenderRefs.end())
	{
		return;
	}

	lua_rawgeti(this->m_lpLua, LUA_REGISTRYINDEX, it->second);
	LUA_UI_GAME_WINDOW_USERDATA* lpValue = static_cast<LUA_UI_GAME_WINDOW_USERDATA*>(lua_newuserdata(this->m_lpLua, sizeof(LUA_UI_GAME_WINDOW_USERDATA)));

	lpValue->lpWindow = lpWindow;
	lpValue->lpOwner = this;
	luaL_getmetatable(this->m_lpLua, "LuaUIGameWindow");
	lua_setmetatable(this->m_lpLua, -2);
	this->m_lpGameWindow = lpWindow;

	if (lua_pcall(this->m_lpLua, 1, 0, 0) != 0)
	{
		lua_pop(this->m_lpLua, 1);
		CUIRender::IgnoreOutsideRender();
	}

	this->m_lpGameWindow = NULL;
}

// S22 IGC_dump.dll sub_10D60A90: actual main list order, omit nameless entries.
int CLuaUIManager::GameWindowNames(lua_State* lpLua)
{
	std::vector<BYTE*> Windows = gUIItemRender.GetGameWindows();
	int iCount = 0;

	lua_createtable(lpLua, static_cast<int>(Windows.size()), 0);

	for (size_t i = 0; i < Windows.size(); i++)
	{
		const char* lpszName = gUIItemRender.GetWindowName(Windows[i]);

		if (lpszName != NULL)
		{
			lua_pushstring(lpLua, lpszName);
			lua_rawseti(lpLua, -2, ++iCount);
		}
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D5B050: readonly name and two callback-local methods.
int CLuaUIManager::GameWindowIndex(lua_State* lpLua)
{
	LUA_UI_GAME_WINDOW_USERDATA* lpWindow = static_cast<LUA_UI_GAME_WINDOW_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaUIGameWindow"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (strcmp(lpszName, "renderItem") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::GameWindowRenderItem);
	}
	else if (strcmp(lpszName, "setClip") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::GameWindowSetClip);
	}
	else if (strcmp(lpszName, "name") == 0)
	{
		lua_pushstring(lpLua, gUIItemRender.GetWindowName(lpWindow->lpWindow));
	}
	else
	{
		return 0;
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D23280: main owns the window; collector is a no-op.
int CLuaUIManager::GameWindowCollect(lua_State* lpLua)
{
	return 0;
}

// S22 IGC_dump.dll sub_10D5B160: validate callback context before arguments.
int CLuaUIManager::GameWindowRenderItem(lua_State* lpLua)
{
	LUA_UI_GAME_WINDOW_USERDATA* lpWindow = static_cast<LUA_UI_GAME_WINDOW_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaUIGameWindow"));

	if (lpWindow->lpWindow != lpWindow->lpOwner->m_lpGameWindow)
	{
		CUIRender::IgnoreOutsideRender();
		lua_pushboolean(lpLua, false);
		return 1;
	}

	float fScale = CLuaUIManager::ReadItemScale(lpLua, 8);
	bool bTooltip = lua_toboolean(lpLua, 7) != 0;
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));
	BYTE* lpItem = CLuaUIManager::CheckItem(lpLua, 2);

	lua_pushboolean(lpLua, gUIItemRender.RenderItem(lpItem, fX, fY, fWidth, fHeight, bTooltip, fScale));
	return 1;
}

// S22 IGC_dump.dll sub_10D5B270: clip only inside this window's callback.
int CLuaUIManager::GameWindowSetClip(lua_State* lpLua)
{
	LUA_UI_GAME_WINDOW_USERDATA* lpWindow = static_cast<LUA_UI_GAME_WINDOW_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaUIGameWindow"));

	if (lpWindow->lpWindow != lpWindow->lpOwner->m_lpGameWindow)
	{
		CUIRender::IgnoreOutsideRender();
		return 0;
	}

	gUIItemRender.SetScissor(static_cast<float>(lua_tonumber(lpLua, 2)), static_cast<float>(lua_tonumber(lpLua, 3)), static_cast<float>(lua_tonumber(lpLua, 4)), static_cast<float>(lua_tonumber(lpLua, 5)));
	return 0;
}
