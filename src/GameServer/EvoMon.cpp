//////////////////////////////////////////////////////////////////////
// EvoMon.cpp
#include "stdafx.h"
#include "EvoMon.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "MonsterAttr.h"
#include "PartyClass.h"
#include "MapClass.h"
#include "MapItem.h"
#include "GremoryCase.h"
#include "ScoreBanner.h"
#include "BloodCastle.h"
#include "ChaosCastle.h"
#include "DevilSquare.h"
#include "KalimaGate.h"
#include "MapServerManager.h"
#include <math.h>

CEvolutionMonsterRenewal g_EvoMonRenewal;

#define EVOMON_SUMMON_BOOK			ITEMGET(14,244)
#define EVOMON_MSG_VIEWPORT_CLOSE	64	// monster message delay: leave the viewports after the disappear action
#define EVOMON_MSG_EVOLUTION		66	// monster: awakening effect buff / user: awakening result message
#define EVOMON_MAX_DAMAGE_SCORE		999999999999

#pragma pack (1)
struct PMSG_EVOMON_SUMMON_BOOK	// C1 55:32, 16 bytes (dump 1403F4FB0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4: 1 already have one, 2 rewarding, 3 party member has one, 4 not here
	BYTE btPad5;
	WORD wMapNumber;	// 6
	BYTE btX;	// 8
	BYTE btY;	// 9
	BYTE btPad10[2];
	DWORD dwRemainMinTime;	// C
};

struct PMSG_EVOMON_DISAPPEAR	// C1 55:3D, 8 bytes: disappear action of the monster
{
	PBMSG_HEAD2 h;
	BYTE SkillH;	// 4
	BYTE SkillL;	// 5
	WORD wIndex;	// 6
};

struct PMSG_EVOMON_REWARD_CARD	// C1 55:05, 5 bytes: opens the reward cards
{
	PBMSG_HEAD2 h;
	BYTE btEventInvenInfo;	// 4
};

struct PMSG_EVOMON_REWARD_RESULT	// C1 55:3B, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE btLevel;	// 4
	BYTE btItemIndex;	// 5
};

struct PMSG_REQ_EVOMON_SELECT_REWARD	// C1 B1:21
{
	PBMSG_HEAD2 h;
	BYTE btSelectIndex;	// 4
};

struct SDHP_EVOMON_MEMORIZE_ENTRY
{
	short MonsterIndex;
	WORD MonsterLevel;
	int KillCount;
};

struct SDHP_REQ_EVOMON_INFO	// C1 3E:01, 32 bytes
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char CharName[MAX_ACCOUNT_LEN + 1];	// 13
	BYTE btPad[2];
};

struct SDHP_ANS_EVOMON_INFO	// C1 3E:01, 64 bytes
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	SDHP_EVOMON_MEMORIZE_ENTRY Memorize[MAX_EVOMON_MEMORIZE];	// 8
	INT64 DamageScore;	// 30
	BYTE btResult;
};

struct SDHP_REQ_EVOMON_INFO_SAVE	// C1 3E:02, 80 bytes (dump 1403F5580, DataServer DSExt_EvoMonInfoSave): the first entry
{	// right after the name with 2 bytes before its kill count, the other four in 8-byte entries
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char CharName[MAX_ACCOUNT_LEN + 1];	// 13
	short MonsterIndex1;	// 1E
	WORD MonsterLevel1;	// 20
	BYTE btPad22[2];
	int KillCount1;	// 24
	SDHP_EVOMON_MEMORIZE_ENTRY Memorize[MAX_EVOMON_MEMORIZE - 1];	// 28
	INT64 DamageScore;	// 48
};
static_assert(sizeof(SDHP_REQ_EVOMON_INFO_SAVE) == 80, "SDHP_REQ_EVOMON_INFO_SAVE");
#pragma pack ()

static bool EvoMonIsPlaying(int aIndex)
{
	return ObjectMaxRange(aIndex) == true && gObj[aIndex].Type == OBJ_USER && gObj[aIndex].Connected == PLAYER_PLAYING;
}

CEvolutionMonsterRenewal::CEvolutionMonsterRenewal()
{
	this->m_bEnable = false;
	this->m_nEvoMonEventType = 0;
	this->m_nEvoMonScoreClass = 0;
	this->m_nEvoMonScoreType = 0;
	this->m_btFieldEvoMonMemorizeMode = 0;
	this->m_btSummonEvoMonMemorizeMode = 0;
	this->m_wEvoMonLevelSectorValue = 0;
	this->m_nRewardLimitTime = 0;
	this->m_nIsEvolutionNotifyTime = 0;
	this->m_nLevelUpEvoMonRegenTime = 0;
}

CEvolutionMonsterRenewal::~CEvolutionMonsterRenewal()
{
}

// dump 1403EFDA0 (Init, GameMain passes the \Events\EvolutionMonsterEvent.xml path): the script, then the event type: above 3
// (unsigned) the MsgBox and the event off (1403EFDCB); 0..3 build the reward / stat strategies (1403F0960), type 3 has none and only
// shows "[EvolutionMonsterRenewal] Invalid Event Type(%d)". The dump keeps the event on with no strategy objects there (the first
// use crashes); here the event is turned off
void CEvolutionMonsterRenewal::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_vecEvoMonBaseInfo.clear();
	this->m_vecEvoMonFieldInfo.clear();
	this->m_vecEvoMonRewardInfo.clear();

	this->LoadScript(szFile);

	if ((unsigned int)this->m_nEvoMonEventType > 3)
	{
		g_Log.MsgBox("[EvoMonRenewal] Init, error. EventType value is %d", this->m_nEvoMonEventType);
		this->m_bEnable = false;
		return;
	}

	if (this->m_nEvoMonEventType >= EVOMON_EVENT_TYPE_COUNT)	// dump 1403F0960
	{
		g_Log.MsgBox("[EvolutionMonsterRenewal] Invalid Event Type(%d)", this->m_nEvoMonEventType);
		this->m_bEnable = false;	// port guard, see above
	}
}

// dump 1403EFE00: of each Type section only the first Run with Type == EventType is read (Type defaults to 0), one MonsterSettings
// entry; every key defaults to 0. At most 6 boxes, the box index is its order (1..6); a RewardProb above 10000 (the dump sums it
// in a slot of its own box, so the "per column" sum is the value) clears the tables and turns the event off. A missing section,
// MapLevel or box ends with the "fail!" MsgBox and the event off
void CEvolutionMonsterRenewal::LoadScript(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[EvoMonRenewal] LoadScript, error. (%s)(%s)", szFile, res.description());	// dump 1403EFE87
		this->m_bEnable = false;
		return;
	}

	pugi::xml_node main = file.child("EvolutionMonster");

	this->m_bEnable = main.attribute("Enable").as_int(0) != 0;
	this->m_nEvoMonEventType = main.attribute("EventType").as_int(0);

	bool bTimeSettings = false;
	bool bSummoningSettings = false;
	bool bMonsterSettings = false;
	bool bScoreSettings = false;
	pugi::xml_node run;

	for (run = main.child("EventTimeSettings").child("Run"); run; run = run.next_sibling())
	{
		if (run.attribute("Type").as_int(0) == this->m_nEvoMonEventType)
		{
			this->m_nRewardLimitTime = run.attribute("RewardWaitTime").as_int(0);
			this->m_nIsEvolutionNotifyTime = run.attribute("NotifyTime").as_int(0);
			this->m_nLevelUpEvoMonRegenTime = run.attribute("MonsterRegenTime").as_int(0);
			bTimeSettings = true;
			break;
		}
	}

	for (run = main.child("SummoningSettings").child("Run"); run; run = run.next_sibling())
	{
		if (run.attribute("Type").as_int(0) == this->m_nEvoMonEventType)
		{
			// dump 1403F0142 / 1403F0169 / 1403F01AE: a mode above 3 stops the load with the event off; for an invalid summon mode the
			// dump prints the "(F)" text with the field mode value (kept)
			this->m_btFieldEvoMonMemorizeMode = run.attribute("FieldEvoMonMemorizeMode").as_int(0);

			if (this->m_btFieldEvoMonMemorizeMode < EVOMON_MEMORIZE_MODE_COUNT)
			{
				this->m_btSummonEvoMonMemorizeMode = run.attribute("SummonEvoMonMemorizeMode").as_int(0);
			}

			if (this->m_btFieldEvoMonMemorizeMode >= EVOMON_MEMORIZE_MODE_COUNT || this->m_btSummonEvoMonMemorizeMode >= EVOMON_MEMORIZE_MODE_COUNT)
			{
				g_Log.MsgBox("[EvoMonRenewal] LoadEvolutionMonsterEvent, error. Memorized mode(F) is invalid. (%d)", this->m_btFieldEvoMonMemorizeMode);
				this->m_bEnable = false;
				return;
			}

			this->m_wEvoMonLevelSectorValue = run.attribute("EvoMonLevelSectorValue").as_int(0);
			bSummoningSettings = true;
			break;
		}
	}

	for (run = main.child("MonsterSettings").child("Run"); run; run = run.next_sibling())
	{
		if (run.attribute("Type").as_int(0) != this->m_nEvoMonEventType)
		{
			continue;
		}

		EVOMON_BASE_INFO Info;

		Info.nMonsterClass = run.attribute("RegEvoMonID").as_int(0);
		Info.nSpecialMonsterClass = run.attribute("SpecialEvoMonID").as_int(0);
		Info.nHp_P = run.attribute("HPP").as_int(0);
		Info.fHp_V = run.attribute("HPV").as_float(0.0f);
		Info.nDmg_V = run.attribute("DmgV").as_int(0);
		Info.nDef_P = run.attribute("DefP").as_int(0);
		Info.fDef_V = run.attribute("DefV").as_float(0.0f);
		Info.nAttackRating_V = run.attribute("AttackRV").as_int(0);
		Info.fBR_V = run.attribute("SuccessBV").as_float(0.0f);
		Info.wAppearModeLv1 = run.attribute("AppearType1").as_int(0);
		Info.wAppearModeLv2 = run.attribute("AppearType2").as_int(0);
		Info.wAppearModeLv3 = run.attribute("AppearType3").as_int(0);
		Info.nLevelUpProb = run.attribute("ChangePro").as_int(0);
		Info.nSpecialProb = run.attribute("ChangeSpecPro").as_int(0);
		Info.fProbability = run.attribute("ProV").as_float(0.0f);
		Info.dwDisappearTime = run.attribute("DisappearTime").as_int(0);
		Info.wDisappearTime_V = run.attribute("DisappearTimeV").as_int(0);
		Info.wStartTime = run.attribute("StartTime").as_int(0);
		Info.wEndTime = run.attribute("EndTime").as_int(0);

		if (Info.nAttackRating_V <= 0)	// port guard: the attack rating divides by it (SetEvoMonStat), the dump would divide by 0
		{
			Info.nAttackRating_V = 1;
		}

		this->m_vecEvoMonBaseInfo.push_back(Info);
		bMonsterSettings = true;
		break;
	}

	for (run = main.child("EventScoreSettings").child("Run"); run; run = run.next_sibling())
	{
		if (run.attribute("Type").as_int(0) == this->m_nEvoMonEventType)
		{
			this->m_nEvoMonScoreClass = (WORD)run.attribute("EvoMonScoreClass").as_int(0);

			// dump 1403F057C..1403F058E: the banner SubTypewhen the banner Type is 2 (EvoMon) and the SubType 0..2, else 0
			this->m_nEvoMonScoreType = (g_ScoreBanner.GetEventType() == 2 && (unsigned int)g_ScoreBanner.GetEventSubType() <= 2) ? g_ScoreBanner.GetEventSubType() : 0;
			bScoreSettings = true;
			break;
		}
	}

	for (pugi::xml_node evomon = main.child("MonsterMapLevel").child("EvoMon"); evomon; evomon = evomon.next_sibling())
	{
		EVOMON_FIELD_INFO Info;

		Info.nMonsterClass = evomon.attribute("ID").as_int(0);
		Info.wMapNumber = evomon.attribute("MapNum").as_int(0);
		Info.wBaseLevel = evomon.attribute("SetLevel").as_int(0);
		this->m_vecEvoMonFieldInfo.push_back(Info);
	}

	int iBoxCount = 0;

	for (pugi::xml_node box = main.child("EvolutionMonsterBox").child("Box"); box && iBoxCount < 6; box = box.next_sibling())	// dump 1403F0833
	{
		EVOMON_REWARD_INFO Info;
		char szAttr[32];

		Info.nIndex = iBoxCount + 1;
		Info.iItemNum = ITEMGET(box.attribute("ItemCat").as_int(0), box.attribute("ItemIndex").as_int(0));

		for (int i = 0; i < MAX_EVOMON_REWARD_PROBABILITY; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "RewardProb%d", i + 1);
			Info.nRewardProb[i] = box.attribute(szAttr).as_int(0);

			if (Info.nRewardProb[i] > 10000)	// dump 1403F07CB / 1403F0933 / 1403F0952
			{
				this->m_vecEvoMonBaseInfo.clear();
				this->m_vecEvoMonFieldInfo.clear();
				this->m_vecEvoMonRewardInfo.clear();
				this->m_bEnable = false;
				g_Log.AddC(TColor::Red, "[EvoMonRenewal] RewardProb error, sum per column exceed 10000, system disabled");
				return;
			}
		}

		this->m_vecEvoMonRewardInfo.push_back(Info);
		iBoxCount++;
	}

	// dump 1403F08EE
	if (bTimeSettings == false || bSummoningSettings == false || bMonsterSettings == false || bScoreSettings == false || this->m_vecEvoMonFieldInfo.empty() == true ||
		this->m_vecEvoMonRewardInfo.empty() == true)
	{
		g_Log.MsgBox("[EvoMonRenewal] fail!, EvolutionMonsterEvent Load (%d:%d:%d:%d:%d:%d)", bTimeSettings, bSummoningSettings, bMonsterSettings, bScoreSettings,
			this->m_vecEvoMonFieldInfo.empty() == false, this->m_vecEvoMonRewardInfo.empty() == false);
		this->m_bEnable = false;
	}
}

