#ifndef LUAGAMESCRIPT_H
#define LUAGAMESCRIPT_H

#include "MuLua.h"
#include <memory>
#include <unordered_map>

// S22 loading context checked by sub_10D4C400. Registration is allowed only
// while loading the corresponding file, never from a dispatched handler.
enum eLuaGameScriptKind
{
	LUA_GAME_SCRIPT_NONE = 0,
	LUA_GAME_SCRIPT_MAP = 1,
	LUA_GAME_SCRIPT_MONSTER = 2,
};

enum eLuaGameScriptLimit
{
	MAX_LUA_MAP_OBJECT_TYPES = 1000,
	MAX_LUA_GAME_MODELS = 3000,
	MAX_LUA_GAME_SOUNDS = 1000,
	LUA_GAME_FIRST_SOUND = 10000,
	LUA_GAME_AMBIENT_COUNT = 10,
	LUA_GAME_BOID_COUNT = 40,
};

// Native16-byte result of10D50CC0/10D50C00. Registry refs, not function or
// main pointers; -2 (LUA_NOREF) also caches a missing/failed monster script.
struct LUA_MONSTER_HANDLERS
{
	int iCreate;
	int iRender;
	int iRenderPost;
	int iAttack;

	LUA_MONSTER_HANDLERS();
};

// Borrowed main data exposed by native Monster userdata10D4C720. Model is
// the existing main BMD; Character contains its existing OBJECT at+325C.
// Optional draw pointers belong to the active main render call only.
// This is a Lua handle, not another CHARACTER/OBJECT/BMD/math definition.
struct LUA_GAME_MONSTER_VIEW
{
	BYTE* lpCharacter;
	BYTE* lpModel;
	int* lpRenderFlags;
	float* lpBright;
};

// Local metadata for the exact primitive accesses of Object/Monster __index
// and __newindex. Offsets refer to borrowed main storage, never to a copied
// or reconstructed C++ OBJECT. Float values retain main units; booleans use
// Lua truth, and signed/unsigned byte/word distinctions are kept explicitly.
enum eLuaGamePropertyType
{
	LUA_GAME_PROPERTY_INT,
	LUA_GAME_PROPERTY_FLOAT,
	LUA_GAME_PROPERTY_BOOL,
	LUA_GAME_PROPERTY_SIGNED_BYTE,
	LUA_GAME_PROPERTY_WORD,
	LUA_GAME_PROPERTY_SIGNED_WORD,
	LUA_GAME_PROPERTY_POINTER,
	LUA_GAME_PROPERTY_BYTE,
};

struct LUA_GAME_PROPERTY
{
	const char* lpszName;
	unsigned int iOffset;
	eLuaGamePropertyType Type;
	bool bWritable;
};

// Native Monster properties select one of four borrowed bases. The optional
// render pointers have no value outside their corresponding main draw call.
enum eLuaGameMonsterStorage
{
	LUA_GAME_MONSTER_CHARACTER,
	LUA_GAME_MONSTER_MODEL,
	LUA_GAME_MONSTER_RENDER_FLAGS,
	LUA_GAME_MONSTER_BRIGHT,
};

struct LUA_GAME_MONSTER_PROPERTY
{
	LUA_GAME_PROPERTY Property;
	eLuaGameMonsterStorage Storage;
};

// IGC_dump.dll RTTI .?AVCLuaGameScript@@10EE8AFC, vtable10E88354,
// owner10FA2E30. One Game VM, independent of LuaManager UI, is rebuilt on
// map/enable changes. Monster handler sets are loaded once per type/map.
class CLuaGameScript
{
public:
	CLuaGameScript();
	virtual ~CLuaGameScript();
	void UpdateContext();
	void Reset(int iMap = -1);
	void OnObject(BYTE* lpObject);
	void OnUpdate();
	void OnRender();
	void OnRenderWorld();
	LUA_MONSTER_HANDLERS GetMonsterHandlers(int iMonster);
	void OnMonsterCreate(int iMonster, BYTE* lpCharacter);
	int OnMonsterAttack(BYTE* lpCharacter, int iMonster);
	bool OnMonsterRender(int iRef, BYTE* lpCharacter, BYTE* lpObject, BYTE* lpModel, int* lpRenderFlags, float* lpBright);
	bool OnMonsterRenderPost(int iRef, BYTE* lpCharacter, BYTE* lpObject, BYTE* lpModel);

private:
	bool EnsureState();
	LUA_MONSTER_HANDLERS LoadHandlers(eLuaGameScriptKind Kind, int iId);
	void RegisterBindings();
	int CreateMethodTable(const luaL_Reg* lpMethods);
	void RegisterTable(const char* lpszName, const luaL_Reg* lpMethods);
	void RegisterMetatable(const char* lpszName, lua_CFunction Index, lua_CFunction NewIndex);
	bool Call(int iArguments, int iResults, const char* lpszName);
	void PushObject(BYTE* lpObject);
	void PushMonster(BYTE* lpCharacter, BYTE* lpModel, int* lpRenderFlags, float* lpBright);
	void FinishBillboards();
	void FinishRenderMatrices(size_t iDepth);	// Local cleanup of explicit BMD Begin/End scopes.
	void ReplaceRef(int* lpRef, int iRef);
	static CLuaGameScript* GetOwner(lua_State* lpLua);
	static void CheckLoadContext(lua_State* lpLua, eLuaGameScriptKind Kind, const char* lpszName);
	static int SetHandler(lua_State* lpLua, eLuaGameScriptKind Kind, const char* lpszName, int* lpRef);
	static BYTE* CheckObject(lua_State* lpLua, int iArgument);
	static LUA_GAME_MONSTER_VIEW* CheckMonster(lua_State* lpLua, int iArgument);
	static int PushProperty(lua_State* lpLua, BYTE* lpStorage, const LUA_GAME_PROPERTY* lpProperty);
	static void WriteProperty(lua_State* lpLua, BYTE* lpStorage, const LUA_GAME_PROPERTY* lpProperty);
	static float OptionalNumber(lua_State* lpLua, int iArgument, float fDefault);
	static int OptionalInteger(lua_State* lpLua, int iArgument, int iDefault);
	static void ReadObjectPosition(lua_State* lpLua, BYTE* lpObject, int iArgument, float* lpPosition);
	static int ObjectIndex(lua_State* lpLua);
	static int ObjectNewIndex(lua_State* lpLua);
	static int MonsterIndex(lua_State* lpLua);
	static int MonsterNewIndex(lua_State* lpLua);
	static int CollectView(lua_State* lpLua);

