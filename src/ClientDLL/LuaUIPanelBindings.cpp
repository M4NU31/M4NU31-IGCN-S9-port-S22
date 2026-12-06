#include "stdafx.h"
#include "LuaUIManager.h"
#include "LuaUIScrollPanel.h"
#include "LuaUIButton.h"
#include "LuaUIImage.h"
#include "LuaUILabel.h"
#include "LuaUITextInput.h"

// S22 IGC_dump.dll sub_10D5DE60: panel child factory.
int CLuaUIManager::PanelAddButton(lua_State* lpLua)
{
	CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel");
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));

	int iStatus;
	{
		const auto* lpValue = static_cast<const LUA_UI_CONTROL_USERDATA*>(lua_touserdata(lpLua, 1));
		std::shared_ptr<LuaUIScrollPanel> Panel = std::static_pointer_cast<LuaUIScrollPanel>(lpValue->Control);
		iStatus = CLuaUIManager::PushControl(lpLua, Panel->AddButton(iId, fX, fY, fWidth, fHeight), "LuaUIButton", Panel->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}


// S22 IGC_dump.dll sub_10D5DFD0: panel child factory.
int CLuaUIManager::PanelAddImage(lua_State* lpLua)
{
	CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel");
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));

	int iStatus;
	{
		const auto* lpValue = static_cast<const LUA_UI_CONTROL_USERDATA*>(lua_touserdata(lpLua, 1));
		std::shared_ptr<LuaUIScrollPanel> Panel = std::static_pointer_cast<LuaUIScrollPanel>(lpValue->Control);
		iStatus = CLuaUIManager::PushControl(lpLua, Panel->AddImage(iId, fX, fY, fWidth, fHeight), "LuaUIImage", Panel->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}


// S22 IGC_dump.dll sub_10D5E140: panel child factory.
int CLuaUIManager::PanelAddLabel(lua_State* lpLua)
{
	CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel");
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));

	int iStatus;
	{
		const auto* lpValue = static_cast<const LUA_UI_CONTROL_USERDATA*>(lua_touserdata(lpLua, 1));
		std::shared_ptr<LuaUIScrollPanel> Panel = std::static_pointer_cast<LuaUIScrollPanel>(lpValue->Control);
		iStatus = CLuaUIManager::PushControl(lpLua, Panel->AddLabel(iId, fX, fY, fWidth, fHeight), "LuaUILabel", Panel->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}


// S22 IGC_dump.dll sub_10D5E420: panel child factory.
int CLuaUIManager::PanelAddTextInput(lua_State* lpLua)
{
	CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel");
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));
	int iMaxChars = static_cast<int>(luaL_checkinteger(lpLua, 7));

	int iStatus;
	{
		const auto* lpValue = static_cast<const LUA_UI_CONTROL_USERDATA*>(lua_touserdata(lpLua, 1));
		std::shared_ptr<LuaUIScrollPanel> Panel = std::static_pointer_cast<LuaUIScrollPanel>(lpValue->Control);
		iStatus = CLuaUIManager::PushControl(lpLua, Panel->AddTextInput(iId, fX, fY, fWidth, fHeight, iMaxChars), "LuaUITextInput", Panel->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}


// S22 IGC_dump.dll sub_10D5E7D0: typed panel lookup.
int CLuaUIManager::PanelGetButton(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	std::shared_ptr<LuaUIControl> Control = lpPanel->GetControl(iId);
	LuaUIButton* lpButton = dynamic_cast<LuaUIButton*>(Control.get());

	CLuaUIManager::PushReference(lpLua, (lpButton != NULL) ? lpButton->m_iSelfRef : LUA_NOREF);
	return 1;
}


// S22 IGC_dump.dll sub_10D5E880: typed panel lookup.
int CLuaUIManager::PanelGetLabel(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	std::shared_ptr<LuaUIControl> Control = lpPanel->GetControl(iId);
	LuaUILabel* lpLabel = dynamic_cast<LuaUILabel*>(Control.get());

	CLuaUIManager::PushReference(lpLua, (lpLabel != NULL) ? lpLabel->m_iSelfRef : LUA_NOREF);
	return 1;
}


// S22 IGC_dump.dll sub_10D5E9E0: typed panel lookup.
int CLuaUIManager::PanelGetTextInput(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	std::shared_ptr<LuaUIControl> Control = lpPanel->GetControl(iId);
	LuaUITextInput* lpInput = dynamic_cast<LuaUITextInput*>(Control.get());

	CLuaUIManager::PushReference(lpLua, (lpInput != NULL) ? lpInput->m_iSelfRef : LUA_NOREF);
	return 1;
}


// S22 IGC_dump.dll sub_10D62630.
int CLuaUIManager::WindowAddScrollPanel(lua_State* lpLua)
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
		iStatus = CLuaUIManager::PushControl(lpLua, Window->AddScrollPanel(iId, fX, fY, fWidth, fHeight), "LuaUIScrollPanel", Window->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}

// S22 IGC_dump.dll sub_10D62DC0.
int CLuaUIManager::WindowGetScrollPanel(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);

	std::shared_ptr<LuaUIScrollPanel> Panel = std::dynamic_pointer_cast<LuaUIScrollPanel>(lpWindow->GetControl(static_cast<int>(luaL_checkinteger(lpLua, 2))));

	CLuaUIManager::PushReference(lpLua, Panel != NULL ? Panel->m_iSelfRef : LUA_NOREF);
	return 1;
}