bool CEvolutionMonsterRenewal::IsEvolutionMonster(int nMonsterClass)
{
	for (std::vector<EVOMON_BASE_INFO>::iterator it = this->m_vecEvoMonBaseInfo.begin(); it != this->m_vecEvoMonBaseInfo.end(); it++)
	{
		if (it->nMonsterClass == nMonsterClass)
		{
			return true;
		}
	}

	return false;
}

bool CEvolutionMonsterRenewal::IsSpecialEvolutionMonster(int nMonsterClass)
{
	for (std::vector<EVOMON_BASE_INFO>::iterator it = this->m_vecEvoMonBaseInfo.begin(); it != this->m_vecEvoMonBaseInfo.end(); it++)
	{
		if (it->nSpecialMonsterClass == nMonsterClass)
		{
			return true;
		}
	}

	return false;
}

int CEvolutionMonsterRenewal::GetSpecialEvolutionMonsterClass(int nMonsterClass)
{
	for (std::vector<EVOMON_BASE_INFO>::iterator it = this->m_vecEvoMonBaseInfo.begin(); it != this->m_vecEvoMonBaseInfo.end(); it++)
	{
		if (it->nMonsterClass == nMonsterClass)
		{
			return it->nSpecialMonsterClass;
		}
	}

	return -1;
}

EVOMON_BASE_INFO * CEvolutionMonsterRenewal::GetEvolutionMonsterBaseInfo(int nEvoMonClass)
{
	for (std::vector<EVOMON_BASE_INFO>::iterator it = this->m_vecEvoMonBaseInfo.begin(); it != this->m_vecEvoMonBaseInfo.end(); it++)
	{
		if (it->nMonsterClass == nEvoMonClass || it->nSpecialMonsterClass == nEvoMonClass)
		{
			return &(*it);
		}
	}

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F0CF0: only the normal class owns the field respawn window.
bool CEvolutionMonsterRenewal::CheckAvailableRegenTime(int nMonsterClass)
{
	EVOMON_BASE_INFO * lpInfo = NULL;

	for (std::vector<EVOMON_BASE_INFO>::iterator it = this->m_vecEvoMonBaseInfo.begin(); it != this->m_vecEvoMonBaseInfo.end(); it++)
	{
		if (it->nMonsterClass == nMonsterClass)
		{
			lpInfo = &(*it);
			break;
		}
	}

	if (lpInfo == NULL)
	{
		g_Log.Add("[EvoMonRenewal] CheckAvailableRegenTime - Not Found Monster Info(%d)", nMonsterClass);
		return false;
	}

	SYSTEMTIME tNow;
	GetLocalTime(&tNow);

	return tNow.wHour >= lpInfo->wStartTime && tNow.wHour < lpInfo->wEndTime;
}

void CEvolutionMonsterRenewal::AddFieldEvolutionMonster(int aIndex, int nMonsterClass)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("[EvoMonRenewal] Failed Add Field Monster (%d)(%d)", aIndex, nMonsterClass);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	lpObj->m_Attribute = EVOMON_ATTRIBUTE_FIELD;

	this->SetEvolutionMonsterMemorizeMode(lpObj);
	this->ClearEvolutionMonsterAuthInfo(lpObj);

	WORD wMonsterLevel = this->GetEvolutionMonsterBaseLevel(lpObj, lpObj->MapNumber);

	if (wMonsterLevel == 0)
	{
		wMonsterLevel = 1;
	}

	this->SetEvolutionMonsterInfoToLevel(lpObj, wMonsterLevel);

	lpObj->m_btEvoMonStigma = EVOMON_STIGMA_NONE;
	lpObj->m_btEvoMonState = EVOMON_STATE_REGEN_WAIT;
	lpObj->Live = FALSE;
	lpObj->m_State = 4;
	lpObj->DieRegen = TRUE;
	lpObj->RegenTime = 0;
}

static int EvoMonCreateMonster(int nMonsterClass, WORD wMapNumber, BYTE btX, BYTE btY)
{
	int nResult = gObjAddMonster(wMapNumber);

	if (nResult < 0)
	{
		return -1;
	}

	gObjSetMonster(nResult, nMonsterClass);

	LPOBJ lpMonster = &gObj[nResult];

	lpMonster->m_bGMSummon = false;
	lpMonster->m_PosNum = -1;
	lpMonster->X = btX;
	lpMonster->Y = btY;
	lpMonster->MapNumber = wMapNumber;
	lpMonster->TX = btX;
	lpMonster->TY = btY;
	lpMonster->m_OldX = btX;
	lpMonster->m_OldY = btY;
	lpMonster->StartX = btX;
	lpMonster->StartY = btY;
	lpMonster->MTX = btX;
	lpMonster->MTY = btY;
	return nResult;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F0E70, clock store1403F10E8.
// Clock/duration storage remains QWORD; configuration products retain signed DWORD arithmetic before extension.
bool CEvolutionMonsterRenewal::AddSummonEvolutionMonster(LPOBJ lpObj, int nMonsterClass, WORD wEvoMonLevel, bool bGMMng)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error] AddSummonEvolutionMonster, lpObj(USER) is NULL.");
		return false;
	}

	if (this->IsEvolutionMonster(nMonsterClass) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] AddSummonEvolutionMonster, Requested monster is not EvoMon.(%d)", lpObj->AccountID, lpObj->Name, nMonsterClass);
		return false;
	}

	LPMONSTER_ATTRIBUTE lpMonAttr = gMAttr.GetAttr(nMonsterClass);

	if (lpMonAttr == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] AddSummonEvolutionMonster, Not found monster base attribute.(%d)", lpObj->AccountID, lpObj->Name, nMonsterClass);
		return false;
	}

	if (bGMMng == false)
	{
		wEvoMonLevel = 1;
	}
	else if (wEvoMonLevel <= 0 || wEvoMonLevel > MAX_EVOMON_LEVEL)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] AddSummonEvolutionMonster, Invalid EvoMon Level.(%d)", lpObj->AccountID, lpObj->Name, wEvoMonLevel);
		return false;
	}

	int nResult = EvoMonCreateMonster(nMonsterClass, lpObj->MapNumber, lpObj->X, lpObj->Y);

	if (nResult < 0)
	{
		GSProtocol.GCServerMsgStringSend("(E-L3) Can't Summon Monster, Try Again later.", lpObj->m_Index, 1);
		g_Log.Add("[EvoMonRenewal][%s][%s] gObjAddMonster Result Fail!", lpObj->AccountID, lpObj->Name);
		return false;
	}

	LPOBJ lpEvoMon = &gObj[nResult];

	lpEvoMon->m_Attribute = EVOMON_ATTRIBUTE_SUMMON;
	lpEvoMon->Level = lpMonAttr->m_Level;

	this->SetEvolutionMonsterMemorizeMode(lpEvoMon);
	this->ClearEvolutionMonsterAuthInfo(lpEvoMon);
	this->ClearEvolutionMonsterStateInfo(lpObj);
	this->ClearEvolutionMonsterStateInfo(lpEvoMon);
	this->SetEvolutionMonsterInfoToLevel(lpEvoMon, wEvoMonLevel);
	this->SetEvolutionMonsterAuthInfo(lpObj, lpEvoMon, "AddSummonEvolutionMonster", __LINE__);

	lpEvoMon->m_btEvoMonStigma = EVOMON_STIGMA_NONE;
	lpEvoMon->m_btEvoMonState = EVOMON_STATE_INFIELD;
	lpEvoMon->MaxRegenTime = 1000;
	lpEvoMon->RegenTime = GetTickCount64();
	lpEvoMon->Dir = rand() % 8;

	g_Log.Add("[EvoMonRenewal][%s][%s] AddSummonEvolutionMonster, summon evolution monster. (%d)(%d)(%d)[%d](Map:%d:%d:%d)", lpObj->AccountID, lpObj->Name,
			  nResult, nMonsterClass, wEvoMonLevel, lpEvoMon->m_btMemorizeEvoMonMode, lpObj->MapNumber, lpObj->X, lpObj->Y);

	// S22 IGC.GameServer_R_dump.exe sub_1403F0E70 (1403F11CC): stat log of the summoned monster. Original defect not reproduced: the
	// dump passes Life as a double to the HP %d; it is printed as an int here
	g_Log.Add("[EvoMonRenewal][%s][%s] Add EvolutionMonster Stat Info. (%d)(%d)(%d)[HP:%d, Power:%d, Defense:%d]", lpObj->AccountID, lpObj->Name,
			  nResult, nMonsterClass, wEvoMonLevel, (int)lpEvoMon->Life, lpEvoMon->m_AttackDamageMax, lpEvoMon->m_Defense);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F1210, signed-DWORD delay1403F15EA..15F8 and clock1403F160C.
// Clock/duration storage remains QWORD; configuration products retain signed DWORD arithmetic before extension.
int CEvolutionMonsterRenewal::AddSpecialEvolutionMonster(LPOBJ lpEvoMonObj, WORD wEvoMonLevelUpValue)
{
	if (wEvoMonLevelUpValue < 1 || wEvoMonLevelUpValue > MAX_EVOMON_LEVEL)
	{
		g_Log.Add("[EvoMonRenewal][Error] AddSpecialEvoMon, Abnormal EvoMon Level. (%d) / (%d)(%d)", wEvoMonLevelUpValue, lpEvoMonObj->m_Index, lpEvoMonObj->Class);
		return -1;
	}

	int nSpecialEvoMonClass = this->GetSpecialEvolutionMonsterClass(lpEvoMonObj->Class);

	if (nSpecialEvoMonClass == -1 || ObjectMaxRange(lpEvoMonObj->m_nEvoMonAuthIndex) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error] AddSpecialEvoMon, Not found special evolution monster or auth user. (%d)(%d)(%d)", lpEvoMonObj->m_Index, lpEvoMonObj->Class,
				  lpEvoMonObj->m_nEvoMonAuthIndex);
		return -1;
	}

	LPOBJ lpAuthUser = &gObj[lpEvoMonObj->m_nEvoMonAuthIndex];

	if (this->CheckAuthorityValidation(lpAuthUser, lpEvoMonObj, "AddSpecialEvoMon", __LINE__) == false || lpEvoMonObj->m_btEvoMonState != EVOMON_STATE_INFIELD)
	{
		g_Log.Add("[EvoMonRenewal][Error] AddSpecialEvoMon, Miss match authority info or state. (%d)(%d)(%d)", lpEvoMonObj->m_Index, lpEvoMonObj->Class,
				  lpEvoMonObj->m_btEvoMonState);
		return -1;
	}

	if (gMAttr.GetAttr(nSpecialEvoMonClass) == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] AddSpecialEvoMon, Not found special EvoMon attr. [SpecialEvoNum:(%d)]", lpAuthUser->AccountID, lpAuthUser->Name, nSpecialEvoMonClass);
		return -1;
	}

	int nResult = EvoMonCreateMonster(nSpecialEvoMonClass, lpEvoMonObj->MapNumber, lpEvoMonObj->X, lpEvoMonObj->Y);

	if (nResult < 0)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] AddSpecialEvoMon, gObjAddMonster result is failed.", lpAuthUser->AccountID, lpAuthUser->Name);
		return -1;
	}

	LPOBJ lpSpecial = &gObj[nResult];

	this->ClearEvolutionMonsterAuthInfo(lpSpecial);
	this->ClearEvolutionMonsterStateInfo(lpSpecial);

	lpSpecial->m_Attribute = EVOMON_ATTRIBUTE_SUMMON;
	lpSpecial->m_wEvoMonLevel = wEvoMonLevelUpValue;
	lpSpecial->m_btMemorizeEvoMonMode = lpEvoMonObj->m_btMemorizeEvoMonMode;
	lpSpecial->m_btEvoMonAppearMode = this->GetEvolutionMonsterAppearMode(lpSpecial, MAX_EVOMON_LEVEL);
	this->SetEvoMonStat(lpSpecial, MAX_EVOMON_LEVEL);

	if (this->SetEvolutionMonsterAuthInfo(lpAuthUser, lpSpecial, "AddSpecialEvoMon", __LINE__) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] AddSpecialEvoMon, Setting auth info is failed. (%d)(%d)", lpAuthUser->AccountID, lpAuthUser->Name, nResult, lpSpecial->Class);
	}

	lpSpecial->m_nEvoMonSpecialMonsterIndex = lpEvoMonObj->m_Index;
	lpSpecial->m_bIsSpecialEvoMon = true;
	lpEvoMonObj->m_wEvoMonLevel = wEvoMonLevelUpValue;
	lpEvoMonObj->m_btEvoMonState = EVOMON_STATE_SPECIAL_MONSTER;
	lpSpecial->m_btEvoMonState = EVOMON_STATE_LEVELUP;
	lpSpecial->MaxRegenTime = 1000 * this->m_nLevelUpEvoMonRegenTime;
	lpSpecial->RegenTime = GetTickCount64();
	lpSpecial->Dir = rand() % 8;
	lpSpecial->Live = FALSE;
	lpSpecial->m_State = 4;
	lpSpecial->DieRegen = TRUE;
	lpSpecial->m_btEvoMonStigma = (lpEvoMonObj->m_btMemorizeEvoMonMode == EVOMON_MEMORIZE_MODE_ARBITRARY) ? lpEvoMonObj->m_btEvoMonStigma : EVOMON_STIGMA_NONE;

	g_Log.Add("[EvoMonRenewal][%s][%s] Add success special evolution monster. (%d)(%d)(Map:%d:%d:%d)", lpAuthUser->AccountID, lpAuthUser->Name, nResult, lpSpecial->Class,
			  lpSpecial->MapNumber, lpSpecial->X, lpSpecial->Y);
	return nResult;
}

