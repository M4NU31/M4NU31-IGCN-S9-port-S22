#include "stdafx.h"
#include "LuaGameScript.h"

// S22 IGC_dump.dll sub_10D4FC90/10D500E0, getter table50020/setter504BC.
// Exact primitive bridge metadata; no duplicate main OBJECT representation.
static const LUA_GAME_PROPERTY g_ObjectProperties[] =
{
	{ "id", 0x0, LUA_GAME_PROPERTY_POINTER, false },
	{ "type", 0x5C, LUA_GAME_PROPERTY_INT, true },
	{ "subType", 0x60, LUA_GAME_PROPERTY_INT, true },
	{ "animation", 0x64, LUA_GAME_PROPERTY_INT, false },
	{ "currentAction", 0x2A, LUA_GAME_PROPERTY_WORD, false },
	{ "scale", 0xA0, LUA_GAME_PROPERTY_FLOAT, true },
	{ "alpha", 0xDC, LUA_GAME_PROPERTY_FLOAT, true },
	{ "timer", 0xB4, LUA_GAME_PROPERTY_FLOAT, true },
	{ "hiddenMesh", 0x68, LUA_GAME_PROPERTY_INT, true },
	{ "blendMesh", 0x74, LUA_GAME_PROPERTY_INT, true },
	{ "blendMeshLight", 0xA8, LUA_GAME_PROPERTY_FLOAT, true },
	{ "blendMeshTexCoordU", 0xAC, LUA_GAME_PROPERTY_FLOAT, true },
	{ "blendMeshTexCoordV", 0xB0, LUA_GAME_PROPERTY_FLOAT, true },
	{ "positionX", 0x158, LUA_GAME_PROPERTY_FLOAT, true },
	{ "positionY", 0x15C, LUA_GAME_PROPERTY_FLOAT, true },
	{ "positionZ", 0x160, LUA_GAME_PROPERTY_FLOAT, true },
	{ "angleX", 0x164, LUA_GAME_PROPERTY_FLOAT, true },
	{ "angleY", 0x168, LUA_GAME_PROPERTY_FLOAT, true },
	{ "angleZ", 0x16C, LUA_GAME_PROPERTY_FLOAT, true },
	{ "boundingBoxMaxX", 0x134, LUA_GAME_PROPERTY_FLOAT, true },
	{ "boundingBoxMaxY", 0x138, LUA_GAME_PROPERTY_FLOAT, true },
	{ "boundingBoxMaxZ", 0x13C, LUA_GAME_PROPERTY_FLOAT, true },
	{ "renderShadow", 0x3, LUA_GAME_PROPERTY_BOOL, true },
	{ "enableShadow", 0x4, LUA_GAME_PROPERTY_BOOL, true },
	{ "shadowScale", 0xC4, LUA_GAME_PROPERTY_FLOAT, true },
	{ "eyeLeftX", 0x188, LUA_GAME_PROPERTY_FLOAT, true },
	{ "eyeLeftY", 0x18C, LUA_GAME_PROPERTY_FLOAT, true },
	{ "eyeLeftZ", 0x190, LUA_GAME_PROPERTY_FLOAT, true },
	{ "live", 0x0, LUA_GAME_PROPERTY_BOOL, true },
	{ "velocity", 0xBC, LUA_GAME_PROPERTY_FLOAT, true },
	{ "gravity", 0xC8, LUA_GAME_PROPERTY_FLOAT, true },
	{ "ai", 0x29, LUA_GAME_PROPERTY_SIGNED_BYTE, true },
	{ "directionX", 0xF8, LUA_GAME_PROPERTY_FLOAT, true },
	{ "directionY", 0xFC, LUA_GAME_PROPERTY_FLOAT, true },
	{ "directionZ", 0x100, LUA_GAME_PROPERTY_FLOAT, true },
	{ "lifeTime", 0x6C, LUA_GAME_PROPERTY_INT, true },
	{ "visible", 0xB, LUA_GAME_PROPERTY_BOOL, true },
	{ "billBoard", 0x1, LUA_GAME_PROPERTY_BOOL, true },
	{ "alphaEnable", 0xC, LUA_GAME_PROPERTY_BOOL, true },
	{ "lightEnable", 0x5, LUA_GAME_PROPERTY_BOOL, true },
	{ "alphaTarget", 0xD8, LUA_GAME_PROPERTY_FLOAT, true },
	{ "alphaFadeRate", 0xE0, LUA_GAME_PROPERTY_FLOAT, true },
	{ "lightR", 0xEC, LUA_GAME_PROPERTY_FLOAT, true },
	{ "lightG", 0xF0, LUA_GAME_PROPERTY_FLOAT, true },
	{ "lightB", 0xF4, LUA_GAME_PROPERTY_FLOAT, true },
};

