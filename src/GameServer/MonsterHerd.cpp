//////////////////////////////////////////////////////////////////////
// MonsterHerd.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
#include "stdafx.h"
#include "MonsterHerd.h"
#include "MapClass.h"
#include "GameMain.h"
#include "gObjMonster.h"
#include "BuffEffectSlot.h"
#include "PathSystem.h"
// GS-N 0.99.60T 0x004084D0
//	GS-N	1.00.18	JPN	0x0040B8F0	-	Completed

MonsterHerd::MonsterHerd()
{
	this->m_iMapNumber =-1;
	this->m_iCUR_X =0;
	this->m_iCUR_Y =0;
	this->m_iRADIUS =0;
	this->m_bHerdActive =0;
	this->m_bHasInfo=0;
	
	InitializeCriticalSection(&this->m_critMonsterHerd);
}



// S22 IGC.GameServer_R_dump.exe sub_1405459B0 (vtable slot 0)
MonsterHerd::~MonsterHerd()
{
	DeleteCriticalSection(&this->m_critMonsterHerd);
}



// S22 IGC.GameServer_R_dump.exe sub_140545A20 (vtable slot 1)
BOOL MonsterHerd::SetTotalInfo(int iMapNumber, int iRadius, int iStartX, int iStartY)
{
	if ( MAX_MAP_RANGE(iMapNumber) == FALSE ) 
	{
		return FALSE;
	}

	if ( ((iStartX < 0)? FALSE : (iStartX > 254 )? FALSE : TRUE ) == FALSE || ( ( iStartY < 0)?FALSE : (iStartY > 254)? FALSE : TRUE) == FALSE)
	{
		return FALSE;
	}

	BYTE btMapAttr = MapC[iMapNumber].GetAttr(iStartX, iStartY);

	if ( ( btMapAttr & 1) == 1  || (btMapAttr & 4) == 4 || (btMapAttr&8)==8)
	{
		return FALSE;
	}

	if ( ( ( iRadius < 0 )? FALSE : ( iRadius > 15 )? FALSE : TRUE ) == FALSE )
	{
		return FALSE;
	}

	this->m_iMapNumber = iMapNumber;
	this->m_iCUR_X = iStartX;
	this->m_iCUR_Y = iStartY;
	this->m_iRADIUS = iRadius;
	this->m_bHasInfo = 1;
	return TRUE;
}



// S22 IGC.GameServer_R_dump.exe sub_140545AD0 (vtable slot 2)
BOOL MonsterHerd::AddMonster(int iMonsterType, BOOL bRegen, BOOL bAttackFirst)
{
	if ( this->m_bHasInfo == 0 )
	{
		return false;
	}

	int iIndex;
	BYTE btMapNumber = this->m_iMapNumber;
	BYTE cX=0;
	BYTE cY=0;

	if (this->GetRandomLocation(cX, cY) == FALSE )
	{
		return false;
	}

	iIndex = gObjAddMonster(this->m_iMapNumber);

	if ( iIndex >= 0 )
	{
		gObj[iIndex].m_PosNum = -1;
		gObj[iIndex].X = cX;
		gObj[iIndex].Y = cY;
		gObj[iIndex].MapNumber = this->m_iMapNumber;
		gObj[iIndex].TX = gObj[iIndex].X;
		gObj[iIndex].TY = gObj[iIndex].Y;
		gObj[iIndex].m_OldX = gObj[iIndex].X;
		gObj[iIndex].m_OldY = gObj[iIndex].Y;
		gObj[iIndex].StartX = gObj[iIndex].X;
		gObj[iIndex].StartY = gObj[iIndex].Y;

		LPMONSTER_ATTRIBUTE iAttr = gMAttr.GetAttr(iMonsterType);

		if ( iAttr == NULL )
		{
			gObjDel(iIndex);
			return false;
		}

		gObj[iIndex].Level = iAttr->m_Level;
		gObjSetMonster(iIndex, iMonsterType);
		gObj[iIndex].MaxRegenTime = 1000;
		gObj[iIndex].Dir = rand() % 8;
		gObj[iIndex].m_bIsInMonsterHerd = 1;
		gObj[iIndex].m_bIsMonsterAttackFirst = bAttackFirst;
		gObj[iIndex].m_lpMonsterHerd = this;

		EnterCriticalSection(&this->m_critMonsterHerd);

		_MONSTER_HERD_DATA pMonsterData;
		pMonsterData.m_iIndex = iIndex;
		pMonsterData.m_iType = iMonsterType;
		pMonsterData.m_iX = cX;
		pMonsterData.m_iY = cY;	// #error Apply Deathway Fix, change btXMap for btYMap
		pMonsterData.m_bRegen = bRegen;

		this->m_mapMonsterHerd.insert( std::pair<int, _MONSTER_HERD_DATA>(iIndex, pMonsterData) );

		LeaveCriticalSection(&this->m_critMonsterHerd);
	}
	else
	{
		return FALSE;
	}

	return TRUE;

}



