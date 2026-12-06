//////////////////////////////////////////////////////////////////////
// MuQuest.h
// S22 quest system (dump CMuQuestNew 140459500..14045F8E0, MuQuestNew.cpp): Data\Quests\MuQuest.xml (quests by
// chapter, started by level or NPC, one objective + rewards) and MuQuestNPCMove.xml (GoToNPC positions).
// Client F6:71..80, server F6:6F..81; progress stored by the DataServer (F6:00 load, F6:01 save, F6:02 delete,
// procedures IGC_LoadMuQuestInfo / IGC_SaveMuQuestInfo / IGC_DeleteMuQuestInfo).
#ifndef MUQUEST_H
#define MUQUEST_H

#pragma once

#include <map>
#include <string>
#include <vector>
#include "prodef.h"

#define MUQUEST_CLASS_COUNT	16
#define MUQUEST_REWARD_ITEM	3

#pragma pack(push, 1)
struct SDHP_MUQUEST_ENTRY	// DataServer row: 16 bytes, F6:00 load / F6:01 save.
{
	WORD wIndex;
	BYTE btState;
	BYTE btPad;
	WORD wObjective;
	WORD wPad;
	INT64 i64Date;	// Unix epoch seconds.
};

struct SDHP_ANS_MUQUEST_LOAD	// DataServer -> GameServer, C2:F6:00; up to 500 rows follow.
{
	PWMSG_HEAD2 h;	// C2:F6:00
	BYTE btReserved[3];	// 5
	int aIndex;	// 8
	int iDBNumber;	// 12: echoes the requested character DBNumber
	int iCount;	// 16
};
#pragma pack(pop)

enum MUQUEST_KIND	// Reward QuestKind, the objective
{
	MUQUEST_KIND_ITEM = 1,	// have TargetCount of QuestType/QuestSubType item, MonsterClass drops it (DropRate n/10000)
	MUQUEST_KIND_KILL_MONSTER = 2,	// kill TargetCount of monster QuestType (party shares)
	MUQUEST_KIND_LEVEL = 3,	// reach total level QuestType
	MUQUEST_KIND_REACH = 5,	// stand on MapNumber CoordinateX/Y
	MUQUEST_KIND_TALK_NPC = 6,	// talk to the NPC
	MUQUEST_KIND_KILL_ON_MAP = 8,	// kill TargetCount monsters on MapNumber (party shares)
	MUQUEST_KIND_CC_CLEAR = 10,
	MUQUEST_KIND_CC_KILL_USER = 11,
	MUQUEST_KIND_BC_CLEAR = 12,
	MUQUEST_KIND_BC_DOOR = 13,
	MUQUEST_KIND_DS_CLEAR = 14,
	MUQUEST_KIND_DS_SCORE = 15,
	MUQUEST_KIND_CC_KILL_MONSTER = 16,
};

enum MUQUEST_STATE
{
	MUQUEST_STATE_ACTIVE = 1,
	MUQUEST_STATE_COMPLETED = 2,
	MUQUEST_STATE_GIVEUP = 3,
};

struct MUQUEST_INFO
{
	WORD wIndex;
	std::string szName;
	BYTE btDay;	// 0 any, 1 Sunday .. 7 Saturday
	BYTE btChapter;
	BYTE btStartType;	// 1 by level (auto), 2 by NPC
	WORD wStartSubType;	// NPC class
	WORD wMinLevel;
	WORD wMaxLevel;
	BYTE btRepeatCycle;	// 0xFF repeatable (deleted when completed)
	short sPriority;	// quest that must be completed first, -1 none
	char btGensCheck;	// -1 any
	int iZen;	// to accept
	BYTE btClass[MUQUEST_CLASS_COUNT];
	BYTE btQuestKind;
	short sQuestType;
	short sQuestSubType;
	short sTargetCount;
	short sMonsterClass;
	short sDropRate;
	short sGateNumber;
	short sMapNumber;
	BYTE btX;
	BYTE btY;
	int iRewardExp;
	int iRewardZen;
	short sRewardGensPoint;
	int iRewardItem[MUQUEST_REWARD_ITEM];	// -1 none
	BYTE btRewardItemLevel[MUQUEST_REWARD_ITEM];
	short sRewardItemCount[MUQUEST_REWARD_ITEM];
};

struct MUQUEST_NPC_MOVE
{
	WORD wNpcClass;
	BYTE btClass[MUQUEST_CLASS_COUNT];
	WORD wMapNumber;
	BYTE btStartX;
	BYTE btStartY;
	BYTE btEndX;
	BYTE btEndY;
};

