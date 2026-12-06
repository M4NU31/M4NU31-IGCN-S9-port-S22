#include "stdafx.h"
#include <dpapi.h>
#include "CustomMap.h"
#include "CharacterInfo.h"
#include "Config.h"
#include "HookManager.h"
#include "LuaGameScript.h"
#include "MainGame.h"
#include "MainModel.h"
#include "MapAttrExt.h"
#include "MapEffects.h"
#include "MapFog.h"
#include "MuCrypto.h"
#include "..\Library\Pugixml\src\pugixml.hpp"

CCustomMap gCustomMap;

static DWORD g_dwTerrainHeightNext = 0x014A29C0;
static DWORD g_dwMapSceneRender = 0x0162FCB6;
static DWORD g_dwMapNameNext = 0x014947DC;
static DWORD g_dwMapNameDone = 0x01494810;
static DWORD g_dwMusicNext = 0x00FB9929;
static DWORD g_dwMusicOriginal = 0x00FBCBF9;

// Local fallback for S22 main_dump_SCY_Season22.exe.c sub_14A29B9.
// The5-byte entry hook overlaps the7-byte prologue/CMP. Replay the exact
// PUSH/MOV/CMP and resume at14A29C0, preserving flags and the cdecl frame.
// This retains the main's original map predicates/controller without recursion.
static bool __declspec(naked) MainTerrainHeightExtMap(int iMap)
{
	__asm
	{
		PUSH EBP;
		MOV EBP, ESP;
		CMP DWORD PTR SS:[EBP + 8], 0x2A;
		JMP DWORD PTR DS:[g_dwTerrainHeightNext];
	}
}

// Local cdecl adapter for native sub_10D273E0, named by S5's original
// IsTerrainHeightExtMap. The existing CCustomMap owns the active settings.
static bool __cdecl IsTerrainHeightExtMapProc(int iMap)
{
	return gCustomMap.IsTerrainHeightExtMap(iMap);
}

// Local adapters for the native hooks27210/274D0/28180/281A0/281F0.
static void __cdecl UpdateMapProc()
{
	gCustomMap.Update();
}

// Local cdecl adapter for native sub_10D281A0, borrowing main OBJECT.
static void __cdecl UpdateMapObjectProc(BYTE* lpObject)
{
	gCustomMap.OnObject(lpObject);
}

// Local cdecl adapter for native sub_10D281F0.
static void __cdecl RenderMapProc()
{
	gCustomMap.Render();
}

// Local cdecl adapter for native sub_10D28180's fixed main owner.
static void __cdecl RenderMapWorldProc()
{
	gCustomMap.RenderWorld();
}

// Local cdecl adapter for native sub_10D27510's three float arguments.
static bool __cdecl TerrainVisibleProc(float fX, float fY, float fHeight)
{
	return gCustomMap.IsTerrainVisible(fX, fY, fHeight);
}

// Local music-selection adapter for native sub_10D28210. The naked
// entry below retains the main scene renderer's original stack arguments.
static void __cdecl UpdateMapMusicProc()
{
	gCustomMap.UpdateMusic();
}

// S22 IGC_dump.dll sub_10D28210, tail10D282CC..10D282D4: call main
//162FCB6 with its caller's original stack. Main1638369 pushes the HDC;
//162FCB6 reads it at[EBP+8] for SwapBuffers. A new ordinary C++ call
//without that argument passed an unrelated stack value instead of the HDC.
static void __declspec(naked) UpdateMapMusicHook()
{
	__asm
	{
		PUSHAD;
		CALL UpdateMapMusicProc;
		POPAD;
		JMP DWORD PTR DS:[g_dwMapSceneRender];
	}
}

// S22 IGC_dump.dll sub_10D27160: extend the original ambient-map test.
static bool __cdecl IsAmbientMapProc(int iMap)
{
	return ((bool(__cdecl*)(int))0x00AFCD9B)(iMap) || iMap == gCustomMap.GetCurrentMap();
}

