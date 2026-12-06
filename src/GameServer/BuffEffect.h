// BuffEffect.h: interface for the CBuffEffect class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_BUFFEFFECT_H__F0F1694E_8F69_4585_A186_C80F6AB2BE61__INCLUDED_)
#define AFX_BUFFEFFECT_H__F0F1694E_8F69_4585_A186_C80F6AB2BE61__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "BuffScriptLoader.h"
#include <map>

typedef OBJECTSTRUCT* LPOBJECTSTRUCT;

enum EFFECTTYPE_DEFINE
{
	EFFECTTYPE_NONE = 0x0,
	EFFECTTYPE_ATTACKSPEED = 0x1,
	EFFECTTYPE_IMPROVE_DAMAGE = 0x2,
	EFFECTTYPE_IMPROVE_DEFENSE = 0x3,
	EFFECTTYPE_HP = 0x4,
	EFFECTTYPE_MANA = 0x5,
	EFFECTTYPE_EXPERIENCE = 0x6,
	EFFECTTYPE_ITEMDROPRATE = 0x7,
	EFFECTTYPE_EXPERIENCE_ZERO = 0x8,
	EFFECTTYPE_STRENGTH = 0x9,
	EFFECTTYPE_DEXTERITY = 0xa,
	EFFECTTYPE_VITALITY = 0xb,
	EFFECTTYPE_ENERGY = 0xc,
	EFFECTTYPE_LEADERSHIP = 0xd,
	EFFECTTYPE_MELEEDAMAGE = 0xe,
	EFFECTTYPE_MAGICDAMAGE = 0xf,
	EFFECTTYPE_MAPMOVEFREE = 0x10,
	EFFECTTYPE_CRITICAL_DMG = 0x11,
	EFFECTTYPE_GIVE_DMG_TICK = 0x12,
	EFFECTTYPE_POISON_DMG_TICK = 0x13,
	EFFECTTYPE_REDUCE_MOVE_SPEED = 0x14,
	EFFECTTYPE_IMPROVE_MELEE_DEFENSE = 0x15,
	EFFECTTYPE_IMPROVE_MAGIC_DEFENSE = 0x16,
	EFFECTTYPE_DECREASE_DEFENSE = 0x17,
	EFFECTTYPE_DAMAGEREFLECT = 0x18,
	EFFECTTYPE_SLEEP = 0x19,
	EFFECTTYPE_REDUCE_ATTACK_RATE = 0x1a,
	EFFECTTYPE_CURSED_DAMAGE = 0x1b,
	EFFECTTYPE_MELEE_DEFENSE_DOWN_MANA = 0x1c,
	EFFECTTYPE_CURSED_ATTACKDOWN = 0x1d,
	EFFECTTYPE_CURSED_DEFENSEDOWN = 0x1e,
	EFFECTTYPE_BERSERKER_UP = 0x1f,
	EFFECTTYPE_BERSERKER_DOWN = 0x20,
	EFFECTTYPE_MAGICPOWER_INC = 0x21,
	EFFECTTYPE_MAGICPOWERMAX_INC = 0x22,
	EFFECTTYPE_IMPROVE_DAMAGE_PER = 0x33,
	EFFECTTYPE_ABSORB_DAMAGE = 0x34,
	EFFECTTYPE_RECOVERY_HP = 0x35,
	EFFECTTYPE_RECOVERY_MANA = 0x36,
	EFFECTTYPE_CRITICALDAMAGE = 0x37,
	EFFECTTYPE_EXCELLENTDAMAGE = 0x38,
	EFFECTTYPE_POWER_UP = 0x39,
	EFFECTTYPE_GUARD_UP = 0x3a,
	EFFECTTYPE_AG_RECOVERY_UP = 0x3b,
	EFFECTTYPE_VULCANUS_EXPERIENCE = 0x3c,
	EFFECTTYPE_VULCANUS_ITEMDROPRATE = 0x3d,
	EFFECTTYPE_GUARD_EXPNITEM = 0x3e,
	EFFECTTYPE_PROTECT_ITEM = 0x3f,
	EFFECTTYPE_ZEN_UP = 0x40,
	EFFECTTYPE_AG_UP = 0x42,
	EFFECTTYPE_SD_UP = 0x43,
	EFFECTTYPE_AG_UP_VALUE = 0x47,
	EFFECTTYPE_SD_UP_VALUE = 0x46,
	EFFECTTYPE_IGNORE_OPPONENT_DEFENSE = 0x48,
	EFFECTTYPE_MONK_VITALITY = 0x49,
	EFFECTTYPE_IMPROVE_DEFENSE_RATE = 0x4A,
	EFFECTTYPE_DECREASE_DEFENSE_RATE = 0x4B,
	EFFECTTYPE_MONK_DECREASE_DEFENSE = 0x4C,
	EFFECTTYPE_ELF_BLESS = 0x4D,
	EFFECTTYPE_BLIND = 0x4E,
	EFFECTTYPE_REDUCE_ATTACK_SPEED = 0x4F,
	EFFECTTYPE_FILLHP = 0x50,
	EFFECTTYPE_REDUCE_HP_HALF = 0x51,
	EFFECTTYPE_REDUCE_MP_HALF = 0x52,
	EFFECTTYPE_REDUCE_SD_HALF = 0x53,
	EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE = 0x54,	// S22 EffectType 84: attack speed -n % (ExtendedOptionSystem option 1, buff 176)
	EFFECTTYPE_ASCENSION_MARK_EXP = 0x57,
	EFFECTTYPE_LIGHT_BLESS_EXP = 0x58,
	EFFECTTYPE_AG_OPPONENT_DECREASE = 0x59,
	EFFECTTYPE_BLEEDING_DMG_TICK = 0x5A,	// S22 effect 90, Bleeding buff 137 (Blood Howling, dump 14056F4F3 / 14056F5FB): GiveDamageEffect
											// on every MonsterAndMsgProc tick, 500 ms (dump 140308A60 / 1403072D0), not in the 1 s list
	EFFECTTYPE_OBSIDIAN = 0x5C,	// S22 effect 92, Obsidian buffs 217 / 220: skill damage (dump 14059B450, read in 14058AD30)
	EFFECTTYPE_WRATH_ATTACK = 0x5D,	// S22 effect 93, Wrath buffs 424 / 425: + all the attack damage (dump 140305690)
	EFFECTTYPE_WRATH_DEFENSE = 0x5E,	// S22 effect 94, Wrath buffs 424 / 425: - defense (dump 140305690)
	EFFECTTYPE_ARMOR_BREAKER = 0x5F,	// S22 effect 95, Armor Breaker buffs 219 / 226: 1/100 % of ignore defense (dump 14057B820)
	EFFECTTYPE_BURST_1 = 0x6B,	// Burst (286)
	EFFECTTYPE_BURST_2 = 0x6C,
	EFFECTTYPE_HASTE_1 = 0x6D,	// Haste (287)
	EFFECTTYPE_HASTE_2 = 0x6E,
	EFFECTTYPE_DEMOLISH_DECREASE_ATTACK = 0x73,	// Demolish buff 321
	EFFECTTYPE_IGNORE_DEFENSE_RATE = 0x75,	// Demolish buff 317
	EFFECTTYPE_SOLID_PROTECTION_CONVERT = 0x77,	// Solid Protection caster: % of the members' damage it takes
	EFFECTTYPE_EVASION = 0x7A,	// S22 effect 122, Evasion buff 214 (652): + % of the defense rate (dump 14057AD90 / 14057B310)
	EFFECTTYPE_ILLUSION_BLADE_ATTACK = 0x7E,	// S22 effect 126 (Lua Buff.Add): flat attack in GetAttackDamage (dump 140572E90)
	EFFECTTYPE_CONTRACT_DAMAGE = 0xA2,	// S22 effect 162 (Lua Buff.Add): + % damage (dump 140572E90 / 140574B90 / 1405760D0)
	EFFECTTYPE_HARMONY_SKILL_ATTACK = 0x66,	// S22 effect 102: + skill attack in PlayerData+0x150 (m_wHarmonyRenewalEffect[HARMONY_EFFECT_SKILL_ATTACK]), players only (dump 1403061CA / 140306FAB)
	EFFECTTYPE_DEATH_ON_CLEAR = 0x68,	// S22 effect 104: when the buff ends the object dies by its lpAttackObj (ClearBuffEffect, dump 140306FE7)
	EFFECTTYPE_LUNEDIL_EXPERIENCE = 0x67,// S22 effect 103, Lunedil's Blessing buffs 248..252 (dump 14030AACB)
	EFFECTTYPE_FREEZING_ATTACK_DELAY = 0x69,	// S22 effect 105, Freezing buff 278 (chilling circle, dump 1400962A6): + ms to the monster attack delay
												// (dump 14042C047 gObjMonsterBaseAct / 14042C786 gObjMonsterTrapAct); no SetBuffEffect case
	EFFECTTYPE_CHILLING_DEFENSE_DOWN = 0x6A,	// S22 effect 106, Chilling buff 274 (chilling circle, dump 14009619A): - flat target defense
												// (dump 14057B8B0 GetTargetDefense); no SetBuffEffect case
	EFFECTTYPE_WHOLE_PIZZA_EXPERIENCE = 0x80,	// S22 effect 128, Whole Pizza buff 420 (dump 14030AA23)
	EFFECTTYPE_EUNICE_EXPERIENCE = 0x9B,	// S22 effect 155, Blessing of Eunice buff 447, 5th class majestic characters (dump 14030AA54)
	EFFECTTYPE_ANNIVERSARY_EXPERIENCE = 0x7F,	// S22 effect 127, AnniversaryEvent.xml BuffReward level buffs 349.. (dump 14030A620)
	EFFECTTYPE_ICE_DMG_TICK = 0x59,	// S22 EffectType 89: % of the life per tick (monster skill element 0x17, delay msg 65; dump 14064A494 mov r8b,0x59, ticked by sub_140307280 -> 1403077A0). Same value as the unused EFFECTTYPE_AG_OPPONENT_DECREASE; SetBuffEffect / ClearBuffEffect have no case 0x59
	EFFECTTYPE_DEFENSE_RATE_UP = 0xFD,	// S22 effect 253, BuffOverride.xml: defense + value % (dump 140305D83 / 1403070AA); the
										// dump switches stop at 253 (dump 1403056BB / 1403064D0), so 254 only carries its value
};