// S22 IGC_dump.dll sub_10D4EEB0/10D4F110, table87960 and main bases
// proved by their consumers. BMD counters are signed16; nameHeight is WORD.
static const LUA_GAME_MONSTER_PROPERTY g_MonsterProperties[] =
{
	{ { "index", 0x14E, LUA_GAME_PROPERTY_SIGNED_WORD, false }, LUA_GAME_MONSTER_CHARACTER },
	{ { "attackTime", 0x29, LUA_GAME_PROPERTY_BYTE, false }, LUA_GAME_MONSTER_CHARACTER },
	{ { "skill", 0x2E, LUA_GAME_PROPERTY_WORD, false }, LUA_GAME_MONSTER_CHARACTER },
	{ { "renderFlags", 0, LUA_GAME_PROPERTY_INT, true }, LUA_GAME_MONSTER_RENDER_FLAGS },
	{ { "bright", 0, LUA_GAME_PROPERTY_FLOAT, true }, LUA_GAME_MONSTER_BRIGHT },
	{ { "hideShadow", 0xF, LUA_GAME_PROPERTY_BOOL, true }, LUA_GAME_MONSTER_CHARACTER },
	{ { "nameHeight", 0x160, LUA_GAME_PROPERTY_WORD, true }, LUA_GAME_MONSTER_CHARACTER },
	{ { "nameMark", 0x164, LUA_GAME_PROPERTY_INT, true }, LUA_GAME_MONSTER_CHARACTER },
	{ { "boneCount", 0x22, LUA_GAME_PROPERTY_SIGNED_WORD, false }, LUA_GAME_MONSTER_MODEL },
	{ { "meshCount", 0x24, LUA_GAME_PROPERTY_SIGNED_WORD, false }, LUA_GAME_MONSTER_MODEL },
	{ { "actionCount", 0x26, LUA_GAME_PROPERTY_SIGNED_WORD, false }, LUA_GAME_MONSTER_MODEL },
	{ { "bodyLightR", 0x54, LUA_GAME_PROPERTY_FLOAT, true }, LUA_GAME_MONSTER_MODEL },
	{ { "bodyLightG", 0x58, LUA_GAME_PROPERTY_FLOAT, true }, LUA_GAME_MONSTER_MODEL },
	{ { "bodyLightB", 0x5C, LUA_GAME_PROPERTY_FLOAT, true }, LUA_GAME_MONSTER_MODEL },
};

// S22 IGC_dump.dll sub_10D4C480: typed Object userdata contains one pointer.
BYTE* CLuaGameScript::CheckObject(lua_State* lpLua, int iArgument)
{
	BYTE** lpView = static_cast<BYTE**>(luaL_checkudata(lpLua, iArgument, "Object"));

	return *lpView;
}

// S22 IGC_dump.dll sub_10D4C460: typed borrowed Monster draw context.
LUA_GAME_MONSTER_VIEW* CLuaGameScript::CheckMonster(lua_State* lpLua, int iArgument)
{
	return static_cast<LUA_GAME_MONSTER_VIEW*>(luaL_checkudata(lpLua, iArgument, "Monster"));
}

