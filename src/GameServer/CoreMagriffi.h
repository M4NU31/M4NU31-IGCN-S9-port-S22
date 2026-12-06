#ifndef __COREMAGRIFFI_H__
#define __COREMAGRIFFI_H__
#pragma once

#include "MagicInf.h"
#include "user.h"

// Core Magriffy (716) and its illusions (717 real / 718 fake), Webzen S12 CoreMagriffi.cpp = dump 140385250..1403866xx
#define CORE_MAGRIFFI_CLASS				716
#define CORE_MAGRIFFI_REAL_ILLUSION		717
#define CORE_MAGRIFFI_FAKE_ILLUSION		718
#define MAX_CONTINUOUS_EFFECT_ATTACK	7

enum _EN_CORE_MAGRIFFI_STATUS
{
	EN_CORE_MAGRIFFI_STATUS_NONE = 0x0,
	EN_CORE_MAGRIFFI_STATUS_SUMMONING = 0x1,
};

enum _EN_CORE_MAGRIFFI_SUMMON
{
	EN_CORE_MAGRIFFI_SUMMON_SUCCESS = 0x0,
	EN_CORE_MAGRIFFI_SUMMON_ABNORMAL_ILLUSION_VALUE = 0x1,
	EN_CORE_MAGRIFFI_SUMMON_EXIST_ILLUSION_VALUE = 0x2,
	EN_CORE_MAGRIFFI_SUMMON_FAIL_ALLOCATE_MONSTER_NUM = 0x3,
};

class CCoreMagriffi
{
public:
	CCoreMagriffi();
	virtual ~CCoreMagriffi();

	int CheckCoreMagriffiLifeStatus(LPOBJ lpObj);
	int GetAvailableAttackSkillCount(LPOBJ lpObj);
	void CoreMagriffiAttack(LPOBJ lpObj);
	void RefillCoreMagriffiLife(LPOBJ lpObj);
	int SummonCoreMagriffiIllusion(LPOBJ lpObj);
	void InitSetSubObjectInfo(int aIndex, WORD btMapNubmer, BYTE sX, BYTE sY);
	void DieCoreMagriffiIllusionMonster(LPOBJ lpObj, bool bRestoreBossLife = false);	// dump 140385940
	bool CheckNotFoundEnemy(LPOBJ lpObj);
	static bool IsIllusionDebuffSkill(int iSkill);
	void ApplyDebuffIllusionBossMonster(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf *lpMagic);

public:
	int m_nBossDisappearDelay;
	int m_nBossDisappearBuffDelay;
	int m_nIllusionDisappearDelay;
	int m_nIllusionDisappearBuffDelay;
	int m_nBossComeAlongDelay;
	int m_nIllusionComeAlongDelay;
	int m_nBossBerserkDelay;
};

// S22 IGC.GameServer_R_dump.exe: every list of CEffectAttackInfo holds 20 entries (entry 0x2D0 bytes; viewport lists at
// +0x44/+0x134 stride 0xC, m_nVpCount +0x224, attackedIndex +0x22C, attackedCount +0x27C), see sub_1403869A0 and the
// 0x14 loop limits of CCEffectAttackManager::AttackCollisionEffect (140386DE0)
#define MAX_EFFECT_ATTACK_VIEWPORT 20

class CEffectAttackInfo
{
public:
	CEffectAttackInfo();
	virtual ~CEffectAttackInfo();

	void Clear();
	void CreateEffectFrustrum(LPOBJ lpObj);
	void ClearEffectViewport();
	BOOL CheckEffectViewport(int nX, int nY);
	int AddEffectViewport(int aTargetIndex);

	bool m_bIsUsing;

	int m_nMonIndex;
	int m_nDir;
	int m_nCheckCount;
	int m_nSlope;
	int m_nDuration;

	BYTE m_btStartX;
	BYTE m_btStartY;
	WORD m_btMapNumber;

	int nFrustrumX[4];
	int nFrustrumY[4];

	VIEWPORT_STRUCT stVpPlayer[MAX_EFFECT_ATTACK_VIEWPORT];
	VIEWPORT_PLAYER_STRUCT stVpPlayer2[MAX_EFFECT_ATTACK_VIEWPORT];
	int m_nVpCount;
	int m_nVpCount2;

	int attackedIndex[MAX_EFFECT_ATTACK_VIEWPORT];
	int attackedCount[MAX_EFFECT_ATTACK_VIEWPORT];
};

class CContinuousEffectAttackManager
{
public:
	CContinuousEffectAttackManager();
	virtual ~CContinuousEffectAttackManager();

	int IsUseEffectSkill();
	void EffectViewportListDestroy(int nEffectListIndex);
	void EffectViewportListCreate(int nEffectListIndex);
	void RegistEffectSkill(LPOBJ lpObj);
	void AttackCollisionEffect(int n);
	int CheckDistance(BYTE x1, BYTE y1, BYTE x2, BYTE y2);

private:
	CEffectAttackInfo m_stEffectAttack[MAX_CONTINUOUS_EFFECT_ATTACK];
};

extern CCoreMagriffi g_CoreMagriffi;
extern CContinuousEffectAttackManager g_CCEffectAttackManager;
#endif