// S22 IGC_dump.dll sub_10D27190: retain main's model test, and add the
// checked Lua-model range only while a custom map is active.
static bool __cdecl IsAmbientModelProc(int iModel)
{
	return ((bool(__cdecl*)(int))0x01068EEA)(iModel) || (gCustomMap.GetCurrentMap() != -1 && iModel >= MODEL_LUA_FIRST && iModel < MODEL_LUA_FIRST + MAX_LUA_GAME_MODELS);
}

// S22 IGC_dump.dll sub_10D271D0: extend the second main map predicate.
static bool __cdecl IsBoidMapProc(int iMap)
{
	return ((bool(__cdecl*)(int))0x006EE9F8)(iMap) || iMap == gCustomMap.GetCurrentMap();
}

// Local cdecl adapter for native sub_10D270B0/27200.
static int __cdecl GetAmbientMapProc()
{
	return gCustomMap.GetAmbientMap();
}

// S22 IGC_dump.dll sub_10D27200: keep the main's register arguments.
static int __declspec(naked) GetAmbientMapHook()
{
	__asm
	{
		PUSH ECX;
		PUSH EDX;
		CALL GetAmbientMapProc;
		POP EDX;
		POP ECX;
		RET;
	}
}

// Local stdcall adapter for native sub_10D282F0; NULL selects main's name.
static const char* __stdcall GetCustomMapNameProc(int iMap)
{
	return gCustomMap.HasMap(iMap) ? gCustomMap.GetMapName(iMap) : NULL;
}

// S22 IGC_dump.dll sub_10D282F0: the replaced instruction computes the
// original localized name index. Both continuation addresses are dump data.
static void __declspec(naked) MapNameHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP + 8];
		CALL GetCustomMapNameProc;
		TEST EAX, EAX;
		JNZ CUSTOM_NAME;
		MOV EAX, DWORD PTR SS:[EBP + 8];
		ADD EAX, 0x1E;
		JMP DWORD PTR DS:[g_dwMapNameNext];
	CUSTOM_NAME:
		JMP DWORD PTR DS:[g_dwMapNameDone];
	}
}

// Local cdecl adapter for native sub_10D284E0's borrowed std::string.
static int __cdecl IsMusicExcludedProc(const std::string* lpFile)
{
	return gCustomMap.IsMusicExcluded(*lpFile) ? 1 : 0;
}

// S22 IGC_dump.dll sub_10D273B0: cancel only an excluded track, otherwise
// reproduce the displaced main call and resume its existing stack frame.
static void __declspec(naked) MusicFilterHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP + 8];
		CALL IsMusicExcludedProc;
		ADD ESP, 4;
		CMP EAX, 1;
		JE EXCLUDED;
		PUSH 0x0733D460;
		PUSH 0;
		CALL DWORD PTR DS:[g_dwMusicOriginal];
		JMP DWORD PTR DS:[g_dwMusicNext];
	EXCLUDED:
		LEAVE;
		RET;
	}
}

// S22 IGC_dump.dll sub_10D26700: initialize both tables and exclusions;
// the SDK keeps its own C++ containers, not the dumped class's binary layout.
CCustomMap::CCustomMap()
{
	this->m_LastOriginalMap = CUSTOM_MAP_DEFAULT_LAST_ORIGINAL;
	this->m_CustomMusicPath = "Data\\Music\\Custom\\";
	this->m_iCurrentMap = -1;
	this->m_iPreviousMap = -1;
	this->m_bPreviousEnabled = false;
	this->m_bHooksInstalled = false;
	memset(this->m_ScriptKey, 0, sizeof(this->m_ScriptKey));
	this->m_bHasScriptKey = false;
	memset(this->m_ExcludedMusic, 0, sizeof(this->m_ExcludedMusic));
	memset(this->m_LoadedExcludedMusic, 0, sizeof(this->m_LoadedExcludedMusic));

	for (int i = 0; i < MAX_CUSTOM_MAPS; i++)
	{
		CCustomMap::ClearInfo(&this->m_Active[i]);
		CCustomMap::ClearInfo(&this->m_Loaded[i]);
	}
}

