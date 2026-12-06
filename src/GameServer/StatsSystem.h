//////////////////////////////////////////////////////////////////////
// StatsSystem.h
// S22 Plugins\StatsSystem.xml (dump CStatsSystem 141A46080, static init 14049D680, loader 14049D8E0, count 14049E1B0,
// reward 14049E870, chat command 14049EA40 from PChatProc, DataServer C2 C3:90 answer 14049E720 / C2 C3:91 save
// 14049E420): per character counters of 8 sections (monster kills, player kills, ...); every <Data> of a section is an
// achievement, rewarded once (VIP, coins, inventory item bags) when its counter reaches Count. The counters are kept by
// the DataServer in IGC_StatsSystem (DS 14002B230 load after the character info, 14002B3E0 save).
//
// The file is not shipped with the S22 suite; its format, as read by the loader 14049D8E0:
//
// <StatsSystem Enabled="1">
//     <!-- Commands: chat commands. Id = section 0..7 (the slot is picked by Id), Tag = the whole chat text, compared
//          without case (e.g. "/kills"), Message = printf format sent as a colored notice (FA:10 type 2) with RGB.
//          Section 0: one line per monster achievement, Message gets (monster name, count).
//          Sections 1..7: the counter of the first achievement not yet rewarded, Message gets (count). -->
//     <Commands>
//         <Command Id="0" Tag="/monsterstats" Message="%s killed: %d" RGB="255;200;0" />
//         <Command Id="1" Tag="/pkstats" Message="Players killed: %d" RGB="255;100;100" />
//         <Command Id="2" Tag="/arcastats" Message="Arca Battle kills: %d" RGB="100;200;255" />
//         <Command Id="3" Tag="/siegestats" Message="Castle Siege deaths: %d" RGB="200;200;200" />
//         <Command Id="4" Tag="/wing3stats" Message="3rd wings created: %d" RGB="150;255;150" />
//         <Command Id="5" Tag="/wing4stats" Message="4th wings created: %d" RGB="150;255;150" />
//         <Command Id="6" Tag="/plus15stats" Message="+15 items created: %d" RGB="255;255;150" />
//         <Command Id="7" Tag="/wing5stats" Message="5th wings created: %d" RGB="150;255;150" />
//     </Commands>
//     <!-- StatsInfo: Section Id 0..7 (a higher Id stops the load with "StatsSystem. Invalid Section ID"),
//          Enabled, EventBagReward = inventory item bag (ItemBag type 3) given with every reward of the section
//          (> 0 to use), Title (read, not used by the dump).
//          Data: Section = id of the achievement inside the section (key of the saved counter, DS column Section),
//          Index = monster class (section 0 only, other sections ignore it), Count = counter needed,
//          AwardVIP / VIPTime = VIP type (VipSystem.xml) and days (> 0 to use), CoinType = 0 WCoin / 1 Goblin Points,
//          CoinValue (> 0 to use), EventBagReward = inventory item bag of this achievement (> 0 to use). -->
//     <StatsInfo>
//         <Section Id="0" Enabled="1" EventBagReward="0" Title="Monster kills">     <!-- gObjLifeCheck: monster killed -->
//             <Data Section="1" Index="275" Count="10" AwardVIP="0" VIPTime="0" CoinType="0" CoinValue="100" EventBagReward="0" />
//         </Section>
//         <Section Id="1" Enabled="1" EventBagReward="0" Title="Player kills">      <!-- gObjPlayerKiller -->
//             <Data Section="1" Index="0" Count="100" AwardVIP="1" VIPTime="7" CoinType="1" CoinValue="50" EventBagReward="0" />
//         </Section>
//         <Section Id="2" Enabled="0" Title="Arca Battle kills" />    <!-- CArcaBattle::AddKillPoint, player killed -->
//         <Section Id="3" Enabled="0" Title="Castle Siege deaths" />  <!-- gObjUserDie in the siege map while the siege runs -->
//         <Section Id="4" Enabled="0" Title="3rd wings" />            <!-- EnchantItemMix 2008 success -->
//         <Section Id="5" Enabled="0" Title="4th wings" />            <!-- EnchantItemMix 2010 success -->
//         <Section Id="6" Enabled="0" Title="+15 items" />            <!-- EnchantItemMix 50 (+14 -> +15) success -->
//         <Section Id="7" Enabled="0" Title="5th wings" />            <!-- EnchantItemMix 2012 success -->
//     </StatsInfo>
// </StatsSystem>
#ifndef STATSSYSTEM_H
#define STATSSYSTEM_H

#pragma once

#include "prodef.h"
#include <vector>
#include <string>

#define MAX_STATS_SYSTEM_SECTION	8

enum STATS_SYSTEM_SECTION_TYPE	// r8d of the 14049E1B0 calls
{
	STATS_SECTION_MONSTER_KILL = 0,	// gObjLifeCheck 14067142A, Index = monster class
	STATS_SECTION_PLAYER_KILL = 1,	// gObjPlayerKiller 140669A43
	STATS_SECTION_ARCA_KILL = 2,	// CArcaBattle::AddKillPoint 14029ABE4
	STATS_SECTION_SIEGE_DEATH = 3,	// gObjUserDie 14066A5CC
	STATS_SECTION_WING3_MIX = 4,	// CEnchantItemMix 1404A62A8 (mix 2008)
	STATS_SECTION_WING4_MIX = 5,	// CEnchantItemMix 1404A7A22 (mix 2010)
	STATS_SECTION_PLUS15_MIX = 6,	// CEnchantItemMix 1404A277B (mix 50)
	STATS_SECTION_WING5_MIX = 7,	// CEnchantItemMix 1404AAB52 (mix 2012)
};