// DS -> GS, native GS3082C0 / DS1EEF0:32 bytes with signed64-bit absolute Unix seconds at+24.
// ExpireDate0 is already expired, not a permanent-buff sentinel; -10 is only a direct runtime duration elsewhere.
struct PMSG_ANS_PERIODBUFF_SELECT
{
	PBMSG_HEAD2 h;	// C1:E4:03
	WORD wUserIndex;
	char szCharacterName[MAX_ACCOUNT_LEN+1];
	BYTE btResultCode;
	WORD wBuffIndex;
	BYTE btEffectType1;
	BYTE btEffectType2;
	time_t lExpireDate;
};

class CBuffEffect  
{
public:
	CBuffEffect();
	virtual ~CBuffEffect();

	void SetBuffEffect(LPOBJECTSTRUCT lpObj, BYTE EffectType, int EffectValue);
	void ClearBuffEffect(LPOBJECTSTRUCT lpObj, BYTE EffectType, int EffectValue);
	// S22 sub_140307280: full DOUBLE tick value; ordinary damage truncates to INT32, Poison then to BYTE.
	void SetActiveBuffEffect(LPOBJECTSTRUCT lpObj, BYTE EffectType, double EffectValue);
	void SetPrevEffect(LPOBJECTSTRUCT lpObj);
	void SetNextEffect(LPOBJECTSTRUCT lpObj);
	void ClearPrevEffect(LPOBJECTSTRUCT lpObj);
	void SetRateEffect(LPOBJECTSTRUCT lpObj);	// dump 140307D50: EffectType 81 / 84 again during CalcCharacter
	void GiveDamageEffect(LPOBJECTSTRUCT lpObj, int Damage);
	void PoisonEffect(LPOBJECTSTRUCT lpObj, BYTE PoisonRate);
	// S22 sub_1403077A0: DOUBLE percent of current life, with no BYTE narrowing.
	void IceDotEffect(LPOBJECTSTRUCT lpObj, double IceRate);
	void GiveDamageFillHPEffect(LPOBJECTSTRUCT lpObj, int Damage);
	void RequestGuildPeriodBuffInsert(char *szGuildName, _tagPeriodBuffInfo *lpBuffInfo);
	void RequestGuildPeriodBuffDelete(WORD *wBuffIndex, char btGuildCnt);
	void RequestPeriodBuffDelete(OBJECTSTRUCT *lpObj, WORD wBuffIndex);
	void RequestPeriodBuffDelete(char *szName, WORD wBuffIndex);
	void RequestPeriodBuffInsert(OBJECTSTRUCT *lpObj, _tagPeriodBuffInfo *lpBuffInfo);
	void RequestPeriodBuffSelect(OBJECTSTRUCT *lpObj);
	void DGPeriodItemExSelect(PMSG_ANS_PERIODBUFF_SELECT* lpMsg, int iSize);	// C1:E4:03, physical32-byte reply, signed epoch-second expiry

private:
};

extern CBuffEffect	g_BuffEffect;

#endif // !defined(AFX_BUFFEFFECT_H__F0F1694E_8F69_4585_A186_C80F6AB2BE61__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

