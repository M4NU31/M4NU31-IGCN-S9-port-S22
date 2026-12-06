#include "stdafx.h"
#include "LuaUIManager.h"
#include "LuaUIButton.h"
#include "LuaUIImage.h"
#include "LuaUILabel.h"
#include "LuaUITextInput.h"
#include "LuaUIScrollPanel.h"
#include "NewUIManager.h"
#include "UIRender.h"
#include "FontRenderer.h"
#include <new>
#include <algorithm>

namespace
{
	char g_ControlPublicationKey;

	struct ControlPublication
	{
		const std::shared_ptr<LuaUIControl>* lpControl;
		const char* lpszType;
	};
}

// S22 IGC_dump.dll sub_10D59980: register UI controls and drawing APIs.
// LuaManager loads Windows/DemoWindows after this registration is complete.
void CLuaUIManager::RegisterBindings()
{
	lua_State* lpLua = this->m_lpLua;

	MULua::RegisterCommonGlobals(lpLua);

	CLuaUIManager::RegisterType(lpLua, "LuaUIWindow", CLuaUIManager::WindowIndex, CLuaUIManager::WindowNewIndex, CLuaUIManager::CollectWindow);
	CLuaUIManager::RegisterType(lpLua, "LuaUIButton", CLuaUIManager::ButtonIndex, CLuaUIManager::ButtonNewIndex, CLuaUIManager::CollectControl, CLuaUIManager::ApplyButtonText);
	CLuaUIManager::RegisterType(lpLua, "LuaUIImage", CLuaUIManager::ImageIndex, CLuaUIManager::ImageNewIndex, CLuaUIManager::CollectControl);
	CLuaUIManager::RegisterType(lpLua, "LuaUILabel", CLuaUIManager::LabelIndex, CLuaUIManager::LabelNewIndex, CLuaUIManager::CollectControl);
	CLuaUIManager::RegisterType(lpLua, "LuaUITextInput", CLuaUIManager::TextInputIndex, CLuaUIManager::TextInputNewIndex, CLuaUIManager::CollectControl);

	CLuaUIManager::RegisterType(lpLua, "LuaUIScrollPanel", CLuaUIManager::PanelIndex, CLuaUIManager::PanelNewIndex, CLuaUIManager::CollectControl);

	CLuaUIManager::RegisterType(lpLua, "LuaUIModelView", CLuaUIManager::ModelViewIndex, CLuaUIManager::ModelViewNewIndex, CLuaUIManager::CollectControl);

	luaL_newmetatable(lpLua, "LuaUIItem");
	lua_pushcfunction(lpLua, CLuaUIManager::ItemIndex);
	lua_setfield(lpLua, -2, "__index");
	lua_pushcfunction(lpLua, CLuaUIManager::ItemCollect);
	lua_setfield(lpLua, -2, "__gc");
	lua_pop(lpLua, 1);

	luaL_newmetatable(lpLua, "LuaUIGameWindow");
	lua_pushcfunction(lpLua, CLuaUIManager::GameWindowIndex);
	lua_setfield(lpLua, -2, "__index");
	lua_pushcfunction(lpLua, CLuaUIManager::GameWindowCollect);
	lua_setfield(lpLua, -2, "__gc");
	lua_pop(lpLua, 1);

	const luaL_Reg Methods[] =
	{
		{ "NewWindow", CLuaUIManager::NewWindow },
		{ "GetWindow", CLuaUIManager::FindWindow },
		{ "WindowIds", CLuaUIManager::WindowIds },
		{ "DelWindow", CLuaUIManager::DelWindow },
		{ "LoadImage", CLuaUIManager::LoadImage },
		{ "Scale", CLuaUIManager::Scale },
		{ "ScreenWidth", CLuaUIManager::ScreenWidth },
		{ "ScreenHeight", CLuaUIManager::ScreenHeight },
		{ "ScreenPixels", CLuaUIManager::ScreenPixels },
		{ "Center", CLuaUIManager::Center },
		{ "GetTickCount", CLuaUIManager::TickCount },
		{ "RenderColor", CLuaUIManager::RenderColor },
		{ "RenderText", CLuaUIManager::RenderText },
		{ "RenderImage", CLuaUIManager::RenderImage },
		{ "RenderItem", CLuaUIManager::RenderItem },
		{ "GetTextWidth", CLuaUIManager::GetTextWidth },
		{ "ShowPanel", CLuaUIManager::ShowPanel },
		{ "TogglePanel", CLuaUIManager::TogglePanel },
		{ "ToCodePage", CLuaUIManager::ToCodePage },
		{ "FromCodePage", CLuaUIManager::FromCodePage },
		{ "CodePage", CLuaUIManager::CodePage },
		{ "GetOption", CLuaUIManager::GetOption },
		{ "SetOption", CLuaUIManager::SetOption },
		{ "OpenUrl", CLuaUIManager::OpenUrl },
		{ "GameToCanvas", CLuaUIManager::GameToCanvas },
		{ "GameInvoke", CLuaUIManager::GameInvoke },
		{ "OnGameWindowRender", CLuaUIManager::OnGameWindowRender },
		{ "GameWindowNames", CLuaUIManager::GameWindowNames },
		{ NULL, NULL },
	};

	lua_newtable(lpLua);
	for (const luaL_Reg* lpMethod = Methods; lpMethod->name != NULL; ++lpMethod)
	{
		lua_CFunction lpProtected = NULL;
		if (lpMethod->func == CLuaUIManager::NewWindow)
		{
			lpProtected = CLuaUIManager::PushWindowValue;
		}
		else if (lpMethod->func == CLuaUIManager::WindowIds)
		{
			lpProtected = CLuaUIManager::PushWindowIdsTable;
		}

		lua_pushlightuserdata(lpLua, this);
		if (lpProtected != NULL)
		{
			lua_pushcfunction(lpLua, lpProtected);
		}
		lua_pushcclosure(lpLua, lpMethod->func, lpProtected != NULL ? 2 : 1);
		lua_setfield(lpLua, -2, lpMethod->name);
	}
	lua_newtable(lpLua);
	const char* PanelNames[] = { "COMMAND", "RANKING", "ADD_STATS", "ITEM_BANK", "DAILY_REWARD" };

	for (int i = 0; i < _countof(PanelNames); i++)
	{
		lua_pushinteger(lpLua, i);
		lua_setfield(lpLua, -2, PanelNames[i]);
	}

	lua_setfield(lpLua, -2, "PANEL");
	lua_pushlightuserdata(lpLua, &g_ControlPublicationKey);
	lua_pushcfunction(lpLua, CLuaUIManager::PublishControlValue);
	lua_rawset(lpLua, LUA_REGISTRYINDEX);
	lua_setglobal(lpLua, "UI");
	lua_newtable(lpLua);
	lua_pushlightuserdata(lpLua, this);
	lua_pushcclosure(lpLua, CLuaUIManager::ItemCreate, 1);
	lua_setfield(lpLua, -2, "Create");
	lua_setglobal(lpLua, "Item");

	// Native10D59D05..10D59DF8, constants10E89940/48/50/58.
	int iSize = gFontRenderer.GetSize();

	lua_pushnumber(lpLua, static_cast<int>(static_cast<double>(iSize) * 0.75 + 0.5));
	lua_setglobal(lpLua, "FontS");
	lua_pushnumber(lpLua, iSize);
	lua_setglobal(lpLua, "FontM");
	lua_pushnumber(lpLua, static_cast<int>(static_cast<double>(iSize) * 1.25 + 0.5));
	lua_setglobal(lpLua, "FontL");
	lua_pushnumber(lpLua, static_cast<int>(static_cast<double>(iSize) * 1.4 + 0.5));
	lua_setglobal(lpLua, "FontLB");
	lua_pushinteger(lpLua, LUA_ALIGN_LEFT);
	lua_setglobal(lpLua, "ALIGN_LEFT");
	lua_pushinteger(lpLua, LUA_ALIGN_RIGHT);
	lua_setglobal(lpLua, "ALIGN_RIGHT");
	lua_pushinteger(lpLua, LUA_ALIGN_CENTER);
	lua_setglobal(lpLua, "ALIGN_CENTER");
	lua_pushinteger(lpLua, 0);
	lua_setglobal(lpLua, "IMG_NORMAL");
	lua_pushinteger(lpLua, UI_BITMAP_FLAG_ADDITIVE);
	lua_setglobal(lpLua, "IMG_ADD");
	lua_pushinteger(lpLua, UI_BITMAP_FLAG_LINEAR);
	lua_setglobal(lpLua, "IMG_SMOOTH");
}

