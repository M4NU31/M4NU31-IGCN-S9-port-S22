// TMonsterSkillUnit.h: interface for the TMonsterSkillUnit class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_TMONSTERSKILLUNIT_H__9F3D0706_317D_4E48_8A4A_439053F8F0B0__INCLUDED_)
#define AFX_TMONSTERSKILLUNIT_H__9F3D0706_317D_4E48_8A4A_439053F8F0B0__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "TMonsterSkillElement.h"

#define MAX_MONSTER_SKILL_UNIT_ARRAY	(200)
#define MAX_MONSTER_SKILL_ELEMENT_INFO	(5)

// Resolved S22 monster skill-unit identifiers, owned by the unit table.
// IGC.GameServer_R_dump.exe sub_14064BDC0 / 14064BFF0; Monster_Skill_Unit.xml Number102.
enum MONSTER_SKILL_UNIT_NUMBER
{
	MONSTER_SKILL_UNIT_EVOMON_LIGHTNING = 102
};

class TSkillUnit
{

public:

private:

};

// Resolved monster-skill unit: five ordered elements; no network/DB layout.
// Loading compacts valid XML ElementSlot0..4 into [0, m_iElementsCount).
class TMonsterSkillUnit : public TSkillUnit
{

public:

	TMonsterSkillUnit();
	virtual ~TMonsterSkillUnit();

	void RunSkill(int iIndex, int iTargetIndex);
	void Reset();

	static int LoadData(char* lpszFileName);
	static int DelAllSkillUnit();
	static class TMonsterSkillUnit* FindSkillUnit(int iUnitNumber);

public:

	char m_szUnitName[50];	// Original S22 capacity: at most 49 name bytes plus NUL.
	int m_iUnitNumber;
	int m_iUnitTargetType;
	int m_iUnitScopeType;
	int m_iUnitScopeAngle;	// S22 ScopeAngle (dump unit +0x48, loader 14064C9C3): sector angle of ScopeType 4
	int m_iUnitScopeValue;
	int m_iDelay;
	int m_iElementsCount;
	TMonsterSkillElement* m_lpElementsSlot[MAX_MONSTER_SKILL_ELEMENT_INFO];

	static BOOL s_bDataLoad;
	static TMonsterSkillUnit s_MonsterSkillUnitArray[MAX_MONSTER_SKILL_UNIT_ARRAY];

};

#endif // !defined(AFX_TMONSTERSKILLUNIT_H__9F3D0706_317D_4E48_8A4A_439053F8F0B0__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

