//////////////////////////////////////////////////////////////////////
// MasterSkillSystem.cpp
#include "stdafx.h"
#include "DSProtocol.h"
#include "protocol.h"
#include "user.h"
#include "GameMain.h"
#include "MasterSkillSystem.h"
#include "SkillTree4th.h"
#include "TLog.h"
#include "ObjCalCharacter.h"
#include "winutil.h"
#include "VipSys.h"
#include "configread.h"
#include "LuaPlugin.h"
#include "MuQuest.h"
#include "AnniversaryEvent.h"
#include "LevelUpCompensation.h"
#include "SeasonPass.h"
#include "DailyRewards.h"
#include "GMMng.h"
#include "ResetCommand.h"
#include "MuunSystem.h"
#include "BuffEffectSlot.h"

CMasterLevelSystem::CMasterLevelSystem()
{
	this->gMasterExperience = NULL;
}
CMasterLevelSystem::~CMasterLevelSystem()
{
	delete [] this->gMasterExperience;
}

// dump CMasterLevelSystem::MasterLevelUp 140527C10. The master experience is kept PER LEVEL: it is added here (140527C9D),
// it goes back to 0 on a master level up (140527FA2) and MasterNextExp is the table difference of the level (140528250);
// the client (41:23 / 41:24 / 41:08 / 9C) and the DataServer (mlExperience / mlNextExp, stored as is) get these values.
// Returns true when no level up happened (the caller sends the 9C exp packet), false after a level up or at the max level.
bool CMasterLevelSystem::MasterLevelUp(LPOBJ lpObj, UINT64 addexp, int iMonsterType, const char * szEventType)
{
	if(lpObj->Type != OBJ_USER)
	{
		g_Log.AddC(TColor::Red, "[ERROR] lpObj->Type != OBJ_USER (%s)(%d)", __FILE__, __LINE__);
		return false;
	}

	lpObj->m_PlayerData->MasterExperience += addexp;	// dump 140527C9D

	g_Log.Add("[%s] Master Experience : Map[%s]-(%d,%d) [%s][%s](%d)(%d) %I64d + %I64d MonsterClass : %d",
		szEventType, Lang.GetMap(0, lpObj->MapNumber),lpObj->X,lpObj->Y,lpObj->AccountID,lpObj->Name,lpObj->Level, lpObj->m_PlayerData->MasterLevel, lpObj->m_PlayerData->MasterExperience - addexp,addexp,iMonsterType);

	if(lpObj->m_PlayerData->ChangeUP < 2)	// dump 140527D59: ThirdChangeUP
	{
		g_Log.AddC(TColor::Red, "[ERROR] lpObj->m_PlayerData->ThirdChangeUP == FALSE (%s)(%d)", __FILE__, __LINE__);
		return false;
	}

	// dump 140527D97: 3rd class up to MaxMasterLevelFor3rdClass, 4th class (with the max normal level and that master level)
	// up to MaxMasterLevel; at the max the master experience is cleared
	int iMaxMasterLevel = this->Is4thClassReady(lpObj) ? g_ConfigRead.data.common.MLUserMaxLevel : g_ConfigRead.data.common.MLMaxLevelFor3rdClass;

	if (lpObj->m_PlayerData->MasterLevel >= iMaxMasterLevel)
	{
		lpObj->m_PlayerData->MasterExperience = 0;

		if (g_ConfigRead.data.common.MaxLevelReachedText == true)	// Common.ini MaxLevelReachedText (dump 140527DC0)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,45), lpObj->m_Index, 1);
		}

		return false;
	}

	gObjSetExpPetItem(lpObj->m_Index, addexp);

	if ( lpObj->m_PlayerData->MasterExperience < lpObj->m_PlayerData->MasterNextExp )
	{
		return true;
	}

	lpObj->m_PlayerData->MasterLevel++;

	if (this->Is4thClassReady(lpObj) == true)	// dump 140527E26 (checked after the level up)
	{
		// 4th class: the points go to the 4th skill tree up to MaxMasterLevelFor4thClassPoint
		if (lpObj->m_PlayerData->MasterLevel <= g_ConfigRead.data.common.MLMaxLevelFor4thClassPoint)
		{
			lpObj->m_PlayerData->m_i4thSkillPoint += g_ConfigRead.calc.LevelUp4thTreePoint[lpObj->Class];
		}
	}
	else if (g_ResetCommand.IsMLPointBlocked(lpObj->m_PlayerData->m_iResets) == false)	// dump 140527E61: Common.ini [ResetCMD] BlockMLPointAfterResetCount
	{
		lpObj->m_PlayerData->MasterPoint += g_ConfigRead.calc.LevelUp3rdTreePoint[lpObj->Class];
	}

	g_MuQuest.LevelUp(lpObj->m_Index);	// dump 140527E95 StartLevelQuests (+ the level objective of 140528091)
	g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_NONE, -1);	// dump 140527EB5
	g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_LEVEL, -1);	// dump 140527ED5
	g_LevelUpCompensation.LevelUp(lpObj->m_Index);	// dump 140527EDD
	g_SeasonPassMng.MissionProgress(lpObj->m_Index, SEASONPASS_MISSION_LEVEL_UP, 1);	// dump 140527EF5

	// dump 140527EFA: g_ConfigRead+0x520 also gives the normal level up points (BlockLevelUpPointAfterResetCount applies)
	if (g_ConfigRead.data.common.MasterLevelUpNormalPoint == true && g_ResetCommand.IsLevelUpPointBlocked(lpObj->m_PlayerData->m_iResets) == false)
	{
		lpObj->m_PlayerData->LevelUpPoint += g_ConfigRead.calc.LevelUpPoint[lpObj->Class];

		if (lpObj->m_PlayerData->PlusStatQuestClear != false)
		{
			lpObj->m_PlayerData->LevelUpPoint++;
			g_Log.Add("[%s][%s] LevelUp PlusStatQuest Clear AddStat %d", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->LevelUpPoint);
		}

		GSProtocol.GCLevelUpMsgSend(lpObj->m_Index, 0);	// dump 140527F7D
	}

	g_CMuunSystem.CheckMuunItemPlayerLevelRange(lpObj);	// dump 140527F85 (140559070): Muun option rows of the new level
	g_CMuunSystem.CheckMuunItemConditionLevelUp(lpObj);	// dump 140527F8D

	lpObj->m_PlayerData->MasterExperience = 0;	// dump 140527FA2

	gObjCalCharacter.CalcCharacter(lpObj->m_Index);

	lpObj->MaxLife += DCInfo.DefClass[ lpObj->Class ].LevelLife;
	lpObj->MaxMana += DCInfo.DefClass[ lpObj->Class ].LevelMana;
	lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
	lpObj->Mana = lpObj->MaxMana + lpObj->AddMana;
	
	gObjCalCharacter.CalcShieldPoint(lpObj);
	lpObj->iShield = lpObj->iMaxShield + lpObj->iAddShield;
	GSProtocol.GCReFillSend(lpObj->m_Index,lpObj->Life,0xFF,0,lpObj->iShield);
	lpObj->m_PlayerData->MasterNextExp = this->gObjNextMLExpCal(lpObj);	// dump 140528066
	gObjSetBP(lpObj->m_Index);
	gObjCalcMaxLifePower(lpObj->m_Index);
	GSProtocol.GCMasterLevelUpMsgSend(lpObj->m_Index);	// dump 140528099
	GSProtocol.GCKillPlayerExpSend(lpObj->m_Index, -1, 0, 0, 0, 0, 0, iMonsterType);	// dump 1405280C1: 9C without experience
	this->SendMLData(lpObj);	// dump 1405280C9: C1 41:23 after the master level up
	GCSendExpBonusInfo(lpObj->m_Index);	// dump 1405280D8: C2 FA:1A exp breakdown

	if (this->Is4thClassReady(lpObj) == true)
	{
		g_SkillTree4th.GCSendPoint(lpObj->m_Index);	// dump 1405280EC (140087120, 7E/03): every majestic level up, also over the point limit
	}

	// dump 1405280F1: CalcCharacter.ini [Custom] WCoinPerML / GPPerML (CoinMng, Lang 793) / RuudPerML (D0:F1)
	if (g_ConfigRead.calc.WCoinPerML > 0)
	{
		cManager.CoinAdd(lpObj->m_Index, 0, g_ConfigRead.calc.WCoinPerML, "CMasterLevelSystem::MasterLevelUp", 793);
	}

	if (g_ConfigRead.calc.GPPerML > 0)
	{
		cManager.CoinAdd(lpObj->m_Index, 1, g_ConfigRead.calc.GPPerML, "CMasterLevelSystem::MasterLevelUp", 793);
	}

	if (g_ConfigRead.calc.RuudPerML > 0)
	{
		lpObj->m_PlayerData->Ruud = gObjAddCapped(lpObj->m_PlayerData->Ruud, g_ConfigRead.calc.RuudPerML, MAX_RUUD_CAP);	// [AUDITFIX-9]
		GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, g_ConfigRead.calc.RuudPerML, true);
	}

	// dump 14052817C: a character of the account reached the DailyReward.xml MinCharacterLevel
	if (lpObj->m_PlayerData->m_DailyReward.bLevelCheck == false &&
		lpObj->Level + lpObj->m_PlayerData->MasterLevel >= g_DailyRewards.GetMinCharacterLevel())
	{
		lpObj->m_PlayerData->m_DailyReward.bLevelCheck = true;
	}

	g_Log.Add("[Mastering System] MLevel Up (ML:%d) (Point:%d) (4thPoint:%d) (%s)(%s)", lpObj->m_PlayerData->MasterLevel, lpObj->m_PlayerData->MasterPoint,
		lpObj->m_PlayerData->m_i4thSkillPoint, lpObj->AccountID, lpObj->Name);
	LuaPlugin_OnPlayerMasterLevelUp(lpObj->m_Index);	// Plugins\LuaAPI (dump CMasterLevelSystem::MasterLevelUp)

	return false;

}

