//////////////////////////////////////////////////////////////////////
// MonsterKillCount.h
#ifndef MONSTER_KILL_COUNT_H
#define MONSTER_KILL_COUNT_H

#include "prodef.h"

#define MAX_MONSTER_KILLCOUNT_DATA	1024	// DataServer dump 14001D4C0

#pragma pack (1)
struct MONSTER_KILLCOUNT_DATA
{
	int MonsterIndex;
	int KillCount;
};

// C1:FE:00 - GameServer -> DataServer (dump 140547010)
struct PMSG_REQ_MONSTER_KILLCOUNT_LOAD
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int DbNumber;	// 8 - Character.id
};

// C2:FE:00 - DataServer -> GameServer (DataServer dump 14001D4C0, GameServer dump 1405470C0)
struct PMSG_ANS_MONSTER_KILLCOUNT_LOAD
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	int DbNumber;	// C
	int Count;	// 10
	MONSTER_KILLCOUNT_DATA Data[MAX_MONSTER_KILLCOUNT_DATA];	// 14
};

// C2:FE:01 - GameServer -> DataServer (DataServer dump 14001D640)
struct PMSG_REQ_MONSTER_KILLCOUNT_SAVE
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int DbNumber;	// 8
	int Count;	// C
	MONSTER_KILLCOUNT_DATA Data[MAX_MONSTER_KILLCOUNT_DATA];	// 10
};
#pragma pack ()

class CKillCountMng
{
public:
	CKillCountMng();
	~CKillCountMng();

	void ReadConfig(LPSTR szFile);

	void CheckMonsterKillCount(int monsterid, LPOBJ lpObj);
	void Run(LPOBJ lpObj);

	void GDReqLoad(int aIndex);
	void DGAnsLoad(PMSG_ANS_MONSTER_KILLCOUNT_LOAD * lpMsg);
	void GDReqSave(LPOBJ lpObj);

private:
	bool m_bMonsterEnable[MAX_MONSTER_TYPE];
	int m_iSaveDelay;	// seconds
};

extern CKillCountMng g_KillCountMng;
#endif
