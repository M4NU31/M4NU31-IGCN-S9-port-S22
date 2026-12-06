//////////////////////////////////////////////////////////////////////
// SkillTree4th.h
// S22 4th class skill tree (dump C4thSkillTree, 4thSkillTree.cpp 140085820..140089700, Skills\SkillTreeData_4th.xml and
// Skills\SkillTreeSideOption_4th.xml): the tree skills (SkillList UseType 7..9) and the side options (UseType 10..11) are kept
// in the magic list with their group / line (side options: table / slot) and paid with PlayerData m_i4thSkillPoint
#ifndef SKILLTREE4TH_H
#define SKILLTREE4TH_H

#include "prodef.h"

#define MAX_SKILLTREE4TH_CLASS		16
#define MAX_SKILLTREE4TH_SKILL		350
#define MAX_SKILLTREE4TH_SIDE		8
#define MAX_SKILLTREE4TH_LINK		5
#define MAX_SKILLTREE4TH_PARENT		3
#define MAX_SKILLTREE4TH_TIER		3

enum SKILLTREE4TH_SIDE_SKILL	// SkillList UseType 10 / 11
{
	SKILLTREE4TH_SIDE_MAX_LIFE = 1137,
	SKILLTREE4TH_SIDE_BASE_DEFENSE = 1139,
	SKILLTREE4TH_SIDE_4TH_WING_DEFENSE = 1140,
	SKILLTREE4TH_SIDE_DAMAGE = 1141,
	SKILLTREE4TH_SIDE_MAGIC = 1142,
	SKILLTREE4TH_SIDE_SKILL_DAMAGE = 1144,
	SKILLTREE4TH_SIDE_4TH_WING_DAMAGE = 1145,
	SKILLTREE4TH_SIDE_DAMAGE_MAGIC = 1146,
	SKILLTREE4TH_SIDE_WIZARDRY_CURSE = 1157,
};

enum SKILLTREE4TH_CALC	// CalcSideOption phase
{
	SKILLTREE4TH_CALC_DAMAGE = 0,	// after the wing magic / curse options
	SKILLTREE4TH_CALC_COMMON = 1,	// after the defense and life are set
};

enum SKILLTREE4TH_RESULT
{
	SKILLTREE4TH_RESULT_FAIL = 0,
	SKILLTREE4TH_RESULT_SUCCESS = 1,
	SKILLTREE4TH_RESULT_NOT_READY = 2,
	SKILLTREE4TH_RESULT_CANT_ADD = 4,
	SKILLTREE4TH_RESULT_INTERFACE = 6,
};

struct SKILLTREE4TH_DATA	// 108 bytes
{
	int iLine;
	int iGroup;
	int iUIGroup;
	int iUnk;
	int iIndex;
	int iBuffIndex;
	int iType;	// 1, 2: first table, 3: one per group, 3, 4: second table, 4: no link needed
	int iFormulaID;
	int iLinkSlot[MAX_SKILLTREE4TH_LINK];
	int iActivateLinkSlot[MAX_SKILLTREE4TH_LINK];
	int iReqMinPoint;	// points per add, also the levels per add
	int iMaxPoint;
	int iActivateNextSlotPoint;	// level that opens the linked lines
	int iParentSkill[MAX_SKILLTREE4TH_PARENT];
	int iNeedPoint[MAX_SKILLTREE4TH_PARENT];
};

struct SKILLTREE4TH_SIDE_DATA	// 72 bytes
{
	int iTable;	// 0: first table (tree Type 1, 2 levels), 1: second table (Type 3, 4 levels)
	int iSlot;
	int iSkillIndex;
	int iPointCondition[MAX_SKILLTREE4TH_TIER];	// table levels for each tier
	int iNeedPoint[MAX_SKILLTREE4TH_TIER];	// points per level
	int iMaxPoint[MAX_SKILLTREE4TH_TIER];
	int iFormulaID1;
	int iStartPoint1;
	int iEndPoint1;
	int iStartPoint2;
	int iEndPoint2;
	int iFormulaID2;
};

