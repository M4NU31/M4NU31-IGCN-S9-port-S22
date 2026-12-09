//////////////////////////////////////////////////////////////////////
// GensSystem.cpp
#include "StdAfx.h"
#include "GameMain.h"
#include "GuildClass.h"
#include "DSProtocol.h"
#include "giocp.h"
#include "user.h"
#include "BuffEffectSlot.h"
#include "TLog.h"
#include "configread.h"
#include "PentagramSystem.h"
#include "PeriodItemEx.h"
#include "MoveCommand.h"
#include "winutil.h"
#include "GensSystem.h"
#include "GensSystemProtocol.h"
#include "BuffEffect.h"
#include "MasterLevelSkillTreeSystem.h"

char *szInfluence[] = { "NONE_INFLUENCE", "Duprian", "Vanert" };

GensSystem g_GensSystem;

GensSystem::GensSystem() 
{
	InitializeCriticalSection(&criti);
	this->m_iDuprianMemberCount = 0;
	this->m_iVanertMemberCount = 0;
	this->m_bFileLoad = FALSE;
	this->m_iGensContributionDailyLimit = 0;
	this->m_iGensFriendlyFire = 0;
	this->m_iCustomContribGain = 0;
	this->m_iCustomContribLoss = 0;
	this->m_iGensLeaveGPCost = 0;

	this->m_mapBattleZoneData.clear();
	memset(this->m_wBattleZoneWarp, -1, sizeof(this->m_wBattleZoneWarp));
};

GensSystem::~GensSystem() 
{
	DeleteCriticalSection(&criti);
};

//-> Completed
int GensSystem::GDReqAbusingInfo(LPOBJ lpObj)  // done
{
	if (!ObjectMaxRange(lpObj->m_Index))
		return 0;

	if (gObjIsConnected(lpObj))
	{
		_tagPMSG_REQ_ABUSING_INFO pMsg;		
		
		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x09, sizeof(pMsg));		
		memcpy(pMsg.Name, lpObj->Name, 10);
		pMsg.Name[10] = 0;
		pMsg.bIndexH = SET_NUMBERH(lpObj->m_Index);
		pMsg.bIndexL = SET_NUMBERL(lpObj->m_Index);

		if (wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size))
			return true;
	}
	return false;
}; 

//-> Completed
int GensSystem::ReqExDBGensInfo(LPOBJ lpObj) // done
{
	if (!ObjectMaxRange(lpObj->m_Index)) return 0;

	if (gObjIsConnected(lpObj))
	{
		_tagPMSG_REQ_ABUSING_INFO pMsg;			

		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x01, sizeof(pMsg));	
		memcpy(pMsg.Name, lpObj->Name, 10);
		pMsg.Name[10] = 0;
		pMsg.bIndexH = SET_NUMBERH(lpObj->m_Index);
		pMsg.bIndexL = SET_NUMBERL(lpObj->m_Index);

		if (wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size)) return true;
	}
	return false;
};

//-> Completed
void GensSystem::ReqRegGensMember(LPOBJ lpObj, unsigned char btInfluence) // done
{
	if (gObjIsConnected(lpObj->m_Index))
	{
		if ( btInfluence != VANERT_INFLUENCE && btInfluence != DUPRIAN_INFLUENCE )
		{
			g_Log.Add("[GensSystem] - Error - %s %s Line: %d", "btInfluence", __FILE__, __LINE__);   
			return;
		}

		_tagPMSG_REQ_REG_GENS_MEMBER_EXDB pMsg;	
		memset(&pMsg, 0x00, sizeof(pMsg));

		pMsg.AccountID[10] = 0;
		pMsg.Name[10] = 0;

		memcpy(&pMsg.AccountID[0], lpObj->AccountID, 10);
		memcpy(&pMsg.Name[0], lpObj->Name, 10);

		if (lpObj->m_PlayerData->lpGuild)
		{
			pMsg.wNumberH = SET_NUMBERHW(lpObj->m_PlayerData->lpGuild->Number);
			pMsg.wNumberL = SET_NUMBERLW(lpObj->m_PlayerData->lpGuild->Number);
		}

		pMsg.bInfluence = btInfluence;
		pMsg.bIndexH = SET_NUMBERH(lpObj->m_Index);
		pMsg.bIndexL = SET_NUMBERL(lpObj->m_Index);
	
		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x03, sizeof(pMsg));

		wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
	}
};

//-> Completed
bool GensSystem::IsInfluenceNPC(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (lpObj->TargetNpcNumber == -1)
	{
		return false;
	}

	int iNpcClass = gObj[lpObj->TargetNpcNumber].Class;

	return (iNpcClass == 544 && this->GetGensInfluence(lpObj) == VANERT_INFLUENCE 
		    || iNpcClass == 543 && this->GetGensInfluence(lpObj) == DUPRIAN_INFLUENCE); 
};

//-> Completed
int GensSystem::ReqSecedeGensMember(LPOBJ lpObj) // done
{
	_GUILD_INFO_STRUCT *lpGuildInfo = lpObj->m_PlayerData->lpGuild;

	if (gObjIsConnected(lpObj->m_Index))
	{
		_tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB pMsg;
		memset(&pMsg, 0, sizeof(pMsg));	// dump 1402DCF39: zeroed (no guild = number 0)

		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x05, sizeof(pMsg));	// dump 1402DCF5D: C1

		pMsg.bIndexH = SET_NUMBERH(lpObj->m_Index);
		pMsg.bIndexL = SET_NUMBERL(lpObj->m_Index);

		if (lpObj->m_PlayerData->lpGuild)
		{
			pMsg.wNumberH = SET_NUMBERHW(lpObj->m_PlayerData->lpGuild->Number);
			pMsg.wNumberL = SET_NUMBERLW(lpObj->m_PlayerData->lpGuild->Number);
		}

		memcpy(pMsg.Name, lpObj->Name, 10);
		pMsg.Name[10] = 0;

		if (wsExDbCli.DataSend((char*)&pMsg, sizeof(pMsg))) return true;
	}

	return false;
};

//-> Completed
int GensSystem::SendGensInfo(LPOBJ lpObj)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	 return 0;

	if (gObjIsConnected(lpObj))
	{
		_tagPMSG_SEND_GENS_INFO pMsg;

		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x7, sizeof(pMsg));
		
		pMsg.bInfluence = this->GetGensInfluence(lpObj);
		pMsg.iGensRanking = lpObj->m_PlayerData->m_GensRanking;
		pMsg.iGensClass = lpObj->m_PlayerData->m_GensClass;
		pMsg.iContributePoint = lpObj->m_PlayerData->m_ContributePoint;
		pMsg.iNextContributePoint = this->GetNextContributePoint(lpObj);

		if (IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size))
			return true;
	}
	return false;
};