// dump 140528250: experience of the current master level (table[ML + 1] - table[ML])
UINT64 CMasterLevelSystem::gObjNextMLExpCal(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
		return 0;

	int iLevel = lpObj->m_PlayerData->MasterLevel;

	if (this->gMasterExperience == NULL || iLevel < 0 || iLevel >= g_ConfigRead.data.common.MLUserMaxLevel)	// the dump reads past the table
	{
		return 0;
	}

	return this->gMasterExperience[iLevel + 1] - this->gMasterExperience[iLevel];
}

// DataServer mlExperience / mlNextExp are stored as is (dump gObjSetCharacter 14065E5EC). A row written by the 9.5 / previous
// port (cumulative master experience: mlNextExp == table[ML + 1]) is converted to the per level model once.
void CMasterLevelSystem::SetLoadedExp(LPOBJ lpObj, UINT64 ui64Exp, UINT64 ui64NextExp)
{
	int iLevel = lpObj->m_PlayerData->MasterLevel;

	lpObj->m_PlayerData->MasterExperience = ui64Exp;
	lpObj->m_PlayerData->MasterNextExp = ui64NextExp;

	if (this->gMasterExperience == NULL || iLevel <= 0 || iLevel >= g_ConfigRead.data.common.MLUserMaxLevel)
	{
		return;
	}

	if (ui64NextExp == this->gMasterExperience[iLevel + 1] && this->gMasterExperience[iLevel] != 0)
	{
		UINT64 ui64Base = this->gMasterExperience[iLevel];

		lpObj->m_PlayerData->MasterExperience = (ui64Exp > ui64Base) ? ui64Exp - ui64Base : 0;
		lpObj->m_PlayerData->MasterNextExp = this->gObjNextMLExpCal(lpObj);
		g_Log.Add("[Mastering System] [%s][%s] Cumulative master experience converted (ML:%d) %I64d -> %I64d / %I64d", lpObj->AccountID, lpObj->Name,
			iLevel, ui64Exp, lpObj->m_PlayerData->MasterExperience, lpObj->m_PlayerData->MasterNextExp);
	}
}