// awakening success (704) / failure (705) effect, then the result message to the auth user after NotifyTime
// S22 IGC.GameServer_R_dump.exe sub_1403F16F0, clock1403F1805 and signed-DWORD disappearance1403F1842..1852.
// Clock/duration storage remains QWORD; configuration products retain signed DWORD arithmetic before extension.
bool CEvolutionMonsterRenewal::AddEvolutionMonsterImaginaryMonster(WORD wMapNumber, BYTE btX, BYTE btY, int nAuthUserIndex, BYTE btEvoMonState)
{
	int nClass = (btEvoMonState == EVOMON_STATE_LEVELUP) ? EVOMON_EFFECT_SUCCESS : EVOMON_EFFECT_FAIL;
	LPMONSTER_ATTRIBUTE lpMonAttr = gMAttr.GetAttr(nClass);

	if (lpMonAttr == NULL)
	{
		return false;
	}

	int nResult = EvoMonCreateMonster(nClass, wMapNumber, btX, btY);

	if (nResult < 0)
	{
		g_Log.Add("[EvoMonRenewal] Fail, summon evolution effect monster (%d)(%d)", nResult, nClass);
		return false;
	}

	LPOBJ lpEffect = &gObj[nResult];

	lpEffect->Level = lpMonAttr->m_Level;
	lpEffect->m_Attribute = EVOMON_ATTRIBUTE_EFFECT;
	lpEffect->MaxRegenTime = 1000;
	lpEffect->RegenTime = GetTickCount64();
	lpEffect->Dir = rand() % 8;
	lpEffect->m_dwEvoMonDisappearTime = 1000 * (this->m_nLevelUpEvoMonRegenTime + 1);

	gObjAddMsgSendDelay(lpEffect, EVOMON_MSG_EVOLUTION, nResult, 1000 * this->m_nIsEvolutionNotifyTime, 0);

	if (ObjectMaxRange(nAuthUserIndex) == true)
	{
		LPOBJ lpAuthUser = &gObj[nAuthUserIndex];

		gObjAddMsgSendDelay(lpAuthUser, EVOMON_MSG_EVOLUTION, nAuthUserIndex, 1000 * this->m_nIsEvolutionNotifyTime, btEvoMonState);
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F18D0
void CEvolutionMonsterRenewal::SetEvolutionMonsterMemorizeMode(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error] SetEvolutionMonsterMemorizeMode, lpObj is NULL");
		return;
	}

	if (lpObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD)
	{
		lpObj->m_btMemorizeEvoMonMode = this->m_btFieldEvoMonMemorizeMode;
	}
	else if (lpObj->m_Attribute == EVOMON_ATTRIBUTE_SUMMON)
	{
		lpObj->m_btMemorizeEvoMonMode = this->m_btSummonEvoMonMemorizeMode;
	}
	else
	{
		g_Log.Add("[EvoMonRenewal][Error] SetEvolutionMonsterMemorizeMode, Miss match monster attribute.(%d)(%d)(%d)(MonAttr:%d)", lpObj->m_Index, lpObj->Class,
			lpObj->MapNumber, lpObj->m_Attribute);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403F1960 (the NULL log names it InitializeEvolutionMonsterInfo)
void CEvolutionMonsterRenewal::ClearEvolutionMonsterAuthInfo(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error] InitializeEvolutionMonsterInfo, lpObj is NULL");
		return;
	}

	lpObj->m_nEvoMonAuthIndex = -1;
	lpObj->m_nEvoMonAuthUserDBNum = -1;
	memset(lpObj->m_szEvoMonAuthUserName, 0, sizeof(lpObj->m_szEvoMonAuthUserName));
	lpObj->m_bIsSpecialEvoMon = false;
	lpObj->m_nEvoMonSpecialMonsterIndex = -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F19B0
void CEvolutionMonsterRenewal::ClearEvolutionMonsterStateInfo(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error] ClearEvolutionMonsterStateInfo, lpObj is NULL");
		return;
	}

	lpObj->m_btEvoMonState = EVOMON_STATE_NONE;
	lpObj->m_btEvoMonRewardState = EVOMON_USER_STATE_NONE;
}

// object reset (gObjCharZeroSet): every EvoMon field
void CEvolutionMonsterRenewal::ClearUserInfo(LPOBJ lpObj)
{
	this->ClearEvolutionMonsterAuthInfo(lpObj);
	lpObj->m_wEvoMonLevel = 0;
	lpObj->m_btEvoMonAppearMode = 0;
	lpObj->m_btMemorizeEvoMonMode = 0;
	lpObj->m_btEvoMonState = 0;
	lpObj->m_btEvoMonRewardState = 0;
	lpObj->m_dwEvoMonDisappearTime = 0;
	lpObj->m_nEvoMonSkillPercent = 0;
	lpObj->m_btEvoMonStigma = 0;
	lpObj->m_btRewardSelectIndex = 0;
	lpObj->m_bEvoMonDataLoad = false;
	lpObj->m_i64EvoMonDmgScore = 0;

	for (int i = 0; i < MAX_EVOMON_MEMORIZE; i++)
	{
		lpObj->m_EvoMonMemorize[i].nMonsterClass = -1;
		lpObj->m_EvoMonMemorize[i].wMonsterLevel = 0;
		lpObj->m_EvoMonMemorize[i].nKillCount = 0;
	}
}

WORD CEvolutionMonsterRenewal::GetEvolutionMonsterBaseLevel(LPOBJ lpObj, WORD wMapNumber)
{
	if (lpObj->m_Attribute == EVOMON_ATTRIBUTE_SUMMON)
	{
		return 1;
	}

	for (std::vector<EVOMON_FIELD_INFO>::iterator it = this->m_vecEvoMonFieldInfo.begin(); it != this->m_vecEvoMonFieldInfo.end(); it++)
	{
		if (it->nMonsterClass == lpObj->Class && it->wMapNumber == wMapNumber)
		{
			return it->wBaseLevel;
		}
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F1A90: mode 1 for a NULL object
BYTE CEvolutionMonsterRenewal::GetEvolutionMonsterAppearMode(LPOBJ lpObj, WORD wEvoMonLevel)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal] GetEvolutionMonsterAppearMode, Error lpObj is NULL");
		return 1;
	}

	EVOMON_BASE_INFO * lpInfo = this->GetEvolutionMonsterBaseInfo(lpObj->Class);

	if (lpInfo == NULL)
	{
		g_Log.Add("[EvoMonRenewal] Not found evomon appear mode info (%d)(%d)", lpObj->Class, wEvoMonLevel);
		return 1;
	}

	if (wEvoMonLevel < lpInfo->wAppearModeLv1)
	{
		return 1;
	}

	if (wEvoMonLevel < lpInfo->wAppearModeLv2)
	{
		return 2;
	}

	if (wEvoMonLevel < lpInfo->wAppearModeLv3)
	{
		return 3;
	}

	return 4;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F1B30
void CEvolutionMonsterRenewal::SetEvolutionMonsterInfoToLevel(LPOBJ lpObj, WORD wMonsterLevel)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error] SetEvolutionMonsterInfoToLevel, lpObj is NULL");
		return;
	}

	if (this->IsAnyEvolutionMonster(lpObj->Class) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error] SetEvolutionMonsterInfoToLevel, lpObj is not evolution monster. (%d)(%d)", lpObj->m_Index, lpObj->Class);
		return;
	}

	lpObj->m_wEvoMonLevel = wMonsterLevel;
	lpObj->m_btEvoMonAppearMode = this->GetEvolutionMonsterAppearMode(lpObj, wMonsterLevel);
	this->SetEvoMonStat(lpObj, wMonsterLevel);
}

// dump CEvoMonStatCalculatorEvt0Type (used by every event type)
// S22 IGC.GameServer_R_dump.exe sub_1403EE5D0 (CEvoMonStatCalculatorEvt0Type vfunc1): a NULL object, a missing base info and a
// missing monster attribute have their own log (the two last ones kill the object: Live 0, m_State 0)
void CEvolutionMonsterRenewal::SetEvoMonStat(LPOBJ lpMonsterObj, WORD wEvoMonLevel)
{
	if (lpMonsterObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Evt0][Error] SetEvoMonStat, lpObj is NULL.");
		return;
	}

	if (wEvoMonLevel < 1 || wEvoMonLevel > MAX_EVOMON_LEVEL)
	{
		g_Log.Add("[EvoMonRenewal][Evt0][Error] SetEvoMonStat, Abnormal monster evolution level(%d).", wEvoMonLevel);
		wEvoMonLevel = 1;
		lpMonsterObj->m_wEvoMonLevel = 1;
	}

	EVOMON_BASE_INFO * lpInfo = this->GetEvolutionMonsterBaseInfo(lpMonsterObj->Class);

	if (lpInfo == NULL)
	{
		lpMonsterObj->Live = FALSE;
		lpMonsterObj->m_State = 0;
		g_Log.Add("[EvoMonRenewal][Evt0][Error] SetEvoMonStat, Not found evolution monster base info(%d).", lpMonsterObj->Class);
		return;
	}

	LPMONSTER_ATTRIBUTE lpMAttr = gMAttr.GetAttr(lpMonsterObj->Class);

	if (lpMAttr == NULL)
	{
		lpMonsterObj->Live = FALSE;
		lpMonsterObj->m_State = 0;
		g_Log.Add("[EvoMonRenewal][Evt0][Error] SetEvoMonStat, Not found mon attribute(%d)(%d)[Lv:%d][Map:%d]", lpMonsterObj->m_Index, lpMonsterObj->Class,
			lpMonsterObj->m_wEvoMonLevel, lpMonsterObj->MapNumber);
		return;
	}

	if (this->IsEvolutionMonster(lpMonsterObj->Class) == true)
	{
		if (lpMonsterObj->m_wEvoMonLevel > 1)
		{
			double dHpPow = pow((double)lpInfo->fHp_V, wEvoMonLevel - 1);
			double dDefPow = pow((double)lpInfo->fDef_V, wEvoMonLevel - 1);

			lpMonsterObj->MaxLife = (float)((dHpPow - 1.0) * (lpInfo->nHp_P * lpInfo->fHp_V) / (lpInfo->fHp_V - 1.0) + dHpPow * lpMAttr->m_Hp);
			lpMonsterObj->Life = lpMonsterObj->MaxLife;
			lpMonsterObj->m_AttackDamageMax = lpMAttr->m_DamageMax + lpInfo->nDmg_V * (wEvoMonLevel - 1);
			lpMonsterObj->m_AttackDamageMin = lpMAttr->m_DamageMin + lpInfo->nDmg_V * (wEvoMonLevel - 1);
			lpMonsterObj->m_Defense = (int)((dDefPow - 1.0) * (lpInfo->nDef_P * lpInfo->fDef_V) / (lpInfo->fDef_V - 1.0) + dDefPow * lpMAttr->m_Defense);
			lpMonsterObj->m_AttackRating = (int)(pow((double)wEvoMonLevel, 2) / lpInfo->nAttackRating_V);
			lpMonsterObj->m_SuccessfulBlocking = (int)(wEvoMonLevel * lpInfo->fBR_V);

			if (lpMonsterObj->m_AttackRating < 1)
			{
				lpMonsterObj->m_AttackRating = 1;
			}
		}
		else
		{
			lpMonsterObj->MaxLife = lpMAttr->m_Hp;
			lpMonsterObj->Life = lpMonsterObj->MaxLife;
			lpMonsterObj->m_AttackDamageMax = lpMAttr->m_DamageMax;
			lpMonsterObj->m_AttackDamageMin = lpMAttr->m_DamageMin;
			lpMonsterObj->m_Defense = lpMAttr->m_Defense;
			lpMonsterObj->m_AttackRating = lpMAttr->m_AttackRating;
			lpMonsterObj->m_SuccessfulBlocking = lpMAttr->m_Successfulblocking;
			lpMonsterObj->m_AttackRange = lpMAttr->m_AttackRange;
		}
	}

	if (lpMonsterObj->m_Attribute == EVOMON_ATTRIBUTE_SUMMON ||
		(lpMonsterObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD && lpMonsterObj->m_wEvoMonLevel > this->GetEvolutionMonsterBaseLevel(lpMonsterObj, lpMonsterObj->MapNumber)))
	{
		lpMonsterObj->m_dwEvoMonDisappearTime = 1000 * (lpInfo->dwDisappearTime + lpInfo->wDisappearTime_V * (wEvoMonLevel - 1));
	}
	else if (lpMonsterObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD)
	{
		lpMonsterObj->m_dwEvoMonDisappearTime = 0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403F1CC0: authority object for the EvoMon respawn logs.
LPOBJ CEvolutionMonsterRenewal::GetAuthUserObject(LPOBJ lpObj)
{
	if (this->IsAnyEvolutionMonster(lpObj->Class) == false || ObjectMaxRange(lpObj->m_nEvoMonAuthIndex) == false)
	{
		return NULL;
	}

	LPOBJ lpAuthUser = &gObj[lpObj->m_nEvoMonAuthIndex];

	if (lpAuthUser->Type != OBJ_USER)
	{
		g_Log.Add("[EvoMonRenewal][Error] GetAuthUserObject, User info is not character.(Mon's Auth Num:%d)", lpObj->m_nEvoMonAuthIndex);
		return NULL;
	}

	return lpAuthUser;
}

bool CEvolutionMonsterRenewal::CheckAuthorityValidation(LPOBJ lpObj, LPOBJ lpEvoMonObj, const char * lpszCallFunc, int nCallLine)
{
	if (lpObj == NULL || lpEvoMonObj == NULL || ObjectMaxRange(lpEvoMonObj->m_nEvoMonAuthIndex) == false)
	{
		return false;
	}

	if (lpObj->m_Index != lpEvoMonObj->m_nEvoMonAuthIndex || lpObj->DBNumber != lpEvoMonObj->m_nEvoMonAuthUserDBNum ||
		strcmp(lpObj->Name, lpEvoMonObj->m_szEvoMonAuthUserName) != 0 || lpObj->m_nEvoMonAuthIndex != lpEvoMonObj->m_Index)
	{
		g_Log.Add("[EvoMonRenewal][%s][%s] CAV, [VariationText:%s(%d)], Miss match auth info. [user auth:%d][mon:%d][mon's auth user:%d (%s)]", lpObj->AccountID, lpObj->Name,
			lpszCallFunc, nCallLine, lpObj->m_nEvoMonAuthIndex, lpEvoMonObj->m_Index, lpEvoMonObj->m_nEvoMonAuthIndex, lpEvoMonObj->m_szEvoMonAuthUserName);
		return false;
	}

	return true;
}

bool CEvolutionMonsterRenewal::SetEvolutionMonsterAuthInfo(LPOBJ lpObj, LPOBJ lpEvoMonObj, const char * lpszCallFunc, int nCallLine)
{
	if (lpObj == NULL || lpEvoMonObj == NULL || lpObj->Type != OBJ_USER || lpEvoMonObj->Type != OBJ_MONSTER)
	{
		g_Log.Add("[EvoMonRenewal][Error] SetEvoMonAuthInfo, [VariationText:%s(%d)], invalid object.", lpszCallFunc, nCallLine);
		return false;
	}

	lpEvoMonObj->m_nEvoMonAuthIndex = lpObj->m_Index;
	lpEvoMonObj->m_nEvoMonAuthUserDBNum = lpObj->DBNumber;
	memset(lpEvoMonObj->m_szEvoMonAuthUserName, 0, sizeof(lpEvoMonObj->m_szEvoMonAuthUserName));
	memcpy(lpEvoMonObj->m_szEvoMonAuthUserName, lpObj->Name, MAX_ACCOUNT_LEN);
	lpObj->m_nEvoMonAuthIndex = lpEvoMonObj->m_Index;
	return true;
}

EVOMON_AUTHORITY CEvolutionMonsterRenewal::CheckAvailableSetAuthorityCondition(LPOBJ lpObj, LPOBJ lpTargetObj, BYTE btReflect)
{
	if (btReflect > 0)
	{
		return EVOMON_AUTHORITY_ISSUE_REFLECT_DAMAGE;
	}

	if (ObjectMaxRange(lpTargetObj->m_nEvoMonAuthIndex) == true && lpTargetObj->m_nEvoMonAuthUserDBNum >= 0)
	{
		return EVOMON_AUTHORITY_ISSUE_ANOTHER_USER;
	}

	return this->CheckAvailableSetAuthorityConditionUser(lpObj);
}

// party members on the same map with an EvoMon or a reward pending block a new authority
static bool EvoMonPartyHasAuthority(LPOBJ lpObj)
{
	if (lpObj->PartyNumber < 0)
	{
		return false;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iUser = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

		if (ObjectMaxRange(iUser) == false || iUser == lpObj->m_Index || gObj[iUser].MapNumber != lpObj->MapNumber)
		{
			continue;
		}

		if (ObjectMaxRange(gObj[iUser].m_nEvoMonAuthIndex) == true || gObj[iUser].m_btEvoMonRewardState > EVOMON_USER_STATE_NONE)
		{
			return true;
		}
	}

	return false;
}

EVOMON_AUTHORITY CEvolutionMonsterRenewal::CheckAvailableSetAuthorityConditionUser(LPOBJ lpObj)
{
	if (lpObj == NULL)	// dump 1403F20E9
	{
		g_Log.Add("[EvoMonRenewal][Error] Chk Auth Condition User, lpObj is NULL.");
		return EVOMON_AUTHORITY_ALREADY_HAVE;
	}

	// dump 1403F20E0: no object type check (a summon attacking gets ISSUE; SetEvolutionMonsterAuthInfo then refuses it)
	if (ObjectMaxRange(lpObj->m_nEvoMonAuthIndex) == true)
	{
		LPOBJ lpEvoMonObj = &gObj[lpObj->m_nEvoMonAuthIndex];

		if (this->CheckAuthorityValidation(lpObj, lpEvoMonObj, "Chk Auth Condition User", __LINE__) == false)
		{
			g_Log.Add("[EvoMonRenewal][Error][%s][%s] Chk Auth Condition User, Miss match auth info. [Mon (%d)(%d)(uNum:%d)(uName:%s)]", lpObj->AccountID, lpObj->Name,
				lpEvoMonObj->m_Index, lpEvoMonObj->Class, lpEvoMonObj->m_nEvoMonAuthIndex, lpEvoMonObj->m_szEvoMonAuthUserName);
			return EVOMON_AUTHORITY_ERROR_MISSMATCH_AUTH;
		}

		return EVOMON_AUTHORITY_ISSUED_TO_ME;
	}

	if (lpObj->m_btEvoMonRewardState > EVOMON_USER_STATE_NONE)
	{
		return EVOMON_AUTHORITY_ISSUED_TO_ME;
	}

	if (EvoMonPartyHasAuthority(lpObj) == true)
	{
		return EVOMON_AUTHORITY_ALREADY_HAVE_PARTY;
	}

	return EVOMON_AUTHORITY_ISSUE;
}

EVOMON_AUTHORITY CEvolutionMonsterRenewal::CheckAvailableSetReAuthorityCondition(LPOBJ lpObj, LPOBJ lpEvoMonObj)
{
	if (ObjectMaxRange(lpEvoMonObj->m_nEvoMonAuthIndex) == false ||
		(lpEvoMonObj->m_btEvoMonState != EVOMON_STATE_INFIELD && lpEvoMonObj->m_btEvoMonState != EVOMON_STATE_LEVELUP) ||
		lpObj->DBNumber != lpEvoMonObj->m_nEvoMonAuthUserDBNum || strcmp(lpEvoMonObj->m_szEvoMonAuthUserName, lpObj->Name) != 0)
	{
		return EVOMON_AUTHORITY_RE_AUTH_NOT_FOUND;
	}

	if (EvoMonPartyHasAuthority(lpObj) == true)
	{
		return EVOMON_AUTHORITY_ALREADY_HAVE_PARTY;
	}

	return EVOMON_AUTHORITY_ISSUE;
}

// C1 55:3D: monster skill 0x69 (disappear), then the monster leaves the viewports
void CEvolutionMonsterRenewal::GCSendEvolutionMonsterDisappear(int nEvoMonIndex)
{
	if (ObjectMaxRange(nEvoMonIndex) == false)
	{
		return;
	}

	LPOBJ lpEvoMonObj = &gObj[nEvoMonIndex];
	PMSG_EVOMON_DISAPPEAR pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x3D, sizeof(pMsg));
	pMsg.SkillH = HIBYTE(EVOMON_DISAPPEAR_SKILL);
	pMsg.SkillL = LOBYTE(EVOMON_DISAPPEAR_SKILL);
	pMsg.wIndex = lpEvoMonObj->m_Index;
	GSProtocol.MsgSendV2(lpEvoMonObj, (LPBYTE)&pMsg, sizeof(pMsg));
	gObjAddMsgSendDelay(lpEvoMonObj, EVOMON_MSG_VIEWPORT_CLOSE, lpEvoMonObj->m_Index, 2000, 0);
}

