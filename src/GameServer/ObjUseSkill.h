//////////////////////////////////////////////////////////////////////
// ObjUseSkill.h
#ifndef OBJUSESKILL_H
#define OBJUSESKILL_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "MagicInf.h"
#include "user.h"
#include "MuLua.h"

struct SkillConfig
{
	int SternTime;
	int SwellManaTime;
	int CloakingTime;
	bool CloakingImmortal;	// S22 [SkillInfo], dump gObjUseSkill+0x14 (14058CD00, default 1): no hit from or to a character with the
							// cloaking buff 18 (CGBeattackRecv 140561A80, byte_141EA8CD4)

	int IceArrowTime;
	int CircleShieldDecreaseAG;	// S22 [SkillInfo], Circle Shield 216 / 221 / 222
	int CircleShieldTime;
	int CircleShieldRate;
	int LancerBurstValue;	// S22: 700 / 701 (dump +40)
	int LancerBurstTime;	// dump +44
	int BatFlockDotDamageTime;	// S22 [SkillInfo], seconds of the Bat Flock damage tick buff 315 (dump gObjUseSkill+6824, dword_141EAA768)
	int CureSuccessRate;	// S22 [SkillInfo] CureSuccessRate, % of 425 Cure (dump 14058D141, MLS_SkillCure 1405182F0)
	int SkillDelayReduction;	// S22 [SkillInfo], ms off the SkillList.xml Delay (dump gObjUseSkill+0x1AA0 14058D189, CSkillDelay 14063C480)
	bool RushSkillsCheckTargetPosition;	// S22 [SkillInfo], dump gObjUseSkill+0x1AB0 (14058D164): a rush target tile taken by a
											// character (attribute 0x02) also refused by RecvPositionSetProc (1405F37A6)
	int PartySkillRange;	// S22: Solid Protection, Haste, Demolish
	int AdditionalDamageChanceRatePlus;	// S22: skills with AddDamage
	int SplashDamage4thTreePercent;
	int BleedingDamageRate;	// [Debuffs]
	int PoisonDebuffApplyBaseSuccessRate;
	int PoisonDebuffMaxTargetCount;
	int UpgradePoisonDebuffMaxTargetCount;
	int PoisonDebuffCircleRange;
	int PoisonDebuffCircleDuration;
	int PoisonDebuffDuration;
	int PoisonDebuffBaseDamage;
	int BleedingDebuffApplyBaseSuccessRate;
	int BleedingDebuffMaxTargetCount;
	int UpgradeBleedingDebuffMaxTargetCount;
	int BleedingDebuffCircleRange;
	int BleedingDebuffCircleDuration;
	int BleedingDebuffDuration;
	int FreezeDebuffApplyBaseSuccessRate;
	int FreezeDebuffMaxTargetCount;
	int UpgradeFreezeDebuffMaxTargetCount;
	int FreezeDebuffCircleRange;
	int FreezeDebuffCircleDuration;
	int FreezeDebuffDuration;
	int FreezeDebuffBaseReduceDefense;
	int FreezeDebuffBaseReduceAttackSpeed;
	int EliteMonsterDebuffSuccessRate;	// [EliteMonster] DebuffSuccessRate, n/10000
	int EliteMonsterDebuff[5][2];	// [EliteMonster] by monster element (fire .. darkness): bleeding / poison damage, then the second debuff
	bool DuelUseUnleashMarvel;	// [SkillInfo], dump gObjUseSkill+0x4B (14058CFC1, default 1): Unleash Marvel also in a duel (14048D666)
	bool DetectionSkillShowPlayers;
	bool DisableKnightSkillKnockBack;	// [SkillInfo], dump gObjUseSkill+0x48 (14058CF5B, default 0): no knock back of the DK skills
										// 19..23 / 270 / 326..329 / 479 / 744 / 745 (CObjBaseAttack::ResistanceCheck 14057AD43)
	bool ComboSkillNotReflectDamage;	// [SkillInfo], dump gObjUseSkill+0x1AA4
	bool ComboSkillIgnoreSD;	// [SkillInfo], +0x1AA5
	bool RemoveReflectFlinch;	// [SkillInfo], +0x1AA6
	bool RemoveReflectFlinchAllPets;	// [SkillInfo], +0x1AA7: with any pet (shown or ridden) a hit player never gets stuck
	bool BlockDashSkillsWithFenrir;	// [SkillInfo], dump gObjUseSkill+0x49: no dash skill (IsDashSkill) while riding a Fenrir
	bool PvPUseInnovationWeaknessOnRegMap;	// [SkillInfo], dump gObjUseSkill+0x4A: Weakness / Enervation fields on players out of the PvP maps

