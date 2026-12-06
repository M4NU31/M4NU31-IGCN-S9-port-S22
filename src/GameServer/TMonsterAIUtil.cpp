// TMonsterAIUtil.cpp: implementation of the TMonsterAIUtil class.
//	GS-N	1.00.18	JPN	0x00564930	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "TMonsterAIUtil.h"
#include "BuffEffectSlot.h"
#include "TLog.h"
#include "Gamemain.h"
#include "winutil.h"
#include "configread.h"
#include "PathSystem.h"
#include "TMonsterAI.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterAIUtil::TMonsterAIUtil()
{
	return;
}

TMonsterAIUtil::~TMonsterAIUtil()
{
	return;
}

BOOL TMonsterAIUtil::FindMonViewportObj(int iObjIndex, int iTargetObjIndex)
{
	if ( OBJMON_RANGE(iObjIndex) ==  FALSE || ObjectMaxRange(iTargetObjIndex) == FALSE )
		return FALSE;

	for ( int i=0;i<MaxViewportMonster;i++)
	{
		if ( gObj[iObjIndex].VpPlayer[i].state != FALSE )
		{
			if ( iTargetObjIndex == gObj[iObjIndex].VpPlayer[i].number )
			{
				return TRUE;
			}
		}
	}

	return FALSE;
}



void TMonsterAIUtil::SendMonsterV2Msg(LPOBJ lpObj, LPBYTE lpMsg, int size)
{
	for ( int i=0;i<MaxViewportMonster;i++)
	{
		if ( lpObj->VpPlayer2[i].type == OBJ_USER )
		{
			if ( lpObj->VpPlayer2[i].state != FALSE )
			{
				if ( lpObj->Connected > PLAYER_CONNECTED && lpObj->Live != FALSE)
				{
					IOCP.DataSend(lpObj->VpPlayer2[i].number, lpMsg, size);
				}
				else
				{
					lpObj->VpPlayer2[i].number = -1;
					lpObj->VpPlayer2[i].state = FALSE;
					lpObj->VPCount2--;
				}
			}
		}
	}
}


// dump 140647E20
// S22 IGC.GameServer_R_dump.exe sub_140647E20: due steps use signed64 clock delta; LastMove+8A0/PathTime+1A0 store QWORD milliseconds.
BOOL TMonsterAIUtil::FindPathToMoveMonster(LPOBJ lpObj, int iTargetX, int iTargetY, int iMaxPathCount, BOOL bPreventOverMoving)
{
	if (TMonsterAIUtil::CheckMovingCondition(lpObj) == FALSE)
	{
		return FALSE;
	}

	if (MAX_MAP_RANGE(lpObj->MapNumber) == FALSE)
	{
		return FALSE;
	}

	PATH_t Path;
	BOOL bPathFound = FALSE;
	int iTraceX = iTargetX;
	int iTraceY = iTargetY;
	bool bPathSystem = g_ConfigRead.data.common.PathSystem; // 140647E62
	bool bClientSearch = false;

	if (bPathSystem == true)
	{
		gObjPathApplySight(lpObj);

		// 140647EA0: the steps already due are walked before the new path
		for (int i = 0; i < 15 && lpObj->PathCount != 0 && (LONGLONG)(GetTickCount64() - lpObj->PathTime) >= 0; i++)
		{
			TMonsterAI::MonsterMove(lpObj->m_Index);
		}

		bClientSearch = gObjPathUseClientSearch(lpObj);
	}

	if (bPreventOverMoving == 1)
	{
		bPathFound = MapC[lpObj->MapNumber].PathFinding2(lpObj->X, lpObj->Y, iTargetX, iTargetY, &Path, bClientSearch);
	}
	else
	{
		bPathFound = MapC[lpObj->MapNumber].PathFinding4(lpObj->X, lpObj->Y, iTargetX, iTargetY, &Path, bClientSearch);
	}

	if (bPathFound)
	{
		lpObj->m_LastMoveTime = GetTickCount64();

		if (bPathSystem == true) // 140647F78
		{
			lpObj->PathTime = GetTickCount64();
		}

		int iTargetX;
		int iTargetY;
		int iStartX;
		int iStartY;
		int iResultX;
		int iResultY;
		BYTE btTargetDir = 0;

		iStartX = lpObj->X;
		iStartY = lpObj->Y;
		iResultX = lpObj->X;
		iResultY = lpObj->Y;
		lpObj->PathCount = Path.PathNum;
		lpObj->PathCur = 1;
		lpObj->PathStartEnd = 1;

		if (lpObj->PathCount > iMaxPathCount)
		{
			lpObj->PathCount = iMaxPathCount;
		}

		lpObj->PathX[0] = lpObj->X;
		lpObj->PathY[0] = lpObj->Y;
		lpObj->PathDir[0] = lpObj->Dir;

		for (int n = 1; n < lpObj->PathCount; n++)
		{
			iTargetX = Path.PathX[n];
			iTargetY = Path.PathY[n];
			btTargetDir = GetPathPacketDirPos(iTargetX - iResultX, iTargetY - iResultY); // dump 140648021: from the previous tile (9.5 port: from the start)
			lpObj->PathX[n] = iTargetX;
			lpObj->PathY[n] = iTargetY;
			lpObj->PathDir[n] = btTargetDir;
			iResultX += RoadPathTable[btTargetDir * 2];
			iResultY += RoadPathTable[btTargetDir * 2 + 1];
		}

		lpObj->MTX = iResultX;
		lpObj->MTY = iResultY;
		lpObj->TX = iResultX;
		lpObj->TY = iResultY;

		if (lpObj->PathCount > 0)
		{
			MapC[lpObj->MapNumber].ClearStandAttr(iStartX, iStartY);
			MapC[lpObj->MapNumber].SetStandAttr(iResultX, iResultY);
			lpObj->m_OldX = iStartX;
			lpObj->m_OldY = iStartY;
		}
	}

	if (g_PathTrace.IsActive() == true) // 1406480F3
	{
		g_PathTrace.Move(lpObj, lpObj->X, lpObj->Y, iTraceX, iTraceY, bPathFound != FALSE, &Path, bPathFound ? lpObj->PathCount : 0);
	}

	if (bPathFound)
	{
		if (bPathSystem == true) // 140648170: the client walk and the full path (FA:5A)
		{
			gObjPathBuildWalk(lpObj, bClientSearch);
			gObjPathSend(lpObj, Path.PathX, Path.PathY, lpObj->PathCount, -1);
		}

		this->SendMonsterMoveMsg(lpObj);
		return TRUE;
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_1406481D0 (TMonsterAI::MonsterMove, FindPathToMoveMonster): live, regenerated, not teleporting,
// state 2 and no immobilizing buff
BOOL TMonsterAIUtil::CheckMovingCondition(LPOBJ lpObj)
{
	if ( !lpObj->Live )
		return FALSE;

	if ( lpObj->RegenOk > 0 )
		return FALSE;

	if ( lpObj->Teleport )
		return FALSE;

	if ( lpObj->m_State != 2 )
		return FALSE;

	// dump 1406481D0: also the bondage (0xF1) and stun 280 buffs stop the move
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP)
		|| gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZE_2) || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_EARTH_BINDS) || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BONDAGE)
		|| gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN_280))
	{
		return FALSE;
	}

	return TRUE;
}


