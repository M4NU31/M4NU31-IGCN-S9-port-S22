// LifeStone.cpp: implementation of the CLifeStone class.
//	GS-CS	1.00.19	JPN	0x00562650	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "LifeStone.h"
#include "CastleSiege.h"
#include "CastleSiegeSync.h"
#include "Gamemain.h"
#include "user.h"
#include "MapClass.h"
#include "TLog.h"
#include "configread.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CLifeStone g_CsNPC_LifeStone;

CLifeStone::CLifeStone()
{
	return;
}

CLifeStone::~CLifeStone()
{
	return;
}

//////////////////////////////////////////////////////////////////////
// Member Functions
//////////////////////////////////////////////////////////////////////

// S22 IGC.GameServer_R_dump.exe sub_1404FD940: original QWORD regen-clock producer, with single validated role bindings.
int CLifeStone::CreateLifeStone(int iIndex)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];
	int iMonsterIndex = -1;
	BYTE cX = lpObj->X;
	BYTE cY = lpObj->Y;

	if (g_CastleSiegeSync.GetCastleState() != 7)
	{
		MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 179));
		return FALSE;
	}

	if (lpObj->m_PlayerData->GuildStatus != 0x80)
	{
		return FALSE;
	}

	if (lpObj->m_btCsJoinSide < 2)
	{
		MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 176));
		return FALSE;
	}

	if (lpObj->m_PlayerData->lpGuild->lpLifeStone)
	{
		MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 177));
		return FALSE;
	}

	if (cX > 150 && cX < 210 && cY > 175 && cY < 230)
	{
		MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 178));
		return FALSE;
	}

	BYTE btMapAttr = MapC[lpObj->MapNumber].GetAttr(cX, cY);

	if (lpObj->MapNumber != MAP_INDEX_CASTLESIEGE)
	{
		MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 170));
		return FALSE;
	}

	iMonsterIndex = gObjAddMonster(lpObj->MapNumber);

	if (ObjectMaxRange(iMonsterIndex) == TRUE)
	{
		MONSTER_ATTRIBUTE* lpInfo = gMAttr.GetAttr(278);

		if (lpInfo == NULL)
		{
			gObjDel(iMonsterIndex);
			return FALSE;
		}

		gObjSetMonster(iMonsterIndex, 278);

		LPOBJ lpMonster = &gObj[iMonsterIndex];

		lpMonster->m_PlayerData = new USER_DATA();
		lpMonster->Live = TRUE;
		lpMonster->Life = lpInfo->m_Hp;
		lpMonster->MaxLife = lpInfo->m_Hp;
		lpMonster->m_PosNum = -1;
		lpMonster->X = cX;
		lpMonster->Y = cY;
		lpMonster->MTX = cX;
		lpMonster->MTY = cY;
		lpMonster->TX = cX;
		lpMonster->TY = cY;
		lpMonster->m_OldX = cX;
		lpMonster->m_OldY = cY;
		lpMonster->StartX = cX;
		lpMonster->StartY = cY;
		lpMonster->MapNumber = lpObj->MapNumber;
		lpMonster->m_MoveRange = 0;
		lpMonster->Level = lpInfo->m_Level;
		lpMonster->Type = OBJ_MONSTER;
		lpMonster->MaxRegenTime = 1000;
		lpMonster->Dir = 1;
		lpMonster->RegenTime = GetTickCount64();
		lpMonster->m_Attribute = 0;
		lpMonster->DieRegen = 0;
		lpMonster->m_btCsNpcType = OBJ_NPC;
		lpMonster->m_btCsJoinSide = lpObj->m_btCsJoinSide;
		lpMonster->m_PlayerData->lpGuild = lpObj->m_PlayerData->lpGuild;
		lpMonster->m_btCreationState = 0;
		lpObj->m_PlayerData->lpGuild->lpLifeStone = lpMonster;

		MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 180));

		g_Log.Add("[CastleSiege] LifeStone is created - [%s] [%s][%s] (Map:%d)(X:%d, Y:%d)",
				  lpObj->m_PlayerData->lpGuild->Name, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, cX, cY);

		lpObj->m_btLifeStoneCount++;
	}
	else
	{
		MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 181));
		return FALSE;
	}

	return TRUE;
}

int CLifeStone::DeleteLifeStone(int iIndex)
{
	if ( iIndex < 0 || iIndex > g_ConfigRead.server.GetObjectMax()-1 )
		return FALSE;

	LPOBJ lpLifeStone = &gObj[iIndex];

	if ( lpLifeStone->m_PlayerData->lpGuild )
	{
		g_Log.Add("[CastleSiege] LifeStone is broken - [%s]", lpLifeStone->m_PlayerData->lpGuild->Name);
		lpLifeStone->m_PlayerData->lpGuild->lpLifeStone = NULL;
		delete lpLifeStone->m_PlayerData;
	}

	return TRUE;
}

