//////////////////////////////////////////////////////////////////////
// BuffOverride.cpp
#include "stdafx.h"
#include "BuffOverride.h"
#include "user.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "TLog.h"
#include "pugixml.hpp"

CBuffOverride g_BuffOverride;

CBuffOverride::CBuffOverride()	// dump 14030BAC0
{
	this->m_bEnable = false;
	this->m_iDamageDecCap = 0;
	this->m_iPercDecByReset = 0;
	this->m_iResetCap = 0;
}

CBuffOverride::~CBuffOverride()
{
}

// dump 14030BB80: a file that does not load turns the system off without a message
void CBuffOverride::Load(char * szFileName)
{
	this->m_mapBuff.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		this->m_bEnable = false;
		return;
	}

	pugi::xml_node main = file.child("BuffOverride");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iDamageDecCap = main.attribute("DamageDecCap").as_int(0);
	this->m_iPercDecByReset = main.attribute("PercDecByReset").as_int(0);
	this->m_iResetCap = main.attribute("ResetCap").as_int(0);

	for (pugi::xml_node buff = main.child("Buff"); buff; buff = buff.next_sibling())
	{
		BUFF_OVERRIDE_INFO Info;

		Info.iIndex = buff.attribute("Index").as_int(0);
		Info.iEffectType1 = buff.attribute("EffectType1").as_int(0);
		Info.iEffectType2 = buff.attribute("EffectType2").as_int(0);
		Info.bApplyOnReset = buff.attribute("ApplyOnReset").as_bool(false);
		Info.strMessage1 = buff.attribute("Message1").as_string("");
		Info.strMessage2 = buff.attribute("Message2").as_string("");

		for (pugi::xml_node range = buff.child("Range"); range; range = range.next_sibling())
		{
			BUFF_OVERRIDE_RANGE Range;

			Range.iMinReset = range.attribute("MinReset").as_int(0);
			Range.iMaxReset = range.attribute("MaxReset").as_int(0);
			Range.dMultiplier1 = range.attribute("Multiplier1").as_double(0.0);
			Range.dMultiplier2 = range.attribute("Multiplier2").as_double(0.0);
			Range.iDuration = range.attribute("Duration").as_int(0);
			Info.vtRange.push_back(Range);
		}

		this->m_mapBuff.insert(std::pair<int, BUFF_OVERRIDE_INFO>(Info.iIndex, Info));	// the first Index stays (dump 14030C7C0)
	}

	g_Log.Add("BuffOverride loaded");
}

BUFF_OVERRIDE_INFO * CBuffOverride::GetBuff(int iBuffIndex)
{
	std::map<int, BUFF_OVERRIDE_INFO>::iterator it = this->m_mapBuff.find(iBuffIndex);

	return (it == this->m_mapBuff.end()) ? NULL : &it->second;
}

// the first range of the resets; the dump reads past the end of the vector when none matches, the port skips the buff
BUFF_OVERRIDE_RANGE * CBuffOverride::GetRange(BUFF_OVERRIDE_INFO * lpBuff, int iResets)
{
	for (std::vector<BUFF_OVERRIDE_RANGE>::iterator it = lpBuff->vtRange.begin(); it != lpBuff->vtRange.end(); it++)
	{
		if (iResets >= it->iMinReset && iResets <= it->iMaxReset)
		{
			return &(*it);
		}
	}

	return NULL;
}

// dump 14030C580: every buff with ApplyOnReset
void CBuffOverride::ApplyResetBuffs(LPOBJ lpObj)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	for (std::map<int, BUFF_OVERRIDE_INFO>::iterator it = this->m_mapBuff.begin(); it != this->m_mapBuff.end(); it++)
	{
		if (it->second.bApplyOnReset == true)
		{
			this->ApplyBuff(lpObj, it->second.iIndex);
		}
	}
}

