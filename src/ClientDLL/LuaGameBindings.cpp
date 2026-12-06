#include "stdafx.h"
#include "LuaGameScript.h"
#include "LuaConsole.h"



// Local closure ownership for native C bindings4C400/4C880. The SDK does
// not dereference the reference DLL's globals or mix UI/Game Lua states.
CLuaGameScript* CLuaGameScript::GetOwner(lua_State* lpLua)
{
	return static_cast<CLuaGameScript*>(lua_touserdata(lpLua, lua_upvalueindex(1)));
}

// S22 IGC_dump.dll sub_10D4C540, method table construction. Local closures
// carry this SDK owner instead of the original process-global addresses.
int CLuaGameScript::CreateMethodTable(const luaL_Reg* lpMethods)
{
	lua_State* lpLua = this->m_State->GetLua();

	lua_newtable(lpLua);

	for (const luaL_Reg* lpMethod = lpMethods; lpMethod->name != NULL; lpMethod++)
	{
		lua_pushlightuserdata(lpLua, this);
		lua_pushcclosure(lpLua, lpMethod->func, 1);
		lua_setfield(lpLua, -2, lpMethod->name);
	}

	return luaL_ref(lpLua, LUA_REGISTRYINDEX);
}

// S22 IGC_dump.dll sub_10D4C4E0, named global table portion.
void CLuaGameScript::RegisterTable(const char* lpszName, const luaL_Reg* lpMethods)
{
	lua_State* lpLua = this->m_State->GetLua();

	lua_newtable(lpLua);

	for (const luaL_Reg* lpMethod = lpMethods; lpMethod->name != NULL; lpMethod++)
	{
		lua_pushlightuserdata(lpLua, this);
		lua_pushcclosure(lpLua, lpMethod->func, 1);
		lua_setfield(lpLua, -2, lpMethod->name);
	}

	lua_setglobal(lpLua, lpszName);
}

// Local registration helper for native4C880 Object/Monster metatables.
// __gc is the original no-op23280: main retains every borrowed allocation.
void CLuaGameScript::RegisterMetatable(const char* lpszName, lua_CFunction Index, lua_CFunction NewIndex)
{
	lua_State* lpLua = this->m_State->GetLua();

	luaL_newmetatable(lpLua, lpszName);
	lua_pushlightuserdata(lpLua, this);
	lua_pushcclosure(lpLua, Index, 1);
	lua_setfield(lpLua, -2, "__index");
	lua_pushlightuserdata(lpLua, this);
	lua_pushcclosure(lpLua, NewIndex, 1);
	lua_setfield(lpLua, -2, "__newindex");
	lua_pushcfunction(lpLua, CLuaGameScript::CollectView);
	lua_setfield(lpLua, -2, "__gc");
	lua_pop(lpLua, 1);
}

