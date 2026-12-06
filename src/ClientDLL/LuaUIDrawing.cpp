#include "stdafx.h"
#include "LuaUIManager.h"
#include "LuaUIScrollPanel.h"
#include "UIRender.h"
#include "UIItemRender.h"
#include "MainPatch.h"
#include "FontRenderer.h"
#include "LangExtension.h"
#include "CharacterInfo.h"
#include <new>

// Local shared lifetime for native LuaUIItem pointers (sub_10D5C8B0).
LUA_UI_ITEM_DATA::LUA_UI_ITEM_DATA()
{
	this->lpItem = NULL;
	this->lpOwner = NULL;
}

// Local alias-safe integration of original collector sub_10D5C940.
LUA_UI_ITEM_DATA::~LUA_UI_ITEM_DATA()
{
	if (this->lpOwner != NULL)
	{
		this->lpOwner->ReleaseItem(this);
	}
}

// Local lifecycle integration for sub_10D5C940/10D75AF0 before VM closure.
// At shutdown invalidate handles without querying a destroyed main interface.
void CLuaUIManager::ResetItems(bool bReleaseMain)
{
	while (this->m_Items.empty() == false)
	{
		std::shared_ptr<LUA_UI_ITEM_DATA> Item = this->m_Items.begin()->second.lock();

		this->m_Items.erase(this->m_Items.begin());

		if (Item != NULL)
		{
			BYTE* lpItem = Item->lpItem;

			Item->lpItem = NULL;
			Item->lpOwner = NULL;

			if (bReleaseMain)
			{
				gUIItemRender.ReleaseItem(lpItem);
			}
		}
	}
}

// Local shared-owner terminal release serving native sub_10D5C940.
void CLuaUIManager::ReleaseItem(LUA_UI_ITEM_DATA* lpItem)
{
	BYTE* lpMainItem = lpItem->lpItem;

	lpItem->lpItem = NULL;
	lpItem->lpOwner = NULL;
	this->m_Items.erase(lpMainItem);
	gUIItemRender.ReleaseItem(lpMainItem);
}

// S22 IGC_dump.dll sub_10D5C90F..10D5C932: typed item userdata. SDK aliases
// share ownership instead of retaining independently destructible raw pointers.
void CLuaUIManager::PushItem(lua_State* lpLua, BYTE* lpItem)
{
	if (lpItem == NULL)
	{
		lua_pushnil(lpLua);
		return;
	}

	std::shared_ptr<LUA_UI_ITEM_DATA> Item = this->m_Items[lpItem].lock();

	if (Item == NULL)
	{
		Item = std::make_shared<LUA_UI_ITEM_DATA>();
		Item->lpItem = lpItem;
		Item->lpOwner = this;
		this->m_Items[lpItem] = Item;
	}

	LUA_UI_ITEM_USERDATA* lpValue = static_cast<LUA_UI_ITEM_USERDATA*>(lua_newuserdata(lpLua, sizeof(LUA_UI_ITEM_USERDATA)));

	new (lpValue) LUA_UI_ITEM_USERDATA();
	lpValue->Item = Item;
	luaL_getmetatable(lpLua, "LuaUIItem");
	lua_setmetatable(lpLua, -2);
}

// S22 IGC_dump.dll sub_10D58F50: an explicitly collected item reads as NULL.
BYTE* CLuaUIManager::CheckItem(lua_State* lpLua, int iIndex)
{
	LUA_UI_ITEM_USERDATA* lpValue = static_cast<LUA_UI_ITEM_USERDATA*>(luaL_checkudata(lpLua, iIndex, "LuaUIItem"));

	return lpValue->Item != NULL ? lpValue->Item->lpItem : NULL;
}

