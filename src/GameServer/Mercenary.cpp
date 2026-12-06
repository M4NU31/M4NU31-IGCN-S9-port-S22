//////////////////////////////////////////////////////////////////////
// Mercenary.cpp
#include "stdafx.h"
#include "Mercenary.h"
#include "protocol.h"
#include "GameMain.h"
#include "configread.h"
#include "TLog.h"
#include "CastleSiege.h"
#include "CastleSiegeSync.h"

CMercenary g_CsNPC_Mercenary;

CMercenary::CMercenary()
{
	this->m_iMercenaryCount = 0;
}



CMercenary::~CMercenary()
{
	return;
}


// S22 IGC.GameServer_R_dump.exe sub_1405294D0: original QWORD regen-clock producer, with single validated role bindings.
BOOL CMercenary::CreateMercenary(int iIndex, int iMercenaryTypeIndex, BYTE cTX, BYTE cTY)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];
	int iMonsterIndex = -1;
	BYTE cX = cTX;
	BYTE cY = cTY;

	BYTE btMapAttr = MapC[lpObj->MapNumber].GetAttr(cX, cY);

	if (lpObj->MapNumber != MAP_INDEX_CASTLESIEGE)
	{
		::MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 170));

		return FALSE;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		if (g_CastleSiegeSync.GetCastleState() != CASTLESIEGE_STATE_STARTSIEGE)
		{
			::MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 173));

			return FALSE;
		}

		if (iMercenaryTypeIndex == 286 || iMercenaryTypeIndex == 287)
		{
			if (lpObj->m_btCsJoinSide != 1)
			{
				::MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 171));

				return FALSE;
			}
		}

		if (lpObj->m_PlayerData->GuildStatus != 0x80 && lpObj->m_PlayerData->GuildStatus != 0x40)
		{
			::MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 172));

			return FALSE;
		}

		if (this->m_iMercenaryCount > MAX_MERCENARY_COUNT)
		{
			::MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 174));

			return FALSE;
		}

		iMonsterIndex = gObjAddMonster(lpObj->MapNumber);

		if (ObjectMaxRange(iMonsterIndex) == TRUE)
		{
			MONSTER_ATTRIBUTE* lpInfo = gMAttr.GetAttr(iMercenaryTypeIndex);

			if (lpInfo == NULL)
			{
				gObjDel(iMonsterIndex);
				return FALSE;
			}

			gObjSetMonster(iMonsterIndex, iMercenaryTypeIndex);

			LPOBJ lpMonster = &gObj[iMonsterIndex];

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
			lpMonster->m_btCsNpcType = OBJ_MONSTER;
			lpMonster->m_btCsJoinSide = 1;

			MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 154));

			this->m_iMercenaryCount++;

			if (lpObj->m_PlayerData->lpGuild)
			{
				g_Log.Add("[CastleSiege] Mercenary is summoned [%d] - [%d][%d] [%s][%s][%d] - (Guild : %s)",
						  iMonsterIndex, iMercenaryTypeIndex, this->m_iMercenaryCount,
						  lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->GuildStatus, lpObj->m_PlayerData->lpGuild->Name);
			}
			else
			{
				g_Log.Add("[CastleSiege] Mercenary is summoned [%d] - [%d][%d] [%s][%s][%d]",
						  iMonsterIndex, iMercenaryTypeIndex, this->m_iMercenaryCount,
						  lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->GuildStatus);
			}
		}
		else
		{
			MsgOutput(iIndex, Lang.GetText(lpObj->m_iLangID, 155));
			return FALSE;
		}
	}
	return TRUE;
}

BOOL CMercenary::DeleteMercenary(int iIndex)
{
	if ( iIndex < 0 || iIndex > g_ConfigRead.server.GetObjectMax()-1 )
	{
		return FALSE;
	}

	this->m_iMercenaryCount--;

	g_Log.Add("[CastleSiege] Mercenary is broken [%d] - [%d]", iIndex, this->m_iMercenaryCount);

	if ( this->m_iMercenaryCount < 0 )
	{
		this->m_iMercenaryCount = 0;
	}

	return TRUE;
}



BOOL CMercenary::SearchEnemy(LPOBJ lpObj)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		int iTargetNumber = -1;
		int iAttackRange = 0;

		lpObj->TargetNumber = -1;

		if (lpObj->Class == 286)
			iAttackRange = 5;
		else if (lpObj->Class == 287)
			iAttackRange = 3;

		for (int i = 0; i < MAX_VIEWPORT; i++)
		{
			iTargetNumber = lpObj->VpPlayer2[i].number;
			if (iTargetNumber >= 0)
			{
				if (gObj[iTargetNumber].Type == OBJ_USER)
				{
					if (gObj[iTargetNumber].Live)
					{
						if (gObj[iTargetNumber].Teleport == 0)
						{
							if (gObj[iTargetNumber].m_btCsJoinSide == lpObj->m_btCsJoinSide)
								continue;

							int x = lpObj->X - gObj[iTargetNumber].X;
							int y = lpObj->Y - gObj[iTargetNumber].Y;
							int iDis = sqrt(static_cast<float>(x*x + y*y));
							lpObj->VpPlayer2[i].dis = iDis;

							if (lpObj->Dir == 1)
							{
								if (abs(x) <= 2)
								{
									int cY = lpObj->Y - iAttackRange;
									if (cY <= gObj[iTargetNumber].Y && lpObj->Y >= gObj[iTargetNumber].Y)
									{
										lpObj->TargetNumber = iTargetNumber;
										return TRUE;
									}
								}
							}

							if (lpObj->Dir == 3)
							{
								if (abs(y) <= 2)
								{
									int cX = lpObj->X - iAttackRange;
									if (cX <= gObj[iTargetNumber].X && lpObj->X >= gObj[iTargetNumber].X)
									{
										lpObj->TargetNumber = iTargetNumber;
										return TRUE;
									}
								}
							}
						}
					}
				}
			}
		}
	}
	return FALSE;
}

void CMercenary::MercenaryAct(int iIndex)
{
	if ( ::gObjIsConnected(iIndex) == FALSE )
	{
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if ( lpObj->VPCount2 < 1 )
	{
		return;
	}

	if ( this->SearchEnemy(lpObj) != 0 && lpObj->TargetNumber >= 0)
	{
		lpObj->m_ActState.Attack = 1;
		lpObj->NextActionTime = lpObj->m_AttackSpeed;
	}
	else
	{
		lpObj->NextActionTime = lpObj->m_MoveSpeed;
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

