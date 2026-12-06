//////////////////////////////////////////////////////////////////////
// GuideQuest.h
// S22 guide quests (dump CGuideQuestNew 1402E2B60..1402E5BD0, GuideQuestNew.cpp): Data\Quests\GuideQuest.xml, a
// chain of quests done one after the other (the current one is the highest index reached). Client F6:51 complete,
// 52 give up, 53 give up the chapter, 54 move, 55 reach target; server F6:50 state, 51 result. Progress in the
// DataServer (F6:10 load, F6:11 save, procedures IGC_LoadGuideQuestInfo / IGC_SaveGuideQuestInfo).
#ifndef GUIDEQUEST_H
#define GUIDEQUEST_H

#pragma once

#include <map>
#include <string>
#include "prodef.h"

#define GUIDEQUEST_CLASS_COUNT	16
#define GUIDEQUEST_REWARD_ITEM	3

#pragma pack(push, 1)
struct SDHP_GUIDEQUEST_ENTRY	// DataServer row: 24 bytes, F6:10 load / F6:11 save.
{
	WORD wIndex;
	WORD wPad;
	int iCount;
	BYTE btState;
	BYTE btPad[7];
	INT64 i64Date;	// Unix epoch seconds.
};

struct SDHP_ANS_GUIDEQUEST_LOAD	// DataServer -> GameServer, C2:F6:10; up to 500 rows follow.
{
	PWMSG_HEAD2 h;	// C2:F6:10
	BYTE btReserved[3];	// 5
	int aIndex;	// 8
	int iDBNumber;	// 12: echoes the requested character DBNumber
	int iCount;	// 16
};
#pragma pack(pop)

enum GUIDEQUEST_KIND
{
	GUIDEQUEST_KIND_ITEM = 1,	// have TargetCount of the QuestType/QuestSubType item
	GUIDEQUEST_KIND_KILL_MONSTER = 2,	// kill TargetCount of monster QuestType (party shares)
	GUIDEQUEST_KIND_LEVEL = 3,	// total level QuestType
	GUIDEQUEST_KIND_CLASSIC_QUEST = 4,	// classic quest QuestType completed
	GUIDEQUEST_KIND_REACH = 5,	// stand on MapNumber CoordinateX/Y
};

enum GUIDEQUEST_STATE
{
	GUIDEQUEST_STATE_ACTIVE = 1,
	GUIDEQUEST_STATE_DONE = 2,	// objective reached, waiting for F6:51
	GUIDEQUEST_STATE_FINISHED = 3,	// completed or given up
};

struct GUIDEQUEST_INFO
{
	WORD wIndex;
	std::string szName;
	BYTE btChapter;
	BYTE btClass[GUIDEQUEST_CLASS_COUNT];	// 0 no, 1 yes, 2..5 after the 1st..4th class change
	BYTE btQuestKind;
	short sQuestType;
	short sQuestSubType;
	short sTargetCount;
	short sGateNumber;
	short sMapNumber;
	BYTE btX;
	BYTE btY;
	int iRewardExp;
	int iRewardZen;
	int iRewardItem[GUIDEQUEST_REWARD_ITEM];	// -1 none
	BYTE btRewardItemLevel[GUIDEQUEST_REWARD_ITEM];
	short sRewardItemCount[GUIDEQUEST_REWARD_ITEM];
};

struct GUIDEQUEST_USER
{
	WORD wIndex;
	int iCount;
	BYTE btState;
	INT64 i64Date;
	bool bChanged;
};

struct OBJECTSTRUCT;

class CGuideQuest
{
public:
	CGuideQuest();
	virtual ~CGuideQuest();

	void Load(LPSTR szFile);	// dump 1402E2B60
	void GDReqLoad(int aIndex);	// F6:10, dump 1402E37E0
	void DGAnsLoad(LPBYTE aRecv);	// dump 1402E3890
	void GDReqSave(int aIndex);	// F6:11, dump 1402E3AD0

	void CGReqComplete(LPBYTE aRecv, int aIndex);	// F6:51, dump 1402E4710
	void CGReqGiveUp(LPBYTE aRecv, int aIndex);	// F6:52, dump 1402E48A0
	void CGReqGiveUpChapter(LPBYTE aRecv, int aIndex);	// F6:53, dump 1402E49F0
	void CGReqMove(LPBYTE aRecv, int aIndex);	// F6:54, dump 1402E4CD0
	void CGReqReachTarget(LPBYTE aRecv, int aIndex);	// F6:55, dump 1402E4E90

	void MonsterKill(int aIndex, int iMonster);	// dump 1402E3F20
	void LevelUp(int aIndex);	// dump 1402E4430
	void ClassicQuestChange(int aIndex);	// dump 1402E44E0
	void ItemChange(int aIndex);	// dump 1402E4640

private:
	GUIDEQUEST_INFO * GetInfo(WORD wIndex);
	GUIDEQUEST_USER * GetCurrent(OBJECTSTRUCT * lpObj);	// dump 1402E3D50
	bool IsClassAllowed(OBJECTSTRUCT * lpObj, GUIDEQUEST_INFO * lpInfo);
	void StartNext(OBJECTSTRUCT * lpObj);	// dump 1402E54C0
	void SetQuest(OBJECTSTRUCT * lpObj, WORD wIndex);	// dump 1402E3C80
	void AddCount(OBJECTSTRUCT * lpObj, int iMonsterClass);
	void SetDone(OBJECTSTRUCT * lpObj, GUIDEQUEST_USER * lpQuest);
	int GiveReward(OBJECTSTRUCT * lpObj, GUIDEQUEST_INFO * lpInfo);	// dump 1402E4F10
	void GCState(int aIndex);	// F6:50, dump 1402E3DE0
	void GCResult(int aIndex, WORD wIndex, BYTE btResult);	// F6:51, dump 1402E3ED0
	bool IsPlaying(int aIndex);

	bool m_bAllowGiveUp;
	std::map<WORD, GUIDEQUEST_INFO> m_mapInfo;
};

extern CGuideQuest g_GuideQuest;

void GuideQuestRewardItemCreate(int aIndex, int iItem, BYTE btLevel, BYTE btDur);	// dump 1402E5BD0, also used by CMuQuest::GiveReward

#endif
