// TMonsterSkillElement.cpp: implementation of the TMonsterSkillElement class.
/*	GS-N	1.00.18	JPN	0x00554F40	-	Completed
		BOOL TMonsterSkillElement::ApplyElementHP(int iIndex, int iTargetIndex)	-	Wrong compilation with same result
		BOOL TMonsterSkillElement::ApplyElementMP(int iIndex, int iTargetIndex)	-	Wrong compilation with same result*/
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ClassQuestZone.h"
#include "TMonsterSkillElement.h"
#include "ObjUseSkill.h"
#include "protocol.h"
#include "gObjMonster.h"
#include "Gamemain.h"
#include "TLog.h"
#include "winutil.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "CoreMagriffi.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "EvoMon.h"
#include "MagicInf.h"
#include "LuckyItemManager.h"
#include "AbilityCard.h"

BOOL TMonsterSkillElement::s_bDataLoad = FALSE;
TMonsterSkillElement TMonsterSkillElement::s_MonsterSkillElementArray[MAX_MONSTER_SKILL_ELEMENT];

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// S22 IGC.GameServer_R_dump.exe sub_140648880.
TMonsterSkillElement::TMonsterSkillElement()
{
	this->Reset();
}


// S22 IGC.GameServer_R_dump.exe sub_1406488E0.
TMonsterSkillElement::~TMonsterSkillElement()
{
	return;
}


// S22 IGC.GameServer_R_dump.exe sub_1406488F0.
void TMonsterSkillElement::Reset()
{
	this->m_iSuccessRate = -1;
	this->m_iContinuanceTime = -1;
	this->m_iIncAndDecType = -1;
	this->m_iIncAndDecValue = -1;
	this->m_iNullifiedSkill = -1;
	this->m_iCharacterClass = -1;
	this->m_iCharacterLevel = -1;
	this->m_iElementType = -1;
	this->m_iElementNumber = -1;
	memset(this->m_szElementName, 0, sizeof(this->m_szElementName));
}


// S22 IGC.GameServer_R_dump.exe sub_140648930; local bounded copy prevents reading past a short XML attribute and always terminates the name.
BOOL TMonsterSkillElement::LoadData(LPSTR lpszFileName)
{
	TMonsterSkillElement::s_bDataLoad = FALSE;

	if (lpszFileName == NULL || lpszFileName[0] == 0)
	{
		g_Log.MsgBox("[Monster Element] - File load error : File Name Error");
		return FALSE;
	}

	try
	{
		pugi::xml_document file;
		pugi::xml_parse_result res = file.load_file(lpszFileName);

		if (res.status != pugi::status_ok)
		{
			g_Log.MsgBox("[Monster Element] - Can't Load %s (%s)", lpszFileName, res.description());
			return FALSE;
		}

		TMonsterSkillElement::DelAllSkillElement();

		pugi::xml_node main = file.child("MonsterSkill");

		for (pugi::xml_node element = main.child("Element"); element; element = element.next_sibling())
		{
			int iElementNumber = element.attribute("Number").as_int();
			int iElementType = element.attribute("Type").as_int();
			int iSuccessRate = element.attribute("SuccessRate").as_int();
			int iContinuanceTime = element.attribute("ContinuanceTime").as_int();
			int iIncAndDecType = element.attribute("IncAndDecType").as_int();
			int iIncAndDecValue = element.attribute("IncAndDecValue").as_int();
			int iNullifiedMagic = element.attribute("NullifiedMagic").as_int();
			int iCharacterClass = element.attribute("CharacterClass").as_int();
			int iCharacterLevel = element.attribute("CharacterLevel").as_int();

			if (iElementNumber < 0 || iElementNumber >= MAX_MONSTER_SKILL_ELEMENT)
			{
				g_Log.MsgBox("[Monster Element] - ElementNumber(%d) Error (%s) File. ", iElementNumber, lpszFileName);
				continue;
			}

			TMonsterSkillElement* lpElement = &TMonsterSkillElement::s_MonsterSkillElementArray[iElementNumber];
			lpElement->m_iSuccessRate = iSuccessRate;
			lpElement->m_iContinuanceTime = iContinuanceTime;
			lpElement->m_iIncAndDecType = iIncAndDecType;
			lpElement->m_iIncAndDecValue = iIncAndDecValue;
			lpElement->m_iNullifiedSkill = iNullifiedMagic;
			lpElement->m_iCharacterClass = iCharacterClass;
			lpElement->m_iCharacterLevel = iCharacterLevel;
			lpElement->m_iElementType = iElementType;
			lpElement->m_iElementNumber = iElementNumber;
			strncpy_s(lpElement->m_szElementName, sizeof(lpElement->m_szElementName), element.attribute("Name").as_string(), _TRUNCATE);
		}

		g_Log.AddC(TColor::Red, "[Monster Element] - %s file is Loaded", lpszFileName);
		TMonsterSkillElement::s_bDataLoad = TRUE;
	}

	catch (DWORD)
	{
		g_Log.MsgBox("[Monster Element] - Loading Exception Error (%s) File. ", lpszFileName);
	}

	return FALSE;
}


// S22 IGC.GameServer_R_dump.exe sub_140648D00.
BOOL TMonsterSkillElement::DelAllSkillElement()
{
	for (int i = 0; i < MAX_MONSTER_SKILL_ELEMENT; i++)
	{
		TMonsterSkillElement::s_MonsterSkillElementArray[i].Reset();
	}

	return FALSE;
}