bool CMasterLevelSystem::IsMasterLevelUser(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
		return false;

	if(lpObj->m_PlayerData->ChangeUP >= 2 && lpObj->Level >= g_ConfigRead.data.common.UserMaxLevel)
		return true;

	return false;
}

// dump 1405282F0: a character below the master level always gets the experience; a VIP user (CVipSystem::IsVipUser 1404B65B0,
// not the VipType value) the minimum monster level of his VIP rule (1404B6790 type 1: ML_MonsterMinLevel, MJ_MonsterMinLevel for
// the majestic characters), else Common.ini MonsterMinLevelFor4thClassMLExp for the majestic characters (1405282B0),
// MonsterMinLevelFor3rdClassMLExp otherwise
bool CMasterLevelSystem::CheckMLGetExp(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return FALSE;
	}

	if (this->IsMasterLevelUser(lpObj) == false)
	{
		return TRUE;
	}

	int iMonsterMinLevel;

	if (g_VipSystem.IsVipUser(lpObj) == true)
	{
		iMonsterMinLevel = g_VipSystem.GetMLMonsterMinLevel(lpObj);
	}
	else
	{
		iMonsterMinLevel = (this->Is4thClassReady(lpObj) == true) ? g_ConfigRead.data.common.MLMonsterMinLevel4th : g_ConfigRead.data.common.MLMonsterMinLevel;
	}

	return lpTargetObj->Level >= iMonsterMinLevel;
}

