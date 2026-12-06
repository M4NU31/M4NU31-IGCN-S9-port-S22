//////////////////////////////////////////////////////////////////////
// MapClass.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
#ifndef MAPCLASS_H
#define MAPCLASS_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "zzzpath.h"
#include "MapItem.h"


#define MAX_NUMBER_MAP 200 // S22: LoadMapFile loop i < 200 (real maps, per-map settings)

// instance maps of the instance server (InstanceSystem): map slots MAX_NUMBER_MAP..MAX_MAP_SLOT-1 of MapC
#define MAX_MAP_SLOT 256
#define INSTANCE_MAP_BASE MAX_NUMBER_MAP
#define MAX_INSTANCE_MAP (MAX_MAP_SLOT - INSTANCE_MAP_BASE)
#define IS_INSTANCE_MAP(x) ((x) >= INSTANCE_MAP_BASE && (x) < MAX_MAP_SLOT)

BOOL MAX_MAP_RANGE(int iMapNumber);	// dump 140508A60: 0..199, an instance map only on the instance server

extern inline bool MaxItemTypeRange(int x);

class MapClass
{

public:

	//void __thiscall IndexAutoPlus();
	void GetLevelPos( short level, short& ox, short& oy);
	void GetMapPos(short Map, short& ox, short& oy);
	void GetRandomLengthPos(short& x, short& y, int length);
	BOOL AttrLoad(char* filename);
	void LoadMapAttr(char* filename, int MapNumber);
	BOOL CheckWall(int sx1, int sy1, int sx2, int sy2);
	BYTE CheckWall2(int sx1, int sy1, int sx2, int sy2);
	void ItemInit();
	int ItemGive(int aIndex, int item_num, bool bFailNotSend);
	int ItemDrop(int type, int level, float dur, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, BYTE SOption, UINT64 number, int aIndex, int PetLevel, UINT64 PetExp, BYTE ItemEffectEx, BYTE *SocketOption, BYTE SocketBonusOption, DWORD PeriodDuration, BYTE btDropFlag = 0);	// btDropFlag: CItem+314 kept by the map item (dump 14050AF40)
	int MonsterItemDrop(int type, int level, float dur, int x, int y, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NOption, BYTE SOption, int aIndex, UINT64 number, BYTE ItemEffectEx, BYTE *SocketOption, BYTE SocketBonusOption, DWORD PeriodDuration);
	int MoneyItemDrop(int money, int x, int y);
	void WeatherVariationProcess();
	BYTE GetWeather();
	void StateSetDestroy();
	void ClearAllItem();	// dump 14050A7F0: every item of the map cleared at once (instance release)
	bool PathFinding2(int sx, int sy, int tx, int ty, PATH_t* a, bool bClientSearch = false);	// bClientSearch: S22 PathSystem
	bool PathFinding3(int sx, int sy, int tx, int ty, PATH_t* a, bool bClientSearch = false);
	bool PathFinding4(int sx, int sy, int tx, int ty, PATH_t* a, bool bClientSearch = false);
	bool PathFindingClient(int sx, int sy, int tx, int ty, PATH_t* a, BYTE btAttrMask, int iMaxPath);
	bool PathReach(int sx, int sy, int tx, int ty, bool bHerd, bool bClientSearch);
	void SetStandAttr(int x, int y);
	void ClearStandAttr(int x, int y);
	int GetStandAttr(int x, int y);
	BYTE GetAttr(int x, int y);

	void init()	// line : 129
	{
		this->m_attrbuf = 0;
		this->path = new PATH;
		this->m_width = 0;
		this->m_height = 0;
		this->m_cItem = 0;
	}	// line : 134
	
	void free()	// line : 136
	{
		if ( this->m_attrbuf != 0 )
		{
			GlobalFree(this->m_attrbuf);
			this->m_attrbuf=0;
		}

		if ( this->path != 0 )
		{
			delete this->path;
			this->path = 0;
		}

		if (this->m_cItem != 0)
		{
			delete [] this->m_cItem;
			this->m_cItem = NULL;
		}
	}	// line : 147

	MapClass();
	virtual ~MapClass();

public:

	BYTE m_Weather;	// 4
	BYTE m_WeatherVariation;	// 5
	DWORD m_WeatherTimer;	// 8
	DWORD m_NextWeatherTimer;	// C
	LPBYTE m_attrbuf;	// 10
	int m_width;	// 14
	int m_height;	// 18
	PATH* path;	// 1C
	class CMapItem * m_cItem;	// 20
	int m_ItemCount;	// 50DE0
	RECT gRegenRect[MAX_NUMBER_MAP];	// 50DE4
	int thisMapNumber;	// 51064
};

BOOL MapNumberCheck(int map);

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

