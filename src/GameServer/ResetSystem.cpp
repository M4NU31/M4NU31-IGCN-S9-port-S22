//////////////////////////////////////////////////////////////////////
// ResetSystem.cpp
#include "stdafx.h"
#include "GremoryCase.h"
#include "BagManager.h"
#include "ConsumeItem.h"
#include "ResetSystem.h"
#include "ResetCommand.h"
#include "BuffOverride.h"
#include "user.h"
#include "GameMain.h"
#include "TLog.h"
#include "protocol.h"
#include "configread.h"
#include "DSProtocol.h"
#include "SProtocol.h"
#include "VipSys.h"
#include "GensSystem.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "PartyClass.h"
#include "BuffEffectSlot.h"
#include "ObjCalCharacter.h"
#include "MasterLevelSkillTreeSystem.h"
#include "SkillTree4th.h"
#include "ClassDef.h"
#include "KalimaGate.h"
#include "BloodCastle.h"
#include "DevilSquare.h"
#include "ChaosCastle.h"
#include "LuaPlugin.h"
#include "giocp.h"
#include "winutil.h"
#include "GMMng.h"
#include "QuestInfo.h"

CResetSystem g_ResetSystem;

CResetSystem::CResetSystem()
{
	this->m_bEnable = false;
}

CResetSystem::~CResetSystem()
{
}

static int ReadMaxValue(pugi::xml_node node, const char * szName, int iMax, int iDefault)
{
	if (strcmp(node.attribute(szName).as_string(""), "MAX") == 0)
	{
		return iMax;
	}

	return node.attribute(szName).as_int(iDefault);
}

