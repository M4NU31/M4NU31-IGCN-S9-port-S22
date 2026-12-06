//////////////////////////////////////////////////////////////////////
// CustomQuest.h
// S22 Plugins\CMDQuestSystem.xml (dump CCustomQuest 141293A30, loader 1402D49A0, NPC talk 1402D5FB0, monster kill
// 1402D6C10, item pick up 1402D6F50, reward 1402D5B30, Commands.ini CustomQuestCMD 548 /customquest <parameter>):
// a chain of kill / collect quests by index, started at the NPC of <General> or with the command, progress saved in
// IGC_CustomQuestData by the DataServer (C1 C3:81 load, C3:80 answer and save).
#ifndef CUSTOMQUEST_H
#define CUSTOMQUEST_H

#pragma once

#include "prodef.h"

enum CUSTOM_QUEST_STATE	// PlayerData +75336
{
	CUSTOM_QUEST_STATE_NONE = 0,
	CUSTOM_QUEST_STATE_PROGRESS = 1,
	CUSTOM_QUEST_STATE_COMPLETE = 2,	// objective done, reward at the NPC or with the finish parameter
	CUSTOM_QUEST_STATE_FINISHED = 3,
};

enum CUSTOM_QUEST_START_TYPE	// <Quest StartType>
{
	CUSTOM_QUEST_START_NPC = 0,
	CUSTOM_QUEST_START_COMMAND = 1,
};

enum CUSTOM_QUEST_KIND	// <Quest QuestKind>
{
	CUSTOM_QUEST_KIND_KILL = 0,
	CUSTOM_QUEST_KIND_ITEM = 1,
};

enum CUSTOM_QUEST_COMMAND	// <Command> <Parameter>, by order
{
	CUSTOM_QUEST_COMMAND_STATUS = 0,	// dump 1402D6A90
	CUSTOM_QUEST_COMMAND_FINISH = 1,	// dump 1402D6860
	CUSTOM_QUEST_COMMAND_START = 2,	// dump 1402D6670
	CUSTOM_QUEST_COMMAND_CANCEL = 3,	// GM: /customquest <parameter> <name> (dump 1402D6820)
	MAX_CUSTOM_QUEST_COMMAND = 4,
};

enum CUSTOM_QUEST_TEXT_ID	// <Language> <Text ID>
{
	CUSTOM_QUEST_TEXT_NAME = 0,	// quest name
	CUSTOM_QUEST_TEXT_KILL = 1,	// count, monster
	CUSTOM_QUEST_TEXT_COLLECT = 2,	// count, item
	CUSTOM_QUEST_TEXT_RETURN = 3,	// NPC, map, x, y
	CUSTOM_QUEST_TEXT_FINISHED = 4,
	CUSTOM_QUEST_TEXT_OBJECTIVE_DONE = 5,
	CUSTOM_QUEST_TEXT_KILL_PROGRESS = 7,	// monster, count, needed
	CUSTOM_QUEST_TEXT_ITEM_PROGRESS = 8,	// item, count, needed
	CUSTOM_QUEST_TEXT_NO_QUEST = 10,
	CUSTOM_QUEST_TEXT_GLOBAL_NOTICE = 11,	// character name
	CUSTOM_QUEST_TEXT_LEVEL = 12,	// minimum level
	CUSTOM_QUEST_TEXT_USE_COMMAND = 13,
	CUSTOM_QUEST_TEXT_GO_TO_NPC = 14,	// NPC, map, x, y
	CUSTOM_QUEST_TEXT_NOT_STARTED = 15,
};

struct CUSTOM_QUEST_REWARD_ITEM	// dump 16 bytes
{
	WORD wItemType;	// +0
	BYTE btMinLevel;	// +2
	BYTE btMaxLevel;	// +3
	BYTE btExcOptCount;	// +4
	BYTE btAncient;	// +5
	BYTE btSocketSlotCount;	// +6 (not used by the dump)
	BYTE btDurability;	// +7
	BYTE btOption;	// +8
	BYTE btSkill;	// +9
	BYTE btLuck;	// +10
	BYTE btElemental;	// +11
	int iPeriod;	// +12 minutes
};

struct CUSTOM_QUEST_REWARD	// dump quest +64
{
	int iZen;	// +0
	int iRuud;	// +4
	int iGoblinPoint;	// +8
	int iWCoin;	// +12
	int iResets;	// +16
	int iLevels;	// +20
	int iLevelUpPoints;	// +24 LvlUpPOints
	std::vector<CUSTOM_QUEST_REWARD_ITEM> vtItem;	// +32
};

