#include "stdafx.h"
#include "LuaGameScript.h"
#include "Config.h"
#include "CustomMap.h"
#include "MapAttrExt.h"
#include "MainGame.h"
#include "LuaConsole.h"

CLuaGameScript gLuaGameScript;

// S22 IGC_dump.dll sub_10D507A0/10D50CC0: four LUA_NOREF values at10E884DC.
LUA_MONSTER_HANDLERS::LUA_MONSTER_HANDLERS()
{
	this->iCreate = LUA_NOREF;
	this->iRender = LUA_NOREF;
	this->iRenderPost = LUA_NOREF;
	this->iAttack = LUA_NOREF;
}

// S22 IGC_dump.dll sub_10D507A0: no VM/map, loading context0, no handlers
// and 1000 unregistered map-object types. SDK owns the state, not its ABI.
CLuaGameScript::CLuaGameScript()
{
	memset(this->m_ObjectTypes, 0, sizeof(this->m_ObjectTypes));
	this->m_iMap = -1;
	this->m_bEnabled = false;
	this->m_LoadKind = LUA_GAME_SCRIPT_NONE;
	this->m_iMapObjectRef = LUA_NOREF;
	this->m_iMapUpdateRef = LUA_NOREF;
	this->m_iMapRenderRef = LUA_NOREF;
	this->m_iMapRenderWorldRef = LUA_NOREF;
	this->m_iObjectRef = LUA_NOREF;
	this->m_iMonsterRef = LUA_NOREF;
	this->m_iObjectMethodsRef = LUA_NOREF;
	this->m_iMonsterMethodsRef = LUA_NOREF;
	this->m_iBillboardTexture = -1;
}

// S22 IGC_dump.dll sub_10D50570: handler cache precedes VM destruction.
// SDK shutdown never calls main/GL after those external owners have died.
CLuaGameScript::~CLuaGameScript()
{
	this->m_MonsterHandlers.clear();
	this->m_State.reset();
}

// S22 IGC_dump.dll sub_10D509F0: lazily create the separate Game state,
// register4C880, install the private require root and configured gsc key.
// Local handoff obtains it from the original CCustomMap29E60 owner.
bool CLuaGameScript::EnsureState()
{
	if (this->m_State != NULL)
	{
		return true;
	}

	if (g_Config.GetOption6B() == false)
	{
		return false;
	}

	this->m_State = std::make_unique<MULua>();

	if (this->m_State->Initialize() == false)
	{
		this->m_State.reset();
		return false;
	}

	BYTE ScriptKey[CUSTOM_MAP_SCRIPT_KEY_SIZE]{};
	bool bHasScriptKey = gCustomMap.GetScriptKey(ScriptKey);

	this->m_State->AddSearchPath(".\\Data\\Custom\\Scripts\\Game");
	this->m_State->SetScriptKey(bHasScriptKey ? ScriptKey : NULL, "gsc");
	SecureZeroMemory(ScriptKey, sizeof(ScriptKey));
	this->m_State->SetDevMode(g_Config.GetOption6A());
	this->RegisterBindings();
	return true;
}

// S22 IGC_dump.dll sub_10D51390: changing maps invalidates all per-map
// refs and the negative monster cache, then destroys the old VM together.
void CLuaGameScript::Reset(int iMap)
{
	this->FinishBillboards();
	this->FinishRenderMatrices(0);
	this->m_iMap = iMap;
	this->m_LoadKind = LUA_GAME_SCRIPT_NONE;
	this->m_LoadingHandlers = LUA_MONSTER_HANDLERS();
	this->m_MonsterHandlers.clear();
	memset(this->m_ObjectTypes, 0, sizeof(this->m_ObjectTypes));
	this->m_iMapObjectRef = LUA_NOREF;
	this->m_iMapUpdateRef = LUA_NOREF;
	this->m_iMapRenderRef = LUA_NOREF;
	this->m_iMapRenderWorldRef = LUA_NOREF;
	this->m_iObjectRef = LUA_NOREF;
	this->m_iMonsterRef = LUA_NOREF;
	this->m_iObjectMethodsRef = LUA_NOREF;
	this->m_iMonsterMethodsRef = LUA_NOREF;
	this->m_State.reset();
}

