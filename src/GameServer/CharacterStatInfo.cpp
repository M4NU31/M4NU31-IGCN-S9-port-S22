//////////////////////////////////////////////////////////////////////
// CharacterStatInfo.cpp
#include "stdafx.h"
#include "CharacterStatInfo.h"
#include "user.h"
#include "GameMain.h"
#include "giocp.h"
#include "configread.h"
#include "ProtocolCodes.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "winutil.h"
#include "HarmonyOptionRenewal.h"
#include "MuunSystem.h"
#include "AbilityCard.h"
#include "PentagramSystem.h"
#include "SkillTree4th.h"
#include "ItemOptionTypeMng.h"
#include "ItemSocketOptionSystem.h"
#include "WingCoreSystem.h"
#include "ObjUseSkill.h"
#include "ObjAttack.h"
#include "ObjCalCharacter.h"
#include "BloodCastle.h"
#include "ChaosCastle.h"
#include "KalimaGate.h"
#include "DevilSquare.h"
#include "VipSys.h"
#include "FormulaData.h"

CCharacterStatInfo g_CharacterStatInfo;

// dump 140551030: the muun options of the equipped muuns (slots 0..2) of one or two option types, without the skill
// command of CMuunSystem::GetMuunItemValueOfOptType; iOptType2 -1 = only one type
int CCharacterStatInfo::GetMuunValue(LPOBJ lpObj, int iOptType, int iOptType2)
{
	if (lpObj->Type != OBJ_USER || lpObj->bMuunInventoryLoad == false || lpObj->pMuunInventory == NULL)
	{
		return 0;
	}

	int iValue = 0;

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		CItem * lpItem = &lpObj->pMuunInventory[i];
		_tagMUUN_EFFECT_LIST * lpEffect = &lpObj->m_MuunEffectList[i];

		if (lpItem->IsItem() == FALSE || (lpEffect->nOptType != iOptType && (iOptType2 == -1 || lpEffect->nOptType != iOptType2)))
		{
			continue;
		}

		if (lpEffect->bOptEnable == FALSE || lpItem->m_Durability <= 0.0f)
		{
			continue;
		}

		iValue += lpItem->IsMuunItemPeriodExpire() ? lpEffect->nOptValue : lpEffect->nTotalVal;
	}

	return iValue;
}

// dump 1404E6470: the first seed sphere of the shield (left hand) with the block rate effect
int CCharacterStatInfo::GetSeedBlockValue(LPOBJ lpObj)
{
	CItem * lpShield = &lpObj->pInventory[1];

	if (lpShield->IsItem() == FALSE || g_SocketOptionSystem.IsEnableSocketItem(lpShield) == false)
	{
		return 0;
	}

	BYTE btSlotCount = g_SocketOptionSystem.GetSlotCount(lpShield->m_Type);
	CSeedSphereItem SeedSphere;

	for (int i = 0; i < btSlotCount; i++)
	{
		WORD wSeedSphereIndex = g_SocketOptionSystem.GetSeedSphereIndex(lpShield, i);

		if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE || wSeedSphereIndex % 50 != SEED_EFFECT_TYPE_SUCCESS_BLOCK)
		{
			continue;
		}

		if (g_SocketOptionSystem.MakeSeedSphere(&SeedSphere, wSeedSphereIndex % 50, wSeedSphereIndex / 50 + 1) == true)
		{
			return SeedSphere.m_SeedOptionValue;
		}
	}

	return 0;
}

// dump 14058ABD0: Jewel of Harmony + harmony option (folded in SetOpAddCriticalDamage by the port) + set option, muun, effect 17
float CCharacterStatInfo::GetCriticalDamage(LPOBJ lpObj)
{
	float fValue = (float)lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddCriticalDamage + (float)lpObj->m_PlayerData->SetOpAddCriticalDamage;

	fValue += (float)this->GetMuunValue(lpObj, MUUN_INC_CRITICAL_DAMAGE, MUUN_INC_CRITICAL_DAMAGE_NONPVP);
	return (float)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_CRITICAL_DMG) + fValue;
}

// dump 14058ACB0: set option + harmony option (folded in SetOpAddExDamage by the port), muun
float CCharacterStatInfo::GetExcellentDamage(LPOBJ lpObj)
{
	return (float)lpObj->m_PlayerData->SetOpAddExDamage + (float)this->GetMuunValue(lpObj, MUUN_INC_EXCELLENT_DAMAGE, MUUN_INC_EXCELLENT_DAMAGE_NONPVP);
}

// dump 14058AD30: harmony option + set option, muun, Obsidian (buffs 217 / 220 + legendary lancer shield), Lugard's Protection,
// Arca fire tower; the weapon of the physical classes raises it by its m_Magic / 2 %
int CCharacterStatInfo::GetSkillDamage(LPOBJ lpObj)
{
	// 14058AD5F: PlayerData+42984 is the errtel set option 6 (CPentagramSystem::CalcErrtelSetOption, dump 1405BDDC0 -> 140586D10)
	WORD wValue = lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SKILL_ATTACK] + lpObj->m_PlayerData->SetOpAddSkillAttack +
		lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK];
	int iValue = 0;

	wValue += this->GetMuunValue(lpObj, MUUN_INC_SKILL_POWER, MUUN_INC_SKILL_POWER_NONPVP);

	wValue += gclassObjAttack.GetObsidianDamage(lpObj);	// dump: effect 92 + PlayerData+83998 per buff 217 / 220

	wValue += gObjUseSkill.GetLugardSkillDamage(lpObj);
	iValue = 0;

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_ARCA_FIRETOWER, &iValue, NULL) == true)
	{
		wValue += iValue;
	}

	// dump 1406A61C0: Dark Knight, Elf, Magic Gladiator, Dark Lord, Rage Fighter, Grow Lancer, Slayer, Illusion Knight, Crusader
	CItem * lpWeapon = &lpObj->pInventory[0];

	if (lpObj->Class < 16 && ((0xA2DE >> lpObj->Class) & 1) != 0 && lpWeapon->IsItem() == TRUE && lpWeapon->m_IsValidItem == true &&
		lpWeapon->m_Magic != 0)
	{
		return (int)((float)(lpWeapon->m_Magic / 2 + 100) * (float)wValue / 100.0f);
	}

	return wValue;
}

// dump 14058B220: Steel Armor (4th tree 626..), set options 185 / 282, side option 1139, Solid Protection 1204
float CCharacterStatInfo::GetAddDefense(LPOBJ lpObj)
{
	return gObjCalCharacter.GetPerfectDefense(lpObj);
}