// S22 IGC.GameServer_R_dump.exe sub_140648D30.
TMonsterSkillElement* TMonsterSkillElement::FindSkillElement(int iElementNumber)
{
	if (iElementNumber < 0 || iElementNumber >= MAX_MONSTER_SKILL_ELEMENT)
	{
		g_Log.Add("[Monster Element] FindSkillElement() Error - (ElementNumber=%d) ",
				  iElementNumber);

		return NULL;
	}

	if (TMonsterSkillElement::s_MonsterSkillElementArray[iElementNumber].m_iElementNumber == iElementNumber)
	{
		return &TMonsterSkillElement::s_MonsterSkillElementArray[iElementNumber];
	}

	g_Log.Add("[Monster Element] FindSkillElement() Error - (ElementNumber=%d) ",
			  iElementNumber);

	return NULL;
}



// S22 IGC.GameServer_R_dump.exe sub_140648D80; validate actor/target before any indexed read; preserve inclusive RNG and float shock-resistance conversion.
void TMonsterSkillElement::ForceSkillElement(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];
	int iSuccessRate = this->m_iSuccessRate;

	if (this->m_iElementType == MSE_TYPE_STUN && lpTarget->Type == OBJ_USER)
	{
		if (lpTarget->m_PlayerData == NULL)
		{
			return;
		}

		iSuccessRate -= lpTarget->m_PlayerData->m_Resistance_Stun;
		iSuccessRate = (int)((float)iSuccessRate - g_AbilityCard.GetOptionValue(lpTarget, ABILITY_CARD_OPT_SHOCK_DEFENSE_RATE)); // dump 140648D80
	}

	if ((rand() % 100) > iSuccessRate)
	{
		return;
	}

	switch (this->m_iElementType)
	{
		case MSE_TYPE_STUN:
			this->ApplyElementStun(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_MOVE:
			this->ApplyElementMove(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_HP:
			this->ApplyElementHP(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_MP:
			this->ApplyElementMP(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_AG:
			this->ApplyElementAG(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_DEFENSE:
			this->ApplyElementDefense(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_ATTACK:
			this->ApplyElementAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_DURABILITY:
			this->ApplyElementDurability(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_SUMMON:
			this->ApplyElementSummon(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_PUSH:
			this->ApplyElementPush(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_STAT_ENERGY:
			this->ApplyElementStatEnergy(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_STAT_STRENGTH:
			this->ApplyElementStatStrength(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_STAT_DEXITERITY:
			this->ApplyElementStatDexiterity(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_STAT_VITALITY:
			this->ApplyElementStatVitality(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_REMOVE_SKILL:
			this->ApplyElementRemoveSkill(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_RESIST_SKILL:
			this->ApplyElementResistSkill(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_IMMUNE_SKILL:
			this->ApplyElementImmuneSkill(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_TELEPORT_SKILL:
			this->ApplyElementTeleportSkill(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_DOUBLE_HP:
			this->ApplyElementDoubleHP(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_POISON:
			this->ApplyElementPoison(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_NORMALATTACK:
			this->ApplyElementNormalAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_IMMUNE_ALL_SKILL:
			this->ApplyElementImmuneAllSkill(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_PERCENT_DAMAGE:
			this->ApplyElementPercentDamageNormalAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_ICE_DOT_TICK:
			this->ApplyElementIceDotDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_NORMAL_INC_ATTACK:
			this->ApplyElementIncDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_TORNADO_CORE_MAGRIFFI:
			this->ExclusiveApplyElementTornadoAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_BERSERKER_CORE_MAGRIFFI:
			this->ExclusiveApplyElementBerserker(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_TARGET_LIFE_PERCENT_DAMAGE_ATTACK:
			this->ApplyElementAttackTargetLifePercentage(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_MONSTER_EXCELENT_DAMAGE_ATTACK:
			this->ApplyElementExcelentDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_NORMAL_ATTACK_FEREA_LORD:
			this->ApplyElementNormalAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_MINE_EXPLOSION_FEREA_LORD:
			this->ApplyElementLandMineDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_WHIRLWIND_FEREA_LORD:
			this->ApplyElementWhirlWindDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_ROAR_OF_LORD_FEREA_LORD:
			this->ApplyElementRoarofLordDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_ENERGY_SPHERE_NIX:
			this->ApplyElementEnergySphereDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_ICE_RAIN_NIX:
			this->ApplyElementIceRainDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_BREATH_NIX:
			this->ApplyElementIceBreathDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_ICE_BOOM_NIX:
			this->ApplyElementIceBoomDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_DEVIL_ICE_NIX:
			this->ApplyElementDevilIceDamageAttack(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_SKILL_ATTACK_55:
			this->ApplyElementSkillAttack(iIndex, iTargetIndex, 55);
			break;
		case MSE_TYPE_SKILL_ATTACK_732:
			this->ApplyElementSkillAttack(iIndex, iTargetIndex, 732);
			break;
		case MSE_TYPE_SKILL_ATTACK_731:
			this->ApplyElementSkillAttack(iIndex, iTargetIndex, 731);
			break;
		case MSE_TYPE_QUEST_AREA_FLAG:
			this->ApplyElementQuestAreaFlag(iIndex, iTargetIndex);
			break;
		case MSE_TYPE_JUMP_TO_TARGET:
			this->ApplyElementJumpToTarget(iIndex, iTargetIndex);
			break;
		default:
			g_Log.AddC(TColor::Red, "[TMonsterSkillElement] ForceSkillElement(): m_iElementType unknown value: %d", this->m_iElementType);
			break;
	}
}



// S22 IGC.GameServer_R_dump.exe sub_140649160: the monster is the caster of the 3 s stun (9th argument of gObjAddBuffEffect)
// S22 IGC.GameServer_R_dump.exe sub_140649160; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementStun(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (this->m_iContinuanceTime > 0)
	{
		gObjAddBuffEffect(lpTarget, BUFFTYPE_STUN, 0, 0, 0, 0, 3, lpMonster->m_Index, 0);
		gObjSetPosition(iTargetIndex, lpTarget->X, lpTarget->Y);
	}

	return FALSE;
}


// Local no-op retained for the SDK API; S22 sub_140648D80 bypasses this element kind in its dispatcher.
BOOL TMonsterSkillElement::ApplyElementMove(int iIndex, int iTargetIndex)
{
	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_1406491F0; SDK object ownership/index adaptation; preserve the original arithmetic and return value.
BOOL TMonsterSkillElement::ApplyElementHP(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];
	int iIncDecValue = 0;

	if (this->m_iIncAndDecType != MSE_INCDEC_TYPE_NONE)
	{
		if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTINC ||
			this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC ||
			this->m_iIncAndDecType == MSE_INCDEC_TYPE_CYCLE_PERCENTINC ||
			this->m_iIncAndDecType == MSE_INCDEC_TYPE_CYCLE_PERCENTDEC)
		{
			iIncDecValue = (lpTarget->Life * this->m_iIncAndDecValue) / 100.0f;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC) // Original also leaves CYCLE_PERCENTDEC unnegated; its cycle formula is retained here.
			{
				iIncDecValue = -iIncDecValue;
			}
		}

		if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTINC ||
			this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC ||
			this->m_iIncAndDecType == MSE_INCDEC_TYPE_CYCLE_CONSTANTINC ||
			this->m_iIncAndDecType == MSE_INCDEC_TYPE_CYCLE_CONSTANTDEC)
		{
			iIncDecValue = this->m_iIncAndDecValue;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC ||
				this->m_iIncAndDecType == MSE_INCDEC_TYPE_CYCLE_CONSTANTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}

		if (this->m_iIncAndDecType > MSE_INCDEC_TYPE_CYCLE_PERCENT)
		{
			lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAutoHPTime = this->m_iContinuanceTime;
			lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAutoHP = iIncDecValue;
			lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAutoHPCycle = MSE_INCDEC_TYPE_CYCLE_PERCENT;

			if (this->m_iIncAndDecType > MSE_INCDEC_TYPE_CYCLE_CONSTANT)
			{
				lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAutoHPCycle = MSE_INCDEC_TYPE_CYCLE_CONSTANT;
			}
			else
			{
				lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAutoHPCycle = MSE_INCDEC_TYPE_CYCLE_PERCENT;
			}
		}
	}

	g_Log.AddC(TColor::Red, "(%s) used Heal: (%f) + (%d) -> (%f)", lpTarget->Name, lpTarget->Life, iIncDecValue, lpTarget->Life + iIncDecValue);

	lpTarget->Life += iIncDecValue;

	if (lpTarget->Life < 0)
	{
		lpTarget->Life = 0;
		GSProtocol.GCReFillSend(lpTarget->m_Index, lpTarget->Life, 0xFF, 0, lpTarget->iShield);

		return TRUE;
	}

	if ((lpTarget->MaxLife + lpTarget->AddLife) < lpTarget->Life)
	{
		lpTarget->Life = lpTarget->MaxLife + lpTarget->AddLife;
		GSProtocol.GCReFillSend(lpTarget->m_Index, lpTarget->Life, 0xFF, 0, lpTarget->iShield);

		return TRUE;
	}

	GSProtocol.GCReFillSend(lpTarget->m_Index, lpTarget->Life, 0xFF, 0, lpTarget->iShield);

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_1406493B0; SDK object ownership/index adaptation; preserve the original arithmetic and return value.
BOOL TMonsterSkillElement::ApplyElementMP(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];
	int iIncDecValue = 0;

	if (this->m_iIncAndDecType != MSE_INCDEC_TYPE_NONE)
	{
		if (this->m_iIncAndDecType < MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = lpTarget->Mana * this->m_iIncAndDecValue / 100.0f;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}

		if (this->m_iIncAndDecType >= MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = this->m_iIncAndDecValue;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}
	}

	lpTarget->Mana += iIncDecValue;

	if (lpTarget->Mana < 0)
	{
		lpTarget->Mana = 0;
		GSProtocol.GCManaSend(lpTarget->m_Index, lpTarget->Mana, 0xFF, 0, lpTarget->BP);

		return TRUE;
	}

	if ((lpTarget->MaxMana + lpTarget->AddMana) < lpTarget->Mana)
	{
		lpTarget->Mana = lpTarget->MaxMana + lpTarget->AddMana;
		GSProtocol.GCManaSend(lpTarget->m_Index, lpTarget->Mana, 0xFF, 0, lpTarget->BP);

		return TRUE;
	}

	GSProtocol.GCManaSend(lpTarget->m_Index, lpTarget->Mana, 0xFF, 0, lpTarget->BP);
	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_1406494B0; SDK object ownership/index adaptation; preserve the original arithmetic and return value.
BOOL TMonsterSkillElement::ApplyElementAG(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];
	int iIncDecValue = 0;

	if (this->m_iIncAndDecType != MSE_INCDEC_TYPE_NONE)
	{
		if (this->m_iIncAndDecType < MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = lpTarget->BP * this->m_iIncAndDecValue / 100;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}

		if (this->m_iIncAndDecType >= MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = this->m_iIncAndDecValue;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}
	}

	lpTarget->BP += iIncDecValue;

	if (lpTarget->BP < 0)
	{
		lpTarget->BP = 0;
		GSProtocol.GCManaSend(lpTarget->m_Index, lpTarget->Mana, 0xFF, 0, lpTarget->BP);

		return TRUE;
	}

	if ((lpTarget->MaxBP + lpTarget->AddBP) < lpTarget->BP)
	{
		lpTarget->BP = lpTarget->MaxBP + lpTarget->AddBP;
		GSProtocol.GCManaSend(lpTarget->m_Index, lpTarget->Mana, 0xFF, 0, lpTarget->BP);

		return TRUE;
	}

	GSProtocol.GCManaSend(lpTarget->m_Index, lpTarget->Mana, 0xFF, 0, lpTarget->BP);

	return FALSE;
}




// S22 IGC.GameServer_R_dump.exe sub_140649590; SDK object ownership/index adaptation; preserve the original arithmetic and return value.
BOOL TMonsterSkillElement::ApplyElementDefense(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];
	int iIncDecValue = 0;

	if (this->m_iIncAndDecType != MSE_INCDEC_TYPE_NONE)
	{
		if (this->m_iIncAndDecType < MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = lpTarget->m_Defense * this->m_iIncAndDecValue / 100;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}

		if (this->m_iIncAndDecType >= MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = this->m_iIncAndDecValue;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}
	}

	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementDefenseTime = this->m_iContinuanceTime;
	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementDefense = iIncDecValue;

	if (IMPERIAL_MAP_RANGE(lpObj->MapNumber))
	{
		if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC || this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC)
		{
			gObjAddBuffEffect(lpTarget, BUFFTYPE_DEFENSE_POWER_DEC, EFFECTTYPE_DECREASE_DEFENSE, 10, 0, 0, 10);
		}
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_140649670; SDK object ownership/index adaptation; preserve the original arithmetic and return value.
BOOL TMonsterSkillElement::ApplyElementAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];
	int iIncDecValue = 0;

	if (this->m_iIncAndDecType != MSE_INCDEC_TYPE_NONE)
	{
		if (this->m_iIncAndDecType < MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = lpTarget->m_Defense * this->m_iIncAndDecValue / 100;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}

		if (this->m_iIncAndDecType >= MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = this->m_iIncAndDecValue;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}
	}

	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAttackTime = this->m_iContinuanceTime;
	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAttack = iIncDecValue;

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_1406496E0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementDurability(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Type != OBJ_USER)
	{
		return FALSE;
	}

	int iEquipmentPos = rand() % 6 + 2; // Armors
	CItem* lpEquipment = &lpTarget->pInventory[iEquipmentPos];

	if (lpEquipment == NULL || lpEquipment->IsItem() == FALSE)
	{
		return FALSE;
	}

	// S22 14064975F: every period item is excluded, including an active one.
	if (lpEquipment->IsPeriodItem() == TRUE)
	{
		return FALSE;
	}

	if (g_LuckyItemManager.IsLuckyItemEquipment(lpEquipment->m_Type))
	{
		return false;
	}

	int iDurEquipment = lpEquipment->m_Durability;
	int iIncDecValue = 0;

	if (this->m_iIncAndDecType != MSE_INCDEC_TYPE_NONE)
	{
		if (this->m_iIncAndDecType < MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = iDurEquipment * this->m_iIncAndDecValue / 100;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_PERCENTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}

		if (this->m_iIncAndDecType >= MSE_INCDEC_TYPE_CONSTANTINC)
		{
			iIncDecValue = this->m_iIncAndDecValue;

			if (this->m_iIncAndDecType == MSE_INCDEC_TYPE_CONSTANTDEC)
			{
				iIncDecValue = -iIncDecValue;
			}
		}
	}

	iDurEquipment += iIncDecValue;

	if (lpEquipment)
	{
		lpEquipment->m_Durability = iDurEquipment;

		if (lpEquipment->m_Durability < 0.0f)
		{
			lpEquipment->m_Durability = 0;
		}

		GSProtocol.GCItemDurSend(lpTarget->m_Index, iEquipmentPos, lpEquipment->m_Durability, 0);
	}

	return FALSE;
}


// S22 IGC.GameServer_R_dump.exe sub_140649820; object roles and the original branch/argument order are preserved.
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14042B660/sub_140662A70/sub_140670B20/sub_140683D70: shared QWORD object-clock producer; native DWORD duration arithmetic is sign-extended only at its QWORD store.
BOOL TMonsterSkillElement::ApplyElementSummon(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Connected < PLAYER_PLAYING ||
		lpTarget->Type != OBJ_MONSTER)
	{
		return FALSE;
	}

	if (lpMonster->Class == 459 && lpMonster->Connected == PLAYER_PLAYING && lpMonster->MapNumber == MAP_INDEX_HATCHERY && iIndex == iTargetIndex) // Season 4.5 addon
	{
		g_Log.Add("[TMonsterSkillElement][ApplyElementSummon] Selupan use summon.");
		return FALSE;
	}

	if (lpMonster->Class == 734 && lpMonster->Connected == PLAYER_PLAYING && lpMonster->MapNumber == MAP_INDEX_FEREA && iIndex == iTargetIndex)
	{
		g_Log.Add("[TMonsterSkillElement][ApplyElementSummon] Lord of Ferea use summon.");
		return FALSE;
	}

	lpTarget->Life = lpTarget->MaxLife + lpTarget->AddLife;
	lpTarget->Mana = lpTarget->MaxMana + lpTarget->AddMana;
	lpTarget->Live = TRUE;
	lpTarget->m_SkillInfo.PoisonType = 0;
	lpTarget->m_SkillInfo.IceType = 0;
	lpTarget->Teleport = 0;
	lpTarget->m_ViewState = 0;
	gObjRemoveBuffEffect(lpTarget, BUFFTYPE_POISON);
	gObjRemoveBuffEffect(lpTarget, BUFFTYPE_FREEZE);
	gObjRemoveBuffEffect(lpTarget, BUFFTYPE_STONE);

	for (int i = 0; i < MAX_SELF_DEFENSE; i++)
	{
		lpTarget->SelfDefenseTime[i] = 0;
	}

	gObjClearBuffEffect(lpTarget, CLEAR_TYPE_LOGOUT);

	gObjTimeCheckSelfDefense(lpTarget);
	gObjViewportListProtocolDestroy(lpTarget);
	gObjViewportClose(lpTarget);
	lpTarget->m_ActState.Attack = 0;
	lpTarget->m_ActState.EmotionCount = 0;
	lpTarget->m_ActState.Escape = 0;
	lpTarget->m_ActState.Move = 0;
	lpTarget->m_ActState.Rest = 0;
	lpTarget->m_ActState.Emotion = 0;
	lpTarget->TargetNumber = -1;
	lpTarget->NextActionTime = 5000;

	if (this->m_iIncAndDecValue < 0)
	{
		this->m_iIncAndDecValue = 10;
	}

	BYTE cX;
	BYTE cY;
	BOOL bGetPosition = FALSE;
	int iCount = 100;

	while (iCount-- != 0)
	{
		int iSignX = (rand() % 2 == 0) ? -1 : 1;
		int iDistanceX = rand() % (this->m_iIncAndDecValue + 1);
		int iSignY = (rand() % 2 == 0) ? -1 : 1;
		int iDistanceY = rand() % (this->m_iIncAndDecValue + 1);

		cX = lpMonster->X + iSignX * iDistanceX;
		cY = lpMonster->Y + iSignY * iDistanceY;

		BYTE btMapAttr = MapC[lpMonster->MapNumber].GetAttr(cX, cY);

		if (btMapAttr == 0)
		{
			bGetPosition = TRUE;
			break;
		}
	}

	if (bGetPosition == FALSE)
	{
		lpMonster->Live = FALSE;
		lpMonster->m_State = 4;
		lpMonster->RegenTime = GetTickCount64();
		lpMonster->DieRegen = 1;

		return FALSE;
	}

	lpTarget->X = cX;
	lpTarget->Y = cY;
	lpTarget->MTX = lpTarget->X;
	lpTarget->MTY = lpTarget->Y;
	lpTarget->TX = lpTarget->X;
	lpTarget->TY = lpTarget->Y;
	lpTarget->StartX = lpTarget->X;
	lpTarget->StartY = lpTarget->Y;

	gObjMonsterHitDamageInit(lpTarget);
	CreateFrustrum(lpTarget->X, lpTarget->Y, lpTarget->m_Index);
	lpTarget->DieRegen = 0;
	lpTarget->m_State = 1;
	lpTarget->m_Agro->ResetAll();
	gObjViewportListCreate(lpTarget->m_Index);

	return FALSE;
}


// S22 IGC.GameServer_R_dump.exe sub_140649B90; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementPush(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpMonster->Class == 459 && lpMonster->Connected == 3 && lpMonster->MapNumber == 58 && iIndex == iTargetIndex) // Season 4.5 addon
	{
		return FALSE;
	}

	if (this->m_iNullifiedSkill == -1)
	{
		this->m_iNullifiedSkill = 0;
	}

	if (this->m_iIncAndDecValue < 1)
	{
		this->m_iIncAndDecValue = 3;
	}

	if (this->m_iNullifiedSkill == 0)
	{
		gObjBackSpring2(lpTarget, lpMonster, this->m_iIncAndDecValue);
	}
	else
	{
		gObjAddMsgSendDelay(lpMonster, 57, iTargetIndex, this->m_iNullifiedSkill, this->m_iIncAndDecValue);
	}

	return FALSE;
}


// Local no-op retained for the SDK API; S22 sub_140648D80 bypasses this element kind in its dispatcher.
BOOL TMonsterSkillElement::ApplyElementStatEnergy(int iIndex, int iTargetIndex)
{
	return FALSE;
}

// Local no-op retained for the SDK API; S22 sub_140648D80 bypasses this element kind in its dispatcher.
BOOL TMonsterSkillElement::ApplyElementStatStrength(int iIndex, int iTargetIndex)
{
	return FALSE;
}

// Local no-op retained for the SDK API; S22 sub_140648D80 bypasses this element kind in its dispatcher.
BOOL TMonsterSkillElement::ApplyElementStatDexiterity(int iIndex, int iTargetIndex)
{
	return FALSE;
}

// Local no-op retained for the SDK API; S22 sub_140648D80 bypasses this element kind in its dispatcher.
BOOL TMonsterSkillElement::ApplyElementStatVitality(int iIndex, int iTargetIndex)
{
	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140649C30; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementRemoveSkill(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];

	gObjUseSkill.RemoveSpecificSkillState(lpTarget, this->m_iNullifiedSkill);

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140649C60; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementResistSkill(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];

	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementResistNumber = this->m_iNullifiedSkill;
	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementResistTime = this->m_iContinuanceTime;

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140649C90 (ForceSkillElement case 16): immune number/time on the target (+0xD38/+0xD3C),
// buff 0x3F on the caster for m_iContinuanceTime
// S22 IGC.GameServer_R_dump.exe sub_140649C90; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementImmuneSkill(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementImmuneNumber = this->m_iNullifiedSkill;
	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementImmuneTime = this->m_iContinuanceTime;
	gObjAddBuffEffect(lpMonster, BUFFTYPE_MONSTER_MAGIC_IMMUNE, 0, 0, 0, 0, this->m_iContinuanceTime);
	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140649D10; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementTeleportSkill(int iIndex, int iTargetIndex)
{
	if (!ObjectMaxRange(iIndex))
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	if (gObjCheckUsedBuffEffect(lpMonster, BUFFTYPE_STUN) || gObjCheckUsedBuffEffect(lpMonster, BUFFTYPE_SLEEP))
	{
		return FALSE;
	}

	BYTE x;
	BYTE y;
	int depth = rand() % 4 + 3;

	if ((rand() % 2) == 0)
	{
		x = lpMonster->X + depth;
	}
	else
	{
		x = lpMonster->X - depth;
	}

	if ((rand() % 2) == 0)
	{
		y = lpMonster->Y + depth;
	}
	else
	{
		y = lpMonster->Y - depth;
	}

	if (gObjCheckTeleportArea(iIndex, x, y) == FALSE)
	{
		g_Log.AddC(TColor::Red, "[%s][%s] Try Teleport Not Move Area [%d,%d]",
				   lpMonster->AccountID, lpMonster->Name, x, y);

		return FALSE;
	}

	PMSG_MAGICATTACK_RESULT pAttack{};

	PHeadSetBE((LPBYTE)&pAttack, S2C_MAGIC_ATTACK, sizeof(pAttack));
	WORD MagicNumber = 6;
	pAttack.MagicNumberH = SET_NUMBERH(MagicNumber);
	pAttack.MagicNumberL = SET_NUMBERL(MagicNumber);
	pAttack.SourceNumberH = SET_NUMBERH(iIndex);
	pAttack.SourceNumberL = SET_NUMBERL(iIndex);
	pAttack.TargetNumberH = SET_NUMBERH(iIndex);
	pAttack.TargetNumberL = SET_NUMBERL(iIndex);

	if (lpMonster->Type == OBJ_USER)
	{
		IOCP.DataSend(iIndex, (LPBYTE)&pAttack, pAttack.h.size);
	}

	GSProtocol.MsgSendV2(lpMonster, (LPBYTE)&pAttack, pAttack.h.size);

	g_Log.AddC(TColor::Pink, "[%s] Warp [%d,%d] -> [%d,%d]",
			   lpMonster->Name, lpMonster->X, lpMonster->Y, x, y);

	gObjTeleportMagicUse(iIndex, x, y);
	lpMonster->TargetNumber = -1;

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140649F20; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementDoubleHP(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Connected < PLAYER_PLAYING)
	{
		return FALSE;
	}

	gObjAddMsgSendDelay(lpMonster, 55, iTargetIndex, 400, 0);
	gObjAddMsgSendDelay(lpMonster, 55, iTargetIndex, 1000, 0);

	return FALSE;
}


// S22 IGC.GameServer_R_dump.exe sub_140649FA0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementPoison(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Connected < PLAYER_PLAYING)
	{
		return FALSE;
	}

	if (!gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_POISON))
	{
		if (this->m_iNullifiedSkill < 1)
		{
			if (retResistance(lpTarget, 1) == 0)
			{
				lpTarget->lpAttackObj = lpMonster;
				gObjAddBuffEffect(lpTarget, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, 3, 0, 0, this->m_iIncAndDecValue, lpMonster->m_Index, 0);
			}
		}
		else
		{
			gObjAddMsgSendDelay(lpMonster, 56, iTargetIndex, this->m_iNullifiedSkill, this->m_iIncAndDecValue);
		}
	}

	return FALSE;
}


// S22 IGC.GameServer_R_dump.exe sub_14064A080; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementNormalAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Connected < PLAYER_PLAYING)
	{
		return FALSE;
	}

	if (this->m_iNullifiedSkill == -1)
	{
		this->m_iNullifiedSkill = 0;
	}

	lpMonster->Dir = GetPathPacketDirPos(lpTarget->X - lpMonster->X, lpTarget->Y - lpMonster->Y);

	if (this->m_iIncAndDecType != -1 && this->m_iIncAndDecValue != -1)
	{
		int iItem = ITEMGET(this->m_iIncAndDecType, this->m_iIncAndDecValue);

		// S22 14064A119/128/137: the protection item cancels this whole element.
		if (lpTarget->pInventory[9].m_Type == iItem || lpTarget->pInventory[10].m_Type == iItem || lpTarget->pInventory[11].m_Type == iItem)
		{
			return FALSE;
		}

		lpTarget->Life = 0;
		gObjLifeCheck(lpTarget, lpMonster, 100, 0, 0, 0, 0, 0, 0);
		return FALSE;
	}

	if (this->m_iNullifiedSkill == 0)
	{
		gObjAttack(lpMonster, lpTarget, 0, 0, 0, 0, 0, 0, 0);
	}
	else
	{
		gObjAddMsgSendDelay(lpMonster, 55, iTargetIndex, this->m_iNullifiedSkill, 0);
	}

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_14064A1E0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementImmuneAllSkill(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];

	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementImmuneAllTime = this->m_iContinuanceTime;

	int DurationTime = 0;

	if (this->m_iContinuanceTime == -1)
	{
		DurationTime = -10;
	}
	else
	{
		// Local correction: the state and XML use seconds, as the one-second Info consumer.
		DurationTime = this->m_iContinuanceTime;
	}

	gObjAddBuffEffect(lpTarget, BUFFTYPE_MONSTER_MAGIC_IMMUNE, 0, 0, 0, 0, DurationTime);
	gObjAddBuffEffect(lpTarget, BUFFTYPE_MONSTER_MELEE_IMMUNE, 0, 0, 0, 0, DurationTime);

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_14064A2A0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementPercentDamageNormalAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Connected < PLAYER_PLAYING)
	{
		return FALSE;
	}

	if (this->m_iNullifiedSkill == -1)
	{
		this->m_iNullifiedSkill = 0;
	}

	if (this->m_iIncAndDecType != -1 && this->m_iIncAndDecValue != -1)
	{
		if (lpTarget->pInventory[9].m_Type != ITEMGET(this->m_iIncAndDecType, this->m_iIncAndDecValue) &&
			lpTarget->pInventory[10].m_Type != ITEMGET(this->m_iIncAndDecType, this->m_iIncAndDecValue) &&
			lpTarget->pInventory[11].m_Type != ITEMGET(this->m_iIncAndDecType, this->m_iIncAndDecValue))
		{
			lpTarget->Life = 0;
			gObjLifeCheck(lpTarget, lpMonster, 100, 0, 0, 0, 0, 0, 0);
			return FALSE;
		}
	}

	if (this->m_iNullifiedSkill == 0)
	{
		int nDamage = 20 * lpTarget->MaxLife / 100;
		gObjAttack(lpMonster, lpTarget, 0, 0, 0, nDamage, 0, 0, 0);
	}

	else
	{
		gObjAddMsgSendDelay(lpMonster, 62, iTargetIndex, this->m_iNullifiedSkill, 0);
	}

	return FALSE;
}

// dump 14064A3F0
// S22 IGC.GameServer_R_dump.exe sub_14064A3F0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementIceDotDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Connected < PLAYER_PLAYING)
	{
		return FALSE;
	}

	if (gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_FREEZE) == TRUE)
	{
		return FALSE;
	}

	if (this->m_iNullifiedSkill >= 1)
	{
		gObjAddMsgSendDelay(lpMonster, 65, iTargetIndex, this->m_iNullifiedSkill, this->m_iIncAndDecValue);
		return FALSE;
	}

	if (retResistance(lpTarget, R_ICE) == 0)
	{
		lpTarget->lpAttackObj = lpMonster;
		gObjAddBuffEffect(lpTarget, BUFFTYPE_FREEZE, EFFECTTYPE_ICE_DMG_TICK, 3, 0, 0, this->m_iIncAndDecValue, lpMonster->m_Index, 0);
	}

	return FALSE;
}

// dump 14064A4D0: dies without the protection item (IncAndDecType/Value = item), EvoMon: next hit +Value %
// S22 IGC.GameServer_R_dump.exe sub_14064A4D0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementIncDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpTarget->Connected < PLAYER_PLAYING)
	{
		return FALSE;
	}

	if (this->m_iNullifiedSkill == -1)
	{
		this->m_iNullifiedSkill = 0;
	}

	if (this->m_iIncAndDecType != -1 && this->m_iIncAndDecValue != -1)
	{
		int iItem = ITEMGET(this->m_iIncAndDecType, this->m_iIncAndDecValue);

		if (lpTarget->pInventory[9].m_Type != iItem && lpTarget->pInventory[10].m_Type != iItem && lpTarget->pInventory[11].m_Type != iItem)
		{
			lpTarget->Life = 0;
			gObjLifeCheck(lpTarget, lpMonster, 100, 0, 0, 0, 0, 0, 0);
			return FALSE;
		}
	}

	if (g_EvoMonRenewal.IsAnyEvolutionMonster(lpMonster->Class) == true && this->m_iIncAndDecValue != -1)
	{
		lpMonster->m_nEvoMonSkillPercent = this->m_iIncAndDecValue;
	}

	if (this->m_iNullifiedSkill == 0)
	{
		gObjAttack(lpMonster, lpTarget, NULL, FALSE, 0, 0, FALSE, 0, 0);
	}
	else
	{
		gObjAddMsgSendDelay(lpMonster, 55, iTargetIndex, this->m_iNullifiedSkill, 0);
	}

	return FALSE;
}

// dump 14064A790
// S22 IGC.GameServer_R_dump.exe sub_14064A790; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ExclusiveApplyElementTornadoAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	g_CCEffectAttackManager.RegistEffectSkill(lpMonster);
	return FALSE;
}

// dump 14064A7E0
// S22 IGC.GameServer_R_dump.exe sub_14064A7E0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ExclusiveApplyElementBerserker(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];

	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAttackTime = this->m_iContinuanceTime;
	lpTarget->m_MonsterSkillElementInfo.m_iSkillElementAttack += this->m_iIncAndDecValue;
	return FALSE;
}

// dump 14064A640
// S22 IGC.GameServer_R_dump.exe sub_14064A640; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementAttackTargetLifePercentage(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	int nPercentageValue = (this->m_iIncAndDecValue >= 0 && this->m_iIncAndDecValue < 100) ? this->m_iIncAndDecValue : 0;
	INT64 nDamage = (INT64)(lpTarget->Life * nPercentageValue / 100);

	gObjAttack(lpMonster, lpTarget, NULL, FALSE, 0, nDamage, FALSE, 0, 0);
	return FALSE;
}

// dump 14064A700: the element type goes into the damage (120 % of the max damage)
// S22 IGC.GameServer_R_dump.exe sub_14064A700; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementExcelentDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	LPOBJ lpTarget = &gObj[iTargetIndex];

	gObjAttack(lpMonster, lpTarget, NULL, FALSE, 0, 0, FALSE, 0, 0, TRUE, 0, this->m_iElementType); // dump 14064A736: the element as attack type
	return FALSE;
}

// dump 14064ADD0 / 14064AEB0 / 14064AF90
// S22 IGC.GameServer_R_dump.exe sub_14064ADD0 / sub_14064AEB0 / sub_14064AF90; common local extraction for skills 55/732/731.
BOOL TMonsterSkillElement::ApplyElementSkillAttack(int iIndex, int iTargetIndex, int iSkill)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	LPOBJ lpTarget = &gObj[iTargetIndex];

	CMagicInf Magic;
	Magic.Set(iSkill, 1);

	gObjAttack(lpMonster, lpTarget, &Magic, TRUE, 1, 0, FALSE, 0, 0);
	return FALSE;
}

// dump 14064A810
// S22 IGC.GameServer_R_dump.exe sub_14064A810; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementLandMineDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	g_FereaBoss.InitBuriedLandMines();
	gObjAddMsgSendDelay(lpMonster, 71, iTargetIndex, this->m_iNullifiedSkill, 0);
	return FALSE;
}

// dump 14064A8A0
// S22 IGC.GameServer_R_dump.exe sub_14064A8A0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementWhirlWindDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	g_FereaBoss.Whirlwind(lpMonster, iTargetIndex);
	return FALSE;
}

// dump 14064A8F0
// S22 IGC.GameServer_R_dump.exe sub_14064A8F0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementRoarofLordDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	g_FereaBoss.SetRoarofLord(true);
	g_FereaBoss.SetSkillUsed(false);
	gObjAddMsgSendDelay(lpMonster, 72, iTargetIndex, this->m_iNullifiedSkill, 0);
	return FALSE;
}