// S22 IGC_dump.dll sub_10D5C8B0: category/index required, optional level0.
int CLuaUIManager::ItemCreate(lua_State* lpLua)
{
	int iLevel = lua_isnoneornil(lpLua, 3) ? 0 : static_cast<int>(lua_tointeger(lpLua, 3));
	int iIndex = static_cast<int>(luaL_checkinteger(lpLua, 2));
	int iCategory = static_cast<int>(luaL_checkinteger(lpLua, 1));
	CLuaUIManager* lpUI = CLuaUIManager::GetOwner(lpLua);

	if (lpUI == NULL || lpUI->m_lpLua == NULL)
	{
		return luaL_error(lpLua, "UI is not available in this state");
	}

	lpUI->PushItem(lpLua, gUIItemRender.CreateItemByType(iCategory, iIndex, iLevel));
	return 1;
}

// S22 IGC_dump.dll sub_10D5C940: clear once, retaining SDK double-GC safety.
int CLuaUIManager::ItemCollect(lua_State* lpLua)
{
	LUA_UI_ITEM_USERDATA* lpValue = static_cast<LUA_UI_ITEM_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaUIItem"));

	lpValue->Item.reset();
	return 0;
}

// S22 IGC_dump.dll sub_10D5C970: readonly type, level and name from main data.
int CLuaUIManager::ItemIndex(lua_State* lpLua)
{
	BYTE* lpItem = CLuaUIManager::CheckItem(lpLua, 1);
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (lpItem == NULL)
	{
		return 0;
	}

	int iType = *(int*)(lpItem + 0x10);

	if (strcmp(lpszName, "cat") == 0)
	{
		lua_pushinteger(lpLua, iType / 512);
	}
	else if (strcmp(lpszName, "index") == 0)
	{
		lua_pushinteger(lpLua, iType % 512);
	}
	else if (strcmp(lpszName, "level") == 0)
	{
		lua_pushinteger(lpLua, (*(int*)(lpItem + 0x14) >> 3) & 15);
	}
	else if (strcmp(lpszName, "name") == 0)
	{
		BYTE* lpAttributes = ((BYTE*(__cdecl*)())MAIN_ITEM_ATTRIBUTE_GET)();
		BYTE* lpInfo = ((BYTE*(__thiscall*)(BYTE*, int))MAIN_ITEM_ATTRIBUTE_FIND)(lpAttributes, iType);

		if (lpInfo == NULL)
		{
			return 0;
		}

		const char* lpszText = reinterpret_cast<const char*>(lpInfo + 0x210);
		std::string strName = CLangExtension::FromCodePage(std::string(lpszText, strnlen(lpszText, 64)));

		lua_pushlstring(lpLua, strName.data(), strName.size());
	}
	else
	{
		return 0;
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D59830: full/cropped overload with original defaults.
LUA_UI_IMAGE_ARGUMENTS CLuaUIManager::ReadImage(lua_State* lpLua, int iFirst)
{
	LUA_UI_IMAGE_ARGUMENTS Args{};

	Args.fX = static_cast<float>(lua_tonumber(lpLua, iFirst));
	Args.fY = static_cast<float>(lua_tonumber(lpLua, iFirst + 1));
	Args.fWidth = static_cast<float>(lua_tonumber(lpLua, iFirst + 2));
	Args.fHeight = static_cast<float>(lua_tonumber(lpLua, iFirst + 3));
	Args.bUV = lua_type(lpLua, iFirst + 7) > LUA_TNIL;
	iFirst += 4;

	if (Args.bUV)
	{
		Args.fU = static_cast<float>(lua_tonumber(lpLua, iFirst));
		Args.fV = static_cast<float>(lua_tonumber(lpLua, iFirst + 1));
		Args.fUWidth = static_cast<float>(lua_tonumber(lpLua, iFirst + 2));
		Args.fVHeight = static_cast<float>(lua_tonumber(lpLua, iFirst + 3));
		iFirst += 4;
	}

	Args.dwColor = lua_isnoneornil(lpLua, iFirst) ? 0xFFFFFFFF : CLuaUIManager::ReadColor(lpLua, iFirst);
	Args.dwFlags = lua_isnoneornil(lpLua, iFirst + 1) ? 0 : static_cast<DWORD>(lua_tointeger(lpLua, iFirst + 1));
	return Args;
}

// Local common split of native10D54080/10D67670: full-image UV uses the
// dimensions of the original main bitmap, not the requested output rectangle.
bool CLuaUIManager::CompleteImage(int iSlot, LUA_UI_IMAGE_ARGUMENTS* lpArgs)
{
	if (CUIRender::HasLuaImage(iSlot) == false)
	{
		return false;
	}

	if (lpArgs->bUV == false)
	{
		BYTE* lpTexture = ((tMainGetTexture)MAIN_GET_TEXTURE)((void*)MAIN_BITMAP_MANAGER, LUA_UI_FIRST_BITMAP + iSlot);

		if (lpTexture == NULL)
		{
			return false;
		}

		lpArgs->fUWidth = *(float*)(lpTexture + MAIN_TEXTURE_WIDTH);
		lpArgs->fVHeight = *(float*)(lpTexture + MAIN_TEXTURE_HEIGHT);
	}

	return true;
}

// S22 IGC_dump.dll sub_10D58F70: omitted/nil1; non-positive is an arg error.
float CLuaUIManager::ReadItemScale(lua_State* lpLua, int iIndex)
{
	float fScale = lua_isnoneornil(lpLua, iIndex) ? 1.0f : static_cast<float>(lua_tonumber(lpLua, iIndex));

	if ((fScale > 0.0f) == false)
	{
		luaL_argerror(lpLua, iIndex, "scale must be above 0");
	}

	return fScale;
}

// S22 IGC_dump.dll sub_10D614D0: global drawing only inside a render callback.
int CLuaUIManager::RenderImage(lua_State* lpLua)
{
	if (CUIRender::IsLuaRendering() == false)
	{
		CUIRender::IgnoreOutsideRender();
		return 0;
	}

	int iSlot = static_cast<int>(luaL_checkinteger(lpLua, 1));
	LUA_UI_IMAGE_ARGUMENTS Args = CLuaUIManager::ReadImage(lpLua, 2);

	if (CLuaUIManager::CompleteImage(iSlot, &Args))
	{
		CUIRender::RenderImageColored(LUA_UI_FIRST_BITMAP + iSlot, Args.fX, Args.fY, Args.fWidth, Args.fHeight, Args.fU, Args.fV, Args.fUWidth, Args.fVHeight, CUIRender::GetScale(), Args.dwColor, Args.dwFlags);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D615E0: widths/heights use UI scale; the separate
// item model scale is passed unchanged to sub_10D54A00/10D765E0.
int CLuaUIManager::RenderItem(lua_State* lpLua)
{
	if (CUIRender::IsLuaRendering() == false)
	{
		CUIRender::IgnoreOutsideRender();
		lua_pushboolean(lpLua, false);
		return 1;
	}

	float fScale = CLuaUIManager::ReadItemScale(lpLua, 7);
	bool bTooltip = lua_toboolean(lpLua, 6) != 0;
	float fX = static_cast<float>(lua_tonumber(lpLua, 2));
	float fY = static_cast<float>(lua_tonumber(lpLua, 3));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 4)) * CUIRender::GetScale();
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 5)) * CUIRender::GetScale();
	BYTE* lpItem = CLuaUIManager::CheckItem(lpLua, 1);

	lua_pushboolean(lpLua, gUIItemRender.RenderItem2D(lpItem, fX, fY, fWidth, fHeight, bTooltip, fScale));
	return 1;
}