// dump CConfigread::ReadConfig_4 140478270
void CResetSystem::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_vtRange.clear();
	this->m_mapReward.clear();
	this->m_mapMilestone.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("ResetSystem");
	pugi::xml_node requirements = main.child("Requirements");
	pugi::xml_node settings = main.child("Settings");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iMaxDailyResets = main.attribute("MaxDailyResets").as_int(0);

	this->m_iMinLevelMode = requirements.attribute("MinLevelMode").as_int(0);
	this->m_iMinLevel = requirements.attribute("MinLevel").as_int(400);
	this->m_iMinMasterLevel = ReadMaxValue(requirements, "MinMasterLevel", g_ConfigRead.data.common.MLUserMaxLevel, 0);
	this->m_iMaxInGameResets = requirements.attribute("MaxInGameResets").as_int(100);
	this->m_iMaxWebResets = requirements.attribute("MaxWebResets").as_int(100);
	this->m_iMinVipType = g_VipSystem.GetVipLevel(requirements.attribute("MinVipType").as_int(-1));	// dump 140478160: 1404B6630, -1 for a type not in VIPSystem.xml

	if (this->m_iMaxWebResets < this->m_iMaxInGameResets)
	{
		this->m_iMaxWebResets = this->m_iMaxInGameResets;
	}

	pugi::xml_node autoreset = main.child("AutoReset");

	this->m_bAutoResetEnable = autoreset.attribute("Enable").as_bool(false);
	this->m_bAutoResetAllowInOffLevel = autoreset.attribute("AllowInOffLevel").as_bool(false);
	this->m_iAutoResetMinVipType = autoreset.attribute("MinVipType").as_int(-1);
	this->m_iAutoResetMaxReset = (strcmp(autoreset.attribute("MaxReset").as_string(""), "MAXINGAMERESETS") == 0) ? this->GetMaxInGameResets() : autoreset.attribute("MaxReset").as_int(0);	// 14047B0D0(0)
	this->m_iAutoResetMaxGrandReset = autoreset.attribute("MaxGrandReset").as_int(-1);
	this->m_iAutoResetMaxTime = autoreset.attribute("MaxTime").as_int(-1);
	this->m_bBlockManualReset = autoreset.attribute("BlockManualReset").as_int(-1) != 0;

	if (this->m_iAutoResetMaxReset <= 0)
	{
		this->m_iAutoResetMaxReset = this->GetMaxInGameResets();	// dump 14047B0D0(0): INT_MAX while the system is disabled
	}

	if (this->m_iAutoResetMaxGrandReset <= 0)
	{
		this->m_iAutoResetMaxGrandReset = -1;
	}

	this->m_bRemoveEquipment = settings.attribute("RemoveEquipment").as_bool(false);
	this->m_bRemoveFromParty = settings.attribute("RemoveFromParty").as_bool(false);
	this->m_bEnableMuHelper = settings.attribute("EnableMuHelper").as_bool(false);
	this->m_bClearBuffs = settings.attribute("ClearBuffs").as_bool(false);
	this->m_bResetStats = settings.attribute("ResetStats").as_bool(false);
	this->m_bSaveOldStatPoint = settings.attribute("SaveOldStatPoint").as_bool(false);
	this->m_bMoveToCharSelectWindow = settings.attribute("MoveToCharSelectWindow").as_bool(false);
	this->m_bStayOnPosition = settings.attribute("StayOnPosition").as_bool(false);
	this->m_iMaxResetPoints = settings.attribute("MaxResetPoints").as_int(0);
	this->m_iLevelAfterReset = settings.attribute("LevelAfterReset").as_int(1);
	this->m_bResetMasterLevel = settings.attribute("ResetMasterLevel").as_bool(false);
	this->m_iMasterLevelAfterReset = settings.attribute("MasterLevelAfterReset").as_int(0);
	this->m_bResetMasterSkillTree = settings.attribute("ResetMasterSkillTree").as_bool(true);
	this->m_iSkillTreePointsReturnMode = settings.attribute("SkillTreePointsReturnMode").as_int(1);
	this->m_iSkillTreePointsReturnReductionPercent = settings.attribute("SkillTreePointsReturnReductionPercent").as_int(0);

	if (this->m_iSkillTreePointsReturnReductionPercent > 100)
	{
		this->m_iSkillTreePointsReturnReductionPercent = 0;
	}

	if (this->m_iLevelAfterReset < 1)
	{
		this->m_iLevelAfterReset = 1;
	}

	for (pugi::xml_node range = main.child("DynamicResetRangeList").child("Range"); range; range = range.next_sibling())
	{
		RESET_RANGE Data;

		Data.iMinReset = range.attribute("MinReset").as_int(0);
		Data.iMaxReset = ReadMaxValue(range, "MaxReset", this->m_iMaxWebResets, 0);
		Data.iCoinType = range.attribute("CoinType").as_int(0);
		Data.iCoinTypeAuto = range.attribute("CoinTypeAuto").as_int(0);
		Data.i64Cost = range.attribute("Cost").as_int(5000000);
		Data.iCostAuto = range.attribute("CostAuto").as_int(5000000);
		Data.i64MaxCost = ReadMaxValue(range, "MaxCost", 2000000000, 0);
		Data.bMultiplyCostPerResets = range.attribute("MultiplyCostPerResets").as_bool(true);
		Data.iMaxFruitPointReset = range.attribute("MaxFruitPointReset").as_int(-1);
		Data.iMilestoneID = range.attribute("MilestoneID").as_int(0);
		Data.iRewardSetID = range.attribute("RewardSetID").as_int(0);

		if (Data.iMinReset > Data.iMaxReset)
		{
			g_Log.MsgBox("Configuration mistake in %s, MinReset is greater than MaxReset in one of rules, fix it", szFile);
		}

		if (Data.iCoinType < 0 || Data.iCoinType > 3 || Data.iCoinTypeAuto < 0 || Data.iCoinTypeAuto > 3)
		{
			g_Log.AddC(TColor::Red, "[ResetSystem] Invalid coin type, system disabled.");
			this->m_bEnable = false;
		}

		this->m_vtRange.push_back(Data);
	}

	for (pugi::xml_node reward = main.child("RegResetsRewardList").child("Reward"); reward; reward = reward.next_sibling())
	{
		RESET_REWARD Data;

		Data.iWCoin = reward.attribute("WCoin").as_int(0);
		Data.iGP = reward.attribute("GP").as_int(0);
		Data.iZen = reward.attribute("Zen").as_int(0);
		Data.iRuud = reward.attribute("Ruud").as_int(0);
		Data.iContributePoints = reward.attribute("ContributePoints").as_int(0);
		Data.iLevelUpPoints = reward.attribute("LevelUpPoints").as_int(0);
		Data.bMultiplyPointByReset = reward.attribute("MultiplyPointByReset").as_bool(true);
		Data.iItemBagID = reward.attribute("ItemBagID").as_int(-1);
		this->m_mapReward[reward.attribute("Id").as_int(0)] = Data;
	}

	for (pugi::xml_node reward = main.child("MilestonesRewardList").child("Reward"); reward; reward = reward.next_sibling())
	{
		RESET_REWARD Data;

		Data.iWCoin = reward.attribute("WCoin").as_int(0);
		Data.iGP = reward.attribute("GP").as_int(0);
		Data.iZen = reward.attribute("Zen").as_int(0);
		Data.iRuud = reward.attribute("Ruud").as_int(0);
		Data.iContributePoints = reward.attribute("ContributePoints").as_int(0);
		Data.iLevelUpPoints = reward.attribute("LevelUpPoints").as_int(0);
		Data.bMultiplyPointByReset = false;
		Data.iItemBagID = reward.attribute("ItemBagID").as_int(-1);
		this->m_mapMilestone[reward.attribute("Id").as_int(0)] = Data;
	}
}

// dump 14047B050: the first range of the current resets
RESET_RANGE * CResetSystem::GetRange(int iResets)
{
	for (std::vector<RESET_RANGE>::iterator it = this->m_vtRange.begin(); it != this->m_vtRange.end(); it++)
	{
		if (iResets >= it->iMinReset && iResets <= it->iMaxReset)
		{
			return &(*it);
		}
	}

	return NULL;
}

RESET_REWARD * CResetSystem::GetReward(int iID)
{
	std::map<int, RESET_REWARD>::iterator it = this->m_mapReward.find(iID);
	return (it == this->m_mapReward.end()) ? NULL : &it->second;
}

RESET_REWARD * CResetSystem::GetMilestone(int iID)
{
	std::map<int, RESET_REWARD>::iterator it = this->m_mapMilestone.find(iID);
	return (it == this->m_mapMilestone.end()) ? NULL : &it->second;
}

// dump 14047B090: CostAuto for the auto reset
__int64 CResetSystem::GetCost(LPOBJ lpObj, RESET_RANGE * lpRange, bool bAuto)
{
	__int64 i64Cost = (bAuto == true) ? lpRange->iCostAuto : lpRange->i64Cost;

	if (lpRange->bMultiplyCostPerResets == true)
	{
		i64Cost *= lpObj->m_PlayerData->m_iResets + 1;
	}

	return (i64Cost > lpRange->i64MaxCost) ? lpRange->i64MaxCost : i64Cost;
}