// dump 1406A13C0: stat (0 strength, 1 agility, 2 vitality, 3 energy, 4 command); iType 1 the base stat (PlayerData+0x74..0x7C,
// the words gObjLevelUpPointAdd 140668E30 raises) and the master passive, 2 the rest (the port Add* has the master passive too,
// the dump keeps it apart), 3 both. UseSkill checks the skill ReqStrength / ReqDexterity with iType 1
int CCharacterStatInfo::GetAddStat(LPOBJ lpObj, int iStat, int iType)
{
	USER_DATA * lpData = lpObj->m_PlayerData;
	int iPoints = 0;
	float fMaster = 0.0f;
	int iAdd = 0;

	switch (iStat)
	{
		case 0:
			iPoints = lpData->Strength;
			fMaster = lpData->m_MPSkillOpt.iMpsIncPowerStat + lpData->m_MPSkillOpt.iMpsIncPowerStat_Monk;
			iAdd = lpObj->AddStrength;
			break;
		case 1:
			iPoints = lpData->Dexterity;
			fMaster = lpData->m_MPSkillOpt.iMpsIncDexStat + lpData->m_MPSkillOpt.iMpsIncDexStat_Monk;
			iAdd = lpObj->AddDexterity;
			break;
		case 2:
			iPoints = lpData->Vitality;
			fMaster = lpData->m_MPSkillOpt.iMpsIncVitalStat + lpData->m_MPSkillOpt.iMpsIncVitalStat_Monk;
			iAdd = lpObj->AddVitality;
			break;
		case 3:
			iPoints = lpData->Energy;
			fMaster = lpData->m_MPSkillOpt.iMpsIncEnergyStat + lpData->m_MPSkillOpt.iMpsIncEnergyStat_Monk;
			iAdd = lpObj->AddEnergy;
			break;
		case 4:
			iPoints = lpObj->Leadership;
			fMaster = lpData->m_MPSkillOpt.iMpsIncLeadershipStat;
			iAdd = lpObj->AddLeadership;
			break;
		default:
			return 0;
	}

	int iValue = 0;

	if ((iType & 1) != 0)
	{
		iValue = (int)((float)iPoints + fMaster);
	}

	if ((iType & 2) != 0)
	{
		iValue += iAdd - (int)fMaster;
	}

	return iValue;
}

// dump 14058BB40: zen of the monsters (item options), muun 17 and +50 for each of the rings 13,76 / 13,77 / 13,78 / 13,166
int CCharacterStatInfo::GetZenRate(LPOBJ lpObj)
{
	static const int s_iRing[4] = { ITEMGET(13, 76), ITEMGET(13, 77), ITEMGET(13, 166), ITEMGET(13, 78) };
	WORD wValue = lpObj->MonsterDieGetMoney + this->GetMuunValue(lpObj, MUUN_INC_ZEN_FROM_MONSTER, -1);

	for (int i = 0; i < 4; i++)
	{
		for (int iPos = 10; iPos <= 11; iPos++)
		{
			CItem * lpRing = &lpObj->pInventory[iPos];

			if (lpRing->IsItem() == TRUE && lpRing->m_Type == s_iRing[i] && lpRing->IsPeriodItemExpire() == FALSE)
			{
				wValue += 50;
				break;
			}
		}
	}

	return wValue;
}

// dump 14058AEC0 (as 14057B820): wing excellent option, buff 129, set option, masters (the port names of 354 / 371 / the
// unwritten +0xAA80), ability card 58, Armor Breaker (effect 95 / 100)
float CCharacterStatInfo::GetIgnoreDefenseRate(LPOBJ lpObj)
{
	USER_DATA * lpData = lpObj->m_PlayerData;
	float fValue = 0.0f;
	int iValue = 0;

	if (lpObj->pInventory[7].IsItem() == TRUE)
	{
		fValue += (float)lpData->m_WingExcOption.iWingOpIgnoreEnemyDefense;
	}

	if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_MONK_IGNORE_ENEMY_DEFENSE, &iValue, NULL) == true)
	{
		fValue += (float)iValue;
	}

	fValue += (float)lpData->SetOpIgnoreDefense;

	float fMaster[4] = { lpData->m_MPSkillOpt.iMpsIgnoreEnemyDefence, lpData->m_MPSkillOpt.iMpsIncIgnoreEnemyBlock + lpData->m_MPSkillOpt.iMpsIncIgnoreEnemyBlock_Monk,
		lpData->m_MPSkillOpt.iMpsAddSturn, g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_IGNORE_DEFENSE_RATE) };

	for (int i = 0; i < 4; i++)
	{
		if (fMaster[i] > 0.0f)
		{
			fValue += fMaster[i];
		}
	}

	fValue = (float)(gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ARMOR_BREAKER) / 100.0 + fValue);	// dump effect 95 (buffs 219 / 226)

	return fValue;
}

static bool StatInfoRecoveryEffectMap(LPOBJ lpObj)	// the maps of the recovery effects 53 / 54 (gObjManaPotionFill / non resting life)
{
	return !(BC_MAP_RANGE(lpObj->MapNumber) || CC_MAP_RANGE(lpObj->MapNumber) || KALIMA_MAP_RANGE(lpObj->MapNumber) || DS_MAP_RANGE(lpObj->MapNumber) ||
		IT_MAP_RANGE(lpObj->MapNumber) || ITL_MAP_RANGE(lpObj->MapNumber) || lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL) &&
		!(lpObj->MapNumber == MAP_INDEX_CASTLESIEGE || lpObj->MapNumber == MAP_INDEX_CASTLEHUNTZONE);
}

// dump 140588850: life of an automatic recovery (btRest = 0: rings / pendant / wing life options, effect 53 out of the event maps,
// master) or of a resting tick (btRest != 0, gObjRestPotionFill 140688D40: 3 %, the first ring / pendant worn without the durability
// check, master, effect 53 on every map); buff 240 stops it; Jewel of Harmony (and harmony option) and socket recovery. The option
// value is the Common.ini [HPRecovery] table of the option level (CItem 1406BDBF0)
float CCharacterStatInfo::GetLifeRecovery(LPOBJ lpObj, BYTE btRest)
{
	static const int s_iPos[3] = { 10, 11, 9 };
	static const int s_iSkip[3] = { ITEMGET(13, 24), ITEMGET(13, 24), ITEMGET(13, 28) };
	float fRate = 0.0f;

	if (lpObj->Type != OBJ_USER)
	{
		return 0.0f;
	}

	float fMaster = lpObj->m_PlayerData->m_MPSkillOpt.iMpsAutoRecoverLife + lpObj->m_PlayerData->m_MPSkillOpt.iMpsAutoRecoverLife_Monk;

	// dump 140588899..14058897A: resting, 3 % (140A746E0), the first worn of right ring / left ring / pendant (else-if on IsItem)
	if (btRest != 0)
	{
		fRate = 3.0f;

		for (int i = 0; i < 3; i++)
		{
			CItem * lpItem = &lpObj->pInventory[s_iPos[i]];

			if (lpItem->IsItem() == FALSE)
			{
				continue;
			}

			if (lpItem->m_Option3 != 0 && lpItem->m_Type != s_iSkip[i])
			{
				fRate += lpItem->GetLifeRecoveryOption();
			}

			break;
		}

		if (fMaster > 0.0f)
		{
			fRate += fMaster;
		}

		fRate += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_RECOVERY_HP);
		fRate += lpObj->AutoHPRecovery;
	}

	else
	{
		for (int i = 0; i < 3; i++)
		{
			CItem * lpItem = &lpObj->pInventory[s_iPos[i]];

			if (lpItem->IsItem() == TRUE && lpItem->m_Option3 != 0 && lpItem->m_Durability != 0.0f && lpItem->m_Type != s_iSkip[i])
			{
				fRate += lpItem->GetLifeRecoveryOption();
			}
		}

		CItem * lpWing = &lpObj->pInventory[7];

		if (lpWing->IsItem() == TRUE && lpWing->m_Option3 != 0 && lpWing->m_Special[2] == 85 && lpWing->m_Durability != 0.0f)
		{
			fRate += lpWing->GetLifeRecoveryOption();
		}

		if (StatInfoRecoveryEffectMap(lpObj) == true)
		{
			int iValue = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_RECOVERY_HP);

			if (iValue > 0)
			{
				fRate += iValue;
			}
		}

		if (fMaster > 0.0f)
		{
			fRate += fMaster;
		}

		fRate += lpObj->AutoHPRecovery;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PARALYSIS) == TRUE)
	{
		fRate = 0.0f;
	}

	float fValue = (float)((lpObj->AddLife + lpObj->MaxLife) * fRate / 100.0) + (float)lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddRefillHP;

	return fValue + (float)lpObj->m_PlayerData->m_btRefillHPSocketOption;
}

