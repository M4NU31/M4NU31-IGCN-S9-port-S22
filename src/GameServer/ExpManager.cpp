//////////////////////////////////////////////////////////////////////
// ExpManager.cpp
#include "StdAfx.h"
#include "GameMain.h"
#include "ExpManager.h"
#include "TLog.h"
#include "user.h"
#include "MasterLevelSkillTreeSystem.h"
#include "VipSys.h"
#include "BonusEvent.h"
#include "MapAttribute.h"
#include "ExtendedOptionSystem.h"
#include "DoppelGanger.h"
#include "configread.h"

CExpManager g_ExpManager;

CExpManager::CExpManager() : m_ExpLua(true)
{
	this->m_bDebugMode = false;
	this->m_iExpCalcType = EXP_CALC_STATIC_ONLY;
	this->m_fStaticExp = 1.0;
	this->m_fStaticMLExp = 1.0;
	this->m_fEventExp = 0.0; 
	this->m_fStaticMajesticExp = 1.0;
	this->m_fStaticOffLevelExp = 1.0;
	this->m_vtExpRanges.clear();
	this->m_vtPremiumExpRanges.clear();
	this->m_iPartyExpGainRange = 9;
}

CExpManager::~CExpManager()
{

}

void CExpManager::LoadScript(LPSTR szFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Exp Manager] Cannot load %s file (%s)", szFileName, res.description());
		return;
	}

	// ExpCalc.lua ExpSystemCalc (dump 1403F6D97), loaded with the exp settings
	this->m_ExpLua.DoFile(g_ConfigRead.GetPath("\\Scripts\\Misc\\ExpCalc.lua"));

	pugi::xml_node main = file.child("ExpSystem");

	this->m_iExpCalcType = main.attribute("CalcType").as_int();
	this->m_bDebugMode = main.attribute("DebugMode").as_bool();

	pugi::xml_node static_exp = main.child("StaticExp");

	this->m_fStaticExp = static_exp.attribute("Normal").as_float();
	this->m_fStaticMLExp = static_exp.attribute("Master").as_float();
	this->m_fEventExp = static_exp.attribute("Event").as_float();
	this->m_fQuestExp = static_exp.attribute("Quest").as_float();
	this->m_fStaticMajesticExp = static_exp.attribute("Majestic").as_float(1.0f);
	this->m_fStaticOffLevelExp = static_exp.attribute("OffLevel").as_float(1.0f);
	this->m_iPartyExpGainRange = main.attribute("PartyExpGainRange").as_int(9);

	// S22 party bonus multipliers (1.3 = 130%), override commonserver.cfg NormalPartyXExpBonus / SetPartyXExpBonus
	pugi::xml_node party_reg = main.child("PartyRegAddExp");

	if (party_reg.empty() == false)
	{
		gPartyExp1 = (int)(party_reg.attribute("One").as_float(gPartyExp1 / 100.0f) * 100.0f + 0.5f);
		gPartyExp2 = (int)(party_reg.attribute("Two").as_float(gPartyExp2 / 100.0f) * 100.0f + 0.5f);
		gPartyExp3 = (int)(party_reg.attribute("Three").as_float(gPartyExp3 / 100.0f) * 100.0f + 0.5f);
		gPartyExp4 = (int)(party_reg.attribute("Four").as_float(gPartyExp4 / 100.0f) * 100.0f + 0.5f);
		gPartyExp5 = (int)(party_reg.attribute("Five").as_float(gPartyExp5 / 100.0f) * 100.0f + 0.5f);
	}

	pugi::xml_node party_set = main.child("PartySetAddExp");

	if (party_set.empty() == false)
	{
		gSetPartyExp2 = (int)(party_set.attribute("Two").as_float(gSetPartyExp2 / 100.0f) * 100.0f + 0.5f);
		gSetPartyExp3 = (int)(party_set.attribute("Three").as_float(gSetPartyExp3 / 100.0f) * 100.0f + 0.5f);
		gSetPartyExp4 = (int)(party_set.attribute("Four").as_float(gSetPartyExp4 / 100.0f) * 100.0f + 0.5f);
		gSetPartyExp5 = (int)(party_set.attribute("Five").as_float(gSetPartyExp5 / 100.0f) * 100.0f + 0.5f);
	}

	pugi::xml_node dynamic_exp = main.child("DynamicExpRangeList");
	this->m_vtExpRanges.clear();

	for (pugi::xml_node range = dynamic_exp.child("Range"); range; range = range.next_sibling())
	{
		EXP_RANGES m_Range;

		m_Range.iMinReset = range.attribute("MinReset").as_int();
		m_Range.iMaxReset = strcmp(range.attribute("MaxReset").as_string(), "MAX") == 0 ? 0x7FFFFFFF : range.attribute("MaxReset").as_int();
		m_Range.iMinLevel = range.attribute("MinLevel").as_int();
		// S22 "MAX" (as_int gave 0 and the last range never matched)
		m_Range.iMaxLevel = strcmp(range.attribute("MaxLevel").as_string(), "MAX") == 0 ? 0x7FFFFFFF : range.attribute("MaxLevel").as_int();
		m_Range.fExp = range.attribute("NormalExp").as_float();
		m_Range.fMLExp = range.attribute("MasterExp").as_float();
		m_Range.fMJExp = range.attribute("MajesticExp").as_float();	// S22 (dump range loader 1403F6578.., virtualized)
		m_Range.fOffLevelExp = range.attribute("OffLevelExp").as_float(1.0f);	// dump 1403F6909: as_double(1.0)
		m_Range.iMinGrandReset = range.attribute("MinGrandReset").as_int(-1);	// dump 1403F653E: as_int(-1)
		m_Range.iMaxGrandReset = strcmp(range.attribute("MaxGrandReset").as_string(), "MAX") == 0 ? 0x7FFFFFFF : range.attribute("MaxGrandReset").as_int(-1);

		this->m_vtExpRanges.push_back(m_Range);
	}

	// S22 premium exp bonus (dump CExpManager::LoadScript 1403F6979): a wrong range is only logged, it is still added
	pugi::xml_node premium_exp = main.child("PremiumExpRangeList");
	this->m_vtPremiumExpRanges.clear();

	for (pugi::xml_node range = premium_exp.child("Range"); range; range = range.next_sibling())
	{
		PREMIUM_EXP_RANGE m_Range;

		m_Range.iMinPercent = range.attribute("MinExpPercent").as_int();
		m_Range.iMaxPercent = strcmp(range.attribute("MaxExpPercent").as_string(), "MAX") == 0 ? 0x7FFFFFFF : range.attribute("MaxExpPercent").as_int();

		if (m_Range.iMinPercent > m_Range.iMaxPercent)
		{
			g_Log.AddC(TColor::Red, "Configuration mistake in %s, MinExpPercent is greater than MaxExpPercent in one of rules, fix it", szFileName);
		}

		m_Range.iBonus = range.attribute("PremiumExpBonus").as_int();

		this->m_vtPremiumExpRanges.push_back(m_Range);
	}

	g_Log.Add("[Exp Manager] Loaded Data (Static Exp:%f Static MLExp:%f MJExp:%f EventExp:%f QuestExp:%f), Count of Dynamic Exp ranges: %d, Count of Premium Exp ranges: %d, CalcType:%d, Debug:%d",
		this->m_fStaticExp, this->m_fStaticMLExp, this->m_fStaticMajesticExp, this->m_fEventExp, this->m_fQuestExp, this->m_vtExpRanges.size(),
		this->m_vtPremiumExpRanges.size(), this->m_iExpCalcType, this->m_bDebugMode);
}

