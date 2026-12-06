//////////////////////////////////////////////////////////////////////
// CustomRankSystem.h
// S22 Plugins\CustomRank.xml (dump CustomRankSystem 141293A90, loader 1402D7700, rank 1402D7AC0 / 1402D7D20, viewport
// 1402D7F80, VIP upgrade 1402D8380): a rank icon per player (private DB rank, Ice Wind / Castle Siege lord, VIP type,
// resets, level) shown over the players of the viewport with C2 FA:B2.
#ifndef CUSTOMRANKSYSTEM_H
#define CUSTOMRANKSYSTEM_H

#pragma once

#include "prodef.h"

#define MAX_CUSTOM_RANK	120

struct CUSTOM_RANK	// dump 84 bytes
{
	int iIndex;	// +0
	int iMinLevel;	// +4
	int iMaxLevel;	// +8
	int iMinReset;	// +12
	int iMaxReset;	// +16
	int iMinGR;	// +20
	int iMaxGR;	// +24
	int iVipType;	// +36
	bool bIWCLord;
	bool bSiegeLord;
	std::string strImageName;
};

#pragma pack (1)
struct PMSG_CUSTOM_RANK_VIEWPORT	// C2 FA:B2, dump 1402D7F80; the player first, then the players of the viewport
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
};

struct PMSG_CUSTOM_RANK_ENTRY	// 4 bytes from 6
{
	WORD wIndex;	// 0
	BYTE btRank;	// 2 - 0xFF none
	BYTE btPad;
};
#pragma pack ()

static_assert(sizeof(PMSG_CUSTOM_RANK_VIEWPORT) == 6, "PMSG_CUSTOM_RANK_VIEWPORT must be 6 bytes");
static_assert(sizeof(PMSG_CUSTOM_RANK_ENTRY) == 4, "PMSG_CUSTOM_RANK_ENTRY must be 4 bytes");

struct OBJECTSTRUCT;

class CustomRankSystem
{
public:
	CustomRankSystem();
	virtual ~CustomRankSystem();

	void Load(LPSTR szFile);	// dump 1402D7700
	void Run(OBJECTSTRUCT * lpObj);	// dump 1402D7F80, gObjSecondProc timer 101 (140539B48): the viewport send of one object
	void SyncIceWindRank(OBJECTSTRUCT * lpObj);	// Reconcile only a changed Ice Wind lord icon; existing precedence and no repeated VIP upgrades
	void SetRank(OBJECTSTRUCT * lpObj);	// dump 1402D84D0
	bool IsEnable() { return this->m_bEnable; }	// dump 1402D7600

private:
	int GetRankAnyCondition(OBJECTSTRUCT * lpObj);	// dump 1402D7AC0
	int GetRankAllConditions(OBJECTSTRUCT * lpObj);	// dump 1402D7D20
	int GetSpecialRank(OBJECTSTRUCT * lpObj);	// DB/private, lord and Equality; -2 only means normal fallback
	int SelectRank(OBJECTSTRUCT * lpObj, int iSpecialRank);	// Pure Any/All fallback, no writes/VIP upgrade/packets
	void VipRankUp(OBJECTSTRUCT * lpObj);	// dump 1402D8380
	void GCSendViewport(OBJECTSTRUCT * lpObj);	// dump 1402D7F80

	bool m_bEnable;	// +10088
	int m_iSiegeLordRank;	// 1412961FC
	int m_iIWCLordRank;	// 141296200
	bool m_bDBRankPriority;	// +10100
	int m_iVIPRankUpType;	// +10104: 1 resets, 2 grand resets, 3 level
	bool m_bVipConditionMandatory;	// +10108
	bool m_bMeetAllConditions;	// +10109
	std::vector<CUSTOM_RANK> m_vtRank;
};

extern CustomRankSystem g_CustomRankSystem;

#endif