// S22 IGC_dump.dll sub_10D29D70: copy the32 FA:AA bytes into CCustomMap,
// protect the cache with same-process DPAPI, and clear it on failure.
void CCustomMap::SetScriptKey(const BYTE* lpKey)
{
	memcpy(this->m_ScriptKey, lpKey, sizeof(this->m_ScriptKey));
	this->m_bHasScriptKey = CryptProtectMemory(this->m_ScriptKey, sizeof(this->m_ScriptKey), CRYPTPROTECTMEMORY_SAME_PROCESS) != FALSE;

	if (this->m_bHasScriptKey == false)
	{
		memset(this->m_ScriptKey, 0, sizeof(this->m_ScriptKey));
	}
}

// S22 IGC_dump.dll sub_10D29E60: copy/unprotect into the caller's32-byte
// buffer; leave it untouched before a key exists, zero it on DPAPI failure.
// The protected cache and its ready flag are never changed by this read.
bool CCustomMap::GetScriptKey(BYTE* lpKey) const
{
	if (this->m_bHasScriptKey == false)
	{
		return false;
	}

	memcpy(lpKey, this->m_ScriptKey, sizeof(this->m_ScriptKey));

	if (CryptUnprotectMemory(lpKey, sizeof(this->m_ScriptKey), CRYPTPROTECTMEMORY_SAME_PROCESS) == FALSE)
	{
		memset(lpKey, 0, sizeof(this->m_ScriptKey));
		return false;
	}

	return true;
}

// S22 IGC_dump.dll sub_10D28360: empty records use music string "0";
// area strings are empty. No main/game resource is allocated here.
void CCustomMap::ClearInfo(CUSTOM_MAP_INFO* lpInfo)
{
	lpInfo->ID = -1;
	lpInfo->ExtHeight = false;
	memset(lpInfo->Name, 0, sizeof(lpInfo->Name));
	lpInfo->MainMusic = "0";
	lpInfo->SafeZoneMusic = "0";

	for (int i = 0; i < MAX_CUSTOM_MAP_AREAS; i++)
	{
		CUSTOM_MAP_MUSIC_AREA* lpArea = &lpInfo->Areas[i];

		lpArea->StartX = 0;
		lpArea->EndX = 0;
		lpArea->StartY = 0;
		lpArea->EndY = 0;
		lpArea->FileName.clear();
		lpArea->Flag = CUSTOM_MAP_MUSIC_NONE;
	}
}

// S22 IGC_dump.dll sub_10D28850 music-path branches: "0" and empty
// disable the track; other filenames keep the configured relative prefix.
std::string CCustomMap::MusicPath(const char* lpszFile) const
{
	return lpszFile[0] == 0 || strcmp(lpszFile, "0") == 0 ? "0" : this->m_CustomMusicPath + lpszFile;
}