// Message1 with Multiplier1, Message2 with Multiplier2 and the duration in minutes; the user is marked for the damage of CalcDamage
void CBuffOverride::SendBuffMessages(LPOBJ lpObj, BUFF_OVERRIDE_INFO * lpBuff, BUFF_OVERRIDE_RANGE * lpRange, int iDuration)
{
	MsgOutput(lpObj->m_Index, (char *)lpBuff->strMessage1.c_str(), lpRange->dMultiplier1);
	MsgOutput(lpObj->m_Index, (char *)lpBuff->strMessage2.c_str(), lpRange->dMultiplier2);
	MsgOutput(lpObj->m_Index, "Buff duration : %.1f minutes", (double)((float)iDuration / 60.0f));
	lpObj->m_PlayerData->m_bBuffOverride = true;	// PD+72376
}

// dump 14030C1C0: the buff of the reset range with its Duration; the effect values are the multipliers (integer part) only for the
// effect types 253 / 254; a buff that is set is saved as a period buff (E4:01). 253 is defense + value % (EFFECTTYPE_DEFENSE_RATE_UP),
// 254 has no case in the buff effect switches of the dump (they stop at 253)
bool CBuffOverride::ApplyBuff(LPOBJ lpObj, int iBuffIndex)
{
	BUFF_OVERRIDE_INFO * lpBuff = this->GetBuff(iBuffIndex);

	if (lpBuff == NULL)
	{
		return false;
	}

	BUFF_OVERRIDE_RANGE * lpRange = this->GetRange(lpBuff, lpObj->m_PlayerData->m_iResets);

	if (lpRange == NULL)
	{
		return false;
	}

	_tagPeriodBuffEffectInfo PeriBuff;

	memset(&PeriBuff, 0, sizeof(PeriBuff));
	PeriBuff.wBuffIndex = iBuffIndex;
	PeriBuff.btEffectType1 = lpBuff->iEffectType1;
	PeriBuff.wEffectValue1 = (lpBuff->iEffectType1 == 253 || lpBuff->iEffectType1 == 254) ? (WORD)(int)lpRange->dMultiplier1 : 0;
	PeriBuff.btEffectType2 = lpBuff->iEffectType2;
	PeriBuff.wEffectValue2 = (lpBuff->iEffectType2 == 253 || lpBuff->iEffectType2 == 254) ? (WORD)(int)lpRange->dMultiplier2 : 0;
	PeriBuff.dwDuration = lpRange->iDuration;

	if (gObjAddPeriodBuffEffect(lpObj, &PeriBuff, lpRange->iDuration) == true)
	{
		_tagPeriodBuffInfo BuffInfo;

		memset(&BuffInfo, 0, sizeof(BuffInfo));
		BuffInfo.wBuffIndex = iBuffIndex;
		BuffInfo.btEffectType1 = lpBuff->iEffectType1;
		BuffInfo.btEffectType2 = lpBuff->iEffectType2;
		BuffInfo.lDuration = lpRange->iDuration;
		g_BuffEffect.RequestPeriodBuffInsert(lpObj, &BuffInfo);
	}

	this->SendBuffMessages(lpObj, lpBuff, lpRange, lpRange->iDuration);
	return true;
}

