// TMonsterAIAutomata.cpp: implementation of the TMonsterAIAutomata class.
//	GS-N	1.00.18 JPN 0x0055BC30	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "TMonsterAIAutomata.h"
#include "TMonsterAIGroup.h"
#include "TMonsterAIUtil.h"
#include "TLog.h"

bool TMonsterAIAutomata::s_bDataLoad = FALSE;
TMonsterAIAutomata TMonsterAIAutomata::s_MonsterAIAutomataArray[MAX_MONSTER_AI_AUTOMATA];
static TMonsterAIUtil MONSTER_UTIL;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterAIAutomata::TMonsterAIAutomata()
{
	this->Reset();
}

TMonsterAIAutomata::~TMonsterAIAutomata()
{
	return;
}


void TMonsterAIAutomata::Reset()
{
	for ( int i=0;i<MAX_AI_STATE;i++)
	{
		for ( int j=0;j<MAX_AI_PRIORITY;j++)
		{
			this->m_AIState[i][j].Reset();
		}
	}

	for ( int k=0;k<MAX_AI_STATE;k++)
	{
		this->m_AIStateTransCount[k] = 0;
	}

	this->m_iAutomataNumber = -1;
}

// S22 IGC.GameServer_R_dump.exe sub_140643130: load transitions by automata, current state and priority.
// Local corrections: bounded description copy and scan extent = highest loaded priority + 1, not the number of XML rows.
bool TMonsterAIAutomata::LoadData(LPSTR lpszFileName)
{
	TMonsterAIAutomata::s_bDataLoad = FALSE;

	if (lpszFileName == NULL || strcmp(lpszFileName, "") == 0)
	{
		g_Log.MsgBox("[Monster AI Automata] - File load error : File Name Error");
		return FALSE;
	}

	try
	{
		pugi::xml_document file;
		pugi::xml_parse_result res = file.load_file(lpszFileName);

		if (res.status != pugi::status_ok)
		{
			g_Log.MsgBox("[Monster AI Automata] - Can't Load %s (%s)", lpszFileName, res.description());
			return FALSE;
		}

		TMonsterAIAutomata::DelAllAutomata();

		pugi::xml_node main = file.child("MonsterAI");

		for (pugi::xml_node automata = main.child("Automata"); automata; automata = automata.next_sibling())
		{
			char szStateTransitionDesc[100]{};
			strncpy_s(szStateTransitionDesc, sizeof(szStateTransitionDesc), automata.attribute("Name").as_string(), _TRUNCATE);

			int iAutomataNumber = automata.attribute("Number").as_int();
			int iPriority = automata.attribute("Priority").as_int();
			int iCurrentState = automata.attribute("CurrentState").as_int();
			int iNextState = automata.attribute("NextState").as_int();
			int iTransitionType = automata.attribute("TransitionType").as_int();
			int iTransitionRate = automata.attribute("TransitionRate").as_int();
			int iTransitionValueType = automata.attribute("TransitionValueType").as_int();
			int iTransitionValue = automata.attribute("TransitionValue").as_int();
			int iDelayTime = automata.attribute("DelayTime").as_int();

			if (iAutomataNumber < 0 || iAutomataNumber >= MAX_MONSTER_AI_AUTOMATA)
			{
				g_Log.MsgBox("[Monster AI Automata] - AutomataNumber(%d) Error (%s) File. ", iAutomataNumber, lpszFileName);
				continue;
			}

			if (iCurrentState < 0 || iCurrentState >= MAX_AI_STATE)
			{
				g_Log.MsgBox("[Monster AI Automata] - CurrentState(%d) Error (%s) File. ", iCurrentState, lpszFileName);
				continue;
			}

			if (iNextState < 0 || iNextState >= MAX_AI_STATE)
			{
				g_Log.MsgBox("[Monster AI Automata] - NextState(%d) Error (%s) File. ", iNextState, lpszFileName);
				continue;
			}

			if (iPriority < 0 || iPriority >= MAX_AI_PRIORITY)
			{
				g_Log.MsgBox("[Monster AI Automata] - Priority(%d) Error (%s) File. ", iPriority, lpszFileName);
				continue;
			}

			TMonsterAIAutomata* lpAutomata = &TMonsterAIAutomata::s_MonsterAIAutomataArray[iAutomataNumber];
			TMonsterAIState* lpAIState = &lpAutomata->m_AIState[iCurrentState][iPriority];

			lpAIState->m_iPriority = iPriority;
			lpAIState->m_iCurrentState = iCurrentState;
			lpAIState->m_iNextState = iNextState;
			lpAIState->m_iTransitionType = iTransitionType;
			lpAIState->m_iTransitionRate = iTransitionRate;
			lpAIState->m_iTransitionValueType = iTransitionValueType;
			lpAIState->m_iTransitionValue = iTransitionValue;
			lpAIState->m_iDelayTime = iDelayTime;
			memcpy(lpAIState->m_szStateTransitionDesc, szStateTransitionDesc, sizeof(szStateTransitionDesc));

			lpAutomata->m_iAutomataNumber = iAutomataNumber;

			if (lpAutomata->m_AIStateTransCount[iCurrentState] <= iPriority)
			{
				lpAutomata->m_AIStateTransCount[iCurrentState] = iPriority + 1;
			}
		}

		g_Log.AddC(TColor::Red, "[Monster AI Automata] - %s file is Loaded", lpszFileName);
		TMonsterAIAutomata::s_bDataLoad = TRUE;
	}
	catch (DWORD)
	{
		g_Log.MsgBox("[Monster AI Automata] - Loading Exception Error (%s) File. ", lpszFileName);
	}

	return FALSE;
}



