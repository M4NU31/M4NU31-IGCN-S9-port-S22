#ifndef CUSTOMMAP_H
#define CUSTOMMAP_H

#include <string>

// S22 RTTI CCustomMap10EE83D4, owner10EFDEE8, ctor10D26700. The SDK
// owns loaded/active configuration; it borrows main terrain and world objects.
enum eCustomMapLimit
{
	MAX_CUSTOM_MAPS = 200,
	MAX_CUSTOM_MAP_AREAS = 30,
	MAX_CUSTOM_MAP_EXCLUDED_MUSIC = 200,
	CUSTOM_MAP_DEFAULT_LAST_ORIGINAL = 146,
	CUSTOM_MAP_SCRIPT_KEY_SIZE = 32,	// FA:AA resource key, protected by same-process DPAPI while cached.
};

enum eCustomMapMusicAction
{
	CUSTOM_MAP_MUSIC_NONE = 0,
	CUSTOM_MAP_MUSIC_STOP = 1,
	CUSTOM_MAP_MUSIC_PLAY = 2,
};

// Native36-byte area26BF0: inclusive tile bounds, full music filename,
// then action1=stop/2=play. Coordinates and flags retain their16-bit widths.
struct CUSTOM_MAP_MUSIC_AREA
{
	short StartX;
	short EndX;
	short StartY;
	short EndY;
	std::string FileName;
	WORD Flag;
};

// Native1236-byte record26880/26C60: ID=-1 is absent; music "0" means
// no track. Name is the entry banner/minimap text, never a resource path.
struct CUSTOM_MAP_INFO
{
	int ID;
	bool ExtHeight;
	char Name[100];
	std::string MainMusic;
	std::string SafeZoneMusic;
	CUSTOM_MAP_MUSIC_AREA Areas[MAX_CUSTOM_MAP_AREAS];
};

class CCustomMap
{
public:
	CCustomMap();
	void Init();
	void SetScriptKey(const BYTE* lpKey);
	bool GetScriptKey(BYTE* lpKey) const;
	bool Load();
	void SetEnable(bool bEnable);
	CUSTOM_MAP_INFO* GetInfo(int iMap);
	bool HasMap(int iMap);
	bool IsExtHeight(int iMap);
	bool IsTerrainHeightExtMap(int iMap);	// Native273E0; configured new maps, otherwise original main decision.
	const char* GetMapName(int iMap);
	int GetAmbientClientSlots() const;
	int GetAmbientMap() const;
	int GetCurrentMap() const;
	bool IsMusicExcluded(const std::string& FileName) const;
	void UpdateCurrentMap();
	void UpdateMusic();	// Select tracks only; the hook preserves main scene arguments.
	void Update();
	void OnObject(BYTE* lpObject);
	void Render();
	void RenderWorld();
	bool IsTerrainVisible(float fX, float fY, float fHeight);
	void ApplyObjectCulling(BYTE* lpObject);

private:
	void InstallHooks();
	static void ClearInfo(CUSTOM_MAP_INFO* lpInfo);
	std::string MusicPath(const char* lpszFile) const;

	CUSTOM_MAP_INFO m_Active[MAX_CUSTOM_MAPS];
	CUSTOM_MAP_INFO m_Loaded[MAX_CUSTOM_MAPS];
	char m_ExcludedMusic[MAX_CUSTOM_MAP_EXCLUDED_MUSIC][256];
	char m_LoadedExcludedMusic[MAX_CUSTOM_MAP_EXCLUDED_MUSIC][256];
	WORD m_LastOriginalMap;
	std::string m_CustomMusicPath;
	int m_iCurrentMap;
	int m_iPreviousMap;
	bool m_bPreviousEnabled;
	bool m_bHooksInstalled;
	BYTE m_ScriptKey[CUSTOM_MAP_SCRIPT_KEY_SIZE];	// Native +0x91B60: 32 protected bytes, never exposed to Lua/logs.
	bool m_bHasScriptKey;	// Native +0x91B80: protect succeeded; get writes exactly32 bytes when ready.
};

extern CCustomMap gCustomMap;

#endif