// dump 140479ED0: a playing user (140665C30); Zen, WCoin / Goblin Point through CGMMng::CoinCheck 1402D3610 with its message, Ruud;
// another coin type passes
bool CResetSystem::CheckCoin(LPOBJ lpObj, int iCoinType, __int64 i64Cost)
{
	if (lpObj->Type != OBJ_USER || gObjIsConnectedGP(lpObj->m_Index) == FALSE)
	{
		return false;
	}

	switch (iCoinType)
	{
		case RESET_COIN_ZEN:		return lpObj->m_PlayerData->Money >= i64Cost;
		case RESET_COIN_WCOIN:
		case RESET_COIN_GOBLINPOINT:	return cManager.CoinCheck(lpObj->m_Index, iCoinType - 1, (int)i64Cost, false);
		case RESET_COIN_RUUD:		return lpObj->m_PlayerData->Ruud >= i64Cost;
	}

	return true;
}

void CResetSystem::PayCoin(LPOBJ lpObj, int iCoinType, __int64 i64Cost)
{
	if (i64Cost <= 0)
	{
		return;
	}

	switch (iCoinType)
	{
		case RESET_COIN_ZEN:
			lpObj->m_PlayerData->Money -= (int)i64Cost;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
			break;
		case RESET_COIN_WCOIN:
		case RESET_COIN_GOBLINPOINT:
			// dump 14047A9E5: CoinMng 1402D3700 with coin type - 1 (0 WCoin, 1 Goblin Points), no reason text
			cManager.CoinCharge(lpObj->m_Index, iCoinType - 1, (int)i64Cost, "CResetManager::ProcessReset", 0);
			break;
		case RESET_COIN_RUUD:
			lpObj->m_PlayerData->Ruud -= (int)i64Cost;
			GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, 0, false);
			break;
	}
}

// dump 140479F50: the auto reset checks its own limits (they turn it off with 885 / 460) and fails silently on the rest
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
bool CResetSystem::CheckRequirements(LPOBJ lpObj, RESET_RANGE* lpRange, bool bAuto)
{
	int aIndex = lpObj->m_Index;

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || g_ConfigRead.server.GetServerType() == SERVER_INSTANCE)
	{
		if (bAuto == false)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 510));
		}
		return false;
	}

	// dump 140479FCA: no reset within 60 s of a self defense (Lang 42 as a server message, silent for the auto reset)
	if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
	{
		if (bAuto == false)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), aIndex, 1);
		}
		return false;
	}

	// dump 14047A018: a negative cost (Lang 810)
	if (this->GetCost(lpObj, lpRange, bAuto) < 0)
	{
		if (bAuto == false)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 810));
		}
		return false;
	}

	// dump 14047A03E (1404B65F0): the VIP level of the character, -1 for a type without an entry in the VIP file
	int iVipLevel = g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType);

	if (bAuto == true)
	{
		if (this->m_iAutoResetMaxGrandReset != -1 && lpObj->m_PlayerData->m_iGrandResets >= this->m_iAutoResetMaxGrandReset)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 885));
			lpObj->m_PlayerData->m_bAutoReset = false;
			return false;
		}

		if (this->m_iAutoResetMaxReset != -1 && lpObj->m_PlayerData->m_iResets >= this->m_iAutoResetMaxReset)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 460));
			lpObj->m_PlayerData->m_bAutoReset = false;
			return false;
		}

		if (iVipLevel < this->m_iAutoResetMinVipType)
		{
			return false;
		}
	}

	else if (iVipLevel < this->m_iMinVipType)
	{
		return false;
	}

	int iLevel = lpObj->Level;

	switch (this->m_iMinLevelMode)
	{
		case RESET_LEVEL_MASTER:
			iLevel = lpObj->m_PlayerData->MasterLevel;
			break;
		case RESET_LEVEL_TOTAL:
			iLevel += lpObj->m_PlayerData->MasterLevel;
			break;
		case RESET_LEVEL_BOTH:
			if (lpObj->Level < this->m_iMinLevel || lpObj->m_PlayerData->MasterLevel < this->m_iMinMasterLevel)
			{
				if (bAuto == false)
				{
					MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 874), this->m_iMinLevel, this->m_iMinMasterLevel);
				}
				return false;
			}
			break;
	}

	if (this->m_iMinLevelMode != RESET_LEVEL_BOTH && iLevel < this->m_iMinLevel)
	{
		if (bAuto == false)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 458), this->m_iMinLevel);
		}
		return false;
	}

	__int64 i64Cost = this->GetCost(lpObj, lpRange, bAuto);
	int iCoinType = (bAuto == true) ? lpRange->iCoinTypeAuto : lpRange->iCoinType;

	if (this->CheckCoin(lpObj, iCoinType, i64Cost) == false)
	{
		if (bAuto == false)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 459), (int)i64Cost, cManager.GetCoinTypeName(iCoinType)); // dump 14046E6D0 (the port read a fixed array without a bound)
		}
		return false;
	}

	if (lpObj->m_PlayerData->m_iResets >= this->m_iMaxInGameResets)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 460));

		if (bAuto == true)
		{
			lpObj->m_PlayerData->m_bAutoReset = false;
		}
		return false;
	}

	if (BC_MAP_RANGE(lpObj->MapNumber) || DS_MAP_RANGE(lpObj->MapNumber) || CC_MAP_RANGE(lpObj->MapNumber) || IT_MAP_RANGE(lpObj->MapNumber) ||
		DG_MAP_RANGE(lpObj->MapNumber) || IMPERIAL_MAP_RANGE(lpObj->MapNumber) || CRYWOLF_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CASTLESIEGE ||
		lpObj->MapNumber == MAP_INDEX_CASTLEHUNTZONE || g_GensSystem.IsMapBattleZone(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_KANTURU_BOSS ||
		KALIMA_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_ARCA_WAR || lpObj->MapNumber == MAP_INDEX_DEBENTER_ARCA_WAR ||
		lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL || lpObj->MapNumber == MAP_INDEX_ILLUSIONTEMPLE7 || lpObj->MapNumber == MAP_INDEX_ILLUSIONTEMPLE8 ||
		(lpObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpObj->X, lpObj->Y) == true) ||
		(lpObj->MapNumber == MAP_INDEX_FEREA && g_FereaBossZone.IsUserFereaBossBattles(lpObj->X, lpObj->Y) == true))
	{
		// dump 14047A223..14047A36D: also maps 97, 98, 99 and the Nixies Lake (140460CD0) / Ferea (1403F7DD0) boss areas. The dump
		// leaves Illusion Temple 6 (50), Blood Castle 8 (52) and the Imperial Guardian base maps 69..72 out (only the instances,
		// 1404DB140); the port keeps blocking them, a reset inside an event map is refused for the other event maps as well
		if (bAuto == false)
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 510));
		}
		return false;
	}

	if (this->m_bRemoveEquipment == true && bAuto == false)
	{
		for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
		{
			if (lpObj->pInventory[i].IsItem() == TRUE)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 461));
				return false;
			}
		}
	}

	// dump 14047A3B0: the count comes from the DataServer (C3:90) and goes back to 0 at the day change (DayChange)
	if (this->m_iMaxDailyResets > 0)
	{
		if (lpObj->m_PlayerData->m_iDailyResets >= this->m_iMaxDailyResets)
		{
			if (bAuto == false)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 842), this->m_iMaxDailyResets);
			}
			return false;
		}
	}

	return true;
}