//-> Completed
int GensSystem::GDReqSaveContributePoint(LPOBJ lpObj)  // done
{
	if (!ObjectMaxRange(lpObj->m_Index))
		return false;

	if (gObjIsConnected(lpObj))
	{
		if (this->IsRegGensInfluence(lpObj))
		{
			_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB pMsg;
			memset(&pMsg, 0, sizeof(pMsg));

			PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x07, sizeof(pMsg));
			pMsg.Name[10] = 0;
			memcpy(pMsg.Name, lpObj->Name, 10);
			pMsg.iContributePoint = this->GetContributePoint(lpObj);
			pMsg.iGensClass = this->GetGensClass(lpObj);

			if (wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size))
				return true;
		}
	}
	return false;
};

//-> Completed
int GensSystem::DBSaveAbusingKillUserName(LPOBJ lpObj) // done
{
	if (!ObjectMaxRange(lpObj->m_Index))
		return false;

	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (gObjIsConnected(lpObj->m_Index))
	{
		if (this->IsRegGensInfluence(lpObj))
		{
			EnterCriticalSection(&criti);

			_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB pMsg;
			memset(&pMsg, 0, sizeof(pMsg));

			// dump 1402DD150: every used entry with its flag, the count is the number of used entries
			for (int i = 0; i < 10; ++i)
			{
				if (lpObj->m_PlayerData->KillUserName[i * 11] == 0)
				{
					continue;
				}

				pMsg.KillInfo[i].bUse = 1;
				memcpy(pMsg.KillInfo[i].KillName, &lpObj->m_PlayerData->KillUserName[i * 11], MAX_ACCOUNT_LEN);
				pMsg.KillInfo[i].KillCount = lpObj->m_PlayerData->m_KillUserCnt[i];
				pMsg.iKillUserCount++;
			}

			memcpy(pMsg.AccountID, lpObj->AccountID, 0x0A);
			
			memcpy(pMsg.Name, lpObj->Name, 0x0A);

			PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x08, sizeof(pMsg));

			LeaveCriticalSection(&criti);
			
			if (wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size))
				return true;
		}
	}
	return false;
};

//-> Completed
void GensSystem::BattleZoneChatMsgSend(LPOBJ lpObj, LPBYTE Msg, int size)
{
	int iTarInfluence = 0;

	if (this->IsMapBattleZone(lpObj->MapNumber))
	{
		iTarInfluence = this->GetGensInfluence(lpObj);

		for (int n = 0; n < MAX_VIEWPORT; ++n)
		{
			if (lpObj->VpPlayer[n].type == OBJ_USER && lpObj->VpPlayer[n].state != 0 && (this->GetGensInfluence(&gObj[lpObj->VpPlayer[n].number]) == iTarInfluence || CheckAuthorityCondition(98, lpObj) || CheckAuthorityCondition(98, &gObj[lpObj->VpPlayer[n].number]) || this->CanGensSeeOppositeChat() == TRUE))
			{				
				IOCP.DataSend(lpObj->VpPlayer[n].number, Msg, size);
			}
		}
	}
};

BOOL GensSystem::IsMoveMapBattleZone(int iMapIndex)
{
	for (int i = 0; i < MAX_BATTLEZONE_WARP; i++)
	{
		if (this->m_wBattleZoneWarp[i] == iMapIndex)
		{
			return TRUE;
		}
	}

	return FALSE;
};

void GensSystem::GensViewportListProtocol(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (this->m_iGensFriendlyFire != 0 && this->IsMapBattleZone(lpObj->MapNumber) == TRUE)	// dump 1402DD653: effect 28 of the battle zone
	{
		GCUseBuffEffect(lpObj, 28, 0, 0, 0, -10, 0);
	}

	_tagPMSG_GENS_MEMBER_VIEWPORT_INFO pGensMsg;
	_tagPMSG_SEND_GENS_MEMBER_VIEWPORT pGensCount;

	BYTE GensBuf[2048];
	int GensCount = 0;
	
	int GensInfoOfs = sizeof(_tagPMSG_SEND_GENS_MEMBER_VIEWPORT);

	memset(GensBuf, 0, sizeof(GensBuf));

	if ((lpObj->Authority & 0x20) != 0x20 || !gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE))
	{
		pGensMsg.btInfluence = this->GetGensInfluence(lpObj);
		pGensMsg.NumberH = HIBYTE(lpObj->m_Index);
		pGensMsg.NumberL = LOBYTE(lpObj->m_Index);
		pGensMsg.iGensRanking = lpObj->m_PlayerData->m_GensRanking;
		pGensMsg.iGensClass = this->GetGensClass(lpObj);
		pGensMsg.iContributePoint = this->GetContributePoint(lpObj); 
		memcpy(&GensBuf[GensInfoOfs], &pGensMsg, sizeof(_tagPMSG_GENS_MEMBER_VIEWPORT_INFO));
	
		GensInfoOfs += sizeof(_tagPMSG_GENS_MEMBER_VIEWPORT_INFO);

		PHeadSubSetW((LPBYTE)&pGensCount, 0xF8, 0x05, GensInfoOfs); 	
		pGensCount.Count = GensCount;
		memcpy(&GensBuf, &pGensCount, sizeof(_tagPMSG_SEND_GENS_MEMBER_VIEWPORT));

		for (int n = 0; n < MAX_VIEWPORT; n++)
		{
			if (lpObj->VpPlayer2[n].type == OBJ_USER && lpObj->VpPlayer2[n].state != 0)
			{
				int tObjNum = lpObj->VpPlayer[n].number;

				if (tObjNum > 0)
				{
					IOCP.DataSend(tObjNum, GensBuf, GensInfoOfs);
				}				
			}
		}
	}
}

int GensSystem::IsMapBattleZone(int iMapIndex)
{
	if (g_ConfigRead.server.IsNonPvP() == TRUE)
	{
		return FALSE;
	}

	if (iMapIndex < 0 || iMapIndex > MAX_NUMBER_MAP-1)
	{
		return FALSE;
	}

	std::map<int, BATTLEZONE_MAP_DATA>::iterator It = this->m_mapBattleZoneData.find(iMapIndex);

	if (It == this->m_mapBattleZoneData.end())
	{
		return FALSE;
	}

	return TRUE;
};