// S22 IGC.GameServer_R_dump.exe sub_1403F2440, clock1403F2541 and signed-DWORD delay1403F25C3..25D2.
// Clock/duration storage remains QWORD; configuration products retain signed DWORD arithmetic before extension.
void CEvolutionMonsterRenewal::DeleteEvolutionMonster(LPOBJ lpObj, LPOBJ lpEvoMonObj)
{
	LPOBJ lpNormalEvoMonObj = NULL;

	if (this->IsSpecialEvolutionMonster(lpEvoMonObj->Class) == true)
	{
		if (ObjectMaxRange(lpEvoMonObj->m_nEvoMonSpecialMonsterIndex) == true)
		{
			lpNormalEvoMonObj = &gObj[lpEvoMonObj->m_nEvoMonSpecialMonsterIndex];
		}
		else // dump 1403F24C1
		{
			g_Log.Add("[EvoMonRenewal][Error] Delete EvoMon, Not found previous EvoMon. (%d)(%d)(%d)(%s),(Previous EvoMon:%d)", lpEvoMonObj->m_Index,
					  lpEvoMonObj->Class, lpEvoMonObj->m_wEvoMonLevel, lpEvoMonObj->m_szEvoMonAuthUserName, lpEvoMonObj->m_nEvoMonSpecialMonsterIndex);
		}
	}

	if (lpObj != NULL)
	{
		this->ClearEvolutionMonsterAuthInfo(lpObj);

		if (lpNormalEvoMonObj != NULL)
		{
			this->SetEvolutionMonsterAuthInfo(lpObj, lpNormalEvoMonObj, "DeleteEvoMon", __LINE__);
		}
	}

	this->ClearEvolutionMonsterAuthInfo(lpEvoMonObj);
	this->ClearEvolutionMonsterStateInfo(lpEvoMonObj);

	lpEvoMonObj->m_btEvoMonState = EVOMON_STATE_KILLED;
	lpEvoMonObj->Live = FALSE;
	lpEvoMonObj->m_State = 4;
	lpEvoMonObj->RegenTime = GetTickCount64();
	lpEvoMonObj->DieRegen = TRUE;
	lpEvoMonObj->PathCount = 0;
	lpEvoMonObj->PathStartEnd = 0;

	LPMONSTER_ATTRIBUTE lpMAttr = gMAttr.GetAttr(lpEvoMonObj->Class);

	if (lpMAttr == NULL) // dump 1403F25A5
	{
		g_Log.Add("[EvoMonRenewal][Error] Delete EvoMon, Not found Monster Attribute Info. (%d)(%d)(%d:%d:%d)", lpEvoMonObj->m_Index,
				  lpEvoMonObj->Class, lpEvoMonObj->MapNumber, lpEvoMonObj->X, lpEvoMonObj->Y);
	}

	if (lpEvoMonObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD)
	{
		lpEvoMonObj->MaxRegenTime = (lpMAttr == NULL) ? 3600000 : 1000 * lpMAttr->m_RegenTime;

		WORD wMonsterLevel = this->GetEvolutionMonsterBaseLevel(lpEvoMonObj, lpEvoMonObj->MapNumber);
		this->SetEvolutionMonsterInfoToLevel(lpEvoMonObj, wMonsterLevel == 0 ? 1 : wMonsterLevel);
	}
	else if (lpEvoMonObj->m_Attribute == EVOMON_ATTRIBUTE_SUMMON)
	{
		lpEvoMonObj->MaxRegenTime = 5000;
		lpEvoMonObj->m_Attribute = EVOMON_ATTRIBUTE_EFFECT;
	}

	lpEvoMonObj->m_btEvoMonStigma = EVOMON_STIGMA_NONE;

	if (lpNormalEvoMonObj != NULL)
	{
		this->DeleteEvolutionMonster(lpObj, lpNormalEvoMonObj);
	}
}

// every second for EvoMons: an awakened EvoMon disappears after its time
// S22 IGC.GameServer_R_dump.exe sub_1403F2650 and local extraction of sub_140687460,140687A64..140687A9C.
// Expired awakening effects enter the death/regen cleanup path; do not delete their object immediately.
void CEvolutionMonsterRenewal::EvolutionMonsterSecondProc(LPOBJ lpObj)
{
	if (lpObj->Class == EVOMON_EFFECT_SUCCESS || lpObj->Class == EVOMON_EFFECT_FAIL) // awakening effect
	{
		if (lpObj->Live == TRUE && lpObj->m_Attribute == EVOMON_ATTRIBUTE_EFFECT && GetTickCount64() - lpObj->RegenTime > lpObj->m_dwEvoMonDisappearTime)
		{
			lpObj->Live = FALSE;
			lpObj->m_State = 4;
			lpObj->RegenTime = GetTickCount64();
			lpObj->DieRegen = TRUE;
			lpObj->PathCount = 0;
		}

		return;
	}

	if (this->IsAnyEvolutionMonster(lpObj->Class) == false || lpObj->Live == FALSE || lpObj->m_btEvoMonState != EVOMON_STATE_INFIELD)
	{
		return;
	}

	if (lpObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD && lpObj->m_wEvoMonLevel == this->GetEvolutionMonsterBaseLevel(lpObj, lpObj->MapNumber))
	{
		return;
	}

	if (GetTickCount64() - lpObj->RegenTime <= lpObj->m_dwEvoMonDisappearTime)
	{
		return;
	}

	LPOBJ lpAuthUserObj = this->GetAuthUserObject(lpObj);

	g_Log.Add("[EvoMonRenewal][DISAPPEAR] [%s][%s](%d:%d:%d) - [Monster](%d:%d:%d)(%d:%d:%d)(%s)", lpAuthUserObj ? lpAuthUserObj->AccountID : "", lpAuthUserObj ? lpAuthUserObj->Name : "",
			  lpAuthUserObj ? lpAuthUserObj->MapNumber : 0xFFFF, lpAuthUserObj ? (BYTE)lpAuthUserObj->X : 0xFF, lpAuthUserObj ? (BYTE)lpAuthUserObj->Y : 0xFF,
			  lpObj->m_Index, lpObj->Class, lpObj->m_wEvoMonLevel, lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->m_szEvoMonAuthUserName);

	this->GCSendEvolutionMonsterDisappear(lpObj->m_Index);

	if (lpAuthUserObj != NULL)
	{
		this->MakeMsgEvolutionMonster(9, lpAuthUserObj, NULL, lpObj);
	}

	this->DeleteEvolutionMonster(lpAuthUserObj, lpObj);
}

// every second for users: the reward states end NotifyTime after the kill
// Local SDK extraction of S22 IGC.GameServer_R_dump.exe sub_140687460,1406883CB..14068847E.
// Recheck the QWORD clock after the reward callback; clear reward state/selection/time, preserving the reward level.
void CEvolutionMonsterRenewal::UserSecondProc(LPOBJ lpObj)
{
	if (GetTickCount64() - lpObj->m_dwEvoMonDisappearTime >= (ULONGLONG)(INT64)(this->m_nIsEvolutionNotifyTime * 1000) && lpObj->m_btEvoMonRewardState == EVOMON_USER_STATE_GREMORY_REWARD)
	{
		this->ProcessGremoryReward(lpObj);
	}

	if (lpObj->m_btEvoMonRewardState == EVOMON_USER_STATE_REWARDING || lpObj->m_btEvoMonRewardState == EVOMON_USER_STATE_COMPLETE_REWARD || lpObj->m_btEvoMonRewardState == EVOMON_USER_STATE_EVOLING)
	{
		if (GetTickCount64() - lpObj->m_dwEvoMonDisappearTime < (ULONGLONG)(INT64)(this->m_nIsEvolutionNotifyTime * 1000))
		{
			return;
		}

		g_Log.Add("[EvoMonRenewal][%s][%s] Reward Stat Init (%d)(Reward Lv:%d)", lpObj->AccountID, lpObj->Name, lpObj->m_Index, lpObj->m_wEvoMonLevel);
		lpObj->m_btEvoMonRewardState = EVOMON_USER_STATE_NONE;
		lpObj->m_btRewardSelectIndex = 0;
		lpObj->m_dwEvoMonDisappearTime = 0;
	}
}