// dump 140479460: the level up points of the milestones (all of them up to the current range when the stats are reset)
int CResetSystem::GetMilestonePoints(int iResets, bool bAll)
{
	RESET_RANGE * lpRange = this->GetRange(iResets);

	if (lpRange == NULL || lpRange->iMilestoneID < 0)
	{
		return 0;
	}

	if (bAll == false)
	{
		RESET_REWARD * lpMilestone = this->GetMilestone(lpRange->iMilestoneID);
		return (lpMilestone != NULL && iResets == lpRange->iMaxReset) ? lpMilestone->iLevelUpPoints : 0;
	}

	int iPoints = 0;

	for (std::vector<RESET_RANGE>::iterator it = this->m_vtRange.begin(); it != this->m_vtRange.end(); it++)
	{
		if (it->iMilestoneID < 0 || it->iMaxReset > iResets)
		{
			continue;
		}

		RESET_REWARD * lpMilestone = this->GetMilestone(it->iMilestoneID);

		if (lpMilestone != NULL)
		{
			iPoints += lpMilestone->iLevelUpPoints;
		}
	}

	return iPoints;
}

int CResetSystem::GetLevelUpPoint(LPOBJ lpObj)
{
	return g_ConfigRead.calc.LevelUpPoint[lpObj->Class];	// CalcCharacter.ini <class>LevelUpPoint
}

// S22 IGC.GameServer_R_dump.exe sub_14047AE80 (CResetManager::GetResetReward with ResetStats): level up points of the completed
// quests 0..12 (sub_14062FF50 = GetQuestRewardStatPoint); quest 2 (Marlon) gives the levels above 220 of iLevel, the level
// before the reset (quest 3 has no stat reward)
int CResetSystem::GetQuestStatPoints(LPOBJ lpObj, int iLevel)
{
	int iPoints = 0;

	for (int i = 0; i <= 12; i++)
	{
		if (i == 3 || g_QuestInfo.GetQuestState(lpObj, i) != 2)
		{
			continue;
		}

		if (i == 2)
		{
			if (iLevel - 220 > 0)
			{
				iPoints += iLevel - 220;
			}

			continue;
		}

		iPoints += g_QuestInfo.GetQuestRewardStatPoint(lpObj, i);
	}

	return iPoints;
}