void GensSystem::SetGensInfluence(LPOBJ lpObj, int iInfluence)
{
	if(lpObj->Type != OBJ_USER)
	{
		return;
	}

	if(lpObj->m_PlayerData->ISBOT == true)
	{
		return;
	}

	if (iInfluence != VANERT_INFLUENCE && iInfluence != DUPRIAN_INFLUENCE && iInfluence != LEAVED_INFLUENCE && iInfluence != NONE_INFLUENCE)
	{
		g_Log.Add("[GensSystem] - Error - [%s][%s] Influence[%d] %s %d",	
			lpObj->AccountID, lpObj->Name, iInfluence, __FILE__, __LINE__);
	}
	else
	{
		if (iInfluence == LEAVED_INFLUENCE) iInfluence = NONE_INFLUENCE;

		lpObj->m_PlayerData->m_GensInfluence = iInfluence;
	}
};

//-> Completed
// dump 1402DD880: with GensFriendlyFire everyone can be attacked in the battle zone
int GensSystem::IsPkEnable(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (this->IsMapBattleZone(lpObj->MapNumber) && this->m_iGensFriendlyFire == 0)
	{
	 if (lpObj->Type != 1 || lpTargetObj->Type != 2)
	 {
			return this->GetGensInfluence(lpObj) != this->GetGensInfluence(lpTargetObj);
		}
		else
		{
			return 1;
		}
	}
	return 1;
};

//-> Completed
int GensSystem::GetGensInfluence(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return NONE_INFLUENCE;
	}

	if(lpObj->m_PlayerData->ISBOT == true)
	{
		return NONE_INFLUENCE;
	}

	if (lpObj->m_PlayerData->m_GensInfluence == LEAVED_INFLUENCE || lpObj->m_PlayerData->m_GensInfluence < NONE_INFLUENCE || lpObj->m_PlayerData->m_GensInfluence > VANERT_INFLUENCE) 
	{
		g_Log.Add("[GensSystem] Error [%s][%s] GensInfluence [%d]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_GensInfluence); 
		return 0;
	}

	return lpObj->m_PlayerData->m_GensInfluence;

};

//-> Completed
char *GensSystem::GetGensInfluenceName(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return NULL;
	}	
	if (lpObj->m_PlayerData->m_GensInfluence == LEAVED_INFLUENCE || lpObj->m_PlayerData->m_GensInfluence < NONE_INFLUENCE || lpObj->m_PlayerData->m_GensInfluence > VANERT_INFLUENCE) 
	{
		g_Log.Add("[GensSystem] Error [%s][%s] GensInfluence [%d]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_GensInfluence);
		return NULL;
	}
	return szInfluence[lpObj->m_PlayerData->m_GensInfluence];
};

//-> Completed
bool GensSystem::IsRegGensInfluence(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (this->GetGensInfluence(lpObj) == VANERT_INFLUENCE || this->GetGensInfluence(lpObj) == DUPRIAN_INFLUENCE)
	{
		return true;
	}
	return false;
};

//-> Completed
int GensSystem::SetUserBattleZoneEnable(LPOBJ lpObj, int bBattleZoneEnable)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}	
	
	return lpObj->m_PlayerData->m_UserBattleZoneEnable = bBattleZoneEnable;
};

//-> Completed
int GensSystem::IsUserBattleZoneEnable(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}	
	
	return lpObj->m_PlayerData->m_UserBattleZoneEnable;
};

//-> Completed
int GensSystem::SetContributePoint(LPOBJ lpObj, int iContributePoint)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	return lpObj->m_PlayerData->m_ContributePoint = iContributePoint;
};

//-> Completed
// dump 1402DDA70: ContributionDailyLimit caps the points of the day (DataServer value limit, C3:42 / C3:43)
int GensSystem::AddContributePoint(LPOBJ lpObj, int iContributePoint)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}	

	if (this->m_iGensContributionDailyLimit > 0 && lpObj->m_PlayerData->m_iValueLimit + iContributePoint > this->m_iGensContributionDailyLimit)
	{
		iContributePoint = this->m_iGensContributionDailyLimit - lpObj->m_PlayerData->m_iValueLimit;
	}

	if (iContributePoint < 1)
	{
		return 0;
	}
	
	lpObj->m_PlayerData->m_ContributePoint += iContributePoint;
	lpObj->m_PlayerData->m_iValueLimit += iContributePoint;

	return this->GDReqSaveContributePoint(lpObj);
};

//-> Completed
int GensSystem::SubContributePoint(LPOBJ lpObj, int iContributePoint)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	lpObj->m_PlayerData->m_ContributePoint -= iContributePoint;
	
	if (lpObj->m_PlayerData->m_ContributePoint < 0)
	{
		lpObj->m_PlayerData->m_ContributePoint = 0;
	}

	return this->GDReqSaveContributePoint(lpObj);
};

//-> Completed
int GensSystem::GetContributePoint(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	return lpObj->m_PlayerData->m_ContributePoint;
};

int GensSystem::PkPenaltyAddNeedZenMapMove(LPOBJ lpObj)
{
	return g_ConfigRead.pk.GetWarpCostMultiplier(lpObj->m_PK_Level);
};

int GensSystem::GetPKPartyLevel(LPOBJ lpObj)
{
	if (lpObj->PartyNumber == -1)
	{
		return lpObj->m_PK_Level;
	}

	else
	{
		return gParty.GetPKPartyPenalty(lpObj->PartyNumber);
	}
}

void GensSystem::PkPenaltyDropInvenItem(LPOBJ lpObj)
{
	if (this->IsGensMuBlueMode() == false)
	{
		return;
	}

	if (this->IsMapBattleZone(lpObj->MapNumber) == false)
	{
		if (this->GetPKPartyLevel(lpObj) > 3)
		{
			for (int x = INVETORY_WEAR_SIZE; x < MAIN_INVENTORY_SIZE; x++)
			{
				if (lpObj->pInventory[x].IsItem() == TRUE &&
					g_PentagramSystem.IsKindPentagram(lpObj->pInventory[x].m_Type) == FALSE &&
					g_PentagramSystem.IsPentagramJewel(lpObj->pInventory[x].m_Type) == FALSE)
				{
					PMSG_ITEMTHROW pDropItem;

					pDropItem.Ipos = x;
					pDropItem.px = lpObj->X;
					pDropItem.py = lpObj->Y;

					if (GSProtocol.CGItemDropRequest(&pDropItem, lpObj->m_Index, 1) == true)
					{
						g_Log.Add("[GensSystem] [%s][%s] User Die Item Drop [%s]",
							lpObj->AccountID, lpObj->Name, lpObj->pInventory[x].GetName());
					}

					break;
				}
			}
		}
	}
};