struct CUSTOM_QUEST	// dump map value
{
	int iID;	// +0
	std::string strName;	// +8
	bool bGlobalNotice;	// +40
	short sStartType;	// +42
	short sQuestKind;	// +44
	short sMinLevel;	// +46 level + master level
	short sMaxLevel;	// +48
	short sMonsterId;	// +50
	WORD wItemType;	// +52
	BYTE btItemMinLevel;	// +54
	BYTE btItemMaxLevel;	// +55
	short sCount;	// +56 monsters to kill or items to bring
	CUSTOM_QUEST_REWARD Reward;	// +64
};

struct CUSTOM_QUEST_TEXT	// dump 40 bytes
{
	short sID;	// +0
	std::string strText;	// +8
};

#pragma pack (1)
struct SDHP_REQ_CUSTOM_QUEST_LOAD	// C1 C3:81 to the DataServer, 28 bytes (dump 1403CE220, DS 140026EC0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterId;	// 8
	BYTE btPad[16];	// 12
};

struct SDHP_ANS_CUSTOM_QUEST_LOAD	// C1 C3:80 from the DataServer, 28 bytes (DS 140026EC0, GS 1403CE2B0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterId;	// 8
	int iQuestIndex;	// 12 IGC_CustomQuestData.Questid
	int iState;	// 16
	int iCount;	// 20
	int iSavePoints;	// 24
};

struct SDHP_REQ_CUSTOM_QUEST_SAVE	// C1 C3:80 to the DataServer, 28 bytes (dump 1403CE3C0, DS 140027000)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4 (left 0 by the dump)
	int iCharacterId;	// 8
	int iQuestIndex;	// 12
	int iState;	// 16
	int iCount;	// 20
	int iSavePoints;	// 24
};
#pragma pack ()

static_assert(sizeof(SDHP_REQ_CUSTOM_QUEST_LOAD) == 28, "SDHP_REQ_CUSTOM_QUEST_LOAD must be 28 bytes");
static_assert(sizeof(SDHP_ANS_CUSTOM_QUEST_LOAD) == 28, "SDHP_ANS_CUSTOM_QUEST_LOAD must be 28 bytes");
static_assert(sizeof(SDHP_REQ_CUSTOM_QUEST_SAVE) == 28, "SDHP_REQ_CUSTOM_QUEST_SAVE must be 28 bytes");

struct OBJECTSTRUCT;

class CCustomQuest
{
public:
	CCustomQuest();	// dump 1402D47D0
	virtual ~CCustomQuest();

	void Load(LPSTR szFile);	// dump 1402D49A0
	bool IsEnable() { return this->m_bEnable; }	// dump 1400AC870
	bool IsQuestNpc(OBJECTSTRUCT * lpNpc);	// dump 1402D71A0

	void Command(OBJECTSTRUCT * lpObj, LPSTR szParameter, LPSTR szName);	// dump ManagementProc 548
	void NpcTalk(int aIndex);	// dump 1402D5FB0
	void MonsterKill(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpMonsterObj);	// dump 1402D6C10
	void ItemGet(OBJECTSTRUCT * lpObj, WORD wItemType, BYTE btItemLevel);	// dump 1402D6F50

	void GDReqLoad(int aIndex);	// dump 1403CE220
	void DGAnsLoad(SDHP_ANS_CUSTOM_QUEST_LOAD * lpMsg);	// dump 1403CE2B0
	void GDReqSave(int aIndex);	// dump 1403CE3C0

private:
	void Clear();	// dump 1402D48F0
	CUSTOM_QUEST * GetQuest(int iIndex);	// dump 1402D6490
	const char * GetText(int iTextID);	// dump 1402D64E0
	void SendMsg(int aIndex, const char * szFormat, ...);	// dump 1402D65B0
	void StartQuest(int aIndex, int iIndex);	// dump 1402D6520
	void Status(int aIndex);	// dump 1402D6A90
	void Finish(int aIndex);	// dump 1402D6860
	void StartNext(int aIndex);	// dump 1402D6670
	void Cancel(int aIndex);	// dump 1402D6820
	void FinishQuest(int aIndex, CUSTOM_QUEST * lpQuest);	// dump 1402D5FB0 / 1402D6860 common part
	void Reward(int aIndex, CUSTOM_QUEST_REWARD * lpReward);	// dump 1402D5B30

	bool m_bEnable;	// +8
	WORD m_wNpcId;	// +10
	BYTE m_btNpcMap;	// +12
	BYTE m_btNpcX;	// +13
	BYTE m_btNpcY;	// +14
	bool m_bUseRGB;	// +16
	BYTE m_btRGB[3];	// +17 MsgColorRGB "R,G,B"
	bool m_bSavePoints;	// +20: the level up points of the rewards are counted (PlayerData +75344)
	std::map<int, CUSTOM_QUEST> m_mapQuest;	// +24
	std::vector<CUSTOM_QUEST_TEXT> m_vtText;	// +40 <Language>
	std::vector<CUSTOM_QUEST_TEXT> m_vtCommand;	// +64 <Command>
};

extern CCustomQuest g_CustomQuest;

#endif