// dump 14064A960: 10 % attack / defense down (buffs 76 / 77, value 200, 30 s) + normal attack
// S22 IGC.GameServer_R_dump.exe sub_14064A960; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementEnergySphereDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (rand() % 100 < 10 &&
		(gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_CURSED_ATTACK_DOWN) == FALSE || gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_CURSED_DEFENSE_DOWN) == FALSE))
	{
		gObjAddBuffEffect(lpTarget, BUFFTYPE_CURSED_ATTACK_DOWN, EFFECTTYPE_CURSED_ATTACKDOWN, 200, 0, 0, 30);
		gObjAddBuffEffect(lpTarget, BUFFTYPE_CURSED_DEFENSE_DOWN, EFFECTTYPE_CURSED_DEFENSEDOWN, 200, 0, 0, 30);
		g_Log.Add("[NixiesBoss][ApplyDebuff] Attack, Defense Down. Target : [%d][%s]", lpTarget->m_Index, lpTarget->Name);
	}

	g_Log.Add("[NixiesBoss][UseSkill] EnergySphere. TargetIndex : %d", iTargetIndex);
	this->ApplyElementNormalAttack(iIndex, iTargetIndex);
	return FALSE;
}

// dump 14064AAF0: 5 % Ice Harden (buff 146, 30 s) + normal attack
// S22 IGC.GameServer_R_dump.exe sub_14064AAF0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementIceRainDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (gObjCheckUsedBuffEffect(lpTarget, BUFFTYPE_FREEZE_2) == FALSE && rand() % 100 < 5)
	{
		gObjAddBuffEffect(lpTarget, BUFFTYPE_FREEZE_2, 0, 0, 0, 0, 30, lpMonster->m_Index, 0);
		g_Log.Add("[NixiesBoss][ApplyDebuff] Ice Harden. Target : [%d][%s]", lpTarget->m_Index, lpTarget->Name);
	}

	g_Log.Add("[NixiesBoss][UseSkill] Ice Rain. Target : %d", iTargetIndex);
	this->ApplyElementNormalAttack(iIndex, iTargetIndex);
	return FALSE;
}