#pragma pack (1)
struct PMSG_REQ_SKILLTREE4TH_ADD	// C3 7E:01
{
	PBMSG_HEAD2 h;
	BYTE btGroup;	// 4
	WORD wSkill;	// 5
	WORD wLine;	// 7
};

struct PMSG_ANS_SKILLTREE4TH_ADD	// C3 7E:01, 19 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	WORD wPoint;	// 5
	BYTE btGroup;	// 7
	BYTE btLevel;	// 8
	WORD wLine;	// 9
	float fValue;	// 11
	float fNextValue;	// 15
};

struct PMSG_SKILLTREE4TH_LIST_COUNT	// C4 7E:02
{
	PWMSG_HEAD2 h;
	WORD wPoint;	// 5
	DWORD dwCount;	// 7
};

struct PMSG_SKILLTREE4TH_LIST	// 12 bytes
{
	BYTE btGroup;
	WORD wLine;
	BYTE btLevel;
	float fValue;
	float fNextValue;
};

struct PMSG_SKILLTREE4TH_POINT	// C3 7E:03, 6 bytes
{
	PBMSG_HEAD2 h;
	WORD wPoint;	// 4
};

struct PMSG_REQ_SKILLTREE4TH_SIDE_ADD	// C3 7E:05
{
	PBMSG_HEAD2 h;
	BYTE btTable;	// 4
	BYTE btSlot;	// 5
	BYTE btLevel;	// 6 - target level
};

struct PMSG_ANS_SKILLTREE4TH_SIDE_ADD	// C3 7E:05, 18 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btTable;	// 5
	WORD wPoint;	// 6
	BYTE btLevel;	// 8
	BYTE btSlot;	// 9
	float fValue;	// 10
	float fNextValue;	// 14
};

struct PMSG_SKILLTREE4TH_SIDE_LIST_COUNT	// C4 7E:06
{
	PWMSG_HEAD2 h;
	DWORD dwCount;	// 5
};

struct PMSG_SKILLTREE4TH_SIDE_LIST	// 11 bytes
{
	BYTE btTable;
	BYTE btSlot;
	BYTE btLevel;
	float fValue;
	float fNextValue;
};

struct PMSG_REQ_SKILLTREE4TH_STAT	// C3 7E:07
{
	PBMSG_HEAD2 h;
	WORD wStrength;	// 4
	WORD wDexterity;	// 6
	WORD wVitality;	// 8
	WORD wEnergy;	// 10
	WORD wLeadership;	// 12
};

struct PMSG_ANS_SKILLTREE4TH_STAT	// C3 7E:07, 19 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 0 ok, 2 no stat side option
	int iUnk;	// 5
	WORD wStrength;	// 9
	WORD wDexterity;	// 11
	WORD wVitality;	// 13
	WORD wEnergy;	// 15
	WORD wLeadership;	// 17
};
#pragma pack ()

class C4thSkillTree
{
public:
	C4thSkillTree();
	virtual ~C4thSkillTree();

	void LoadTree(LPSTR szFile);
	void LoadSideOption(LPSTR szFile);

	bool IsTreeSkill(int iSkill);
	bool IsSideSkill(int iSkill);
	float GetSideOptionValue(struct OBJECTSTRUCT * lpObj, int iSkill);
	void Calc4thWingSideOption(struct OBJECTSTRUCT * lpObj, int iWingType);	// dump 1400972A0
	void CalcSideOption(struct OBJECTSTRUCT * lpObj, int iPhase);
	bool ResetTree(int aIndex);	// dump 140088F30
	void ClearTree(struct OBJECTSTRUCT * lpObj);	// dump 1400891C0
	int GetUsedPoint(struct OBJECTSTRUCT * lpObj);	// points spent: what ClearTree gives back

	void GCSendList(int aIndex);
	void GCSendSideList(int aIndex);
	void GCSendPoint(int aIndex);

	void CGReqAddSkill(PMSG_REQ_SKILLTREE4TH_ADD * lpMsg, int aIndex);
	void CGReqAddSideOption(PMSG_REQ_SKILLTREE4TH_SIDE_ADD * lpMsg, int aIndex);
	void CGReqStatDistribution(PMSG_REQ_SKILLTREE4TH_STAT * lpMsg, int aIndex);

