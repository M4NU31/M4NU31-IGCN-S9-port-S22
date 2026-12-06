//////////////////////////////////////////////////////////////////////
// DailyReward.h
// S22 rewards of the daily reward window, dump IGC.dll 22.1.1.0 T4: RTTI CDailyReward (vftable 10E85EAC), object 10F95DD8
// (0x148 bytes, constructor 10D2E920 from the CRT initializer).
//
// Init 10D2E9D0 (virtualized) reads the LangID table (CustomText section DailyReward) of each day, week and the month from
// .\Data\Local\DailyReward.bmd. Its loader is rebuilt here from the evidence outside the VM: the strings it uses
// (10E85D9C..10E85EA0, in this order: path, "Error", "DailyReward.bmd file not found", DailyRewards, DailyReward, Day,
// Number, "Error", "[DailyRewards] Invalid Day Number", LangID, WeeklyBonus, Week, Number, "Error", "[DailyRewards] Invalid
// Week Number", LangID, MonthlyBonus, LangID), the table read by GetLangID 10D2E990 and the XML of the S22 client (XOR of the
// .bmd files, key 10EDF86C). No "corrupted" string and no "Enable" string exist: the root attributes Enable / Password
// (ServerInfo editor) are not read by the client. The handling of a missing / corrupted file and of an invalid number
// follows the native XML loaders (CItemSellSystem 10D3A200); it is not verified against the VM.
// S2C C1 FA:2E (GameProtocol 10D7A580) keeps the status bytes of the 36 cells in m_btStatus (no reader found).
#ifndef DAILYREWARD_H
#define DAILYREWARD_H

#define DAILY_REWARD_FILE			".\\Data\\Local\\DailyReward.bmd"	// dump 10E85D9C
#define MAX_DAILY_REWARD_DAY		31			// dump 10D7A5B3
#define MAX_DAILY_REWARD_WEEK		4			// dump 10D7A5C0
#define MAX_DAILY_REWARD_STATE		36			// dump 10D7A591..10D7A5AA: bytes of S2C FA:2E

// dump 10D2E990: one reward of the table (8 bytes), at the index Number - 1. GetLangID reads +0x04; the first field is
// written only by the virtualized Init (here the Number of the XML, no reader found)
struct DAILY_REWARD_INFO
{
	int iNumber;		// +0x00 Day 1..31 / Week 1..4 of DailyReward.bmd
	int iLangID;		// +0x04 text of the section DailyReward, -1 none
};

class CDailyReward
{
public:
	CDailyReward();											// dump 10D2E920
	virtual ~CDailyReward();								// dump 10D2E950 / 10D2E960

	void Init();											// dump 10D2E9D0 (virtualized, rebuilt loader)

	int GetLangID(BYTE btType, int iIndex);					// dump 10D2E990 (eDailyRewardType of UIDailyReward.h)
	void SetStatus(const BYTE* lpStatus);					// part of GameProtocol 10D7A580

	DAILY_REWARD_INFO m_Day[MAX_DAILY_REWARD_DAY];			// +0x04
	DAILY_REWARD_INFO m_Week[MAX_DAILY_REWARD_WEEK];		// +0xFC
	int m_iMonthLangID;										// +0x11C
	BYTE m_btLoaded;										// +0x120 zeroed by the constructor (native writer/meaning not recovered; no VM-only producer is asserted)
	BYTE m_btStatus[MAX_DAILY_REWARD_STATE];				// +0x121 S2C FA:2E
};

extern CDailyReward gDailyReward;	// dump 10F95DD8

#endif
