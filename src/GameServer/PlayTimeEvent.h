//////////////////////////////////////////////////////////////////////
// PlayTimeEvent.h
// Play time event (dump CPlayTimeEvent 14046EB70..14046F770, Events\PlayTime.xml): play time of the account accumulates,
// each round reached gives the item bag of the round once (client 79:04 info, 79:06 reward).
// DataServer 79:01 load / 79:02 save per account.
#ifndef PLAYTIMEEVENT_H
#define PLAYTIMEEVENT_H

#pragma once

#include <map>
#include "prodef.h"

struct PLAYTIME_ROUND
{
	int iNumber;
	int iTime;	// total play time, seconds
	int iItemBagID;
};

#pragma pack (1)
struct SDHP_PLAYTIME_INFO	// C1 79:01 load (20 bytes) / answer, 79:02 save (28 bytes)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btCompleteRound;	// 13
	BYTE btReceivedRound;	// 14
	BYTE unk15[3];
	int iPlayTime;	// 18
};
#pragma pack ()

class CPlayTimeEvent
{
public:
	CPlayTimeEvent();
	virtual ~CPlayTimeEvent();

	void Load(LPSTR szFile);
	void GDReqLoad(struct OBJECTSTRUCT * lpObj);	// dump 14046EF30
	void DGAnsLoad(SDHP_PLAYTIME_INFO * lpMsg);	// dump 14046EFE0
	void GDReqSave(struct OBJECTSTRUCT * lpObj);	// dump 14046F130
	void Process(struct OBJECTSTRUCT * lpObj);	// every second, dump 14046F280
	void CGReqInfo(int aIndex);	// 79:04, dump 14046F6A0
	void CGReqReward(int aIndex);	// 79:06, dump 14046F770

	bool IsActive();
private:
	PLAYTIME_ROUND * GetRound(int iNumber);
	void GCSendState(struct OBJECTSTRUCT * lpObj);	// 79:03, dump 14046F4C0
	void GCSendRewardState(struct OBJECTSTRUCT * lpObj);	// 79:05, dump 14046F600

	bool m_bEnable;
	WORD m_wMinLevel;
	BYTE m_btMaxRound;
	std::map<int, PLAYTIME_ROUND> m_mapRound;
};

extern CPlayTimeEvent g_PlayTimeEvent;

#endif