// dump 1405886B0: mana of an automatic recovery, 3.7 % raised by effect 54, master (the harmony option the dump adds to the
// rate is a flat value in the port, in HJOpAddRefillMP), buff 240 stops it
float CCharacterStatInfo::GetManaRecovery(LPOBJ lpObj)
{
	float fRate = 3.7f;

	if (StatInfoRecoveryEffectMap(lpObj) == true)
	{
		int iValue = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_RECOVERY_MANA);

		if (iValue > 0)
		{
			fRate = (float)(fRate * iValue / 100.0 + fRate);
		}
	}

	float fMaster = lpObj->m_PlayerData->m_MPSkillOpt.iMpsAutoRecoverMana + lpObj->m_PlayerData->m_MPSkillOpt.iMpsAutoRecoverMana_Monk;

	if (fMaster > 0.0f)
	{
		fRate += fMaster;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PARALYSIS) == TRUE)
	{
		fRate = 0.0f;
	}

	float fValue = (float)((lpObj->AddMana + lpObj->MaxMana) * fRate / 100.0) + (float)lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddRefillMP;

	return fValue + (float)lpObj->m_PlayerData->m_btRefillMPSocketOption;
}

// dump 14058B080: set option 191, master 373, ability card 60
float CCharacterStatInfo::GetTripleDamageRate(LPOBJ lpObj)
{
	return (float)lpObj->m_PlayerData->m_btSetOpTripleDamage + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncTripleDamageRate +
		lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncTripleDamageRate_Monk + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_TRIPLE_DAMAGE_RATE);
}

// dump 140588E70: life of a monster kill (item options, socket, master 359), as gObjMonsterDieLifePlus without the level
float CCharacterStatInfo::GetMonsterKillLife(LPOBJ lpObj)
{
	float fValue = 0.0f;
	int iDivisor = g_ItemOptionTypeMng.GetMonsterDieRecoveryValue(false);

	if (lpObj->MonsterDieGetLife != 0 && iDivisor > 0)
	{
		fValue = (float)((lpObj->AddLife + lpObj->MaxLife) / iDivisor) * lpObj->MonsterDieGetLife;
	}

	fValue += lpObj->m_PlayerData->m_wSocketOptionMonsterDieGetHp;

	float fMaster = lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonsterDieGetLife + lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonsterDieGetLife_Monk;

	if (fMaster > 0.0f)
	{
		fValue = (float)((lpObj->AddLife + lpObj->MaxLife) / fMaster + fValue);
	}

	return fValue;
}

// dump 140589000: mana of a monster kill (item options, socket, master 362)
float CCharacterStatInfo::GetMonsterKillMana(LPOBJ lpObj)
{
	float fValue = 0.0f;
	int iDivisor = g_ItemOptionTypeMng.GetMonsterDieRecoveryValue(true);

	if (lpObj->MonsterDieGetMana != 0 && iDivisor > 0)
	{
		fValue = (float)((lpObj->AddMana + lpObj->MaxMana) / iDivisor) * lpObj->MonsterDieGetMana;
	}

	fValue += lpObj->m_PlayerData->m_wSocketOptionMonsterDieGetMana;

	float fMaster = lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonsterDieGetMana + lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonsterDieGetMana_Monk;

	if (fMaster > 0.0f)
	{
		fValue = (float)((lpObj->AddMana + lpObj->MaxMana) / fMaster + fValue);
	}

	return fValue;
}

// dump 140589190: SD of a monster kill (master 358)
float CCharacterStatInfo::GetMonsterKillSD(LPOBJ lpObj)
{
	float fMaster = lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonsterDieGetSD + lpObj->m_PlayerData->m_MPSkillOpt.iMpsMonsterDieGetSD_Monk;

	if (fMaster <= 0.0f)
	{
		return 0.0f;
	}

	return (float)(lpObj->iMaxShield + lpObj->iAddShield) / fMaster;
}

// dump 140588D20 (flag 1): SD of the automatic recovery at the 15 seconds step of gObjShieldAutoRefill, master 306
float CCharacterStatInfo::GetSDRecovery(LPOBJ lpObj)
{
	float fExpression = (float)((lpObj->iMaxShield + lpObj->iAddShield) / 30) * ((float)lpObj->m_PlayerData->m_ItemOptionExFor380.OpAddRefillSD + 100.0f) / 100.0f / 25.0f;
	float fValue = fExpression * 25.0f / 10.0f + 1.0f;

	if (fValue == 0.0f)
	{
		return 0.0f;
	}

	float fMaster = lpObj->m_PlayerData->m_MPSkillOpt.iMpsSDSpeed + lpObj->m_PlayerData->m_MPSkillOpt.iMpsSDSpeed_Monk;

	return (float)(fValue * fMaster / 100.0 + fValue);
}

// dump 140588BF0: AG of an automatic recovery (gObjManaPotionFill); the dump divides the master 310 by 100
int CCharacterStatInfo::GetAGRecovery(LPOBJ lpObj)
{
	bool bSafeZone = (MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) != 0;
	int iBP = lpObj->MaxBP + lpObj->AddBP;
	int iValue = bSafeZone == true ? 5 : 2;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SANTA_LUCKY) == TRUE)
	{
		iValue = bSafeZone == true ? 10 : 5;
	}

	iValue += (lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_GUNCRUSHER) ? iBP * 5 / 100 : iBP * 3 / 100;

	float fMaster = lpObj->m_PlayerData->m_MPSkillOpt.iMpsAutoRecoverAG + lpObj->m_PlayerData->m_MPSkillOpt.iMpsAutoRecoverAG_Monk;

	if (fMaster > 0.0f)
	{
		iValue = (int)((float)iBP * fMaster / 100.0f + (float)iValue);
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOUL_POTION) == TRUE)
	{
		iValue += 8;
	}

	iValue += lpObj->m_PlayerData->SetOpIncAGValue;

	return (iValue < 1) ? 1 : iValue;
}