// Local common primitive-read portion of native4FC90/4EEB0. The bridge
// preserves width/sign and Lua number/boolean distinctions of each case.
int CLuaGameScript::PushProperty(lua_State* lpLua, BYTE* lpStorage, const LUA_GAME_PROPERTY* lpProperty)
{
	BYTE* lpValue = lpStorage + lpProperty->iOffset;

	switch (lpProperty->Type)
	{
		case LUA_GAME_PROPERTY_POINTER:
		{
			lua_pushnumber(lpLua, static_cast<DWORD>(reinterpret_cast<UINT_PTR>(lpStorage)));
			break;
		}
		case LUA_GAME_PROPERTY_FLOAT:
		{
			lua_pushnumber(lpLua, *(float*)lpValue);
			break;
		}
		case LUA_GAME_PROPERTY_BOOL:
		{
			lua_pushboolean(lpLua, *lpValue != 0);
			break;
		}
		case LUA_GAME_PROPERTY_SIGNED_BYTE:
		{
			lua_pushinteger(lpLua, *(signed char*)lpValue);
			break;
		}
		case LUA_GAME_PROPERTY_BYTE:
		{
			lua_pushinteger(lpLua, *lpValue);
			break;
		}
		case LUA_GAME_PROPERTY_WORD:
		{
			lua_pushinteger(lpLua, *(WORD*)lpValue);
			break;
		}
		case LUA_GAME_PROPERTY_SIGNED_WORD:
		{
			lua_pushinteger(lpLua, *(short*)lpValue);
			break;
		}
		case LUA_GAME_PROPERTY_INT:
		{
			lua_pushinteger(lpLua, *(int*)lpValue);
			break;
		}
	}

	return 1;
}

// Local common setter portion of native500E0/4F110. Unassigned/readonly
// names are ignored by their dispatchers; Lua truth is not numeric truth.
void CLuaGameScript::WriteProperty(lua_State* lpLua, BYTE* lpStorage, const LUA_GAME_PROPERTY* lpProperty)
{
	BYTE* lpValue = lpStorage + lpProperty->iOffset;

	switch (lpProperty->Type)
	{
		case LUA_GAME_PROPERTY_FLOAT:
		{
			*(float*)lpValue = static_cast<float>(lua_tonumber(lpLua, 3));
			break;
		}
		case LUA_GAME_PROPERTY_BOOL:
		{
			*lpValue = lua_toboolean(lpLua, 3) != 0;
			break;
		}
		case LUA_GAME_PROPERTY_SIGNED_BYTE:
		case LUA_GAME_PROPERTY_BYTE:
		{
			*lpValue = static_cast<BYTE>(lua_tointeger(lpLua, 3));
			break;
		}
		case LUA_GAME_PROPERTY_WORD:
		case LUA_GAME_PROPERTY_SIGNED_WORD:
		{
			*(WORD*)lpValue = static_cast<WORD>(lua_tointeger(lpLua, 3));
			break;
		}
		case LUA_GAME_PROPERTY_INT:
		{
			*(int*)lpValue = static_cast<int>(lua_tointeger(lpLua, 3));
			break;
		}
	}
}

// S22 IGC_dump.dll sub_10D4FC90: properties first, then the Object method
// table; a null borrowed view returns no values, as in the original.
int CLuaGameScript::ObjectIndex(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);
	size_t iNameLength = 0;
	const char* lpszName = luaL_checklstring(lpLua, 2, &iNameLength);

	if (lpObject == NULL)
	{
		return 0;
	}

	for (size_t i = 0; i < _countof(g_ObjectProperties); i++)
	{
		const LUA_GAME_PROPERTY* lpProperty = &g_ObjectProperties[i];

		if (iNameLength == strlen(lpProperty->lpszName) && memcmp(lpszName, lpProperty->lpszName, iNameLength) == 0)
		{
			return CLuaGameScript::PushProperty(lpLua, lpObject, lpProperty);
		}
	}

	lua_rawgeti(lpLua, LUA_REGISTRYINDEX, CLuaGameScript::GetOwner(lpLua)->m_iObjectMethodsRef);
	lua_pushvalue(lpLua, 2);
	lua_rawget(lpLua, -2);
	lua_remove(lpLua, -2);
	return 1;
}