	// active skills of the tree (UseType 8, dump 140089980)
	bool RunningSkill(int aIndex, int aTargetIndex, class CMagicInf * lpMagic, BOOL bCombo, BYTE x, BYTE y, BYTE TargetPos, BYTE dir);
	float GetSkillEnhanceValue(struct OBJECTSTRUCT * lpObj, int iSkill, int iEnhance);	// dump 1400879A0
	float GetBrandSkillValue(struct OBJECTSTRUCT * lpObj, int iSkill, int iDepth);	// dump 14051C3B0
	float GetSkillAttackDamage(struct OBJECTSTRUCT * lpObj, int iSkill);	// dump 140088430 (Get4thSkillAttackDamage)
	float GetSkillDamageRate(struct OBJECTSTRUCT * lpObj, int iSkill);	// dump 140088570: 1020 + 1021 %
	float GetCurseDamageRate(struct OBJECTSTRUCT * lpObj, int iSkill);	// dump 140088600: 1156 %
	void AddSkillAttackDamage(struct OBJECTSTRUCT * lpObj, int iSkill, int & iMin, int & iMax);
	// Final physical/curse/wizard damage stays signed64; percentage arithmetic retains native float rounding.
	INT64 ApplySkillDamageRate(struct OBJECTSTRUCT * lpObj, int iSkill, INT64 iDamage);
	void ApplyCurseDamageRate(struct OBJECTSTRUCT * lpObj, int iSkill, int & iMin, int & iMax);
	void SkillExtraAbility(struct OBJECTSTRUCT * lpObj, int aTargetIndex, class CMagicInf * lpMagic);	// dump 14028F6E0
	void SkillCircleAttack(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iHits, int iMaxTarget);
	void SkillAngerBlow(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 1069
	void SkillDeathStab(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 1071
	void SkillFireBlow(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 1072
	void SkillMeteorStrike(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1075
	void SkillMeteorStorm(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1076
	void SkillMultiShot(int aIndex, class CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);	// 1083
	void SkillFocusShot(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1085
	void SkillGiganticStorm(int aIndex, class CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);	// 1087
	void SkillDarkBlast(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1089
	void SkillBlood(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle, bool bIce);	// 1094, 1095
	void SkillFireBurst(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1096
	void SkillChaoticDiseier(int aIndex, class CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);	// 1098
	void SkillLightningShock(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1103
	void SkillDragonRoar(int aIndex, class CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);	// 1111
	void SkillDarkSideBarrage(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1113, attack proc 61
	void SkillBarrageOneTarget(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 1117, 1235
	void SkillBreche(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1118
	void SkillDebuffExplosion(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1125..1135, 1196..1201
	void SkillSpiritHook(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 1147
	void SkillProjectileSend(int aIndex, class CMagicInf * lpMagic, BYTE x, BYTE y, BYTE dir);	// 1148, 1149, 1150, 1158, 1211
	void SkillDeathside(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 1155
	void SkillBatFlock(int aIndex, class CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);	// 1159
	void SkillPierceAttack(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1160
	void SkillDestructionStrike(int aIndex, class CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex, BOOL bCombo);	// 1202
	void SkillSwordBlow(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 1203
	void SkillIceBlast(int aIndex, class CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);	// 1212
	void SkillBurstingFlare(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1213
	void SkillHealing(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1226
	void SkillPartyHealing(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1227
	void SkillGreaterBuff(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, bool bDefense);	// 1228, 1229
	void SkillBless(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1230
	void SkillWildBreath(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1236
	void SkillAngelHomunculus(int aIndex, class CMagicInf * lpMagic, BYTE TargetPos, int aTargetIndex);	// 1237
	void SkillIgnitionBomber(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1238
	void SkillShapeHits(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iMax, int iHits);	// 1239, 1240, 1504
	void SkillRunePhrase(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1505
	void SkillDivineFall(int aIndex, class CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex);	// 1506
	void SkillHolySweep(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1507
	void SkillSacredImpact(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1508
	bool BeattackSkill(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// CGBeattackRecv, per target
	int GetMagicCircleSkill(struct OBJECTSTRUCT * lpObj, int iSkill);
	void MagicCircleAttack(struct OBJECTSTRUCT * lpObj, struct OBJECTSTRUCT * lpTargetObj, int iSkill);	// dump 1400893F0
	void SkillMagicCircle(struct OBJECTSTRUCT * lpObj, int iSkill, int iType);	// 0 poison, 1 chilling, 2 bleeding
	bool IsMagicCircle(struct OBJECTSTRUCT * lpObj);
	void MagicCircleDelete(struct OBJECTSTRUCT * lpCircle);	// dump 14069FD60
	void MagicCircleProcess(struct OBJECTSTRUCT * lpCircle);	// dump 140683D70
	// 5th-tree damage percentages multiply int32; 4th-tree percentages multiply signed64.
	void SkillSplashDamage(struct OBJECTSTRUCT * lpObj, struct OBJECTSTRUCT * lpTargetObj, int iSkill, int iDamage, float fSplash);
	void SkillSplashDamage(struct OBJECTSTRUCT * lpObj, struct OBJECTSTRUCT * lpTargetObj, int iSkill, INT64 iDamage, float fSplash);	// dump 1400897E0
	void BeattackMagicArrow(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1148
	void BeattackProjectile(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1149, 1158, 1211
	void BeattackLightningStorm(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y);	// 1150
	void BeattackFireSlash(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 1092

private:
	SKILLTREE4TH_DATA * GetTree(int iClass, int iGroup, int iSkill);
	SKILLTREE4TH_DATA * GetTree(int iClass, int iGroup, int iSkill, int iLine);
	SKILLTREE4TH_DATA * GetLinkParent(int iClass, int iGroup, int iLine);
	SKILLTREE4TH_SIDE_DATA * GetSide(int iClass, int iTable, int iSlot);
	SKILLTREE4TH_SIDE_DATA * GetSideBySkill(int iClass, int iTable, int iSkill);

	class CMagicInf * GetTreeMagic(struct OBJECTSTRUCT * lpObj, int iGroup, int iSkill);
	int GetTreeLevel(struct OBJECTSTRUCT * lpObj, int iGroup, int iSkill, int iLine);
	int GetSideLevel(struct OBJECTSTRUCT * lpObj, int iTable, int iSlot);
	void GetTableLevels(struct OBJECTSTRUCT * lpObj, int & iFirst, int & iSecond);
	int GetSideTier(struct OBJECTSTRUCT * lpObj, int iTable, int iSlot);

	bool CheckSkillEnergy(struct OBJECTSTRUCT * lpObj, int iSkill);
	bool CheckParentSkill(struct OBJECTSTRUCT * lpObj, int iGroup, int iSkill, int iLine);
	bool IsLinkActivated(struct OBJECTSTRUCT * lpObj, int iGroup, int iSkill);
	bool CheckUniqueSkill(struct OBJECTSTRUCT * lpObj, int iGroup, int iSkill);
	int CheckAddSkill(struct OBJECTSTRUCT * lpObj, int iGroup, int iSkill, int iLine, int iLevel);
	int CheckAddSideOption(struct OBJECTSTRUCT * lpObj, int iTable, int iSlot, int iLevel, int iTier);
	int AddSkill(struct OBJECTSTRUCT * lpObj, int iGroup, int iSkill, int iLine, int iLevel);
	int AddSideOption(struct OBJECTSTRUCT * lpObj, int iTable, int iSkill, int iSlot, int iLevel, int iAddLevel);

	float GetTreeValue(int iClass, int iGroup, int iSkill, int iLevel);
	float GetSideValue(int iClass, int iTable, int iSkill, int iLevel);

	SKILLTREE4TH_DATA m_Tree[MAX_SKILLTREE4TH_CLASS][MAX_SKILLTREE4TH_SKILL];
	SKILLTREE4TH_SIDE_DATA m_Side[MAX_SKILLTREE4TH_CLASS][MAX_SKILLTREE4TH_SIDE];
};

extern C4thSkillTree g_SkillTree4th;

#endif