// S22 IGC_dump.dll sub_10D59980, repeated original metatable setup.
void CLuaUIManager::RegisterType(lua_State* lpLua, const char* lpszType, lua_CFunction lpIndex, lua_CFunction lpNewIndex, lua_CFunction lpCollect, lua_CFunction lpIndexHelper)
{
	luaL_newmetatable(lpLua, lpszType);
	if (lpIndexHelper == NULL)
	{
		lua_pushcfunction(lpLua, lpIndex);
	}
	else
	{
		lua_pushcfunction(lpLua, lpIndexHelper);
		lua_pushcclosure(lpLua, lpIndex, 1);
	}
	lua_setfield(lpLua, -2, "__index");
	lua_pushcfunction(lpLua, lpNewIndex);
	lua_setfield(lpLua, -2, "__newindex");
	lua_pushcfunction(lpLua, lpCollect);
	lua_setfield(lpLua, -2, "__gc");
	lua_pop(lpLua, 1);
}

// Local component access; original factories use the single global UI map.
CLuaUIManager* CLuaUIManager::GetOwner(lua_State* lpLua)
{
	return static_cast<CLuaUIManager*>(lua_touserdata(lpLua, lua_upvalueindex(1)));
}

// S22 IGC_dump.dll sub_10D58C90, Window metatable. Empty/released SDK handles
// fail before acquiring another Lua ref after the owner's cleanup. Coroutines
// share its registry; their lua_State pointer need not equal the root state.
LuaUIWindow* CLuaUIManager::CheckWindow(lua_State* lpLua)
{
	LUA_UI_WINDOW_USERDATA* lpValue = static_cast<LUA_UI_WINDOW_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaUIWindow"));

	if (lpValue->Window == NULL || lpValue->Window->m_lpLua == NULL)
	{
		luaL_error(lpLua, "closed LuaUIWindow");
		return NULL;
	}

	return lpValue->Window.get();
}

// Local typed SDK counterpart of sub_10D58C90 for the control metatables.
LuaUIControl* CLuaUIManager::CheckControl(lua_State* lpLua, const char* lpszType)
{
	LUA_UI_CONTROL_USERDATA* lpValue = static_cast<LUA_UI_CONTROL_USERDATA*>(luaL_checkudata(lpLua, 1, lpszType));

	if (lpValue->Control == NULL || lpValue->Control->m_lpLua == NULL)
	{
		luaL_error(lpLua, "closed %s", lpszType);
		return NULL;
	}

	return lpValue->Control.get();
}

// S22 IGC_dump.dll sub_10D58D40 and sub_10D60EE0: stable userdata in self64.
void CLuaUIManager::PushWindow(lua_State* lpLua, const std::shared_ptr<LuaUIWindow>& Window)
{
	if (Window == NULL || Window->m_lpLua == NULL)
	{
		lua_pushnil(lpLua);
		return;
	}

	if (Window->m_iSelfRef != LUA_NOREF && Window->m_iSelfRef != LUA_REFNIL)
	{
		CLuaUIManager::PushReference(lpLua, Window->m_iSelfRef);
		return;
	}

	LUA_UI_WINDOW_USERDATA* lpValue = static_cast<LUA_UI_WINDOW_USERDATA*>(lua_newuserdata(lpLua, sizeof(LUA_UI_WINDOW_USERDATA)));

	if (Window->m_lpLua == NULL)
	{
		lua_pop(lpLua, 1);
		lua_pushnil(lpLua);
		return;
	}

	new (lpValue) LUA_UI_WINDOW_USERDATA();
	luaL_getmetatable(lpLua, "LuaUIWindow");
	lua_setmetatable(lpLua, -2);
	lpValue->Window = Window;

	// A nested NewWindow can publish a self ref during userdata allocation.
	// Reserve history space before luaL_ref so its result can be committed directly.
	if (Window->m_iSelfRef != LUA_NOREF && Window->m_iSelfRef != LUA_REFNIL)
	{
		Window->m_SupersededSelfRefs.reserve(Window->m_SupersededSelfRefs.size() + 1);
	}
	lua_pushvalue(lpLua, -1);
	Window->SetSelfRef(luaL_ref(lpLua, LUA_REGISTRYINDEX));
}

int CLuaUIManager::PublishControlValue(lua_State* lpLua)
{
	const auto* lpPublication = static_cast<const ControlPublication*>(lua_touserdata(lpLua, 1));
	const auto& Control = *lpPublication->lpControl;
	auto* lpValue = static_cast<LUA_UI_CONTROL_USERDATA*>(lua_newuserdata(lpLua, sizeof(LUA_UI_CONTROL_USERDATA)));

	if (Control->m_lpLua == NULL)
	{
		lua_pop(lpLua, 1);
		lua_pushnil(lpLua);
		return 1;
	}

	new (lpValue) LUA_UI_CONTROL_USERDATA();
	luaL_getmetatable(lpLua, lpPublication->lpszType);
	lua_setmetatable(lpLua, -2);
	lua_pushvalue(lpLua, -1);
	int iRef = luaL_ref(lpLua, LUA_REGISTRYINDEX);

	// Until the ref succeeds, any abandoned userdata has an empty owner.
	lpValue->Control = Control;
	Control->SetSelfRef(iRef);
	return 1;
}

// S22 IGC_dump.dll sub_10D58D40 /10D62070 /10D621E0 /10D62350: self2C.
int CLuaUIManager::PushControl(lua_State* lpLua, std::shared_ptr<LuaUIControl> Control, const char* lpszType,
	std::vector<std::shared_ptr<LuaUIControl>>& Controls)
{
	if (Control->m_lpLua == NULL || Control->m_lpParent->m_lpLua == NULL)
	{
		lua_pushnil(lpLua);
		return 0;
	}

	Control->m_lpParent->TrackLuaControl(Control);
	ControlPublication Publication = { &Control, lpszType };
	lua_pushlightuserdata(lpLua, &g_ControlPublicationKey);
	lua_rawget(lpLua, LUA_REGISTRYINDEX);
	if (lua_tocfunction(lpLua, -1) != CLuaUIManager::PublishControlValue)
	{
		// Let the protected call report an unavailable publication helper.
		lua_pop(lpLua, 1);
		lua_pushnil(lpLua);
	}
	lua_pushlightuserdata(lpLua, &Publication);
	int iStatus = lua_pcall(lpLua, 1, 1, 0);

	if (iStatus != 0)
	{
		// A finalizer may already have replaced this ID with a different object.
		auto it = std::find(Controls.begin(), Controls.end(), Control);
		if (it != Controls.end())
		{
			Controls.erase(it);
		}
	}
	return iStatus;
}