// S22 IGC_dump.dll sub_10D500E0: id/animation/currentAction are readonly;
// currentAction changes through Object.SetAction, not a raw field write.
int CLuaGameScript::ObjectNewIndex(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);
	size_t iNameLength = 0;
	const char* lpszName = luaL_checklstring(lpLua, 2, &iNameLength);

	if (lpObject == NULL)
	{
		return 0;
	}

	for (size_t i = 0; i < _countof(g_ObjectProperties); i++)
	{
		const LUA_GAME_PROPERTY* lpProperty = &g_ObjectProperties[i];

		if (lpProperty->bWritable && iNameLength == strlen(lpProperty->lpszName) && memcmp(lpszName, lpProperty->lpszName, iNameLength) == 0)
		{
			CLuaGameScript::WriteProperty(lpLua, lpObject, lpProperty);
			break;
		}
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4EEB0: optional BMD/render data yields nil when
// unavailable. No main BMD or CHARACTER is fabricated just for a property.
int CLuaGameScript::MonsterIndex(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpView = CLuaGameScript::CheckMonster(lpLua, 1);
	size_t iNameLength = 0;
	const char* lpszName = luaL_checklstring(lpLua, 2, &iNameLength);

	if (lpView->lpCharacter == NULL)
	{
		return 0;
	}

	for (size_t i = 0; i < _countof(g_MonsterProperties); i++)
	{
		const LUA_GAME_MONSTER_PROPERTY* lpInfo = &g_MonsterProperties[i];

		if (iNameLength != strlen(lpInfo->Property.lpszName) || memcmp(lpszName, lpInfo->Property.lpszName, iNameLength) != 0)
		{
			continue;
		}

		BYTE* lpStorage = lpView->lpCharacter;

		switch (lpInfo->Storage)
		{
			case LUA_GAME_MONSTER_MODEL:
			{
				lpStorage = lpView->lpModel;
				break;
			}
			case LUA_GAME_MONSTER_RENDER_FLAGS:
			{
				lpStorage = reinterpret_cast<BYTE*>(lpView->lpRenderFlags);
				break;
			}
			case LUA_GAME_MONSTER_BRIGHT:
			{
				lpStorage = reinterpret_cast<BYTE*>(lpView->lpBright);
				break;
			}
		}

		if (lpStorage != NULL)
		{
			return CLuaGameScript::PushProperty(lpLua, lpStorage, &lpInfo->Property);
		}

		break;
	}

	lua_rawgeti(lpLua, LUA_REGISTRYINDEX, CLuaGameScript::GetOwner(lpLua)->m_iMonsterMethodsRef);
	lua_pushvalue(lpLua, 2);
	lua_rawget(lpLua, -2);
	lua_remove(lpLua, -2);
	return 1;
}

// S22 IGC_dump.dll sub_10D4F110: writable properties keep the same main
// bases as their getters. Optional draw pointers are never dereferenced nil.
int CLuaGameScript::MonsterNewIndex(lua_State* lpLua)
{
	LUA_GAME_MONSTER_VIEW* lpView = CLuaGameScript::CheckMonster(lpLua, 1);
	size_t iNameLength = 0;
	const char* lpszName = luaL_checklstring(lpLua, 2, &iNameLength);

	if (lpView->lpCharacter == NULL)
	{
		return 0;
	}

	for (size_t i = 0; i < _countof(g_MonsterProperties); i++)
	{
		const LUA_GAME_MONSTER_PROPERTY* lpInfo = &g_MonsterProperties[i];

		if (lpInfo->Property.bWritable == false || iNameLength != strlen(lpInfo->Property.lpszName) || memcmp(lpszName, lpInfo->Property.lpszName, iNameLength) != 0)
		{
			continue;
		}

		BYTE* lpStorage = lpView->lpCharacter;

		switch (lpInfo->Storage)
		{
			case LUA_GAME_MONSTER_MODEL:
			{
				lpStorage = lpView->lpModel;
				break;
			}
			case LUA_GAME_MONSTER_RENDER_FLAGS:
			{
				lpStorage = reinterpret_cast<BYTE*>(lpView->lpRenderFlags);
				break;
			}
			case LUA_GAME_MONSTER_BRIGHT:
			{
				lpStorage = reinterpret_cast<BYTE*>(lpView->lpBright);
				break;
			}
		}

		if (lpStorage != NULL)
		{
			CLuaGameScript::WriteProperty(lpLua, lpStorage, &lpInfo->Property);
		}

		break;
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D23280: borrowed view collection owns no resource.
int CLuaGameScript::CollectView(lua_State* lpLua)
{
	return 0;
}