// dump 14064AC30
// S22 IGC.GameServer_R_dump.exe sub_14064AC30; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementIceBreathDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	LPOBJ lpTarget = &gObj[iTargetIndex];

	g_NixiesLakeBoss.InitIceBreathAttack(lpMonster, lpTarget);
	return FALSE;
}

// dump 14064AC90
// S22 IGC.GameServer_R_dump.exe sub_14064AC90; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementIceBoomDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	g_Log.Add("[NixiesBoss][UseSKill] Ice Boom. Magic Square Set");
	gObjAddMsgSendDelay(lpMonster, 74, iTargetIndex, this->m_iNullifiedSkill, 0);
	return FALSE;
}

// dump 14064AD30
// S22 IGC.GameServer_R_dump.exe sub_14064AD30; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementDevilIceDamageAttack(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	g_Log.Add("[NixiesBoss][UseSKill] Devil Ice. Magic Square Set");
	gObjAddMsgSendDelay(lpMonster, 75, iTargetIndex, this->m_iNullifiedSkill, 0);
	return FALSE;
}

// dump 14064B070: the monster of a 4th class quest area uses its skill 6 next
// S22 IGC.GameServer_R_dump.exe sub_14064B070; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementQuestAreaFlag(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	g_4thClassQuest.SetSkillFlag(iIndex);
	return FALSE;
}

