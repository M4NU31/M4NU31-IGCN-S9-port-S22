//////////////////////////////////////////////////////////////////////
// CharacterStatInfo.h
// S22 character stat detail window: client 61:94 (dump ProtocolCore 1405CA8B0) answers C5:05 (dump 14061AF80, 247 bytes)
// and C5:58 (dump 14061B4D0, 140 bytes). Both are also sent after a buff is added or removed (dump 140308B10 / 140309490);
// C5:05 at the end of CalcCharacter (after the attack speed) and C5:58 at the end of the elemental calculation (1405891D0).
// The combat power C5:10 (dump 14060B3E0, 20 bytes) goes with C5:05 at the end of CalcCharacter and after a buff change.
// The values come from the getters 140588xxx..14058Cxxx of the dump CalcCharacter.
#ifndef CHARACTERSTATINFO_H
#define CHARACTERSTATINFO_H

#include "prodef.h"

class OBJECTSTRUCT;

#pragma pack (1)
struct PMSG_STAT_INFO_EXTRA	// 24 bytes, extra damage of a skill kind (Nuke / Bolt / Wide Area, dump 14058C490..14058C710)
{
	int iReserved;	// 0: always 0
	int iAttack;	// 4: ability card power + set option 307 + legendary bonus attack
	float fCriticalRate;	// 8: ability card extra critical rate + the kind one + set option 297
	float fExcellentRate;	// 12
	float fDoubleRate;	// 16
	float fTripleRate;	// 20: only the ability card of the kind
};

struct PMSG_STAT_INFO	// C1 C5:05, 247 bytes (dump 14061AF80)
{
	PBMSG_HEAD2 h;	// 0
	WORD wCriticalDamage;	// 4: 14058ABD0
	WORD wExcellentDamage;	// 6: 14058ACB0
	WORD wSkillDamage;	// 8: 14058AD30
	WORD wAddDefense;	// 10: 14058B220
	WORD wAddStat[5][2];	// 12: 1406A13C0 strength, agility, vitality, energy, command; [0] 4th tree points + master, [1] items + card
	WORD wSDRatio;	// 32: harmony option SD ratio
	WORD wIgnoreSDRate;	// 34: Jewel of Harmony ignore SD rate
	WORD wSDDecrease;	// 36: harmony option SD decrease
	WORD wZenRate;	// 38: 14058BB40
	float fIgnoreDefenseRate;	// 40: 14058AEC0
	float fLifeRecovery;	// 44: 140588850
	float fManaRecovery;	// 48: 1405886B0
	float fStunRate;	// 52: 14058B060
	float fStunResistance;	// 56
	float fTripleDamageRate;	// 60: 14058B080
	float fProtectionShield;	// 64: 14058B0B0
	float fMonsterKillLife;	// 68: 140588E70
	float fMonsterKillMana;	// 72: 140589000
	float fMonsterKillSD;	// 76: 140589190
	float fSDRecovery;	// 80: 140588D20
	float fFullManaRecoveryRate;	// 84: 14058B430
	float fFullLifeRecoveryRate;	// 88: 14058B460
	float fFullSDRecoveryRate;	// 92
	float fAGRecovery;	// 96: 140588BF0
	float fDamageReduction;	// 100: 14058B490
	float fShieldBlock;	// 104: 14058B850
	float fWeaponBlock;	// 108: 14058B900
	float fAbsorbLife;	// 112: 14058B980
	float fAbsorbShield;	// 116: 14058B9A0
	float fReturnDamageRate;	// 120: 14058B9C0
	float fDamageIncrease;	// 124: 14058BA10
	float fManaReduction;	// 128
	float fCriticalDamageRate;	// 132: 14058AB70
	float fExcellentDamageRate;	// 136: 14058AC80
	float fDoubleDamageRate;	// 140: 14058B2C0
	float fTripleDamageRate2;	// 144: 14058B080 again
	BYTE btDamageDecrease;	// 148: 14058B010
	WORD wDamageDecrease;	// 149: 14058B050
	BYTE btAGReduceRate;	// 151
	BYTE btReflectDamage;	// 152: 14058BCF0
	PMSG_STAT_INFO_EXTRA Extra[3];	// 153
	int iExtraDefense;	// 225: 14058C730
	int iReserved1;	// 229
	int iWingCoreDamageReduce;	// 233: 14058C760
	int iReserved2;	// 237
	int iDamageCorrection;	// 241: 14058C770
	WORD wTotalDefense;	// 245
};

struct PMSG_STAT_INFO_ERRTEL	// rank option of an errtel: number and value
{
	int iOption;
	int iValue;
};