void GensSystem::PkPenaltyDropZen(LPOBJ lpObj)
{
	if (this->IsGensMuBlueMode() == false)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (this->IsMapBattleZone(lpObj->MapNumber) == true)
	{
		return;
	}

	if (this->GetPKPartyLevel(lpObj) <= 4)
	{
		return;
	}

	if (lpObj->m_PlayerData->Money <= 0)
	{
		return;
	}

	if ((rand()%30) == 0)
	{
		int iDropMoney = 3 * lpObj->m_PlayerData->Money / 100;

		MapC[lpObj->MapNumber].MoneyItemDrop(iDropMoney, lpObj->X, lpObj->Y);

		lpObj->m_PlayerData->Money -= iDropMoney;

		if (lpObj->m_PlayerData->Money < 0)
		{
			lpObj->m_PlayerData->Money = 0;
		}

		g_Log.Add("[GensSystem] [%s][%s] PkPenalty DropZen Money[%d] DropMoney[%d]",
			lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Money, iDropMoney);
	}
};

void GensSystem::SendPKPenaltyDebuff(LPOBJ lpObj)
{
	if (this->IsGensMuBlueMode() == false)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (this->IsMapBattleZone(lpObj->MapNumber) == true)
	{
		return;
	}

	if (lpObj->m_PK_Level <= 4)
	{
		return;
	}

	_tagPeriodBuffInfo BuffInfo;
	LPPERIOD_BUFF_EFFECT_INFO lpPeriBuff = g_BuffEffectSlot.GetPeriodBuffInfo(106);

	if (!lpPeriBuff)
		return;

	if (gObjAddPeriodBuffEffect(lpObj, lpPeriBuff, lpPeriBuff->dwDuration) == TRUE)
	{
		BuffInfo.wBuffIndex = 106;
		BuffInfo.btEffectType1 = 0;
		BuffInfo.btEffectType2 = 0;
		BuffInfo.lDuration = lpPeriBuff->dwDuration;

		g_BuffEffect.RequestPeriodBuffInsert(lpObj, &BuffInfo);
	}
}

void GensSystem::CalcContributePoint(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return;
	}

	int iInfluence;
	int iTarInfluence;
	int iContributePoint;
	int iKillerContributePoint;
	int iCalcLv;
	int iAddValue;
	int iSubValue;
	int iAddBonusValue;
	int iGensClassGap;
	
	char szName[MAX_ACCOUNT_LEN+1];

	if (lpObj->Type && lpTargetObj->Type && this->IsMapBattleZone(lpObj->MapNumber) && this->IsMapBattleZone(lpTargetObj->MapNumber))
	{
		iInfluence = this->GetGensInfluence(lpObj);
		iTarInfluence = this->GetGensInfluence(lpTargetObj);

		if (iInfluence && iTarInfluence)
		{
			if (iInfluence != iTarInfluence || this->m_iGensFriendlyFire != 0)	// dump 1402DDFBB
			{
				memcpy(szName, lpTargetObj->Name, sizeof(lpTargetObj->Name));		

				if (this->ChkKillUserName(lpObj, szName) == 0)
				{
					iKillerContributePoint = this->GetContributePoint(lpTargetObj); 
					
					iContributePoint = this->GetContributePoint(lpObj);

					if (iKillerContributePoint > 0 || iContributePoint <= 0)
					{
						// dump 1402DDF20 (CalcContributePoint): the points by the level gap (equal 5 / 3; a higher target 7 / 6 / 6 / 5 and 3; a higher killer
						// 1 / 1, 2 / 2, 3 / 3, 5 / 3 for a gap of 51+, 31..50, 11..30, 1..10), the bonus by the gens class gap
						iAddValue = 0;
						iSubValue = 0;
					
						if (lpObj->Level == lpTargetObj->Level)
						{
							iAddValue = 5;
							iSubValue = 3;
						}
					
						else if (lpObj->Level < lpTargetObj->Level)
						{
							iCalcLv = lpTargetObj->Level - lpObj->Level;
					
							if (iCalcLv >= 51)
							{
								iAddValue = 7;
								iSubValue = 3;
							}
					
							else if (iCalcLv >= 11)
							{
								iAddValue = 6;
								iSubValue = 3;
							}
					
							else if (iCalcLv >= 1)
							{
								iAddValue = 5;
								iSubValue = 3;
							}
						}
					
						else
						{
							iCalcLv = lpObj->Level - lpTargetObj->Level;
					
							if (iCalcLv >= 51)
							{
								iAddValue = 1;
								iSubValue = 1;
							}
					
							else if (iCalcLv >= 31)
							{
								iAddValue = 2;
								iSubValue = 2;
							}
					
							else if (iCalcLv >= 11)
							{
								iAddValue = 3;
								iSubValue = 3;
							}
					
							else
							{
								iAddValue = 5;
								iSubValue = 3;
							}
						}
					
						iAddBonusValue = 0;
						iGensClassGap = lpObj->m_PlayerData->m_GensClass - lpTargetObj->m_PlayerData->m_GensClass;
					
						if (iGensClassGap == 1)
						{
							iAddBonusValue = (lpObj->m_PlayerData->m_GensClass >= 9) ? 1 : 3;
						}
					
						else if (iGensClassGap == 2)
						{
							iAddBonusValue = (lpObj->m_PlayerData->m_GensClass >= 9) ? 2 : 4;
						}
					
						else if (iGensClassGap >= 3)
						{
							iAddBonusValue = (lpObj->m_PlayerData->m_GensClass >= 9) ? 3 : 5;
						}
					
						// dump 1402DE135: CustomContribGain > 0 replaces the points (CustomContribLoss for the victim) and drops the bonus
						if (this->m_iCustomContribGain > 0)
						{
							iAddValue = this->m_iCustomContribGain;
							iSubValue = this->m_iCustomContribLoss;
							iAddBonusValue = 0;
						}
					
						if (lpObj->m_PlayerData->m_GensClass > 9 && iAddBonusValue + iAddValue >= this->GetNextContributePoint(lpObj))
						{
							GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,369), lpObj->m_Index, 1);
						}
					
						this->AddContributePoint(lpObj, iAddValue);
					
						g_Log.Add("[GensSystem] [%s][%s] Add ContributePoint[%d] - Result : Lv [%d] GensName [%s] / Lv [%d] GensName [%s]",
							lpObj->AccountID, lpObj->Name, iAddValue, lpObj->Level, this->GetGensInfluenceName(lpObj), lpTargetObj->Level, this->GetGensInfluenceName(lpTargetObj));
					
						this->SubContributePoint(lpTargetObj, iSubValue);
					
						g_Log.Add("[GensSystem] [%s][%s] Sub ContributePoint[%d] - Result : Lv [%d] GensName [%s] / Lv [%d] GensName [%s]",
							lpTargetObj->AccountID, lpTargetObj->Name, iSubValue, lpTargetObj->Level, this->GetGensInfluenceName(lpTargetObj), lpObj->Level, this->GetGensInfluenceName(lpObj));
					
						if (iAddBonusValue != 0)
						{
							this->AddContributePoint(lpObj, iAddBonusValue);
					
							char szMsg[256];
							sprintf(szMsg, Lang.GetText(lpObj->m_iLangID,370), iAddBonusValue);	// dump 1402DE28D: the text with the bonus
							GSProtocol.GCServerMsgStringSend(szMsg, lpObj->m_Index, 1);
					
							g_Log.Add("[GensSystem] [%s][%s] Add BonusCP[%d] - Result : Lv [%d] GensName [%s] / Lv [%d] GensName [%s]",
								lpObj->AccountID, lpObj->Name, iAddBonusValue, lpObj->Level, this->GetGensInfluenceName(lpObj), lpTargetObj->Level, this->GetGensInfluenceName(lpTargetObj));
						}
					}
		 	}
	 	}

		else
		{
			g_Log.Add("[GensSystem] - Error NONE_INFLUENCE - %s Line: %d", __FILE__, __LINE__);
		}
	 }
}
};

