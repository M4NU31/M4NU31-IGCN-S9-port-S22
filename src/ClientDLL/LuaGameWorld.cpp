#include "stdafx.h"
#include "LuaGameScript.h"
#include "MainGame.h"
#include "MapEffects.h"
#include "ClientModelRegistry.h"
#include "CustomMap.h"
#include "MapFog.h"
#include "MainModel.h"
#include "CharacterInfo.h"
#include "UIRender.h"

// S22 IGC_dump.dll sub_10D4E5A0: retain main float milliseconds, not a
// new SDK timer or an integer conversion of the fractional world time.
int CLuaGameScript::WorldTime(lua_State* lpLua)
{
	lua_pushnumber(lpLua, *(float*)MAIN_WORLD_TIME);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D510: main Hero may not exist outside game;
// position is the existing OBJECT within that CHARACTER, in world units.
int CLuaGameScript::MapHeroPosition(lua_State* lpLua)
{
	BYTE* lpHero = *(BYTE**)MAIN_HERO_OBJECT;

	if (lpHero == NULL)
	{
		return 0;
	}

	lua_pushnumber(lpLua, *(float*)(lpHero + 0x33B4));
	lua_pushnumber(lpLua, *(float*)(lpHero + 0x33B8));
	lua_pushnumber(lpLua, *(float*)(lpHero + 0x33BC));
	return 3;
}

// S22 IGC_dump.dll sub_10D4CAE0: one-based1..10, direct main pool view.
int CLuaGameScript::MapAmbient(lua_State* lpLua)
{
	unsigned int iSlot = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));

	if (static_cast<unsigned int>(iSlot - 1) >= LUA_GAME_AMBIENT_COUNT)
	{
		return 0;
	}

	BYTE* lpObject = reinterpret_cast<BYTE*>(MAIN_AMBIENT_OBJECTS + iSlot * MAIN_OBJECT_BYTES);

	CLuaGameScript::GetOwner(lpLua)->PushObject(lpObject);
	return 1;
}

// S22 IGC_dump.dll sub_10D4CB40: Lua's ambient pool capacity, not the
// separate native-client allocation reported by AmbientClientSlots.
int CLuaGameScript::MapAmbientCount(lua_State* lpLua)
{
	lua_pushinteger(lpLua, LUA_GAME_AMBIENT_COUNT);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D350: one-based1..40; original main ownership.
int CLuaGameScript::MapBoid(lua_State* lpLua)
{
	unsigned int iSlot = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));

	if (static_cast<unsigned int>(iSlot - 1) >= LUA_GAME_BOID_COUNT)
	{
		return 0;
	}

	BYTE* lpObject = reinterpret_cast<BYTE*>(MAIN_BOID_OBJECTS + iSlot * MAIN_OBJECT_BYTES);

	CLuaGameScript::GetOwner(lpLua)->PushObject(lpObject);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D390: forty Lua boid slots.