// messages 761..769 of the Lang file (dump 1403F2900)
void CEvolutionMonsterRenewal::MakeMsgEvolutionMonster(int iMessageCode, LPOBJ lpObj, CItem * lpItem, LPOBJ lpMonsterObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	char szMsg[260] = { 0 };

	switch (iMessageCode)
	{
		case 1: case 2: case 3: case 6: case 7:
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 760 + iMessageCode), lpObj->m_Index, 1);
			break;

		case 4: case 5:	// party member with the authority / with a reward
		{
			int iMsg = (iMessageCode == 4) ? 764 : 765;
			sprintf(szMsg, Lang.GetText(lpObj->m_iLangID, iMsg), lpObj->Name);

			if (lpObj->PartyNumber >= 0)
			{
				for (int i = 0; i < MAX_USER_IN_PARTY; i++)
				{
					int iUser = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

					if (ObjectMaxRange(iUser) == true && iUser != lpObj->m_Index && ObjectMaxRange(gObj[iUser].m_nEvoMonAuthIndex) == true &&
						gObj[iUser].MapNumber == lpObj->MapNumber)
					{
						sprintf(szMsg, Lang.GetText(lpObj->m_iLangID, iMsg), gObj[iUser].Name);
						break;
					}
				}
			}

			GSProtocol.GCServerMsgStringSend(szMsg, lpObj->m_Index, 1);
		}
		break;

		case 8:	// the reward box is shown to the party
			if (lpItem == NULL || lpItem->IsItem() == FALSE || lpObj->PartyNumber < 0)
			{
				break;
			}

			for (int i = 0; i < MAX_USER_IN_PARTY; i++)
			{
				int iUser = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

				if (ObjectMaxRange(iUser) == true && iUser != lpObj->m_Index)
				{
					sprintf(szMsg, Lang.GetText(gObj[iUser].m_iLangID, 768), lpObj->Name, lpItem->GetName());
					GSProtocol.GCServerMsgStringSend(szMsg, iUser, 1);
				}
			}
			break;

		case 9:	// disappeared
			if (lpMonsterObj != NULL && ObjectMaxRange(lpMonsterObj->m_nEvoMonAuthIndex) == true)
			{
				int iUser = lpMonsterObj->m_nEvoMonAuthIndex;

				if (EvoMonIsPlaying(iUser) == true && strcmp(gObj[iUser].Name, lpMonsterObj->m_szEvoMonAuthUserName) == 0)
				{
					sprintf(szMsg, Lang.GetText(gObj[iUser].m_iLangID, 769), lpMonsterObj->m_szEvoMonAuthUserName);
					GSProtocol.GCServerMsgStringSend(szMsg, iUser, 1);
				}
			}
			break;
	}
}

// on login: the EvoMon still alive with the authority of the character gets it back
void CEvolutionMonsterRenewal::SetEvolutionMonsterReAuthorize(LPOBJ lpObj)
{
	if (this->m_bEnable == false || EvoMonIsPlaying(lpObj->m_Index) == false)
	{
		return;
	}

	if (ObjectMaxRange(lpObj->m_nEvoMonAuthIndex) == true || lpObj->m_btEvoMonRewardState > EVOMON_USER_STATE_NONE)
	{
		return;
	}

	for (int i = 0; i < g_ConfigRead.server.GetObjectMaxMonster(); i++)
	{
		LPOBJ lpMonObj = &gObj[i];

		if (lpMonObj->Type != OBJ_MONSTER || this->IsAnyEvolutionMonster(lpMonObj->Class) == false)
		{
			continue;
		}

		if (this->CheckAvailableSetReAuthorityCondition(lpObj, lpMonObj) == EVOMON_AUTHORITY_ISSUE)
		{
			g_Log.Add("[EvoMonRenewal][%s][%s] Re Authorize Success (Mon: (%d)(%d)(%d)(%d:%d:%d))", lpObj->AccountID, lpObj->Name, lpMonObj->m_Index, lpMonObj->Class,
				lpMonObj->m_wEvoMonLevel, lpMonObj->MapNumber, lpMonObj->X, lpMonObj->Y);
			this->SetEvolutionMonsterAuthInfo(lpObj, lpMonObj, "SetEvolutionMonsterReAuthorize", __LINE__);
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,809), lpObj->m_Index, 1);
			return;
		}
	}
}

// dump 1403F35F0: each failed check has its log (1403F3614 / 1403F36C2 / 1403F3715 / 1403F37CB / 1403F388F)
int CEvolutionMonsterRenewal::RenewalEvolutionMonsterMemorizeInfo(LPOBJ lpEvoMonObj, bool & bIsRenewalLevelInfo)
{
	if (lpEvoMonObj == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error] Renewal EvoMon Level Info, lpEvoMonObj is NULL.");
		return -1;
	}

	bIsRenewalLevelInfo = false;

	int iUser = lpEvoMonObj->m_nEvoMonAuthIndex;

	if (EvoMonIsPlaying(iUser) == false)
	{
		return -1;
	}

	LPOBJ lpObj = &gObj[iUser];

	if (this->CheckAuthorityValidation(lpObj, lpEvoMonObj, "RenewalEvoMonLevelInfo", __LINE__) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] Renew EvoMon Level Info, Miss matched auth info.(%d)(%d)(%s)", lpObj->AccountID, lpObj->Name,
			lpEvoMonObj->m_Index, lpEvoMonObj->Class, lpEvoMonObj->m_szEvoMonAuthUserName);
		return -1;
	}

	if (this->IsSpecialEvolutionMonster(lpEvoMonObj->Class) == true)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] Renew EvoMon Level Info, This special EvoMon!!. (%d)(%d)(%d)", lpObj->AccountID, lpObj->Name,
			lpEvoMonObj->m_Index, lpEvoMonObj->Class, lpEvoMonObj->m_wEvoMonLevel);
		return -1;
	}

	if (this->CheckDistanceValidation(lpObj, lpEvoMonObj) == false)
	{
		// the dump prints the user position after "Mon:" and the monster position after "User:"
		g_Log.Add("[EvoMonRenewal][%s][%s] Renew EvoMon Level Info, Fail distance check.(%d)(%d)(%s) [Mon:%d:%d:%d / User:%d:%d:%d]", lpObj->AccountID, lpObj->Name,
			lpEvoMonObj->m_Index, lpEvoMonObj->Class, lpEvoMonObj->m_szEvoMonAuthUserName, lpObj->MapNumber, lpObj->X, lpObj->Y,
			lpEvoMonObj->MapNumber, lpEvoMonObj->X, lpEvoMonObj->Y);
		return -1;
	}

	WORD wNext = (lpEvoMonObj->m_wEvoMonLevel + 1 > MAX_EVOMON_LEVEL) ? lpEvoMonObj->m_wEvoMonLevel : lpEvoMonObj->m_wEvoMonLevel + 1;

	for (int i = 0; i < MAX_EVOMON_MEMORIZE; i++)
	{
		EVOMON_MEMORIZE & Memorize = lpObj->m_EvoMonMemorize[i];

		if (Memorize.nMonsterClass != lpEvoMonObj->Class)
		{
			continue;
		}

		if (lpEvoMonObj->m_wEvoMonLevel + 1 > Memorize.wMonsterLevel)
		{
			bIsRenewalLevelInfo = (lpEvoMonObj->m_wEvoMonLevel + 1 <= MAX_EVOMON_LEVEL);
			Memorize.wMonsterLevel = wNext;
		}

		Memorize.nKillCount++;
		g_Log.Add("[EvoMonRenewal][MEMORIZE_LEVEL][%s][%s] MemorizeInfo (renew) (%d:%d:%d)(%I64d)", lpObj->AccountID, lpObj->Name, Memorize.nMonsterClass,
			Memorize.wMonsterLevel, Memorize.nKillCount, lpObj->m_i64EvoMonDmgScore);
		return Memorize.wMonsterLevel;
	}

	for (int i = 0; i < MAX_EVOMON_MEMORIZE; i++)
	{
		EVOMON_MEMORIZE & Memorize = lpObj->m_EvoMonMemorize[i];

		if (Memorize.nMonsterClass != -1)
		{
			continue;
		}

		Memorize.nMonsterClass = lpEvoMonObj->Class;
		Memorize.wMonsterLevel = wNext;
		Memorize.nKillCount = 1;
		bIsRenewalLevelInfo = true;
		g_Log.Add("[EvoMonRenewal][MEMORIZE_LEVEL][%s][%s] MemorizeInfo (new) (%d:%d:%d)(%I64d)", lpObj->AccountID, lpObj->Name, Memorize.nMonsterClass,
			Memorize.wMonsterLevel, Memorize.nKillCount, lpObj->m_i64EvoMonDmgScore);
		return Memorize.wMonsterLevel;
	}

	g_Log.Add("[EvoMonRenewal][Error][%s][%s] Get Memorized Level-Not enough Memorize storage [Mon:(%d)(%d)(%d)(%d:%d:%d)]", lpObj->AccountID, lpObj->Name, lpEvoMonObj->m_Index,
		lpEvoMonObj->Class, lpEvoMonObj->m_wEvoMonLevel, lpEvoMonObj->MapNumber, lpEvoMonObj->X, lpEvoMonObj->Y);
	return -1;
}

bool CEvolutionMonsterRenewal::CheckDistanceValidation(LPOBJ lpObj, LPOBJ lpEvoMonObj)
{
	return lpObj->MapNumber == lpEvoMonObj->MapNumber && gObjCalDistance(lpObj, lpEvoMonObj) < 10;
}

// 0 ok, 1 invalid state, 2 auth mismatch, 4 distance, 5 auth user dead, 6 rewarding, 7 party auth, 8 party rewarding
int CEvolutionMonsterRenewal::CheckIsLevelUpCondition(LPOBJ lpObj, LPOBJ lpEvoMonObj)
{
	if (lpEvoMonObj->m_btEvoMonState != EVOMON_STATE_INFIELD)
	{
		return 1;
	}

	if (this->CheckAuthorityValidation(lpObj, lpEvoMonObj, "CheckIsLevelUpCondition", __LINE__) == false)
	{
		return 2;
	}

	if (lpObj->Live == FALSE)
	{
		return 5;
	}

	if (this->CheckDistanceValidation(lpObj, lpEvoMonObj) == false)
	{
		return 4;
	}

	if (lpObj->PartyNumber >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iUser = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (ObjectMaxRange(iUser) == false || iUser == lpObj->m_Index || gObj[iUser].MapNumber != lpObj->MapNumber || gObj[iUser].Live == FALSE)
			{
				continue;
			}

			if (ObjectMaxRange(gObj[iUser].m_nEvoMonAuthIndex) == true)
			{
				return 7;
			}

			if (gObj[iUser].m_btEvoMonRewardState != EVOMON_USER_STATE_NONE)
			{
				return 8;
			}
		}
	}

	return (lpObj->m_btEvoMonRewardState == EVOMON_USER_STATE_NONE) ? 0 : 6;
}

int CEvolutionMonsterRenewal::GetEvolutionMonsterLevelUpValue(LPOBJ lpEvoMonObj, int nMemorizedEvoMonLevel)
{
	if (lpEvoMonObj == NULL)	// dump 1403F4C2E
	{
		g_Log.Add("[EvoMonRenewal][Error] GetEvolutionMonsterLevelUpValue, lpEvoMonObj is NULL.");
		return -1;
	}

	if (nMemorizedEvoMonLevel <= 0 || nMemorizedEvoMonLevel > MAX_EVOMON_LEVEL)
	{
		g_Log.Add("[EvoMonRenewal][Error] GetEvolutionMonsterLevelUpValue, Memorized EvoMon level value is invalid.(%d)(%d)(%d)(Mode:%d)(%d)", lpEvoMonObj->m_Index,
			lpEvoMonObj->Class, lpEvoMonObj->m_wEvoMonLevel, lpEvoMonObj->m_btMemorizeEvoMonMode, nMemorizedEvoMonLevel);
		return -1;
	}

	int nNext = (lpEvoMonObj->m_wEvoMonLevel + 1 > MAX_EVOMON_LEVEL) ? MAX_EVOMON_LEVEL : lpEvoMonObj->m_wEvoMonLevel + 1;

	switch (lpEvoMonObj->m_btMemorizeEvoMonMode)
	{
		case EVOMON_MEMORIZE_MODE_NONE:
			return nNext;

		case EVOMON_MEMORIZE_MODE_ENTIRE:
			return nMemorizedEvoMonLevel;

		case EVOMON_MEMORIZE_MODE_PARTIAL:
			if (this->m_wEvoMonLevelSectorValue > 0)
			{
				int nSector = this->m_wEvoMonLevelSectorValue * (nMemorizedEvoMonLevel / this->m_wEvoMonLevelSectorValue);

				if (nSector >= lpEvoMonObj->m_wEvoMonLevel + 1)
				{
					return nSector;
				}
			}

			return nNext;

		case EVOMON_MEMORIZE_MODE_ARBITRARY:
		{
			int nValue = lpEvoMonObj->m_wEvoMonLevel + 1;

			if (nMemorizedEvoMonLevel >= 30 && lpEvoMonObj->m_btEvoMonStigma != EVOMON_STIGMA_ARBITRARY_TYPE_LEVEL_INFO && lpEvoMonObj->m_wEvoMonLevel < 69)
			{
				nValue = lpEvoMonObj->m_wEvoMonLevel + 4;
			}

			return (nValue > MAX_EVOMON_LEVEL) ? MAX_EVOMON_LEVEL : nValue;
		}
	}

	return -1;
}

