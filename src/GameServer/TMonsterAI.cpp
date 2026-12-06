// TMonsterAI.cpp: implementation of the TMonsterAI class.
//	GS-N	1.00.18	JPN	0x0055A7A0	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "gObjMonster.h"
#include "TMonsterAI.h"
#include "TMonsterAIRule.h"
#include "TMonsterAIUnit.h"
#include "TMonsterAIUtil.h"
#include "CrywolfUtil.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "user.h"
#include "configread.h"
#include "PathSystem.h"
#include "MonsterKillCount.h"
#include "CashShop.h"
#include "ItemDropControl.h"
#include "HuntingRecord.h"

static TMonsterAIUtil MONSTER_UTIL;
static CCrywolfUtil UTIL;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterAI::TMonsterAI()
{

}

TMonsterAI::~TMonsterAI()
{

}


// S22 IGC.GameServer_R_dump.exe sub_140641D00: validate each object before AI/message dispatch; original live/connection gates retained.
void TMonsterAI::MonsterAIProc()
{
	TMonsterAIRule::MonsterAIRuleProc();

	for (int n = 0; n < g_ConfigRead.server.GetObjectMaxMonster(); n++)
	{
		if (ObjectMaxRange(n) == FALSE)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[n];

		if (lpObj->m_iCurrentAI == 0 || lpObj->Live == FALSE || lpObj->Connected != PLAYER_PLAYING)
		{
			if (lpObj->m_iCurrentAI != 0)
			{
				TMonsterAI::MonsterStateMsgProc(lpObj->m_Index);
			}
			continue;
		}
		else
		{
			TMonsterAI::UpdateCurrentAIUnit(lpObj->m_Index);
			TMonsterAI::RunAI(lpObj->m_Index, lpObj->Class);
		}
	}
}


// S22 IGC.GameServer_R_dump.exe sub_140641D90: pending messages, AI unit delay and last successful run in monotonic milliseconds.
bool TMonsterAI::RunAI(int iIndex, int iMonsterClass)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];

	TMonsterAI::MonsterStateMsgProc(iIndex);

	if (lpObj->m_iCurrentAI == 0)
	{
		return FALSE;
	}

	TMonsterAIUnit* lpAIUnit = TMonsterAIUnit::FindAIUnit(lpObj->m_iCurrentAI);

	if (lpAIUnit == NULL)
	{
		return FALSE;
	}

	if ((GetTickCount64() - lpObj->m_iLastAIRunTime) < static_cast<ULONGLONG>(lpAIUnit->m_iDelayTime))
	{
		return FALSE;
	}

	if (lpAIUnit->RunAIUnit(iIndex) == FALSE)
	{
		return FALSE;
	}

	lpObj->m_iLastAIRunTime = GetTickCount64();

	return TRUE;
}


// S22 IGC.GameServer_R_dump.exe sub_140641E30: valid index, 20 strict-expired QWORD deadlines, DWORD AI payload.
// Preserve native post-callback release: same-queue reentrancy is not established for this dispatcher.
void TMonsterAI::MonsterStateMsgProc(int iIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	for (int i = 0; i < MAX_MONSTER_SEND_MSG; i++)
	{
		if (gSMMsg[iIndex][i].MsgCode >= 0)
		{
			if (GetTickCount64() > gSMMsg[iIndex][i].MsgTime)
			{
				TMonsterAI::ProcessStateMsg(lpObj, gSMMsg[iIndex][i].MsgCode, gSMMsg[iIndex][i].SendUser, gSMMsg[iIndex][i].SubCode);
				gSMMsg[iIndex][i].MsgCode = -1;
			}
		}
	}
}



// S22 IGC.GameServer_R_dump.exe sub_140641EF0: message 1 of an AI monster only runs the kill count, the GP reward,
// MainItemDropControl and the hunting record (killer user); it does not go through gObjMonsterDieGiveItem
void TMonsterAI::ProcessStateMsg(LPOBJ lpObj, int iMsgCode, int iIndex, int aMsgSubCode)
{
	switch ( iMsgCode )
	{
		case 1:
			{
				LPOBJ lpTargetObj = &gObj[iIndex];

				g_KillCountMng.CheckMonsterKillCount(lpObj->Class, lpTargetObj);	// 140641F3D
				g_CashShop.AddGPMonster(lpObj);	// 140641F45
				g_ItemDropControl.MainItemDropControl(lpObj, lpTargetObj);	// 140641F5E

				if (lpTargetObj->Type == OBJ_USER)
				{
					g_HuntingRecord.AddMonsterKillCount(lpTargetObj->m_Index, lpObj->m_Index);	// 140641F7B
				}
			}
			break;

		case 2:
			if ( gObj[iIndex].Live != FALSE )
			{
				gObjBackSpring(lpObj, &gObj[iIndex]);
			}
			break;

		case 3:
			if ( lpObj->TargetNumber != -1 )
			{
				lpObj->m_Agro->DelAgro(lpObj->TargetNumber);
			}

			lpObj->TargetNumber = -1;
			lpObj->LastAttackerID = -1;
			lpObj->m_ActState.Emotion = 0;
			lpObj->m_ActState.Attack = 0;
			lpObj->m_ActState.Move = 0;
			lpObj->NextActionTime = 1000;
			break;

		case 4:
			lpObj->m_ActState.Emotion = 3;
			lpObj->m_ActState.EmotionCount = 1;
			break;

		case 55:
			gObjAttack(lpObj, &gObj[iIndex], NULL, FALSE, FALSE, 0, FALSE, 0, 0);
			break;

		case 56:
			{
				LPOBJ lpTargetObj = &gObj[iIndex];
				
				if(!gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_POISON))
				{
					if( retResistance(lpTargetObj, 1) == FALSE )
					{
						lpTargetObj->lpAttackObj = lpObj;
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, 3, 0, 0, aMsgSubCode, lpObj->m_Index);	// 1406420AA: the monster is the caster (dump 9th argument)
					}
				}
			}
			break;

		case 57:
			{
				LPOBJ lpTargetObj = &gObj[iIndex];
				gObjBackSpring2(lpTargetObj, lpObj, aMsgSubCode);
			}
			break;
	}
}