// dump CResetManager::GetResetReward 140479570: currencies of the reset rule and of the milestone
void CResetSystem::GiveReward(LPOBJ lpObj, RESET_REWARD * lpReward, RESET_REWARD * lpMilestone)
{
	RESET_REWARD Total;

	memset(&Total, 0, sizeof(Total));

	if (lpReward != NULL)
	{
		Total = *lpReward;
	}

	if (lpMilestone != NULL)
	{
		Total.iWCoin += lpMilestone->iWCoin;
		Total.iGP += lpMilestone->iGP;
		Total.iZen += lpMilestone->iZen;
		Total.iRuud += lpMilestone->iRuud;
		Total.iContributePoints += lpMilestone->iContributePoints;
	}

	// dump 140479600 / 14047966C: over 2000000000 the value is capped and Lang 142 (zen) / 784 (ruud) is sent
	if (Total.iZen > 0)
	{
		__int64 i64Money = (__int64)lpObj->m_PlayerData->Money + Total.iZen;

		if (i64Money > 2000000000)
		{
			lpObj->m_PlayerData->Money = 2000000000;
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,142));
		}
		else
		{
			lpObj->m_PlayerData->Money = (int)i64Money;
		}

		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	}

	if (Total.iRuud > 0)
	{
		__int64 i64Ruud = (__int64)lpObj->m_PlayerData->Ruud + Total.iRuud;

		if (i64Ruud > 2000000000)
		{
			lpObj->m_PlayerData->Ruud = 2000000000;
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,784));
		}
		else
		{
			lpObj->m_PlayerData->Ruud = (int)i64Ruud;
		}

		GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, Total.iRuud, true);
	}

	// dump 140479710 / 14047973C: CoinMng (max value check, reason text Lang 794)
	if (Total.iWCoin > 0)
	{
		cManager.CoinAdd(lpObj->m_Index, 0, Total.iWCoin, "CResetManager::GetResetReward", 794);
	}

	if (Total.iGP > 0)
	{
		cManager.CoinAdd(lpObj->m_Index, 1, Total.iGP, "CResetManager::GetResetReward", 794);
	}

	if (Total.iContributePoints > 0 && g_GensSystem.GetGensInfluence(lpObj) > 0)
	{
		g_GensSystem.AddContributePoint(lpObj, Total.iContributePoints);
		g_GensSystem.GDReqSaveContributePoint(lpObj);
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,564), Total.iContributePoints, g_GensSystem.GetContributePoint(lpObj));
	}

	if (lpReward != NULL && lpReward->iItemBagID > -1)
	{
		this->GiveRewardBag(lpObj, lpReward->iItemBagID, false);
	}

	if (lpMilestone != NULL && lpMilestone->iItemBagID > -1)
	{
		this->GiveRewardBag(lpObj, lpMilestone->iItemBagID, true);
	}

	g_Log.Add("[ResetSystem][%s][%s] Reward obtained: Zen:(%d), Ruud:(%d), WCoin:(%d), GP:(%d), ContributePoints:(%d)",
		lpObj->AccountID, lpObj->Name, Total.iZen, Total.iRuud, Total.iWCoin, Total.iGP, Total.iContributePoints);
}

// dump 140479570: ItemBagID of the regular / milestone reward to the Gremory Case (character storage, source 17), messages 780 + 782 / 783
void CResetSystem::GiveRewardBag(LPOBJ lpObj, int iItemBagID, bool bMilestone)
{
	CItem Item;
	time_t Duration = 0;

	if (g_BagManager.GetItemFromBag(lpObj->m_Index, BAG_EVENT, iItemBagID, lpObj->m_Index, true, Item, Duration) != 1)	// dump 140479AB2 / 140479C9B: Zen allowed
	{
		return;
	}

	_stGremoryCaseItem stItem;
	stItem.btStorageType = GC_STORAGE_CHARACTER;
	stItem.btRewardSource = GC_REWARD_EVENT_ITEMS;
	stItem.wItemID = Item.m_Type;
	stItem.btItemLevel = Item.m_Level;
	stItem.btItemDurability = (BYTE)Item.m_Durability;
	stItem.btItemSkill = Item.m_Option1;
	stItem.btItemLuck = Item.m_Option2;
	stItem.btItemOption = Item.m_Option3;
	stItem.btItemExcOption = Item.m_NewOption;
	stItem.btItemSetOption = Item.m_SetOption;
	stItem.btItemMainAttribute = Item.m_BonusSocketOption;
	g_GremoryCase.GDReqAddItemToGremoryCase(lpObj->m_Index, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS));

	MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,780), Lang.GetText(lpObj->m_iLangID,bMilestone == true ? 783 : 782));

	g_Log.Add("[ResetSystem] %s Reset GC Reward Item [%s][%s] Resets [%d] : Item: (%s)%d Level:%d Op1:%d Op2:%d Op3:%d, SetOp: %d, ExOp:%d, Duration:%I64d",
		bMilestone == true ? "Milestone" : "Regular", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_iResets, ItemAttribute[Item.m_Type].Name,
		Item.m_Type, Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_SetOption, Item.m_NewOption, (INT64)Duration);
}