struct STATS_SYSTEM_DATA	// <Data>, dump 0x20 bytes
{
	int iIndex;	// +0x00 Index (monster class of section 0)
	int iCount;	// +0x04 Count
	int iAwardVIP;	// +0x08 AwardVIP
	int iVIPTime;	// +0x0C VIPTime (days)
	int iCoinType;	// +0x10 CoinType
	int iCoinValue;	// +0x14 CoinValue
	int iSection;	// +0x18 Section (achievement id)
	int iEventBagReward;	// +0x1C EventBagReward
};

struct STATS_SYSTEM_SECTION	// <Section>, dump 0x40 bytes (ctor 14049D650)
{
	bool bEnabled;	// +0x00
	int iEventBagReward;	// +0x04
	std::string strTitle;	// +0x08
	std::vector<STATS_SYSTEM_DATA> vtData;	// +0x28
};

struct STATS_SYSTEM_COMMAND	// <Command>, dump 0x50 bytes (ctor 14049D720)
{
	int iId;	// +0x00
	std::string strTag;	// +0x08
	std::string strMessage;	// +0x28
	BYTE btRGB[3];	// +0x48 "R;G;B"
};

struct STATS_SYSTEM_USER_DATA	// counter of an achievement, dump 0x10 bytes, PlayerData +83664 (0x146D0) vector[8]
{
	int iCount;	// +0x00
	int iGoal;	// +0x04 Count of the <Data> (zero set) or the DataServer value; not used by the dump
	int iSection;	// +0x08 <Data Section>
	bool bRewarded;	// +0x0C
};

#pragma pack (1)
struct SDHP_STATS_SYSTEM	// C2 C3:90 DataServer -> GS (GS 14049E720, DS 14002B230) and C2 C3:91 GS -> DataServer (GS 14049E420,
{							// DS 14002B3E0), followed by the sum of iCount STATS_SYSTEM_ENTRY
	PWMSG_HEAD2 h;	// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 5 character name (the DataServer load leaves it empty)
	int iCount[MAX_STATS_SYSTEM_SECTION];	// 16 entries of each section
	int aIndex;	// 48 (load); left uninitialized by the save of the dump
};

struct STATS_SYSTEM_ENTRY	// 20 bytes
{
	int iSectionIndex;	// 0 section 0..7 (DS column Id)
	int iCount;	// 4 (DS column Count)
	int iGoal;	// 8 0 from both sides; the load copies it to STATS_SYSTEM_USER_DATA::iGoal
	int iSection;	// 12 <Data Section> (DS column Section)
	BYTE btRewarded;	// 16 (DS column Awarded)
	BYTE btPad[3];	// 17
};
#pragma pack ()

static_assert(sizeof(SDHP_STATS_SYSTEM) == 0x34, "SDHP_STATS_SYSTEM must be 52 bytes");
static_assert(sizeof(STATS_SYSTEM_ENTRY) == 0x14, "STATS_SYSTEM_ENTRY must be 20 bytes");
static_assert(sizeof(STATS_SYSTEM_DATA) == 0x20, "STATS_SYSTEM_DATA must be 32 bytes");
static_assert(sizeof(STATS_SYSTEM_USER_DATA) == 0x10, "STATS_SYSTEM_USER_DATA must be 16 bytes");

struct OBJECTSTRUCT;

class CStatsSystem
{
public:
	CStatsSystem();
	virtual ~CStatsSystem();

	void Load(LPSTR szFile);	// dump 14049D8E0
	bool IsEnable() { return this->m_bEnable; }	// dump byte 141A46500 (+0x480)

	void AddCount(int aIndex, int iSection, int iIndex);	// dump 14049E1B0
	bool ChatCommand(int aIndex, LPCSTR szText);	// dump 14049EA40 (PChatProc 1405CEF97)

	void DGAnsUserData(SDHP_STATS_SYSTEM * lpMsg);	// dump 14049E720
	void GDReqSaveUserData(OBJECTSTRUCT * lpObj);	// dump 14049E420 (gObjGameClose 1406652C1)

private:
	void ClearSections();	// dump 14049D7B0
	void ZeroUserDataSet(OBJECTSTRUCT * lpObj);	// dump 14049E300
	bool Reward(int aIndex, int iSection, int iDataSection);	// dump 14049E870
	int GetMonsterIndex(int iDataSection);	// dump 14049EC50

	STATS_SYSTEM_SECTION m_Section[MAX_STATS_SYSTEM_SECTION];	// +0x000
	STATS_SYSTEM_COMMAND m_Command[MAX_STATS_SYSTEM_SECTION];	// +0x200
	bool m_bEnable;	// +0x480
};

extern CStatsSystem g_StatsSystem;

#endif