// dump CEvoMonEvolutionCalculatorEvt0/1/2Type::vfunc1
bool CEvolutionMonsterRenewal::IsEvoMonLevelUp(LPOBJ lpMonsterObj, bool bFailLevelUp, WORD wEvoMonLevel, bool bUseOnlyGMMng)
{
	if (bFailLevelUp == true)
	{
		return false;
	}

	if (wEvoMonLevel <= 0 || wEvoMonLevel > MAX_EVOMON_LEVEL)
	{
		g_Log.Add("[EvoMonRenewal][Error] IsEvoMonLevelUp, Invalid EvoMon level value.(%d)(%d)(%d)", lpMonsterObj->m_Index, lpMonsterObj->Class, wEvoMonLevel);
		return false;
	}

	EVOMON_BASE_INFO * lpInfo = this->GetEvolutionMonsterBaseInfo(lpMonsterObj->Class);

	if (lpInfo == NULL)
	{
		g_Log.Add("[EvoMonRenewal][Error] IsEvoMonLevelUp, Not found EvoMon base info.(%d)(%d)", lpMonsterObj->m_Index, lpMonsterObj->Class);
		return false;
	}

	if (bUseOnlyGMMng == true)
	{
		return true;
	}

	int nLevelUpProb = 0;

	if (this->m_nEvoMonEventType == EVOMON_EVENT_TYPE_CARD)
	{
		nLevelUpProb = (int)(((25500 * lpInfo->nLevelUpProb) / sqrt((double)(wEvoMonLevel - 1 > 0 ? wEvoMonLevel - 1 : 1)) * (lpInfo->fProbability * 100.0)) / 10000);

		if (nLevelUpProb <= 50)
		{
			nLevelUpProb = 50;
		}
	}
	else
	{
		float fProbability = lpInfo->fProbability;

		if (this->m_nEvoMonEventType == EVOMON_EVENT_TYPE_GREMORY2)
		{
			fProbability = (wEvoMonLevel < 70 && wEvoMonLevel - lpMonsterObj->m_wEvoMonLevel <= 1) ? 0.64f : 0.30f;

			if (lpMonsterObj->m_btEvoMonStigma == EVOMON_STIGMA_ARBITRARY_TYPE_LEVEL_INFO)
			{
				fProbability = 0.64f;
			}
		}

		nLevelUpProb = 10 * (int)(((100 * lpInfo->nLevelUpProb) - wEvoMonLevel * (fProbability * 100.0)) / 10);
	}

	return rand() % 10000 < nLevelUpProb;
}

// dump CEvoMonEvolutionCalculatorEvt0/1Type::vfunc2: ChangeSpecPro, from level 31 for EventType 0
bool CEvolutionMonsterRenewal::IsSpecialEvoMonLevelUp(LPOBJ lpMonsterObj, bool bUseOnlyGMMng)
{
	if (this->m_nEvoMonEventType == EVOMON_EVENT_TYPE_CARD ? lpMonsterObj->m_wEvoMonLevel < 31 : lpMonsterObj->m_wEvoMonLevel < 1)
	{
		return false;
	}

	if (bUseOnlyGMMng == true)
	{
		return true;
	}

	EVOMON_BASE_INFO * lpInfo = this->GetEvolutionMonsterBaseInfo(lpMonsterObj->Class);

	return lpInfo != NULL && rand() % 10000 < lpInfo->nSpecialProb;
}

void CEvolutionMonsterRenewal::SetRewardUserState(LPOBJ lpUser, LPOBJ lpMonsterObj, int nRewardValue, int nRewardEvoMonLevel)
{
	if (lpUser->m_btEvoMonRewardState != EVOMON_USER_STATE_NONE)
	{
		g_Log.Add("[EvoMonRenewal][%s][%s] [CHECK_REWARD], Another rewarding state.(%d)", lpUser->AccountID, lpUser->Name, lpUser->m_btEvoMonRewardState);
		return;
	}

	if (EvoMonIsPlaying(lpUser->m_Index) == false || lpMonsterObj->MapNumber != lpUser->MapNumber)
	{
		return;
	}

	if (gObjCalDistance(lpMonsterObj, lpUser) >= 10)
	{
		lpUser->m_btEvoMonRewardState = EVOMON_USER_STATE_EVOLING;
		g_Log.Add("[EvoMonRenewal][%s][%s] [CHECK_REWARD], fail distance check.(%d)(%d)", lpUser->AccountID, lpUser->Name, lpMonsterObj->m_Index, lpMonsterObj->Class);
		return;
	}

	if (lpUser->Live == FALSE)
	{
		lpUser->m_btEvoMonRewardState = EVOMON_USER_STATE_EVOLING;
		g_Log.Add("[EvoMonRenewal][%s][%s] [CHECK_REWARD], user die state.", lpUser->AccountID, lpUser->Name);
		return;
	}

	lpUser->m_btEvoMonRewardState = nRewardValue;
	lpUser->m_wEvoMonLevel = nRewardEvoMonLevel;
	g_Log.Add("[EvoMonRenewal][%s][%s] [CHECK_REWARD], Will be reward.(RewardLevel:%d)", lpUser->AccountID, lpUser->Name, nRewardEvoMonLevel);
}

// dump CEvoMonRewardUserSelectorEvt0/1Type: the auth user and his party near the EvoMon get a reward box state
void CEvolutionMonsterRenewal::SetEvoMonRewardUser(LPOBJ lpAuthUser, LPOBJ lpMonsterObj, bool bIsSpecialEvoMon, int nRewardEvoMonLevel, bool bSuccessEvoMonLevelUp)
{
	if (nRewardEvoMonLevel <= 0 || nRewardEvoMonLevel > MAX_EVOMON_LEVEL)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] [CHECK_REWARD], Reward EvoMon level value is invalid. (%d)", lpAuthUser->AccountID, lpAuthUser->Name, nRewardEvoMonLevel);
		return;
	}

	int nRewardValue = EVOMON_USER_STATE_1LV;

	if ((lpMonsterObj->m_Attribute == EVOMON_ATTRIBUTE_SUMMON && nRewardEvoMonLevel > 1) ||
		(lpMonsterObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD && nRewardEvoMonLevel > this->GetEvolutionMonsterBaseLevel(lpMonsterObj, lpMonsterObj->MapNumber)))
	{
		nRewardValue = EVOMON_USER_STATE_REWARD;
	}

	if (bIsSpecialEvoMon == true)
	{
		nRewardValue = EVOMON_USER_STATE_REWARD;
		nRewardEvoMonLevel = MAX_EVOMON_LEVEL;
	}

	if (this->m_nEvoMonEventType != EVOMON_EVENT_TYPE_CARD && bIsSpecialEvoMon == false)	// Gremory types: only the auth user, nothing while it awakens
	{
		if (bSuccessEvoMonLevelUp == true)
		{
			lpAuthUser->m_btEvoMonRewardState = EVOMON_USER_STATE_EVOLING;
		}
		else
		{
			this->SetRewardUserState(lpAuthUser, lpMonsterObj, nRewardValue, nRewardEvoMonLevel);
		}

		return;
	}

	this->SetRewardUserState(lpAuthUser, lpMonsterObj, nRewardValue, nRewardEvoMonLevel);

	if (lpAuthUser->PartyNumber >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iUser = gParty.m_PartyS[lpAuthUser->PartyNumber].Number[i];

			if (ObjectMaxRange(iUser) == true && iUser != lpAuthUser->m_Index)
			{
				this->SetRewardUserState(&gObj[iUser], lpMonsterObj, nRewardValue, nRewardEvoMonLevel);
			}
		}
	}
}

// C1 55:35 (dump CEvoMonRewardProcessorEvt0Type 1403EE0C9, solo 1403EE56E / party members; 9.5 sent 55:05): the card UI for
// the reward box (EventInvenInfo: there is room in the event inventory)
// S22 IGC.GameServer_R_dump.exe sub_1403EE000/1403EF190 reward strategies, timestamp stores1403EE14C..1403EE59F and1403EF24F..1403EF585.
// Clock/duration storage remains QWORD; configuration products retain signed DWORD arithmetic before extension.
void CEvolutionMonsterRenewal::ProcessUserReward(LPOBJ lpUser, BYTE btEventInvenInfo)
{
	if (EvoMonIsPlaying(lpUser->m_Index) == false)
	{
		return;
	}

	if (lpUser->m_btEvoMonRewardState == EVOMON_USER_STATE_REWARD)
	{
		if (this->m_nEvoMonEventType == EVOMON_EVENT_TYPE_CARD)
		{
			PMSG_EVOMON_REWARD_CARD pMsg{};

			PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x35, sizeof(pMsg));
			pMsg.btEventInvenInfo = btEventInvenInfo;
			lpUser->m_btEvoMonRewardState = EVOMON_USER_STATE_REWARDING;
			IOCP.DataSend(lpUser->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
		}
		else
		{
			lpUser->m_btEvoMonRewardState = EVOMON_USER_STATE_GREMORY_REWARD;
		}

		lpUser->m_dwEvoMonDisappearTime = GetTickCount64();
	}

	if (lpUser->m_btEvoMonRewardState == EVOMON_USER_STATE_1LV)
	{
		lpUser->m_btEvoMonRewardState = EVOMON_USER_STATE_COMPLETE_REWARD;
		lpUser->m_dwEvoMonDisappearTime = GetTickCount64();
	}

	if (lpUser->m_btEvoMonRewardState == EVOMON_USER_STATE_EVOLING)
	{
		lpUser->m_dwEvoMonDisappearTime = GetTickCount64();
	}
}

// dump CEvoMonRewardProcessorEvt0/1Type::vfunc1
void CEvolutionMonsterRenewal::ProcessEvoMonReward(LPOBJ lpAuthUser)
{
	if (EvoMonIsPlaying(lpAuthUser->m_Index) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] RewardProcess, Auth user in not playing user.", lpAuthUser->AccountID, lpAuthUser->Name);
		return;
	}

	CMapItem TempItem;
	TempItem.Convert(ITEMGET(14,248), 0, 0, 0, 0, 0, 0, NULL, 0xFF, 0, 3);

	if (lpAuthUser->PartyNumber >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iUser = gParty.m_PartyS[lpAuthUser->PartyNumber].Number[i];

			if (EvoMonIsPlaying(iUser) == true)
			{
				this->ProcessUserReward(&gObj[iUser], gObjEventInventoryInsertItemTemp(&gObj[iUser], &TempItem) != 0xFF);
			}
		}
	}
	else
	{
		this->ProcessUserReward(lpAuthUser, gObjEventInventoryInsertItemTemp(lpAuthUser, &TempItem) != 0xFF);
	}
}

// dump CEvoMonRewardProcessorEvt1Type::vfunc2: box to the Gremory Case (Use Type 12)
void CEvolutionMonsterRenewal::ProcessGremoryReward(LPOBJ lpObj)
{
	if (lpObj == NULL)	// dump 1403EF5AC
	{
		g_Log.Add("[EvoMonRenewal][Evt1][Error] RewardProcess2, lpObj is NULL.");
		return;
	}

	int nItemNumber = this->GetRewardBoxItemNumber(lpObj);

	if (nItemNumber == -1)
	{
		g_Log.Add("[EvoMonRenewal][Evt1][Error][%s][%s] RewardProcess2, Failed Get Reward box item type.", lpObj->AccountID, lpObj->Name);
		return;
	}

	_stGremoryCaseItem stItem;
	stItem.btStorageType = GC_STORAGE_CHARACTER;
	stItem.btRewardSource = GC_REWARD_EVOMON;
	stItem.wItemID = nItemNumber;
	stItem.btItemDurability = 1;
	g_GremoryCase.GDReqAddItemToGremoryCase(lpObj->m_Index, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVOMON));	// dump 1403EF604 (Use Type 12)

	lpObj->m_btEvoMonRewardState = EVOMON_USER_STATE_COMPLETE_REWARD;
	g_Log.Add("[EvoMonRenewal][Evt1] [REWARD_RESULT] [%s][%s] (ItemType:%d) EvoMon box is rewarded in gremory case.", lpObj->AccountID, lpObj->Name, nItemNumber);
}

// inline in gObjLifeCheck (dump 14067173F / 140672800): the INT64 damage the hit table recorded, added while below the cap
void CEvolutionMonsterRenewal::AddDamageScore(LPOBJ lpObj, INT64 i64Damage)
{
	if (lpObj->m_i64EvoMonDmgScore < EVOMON_MAX_DAMAGE_SCORE)
	{
		lpObj->m_i64EvoMonDmgScore += i64Damage;
	}

	if (lpObj->m_i64EvoMonDmgScore > EVOMON_MAX_DAMAGE_SCORE)
	{
		lpObj->m_i64EvoMonDmgScore = EVOMON_MAX_DAMAGE_SCORE;
	}

	if (this->m_nEvoMonScoreType == EVOMON_SCORE_TYPE_DAMAGE)
	{
		g_ScoreBanner.GCSendScoreUpdateValue(lpObj->m_Index, lpObj->m_i64EvoMonDmgScore, EVOMON_SCORE_TYPE_DAMAGE);
	}
}

bool CEvolutionMonsterRenewal::GetEvoMonScoreValue(LPOBJ lpObj, INT64 & i64ScoreValue)
{
	if (this->m_nEvoMonScoreType == EVOMON_SCORE_TYPE_DAMAGE)
	{
		i64ScoreValue = lpObj->m_i64EvoMonDmgScore;
		return true;
	}

	for (int i = 0; i < MAX_EVOMON_MEMORIZE; i++)
	{
		if (lpObj->m_EvoMonMemorize[i].nMonsterClass == this->m_nEvoMonScoreClass)
		{
			i64ScoreValue = (this->m_nEvoMonScoreType == EVOMON_SCORE_TYPE_MAX_LEVEL) ? lpObj->m_EvoMonMemorize[i].wMonsterLevel : lpObj->m_EvoMonMemorize[i].nKillCount;
			return true;
		}
	}

	return false;
}

void CEvolutionMonsterRenewal::SendScore(LPOBJ lpObj)
{
	INT64 i64Score = 0;

	if (this->GetEvoMonScoreValue(lpObj, i64Score) == true)
	{
		g_ScoreBanner.GCSendScoreUpdateValue(lpObj->m_Index, i64Score, this->m_nEvoMonScoreType);
	}
}