// dump 14030C3A0: a period buff of the DataServer that is not in the period buff list comes back with the time left (or the one
// of the buff on the character, dump 14030B8C0), not saved again
void CBuffOverride::RestoreBuff(LPOBJ lpObj, int iBuffIndex, int iDuration)
{
	BUFF_OVERRIDE_INFO * lpBuff = this->GetBuff(iBuffIndex);

	if (lpBuff == NULL)
	{
		return;
	}

	BUFF_OVERRIDE_RANGE * lpRange = this->GetRange(lpBuff, lpObj->m_PlayerData->m_iResets);

	if (lpRange == NULL)
	{
		return;
	}

	// S22 IGC.GameServer_R_dump.exe sub_14030B8C0: only a playing character (Connected >= 3) is searched; it walks
	// m_BuffEffectCount + 1 entries (max 48) and gives the time of the first one with that buff, 0 otherwise
	if (iDuration == 0 && lpObj->Connected >= PLAYER_PLAYING)
	{
		for (int i = 0; i < MAX_BUFFEFFECT && i <= lpObj->m_BuffEffectCount; i++)
		{
			if (lpObj->m_BuffEffectList[i].BuffIndex == iBuffIndex)
			{
				iDuration = lpObj->m_BuffEffectList[i].EffectDuration;
				break;
			}
		}
	}

	_tagPeriodBuffEffectInfo PeriBuff;

	memset(&PeriBuff, 0, sizeof(PeriBuff));
	PeriBuff.wBuffIndex = iBuffIndex;
	PeriBuff.btEffectType1 = lpBuff->iEffectType1;
	PeriBuff.wEffectValue1 = (lpBuff->iEffectType1 == 253 || lpBuff->iEffectType1 == 254) ? (WORD)(int)lpRange->dMultiplier1 : 0;
	PeriBuff.btEffectType2 = lpBuff->iEffectType2;
	PeriBuff.wEffectValue2 = (lpBuff->iEffectType2 == 253 || lpBuff->iEffectType2 == 254) ? (WORD)(int)lpRange->dMultiplier2 : 0;
	PeriBuff.dwDuration = iDuration;

	gObjAddPeriodBuffEffect(lpObj, &PeriBuff, iDuration);
	this->SendBuffMessages(lpObj, lpBuff, lpRange, iDuration);
}

// dump 140309490: the end of the damage buff ends the mark of the user
void CBuffOverride::OnRemoveBuff(LPOBJ lpObj, int iBuffIndex)
{
	if (iBuffIndex == BUFF_OVERRIDE_DAMAGE_BUFF && this->m_bEnable == true && lpObj->Type == OBJ_USER)
	{
		lpObj->m_PlayerData->m_bBuffOverride = false;
	}
}

// dump 14030C630: Multiplier1 (integer part) of the damage buff for the resets
int CBuffOverride::GetDamagePercent(int iResets)
{
	BUFF_OVERRIDE_INFO * lpBuff = this->GetBuff(BUFF_OVERRIDE_DAMAGE_BUFF);

	if (lpBuff == NULL)
	{
		return 0;
	}

	BUFF_OVERRIDE_RANGE * lpRange = this->GetRange(lpBuff, iResets);

	return (lpRange == NULL) ? 0 : (int)lpRange->dMultiplier1;
}

// dump CObjAttack::Attack 14056D20A (normal hit, before primary SD/life, a marked user attacker): against a user with less resets the
// difference of the damage percents is added, against a user with more resets PercDecByReset per reset of difference (the target
// resets up to ResetCap, the percent up to DamageDecCap) is taken (not below 0); against a monster its damage percent is added
// Local extraction of S22 IGC.GameServer_R_dump.exe sub_140561A80, 14056D1C4..14056D302.
// Damage is signed64; reset values/percentages remain32. The subsequent global cap belongs to CObjAttack.
void CBuffOverride::CalcDamage(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 & iAttackDamage)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bBuffOverride == false)
	{
		return;
	}

	int iPercent = 0;

	if (lpTargetObj->Type == OBJ_USER)
	{
		int iResets = lpObj->m_PlayerData->m_iResets;
		int iTargetResets = lpTargetObj->m_PlayerData->m_iResets;

		if (iResets > iTargetResets)
		{
			iPercent = this->GetDamagePercent(iResets) - this->GetDamagePercent(iTargetResets);
		}

		else if (iResets < iTargetResets)
		{
			if (iTargetResets > this->m_iResetCap)
			{
				iTargetResets = this->m_iResetCap;
			}

			int iDecrease = this->m_iPercDecByReset * (iTargetResets - iResets);

			if (iDecrease > this->m_iDamageDecCap)
			{
				iDecrease = this->m_iDamageDecCap;
			}

			iAttackDamage -= iAttackDamage * iDecrease / 100;

			if (iAttackDamage < 0)
			{
				iAttackDamage = 0;
			}

			return;
		}
	}

	else if (lpTargetObj->Type == OBJ_MONSTER)
	{
		iPercent = this->GetDamagePercent(lpObj->m_PlayerData->m_iResets);
	}

	iAttackDamage += iAttackDamage * iPercent / 100;
}
