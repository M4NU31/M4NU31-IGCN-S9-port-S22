//////////////////////////////////////////////////////////////////////
// GensSystemDS.h
// S22: Gens system of the ExDataServer (object 14029B5E8, ~0x1A0 bytes, no RTTI). From the 9.5 GensSystem_EDS.
#ifndef GENSSYSTEMDS_H
#define GENSSYSTEMDS_H

#pragma once

#include <map>
#include <string>
#include "Query.h"
#include "GensSystemProtocol.h"

#define MAX_GENS_CLASS	14

// ranking record of a member (0x1C bytes, value of the influence maps)
struct GENS_RANKING_USER
{
	char szName[12];		// +0x00
	int iContributePoint;	// +0x0C
	int iGensClass;			// +0x10
	int iRank;				// +0x14
	int iReward;			// +0x18
};

// class table entry (0x14 bytes, GensSystem.xml RankingSettings/Gens)
struct GENS_RANKING_DATA
{
	int iGensClass;			// +0x00
	int iContributePoint;	// +0x04
	int iRankingPosition;	// +0x08
	BYTE btRewardItemCat;	// +0x0C
	WORD wRewardItemIndex;	// +0x0E
	int iRewardItemCount;	// +0x10
};

class CGensSystemDS
{
public:
	CGensSystemDS();										// 140046350
	~CGensSystemDS();										// 1400464D0

	BOOL Init();											// 140046580
	void LoadFile(const char * szFile);						// 1400467E0
	int CalcGensClass(int iContributePoint, int iRank);		// 140046B80
	int GetInfluence(char * szName);						// 140046C40: -1 = not a member
	void RankingTimer();									// 140046D00
	void GDReqGensInfo(int aIndex, _tagPMSG_REQ_ABUSING_INFO * aRecv);					// 140046D70 (F8:01)
	void GDReqRegGensMember(int aIndex, _tagPMSG_REQ_REG_GENS_MEMBER_EXDB * aRecv);		// 1400470C0 (F8:03)
	void GDReqSecedeGensMember(int aIndex, _tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB * aRecv);	// 1400473B0 (F8:05)
	void GDReqSaveContributePoint(_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB * aRecv);		// 1400476C0 (F8:07)
	void GDReqSaveAbusingKillUserName(_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB * aRecv);	// 1400477A0 (F8:08)
	void GDReqAbusingInfo(int aIndex, _tagPMSG_REQ_ABUSING_INFO * aRecv);				// 140047890 (F8:09)
	void GDReqGensRewardCheck(int aIndex, _tagPMSG_REQ_GENS_REWARD_CHECK_EXDB * aRecv);	// 140047A60 (F8:0C)
	void GDReqGensRewardComplete(_tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB * aRecv);		// 140047BC0 (F8:0E)
	void GDReqGensMemberCount(int aIndex, _tagPMSG_REQ_GENS_MEMBER_COUNT * aRecv);		// 140047C30 (F8:0F)
	void GDReqGensRewardDay(int aIndex, _tagPMSG_REQ_GENS_REWARD_DAY * aRecv);			// 140047CE0 (F8:13)
	void ReloadCurrentMonth();								// 140047DB0
	void MakeRanking();										// 140047E30
	void ManualRefreshRanking(BYTE btType);					// 140048A80 (0 = System Administrator, 1 = Game Master)

	BYTE m_bCanJoinPartyWhileOppositeGens;					// +0x19C
	BYTE m_bCanJoinGuildWhileOppositeGens;					// +0x19D
	BYTE m_bCanJoinUnionWhileOppositeGens;					// +0x19E

private:
	std::map<std::string, GENS_RANKING_USER> m_mapDuprian;	// +0x000
	std::map<std::string, GENS_RANKING_USER> m_mapVanert;	// +0x010
	GENS_RANKING_DATA m_RankingData[MAX_GENS_CLASS];		// +0x020
	CRITICAL_SECTION m_criti;								// +0x138
	DWORD m_dwLastRankingTick;								// +0x160
	int m_iGensRankingMonth;								// +0x168
	CQuery m_GensDB;										// +0x170 (pointer in the dump)
	CQuery m_RankingDB1;									// +0x178
	CQuery m_RankingDB2;									// +0x180
	int m_iDuprianMemberCount;								// +0x188 (never updated in the dump)
	int m_iVanertMemberCount;								// +0x18C (never updated in the dump)
	int m_iRewardStartDay;									// +0x190
	int m_iRewardEndDay;									// +0x194
	int m_iMinRankToGainReward;								// +0x198
};

extern CGensSystemDS g_GensSystemDS;	// 14029B5E8

#endif
