#include "stdafx.h"
#include "LuaUIManager.h"
#include "NewUIManager.h"
#include "UIRender.h"
#include "UIItemRender.h"
#include "FontRenderer.h"
#include "LangExtension.h"
#include "Config.h"
#include <algorithm>
#include <shellapi.h>

// S22 IGC_dump.dll sub_10D60C50: measured physical pixels -> unscaled UI width.
int CLuaUIManager::GetTextWidth(lua_State* lpLua)
{
	float fSize = static_cast<float>(luaL_optnumber(lpLua, 2, 0));
	const char* lpszText = luaL_checkstring(lpLua, 1);
	float fWidth = gFontRenderer.MeasureText(lpszText, false, fSize);
	float fScreenWidth = static_cast<float>(*(int*)MAIN_WINDOW_WIDTH);
	float fScale = CUIRender::GetScale();

	if (fScreenWidth > 0.0f && fScale > 0.0f)
	{
		fWidth = fWidth * 640.0f / (fScale * fScreenWidth);
	}

	lua_pushnumber(lpLua, fWidth);
	return 1;
}

// S22 IGC_dump.dll sub_10D61D50: existing DLL panels, omitted show=true.
int CLuaUIManager::ShowPanel(lua_State* lpLua)
{
	int iPanel = static_cast<int>(luaL_checkinteger(lpLua, 1));
	bool bShow = lua_isnoneornil(lpLua, 2) || lua_toboolean(lpLua, 2) != 0;

	gNewUIManager.ShowWindow(iPanel, bShow);
	return 0;
}

// S22 IGC_dump.dll sub_10D61FA0.
int CLuaUIManager::TogglePanel(lua_State* lpLua)
{
	gNewUIManager.ToggleWindow(static_cast<int>(luaL_checkinteger(lpLua, 1)));
	return 0;
}

// S22 IGC_dump.dll sub_10D61DC0: returns converted bytes and replacement flag.
int CLuaUIManager::ToCodePage(lua_State* lpLua)
{
	size_t iLength = 0;
	const char* lpszText = luaL_checklstring(lpLua, 1, &iLength);
	bool bUsedDefault = false;
	std::string strText = CLangExtension::ToCodePage(std::string(lpszText, iLength), &bUsedDefault);

	lua_pushlstring(lpLua, strText.data(), strText.size());
	lua_pushboolean(lpLua, bUsedDefault);
	return 2;
}

// S22 IGC_dump.dll sub_10D60600: preserve embedded NUL and exact byte lengths.
int CLuaUIManager::FromCodePage(lua_State* lpLua)
{
	size_t iLength = 0;
	const char* lpszText = luaL_checklstring(lpLua, 1, &iLength);
	std::string strText = CLangExtension::FromCodePage(std::string(lpszText, iLength));

	lua_pushlstring(lpLua, strText.data(), strText.size());
	return 1;
}

// S22 IGC_dump.dll sub_10D605C0.
int CLuaUIManager::CodePage(lua_State* lpLua)
{
	lua_pushinteger(lpLua, g_Config.GetCodePage());
	return 1;
}