// S22 IGC_dump.dll sub_10D59800: nil for both native no-reference markers.
void CLuaUIManager::PushReference(lua_State* lpLua, int iRef)
{
	if (iRef == LUA_NOREF || iRef == LUA_REFNIL)
	{
		lua_pushnil(lpLua);
	}
	else
	{
		lua_rawgeti(lpLua, LUA_REGISTRYINDEX, iRef);
	}
}

// S22 IGC_dump.dll sub_10D5A5B0: any non-nil Lua value is retained, not just
// functions. A bad callable follows the original protected callback error path.
int CLuaUIManager::NewReference(lua_State* lpLua, int iIndex)
{
	if (lua_isnoneornil(lpLua, iIndex))
	{
		return LUA_NOREF;
	}

	lua_pushvalue(lpLua, iIndex);
	return luaL_ref(lpLua, LUA_REGISTRYINDEX);
}

// S22 IGC_dump.dll sub_10D58F20: tonumber followed by unsigned32 conversion.
DWORD CLuaUIManager::ReadColor(lua_State* lpLua, int iIndex)
{
	double dColor = lua_tonumber(lpLua, iIndex);
	DWORD dwColor = 0xFFFFFFFFu;

	if (dColor > -1.0 && dColor < 4294967296.0)
	{
		dwColor = (dColor < 0.0) ? 0 : static_cast<DWORD>(dColor);
	}

	return dwColor;
}

// Local common read branches of10D5A8E0/10D5B320/10D5CB80.
bool CLuaUIManager::PushControlProperty(lua_State* lpLua, LuaUIControl* lpControl, const char* lpszName)
{
	if (strcmp(lpszName, "id") == 0)
	{
		lua_pushinteger(lpLua, lpControl->m_iId);
	}
	else if (strcmp(lpszName, "x") == 0)
	{
		lua_pushnumber(lpLua, lpControl->m_fX);
	}
	else if (strcmp(lpszName, "y") == 0)
	{
		lua_pushnumber(lpLua, lpControl->m_fY);
	}
	else if (strcmp(lpszName, "width") == 0)
	{
		lua_pushnumber(lpLua, lpControl->m_fWidth);
	}
	else if (strcmp(lpszName, "height") == 0)
	{
		lua_pushnumber(lpLua, lpControl->m_fHeight);
	}
	else if (strcmp(lpszName, "visible") == 0)
	{
		lua_pushboolean(lpLua, lpControl->m_bVisible);
	}
	else
	{
		return false;
	}

	return true;
}

// Local common write branches of10D5AD10/10D5B5F0/10D5D050.
bool CLuaUIManager::SetControlProperty(lua_State* lpLua, LuaUIControl* lpControl, const char* lpszName)
{
	if (strcmp(lpszName, "x") == 0)
	{
		lpControl->m_fX = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "y") == 0)
	{
		lpControl->m_fY = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "width") == 0)
	{
		lpControl->m_fWidth = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "height") == 0)
	{
		lpControl->m_fHeight = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "visible") == 0)
	{
		lpControl->m_bVisible = lua_toboolean(lpLua, 3) != 0;
	}
	else
	{
		return false;
	}

	return true;
}

// S22 IGC_dump.dll sub_10D58DC0, retaining the SDK double-GC correction.
int CLuaUIManager::CollectWindow(lua_State* lpLua)
{
	LUA_UI_WINDOW_USERDATA* lpValue = static_cast<LUA_UI_WINDOW_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaUIWindow"));

	lpValue->Window.reset();
	return 0;
}

// S22 IGC_dump.dll sub_10D58DC0 for the ported control metatables.
int CLuaUIManager::CollectControl(lua_State* lpLua)
{
	const char* Types[] = { "LuaUIButton", "LuaUIImage", "LuaUILabel", "LuaUITextInput", "LuaUIScrollPanel", "LuaUIModelView" };

	for (int i = 0; i < _countof(Types); i++)
	{
		LUA_UI_CONTROL_USERDATA* lpValue = static_cast<LUA_UI_CONTROL_USERDATA*>(luaL_testudata(lpLua, 1, Types[i]));

		if (lpValue != NULL)
		{
			lpValue->Control.reset();
			return 0;
		}
	}

	return luaL_argerror(lpLua, 1, "Lua UI control expected");
}

int CLuaUIManager::PushWindowValue(lua_State* lpLua)
{
	const auto* lpWindow = static_cast<const std::shared_ptr<LuaUIWindow>*>(lua_touserdata(lpLua, 1));
	CLuaUIManager::PushWindow(lpLua, *lpWindow);
	return 1;
}

// S22 IGC_dump.dll sub_10D60EE0: id is required; geometry uses tonumber.
int CLuaUIManager::NewWindow(lua_State* lpLua)
{
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 1));
	float fX = static_cast<float>(lua_tonumber(lpLua, 2));
	float fY = static_cast<float>(lua_tonumber(lpLua, 3));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 4));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 5));
	CLuaUIManager* lpUI = CLuaUIManager::GetOwner(lpLua);

	int iStatus;
	{
		std::shared_ptr<LuaUIWindow> Window = lpUI->Create(iId, fX, fY, fWidth, fHeight);
		lua_pushvalue(lpLua, lua_upvalueindex(2));
		lua_pushlightuserdata(lpLua, &Window);
		iStatus = lua_pcall(lpLua, 1, 1, 0);
	}

	if (iStatus != 0)
	{
		return lua_error(lpLua);
	}
	return 1;
}

// S22 IGC_dump.dll sub_10D60E00: lookup returns the same self userdata or nil.
int CLuaUIManager::FindWindow(lua_State* lpLua)
{
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 1));
	CLuaUIManager* lpUI = CLuaUIManager::GetOwner(lpLua);

	std::shared_ptr<LuaUIWindow> Window = lpUI->GetWindow(iId);
	CLuaUIManager::PushReference(lpLua, Window != NULL ? Window->m_iSelfRef : LUA_NOREF);
	return 1;
}

int CLuaUIManager::PushWindowIdsTable(lua_State* lpLua)
{
	const auto* lpIds = static_cast<const std::vector<int>*>(lua_touserdata(lpLua, 1));
	lua_createtable(lpLua, static_cast<int>(lpIds->size()), 0);

	int iIndex = 1;
	for (int iId : *lpIds)
	{
		lua_pushinteger(lpLua, iId);
		lua_rawseti(lpLua, -2, iIndex++);
	}
	return 1;
}

// S22 IGC_dump.dll sub_10D61FC0 ->10D562D0: sorted map IDs, Lua indexes1..N.
int CLuaUIManager::WindowIds(lua_State* lpLua)
{
	CLuaUIManager* lpUI = CLuaUIManager::GetOwner(lpLua);
	int iStatus;
	{
		// Capture keys before creating the Lua table, which can run finalizers.
		std::vector<int> Ids;
		Ids.reserve(lpUI->m_Windows.size());
		for (const auto& Entry : lpUI->m_Windows)
		{
			Ids.push_back(Entry.first);
		}

		lua_pushvalue(lpLua, lua_upvalueindex(2));
		lua_pushlightuserdata(lpLua, &Ids);
		iStatus = lua_pcall(lpLua, 1, 1, 0);
	}

	if (iStatus != 0)
	{
		return lua_error(lpLua);
	}
	return 1;
}

// S22 IGC_dump.dll sub_10D605E0 ->10D541E0.
int CLuaUIManager::DelWindow(lua_State* lpLua)
{
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 1));
	CLuaUIManager* lpUI = CLuaUIManager::GetOwner(lpLua);

	lpUI->DeleteWindow(iId);
	return 0;
}