int CLifeStone::SetReSpawnUserXY(int iUserIndex)
{
	if ( !gObjIsConnected(iUserIndex) )
		return FALSE;

	LPOBJ lpUser = &gObj[iUserIndex];

	if ( lpUser->MapNumber != MAP_INDEX_CASTLESIEGE )
		return FALSE;

	if ( lpUser->m_PlayerData->lpGuild == NULL )
		return FALSE;

	BYTE btCsJoinSide = lpUser->m_btCsJoinSide;

	if ( lpUser->m_PlayerData->lpGuild->lpLifeStone == NULL )
		return FALSE;

	LPOBJ lpLifeStone = lpUser->m_PlayerData->lpGuild->lpLifeStone;

	if ( lpLifeStone->m_btCreationState != 5 )
		return FALSE;

	lpUser->MapNumber = MAP_INDEX_CASTLESIEGE;
	lpUser->X = lpLifeStone->X;
	lpUser->Y = lpLifeStone->Y;

	return TRUE;
}

void CLifeStone::LifeStoneAct(int iIndex)
{
	if ( !gObjIsConnected(iIndex))
		return;

	LPOBJ lpObj = &gObj[iIndex];

	lpObj->m_iCreatedActivationTime++;
	BYTE btCreationState = lpObj->m_btCreationState;

	if ( lpObj->m_iCreatedActivationTime < 60 )
		lpObj->m_btCreationState = lpObj->m_iCreatedActivationTime / 12;
	else
		lpObj->m_btCreationState = 5;

	if ( btCreationState != lpObj->m_btCreationState )
		GSProtocol.GCSendObjectCreationState(iIndex);

	if ( lpObj->m_btCreationState < 5 )
		return;

	if ( lpObj->VPCount < 1 ) 
		return;

	int tObjNum = -1;

	for (int i=0;i<MAX_VIEWPORT;i++)
	{
		tObjNum = lpObj->VpPlayer[i].number;

		if ( tObjNum >= 0 )
		{
			if ( gObj[tObjNum].Type == OBJ_USER && gObj[tObjNum].Live )
			{
				if ( gObj[tObjNum].m_btCsJoinSide == lpObj->m_btCsJoinSide )
				{
					if ( abs(lpObj->Y - gObj[tObjNum].Y) <= 3 &&
						 abs(lpObj->X - gObj[tObjNum].X) <= 3 )
					{
						BOOL bLifeChange = FALSE;
						BOOL bManaChange = FALSE;
						BOOL bBpChange = FALSE;

						/*gObj[tObjNum].Life += 100.0f;
						gObj[tObjNum].Mana += 100.0f;
						gObj[tObjNum].BP += 100;*/

						if ( gObj[tObjNum].Life < (gObj[tObjNum].MaxLife + gObj[tObjNum].AddLife))
						{
							gObj[tObjNum].Life += ( gObj[tObjNum].MaxLife + gObj[tObjNum].AddLife ) / 100.0f;

							if ( gObj[tObjNum].Life > (gObj[tObjNum].MaxLife + gObj[tObjNum].AddLife))
								gObj[tObjNum].Life = gObj[tObjNum].MaxLife + gObj[tObjNum].AddLife;

							bLifeChange = TRUE;
						}

						if ( gObj[tObjNum].Mana < (gObj[tObjNum].MaxMana + gObj[tObjNum].AddMana))
						{
							gObj[tObjNum].Mana += ( gObj[tObjNum].MaxMana + gObj[tObjNum].AddMana ) / 100.0f;

							if ( gObj[tObjNum].Mana > (gObj[tObjNum].MaxMana + gObj[tObjNum].AddMana))
								gObj[tObjNum].Mana = gObj[tObjNum].MaxMana + gObj[tObjNum].AddMana;

							bManaChange = TRUE;
						}

						if ( gObj[tObjNum].BP < (gObj[tObjNum].MaxBP + gObj[tObjNum].AddBP))
						{
							gObj[tObjNum].BP += ( gObj[tObjNum].MaxBP + gObj[tObjNum].AddBP ) / 100;

							if ( gObj[tObjNum].BP > (gObj[tObjNum].MaxBP + gObj[tObjNum].AddBP))
								gObj[tObjNum].BP = gObj[tObjNum].MaxBP + gObj[tObjNum].AddBP;

							bBpChange = TRUE;
						}

						if (bLifeChange )
							GSProtocol.GCReFillSend(tObjNum, gObj[tObjNum].Life, 0xFF, 1, gObj[tObjNum].iShield);

						if (bManaChange ||bBpChange ) 
							GSProtocol.GCManaSend(tObjNum, gObj[tObjNum].Mana, 0xFF, 0, gObj[tObjNum].BP);
					}
				}
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