// S22 IGC.GameServer_R_dump.exe sub_140545CB0 (vtable slot 3). Original defect (dump and S5): the radius was stored only when it
// was OUT of 0..15 (js / jle skip the store for a valid value), so the random radius of the Ring / XMas attack events was always
// ignored. Fixed: a valid radius is stored, an invalid one is ignored.
void MonsterHerd::SetRadius(int iRadius)
{
	if ( ((iRadius<0)?FALSE:(iRadius>15)?FALSE:TRUE) == FALSE )
	{
		return;
	}

	this->m_iRADIUS = iRadius;
}



// S22 IGC.GameServer_R_dump.exe sub_140545CC0 (vtable slot 4)
void MonsterHerd::SetPosition(BYTE iTX, BYTE iTY)
{
	if ( this->m_bHasInfo == 0 )
	{
		return;
	}

	BYTE btMapAttr = MapC[this->m_iMapNumber].GetAttr(iTX, iTY);

	if ( (btMapAttr&1) == 1 || (btMapAttr&4)==4 || (btMapAttr&8) == 8 )
	{
		return;
	}

	this->m_iCUR_X = iTX;
	this->m_iCUR_Y = iTY;
}



// S22 IGC.GameServer_R_dump.exe sub_140545D20 (vtable slot 5)
BOOL MonsterHerd::Start()
{
	if ( this->m_bHerdActive != 0 )
	{
		return FALSE;
	}

	if ( this->m_bHasInfo == 0 )
	{
		return FALSE;
	}

	this->m_bHerdActive = 1;
	return TRUE;
}



// S22 IGC.GameServer_R_dump.exe sub_140545D40 (vtable slot 6)
void MonsterHerd::Stop()
{
	this->m_bHerdActive = 0;

	if ( this->m_mapMonsterHerd.empty() == false )
	{
		EnterCriticalSection(&this->m_critMonsterHerd);

		if ( this->m_mapMonsterHerd.empty() != false )
		{
			LeaveCriticalSection(&this->m_critMonsterHerd);
		}
		else
		{
			for ( std::map<int, _MONSTER_HERD_DATA>::iterator _Iter = this->m_mapMonsterHerd.begin() ; _Iter != this->m_mapMonsterHerd.end() ; _Iter++)
			{
				_MONSTER_HERD_DATA & pMH_DATA = _Iter->second;
				gObjDel(pMH_DATA.m_iIndex);
			}

			this->m_mapMonsterHerd.erase( this->m_mapMonsterHerd.begin(), this->m_mapMonsterHerd.end() );
			LeaveCriticalSection(&this->m_critMonsterHerd);
		}
	}

}