// dump 14058B490: percent of a hit the character does not take: Guardian Angel, muun 51 / 54, Spirit of Guardian, wings
// (Wings_CalcAbsorb on 100), Dinorant, Soul Barrier (buffs 4 / 140), Fenrir, the damage decrease %
// S22 IGC.GameServer_R_dump.exe sub_14058B490: QWORD accumulator/ref at 14058B614..628; VIP truncation at 14058B681 stays64.
float CCharacterStatInfo::GetDamageReduction(LPOBJ lpObj)
{
	INT64 iDamage = 100;

	if (gObjAngelSprite(lpObj) == TRUE)
	{
		iDamage -= min(g_ConfigRead.pet.AngelAddDefense, 100);
	}

	if (iDamage > 1)
	{
		static const int s_iMuunOpt[2] = { MUUN_DEC_ENEMY_ATTACK_SKILL, MUUN_DEC_ENEMY_ATTACK_SKILL_NONPVP };

		for (int i = 0; i < 2 && iDamage > 1; i++)
		{
			int iValue = this->GetMuunValue(lpObj, s_iMuunOpt[i], -1);

			if (iValue > 0)
			{
				iDamage = iDamage * (100 - min(iValue, 100)) / 100;
			}
		}
	}

	if (gObjSafeGuardSprite(lpObj) == TRUE && iDamage > 1)
	{
		iDamage = iDamage * (100 - min(g_ConfigRead.pet.SafeGuardAddDefense, 100)) / 100;
	}

	if (gObjWingSprite(lpObj) == TRUE && iDamage > 1)
	{
		gclassObjAttack.WingAbsorbDamage(lpObj, &lpObj->pInventory[7], iDamage);
	}

	// dump 14058B62D: VIPSystem.xml CharExtRules AbsorptionBonus of a VIP player, taken off the percent as is
	if (lpObj->Type == OBJ_USER && g_VipSystem.IsVipUser(lpObj) == true)
	{
		float fAbsorb = g_VipSystem.GetCharExtValue(lpObj, VIP_CHAREXT_PCT_ABSORPTION);

		if (fAbsorb > 0.0f)
		{
			iDamage = (INT64)((float)iDamage - fAbsorb);
		}
	}

	if (gObjDenorantSprite(lpObj) == TRUE)
	{
		// dump 14058B6B0..14058B6C5: the kept percent (100 - absorb - option) is clamped to 0..100
		int iKeep = 100 - g_ConfigRead.pet.DinorantDamageAbsorb - lpObj->pInventory[lpObj->m_btInvenPetPos].IsDinorantReduceAttackDamaege();

		if (iKeep < 0)
		{
			iKeep = 0;
		}
		else if (iKeep > 100)
		{
			iKeep = 100;
		}

		iDamage = iDamage * iKeep / 100;
	}

	static const int s_iBuff[2] = { BUFFTYPE_MELEE_DEFENSE_INC, BUFFTYPE_MELEE_DEFENSE_INC_STR };

	for (int i = 0; i < 2; i++)
	{
		int iValue = 0;

		if (iDamage > 0 && gObjGetValueOfBuffIndex(lpObj, s_iBuff[i], &iValue, NULL) == true && iValue > 0)
		{
			iDamage -= iValue * iDamage / 100;
		}
	}

	if (gObjFenrir(lpObj) == TRUE)
	{
		CItem* lpFenrir = &lpObj->pInventory[lpObj->m_btInvenPetPos];
		// dump 14058B7C3..14058B7DE: blue fenrir decrease plus, for a gold fenrir (CItem::IsGoldFenrir, type 3), GoldFenrirDefRise
		int iValue = lpFenrir->IsFenrirDecLastAttackDamage();

		if (lpFenrir->IsGoldFenrir() == true)
		{
			iValue += g_ConfigRead.pet.GoldFenrirDefenseRise;
		}

		if (iValue > 0)
		{
			iDamage -= iDamage * iValue / 100;
		}
	}

	if (lpObj->m_PlayerData->m_iDecreaseDamagePercent > 0)
	{
		iDamage -= lpObj->m_PlayerData->m_iDecreaseDamagePercent;
	}

	if (iDamage < 0)
	{
		iDamage = 100;
	}

	return (float)(100 - iDamage);
}

// dump 14058B9C0: wing excellent option return damage, master 316
float CCharacterStatInfo::GetReturnDamageRate(LPOBJ lpObj)
{
	float fValue = 0.0f;

	if (gObjWingSprite(lpObj) == TRUE)
	{
		fValue = (float)lpObj->m_PlayerData->m_WingExcOption.iWingOpReturnEnemyDamage;
	}

	return fValue + lpObj->m_PlayerData->m_MPSkillOpt.iMpsReturnEnemyAttack + lpObj->m_PlayerData->m_MPSkillOpt.iMpsReturnEnemyAttack_Monk;
}

// dump 14058BA10: percent added to a hit: wings (Wings_CalcIncAttack on 1000), Dinorant, Fenrir, Infinity Arrow (buff 143),
// the attack damage %
// S22 IGC.GameServer_R_dump.exe sub_14058BA10: QWORD1000/ref at 14058BA38..4D; signed64-to-float at 14058BA56.
float CCharacterStatInfo::GetDamageIncrease(LPOBJ lpObj)
{
	float fValue = 0.0f;

	if (gObjWingSprite(lpObj) == TRUE)
	{
		INT64 iDamage = 1000;

		gclassObjAttack.WingIncreaseDamage(&lpObj->pInventory[7], iDamage);
		fValue = (float)((iDamage - 1000.0f) / 1000.0f * 100.0);
	}

	if (gObjDenorantSprite(lpObj) == TRUE)
	{
		fValue += 15.0f;	// CObjAttack::Attack: x 115 / 100
	}

	if (gObjFenrir(lpObj) == TRUE)
	{
		CItem* lpFenrir = &lpObj->pInventory[lpObj->m_btInvenPetPos];

		fValue += (float)(lpFenrir->IsFenrirIncLastAttackDamage() + lpFenrir->IsFenrirIllusion());
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INFINITY_ARROW_STR) == TRUE)
	{
		fValue += lpObj->m_SkillInfo.fInfinityArrowIncRate;
	}

	return (float)(fValue + lpObj->m_PlayerData->m_dAddDamagePercent);
}

// dump 14058AB70: critical damage rate, master 366 and the Expansion of Wizardry mastery with buff 139
float CCharacterStatInfo::GetCriticalDamageRate(LPOBJ lpObj)
{
	float fValue = (float)lpObj->m_CriticalDamage + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncCriticalDamageRate_Monk;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MAGIC_POWER_INC_MAS) == TRUE)
	{
		fValue += lpObj->m_PlayerData->m_MPSkillOpt.iMpsCriticalRateInc;
	}

	return fValue;
}