void CMasterLevelSystem::SetExpTable()
{
	if ( this->gMasterExperience != NULL )
	{
		delete [] this->gMasterExperience;
	}

	this->gMasterExperience = new UINT64[g_ConfigRead.data.common.MLUserMaxLevel+1];

	if ( this->gMasterExperience == NULL )
	{
		g_Log.MsgBox("error - memory allocation failed");
		return;
	}

	this->gMasterExperience[0] = 0;
	MULua * TempLua = new MULua(false);
	TempLua->DoFile(g_ConfigRead.GetPath("\\Scripts\\Misc\\ExpCalc.lua"));
	double exp = 0.0;

	for (int n = 1; n <= g_ConfigRead.data.common.MLUserMaxLevel; n++)
	{
		TempLua->Generic_Call("SetExpTable_Master", "ii>d", n, g_ConfigRead.data.common.UserMaxLevel, &exp);
		this->gMasterExperience[n] = exp;
		g_Log.Add("[MASTER EXP] [MASTERLEVEL %d] [MLEXP %I64d]", n, this->gMasterExperience[n]);
	}

	delete TempLua;

	g_Log.Add("Master exp setting exp table is completed");
}

void CMasterLevelSystem::SendMLData(LPOBJ lpObj)
{
	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	PMSG_MASTER_INFO_SEND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	// S22 - dump 140528E30: C1 41:23; a character below the master level sends its normal experience
	PHeadSubSetB((LPBYTE)&pMsg, S2C_CHARACTER, 0x23, sizeof(pMsg));

	pMsg.MasterLevel = lpObj->m_PlayerData->MasterLevel;

	UINT64 i64Exp = lpObj->m_PlayerData->MasterExperience;
	UINT64 i64NextExp = lpObj->m_PlayerData->MasterNextExp;

	if ( this->IsMasterLevelUser(lpObj) == false )
	{
		i64Exp = lpObj->m_PlayerData->Experience;
		i64NextExp = lpObj->m_PlayerData->NextExp;
	}
	pMsg.MLExpHHH = SET_NUMBERH(SET_NUMBERHW(HIDWORD(i64Exp)));
	pMsg.MLExpHHL = SET_NUMBERL(SET_NUMBERHW(HIDWORD(i64Exp)));
	pMsg.MLExpHLH = SET_NUMBERH(SET_NUMBERLW(HIDWORD(i64Exp)));
	pMsg.MLExpHLL = SET_NUMBERL(SET_NUMBERLW(HIDWORD(i64Exp)));
	pMsg.MLExpLHH = SET_NUMBERH(SET_NUMBERHW(LODWORD(i64Exp)));
	pMsg.MLExpLHL = SET_NUMBERL(SET_NUMBERHW(LODWORD(i64Exp)));
	pMsg.MLExpLLH = SET_NUMBERH(SET_NUMBERLW(LODWORD(i64Exp)));
	pMsg.MLExpLLL = SET_NUMBERL(SET_NUMBERLW(LODWORD(i64Exp)));
	pMsg.MLNextExpHHH = SET_NUMBERH(SET_NUMBERHW(HIDWORD(i64NextExp)));
	pMsg.MLNextExpHHL = SET_NUMBERL(SET_NUMBERHW(HIDWORD(i64NextExp)));
	pMsg.MLNextExpHLH = SET_NUMBERH(SET_NUMBERLW(HIDWORD(i64NextExp)));
	pMsg.MLNextExpHLL = SET_NUMBERL(SET_NUMBERLW(HIDWORD(i64NextExp)));
	pMsg.MLNextExpLHH = SET_NUMBERH(SET_NUMBERHW(LODWORD(i64NextExp)));
	pMsg.MLNextExpLHL = SET_NUMBERL(SET_NUMBERHW(LODWORD(i64NextExp)));
	pMsg.MLNextExpLLH = SET_NUMBERH(SET_NUMBERLW(LODWORD(i64NextExp)));
	pMsg.MLNextExpLLL = SET_NUMBERL(SET_NUMBERLW(LODWORD(i64NextExp)));
	pMsg.MasterPoint = lpObj->m_PlayerData->MasterPoint;
	pMsg.MaxLife = lpObj->MaxLife+lpObj->AddLife;
	pMsg.MaxMana = lpObj->MaxMana+lpObj->AddMana;
	pMsg.MaxShield = lpObj->iMaxShield+lpObj->iAddShield;
	pMsg.MaxBP = lpObj->MaxBP+lpObj->AddBP;
	pMsg.IGCLife = lpObj->MaxLife+lpObj->AddLife;
	pMsg.IGCMana = lpObj->MaxMana+lpObj->AddMana;
	pMsg.IGCShield = lpObj->iMaxShield+lpObj->iAddShield;
	pMsg.IGCBP = lpObj->MaxBP+lpObj->AddBP;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 140528F80: a forced clear of the class quest (ClassUPCMD) keeps the master level, points and experience
void CMasterLevelSystem::InitData(LPOBJ lpObj, bool bKeepData)
{
	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if (bKeepData == false)
	{
		lpObj->m_PlayerData->MasterLevel = 0;
		lpObj->m_PlayerData->MasterPoint = 0;
		lpObj->m_PlayerData->MasterExperience = 0;
	}

	lpObj->m_PlayerData->MasterNextExp = this->gObjNextMLExpCal(lpObj);

	g_Log.Add("[Mastering System] [%s][%s] Set First Data after Quest", lpObj->AccountID, lpObj->Name);

	this->SendMLData(lpObj);
}

// dump 140529000: the 4th class keeps the master level and the points, the master exp starts again (kept too on a forced clear)
void CMasterLevelSystem::Set4thClassData(LPOBJ lpObj, bool bKeepData)
{
	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if (bKeepData == false)
	{
		lpObj->m_PlayerData->MasterExperience = 0;
	}
	lpObj->m_PlayerData->MasterNextExp = this->gObjNextMLExpCal(lpObj);

	g_Log.Add("[Mastering System] [%s][%s] Set Exp Info after 4th Quest Change", lpObj->AccountID, lpObj->Name);

	this->SendMLData(lpObj);
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////


// dump 1405282B0: 4th class with the max normal level and MaxMasterLevelFor3rdClass
bool CMasterLevelSystem::Is4thClassReady(LPOBJ lpObj)
{
	return lpObj->Type == OBJ_USER && lpObj->m_PlayerData->ChangeUP >= 3 && lpObj->Level >= g_ConfigRead.data.common.UserMaxLevel &&
		lpObj->m_PlayerData->MasterLevel >= g_ConfigRead.data.common.MLMaxLevelFor3rdClass;
}