int GensSystem::ChkKillUserName(LPOBJ lpObj, char *szCharName)
{
	if(lpObj->Type != OBJ_USER)
	{
		return false;
	}

	int i = 0;
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}
	while (true)
	{
		if (i >= 10)
		{
			EnterCriticalSection((LPCRITICAL_SECTION)&criti);
			this->InsertKillUserName(lpObj, szCharName);
			LeaveCriticalSection((LPCRITICAL_SECTION)&criti);
			return 0;
		}

		if (!strcmp(&lpObj->m_PlayerData->KillUserName[i*11], szCharName))
	 	break;
	
		i++;
	}
	
	EnterCriticalSection((LPCRITICAL_SECTION)&criti);
	++lpObj->m_PlayerData->m_KillUserCnt[i];
	LeaveCriticalSection((LPCRITICAL_SECTION)&criti);

	if (this->AbusingPenalty(lpObj, i))
		return true;

	return false;
};

//-> Completed
int GensSystem::AbusingPenalty(LPOBJ lpObj, int iKillUserIndex)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}	
	
	int iKillUserCnt = lpObj->m_PlayerData->m_KillUserCnt[iKillUserIndex];

	bool bDBSave = false;

	if (lpObj->m_PlayerData->m_ContributePoint > 0)
	{
		bDBSave = true;
	}

	if (iKillUserCnt >= this->m_iGensAbusingPenaltyWarning)
	{
		if (iKillUserCnt < this->m_iGensAbusingPenaltyLimit)
		{
			char szMsg[128];
			wsprintf(szMsg, Lang.GetText(lpObj->m_iLangID,372), m_iGensAbusingPenaltyWarning, m_iGensAbusingPenaltyLimit);
			GSProtocol.GCServerMsgStringSend(szMsg, lpObj->m_Index, 1);
			return false;
		}

		else if (iKillUserCnt >= this->m_iGensAbusingPenaltyLimit)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,371), lpObj->m_Index, 1);

			EnterCriticalSection((LPCRITICAL_SECTION)&criti);
		
			if (lpObj->m_PlayerData->m_ContributePoint < 0)
			{
				lpObj->m_PlayerData->m_ContributePoint = 0;
			}
		
			LeaveCriticalSection((LPCRITICAL_SECTION)&criti);

			if (bDBSave)
			{
				this->GDReqSaveContributePoint(lpObj);
			}

			return true;
		}
	}

	return false;
};

//-> Completed
int GensSystem::InsertKillUserName(LPOBJ lpObj, char *szCharName)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}	
	
	int iKillUserToCnt = lpObj->m_PlayerData->m_KillUserTotCnt;

	if (iKillUserToCnt >= 10)
	{
		lpObj->m_PlayerData->m_KillUserTotCnt = 0; 
		iKillUserToCnt = 0; 
	}

	memset(&lpObj->m_PlayerData->KillUserName[iKillUserToCnt*11], 0, 11);
	strcpy(&lpObj->m_PlayerData->KillUserName[iKillUserToCnt*11], szCharName);

	++lpObj->m_PlayerData->m_KillUserCnt[iKillUserToCnt];
	++lpObj->m_PlayerData->m_KillUserTotCnt;

	for (int i = 0; i < lpObj->m_PlayerData->m_KillUserTotCnt; ++i)
	{
		g_Log.Add("[GensSystem] Abusing List [%s][%s] KillUserName[%s] Cnt[%d]", lpObj->AccountID, lpObj->Name, &lpObj->m_PlayerData->KillUserName[iKillUserToCnt*11], lpObj->m_PlayerData->m_KillUserCnt[iKillUserToCnt]);
		iKillUserToCnt = i + 1;
	}

	return iKillUserToCnt;
};

// S22 IGC.GameServer_R_dump.exe sub_1402DE890 (CMoveCommand::Move 14054CB5F): entering a gens battle zone
// leaves the party also with the party matching (nType 1, btDelType 2 when PlayerData+0xD151 is set, as the
// other S22 party leave paths); the dump sends no extra 0x93 result here, CGPartyDelUser informs the party
void GensSystem::MoveInBattleZonePartySplit(LPOBJ lpObj)
{
	PMSG_PARTYDELUSER pMsg;

	if (this->CanGensCreatePartyOnBattleZone() == TRUE)
	{
		return;
	}

	if (lpObj->PartyNumber >= 0)
	{
		int pindex = gParty.GetIndex(lpObj->PartyNumber, lpObj->m_Index, lpObj->DBNumber);

		if (pindex >= 0)
		{
			pMsg.Number = pindex;
			memcpy(pMsg.szTargetName, lpObj->Name, MAX_ACCOUNT_LEN + 1);

			if (lpObj->m_PlayerData->m_bUsePartyMatching == true)
			{
				GSProtocol.CGPartyDelUser(&pMsg, lpObj->m_Index, 1, 2);
			}
			else
			{
				GSProtocol.CGPartyDelUser(&pMsg, lpObj->m_Index, 0, 0);
			}
		}
	}
};