// dump 1403F3170: the kill of the EvoMon with the authority user and each connected member of his party with the EvoMon he
// has the authority of (-1 / 0xFFFF / 0xFF when none)
void CEvolutionMonsterRenewal::LogEvolutionMonsterKill(LPOBJ lpAuthUser, LPOBJ lpMonObj)
{
	bool bAuthUser = lpAuthUser != NULL && gObjIsConnected(lpAuthUser) == TRUE;
	const char * szAccountID = bAuthUser == true ? lpAuthUser->AccountID : "";
	const char * szName = bAuthUser == true ? lpAuthUser->Name : "";
	int iPartyNumber = bAuthUser == true ? lpAuthUser->PartyNumber : -1;

	g_Log.Add("[EvoMonRenewal][KILL_LOG] [AuthUser][%s][%s](%d:%d:%d)(PartyNum:%d) - EvoMon(%d:%d:%d)(%d:%d:%d)(%s)", szAccountID, szName,
		bAuthUser == true ? lpAuthUser->MapNumber : 0xFF, bAuthUser == true ? (BYTE)lpAuthUser->X : 0xFF, bAuthUser == true ? (BYTE)lpAuthUser->Y : 0xFF, iPartyNumber,
		lpMonObj->m_Index, lpMonObj->Class, lpMonObj->m_wEvoMonLevel, lpMonObj->MapNumber, lpMonObj->X, lpMonObj->Y, lpMonObj->m_szEvoMonAuthUserName);

	if (iPartyNumber < 0)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = gParty.m_PartyS[iPartyNumber].Number[i];

		if (iMember == lpAuthUser->m_Index || ObjectMaxRange(iMember) == false || gObjIsConnected(&gObj[iMember]) == FALSE)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];
		LPOBJ lpMemberMon = NULL;

		if (ObjectMaxRange(lpMember->m_nEvoMonAuthIndex) == true)
		{
			LPOBJ lpMon = &gObj[lpMember->m_nEvoMonAuthIndex];

			if (lpMon->m_nEvoMonAuthUserDBNum == lpMember->DBNumber && strcmp(lpMon->m_szEvoMonAuthUserName, lpMember->Name) == 0)
			{
				lpMemberMon = lpMon;
			}
		}

		g_Log.Add("[EvoMonRenewal][KILL_LOG] [AuthUser][%s][%s] [PartyUser][%s][%s](%d:%d:%d)(PartyNum:%d) - EvoMon(%d:%d:%d)(%d:%d:%d)(%s)", szAccountID, szName,
			lpMember->AccountID, lpMember->Name, lpMember->MapNumber, lpMember->X, lpMember->Y, lpMember->PartyNumber,
			lpMemberMon != NULL ? lpMemberMon->m_Index : -1, lpMemberMon != NULL ? lpMemberMon->Class : -1, lpMemberMon != NULL ? lpMemberMon->m_wEvoMonLevel : 0,
			lpMemberMon != NULL ? lpMemberMon->MapNumber : 0xFFFF, lpMemberMon != NULL ? (BYTE)lpMemberMon->X : 0xFF, lpMemberMon != NULL ? (BYTE)lpMemberMon->Y : 0xFF,
			lpMemberMon != NULL ? lpMemberMon->m_szEvoMonAuthUserName : "");
	}
}

// the EvoMon died: memorize the level, try to awaken it (or the golden one) and set the rewards (dump 1403F3E30)
// S22 IGC.GameServer_R_dump.exe sub_1403F3E30, signed-DWORD delays1403F4606/1403F4680 and clock1403F4723.
// Clock/duration storage remains QWORD; configuration products retain signed DWORD arithmetic before extension.
int CEvolutionMonsterRenewal::SetEvolutionMonsterKillByUser(LPOBJ lpObj, LPOBJ lpMonObj, bool bUseOnlyGMMng)
{
	bool bIsSpecialEvoMon = false;
	bool bFailLevelUp = false;
	bool bFindNormalEvoMon = false;
	bool bSuccessEvoMonLevelUp = false;
	bool bSuccessSpecialEvoMonLevelUp = false;
	bool bIsRenewalLevelInfo = false;
	int nIsLevelUpConditionState = 1;
	int nEvoMonLevelUpValue = 0;
	LPOBJ lpAuthUser = this->GetAuthUserObject(lpMonObj);
	int nRewardEvoMonLevel = lpMonObj->m_wEvoMonLevel;

	this->LogEvolutionMonsterKill(lpAuthUser, lpMonObj);

	if (this->IsSpecialEvolutionMonster(lpMonObj->Class) == true) // back to the normal EvoMon it came from
	{
		bIsSpecialEvoMon = true;

		if (ObjectMaxRange(lpMonObj->m_nEvoMonSpecialMonsterIndex) == true)
		{
			LPOBJ lpSpecialEvoMon = lpMonObj;
			lpMonObj = &gObj[lpSpecialEvoMon->m_nEvoMonSpecialMonsterIndex];
			bFindNormalEvoMon = true;

			this->ClearEvolutionMonsterAuthInfo(lpMonObj);
			this->ClearEvolutionMonsterStateInfo(lpMonObj);

			lpMonObj->m_btEvoMonState = EVOMON_STATE_INFIELD;
			lpMonObj->m_wEvoMonLevel = lpSpecialEvoMon->m_wEvoMonLevel;
			lpMonObj->X = lpSpecialEvoMon->X;
			lpMonObj->Y = lpSpecialEvoMon->Y;
			lpMonObj->TX = lpSpecialEvoMon->X;
			lpMonObj->TY = lpSpecialEvoMon->Y;
			lpMonObj->m_OldX = lpSpecialEvoMon->X;
			lpMonObj->m_OldY = lpSpecialEvoMon->Y;
			lpMonObj->StartX = lpSpecialEvoMon->X;
			lpMonObj->StartY = lpSpecialEvoMon->Y;
			lpMonObj->MapNumber = lpSpecialEvoMon->MapNumber;
			lpMonObj->PathStartEnd = 0;
			lpMonObj->m_nEvoMonAuthIndex = lpSpecialEvoMon->m_nEvoMonAuthIndex;
			lpMonObj->m_nEvoMonAuthUserDBNum = lpSpecialEvoMon->m_nEvoMonAuthUserDBNum;
			memcpy(lpMonObj->m_szEvoMonAuthUserName, lpSpecialEvoMon->m_szEvoMonAuthUserName, sizeof(lpMonObj->m_szEvoMonAuthUserName));
			lpMonObj->m_btEvoMonStigma = lpSpecialEvoMon->m_btEvoMonStigma;

			if (lpAuthUser != NULL)
			{
				lpAuthUser->m_nEvoMonAuthIndex = lpMonObj->m_Index;
			}

			lpSpecialEvoMon->m_btEvoMonState = EVOMON_STATE_KILLED;
			lpSpecialEvoMon->m_Attribute = EVOMON_ATTRIBUTE_EFFECT;
			this->ClearEvolutionMonsterAuthInfo(lpSpecialEvoMon);
			this->ClearEvolutionMonsterStateInfo(lpSpecialEvoMon);
			lpSpecialEvoMon->MaxRegenTime = 5000;
		}
		else
		{
			bFailLevelUp = true;
			g_Log.Add("[EvoMonRenewal][Error][%s][%s] Set EvoMon Kill, Not found previous EvoMon. (%d)(%d)(%d)", lpObj->AccountID, lpObj->Name, lpMonObj->m_Index,
					  lpMonObj->Class, lpMonObj->m_wEvoMonLevel);
		}
	}

	if (lpAuthUser != NULL)
	{
		nIsLevelUpConditionState = this->CheckIsLevelUpCondition(lpAuthUser, lpMonObj);
		bool bRewardable = nIsLevelUpConditionState != 1 && nIsLevelUpConditionState != 2 && nIsLevelUpConditionState != 4 && nIsLevelUpConditionState != 5;

		if (bRewardable == true)
		{
			nEvoMonLevelUpValue = this->RenewalEvolutionMonsterMemorizeInfo(lpMonObj, bIsRenewalLevelInfo);
			this->SendScore(lpAuthUser);
		}

		if (lpMonObj->m_btMemorizeEvoMonMode == EVOMON_MEMORIZE_MODE_ARBITRARY && nEvoMonLevelUpValue == 30 && bIsRenewalLevelInfo == true)
		{
			lpMonObj->m_btEvoMonStigma = EVOMON_STIGMA_ARBITRARY_TYPE_LEVEL_INFO;
		}

		if (bIsSpecialEvoMon == true && bFindNormalEvoMon == false)
		{
			bFailLevelUp = true;
		}

		if (nIsLevelUpConditionState == 0 && bFailLevelUp == false)
		{
			nEvoMonLevelUpValue = this->GetEvolutionMonsterLevelUpValue(lpMonObj, nEvoMonLevelUpValue);

			if (nEvoMonLevelUpValue <= 0 || nEvoMonLevelUpValue > MAX_EVOMON_LEVEL)
			{
				bFailLevelUp = true;
			}

			if (this->IsEvoMonLevelUp(lpMonObj, bFailLevelUp, nEvoMonLevelUpValue, bUseOnlyGMMng) == true)
			{
				bSuccessEvoMonLevelUp = true;

				if (this->IsSpecialEvoMonLevelUp(lpMonObj, bUseOnlyGMMng) == true && this->AddSpecialEvolutionMonster(lpMonObj, nEvoMonLevelUpValue) != -1)
				{
					bSuccessSpecialEvoMonLevelUp = true;
				}
			}

			g_Log.Add("[EvoMonRenewal][%s][%s] Set EvoMon kill, level up %s. [Mon(%d)(%d)(%d->%d)](SpecialMon:%d)", lpObj->AccountID, lpObj->Name,
					  bSuccessEvoMonLevelUp ? "success" : "failed", lpMonObj->m_Index, lpMonObj->Class, lpMonObj->m_wEvoMonLevel, nEvoMonLevelUpValue, bSuccessSpecialEvoMonLevelUp);
		}
		else
		{
			g_Log.Add("[EvoMonRenewal][%s][%s] Set EvoMon kill, Failed level up condition check. [Mon(%d)(%d)(%d)](Cond:%d)(IsSpecial:%d)", lpObj->AccountID, lpObj->Name,
					  lpMonObj->m_Index, lpMonObj->Class, lpMonObj->m_wEvoMonLevel, nIsLevelUpConditionState, bIsSpecialEvoMon);
		}

		if (bRewardable == true)
		{
			this->SetEvoMonRewardUser(lpAuthUser, lpMonObj, bIsSpecialEvoMon, nRewardEvoMonLevel, bSuccessEvoMonLevelUp);
			this->ProcessEvoMonReward(lpAuthUser);
		}
	}

	this->AddEvolutionMonsterImaginaryMonster(lpMonObj->MapNumber, lpMonObj->X, lpMonObj->Y, lpMonObj->m_nEvoMonAuthIndex,
											  bSuccessEvoMonLevelUp == true ? EVOMON_STATE_LEVELUP : EVOMON_STATE_KILLED);

	if (bSuccessEvoMonLevelUp == true)
	{
		if (bSuccessSpecialEvoMonLevelUp == false)
		{
			lpMonObj->MaxRegenTime = 1000 * this->m_nLevelUpEvoMonRegenTime;
			lpMonObj->m_btEvoMonState = EVOMON_STATE_LEVELUP;
		}
	}
	else
	{
		lpMonObj->m_btEvoMonState = EVOMON_STATE_KILLED;
	}

	if (lpMonObj->m_btEvoMonState == EVOMON_STATE_LEVELUP)
	{
		lpMonObj->m_wEvoMonLevel = nEvoMonLevelUpValue;
	}
	else if (lpMonObj->m_btEvoMonState == EVOMON_STATE_KILLED)
	{
		if (lpMonObj->m_Attribute == EVOMON_ATTRIBUTE_FIELD)
		{
			LPMONSTER_ATTRIBUTE lpMAttr = gMAttr.GetAttr(lpMonObj->Class);

			lpMonObj->m_wEvoMonLevel = this->GetEvolutionMonsterBaseLevel(lpMonObj, lpMonObj->MapNumber);
			lpMonObj->MaxRegenTime = (lpMAttr == NULL) ? 3600000 : 1000 * lpMAttr->m_RegenTime;
		}
		else if (lpMonObj->m_Attribute == EVOMON_ATTRIBUTE_SUMMON)
		{
			lpMonObj->m_wEvoMonLevel = 1;
			lpMonObj->m_Attribute = EVOMON_ATTRIBUTE_EFFECT;
			lpMonObj->MaxRegenTime = 5000;
		}

		this->ClearEvolutionMonsterAuthInfo(lpMonObj);

		if (lpAuthUser != NULL)
		{
			this->ClearEvolutionMonsterAuthInfo(lpAuthUser);
		}

		lpMonObj->m_btEvoMonStigma = EVOMON_STIGMA_NONE;
	}

	if (lpMonObj->m_wEvoMonLevel == 0)
	{
		lpMonObj->m_wEvoMonLevel = 1;
	}

	this->SetEvolutionMonsterInfoToLevel(lpMonObj, lpMonObj->m_wEvoMonLevel);

	lpMonObj->Live = FALSE;
	lpMonObj->DieRegen = TRUE;
	lpMonObj->m_State = 4;
	lpMonObj->RegenTime = GetTickCount64();
	lpMonObj->PathCount = 0;
	return 0;
}

// reward box by the level of the killed EvoMon: column level/10 of RewardProbX
int CEvolutionMonsterRenewal::GetRewardBoxItemNumber(LPOBJ lpObj)
{
	if (lpObj->m_wEvoMonLevel <= 0 || lpObj->m_wEvoMonLevel > MAX_EVOMON_LEVEL)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] GetRewardBoxItemNumber, reward level value is invalid.(%d)", lpObj->AccountID, lpObj->Name, lpObj->m_wEvoMonLevel);
		return -1;
	}

	int pIndex = lpObj->m_wEvoMonLevel / 10;
	int nRandValue = rand() % 10000 + 1;
	int nAccumulatedProb = 0;

	if (pIndex >= MAX_EVOMON_REWARD_PROBABILITY)
	{
		pIndex = MAX_EVOMON_REWARD_PROBABILITY - 1;
	}

	for (std::vector<EVOMON_REWARD_INFO>::iterator it = this->m_vecEvoMonRewardInfo.begin(); it != this->m_vecEvoMonRewardInfo.end(); it++)
	{
		nAccumulatedProb += it->nRewardProb[pIndex];

		if (nRandValue <= nAccumulatedProb)
		{
			return it->iItemNum;
		}
	}

	g_Log.Add("[EvoMonRenewal][Error][%s][%s] GetRewardBoxItemNumber, can not find reward box item number.", lpObj->AccountID, lpObj->Name);
	return -1;
}

int CEvolutionMonsterRenewal::GetRewardBoxItemIndexData(int iItemNum)
{
	for (std::vector<EVOMON_REWARD_INFO>::iterator it = this->m_vecEvoMonRewardInfo.begin(); it != this->m_vecEvoMonRewardInfo.end(); it++)
	{
		if (it->iItemNum == iItemNum)
		{
			return it->nIndex;
		}
	}

	g_Log.Add("[EvoMonRenewal] Get Reward Box Item Num Error (%d)[Type:%d, Index:%d]", iItemNum, iItemNum >> 9, iItemNum & 0x1FF);
	return -1;
}

