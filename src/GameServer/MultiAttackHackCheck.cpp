//////////////////////////////////////////////////////////////////////
// MultiAttackHackCheck.cpp
#include "stdafx.h"
#include "MultiAttackHackCheck.h"
#include "SkillAdditionInfo.h"
#include "gObjMonster.h"

// GS-N 0x00452273 - 0.99.60T
// GS-N	1.00.18	JPN	0x00461400	-	Completed

// sizeof ( this->class = 0x2858 )
CMultiAttackHackCheck * gMultiAttackHackCheck;

CMultiAttackHackCheck::CMultiAttackHackCheck()
{
	this->Init();
}


CMultiAttackHackCheck::~CMultiAttackHackCheck()
{
	return;
}

void CMultiAttackHackCheck::Init()
{
	this->m_iCount = 0;

	for ( int i=0;i<MAX_MULTI_ATTACK_INFO;i++)
	{
		this->m_Table[i].number = -1;
		memset(this->m_Table[i].Serial, 0, sizeof(this->m_Table[i].Serial));
	}
}







//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

