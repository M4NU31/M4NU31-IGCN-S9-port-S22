#include "stdafx.h"
#include "LuaUIManager.h"
#include "LuaUIModelView.h"

// S22 IGC_dump.dll sub_10D624C0.
int CLuaUIManager::WindowAddModelView(lua_State* lpLua)
{
	CLuaUIManager::CheckWindow(lpLua);

	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));

	int iStatus;
	{
		const auto* lpValue = static_cast<const LUA_UI_WINDOW_USERDATA*>(lua_touserdata(lpLua, 1));
		std::shared_ptr<LuaUIWindow> Window = lpValue->Window;
		iStatus = CLuaUIManager::PushControl(lpLua, Window->AddModelView(iId, fX, fY, fWidth, fHeight), "LuaUIModelView", Window->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}


// S22 IGC_dump.dll sub_10D5D5B0: exact model-view property names.
int CLuaUIManager::ModelViewIndex(lua_State* lpLua)
{
	LuaUIModelView* lpView = static_cast<LuaUIModelView*>(CLuaUIManager::CheckControl(lpLua, "LuaUIModelView"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::PushControlProperty(lpLua, lpView, lpszName))
	{
		return 1;
	}

	if (strcmp(lpszName, "monster") == 0)
	{
		lua_pushinteger(lpLua, lpView->m_iMonster);
	}
	else if (strcmp(lpszName, "angle") == 0)
	{
		lua_pushnumber(lpLua, lpView->m_fAngle);
	}
	else if (strcmp(lpszName, "spin") == 0)
	{
		lua_pushnumber(lpLua, lpView->m_fSpin);
	}
	else if (strcmp(lpszName, "zoom") == 0)
	{
		lua_pushnumber(lpLua, lpView->m_fZoom);
	}
	else if (strcmp(lpszName, "drag") == 0)
	{
		lua_pushboolean(lpLua, lpView->m_bDrag);
	}
	else if (strcmp(lpszName, "dragging") == 0)
	{
		lua_pushboolean(lpLua, lpView->m_bDragging);
	}
	else if (strcmp(lpszName, "ready") == 0)
	{
		lua_pushboolean(lpLua, lpView->IsReady());
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		CLuaUIManager::PushReference(lpLua, lpView->m_iRenderRef);
	}
	else
	{
		lua_pushnil(lpLua);
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D5DA80: geometry/type/spin/zoom/drag/render setters.
int CLuaUIManager::ModelViewNewIndex(lua_State* lpLua)
{
	LuaUIModelView* lpView = static_cast<LuaUIModelView*>(CLuaUIManager::CheckControl(lpLua, "LuaUIModelView"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::SetControlProperty(lpLua, lpView, lpszName))
	{
		return 0;
	}

	if (strcmp(lpszName, "monster") == 0)
	{
		lpView->m_iMonster = static_cast<int>(luaL_checkinteger(lpLua, 3));
	}
	else if (strcmp(lpszName, "angle") == 0)
	{
		lpView->m_fAngle = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "spin") == 0)
	{
		lpView->m_fSpin = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "zoom") == 0)
	{
		lpView->m_fZoom = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "drag") == 0)
	{
		lpView->m_bDrag = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		lpView->SetRenderRef(LUA_NOREF);
		lpView->SetRenderRef(CLuaUIManager::NewReference(lpLua, 3));
	}
	else
	{
		return luaL_error(lpLua, "LuaUIModelView: cannot set '%s'", lpszName);
	}

	return 0;
}