// dump CResetManager::ProcessReset 14047A450. Auto reset (bAuto, from gObjLevelUp while /reset auto is on): CostAuto /
// CoinTypeAuto, no master level reset, no stat distribution, the character stays and is not sent to the character select
bool CResetSystem::Reset(int aIndex, bool bAuto)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bEnable == false || lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (bAuto == true && lpObj->m_PlayerData->m_bAutoReset == false)
	{
		return false;
	}

	RESET_RANGE * lpRange = this->GetRange(lpObj->m_PlayerData->m_iResets);

	if (lpRange == NULL)
	{
		g_Log.Add("[ResetSystem] Error, lpResetData == NULL (%s)(%d)", lpObj->Name, lpObj->m_PlayerData->m_iResets);
		return false;
	}

	if (this->CheckRequirements(lpObj, lpRange, bAuto) == false)
	{
		return false;
	}

	LuaPlugin_OnPlayerReset(aIndex);	// Plugins\LuaAPI (dump ProcessReset -> 14047B380)

	__int64 i64Cost = this->GetCost(lpObj, lpRange, bAuto);
	int iCoinType = (bAuto == true) ? lpRange->iCoinTypeAuto : lpRange->iCoinType;
	int iOldResets = lpObj->m_PlayerData->m_iResets;

	if (this->m_bRemoveFromParty == true && lpObj->PartyNumber >= 0)
	{
		PMSG_PARTYDELUSER pMsg;
		int pindex = gParty.GetIndex(lpObj->PartyNumber, lpObj->m_Index, lpObj->DBNumber);

		if (pindex >= 0)
		{
			pMsg.Number = pindex;
			memcpy(pMsg.szTargetName, lpObj->Name, MAX_ACCOUNT_LEN + 1);
			GSProtocol.CGPartyDelUser(&pMsg, lpObj->m_Index, 1, 0);	// dump CResetManager::ProcessReset
		}
	}

	if (lpObj->m_SkillInfo.LordSummonTime != 0)
	{
		lpObj->m_SkillInfo.LordSummonTime = 0;
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,146), aIndex, 1);
	}

	if (lpObj->m_PlayerData->m_MuBotEnable == true && this->m_bEnableMuHelper == false)
	{
		lpObj->m_PlayerData->m_MuBotEnable = false;
		GSProtocol.GCAnsMuBotUse(lpObj->m_Index, 1, lpObj->m_PlayerData->m_MuBotTotalTime, 0);
	}

	if (this->m_bClearBuffs == true)
	{
		gObjClearBuffEffect(lpObj, CLEAR_TYPE_NON_PCS_ITEM_EFFECT);
	}

	// level after reset
	int iLevelAfterReset = (this->m_iLevelAfterReset > g_ConfigRead.data.common.UserMaxLevel) ? g_ConfigRead.data.common.UserMaxLevel : this->m_iLevelAfterReset;
	int iOldLevel = lpObj->Level;	// dump 14047A619: level before the reset, for the quest points of GetResetReward

	lpObj->Level = iLevelAfterReset;
	lpObj->m_PlayerData->Experience = (iLevelAfterReset > 1) ? gLevelExperience[iLevelAfterReset - 1] : 0;
	gObjNextExpCal(lpObj);

	// master level and skill trees (not on auto resets)
	if (this->m_bResetMasterLevel == true && bAuto == false)
	{
		if (this->m_bResetMasterSkillTree == true)
		{
			// dump 14047B0F0: the 4th tree first (the master reset refuses while it has skills)
			g_SkillTree4th.ClearTree(lpObj);
			g_MasterLevelSkillTreeSystem.ResetMasterSkill(aIndex, 0, false);

			if (this->m_iSkillTreePointsReturnMode == -1)
			{
				lpObj->m_PlayerData->MasterPoint = 0;
				lpObj->m_PlayerData->m_i4thSkillPoint = 0;
			}
		}

		int iMasterLevel = (this->m_iMasterLevelAfterReset > g_ConfigRead.data.common.MLUserMaxLevel) ? g_ConfigRead.data.common.MLUserMaxLevel : this->m_iMasterLevelAfterReset;

		lpObj->m_PlayerData->MasterLevel = (iMasterLevel > 0) ? iMasterLevel : 0;
		lpObj->m_PlayerData->MasterExperience = 0;
		lpObj->m_PlayerData->MasterNextExp = g_MasterLevelSkillTreeSystem.gObjNextMLExpCal(lpObj);

		if (this->m_bResetMasterSkillTree == true && this->m_iSkillTreePointsReturnMode == 1)
		{
			int iML = lpObj->m_PlayerData->MasterLevel;
			int iMax3rd = g_ConfigRead.data.common.MLMaxLevelFor3rdClass;
			int iMax4th = g_ConfigRead.data.common.MLMaxLevelFor4thClassPoint;

			lpObj->m_PlayerData->MasterPoint = ((iML < iMax3rd) ? iML : iMax3rd) * g_ConfigRead.calc.LevelUp3rdTreePoint[lpObj->Class];
			lpObj->m_PlayerData->m_i4thSkillPoint = (iML > iMax3rd) ? (((iML < iMax4th) ? iML : iMax4th) - iMax3rd) * g_ConfigRead.calc.LevelUp4thTreePoint[lpObj->Class] : 0;
		}

		if (this->m_bResetMasterSkillTree == true && this->m_iSkillTreePointsReturnMode >= 0 && this->m_iSkillTreePointsReturnReductionPercent > 0)
		{
			lpObj->m_PlayerData->MasterPoint = lpObj->m_PlayerData->MasterPoint * this->m_iSkillTreePointsReturnReductionPercent / 100;
			lpObj->m_PlayerData->m_i4thSkillPoint = lpObj->m_PlayerData->m_i4thSkillPoint * this->m_iSkillTreePointsReturnReductionPercent / 100;
		}

		if (this->m_bResetMasterSkillTree == true)	// dump 14047B259 / 14047B265 (LABEL_10, every return mode)
		{
			lpObj->m_PlayerData->MasterPointUsed = 0;
			lpObj->m_PlayerData->m_i4thSkillPointUsed = 0;
		}
	}

	lpObj->m_PlayerData->m_iResets++;

	if (bAuto == true && lpObj->m_PlayerData->m_iResets >= this->m_iAutoResetMaxReset)	// dump ProcessReset: the last auto reset turns it off
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,460));
		lpObj->m_PlayerData->m_bAutoReset = false;
	}

	if (this->m_iMaxDailyResets > 0)
	{
		lpObj->m_PlayerData->m_iDailyResets++;
	}

	// S22 IGC.GameServer_R_dump.exe sub_140479340: the reward rule is the range of the resets after the increment (first range with
	// Min <= resets <= Max), the milestone only when the resets reach its Max; without a RegResetsRewardList rule nothing is given
	// (neither the milestone) and it is logged
	RESET_RANGE * lpRewardRange = this->GetRange(lpObj->m_PlayerData->m_iResets);
	RESET_REWARD * lpReward = (lpRewardRange != NULL) ? this->GetReward(lpRewardRange->iRewardSetID) : NULL;
	RESET_REWARD * lpMilestone = (lpReward != NULL && lpRewardRange->iMilestoneID >= 0 && lpObj->m_PlayerData->m_iResets == lpRewardRange->iMaxReset) ? this->GetMilestone(lpRewardRange->iMilestoneID) : NULL;

	if (lpRewardRange != NULL && lpReward == NULL)
	{
		g_Log.AddC(TColor::Red, "[ResetSystem] No matching reward rule found, REGREWARDINFO is NULL");
	}

	// stats and level up points
	int iPoints = (iLevelAfterReset - 1) * this->GetLevelUpPoint(lpObj);

	if (lpReward != NULL)
	{
		int iRewardPoints = lpReward->iLevelUpPoints;

		if (lpObj->m_PlayerData->VipType > 0)
		{
			iRewardPoints += g_VipSystem.GetPointPerReset(lpObj);
		}

		iPoints += (lpReward->bMultiplyPointByReset == true) ? iRewardPoints * lpObj->m_PlayerData->m_iResets : iRewardPoints;
	}

	if (this->m_bResetStats == true)
	{
		if (this->m_bSaveOldStatPoint == false)
		{
			lpObj->m_PlayerData->LevelUpPoint = 0;
		}

		EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
		lpObj->m_PlayerData->Strength = DCInfo.DefClass[lpObj->Class].Strength;
		lpObj->m_PlayerData->Dexterity = DCInfo.DefClass[lpObj->Class].Dexterity;
		lpObj->m_PlayerData->Vitality = DCInfo.DefClass[lpObj->Class].Vitality;
		lpObj->m_PlayerData->Energy = DCInfo.DefClass[lpObj->Class].Energy;
		lpObj->Leadership = DCInfo.DefClass[lpObj->Class].Leadership;
		LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);

		// the create fruit points are given back as free points
		if (lpRange->iMaxFruitPointReset == 0 || (lpRange->iMaxFruitPointReset > 0 && lpObj->m_PlayerData->m_iFruitAddPoint >= lpRange->iMaxFruitPointReset))
		{
			lpObj->m_PlayerData->m_iFruitAddPoint = 0;
			lpObj->m_PlayerData->iFruitPoint = 0;
		}

		iPoints += this->GetMilestonePoints(lpObj->m_PlayerData->m_iResets, true);
		iPoints += this->GetQuestStatPoints(lpObj, iOldLevel);	// dump 1404798C0: the stat points of the quests come back with the stats
	}
	else if (lpMilestone != NULL)
	{
		iPoints += lpMilestone->iLevelUpPoints;
	}

	lpObj->m_PlayerData->LevelUpPoint += (iPoints > 0) ? iPoints : 0;

	if (this->m_iMaxResetPoints > 0 && lpObj->m_PlayerData->LevelUpPoint > this->m_iMaxResetPoints)
	{
		lpObj->m_PlayerData->LevelUpPoint = this->m_iMaxResetPoints;
	}

	if (this->m_bResetStats == true)	// dump GetResetReward: the ConsumeItem points come back
	{
		g_ConsumeItem.ResetStatRefund(lpObj);
	}

	if (lpReward != NULL)	// dump sub_140479340: GetResetReward only with a reward rule
	{
		this->GiveReward(lpObj, lpReward, lpMilestone);
	}

	this->PayCoin(lpObj, iCoinType, i64Cost);

	lpObj->MaxLife = DCInfo.DefClass[lpObj->Class].Life + ((lpObj->Level + lpObj->m_PlayerData->MasterLevel) - 1) * DCInfo.DefClass[lpObj->Class].LevelLife +
		((lpObj->m_PlayerData->Vitality - DCInfo.DefClass[lpObj->Class].Vitality) * DCInfo.DefClass[lpObj->Class].VitalityToLife);
	lpObj->MaxMana = DCInfo.DefClass[lpObj->Class].Mana + ((lpObj->Level + lpObj->m_PlayerData->MasterLevel) - 1) * DCInfo.DefClass[lpObj->Class].LevelMana +
		((lpObj->m_PlayerData->Energy - DCInfo.DefClass[lpObj->Class].Energy) * DCInfo.DefClass[lpObj->Class].EnergyToMana);

	GCResetCountSend(aIndex, lpObj->m_PlayerData->m_iResets);	// dump ProcessReset -> 14061F560, C1 FA:0B

	if (bAuto == false)	// dump ProcessReset 14047A450: not on auto resets (1406A7250, 14009A880)
	{
		gObjAutoStatCommandDistribute(lpObj, true);
		gObjAutoStatDistribute(lpObj, true);
	}

	gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	GJSetCharacterInfo(lpObj, aIndex, 0);
	GSProtocol.GCLevelUpMsgSend(aIndex, 1);

	if (this->m_bResetMasterLevel == true && bAuto == false)
	{
		GSProtocol.GCMasterLevelUpMsgSend(aIndex);
	}

	bool bStayOnPosition = (lpObj->m_PlayerData->VipType > 0) ? g_VipSystem.GetResetStayOnPosition(lpObj) : this->m_bStayOnPosition;
	bool bMoveToCharSelect = (lpObj->m_PlayerData->VipType > 0) ? g_VipSystem.GetResetMoveToCharSelectWindow(lpObj) : this->m_bMoveToCharSelectWindow;

	if (bStayOnPosition == false && bAuto == false)	// the auto reset always stays on position
	{
		// dump 14047AAC3: the start gate of the class (DefaultClassType GateNumber, CGate 140405170 / 140404FB0), Lorencia
		// 125,125 when the gate is not loaded
		BYTE btMap = 0;
		short sX = 125;
		short sY = 125;

		if (g_ResetCommand.GetStartPosition(lpObj, btMap, sX, sY) == false)
		{
			btMap = 0;
			sX = 125;
			sY = 125;
		}

		gObjTeleport(aIndex, btMap, sX, sY);
	}

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,462), lpObj->m_PlayerData->m_iResets);
	g_BuffOverride.ApplyResetBuffs(lpObj);	// dump 14047AB98: BuffOverride.xml buffs of the reset
	g_Log.Add("[ResetSystem][%s][%s] Reset Completed, %d -> %d", lpObj->AccountID, lpObj->Name, iOldResets, lpObj->m_PlayerData->m_iResets);

	// the skill tree reset needs a relog
	if (bAuto == false && (bMoveToCharSelect == true || this->m_bResetStats == true || (this->m_bResetMasterLevel == true && this->m_bResetMasterSkillTree == true)))
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,463));
		gObjCloseSet(aIndex, 1);
	}

	return true;
}

