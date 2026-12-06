//////////////////////////////////////////////////////////////////////
// LuaApi.h
// S22 Lua API (dump: CLuaWrapper, LuaWrapper.h, sol2 + Lua 5.4; LuaManager registers it in every Lua context).
// Documented by the suite in Data\Plugins\LuaAPI\Defines (GlobalFunctions.lua, Structs.lua, Enums.lua).
// Implemented here over the Lua 5.4.8 C API (Library\lua54, 5.2 integer semantics kept by LuaCompat54.h): tables (Server, Object, Player, Coin, Combat, Stats, Inventory, Item,
// Monster, NPC, Buff, Skill, Viewport, Move, Party, Message, Utility, Log, Lang, Formula, CashShop, ActionTick) and
// userdata with fields / methods (Object, userData, ItemInfo, ItemAttr, MonsterAttr, CreateItemInfo, CashShopItemInfo,
// CashShopItemList, WarpData). The plugin only tables (Timer, Scheduler, EventMonsterTracker, DB, UI, Net) are in
// LuaPlugin.cpp.
#ifndef LUAAPI_H
#define LUAAPI_H

#pragma once

class CItem;
struct OBJECTSTRUCT;

// int field of a userdata struct, exposed as ud.Name
struct LUA_API_FIELD
{
	const char * szName;
	size_t iOffset;
};

#define LUA_API_FIELD_DEF(T, F)	{ #F, offsetof(T, F) }

// property of a userdata type: getter pushes one value, setter (NULL = read-only) reads the value at iArg
struct LUA_API_PROPERTY
{
	const char * szName;
	void (*Get)(lua_State * L, void * lpData);
	void (*Set)(lua_State * L, void * lpData, int iArg);
};

// resolves the userdata block to the data the properties read (NULL = the object is gone)
typedef void * (*LUA_API_RESOLVE)(void * lpUserData);

// registers every common table in a state (all Lua contexts, like the dump LuaManager)
void LuaApi_RegisterCommon(lua_State * L);

// userdata with int fields + methods: creates the metatable szType with __index/__newindex
void LuaApi_RegisterUserType(lua_State * L, const char * szType, const LUA_API_FIELD * lpFields, const luaL_Reg * lpMethods);

// userdata with properties + methods
void LuaApi_RegisterPropertyType(lua_State * L, const char * szType, const LUA_API_PROPERTY * lpProps, const luaL_Reg * lpMethods, LUA_API_RESOLVE lpResolve);

// pushes a new userdata of szType holding a copy of lpData
void * LuaApi_PushUserData(lua_State * L, const char * szType, const void * lpData, size_t iSize);

// S22 object userdata ("Player Structure" of the plugin, Structs.lua Object / userData)
#define LUA_API_OBJECT_TYPE		"Object"
#define LUA_API_USERDATA_TYPE	"UserData"
#define LUA_API_ITEM_TYPE		"ItemInfo"			// CItem *
#define LUA_API_ITEMATTR_TYPE	"ItemAttr"			// ITEM_ATTRIBUTE *
#define LUA_API_MONATTR_TYPE	"MonsterAttr"		// MONSTER_ATTRIBUTE *
#define LUA_API_CREATEITEM_TYPE	"CreateItemInfo"	// LUA_CREATE_ITEM_INFO (copy, CreateItemInfo.new())
#define LUA_API_CSITEMINFO_TYPE	"CashShopItemInfo"
#define LUA_API_CSITEMLIST_TYPE	"CashShopItemList"
#define LUA_API_WARPDATA_TYPE	"WarpData"			// MOVE_COMMAND_DATA *
#define LUA_API_TICKCOUNT_TYPE	"ActionTickCount"

void LuaApi_PushObject(lua_State * L, int aIndex);
int LuaApi_ToObjectIndex(lua_State * L, int iArg);	// -1 when not an object (also accepts an index number)
// SDK item userdata: first pointer is shared with existing property/method
// resolution; optional owned copy keeps async event-sale values alive after
// the queued native1405E1C20-style value capture has finished.
struct LUA_API_ITEM_HANDLE
{
	CItem* lpItem;
	CItem* lpOwnedItem;
};

void LuaApi_PushItem(lua_State * L, CItem * lpItem);
void LuaApi_PushItemCopy(lua_State* lpLua, const CItem* lpItem);	// nil when NULL
CItem * LuaApi_ToItem(lua_State * L, int iArg);
void LuaApi_PushWarpData(lua_State * L, void * lpMoveData);
void LuaApi_PushCashShopItemList(lua_State * L, void * lpItemList);
void LuaApi_PushCashShopItemInfo(lua_State * L, void * lpItemInfo);

// level up points of a class (Server.GetClassPointsPerLevel)
int LuaApi_GetClassPointsPerLevel(int iClass);

// 1-based array access helper for Get/Set methods (GetExc(i), SetSocket(i, v)...)
int LuaApi_GetArray(lua_State * L, const char * szType, size_t iOffset, int iCount);
int LuaApi_SetArray(lua_State * L, const char * szType, size_t iOffset, int iCount);

// int argument that may also be a boolean
int LuaApi_ToInt(lua_State * L, int iArg);

// ActionTick: three named tick counters per object (dump stLuaTickCount, OBJECTSTRUCT "LuaTickCount")
#define LUA_ACTION_TICK_COUNT	3

struct LUA_ACTION_TICK
{
	char szName[16];
	DWORD64 dwTick;
};

LUA_ACTION_TICK * LuaApi_GetActionTick(int aIndex, int iTimer);
void LuaApi_ClearActionTicks(int aIndex);

// Player.CheckItemAction result (Enums.ItemActionBlock)
enum LUA_ITEM_ACTION_BLOCK
{
	LUA_ITEM_ACTION_OK = 0,
	LUA_ITEM_ACTION_BAD_INDEX = 1,
	LUA_ITEM_ACTION_SECURITY = 2,
	LUA_ITEM_ACTION_MAP_MOVE = 3,
	LUA_ITEM_ACTION_LOGOUT = 4,
	LUA_ITEM_ACTION_PERSONAL_SHOP = 5,
	LUA_ITEM_ACTION_GREMORY_WAIT = 6,
	LUA_ITEM_ACTION_STORE_WAIT = 7,
	LUA_ITEM_ACTION_BATTLE_CORE = 8,
	LUA_ITEM_ACTION_IF_STATE = 9,
	LUA_ITEM_ACTION_MINING = 10,
	LUA_ITEM_ACTION_DUEL = 11,
	LUA_ITEM_ACTION_TRANSACTION = 12,
};

int LuaApi_CheckItemAction(struct OBJECTSTRUCT * lpObj);

#endif