struct MUQUEST_USER	// player progress, PlayerData map by quest index
{
	WORD wIndex;
	BYTE btState;	// MUQUEST_STATE
	WORD wObjective;
	INT64 i64Date;
	bool bChanged;	// to save
};

struct OBJECTSTRUCT;

class CMuQuest
{
public:
	CMuQuest();
	virtual ~CMuQuest();

	void Load(LPSTR szFile);	// dump 140459500
	void LoadNpcMove(LPSTR szFile);	// dump 14045A470

	void GDReqLoad(int aIndex);	// F6:00, dump 14045A890
	void DGAnsLoad(LPBYTE aRecv);	// dump 14045A940
	void GDReqSave(int aIndex);	// F6:01, dump 14045AB40

	void CGReqNpcTalkList(LPBYTE aRecv, int aIndex);	// F6:71, dump 14045B430
	void CGReqAccept(LPBYTE aRecv, int aIndex);	// F6:72, dump 14045B7C0
	void CGReqGiveUp(LPBYTE aRecv, int aIndex);	// F6:73, dump 14045BA60
	void CGReqComplete(LPBYTE aRecv, int aIndex);	// F6:74, dump 14045BC20
	void CGReqReachTarget(LPBYTE aRecv, int aIndex);	// F6:76, dump 14045C010
	void CGReqInfo(LPBYTE aRecv, int aIndex);	// F6:77, dump 14045C230
	void CGReqMove(LPBYTE aRecv, int aIndex);	// F6:7A, dump 14045C350
	void CGReqGoToNpc(LPBYTE aRecv, int aIndex);	// F6:7D, dump 14045C550
	void CGReqItemUpdate(LPBYTE aRecv, int aIndex);	// F6:80, dump 14045C800

	void Event(int aIndex, int iTarget, int iKind, int iValue);	// objective progress, dump 14045C9C0
	void LevelUp(int aIndex);	// level objective + new quests by level
	void StartLevelQuests(OBJECTSTRUCT * lpObj);	// dump 14045E7A0 (also called alone by the Blood / Chaos Castle level up)
	bool MonsterItemDrop(OBJECTSTRUCT * lpUser, OBJECTSTRUCT * lpMonster);	// dump 14045DF70
	bool CanPickUpQuestItem(int aIndex, int iItemCode);	// dump 14045E310
	void InventoryItemChange(int aIndex, int iItemCode);	// item objectives of that item recounted after a drop / pick up / move, dump 14045E1A0
	void GensLeave(int aIndex);	// dump 14045E490

	void CheckRepeatCycle(OBJECTSTRUCT * lpObj);	// dump 14045F8E0, every second from gObjSecondProc
private:
	MUQUEST_INFO * GetInfo(WORD wIndex);	// dump 14045A710
	MUQUEST_USER * GetUserQuest(OBJECTSTRUCT * lpObj, WORD wIndex);	// dump 14045AFA0
	MUQUEST_USER * GetUserChapterQuest(OBJECTSTRUCT * lpObj, BYTE btChapter);	// active quest of the chapter, dump 14045B030
	void AddUserQuest(OBJECTSTRUCT * lpObj, WORD wIndex);	// dump 14045ADA0
	void DeleteUserQuest(OBJECTSTRUCT * lpObj, WORD wIndex);	// dump 14045AE70
	bool IsCompleted(OBJECTSTRUCT * lpObj, MUQUEST_USER * lpQuest, MUQUEST_INFO * lpInfo);	// dump 14045F430
	bool CheckRequirements(OBJECTSTRUCT * lpObj, MUQUEST_INFO * lpInfo);	// dump 14045F590
	int GiveReward(OBJECTSTRUCT * lpObj, MUQUEST_INFO * lpInfo);	// dump 14045E950
	bool CheckNpcTalk(OBJECTSTRUCT * lpObj, WORD wNpcClass);
	bool IsEventLevel(OBJECTSTRUCT * lpObj, MUQUEST_INFO * lpInfo);
	void GCQuestList(int aIndex);	// F6:70, dump 14045B130
	void GCQuestInfo(int aIndex, WORD wIndex);	// F6:75, dump 14045B340
	void GCResult(int aIndex, BYTE btSub, MUQUEST_INFO * lpInfo, BYTE btResult);	// F6:72/73/74
	void GDReqDelete(OBJECTSTRUCT * lpObj, WORD wIndex);	// F6:02
	void EventUser(int aIndex, int iTarget, int iKind, int iValue);

	bool m_bAllowGiveUp;
	std::map<WORD, MUQUEST_INFO> m_mapInfo;
	std::vector<MUQUEST_NPC_MOVE> m_vtNpcMove;
};

extern CMuQuest g_MuQuest;

#endif