// S22 IGC_dump.dll sub_10D4C880, tables10E88158/10E881B0/10E882C0/
// 10E88310; global helpers4C290. Original spellings and shared Object and
// Monster userdata are retained, with separate registry identity in this VM.
void CLuaGameScript::RegisterBindings()
{
	lua_State* lpLua = this->m_State->GetLua();

	const luaL_Reg ObjectMethods[] =
	{
		{ "SpawnParticle", CLuaGameScript::ObjectSpawnParticle },
		{ "SpawnSprite", CLuaGameScript::ObjectSpawnSprite },
		{ "SpawnEffect", CLuaGameScript::ObjectSpawnEffect },
		{ "SpawnJoint", CLuaGameScript::ObjectSpawnJoint },
		{ "TransformPosition", CLuaGameScript::ObjectTransformPosition },
		{ "SetAction", CLuaGameScript::ObjectSetAction },
		{ "SetLight", CLuaGameScript::ObjectSetLight },
		{ "AddTerrainLight", CLuaGameScript::ObjectAddTerrainLight },
		{ "SetTexCoord", CLuaGameScript::ObjectSetTexCoord },
		{ "GetPosition", CLuaGameScript::ObjectGetPosition },
		{ NULL, NULL },
	};

	const luaL_Reg MapMethods[] =
	{
		{ "RegisterObject", CLuaGameScript::MapRegisterObject },
		{ "OnObject", CLuaGameScript::MapOnObject },
		{ "OnUpdate", CLuaGameScript::MapOnUpdate },
		{ "OnRender", CLuaGameScript::MapOnRender },
		{ "OnRenderWorld", CLuaGameScript::MapOnRenderWorld },
		{ "Fog", CLuaGameScript::MapFog },
		{ "RenderPlane", CLuaGameScript::MapRenderPlane },
		{ "RenderBillboard", CLuaGameScript::MapRenderBillboard },
		{ "BeginBillboards", CLuaGameScript::MapBeginBillboards },
		{ "Billboard", CLuaGameScript::MapBillboard },
		{ "Beam", CLuaGameScript::MapBeam },
		{ "EndBillboards", CLuaGameScript::MapEndBillboards },
		{ "RenderOverlay", CLuaGameScript::MapRenderOverlay },
		{ "RenderRect", CLuaGameScript::MapRenderRect },
		{ "HeroPosition", CLuaGameScript::MapHeroPosition },
		{ "SpawnParticle", CLuaGameScript::MapSpawnParticle },
		{ "Ambient", CLuaGameScript::MapAmbient },
		{ "AmbientCount", CLuaGameScript::MapAmbientCount },
		{ "AmbientClientSlots", CLuaGameScript::MapAmbientClientSlots },
		{ "MoveAmbient", CLuaGameScript::MapMoveAmbient },
		{ "TerrainHeight", CLuaGameScript::MapTerrainHeight },
		{ "TerrainWall", CLuaGameScript::MapTerrainWall },
		{ "LoadImage", CLuaGameScript::MapLoadImage },
		{ "ImageTexture", CLuaGameScript::MapImageTexture },
		{ "LoadModel", CLuaGameScript::MapLoadModel },
		{ "ClientModel", CLuaGameScript::MapClientModel },
		{ "WorldTime", CLuaGameScript::WorldTime },
		{ "AddTerrainLight", CLuaGameScript::MapAddTerrainLight },
		{ "PlaySound", CLuaGameScript::MapPlaySound },
		{ "LoadSound", CLuaGameScript::MapLoadSound },
		{ "SpawnJoint", CLuaGameScript::MapSpawnJoint },
		{ "Boid", CLuaGameScript::MapBoid },
		{ "BoidCount", CLuaGameScript::MapBoidCount },
		{ NULL, NULL },
	};

	const luaL_Reg MonsterMethods[] =
	{
		{ "SetBodyLight", CLuaGameScript::MonsterSetBodyLight },
		{ "BeginRender", CLuaGameScript::MonsterBeginRender },
		{ "RenderMesh", CLuaGameScript::MonsterRenderMesh },
		{ "EndRender", CLuaGameScript::MonsterEndRender },
		{ "TextureIndex", CLuaGameScript::MonsterTextureIndex },
		{ "SpawnSkillEffect", CLuaGameScript::MonsterSpawnSkillEffect },
		{ "TargetPosition", CLuaGameScript::MonsterTargetPosition },
		{ "ShootArrow", CLuaGameScript::MonsterShootArrow },
		{ "SetWeapon", CLuaGameScript::MonsterSetWeapon },
		{ NULL, NULL },
	};

	const luaL_Reg MonsterCallbacks[] =
	{
		{ "OnRender", CLuaGameScript::MonsterOnRender },
		{ "OnRenderPost", CLuaGameScript::MonsterOnRenderPost },
		{ "OnCreate", CLuaGameScript::MonsterOnCreate },
		{ "OnAttack", CLuaGameScript::MonsterOnAttack },
		{ "WorldTime", CLuaGameScript::WorldTime },
		{ NULL, NULL },
	};

	MULua::RegisterCommonGlobals(lpLua);
	this->RegisterMetatable("Object", CLuaGameScript::ObjectIndex, CLuaGameScript::ObjectNewIndex);
	this->m_iObjectMethodsRef = this->CreateMethodTable(ObjectMethods);

	BYTE** lpObject = static_cast<BYTE**>(lua_newuserdata(lpLua, sizeof(BYTE*)));

	*lpObject = NULL;
	luaL_getmetatable(lpLua, "Object");
	lua_setmetatable(lpLua, -2);
	this->m_iObjectRef = luaL_ref(lpLua, LUA_REGISTRYINDEX);
	this->RegisterTable("Map", MapMethods);
	this->RegisterMetatable("Monster", CLuaGameScript::MonsterIndex, CLuaGameScript::MonsterNewIndex);
	this->m_iMonsterMethodsRef = this->CreateMethodTable(MonsterMethods);
	this->RegisterTable("Monster", MonsterCallbacks);

	LUA_GAME_MONSTER_VIEW* lpMonster = static_cast<LUA_GAME_MONSTER_VIEW*>(lua_newuserdata(lpLua, sizeof(LUA_GAME_MONSTER_VIEW)));

	memset(lpMonster, 0, sizeof(LUA_GAME_MONSTER_VIEW));
	luaL_getmetatable(lpLua, "Monster");
	lua_setmetatable(lpLua, -2);
	this->m_iMonsterRef = luaL_ref(lpLua, LUA_REGISTRYINDEX);
}