// S22 IGC_dump.dll sub_10D28850: decrypted CustomMap.xdc, XML options74,
// Info/Fog/excluded tracks. SDK table indexing is bounded to200; the exact
// protected invalid-configuration error policy remains an audit frontier.
// Bound copying always terminates public names.
bool CCustomMap::Load()
{
	std::vector<BYTE> Data;

	if (ReadEncryptedFile(".\\Data\\Local\\CustomMap.xdc", Data) == false)
	{
		return false;
	}

	pugi::xml_document Document;

	if (Document.load_buffer(Data.data(), Data.size(), 0x74, pugi::encoding_auto) == false)
	{
		return false;
	}

	pugi::xml_node Root = Document.child("CustomMap");

	this->m_LastOriginalMap = static_cast<WORD>(Root.attribute("LastOrgMapNum").as_int(CUSTOM_MAP_DEFAULT_LAST_ORIGINAL));
	this->m_CustomMusicPath = Root.attribute("CustomMusicPath").as_string("Data\\Music\\Custom\\");

	for (pugi::xml_node Map = Root.child("Info").child("Map"); Map; Map = Map.next_sibling("Map"))
	{
		unsigned int iMap = Map.attribute("ID").as_int(0);

		if (iMap >= MAX_CUSTOM_MAPS)
		{
			continue;
		}

		CUSTOM_MAP_INFO* lpInfo = &this->m_Loaded[iMap];

		lpInfo->ID = iMap;
		lpInfo->ExtHeight = Map.attribute("ExtHeight").as_bool(false);
		strncpy_s(lpInfo->Name, Map.attribute("Name").as_string(""), _TRUNCATE);
		lpInfo->MainMusic = this->MusicPath(Map.attribute("MainMusic").as_string(""));
		lpInfo->SafeZoneMusic = this->MusicPath(Map.attribute("SafeZoneMusic").as_string(""));

		int iArea = 0;

		for (pugi::xml_node Area = Map.child("Area"); Area && iArea < MAX_CUSTOM_MAP_AREAS; Area = Area.next_sibling("Area"))
		{
			CUSTOM_MAP_MUSIC_AREA* lpArea = &lpInfo->Areas[iArea];

			lpArea->StartX = static_cast<short>(Area.attribute("StartX").as_int(0));
			lpArea->EndX = static_cast<short>(Area.attribute("EndX").as_int(0));
			lpArea->StartY = static_cast<short>(Area.attribute("StartY").as_int(0));
			lpArea->EndY = static_cast<short>(Area.attribute("EndY").as_int(0));

			if (lpArea->StartX < 1 || lpArea->StartX > 255 || lpArea->EndX < 1 || lpArea->EndX > 255 || lpArea->StartY < 1 || lpArea->StartY > 255 || lpArea->EndY < 1 || lpArea->EndY > 255)
			{
				continue;
			}

			lpArea->FileName = this->MusicPath(Area.attribute("FileName").as_string(""));
			lpArea->Flag = static_cast<WORD>(Area.attribute("Flag").as_int(0));
			iArea++;
		}
	}

	gMapFog.Load(Root.child("Fog"));

	int iFile = 0;

	for (pugi::xml_node File = Root.child("MusicFileExclude").child("File"); File && iFile < MAX_CUSTOM_MAP_EXCLUDED_MUSIC; File = File.next_sibling("File"))
	{
		strncpy_s(this->m_LoadedExcludedMusic[iFile], File.attribute("Name").as_string(""), _TRUNCATE);
		iFile++;
	}

	return true;
}

// S22 IGC_dump.dll sub_10D28340: do not install main hooks on load failure.
void CCustomMap::Init()
{
	if (this->Load())
	{
		this->InstallHooks();
	}
}

// S22 IGC_dump.dll sub_10D27210: height/world/music/fog hooks. The three
// protected .xtt/.xap/.xbj readers remain uninstalled; the main retains its
// existing .att/.map/.obj readers until those extra formats are recovered.
void CCustomMap::InstallHooks()
{
	if (this->m_bHooksInstalled)
	{
		return;
	}

	this->m_bHooksInstalled = true;
	SetOp(0x014A29B9, ASM_JMP, reinterpret_cast<DWORD>(&IsTerrainHeightExtMapProc));
	SetOp(0x014947D6, ASM_JMP, reinterpret_cast<DWORD>(&MapNameHook));
	SetOp(0x00FB991D, ASM_JMP, reinterpret_cast<DWORD>(&MusicFilterHook));
	SetOp(0x0163836C, ASM_CALL, reinterpret_cast<DWORD>(&UpdateMapMusicHook));
	ChangeAddress(0x00E966DD, MAX_CUSTOM_MAPS);
	ChangeAddress(0x00ECBDA1, MAX_CUSTOM_MAPS);
	ChangeAddress(0x00C28798, MAX_CUSTOM_MAPS);
	SetOp(0x00A09826, ASM_CALL, reinterpret_cast<DWORD>(&IsAmbientMapProc));
	SetOp(0x00A0A807, ASM_CALL, reinterpret_cast<DWORD>(&IsAmbientModelProc));
	SetOp(0x00A0AB0E, ASM_CALL, reinterpret_cast<DWORD>(&IsBoidMapProc));
	SetOp(0x00A07F57, ASM_CALL, reinterpret_cast<DWORD>(&GetAmbientMapHook));
	SetOp(0x014AECAF, ASM_CALL, reinterpret_cast<DWORD>(&UpdateMapObjectProc));
	SetOp(0x014AEE25, ASM_CALL, reinterpret_cast<DWORD>(&UpdateMapObjectProc));
	SetOp(0x014AEDF4, ASM_CALL, reinterpret_cast<DWORD>(&TerrainVisibleProc));
	SetOp(0x01635066, ASM_CALL, reinterpret_cast<DWORD>(&UpdateMapProc));
	SetOp(0x01489EB3, ASM_CALL, reinterpret_cast<DWORD>(&RenderMapProc));
	SetOp(0x01637D45, ASM_CALL, reinterpret_cast<DWORD>(&RenderMapWorldProc));
	gMapFog.Init();
}