// S22 IGC_dump.dll sub_10D60E90 ->10D73390; original relative-path loader.
int CLuaUIManager::LoadImage(lua_State* lpLua)
{
	int iSlot = static_cast<int>(luaL_checkinteger(lpLua, 1));
	const char* lpszPath = luaL_checkstring(lpLua, 2);

	lua_pushboolean(lpLua, CUIRender::LoadLuaImage(iSlot, lpszPath));
	return 1;
}

// S22 IGC_dump.dll sub_10D619F0.
int CLuaUIManager::Scale(lua_State* lpLua)
{
	lua_pushnumber(lpLua, CUIRender::GetScale());
	return 1;
}

// S22 IGC_dump.dll sub_10D61A90, constant10E89968.
int CLuaUIManager::ScreenWidth(lua_State* lpLua)
{
	lua_pushnumber(lpLua, UI_SCREEN_WIDTH);
	return 1;
}

// S22 IGC_dump.dll sub_10D61A10, constant10E89960.
int CLuaUIManager::ScreenHeight(lua_State* lpLua)
{
	lua_pushnumber(lpLua, UI_SCREEN_HEIGHT);
	return 1;
}

// S22 IGC_dump.dll sub_10D61A40: two numbers, physical window dimensions.
int CLuaUIManager::ScreenPixels(lua_State* lpLua)
{
	lua_pushnumber(lpLua, *(int*)MAIN_WINDOW_WIDTH);
	lua_pushnumber(lpLua, *(int*)MAIN_WINDOW_HEIGHT);
	return 2;
}

// S22 IGC_dump.dll sub_10D60520 ->10DA42F0: current fixed Lua UI scale.
int CLuaUIManager::Center(lua_State* lpLua)
{
	float fPosition[2]{};
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 1));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 2));

	CUIRender::CenterPosition(fPosition, fWidth, fHeight, CUIRender::GetScale());
	lua_pushnumber(lpLua, fPosition[0]);
	lua_pushnumber(lpLua, fPosition[1]);
	return 2;
}

// S22 IGC_dump.dll sub_10D60DD0: monotonic milliseconds converted to Lua number.
int CLuaUIManager::TickCount(lua_State* lpLua)
{
	lua_pushnumber(lpLua, static_cast<lua_Number>(GetTickCount64()));
	return 1;
}

// S22 IGC_dump.dll sub_10D61410: draw only inside the native Lua render context.
int CLuaUIManager::RenderColor(lua_State* lpLua)
{
	if (CUIRender::IsLuaRendering() == false)
	{
		CUIRender::IgnoreOutsideRender();
		return 0;
	}

	float fX = static_cast<float>(lua_tonumber(lpLua, 1));
	float fY = static_cast<float>(lua_tonumber(lpLua, 2));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 3));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 4));
	DWORD dwColor = CLuaUIManager::ReadColor(lpLua, 5);

	CUIRender::RenderColorQuad(fX, fY, fWidth, fHeight, dwColor, CUIRender::GetScale());
	return 0;
}