// S22 IGC_dump.dll sub_10D51560: enable change forces context-1; a new
// nonnegative map loads Maps\id exactly once when custom maps are enabled.
void CLuaGameScript::UpdateContext()
{
	bool bEnabled = g_Config.GetOption6B();
	int iMap = *(int*)MAIN_MAP_NUMBER;

	if (this->m_bEnabled != bEnabled)
	{
		this->m_bEnabled = bEnabled;
		this->Reset(-1);
	}

	if (this->m_iMap != iMap)
	{
		this->Reset(iMap);

		if (bEnabled && iMap >= 0)
		{
			this->LoadHandlers(LUA_GAME_SCRIPT_MAP, iMap);
		}
	}

	if (this->m_State != NULL)
	{
		this->m_State->SetDevMode(g_Config.GetOption6A());
	}
}

// S22 IGC_dump.dll sub_10D50CC0: scoped loading context, exact Game path
// and four collected monster refs. A failed file does not invent handlers;
// registrations actually made before its error retain native semantics.
// sub_10D51410: after a failed load, diagnose any present .lua/.gsc/.lsc
// independently of dev mode/key selection. This helper is folded here.
LUA_MONSTER_HANDLERS CLuaGameScript::LoadHandlers(eLuaGameScriptKind Kind, int iId)
{
	if (this->EnsureState() == false)
	{
		return LUA_MONSTER_HANDLERS();
	}

	const char* lpszFolder = (Kind == LUA_GAME_SCRIPT_MAP) ? "Maps" : "Monsters";
	char szPath[MAX_PATH]{};

	sprintf_s(szPath, ".\\Data\\Custom\\Scripts\\Game\\%s\\%d", lpszFolder, iId);
	this->m_LoadKind = Kind;
	this->m_LoadingHandlers = LUA_MONSTER_HANDLERS();

	int iResult = this->m_State->LoadScript(szPath, true);

	this->FinishBillboards();
	this->FinishRenderMatrices(0);

	LUA_MONSTER_HANDLERS Handlers = this->m_LoadingHandlers;

	this->m_LoadKind = LUA_GAME_SCRIPT_NONE;
	this->m_LoadingHandlers = LUA_MONSTER_HANDLERS();

	if (iResult == MULUA_MODULE_LOADED)
	{
		gLuaConsole.Add(LUA_CONSOLE_COLOR_SUCCESS, "[Game] %s\\%d loaded", lpszFolder, iId);
	}
	else
	{
		const char* lpszExtension[] = { ".lua", ".gsc", ".lsc" };

		for (int i = 0; i < _countof(lpszExtension); i++)
		{
			char szCandidate[MAX_PATH]{};

			sprintf_s(szCandidate, "%s%s", szPath, lpszExtension[i]);

			if (GetFileAttributesA(szCandidate) != INVALID_FILE_ATTRIBUTES)
			{
				gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[Game] %s\\%d exists but did not load - check it for a syntax error", lpszFolder, iId);
				break;
			}
		}
	}

	return Handlers;
}

// S22 IGC_dump.dll sub_10D50C00: refresh context before looking up a
// type. Cache a missing/failed script as its four LUA_NOREFs until reset.
LUA_MONSTER_HANDLERS CLuaGameScript::GetMonsterHandlers(int iMonster)
{
	this->UpdateContext();

	if (iMonster < 0)
	{
		return LUA_MONSTER_HANDLERS();
	}

	std::unordered_map<int, LUA_MONSTER_HANDLERS>::iterator it = this->m_MonsterHandlers.find(iMonster);

	if (it != this->m_MonsterHandlers.end())
	{
		return it->second;
	}

	LUA_MONSTER_HANDLERS Handlers = this->LoadHandlers(LUA_GAME_SCRIPT_MONSTER, iMonster);

	this->m_MonsterHandlers.emplace(iMonster, Handlers);
	return Handlers;
}

// S22 IGC_dump.dll sub_10D4C4A0: close an unfinished immediate-mode batch
// after every protected handler/load and restore main's white vertex color.
void CLuaGameScript::FinishBillboards()
{
	if (this->m_iBillboardTexture >= 0)
	{
		glEnd();
		glColor3f(1.0f, 1.0f, 1.0f);
		this->m_iBillboardTexture = -1;
	}
}

// S22 IGC_dump.dll sub_10D509A0 and error path10D51340: always restore
// billboard state after pcall, report and remove an error, keep results on
// success. Lua errors do not escape into a main render/attack stack frame.
bool CLuaGameScript::Call(int iArguments, int iResults, const char* lpszName)
{
	lua_State* lpLua = this->m_State->GetLua();
	size_t iMatrixDepth = this->m_RenderModels.size();
	int iResult = lua_pcall(lpLua, iArguments, iResults, 0);

	this->FinishBillboards();

	if (iResult != 0)
	{
		this->FinishRenderMatrices(iMatrixDepth);
		const char* lpszError = lua_isstring(lpLua, -1) ? lua_tostring(lpLua, -1) : "unknown error";

		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[Game] %s: %s", lpszName, lpszError);
		lua_pop(lpLua, 1);
		return false;
	}

	return true;
}

