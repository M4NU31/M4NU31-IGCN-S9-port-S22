//////////////////////////////////////////////////////////////////////
// MagicInf.h
#ifndef MAGICINF_H
#define MAGICINF_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "MagicDamage.h"

// S22 MagicList entry (dump 140507780): skill (big endian WORD), level, 4th tree group, 4th tree link
#define MAX_MAGIC_INFO	5

	#define	DBM_SKILL_H	0
	#define	DBM_SKILL_L	1
	#define DBM_LEVEL	2
	#define DBM_4TH_GROUP	3
	#define DBM_4TH_LINK	4

#define MAX_MAGIC_LEVEL 20


class CMagicInf
{

public:

	CMagicInf();
	virtual ~CMagicInf();
	
	int IsMagic();
	//void __thiscall Init();
	void Clear();
	int Set(int aSkill, BYTE aLevel);
	int Set(BYTE aType, WORD aIndex, BYTE aLevel);
	int GetDamage();
	int UpdateMasterSkill(int iSkill, BYTE btLevel);
	
	CMagicInf & operator = (CMagicInf const & __that)
	{
		this->m_Level = __that.m_Level;
		this->m_Skill = __that.m_Skill;
		this->m_DamageMin = __that.m_DamageMin;
		this->m_DamageMax = __that.m_DamageMax;
		this->m_Pass = __that.m_Pass;
		this->m_i4thGroup = __that.m_i4thGroup;
		this->m_i4thLink = __that.m_i4thLink;
		this->m_btFlag = __that.m_btFlag;

		return *this;
	};

public:

	BYTE m_Level;	// 4
	int m_Skill;	// 5
	int m_DamageMin;	// 8
	int m_DamageMax;	// C
	BYTE m_Pass;
	int m_i4thGroup;	// S22 +16, -1 = none
	int m_i4thLink;	// S22 +20, -1 = none
	BYTE m_btFlag;	// S22 +32: base skill of a 4th tree UseType 8 skill / stat side option not distributed yet

};

extern CMagicInf DefMagicInf[MAX_SKILL-1];

int GetSkillNumberInex(int type, int Index, int level);
void MagicByteConvert(unsigned char* buf, CMagicInf* const Magici, int maxmagic);

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