// S22 IGC_dump.dll sub_10D63C10, window properties and implemented controls.
// ScrollPanel/ModelView and shared drawing are now registered as real controls.
int CLuaUIManager::WindowIndex(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (strcmp(lpszName, "id") == 0)
	{
		lua_pushinteger(lpLua, lpWindow->m_iId);
	}
	else if (strcmp(lpszName, "x") == 0)
	{
		lua_pushnumber(lpLua, lpWindow->m_fX);
	}
	else if (strcmp(lpszName, "y") == 0)
	{
		lua_pushnumber(lpLua, lpWindow->m_fY);
	}
	else if (strcmp(lpszName, "width") == 0)
	{
		lua_pushnumber(lpLua, lpWindow->m_fWidth);
	}
	else if (strcmp(lpszName, "height") == 0)
	{
		lua_pushnumber(lpLua, lpWindow->m_fHeight);
	}
	else if (strcmp(lpszName, "scale") == 0)
	{
		lua_pushnumber(lpLua, lpWindow->m_fScale);
	}
	else if (strcmp(lpszName, "depth") == 0)
	{
		lua_pushinteger(lpLua, lpWindow->m_iZOrder);
	}
	else if (strcmp(lpszName, "mode") == 0)
	{
		lua_pushstring(lpLua, lpWindow->m_bTopMost ? "overlay" : lpWindow->m_iLayer == 0 ? "hud" : "window");
	}
	else if (strcmp(lpszName, "clickThrough") == 0)
	{
		lua_pushboolean(lpLua, lpWindow->m_bNoMouse);
	}
	else if (strcmp(lpszName, "visible") == 0)
	{
		lua_pushboolean(lpLua, lpWindow->IsVisible());
	}
	else if (strcmp(lpszName, "openParam") == 0)
	{
		lua_pushinteger(lpLua, static_cast<int>(lpWindow->m_dwOpenParam));
	}
	else if (strcmp(lpszName, "hover") == 0)
	{
		lua_pushboolean(lpLua, lpWindow->CheckHover());
	}
	else if (strcmp(lpszName, "dragging") == 0)
	{
		lua_pushboolean(lpLua, lpWindow->IsDragging());
	}
	else if (strcmp(lpszName, "wheel") == 0)
	{
		lua_pushinteger(lpLua, lpWindow->m_iWheel);
	}
	else if (strcmp(lpszName, "scrollOffset") == 0)
	{
		lua_pushnumber(lpLua, lpWindow->m_fScrollOffset);
	}
	else if (strcmp(lpszName, "scrollMax") == 0)
	{
		lua_pushnumber(lpLua, lpWindow->GetScrollMax());
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		CLuaUIManager::PushReference(lpLua, lpWindow->m_iRenderRef);
	}
	else if (strcmp(lpszName, "update") == 0)
	{
		CLuaUIManager::PushReference(lpLua, lpWindow->m_iUpdateRef);
	}
	else
	{
		const luaL_Reg Methods[] =
		{
			{ "setDragArea", CLuaUIManager::WindowDragArea },
			{ "bringToFront", CLuaUIManager::WindowBringToFront },
			{ "setModal", CLuaUIManager::WindowSetModal },
			{ "checkHover", CLuaUIManager::WindowCheckHover },
			{ "renderColor", CLuaUIManager::WindowRenderColor },
			{ "renderText", CLuaUIManager::WindowRenderText },
			{ "renderImage", CLuaUIManager::WindowRenderImage },
			{ "renderItem", CLuaUIManager::WindowRenderItem },
			{ "addButton", CLuaUIManager::WindowAddButton },
			{ "addLabel", CLuaUIManager::WindowAddLabel },
			{ "addImage", CLuaUIManager::WindowAddImage },
			{ "addTextInput", CLuaUIManager::WindowAddTextInput },
			{ "addScrollPanel", CLuaUIManager::WindowAddScrollPanel },
			{ "addModelView", CLuaUIManager::WindowAddModelView },
			{ "getButton", CLuaUIManager::WindowGetButton },
			{ "getLabel", CLuaUIManager::WindowGetLabel },
			{ "getTextInput", CLuaUIManager::WindowGetTextInput },
			{ "getScrollPanel", CLuaUIManager::WindowGetScrollPanel },
			{ "delControl", CLuaUIManager::WindowDelControl },
			{ "setScroll", CLuaUIManager::WindowSetScroll },
			{ "setContentHeight", CLuaUIManager::WindowSetContentHeight },
			{ "setScrollbar", CLuaUIManager::WindowSetScrollbar },
			{ "setScrollbarMargin", CLuaUIManager::WindowSetScrollbarMargin },
			{ "setScrollbarAutoHide", CLuaUIManager::WindowSetScrollbarAutoHide },
			{ "setScrollbarAlwaysVisible", CLuaUIManager::WindowSetScrollbarAlwaysVisible },
			{ "setContentClipRight", CLuaUIManager::WindowSetContentClipRight },
			{ "setAttach", CLuaUIManager::WindowSetAttach },
			{ "getAttach", CLuaUIManager::WindowGetAttach },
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

// S22 IGC_dump.dll sub_10D649C0: no scale/ID/scrollOffset assignment.
int CLuaUIManager::WindowNewIndex(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (strcmp(lpszName, "x") == 0)
	{
		lpWindow->m_fX = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "y") == 0)
	{
		lpWindow->m_fY = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "width") == 0)
	{
		lpWindow->m_fWidth = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "height") == 0)
	{
		lpWindow->m_fHeight = static_cast<float>(lua_tonumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "depth") == 0)
	{
		lpWindow->m_iZOrder = static_cast<int>(luaL_checkinteger(lpLua, 3));
		lpWindow->m_bFront = true;
		gNewUIManager.m_bSort = true;
	}
	else if (strcmp(lpszName, "dim") == 0)
	{
		int iDim = static_cast<int>(luaL_checkinteger(lpLua, 3));

		lpWindow->m_iDimPercent = (std::max)(0, (std::min)(100, iDim));
	}
	else if (strcmp(lpszName, "dimClickThrough") == 0)
	{
		lpWindow->m_bDimClickThrough = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "mode") == 0)
	{
		const char* lpszMode = luaL_checkstring(lpLua, 3);

		if (strcmp(lpszMode, "window") == 0)
		{
			lpWindow->m_iLayer = 1;
			lpWindow->m_bTopMost = false;
		}
		else if (strcmp(lpszMode, "hud") == 0 || strcmp(lpszMode, "overlay") == 0)
		{
			lpWindow->m_iLayer = 0;
			lpWindow->m_bTopMost = strcmp(lpszMode, "overlay") == 0;
		}
		else
		{
			return luaL_error(lpLua, "window.mode: expected 'hud', 'overlay' or 'window', got '%s'", lpszMode);
		}

		gNewUIManager.m_bSort = true;
	}
	else if (strcmp(lpszName, "clickThrough") == 0)
	{
		lpWindow->m_bNoMouse = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "visible") == 0)
	{
		lpWindow->SetVisible(lua_toboolean(lpLua, 3) != 0);
	}
	else if (strcmp(lpszName, "openParam") == 0)
	{
		lpWindow->m_dwOpenParam = static_cast<DWORD>(luaL_checkinteger(lpLua, 3));
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		lpWindow->SetRenderRef(LUA_NOREF);
		lpWindow->SetRenderRef(CLuaUIManager::NewReference(lpLua, 3));
	}
	else if (strcmp(lpszName, "update") == 0)
	{
		lpWindow->SetUpdateRef(LUA_NOREF);
		lpWindow->SetUpdateRef(CLuaUIManager::NewReference(lpLua, 3));
	}
	else
	{
		return luaL_error(lpLua, "LuaUIWindow: cannot set '%s'", lpszName);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D62070 ->10D530F0 -> userdata/self2C.
int CLuaUIManager::WindowAddButton(lua_State* lpLua)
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
		iStatus = CLuaUIManager::PushControl(lpLua, Window->AddButton(iId, fX, fY, fWidth, fHeight), "LuaUIButton", Window->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}

// S22 IGC_dump.dll sub_10D621E0 ->10D53240 -> userdata/self2C.
int CLuaUIManager::WindowAddImage(lua_State* lpLua)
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
		iStatus = CLuaUIManager::PushControl(lpLua, Window->AddImage(iId, fX, fY, fWidth, fHeight), "LuaUIImage", Window->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}

// S22 IGC_dump.dll sub_10D62350 ->10D53390 -> userdata/self2C.
int CLuaUIManager::WindowAddLabel(lua_State* lpLua)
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
		iStatus = CLuaUIManager::PushControl(lpLua, Window->AddLabel(iId, fX, fY, fWidth, fHeight), "LuaUILabel", Window->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}

// S22 IGC_dump.dll sub_10D62BE0 ->10D54440/10D527F0: typed cached userdata.
int CLuaUIManager::WindowGetButton(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	std::shared_ptr<LuaUIControl> Control = lpWindow->GetControl(iId);
	LuaUIButton* lpButton = dynamic_cast<LuaUIButton*>(Control.get());

	CLuaUIManager::PushReference(lpLua, (lpButton != NULL) ? lpButton->m_iSelfRef : LUA_NOREF);
	return 1;
}

// S22 IGC_dump.dll sub_10D62CD0 ->10D544F0/10D52870.
int CLuaUIManager::WindowGetLabel(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	std::shared_ptr<LuaUIControl> Control = lpWindow->GetControl(iId);
	LuaUILabel* lpLabel = dynamic_cast<LuaUILabel*>(Control.get());

	CLuaUIManager::PushReference(lpLua, (lpLabel != NULL) ? lpLabel->m_iSelfRef : LUA_NOREF);
	return 1;
}

// S22 IGC_dump.dll sub_10D62AB0.
int CLuaUIManager::WindowDelControl(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));

	lpWindow->DeleteControl(iId);
	return 0;
}

// S22 IGC_dump.dll sub_10D63620.
int CLuaUIManager::WindowDragArea(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);

	lpWindow->SetDragArea(static_cast<float>(lua_tonumber(lpLua, 2)), static_cast<float>(lua_tonumber(lpLua, 3)), static_cast<float>(lua_tonumber(lpLua, 4)), static_cast<float>(lua_tonumber(lpLua, 5)));
	return 0;
}

// S22 IGC_dump.dll sub_10D62920.
int CLuaUIManager::WindowBringToFront(lua_State* lpLua)
{
	CLuaUIManager::CheckWindow(lpLua)->BringToFront();
	return 0;
}

// S22 IGC_dump.dll sub_10D63710: host focus/modal owner, distinct from dim.
int CLuaUIManager::WindowSetModal(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	bool bModal = lua_toboolean(lpLua, 2) != 0;

	gNewUIManager.SetFocusWindow(bModal ? lpWindow->shared_from_this() : std::shared_ptr<CNewUIObj>());
	return 0;
}

// S22 IGC_dump.dll sub_10D629B0: raw relative rectangle, no visible filter.
int CLuaUIManager::WindowCheckHover(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);

	lua_pushboolean(lpLua, lpWindow->CheckHover(static_cast<float>(lua_tonumber(lpLua, 2)), static_cast<float>(lua_tonumber(lpLua, 3)), static_cast<float>(lua_tonumber(lpLua, 4)), static_cast<float>(lua_tonumber(lpLua, 5))));
	return 1;
}

// S22 IGC_dump.dll sub_10D63870.
int CLuaUIManager::WindowSetScroll(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);

	lpWindow->SetScroll(static_cast<float>(lua_tonumber(lpLua, 2)), static_cast<float>(lua_tonumber(lpLua, 3)));
	return 0;
}

// S22 IGC_dump.dll sub_10D635C0: assignment without immediate clamp.
int CLuaUIManager::WindowSetContentHeight(lua_State* lpLua)
{
	CLuaUIManager::CheckWindow(lpLua)->m_fContentHeight = static_cast<float>(lua_tonumber(lpLua, 2));
	return 0;
}

// S22 IGC_dump.dll sub_10D63930: missing/nil width0 preserves existing width.
int CLuaUIManager::WindowSetScrollbar(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	bool bEnabled = lua_toboolean(lpLua, 2) != 0;
	float fWidth = lua_isnoneornil(lpLua, 3) ? 0.0f : static_cast<float>(lua_tonumber(lpLua, 3));

	lpWindow->SetScrollbar(bEnabled, fWidth);
	return 0;
}