// S22 IGC_dump.dll sub_10D4C770: the original registry holds one borrowed
// Object view, rebound before dispatch. It never owns/frees main storage.
void CLuaGameScript::PushObject(BYTE* lpObject)
{
	lua_State* lpLua = this->m_State->GetLua();

	lua_rawgeti(lpLua, LUA_REGISTRYINDEX, this->m_iObjectRef);

	BYTE** lpView = static_cast<BYTE**>(lua_touserdata(lpLua, -1));

	if (lpView != NULL)
	{
		*lpView = lpObject;
	}
}

// S22 IGC_dump.dll sub_10D4C720: rebind the single16-byte Monster view;
// renderer-owned flags/brightness are optional and are not cached by type.
void CLuaGameScript::PushMonster(BYTE* lpCharacter, BYTE* lpModel, int* lpRenderFlags, float* lpBright)
{
	lua_State* lpLua = this->m_State->GetLua();

	lua_rawgeti(lpLua, LUA_REGISTRYINDEX, this->m_iMonsterRef);

	LUA_GAME_MONSTER_VIEW* lpView = static_cast<LUA_GAME_MONSTER_VIEW*>(lua_touserdata(lpLua, -1));

	if (lpView != NULL)
	{
		lpView->lpCharacter = lpCharacter;
		lpView->lpModel = lpModel;
		lpView->lpRenderFlags = lpRenderFlags;
		lpView->lpBright = lpBright;
	}
}

// S22 IGC_dump.dll sub_10D50EF0: registered map type0..999 only.
void CLuaGameScript::OnObject(BYTE* lpObject)
{
	this->UpdateContext();

	if (lpObject == NULL || this->m_State == NULL || this->m_iMapObjectRef == LUA_NOREF)
	{
		return;
	}

	unsigned int iType = *(unsigned int*)(lpObject + 0x5C);

	if (iType >= MAX_LUA_MAP_OBJECT_TYPES || this->m_ObjectTypes[iType] == 0)
	{
		return;
	}

	lua_State* lpLua = this->m_State->GetLua();

	lua_rawgeti(lpLua, LUA_REGISTRYINDEX, this->m_iMapObjectRef);
	this->PushObject(lpObject);
	this->Call(1, 0, "Map.OnObject");
}

// S22 IGC_dump.dll sub_10D51000: update is also a map-context boundary.
void CLuaGameScript::OnUpdate()
{
	this->UpdateContext();

	if (this->m_State == NULL || this->m_iMapUpdateRef == LUA_NOREF)
	{
		return;
	}

	lua_rawgeti(this->m_State->GetLua(), LUA_REGISTRYINDEX, this->m_iMapUpdateRef);
	this->Call(0, 0, "Map.OnUpdate");
}

// S22 IGC_dump.dll sub_10D50F60: no arguments, no context reset mid-pass.
void CLuaGameScript::OnRender()
{
	if (this->m_State == NULL || this->m_iMapRenderRef == LUA_NOREF)
	{
		return;
	}

	lua_rawgeti(this->m_State->GetLua(), LUA_REGISTRYINDEX, this->m_iMapRenderRef);
	this->Call(0, 0, "Map.OnRender");
}

// S22 IGC_dump.dll sub_10D50FB0: world-render callback, no arguments.
void CLuaGameScript::OnRenderWorld()
{
	if (this->m_State == NULL || this->m_iMapRenderWorldRef == LUA_NOREF)
	{
		return;
	}

	lua_rawgeti(this->m_State->GetLua(), LUA_REGISTRYINDEX, this->m_iMapRenderWorldRef);
	this->Call(0, 0, "Map.OnRenderWorld");
}

// S22 IGC_dump.dll sub_10D51110: Object, Monster; no BMD/render pointers
// exist on this creation path, and no callback result is requested.
void CLuaGameScript::OnMonsterCreate(int iMonster, BYTE* lpCharacter)
{
	if (lpCharacter == NULL)
	{
		return;
	}

	LUA_MONSTER_HANDLERS Handlers = this->GetMonsterHandlers(iMonster);

	if (this->m_State == NULL || Handlers.iCreate == LUA_NOREF)
	{
		return;
	}

	lua_rawgeti(this->m_State->GetLua(), LUA_REGISTRYINDEX, Handlers.iCreate);
	this->PushObject(lpCharacter + 0x325C);
	this->PushMonster(lpCharacter, NULL, NULL, NULL);
	this->Call(2, 0, "Monster.OnCreate");
}

