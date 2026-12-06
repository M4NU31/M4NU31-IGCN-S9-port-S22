//////////////////////////////////////////////////////////////////////
// AnniversaryEvent.h
// Anniversary event (dump CAnniversaryEvent 1402BD0A0..1402C1930, Events\AnniversaryEvent.xml): up to 30 dated quests per
// account whose objectives advance from many systems (AddProgress), each completed quest raises the event level: experience
// buff of the level and item rewards collected into the Gremory Case.
// DataServer 7A:00/01 quests, 7A:02/03 rewards (IGC_Anniversary*), client 02:2E reward list, 02:3A reward claim.
#ifndef ANNIVERSARYEVENT_H
#define ANNIVERSARYEVENT_H

#pragma once

#include "prodef.h"

#define ANNIVERSARY_MAX_QUEST		30
#define ANNIVERSARY_MAX_LEVEL		31

enum ANNIVERSARY_OBJECTIVE
{
	ANNIVERSARY_OBJ_NONE = 0,	// access with the level
	ANNIVERSARY_OBJ_KILL_MONSTER = 1,
	ANNIVERSARY_OBJ_GET_ITEM = 2,	// unused
	ANNIVERSARY_OBJ_DROP_ITEM = 3,
	ANNIVERSARY_OBJ_CHAOS_MIX = 4,	// "Exchange Cherry Blossom Branch": every chaos mix with its ID (dump 1405F19B4), ObjectiveReqType = mix ID
	ANNIVERSARY_OBJ_EXCHANGE_ITEM = 5,	// unused
	ANNIVERSARY_OBJ_EARRING = 6,
	ANNIVERSARY_OBJ_HARMONY = 7,
	ANNIVERSARY_OBJ_LABYRINTH = 8,
	ANNIVERSARY_OBJ_LUCKY_COIN = 9,
	ANNIVERSARY_OBJ_USE_ITEM = 10,
	ANNIVERSARY_OBJ_CARD_DECK = 11,
	ANNIVERSARY_OBJ_PLAY_TIME = 12,	// value = hours
	ANNIVERSARY_OBJ_FRUIT = 13,
	ANNIVERSARY_OBJ_MASTERY_ITEM = 14,
	ANNIVERSARY_OBJ_PENTAGRAM = 15,
	ANNIVERSARY_OBJ_LEVEL = 16,
	ANNIVERSARY_OBJ_AUTUMN = 17,
	ANNIVERSARY_OBJ_CHRISTMAS = 18,
};

struct ANNIVERSARY_SCHEDULE
{
	int iIndex;	// -1 unused
	time_t tStart;
	time_t tEnd;
	int iCharacterLevel;
};

struct ANNIVERSARY_QUEST
{
	int iIndex;	// -1 unused
	int iObjectiveType;
	int iObjectiveCount;
	short sReqType[4];
	short sReqSubType[4];
};

struct ANNIVERSARY_BUFF
{
	int iLevel;	// -1 unused
	int iBuffNumber;
	int iAddExperience;
};

struct ANNIVERSARY_REWARD
{
	int iLevel;	// -1 unused
	int iItemNum;
};

struct OBJECTSTRUCT;

class CAnniversaryEvent
{
public:
	CAnniversaryEvent();
	virtual ~CAnniversaryEvent();

	void Load(LPSTR szFile);
	bool IsEnable() { return this->m_bEnable; }

	void OnCharacterLoad(int aIndex);	// DataServer 7A:00 / 7A:02 requests, dump 1402BE790 / 1402BEE60
	void DGAnsQuestInfo(LPBYTE aRecv);	// dump 1402BE850
	void DGAnsRewardInfo(LPBYTE aRecv);	// dump 1402BEF20
	void GDReqSave(int aIndex);	// quests 7A:01 (dump 1402BE9F0) and rewards 7A:03 (dump 1402BF060)
	// dump 1402BF9E0: iTarget the killed monster, iValue the item code / count of the objective
	void AddProgress(int aIndex, int iTarget, int iObjectiveType, int iValue);
	int GetBuffExperience(OBJECTSTRUCT * lpObj);	// the experience bonus of the active level buff

	void CGReqRewardList(int aIndex);	// 02:2E, dump 1402BF400
	void CGReqGetReward(int aIndex, int iLevel);	// 02:3A, dump 1402BF580

private:
	ANNIVERSARY_SCHEDULE * GetSchedule(int iIndex);
	ANNIVERSARY_QUEST * GetQuest(int iIndex);
	ANNIVERSARY_BUFF * GetBuff(int iLevel);
	ANNIVERSARY_REWARD * GetReward(int iLevel);
	int GetEventLevel(OBJECTSTRUCT * lpObj);	// completed quests - 1, -1 none
	void AddMissingQuests(OBJECTSTRUCT * lpObj);	// dump 1402BE2F0
	void ApplyBuff(OBJECTSTRUCT * lpObj);	// dump 1402BF760
	void UnlockRewards(OBJECTSTRUCT * lpObj);	// dump 1402BF870
	bool IsObjectiveMatch(ANNIVERSARY_QUEST * lpQuest, OBJECTSTRUCT * lpObj, int iTarget, int iValue);
	void GCSendQuestList(int aIndex);	// C2 C3:40, dump 1402BF1D0
	void GCSendQuestProgress(int aIndex, int iQuest, int iCount);	// C3:24, dump 1402BF390
	void GCSendRewardList(int aIndex);	// C3:30, dump 1402BF460

	bool m_bEnable;
	int m_iQuestCount;
	ANNIVERSARY_SCHEDULE m_Schedule[ANNIVERSARY_MAX_QUEST];
	ANNIVERSARY_QUEST m_Quest[ANNIVERSARY_MAX_QUEST];
	ANNIVERSARY_BUFF m_Buff[ANNIVERSARY_MAX_LEVEL];
	time_t m_tRewardStart;
	time_t m_tRewardEnd;
	ANNIVERSARY_REWARD m_Reward[ANNIVERSARY_MAX_LEVEL];
};

extern CAnniversaryEvent g_AnniversaryEvent;

#endif