#pragma pack (1)
struct PMSG_AUTORESET_TIMEOUT	// C1 FA:A5, 104 bytes of random data (dump 140615B70): the client drops the connection
{
	PBMSG_HEAD2 h;
	BYTE btData[100];
};
#pragma pack ()

// dump 14047B290 (gObjSecondProc): MaxTime of the auto reset, out of self defense; the dump compares the minutes inside
// the current hour of the activation time with MaxTime
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
void CResetSystem::CheckAutoResetTime(LPOBJ lpObj)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || g_ConfigRead.server.GetServerType() == SERVER_INSTANCE)
	{
		return;
	}

	if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000 || this->m_bAutoResetEnable == false)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_bAutoReset == false || this->m_iAutoResetMaxTime == -1 || lpObj->m_PlayerData->m_tAutoResetStart <= 0)
	{
		return;
	}

	time_t tElapsed = time(NULL) - lpObj->m_PlayerData->m_tAutoResetStart;

	if ((int)(tElapsed / 60 - 60 * (tElapsed / 3600)) < this->m_iAutoResetMaxTime)
	{
		return;
	}

	PMSG_AUTORESET_TIMEOUT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xA5, sizeof(pMsg));

	for (int i = 0; i < sizeof(pMsg.btData); i++)
	{
		pMsg.btData[i] = rand() % 255;
	}

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 140478FE0: C3:90 after the character info (JGGetCharacterInfo), not on the Battle Core server
void CResetSystem::GDReqResetInfoLoad(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || gObjIsConnected(lpObj) == FALSE || this->m_iMaxDailyResets <= 0)
	{
		return;
	}

	SDHP_REQ_RESET_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x90, sizeof(pMsg));
	pMsg.iUserIndex = aIndex;
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140479090
void CResetSystem::DGAnsResetInfo(SDHP_ANS_RESET_INFO * lpMsg)
{
	if (ObjectMaxRange(lpMsg->iUserIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if (lpObj->Type != OBJ_USER || gObjIsConnected(lpObj) == FALSE)
	{
		return;
	}

	lpObj->m_PlayerData->m_iDailyResets = lpMsg->iResetsToday;

	g_Log.AddC(TColor::AliceBlue, "[ResetSystem][%s][%s] MaxReset Set Current Reset: [%d]", lpObj->AccountID, lpObj->Name, lpMsg->iResetsToday);
}

// dump 140479110: C3:91 with the character save (GJSetCharacterInfo), not on the Battle Core server
void CResetSystem::GDReqResetInfoSave(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || gObjIsConnected(lpObj) == FALSE)
	{
		return;
	}

	SDHP_RESET_INFO_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x91, sizeof(pMsg));
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;
	pMsg.iValue = lpObj->m_PlayerData->m_iDailyResets;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));

	g_Log.AddC(TColor::AliceBlue, "[ResetSystem][%s][%s] MaxReset Save Current Reset: [%d]", lpObj->AccountID, lpObj->Name, pMsg.iValue);
}

// dump 140479210: C3:92 (8 bytes, IGC_ResetInfoReset of the character)
void CResetSystem::GDReqResetInfoReset(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || gObjIsConnected(lpObj) == FALSE)
	{
		return;
	}

	SDHP_RESET_INFO_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x92, 8);
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;

	wsDataCli.DataSend((char *)&pMsg, 8);
}

// dump 14047ADE0 (TimerProcQueue, day change): the resets of today of the connected characters go back to 0
void CResetSystem::DayChange()
{
	if (this->m_iMaxDailyResets <= 0)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected >= PLAYER_LOGGED && gObj[n].Type == OBJ_USER)
		{
			gObj[n].m_PlayerData->m_iDailyResets = 0;
			this->GDReqResetInfoReset(n);
		}
	}
}