// dump 1403F6F10: bonus of the first range that holds iAddExpPercent - 100 (the extra % over the base 100), 0 if none
int CExpManager::GetPremiumExpBonus(int iAddExpPercent)
{
	int iValue = iAddExpPercent - 100;

	for (std::vector<PREMIUM_EXP_RANGE>::iterator It = this->m_vtPremiumExpRanges.begin(); It != this->m_vtPremiumExpRanges.end(); It++)
	{
		if (iValue >= It->iMinPercent && iValue <= It->iMaxPercent)
		{
			return It->iBonus;
		}
	}

	return 0;
}

// dump 1403F6E70: first range holding the level / resets (and the grand resets when both of its limits are not -1); its
// Majestic (MLExpType 2) / Master (1) / Normal multiplier, times its OffLevelExp in Offline Levelling mode; 0 without a range
float CExpManager::GetDynamicExp(int iLevel, int iReset, int iGrandReset, bool bIsMasterLevel, bool bMajestic, bool bOffLevel)
{
	for (std::vector<EXP_RANGES>::iterator It = this->m_vtExpRanges.begin(); It != this->m_vtExpRanges.end(); It++)
	{
		if (It->iMinGrandReset != -1 && It->iMaxGrandReset != -1 && (iGrandReset < It->iMinGrandReset || iGrandReset > It->iMaxGrandReset))
		{
			continue;
		}

		if (iReset >= It->iMinReset && iReset <= It->iMaxReset && iLevel >= It->iMinLevel && iLevel <= It->iMaxLevel)
		{
			float fExp = bMajestic ? It->fMJExp : (bIsMasterLevel ? It->fMLExp : It->fExp);

			if (bOffLevel == true)
			{
				fExp *= It->fOffLevelExp;
			}

			return fExp;
		}
	}

	return 0.0f;
}