//-> Completed
void GensSystem::AbusingInfoReset(LPOBJ lpObj)
{
	if (!ObjectMaxRange(lpObj->m_Index))
		return;

	if(lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (gObjIsConnected(lpObj->m_Index))
	{
		if (this->IsRegGensInfluence(lpObj))
		{
			if ( this->GetAbusingResetTime() > 0 && GetTickCount64() - lpObj->m_PlayerData->m_GensAbusingTick >= 60000 * this->GetAbusingResetTime())
			{
				EnterCriticalSection((LPCRITICAL_SECTION)&criti);

				lpObj->m_PlayerData->m_GensAbusingTick = GetTickCount64();

				for (int i = 0; i < 10; ++i)
				{
					lpObj->m_PlayerData->m_KillUserCnt[i] = 0;
					memset(&lpObj->m_PlayerData->KillUserName[i*11], 0, 11);
				}

				lpObj->m_PlayerData->m_KillUserTotCnt = 0;

				LeaveCriticalSection((LPCRITICAL_SECTION)&criti);
			}
		}
		else
		{
			lpObj->m_PlayerData->m_GensAbusingTick = GetTickCount64();
		}
	}
};

//-> Completed
int GensSystem::SetGensRanking(LPOBJ lpObj, int iGensRanking)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	return lpObj->m_PlayerData->m_GensRanking = iGensRanking;
};

//-> Completed
int GensSystem::SetGensClass(LPOBJ lpObj, int iGensClass)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	return lpObj->m_PlayerData->m_GensClass = iGensClass;
};

//-> Completed
int GensSystem::GetGensClass(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	return lpObj->m_PlayerData->m_GensClass;
};

//-> Completed
int GensSystem::GetNextContributePoint(LPOBJ lpObj)
{
	if(lpObj->Type != OBJ_USER)
	{
		return -2;
	}

	if (this->IsRegGensInfluence(lpObj))
	{
		if (lpObj->m_PlayerData->m_ContributePoint > 499)
		{
			if (lpObj->m_PlayerData->m_ContributePoint > 1499)
			{
				if (lpObj->m_PlayerData->m_ContributePoint > 2999)
				{
					if (lpObj->m_PlayerData->m_ContributePoint > 5999)
					{
						if (lpObj->m_PlayerData->m_ContributePoint > 9999)
						{
							return -2;
						}
						else
						{
							return 10000 - lpObj->m_PlayerData->m_ContributePoint;
						}
					}
					else
					{
						return 6000 - lpObj->m_PlayerData->m_ContributePoint;
					}
				}
				else
				{
					return 3000 - lpObj->m_PlayerData->m_ContributePoint;
				}
			}
			else
			{
		 	return 1500 - lpObj->m_PlayerData->m_ContributePoint;
			}
		}
		else
		{
			return 500 - lpObj->m_PlayerData->m_ContributePoint;
		}
	}
	else
	{
		return -1;
	}

	return 0;
};

//-> Completed
int GensSystem::SetGensMemberCount(int iInfluence, int iMemberCount)
{
	if (iInfluence == VANERT_INFLUENCE)
	{
		this->m_iVanertMemberCount= iMemberCount;
	}
	else 
	{
		if (iInfluence == DUPRIAN_INFLUENCE)
		 this->m_iDuprianMemberCount = iMemberCount;
	}

	return NONE_INFLUENCE;
};

//-> Completed
int GensSystem::ReqExDBGensRewardCheck(LPOBJ lpObj, int iInfluence) // done
{
	if (!ObjectMaxRange(lpObj->m_Index))
		return false;

	if (gObjIsConnected(lpObj))
	{
		_tagPMSG_REQ_GENS_REWARD_CHECK_EXDB pMsg;
		memset(&pMsg, 0, sizeof(pMsg));

		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x0C, sizeof(pMsg));
		memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
		pMsg.bIndexH = SET_NUMBERH(lpObj->m_Index);
		pMsg.bIndexL = SET_NUMBERL(lpObj->m_Index);
		pMsg.iInfluence = iInfluence;
			
		if (wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size))
			return true;
	}
	return false;
};
 
//-> Completed
int GensSystem::ReqExDBGensRewardComplete(LPOBJ lpObj) // done
{
	if (!ObjectMaxRange(lpObj->m_Index))
		return false;

	if (gObjIsConnected(lpObj))
	{
		_tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB pMsg;

		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x0E, sizeof(pMsg));

		pMsg.Name[10] = 0;
		memcpy(pMsg.Name, lpObj->Name, 10);
		pMsg.bIndexH = SET_NUMBERH(lpObj->m_Index);
		pMsg.bIndexL = SET_NUMBERL(lpObj->m_Index);

		if (wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size))
			return true;
	}
	return false;
};

//-> Completed
int GensSystem::SendGensReward(LPOBJ lpObj, unsigned char btResult)
{
	if (!ObjectMaxRange(lpObj->m_Index))
		return false;

	if (gObjIsConnected(lpObj))
	{
		_tagPMSG_SEND_GENS_REWARD pMsg;

		PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x0A, sizeof(pMsg));

		pMsg.bItemType = btResult;

		if (IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size))
		 return true;
	}
	return false;
};

//-> Completed
bool GensSystem::HasGensReward(int iGensClass)
{
	int iArrayClass = iGensClass - 1;

	return iArrayClass >= 0 && iArrayClass < MAX_GENS_CLASS && this->m_GensRanking[iArrayClass].RewardItemCount > 0;
}

