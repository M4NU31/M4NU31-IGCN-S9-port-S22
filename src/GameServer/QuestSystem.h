//////////////////////////////////////////////////////////////////////
// QuestSystem.h
// S22 Plugins\CustomQuest.xml + Plugins\CustomQuestConfig.xml (dump CQuestSystem 140D6E6A0, loaders 140470250 /
// 140383EF0, quest master NPC 417 CQuestSystem::TalkToNpc 140470A50, kills 140471F60 from gObjLifeCheck, status
// 140471C70, /egquest 544 hint): kill quests by index with default or class prizes, zen, cash points, stat points and
// levels; progress in EG_QuestSystem by the DataServer (FF:00 with the character, FF:1A save, FF:1C stats, FF:1B / FF:01
// the sum of the highest quest indexes, which opens more quests through <QuestLimits>).
#ifndef QUESTSYSTEM_H
#define QUESTSYSTEM_H

#pragma once

#include "prodef.h"

#define MAX_QUEST_SYSTEM_QUEST			300	// dump 1404709E0: index 1..300 (the dump reads index 300 past its table)
#define MAX_QUEST_SYSTEM_CLASS			16
#define MAX_QUEST_SYSTEM_CLASS_PRIZE	20
#define MAX_QUEST_SYSTEM_LIMIT			12	// <QuestLimits> <Limit ID> 0..11 (dump 140471AF0)
#define MAX_QUEST_SYSTEM_HINT			192

enum QUEST_SYSTEM_STATE	// PlayerData +74960
{
	QUEST_SYSTEM_STATE_NONE = 0,
	QUEST_SYSTEM_STATE_STARTED = 1,
	QUEST_SYSTEM_STATE_FINISHED = 2,	// monsters killed, prize at the quest master
};

struct QUEST_SYSTEM_QUEST	// dump 304 bytes from +64
{
	int iIndex;	// +64, -1 none
	bool bClassPrize;	// +68 <SpecialReward> prize for this quest
	int iMonsterClass;	// +72 MobID
	int iMonsterCount;	// +76 MobCount * MobMultiplier
	int iItemCat;	// +80
	int iItemIndex;	// +84
	int iItemLevel;	// +88
	int iLevelUp;	// +92 LvlUp * LvlMultiplier
	int iStats;	// +96 Stats * StatMultiplier
	int iZen;	// +100 Zen * 1000000 * ZenMultiplier
	int iHint;	// +104 1 with a <QuestHints> text
	int iCashPoints;	// +108 CashPoints * CashMultiplier
	char szHint[MAX_QUEST_SYSTEM_HINT];	// +112
};

struct QUEST_SYSTEM_CLASS_PRIZE	// dump 36 bytes from +91264
{
	int iQuestIndex;	// +0
	int iItemCat;	// +4
	int iItemIndex;	// +8
	int iItemLevelMin;	// +12
	int iItemLevelMax;	// +16
	int iItemLuck;	// +20
	int iItemSkill;	// +24
	int iItemOption;	// +28
	int iItemExc;	// +32, 70 = random excellent option
};

#pragma pack (1)
struct SDHP_ANS_QUEST_SYSTEM_LOAD	// C1 FF:00 from the DataServer with the character info, 28 bytes (DS 140027950, GS 140471BF0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterId;	// 8
	int iQuestIndex;	// 12 EG_QuestSystem.QuestIndex
	int iQuestState;	// 16 QuestState
	int iQuestVar;	// 20 QuestVar: monsters killed
	int iQuestStat;	// 24 QuestStat: stat points given
};

struct SDHP_REQ_QUEST_SYSTEM_SAVE	// C1 FF:1A to the DataServer, 20 bytes (dump 1404718C0, DS 140027AB0)
{
	PBMSG_HEAD2 h;
	int iCharacterId;	// 4
	int iQuestIndex;	// 8
	int iQuestVar;	// 12
	BYTE btQuestState;	// 16
	BYTE btPad[3];
};

struct SDHP_REQ_QUEST_SYSTEM_INDEX_SUM	// C1 FF:1B to the DataServer, 8 bytes (dump 1404719C0, DS 140027B90)
{
	PBMSG_HEAD2 h;
	int iTop;	// 4 QuestLimit: TOP n QuestIndex
};

struct SDHP_ANS_QUEST_SYSTEM_INDEX_SUM	// C1 FF:01 from the DataServer, 12 bytes (DS 140027B90, GS 140471AF0)
{
	PBMSG_HEAD2 h;
	int iSum;	// 4
	int iResult;	// 8, -1 error
};