// dump 14058B0B0: with the 4th tree Protection Shield 623.., the damage a block takes off: 10 x the defense rate (CItem+26, the
// ItemList SuccessfulBlocking copied by Convert 1406B3C4C; read at 14058B110) of a worn shield
float CCharacterStatInfo::GetProtectionShield(LPOBJ lpObj)
{
	CItem * lpShield = &lpObj->pInventory[1];

	if (lpObj->m_PlayerData->m_MPSkillOpt.fMpsProtectionShield > 0.0f && lpShield->IsItem() == TRUE &&
		lpShield->GetDetailItemType() == ITEM_SHIELD && lpShield->m_Durability > 0.0f)
	{
		return (float)(10 * lpShield->m_SuccessfulBlocking);
	}

	return 0.0f;
}

// dump 14058B140: flat damage decrease of a worn mastery / legendary shield (KindA 18 / 47) usable by the Dark Knight
// (m_RequireClass[1], CItem+133): (int)(FormulaData Character 17 of the item level x the item defense)
int CCharacterStatInfo::GetShieldDamageDecrease(LPOBJ lpObj)
{
	CItem * lpShield = &lpObj->pInventory[1];

	// Defect of the original, fixed: the dump only skips an invalid shield (m_IsValidItem, CItem+220) when the byte
	// 14135D328 (g_ConfigRead+0x3A8, 0 in the image and never written) is 1, so a shield whose requirements are not met still
	// gave the bonus
	if (lpShield->m_IsValidItem == false)
	{
		return 0;
	}

	if (lpShield->IsItem() == FALSE || lpShield->GetDetailItemType() != ITEM_SHIELD)
	{
		return 0;
	}

	int iKindA = GetItemKindA(lpShield->m_Type);

	if (iKindA != ITEM_KIND_A_MASTERY_SHIELD && iKindA != ITEM_KIND_A_LEGENDARY_SHIELD)
	{
		return 0;
	}

	if (lpShield->m_RequireClass[CLASS_KNIGHT] == 0 || lpShield->m_Durability <= 0.0f)
	{
		return 0;
	}

	double dArgs[2] = { (double)lpShield->m_Level, (double)lpShield->m_Level };	// 1403FCB60(8, 17, level, level)
	double dValue = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 17, dArgs, 2, dValue);

	return (int)((float)dValue * (float)lpShield->m_Defense);
}

// dump 14058AC80: excellent damage rate, master 369
float CCharacterStatInfo::GetExcellentDamageRate(LPOBJ lpObj)
{
	return (float)lpObj->m_ExcelentDamage + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncExcellentDamageRate_Monk;
}

// dump 14061B3EC..14061B49C: Steel Armor + set options 185 / 282 + 2 x the object defense + side option 1139 +
// muun 2 (muun 9 is asked with the player as target: always 0) + guardian option 2, Solid Protection 1204 with buff 335
int CCharacterStatInfo::GetTotalDefense(LPOBJ lpObj)
{
	double dValue = (double)lpObj->m_PlayerData->m_MPSkillOpt.fMpsSteelArmor + (double)(lpObj->m_PlayerData->m_wSetOpAddDefense2 + 2 * lpObj->m_Defense);

	dValue = g_SkillTree4th.GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_BASE_DEFENSE) + dValue + this->GetMuunValue(lpObj, MUUN_INC_DEFENSE, -1);

	int iValue = (int)(g_ItemOptionTypeMng.GetGuardianOptionValue(lpObj, GUARDIAN_VALUE_OPTION, GUARDIAN_OPT_DEFENSE_PER_LEVEL) + dValue);

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOLID_PROTECTION_ENHANCEMENT) == TRUE)
	{
		iValue = (WORD)iValue + lpObj->m_iSolidProtectionDefense;
	}

	return iValue;
}