	int PoisonPercent; // custom
	int DeathPoisonPercent; // custom

	int PoisonSkillSuccessRate;
	int PoisonSkillTime;
};

#include "MagicDamage.h"

class CObjUseSkill
{

public:

	CObjUseSkill();
	virtual ~CObjUseSkill();
	friend class CObjAttack;

	bool LoadSkillInfo();
	bool IsSkillUseTeleport(int iSkill) { return iSkill >= 0 && iSkill < MAX_SKILL && this->m_bSkillUseTeleport[iSkill] == true; }	// Skills\SkillUseTeleport.xml
	int GetSkillAdjustPvP(int iSkill) { return (iSkill >= 0 && iSkill < MAX_SKILL) ? this->m_iSkillAdjustPvP[iSkill] : 100; }	// Skills\SkillAdjuster.xml, %
	int GetSkillAdjustPvM(int iSkill) { return (iSkill >= 0 && iSkill < MAX_SKILL) ? this->m_iSkillAdjustPvM[iSkill] : 100; }

	int SpeedHackCheck(int aIndex, int iSkill = 0);	// dump 14058DA70 (the callers CGMagicAttack pass the skill)
	BOOL CheckComboAttack(int aIndex, int iSkill, bool bTargetSkill = false);
	bool CheckSkillUse(LPOBJ lpObj, CMagicInf * lpMagic);	// dump 14058E675 / 14058FE35, inlined in both UseSkill
	// diagnostic (Ruud skills 724-726 only): logs the check that silently rejected a cast
	void RuudDiag(int aIndex, int iSkill, const char * szWhere);
	int EnableSkill(WORD Skill);
	int GetUseMana(int aIndex, CMagicInf* lpMagic);
	int GetAddUseMana(LPOBJ lpObj, CMagicInf* lpMagic);
	int GetUseBP(int aIndex, CMagicInf* lpMagic);
	void UseSkill(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	void UseSkill(int aIndex, CMagicInf* lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex);
	int RunningSkill(int aIndex, int aTargetIndex, CMagicInf* lpMagic, BOOL bCombo);
	void SkillRadiance(LPOBJ lpObj, int iSkill);	// skills 720 / 721 / 722
	void SkillCharge(int aIndex, CMagicInf * lpMagic);	// dump 14048AB40 / 14048ACF0 / 14048AEA0
	int SkillCircleAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iHitCount, int iMaxTarget, WORD * lpList, int & iCount);
	void GCSkillTargetListSendIndex(LPOBJ lpObj, int iSkill, int iIndex, WORD * lpTargets, int iCount);
	void SkillChaosBlade(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillShiningBird(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);
	void SkillDragonViolent(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillSpearStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillReflectionBarrier(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillMagicalShot(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillMarvelBurst(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillUltimateForce(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillBeginnerHealing(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillBeginnerRecovery(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillBeginnerImprovement(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillBeginnerBless(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillDexBooster(int aIndex, CMagicInf * lpMagic);
	void SkillImproveElemental(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillHolyBolt(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillRainingArrow(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillWindGlaive(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);
	void SkillBladeStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	void SkillIllusionBlade(int aIndex, CMagicInf * lpMagic);
	void SkillUnleashMarvelSummon(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);
	bool IsUnleashMarvel(LPOBJ lpObj);
	void UnleashMarvelProcess(LPOBJ lpMarvel);
	void UnleashMarvelAttack(LPOBJ lpOwner, LPOBJ lpMarvel, CMagicInf * lpMagic);
	void UnleashMarvelTimeout(LPOBJ lpMarvel);
	void SkillIllusionAvatar(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y);
	void MaGumSkillDefenseDown(int aIndex, int aTargetIndex, int skill_level);
	void KnightSkillAddLife(int aIndex, CMagicInf * lpMagic);
	void WizardMagicDefense(int aIndex, int aTargetIndex, CMagicInf * lpMagic);
	void SkillDefense(int aIndex, int aTargetIndex, CMagicInf * lpMagic);
	void SkillAttack(int aIndex, int aTargetIndex, CMagicInf * lpMagic);
	int SkillChangeUse(int aIndex);
	void SkillHealing(int aIndex, int aTargetIndex, CMagicInf * lpMagic);
	int SkillMonsterCall(int aIndex, int MonsterType, int x, int y);
	int SkillDeathPoison(int aIndex, CMagicInf* lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex);
	int SkillDeathPoisonForMedusa(int aIndex, CMagicInf* lpMagic, BYTE x, BYTE y, int aTargetIndex);
	int SkillEvilSpiritForMedusa(int aIndex, int aTargetIndex, CMagicInf * lpMagic);	// dump 1405998B0
	void SkillIllusionAvatarChargeSlash(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// dump 1405A0090
	void SkillSwordBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 1501 (dump 140593810)
	int SkillSuddenIce(int aIndex, CMagicInf* lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex);
	int SkillHellFire2Start(int aIndex, CMagicInf* lpMagic);
	int SkillHellFire2(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	void SkillBlowOfFury(int aIndex, CMagicInf* lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex, BOOL isCombo);
	void SkillWheel(int aIndex, CMagicInf* lpMagic, int aTargetIndex, BOOL isCombo);
	int SkillKnightBlow(int aIndex, int aTargetIndex, CMagicInf* lpMagic, BOOL isCombo);
	void SkillPowerSlash(int aIndex, CMagicInf* lpMagic, BYTE x, BYTE y, BYTE dir, BYTE Targetangle, int aTargetIndex);
	void SkillFrustrum(int aIndex, float fangle, float tx, float ty);
	int GetAngle(int x, int y, int tx,  int ty);
	int CalDistance(int x, int y, int x1, int y1);
	void SkillFrustrum3(int aIndex, float fangle, float tx, float ty, float f1, float f2);
	int SkillSpear(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillFireBurst(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillDarkHorseAttack(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int RecallPartyCheck(int aIndex, int skill_level);
	void SkillRecallParty(int aIndex, int skill_level);
	void SkillAddCriticalDamage(int aIndex, int skill_level, CMagicInf* lpMagic);
	void SkillElectricSpark(int aIndex, CMagicInf* lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex);
	int SkillSummon(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillImmuneToMagic(int aIndex, CMagicInf* lpMagic);
	int SkillImmuneToHarm(int aIndex, CMagicInf* lpMagic);
	int SkillKnightRush(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillWizardJavalin(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillElfRush(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillMagumOneFlash(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillMagumDeathCannon(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillDarklordSpaceSplit(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillBrandOfSkill(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillRemoveStun(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillAddMana(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillCloaking(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillRemoveCloaking(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillRemoveMagic(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int RemoveCloakingEffect(int aIndex);
	int SkillStun(int aIndex, int aTargetIndex, CMagicInf* lpMagic, BYTE btX, BYTE btY, BYTE btDir, BYTE btTargetPos);
	int RemoveAllCharacterInvalidMagicAndSkillState(LPOBJ lpObj);
	int RemoveSpecificSkillState(LPOBJ lpObj, int iSkillNumber);
	int SkillFenrirAttack(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillInfinityArrow(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	int SkillFireScream(int aIndex, int aTargetIndex, CMagicInf* lpMagic);
	// Fire Scream keeps signed64 queued damage; the additive master bonus remains signed32.
	BOOL FireScreamExplosionAttack(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iAttackDamage, int iAddDamage);
	void SpecificSkillAdditionTreat(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf* lpMagic, INT64 iAttackDamage);
	void SkillBookExplosion(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);	// 223 / 224 / 774 / 775, dump 140597310 / 1405224A0
	int SkillSummonerSleep(int aIndex, int aTargetIndex, CMagicInf * lpMagic);
	int SkillDrainLife(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	int SkillDamageReflect(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	int SkillSummonerField(int aIndex, CMagicInf * lpMagic);	// Weakness / Enervation fields 821 / 822
	bool IsSummonerField(LPOBJ lpObj);
	void SummonerFieldProcess(LPOBJ lpField);
	int SkillChainLighting(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	int SkillBlowOfDestruction(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex, BOOL bCombo);
	int SkillAreaMonsterAttack(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex, int AttackDelay, BOOL bCombo);	// dump 140598570
	void SkillLightingShock(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	int SkillMagicCircle(int aIndex, int aTargetIndex, CMagicInf * lpMagic);
	int SkillShieldRefill(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	int SkillSwordPower(int aIndex, CMagicInf * lpMagic, int aTargetIndex);
	int SkillGiganticStorm(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);
	int SkillFiveShot(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);
	int SkillBirds(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);
	int SkillFlameStrike(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);
	void NewSkillProc(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex, int aMsgSubCode, BOOL bCombo);
	int SkillMonkBuff(int aIndex, CMagicInf * lpMagic);
	int SkillMonkBuffApplyParty(int aIndex, CMagicInf * lpMagic);
	int SkillMonkBarrageJustOneTarget(int aIndex, CMagicInf *lpMagic, int aTargetIndex);
	int SkillCharge(int aIndex, CMagicInf *lpMagic, int aTargetIndex);
	int SkillMonkDarkSideGetTargetIndex(int aIndex, int aTargetIndex, CMagicInf* lpMagic, WORD *Target);
	void SkillDarkSide(int aindex, int aTargetIndex, CMagicInf * lpMagic);
	void SplashDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int nSkill, INT64 nAttackDamage, int nDistance, int nDamageRate);
	void SkillSummonForLordSilvester(int aIndex, int iTargetIndex, CMagicInf *lpMagic);
	void SkillSpinStep(int aIndex, int iTargetIndex, CMagicInf *lpMagic);
	void SpinStepSplash(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 iDamage);	// dump 14059B070
	void SkillBreche(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 279
	void SkillShiningPeak(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 277
	void SkillSpiritHook(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 282
	void SkillDeathScythe(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 288
	void SkillBatFlock(int aIndex, CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);	// 293
	void SkillPierceAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 294
	void SkillDetection(int aIndex, CMagicInf * lpMagic);	// 295, 794
	void SkillDemolish(int aIndex, CMagicInf * lpMagic);	// 297
	void SkillBurst(int aIndex, CMagicInf * lpMagic);	// 286, 765, 766
	void SkillHaste(int aIndex, CMagicInf * lpMagic);	// 287, 768, 769
	void SkillDarkness(int aIndex, CMagicInf * lpMagic);	// 289, 770, 771
	void SkillSwordsFury(int aIndex, CMagicInf * lpMagic);	// 1500, 801, 802
	void SkillStrongBelief(int aIndex, CMagicInf * lpMagic);	// 1502, 810
	void SkillFixedFire(int aIndex, CMagicInf * lpMagic);	// 2021, 828, 829
	void SkillChargeSlash(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 2028, 877, 878, 1231
	void SkillLugardProtection(int aIndex, CMagicInf * lpMagic);	// 2108, 928
	void SkillEliteMonster(int aIndex, int aTargetIndex);	// dump 1405A12F0
	bool IsLugardField(LPOBJ lpObj);
	void LugardFieldProcess(LPOBJ lpField);	// dump gObjSecondProc_2 + 1405A7550
	void LugardFieldDelete(LPOBJ lpField);	// dump 14069FD60
	void LugardBuffCheck(LPOBJ lpObj);	// dump 1406A8210
	int GetLugardSkillDamage(LPOBJ lpObj);	// buffs 448 / 449 of dump 14058AD30
	bool RunningSkillInstance(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex);	// dump 14048A180
	void GetSkillPartyTargets(LPOBJ lpObj, int * lpTargets);
	void SkillObsidian(int aIndex, CMagicInf * lpMagic);	// 273, 693
	void SkillCircleShield(int aIndex, CMagicInf * lpMagic);	// 272, 703, 706
	void CircleShieldEffect(LPOBJ lpObj, LPOBJ lpTargetObj);	// dump 140561A80
	void SkillWrath(int aIndex, CMagicInf * lpMagic);	// 278, 895
	void SkillCrownForce(int aIndex, CMagicInf * lpMagic);	// 2097, 912
	void SkillDivineBuff(int aIndex, CMagicInf * lpMagic);	// 2098, 2099, 913, 914
	void SkillBattleGlory(int aIndex, CMagicInf * lpMagic);	// 2100, 915

	// S22 skills (dump CObjUseSkill::UseSkill 564565)
	bool RunningSkillClass(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir, BYTE TargetPos, int aTargetIndex, BOOL bCombo);
	bool IsFriendlyTarget(LPOBJ lpObj, LPOBJ lpTargetObj);	// dump 14066EA60
	bool IsAreaSkillTarget(LPOBJ lpObj, int iSkill, int aTargetIndex, int tObjNum, bool bMasterSkill = false);	// dump 14059C120 (bMasterSkill: 140514DD0)
	int GetSkillDirection(int aIndex, int aTargetIndex);	// dump 140092C90
	int GetSkillDirectionFromAngle(BYTE btAngle);	// dump 14059C410
	int CheckSkillRange(int aIndex, int aTargetIndex, int iRange, int iShape, int iDir);	// dump 14059C740
	void SkillFrustrumDegree(int aIndex, float fAngle, float tx, float ty);	// dump 14008A570
	void SkillMultiHit(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf * lpMagic, int iHitCount, BYTE MSBFlag);
	void SkillAreaShapeAttack(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iShape, int iDir, int iHitCount, int iMaxTarget);
	void SkillFireBlow(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 723
	void SkillMeteorStrike(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 724, 734
	void SkillMeteorStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 725
	void SkillSoulSeeker(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 726
	void SkillFocusShot(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 727
	void SkillAreaCircle6(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 728
	void SkillBeast(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 729, 730, 738
	void SkillBlood(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle, bool bIce);	// 731, 732
	void SkillDarkBlast(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 733
	void SkillDirectionalLine(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 735
	void SkillAreaCone(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 736
	void SkillWindSoul(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 737
	void SkillDarkPhoenixShot(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 739
	void GCSkillTargetListSend(LPOBJ lpObj, int iSkill, WORD * lpTargets, int iCount);	// C1 41:35
	void SkillAreaShapeAttackList(int aIndex, CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iShape, int iDir, int iHitCount, BYTE MSBFlag, int iMaxTarget);
	bool CheckSkillTargetPosition(LPOBJ lpObj, int iSkill, int x, int y, int iAdd);	// dump 140593EF0
	void SkillProjectileSend(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir);	// 283, 284, 285, 292, 2001, 2012
	void SkillIceBreak(int aIndex, CMagicInf * lpMagic, int aTargetIndex, bool bBurstingFlare);	// 2002, 2005
	void SkillIceBlast(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);	// 2003
	void SkillDeathFire(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 2004, 2006
	void SkillOversting(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 2036, 1235
	void SkillSolidProtection(int aIndex, CMagicInf * lpMagic);	// 1503, 803, 804, 806, 1204
	bool IsSolidProtected(LPOBJ lpObj);
	void SkillBarrageOneTarget(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// dump 14059AE70
	void SkillMagicPin(LPOBJ lpObj, CMagicInf * lpMagic, int aTargetIndex);	// 274, dump 14059B200
	void SkillClash(int aIndex, int aTargetIndex, CMagicInf * lpMagic);	// 275, dump 14059B9D0
	void SkillArchangelWill(int aIndex);	// 740, dump 14059EF90
	bool IsDashSkill(int iSkill);	// dump 14059F870
	bool IsRushSkill(WORD wSkill);	// dump 1406A2B50
	bool CheckRushPosition(int aIndex);	// dump 1406A2D10
	void SkillBlind(int aIndex, int aTargetIndex, CMagicInf * lpMagic);	// 220, dump 1405979A0
	bool IsSummonerFieldTarget(LPOBJ lpField, LPOBJ lpTargetObj);	// dump 14069FAA0
	void SkillWildBreath(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 2085
	void SkillAngelHomunculus(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE TargetPos);	// 2091
	void SkillIgnitionBomber(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 2092
	void SkillRunePhrase(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 2102
	bool IsCrusaderWeapon(LPOBJ lpObj);
	void SkillDivineFall(int aIndex, CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);	// 2105
	void SkillHollySweep(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 2106
	void SkillSacredImpact(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 2107
	void SkillMagicArrow(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 283, multi-target attack
	void SkillProjectileHit(int aIndex, CMagicInf * lpMagic, int aTargetIndex);	// 284 / 292 / 2001, multi-target attack
	void SkillLightningStorm(int aIndex, CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y);	// 285, multi-target attack

	SkillConfig	m_SkillData;

private:
	void LoadSkillUseTeleport(LPSTR szFile);
	void LoadSkillAdjuster(LPSTR szFile);
	void LoadSkillAOETargetting(LPSTR szFile);	// dump 14058D890

	bool m_bSkillUseTeleport[MAX_SKILL];
	int m_iSkillAdjustPvP[MAX_SKILL];
	int m_iSkillAdjustPvM[MAX_SKILL];
	bool m_bAOECastleSiegeDisable[MAX_SKILL];
	bool m_bAOEArcaBattleDisable[MAX_SKILL];
};

int  DecPartyMemberHPandMP(LPOBJ lpObj);

extern CObjUseSkill gObjUseSkill;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