// S22 IGC_dump.dll sub_10D26D40: loaded -> active or clear, including
// exclusions and fog. sub_10D26E10 is its epilogue, not another function.
void CCustomMap::SetEnable(bool bEnable)
{
	for (int i = 0; i < MAX_CUSTOM_MAPS; i++)
	{
		if (bEnable)
		{
			this->m_Active[i] = this->m_Loaded[i];
		}
		else
		{
			CCustomMap::ClearInfo(&this->m_Active[i]);
		}
	}

	if (bEnable)
	{
		memcpy(this->m_ExcludedMusic, this->m_LoadedExcludedMusic, sizeof(this->m_ExcludedMusic));
	}
	else
	{
		memset(this->m_ExcludedMusic, 0, sizeof(this->m_ExcludedMusic));
		gMapEffects.StopSounds();
	}

	gMapFog.SetEnable(bEnable);
}

// S22 IGC_dump.dll sub_10D27120: unsigned bounds protect both ends.
CUSTOM_MAP_INFO* CCustomMap::GetInfo(int iMap)
{
	return static_cast<unsigned int>(iMap) < MAX_CUSTOM_MAPS ? &this->m_Active[iMap] : NULL;
}

// S22 IGC_dump.dll sub_10D28480: an in-range row must also match its ID.
bool CCustomMap::HasMap(int iMap)
{
	CUSTOM_MAP_INFO* lpInfo = this->GetInfo(iMap);

	return lpInfo != NULL && lpInfo->ID == iMap;
}

// S22 IGC_dump.dll sub_10D284B0: extended-height format of an active row.
bool CCustomMap::IsExtHeight(int iMap)
{
	CUSTOM_MAP_INFO* lpInfo = this->GetInfo(iMap);

	return lpInfo != NULL && lpInfo->ExtHeight;
}

// S22 IGC_dump.dll sub_10D273E0: an active row above LastOrgMapNum
// overrides the format with ExtHeight. Existing/absent/out-of-range rows use
// the complete original main decision, including its current map controller.
// Name recovered from S5 ZzzLodTerrain.cpp IsTerrainHeightExtMap.
bool CCustomMap::IsTerrainHeightExtMap(int iMap)
{
	CUSTOM_MAP_INFO* lpInfo = this->GetInfo(iMap);

	if (lpInfo != NULL && lpInfo->ID == iMap && iMap > this->m_LastOriginalMap)
	{
		return lpInfo->ExtHeight;
	}

	return MainTerrainHeightExtMap(iMap);
}

// S22 IGC_dump.dll sub_10D270D0: callers check HasMap before using Name.
const char* CCustomMap::GetMapName(int iMap)
{
	return this->HasMap(iMap) ? this->GetInfo(iMap)->Name : "Unknown";
}

// S22 IGC_dump.dll sub_10D27090: custom current world has10 ambient slots;
// the original map update retains3. This is not the40-slot boid pool.
int CCustomMap::GetAmbientClientSlots() const
{
	return this->m_iCurrentMap != -1 && this->m_iCurrentMap == *(int*)MAIN_MAP_NUMBER ? 10 : 3;
}

// S22 IGC_dump.dll sub_10D270B0: custom worlds reuse main's ambient map7.
int CCustomMap::GetAmbientMap() const
{
	return this->m_iCurrentMap != -1 && this->m_iCurrentMap == *(int*)MAIN_MAP_NUMBER ? 7 : *(int*)MAIN_MAP_NUMBER;
}