// dump 14061AF80
void CCharacterStatInfo::GCStatInfoSend(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;
	PMSG_STAT_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_PENTAGRAM, S2C_PENTAGRAM_STAT_INFO, sizeof(pMsg));

	pMsg.btDamageDecrease = lpObj->DamageMinus + this->GetMuunValue(lpObj, MUUN_DEC_ENEMY_DAMAGE_NONPVP, -1);
	pMsg.wDamageDecrease = lpObj->m_iDamageDecrease;
	pMsg.fDoubleDamageRate = gObjCalCharacter.GetDoubleDamageRate(lpObj);
	pMsg.btReflectDamage = lpObj->DamageReflect + gObjGetTotalValueOfEffect(lpObj, 123);	// Reflection Barrier rate
	pMsg.fMonsterKillLife = this->GetMonsterKillLife(lpObj);
	pMsg.fMonsterKillMana = this->GetMonsterKillMana(lpObj);
	pMsg.fCriticalDamageRate = this->GetCriticalDamageRate(lpObj);
	pMsg.fExcellentDamageRate = this->GetExcellentDamageRate(lpObj);
	pMsg.wCriticalDamage = (int)this->GetCriticalDamage(lpObj);
	pMsg.wExcellentDamage = (int)this->GetExcellentDamage(lpObj);
	pMsg.wSkillDamage = this->GetSkillDamage(lpObj);
	pMsg.wAddDefense = (int)this->GetAddDefense(lpObj);
	pMsg.fIgnoreDefenseRate = this->GetIgnoreDefenseRate(lpObj);
	pMsg.fLifeRecovery = this->GetLifeRecovery(lpObj);
	pMsg.fManaRecovery = this->GetManaRecovery(lpObj);
	pMsg.fStunRate = (float)lpData->m_iExtOptStunRate;	// 14058B060
	pMsg.fStunResistance = (float)lpData->m_Resistance_Stun;
	pMsg.fTripleDamageRate = this->GetTripleDamageRate(lpObj);
	pMsg.fTripleDamageRate2 = pMsg.fTripleDamageRate;
	pMsg.fProtectionShield = this->GetProtectionShield(lpObj);

	for (int i = 0; i < 5; i++)
	{
		pMsg.wAddStat[i][0] = this->GetAddStat(lpObj, i, 1);
		pMsg.wAddStat[i][1] = this->GetAddStat(lpObj, i, 2);
	}

	pMsg.btAGReduceRate = lpData->m_btAGReduceRate;
	pMsg.fMonsterKillSD = this->GetMonsterKillSD(lpObj);
	pMsg.wIgnoreSDRate = lpData->m_JewelOfHarmonyEffect.HJOpAddIgnoreSDRate;
	pMsg.fSDRecovery = this->GetSDRecovery(lpObj);
	pMsg.fFullManaRecoveryRate = (float)lpData->m_WingExcOption.iWingOpRecoveryMana + lpData->m_MPSkillOpt.iMpsRecoverManaRate +	// 14058B430
		lpData->m_MPSkillOpt.iMpsRecoverManaRate_Monk + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_FULL_MANA_RECOVERY_RATE);
	pMsg.fFullLifeRecoveryRate = (float)lpData->m_WingExcOption.iWingOpRecoveryHP + lpData->m_MPSkillOpt.iMpsRecoverHPRate +	// 14058B460
		lpData->m_MPSkillOpt.iMpsRecoverHPRate_Monk + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_FULL_LIFE_RECOVERY_RATE);
	pMsg.fFullSDRecoveryRate = lpData->m_MPSkillOpt.iMpsRecoverSDRate + lpData->m_MPSkillOpt.iMpsRecoverSDRate_Monk;
	pMsg.fAGRecovery = (float)this->GetAGRecovery(lpObj);
	pMsg.fDamageReduction = this->GetDamageReduction(lpObj);

	// 14058B850: 4th tree Shield Block 625.. + the block seed of a worn shield
	CItem * lpShield = &lpObj->pInventory[1];

	if (lpShield->IsItem() == TRUE && lpShield->m_IsValidItem == true && lpShield->GetDetailItemType() == ITEM_SHIELD && lpShield->m_Durability > 0.0f)
	{
		pMsg.fShieldBlock = lpData->m_MPSkillOpt.fMpsShieldBlock + (float)this->GetSeedBlockValue(lpObj);
	}

	// 14058B900: 4th tree Weapon Block 624.. with a weapon in the right hand that has durability
	if (lpData->m_MPSkillOpt.fMpsWeaponBlock > 0.0f && lpObj->pInventory[0].IsItem() == TRUE && lpObj->pInventory[0].m_Durability > 0.0f)
	{
		pMsg.fWeaponBlock = lpData->m_MPSkillOpt.fMpsWeaponBlock;
	}

	pMsg.fAbsorbLife = lpData->m_MPSkillOpt.fMpsAbsorbLife;	// 14058B980
	pMsg.fAbsorbShield = lpData->m_MPSkillOpt.fMpsAbsorbShield;	// 14058B9A0
	pMsg.wSDRatio = lpData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SD_RATIO];
	pMsg.wSDDecrease = lpData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SD_DECREASE];
	pMsg.fReturnDamageRate = this->GetReturnDamageRate(lpObj);
	pMsg.fDamageIncrease = this->GetDamageIncrease(lpObj);
	pMsg.fManaReduction = lpData->m_MPSkillOpt.iMpsDecreaseMana + lpData->m_MPSkillOpt.iMpsDecreaseMana_Monk;
	pMsg.wZenRate = this->GetZenRate(lpObj);

	// 14058C490..14058C710: Nuke / Bolt / Wide Area
	for (int i = 0; i < 3; i++)
	{
		pMsg.Extra[i].iAttack = (int)g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_POWER + i) + lpData->m_wSetExtraAttack + lpData->m_iLegendaryExtraAttack[i];
		pMsg.Extra[i].fCriticalRate = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_CRITICAL_RATE) + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_CRITICAL_RATE + i) + lpData->m_wSetExtraCriticalRate;
		pMsg.Extra[i].fExcellentRate = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_EXCELLENT_RATE) + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_EXCELLENT_RATE + i) + lpData->m_wSetExtraExcellentRate;
		pMsg.Extra[i].fDoubleRate = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_DOUBLE_DAMAGE_RATE) + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_DOUBLE_RATE + i) + lpData->m_wSetExtraDoubleRate;
		pMsg.Extra[i].fTripleRate = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_NUKE_TRIPLE_RATE + i);
	}

	pMsg.iExtraDefense = (int)((float)lpObj->m_iExtraDefense + g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_EXTRA_DEFENSE)) + lpData->m_wSetExtraDefense;	// 14058C730
	pMsg.iWingCoreDamageReduce = g_WingCoreSystem.GetOption(lpObj, WINGCORE_OPT_DAMAGE_REDUCE);	// 14058C760
	pMsg.iDamageCorrection = lpObj->m_iDamageCorrection;	// 14058C770, obj+4980 (growth wings, CalcCharacter)
	pMsg.wTotalDefense = this->GetTotalDefense(lpObj);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 1406BE140 bitmask 0x200000004002: weapons, mastery weapons and legendary weapons
static bool IsCombatPowerWeapon(CItem * lpItem)
{
	if (lpItem->IsItem() == FALSE)
	{
		return false;
	}

	int iKindA = GetItemKindA(lpItem->m_Type);

	return iKindA == ITEM_KIND_A_WEAPON || iKindA == ITEM_KIND_A_MASTERY_WEAPON || iKindA == ITEM_KIND_A_LEGENDARY_WEAPON;
}

// dump 14058BD10 (jump tables 14058BF7B / 14058C054): the weapon strengthener of the hand by CItem::GetDetailItemType, each one
// only when above 0; the left short sword counts half, the spear Lance PowUp and the hammer only in the right hand
static int GetCombatPowerStrengthener(_MASTERLEVEL_PASSIVE_SKILL_OPTION * lpOpt, int iDetailType, bool bRight)
{
	float fValue[2] = { 0.0f, 0.0f };

	switch (iDetailType)
	{
		case ITEM_TWOHAND_SWORD:		fValue[0] = lpOpt->iMpsTwoHandSwordAddDamage; fValue[1] = lpOpt->fMpsTwoHandSword2AddDamage; break;
		case ITEM_ONEHAND_SWORD:		fValue[0] = lpOpt->iMpsSwordAddDamage; fValue[1] = lpOpt->fMpsBladeAddDamage; break;
		case ITEM_MACE:					fValue[0] = lpOpt->iMpsScultAddDamage; break;
		case ITEM_SPEAR:				fValue[0] = lpOpt->iMpsSpearAddDamage; fValue[1] = bRight ? lpOpt->fMpsLanceAddDamage : 0.0f; break;
		case ITEM_DARKLORD_SCEPTER:		fValue[0] = lpOpt->iMpsAddCeptorDamage; break;
		case ITEM_RAGEFIGHTER_WEAPON:	fValue[0] = lpOpt->iMpsMonkWeaponDamage; break;
		case ITEM_SHORT_SWORD:
			if (bRight == false)
			{
				return (lpOpt->fMpsShortSwordAddDamage > 0.0f) ? (int)(lpOpt->fMpsShortSwordAddDamage * 0.5 + 0.0) : 0;
			}

			fValue[0] = lpOpt->fMpsShortSwordAddDamage;
			break;
		case ITEM_HAMMER:				fValue[0] = bRight ? lpOpt->fMpsHammerAddDamage : 0.0f; break;
	}

	int iValue = 0;

	for (int i = 0; i < 2; i++)
	{
		if (fValue[i] > 0.0f)
		{
			iValue = (int)((float)iValue + fValue[i]);
		}
	}

	return iValue;
}

