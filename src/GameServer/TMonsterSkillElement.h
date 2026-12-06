// TMonsterSkillElement.h: interface for the TMonsterSkillElement class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_TMONSTERSKILLELEMENT_H__34D7C501_EFB0_43E4_A73D_356315331BFE__INCLUDED_)
#define AFX_TMONSTERSKILLELEMENT_H__34D7C501_EFB0_43E4_A73D_356315331BFE__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "TSkillElement.h"

#define MAX_MONSTER_SKILL_ELEMENT	(200)

enum MONSTER_SKILL_ELEMENT_TYPE
{
	MSE_TYPE_STUN = 0x0,
	MSE_TYPE_MOVE = 0x1,
	MSE_TYPE_HP = 0x2,
	MSE_TYPE_MP = 0x3,
	MSE_TYPE_AG = 0x4,
	MSE_TYPE_DEFENSE = 0x5,
	MSE_TYPE_ATTACK = 0x6,
	MSE_TYPE_DURABILITY = 0x7,
	MSE_TYPE_SUMMON = 0x8,
	MSE_TYPE_PUSH = 0x9,
	MSE_TYPE_STAT_ENERGY = 0xa,
	MSE_TYPE_STAT_STRENGTH = 0xb,
	MSE_TYPE_STAT_DEXITERITY = 0xc,
	MSE_TYPE_STAT_VITALITY = 0xd,
	MSE_TYPE_REMOVE_SKILL = 0xe,
	MSE_TYPE_RESIST_SKILL = 0xf,
	MSE_TYPE_IMMUNE_SKILL = 0x10,
	MSE_TYPE_TELEPORT_SKILL = 0x11,
	MSE_TYPE_DOUBLE_HP = 0x12,
	MSE_TYPE_POISON = 0x13,
	MSE_TYPE_NORMALATTACK = 0x14,
	MSE_TYPE_IMMUNE_ALL_SKILL = 0x15,
	MSE_TYPE_PERCENT_DAMAGE = 0x16,
	// S12 / S22 (dump TMonsterSkillElement::vfunc0 switch)
	MSE_TYPE_ICE_DOT_TICK = 0x17,
	MSE_TYPE_NORMAL_INC_ATTACK = 0x18,
	MSE_TYPE_TORNADO_CORE_MAGRIFFI = 0x19,
	MSE_TYPE_BERSERKER_CORE_MAGRIFFI = 0x1A,
	MSE_TYPE_TARGET_LIFE_PERCENT_DAMAGE_ATTACK = 0x1B,
	MSE_TYPE_MONSTER_EXCELENT_DAMAGE_ATTACK = 0x1C,
	MSE_TYPE_NORMAL_ATTACK_FEREA_LORD = 0x1D,	// S22: plain normal attack
	MSE_TYPE_MINE_EXPLOSION_FEREA_LORD = 0x1E,
	MSE_TYPE_WHIRLWIND_FEREA_LORD = 0x1F,
	MSE_TYPE_ROAR_OF_LORD_FEREA_LORD = 0x20,
	MSE_TYPE_SUMMON_GENERAL_FEREA_LORD = 0x21,	// S22: not in the switch (Ferea summons through MSE_TYPE_SUMMON)
	MSE_TYPE_ENERGY_SPHERE_NIX = 0x22,
	MSE_TYPE_ICE_RAIN_NIX = 0x23,
	MSE_TYPE_BREATH_NIX = 0x24,
	MSE_TYPE_ICE_BOOM_NIX = 0x25,
	MSE_TYPE_DEVIL_ICE_NIX = 0x26,
	MSE_TYPE_SKILL_ATTACK_55 = 0x27,	// attack with skill 55
	MSE_TYPE_SKILL_ATTACK_732 = 0x28,	// attack with skill 732
	MSE_TYPE_SKILL_ATTACK_731 = 0x29,	// attack with skill 731
	MSE_TYPE_QUEST_AREA_FLAG = 0x2A,	// 4th class quest monster area flag
	MSE_TYPE_JUMP_TO_TARGET = 0x2B,	// move onto the target position and hit
};

enum MONSTER_SKILL_ELEMENT_INCDEC_TYPE
{
	MSE_INCDEC_TYPE_NONE = 0x0,
	MSE_INCDEC_TYPE_PERCENTINC = 0x1,
	MSE_INCDEC_TYPE_PERCENTDEC = 0x2,
	MSE_INCDEC_TYPE_CONSTANTINC = 0xb,
	MSE_INCDEC_TYPE_CONSTANTDEC = 0xc,
	MSE_INCDEC_TYPE_CYCLE_PERCENT = 0x64,
	MSE_INCDEC_TYPE_CYCLE_PERCENTINC = 0x65,
	MSE_INCDEC_TYPE_CYCLE_PERCENTDEC = 0x66,
	MSE_INCDEC_TYPE_CYCLE_CONSTANT = 0x6e,
	MSE_INCDEC_TYPE_CYCLE_CONSTANTINC = 0x6f,
	MSE_INCDEC_TYPE_CYCLE_CONSTANTDEC = 0x70,
};


