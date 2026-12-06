// SkillDelay.cpp: implementation of the CSkillDelay class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "SkillDelay.h"
#include "ObjUseSkill.h"
#include "BuffEffectSlot.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CSkillDelay::CSkillDelay()
{
	Init();
}

CSkillDelay::~CSkillDelay()
{

}

// S22 IGC.GameServer_R_dump.exe sub_14063C460: MAX_SKILL (2200) tick values, 0x44C0 bytes after the vtable
void CSkillDelay::Init()
{
	memset(LastSkillUseTime, 0, sizeof(LastSkillUseTime));
}

// S22 (dump 14063C4E0): Alchemy: Confusion Stone (2090) and its Strengthener / Mastery (905 / 906) wait for the end of their
// buff 443 instead of the delay; the rest the SkillList.xml Delay minus GetDelayReduction (not below 0), ready again on the tick
// the delay ends (the 9.5 still refused that tick)
BOOL CSkillDelay::Check(int aIndex, WORD skill, BYTE level)
{
	if (skill == 2090 || skill == 905 || skill == 906)
	{
		return gObjCheckUsedBuffEffect(&gObj[aIndex], BUFFTYPE_CONFUSION_STONE) != TRUE;
	}

	int skilldelaytime = MagicDamageC.GetDelayTime(skill);

	if (skilldelaytime == 0)
	{
		return TRUE;
	}

	int iReduction = this->GetDelayReduction(skill, level);

	if (iReduction > 0)
	{
		skilldelaytime -= iReduction;

		if (skilldelaytime < 0)
		{
			skilldelaytime = 0;
		}
	}

	ULONGLONG dwtime = GetTickCount64();

	if (dwtime < this->LastSkillUseTime[skill] + skilldelaytime)
	{
		return FALSE;
	}

	this->LastSkillUseTime[skill] = dwtime;
	return TRUE;
}

// S22 (dump 14063C480): ms taken off the delay: 20 s for Wrath Proficiency / Mastery (709 / 710) and Demolish Strengthener /
// Mastery (787 / 788), 2 s for Unleash Marvel (246) and its 855 / 856 / 1218, 1 s per level for Burst PowUp (701); the rest
// SkillSettings.ini [SkillInfo] SkillDelayReduction
int CSkillDelay::GetDelayReduction(WORD skill, BYTE level)
{
	switch (skill)
	{
		case 709:
		case 710:
		case 787:
		case 788:
			return 20000;
		case 246:
		case 855:
		case 856:
		case 1218:
			return 2000;
		case 701:
			return level * 1000;
	}

	return gObjUseSkill.m_SkillData.SkillDelayReduction;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