int GensSystem::SendGensRewardItem(LPOBJ lpObj, int iGensClass)
{
	int iArrayClass = iGensClass-1;

	if (iArrayClass >= 0)
	{	
		if (this->m_GensRanking[iArrayClass].RewardItemCount > 0)
		{
			int ItemCount = this->m_GensRanking[iArrayClass].RewardItemCount;
			int ItemNumber = ItemGetNumberMake(this->m_GensRanking[iArrayClass].RewardItemGroup, this->m_GensRanking[iArrayClass].RewardItemNumber);
		
			if (this->GensRewardInventoryCheck(lpObj, ItemCount))
			{
				for (int i = 0; i < ItemCount; ++i)
				{
					ItemSerialCreateSend(lpObj->m_Index, 228, 0, 0, ItemNumber, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
				}
				return true;
			}
			else
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}
	return false;
};

//-> Completed
bool GensSystem::GensRewardInventoryCheck(LPOBJ lpObj, int iItemCount)
{
	unsigned char blank = NULL;
	
	int iCount = 0;

	for (int h = 0; h < 8; ++h)
	{
		for (int w = 0; w < 8; ++w)
		{
			if (*(BYTE*)(lpObj->pInventoryMap + (h) * 8 + (w)) == 255)
			{
				if (gObjOnlyInventoryRectCheck(lpObj->m_Index, w, h, 1, 1))
				{
					++iCount;
				}
			}
		}
	}
	return iItemCount <= iCount;
};

//-> Completed
int GensSystem::LoadData(char *lpszFileName)
{
	this->m_bFileLoad = FALSE;
	this->m_mapBattleZoneData.clear();

	if (lpszFileName == NULL)
	{
		g_Log.MsgBox("[ GensRanking ] - File load error : File Name Error");
		return FALSE;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ GensRanking ] - Can't Load %s (%s)", lpszFileName, res.description());
		return FALSE;
	}

	pugi::xml_node main = file.child("GensSystem");

	this->m_bGensMapFromMuBlue = main.attribute("BlueMuMode").as_bool();
	this->m_iGensInitialContributePoint = main.attribute("InitialContributePoint").as_int();
	this->m_iGensAbusingPenaltyWarning = main.attribute("AbusingPenaltyWarning").as_int();
	this->m_iGensAbusingPenaltyLimit= main.attribute("AbusingPenaltyLimit").as_int();
	this->m_iGensAbusingResetTime = main.attribute("AbusingResetTime").as_int();
	this->m_iGensPkPenaltyAddNeedZenMapMove = main.attribute("PkPenaltyAddNeedZenMapMove").as_int();
	this->m_iGensDamageReduction = main.attribute("DamageReduction").as_int();

	pugi::xml_node general = main.child("General");

	// dump 1402DF150: General has only these two flags (+0x28 / +0x2C); the party / guild / union ones with the opposite family
	// (+0x29..+0x2B) are set by the ExDataServer login answer (SetJoinWhileOppositeGens)
	this->m_bGensCanSeeOppositeGensChat = general.attribute("CanSeeOppositeGensChat").as_bool();
	this->m_bGensCanCreatePartyOnBattleZone = general.attribute("CanCreatePartyOnBattleZone").as_bool();
	this->m_iGensAttackWarpDelay = general.attribute("GensAttackWarpDelay").as_int(0);	// dump 1402DF150: +0x50
	this->m_iGensFriendlyFire = general.attribute("GensFriendlyFire").as_int(0);	// dump 1402DF3AA

	// dump 1402DFD80 (the EXTENDED load of the same file, no native caller): fixed kill points for CalcContributePoint
	this->m_iCustomContribGain = general.attribute("CustomContribGain").as_int(0);
	this->m_iCustomContribLoss = general.attribute("CustomContribLoss").as_int(0);
	this->m_iGensContributionDailyLimit = general.attribute("ContributionDailyLimit").as_int(0);	// dump 1402DF3CD
	this->m_iGensLeaveGPCost = general.attribute("GensLeaveGPCost").as_int(0);	// dump 1402DF3F0

	pugi::xml_node ranking = main.child("RankingSettings");

	for (pugi::xml_node gens = ranking.child("Gens"); gens; gens = gens.next_sibling())
	{
		int iClass = gens.attribute("Class").as_int();

		if (iClass < 1 || iClass > MAX_GENS_CLASS)
		{
			g_Log.MsgBox("Wrong Gens Class in %s file (%d)", lpszFileName, iClass);
			continue;
		}

		this->m_GensRanking[iClass - 1].GensClass = iClass;
		this->m_GensRanking[iClass - 1].ContributePoint = gens.attribute("ReqContributePoint").as_int();
		this->m_GensRanking[iClass - 1].RankingPosition = gens.attribute("RankingPosition").as_int();
		this->m_GensRanking[iClass - 1].RewardItemGroup = gens.attribute("RewardItemCat").as_int();
		this->m_GensRanking[iClass - 1].RewardItemNumber = gens.attribute("RewardItemIndex").as_int();
		this->m_GensRanking[iClass - 1].RewardItemCount = gens.attribute("RewardItemCount").as_int();
	}

	pugi::xml_node battlezone = main.child("BattleZoneSettings");
	pugi::xml_node maplist = battlezone.child("MapList");

	for (pugi::xml_node map = maplist.child("Map"); map; map = map.next_sibling())
	{
		int iMapNumber = map.attribute("Number").as_int();

		if (iMapNumber < 0 || iMapNumber > MAX_NUMBER_MAP-1)
		{
			g_Log.MsgBox("Wrong Map Number in %s file (%d)", lpszFileName, iMapNumber);
			continue;
		}

		// dump 1402DF150: every Map row writes the record of its map, Enable included, so a later row of the same map replaces an
		// earlier one (no duplicate check); here the enabled records are the ones in the map list
		if (map.attribute("Enable").as_bool() == false)
		{
			this->m_mapBattleZoneData.erase(iMapNumber);
			continue;
		}

		BATTLEZONE_MAP_DATA m_BattleZone;

		m_BattleZone.m_wMapNumber = iMapNumber;
		m_BattleZone.m_btEntryAllowType = map.attribute("FamilyAccessType").as_int();

		pugi::xml_node duprian = map.child("Duprian");

		m_BattleZone.m_fExpBonus[0] = duprian.attribute("ExpBonus").as_float();
		m_BattleZone.m_fMLExpBonus[0] = duprian.attribute("MLExpBonus").as_float();
		m_BattleZone.m_iDropBonus[0] = duprian.attribute("ItemDropBonus").as_int();
		m_BattleZone.m_iMLDropBonus[0] = duprian.attribute("MLItemDropBonus").as_int();
		m_BattleZone.m_fMJExpBonus[0] = duprian.attribute("MJExpBonus").as_float();	// dump 1402DF6DD
		m_BattleZone.m_iMJDropBonus[0] = duprian.attribute("MJItemDropBonus").as_int();	// dump 1402DF751

		pugi::xml_node vanert = map.child("Vanert");

		m_BattleZone.m_fExpBonus[1]		= vanert.attribute("ExpBonus").as_float();
		m_BattleZone.m_fMLExpBonus[1]		= vanert.attribute("MLExpBonus").as_float();
		m_BattleZone.m_iDropBonus[1]		= vanert.attribute("ItemDropBonus").as_int();
		m_BattleZone.m_iMLDropBonus[1]		= vanert.attribute("MLItemDropBonus").as_int();
		m_BattleZone.m_fMJExpBonus[1]		= vanert.attribute("MJExpBonus").as_float();	// dump 1402DF7DB
		m_BattleZone.m_iMJDropBonus[1]		= vanert.attribute("MJItemDropBonus").as_int();	// dump 1402DF848

		this->m_mapBattleZoneData[iMapNumber] = m_BattleZone;
	}

	pugi::xml_node warplist = battlezone.child("WarpList");
	int iWarpCount = 0;

	for (pugi::xml_node warp = warplist.child("Warp"); warp; warp = warp.next_sibling())
	{
		int iWarpNumber = warp.attribute("Index").as_int();

		if (iWarpNumber < 0 || iWarpNumber > MAX_BATTLEZONE_WARP-1)	// dump 1402DF921: 0..119
		{
			g_Log.MsgBox("Wrong Warp Number in %s file (%d)", lpszFileName, iWarpNumber);
			continue;
		}

		if (warp.attribute("Enable").as_int() == 0)
		{
			continue;
		}

		// original defect: the dump stores every enabled warp with no count limit (past 120 it writes over the next GensSystem
		// fields); the port keeps the first MAX_BATTLEZONE_WARP
		if (iWarpCount >= MAX_BATTLEZONE_WARP)
		{
			continue;
		}

		this->m_wBattleZoneWarp[iWarpCount] = iWarpNumber;
		iWarpCount++;
	}

	this->m_bFileLoad = TRUE;

	g_Log.AddC(TColor::Red, "[ GensRanking ] - %s file is Loaded", lpszFileName);
	return TRUE;	// dump 1402DF150: 1 when loaded
}

int GensSystem::ReqGensRewardDay(LPOBJ lpObj)
{
	_tagPMSG_REQ_GENS_REWARD_DAY pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x13, sizeof(pMsg));
	pMsg.bIndexH = SET_NUMBERH(lpObj->m_Index);
	pMsg.bIndexL = SET_NUMBERL(lpObj->m_Index);
	memset(pMsg.Name, 0, sizeof(pMsg.Name));
	strncpy(pMsg.Name, lpObj->Name, sizeof(pMsg.Name) - 1);

	return wsExDbCli.DataSend((char*)&pMsg, pMsg.h.size);
};

