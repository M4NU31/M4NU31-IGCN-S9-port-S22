#include "stdafx.h"
#include "LuaUIManager.h"
#include "MainGFx.h"

// S22 IGC_dump.dll sub_10D595A0: primitive result conversion. Managed
// strings use the SDK indirection; unsupported values become one Lua nil.
void CLuaUIManager::PushGameValue(lua_State* lpLua, const BYTE* lpValue)
{
	DWORD dwType = *reinterpret_cast<const DWORD*>(lpValue + 4);

	switch (dwType & GFX_VALUE_TYPE_MASK)
	{
		case GFX_VALUE_BOOLEAN:
		{
			lua_pushboolean(lpLua, lpValue[8] != 0);
			return;
		}
		case GFX_VALUE_NUMBER:
		{
			double dValue = 0.0;

			memcpy(&dValue, lpValue + 8, sizeof(dValue));
			lua_pushnumber(lpLua, dValue);
			return;
		}
		case GFX_VALUE_STRING:
		{
			const char* lpszText = *reinterpret_cast<const char* const*>(lpValue + 8);

			if ((dwType & GFX_VALUE_MANAGED) != 0)
			{
				lpszText = *reinterpret_cast<const char* const*>(lpszText);
			}

			lua_pushstring(lpLua, lpszText);
			return;
		}
		case GFX_VALUE_WSTRING:
		{
			const wchar_t* lpszText = *reinterpret_cast<const wchar_t* const*>(lpValue + 8);

			if ((dwType & GFX_VALUE_MANAGED) != 0)
			{
				lpszText = *reinterpret_cast<const wchar_t* const*>(lpszText);
			}

			if (lpszText != NULL)
			{
				int iLength = WideCharToMultiByte(CP_UTF8, 0, lpszText, -1, NULL, 0, NULL, NULL);

				if (iLength > 0)
				{
					std::string Text(static_cast<size_t>(iLength), '\0');

					WideCharToMultiByte(CP_UTF8, 0, lpszText, -1, &Text[0], iLength, NULL, NULL);
					lua_pushstring(lpLua, Text.c_str());
					return;
				}
			}

			break;
		}
	}

	lua_pushnil(lpLua);
}

// S22 IGC_dump.dll sub_10D607D0: up to eight borrowed primitive arguments.
// Native argument records occupy16 bytes (tag+4,data+8); the64-byte result
// scratch is initialized/destroyed by main, matching the caller's buffers.
int CLuaUIManager::GameInvoke(lua_State* lpLua)
{
	const char* lpszFunction = luaL_checkstring(lpLua, 1);
	int iCount = lua_gettop(lpLua) - 1;
	__declspec(align(8)) BYTE Arguments[MAX_GFX_LUA_ARGUMENTS * 16]{};

	if (iCount > MAX_GFX_LUA_ARGUMENTS)
	{
		return luaL_error(lpLua, "UI.GameInvoke takes at most %d arguments", MAX_GFX_LUA_ARGUMENTS);
	}

	for (int i = 0; i < iCount; i++)
	{
		BYTE* lpArgument = Arguments + i * 16;
		DWORD* lpType = reinterpret_cast<DWORD*>(lpArgument + 4);
		int iIndex = i + 2;

		switch (lua_type(lpLua, iIndex))
		{
			case LUA_TNIL:
			{
				*lpType = GFX_VALUE_NULL;
				break;
			}
			case LUA_TBOOLEAN:
			{
				*lpType = GFX_VALUE_BOOLEAN;
				lpArgument[8] = lua_toboolean(lpLua, iIndex) != 0;
				break;
			}
			case LUA_TNUMBER:
			{
				*lpType = GFX_VALUE_NUMBER;
				double dValue = lua_tonumber(lpLua, iIndex);

				memcpy(lpArgument + 8, &dValue, sizeof(dValue));
				break;
			}
			case LUA_TSTRING:
			{
				*lpType = GFX_VALUE_STRING;
				*reinterpret_cast<const char**>(lpArgument + 8) = lua_tostring(lpLua, iIndex);
				break;
			}
			default:
			{
				return luaL_argerror(lpLua, iIndex, "number, string, boolean or nil expected");
			}
		}
	}

	__declspec(align(8)) BYTE Result[64];

	((void(__thiscall*)(void*))MAIN_GFX_VALUE_CTOR)(Result);
	((void(__thiscall*)(void*, const char*, void*, const void*, int))MAIN_GFX_GAME_INVOKE)((void*)MAIN_GFX_FRAMEWORK, lpszFunction, Result, iCount > 0 ? Arguments : NULL, iCount);
	CLuaUIManager::PushGameValue(lpLua, Result);
	((void(__thiscall*)(void*))MAIN_GFX_VALUE_DTOR)(Result);
	return 1;
}