// S22 IGC_dump.dll sub_10D63AE0: optional margins default-1 (preserve).
int CLuaUIManager::WindowSetScrollbarMargin(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	float fRight = lua_isnoneornil(lpLua, 2) ? -1.0f : static_cast<float>(lua_tonumber(lpLua, 2));
	float fTop = lua_isnoneornil(lpLua, 3) ? -1.0f : static_cast<float>(lua_tonumber(lpLua, 3));
	float fBottom = lua_isnoneornil(lpLua, 4) ? -1.0f : static_cast<float>(lua_tonumber(lpLua, 4));

	lpWindow->SetScrollbarMargin(fRight, fTop, fBottom);
	return 0;
}

// S22 IGC_dump.dll sub_10D63A70.
int CLuaUIManager::WindowSetScrollbarAutoHide(lua_State* lpLua)
{
	CLuaUIManager::CheckWindow(lpLua)->m_bScrollbarAutoHide = lua_toboolean(lpLua, 2) != 0;
	return 0;
}

// S22 IGC_dump.dll sub_10D63A00.
int CLuaUIManager::WindowSetScrollbarAlwaysVisible(lua_State* lpLua)
{
	CLuaUIManager::CheckWindow(lpLua)->m_bScrollbarAlwaysVisible = lua_toboolean(lpLua, 2) != 0;
	return 0;
}

// S22 IGC_dump.dll sub_10D63550.
int CLuaUIManager::WindowSetContentClipRight(lua_State* lpLua)
{
	CLuaUIManager::CheckWindow(lpLua)->m_bContentClipRight = lua_toboolean(lpLua, 2) != 0;
	return 0;
}

// S22 IGC_dump.dll sub_10D634A0: arbitrary attached value, including nil.
int CLuaUIManager::WindowSetAttach(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);

	lpWindow->SetAttachRef(LUA_NOREF);
	if (!lua_isnoneornil(lpLua, 2))
	{
		lua_pushvalue(lpLua, 2);
		lpWindow->SetAttachRef(luaL_ref(lpLua, LUA_REGISTRYINDEX));
	}
	return 0;
}

// S22 IGC_dump.dll sub_10D62B50.
int CLuaUIManager::WindowGetAttach(lua_State* lpLua)
{
	CLuaUIManager::PushReference(lpLua, CLuaUIManager::CheckWindow(lpLua)->m_iAttachRef);
	return 1;
}