// dump 14058BD10: attack damage range of the combat power (C5:10): the right hand (both with two weapons of ItemKindA 1 / 14 / 45,
// the left one alone without a right item), set options 165 / 166 / 168 / 186 and the earring attack (again, CalcCharacter has
// them already), muun attack 1 / 8 / 22 and max attack 7 / 14, the weapon strengtheners (half of each hand with two weapons of the
// groups 0..3), Attack Power Increase, Command Attack Increase (Dark Lord with a scepter), the 3rd wing passive (and 2.5 wings),
// 4th tree side option 1141, Satan / Demon % and effect 14
void CCharacterStatInfo::GetCombatPowerDamage(LPOBJ lpObj, int & iMin, int & iMax)
{
	if (lpObj->Type != OBJ_USER || gObjCalCharacter.IsCombatPowerClass(lpObj->Class) == false)
	{
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;
	_MASTERLEVEL_PASSIVE_SKILL_OPTION * lpOpt = &lpData->m_MPSkillOpt;
	CItem * Right = &lpObj->pInventory[0];
	CItem * Left = &lpObj->pInventory[1];
	CItem * Wing = &lpObj->pInventory[7];

	iMin = lpObj->m_AttackDamageMinRight;
	iMax = lpObj->m_AttackDamageMaxRight;

	bool bTwoWeapons = Right->m_Type >= 0 && Right->m_Type < ITEMGET(4,0) && Left->m_Type >= 0 && Left->m_Type < ITEMGET(4,0) &&
		Right->m_IsValidItem == true && Left->m_IsValidItem == true;

	if (Right->IsItem() == TRUE)
	{
		if (IsCombatPowerWeapon(Right) == true && IsCombatPowerWeapon(Left) == true)
		{
			iMin = lpObj->m_AttackDamageMinRight + lpObj->m_AttackDamageMinLeft;
			iMax = lpObj->m_AttackDamageMaxRight + lpObj->m_AttackDamageMaxLeft;
		}
	}
	else if (IsCombatPowerWeapon(Left) == true)
	{
		iMin = lpObj->m_AttackDamageMinLeft;
		iMax = lpObj->m_AttackDamageMaxLeft;
	}

	int iSet = lpData->SetOpAddDamage + lpData->SetOpAddAttackDamage;

	iMin += iSet + lpData->SetOpAddMinAttackDamage;
	iMax += iSet + lpData->SetOpAddMaxAttackDamage;

	int iMuun = this->GetMuunValue(lpObj, MUUN_INC_ATTACK_POWER, MUUN_INC_ATTACK_POWER_NONPVP) + this->GetMuunValue(lpObj, MUUN_INC_ATTACK_POWER_PVP, -1);

	iMin += iMuun;
	iMax += iMuun + this->GetMuunValue(lpObj, MUUN_INC_MAX_ATTACK_POWER, MUUN_INC_MAX_ATTACK_POWER_NONPVP);

	int iLeftAdd = GetCombatPowerStrengthener(lpOpt, Left->GetDetailItemType(), false);
	int iRightAdd = GetCombatPowerStrengthener(lpOpt, Right->GetDetailItemType(), true);

	if (bTwoWeapons == true)
	{
		double dAdd = iRightAdd * 0.5 + iLeftAdd * 0.5;

		iMin = (int)(iMin + dAdd);
		iMax = (int)(iMax + dAdd);
	}
	else
	{
		iMin += iRightAdd + iLeftAdd;
		iMax += iRightAdd + iLeftAdd;
	}

	if (lpOpt->iMpsAddPhysicDamage > 0.0f)
	{
		iMin = (int)((float)iMin + lpOpt->iMpsAddPhysicDamage);
		iMax = (int)((float)iMax + lpOpt->iMpsAddPhysicDamage);
	}

	if (lpObj->Class == CLASS_DARKLORD && lpOpt->iMpsAddControlAttack > 0.0f &&
		(Right->GetDetailItemType() == ITEM_DARKLORD_SCEPTER || Left->GetDetailItemType() == ITEM_DARKLORD_SCEPTER))
	{
		int iAdd = (int)((float)this->GetAddStat(lpObj, 4, 3) / lpOpt->iMpsAddControlAttack);	// 14058C1F1: total command

		iMin += iAdd;
		iMax += iAdd;
	}

	// dump 140699EE0: 3rd wings (13) and 2.5 wings (22), both for DK / MG / DL / RF / Slayer / Crusader
	if (Wing->IsItem() == TRUE && Wing->m_IsValidItem == true && GetItemKindA(Wing->m_Type) == ITEM_KIND_A_WING)
	{
		int iKindB = GetItemKindB(Wing->m_Type);

		switch (lpObj->Class)
		{
			case CLASS_KNIGHT: case CLASS_MAGUMSA: case CLASS_DARKLORD: case CLASS_RAGEFIGHTER: case CLASS_SLAYER: case CLASS_CRUSADER:
				if (iKindB == ITEM_KIND_B_WING_3RD)
				{
					iMin = (int)((float)iMin + lpOpt->iMpsAddWingDamage);
					iMax = (int)((float)iMax + lpOpt->iMpsAddWingDamage);
				}
				else if (iKindB == ITEM_KIND_B_WING_2_5)	// 14058C2A5: 4th tree side options (C4thSkillTree::Calc4thWingSideOption)
				{
					iMin = (int)((float)iMin + lpOpt->fMpsAdd4thWingDamage);
					iMax = (int)((float)iMax + lpOpt->fMpsAdd4thWingDamage);
				}
				break;
		}
	}

	float fSide = g_SkillTree4th.GetSideOptionValue(lpObj, SKILLTREE4TH_SIDE_DAMAGE);

	iMin = (int)((float)iMin + fSide);
	iMax = (int)((float)iMax + fSide);

	if (gObjSatanSprite(lpObj) == TRUE)	// dump 14066B6B0
	{
		iMin += iMin * g_ConfigRead.pet.SatanAddDamage / 100;
		iMax += iMax * g_ConfigRead.pet.SatanAddDamage / 100;
	}

	if (gObjDemonSprite(lpObj) == TRUE)	// dump 14066B710
	{
		iMin += iMin * g_ConfigRead.pet.DemonAddDamage / 100;
		iMax += iMax * g_ConfigRead.pet.DemonAddDamage / 100;
	}

	int iEffect = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_MELEEDAMAGE);

	iMin += iEffect;
	iMax += iEffect;
}

// dump 14060B3E0
void CCharacterStatInfo::GCCombatPowerSend(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || gObjCalCharacter.IsCombatPowerClass(lpObj->Class) == false)
	{
		return;
	}

	PMSG_COMBAT_POWER pMsg;
	int iMin = 0;
	int iMax = 0;

	this->GetCombatPowerDamage(lpObj, iMin, iMax);
	PHeadSubSetB((LPBYTE)&pMsg, S2C_PENTAGRAM, S2C_PENTAGRAM_COMBAT_POWER, sizeof(pMsg));
	pMsg.iAttackDamageMin = iMin;
	pMsg.iAttackDamageMax = iMax;
	pMsg.iCombatPowerAttackDamage = lpObj->m_iCombatPowerAttackDamage;
	pMsg.iCombatPower = lpObj->m_iCombatPower;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 14061B750: C5:57 with the added stats and the mana recovery (CGLevelUpPointAdd)