// CUSTOM PACKET (BATTLE ZONE & WARP LIST)

#pragma pack (1)
// S22 layout - dump 1402DFA40 (C2 FA:F8, 888 bytes)
struct _tagPMSG_SEND_GENS_BATTLEZONE_DATA
{
	PWMSG_HEAD2 h;	// C2:FA:F8
	BYTE btPad5;	// 5
	WORD iMapList[MAX_NUMBER_MAP];	// 6: map index of each battle zone map, 0xFFFF otherwise
	WORD wPad196;	// 196
	int iWarpList[MAX_BATTLEZONE_WARP];	// 198: battle zone warps, -1 terminated
};
static_assert(sizeof(_tagPMSG_SEND_GENS_BATTLEZONE_DATA) == 888, "S22 FA:F8 must be 888 bytes");
#pragma pack ()

void GensSystem::SendBattleZoneData(LPOBJ lpObj)
{
	_tagPMSG_SEND_GENS_BATTLEZONE_DATA pMsg;

	PHeadSubSetW((LPBYTE)&pMsg, 0xFA, 0xF8, sizeof(pMsg));

	pMsg.btPad5 = 0;
	pMsg.wPad196 = 0;
	memset(pMsg.iMapList, -1, sizeof(pMsg.iMapList));	// dump 1402DFA83
	memset(pMsg.iWarpList, -1, sizeof(pMsg.iWarpList));

	if (g_ConfigRead.server.IsNonPvP() == FALSE)
	{
		for (std::map<int, BATTLEZONE_MAP_DATA>::iterator It = this->m_mapBattleZoneData.begin(); It != this->m_mapBattleZoneData.end(); It++)
		{
			if (It->second.m_wMapNumber < MAX_NUMBER_MAP)
			{
				pMsg.iMapList[It->second.m_wMapNumber] = It->second.m_wMapNumber;
			}
		}

		for (int i = 0; i < MAX_BATTLEZONE_WARP; i++)
		{
			pMsg.iWarpList[i] = this->m_wBattleZoneWarp[i];
		}
	}

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
}

float GensSystem::GetBattleZoneExpBonus(LPOBJ lpObj)
{
	int iInfluence = this->GetGensInfluence(lpObj);

	if (iInfluence == NONE_INFLUENCE || iInfluence == LEAVED_INFLUENCE)
	{
		return 0.0;
	}

	if (this->IsMapBattleZone(lpObj->MapNumber) == FALSE)
	{
		return 0.0;
	}

	std::map<int, BATTLEZONE_MAP_DATA>::iterator It = this->m_mapBattleZoneData.find(lpObj->MapNumber);

	if (It == this->m_mapBattleZoneData.end())
	{
		return 0.0;
	}

	if (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj) == true)	// dump 1402DFBF0: majestic (1405282B0) first
	{
		return It->second.m_fMJExpBonus[iInfluence - 1];
	}

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)
	{
		return It->second.m_fMLExpBonus[iInfluence - 1];
	}

	else
	{
		return It->second.m_fExpBonus[iInfluence - 1];
	}
}

int GensSystem::GetBattleZoneDropBonus(LPOBJ lpObj)
{
	int iInfluence = this->GetGensInfluence(lpObj);

	if (iInfluence == NONE_INFLUENCE || iInfluence == LEAVED_INFLUENCE)
	{
		return 0;
	}

	if (this->IsMapBattleZone(lpObj->MapNumber) == FALSE)
	{
		return 0;
	}

	std::map<int, BATTLEZONE_MAP_DATA>::iterator It = this->m_mapBattleZoneData.find(lpObj->MapNumber);

	if (It == this->m_mapBattleZoneData.end())
	{
		return 0;
	}

	if (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj) == true)	// dump 1402DFC90: majestic (1405282B0) first
	{
		return It->second.m_iMJDropBonus[iInfluence - 1];
	}

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)
	{
		return It->second.m_iMLDropBonus[iInfluence - 1];
	}

	else
	{
		return It->second.m_iDropBonus[iInfluence - 1];
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402DFD20 (gObjMoveGate 14068C8D7): influence 1 / 2 and the EntryAllowType of the
// battle zone (0 both, 1 Duprian, 2 Vanert; a map without a row reads 0 in the dump table). Original defect guarded: the dump
// reads the type of lpObj->MapNumber (the map the player leaves, table 1412963E5 stride 0x34), so a family-only zone could be
// entered from a map of type 0; the port reads the destination map, the one the gate check is about
bool GensSystem::GetEntryAllowType(LPOBJ lpObj, BYTE btMapNumber)
{
	if (this->IsUserBattleZoneEnable(lpObj) == FALSE)
	{
		return false;
	}

	int iInfluence = this->GetGensInfluence(lpObj);

	if (iInfluence == NONE_INFLUENCE || iInfluence == LEAVED_INFLUENCE)
	{
		return false;
	}

	std::map<int, BATTLEZONE_MAP_DATA>::iterator It = this->m_mapBattleZoneData.find(btMapNumber);

	if (It == this->m_mapBattleZoneData.end() || It->second.m_btEntryAllowType == 0)
	{
		return true;
	}

	else if (It->second.m_btEntryAllowType == 1 && iInfluence == DUPRIAN_INFLUENCE)
	{
		return true;
	}

	else if (It->second.m_btEntryAllowType == 2 && iInfluence == VANERT_INFLUENCE)
	{
		return true;
	}
	
	return false;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

