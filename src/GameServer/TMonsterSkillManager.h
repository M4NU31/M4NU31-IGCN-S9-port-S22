// TMonsterSkillManager.h: interface for the TMonsterSkillManager class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_TMONSTERSKILLMANAGER_H__3097B8C8_180D_44EB_AFA7_CF7156DEDC27__INCLUDED_)
#define AFX_TMONSTERSKILLMANAGER_H__3097B8C8_180D_44EB_AFA7_CF7156DEDC27__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "TSync.h"
#include "TMonsterSkillInfo.h"
#include "TMonsterSkillUnit.h"
#include "user.h"

#define MAX_MONSTER_SKILL_INFO_ARRAY	(1000)
#define MAX_MONSTER_SKILL_DELAY_INFO_ARRAY	(3000)

// Internal monster-skill queue: 3000 slots, object indices and borrowed skill-unit pointer.
// qwDelayTime is an absolute GetTickCount64 value in milliseconds (original +0x10).
// The original has reset/consume paths but no recovered enqueue; this does not add one.
struct _ST_MONSTER_SKILL_DELAYTIME_INFO
{
	void RESET();
	BOOL IsValid();
	_ST_MONSTER_SKILL_DELAYTIME_INFO();

	BOOL bIsUsed;	// 0
	int iIndex;	// 4
	int iTargetIndex;	// 8
	ULONGLONG qwDelayTime;	// Absolute monotonic deadline, milliseconds; native offset +0x10.
	TMonsterSkillUnit* lpMonsterSkillUnit;	// Borrowed from the loaded unit table; native offset +0x18.
};

class TMonsterSkillManager  
{

public:

	TMonsterSkillManager();
	~TMonsterSkillManager();

	static int LoadData(char* lpszFileName);
	static void DelAllSkillManagerInfo();
	static int CheckMonsterSkill(int iMonsterClass);
	static void UseMonsterSkill(int iIndex, int iTargetIndex, int iMonsterSkillUnitType, int iMonsterSkillUnit, CMagicInf * lpMagic);
	static class TMonsterSkillUnit* FindMonsterSkillUnit(int iIndex, int iMonsterSkillUnitType);
	static void MonsterSkillProc();
	static bool FindMagicInf(TMonsterSkillUnit* lpMonsterSkillUnit, CMagicInf* lpOutMagic);

private:

	static int GetMonsterSkillScopeSlotLimit(int iClass);

public:

	static TSync s_Sync;
	static BOOL s_bDataLoad;
	static TMonsterSkillInfo s_MonsterSkillInfoArray[MAX_MONSTER_SKILL_INFO_ARRAY];
	static _ST_MONSTER_SKILL_DELAYTIME_INFO s_MonsterSkillDelayInfoArray[MAX_MONSTER_SKILL_DELAY_INFO_ARRAY];

};

#endif // !defined(AFX_TMONSTERSKILLMANAGER_H__3097B8C8_180D_44EB_AFA7_CF7156DEDC27__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