void CCharacterStatInfo::GCStatPointInfoSend(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_STAT_POINT_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_PENTAGRAM, 0x57, sizeof(pMsg));

	for (int i = 0; i < 5; i++)
	{
		pMsg.wAddStat[i][0] = this->GetAddStat(lpObj, i, 1);
		pMsg.wAddStat[i][1] = this->GetAddStat(lpObj, i, 2);
	}

	pMsg.fManaRecovery = this->GetManaRecovery(lpObj);
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 14061B4D0
void CCharacterStatInfo::GCElementalStatInfoSend(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PENTAGRAM_OPTION * lpOpt = &lpObj->m_PlayerData->m_PentagramOptions;
	PMSG_ELEMENTAL_STAT_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_PENTAGRAM, S2C_PENTAGRAM_ELEMENTAL_STAT_INFO, sizeof(pMsg));

	// 14058C780 / 14058C820: muun 18 (and 20 for PvM), ability card 47
	float fCard = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_PENTAGRAM_ATTACK);
	int iMuun = this->GetMuunValue(lpObj, MUUN_INC_PENTAGRAM_DAMAGE, MUUN_INC_PENTAGRAM_DAMAGE_NONPVP);

	pMsg.iAttackMin = (int)((float)(lpObj->m_iPentagramAttackMin + iMuun) + fCard);
	pMsg.iAttackMax = (int)((float)(lpObj->m_iPentagramAttackMax + iMuun) + fCard);
	iMuun = this->GetMuunValue(lpObj, MUUN_INC_PENTAGRAM_DAMAGE, -1);
	pMsg.iAttackMinPvP = (int)((float)(lpObj->m_iPentagramAttackMinPvP + iMuun) + fCard);
	pMsg.iAttackMaxPvP = (int)((float)(lpObj->m_iPentagramAttackMaxPvP + iMuun) + fCard);
	pMsg.iAttackRate = lpObj->m_iPentagramAttackRating;
	pMsg.iAttackRatePvP = lpObj->m_iPentagramAttackRatingPvP;

	// 14058C8E0: muun 19 (and 21 for PvM), "DEF added to elemental DEF +5%" options 26 / 42 / 68, ability card 4
	pMsg.iDefense = lpObj->m_iPentagramDefense + this->GetMuunValue(lpObj, MUUN_INC_PENTAGRAM_DEFENSE, MUUN_INC_PENTAGRAM_DEFENSE_NONPVP);
	pMsg.iDefensePvP = lpObj->m_iPentagramDefensePvP + this->GetMuunValue(lpObj, MUUN_INC_PENTAGRAM_DEFENSE, -1);

	static const int s_iDefenseOption[3] = { 26, 42, 68 };

	for (int i = 0; i < 3; i++)
	{
		if (g_PentagramSystem.IsOptionActive(lpObj, s_iDefenseOption[i]) == true)
		{
			int iValue = (int)((double)(2 * lpObj->m_Defense) * 0.05);

			pMsg.iDefense += iValue;
			pMsg.iDefensePvP += iValue;
		}
	}

	fCard = g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_ELEMENTAL_DEFENSE);
	pMsg.iDefense = (int)((float)pMsg.iDefense + fCard);
	pMsg.iDefensePvP = (int)((float)pMsg.iDefensePvP + fCard);
	pMsg.iDefenseRate = lpObj->m_iPentagramDefenseRating;
	pMsg.iDefenseRatePvP = lpObj->m_iPentagramDefenseRatingPvP;

	PMSG_STAT_INFO_ERRTEL * lpRank2[4] = { &pMsg.Anger2, &pMsg.Integrity2, &pMsg.Blessing2, &pMsg.Divinity2 };
	static const int s_iRank2Kind[4] = { ERRTEL_ANGER, ERRTEL_INTEGRITY, ERRTEL_BLESSING, ERRTEL_DIVINITY };

	for (int i = 0; i < 4; i++)
	{
		lpRank2[i]->iOption = lpOpt->m_Errtel[s_iRank2Kind[i]][1].iOptionNum;
		lpRank2[i]->iValue = lpOpt->m_Errtel[s_iRank2Kind[i]][1].iValue;
	}

	pMsg.iCriticalRate = lpObj->m_iPentagramCriticalRate / 100;

	// 14058CA50: Anger rank 4 (option 1 PvP, 2 PvM) and rank 5, computed as the dump does (rank 5 adds twice the base)
	int iPvM = 100;
	int iPvP = 100;
	PENTAGRAM_ERRTEL_RANK * lpRank = &lpOpt->m_Errtel[ERRTEL_ANGER][3];

	if (lpRank->iOptionNum == 1 && lpRank->iValue > 0) iPvP = lpRank->iValue + 100;
	else if (lpRank->iOptionNum == 2 && lpRank->iValue > 0) iPvM = lpRank->iValue + 100;

	int iRank5 = lpOpt->m_Errtel[ERRTEL_ANGER][4].iValue;

	if (iRank5 > 0)
	{
		iPvM = iRank5 * iPvM / 100 + iPvM * 2;
		iPvP = iRank5 * iPvP / 100 + iPvP * 2;
	}

	pMsg.iAngerDamagePvM = iPvM - 100;
	pMsg.iAngerDamagePvP = iPvP - 100;

	// 14058CB00: Blessing rank 4 (option 1 PvP, 2 PvM) and rank 5
	iPvM = 100;
	iPvP = 100;
	lpRank = &lpOpt->m_Errtel[ERRTEL_BLESSING][3];

	if (lpRank->iOptionNum == 1) iPvP -= lpRank->iValue;
	else if (lpRank->iOptionNum == 2) iPvM -= lpRank->iValue;

	iRank5 = lpOpt->m_Errtel[ERRTEL_BLESSING][4].iValue;

	if (iRank5 > 0)
	{
		iPvP -= iRank5 * iPvP / 100;
		iPvM -= iRank5 * iPvM / 100;
	}

	pMsg.iBlessingReducePvM = 100 - iPvM;
	pMsg.iBlessingReducePvP = 100 - iPvP;

	lpRank = &lpOpt->m_Errtel[ERRTEL_RADIANCE][1];

	if (lpRank->iOptionNum >= 1 && lpRank->iOptionNum <= 2)
	{
		pMsg.iRadiance2[lpRank->iOptionNum - 1] = lpRank->iValue;
	}

	lpRank = &lpOpt->m_Errtel[ERRTEL_RADIANCE][2];

	if (lpRank->iOptionNum >= 1 && lpRank->iOptionNum <= 5)
	{
		pMsg.iRadiance3[lpRank->iOptionNum - 1] = lpRank->iValue;
	}

	if (g_PentagramSystem.IsOptionActive(lpObj, 28) == true) pMsg.iDodgeRate += 5;
	if (g_PentagramSystem.IsOptionActive(lpObj, 41) == true) pMsg.iDodgeRate2 += 5;
	if (g_PentagramSystem.IsOptionActive(lpObj, 67) == true) pMsg.iDodgeRate2 += 5;
	if (g_PentagramSystem.IsOptionActive(lpObj, 29) == true) pMsg.iElementalDamage += 30;
	if (g_PentagramSystem.IsOptionActive(lpObj, 30) == true) pMsg.iElementalDefense += 30;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}