// the card was chosen (0xFE: the user died while choosing): box created in the event inventory (map 212)
void CEvolutionMonsterRenewal::SelectRewardBoxItem(LPOBJ lpObj, BYTE btSelectIndex)
{
	if (lpObj == NULL)	// dump 1403F4884
	{
		g_Log.Add("[EvoMonRenewal][Error] SelectRewardBoxItem, lpObj is NULL.");
		return;
	}

	if (lpObj->m_wEvoMonLevel > MAX_EVOMON_LEVEL || lpObj->m_wEvoMonLevel <= 0)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] SelectRewardBoxItem, reward level value is invalid.(%d)", lpObj->AccountID, lpObj->Name, lpObj->m_wEvoMonLevel);
		lpObj->m_wEvoMonLevel = 0;
	}

	if (lpObj->m_btEvoMonRewardState != EVOMON_USER_STATE_REWARDING)
	{
		g_Log.Add("[EvoMonRenewal][%s][%s] SelectRewardBoxItem, user state is not rewarding state.(%d)", lpObj->AccountID, lpObj->Name, lpObj->m_btEvoMonRewardState);
		return;
	}

	lpObj->m_btEvoMonRewardState = EVOMON_USER_STATE_COMPLETE_REWARD;

	int nType = this->GetRewardBoxItemNumber(lpObj);

	if (nType == -1)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] SelectRewardBoxItem, fail Getting box item number.", lpObj->AccountID, lpObj->Name);
		return;
	}

	lpObj->m_btRewardSelectIndex = btSelectIndex;
	ItemSerialCreateSend(lpObj->m_Index, ITEMCREATE_EVOMON_REWARD, 0, 0, nType, 0, 0, 0, 0, 0, -1, 0, 0, 0, NULL, 0);
	g_Log.Add("[EvoMonRenewal][%s][%s] SerialCreateSend OK (%d)(RewardState:%d)(ItemNum:%d)(EvoMonLv:%d)", lpObj->AccountID, lpObj->Name, lpObj->m_Index,
		lpObj->m_btEvoMonRewardState, nType, lpObj->m_wEvoMonLevel);
}

// C1 55:3B: level of the reward and index of the box
void CEvolutionMonsterRenewal::RewardBoxCreated(int aIndex, CItem & Item)
{
	LPOBJ lpObj = &gObj[aIndex];
	BYTE btPos = gObjEventInventoryInsertItem(aIndex, Item);

	if (btPos == 0xFF)
	{
		g_Log.Add("[EventInven][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", Item.m_Type >> 9, Item.m_Type & 0x1FF, Item.m_Level,
			Item.m_Number, lpObj->AccountID, lpObj->Name);
		g_Log.Add("[EvoMonRenewal][REWARD_RESULT] [%s][%s] (%d:%d:%d)(SelectIndex:%d)(%s)(Result:%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y,
			lpObj->m_btRewardSelectIndex, Item.GetName(), 101);
		return;
	}

	GSProtocol.GCEventInvenItemOneSend(aIndex, btPos, 0x47);	// dump 1403BDFBA: C3:47 (140612CC0), not the C3:44 of the other event inventory items

	int nItemIndex = this->GetRewardBoxItemIndexData(Item.m_Type);

	if (nItemIndex == -1)
	{
		g_Log.Add("[EvMon] GetRewardBox Item Return Value Error(%d)", -1);
		return;
	}

	PMSG_EVOMON_REWARD_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x3B, sizeof(pMsg));
	pMsg.btLevel = (BYTE)lpObj->m_wEvoMonLevel;
	pMsg.btItemIndex = nItemIndex;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	// dump 1403BE060: the event inventory insert log after the answer
	g_Log.Add("[EventInven][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", Item.m_Type >> 9, Item.m_Type & 0x1FF, Item.m_Level,
		Item.m_Number, lpObj->AccountID, lpObj->Name);
	this->MakeMsgEvolutionMonster(8, lpObj, &Item, NULL);
	g_Log.Add("[EvoMonRenewal][REWARD_RESULT] [%s][%s] (%d:%d:%d)(SelectIndex:%d)(%s)(Result:%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y,
		lpObj->m_btRewardSelectIndex, Item.GetName(), 1);
}

// not in safe zones, event maps, castle/crywolf/kalima/boss maps or special servers (dump 1403F4A90)
bool CEvolutionMonsterRenewal::CheckAvailableUsingSummonBookRegion(LPOBJ lpObj)
{
	if ((MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) == 1)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,566), lpObj->m_Index, 1);
		return false;
	}

	int iMap = lpObj->MapNumber;

	if (BC_MAP_RANGE(iMap) || CC_MAP_RANGE(iMap) || DS_MAP_RANGE(iMap) || IT_MAP_RANGE(iMap) || ITL_MAP_RANGE(iMap) || DG_MAP_RANGE(iMap) || IMPERIAL_MAP_RANGE(iMap) ||
		KALIMA_MAP_RANGE(iMap))
	{
		return false;
	}

	if (iMap == MAP_INDEX_CHAOSCASTLE_SURVIVAL || iMap == MAP_INDEX_HATCHERY || iMap == MAP_INDEX_ICARUS || iMap == MAP_INDEX_ARCA_WAR || iMap == MAP_INDEX_DEBENTER_ARCA_WAR ||
		iMap == MAP_INDEX_BARRACKS || iMap == MAP_INDEX_REFUGEE || iMap == MAP_INDEX_VULCAN || iMap == MAP_INDEX_DEVILSQUARE_FINAL || iMap == MAP_INDEX_CASTLESIEGE ||
		iMap == MAP_INDEX_CASTLEHUNTZONE || iMap == MAP_INDEX_CRYWOLF_FIRSTZONE || iMap == MAP_INDEX_CRYWOLF_SECONDZONE || iMap == MAP_INDEX_KANTURU_BOSS)
	{
		return false;
	}

	int iType = g_ConfigRead.server.GetServerType();

	return iType != SERVER_ARCA && iType != SERVER_MARKET && iType != SERVER_BATTLECORE && iType != SERVER_CASTLE;
}

// C1 55:32: 1 already have one (with its place and minutes left), 2 rewarding, 3 party member has one, 4 not here
// S22 IGC.GameServer_R_dump.exe sub_1403F4FB0, remaining QWORD deadline1403F50BA..1403F510F and DWORD packet result.
// Clock/duration storage remains QWORD; configuration products retain signed DWORD arithmetic before extension.
bool CEvolutionMonsterRenewal::UseEvoMonSummonBook(LPOBJ lpObj, int nMonsterClass)
{
	PMSG_EVOMON_SUMMON_BOOK pMsg{};

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x32, sizeof(pMsg));
	pMsg.wMapNumber = 255;
	pMsg.btX = 0xFF;
	pMsg.btY = 0xFF;

	if (this->m_bEnable == false || this->CheckAvailableUsingSummonBookRegion(lpObj) == false)
	{
		pMsg.btResult = 4;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
		return false;
	}

	if (this->IsEvolutionMonster(nMonsterClass) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error][%s][%s] UseEvoMonSummonBook, Is not EvoMon class. (%d)", lpObj->AccountID, lpObj->Name, nMonsterClass);
		return false;
	}

	if (lpObj->m_btEvoMonRewardState > EVOMON_USER_STATE_NONE)
	{
		pMsg.btResult = 2;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
		return false;
	}

	if (ObjectMaxRange(lpObj->m_nEvoMonAuthIndex) == true)
	{
		LPOBJ lpMonObj = &gObj[lpObj->m_nEvoMonAuthIndex];

		pMsg.btResult = 1;
		pMsg.wMapNumber = lpMonObj->MapNumber;
		pMsg.btX = (BYTE)lpMonObj->X;
		pMsg.btY = (BYTE)lpMonObj->Y;
		pMsg.dwRemainMinTime = (DWORD)((lpMonObj->m_dwEvoMonDisappearTime - (GetTickCount64() - lpMonObj->RegenTime)) / 1000 / 60);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
		return false;
	}

	if (lpObj->PartyNumber >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iUser = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (EvoMonIsPlaying(iUser) == false || iUser == lpObj->m_Index)
			{
				continue;
			}

			LPOBJ lpMember = &gObj[iUser];

			if (lpMember->MapNumber != lpObj->MapNumber)
			{
				continue;
			}

			if (ObjectMaxRange(lpMember->m_nEvoMonAuthIndex) == true || lpMember->m_btEvoMonRewardState > EVOMON_USER_STATE_NONE)
			{
				pMsg.btResult = 3;
				IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
				return false;
			}
		}
	}

	return this->AddSummonEvolutionMonster(lpObj, nMonsterClass, 1, false);
}

void CEvolutionMonsterRenewal::CGReqSelectRewardBox(LPBYTE aRecv, int aIndex)
{
	if (EvoMonIsPlaying(aIndex) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error] GCReqSelectRewardBox, return %s %d", __FILE__, __LINE__);
		return;
	}

	this->SelectRewardBoxItem(&gObj[aIndex], ((PMSG_REQ_EVOMON_SELECT_REWARD *)aRecv)->btSelectIndex);
}

void CEvolutionMonsterRenewal::CGReqCloseRewardBox(int aIndex)
{
	if (EvoMonIsPlaying(aIndex) == false)
	{
		g_Log.Add("[EvoMonRenewal][Error] GCReqSelectRewardBox, return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_btEvoMonRewardState != EVOMON_USER_STATE_REWARDING)
	{
		return;
	}

	lpObj->m_btEvoMonRewardState = EVOMON_USER_STATE_COMPLETE_REWARD;
	GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,674), aIndex, 1);
	g_Log.Add("[EvoMonRenewal][%s][%s] Recv request close reward UI.", lpObj->AccountID, lpObj->Name);
	g_Log.Add("[EvoMonRenewal][REWARD_RESULT][%s][%s] (%d:%d:%d)(Result:%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->X, lpObj->Y, 102);
}

void CEvolutionMonsterRenewal::GDReqEvolutionMonsterInfo(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	SDHP_REQ_EVOMON_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x3E, 0x01, sizeof(pMsg));
	pMsg.iUserIndex = aIndex;
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.CharName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CEvolutionMonsterRenewal::DGAnsEvolutionMonsterInfo(LPBYTE aRecv)
{
	SDHP_ANS_EVOMON_INFO * lpMsg = (SDHP_ANS_EVOMON_INFO *)aRecv;

	if (ObjectMaxRange(lpMsg->iUserIndex) == false || gObj[lpMsg->iUserIndex].Type != OBJ_USER)
	{
		g_Log.Add("[EvoMonRenewal][Error] DGAnsEvolutionMonsterInfo, Invalid Index(%d)", lpMsg->iUserIndex);
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	for (int i = 0; i < MAX_EVOMON_MEMORIZE; i++)
	{
		lpObj->m_EvoMonMemorize[i].nMonsterClass = lpMsg->Memorize[i].MonsterIndex;
		lpObj->m_EvoMonMemorize[i].wMonsterLevel = lpMsg->Memorize[i].MonsterLevel;
		lpObj->m_EvoMonMemorize[i].nKillCount = lpMsg->Memorize[i].KillCount;
	}

	lpObj->m_i64EvoMonDmgScore = lpMsg->DamageScore;
	lpObj->m_bEvoMonDataLoad = true;

	g_Log.Add("[EvoMonRenewal][LOGIN_SNAPSHOT][%s][%s](%d:%d:%d)(%d:%d:%d)(%d:%d:%d)(%d:%d:%d)(%d:%d:%d)(%I64d)", lpObj->AccountID, lpObj->Name,
		lpMsg->Memorize[0].MonsterIndex, lpMsg->Memorize[0].MonsterLevel, lpMsg->Memorize[0].KillCount, lpMsg->Memorize[1].MonsterIndex, lpMsg->Memorize[1].MonsterLevel,
		lpMsg->Memorize[1].KillCount, lpMsg->Memorize[2].MonsterIndex, lpMsg->Memorize[2].MonsterLevel, lpMsg->Memorize[2].KillCount, lpMsg->Memorize[3].MonsterIndex,
		lpMsg->Memorize[3].MonsterLevel, lpMsg->Memorize[3].KillCount, lpMsg->Memorize[4].MonsterIndex, lpMsg->Memorize[4].MonsterLevel, lpMsg->Memorize[4].KillCount,
		lpMsg->DamageScore);

	this->SendScore(lpObj);
}

void CEvolutionMonsterRenewal::GDReqEvolutionMonsterInfoSave(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_bEvoMonDataLoad == false)
	{
		return;
	}

	SDHP_REQ_EVOMON_INFO_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x3E, 0x02, sizeof(pMsg));
	pMsg.iUserIndex = aIndex;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.CharName, lpObj->Name, MAX_ACCOUNT_LEN);

	pMsg.MonsterIndex1 = lpObj->m_EvoMonMemorize[0].nMonsterClass;
	pMsg.MonsterLevel1 = lpObj->m_EvoMonMemorize[0].wMonsterLevel;
	pMsg.KillCount1 = lpObj->m_EvoMonMemorize[0].nKillCount;

	for (int i = 1; i < MAX_EVOMON_MEMORIZE; i++)
	{
		pMsg.Memorize[i - 1].MonsterIndex = lpObj->m_EvoMonMemorize[i].nMonsterClass;
		pMsg.Memorize[i - 1].MonsterLevel = lpObj->m_EvoMonMemorize[i].wMonsterLevel;
		pMsg.Memorize[i - 1].KillCount = lpObj->m_EvoMonMemorize[i].nKillCount;
	}

	pMsg.DamageScore = lpObj->m_i64EvoMonDmgScore;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

bool CEvolutionMonsterRenewal::IsCallMonViewport(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_MONSTER || this->IsAnyEvolutionMonster(lpObj->Class) == false)
	{
		return false;
	}

	if (lpObj->m_wEvoMonLevel <= this->GetEvolutionMonsterBaseLevel(lpObj, lpObj->MapNumber))
	{
		return false;
	}

	return lpObj->m_szEvoMonAuthUserName[0] != 0;
}