	static int MapRegisterObject(lua_State* lpLua);
	static int MapOnObject(lua_State* lpLua);
	static int MapOnUpdate(lua_State* lpLua);
	static int MapOnRender(lua_State* lpLua);
	static int MapOnRenderWorld(lua_State* lpLua);
	static int MapFog(lua_State* lpLua);
	static int MapRenderPlane(lua_State* lpLua);
	static int MapRenderBillboard(lua_State* lpLua);
	static int MapBeginBillboards(lua_State* lpLua);
	static int MapBillboard(lua_State* lpLua);
	static int MapBeam(lua_State* lpLua);
	static int MapEndBillboards(lua_State* lpLua);
	static int MapRenderOverlay(lua_State* lpLua);
	static int MapRenderRect(lua_State* lpLua);
	static int MapHeroPosition(lua_State* lpLua);
	static int MapSpawnParticle(lua_State* lpLua);
	static int MapAmbient(lua_State* lpLua);
	static int MapAmbientCount(lua_State* lpLua);
	static int MapAmbientClientSlots(lua_State* lpLua);
	static int MapMoveAmbient(lua_State* lpLua);
	static int MapTerrainHeight(lua_State* lpLua);
	static int MapTerrainWall(lua_State* lpLua);
	static int MapLoadImage(lua_State* lpLua);
	static int MapImageTexture(lua_State* lpLua);
	static int MapLoadModel(lua_State* lpLua);
	static int MapClientModel(lua_State* lpLua);
	static int WorldTime(lua_State* lpLua);
	static int MapAddTerrainLight(lua_State* lpLua);
	static int MapPlaySound(lua_State* lpLua);
	static int MapLoadSound(lua_State* lpLua);
	static int MapSpawnJoint(lua_State* lpLua);
	static int MapBoid(lua_State* lpLua);
	static int MapBoidCount(lua_State* lpLua);

	static int MonsterSetBodyLight(lua_State* lpLua);
	static int MonsterBeginRender(lua_State* lpLua);
	static int MonsterRenderMesh(lua_State* lpLua);
	static int MonsterEndRender(lua_State* lpLua);
	static int MonsterTextureIndex(lua_State* lpLua);
	static int MonsterSpawnSkillEffect(lua_State* lpLua);
	static int MonsterTargetPosition(lua_State* lpLua);
	static int MonsterShootArrow(lua_State* lpLua);
	static int MonsterSetWeapon(lua_State* lpLua);
	static int MonsterOnRender(lua_State* lpLua);
	static int MonsterOnRenderPost(lua_State* lpLua);
	static int MonsterOnCreate(lua_State* lpLua);
	static int MonsterOnAttack(lua_State* lpLua);

	static int ObjectSpawnParticle(lua_State* lpLua);
	static int ObjectSpawnSprite(lua_State* lpLua);
	static int ObjectSpawnEffect(lua_State* lpLua);
	static int ObjectSpawnJoint(lua_State* lpLua);
	static int ObjectTransformPosition(lua_State* lpLua);
	static int ObjectSetAction(lua_State* lpLua);
	static int ObjectSetLight(lua_State* lpLua);
	static int ObjectAddTerrainLight(lua_State* lpLua);
	static int ObjectSetTexCoord(lua_State* lpLua);
	static int ObjectGetPosition(lua_State* lpLua);

	std::unique_ptr<MULua> m_State;
	int m_iMap;
	bool m_bEnabled;
	eLuaGameScriptKind m_LoadKind;
	LUA_MONSTER_HANDLERS m_LoadingHandlers;
	std::unordered_map<int, LUA_MONSTER_HANDLERS> m_MonsterHandlers;
	BYTE m_ObjectTypes[MAX_LUA_MAP_OBJECT_TYPES];
	int m_iMapObjectRef;
	int m_iMapUpdateRef;
	int m_iMapRenderRef;
	int m_iMapRenderWorldRef;
	int m_iObjectRef;
	int m_iMonsterRef;
	int m_iObjectMethodsRef;
	int m_iMonsterMethodsRef;
	float m_BillboardAxes[3][3];	// Right/up/forward snapshot of the main camera4CF20.
	std::vector<BYTE*> m_RenderModels;	// Borrowed BMD owners of main glPushMatrix calls, no matrix data.
	int m_iBillboardTexture;	// -1 outside BeginBillboards; cleanup4C4A0.
};

extern CLuaGameScript gLuaGameScript;

#endif