// S22 IGC_dump.dll sub_10D58FD0:1..64 ASCII letters/digits/underscore.
const char* CLuaUIManager::CheckOption(lua_State* lpLua)
{
	const char* lpszName = luaL_checkstring(lpLua, 1);
	size_t iLength = strlen(lpszName);

	if (iLength == 0 || iLength > 64 || strspn(lpszName, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_") != iLength)
	{
		luaL_argerror(lpLua, 1, "option name: 1-64 letters, digits or _");
	}

	return lpszName;
}

// S22 IGC_dump.dll sub_10D60B70: original LuaUI section and config path owner.
int CLuaUIManager::GetOption(lua_State* lpLua)
{
	const char* lpszName = CLuaUIManager::CheckOption(lpLua);
	const char* lpszDefault = luaL_optstring(lpLua, 2, "");
	char Text[256]{};
	std::string strPath = CConfig::GetFilePath("config.ini");

	GetPrivateProfileStringA("LuaUI", lpszName, lpszDefault, Text, sizeof(Text), strPath.c_str());
	lua_pushstring(lpLua, Text);
	return 1;
}

// S22 IGC_dump.dll sub_10D61AC0:255-byte cap, remove CR/LF, return API success.
int CLuaUIManager::SetOption(lua_State* lpLua)
{
	const char* lpszName = CLuaUIManager::CheckOption(lpLua);
	std::string strText = luaL_checkstring(lpLua, 2);

	strText.resize((std::min)(strText.size(), static_cast<size_t>(255)));
	strText.erase(std::remove(strText.begin(), strText.end(), '\r'), strText.end());
	strText.erase(std::remove(strText.begin(), strText.end(), '\n'), strText.end());
	std::string strPath = CConfig::GetFilePath("config.ini");

	lua_pushboolean(lpLua, WritePrivateProfileStringA("LuaUI", lpszName, strText.c_str(), strPath.c_str()) != FALSE);
	return 1;
}

// S22 IGC_dump.dll sub_10D61320: case-insensitive HTTP(S), UTF-8 strict first,
// then the original ANSI fallback. True means launch attempted, not shell success.
int CLuaUIManager::OpenUrl(lua_State* lpLua)
{
	const char* lpszUrl = luaL_checkstring(lpLua, 1);

	if (_strnicmp(lpszUrl, "http://", 7) != 0 && _strnicmp(lpszUrl, "https://", 8) != 0)
	{
		lua_pushboolean(lpLua, false);
		return 1;
	}

	wchar_t Url[2048]{};
	int iLength = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, lpszUrl, -1, Url, _countof(Url));

	if (iLength == 0)
	{
		iLength = MultiByteToWideChar(CP_ACP, 0, lpszUrl, -1, Url, _countof(Url));
	}

	if (iLength == 0)
	{
		lua_pushboolean(lpLua, false);
		return 1;
	}

	ShellExecuteW(NULL, L"open", Url, NULL, NULL, SW_SHOWNORMAL);
	lua_pushboolean(lpLua, true);
	return 1;
}

// S22 IGC_dump.dll sub_10D609A0: main GFx scales multiply2 or4 Lua numbers.
// Invalid/missing main interface returns one nil before validating coordinates.
int CLuaUIManager::GameToCanvas(lua_State* lpLua)
{
	BYTE* lpInterface = ((BYTE*(__cdecl*)())MAIN_INTERFACE)();

	if (lpInterface == NULL)
	{
		lua_pushnil(lpLua);
		return 1;
	}

	double dScaleX = ((double(__thiscall*)(BYTE*))MAIN_SCALE_X)(lpInterface);
	double dScaleY = ((double(__thiscall*)(BYTE*))MAIN_SCALE_Y)(lpInterface);

	if (dScaleX <= 0.0 || dScaleY <= 0.0)
	{
		lua_pushnil(lpLua);
		return 1;
	}

	// Capture inputs before pushing results: missing argument3/4 must not
	// become one of our own outputs, as in original10D60A28..10D60A69.
	double dX = luaL_checknumber(lpLua, 1) * dScaleX;
	double dY = luaL_checknumber(lpLua, 2) * dScaleY;
	bool bRectangle = lua_isnoneornil(lpLua, 3) == false;
	double dWidth = 0.0;
	double dHeight = 0.0;

	if (bRectangle)
	{
		dWidth = luaL_checknumber(lpLua, 3) * dScaleX;
		dHeight = luaL_checknumber(lpLua, 4) * dScaleY;
	}

	lua_pushnumber(lpLua, dX);
	lua_pushnumber(lpLua, dY);

	if (bRectangle == false)
	{
		return 2;
	}

	lua_pushnumber(lpLua, dWidth);
	lua_pushnumber(lpLua, dHeight);
	return 4;
}