bool TMonsterAIAutomata::DelAllAutomata()
{
	for ( int i =0;i<MAX_MONSTER_AI_AUTOMATA;i++)
	{
		TMonsterAIAutomata::s_MonsterAIAutomataArray[i].Reset();
	}

	return FALSE;
}

TMonsterAIAutomata * TMonsterAIAutomata::FindAutomata(int iAutomataNumber)
{
	if ( iAutomataNumber < 0 || iAutomataNumber >= MAX_MONSTER_AI_AUTOMATA )
	{
		g_Log.Add("[Monster AI Automata] FindAutomata() Error - (AutomataNumber=%d) ", iAutomataNumber);
		return NULL;
	}

	if ( TMonsterAIAutomata::s_MonsterAIAutomataArray[iAutomataNumber].m_iAutomataNumber == iAutomataNumber )
	{
		return &TMonsterAIAutomata::s_MonsterAIAutomataArray[iAutomataNumber];
	}
	
	g_Log.Add("[Monster AI Automata] FindAutomata() Error - (AutomataNumber=%d) ", iAutomataNumber);

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_140643630 (called by TMonsterAIUnit::RunAIUnit 140647BD0): max agro target in the
// viewport, transition types 0..12 of the current state, rand()%100 < rate sets m_iLastAutomataDelay
TMonsterAIState * TMonsterAIAutomata::RunAutomata(int iIndex)
{
	LPOBJ lpObj = &gObj[iIndex];

	if ( MAX_AI_STATE_RANGE(lpObj->m_iCurrentAIState) == FALSE )
		return NULL;

	LPOBJ lpTargetObj = NULL;
	int iMaxAgro = -1;

	int iTargetIndex = lpObj->m_Agro->GetMaxAgroUserIndex(lpObj->m_Index);

	// Search The user with Max Agro to make its enemy
	if ( iTargetIndex != -1 )
	{
		lpTargetObj = &gObj[iTargetIndex];

		if ( MONSTER_UTIL.FindMonViewportObj(lpObj->m_Index, lpTargetObj->m_Index) )
		{
			iMaxAgro = lpObj->m_Agro->GetAgro(iTargetIndex);
			lpObj->TargetNumber = iTargetIndex;
		}
		else
		{
			lpObj->TargetNumber = -1;
			lpTargetObj = NULL;
		}
	}

	bool bRateSuccess = FALSE;

	int iCurrentState = lpObj->m_iCurrentAIState;
	int iMaxStateTransCount = this->m_AIStateTransCount[iCurrentState];

	for ( int iPriority=0;iPriority<iMaxStateTransCount;iPriority++)
	{
		TMonsterAIState * AIState = &this->m_AIState[iCurrentState][iPriority];
		BOOL bTransition = FALSE;	// If there is an apropiate Value it is set to TRUE

		// Choose the right action according Transation Type 
		switch ( AIState->m_iTransitionType )
		{
			case MAI_STATE_TRANS_NO_ENEMY:
				if ( lpTargetObj == NULL )
				{
					bTransition = TRUE;
				}
				break;

			case MAI_STATE_TRANS_IN_ENEMY:
				if ( lpTargetObj )
				{
					if ( gObjCalDistance(lpObj, lpTargetObj) <= lpObj->m_AttackRange )
					{
						bTransition = TRUE;
					}
				}
				break;

			case MAI_STATE_TRANS_OUT_ENEMY:
				if ( lpTargetObj )
				{
					if ( gObjCalDistance(lpObj, lpTargetObj) > lpObj->m_AttackRange )
					{
						bTransition =  TRUE;
					}
				}
				break;

			//case MAI_STATE_TRANS_DIE_ENEMY:

			case MAI_STATE_TRANS_DEC_HP:
				if ( AIState->m_iTransitionValue > lpObj->Life )
				{
					bTransition = TRUE;
				}
				break;

			case MAI_STATE_TRANS_IMMEDIATELY:
				bTransition = TRUE;
				break;

			case MAI_STATE_TRANS_DEC_HP_PER:
				{
					AIState->m_iTransitionValue = (AIState->m_iTransitionValue > 0)? AIState->m_iTransitionValue : 0;
					AIState->m_iTransitionValue = (AIState->m_iTransitionValue < 100 )? AIState->m_iTransitionValue : 100 ;
					int iLife = ((float)lpObj->AddLife + lpObj->MaxLife) * (float)AIState->m_iTransitionValue / 100.0f;

					if ( iLife > lpObj->Life )
					{
						bTransition = TRUE;
					}
				}
				break;

			case MAI_STATE_TRANS_AGRO_UP:
				if ( lpTargetObj )
				{
					if ( iMaxAgro >= AIState->m_iTransitionValue )
					{
						bTransition = TRUE;
					}
				}
				break;

			case MAI_STATE_TRANS_AGRO_DOWN:
				if ( lpTargetObj )
				{
					if ( iMaxAgro <= AIState->m_iTransitionValue )
					{
						bTransition = TRUE;
					}
				}
				break;

			case MAI_STATE_TRANS_GROUP_SOMMON:
				if ( lpObj->m_iGroupNumber )
				{
					if ( TMonsterAIGroup::FindGroupMemberToSommon(lpObj->m_Index, lpObj->m_iGroupNumber, lpObj->m_iGroupMemberGuid) )
					{
						bTransition = TRUE;
					}
				}
				break;	// #error Apply Deathway fix here (Dudi: Fixed?)

			case MAI_STATE_TRANS_GROUP_HEAL:
				if ( lpObj->m_iGroupNumber )
				{
					if ( TMonsterAIGroup::FindGroupMemberToHeal(lpObj->m_Index, lpObj->m_iGroupNumber, lpObj->m_iGroupMemberGuid, 5) )
					{
						bTransition = TRUE;
					}
				}
				break;

			// S22 IGC.GameServer_R_dump.exe sub_140643630 case 12 (140643860): the monster stands on X = TransitionValueType,
			// Y = TransitionValue
			case MAI_STATE_TRANS_ON_POSITION:
				if ( AIState->m_iTransitionValueType == lpObj->X && AIState->m_iTransitionValue == lpObj->Y )
				{
					bTransition = TRUE;
				}
				break;
		}

		// If is Wrong State
		if ( bTransition == FALSE )	
			continue;

		if ( (rand()%100) < AIState->m_iTransitionRate )
		{
			bRateSuccess = TRUE;
			lpObj->m_iLastAutomataDelay = AIState->m_iDelayTime;
			return &this->m_AIState[iCurrentState][iPriority];
		}
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