// dump 1403F6CE0: static StaticExp Majestic / Master / Normal by MLExpType (times StaticExp OffLevel in Offline Levelling mode)
// and the dynamic one (1403F6E70) go with the VIP / bonus event / map / misc bonuses to ExpCalc.lua ExpSystemCalc
// (FormulaID = CalcType, "iiddddddd>d"); the result is the multiplier of the base exp.
// The port also keeps the formulas of the shipped script (CalcType 0..5) natively, used when the script or its function is
// missing or fails (the dump then returns 0.0, no exp at all).
double CExpManager::CalcExp(int iLevel, int iReset, int iGrandReset, int iMLExpType, double dVipExp, double dBonusEvent, double dMapBonusExp,
	double dMiscExp, bool bOffLevel, int iVipType)
{
	double dDynamicExp = this->GetDynamicExp(iLevel, iReset, iGrandReset, iMLExpType >= EXP_ML_TYPE_MASTER, iMLExpType == EXP_ML_TYPE_MAJESTIC, bOffLevel);
	double dStaticExp = (iMLExpType == EXP_ML_TYPE_MAJESTIC) ? this->m_fStaticMajesticExp : ((iMLExpType == EXP_ML_TYPE_MASTER) ? this->m_fStaticMLExp : this->m_fStaticExp);

	if (bOffLevel == true)
	{
		dStaticExp *= this->m_fStaticOffLevelExp;
	}

	double dEventExp = this->m_fEventExp;
	double dExp = 0.0;

	if (this->m_ExpLua.Generic_Call("ExpSystemCalc", "iiddddddd>d", this->m_iExpCalcType, iVipType, dStaticExp, dDynamicExp, dEventExp,
		dVipExp, dBonusEvent, dMapBonusExp, dMiscExp, &dExp) == false)
	{
		// FORMULA BLOCK of the shipped Data\Scripts\Misc\ExpCalc.lua
		switch (this->m_iExpCalcType)
		{
		case EXP_CALC_STATIC_ONLY:
			dExp = dStaticExp + (dEventExp + dVipExp + dBonusEvent + dMapBonusExp);
			break;
		case EXP_CALC_STATIC_PLUS_DYNAMIC:
			dExp = dStaticExp + dDynamicExp + (dEventExp + dVipExp + dBonusEvent + dMapBonusExp);
			break;
		case EXP_CALC_STATIC_MULTIPLE_DYNAMIC:
			dExp = dStaticExp * dDynamicExp + (dEventExp + dVipExp + dBonusEvent + dMapBonusExp);
			break;
		case EXP_CALC_DYNAMIC_ONLY:
			dExp = dDynamicExp + (dEventExp + dVipExp + dBonusEvent + dMapBonusExp);
			break;
		case EXP_CALC_STATIC_BONUS_MULTIPLE_DYNAMIC:
			dExp = (dStaticExp + dEventExp + dVipExp + dBonusEvent + dMapBonusExp) * dDynamicExp;
			break;
		case EXP_CALC_STATIC_DYNAMIC_MULTIPLE_VIP:
			{
				double dVipMul = (dVipExp <= 0.0) ? 1.0 : dVipExp;	// used as multiplier

				if (iVipType >= 0)
				{
					dVipMul = 1.0 + dVipMul;	// actual VIP increase
				}

				dExp = (dStaticExp + dDynamicExp + dEventExp + dBonusEvent + dMapBonusExp) * dVipMul;
			}
			break;
		default:
			dExp = 0.0;
			break;
		}

		if (dMiscExp > 0.0)
		{
			dExp = dExp + (dExp * dMiscExp / 100.0);
		}
	}

	if (this->m_bDebugMode == true)
	{
		g_Log.AddC(TColor::Yellow, "[EXP DEBUG] Level:%d Reset:%d MLExpType:%d PlayerVipType:%d ExpResult:%f (FormulaID:%d)",
			iLevel, iReset, iMLExpType, iVipType, dExp, this->m_iExpCalcType);
	}

	return dExp;
}