// dump 14064B0B0: the monster lands on the target and hits it
// S22 IGC.GameServer_R_dump.exe sub_14064B0B0; object roles and the original branch/argument order are preserved.
BOOL TMonsterSkillElement::ApplyElementJumpToTarget(int iIndex, int iTargetIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE || ObjectMaxRange(iTargetIndex) == FALSE)
	{
		return TRUE;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (MAX_MAP_RANGE(lpMonster->MapNumber) == FALSE)
	{
		return TRUE;
	}

	lpMonster->TX = lpTarget->X;
	lpMonster->TY = lpTarget->Y;
	lpMonster->m_ActState.Move = 0;
	lpMonster->Dir = lpTarget->Dir;
	PMSG_POSISTION_SET pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = C2S_POSITION_SET;
	pMsg.h.size = sizeof(pMsg);
	pMsg.X = lpTarget->X;
	pMsg.Y = lpTarget->Y;

	lpMonster->m_Rest = 0;
	MapC[lpMonster->MapNumber].ClearStandAttr(lpMonster->m_OldX, lpMonster->m_OldY);
	MapC[lpMonster->MapNumber].SetStandAttr(pMsg.X, pMsg.Y);
	GSProtocol.RecvPositionSetProc(&pMsg, lpMonster->m_Index);

	this->ApplyElementNormalAttack(iIndex, iTargetIndex);
	return FALSE;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