// S22 IGC_dump.dll sub_10D51050: a numeric result replaces the fallback
// monster/action value; nil/non-numeric/error preserves that caller input.
int CLuaGameScript::OnMonsterAttack(BYTE* lpCharacter, int iMonster)
{
	if (lpCharacter == NULL)
	{
		return iMonster;
	}

	LUA_MONSTER_HANDLERS Handlers = this->GetMonsterHandlers(iMonster);

	if (this->m_State == NULL || Handlers.iAttack == LUA_NOREF)
	{
		return iMonster;
	}

	lua_State* lpLua = this->m_State->GetLua();

	lua_rawgeti(lpLua, LUA_REGISTRYINDEX, Handlers.iAttack);
	this->PushObject(lpCharacter + 0x325C);
	this->PushMonster(lpCharacter, NULL, NULL, NULL);

	if (this->Call(2, 1, "Monster.OnAttack"))
	{
		if (lua_isnumber(lpLua, -1))
		{
			iMonster = static_cast<int>(lua_tointeger(lpLua, -1));
		}

		lua_pop(lpLua, 1);
	}

	return iMonster;
}

// S22 IGC_dump.dll sub_10D511A0: Object+Monster render callback; true
// means it ran successfully, independent of its discarded Lua return value.
bool CLuaGameScript::OnMonsterRender(int iRef, BYTE* lpCharacter, BYTE* lpObject, BYTE* lpModel, int* lpRenderFlags, float* lpBright)
{
	if (iRef == LUA_NOREF || lpCharacter == NULL || lpObject == NULL || lpModel == NULL || this->m_State == NULL)
	{
		return false;
	}

	lua_rawgeti(this->m_State->GetLua(), LUA_REGISTRYINDEX, iRef);
	this->PushObject(lpObject);
	this->PushMonster(lpCharacter, lpModel, lpRenderFlags, lpBright);
	LUA_GAME_MONSTER_VIEW* lpView = static_cast<LUA_GAME_MONSTER_VIEW*>(lua_touserdata(this->m_State->GetLua(), -1));
	bool bResult = this->Call(2, 0, "Monster.OnRender");

	// Native511A0 leaves these pointers bound to its caller's local variables.
	// A retained Monster view must stop exposing them once that frame ends.
	lpView->lpRenderFlags = NULL;
	lpView->lpBright = NULL;
	return bResult;
}

// S22 IGC_dump.dll sub_10D51240: post-render gets BMD but no mutable
// render flags or brightness pointer from the already completed main pass.
bool CLuaGameScript::OnMonsterRenderPost(int iRef, BYTE* lpCharacter, BYTE* lpObject, BYTE* lpModel)
{
	if (iRef == LUA_NOREF || lpCharacter == NULL || lpObject == NULL || lpModel == NULL || this->m_State == NULL)
	{
		return false;
	}

	lua_rawgeti(this->m_State->GetLua(), LUA_REGISTRYINDEX, iRef);
	this->PushObject(lpObject);
	this->PushMonster(lpCharacter, lpModel, NULL, NULL);
	return this->Call(2, 0, "Monster.OnRenderPost");
}

// S22 IGC_dump.dll sub_10D512F0: replacement releases the prior registry
// reference while the same VM is alive. No reference survives a map reset.
void CLuaGameScript::ReplaceRef(int* lpRef, int iRef)
{
	if (this->m_State != NULL && *lpRef != LUA_NOREF)
	{
		luaL_unref(this->m_State->GetLua(), LUA_REGISTRYINDEX, *lpRef);
	}

	*lpRef = iRef;
}

// Local error cleanup for nativeMonster.Begin/EndRender4E5D0/4E640. Main
//10717BC/10717CE import glPushMatrix/glPopMatrix at1D1C650/654 (verified).
// Lua errors between those calls used to leave the main matrix stack open.
// Retain only borrowed owners; all actual matrices stay in the main/OpenGL.
void CLuaGameScript::FinishRenderMatrices(size_t iDepth)
{
	while (this->m_RenderModels.size() > iDepth)
	{
		BYTE* lpModel = this->m_RenderModels.back();

		this->m_RenderModels.pop_back();
		((void(__thiscall*)(BYTE*))MAIN_END_MODEL_RENDER)(lpModel);
	}
}
