//////////////////////////////////////////////////////////////////////
// MonsterSetBase.h
#ifndef MONSTERSETBASE_H
#define MONSTERSETBASE_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "user.h"
#include "prodef.h"

enum eArrangeType
{
	Arrange_NpcSpawn = 0,
	Arrange_MultiMonsterSpawn = 1,
	Arrange_SingleMonsterSpawn = 2,
	Arrange_ElementalMonsterMultiSpawn = 3,
	Arrange_ElementalMonsterSingleSpawn = 4	// S22: single spot (like 2) with Element (dump 140549E14 / 140549F85, GetPosition 140549AE4)
};

#define MAX_MAP_MONSTER_LIST	200	// dump 140549850: 200 monster indexes per map

struct MAP_MONSTER_LIST	// dump 140549850: CMonsterSetBase +0x14, one per map, 0x194 bytes
{
	short m_sFirst;							// +0x000 (-1, not sent)
	short m_sIndex[MAX_MAP_MONSTER_LIST];	// +0x002 (-1)
	short m_sCount;							// +0x192
};

// MonsterSpawn.xml row. Map/class are WORDs; coordinates, distance and direction
// are bytes. EndX/EndY are exclusive bounds for multi-spawns. Element is a DWORD.
// These positions are GS memory, not a transmitted object or persisted record.
typedef struct MONSTER_POSITION
{
	BYTE m_ArrangeType;
	WORD m_Type;
	WORD m_MapNumber;
	BYTE m_Dis;
	BYTE m_X;
	BYTE m_Y;
	BYTE m_Dir;
	BYTE m_W;
	BYTE m_H;
	DWORD m_PentagramMainAttribute;
} MONSTER_POSITION, * LPMONSTER_POSITION;

#pragma pack(push, 1)
// GS -> client: distinct monster/NPC classes of the current map, at most 200.
// Only 8 + 2 * wCount bytes are sent; btPad is zero, wIndex entries are WORDs.
struct PMSG_MAP_MONSTER_LIST
{
	PWMSG_HEAD2 header; // C2:FA:A0
	BYTE btPad;
	WORD wCount;
	WORD wIndex[MAX_MAP_MONSTER_LIST];
};
#pragma pack(pop)

class CMonsterSetBase
{

public:

	void Init();
	void Delete();

	void LoadSetBase(char* filename);

	CMonsterSetBase();
	virtual ~CMonsterSetBase();

	int GetPosition(int TableNum, short MapNumber, short& x, short& y);
	int GetBoxPosition(int mapnumber, int ax, int ay, int aw, int ah, short& mx, short& my);
	void GetPentagramMainAttribute(int TableNum, int* iPentagramMainAtrribute);
	void SendMapMonsterList(int aIndex);	// dump 14054A600 (virtualized, emulated): C2 FA:A0
	void BuildMapMonsterList();				// dump 14054A3B0 (virtualized, emulated)

public:

	MONSTER_POSITION* m_Mp; // Owns GetObjectMaxMonster() slots; Init/Delete manage allocation.
	int m_Count; // Loaded positions, 0..allocated capacity; only these slots are valid.
	MAP_MONSTER_LIST m_MapMonsterList[MAX_NUMBER_MAP];

};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