int CLuaGameScript::MapBoidCount(lua_State* lpLua)
{
	lua_pushinteger(lpLua, LUA_GAME_BOID_COUNT);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D880: move an ambient through the existing main
// function with zero-based index, pointer to slot1 and count10.
int CLuaGameScript::MapMoveAmbient(lua_State* lpLua)
{
	unsigned int iSlot = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));

	if (static_cast<unsigned int>(iSlot - 1) < LUA_GAME_AMBIENT_COUNT)
	{
		BYTE* lpObject = reinterpret_cast<BYTE*>(MAIN_AMBIENT_OBJECTS + iSlot * MAIN_OBJECT_BYTES);
		BYTE* lpFirst = reinterpret_cast<BYTE*>(MAIN_AMBIENT_OBJECTS + MAIN_OBJECT_BYTES);

		((void(__cdecl*)(BYTE*, int, BYTE*, int))MAIN_MOVE_AMBIENT)(lpObject, iSlot - 1, lpFirst, LUA_GAME_AMBIENT_COUNT);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4E4E0: Lua checked numbers become main float
// world coordinates. Terrain interpretation remains in the main reader.
int CLuaGameScript::MapTerrainHeight(lua_State* lpLua)
{
	float fY = static_cast<float>(luaL_checknumber(lpLua, 2));
	float fX = static_cast<float>(luaL_checknumber(lpLua, 1));
	float fHeight = ((float(__cdecl*)(float, float))MAIN_TERRAIN_HEIGHT)(fX, fY);

	lua_pushnumber(lpLua, fHeight);
	return 1;
}

// S22 IGC_dump.dll sub_10D4E540: divide checked doubles by100, truncate
// toward zero, use main's terrain-index resolver and return its WORD attrs.
int CLuaGameScript::MapTerrainWall(lua_State* lpLua)
{
	double fTileX = luaL_checknumber(lpLua, 1) / TERRAIN_SCALE;
	int iX = (fTileX >= -2147483648.0 && fTileX < 2147483648.0) ? static_cast<int>(fTileX) : (-2147483647 - 1);
	double fTileY = luaL_checknumber(lpLua, 2) / TERRAIN_SCALE;
	int iY = (fTileY >= -2147483648.0 && fTileY < 2147483648.0) ? static_cast<int>(fTileY) : (-2147483647 - 1);
	int iIndex = ((int(__cdecl*)(int, int))MAIN_TERRAIN_INDEX)(iX, iY);
	WORD* lpWall = reinterpret_cast<WORD*>(MAIN_TERRAIN_WALL);

	lua_pushinteger(lpLua, lpWall[iIndex]);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D5B0: checked slot/path, Lua booleans for wrap
// and mipmaps; return the resulting main bitmap, or no value on failure.
int CLuaGameScript::MapLoadImage(lua_State* lpLua)
{
	bool bSmooth = lua_toboolean(lpLua, 4) != 0;
	bool bRepeat = lua_toboolean(lpLua, 3) != 0;
	const char* lpszPath = luaL_checkstring(lpLua, 2);
	unsigned int iSlot = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));
	int iBitmap = CUIRender::LoadWorldImage(iSlot, lpszPath, bRepeat, bSmooth);

	if (iBitmap < 0)
	{
		return 0;
	}

	lua_pushinteger(lpLua, iBitmap);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D580: only an already cached world slot has
// a texture ID. UI slots use another table and cannot satisfy this query.
int CLuaGameScript::MapImageTexture(lua_State* lpLua)
{
	unsigned int iSlot = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));
	int iBitmap = CUIRender::GetWorldImageTexture(iSlot);

	if (iBitmap < 0)
	{
		return 0;
	}

	lua_pushinteger(lpLua, iBitmap);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D620: model slot0..2999, original Data prefix
// path, required numeric file parameter and existing main model/texture APIs.
int CLuaGameScript::MapLoadModel(lua_State* lpLua)
{
	unsigned int iSlot = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));
	const char* lpszPath = luaL_checkstring(lpLua, 2);
	const char* lpszFile = luaL_checkstring(lpLua, 3);
	int iNumber = static_cast<int>(luaL_checkinteger(lpLua, 4));

	if (iSlot >= MAX_LUA_GAME_MODELS || strstr(lpszPath, "..") != NULL || strlen(lpszPath) < 6)
	{
		return 0;
	}

	int iModel = MODEL_LUA_FIRST + iSlot;

	((void(__cdecl*)(int, const char*, const char*, int))MAIN_OPEN_MODEL)(iModel, lpszPath, lpszFile, iNumber);
	((void(__cdecl*)(int, const char*, int, int))MAIN_OPEN_TEXTURE)(iModel, lpszPath + 5, GL_REPEAT, GL_NEAREST);

	void* lpModels = ((void*(__cdecl*)())MAIN_GET_MODELS)();
	BYTE* lpModel = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_MODEL)(lpModels, iModel);

	if (lpModel == NULL)
	{
		return 0;
	}

	lua_pushinteger(lpLua, iModel);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D6F0: sound slots0..999, no empty/traversing
