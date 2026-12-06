// TMonsterAIAgro.cpp: implementation of the TMonsterAIAgro class.
// GS-N 1.00.18 JPN 0x0055B470	-	Completed
//////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "GameMain.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterAIAgro::TMonsterAIAgro()
{
	this->ResetAll();
}

TMonsterAIAgro::~TMonsterAIAgro()
{
	return;
}


void TMonsterAIAgro::ResetAll()
{
	for ( int i=0;i<MAX_MONSTER_AI_AGRO;i++)
	{
		this->m_Agro[i].Reset();
	}
}


BOOL TMonsterAIAgro::SetAgro(int iTargetIndex, int iValue)
{
	for ( int i=0;i<MAX_MONSTER_AI_AGRO;i++)
	{
		if ( this->m_Agro[i].GetUserIndex() == -1 )
		{
			this->m_Agro[i].SetAgro(iTargetIndex, iValue);
			return TRUE;
		}
	}

	return FALSE;
}

BOOL TMonsterAIAgro::DelAgro(int iTargetIndex)
{
	for ( int i=0;i<MAX_MONSTER_AI_AGRO;i++)
	{
		if ( this->m_Agro[i].GetUserIndex() == iTargetIndex)
		{
			this->m_Agro[i].Reset();
			return TRUE;
		}
	}

	return FALSE;
}

int TMonsterAIAgro::GetAgro(int iTargetIndex)
{
	for ( int i=0;i<MAX_MONSTER_AI_AGRO;i++)
	{
		if ( this->m_Agro[i].GetUserIndex() == iTargetIndex )
		{
			return this->m_Agro[i].GetAgroValue();
		}
	}

	return -1;
}


int TMonsterAIAgro::IncAgro(int iTargetIndex, int iIncValue)
{
	for ( int i=0;i<MAX_MONSTER_AI_AGRO;i++)
	{
		if ( this->m_Agro[i].GetUserIndex() == iTargetIndex )
		{
			return this->m_Agro[i].IncAgro(iIncValue);
		}
	}

	return -1;
}

int TMonsterAIAgro::DecAgro(int iTargetIndex, int iDecValue)
{
	for ( int i=0;i<MAX_MONSTER_AI_AGRO;i++)
	{
		if ( this->m_Agro[i].GetUserIndex() == iTargetIndex )
		{
			return this->m_Agro[i].DecAgro(iDecValue);
		}
	}

	return -1;
}




// S22 IGC.GameServer_R_dump.exe sub_140642AB0: highest agro among100 slots; admin2, disconnected/dead, distance>7 and safe tiles are excluded.
// Local correction validates both object indices before their single role binding; corrupt candidate slots are reset instead of dereferenced.
int TMonsterAIAgro::GetMaxAgroUserIndex(int iMonsterIndex)
{
	if (ObjectMaxRange(iMonsterIndex) == FALSE)
	{
		return -1;
	}

	LPOBJ lpMonster = &gObj[iMonsterIndex];
	int iMaxAgroUserIndex = -1;
	int iMaxAgro = -1;

	for (int i = 0; i < MAX_MONSTER_AI_AGRO; i++)
	{
		int iTargetIndex = this->m_Agro[i].GetUserIndex();

		if (iTargetIndex == -1)
		{
			continue;
		}

		if (ObjectMaxRange(iTargetIndex) == FALSE)
		{
			this->m_Agro[i].Reset();
			continue;
		}

		LPOBJ lpTarget = &gObj[iTargetIndex];

		if ((lpTarget->Authority & 2) == 2)
		{
			continue;
		}

		if (gObjIsConnected(lpTarget) == FALSE || lpTarget->Live == FALSE)
		{
			this->m_Agro[i].Reset();
			continue;
		}

		if (gObjCalDistance(lpMonster, lpTarget) > 7)
		{
			continue;
		}

		BYTE btAttr = MapC[lpTarget->MapNumber].GetAttr(lpTarget->X, lpTarget->Y);

		if ((btAttr & 1) != 0)
		{
			continue;
		}

		int iAgro = this->m_Agro[i].GetAgroValue();

		if (iAgro > iMaxAgro)
		{
			iMaxAgroUserIndex = iTargetIndex;
			iMaxAgro = iAgro;
		}
	}

	return iMaxAgroUserIndex;
}




//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