// Resolved XML element, ID 0..199; name capacity is 50 bytes (49 plus NUL).
// SuccessRate is inclusive against rand()%100; IncAndDecValue and duration
// belong to the selected effect. This class is not a network/DB layout.
// State durations are seconds consumed by gObjSkillUseProc once per second.
// NullifiedSkill is effect-specific: a skill ID or a delayed-message interval in ms.
// ImmuneAll preserves -1 as an indefinite visual buff (-10 at the buff API).
class TMonsterSkillElement  : public  TSkillElement
{

public:

	virtual void ForceSkillElement(int iIndex, int iTargetIndex);	// 0
	TMonsterSkillElement();
	
	virtual ~TMonsterSkillElement();	// 4

	int ApplyElementStun(int iIndex, int iTargetIndex);
	int ApplyElementMove(int iIndex, int iTargetIndex);
	int ApplyElementHP(int iIndex, int iTargetIndex);
	int ApplyElementMP(int iIndex, int iTargetIndex);
	int ApplyElementAG(int iIndex, int iTargetIndex);
	int ApplyElementDefense(int iIndex, int iTargetIndex);
	int ApplyElementAttack(int iIndex, int iTargetIndex);
	int ApplyElementDurability(int iIndex, int iTargetIndex);
	int ApplyElementSummon(int iIndex, int iTargetIndex);
	int ApplyElementPush(int iIndex, int iTargetIndex);
	int ApplyElementStatEnergy(int iIndex, int iTargetIndex);
	int ApplyElementStatStrength(int iIndex, int iTargetIndex);
	int ApplyElementStatDexiterity(int iIndex, int iTargetIndex);
	int ApplyElementStatVitality(int iIndex, int iTargetIndex);
	int ApplyElementRemoveSkill(int iIndex, int iTargetIndex);
	int ApplyElementResistSkill(int iIndex, int iTargetIndex);
	int ApplyElementImmuneSkill(int iIndex, int iTargetIndex);
	int ApplyElementTeleportSkill(int iIndex, int iTargetIndex);
	int ApplyElementDoubleHP(int iIndex, int iTargetIndex);
	int ApplyElementPoison(int iIndex, int iTargetIndex);
	int ApplyElementNormalAttack(int iIndex, int iTargetIndex);
	int ApplyElementImmuneAllSkill(int iIndex, int iTargetIndex);
	int ApplyElementPercentDamageNormalAttack(int iIndex, int iTargetIndex);
	int ApplyElementIceDotDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementIncDamageAttack(int iIndex, int iTargetIndex);
	int ExclusiveApplyElementTornadoAttack(int iIndex, int iTargetIndex);
	int ExclusiveApplyElementBerserker(int iIndex, int iTargetIndex);
	int ApplyElementAttackTargetLifePercentage(int iIndex, int iTargetIndex);
	int ApplyElementExcelentDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementSkillAttack(int iIndex, int iTargetIndex, int iSkill);
	int ApplyElementQuestAreaFlag(int iIndex, int iTargetIndex);
	int ApplyElementJumpToTarget(int iIndex, int iTargetIndex);
	int ApplyElementLandMineDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementWhirlWindDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementRoarofLordDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementEnergySphereDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementIceRainDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementIceBreathDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementIceBoomDamageAttack(int iIndex, int iTargetIndex);
	int ApplyElementDevilIceDamageAttack(int iIndex, int iTargetIndex);

	void Reset();
	char* GetElementName(){return this->m_szElementName;}

	static int LoadData(char* lpszFileName);
	static int DelAllSkillElement();
	static TMonsterSkillElement* FindSkillElement(int iElementNumber);

private:

	char m_szElementName[50];
	int m_iElementNumber;
	int m_iElementType;
	int m_iSuccessRate;
	int m_iContinuanceTime;
	int m_iIncAndDecType;
	int m_iIncAndDecValue;
	int m_iNullifiedSkill;
	int m_iCharacterClass;
	int m_iCharacterLevel;
public:

	static BOOL s_bDataLoad;
	static TMonsterSkillElement s_MonsterSkillElementArray[MAX_MONSTER_SKILL_ELEMENT];

};

#endif // !defined(AFX_TMONSTERSKILLELEMENT_H__34D7C501_EFB0_43E4_A73D_356315331BFE__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