// S22 IGC.GameServer_R_dump.exe sub_1405463C0 (vtable slot 7 of MonsterHerd and of the DoppelGanger / Ring / XMas herds, no
// override): TRUE when iIndex is a playing monster (Connected 3, Type 2) inside the herd circle,
// (X - m_iCUR_X)^2 + (Y - m_iCUR_Y)^2 <= m_iRADIUS^2. Restored: the S5 version had been removed as dead code on 25/10, and without
// it every later virtual of the class was one slot off the dump vtable.
BOOL MonsterHerd::CheckInRadius(int iIndex)
{
	if ( ObjectMaxRange(iIndex) == false )
	{
		return FALSE;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	if ( lpMonster->Connected != PLAYER_PLAYING || lpMonster->Type != OBJ_MONSTER )
	{
		return FALSE;
	}

	int iX2 = (lpMonster->X - this->m_iCUR_X) * (lpMonster->X - this->m_iCUR_X);
	int iY2 = (lpMonster->Y - this->m_iCUR_Y) * (lpMonster->Y - this->m_iCUR_Y);

	if ( (this->m_iRADIUS * this->m_iRADIUS) < (iX2 + iY2) )
	{
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_140545F40 (vtable slot 13)
_MONSTER_HERD_DATA * MonsterHerd::GetMonsterData(int iIndex)
{
	if ( ObjectMaxRange(iIndex) == FALSE )
	{
		return NULL;
	}

	LPOBJ lpOBJ = &gObj[iIndex];

	if ( lpOBJ->Connected != PLAYER_PLAYING || lpOBJ->Type != OBJ_MONSTER )
	{
		return NULL;
	}

	MonsterHerd * lpMH = (MonsterHerd *)lpOBJ->m_lpMonsterHerd;

	if ( lpMH == NULL )
	{
		return NULL;
	}

	_MONSTER_HERD_DATA * lpMHD_RETURN = NULL;

	EnterCriticalSection(&lpMH->m_critMonsterHerd);
	
	std::map<int, _MONSTER_HERD_DATA>::iterator it = lpMH->m_mapMonsterHerd.find(iIndex);

	if ( it != lpMH->m_mapMonsterHerd.end() )
	{
		lpMHD_RETURN = &it->second;
	}

	LeaveCriticalSection(&lpMH->m_critMonsterHerd);

	return lpMHD_RETURN;
}


// S22 IGC.GameServer_R_dump.exe sub_140546010 (vtable slot 14)
void MonsterHerd::BeenAttacked(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if ( lpObj == NULL )
	{
		return;
	}

	if ( lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_MONSTER )
	{
		return;
	}

	if ( lpTargetObj->Connected != PLAYER_PLAYING )
	{
		return;
	}

	if ( this->m_bHerdActive == 0 )
	{
		return;
	}

	for ( std::map<int, _MONSTER_HERD_DATA>::iterator it = this->m_mapMonsterHerd.begin(); it != this->m_mapMonsterHerd.end() ; it++)
	{
		_MONSTER_HERD_DATA * lpMHD = &it->second;

		if (  ObjectMaxRange(lpMHD->m_iIndex)== FALSE )
		{
			continue;
		}

		if ( gObj[lpMHD->m_iIndex].Live == FALSE || gObj[lpMHD->m_iIndex].m_State != 2 )
		{
			continue;
		}

		if ( gObj[lpMHD->m_iIndex].m_lpMonsterHerd != lpObj->m_lpMonsterHerd )
		{
			continue;
		}

		if ( lpMHD->m_iIndex == lpObj->m_Index )
		{
			continue;
		}

		if ( gObj[lpMHD->m_iIndex].TargetNumber == -1 )
		{
			if ( (rand()%100) < 70 )
			{
				gObj[lpMHD->m_iIndex].TargetNumber = lpTargetObj->m_Index;
				gObj[lpMHD->m_iIndex].m_ActState.Emotion = 1;
				gObj[lpMHD->m_iIndex].m_ActState.EmotionCount = 50;
				continue;
			}
		}
		else if ( (rand()%100) < 30 )
		{
			gObj[lpMHD->m_iIndex].TargetNumber = lpTargetObj->m_Index;
			gObj[lpMHD->m_iIndex].m_ActState.Emotion = 1;
			gObj[lpMHD->m_iIndex].m_ActState.EmotionCount = 50;
			continue;
		}
	}
}



// S22 IGC.GameServer_R_dump.exe sub_1405461F0 (vtable slot 15)
void MonsterHerd::OrderAttack(LPOBJ lpObj, LPOBJ lpTargetObj, int iAttackPercent)
{
	if ( lpObj == NULL )
	{
		return;
	}

	if ( lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_MONSTER )
	{
		return;
	}

	if ( lpTargetObj->Connected != PLAYER_PLAYING )
	{
		return;
	}

	if ( this->m_bHerdActive == 0 )
	{
		return;
	}

	if ( ((iAttackPercent<0)?FALSE:(iAttackPercent>100)?FALSE:TRUE) == FALSE )
	{
		return;
	}

	for ( std::map<int, _MONSTER_HERD_DATA>::iterator it = this->m_mapMonsterHerd.begin(); it != this->m_mapMonsterHerd.end() ; it++)
	{
		_MONSTER_HERD_DATA * lpMHD = &it->second;

		if ( ObjectMaxRange(lpMHD->m_iIndex)  == FALSE )
		{
			continue;
		}

		if ( gObj[lpMHD->m_iIndex].Live == FALSE || gObj[lpMHD->m_iIndex].m_State != 2 )
		{
			continue;
		}

		if ( gObj[lpMHD->m_iIndex].m_lpMonsterHerd != lpObj->m_lpMonsterHerd )
		{
			continue;
		}

		if ( lpMHD->m_iIndex == lpObj->m_Index )
		{
			continue;
		}

		if ( (rand()%100) < iAttackPercent )
		{
			gObj[lpMHD->m_iIndex].TargetNumber = lpTargetObj->m_Index;
			gObj[lpMHD->m_iIndex].m_ActState.Emotion = 1;
			gObj[lpMHD->m_iIndex].m_ActState.EmotionCount = 50;

			continue;
		}
	}
}





// S22 IGC.GameServer_R_dump.exe sub_140546430 (vtable slot 8)
BOOL MonsterHerd::GetCurrentLocation(BYTE&cX, BYTE& cY)
{
	if ( this->m_bHasInfo == 0 )
	{
		return FALSE;
	}

	cX = this->m_iCUR_X;
	cY = this->m_iCUR_Y ;

	return TRUE;
}


// S22 IGC.GameServer_R_dump.exe sub_140546450 (vtable slot 9)
BOOL MonsterHerd::GetRandomLocation(BYTE& cX, BYTE& cY)
{
	if ( this->m_bHasInfo == 0 )
	{
		return FALSE;
	}

	int iCount = 100;

	while ( iCount-- != 0)
	{
		cX = rand()%(this->m_iRADIUS+1) * (((rand()%2==0)?-1:1)) + this->m_iCUR_X;
		cY = rand()%(this->m_iRADIUS+1) * (((!(rand()%2)))?-1:1) + this->m_iCUR_Y;

		BYTE attr = MapC[this->m_iMapNumber].GetAttr(cX, cY);

		if ( attr == 0 )
		{
			return TRUE;
		}
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_140546550 (vtable slot 10)
BOOL MonsterHerd::CheckLocation(BYTE& cX, BYTE& cY)
{
	BYTE btMapAttr = MapC[this->m_iMapNumber].GetAttr(cX, cY);

	if ( (btMapAttr&1) == 1 || (btMapAttr&4) == 4 || (btMapAttr&8) == 8 )
	{
		return FALSE;
	}

	return TRUE;
}



// S22 IGC.GameServer_R_dump.exe sub_1405465A0 (vtable slot 11)
BOOL MonsterHerd::MoveHerd(BYTE iTX, BYTE iTY)
{
	if ( this->m_bHasInfo == 0 )
	{
		return FALSE;
	}

	BYTE btMapAttr = MapC[this->m_iMapNumber].GetAttr(iTX, iTY);

	if ( (btMapAttr&1) == 1 || (btMapAttr&4) == 4 || (btMapAttr&8) == 8 )
	{
		return FALSE;
	}

	this->m_iCUR_X = iTX;
	this->m_iCUR_Y = iTY;

	return TRUE;
}



// S22 IGC.GameServer_R_dump.exe sub_1400817C0 (vtable slot 12, shared 'return 0' stub)
BOOL MonsterHerd::MonsterHerdItemDrop(LPOBJ lpObj)
{
	return FALSE;	// NO MACRO
}

// S22 IGC.GameServer_R_dump.exe sub_140546610 (vtable slot 17)
void MonsterHerd::MonsterMoveAction(LPOBJ lpObj)
{
	if ( gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) == TRUE )
	{
		return;
	}

	if ( lpObj == NULL )
	{
		return;
	}

	if ( lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_MONSTER )
	{
		return;
	}

	int searchc = 10;
	BYTE tpx;
	BYTE tpy;

	lpObj->NextActionTime = 1000;

	while ( searchc-- != 0 )
	{
		BOOL ret = this->GetRandomLocation(tpx, tpy);

		if ( ret != FALSE )
		{
			lpObj->TargetNumber = -1;
			lpObj->m_ActState.Attack = 0;
			lpObj->NextActionTime = 500;
			lpObj->m_ActState.Emotion = 0;
			lpObj->MTX = tpx;
			lpObj->MTY = tpy;
			lpObj->m_ActState.Move = 1;

			break;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140081830 (vtable slot 18, shared empty stub)
void MonsterHerd::MonsterAttackAction(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	return;	// Here goes a MACRO
}

//*******************************************************
// START REVIEW HERE

// S22 IGC.GameServer_R_dump.exe sub_1405466F0 (vtable slot 16)
void MonsterHerd::MonsterBaseAct(LPOBJ lpObj)
{
	LPOBJ lpTargetObj = NULL;

	if ( lpObj->TargetNumber >= 0 )
	{
		lpTargetObj = &gObj[lpObj->TargetNumber];
	}
	else
	{
		lpObj->m_ActState.Emotion = 0;
	}

	switch ( lpObj->m_ActState.Emotion )
	{
		case 0:
			{
				if ( lpObj->m_ActState.Attack != 0 )
				{
					lpObj->m_ActState.Attack = 0;
					lpObj->TargetNumber = -1;
					lpObj->NextActionTime = 500;
				}

				int actcode1 = rand() % 2;

				if ( actcode1 == 0 )
				{
					lpObj->m_ActState.Rest = 1;
					lpObj->NextActionTime = 500;
				}
				else if ( lpObj->m_MoveRange > 0 )
				{
					if ( gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STONE) == FALSE )
					{
						this->MonsterMoveAction(lpObj);
					}
				}

				if ( lpObj->m_bIsMonsterAttackFirst != false )
				{
					lpObj->TargetNumber = gObjMonsterSearchEnemy(lpObj, OBJ_USER);

					if ( lpObj->TargetNumber >= 0 )
					{
						lpObj->m_ActState.EmotionCount = 30;
						lpObj->m_ActState.Emotion = 1;
					}
				}
			}
			break;

		case 1:

			if ( lpObj->m_ActState.EmotionCount > 0 )
			{
				lpObj->m_ActState.EmotionCount --;
			}
			else
			{
				lpObj->m_ActState.Emotion = 0;
			}

			if ( lpObj->TargetNumber >= 0 && lpObj->PathStartEnd == 0 )
			{
				int dis = gObjCalDistance(lpObj, lpTargetObj);
				int attackRange;

				if ( lpObj->m_AttackType >= 100 )
				{
					attackRange = lpObj->m_AttackRange + 2;
				}
				else
				{
					attackRange = lpObj->m_AttackRange;
				}

				if ( dis <= attackRange )
				{
					int tuser = lpObj->TargetNumber;

					if (!ObjectMaxRange(tuser))
					{
						break;
					}

					int map = gObj[tuser].MapNumber;

					if ( MAX_MAP_RANGE(map) == FALSE )
					{
						g_Log.AddC(TColor::Red, "[ERROR] MAX_MAP_RANGE (MonsterHerd) == FALSE (%d)", map);
						break;
					}

					if ( MapC[map].CheckWall(lpObj->X, lpObj->Y, gObj[tuser].X, gObj[tuser].Y) == TRUE )
					{
						BYTE attr = MapC[map].GetAttr(gObj[tuser].X, gObj[tuser].Y);

						if ( (attr&1) != 1 )
						{
							lpObj->m_ActState.Attack = 1;
							lpObj->m_ActState.EmotionCount = (rand()%30+20);
						}
						else
						{
							lpObj->TargetNumber = -1;
							lpObj->m_ActState.EmotionCount = 30;
							lpObj->m_ActState.Emotion = 1;
						}

						lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X-lpObj->X, lpTargetObj->Y-lpObj->Y);
						lpObj->NextActionTime = lpObj->m_AttackSpeed;
					}
				}
				else
				{
					if ( gObjMonsterGetTargetPos(lpObj) == TRUE )
					{
						if ( MAX_MAP_RANGE(lpObj->MapNumber) == FALSE )
						{
							g_Log.AddC(TColor::Red, "[ERROR] MAX_MAP_RANGE (MonsterHerd) == FALSE (%d)", lpObj->MapNumber);
							break;
						}

						if ( MapC[lpObj->MapNumber].CheckWall(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY) == TRUE ||
							gObjMonsterChaseAroundWalls(lpObj, lpTargetObj) == TRUE )	// S22 [MonsterMove] ChaseAroundWalls (dump 14054696C)
						{
							lpObj->m_ActState.Move = 1;
							lpObj->NextActionTime = 400;
							lpObj->Dir = GetPathPacketDirPos(lpTargetObj->X - lpObj->X, lpTargetObj->Y-lpObj->Y);
						}
						else
						{
							this->MonsterMoveAction(lpObj);
							lpObj->m_ActState.Emotion = 3;
							lpObj->m_ActState.EmotionCount = 10;
						}
					}
					else
					{
						this->MonsterMoveAction(lpObj);
						lpObj->m_ActState.Emotion = 3;
						lpObj->m_ActState.EmotionCount = 10;
					}
				}
			}

			break;

		case 3:

			if ( lpObj->m_ActState.EmotionCount > 0 )
			{
				lpObj->m_ActState.EmotionCount--;
			}
			else
			{
				lpObj->m_ActState.Emotion = 0;
			}

			lpObj->m_ActState.Move = 0;
			lpObj->m_ActState.Attack = 0;
			lpObj->NextActionTime = 400;

			break;
	}
}
	

// S22 IGC.GameServer_R_dump.exe sub_140081830 (vtable slot 19, shared empty stub)
void MonsterHerd::MonsterDieAction(LPOBJ lpObj)
{
	return;	// Here goes a MACRO
}

// S22 IGC.GameServer_R_dump.exe sub_140546AD0 (vtable slot 20)
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14042B660/sub_140662A70/sub_140670B20/sub_140683D70: shared QWORD object-clock producer; native DWORD duration arithmetic is sign-extended only at its QWORD store.
BOOL MonsterHerd::MonsterRegenAction(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		return FALSE;
	}

	if (lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_MONSTER)
	{
		return FALSE;
	}

	MonsterHerd* lpMH = (MonsterHerd*)lpObj->m_lpMonsterHerd;

	if (lpMH == NULL)
	{
		return FALSE;
	}

	_MONSTER_HERD_DATA* lpMHD = lpMH->GetMonsterData(lpObj->m_Index);

	if (lpMHD == NULL || lpMHD->m_bRegen == FALSE)
	{
		return FALSE;
	}

	lpObj->Life = lpObj->AddLife + lpObj->MaxLife;
	lpObj->Mana = lpObj->AddMana + lpObj->MaxMana;
	lpObj->Live = TRUE;
	lpObj->m_SkillInfo.PoisonType = 0;
	lpObj->m_SkillInfo.IceType = 0;
	lpObj->Teleport = 0;
	lpObj->m_ViewState = 0;

	for (int i = 0; i < MAX_SELF_DEFENSE; i++)
	{
		lpObj->SelfDefenseTime[i] = 0;
	}

	gObjTimeCheckSelfDefense(lpObj);
	gObjClearBuffEffect(lpObj, CLEAR_TYPE_DIEREGEN);
	gObjClearViewport(lpObj);
	gObjViewportListProtocolDestroy(lpObj);
	gObjViewportClose(lpObj);

	lpObj->m_ActState.Attack = 0;
	lpObj->m_ActState.EmotionCount = 0;
	lpObj->m_ActState.Escape = 0;
	lpObj->m_ActState.Move = 0;
	lpObj->m_ActState.Rest = 0;
	lpObj->m_ActState.Emotion = 0;
	lpObj->TargetNumber = -1;
	lpObj->NextActionTime = 5000;

	BYTE cX;
	BYTE cY;
	int iCount = 100;
	BOOL bGetPosition = FALSE;

	while (iCount-- != 0)
	{
		if (lpMH->GetRandomLocation(cX, cY) != FALSE)
		{
			bGetPosition = TRUE;
			break;
		}
	}

	if (bGetPosition == FALSE)
	{
		lpObj->Live = FALSE;
		lpObj->m_State = 4;
		lpObj->RegenTime = GetTickCount64();
		lpObj->DieRegen = TRUE;

		return FALSE;
	}

	lpObj->X = cX;
	lpObj->Y = cY;
	lpObj->MTX = lpObj->X;
	lpObj->MTY = lpObj->Y;
	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->StartX = lpObj->X;
	lpObj->StartY = lpObj->Y;

	gObjMonsterHitDamageInit(lpObj);
	CreateFrustrum(lpObj->X, lpObj->Y, lpObj->m_Index);

	lpObj->DieRegen = FALSE;
	lpObj->m_State = 1;

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1400817C0 (vtable slot 21, shared 'return 0' stub)
int MonsterHerd::GetPosIndex()
{
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1400817C0 (vtable slot 22, shared 'return 0' stub)
int MonsterHerd::GetEndPosIndex()
{
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_140081830 (vtable slot 23, shared empty stub)
void MonsterHerd::SetPosIndex(int nPosIndex)
{
	return;
}

// S22 IGC.GameServer_R_dump.exe sub_1400817C0 (vtable slot 24, shared 'return 0' stub)
int MonsterHerd::IsMove()
{
	return 0;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