// S22 IGC_dump.dll sub_10D62FA0 ->10D55220: relative rectangle, window scale.
int CLuaUIManager::WindowRenderColor(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	float fX = static_cast<float>(lua_tonumber(lpLua, 2));
	float fY = static_cast<float>(lua_tonumber(lpLua, 3));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 4));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 5));
	DWORD dwColor = CLuaUIManager::ReadColor(lpLua, 6);

	if (lpWindow->m_bRendering)
	{
		CUIRender::RenderColorQuad(lpWindow->m_fX + fX * lpWindow->m_fScale, lpWindow->m_fY + fY * lpWindow->m_fScale, fWidth, fHeight, dwColor, lpWindow->m_fScale);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D5A8E0.
int CLuaUIManager::ButtonIndex(lua_State* lpLua)
{
	LuaUIButton* lpButton = static_cast<LuaUIButton*>(CLuaUIManager::CheckControl(lpLua, "LuaUIButton"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::PushControlProperty(lpLua, lpButton, lpszName))
	{
		return 1;
	}

	if (strcmp(lpszName, "hover") == 0)
	{
		lua_pushboolean(lpLua, lpButton->m_bHover);
	}
	else if (strcmp(lpszName, "state") == 0)
	{
		lua_pushinteger(lpLua, lpButton->m_iState);
	}
	else if (strcmp(lpszName, "click") == 0)
	{
		CLuaUIManager::PushReference(lpLua, lpButton->m_iClickRef);
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		CLuaUIManager::PushReference(lpLua, lpButton->m_iRenderRef);
	}
	else if (strcmp(lpszName, "faceColor") == 0)
	{
		lua_pushinteger(lpLua, static_cast<int>(lpButton->m_dwFaceColor));
	}
	else if (strcmp(lpszName, "setImage") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::ButtonSetImage);
	}
	else if (strcmp(lpszName, "setText") == 0)
	{
		lua_pushvalue(lpLua, lua_upvalueindex(1));
		lua_pushcclosure(lpLua, CLuaUIManager::ButtonSetText, 1);
	}
	else
	{
		lua_pushnil(lpLua);
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D5AD10.
int CLuaUIManager::ButtonNewIndex(lua_State* lpLua)
{
	LuaUIButton* lpButton = static_cast<LuaUIButton*>(CLuaUIManager::CheckControl(lpLua, "LuaUIButton"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::SetControlProperty(lpLua, lpButton, lpszName))
	{
		return 0;
	}

	if (strcmp(lpszName, "click") == 0)
	{
		lpButton->SetClickRef(LUA_NOREF);
		lpButton->SetClickRef(CLuaUIManager::NewReference(lpLua, 3));
	}
	else if (strcmp(lpszName, "render") == 0)
	{
		lpButton->SetRenderRef(LUA_NOREF);
		lpButton->SetRenderRef(CLuaUIManager::NewReference(lpLua, 3));
	}
	else if (strcmp(lpszName, "faceColor") == 0)
	{
		lpButton->m_dwFaceColor = CLuaUIManager::ReadColor(lpLua, 3);
	}
	else
	{
		return luaL_error(lpLua, "LuaUIButton: cannot set '%s'", lpszName);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D5A670 ->10D58750: state and slot required integers.
int CLuaUIManager::ButtonSetImage(lua_State* lpLua)
{
	LuaUIButton* lpButton = static_cast<LuaUIButton*>(CLuaUIManager::CheckControl(lpLua, "LuaUIButton"));
	int iState = static_cast<int>(luaL_checkinteger(lpLua, 2));
	int iSlot = static_cast<int>(luaL_checkinteger(lpLua, 3));
	float fU = static_cast<float>(lua_tonumber(lpLua, 4));
	float fV = static_cast<float>(lua_tonumber(lpLua, 5));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 6));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 7));

	lpButton->SetImage(iState, iSlot, fU, fV, fWidth, fHeight);
	return 0;
}

int CLuaUIManager::ApplyButtonText(lua_State* lpLua)
{
	LuaUIButton* lpButton = static_cast<LuaUIButton*>(lua_touserdata(lpLua, 1));
	const char* lpszText = luaL_checkstring(lpLua, 2);
	DWORD dwColor = lua_isnoneornil(lpLua, 3) ? 0xFFFFFFFF : CLuaUIManager::ReadColor(lpLua, 3);
	float fSize = lua_isnoneornil(lpLua, 4) ? 0.0f : static_cast<float>(lua_tonumber(lpLua, 4));

	lpButton->SetText(lpszText, dwColor, fSize);
	return 0;
}

// S22 IGC_dump.dll sub_10D5A770 ->10D587F0: optional color white, size0.
int CLuaUIManager::ButtonSetText(lua_State* lpLua)
{
	CLuaUIManager::CheckControl(lpLua, "LuaUIButton");
	if (!lua_isstring(lpLua, 2))
	{
		// Keep the argument error in the public binding's frame.
		luaL_checkstring(lpLua, 2);
		return 0;
	}

	// Pad missing optional arguments before pushing the helper and its arguments.
	if (lua_gettop(lpLua) < 4)
	{
		lua_settop(lpLua, 4);
	}

	auto* lpValue = static_cast<LUA_UI_CONTROL_USERDATA*>(lua_touserdata(lpLua, 1));
	int iStatus;
	{
		// Number-to-string conversion can run a Lua finalizer.
		std::shared_ptr<LuaUIControl> Button = lpValue->Control;
		lua_pushvalue(lpLua, lua_upvalueindex(1));
		lua_pushlightuserdata(lpLua, static_cast<LuaUIButton*>(Button.get()));
		lua_pushvalue(lpLua, 2);
		lua_pushvalue(lpLua, 3);
		lua_pushvalue(lpLua, 4);
		iStatus = lua_pcall(lpLua, 4, 0, 0);
	}

	if (iStatus != 0)
	{
		return lua_error(lpLua);
	}
	return 0;
}

// S22 IGC_dump.dll sub_10D5B320: slot is read-only; setImage owns its update.
int CLuaUIManager::ImageIndex(lua_State* lpLua)
{
	LuaUIImage* lpImage = static_cast<LuaUIImage*>(CLuaUIManager::CheckControl(lpLua, "LuaUIImage"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::PushControlProperty(lpLua, lpImage, lpszName))
	{
		return 1;
	}

	if (strcmp(lpszName, "slot") == 0)
	{
		lua_pushinteger(lpLua, lpImage->m_iSlot);
	}
	else if (strcmp(lpszName, "setImage") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::ImageSetImage);
	}
	else
	{
		lua_pushnil(lpLua);
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D5B5F0.
int CLuaUIManager::ImageNewIndex(lua_State* lpLua)
{
	LuaUIImage* lpImage = static_cast<LuaUIImage*>(CLuaUIManager::CheckControl(lpLua, "LuaUIImage"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::SetControlProperty(lpLua, lpImage, lpszName) == false)
	{
		return luaL_error(lpLua, "LuaUIImage: cannot set '%s'", lpszName);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D5B7E0 ->10D587B0.
int CLuaUIManager::ImageSetImage(lua_State* lpLua)
{
	LuaUIImage* lpImage = static_cast<LuaUIImage*>(CLuaUIManager::CheckControl(lpLua, "LuaUIImage"));
	int iSlot = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fU = static_cast<float>(lua_tonumber(lpLua, 3));
	float fV = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));

	lpImage->SetImage(iSlot, fU, fV, fWidth, fHeight);
	return 0;
}

// S22 IGC_dump.dll sub_10D5CB80: color is settable but not readable here.
int CLuaUIManager::LabelIndex(lua_State* lpLua)
{
	LuaUILabel* lpLabel = static_cast<LuaUILabel*>(CLuaUIManager::CheckControl(lpLua, "LuaUILabel"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::PushControlProperty(lpLua, lpLabel, lpszName))
	{
		return 1;
	}

	if (strcmp(lpszName, "text") == 0)
	{
		lua_pushlstring(lpLua, lpLabel->m_strText.data(), lpLabel->m_strText.size());
	}
	else if (strcmp(lpszName, "fontSize") == 0)
	{
		lua_pushnumber(lpLua, lpLabel->m_fFontSize);
	}
	else if (strcmp(lpszName, "slide") == 0)
	{
		lua_pushboolean(lpLua, lpLabel->m_bSlide);
	}
	else if (strcmp(lpszName, "bold") == 0)
	{
		lua_pushboolean(lpLua, lpLabel->m_bBold);
	}
	else if (strcmp(lpszName, "setColor") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::LabelSetColor);
	}
	else if (strcmp(lpszName, "setAlign") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::LabelSetAlign);
	}
	else if (strcmp(lpszName, "setFontSize") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::LabelSetFontSize);
	}
	else if (strcmp(lpszName, "setSlide") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::LabelSetSlide);
	}
	else
	{
		lua_pushnil(lpLua);
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D5D050.
int CLuaUIManager::LabelNewIndex(lua_State* lpLua)
{
	LuaUILabel* lpLabel = static_cast<LuaUILabel*>(CLuaUIManager::CheckControl(lpLua, "LuaUILabel"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::SetControlProperty(lpLua, lpLabel, lpszName))
	{
		return 0;
	}

	if (strcmp(lpszName, "text") == 0)
	{
		lpLabel->m_strText = luaL_checkstring(lpLua, 3);
	}
	else if (strcmp(lpszName, "color") == 0)
	{
		lpLabel->m_dwColor = CLuaUIManager::ReadColor(lpLua, 3);
	}
	else if (strcmp(lpszName, "slide") == 0)
	{
		lpLabel->m_bSlide = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "bold") == 0)
	{
		lpLabel->m_bBold = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "fontSize") == 0)
	{
		lpLabel->m_fFontSize = static_cast<float>(luaL_checknumber(lpLua, 3));
	}
	else
	{
		return luaL_error(lpLua, "LuaUILabel: cannot set '%s'", lpszName);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D5D480.
int CLuaUIManager::LabelSetColor(lua_State* lpLua)
{
	LuaUILabel* lpLabel = static_cast<LuaUILabel*>(CLuaUIManager::CheckControl(lpLua, "LuaUILabel"));

	lpLabel->m_dwColor = CLuaUIManager::ReadColor(lpLua, 2);
	return 0;
}

// S22 IGC_dump.dll sub_10D5D420.
int CLuaUIManager::LabelSetAlign(lua_State* lpLua)
{
	LuaUILabel* lpLabel = static_cast<LuaUILabel*>(CLuaUIManager::CheckControl(lpLua, "LuaUILabel"));

	lpLabel->m_iAlign = static_cast<int>(luaL_checkinteger(lpLua, 2));
	return 0;
}

// S22 IGC_dump.dll sub_10D5D4E0.
int CLuaUIManager::LabelSetFontSize(lua_State* lpLua)
{
	LuaUILabel* lpLabel = static_cast<LuaUILabel*>(CLuaUIManager::CheckControl(lpLua, "LuaUILabel"));

	lpLabel->m_fFontSize = static_cast<float>(luaL_checknumber(lpLua, 2));
	return 0;
}

// S22 IGC_dump.dll sub_10D5D540.
int CLuaUIManager::LabelSetSlide(lua_State* lpLua)
{
	LuaUILabel* lpLabel = static_cast<LuaUILabel*>(CLuaUIManager::CheckControl(lpLua, "LuaUILabel"));

	lpLabel->m_bSlide = lua_toboolean(lpLua, 2) != 0;
	return 0;
}

// S22 IGC_dump.dll sub_10D627A0 -> sub_10D53780. Max chars is a required
// integer in the Lua call; the C++ constructor supplies32 when its value<=0.
int CLuaUIManager::WindowAddTextInput(lua_State* lpLua)
{
	CLuaUIManager::CheckWindow(lpLua);
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	float fX = static_cast<float>(lua_tonumber(lpLua, 3));
	float fY = static_cast<float>(lua_tonumber(lpLua, 4));
	float fWidth = static_cast<float>(lua_tonumber(lpLua, 5));
	float fHeight = static_cast<float>(lua_tonumber(lpLua, 6));
	int iMaxChars = static_cast<int>(luaL_checkinteger(lpLua, 7));

	int iStatus;
	{
		const auto* lpValue = static_cast<const LUA_UI_WINDOW_USERDATA*>(lua_touserdata(lpLua, 1));
		std::shared_ptr<LuaUIWindow> Window = lpValue->Window;
		iStatus = CLuaUIManager::PushControl(lpLua, Window->AddTextInput(iId, fX, fY, fWidth, fHeight, iMaxChars), "LuaUITextInput", Window->m_Controls);
	}
	return iStatus == 0 ? 1 : lua_error(lpLua);
}

// S22 IGC_dump.dll sub_10D62EB0 -> sub_10D546E0: typed cached userdata.
int CLuaUIManager::WindowGetTextInput(lua_State* lpLua)
{
	LuaUIWindow* lpWindow = CLuaUIManager::CheckWindow(lpLua);
	int iId = static_cast<int>(luaL_checkinteger(lpLua, 2));
	std::shared_ptr<LuaUIControl> Control = lpWindow->GetControl(iId);
	LuaUITextInput* lpInput = dynamic_cast<LuaUITextInput*>(Control.get());

	CLuaUIManager::PushReference(lpLua, (lpInput != NULL) ? lpInput->m_iSelfRef : LUA_NOREF);
	return 1;
}

// S22 IGC_dump.dll sub_10D5BAE0: geometry/text/focus, byte-count/code-page
// views, onEnter and three drawing setters. Remaining setters are write-only.
int CLuaUIManager::TextInputIndex(lua_State* lpLua)
{
	LuaUITextInput* lpInput = static_cast<LuaUITextInput*>(CLuaUIManager::CheckControl(lpLua, "LuaUITextInput"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::PushControlProperty(lpLua, lpInput, lpszName))
	{
		return 1;
	}

	if (strcmp(lpszName, "text") == 0)
	{
		lua_pushlstring(lpLua, lpInput->m_strText.data(), lpInput->m_strText.size());
	}
	else if (strcmp(lpszName, "focus") == 0)
	{
		lua_pushboolean(lpLua, lpInput->m_bFocus);
	}
	else if (strcmp(lpszName, "numeric") == 0)
	{
		lua_pushboolean(lpLua, lpInput->m_bNumeric);
	}
	else if (strcmp(lpszName, "allow") == 0)
	{
		lua_pushstring(lpLua, lpInput->m_strAllow.c_str());
	}
	else if (strcmp(lpszName, "placeholder") == 0)
	{
		lua_pushstring(lpLua, lpInput->m_strPlaceholder.c_str());
	}
	else if (strcmp(lpszName, "ime") == 0)
	{
		lua_pushboolean(lpLua, lpInput->m_bUseIME);
	}
	else if (strcmp(lpszName, "maxBytes") == 0)
	{
		lua_pushinteger(lpLua, lpInput->m_iMaxBytes);
	}
	else if (strcmp(lpszName, "bytesUsed") == 0)
	{
		lua_pushinteger(lpLua, lpInput->GetBytesUsed());
	}
	else if (strcmp(lpszName, "textCodePage") == 0)
	{
		std::string strText = lpInput->GetTextCodePage();

		lua_pushlstring(lpLua, strText.data(), strText.size());
	}
	else if (strcmp(lpszName, "onEnter") == 0)
	{
		CLuaUIManager::PushReference(lpLua, lpInput->m_iEnterRef);
	}
	else if (strcmp(lpszName, "setColor") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::TextInputSetColor);
	}
	else if (strcmp(lpszName, "setBackColor") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::TextInputSetBackColor);
	}
	else if (strcmp(lpszName, "setAlign") == 0)
	{
		lua_pushcfunction(lpLua, CLuaUIManager::TextInputSetAlign);
	}
	else if (strcmp(lpszName, "align") == 0)
	{
		lua_pushinteger(lpLua, lpInput->m_iAlign);
	}
	else if (strcmp(lpszName, "fontSize") == 0)
	{
		lua_pushnumber(lpLua, lpInput->m_fFontSize);
	}
	else
	{
		lua_pushnil(lpLua);
	}

	return 1;
}

// S22 IGC_dump.dll sub_10D5C1F0: original writable properties. Text uses
// checkstring/C-string assignment; numeric/allow/bytes limits apply on typing.
int CLuaUIManager::TextInputNewIndex(lua_State* lpLua)
{
	LuaUITextInput* lpInput = static_cast<LuaUITextInput*>(CLuaUIManager::CheckControl(lpLua, "LuaUITextInput"));
	const char* lpszName = luaL_checkstring(lpLua, 2);

	if (CLuaUIManager::SetControlProperty(lpLua, lpInput, lpszName))
	{
		return 0;
	}

	if (strcmp(lpszName, "text") == 0)
	{
		lpInput->SetText(luaL_checkstring(lpLua, 3));
	}
	else if (strcmp(lpszName, "focus") == 0)
	{
		lpInput->SetFocus(lua_toboolean(lpLua, 3) != 0);
	}
	else if (strcmp(lpszName, "numeric") == 0)
	{
		lpInput->m_bNumeric = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "allow") == 0)
	{
		lpInput->m_strAllow = luaL_checkstring(lpLua, 3);
	}
	else if (strcmp(lpszName, "placeholder") == 0)
	{
		lpInput->m_strPlaceholder = luaL_checkstring(lpLua, 3);
	}
	else if (strcmp(lpszName, "placeholderColor") == 0)
	{
		lpInput->m_dwPlaceholderColor = CLuaUIManager::ReadColor(lpLua, 3);
	}
	else if (strcmp(lpszName, "placeholderAlign") == 0)
	{
		lpInput->m_iPlaceholderAlign = static_cast<int>(luaL_checkinteger(lpLua, 3));
	}
	else if (strcmp(lpszName, "ime") == 0)
	{
		lpInput->m_bUseIME = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "maxBytes") == 0)
	{
		lpInput->m_iMaxBytes = static_cast<int>(luaL_checkinteger(lpLua, 3));
	}
	else if (strcmp(lpszName, "strictCodePage") == 0)
	{
		lpInput->m_bStrictCodePage = lua_toboolean(lpLua, 3) != 0;
	}
	else if (strcmp(lpszName, "maxValue") == 0)
	{
		lpInput->m_iMaxValue = static_cast<int>(luaL_checkinteger(lpLua, 3));
	}
	else if (strcmp(lpszName, "align") == 0)
	{
		lpInput->m_iAlign = static_cast<int>(luaL_checkinteger(lpLua, 3));
	}
	else if (strcmp(lpszName, "fontSize") == 0)
	{
		lpInput->m_fFontSize = static_cast<float>(luaL_checknumber(lpLua, 3));
	}
	else if (strcmp(lpszName, "onEnter") == 0)
	{
		lpInput->SetEnterRef(LUA_NOREF);
		lpInput->SetEnterRef(CLuaUIManager::NewReference(lpLua, 3));
	}
	else
	{
		return luaL_error(lpLua, "LuaUITextInput: cannot set '%s'", lpszName);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D604C0.
int CLuaUIManager::TextInputSetColor(lua_State* lpLua)
{
	LuaUITextInput* lpInput = static_cast<LuaUITextInput*>(CLuaUIManager::CheckControl(lpLua, "LuaUITextInput"));

	lpInput->m_dwColor = CLuaUIManager::ReadColor(lpLua, 2);
	return 0;
}

// S22 IGC_dump.dll sub_10D60460.
int CLuaUIManager::TextInputSetBackColor(lua_State* lpLua)
{
	LuaUITextInput* lpInput = static_cast<LuaUITextInput*>(CLuaUIManager::CheckControl(lpLua, "LuaUITextInput"));

	lpInput->m_dwBackColor = CLuaUIManager::ReadColor(lpLua, 2);
	return 0;
}

// S22 IGC_dump.dll sub_10D60400.
int CLuaUIManager::TextInputSetAlign(lua_State* lpLua)
{
	LuaUITextInput* lpInput = static_cast<LuaUITextInput*>(CLuaUIManager::CheckControl(lpLua, "LuaUITextInput"));

	lpInput->m_iAlign = static_cast<int>(luaL_checkinteger(lpLua, 2));
	return 0;
}