// S22 IGC.GameServer_R_dump.exe sub_140642140: current rule AI, or the basic AI when the rule returns zero; no chat or unit dereference.
bool TMonsterAI::UpdateCurrentAIUnit(int iIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (lpObj->Live == FALSE)
	{
		return FALSE;
	}

	int iCurrentAI = TMonsterAIRule::GetCurrentAIUnit(lpObj->Class);

	if (iCurrentAI == 0 && lpObj->m_iBasicAI != 0)
	{
		iCurrentAI = lpObj->m_iBasicAI;
	}

	lpObj->m_iCurrentAI = iCurrentAI;

	return TRUE;
}


// S22 IGC.GameServer_R_dump.exe sub_1406421A0: valid object and nonzero current AI before movement dispatch.
void TMonsterAI::MonsterMoveProc()
{
	for (int i = 0; i < g_ConfigRead.server.GetObjectMaxMonster(); i++)
	{
		if (ObjectMaxRange(i) == FALSE)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[i];

		if (lpObj->m_iCurrentAI != 0)
		{
			TMonsterAI::MonsterMove(i);
		}
	}
}



// dump 140642200
// S22 IGC.GameServer_R_dump.exe sub_140642200: QWORD PathTime and signed64 elapsed.
// Read the clock after path timing/validity helpers as at140642302/140642321; step durations remain DWORD.
void TMonsterAI::MonsterMove(int iIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (MONSTER_UTIL.CheckMovingCondition(lpObj) == FALSE)
	{
		lpObj->PathCur = 0;
		lpObj->PathCount = 0;
		lpObj->PathStartEnd = 0;
		memset(lpObj->PathX, 0, sizeof(lpObj->PathX));
		memset(lpObj->PathY, 0, sizeof(lpObj->PathY));
		memset(lpObj->PathDir, 0, sizeof(lpObj->PathDir));

		return;
	}

	bool bPathSystem = g_ConfigRead.data.common.PathSystem; // 140642241

	if (bPathSystem == true)
	{
		gObjPathApplySight(lpObj);
	}

	if (lpObj->PathCount != 0)
	{
		DWORD dwMoveTime = 0;
		DWORD dwDelayTime = 0;

		if (lpObj->DelayLevel != 0)
		{
			dwDelayTime = 300;
		}
		else
		{
			dwDelayTime = 0;
		}

		lpObj->m_MoveSpeed = 300;

		if ((lpObj->PathDir[lpObj->PathCur] % 2) == 0)
		{
			dwMoveTime = (DWORD)((double)(lpObj->m_MoveSpeed + dwDelayTime) * 1.3);
		}
		else
		{
			dwMoveTime = lpObj->m_MoveSpeed + dwDelayTime;
		}

		bool bWalkTimed = false;

		if (bPathSystem == true) // 1406422E6: the client speed, PathTime is the time of the next step
		{
			dwMoveTime = gObjPathStepTime(lpObj, lpObj->PathDir[lpObj->PathCur]);
			bWalkTimed = gObjPathWalkValid(lpObj);
		}

		LONGLONG iElapsed = (LONGLONG)(GetTickCount64() - lpObj->PathTime);
		bool bReady = bPathSystem ? (iElapsed >= 0) : (iElapsed > (LONGLONG)dwMoveTime);

		if (bReady == true)
		{
			if (lpObj->PathCur < 15)
			{
				lpObj->X = lpObj->PathX[lpObj->PathCur];
				lpObj->Y = lpObj->PathY[lpObj->PathCur];
				lpObj->Dir = lpObj->PathDir[lpObj->PathCur];

				int iStep = gObjPathScheduleStep(lpObj, bPathSystem, bWalkTimed, iElapsed, dwMoveTime); // 140642399 (9.5: PathTime = now)

				lpObj->PathCur++;

				if (g_PathTrace.IsActive() == true) // 1406423FC
				{
					g_PathTrace.Step(lpObj, iStep, bPathSystem ? iElapsed : iElapsed - iStep);
				}

				if (lpObj->PathCur >= lpObj->PathCount)
				{
					lpObj->PathCur = 0;
					lpObj->PathCount = 0;
					lpObj->PathStartEnd = 0;
				}
			}

			CreateFrustrum(lpObj->X, lpObj->Y, iIndex);
		}

		return;
	}

	lpObj->PathCur = 0;
	lpObj->PathCount = 0;
	lpObj->PathStartEnd = 0;
	memset(lpObj->PathX, 0, sizeof(lpObj->PathX));
	memset(lpObj->PathY, 0, sizeof(lpObj->PathY));
	memset(lpObj->PathDir, 0, sizeof(lpObj->PathDir));
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