struct PMSG_ELEMENTAL_STAT_INFO	// C1 C5:58, 140 bytes (dump 14061B4D0)
{
	PBMSG_HEAD2 h;	// 0
	int iAttackMin;	// 4: 14058C780 (PvM)
	int iAttackMax;	// 8
	int iAttackMinPvP;	// 12: 14058C820
	int iAttackMaxPvP;	// 16
	int iAttackRate;	// 20: 14058C8C0
	int iAttackRatePvP;	// 24
	int iDefense;	// 28: 14058C8E0
	int iDefensePvP;	// 32
	int iDefenseRate;	// 36: 14058CA30
	int iDefenseRatePvP;	// 40
	PMSG_STAT_INFO_ERRTEL Anger2;	// 44: rank 2 of the errtels (PlayerData+44272 / +44344 / +44308 / +44384)
	PMSG_STAT_INFO_ERRTEL Integrity2;	// 52
	PMSG_STAT_INFO_ERRTEL Blessing2;	// 60
	PMSG_STAT_INFO_ERRTEL Divinity2;	// 68
	int iCriticalRate;	// 76: elemental critical rate / 100
	int iAngerDamagePvM;	// 80: 14058CA50, Anger rank 4 / 5
	int iAngerDamagePvP;	// 84
	int iBlessingReducePvM;	// 88: 14058CB00, Blessing rank 4 / 5
	int iBlessingReducePvP;	// 92
	int iRadiance2[2];	// 96: Radiance rank 2 value by option 1 / 2 (PlayerData+44424 / +44428)
	int iRadiance3[5];	// 104: Radiance rank 3 value by option 1..5 (PlayerData+44440 / +44444)
	int iDodgeRate;	// 124: pentagram option 28
	int iDodgeRate2;	// 128: options 41 / 67
	int iElementalDamage;	// 132: option 29
	int iElementalDefense;	// 136: option 30
};
struct PMSG_COMBAT_POWER	// C1 C5:10, 20 bytes (dump 14060B3E0)
{
	PBMSG_HEAD2 h;	// 0
	int iAttackDamageMin;	// 4: 14058BD10
	int iAttackDamageMax;	// 8
	int iCombatPowerAttackDamage;	// 12: obj+2668
	int iCombatPower;	// 16: obj+2664
};

struct PMSG_STAT_POINT_INFO	// C1 C5:57, 28 bytes (dump 14061B750): sent after a level up point is added
{
	PBMSG_HEAD2 h;	// 0
	WORD wAddStat[5][2];	// 4: 1406A13C0 strength, agility, vitality, energy, command; [0] type 1, [1] type 2
	float fManaRecovery;	// 24: 1405886B0
};
#pragma pack ()

static_assert(sizeof(PMSG_STAT_POINT_INFO) == 28, "S22 C5:57 must be 28 bytes");

static_assert(sizeof(PMSG_COMBAT_POWER) == 20, "S22 C5:10 must be 20 bytes");
static_assert(sizeof(PMSG_STAT_INFO_EXTRA) == 24, "S22 C5:05 extra damage entry must be 24 bytes");
static_assert(sizeof(PMSG_STAT_INFO) == 247, "S22 C5:05 must be 247 bytes");
static_assert(sizeof(PMSG_ELEMENTAL_STAT_INFO) == 140, "S22 C5:58 must be 140 bytes");

class CCharacterStatInfo
{
public:
	void GCStatInfoSend(int aIndex);	// dump 14061AF80
	void GCElementalStatInfoSend(int aIndex);	// dump 14061B4D0
	void GCCombatPowerSend(int aIndex);	// dump 14060B3E0
	void GCStatPointInfoSend(int aIndex);	// dump 14061B750
	int GetAddStat(OBJECTSTRUCT * lpObj, int iStat, int iType);	// dump 1406A13C0, also used by the master skills (Bless 140518A90)
	float GetLifeRecovery(OBJECTSTRUCT * lpObj, BYTE btRest = 0);	// dump 140588850, btRest = m_Rest (gObjRestPotionFill 140688D40)
	float GetManaRecovery(OBJECTSTRUCT * lpObj);	// dump 1405886B0, also gObjRestPotionFill 140688E0E
	int GetShieldDamageDecrease(OBJECTSTRUCT * lpObj);	// dump 14058B140, added by CalcCharacter to m_iDamageDecrease (140581E85)
	int GetAGRecovery(OBJECTSTRUCT * lpObj);	// dump 140588BF0, also gObjManaPotionFill 140688C10

private:
	int GetMuunValue(OBJECTSTRUCT * lpObj, int iOptType, int iOptType2);	// dump 140551030
	int GetSeedBlockValue(OBJECTSTRUCT * lpObj);	// dump 1404E6470
	float GetCriticalDamage(OBJECTSTRUCT * lpObj);	// dump 14058ABD0
	float GetExcellentDamage(OBJECTSTRUCT * lpObj);	// dump 14058ACB0
	int GetSkillDamage(OBJECTSTRUCT * lpObj);	// dump 14058AD30
	float GetAddDefense(OBJECTSTRUCT * lpObj);	// dump 14058B220
	float GetProtectionShield(OBJECTSTRUCT * lpObj);	// dump 14058B0B0
	int GetZenRate(OBJECTSTRUCT * lpObj);	// dump 14058BB40
	float GetIgnoreDefenseRate(OBJECTSTRUCT * lpObj);	// dump 14058AEC0
	float GetTripleDamageRate(OBJECTSTRUCT * lpObj);	// dump 14058B080
	float GetMonsterKillLife(OBJECTSTRUCT * lpObj);	// dump 140588E70
	float GetMonsterKillMana(OBJECTSTRUCT * lpObj);	// dump 140589000
	float GetMonsterKillSD(OBJECTSTRUCT * lpObj);	// dump 140589190
	float GetSDRecovery(OBJECTSTRUCT * lpObj);	// dump 140588D20
	float GetDamageReduction(OBJECTSTRUCT * lpObj);	// dump 14058B490
	float GetReturnDamageRate(OBJECTSTRUCT * lpObj);	// dump 14058B9C0
	float GetDamageIncrease(OBJECTSTRUCT * lpObj);	// dump 14058BA10
	float GetCriticalDamageRate(OBJECTSTRUCT * lpObj);	// dump 14058AB70
	float GetExcellentDamageRate(OBJECTSTRUCT * lpObj);	// dump 14058AC80
	void GetCombatPowerDamage(OBJECTSTRUCT * lpObj, int & iMin, int & iMax);	// dump 14058BD10
	int GetTotalDefense(OBJECTSTRUCT * lpObj);	// dump 14061B3EC..14061B49C
};

extern CCharacterStatInfo g_CharacterStatInfo;

#endif