// path, original10000+slot namespace and main's existing sound-file reader.
int CLuaGameScript::MapLoadSound(lua_State* lpLua)
{
	unsigned int iSlot = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));
	const char* lpszPath = luaL_checkstring(lpLua, 2);

	if (iSlot >= MAX_LUA_GAME_SOUNDS || lpszPath[0] == 0 || strstr(lpszPath, "..") != NULL)
	{
		return 0;
	}

	std::string strPath = lpszPath;
	int iSound = LUA_GAME_FIRST_SOUND + iSlot;

	((void(__cdecl*)(int, const std::string&))MAIN_LOAD_WAVE)(iSound, strPath);
	lua_pushinteger(lpLua, iSound);
	return 1;
}

// S22 IGC_dump.dll sub_10D4D3F0: nil/non-numeric first argument disables
// fog; a numeric0xRRGGBB enables it with optional near/far distances.
int CLuaGameScript::MapFog(lua_State* lpLua)
{
	MAP_FOG_INFO Info{};

	if (lua_isnumber(lpLua, 1) != 0)
	{
		DWORD dwColor = static_cast<DWORD>(luaL_checkinteger(lpLua, 1));

		Info.bEnable = 1;
		Info.fColor[0] = static_cast<float>((dwColor >> 16) & 0xFF) / 255.0f;
		Info.fColor[1] = static_cast<float>((dwColor >> 8) & 0xFF) / 255.0f;
		Info.fColor[2] = static_cast<float>(dwColor & 0xFF) / 255.0f;
		Info.fStart = static_cast<float>(luaL_optnumber(lpLua, 2, 0.0));
		Info.fEnd = static_cast<float>(luaL_optnumber(lpLua, 3, 0.0));
	}

	gMapFog.OverrideInfo(&Info);
	return 0;
}

// S22 IGC_dump.dll sub_10D4CA30: checked RGB/XY, strict optional radius3;
// enqueue in the original deduplicated buffer, not an immediate terrain draw.
int CLuaGameScript::MapAddTerrainLight(lua_State* lpLua)
{
	int iRadius = static_cast<int>(luaL_optinteger(lpLua, 6, 3));
	float fBlue = static_cast<float>(luaL_checknumber(lpLua, 5));
	float fGreen = static_cast<float>(luaL_checknumber(lpLua, 4));
	float fRed = static_cast<float>(luaL_checknumber(lpLua, 3));
	float fY = static_cast<float>(luaL_checknumber(lpLua, 2));
	float fX = static_cast<float>(luaL_checknumber(lpLua, 1));

	gMapEffects.AddTerrainLight(fX, fY, fRed, fGreen, fBlue, iRadius);
	return 0;
}

// S22 IGC_dump.dll sub_10D4DA00 ->10D295D0: actual sound ID and Lua truth
// for looping; retain the native loop lease lifecycle in CMapEffects.
int CLuaGameScript::MapPlaySound(lua_State* lpLua)
{
	bool bLoop = lua_toboolean(lpLua, 2) != 0;
	int iSound = static_cast<int>(luaL_checkinteger(lpLua, 1));

	gMapEffects.PlaySound(iSound, bLoop);
	return 0;
}

// S22 IGC_dump.dll sub_10D4D3B0: lookup a model already opened by main;
// missing names return no Lua value, not a synthetic model or fallback file.
int CLuaGameScript::MapClientModel(lua_State* lpLua)
{
	const char* lpszName = luaL_checkstring(lpLua, 1);
	int iModel = gClientModelRegistry.Find(lpszName);

	if (iModel < 0)
	{
		return 0;
	}

	lua_pushinteger(lpLua, iModel);
	return 1;
}

// S22 IGC_dump.dll sub_10D4CB20 -> sub_10D27090: current-world slots.
int CLuaGameScript::MapAmbientClientSlots(lua_State* lpLua)
{
	lua_pushinteger(lpLua, gCustomMap.GetAmbientClientSlots());
	return 1;
}