// S22 IGC_dump.dll sub_10D4C400: report load-time misuse separately from
// registering a Map callback in a Monster file (and vice versa).
void CLuaGameScript::CheckLoadContext(lua_State* lpLua, eLuaGameScriptKind Kind, const char* lpszName)
{
	CLuaGameScript* lpScript = CLuaGameScript::GetOwner(lpLua);

	if (lpScript->m_LoadKind == Kind)
	{
		return;
	}

	if (lpScript->m_LoadKind == LUA_GAME_SCRIPT_NONE)
	{
		luaL_error(lpLua, "%s may only be called while the script loads, not from inside a handler", lpszName);
		return;
	}

	const char* lpszRequired = (Kind == LUA_GAME_SCRIPT_MAP) ? "map" : "monster";
	const char* lpszCurrent = (lpScript->m_LoadKind == LUA_GAME_SCRIPT_MAP) ? "map" : "monster";

	luaL_error(lpLua, "%s belongs to %s scripts - this is a %s script", lpszName, lpszRequired, lpszCurrent);
}

// Local common portion of native4D8C0/4D910/4D960/4D9B0 and4E670..
// 4E760, using the original function-only registration and512F0 replacement.
int CLuaGameScript::SetHandler(lua_State* lpLua, eLuaGameScriptKind Kind, const char* lpszName, int* lpRef)
{
	CLuaGameScript::CheckLoadContext(lpLua, Kind, lpszName);
	luaL_checktype(lpLua, 1, LUA_TFUNCTION);
	lua_pushvalue(lpLua, 1);

	int iRef = luaL_ref(lpLua, LUA_REGISTRYINDEX);

	CLuaGameScript::GetOwner(lpLua)->ReplaceRef(lpRef, iRef);
	return 0;
}

// S22 IGC_dump.dll sub_10D4DA30 -> sub_10D512D0, unsigned0..999.
int CLuaGameScript::MapRegisterObject(lua_State* lpLua)
{
	CLuaGameScript::CheckLoadContext(lpLua, LUA_GAME_SCRIPT_MAP, "Map.RegisterObject");

	unsigned int iType = static_cast<unsigned int>(luaL_checkinteger(lpLua, 1));

	if (iType < MAX_LUA_MAP_OBJECT_TYPES)
	{
		CLuaGameScript::GetOwner(lpLua)->m_ObjectTypes[iType] = 1;
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4D8C0 -> sub_10D514E0.
int CLuaGameScript::MapOnObject(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MAP, "Map.OnObject", &CLuaGameScript::GetOwner(lpLua)->m_iMapObjectRef);
}

// S22 IGC_dump.dll sub_10D4D9B0 -> sub_10D51550.
int CLuaGameScript::MapOnUpdate(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MAP, "Map.OnUpdate", &CLuaGameScript::GetOwner(lpLua)->m_iMapUpdateRef);
}

