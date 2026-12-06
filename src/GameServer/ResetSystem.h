//////////////////////////////////////////////////////////////////////
// ResetSystem.h
// S22 reset system (dump CResetManager 140478070..14047B0D0, ResetSystem.xml; the 9.5 Common.ini [ResetCMD] does not exist in S22):
// requirements, cost / rewards by the reset range of the character, milestone rewards at the end of a range, stats and master level
// rules, max daily resets
#ifndef RESETSYSTEM_H
#define RESETSYSTEM_H

#include <vector>
#include <map>

enum RESET_COIN_TYPE
{
	RESET_COIN_ZEN = 0,
	RESET_COIN_WCOIN = 1,
	RESET_COIN_GOBLINPOINT = 2,
	RESET_COIN_RUUD = 3,
};

enum RESET_LEVEL_MODE
{
	RESET_LEVEL_NORMAL = 0,
	RESET_LEVEL_MASTER = 1,
	RESET_LEVEL_TOTAL = 2,
	RESET_LEVEL_BOTH = 3,
};

struct RESET_RANGE	// DynamicResetRangeList::Range (56 bytes in the dump)
{
	int iMinReset;
	int iMaxReset;
	int iCoinType;
	int iCoinTypeAuto;
	__int64 i64Cost;
	int iCostAuto;
	__int64 i64MaxCost;
	bool bMultiplyCostPerResets;
	int iMaxFruitPointReset;
	int iMilestoneID;
	int iRewardSetID;
};

struct RESET_REWARD	// RegResetsRewardList / MilestonesRewardList
{
	int iWCoin;
	int iGP;
	int iZen;
	int iRuud;
	int iContributePoints;
	int iLevelUpPoints;
	bool bMultiplyPointByReset;
	int iItemBagID;
};

class CResetSystem
{
public:
	CResetSystem();
	virtual ~CResetSystem();

	void Load(LPSTR szFile);
	bool Reset(int aIndex, bool bAuto = false);	// dump CResetManager::ProcessReset 14047A450 (auto: gObjLevelUp with /reset auto)
	void CheckAutoResetTime(struct OBJECTSTRUCT * lpObj);	// dump 14047B290, gObjSecondProc

	// MaxDailyResets: the resets of today are kept by the DataServer (IGC_ResetInfoLoad / Save / Reset)
	void GDReqResetInfoLoad(int aIndex);	// dump 140478FE0, C3:90 after the character info
	void DGAnsResetInfo(struct SDHP_ANS_RESET_INFO * lpMsg);	// dump 140479090
	void GDReqResetInfoSave(int aIndex);	// dump 140479110, C3:91 with the character save
	void GDReqResetInfoReset(int aIndex);	// dump 140479210, C3:92
	void DayChange();	// dump 14047ADE0, TimerProcQueue at the day change

	bool IsEnable() { return this->m_bEnable; }
	int GetMaxResets() { return this->m_bEnable == true ? this->m_iMaxWebResets : 0x7FFFFFFF; }	// dump 14047B0D0(1)
	int GetMaxInGameResets() { return this->m_bEnable == true ? this->m_iMaxInGameResets : 0x7FFFFFFF; }	// dump 14047B0D0(0)
	bool IsAutoResetEnable() { return this->m_bAutoResetEnable; }	// dump 140405470
	int GetAutoResetMinVipType() { return this->m_iAutoResetMinVipType; }	// dump 140405480
	bool IsBlockManualReset() { return this->m_bBlockManualReset; }	// dump 140405490
	int GetAutoResetMaxGrandReset() { return this->m_iAutoResetMaxGrandReset; }	// dump 1404054A0
	bool IsAutoResetAllowInOffLevel() { return this->m_bAutoResetAllowInOffLevel; }

private:
	RESET_RANGE * GetRange(int iResets);
	RESET_REWARD * GetReward(int iID);
	RESET_REWARD * GetMilestone(int iID);
	__int64 GetCost(struct OBJECTSTRUCT * lpObj, RESET_RANGE * lpRange, bool bAuto);
	bool CheckCoin(struct OBJECTSTRUCT * lpObj, int iCoinType, __int64 i64Cost);
	void PayCoin(struct OBJECTSTRUCT * lpObj, int iCoinType, __int64 i64Cost);
	bool CheckRequirements(struct OBJECTSTRUCT * lpObj, RESET_RANGE * lpRange, bool bAuto);
	int GetMilestonePoints(int iResets, bool bAll);
	void GiveReward(struct OBJECTSTRUCT * lpObj, RESET_REWARD * lpReward, RESET_REWARD * lpMilestone);
	void GiveRewardBag(struct OBJECTSTRUCT * lpObj, int iItemBagID, bool bMilestone);
	int GetLevelUpPoint(struct OBJECTSTRUCT * lpObj);
	int GetQuestStatPoints(struct OBJECTSTRUCT * lpObj, int iLevel);	// dump 14047AE80

	bool m_bEnable;
	int m_iMaxDailyResets;
	// Requirements
	int m_iMinLevelMode;
	int m_iMinLevel;
	int m_iMinMasterLevel;
	int m_iMaxInGameResets;
	int m_iMaxWebResets;
	int m_iMinVipType;
	// AutoReset (CResetManager +76..+97)
	bool m_bAutoResetEnable;
	bool m_bAutoResetAllowInOffLevel;
	int m_iAutoResetMinVipType;
	int m_iAutoResetMaxReset;
	int m_iAutoResetMaxGrandReset;
	int m_iAutoResetMaxTime;	// minutes, -1 = no limit
	bool m_bBlockManualReset;
	// Settings
	bool m_bRemoveEquipment;
	bool m_bRemoveFromParty;
	bool m_bEnableMuHelper;
	bool m_bClearBuffs;
	bool m_bResetStats;
	bool m_bSaveOldStatPoint;
	bool m_bMoveToCharSelectWindow;
	bool m_bStayOnPosition;
	int m_iMaxResetPoints;
	int m_iLevelAfterReset;
	bool m_bResetMasterLevel;
	int m_iMasterLevelAfterReset;
	bool m_bResetMasterSkillTree;
	int m_iSkillTreePointsReturnMode;
	int m_iSkillTreePointsReturnReductionPercent;

	std::vector<RESET_RANGE> m_vtRange;
	std::map<int, RESET_REWARD> m_mapReward;
	std::map<int, RESET_REWARD> m_mapMilestone;
};

extern CResetSystem g_ResetSystem;

#endif
