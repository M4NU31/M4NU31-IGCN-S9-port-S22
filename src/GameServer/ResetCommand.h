//////////////////////////////////////////////////////////////////////
// ResetCommand.h
// Legacy chat resets of S22 (used by /reset when ResetSystem.xml is off) and the grand reset: Common.ini [ResetCMD] / [AutoReset]
// (dump g_ConfigRead +0x5B0..+0x6A0, read by the virtualized CConfigread::ReadConfig_5 140375070: keys, defaults and offsets
// from its emulation), CGMMng::DoResetCustom 140422280 / 140421990, DoAutoReset 140421450, DoGrandReset 140422D40 and
// DoGrandResetNexus 1404236C0 (random stat / coin bonus kept in IGC_GrandResetReward through the DataServer C3:12)
#ifndef RESETCOMMAND_H
#define RESETCOMMAND_H

#include "prodef.h"
#include "user.h"

class CIniReader;

#pragma pack (1)
struct SDHP_GRANDRESET_REWARD	// C1 C3:12, 36 bytes both ways (GS save 1403CD6F0 from GJSetCharacterInfo, GS receive 1403CD630, DS 140026790 /
								// 140026620 after the character info)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterDbNumber;	// 8
	int iReward[MAX_GRANDRESET_REWARD];	// 12: allstats, strength, dexterity, vitality, energy, bonuscoin
};

struct PMSG_RESET_COUNT	// C1 FA:0B, 8 bytes (dump 14061F560)
{
	PBMSG_HEAD2 h;
	int iResets;	// 4
};
#pragma pack ()

static_assert(sizeof(SDHP_GRANDRESET_REWARD) == 36, "SDHP_GRANDRESET_REWARD size");
static_assert(sizeof(PMSG_RESET_COUNT) == 8, "PMSG_RESET_COUNT size");

enum GRANDRESET_NEXUS_REWARD	// DoGrandResetNexus rewards, PlayerData +73320.. (IGC_GrandResetReward columns)
{
	NEXUS_REWARD_ALLSTATS = 0,
	NEXUS_REWARD_STRENGTH = 1,
	NEXUS_REWARD_DEXTERITY = 2,
	NEXUS_REWARD_VITALITY = 3,
	NEXUS_REWARD_ENERGY = 4,
	NEXUS_REWARD_BONUSCOIN = 5,
	NEXUS_REWARD_NOTHING = 6,
};

struct RESET_COMMAND_CONFIG	// Common.ini, dump g_ConfigRead offsets
{
	bool bEnable;	// +5B0 [ResetCMD] Enable
	WORD wMinLevel;	// +5B2 MinLevel
	__int64 i64Cost;	// +5B8 Cost
	int iMaxCost;	// +5C0 MaxCost
	bool bMultiplyCostPerResets;	// +5C4 MultiplyCostPerResets
	int iMaxReset;	// +5C8 MaxReset
	bool bResetMasterLevel;	// +5CC IsResetMasterLevel
	bool bResetStats;	// +5CD IsResetStats
	int iPointPerReset;	// +5D0 PointPerReset
	int iSaveOldStatPoint;	// +5D4 SaveOldStatPoint
	bool bRemoveEquipment;	// +5D8 RemoveEquipment
	bool bMoveToCharSelectWindow;	// +5D9 MoveToCharSelectWindow
	int iBlockLevelUpPointAfterResetCount;	// +5DC (IsLevelUpPointBlocked: level ups, not the resets)
	int iBlockMLPointAfterResetCount;	// +5E0
	bool bClearBuffs;	// +5E4 ClearBuffs
	bool bRemoveFromParty;	// +5E5 RemoveFromParty
	bool bDisableMuHelper;	// +5E6 DisableMuHelper
	bool bStayOnPosition;	// +5E7 StayOnPosition
	int iMaxResetPoints;	// +5E8 MaxResetPoints
	int iMaxGrandReset;	// +5EC MaxGrandReset (GrandResetCMD only with > 0)
	int iGrandResetPoints;	// +5F0 GrandResetPoints
	int iGrandResetCost;	// +5F4 GrandResetCost
	int iMinResetsForGrandReset;	// +5F8 MinResetsForGrandReset
	int iGrandResetRequireItemCat;	// +5FC
	int iGrandResetRequireItemType;	// +600
	int iGrandResetRequireItemLevel;	// +604
	int iGrandResetRequireItemCnt;	// +608
	int iGrandResetRewardCoinType;	// +60C (CoinMng coin)
	int iGrandResetRewardCoinValue;	// +610
	int iGrandResetRewardRuud;	// +614
	bool bResetMasterPoints;	// +618 IsResetMasterPoints: DoResetCustom also resets the master and 4th skill trees
	bool bKeepCommand;	// +619 KeepCommand: DoResetCustom keeps the leadership
	bool bKeepStatsIfGR;	// +61A KeepStatsIfGR: no stat reset once the character has grand resets
	bool bRewardGP;	// +61B RewardGP
	int iRewardGPAmount;	// +61C
	bool bRewardWC;	// +620 RewardWC
	int iRewardWCAmount;	// +624
	bool bRewardRuud;	// +628 RewardRuud
	int iRewardRuudAmount;	// +62C
	WORD wMinLevelSilver;	// +630 MinLevelSilver: MinLevel of the VIP type 1
	int iRewardGPAmountSilver;	// +634
	int iRewardRuudAmountSilver;	// +638
	bool bNexusGRRewards;	// +63C NexusGRRewards: DoGrandResetNexus, and /reset uses DoResetCustom
	int iNexusLimit[NEXUS_REWARD_BONUSCOIN + 1];	// +640 NexusGRAllStatsLimit .. NexusBonusCoinLimit
	int iNexusReward[NEXUS_REWARD_BONUSCOIN + 1];	// +658 NexusGRAllStatsReward .. NexusBonusCoinReward
	int iNexusChance[NEXUS_REWARD_NOTHING + 1];	// +670 NexuGRAllStatsChance .. NexusCoinChance, NexusNothingChance
	bool bShowLackingLevels;	// +68C ShowLackingLevels
	bool bAddExtraStats;	// +68D AddExtraStats
	WORD wExtraStats;	// +690 ExtraStats
	bool bAutoResetEnable;	// +694 [AutoReset] Enable
	short sAutoResetMinVipLevel;	// +696 MinVipLevel
	int iAutoResetMaxResets;	// +698 MaxResets
	int iAutoResetMaxGrandResets;	// +69C MaxGrandResets
	int iAutoResetMaxTimeHour;	// +6A0 MaxTimeHour
	bool bCustomReset;	// +500 [Custom] Isxxcaozxx: /reset uses DoResetCustom
};