// S22 IGC_dump.dll sub_10D5E2B0.
int CLuaUIManager::PanelAddScrollPanel(lua_State* lpLua)
{
	CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel");

	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));

	int iStatus;
	{
		const auto* lpValue = static_cast<const LUA_UI_CONTROL_USERDATA*>(lua_touserdata(lpLua, 1));
		std::shared_ptr<LuaUIScrollPanel> Panel = std::static_pointer_cast<LuaUIScrollPanel>(lpValue->Control);
		iStatus = CLuaUIManager::PushControl(lpLua, Panel->AddScrollPanel(iId, fX, fY, fWidth, fHeight), "LuaUIScrollPanel", Panel->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}


// S22 IGC_dump.dll sub_10D5E930.
int CLuaUIManager::PanelGetScrollPanel(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	std::shared_ptr<LuaUIScrollPanel> Panel = std::dynamic_pointer_cast<LuaUIScrollPanel>(lpPanel->GetControl(static_cast<int>(luaL_checkinteger(lpLua, 2))));

	CLuaUIManager::PushReference(lpLua, Panel != NULL ? Panel->m_iSelfRef : LUA_NOREF);
	return 1;
}


// S22 IGC_dump.dll sub_10D5E6A0.
int CLuaUIManager::PanelDelControl(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->DeleteControl(static_cast<int>(luaL_checkinteger(lpLua, 2)));
	return 0;
}

// S22 IGC_dump.dll sub_10D5FE70.
int CLuaUIManager::PanelSetContentHeight(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->m_fContentHeight = static_cast<float>(lua_tonumber(lpLua, 2));
	return 0;
}

// S22 IGC_dump.dll sub_10D5FED0.
int CLuaUIManager::PanelSetScrollStep(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->m_fWheelStep = static_cast<float>(lua_tonumber(lpLua, 2));
	return 0;
}

// S22 IGC_dump.dll sub_10D5FDA0.
int CLuaUIManager::PanelSetBackColor(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->m_dwBackColor = CLuaUIManager::ReadColor(lpLua, 2);
	return 0;
}

// S22 IGC_dump.dll sub_10D5FF40.
int CLuaUIManager::PanelSetScrollbar(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	bool bEnabled = lua_toboolean(lpLua, 2) != 0;
	float fWidth = lua_isnoneornil(lpLua, 3) ? 0.0f : static_cast<float>(lua_tonumber(lpLua, 3));

	lpPanel->SetScrollbar(bEnabled, fWidth);
	return 0;
}

// S22 IGC_dump.dll sub_10D601B0.
int CLuaUIManager::PanelSetScrollbarMargin(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	float fRight = lua_isnoneornil(lpLua, 2) ? -1.0f : static_cast<float>(lua_tonumber(lpLua, 2));
	float fTop = lua_isnoneornil(lpLua, 3) ? -1.0f : static_cast<float>(lua_tonumber(lpLua, 3));
	float fBottom = lua_isnoneornil(lpLua, 4) ? -1.0f : static_cast<float>(lua_tonumber(lpLua, 4));

	lpPanel->SetScrollbarMargin(fRight, fTop, fBottom);
	return 0;
}

// S22 IGC_dump.dll sub_10D60050.
int CLuaUIManager::PanelSetScrollbarAutoHide(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->m_bScrollbarAutoHide = lua_toboolean(lpLua, 2) != 0;
	return 0;
}

// S22 IGC_dump.dll sub_10D5FFE0.
int CLuaUIManager::PanelSetScrollbarAlwaysVisible(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->m_bScrollbarAlwaysVisible = lua_toboolean(lpLua, 2) != 0;
	return 0;
}

// S22 IGC_dump.dll sub_10D5FE00.
int CLuaUIManager::PanelSetContentClipRight(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->m_bContentClipRight = lua_toboolean(lpLua, 2) != 0;
	return 0;
}

// S22 IGC_dump.dll sub_10D5FCE0.
int CLuaUIManager::PanelSetAttach(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->SetAttachRef(LUA_NOREF);
	lpPanel->SetAttachRef(CLuaUIManager::NewReference(lpLua, 2));
	return 0;
}

// S22 IGC_dump.dll sub_10D5EA90: native panel properties and methods.
int CLuaUIManager::PanelIndex(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::PushControlProperty(lpLua, lpPanel, lpszName))
	{
		return 1;
	}

	if (strcmp(lpszName, "scrollOffset") == 0)
	{
		lua_pushnumber(lpLua, lpPanel->m_fScrollOffset);
	}
	else if (strcmp(lpszName, "scrollMax") == 0)
	{
		lua_pushnumber(lpLua, lpPanel->GetScrollMax());
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		CLuaUIManager::PushReference(lpLua, lpPanel->m_iRenderRef);
	}
	else
	{
		const luaL_Reg Methods[] =
		{
			{ "addButton", CLuaUIManager::PanelAddButton },
			{ "addImage", CLuaUIManager::PanelAddImage },
			{ "addLabel", CLuaUIManager::PanelAddLabel },
			{ "addTextInput", CLuaUIManager::PanelAddTextInput },
			{ "addScrollPanel", CLuaUIManager::PanelAddScrollPanel },
			{ "getButton", CLuaUIManager::PanelGetButton },
			{ "getLabel", CLuaUIManager::PanelGetLabel },
			{ "getTextInput", CLuaUIManager::PanelGetTextInput },
			{ "getScrollPanel", CLuaUIManager::PanelGetScrollPanel },
			{ "delControl", CLuaUIManager::PanelDelControl },
			{ "setContentHeight", CLuaUIManager::PanelSetContentHeight },
			{ "setBackColor", CLuaUIManager::PanelSetBackColor },
			{ "setScrollbar", CLuaUIManager::PanelSetScrollbar },
			{ "setScrollbarMargin", CLuaUIManager::PanelSetScrollbarMargin },
			{ "setScrollbarAutoHide", CLuaUIManager::PanelSetScrollbarAutoHide },
			{ "setScrollbarAlwaysVisible", CLuaUIManager::PanelSetScrollbarAlwaysVisible },
			{ "setContentClipRight", CLuaUIManager::PanelSetContentClipRight },
			{ "setScrollStep", CLuaUIManager::PanelSetScrollStep },
			{ "setScrollbarColors", CLuaUIManager::PanelSetScrollbarColors },
			{ "setScrollbarSkin", CLuaUIManager::PanelSetScrollbarSkin },
			{ "setAttach", CLuaUIManager::PanelSetAttach },
			{ "getAttach", CLuaUIManager::PanelGetAttach },
			{ "renderColor", CLuaUIManager::PanelRenderColor },
			{ "renderText", CLuaUIManager::PanelRenderText },
			{ "renderImage", CLuaUIManager::PanelRenderImage },
			{ "renderItem", CLuaUIManager::PanelRenderItem },
			{ "checkHover", CLuaUIManager::PanelCheckHover },
			{ NULL, NULL },
		};

		for (int i = 0; Methods[i].name != NULL; i++)
		{
			if (strcmp(lpszName, Methods[i].name) == 0)
			{
				lua_pushcfunction(lpLua, Methods[i].func);
				return 1;
			}
		}

		lua_pushnil(lpLua);
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D5F540: scrollOffset is read-only, contentHeight writable.
int CLuaUIManager::PanelNewIndex(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::SetControlProperty(lpLua, lpPanel, lpszName))
	{
		return 0;
	}

	if (strcmp(lpszName, "contentHeight") == 0)
	{
		lpPanel->m_fContentHeight = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		lpPanel->SetRenderRef(LUA_NOREF);
		lpPanel->SetRenderRef(CLuaUIManager::NewReference(lpLua, 3));
	}
	else
	{
		return luaL_error(lpLua, "LuaUIScrollPanel: cannot set '%s'", lpszName);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D5E740: return arbitrary attached value or nil.
int CLuaUIManager::PanelGetAttach(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	CLuaUIManager::PushReference(lpLua, lpPanel->m_iAttachRef);
	return 1;
}

// S22 IGC_dump.dll sub_10D600C0/10D593D0: only present, non-nil colors change.
int CLuaUIManager::PanelSetScrollbarColors(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	luaL_checktype(lpLua, 2, LUA_TTABLE);
	const char* Names[] = { "track", "arrow", "arrowPressed", "thumb", "thumbDrag", "glyph", "glyphPressed" };

	for (int i = 0; i < _countof(Names); i++)
	{
		lua_getfield(lpLua, 2, Names[i]);
		// __index may remove/collect the panel; obtain destinations only afterwards.
		lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
		DWORD* Colors[] = { &lpPanel->m_dwTrackColor, &lpPanel->m_dwArrowColor, &lpPanel->m_dwArrowPressedColor, &lpPanel->m_dwThumbColor, &lpPanel->m_dwThumbDragColor, &lpPanel->m_dwGlyphColor, &lpPanel->m_dwGlyphPressedColor };

		if (lua_isnil(lpLua, -1) == false)
		{
			*Colors[i] = CLuaUIManager::ReadColor(lpLua, -1);
		}

		lua_pop(lpLua, 1);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D602D0/10D59420: optional shared slot and 4-value
// UV or 5-value slot+UV arrays. Missing/non-table skin entries stay unchanged.
int CLuaUIManager::PanelSetScrollbarSkin(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	luaL_checktype(lpLua, 2, LUA_TTABLE);
	lua_getfield(lpLua, 2, "slot");
	lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	int iSlot = lua_isnil(lpLua, -1) ? -1 : static_cast<int>(lua_tointeger(lpLua, -1));

	lua_pop(lpLua, 1);
	const struct
	{
		const char* lpszName;
		int iImage;
	} Fields[] =
	{
		{ "track", LUA_PANEL_TRACK },
		{ "thumb", LUA_PANEL_THUMB },
		{ "thumbTop", LUA_PANEL_THUMB_TOP },
		{ "thumbBot", LUA_PANEL_THUMB_BOTTOM },
		{ "up", LUA_PANEL_UP },
		{ "upPressed", LUA_PANEL_UP_PRESSED },
		{ "down", LUA_PANEL_DOWN },
		{ "downPressed", LUA_PANEL_DOWN_PRESSED },
	};

	for (const auto& Field : Fields)
	{
		lua_getfield(lpLua, 2, Field.lpszName);
		// Do not retain a raw owner across a Lua __index callback.
		lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

		if (lua_istable(lpLua, -1))
		{
			LUA_PANEL_SCROLL_IMAGE* lpImage = &lpPanel->m_ScrollImages[Field.iImage];
			bool bHasSlot = lua_objlen(lpLua, -1) >= 5;
			int iFirst = bHasSlot ? 2 : 1;

			lpImage->iSlot = iSlot;

			if (bHasSlot)
			{
				lua_rawgeti(lpLua, -1, 1);
				lpImage->iSlot = static_cast<int>(lua_tointeger(lpLua, -1));
				lua_pop(lpLua, 1);
			}

			float* Values[] = { &lpImage->fU, &lpImage->fV, &lpImage->fWidth, &lpImage->fHeight };

			for (int j = 0; j < _countof(Values); j++)
			{
				lua_rawgeti(lpLua, -1, iFirst + j);
				*Values[j] = static_cast<float>(lua_tonumber(lpLua, -1));
				lua_pop(lpLua, 1);
			}
		}

		lua_pop(lpLua, 1);
	}

	return 0;
}