// S22 IGC_dump.dll sub_10D4D910 -> sub_10D51530.
int CLuaGameScript::MapOnRender(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MAP, "Map.OnRender", &CLuaGameScript::GetOwner(lpLua)->m_iMapRenderRef);
}

// S22 IGC_dump.dll sub_10D4D960 -> sub_10D51540.
int CLuaGameScript::MapOnRenderWorld(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MAP, "Map.OnRenderWorld", &CLuaGameScript::GetOwner(lpLua)->m_iMapRenderWorldRef);
}

// S22 IGC_dump.dll sub_10D4E6C0 -> sub_10D51510.
int CLuaGameScript::MonsterOnCreate(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MONSTER, "Monster.OnCreate", &CLuaGameScript::GetOwner(lpLua)->m_LoadingHandlers.iCreate);
}

// S22 IGC_dump.dll sub_10D4E710 -> sub_10D51520.
int CLuaGameScript::MonsterOnRender(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MONSTER, "Monster.OnRender", &CLuaGameScript::GetOwner(lpLua)->m_LoadingHandlers.iRender);
}

// S22 IGC_dump.dll sub_10D4E760 -> sub_10D51500.
int CLuaGameScript::MonsterOnRenderPost(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MONSTER, "Monster.OnRenderPost", &CLuaGameScript::GetOwner(lpLua)->m_LoadingHandlers.iRenderPost);
}

// S22 IGC_dump.dll sub_10D4E670 -> sub_10D514F0.
int CLuaGameScript::MonsterOnAttack(lua_State* lpLua)
{
	return CLuaGameScript::SetHandler(lpLua, LUA_GAME_SCRIPT_MONSTER, "Monster.OnAttack", &CLuaGameScript::GetOwner(lpLua)->m_LoadingHandlers.iAttack);
}

// S22 IGC_dump.dll sub_10D4C640: default only for absent/nil values;
// every other Lua type uses lua_tonumber, retaining float precision.
float CLuaGameScript::OptionalNumber(lua_State* lpLua, int iArgument, float fDefault)
{
	return lua_isnoneornil(lpLua, iArgument) ? fDefault : static_cast<float>(lua_tonumber(lpLua, iArgument));
}

// S22 IGC_dump.dll sub_10D4C680: corresponding integer conversion.
int CLuaGameScript::OptionalInteger(lua_State* lpLua, int iArgument, int iDefault)
{
	return lua_isnoneornil(lpLua, iArgument) ? iDefault : static_cast<int>(lua_tointeger(lpLua, iArgument));
}

// S22 IGC_dump.dll sub_10D4C7A0: optional x/y/z use the existing main
// Object.Position components as defaults, without another vector class.
void CLuaGameScript::ReadObjectPosition(lua_State* lpLua, BYTE* lpObject, int iArgument, float* lpPosition)
{
	for (int i = 0; i < 3; i++)
	{
		DWORD dwDefaultBits;

		memcpy(&dwDefaultBits, lpObject + 0x158 + i * sizeof(float), sizeof(dwDefaultBits));

		if (lua_isnoneornil(lpLua, iArgument + i))
		{
			// Native MOVSS preserves every default bit, including a signaling NaN.
			memcpy(&lpPosition[i], &dwDefaultBits, sizeof(dwDefaultBits));
		}
		else
		{
			lpPosition[i] = static_cast<float>(lua_tonumber(lpLua, iArgument + i));
		}
	}
}