// Local access to native current-map global10EC6048, updated by29EF0.
int CCustomMap::GetCurrentMap() const
{
	return this->m_iCurrentMap;
}

// S22 IGC_dump.dll sub_10D284E0: exact filename match, ending at the
// first empty row. No lowercasing, path stripping or substring replacement.
bool CCustomMap::IsMusicExcluded(const std::string& FileName) const
{
	for (int i = 0; i < MAX_CUSTOM_MAP_EXCLUDED_MUSIC; i++)
	{
		if (this->m_ExcludedMusic[i][0] == 0)
		{
			return false;
		}

		if (FileName == this->m_ExcludedMusic[i])
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D29EF0: recompute only on map/enable changes.
void CCustomMap::UpdateCurrentMap()
{
	int iMap = *(int*)MAIN_MAP_NUMBER;
	bool bEnabled = g_Config.GetOption6B();

	if (iMap != this->m_iPreviousMap || bEnabled != this->m_bPreviousEnabled)
	{
		this->m_iPreviousMap = iMap;
		this->m_bPreviousEnabled = bEnabled;
		this->m_iCurrentMap = this->HasMap(iMap) ? iMap : -1;
	}
}

// S22 IGC_dump.dll sub_10D28210: first matching area action, then safe/
// normal map music. UpdateMapMusicHook tail-calls the main scene renderer
// after this selection, preserving its original HDC and caller stack.
// A transient NULL Hero now skips custom selection instead of dereferencing it.
void CCustomMap::UpdateMusic()
{
	int iMap = *(int*)MAIN_MAP_NUMBER;
	BYTE* lpHero = *(BYTE**)MAIN_HERO_OBJECT;
	CUSTOM_MAP_INFO* lpInfo = this->GetInfo(iMap);

	if (*(int*)MAIN_SCENE == 6 && lpHero != NULL && lpInfo != NULL && lpInfo->ID == iMap)
	{
		unsigned int iX = *(unsigned int*)(lpHero + 0x188);
		unsigned int iY = *(unsigned int*)(lpHero + 0x18C);
		bool bAreaMusic = false;

		for (int i = 0; i < MAX_CUSTOM_MAP_AREAS; i++)
		{
			CUSTOM_MAP_MUSIC_AREA* lpArea = &lpInfo->Areas[i];

			if (lpArea->FileName.empty() || iX < static_cast<unsigned int>(lpArea->StartX) || iX > static_cast<unsigned int>(lpArea->EndX) || iY < static_cast<unsigned int>(lpArea->StartY) || iY > static_cast<unsigned int>(lpArea->EndY))
			{
				continue;
			}

			if (lpArea->Flag == CUSTOM_MAP_MUSIC_PLAY)
			{
				((void(__cdecl*)(const std::string&))0x00FB9917)(lpArea->FileName);
				bAreaMusic = true;
				break;
			}

			if (lpArea->Flag == CUSTOM_MAP_MUSIC_STOP)
			{
				((void(__cdecl*)(const std::string&))0x00FB98B5)(lpArea->FileName);
				bAreaMusic = true;
				break;
			}
		}

		if (bAreaMusic == false)
		{
			const std::string* lpMusic = lpHero[4] == 1 ? &lpInfo->SafeZoneMusic : &lpInfo->MainMusic;

			((void(__cdecl*)(const std::string&))0x00FB9917)(*lpMusic);
		}
	}

}

// S22 IGC_dump.dll sub_10D274D0: fog, blend hooks, custom-map state,
// terrain-light buffers, ordinary world update, then Lua Map.OnUpdate.
void CCustomMap::Update()
{
	gMapFog.Update();

	if (g_Config.GetOption6B())
	{
		gMapFog.InstallBlendHooks();
	}

	this->UpdateCurrentMap();
	gMapEffects.RenderTerrainLights();
	((void(__cdecl*)())0x00A097D0)();
	gLuaGameScript.OnUpdate();
}

// S22 IGC_dump.dll sub_10D281A0: cull, run Lua, then main's object
// update and clamp the blend light to its current alpha.
void CCustomMap::OnObject(BYTE* lpObject)
{
	this->ApplyObjectCulling(lpObject);
	gLuaGameScript.OnObject(lpObject);
	((void(__cdecl*)(BYTE*))0x015D4CED)(lpObject);

	if (*(float*)(lpObject + 0xA8) > *(float*)(lpObject + 0xDC))
	{
		*(float*)(lpObject + 0xA8) = *(float*)(lpObject + 0xDC);
	}
}

// S22 IGC_dump.dll sub_10D281F0: main's render pass precedes Lua.
void CCustomMap::Render()
{
	((void(__cdecl*)())0x0148A071)();
	gLuaGameScript.OnRender();
}

// S22 IGC_dump.dll sub_10D28180: use main's existing render owner.
void CCustomMap::RenderWorld()
{
	((void(__thiscall*)(void*))0x013045F6)(reinterpret_cast<void*>(0x0A714310));
	gLuaGameScript.OnRenderWorld();
}

// S22 IGC_dump.dll sub_10D27510: keep main visibility, then compare XY
// world distance against the fog culling radius (strictly inside).
bool CCustomMap::IsTerrainVisible(float fX, float fY, float fHeight)
{
	if (((bool(__cdecl*)(float, float, float))0x014A6158)(fX, fY, fHeight) == false)
	{
		return false;
	}

	float fCull = gMapFog.GetCullDistance();
	BYTE* lpHero = *(BYTE**)MAIN_HERO_OBJECT;

	if (fCull <= 0.0f || lpHero == NULL || *(int*)MAIN_SCENE != 6)
	{
		return true;
	}

	float fDeltaX = fX * 100.0f - *(float*)(lpHero + 0x33B4);
	float fDeltaY = fY * 100.0f - *(float*)(lpHero + 0x33B8);

	return fDeltaY * fDeltaY + fDeltaX * fDeltaX < fCull * fCull;
}

// S22 IGC_dump.dll sub_10D26E20: retain the native0.015 hidden sentinel,
// 0.55 inner radius,0.03 cutoff and0.1 interpolation. The main OBJECT owns
// Alpha/AlphaTarget; this function does not introduce another object layout.
void CCustomMap::ApplyObjectCulling(BYTE* lpObject)
{
	if (*(int*)MAIN_SCENE != 6)
	{
		return;
	}

	float fCull = gMapFog.GetCullDistance();
	float fTarget = *(float*)(lpObject + 0xD8);
	float fAlpha = *(float*)(lpObject + 0xDC);
	bool bHidden = fTarget == 0.015f;
	BYTE* lpHero = *(BYTE**)MAIN_HERO_OBJECT;

	if (fCull > 0.0f && lpHero != NULL)
	{
		float fInner = fCull * 0.55f;
		float fDeltaX = *(float*)(lpObject + 0x158) - *(float*)(lpHero + 0x33B4);
		float fDeltaY = *(float*)(lpObject + 0x15C) - *(float*)(lpHero + 0x33B8);
		float fDistance = static_cast<float>(sqrt(static_cast<double>(fDeltaY * fDeltaY + fDeltaX * fDeltaX)));

		fTarget = 1.0f;

		if (fDistance >= fCull)
		{
			fTarget = 0.015f;
		}
		else if (fDistance > fInner)
		{
			fTarget = (fCull - fDistance) / (fCull - fInner);

			if (fTarget < 0.03f)
			{
				fTarget = 0.015f;
			}
		}
		else if (fAlpha > 0.99f || (*(float*)(lpObject + 0xD8) < 0.99f && bHidden == false))
		{
			return;
		}

		*(float*)(lpObject + 0xD8) = fTarget;
		fAlpha = fAlpha + (fTarget - fAlpha) * 0.1f;
		*(float*)(lpObject + 0xDC) = fAlpha < 0.03f ? 0.015f : fAlpha;
		return;
	}

	if (bHidden)
	{
		fTarget = 1.0f;
		*(float*)(lpObject + 0xD8) = fTarget;
	}

	if (fAlpha < 0.99f && fTarget > 0.99f)
	{
		*(float*)(lpObject + 0xDC) = fAlpha + (1.0f - fAlpha) * 0.1f;
	}
}