struct SDHP_REQ_QUEST_SYSTEM_ADD_STATS	// C1 FF:1C to the DataServer, 12 bytes (dump 140471A00, DS 140027CC0)
{
	PBMSG_HEAD2 h;
	int iCharacterId;	// 4
	int iStats;	// 8
};
#pragma pack ()

static_assert(sizeof(SDHP_ANS_QUEST_SYSTEM_LOAD) == 28, "SDHP_ANS_QUEST_SYSTEM_LOAD must be 28 bytes");
static_assert(sizeof(SDHP_REQ_QUEST_SYSTEM_SAVE) == 20, "SDHP_REQ_QUEST_SYSTEM_SAVE must be 20 bytes");
static_assert(sizeof(SDHP_REQ_QUEST_SYSTEM_INDEX_SUM) == 8, "SDHP_REQ_QUEST_SYSTEM_INDEX_SUM must be 8 bytes");
static_assert(sizeof(SDHP_ANS_QUEST_SYSTEM_INDEX_SUM) == 12, "SDHP_ANS_QUEST_SYSTEM_INDEX_SUM must be 12 bytes");
static_assert(sizeof(SDHP_REQ_QUEST_SYSTEM_ADD_STATS) == 12, "SDHP_REQ_QUEST_SYSTEM_ADD_STATS must be 12 bytes");

struct OBJECTSTRUCT;

class CQuestSystem
{
public:
	CQuestSystem();
	virtual ~CQuestSystem();

	void LoadConfig(LPSTR szFile);	// dump 140383EF0, Plugins\CustomQuestConfig.xml
	void Load(LPSTR szFile);	// dump 140470250, Plugins\CustomQuest.xml (after the config: the multipliers are applied here)
	bool IsEnable() { return this->m_bEnable; }

	void TalkToNpc(int aIndex);	// dump 140470A50, NPC 417
	void MonsterKill(OBJECTSTRUCT * lpMonsterObj, OBJECTSTRUCT * lpObj);	// dump 140471F60
	void CommandHint(int aIndex);	// dump ManagementProc 544 (/egquest)

	void DGAnsLoad(SDHP_ANS_QUEST_SYSTEM_LOAD * lpMsg);	// dump 140471BF0
	void GDReqIndexSum();	// dump 1404719C0, once per configuration load (TimerProcQueue)
	void DGAnsIndexSum(SDHP_ANS_QUEST_SYSTEM_INDEX_SUM * lpMsg);	// dump 140471AF0

	void GDReqSave(int aIndex);	// dump 1404718C0
private:
	void Init();	// dump 140470000
	bool IsQuest(int iIndex);	// dump 1404709E0
	int GetClassPrize(int iClass, int iQuestIndex);	// dump 140470A10
	void Msg(int aIndex, const char * szFormat, ...);	// dump 140471300
	void Status(int aIndex);	// dump 140471C70
	void GiveClassPrize(int aIndex, int iPrize);	// dump TalkToNpc
	void GiveDefaultPrize(int aIndex);	// dump TalkToNpc
	void GiveLevels(int aIndex, int iLevelUp);	// dump 1404713B0
	void NextQuest(int aIndex);	// dump TalkToNpc
	void GDReqAddStats(int aIndex, int iStats);	// dump 140471A00

	int m_iClassPrizeCount[MAX_QUEST_SYSTEM_CLASS];	// +0
	QUEST_SYSTEM_QUEST m_Quest[MAX_QUEST_SYSTEM_QUEST + 1];	// +64
	QUEST_SYSTEM_CLASS_PRIZE m_ClassPrize[MAX_QUEST_SYSTEM_CLASS][MAX_QUEST_SYSTEM_CLASS_PRIZE];	// +91264
	bool m_bEnable;	// +102784 <QuestSystemConfig Enable>
	bool m_bIndexSumRequested;	// +102788
	int m_iStatMultiplier;	// +102792
	int m_iLvlMultiplier;	// +102796
	int m_iZenMultiplier;	// +102800
	int m_iMobMultiplier;	// +102804
	int m_iCashMultiplier;	// +102808
	int m_iBaseExperience;	// +102812: experience of one LvlUp
	int m_iLevelLimit;	// +102816: levels given at most
	int m_iQuestLimit;	// +102820: TOP n of the index sum
	int m_iMaxQuest;	// +102824: highest quest index open
	int m_iLimit[MAX_QUEST_SYSTEM_LIMIT];	// +102828
};

extern CQuestSystem g_QuestSystem;

#endif