// Exp multiplier of a user for a monster kill (dump gObjMonsterExpSingle 14066F64A..14066F8D3, party 140670483..1406706F7):
// majestic (1405282B0, MLExpType 2, level + master level): VIP MajesticExpBonus, BonusEvent MajesticExpMultiplier (1404C0B00),
// MapAttribute MajesticExpBonus (1405080D0); master (140528280, MLExpType 1, level + master level): MasterExpBonus,
// MLExpMultiplier (1404C0AA0), MasterExpBonus (140508080); normal (level only): ExpBonus, ExpMultiplier (1404C0A40),
// ExpBonus (140508030). VIP bonus times its OffLevelExp in Offline Levelling mode (obj+0xE0D == 2), misc = extended option 50
// (PlayerData+0x12408), VIP type 1404B65F0. The caller multiplies the exp as float (vcvtsd2ss).
// The map getters use the base map of an instance map (server type 5, 14043D390 / 14050AC30, CMapAttribute::GetBaseMap).
double CExpManager::GetUserExpRate(LPOBJ lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return 0.0;
	}

	int iMLExpType = EXP_ML_TYPE_NORMAL;
	int iLevel = lpObj->Level;
	float fBonusEvent = 0.0f;
	float fMapBonus = 0.0f;

	if (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj) == true)	// dump 14066F682: majestic branch (14066F6E4)
	{
		iMLExpType = EXP_ML_TYPE_MAJESTIC;
		iLevel += lpObj->m_PlayerData->MasterLevel;
		fBonusEvent = g_BonusEvent.GetAddMJExp();
		fMapBonus = g_MapAttr.GetMajesticExpBonus(lpObj->MapNumber);
	}
	else if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)	// dump 14066F755
	{
		iMLExpType = EXP_ML_TYPE_MASTER;
		iLevel += lpObj->m_PlayerData->MasterLevel;
		fBonusEvent = g_BonusEvent.GetAddMLExp();
		fMapBonus = g_MapAttr.GetMasterExpBonus(lpObj->MapNumber);
	}
	else	// dump 14066F824
	{
		fBonusEvent = g_BonusEvent.GetAddExp();
		fMapBonus = g_MapAttr.GetExpBonus(lpObj->MapNumber);
	}

	float fVipExp = g_VipSystem.GetExpBonus(lpObj);	// type 4 / 2 / 0, times OffLevelExp (6)
	float fMiscExp = (g_ExtendedOptionSystem.IsAnyEnable() == true) ? g_ExtendedOptionSystem.GetValue(lpObj, EXTOPT_EXP) : 0.0f;
	int iVipType = g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType);	// -1 without a valid VIP type

	return this->CalcExp(iLevel, lpObj->m_PlayerData->m_iResets, lpObj->m_PlayerData->m_iGrandResets, iMLExpType, fVipExp, fBonusEvent,
		fMapBonus, fMiscExp, lpObj->m_bOffLevel, iVipType);
}

// dump gObjExpPartyRenewal 140670771: on the Doppelganger maps (82..90) the party exp is multiplied by DoppelGanger.ini
// MajesticExpMultiplier (14136A3FC, majestic 1405282B0), MasterExpMultiplier (14136A3F8, master 140528280) or ExpMultiplier (14136A3F4)
float CExpManager::GetDoppelGangerExpRate(LPOBJ lpObj)
{
	if (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj) == true)
	{
		return g_DoppelGanger.GetDoppelGangerMJExpRate();
	}

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)
	{
		return g_DoppelGanger.GetDoppelGangerMLExpRate();
	}

	return g_DoppelGanger.GetDoppelGangerExpRate();
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