class CResetCommand
{
public:
	CResetCommand();
	virtual ~CResetCommand();

	void LoadConfig(CIniReader & ReadCommon);	// part of CConfigread::ReadConfig_5 (Common.ini)

	bool IsEnable() { return this->m_Config.bEnable; }
	bool IsAutoResetEnable() { return this->m_Config.bAutoResetEnable; }
	// dump gObjLevelUp 1406689DC / MasterLevelUp 140527E61: no level up / master points from this reset count (-1 always)
	bool IsLevelUpPointBlocked(int iResets) { return this->m_Config.iBlockLevelUpPointAfterResetCount != -1 && iResets >= this->m_Config.iBlockLevelUpPointAfterResetCount; }
	bool IsMLPointBlocked(int iResets) { return this->m_Config.iBlockMLPointAfterResetCount != -1 && iResets >= this->m_Config.iBlockMLPointAfterResetCount; }

	void ResetCommand(int aIndex);	// ManagementProc 412 without ResetSystem.xml: DoResetCustom or 140421990
	void GrandResetCommand(int aIndex);	// ManagementProc 532
	void AutoReset(int aIndex);	// gObjLevelUp without ResetSystem.xml: DoAutoReset with /reset auto on

	bool DoReset(int aIndex);	// dump 140421990
	bool DoResetCustom(int aIndex);	// dump CGMMng::DoResetCustom 140422280
	bool DoAutoReset(int aIndex);	// dump CGMMng::DoAutoReset 140421450
	bool DoGrandReset(int aIndex);	// dump CGMMng::DoGrandReset 140422D40
	bool DoGrandResetNexus(int aIndex);	// dump CGMMng::DoGrandResetNexus 1404236C0

	void GDGrandResetRewardSave(int aIndex);	// dump 1403CD6F0 (GJSetCharacterInfo)
	void DGGrandResetRewardInfo(SDHP_GRANDRESET_REWARD * lpMsg);	// dump 1403CD630
	bool GetStartPosition(struct OBJECTSTRUCT * lpObj, BYTE & btMap, short & sX, short & sY);	// also CResetSystem::Reset (14047AAC3)

private:
	bool CheckSelfDefense(struct OBJECTSTRUCT * lpObj);
	bool IsResetBlockedMap(struct OBJECTSTRUCT * lpObj);
	bool CheckEquipment(struct OBJECTSTRUCT * lpObj);
	__int64 GetResetCost(struct OBJECTSTRUCT * lpObj);
	int GetMinLevel(struct OBJECTSTRUCT * lpObj);
	void LeaveCharacterState(struct OBJECTSTRUCT * lpObj);
	void ResetStatsToBase(struct OBJECTSTRUCT * lpObj, bool bKeepLeadership);
	void RefundConsumePoints(struct OBJECTSTRUCT * lpObj, int iOldPoints);
	void CalcMaxLifeMana(struct OBJECTSTRUCT * lpObj);
	void ResetMasterLevel(struct OBJECTSTRUCT * lpObj);
	void GiveResetRewards(struct OBJECTSTRUCT * lpObj, LPSTR szFunction);
	void GCStatSend(struct OBJECTSTRUCT * lpObj);
	void GCAutoResetDisconnect(int aIndex);

	RESET_COMMAND_CONFIG m_Config;
};

extern CResetCommand g_ResetCommand;

void GCResetCountSend(int aIndex, int iResets);	// dump 14061F560, C1 FA:0B

#endif