// S22 IGC.GameServer_R_dump.exe sub_140648280: 10 random tries inside m_MoveRange, NextActionTime 1000
BOOL TMonsterAIUtil::GetXYToPatrol(LPOBJ lpObj)
{
	int maxmoverange = lpObj->m_MoveRange*2+1;
	int searchc=10;
	lpObj->NextActionTime = 1000;
	BYTE tpx;
	BYTE tpy;

	while ( searchc-- != 0 )
	{
		__try
		{
			tpx = (lpObj->X - lpObj->m_MoveRange) + (rand()%maxmoverange);
			tpy = (lpObj->Y - lpObj->m_MoveRange) + (rand()%maxmoverange);
		}
		__except(maxmoverange=1, 1)
		{

		}

		BYTE attr = MapC[lpObj->MapNumber].GetAttr(tpx, tpy);

		if ( (attr&1)!=1 && (attr&2)!=2 && (attr&4)!=4 && (attr&8)!= 8 )
		{
			lpObj->MTX = tpx;
			lpObj->MTY = tpy;
			return TRUE;
		}
	}

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406483A0: away from the target by m_AttackRange / sqrt(2), RoadPathTable fallback
BOOL TMonsterAIUtil::GetXYToEascape(LPOBJ lpObj)
{
	int tpx;	// Target Player X
	int tpy;
	int mtx;	// Monster Target X
	int mty;
	int tx;
	int ty;
	int searchp = 0;
	int sn = 0;
	int searchcount = MAX_ROAD_PATH_TABLE/2-1;
	BYTE attr;
	BOOL result = 0;
	LPOBJ lpTargetObj;

	int iTargetIndex = lpObj->TargetNumber;

	if ( ObjectMaxRange(iTargetIndex) == FALSE )
	{
		return FALSE;
	}

	lpTargetObj = &gObj[iTargetIndex];
	tpx = lpTargetObj->X;
	mtx = tpx;
	tpy = lpTargetObj->Y;
	mty = tpy;
	tx = lpObj->X;
	ty = lpObj->Y;
	int dis = lpObj->m_AttackRange / sqrt(2.0);

	if ( lpObj->X < mtx )
	{
		tx -= dis;
	}

	if ( lpObj->X > mtx )
	{
		tx += dis;
	}

	if ( lpObj->Y < mty )
	{
		ty -= dis;
	}

	if ( lpObj->Y > mty )
	{
		ty += dis;
	}

	searchp = GetPathPacketDirPos( (lpObj->X - tx), (lpObj->Y - ty) ) * 2;

	if ( MapC[lpObj->MapNumber].GetStandAttr(tx, ty) == 0 )
	{
		while ( searchcount-- )
		{
			mtx = lpObj->X + RoadPathTable[searchp];
			mty = lpObj->Y + RoadPathTable[1+searchp];
			attr = MapC[lpObj->MapNumber].GetAttr(mtx, mty);
			
			if ( (attr&1) != 1 && (attr&2) != 2 && (attr&4) != 4 && (attr&8) != 8  )
			{
				lpObj->MTX = mtx;
				lpObj->MTY = mty;
				return TRUE;
			}

			searchp += 2;

			if ( searchp > MAX_ROAD_PATH_TABLE-1 )
			{
				searchp = 0;
			}
		}

		return FALSE;
	}

	attr = MapC[lpObj->MapNumber].GetAttr(tx, ty);

	if ( (attr&1) != 1 && (attr&2) != 2 && (attr&4) != 4 && (attr&8) != 8  )
	{
		lpObj->MTX = tx;
		lpObj->MTY = ty;
		return TRUE;
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_1406485C0: next to the target by m_AttackRange / sqrt(2), RoadPathTable fallback
BOOL TMonsterAIUtil::GetXYToChase(LPOBJ lpObj)
{
	int tpx;	// Target Player X
	int tpy;
	int mtx;	// Monster Target X
	int mty;
	int searchp = 0;
	int sn = 0;
	int searchcount = MAX_ROAD_PATH_TABLE/2-1;
	BYTE attr;
	BOOL result = 0;
	LPOBJ lpTargetObj;

	int iTargetIndex = lpObj->TargetNumber;

	if ( ObjectMaxRange(iTargetIndex) == FALSE )
	{
		return FALSE;
	}

	lpTargetObj = &gObj[iTargetIndex];
	tpx = lpTargetObj->X;
	mtx = tpx;
	tpy = lpTargetObj->Y;
	mty = tpy;
	int dis = lpObj->m_AttackRange / sqrt(2.0);

	if ( lpObj->X < mtx )
	{
		tpx -= dis;
	}

	if ( lpObj->X > mtx )
	{
		tpx += dis;
	}

	if ( lpObj->Y < mty )
	{
		tpy -= dis;
	}

	if ( lpObj->Y > mty )
	{
		tpy += dis;
	}

	searchp = GetPathPacketDirPos( (lpTargetObj->X - tpx), (lpTargetObj->Y - tpy) ) * 2;

	if ( MapC[lpObj->MapNumber].GetStandAttr(tpx, tpy) == 0 )
	{
		while ( searchcount-- )
		{
			mtx = lpTargetObj->X + RoadPathTable[searchp];
			mty = lpTargetObj->Y + RoadPathTable[1+searchp];
			attr = MapC[lpObj->MapNumber].GetAttr(mtx, mty);
			
			if ( (attr&1) != 1 && (attr&2) != 2 && (attr&4) != 4 && (attr&8) != 8  )
			{
				lpObj->MTX = mtx;
				lpObj->MTY = mty;
				return TRUE;
			}

			searchp += 2;

			if ( searchp > MAX_ROAD_PATH_TABLE-1 )
			{
				searchp = 0;
			}
		}

		return FALSE;
	}

	attr = MapC[lpObj->MapNumber].GetAttr(tpx, tpy);

	if ( (attr&1) != 1 && (attr&2) != 2 && (attr&4) != 4 && (attr&8) != 8  )
	{
		lpObj->MTX = tpx;
		lpObj->MTY = tpy;
		return TRUE;
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_140648800: C1 F7 move (index, MTX, MTY, Dir << 4) to the viewport, always TRUE.
// The dump has no class 541 exception: the old debug return that dropped the move of that monster was removed
BOOL TMonsterAIUtil::SendMonsterMoveMsg(LPOBJ lpObj)
{
	PMSG_RECVMOVE pMove;

	PHeadSetB((LPBYTE)&pMove, S2C_MOVE, sizeof(pMove));
	pMove.NumberH = SET_NUMBERH(lpObj->m_Index);
	pMove.NumberL = SET_NUMBERL(lpObj->m_Index);
	pMove.X = lpObj->MTX;
	pMove.Y = lpObj->MTY;
	pMove.Path = lpObj->Dir << 4;

	this->SendMonsterV2Msg(lpObj, (LPBYTE)&pMove, pMove.h.size);
	return TRUE;
}




//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