// S22 IGC_dump.dll sub_10D616E0: UTF-8 text, bottom anchor and packed RGBA.
int CLuaUIManager::RenderText(lua_State* lpLua)
{
	if (CUIRender::IsLuaRendering() == false)
	{
		CUIRender::IgnoreOutsideRender();
		return 0;
	}

	LUA_UI_TEXT_ARGUMENTS Args = CLuaUIManager::ReadText(lpLua, 1);

	CLuaUIManager::DrawText(&Args, Args.fX, Args.fY, CUIRender::GetScale());
	return 0;
}

// Local shared parser of sub_10D616E0/10D632B0/10D5FAF0.
LUA_UI_TEXT_ARGUMENTS CLuaUIManager::ReadText(lua_State* lpLua, int iFirst)
{
	LUA_UI_TEXT_ARGUMENTS Args{};

	Args.strText = luaL_checkstring(lpLua, iFirst);
	Args.fX = static_cast<float>(lua_tonumber(lpLua, iFirst + 1));
	Args.fY = static_cast<float>(lua_tonumber(lpLua, iFirst + 2));
	Args.fWidth = static_cast<float>(lua_tonumber(lpLua, iFirst + 3));
	Args.fHeight = static_cast<float>(lua_tonumber(lpLua, iFirst + 4));
	Args.iAlign = lua_isnoneornil(lpLua, iFirst + 5) ? LUA_ALIGN_LEFT : static_cast<int>(lua_tointeger(lpLua, iFirst + 5));
	Args.dwColor = lua_isnoneornil(lpLua, iFirst + 6) ? 0xFFFFFFFF : CLuaUIManager::ReadColor(lpLua, iFirst + 6);
	Args.fFontSize = lua_isnoneornil(lpLua, iFirst + 7) ? 0.0f : static_cast<float>(lua_tonumber(lpLua, iFirst + 7));
	return Args;
}

// Local shared drawing of sub_10D616E0/10D632B0/10D67870. All use the
// verified text layout/color helpers10D574E0/10D57A60 and main font renderer.
void CLuaUIManager::DrawText(const LUA_UI_TEXT_ARGUMENTS* lpArgs, float fX, float fY, float fScale)
{
	LUA_CONTROL_TEXT_LAYOUT Layout = LuaUIControl::GetTextLayout(fX, fY, lpArgs->fWidth, lpArgs->fHeight, fScale);
	LUA_CONTROL_TEXT_COLOR Color = LuaUIControl::GetTextColor(lpArgs->dwColor);
	int iAlign = (lpArgs->iAlign == LUA_ALIGN_CENTER) ? FONT_ALIGN_CENTER : (lpArgs->iAlign == LUA_ALIGN_RIGHT) ? FONT_ALIGN_RIGHT : FONT_ALIGN_LEFT;

	gFontRenderer.RenderText(lpArgs->strText, Layout.fX, Layout.fY, Layout.fWidth, Layout.fHeight, LuaUIControl::GetFontScale(lpArgs->fFontSize), Color.fRed, Color.fGreen, Color.fBlue, Color.fAlpha, iAlign, false);
}

// S22 IGC_dump.dll sub_10D632B0: window-local text only while rendering.
int CLuaUIManager::WindowRenderText(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	LUA_UI_TEXT_ARGUMENTS Args = CLuaUIManager::ReadText(lpLua, 2);

	if (lpWindow->m_bRendering)
	{
		CLuaUIManager::DrawText(&Args, lpWindow->m_fX + Args.fX * lpWindow->m_fScale, lpWindow->m_fY + Args.fY * lpWindow->m_fScale, lpWindow->m_fScale);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D630A0: shared full/cropped image overloads.
int CLuaUIManager::WindowRenderImage(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	int iSlot = static_cast<int>(luaL_checkinteger(lpLua, 2));
	LUA_UI_IMAGE_ARGUMENTS Args = CLuaUIManager::ReadImage(lpLua, 3);

	if (lpWindow->m_bRendering && CLuaUIManager::CompleteImage(iSlot, &Args) &&
		(Args.bUV || CUIRender::HasLuaImage(iSlot)))
	{
		CUIRender::RenderImageColored(LUA_UI_FIRST_BITMAP + iSlot, lpWindow->m_fX + Args.fX * lpWindow->m_fScale, lpWindow->m_fY + Args.fY * lpWindow->m_fScale, Args.fWidth, Args.fHeight, Args.fU, Args.fV, Args.fUWidth, Args.fVHeight, lpWindow->m_fScale, Args.dwColor, Args.dwFlags);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D63180: item geometry and independent model scale.
int CLuaUIManager::WindowRenderItem(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	float fScale = CLuaUIManager::ReadItemScale(lpLua, 8);
	bool bTooltip = lua_toboolean(lpLua, 7) != 0;
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	BYTE* lpItem = CLuaUIManager::CheckItem(lpLua, 2);
	bool bHover = false;

	if (lpWindow->m_bRendering)
	{
		bHover = gUIItemRender.RenderItem2D(lpItem, lpWindow->m_fX + fX * lpWindow->m_fScale, lpWindow->m_fY + fY * lpWindow->m_fScale, fWidth * lpWindow->m_fScale, fHeight * lpWindow->m_fScale, bTooltip, fScale);
	}

	lua_pushboolean(lpLua, bHover);
	return 1;
}

// S22 IGC_dump.dll sub_10D5F7E0.
int CLuaUIManager::PanelRenderColor(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));

	lpPanel->RenderColor(static_cast<float>(lua_tonumber(lpLua, 2)), static_cast<float>(lua_tonumber(lpLua, 3)), static_cast<float>(lua_tonumber(lpLua, 4)), static_cast<float>(lua_tonumber(lpLua, 5)), CLuaUIManager::ReadColor(lpLua, 6));
	return 0;
}

// S22 IGC_dump.dll sub_10D5FAF0.
int CLuaUIManager::PanelRenderText(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	LUA_UI_TEXT_ARGUMENTS Args = CLuaUIManager::ReadText(lpLua, 2);

	lpPanel->RenderText(Args.strText.c_str(), Args.fX, Args.fY, Args.fWidth, Args.fHeight, Args.iAlign, Args.dwColor, Args.fFontSize);
	return 0;
}

// S22 IGC_dump.dll sub_10D5F8E0.
int CLuaUIManager::PanelRenderImage(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	int iSlot = static_cast<int>(luaL_checkinteger(lpLua, 2));
	LUA_UI_IMAGE_ARGUMENTS Args = CLuaUIManager::ReadImage(lpLua, 3);

	if (Args.bUV || (lpPanel->m_bRendering && CLuaUIManager::CompleteImage(iSlot, &Args)))
	{
		lpPanel->RenderImage(iSlot, Args.fX, Args.fY, Args.fWidth, Args.fHeight, Args.fU, Args.fV, Args.fUWidth, Args.fVHeight, Args.dwColor, Args.dwFlags);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D5F9C0.
int CLuaUIManager::PanelRenderItem(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	float fScale = CLuaUIManager::ReadItemScale(lpLua, 8);
	bool bTooltip = lua_toboolean(lpLua, 7) != 0;
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	BYTE* lpItem = CLuaUIManager::CheckItem(lpLua, 2);

	lua_pushboolean(lpLua, lpPanel->RenderItem(lpItem, fX, fY, fWidth, fHeight, bTooltip, fScale));
	return 1;
}

// S22 IGC_dump.dll sub_10D5E5A0/10D66DA0: last panel origin/scale,
// inclusive bounds without requiring a render callback or capture query.
int CLuaUIManager::PanelCheckHover(lua_State* lpLua)
{
	LuaUIScrollPanel* lpPanel = static_cast<LuaUIScrollPanel*>(CLuaUIManager::CheckControl(lpLua, "LuaUIScrollPanel"));
	float fX = lpPanel->m_fRenderX + static_cast<float>(lua_tonumber(lpLua, 2)) * lpPanel->m_fRenderScale;
	float fY = lpPanel->m_fRenderY + static_cast<float>(lua_tonumber(lpLua, 3)) * lpPanel->m_fRenderScale;
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 4)) * lpPanel->m_fRenderScale;
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 5)) * lpPanel->m_fRenderScale;

	float fMouseX = static_cast<float>(gCharacterInfo.m_iMouseX);
	float fMouseY = static_cast<float>(gCharacterInfo.m_iMouseY);

	lua_pushboolean(lpLua, fMouseX >= fX && fMouseX <= fX + fWidth && fMouseY >= fY && fMouseY <= fY + fHeight);
	return 1;
}
