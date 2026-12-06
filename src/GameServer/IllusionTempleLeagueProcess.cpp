//////////////////////////////////////////////////////////////////////
// IllusionTempleLeagueProcess.cpp
#include "stdafx.h"
#include "IllusionTempleLeagueProcess.h"
#include "IllusionTempleLeagueEvent.h"
#include "PartyClass.h"
#include "GameMain.h"
#include "TLog.h"
#include "winutil.h"
#include "SendNPCInfo.h"
#include "BuffEffectSlot.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TNotice.h"
#include "GuildClass.h"
#include "configread.h"

// S22 IGC.GameServer_R_dump.exe sub_1404C6150: initialize runtime data before first cleanup, without world-object reads during construction. Preserve original owner/locks.
CIllusionTempleLeagueProcess::CIllusionTempleLeagueProcess()
{
	this->m_nUserCount = 0;
	this->m_nAlliedUserCount = 0;
	this->m_nIllusionUserCount = 0;
	this->m_bEntrance = false;
	this->m_StatusRegenTime = -1;
	this->m_nRemainTimeMin = 0;
	this->m_nTickCount = 0;
	this->m_btWinTeam = 0xFF;
	this->m_btLoseTeam = 0xFF;
	this->m_bAllCheckSync = false;
	this->m_byIllusionTeamPoint = 0;
	this->m_byAlliedTeamPoint = 0;
	this->m_nEventEndRemainTime = 0;
	this->m_bGameEndPosMove = false;
	this->m_bSendMsgBeforeReady = false;
	this->m_bSendMsgBeforePlay = false;
	this->m_bSendResult = false;
	for(int i = 0; i < 10; i++)
	{
		this->ClearUserData(i);
	}
	this->ResetITLNpcInfo();
	this->DeleteAllName();
	this->m_nTempleNumber = -1;
	this->m_btIllusionTempleLeagueState = 0;
	this->m_byITLRound = 1;
	this->m_bITLRoundStartFail = false;
	this->m_bNobodyWinLose = false;
	this->m_nNextTimeMin = 0;
	this->m_nRoundBreakCount = 0;
	this->m_bRoundBreak = false;
	this->m_byNpcCount = 0;
	this->m_bIsSetNpc = false;
	this->m_bFirstRegen_CursedStone = false;
	this->m_bFirstRegen_OccStone = false;
	this->m_bIsSetMonster = false;
	InitializeCriticalSection(&this->m_critUserData);
	InitializeCriticalSection(&this->m_criGuildData);
	this->m_nRemainTimeMsec = -1;

	this->ResetITLPosNum();
}

// Local SDK ownership check for S22 sub_1404C8450/sub_1404C81C0.
// Waiting admission is still on79 until the gate succeeds; broadcasts use98/99.
LPOBJ CIllusionTempleLeagueProcess::GetUser(int iSlot, bool bWaiting)
{
	if(iSlot < 0 || iSlot >= 10 || this->m_nTempleNumber < 0 || this->m_nTempleNumber >= 2)
	{
		return NULL;
	}
	int iUser = this->m_UserData[iSlot].m_nIndex;
	if(ObjectMaxRange(iUser) == FALSE)
	{
		return NULL;
	}
	LPOBJ lpUser = &gObj[iUser];
	if(lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->m_nITLIndex != iSlot)
	{
		return NULL;
	}
	if(lpUser->MapNumber != MAP_INDEX_ILLUSIONTEMPLE7 + this->m_nTempleNumber && (bWaiting == false || lpUser->MapNumber != MAP_INDEX_LORENMARKET))
	{
		return NULL;
	}
	return lpUser;
}

// Local SDK ownership check for S22 sub_1404C94B0/sub_1404CAD10.
LPOBJ CIllusionTempleLeagueProcess::GetStone(__ITL_OBJECT_DATA* lpInfo)
{
	if(lpInfo == NULL || ObjectMaxRange(lpInfo->m_nIndex) == FALSE)
	{
		return NULL;
	}
	LPOBJ lpStone = &gObj[lpInfo->m_nIndex];
	if(lpStone->Class != lpInfo->m_wType || lpStone->MapNumber != MAP_INDEX_ILLUSIONTEMPLE7 + this->m_nTempleNumber)
	{
		return NULL;
	}
	return lpStone;
}

// Local SDK runtime identity around S22 sub_1404CAFB0/sub_1404CB200.
LPOBJ CIllusionTempleLeagueProcess::GetMonster(ITL_MONSTER_DATA* lpInfo)
{
	if(lpInfo == NULL || ObjectMaxRange(lpInfo->m_nIndex) == FALSE)
	{
		return NULL;
	}
	LPOBJ lpMonster = &gObj[lpInfo->m_nIndex];
	if(lpMonster->Type != OBJ_MONSTER || lpMonster->Class != lpInfo->m_wType || lpMonster->MapNumber != MAP_INDEX_ILLUSIONTEMPLE7 + this->m_nTempleNumber || (lpMonster->m_PosNum != -1 && lpMonster->m_PosNum != lpInfo->m_wPosNum))
	{
		return NULL;
	}
	return lpMonster;
}

// Local SDK identity boundary for S22 sub_1404C9780/sub_1404CA2D0.
bool CIllusionTempleLeagueProcess::IsStone(LPOBJ lpNpc)
{
	if(lpNpc == NULL)
	{
		return false;
	}
	if(this->GetStone(&this->m_Cursed_StoneStatus) == lpNpc)
	{
		return true;
	}
	for(int i = 0; i < 10; i++)
	{
		if(this->GetStone(&this->m_Occupied_StoneStatus[i]) == lpNpc)
		{
			return true;
		}
	}
	return false;
}

// Local SDK closure of S22 sub_1404C7420/sub_1404C7CA0: retain original
// user/interface/count reset values while excluding foreign recycled actors.
void CIllusionTempleLeagueProcess::CloseUsers()
{
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i, true);
		if(lpUser == NULL)
		{
			continue;
		}
		this->CancleStoneStateProcess(lpUser->m_wITLNpcType, lpUser->m_byStoneState);
		this->ResetUserFlag_DoingRelicsThing(lpUser);
		gObjRemoveBuffEffect(lpUser, BUFFTYPE_TEMPLE_PROTECTION);
		gObjRemoveBuffEffect(lpUser, BUFFTYPE_RESTRICTION);
		int iPos = this->m_UserData[i].m_nRelicsInvenPos;
		if(lpUser->pInventory != NULL && iPos > 0 && iPos < INVENTORY_SIZE && lpUser->pInventory[iPos].m_Type == ITEMGET(14, 223))
		{
			gObjInventoryDeleteItem(lpUser->m_Index, iPos);
			if(lpUser->Connected == PLAYER_PLAYING)
			{
				GSProtocol.GCInventoryItemDeleteSend(lpUser->m_Index, iPos, 0);
			}
		}
		lpUser->m_nITLIndex = -1;
		lpUser->m_Change = -1;
		lpUser->m_bITL_ScheduleInfoSend = false;
		lpUser->m_bITL_GuildRankInfoSend = false;
		lpUser->m_bITL_TournamentInfoSend = false;
		lpUser->m_byEnterITLCount = 0;
		lpUser->m_bEnterCountLoad = false;
		if(lpUser->Connected == PLAYER_PLAYING)
		{
			gObjMoveGate(lpUser->m_Index, 333);
			gObjViewportListProtocolCreate(lpUser);
		}
	}
}

CIllusionTempleLeagueProcess::~CIllusionTempleLeagueProcess()
{
	DeleteCriticalSection(&this->m_critUserData);
	DeleteCriticalSection(&this->m_criGuildData);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C6360 reset/QWORD values. Local
// SDK reload first closes owned users/objects, then resets state/spawn
// flags so the next stage can populate; party index0 is also valid.
void CIllusionTempleLeagueProcess::ITL_ProcessInit(int nTempleNum)
{
	this->CloseUsers();
	this->RemoveAllObj();
	this->m_nUserCount = 0;
	this->m_btIllusionTempleLeagueState = ITL_STATE_NONE;
	this->m_nRoundBreakCount = 0;
	this->m_bRoundBreak = false;
	this->m_bITLRoundStartFail = false;
	this->m_bIsSetNpc = false;
	this->m_bFirstRegen_CursedStone = false;
	this->m_bFirstRegen_OccStone = false;
	this->m_bIsSetMonster = false;
	if(this->m_nTempleNumber == -1)
	{
		this->m_nTempleNumber = nTempleNum;
	}

	for(int nIndex = 0; nIndex < 10; nIndex++)
	{
		this->ClearUserData(nIndex);
	}

	this->m_nTickCount = GetTickCount64();
	this->m_nAlliedUserCount = 0;
	this->m_nIllusionUserCount = 0;
	this->m_StatusRegenTime = -1;
	this->m_btWinTeam = -1;
	this->m_btLoseTeam = -1;
	this->m_bEntrance = false;
	this->m_nRemainTimeMsec = -1;
	this->m_bGameEndPosMove = false;
	this->m_bSendMsgBeforeReady = false;
	this->m_bSendMsgBeforePlay = false;
	this->m_nEventEndRemainTime = 0;

	if(CIllusionTempleLeagueEvent::m_bITL_Event_Enable)
	{
		this->CheckSync();
	}

	this->m_bAllCheckSync = false;
	this->m_bSendResult = false;

	EnterCriticalSection(&this->m_criGuildData);

	for(int i = 0; i < 2; i++)
	{
		this->m_GuildDataSave[i].bEntered = false;
		this->m_GuildDataSave[i].bRequest = false;
		this->m_GuildDataSave[i].byITLType = 0;
		this->m_GuildDataSave[i].nGuild = -1;

		if(this->m_GuildDataSave[i].nPartyNo >= 0)
		{
			gParty.ClearPartyAuthITL(this->m_GuildDataSave[i].nPartyNo);
			this->m_GuildDataSave[i].nPartyNo = -1;
		}

		this->m_GuildDataSave[i].bDBSave = false;
		this->m_GuildDataSave[i].byTeamIndex = -1;
		this->m_GuildDataSave[i].byOccupiedCount = 0;
		this->m_GuildDataSave[i].byEnterCount = 0;
		this->m_GuildDataSave[i].nRequestUserIndex = -1;
		memset(this->m_GuildDataSave[i].szGName, 0, MAX_GUILD_LEN + 1);
	}

	LeaveCriticalSection(&this->m_criGuildData);
	this->DeleteAllName();

	if(nTempleNum == 0 && g_IllusionTempleLeagueEvent.m_bGuildRankGetDone == true)
	{
		g_IllusionTempleLeagueEvent.m_bGuildRankGetDone = false;
		g_IllusionTempleLeagueEvent.m_bGuildRankRenew = false;
	}

	this->m_bNobodyWinLose = false;
	this->m_byITLRound = 1;
	this->m_byIllusionTeamPoint = 0;
	this->m_byAlliedTeamPoint = 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C6520: clear slot0..9, not a world-object index; retain all per-slot defaults.
void CIllusionTempleLeagueProcess::ClearUserData(int nIndex)
{
	if(nIndex < 0 || nIndex >= 10)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	this->m_dwViewSkillState[nIndex] = 0;
	this->m_UserData[nIndex].m_dwSkillProdectionTime = 0;
	this->m_UserData[nIndex].m_dwSkillRestraintTime = 0;
	this->m_UserData[nIndex].m_nIndex = -1;
	this->m_UserData[nIndex].m_btTeam = -1;
	this->m_UserData[nIndex].m_btUserKillCount = 0;
	this->m_UserData[nIndex].m_bReward = 0;
	this->m_UserData[nIndex].m_bEnterOk = 0;
	this->m_UserData[nIndex].m_nGuildIdx = -1;
	this->m_UserData[nIndex].m_nPartyIdx = -1;
	this->m_UserData[nIndex].m_nRelicsInvenPos = -1;
	this->m_UserData[nIndex].m_byInvalidationCount = 0;
	this->m_UserData[nIndex].m_byOccupiedCount = 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C65B0: original clock/state flow with QWORD values and matching64-bit log arguments.
void CIllusionTempleLeagueProcess::CheckSync()
{
	std::list<__ITL_TIME_TABLE>::iterator iter;

	__ITL_TIME_TABLE prevStartTime;
	__ITL_TIME_TABLE nextStartTime;

	INT64 dwPrevTime = 0;
	INT64 dwNextTime = 0;
	INT64 dwCurTime = 0;

	if(this->m_lst_ITL_Today_StartTime.size() == 0)
	{
		if(g_IllusionTempleLeagueEvent.m_nITL_TYPE == 1 ||
		   g_IllusionTempleLeagueEvent.m_nITL_TYPE == 2 ||
		   g_IllusionTempleLeagueEvent.m_nITL_TYPE == 3)
		{
			g_Log.MsgBox("Error : IllusionTempleLeague Day But StartTime size is 0");
			return;
		}
	}

	if(g_IllusionTempleLeagueEvent.m_nITL_TYPE == 0 ||
	   g_IllusionTempleLeagueEvent.m_nITL_TYPE == 4)
	{
		return;
	}

	tm* today;
	time_t ltime;

	time(&ltime);
	today = localtime(&ltime);

	dwCurTime = (today->tm_hour * 60) + today->tm_min;
	prevStartTime = *this->m_lst_ITL_Today_StartTime.begin();

	for(iter = this->m_lst_ITL_Today_StartTime.begin(); iter != this->m_lst_ITL_Today_StartTime.end(); ++iter)
	{
		nextStartTime = *iter;

		dwPrevTime = (prevStartTime.nHour * 60) + prevStartTime.nMin;
		dwNextTime = (nextStartTime.nHour * 60) + nextStartTime.nMin;

		if(dwPrevTime == dwNextTime)
		{
			if(dwCurTime < dwNextTime)
			{
				nextStartTime = *iter;
				break;
			}
			continue;
		}

		if(dwCurTime >= dwPrevTime &&
		   dwCurTime < dwNextTime)
		{
			break;
		}

		prevStartTime = *iter;
	}

	int Cnt = 2;

	while(Cnt-- != 0)
	{
		if(iter == this->m_lst_ITL_Today_StartTime.end())
		{
			iter = this->m_lst_ITL_Today_StartTime.begin();

			nextStartTime = (*iter);
		}

		dwNextTime = nextStartTime.nHour * 60 + nextStartTime.nMin;

		if(dwCurTime <= dwNextTime)
		{
			this->m_nRemainTimeMin = dwNextTime - dwCurTime;
		}
		else
		{
			this->m_nRemainTimeMin = ((24 * 60) - dwCurTime) + dwNextTime;
		}

		if(this->m_nRemainTimeMin <= CIllusionTempleLeagueEvent::m_nITLOpenTime)
		{
			iter++;

			if(iter != this->m_lst_ITL_Today_StartTime.end())
			{
				nextStartTime = (*iter);
			}
		}
		else
		{
			break;
		}
	}

	INT64 tmpTime = GetTickCount64();
	this->m_nNextTimeMin = tmpTime + ((1000 * 60) - (today->tm_sec * 1000));

	g_Log.Add("[ ITL ] TYPE:%d , (%d) ITL Sync Open Time. [%I64d]min remain, m_nRemainTimeMsec:[%I64d]",
			  g_IllusionTempleLeagueEvent.m_nITL_TYPE, this->m_nTempleNumber + 1, this->m_nRemainTimeMin, this->m_nRemainTimeMsec);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C6790: original state flow and QWORD clocks. Compare regen against the current tick, not the elapsed delta.
void CIllusionTempleLeagueProcess::Proc_ITL(INT64 nCurTime)
{
	switch(this->m_btIllusionTempleLeagueState)
	{
	case 0:
		this->Proc_ITLState_None(nCurTime);
		break;
	case 1:
		this->Proc_ITLState_Ready(nCurTime);
		break;
	case 2:
		this->Proc_ITLState_Playing(nCurTime);
		break;
	case 3:
		this->Proc_ITLState_End(nCurTime);
		break;
	case 4:
		this->Proc_ITLState_RoundBreak(nCurTime);
		break;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C67D0: original state flow and QWORD clocks. Compare regen against the current tick, not the elapsed delta.
void CIllusionTempleLeagueProcess::Proc_ITLState_RoundBreak(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;

	if(iTICK_MSEC >= 1000)
	{
		this->m_nRemainTimeMsec -= iTICK_MSEC;
		this->m_nTickCount = nCurTime;
		this->m_nRoundBreakCount++;

		if(this->m_nRoundBreakCount == 5)
		{
			this->m_byITLRound++;
			this->Set_ITLState(2);
			this->m_nRoundBreakCount = 0;
			this->m_bRoundBreak = false;
		}

		this->Send_ITL_PlayState(0);
		this->Send_ITL_PlayState(1);
	}

	if(!this->m_nUserCount)
	{
		this->Set_ITLState(3);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C6860: original clock/state flow with QWORD values and matching64-bit log arguments.
void CIllusionTempleLeagueProcess::Proc_ITLState_None(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;

	if(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 1 ||
	   g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 2 ||
	   g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 3)
	{
		if(this->m_nNextTimeMin < nCurTime)
		{
			g_Log.Add(" [ ITL ] m_nNextTimeMin %I64d, nCurTime %I64d", this->m_nNextTimeMin, nCurTime);
			this->m_nRemainTimeMin--;
			this->m_nNextTimeMin = nCurTime + 60000;

			if(this->m_nRemainTimeMin <= CIllusionTempleLeagueEvent::m_nITLOpenTime)
			{
				if(this->m_nRemainTimeMin > 0 && this->m_nTempleNumber == 0)
				{
					char szTemp[256];
					sprintf(szTemp, Lang.GetText(0, 494), this->m_nRemainTimeMin);

					this->SendAllUserAnyMsg(szTemp);
				}
			}
		}

		if(iTICK_MSEC >= 1000)
		{
			if(this->m_nRemainTimeMsec > 0)
			{
				this->m_nRemainTimeMsec -= iTICK_MSEC;
			}

			this->m_nTickCount = nCurTime;

			if(this->m_nRemainTimeMin <= CIllusionTempleLeagueEvent::m_nITLOpenTime + 1 && this->m_nRemainTimeMsec == -1)
			{
				this->m_nRemainTimeMsec = 60000 * (CIllusionTempleLeagueEvent::m_nITLOpenTime + 1);
			}

			if(this->m_nRemainTimeMin <= CIllusionTempleLeagueEvent::m_nITLOpenTime && this->m_nRemainTimeMsec > 5000 && this->m_bEntrance == false)
			{
				this->m_bEntrance = true;
			}

			if(this->m_nRemainTimeMsec <= 30000 && this->m_nRemainTimeMsec > 0 && this->m_nTempleNumber == 0 && this->m_bSendMsgBeforeReady == false)
			{
				this->m_bSendMsgBeforeReady = true;

				g_IllusionTempleLeagueEvent.GD_ITL_Relay(NULL, ITL_RELAY_BEFORE_READY); // every server of the group (dump 1404C4F00)
			}

			if(this->m_nRemainTimeMsec <= 5000 && this->m_bEntrance == true)
			{
				this->m_bEntrance = false;

				if(this->m_nTempleNumber == 0)
				{
					char szTemp[256];
					sprintf(szTemp, Lang.GetText(0, 495), this->m_nRemainTimeMin);

					this->SendAllUserAnyMsg(szTemp);
				}
			}
		}

		if(this->m_nRemainTimeMin <= 0)
		{
			this->m_bEntrance = false;
			this->CheckUsersOnConnect();

			BYTE byAllied = 0;
			BYTE byIllusion = 0;
			bool bCanStart = this->CanStartITLBattle(byAllied, byIllusion);

			if(this->m_nUserCount >= 2 && bCanStart == true)
			{
				this->m_nAlliedUserCount = 0;
				this->m_nIllusionUserCount = 0;
				for(int nG = 0; nG < 2; nG++)
				{
					this->m_GuildDataSave[nG].byTeamIndex = nG;
				}

				for(int i = 0; i < 10; i++)
				{
					LPOBJ lpUser = this->GetUser(i);
					if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
					{
						continue;
					}

					if(this->m_UserData[i].m_nIndex != -1 && lpUser->m_nITLIndex == i)
					{
						if(this->m_UserData[i].m_btTeam == 1)
						{
							g_SendNPCInfo.SendITLNpcCoordinate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 98);
							gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 448);
							lpUser->m_Change = 405;
							gObjViewportListProtocolCreate(lpUser);
							this->m_nIllusionUserCount++;
						}

						else if(this->m_UserData[i].m_btTeam == 0)
						{
							g_SendNPCInfo.SendITLNpcCoordinate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 98);
							gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 446);
							lpUser->m_Change = 404;
							gObjViewportListProtocolCreate(lpUser);
							this->m_nAlliedUserCount++;
						}
					}
				}

				this->Set_ITLState(1);
			}

			else
			{
				BYTE byWinTeamIndex = 0xFF;

				if(byAllied == 0 || byIllusion == 0)
				{
					if(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 2 ||
					   g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 3)
					{
						if(byAllied && !byIllusion)
						{
							byWinTeamIndex = 0;
						}

						else if(!byAllied && byIllusion)
						{
							byWinTeamIndex = 1;
						}

						g_Log.Add("[ ITL ] FINAL/SEMIFINAL START FAIL BattleType:[%d],ALLIED:ILLUSION == [%d VS %d],WINTEAM : [%d]",
								  g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL(), byAllied, byIllusion, byWinTeamIndex);
					}

					if((byWinTeamIndex == 0 || byWinTeamIndex == 1) && this->m_GuildDataSave[byWinTeamIndex].bDBSave == false)
					{
						this->GDSaveITLGuildPoint(
							this->m_GuildDataSave[byWinTeamIndex].szGName,
							this->m_GuildDataSave[byWinTeamIndex].byITLType,
							1,
							0,
							this->m_GuildDataSave[byWinTeamIndex].byOccupiedCount,
							1);

						g_Log.Add("[ ITL ][GDSaveITLGuildPoint][START_FAIL_SAVE] G.NAME :%s ",
								  this->m_GuildDataSave[byWinTeamIndex].szGName);

						EnterCriticalSection(&this->m_criGuildData);
						this->m_GuildDataSave[byWinTeamIndex].bDBSave = true;
						LeaveCriticalSection(&this->m_criGuildData);
					}
				}

				for(int nIndex = 0; nIndex < 10; nIndex++)
				{
					LPOBJ lpUser = this->GetUser(nIndex);
					if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
					{
						continue;
					}

					int aIndex = this->m_UserData[nIndex].m_nIndex;

					if(this->m_UserData[nIndex].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED && lpUser->MapNumber == this->m_nTempleNumber + 98)
					{
						if(byWinTeamIndex == 0 || byWinTeamIndex == 1)
						{
							if(g_IllusionTempleLeagueEvent.m_nITL_TYPE == 1)
							{
								lpUser->m_byEnterITLUserCount++;
							}

							this->GDSaveITLUserPoint(
								nIndex,
								lpUser->Name,
								lpUser->m_PlayerData->GuildName,
								0,
								0,
								0,
								g_IllusionTempleLeagueEvent.m_nITL_TYPE,
								1,
								byWinTeamIndex);

							g_Log.Add("[ ITL ][GDSaveITLUserPoint][START_FAIL_SAVE] NAME :%s G.NAME:%s ",
									  lpUser->Name, lpUser->m_PlayerData->GuildName);
						}

						lpUser->m_nITLIndex = -1;
						lpUser->m_bITL_ScheduleInfoSend = false;
						lpUser->m_bITL_GuildRankInfoSend = false;
						lpUser->m_bITL_TournamentInfoSend = false;
						;
						lpUser->m_byEnterITLCount = 0;
						lpUser->m_bEnterCountLoad = false;

						gObjMoveGate(aIndex, 333);
						this->ClearUserData(nIndex);
					}
				}

				g_Log.Add("[ ITL ] (%d) Failed to Start ITL (UserCount: %d) (m_nRemainTimeMin:%I64d)(m_nRemainTimeMSec:%I64d),AlliedCnt:[%d],IllusionCnt:[%d]",
						  this->m_nTempleNumber, this->m_nUserCount, this->m_nRemainTimeMin, this->m_nRemainTimeMsec, this->m_nAlliedUserCount, this->m_nIllusionUserCount);

				this->Set_ITLState(3);

				this->m_bITLRoundStartFail = true;

				if(g_IllusionTempleLeagueEvent.m_nITL_TYPE == 3 && this->m_nTempleNumber == 0)
				{
					CIllusionTempleLeagueEvent::m_byITLFinalStart = 2;
				}
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C6F20: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::Proc_ITLState_Ready(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;

	if(iTICK_MSEC >= 1000)
	{
		this->m_nRemainTimeMsec -= iTICK_MSEC;
		this->m_nTickCount = nCurTime;

		if(this->m_nRemainTimeMsec <= 30000 && this->m_nRemainTimeMsec > 0 && this->m_bSendMsgBeforePlay == false)
		{
			this->m_bSendMsgBeforePlay = true;

			PMSG_SET_DEVILSQUARE pMsg{};
			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));

			pMsg.Type = 15; // dump 1404C6F20

			for(int i = 0; i < 10; i++)
			{
				LPOBJ lpUser = this->GetUser(i);
				if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
				{
					continue;
				}

				if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
				{
					if(lpUser->MapNumber == this->m_nTempleNumber + 98)
					{
						IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pMsg, pMsg.h.size);
					}
				}
			}
		}
	}

	if(this->m_nUserCount > 0)
	{
		if(this->m_nRemainTimeMsec <= 0)
		{
			this->Set_ITLState(2);
			this->Send_ITL_PlayState(0);
			this->Send_ITL_PlayState(1);
		}
	}

	else
	{
		this->Set_ITLState(3);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7050: original state flow and QWORD clocks. Compare regen against the current tick, not the elapsed delta.
void CIllusionTempleLeagueProcess::Proc_ITLState_Playing(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;
	this->m_bRoundBreak = false;

	if(iTICK_MSEC >= 1000)
	{
		this->m_nRemainTimeMsec -= iTICK_MSEC;
		this->m_nTickCount = nCurTime;

		if(this->m_nRemainTimeMsec > 0)
		{
			this->Send_ITL_PlayState(0);
			this->Send_ITL_PlayState(1);
		}
	}

	if(this->m_StatusRegenTime != -1 && this->m_StatusRegenTime < nCurTime) // dump 1404C70A2: the cursed stone 5 s after the start
	{
		this->RegenCursedStoneStatus(this->m_byITLRound);
	}

	if(this->m_nUserCount > 0)
	{
		if(this->m_nRemainTimeMsec <= 0 || this->m_nAlliedUserCount == 0 || this->m_nIllusionUserCount == 0)
		{
			if(this->m_nRemainTimeMsec > 0)
			{
				this->m_nEventEndRemainTime = this->m_nRemainTimeMsec / 1000;
			}

			else
			{
				this->m_nEventEndRemainTime = 0;
			}

			this->Send_ITL_PlayState(0);
			this->Send_ITL_PlayState(1);
			this->Set_ITLState(3);
		}
	}

	else
	{
		this->Set_ITLState(3);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7140: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::Proc_ITLState_End(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;

	if(iTICK_MSEC >= 1000)
	{
		this->m_nRemainTimeMsec -= iTICK_MSEC;
		this->m_nTickCount = nCurTime;

		if(this->m_nRemainTimeMsec <= 60000 * CIllusionTempleLeagueEvent::m_nITLEndTime - 3000)
		{
			if(this->m_nRemainTimeMsec > 0 && this->m_bGameEndPosMove == false)
			{
				this->m_bGameEndPosMove = true;

				for(int i = 0; i < 10; i++)
				{
					LPOBJ lpUser = this->GetUser(i);
					if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
					{
						continue;
					}

					if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED && lpUser->MapNumber == this->m_nTempleNumber + 98)
					{
						if(this->m_UserData[i].m_btTeam == 1)
						{
							gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 448);
						}

						else if(this->m_UserData[i].m_btTeam == 0)
						{
							gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 446);
						}

						gObjSetPosition(this->m_UserData[i].m_nIndex, lpUser->X, lpUser->Y);
					}

					if(this->m_UserData[i].m_nRelicsInvenPos > 0 && this->m_UserData[i].m_nRelicsInvenPos < INVENTORY_SIZE && lpUser->pInventory != NULL)
					{
						if(lpUser->pInventory[this->m_UserData[i].m_nRelicsInvenPos].m_Type == ITEMGET(14, 223))
						{
							gObjInventoryDeleteItem(this->m_UserData[i].m_nIndex, this->m_UserData[i].m_nRelicsInvenPos);
							GSProtocol.GCInventoryItemDeleteSend(this->m_UserData[i].m_nIndex, this->m_UserData[i].m_nRelicsInvenPos, 0);
							this->m_UserData[i].m_nRelicsInvenPos = -1;
						}
					}
				}

				if(this->m_bITLRoundStartFail == false)
				{
					this->CalCursetTempleResult();
				}
			}
		}
	}

	if(this->m_nRemainTimeMsec <= 60000 * CIllusionTempleLeagueEvent::m_nITLEndTime - 6000 && this->m_nRemainTimeMsec > 0 && this->m_bGameEndPosMove == true && this->m_bSendResult == false)
	{
		if(this->m_bITLRoundStartFail == false)
		{
			this->SendITLResult();
		}

		this->m_bSendResult = true;

		if(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 2)
		{
			if(this->m_nTempleNumber == 0)
			{
				CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_0 = true;
			}

			else if(this->m_nTempleNumber == 1)
			{
				CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_1 = true;
			}
		}
	}

	if(this->m_nRemainTimeMsec <= 0)
	{
		this->Set_ITLState(0);

		if(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 2 &&
		   CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_0 == true &&
		   CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_1 == true)
		{
			CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd = true;
		}

		if(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL() == 3 &&
		   this->m_nTempleNumber == 0 &&
		   CIllusionTempleLeagueEvent::m_byITLFinalStart)
		{
			CIllusionTempleLeagueEvent::m_bITL_FinalEnd = true;
			CIllusionTempleLeagueEvent::m_byITLFinalStart = 0;
		}
	}
}

void CIllusionTempleLeagueProcess::Set_ITLState(BYTE btState)
{
	this->m_btIllusionTempleLeagueState = btState;

	switch (btState)
	{
	case 0:
		this->Set_ITLState_None();
		break;
	case 1:
		this->Set_ITLState_Ready();
		break;
	case 2:
		this->Set_ITLState_Playing();
		break;
	case 3:
		this->Set_ITLState_End();
		break;
	case 4:
		this->Set_ITLState_RoundBreak();
		break;
	}
}

BYTE CIllusionTempleLeagueProcess::GetIllusionTempleLeagueState()
{
	return this->m_btIllusionTempleLeagueState;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7420: same NONE reply and reset; shared local initialization closes only the owned roster before clearing it.
void CIllusionTempleLeagueProcess::Set_ITLState_None()
{
	this->SendIllusionTempleLeagueState(ITL_STATE_NONE, -1);
	this->ITL_ProcessInit(this->m_nTempleNumber);
}

void CIllusionTempleLeagueProcess::Set_ITLState_Ready()
{
	this->m_nRemainTimeMsec = 60000 * CIllusionTempleLeagueEvent::m_nITLReadyTime;
	this->m_bITLRoundStartFail = false;
	this->SendIllusionTempleLeagueState(1, -1);
}

void CIllusionTempleLeagueProcess::Set_ITLState_RoundBreak()
{
	if (this->m_bRoundBreak == false)
	{
		this->MoveToStartPoint_WhenRoundBreak();
		this->DeleteAllRelicsItem();
		this->RegenCursedStoneStatus(this->m_byITLRound);
		this->RegenOccupiedStoneStatus();
		this->m_bRoundBreak = true;
	}

	this->SendIllusionTempleLeagueState(4, -1);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7650: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::Set_ITLState_Playing()
{
	if(this->m_byITLRound == 1)
	{
		ITL_STAGE_SETTING* lpStage = g_IllusionTempleLeagueEvent.GetStageSetting(g_IllusionTempleLeagueEvent.m_nITL_TYPE);
		int iPlayTime = (lpStage != NULL) ? lpStage->iPlayDuration : CIllusionTempleLeagueEvent::m_nITLPlayTime;

		this->m_nRemainTimeMsec = 60000 * iPlayTime;

		for(int i = 0; i < 10; i++)
		{
			LPOBJ lpUser = this->GetUser(i);
			if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
			{
				continue;
			}

			if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
			{
				if(lpUser->MapNumber == this->m_nTempleNumber + 98)
				{
					g_Log.Add("[ ITL ] MAP:[%d], ACC:[%s], NAME:[%s], TEAM:[%d], CLASS:[%d]",
							  this->m_nTempleNumber, lpUser->AccountID, lpUser->Name,
							  this->m_UserData[i].m_btTeam, lpUser->m_PlayerData->DbClass);
				}
			}
		}

		if(this->m_nTempleNumber == 0 && g_IllusionTempleLeagueEvent.m_nITL_TYPE == 3)
		{
			CIllusionTempleLeagueEvent::m_byITLFinalStart = TRUE;
		}
	}

	if(this->m_bIsSetNpc == false)
	{
		this->SetNpc();
	}

	if(this->m_bFirstRegen_CursedStone == false)
	{
		this->FirstRegen_CursedStone();
		g_Log.Add("[ ITL ][FirstRegen_CursedStone]");
	}

	if(this->m_bFirstRegen_OccStone == false)
	{
		this->FirstRegen_OccupiedStone();
		g_Log.Add("[ ITL ][FirstRegen_OccupiedStone]");
	}

	if(this->m_bIsSetMonster == false) // dump 1404C77A8: own flag +0x69F, after the stones
	{
		this->SetMonster();
	}

	this->SetStatusRegenTime();
	this->SendIllusionTempleLeagueState(2, -1);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7800: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::Set_ITLState_End()
{
	this->m_nRemainTimeMsec = 60000 * CIllusionTempleLeagueEvent::m_nITLEndTime;
	this->SendIllusionTempleLeagueState(3, -1);

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED && lpUser->MapNumber == this->m_nTempleNumber + 98)
		{
			if(this->m_UserData[i].m_dwSkillProdectionTime != 0)
			{
				this->m_UserData[i].m_dwSkillProdectionTime = 0;
				gObjRemoveBuffEffect(lpUser, BUFFTYPE_TEMPLE_PROTECTION);
				this->Send_ITL_SkillEnd(lpUser, 618);
			}

			if(this->m_UserData[i].m_dwSkillRestraintTime != 0)
			{
				this->m_UserData[i].m_dwSkillRestraintTime = 0;
				gObjRemoveBuffEffect(lpUser, BUFFTYPE_RESTRICTION);
				this->Send_ITL_SkillEnd(lpUser, 619);
			}

			// dump 1404C78F0..1404C796C: a user still opening a stone or carrying / registering the relics gives the stone back
			// (CancleStoneStateProcess 1404CDD60 at 1404C793B) and his relics state is cleared

			if(lpUser->m_nITLRelicsTick > 0 || lpUser->m_wITLNpcType != 0 || lpUser->m_byStoneState != 99 || lpUser->m_bRegisteringRelics == true ||
			   lpUser->m_bGettingRelics == true)
			{
				this->CancleStoneStateProcess(lpUser->m_wITLNpcType, lpUser->m_byStoneState);
				lpUser->m_nITLRelicsTick = 0;
				lpUser->m_wITLNpcType = 0;
				lpUser->m_byStoneState = 99;
				lpUser->m_bGettingRelics = false;
				lpUser->m_bRegisteringRelics = false;
				lpUser->m_bEnterCountLoad = false;
			}
		}
	}

	this->GetOccupiedStoneCount(this->m_byAlliedTeamPoint, this->m_byIllusionTeamPoint);
	g_Log.Add("[ ITL ][WarResult] Allied Team : %d , IllusionTeam :%d", this->m_byAlliedTeamPoint, this->m_byIllusionTeamPoint);

	this->RemoveAllObj();
	this->m_bIsSetNpc = false;
	this->m_bFirstRegen_CursedStone = false;
	this->m_bFirstRegen_OccStone = false;
	this->m_bIsSetMonster = false; // dump 1404C79DF: dword +0x69C clears the four flags
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7A00: original admission/team counters and remembered name; reserve a valid slot once before deleting any stale relic. Validate SDK storage/guild/party.
BOOL CIllusionTempleLeagueProcess::EnterUserIllusionTempleLeague(int aIndex, BYTE btTempleIndex, int nGuildIdx, int nPartyIdx)
{
	if(ObjectMaxRange(aIndex) == FALSE || btTempleIndex >= 2 || this->m_nTempleNumber != btTempleIndex)
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[aIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL || lpUser->m_nITLIndex != -1 || lpUser->PartyNumber != nPartyIdx || lpUser->m_PlayerData->GuildNumber != nGuildIdx)
	{
		return FALSE;
	}
	if(this->GetIllusionTempleLeagueState() != ITL_STATE_NONE || this->GetEntrance() == false)
	{
		return FALSE;
	}
	BYTE btTeam = 0xFF;
	for(int i = 0; i < 2; i++)
	{
		if(nGuildIdx > 0 && this->m_GuildDataSave[i].nGuild == nGuildIdx && this->m_GuildDataSave[i].nPartyNo == nPartyIdx)
		{
			btTeam = i;
			break;
		}
	}
	if(btTeam >= 2)
	{
		return FALSE;
	}
	int iSlot = -1;
	EnterCriticalSection(&this->m_critUserData);
	for(int i = 0; i < 10; i++)
	{
		if(this->m_UserData[i].m_nIndex == -1)
		{
			iSlot = i;
			break;
		}
	}
	if(iSlot >= 0)
	{
		this->ClearUserData(iSlot);
		this->m_UserData[iSlot].m_nIndex = aIndex;
		this->m_UserData[iSlot].m_nPartyIdx = nPartyIdx;
		this->m_UserData[iSlot].m_nGuildIdx = nGuildIdx;
		this->m_UserData[iSlot].m_btTeam = btTeam;
		this->m_UserData[iSlot].m_bEnterOk = true;
		lpUser->m_nITLIndex = iSlot;
		this->m_nUserCount++;
		if(btTeam == 0)
		{
			this->m_nAlliedUserCount++;
		}
		else
		{
			this->m_nIllusionUserCount++;
		}
		this->m_EnteredPlayerName[iSlot].EnteredIndex = iSlot;
		memcpy(this->m_EnteredPlayerName[iSlot].PlayerName, lpUser->Name, MAX_ACCOUNT_LEN + 1);
	}
	LeaveCriticalSection(&this->m_critUserData);
	if(iSlot < 0)
	{
		return FALSE;
	}
	int iRelic = this->SearchRelicsItem(aIndex);
	if(iRelic >= 0 && iRelic < INVENTORY_SIZE && lpUser->pInventory[iRelic].m_Type == ITEMGET(14, 223))
	{
		gObjInventoryDeleteItem(aIndex, iRelic);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, iRelic, 0);
	}
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7CA0: original removal/guild release and user flags; act only on this current roster backlink. Failed waiting admission loses its provisional remembered name.
BOOL CIllusionTempleLeagueProcess::LeaveUserIllusionTempleLeague(int aIndex)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[aIndex];
	int iSlot = lpUser->m_nITLIndex;
	if(this->GetUser(iSlot, true) != lpUser)
	{
		return FALSE;
	}
	if(this->m_UserData[iSlot].m_dwSkillProdectionTime != 0)
	{
		gObjRemoveBuffEffect(lpUser, BUFFTYPE_TEMPLE_PROTECTION);
		this->Send_ITL_SkillEnd(lpUser, 618);
	}
	if(this->m_UserData[iSlot].m_dwSkillRestraintTime != 0)
	{
		gObjRemoveBuffEffect(lpUser, BUFFTYPE_RESTRICTION);
		this->Send_ITL_SkillEnd(lpUser, 619);
	}
	this->CancleStoneStateProcess(lpUser->m_wITLNpcType, lpUser->m_byStoneState);
	this->ResetUserFlag_DoingRelicsThing(lpUser);
	BYTE btTeam = this->m_UserData[iSlot].m_btTeam;
	int iGuild = this->m_UserData[iSlot].m_nGuildIdx;
	EnterCriticalSection(&this->m_critUserData);
	if(btTeam == 0 && this->m_nAlliedUserCount > 0)
	{
		this->m_nAlliedUserCount--;
	}
	else if(btTeam == 1 && this->m_nIllusionUserCount > 0)
	{
		this->m_nIllusionUserCount--;
	}
	this->ClearUserData(iSlot);
	lpUser->m_nITLIndex = -1;
	if(this->m_nUserCount > 0)
	{
		this->m_nUserCount--;
	}
	if(this->GetIllusionTempleLeagueState() == ITL_STATE_NONE)
	{
		this->m_EnteredPlayerName[iSlot].EnteredIndex = -1;
		memset(this->m_EnteredPlayerName[iSlot].PlayerName, 0, MAX_ACCOUNT_LEN + 1);
	}
	LeaveCriticalSection(&this->m_critUserData);
	if((btTeam == 0 && this->m_nAlliedUserCount == 0) || (btTeam == 1 && this->m_nIllusionUserCount == 0))
	{
		this->DeleteGuild(iGuild);
	}
	lpUser->m_Change = -1;
	lpUser->m_bITL_ScheduleInfoSend = false;
	lpUser->m_bITL_GuildRankInfoSend = false;
	lpUser->m_bITL_TournamentInfoSend = false;
	lpUser->m_byEnterITLCount = 0;
	lpUser->m_bEnterCountLoad = false;
	if(lpUser->Connected == PLAYER_PLAYING)
	{
		gObjViewportListProtocolCreate(lpUser);
	}
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C7F20: original team minimums with current room roster membership before counting connected indices.
bool CIllusionTempleLeagueProcess::CanStartITLBattle(BYTE& ALLIED, BYTE& ILLUSION)
{
	int nAlliedCount = 0;
	int nIllusionCount = 0;

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}
		if(this->m_UserData[i].m_nIndex != -1 &&
		   this->m_UserData[i].m_bEnterOk == true &&
		   gObjIsConnected(this->m_UserData[i].m_nIndex))
		{
			if(this->m_UserData[i].m_btTeam == 0)
			{
				nAlliedCount++;
			}

			else if(this->m_UserData[i].m_btTeam == 1)
			{
				nIllusionCount++;
			}
		}
	}

	if(nAlliedCount <= 1 || nIllusionCount <= 1)
	{
		g_Log.Add("[ ITL ] MAP : %d[CanStartITLBattle] FALSE nAlliedCount:%d,nIllusionCount:%d ",
				  this->m_nTempleNumber + 1, nAlliedCount, nIllusionCount);

		ALLIED = nAlliedCount;
		ILLUSION = nIllusionCount;

		return FALSE;
	}

	else
	{
		g_Log.Add("[ ITL ] MAP : %d[CanStartITLBattle] TRUE nAlliedCount:%d,nIllusionCount:%d ",
				  this->m_nTempleNumber + 1, nAlliedCount, nIllusionCount);

		ALLIED = nAlliedCount;
		ILLUSION = nIllusionCount;

		return TRUE;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C81C0: reconcile actual participants/counts without clearing another room or recycled actor's backlink.
void CIllusionTempleLeagueProcess::CheckUsersOnConnect()
{
	EnterCriticalSection(&this->m_critUserData);
	this->m_nUserCount = 0;
	this->m_nAlliedUserCount = 0;
	this->m_nIllusionUserCount = 0;
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			this->ClearUserData(i);
			continue;
		}
		this->m_nUserCount++;
		if(this->m_UserData[i].m_btTeam == 0)
		{
			this->m_nAlliedUserCount++;
		}
		else if(this->m_UserData[i].m_btTeam == 1)
		{
			this->m_nIllusionUserCount++;
		}
	}
	LeaveCriticalSection(&this->m_critUserData);
}

// Existing SDK entry-time UI integration around S22 sub_1404C65B0:
// same ordered two-attempt daily schedule, signed minute subtraction and
// QWORD minute deadline. No separate native UI-helper identity is claimed.
int CIllusionTempleLeagueProcess::GetEnterRemainTimeMin()
{
	if(this->GetIllusionTempleLeagueState() == 0 && this->GetEntrance() == true)
	{
		return 0;
	}

	if(this->GetIllusionTempleLeagueState() == 0 && this->GetEntrance() == false)
	{
		return this->m_nRemainTimeMin - CIllusionTempleLeagueEvent::m_nITLOpenTime;
	}

	std::list<__ITL_TIME_TABLE>::iterator iter;

	__ITL_TIME_TABLE prevStartTime;
	__ITL_TIME_TABLE nextStartTime;

	INT64 dwPrevTime = 0;
	INT64 dwNextTime = 0;
	INT64 dwCurTime = 0;
	int btRemainTime = 0;

	if(this->m_lst_ITL_Today_StartTime.size() == 0)
	{
		g_Log.MsgBox("Error : Illusion Temple StartTime size is 0");
		return 0;
	}

	tm* today;
	time_t ltime;

	time(&ltime);
	today = localtime(&ltime);

	dwCurTime = (today->tm_hour * 60) + today->tm_min;
	prevStartTime = *this->m_lst_ITL_Today_StartTime.begin();

	for(iter = this->m_lst_ITL_Today_StartTime.begin(); iter != this->m_lst_ITL_Today_StartTime.end(); ++iter)
	{
		nextStartTime = *iter;

		dwPrevTime = (prevStartTime.nHour * 60) + prevStartTime.nMin;
		dwNextTime = (nextStartTime.nHour * 60) + nextStartTime.nMin;

		if(dwPrevTime == dwNextTime)
		{
			if(dwCurTime < dwNextTime)
			{
				nextStartTime = *iter;
				break;
			}
			continue;
		}

		if(dwCurTime >= dwPrevTime &&
		   dwCurTime < dwNextTime)
		{
			break;
		}

		prevStartTime = *iter;
	}

	int Cnt = 2;

	while(Cnt-- != 0)
	{
		if(iter == this->m_lst_ITL_Today_StartTime.end())
		{
			iter = this->m_lst_ITL_Today_StartTime.begin();

			nextStartTime = (*iter);
		}

		dwNextTime = nextStartTime.nHour * 60 + nextStartTime.nMin;

		if(dwCurTime <= dwNextTime)
		{
			btRemainTime = dwNextTime - dwCurTime;
		}
		else
		{
			btRemainTime = ((24 * 60) - dwCurTime) + dwNextTime;
		}

		if(btRemainTime <= CIllusionTempleLeagueEvent::m_nITLOpenTime)
		{
			iter++;

			if(iter != this->m_lst_ITL_Today_StartTime.end())
			{
				nextStartTime = (*iter);
			}
		}
		else
		{
			btRemainTime -= CIllusionTempleLeagueEvent::m_nITLOpenTime;
			break;
		}
	}

	INT64 tmpTime = GetTickCount64();
	this->m_nNextTimeMin = tmpTime + ((1000 * 60) - (today->tm_sec * 1000));

	return btRemainTime;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C8290: original operation/values with one validated user role and bounded participant/storage access. Failed relic drops retain their item association.
int CIllusionTempleLeagueProcess::SearchRelicsItem(int iIndex)
{
	if(!ObjectMaxRange(iIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return -1;
	}
	LPOBJ lpUser = &gObj[iIndex];
	if(lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL)
	{
		return -1;
	}

	for(int x = 0; x < INVENTORY_SIZE; x++)
	{
		if(lpUser->pInventory[x].IsItem() == TRUE &&
		   lpUser->pInventory[x].m_Type == ITEMGET(14, 223))
		{
			return x;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C8340: same relic deletion through one current room participant and bounded inventory slot.
void CIllusionTempleLeagueProcess::DeleteAllRelicsItem()
{
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_nRelicsInvenPos > 0 && this->m_UserData[i].m_nRelicsInvenPos < INVENTORY_SIZE && lpUser->pInventory != NULL)
		{

			if(lpUser)
			{
				if(lpUser->pInventory[this->m_UserData[i].m_nRelicsInvenPos].m_Type == ITEMGET(14, 223))
				{
					this->SendRelicsUserInfo(lpUser, 1);

					g_Log.Add("[ ITL ] (%d) (%s)(%s) to Delete All Relics Item [Serial:%I64d]",
							  this->m_nTempleNumber + 1, lpUser->AccountID, lpUser->Name, lpUser->pInventory[this->m_UserData[i].m_nRelicsInvenPos].m_Number);

					gObjInventoryDeleteItem(this->m_UserData[i].m_nIndex, this->m_UserData[i].m_nRelicsInvenPos);
					GSProtocol.GCInventoryItemDeleteSend(this->m_UserData[i].m_nIndex, this->m_UserData[i].m_nRelicsInvenPos, 0);
					this->m_UserData[i].m_nRelicsInvenPos = -1;
				}
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C8450: original ten-slot lookup with a current SDK actor/backlink; -1 never matches a free slot.
int CIllusionTempleLeagueProcess::FindITLUser(int index)
{
	if(ObjectMaxRange(index) == FALSE)
	{
		return -1;
	}
	for(int i = 0; i < 10; i++)
	{
		if(this->m_UserData[i].m_nIndex == index && this->GetUser(i, true) != NULL)
		{
			return i;
		}
	}
	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C8480: original operation/values with one validated user role and bounded participant/storage access. Failed relic drops retain their item association.
void CIllusionTempleLeagueProcess::DropRelicsItem(int iIndex, BYTE byAct)
{
	if(!ObjectMaxRange(iIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];
	if(lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL || this->GetUser(lpObj->m_nITLIndex, true) != lpObj)
	{
		return;
	}
	int nITL_USER_ARRAY = this->FindITLUser(iIndex);

	if(nITL_USER_ARRAY == -1)
	{
		return;
	}

	int iItemPos = this->m_UserData[nITL_USER_ARRAY].m_nRelicsInvenPos;
	if(iItemPos <= 0 || iItemPos >= INVENTORY_SIZE)
	{
		return;
	}

	if(lpObj->pInventory[iItemPos].m_Type != ITEMGET(14, 223))
	{
		return;
	}

	this->SendRelicsUserInfo(lpObj, 1);

	PMSG_ITEMTHROW_RESULT pResult{};

	PHeadSetB((LPBYTE)&pResult, S2C_ITEM_DROP_RESULT, sizeof(pResult));
	pResult.Result = TRUE;
	pResult.Ipos = iItemPos;

	int map_num = lpObj->MapNumber;
	int type = lpObj->pInventory[iItemPos].m_Type;
	int level = lpObj->pInventory[iItemPos].m_Level;
	float dur = lpObj->pInventory[iItemPos].m_Durability;
	BOOL ret = lpObj->pInventory[iItemPos].IsItem();
	BYTE Option1 = lpObj->pInventory[iItemPos].m_Option1;
	BYTE Option2 = lpObj->pInventory[iItemPos].m_Option2;
	BYTE Option3 = lpObj->pInventory[iItemPos].m_Option3;
	BYTE NOption = lpObj->pInventory[iItemPos].m_NewOption;
	UINT64 s_num = lpObj->pInventory[iItemPos].m_Number;
	BYTE ItemExOption = g_kJewelOfHarmonySystem.GetItemStrengthenOption(&lpObj->pInventory[iItemPos]);
	BYTE ItemExLevel = g_kJewelOfHarmonySystem.GetItemOptionLevel(&lpObj->pInventory[iItemPos]);

	BYTE NewOption[MAX_EXOPTION_SIZE];

	::ItemIsBufExOption(NewOption, &lpObj->pInventory[iItemPos]);

	int PetLevel = lpObj->pInventory[iItemPos].m_PetItem_Level;

	UINT64 PetExp = lpObj->pInventory[iItemPos].m_PetItem_Exp;
	BYTE SOption = lpObj->pInventory[iItemPos].m_SetOption;

	BYTE ItemEffectEx = lpObj->pInventory[iItemPos].m_ItemOptionEx;
	UINT64 item_number = lpObj->pInventory[iItemPos].m_Number;

	char szItemName[50] = "Relics Item";

	int aAntiLootIndex = -1;
	short X = 0;
	short Y = 0;

	BYTE btMapAttr = MapC[map_num].GetAttr(lpObj->X, lpObj->Y);

	if((btMapAttr & 4) == 4 || (btMapAttr & 8) == 8)
	{
		X = 168;
		Y = 85;
	}

	else
	{
		X = lpObj->X;
		Y = lpObj->Y;
	}

	if(MapC[map_num].ItemDrop(type, level, dur, X, Y, Option1, Option2, Option3, NOption, SOption, item_number, aAntiLootIndex, PetLevel, PetExp, ItemEffectEx, NULL, 0xFF, 0) == TRUE)
	{
		g_Log.Add("[ ITL ] (%d) (%s)(%s) to Drop Relics Item [Serial:%I64d]", this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->Name, lpObj->pInventory[iItemPos].m_Number);

		gObjInventoryDeleteItem(iIndex, iItemPos);
		this->m_UserData[nITL_USER_ARRAY].m_nRelicsInvenPos = -1;
		pResult.Result = TRUE;

		g_Log.Add("[%s][%s][%d]%d/%d Throw away Serial:%I64d [%s][%d][%d][%d][%d][%d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set:[%d] 380:[%d] HO:[%d,%d] E:[%d]", lpObj->AccountID, lpObj->Name, lpObj->MapNumber,
				  lpObj->X, lpObj->Y, s_num, szItemName, type, level, Option1, Option2, Option3, (int)dur, NewOption[0],
				  NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6], SOption,
				  ItemEffectEx >> 7, ItemExOption, ItemExLevel);
	}

	else
	{
		pResult.Result = FALSE;
	}

	IOCP.DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C89B0: record a bounded nonzero item position for a current carrier; retain the internal -1 sentinel.
void CIllusionTempleLeagueProcess::SetRelicsInventoryPos(int aIndex, BYTE btPos)
{
	if(ObjectMaxRange(aIndex) == FALSE || btPos == 0 || btPos >= INVENTORY_SIZE)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	int nITL_USER_ARRAY = this->FindITLUser(aIndex);

	if(nITL_USER_ARRAY != -1)
	{
		this->m_UserData[nITL_USER_ARRAY].m_nRelicsInvenPos = btPos;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C8A10: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::SendRelicsUserInfo(LPOBJ lpObj, BYTE byGet)
{
	PMSG_ITL_RELICS_GET_USER pRelicsUser{};
	PHeadSubSetB((LPBYTE)&pRelicsUser, 0xBF, 0x61, sizeof(pRelicsUser));

	pRelicsUser.wUserIndex = lpObj->m_Index;
	pRelicsUser.byGet = byGet;
	memcpy(pRelicsUser.Name, lpObj->Name, MAX_ACCOUNT_LEN);

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
		{
			IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pRelicsUser, sizeof(pRelicsUser));
		}
	}

	g_Log.Add("[ ITL ][SendRelicsUserInfo] NAME:%s, ACT:%d", lpObj->Name, byGet);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C8AF0: exclusive original eleven-entry NPC cap; entry11 must never be written.
void CIllusionTempleLeagueProcess::AddITLNpcInfo(WORD wNpcType, BYTE byMapNumber, BYTE byDistance, BYTE byX, BYTE byY, BYTE byDir)
{
	if(this->m_byNpcCount >= 11)
	{
		g_Log.Add("[ ITL ][AddITLNpcInfo] Over NpcCount :%d ", this->m_byNpcCount);
		return;
	}

	BYTE byMapTagNpcIdentNo = -1;

	if(wNpcType == 658 || (wNpcType >= 659 && wNpcType <= 668))
	{
		this->m_ITLNpcInfo[this->m_byNpcCount].wNpcType = wNpcType;
		this->m_ITLNpcInfo[this->m_byNpcCount].byMapNumber = byMapNumber;
		this->m_ITLNpcInfo[this->m_byNpcCount].byDistance = byDistance;
		this->m_ITLNpcInfo[this->m_byNpcCount].byX = byX;
		this->m_ITLNpcInfo[this->m_byNpcCount].byY = byY;
		this->m_ITLNpcInfo[this->m_byNpcCount].byDir = byDir;

		g_SendNPCInfo.Find_ITL_Npc(byMapNumber, wNpcType, byMapTagNpcIdentNo);
		this->m_ITLNpcInfo[this->m_byNpcCount].byMapTagIndex = byMapTagNpcIdentNo;

		g_Log.Add("[ ITL ][AddITLNpcInfo] NpcID:%d, Map:%d, Dis:%d, X:%d, Y:%d, Dir:%d ,byMapTagNpcIdentNo:%d",
				  wNpcType, byMapNumber, byDistance, byX, byY, byDir, byMapTagNpcIdentNo);

		this->m_byNpcCount++;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C8D70 (AddNpcPosNum 1404C3900): the 11 NPC slots of the temple to -1 and the NPC count
// (+0x69A) to 0, so a new EventInit / reload does not keep the previous list ("Over NpcCount")
void CIllusionTempleLeagueProcess::ResetITLNpcInfo()
{
	for (int i = 0; i < 11; i++)
	{
		this->m_ITLNpcInfo[i].wNpcType = -1;
		this->m_ITLNpcInfo[i].byMapNumber = -1;
		this->m_ITLNpcInfo[i].byDistance = -1;
		this->m_ITLNpcInfo[i].byX = -1;
		this->m_ITLNpcInfo[i].byY = -1;
		this->m_ITLNpcInfo[i].byDir = -1;
		this->m_ITLNpcInfo[i].byMapTagIndex = -1;
	}

	this->m_byNpcCount = 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C9160 (CIllusionTempleLeagueEvent::ResetPosNum 1404C3AC0): cursed stone (+0x2E0) and the 10 occupied stones (+0x2EC, 12 bytes)
// get index, type, position, status and map tag -1. The 32 monster slots the dump also clears are our m_vtMonsterInfo
// (cleared by RemoveAllObj).
void CIllusionTempleLeagueProcess::ResetITLPosNum()
{
	this->m_Cursed_StoneStatus.m_nIndex = -1;
	this->m_Cursed_StoneStatus.m_wPosNum = -1;
	this->m_Cursed_StoneStatus.m_wType = -1;
	this->m_Cursed_StoneStatus.m_byStatus = -1;
	this->m_Cursed_StoneStatus.byMapTagIndex = -1;

	for (int i = 0; i < 10; i++)
	{
		this->m_Occupied_StoneStatus[i].m_wType = -1;
		this->m_Occupied_StoneStatus[i].m_nIndex = -1;
		this->m_Occupied_StoneStatus[i].m_wPosNum = -1;
		this->m_Occupied_StoneStatus[i].m_byStatus = -1;
		this->m_Occupied_StoneStatus[i].byMapTagIndex = -1;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C94B0: same owned stone/monster cleanup; retain unrelated recycled objects and clear the room metadata afterward.
void CIllusionTempleLeagueProcess::RemoveAllObj()
{
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpStone = this->GetStone(&this->m_Occupied_StoneStatus[i]);
		if(lpStone != NULL)
		{
			gObjDel(lpStone->m_Index);
		}
	}
	LPOBJ lpCursed = this->GetStone(&this->m_Cursed_StoneStatus);
	if(lpCursed != NULL)
	{
		gObjDel(lpCursed->m_Index);
	}
	for(std::vector<ITL_MONSTER_DATA>::iterator it = this->m_vtMonsterInfo.begin(); it != this->m_vtMonsterInfo.end(); it++)
	{
		LPOBJ lpMonster = this->GetMonster(&*it);
		if(lpMonster != NULL)
		{
			gObjDel(lpMonster->m_Index);
		}
	}
	this->m_vtMonsterInfo.clear();
	this->ResetITLPosNum();
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB200: original initially dead stage monsters and QWORD spawn producer; retain class/index/slot as1404CAFB0. CA8C0 is RegenMonster, not this function.
void CIllusionTempleLeagueProcess::SetMonster()
{
	ITL_STAGE_SETTING* lpStage = g_IllusionTempleLeagueEvent.GetStageSetting(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL());

	if(lpStage == NULL || lpStage->bSpawnMonster == false)
	{
		return;
	}

	for(int i = 0; i < g_IllusionTempleLeagueEvent.m_iITLMonsterCount; i++)
	{
		ITL_MONSTER_POSITION* lpPosition = &g_IllusionTempleLeagueEvent.m_ITL_Monster[i];

		if(lpPosition->wMapNumber != this->m_nTempleNumber + 98)
		{
			continue;
		}

		if(this->m_vtMonsterInfo.size() >= MAX_ITL_TEMPLE_MONSTER)
		{
			break;
		}

		int result = gObjAddMonster(lpPosition->wMapNumber);

		if(result < 0)
		{
			continue;
		}

		LPOBJ lpMonster = &gObj[result];

		lpMonster->m_PosNum = -1;
		lpMonster->X = lpPosition->byX;
		lpMonster->Y = lpPosition->byY;
		lpMonster->MapNumber = lpPosition->wMapNumber;
		lpMonster->TX = lpPosition->byX;
		lpMonster->TY = lpPosition->byY;
		lpMonster->m_OldX = lpPosition->byX;
		lpMonster->m_OldY = lpPosition->byY;
		lpMonster->StartX = lpPosition->byX;
		lpMonster->StartY = lpPosition->byY;
		lpMonster->Dir = lpPosition->byDir;
		gObjSetMonster(result, lpPosition->wNpcType);

		lpMonster->Dir = 1;
		lpMonster->m_PosNum = -1;
		lpMonster->Live = FALSE;
		lpMonster->DieRegen = 0;
		lpMonster->m_State = 4;
		lpMonster->RegenTime = GetTickCount64();

		ITL_MONSTER_DATA data{};
		data.m_nIndex = result;
		data.m_wType = lpPosition->wNpcType;
		data.m_wPosNum = (short)this->m_vtMonsterInfo.size();
		this->m_vtMonsterInfo.push_back(data);
	}

	this->m_bIsSetMonster = true;
	g_Log.Add("[ ITL ] (%d) Set Monster count:%d", this->m_nTempleNumber + 1, this->m_vtMonsterInfo.size());
}

// S22 IGC.GameServer_R_dump.exe sub_1404CA8C0: original stage-specific dead-slot activation, with current class/map/slot identity before resurrecting a retained index.
void CIllusionTempleLeagueProcess::RegenMonster()
{
	ITL_STAGE_SETTING* lpStage = g_IllusionTempleLeagueEvent.GetStageSetting(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL());

	if(lpStage == NULL || lpStage->bSpawnMonster == false)
	{
		return;
	}

	for(size_t nSlot = 0; nSlot < this->m_vtMonsterInfo.size(); nSlot++)
	{
		ITL_MONSTER_DATA* lpInfo = &this->m_vtMonsterInfo[nSlot];
		LPOBJ lpMonster = this->GetMonster(lpInfo);
		if(lpMonster != NULL && lpMonster->m_PosNum == -1)
		{
			lpMonster->m_PosNum = lpInfo->m_wPosNum;
			lpMonster->DieRegen = 2;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C9690: original payload values with deterministic initialized packet bytes.
void CIllusionTempleLeagueProcess::SendRelicsError(OBJECTSTRUCT* lpNpc, int index, BYTE byError, BYTE byAct)
{
	if(!lpNpc)
	{
		g_Log.Add("[ ITL ][SendRelicsError] lpNpc Is NULL,index:%d Error:%d,Act:%d", index, byError, byAct);
		return;
	}

	PMSG_ANS_ITL_RELATE_RELICS pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x6A, sizeof(pMsg));

	pMsg.wNpcType = lpNpc->Class;
	pMsg.byNumberH = HIBYTE(lpNpc->m_Index);
	pMsg.byNumberL = LOBYTE(lpNpc->m_Index);
	pMsg.byError = byError;
	pMsg.byAct = byAct;

	IOCP.DataSend(index, (LPBYTE)&pMsg, pMsg.h.size);
	g_Log.Add("[ ITL ][SendRelicsError]index:%d, Error:%d,Act:%d,NPC_Class:%d,NpcNumber:%d",
			  index, byError, byAct, lpNpc->Class, lpNpc->m_Index);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C9780: original two-phase relic action and QWORD ten-second deadline; validate current stone/user/storage before slot access.
void CIllusionTempleLeagueProcess::Check_GetRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj, WORD wNpcType)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleLeagueState() != ITL_STATE_PLAYING || this->GetUser(lpObj->m_nITLIndex) != lpObj || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}
	if(!lpNpc)
	{
		return;
	}

	if(!lpObj)
	{
		return;
	}

	if(lpNpc->m_State == 0)
	{
		return;
	}

	if(lpNpc->m_PosNum == -1)
	{
		return;
	}

	if(abs(lpObj->Y - lpNpc->Y) > 3)
	{
		return;
	}

	if(abs(lpObj->X - lpNpc->X) > 3)
	{
		return;
	}

	BYTE byUserTeamIndex = this->m_UserData[this->FindITLUser(lpObj->m_Index)].m_btTeam;

	if(lpObj->m_bGettingRelics == true)
	{
		g_Log.Add("[ ITL ][Check_GetRelics]NAME:%s,m_bGettingRelics%d", lpObj->Name, lpObj->m_bGettingRelics);
		return;
	}

	if(lpObj->m_byStoneState != 99)
	{
		g_Log.Add("[ ITL ][Check_GetRelics]NAME:%s,byStoneState%d", lpObj->Name, lpObj->m_byStoneState);
		return;
	}

	if(lpObj->m_nITLRelicsTick != 0)
	{
		this->SendRelicsError(lpNpc, lpObj->m_Index, 1, -1);
		lpObj->m_nITLRelicsTick = 0;
		return;
	}

	if(wNpcType >= 659 && wNpcType <= 668)
	{
		for(int i = 0; i < 10; i++)
		{
			if(lpNpc->m_Index == this->m_Occupied_StoneStatus[i].m_nIndex)
			{
				if(this->m_Occupied_StoneStatus[i].m_byStatus && this->m_Occupied_StoneStatus[i].m_byStatus != 1)
				{
					this->SendRelicsError(lpNpc, lpObj->m_Index, 6, -1);
				}

				else if(this->m_Occupied_StoneStatus[i].m_byStatus == byUserTeamIndex)
				{
					this->SendRelicsError(lpNpc, lpObj->m_Index, 5, -1);
				}

				else
				{
					this->m_Occupied_StoneStatus[i].m_byStatus = byUserTeamIndex + 10;
					lpObj->m_byStoneState = byUserTeamIndex + 10;
					lpObj->m_nITLRelicsTick = GetTickCount64() + 10000;
					lpObj->m_bGettingRelics = true;
					lpObj->m_wITLNpcType = this->m_Occupied_StoneStatus[i].m_wType;

					this->Send_ITL_StoneInfo(lpObj->m_Index,
											 this->m_Occupied_StoneStatus[i].m_wType,
											 this->m_Occupied_StoneStatus[i].m_byStatus,
											 this->m_Occupied_StoneStatus[i].m_nIndex,
											 this->m_Occupied_StoneStatus[i].byMapTagIndex);

					this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 1);
				}

				return;
			}
		}
	}

	else if(wNpcType == 658)
	{
		if(this->m_Cursed_StoneStatus.m_byStatus)
		{
			this->SendRelicsError(lpNpc, lpObj->m_Index, 3, -1);
			lpObj->m_nITLRelicsTick = 0;
		}

		else
		{
			lpObj->m_nITLRelicsTick = GetTickCount64() + 10000;
			this->m_Cursed_StoneStatus.m_byStatus = byUserTeamIndex + 10;
			lpObj->m_byStoneState = byUserTeamIndex + 10;
			lpObj->m_nITLRelicsTick = GetTickCount64() + 10000;
			lpObj->m_bGettingRelics = 1;
			lpObj->m_wITLNpcType = this->m_Cursed_StoneStatus.m_wType;

			this->Send_ITL_StoneInfo(lpObj->m_Index,
									 this->m_Cursed_StoneStatus.m_wType,
									 this->m_Cursed_StoneStatus.m_byStatus,
									 this->m_Cursed_StoneStatus.m_nIndex,
									 this->m_Cursed_StoneStatus.byMapTagIndex);

			this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 1);
		}
	}

	else
	{
		this->SendRelicsError(lpNpc, lpObj->m_Index, 4, -1);
		lpObj->m_nITLRelicsTick = 0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C9B50: original two-phase relic action and QWORD ten-second deadline; validate current stone/user/storage before slot access.
void CIllusionTempleLeagueProcess::GetRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj, WORD wNpcType)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleLeagueState() != ITL_STATE_PLAYING || this->GetUser(lpObj->m_nITLIndex) != lpObj || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}
	if(!lpNpc || !lpObj)
	{
		return;
	}

	BOOL bFail = FALSE;

	if(lpObj->m_wITLNpcType < 0)
	{
		lpObj->m_wITLNpcType = 0;
		g_Log.Add("[ITL ][GetRelics] ERROR CASE 1");
		bFail = TRUE;
	}

	if(lpObj->m_bGettingRelics == false)
	{
		g_Log.Add("[ITL ][GetRelics] ERROR CASE 2");
		bFail = TRUE;
	}

	if(bFail == TRUE)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(lpNpc->m_State == 0 || lpNpc->m_PosNum == -1)
	{
		g_Log.Add("[ITL ][GetRelics] ERROR CASE 3");
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(abs(lpObj->Y - lpNpc->Y) > 3 || abs(lpObj->X - lpNpc->X) > 3)
	{
		g_Log.Add("[ITL ][GetRelics] ERROR CASE 4");
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(lpObj->m_nITLRelicsTick > GetTickCount64())
	{
		g_Log.Add("[ITL ][GetRelics] ERROR CASE 5");
		this->SendRelicsError(lpNpc, lpObj->m_Index, 7, -1);
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	BOOL bCanGetRelics = FALSE;
	int nUserIndex = this->FindITLUser(lpObj->m_Index);
	BYTE byUserTeamIndex = this->m_UserData[nUserIndex].m_btTeam;

	if(wNpcType == 658 && wNpcType == lpObj->m_wITLNpcType)
	{
		if(this->m_Cursed_StoneStatus.m_byStatus - 10 != byUserTeamIndex ||
		   lpObj->m_byStoneState != this->m_Cursed_StoneStatus.m_byStatus)
		{
			g_Log.Add("[ITL ][GetRelics] ERROR CASE 6");
			this->SendRelicsError(lpNpc, lpObj->m_Index, 11, -1);
			this->ResetUserFlag_DoingRelicsThing(lpObj);
			return;
		}

		bCanGetRelics = TRUE;
		this->m_Cursed_StoneStatus.m_byStatus = -1;
		lpObj->m_bGettingRelics = 0;

		this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 2);
		this->Send_ITL_StoneInfo(lpObj->m_Index,
								 this->m_Cursed_StoneStatus.m_wType,
								 this->m_Cursed_StoneStatus.m_byStatus,
								 this->m_Cursed_StoneStatus.m_nIndex,
								 this->m_Cursed_StoneStatus.byMapTagIndex);

		g_Log.Add("[ ITL ] (%d) [GetRelics] Get Relics from Cursed Stone OK Account:[%s] ,IDX:[%d] , NAME:[%s] , NpcType:[%d], NPCx:[%d] , NPCy:[%d]",
				  this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->m_Index, lpObj->Name, 658, lpNpc->X, lpNpc->Y); // dump 1404C9D34

		lpNpc->m_PosNum = -1;
		lpNpc->Life = 0.0;

		gObjLifeCheck(lpNpc, lpObj, 0, 1, 0, 0, 0, 0, 0);
	}

	else if((wNpcType >= 659 && wNpcType <= 668) && wNpcType == lpObj->m_wITLNpcType)
	{
		for(int i = 0; i < 10; i++)
		{
			if(lpNpc->Class == this->m_Occupied_StoneStatus[i].m_wType)
			{
				if(this->m_Occupied_StoneStatus[i].m_byStatus != 10 &&
				   this->m_Occupied_StoneStatus[i].m_byStatus != 11)
				{
					g_Log.Add("[ITL ][GetRelics] ERROR CASE 8");
					this->SendRelicsError(lpNpc, lpObj->m_Index, 10, -1);
					this->ResetUserFlag_DoingRelicsThing(lpObj);
					return;
				}

				if(this->m_Occupied_StoneStatus[i].m_byStatus - 10 == byUserTeamIndex)
				{
					bCanGetRelics = TRUE;

					this->m_Occupied_StoneStatus[i].m_byStatus = -2;
					lpObj->m_nITLRelicsTick = 0;
					lpObj->m_bGettingRelics = false;

					this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 2);
					this->Send_ITL_StoneInfo(lpObj->m_Index,
											 this->m_Occupied_StoneStatus[i].m_wType,
											 this->m_Occupied_StoneStatus[i].m_byStatus,
											 this->m_Occupied_StoneStatus[i].m_nIndex,
											 this->m_Occupied_StoneStatus[i].byMapTagIndex);

					g_Log.Add("[ ITL ] (%d) [GetRelics] Get Relics from Occupied Stone OK AccountID:[%s], IDX:[%d] , NAME:[%s], NpcType:[%d] , NPCx:[%d] , NPCy:[%d]",
							  this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->m_Index, lpObj->Name, wNpcType, lpNpc->X, lpNpc->Y); // dump 1404C9F0D

					this->m_UserData[nUserIndex].m_byInvalidationCount++;
					break;
				}
			}
		}
	}

	else
	{
		g_Log.Add("[ITL ][GetRelics] ERROR CASE 9");
		this->SendRelicsError(lpNpc, lpObj->m_Index, 8, -1);
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(bCanGetRelics == TRUE)
	{
		ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, lpNpc->X, lpNpc->Y, ItemGetNumberMake(14, 223), 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);

		// S22 IGC.GameServer_R_dump.exe sub_1404C9B50 (1404C9F66..1404C9FA9): log of the relic drop, then the dead temple
		// monsters come back (sub_1404CA8C0)
		g_Log.Add("[ ITL ] (%d) [%s][%s] Click To Status (X:%d, Y:%d)", this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->Name, lpNpc->X, lpNpc->Y);
		this->RegenMonster();
	}

	this->ResetUserFlag_DoingRelicsThing(lpObj);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CA020: original two-phase relic action and QWORD ten-second deadline; validate current stone/user/storage before slot access.
void CIllusionTempleLeagueProcess::Check_RegisterRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleLeagueState() != ITL_STATE_PLAYING || this->GetUser(lpObj->m_nITLIndex) != lpObj || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}
	if(!lpNpc || !lpObj)
	{
		return;
	}

	if(lpNpc->m_State == 0 || lpNpc->m_PosNum == -1)
	{
		return;
	}

	if(abs(lpObj->Y - lpNpc->Y) > 3 || abs(lpObj->X - lpNpc->X) > 3)
	{
		return;
	}

	BOOL bFail = FALSE;

	if(lpObj->m_bRegisteringRelics == true)
	{
		bFail = TRUE;
	}

	if(lpObj->m_wITLNpcType)
	{
		bFail = TRUE;
	}

	if(lpObj->m_byStoneState != 99)
	{
		bFail = TRUE;
	}

	if(bFail == TRUE)
	{
		return;
	}

	int nITL_USER_ARRAY = this->FindITLUser(lpObj->m_Index);

	if(this->m_UserData[nITL_USER_ARRAY].m_nRelicsInvenPos <= 0 || this->m_UserData[nITL_USER_ARRAY].m_nRelicsInvenPos >= INVENTORY_SIZE ||
	   lpObj->pInventory[this->m_UserData[nITL_USER_ARRAY].m_nRelicsInvenPos].m_Type != ITEMGET(14, 223))
	{
		this->SendRelicsError(lpNpc, lpObj->m_Index, 12, -1);
		return;
	}

	if(lpNpc->Class < 659 || lpNpc->Class > 668)
	{
		this->SendRelicsError(lpNpc, lpObj->m_Index, 13, -1);
		return;
	}

	for(int i = 0; i < 10; i++)
	{
		if(this->m_Occupied_StoneStatus[i].m_wType == lpNpc->Class)
		{
			if(this->m_Occupied_StoneStatus[i].m_byStatus != 0xFF)
			{
				this->SendRelicsError(lpNpc, lpObj->m_Index, 15, -1); // dump 1404CA179
			}

			else if(lpObj->m_nITLRelicsTick != 0)
			{
				this->SendRelicsError(lpNpc, lpObj->m_Index, 16, -1);
			}

			else
			{
				this->m_Occupied_StoneStatus[i].m_byStatus = this->m_UserData[nITL_USER_ARRAY].m_btTeam + 100;
				lpObj->m_byStoneState = this->m_UserData[nITL_USER_ARRAY].m_btTeam + 100;
				lpObj->m_wITLNpcType = this->m_Occupied_StoneStatus[i].m_wType;
				lpObj->m_nITLRelicsTick = GetTickCount64() + 10000;
				lpObj->m_bRegisteringRelics = TRUE;

				this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 3);
				this->Send_ITL_StoneInfo(lpObj->m_Index,
										 this->m_Occupied_StoneStatus[i].m_wType,
										 this->m_Occupied_StoneStatus[i].m_byStatus,
										 this->m_Occupied_StoneStatus[i].m_nIndex,
										 this->m_Occupied_StoneStatus[i].byMapTagIndex);

				g_Log.Add("[ ITL ] (%d) [Check_RegisterRelics] Trying to Register Relics ACC:[%s] IDX:[%d],NAME:[%s],NpcType:[%d]",
						  this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->m_Index, lpObj->Name, lpNpc->Class); // dump 1404CA272
			}

			return;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CA2D0: original two-phase relic action and QWORD ten-second deadline; validate current stone/user/storage before slot access.
void CIllusionTempleLeagueProcess::RegisterRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleLeagueState() != ITL_STATE_PLAYING || this->GetUser(lpObj->m_nITLIndex) != lpObj || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}
	if(lpNpc->m_State == 0)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(lpNpc->m_PosNum == -1)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(abs(lpObj->Y - lpNpc->Y) > 3)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(abs(lpObj->X - lpNpc->X) > 3)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	int nRegisterRelicsUserArray = this->FindITLUser(lpObj->m_Index);

	if(nRegisterRelicsUserArray == -1)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos > 0 && this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos < INVENTORY_SIZE &&
	   lpObj->pInventory[this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos].m_Type == ITEMGET(14, 223))
	{
		bool bFail = false;

		if(lpObj->m_bRegisteringRelics == false)
		{
			bFail = true;
		}

		if(lpObj->m_wITLNpcType < 0)
		{
			bFail = true;
		}

		if(lpObj->m_byStoneState == 99)
		{
			bFail = true;
		}

		if(bFail == true)
		{
			this->ResetUserFlag_DoingRelicsThing(lpObj);
		}

		else
		{
			if(lpObj->m_nITLRelicsTick <= GetTickCount64())
			{
				if(lpNpc->Class >= 659 && lpNpc->Class <= 668)
				{
					for(int i = 0; i < 10; i++)
					{
						if(this->m_Occupied_StoneStatus[i].m_wType == lpNpc->Class &&
						   this->m_UserData[nRegisterRelicsUserArray].m_btTeam == this->m_Occupied_StoneStatus[i].m_byStatus - 100)
						{
							this->m_Occupied_StoneStatus[i].m_byStatus = this->m_UserData[nRegisterRelicsUserArray].m_btTeam;
							this->m_UserData[nRegisterRelicsUserArray].m_byOccupiedCount++;

							this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 4);
							this->Send_ITL_StoneInfo(lpObj->m_Index,
													 this->m_Occupied_StoneStatus[i].m_wType,
													 this->m_Occupied_StoneStatus[i].m_byStatus,
													 this->m_Occupied_StoneStatus[i].m_nIndex,
													 this->m_Occupied_StoneStatus[i].byMapTagIndex);

							lpObj->m_bRegisteringRelics = 0;

							if(this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos > 0)
							{
								if(lpObj->pInventory[this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos].m_Type == ITEMGET(14, 223))
								{
									this->SendRelicsUserInfo(lpObj, 1);
									g_Log.Add("[ ITL ] (%d) [RegisterRelics] (%s)(%s) to Delete Relics Item [Serial:%I64d], UserTeam :[%d]",
											  this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->Name, lpObj->pInventory[this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos].m_Number,
											  this->m_UserData[nRegisterRelicsUserArray].m_btTeam); // dump 1404CA4CD

									gObjInventoryDeleteItem(lpObj->m_Index, this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos);
									GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos, 0);
									this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos = -1;
								}
							}

							g_Log.Add("[ ITL ] (%d) [RegisterRelics] Register Relics OK Account:[%s],  IDX:[%d] , NAME:[%s] , NpcType:[%d], X:[%d], Y:[%d]",
									  this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->m_Index, lpObj->Name, lpNpc->Class, lpNpc->X, lpNpc->Y); // dump 1404CA54B
							break;
						}
					}

					// dump 1404CA550: the user flags are reset before the state change
					this->ResetUserFlag_DoingRelicsThing(lpObj);
					this->Set_ITLState(4);
				}

				else
				{
					this->SendRelicsError(lpNpc, lpObj->m_Index, 20, -1);
					this->ResetUserFlag_DoingRelicsThing(lpObj);
				}
			}

			else
			{
				this->SendRelicsError(lpNpc, lpObj->m_Index, 18, -1);
				this->ResetUserFlag_DoingRelicsThing(lpObj);
			}
		}
	}

	else
	{
		this->SendRelicsError(lpNpc, lpObj->m_Index, 17, -1);
		this->ResetUserFlag_DoingRelicsThing(lpObj);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CA5E0: original stone modes; do not dereference a missing/recycled stone index.
void CIllusionTempleLeagueProcess::FirstRegen_OccupiedStone()
{
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpObj = this->GetStone(&this->m_Occupied_StoneStatus[i]);

		if(lpObj)
		{
			lpObj->m_PosNum = this->m_Occupied_StoneStatus[i].m_wPosNum;
			lpObj->Live = TRUE;
			lpObj->DieRegen = 0;
			lpObj->m_State = 1;
			this->m_Occupied_StoneStatus[i].m_byStatus = -1;
		}
	}

	this->m_bFirstRegen_OccStone = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CA870: original stone modes; do not dereference a missing/recycled stone index.
void CIllusionTempleLeagueProcess::FirstRegen_CursedStone()
{
	LPOBJ lpObj = this->GetStone(&this->m_Cursed_StoneStatus);

	if(lpObj)
	{
		lpObj->m_PosNum = this->m_Cursed_StoneStatus.m_wPosNum;
		lpObj->Live = TRUE;
		lpObj->DieRegen = 0;
		lpObj->m_State = 1;
		this->m_Cursed_StoneStatus.m_byStatus = 0;
		this->m_bFirstRegen_CursedStone = true;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CAD10: same stage spawn probability; restore native4CAECA resetting the QWORD deadline after one scheduled regen.
void CIllusionTempleLeagueProcess::RegenCursedStoneStatus(BYTE btRound)
{
	BYTE byOccupiedStoneCnt = 0;

	for(int i = 0; i < 10; i++)
	{
		if(this->m_Occupied_StoneStatus[i].m_byStatus == 0 ||
		   this->m_Occupied_StoneStatus[i].m_byStatus == 1)
		{
			byOccupiedStoneCnt++;
		}
	}

	ITL_STAGE_SETTING* lpStage = g_IllusionTempleLeagueEvent.GetStageSetting(g_IllusionTempleLeagueEvent.WhatIsTodayTypeOfITL());
	int iReductionPerPoint = (lpStage != NULL) ? lpStage->iStatueSpawnRateReductionPerPoint : 10;
	int iRegenRate = max(0, 100 - byOccupiedStoneCnt * iReductionPerPoint);
	LPOBJ lpObj = this->GetStone(&this->m_Cursed_StoneStatus);
	if(lpObj == NULL)
	{
		this->m_StatusRegenTime = -1;
		return;
	}

	if((rand() % 100) > iRegenRate)
	{
		this->m_Cursed_StoneStatus.m_byStatus = -1;

		lpObj->m_PosNum = this->m_Cursed_StoneStatus.m_wPosNum;
		lpObj->DieRegen = 2;
		lpObj->Live = 1;
		lpObj->m_State = 16;
	}
	else
	{
		this->m_Cursed_StoneStatus.m_byStatus = 0;

		lpObj->m_PosNum = this->m_Cursed_StoneStatus.m_wPosNum;
		lpObj->Live = 1;
		lpObj->DieRegen = 0;
		lpObj->m_State = 1;
	}

	this->Send_ITL_StoneInfo(0, this->m_Cursed_StoneStatus.m_wType,
							 this->m_Cursed_StoneStatus.m_byStatus,
							 this->m_Cursed_StoneStatus.m_nIndex,
							 this->m_Cursed_StoneStatus.byMapTagIndex);

	g_Log.Add("[ ITL ][RegenCursedStoneStatus] Create NPC Status Map:%d, Round:%d,RegenStatus:%d, X:%d,Y:%d",
			  this->m_nTempleNumber + 1, btRound, this->m_Cursed_StoneStatus.m_byStatus, lpObj->X, lpObj->Y);

	this->m_StatusRegenTime = -1; // dump 1404CAECA
	this->m_StatusRegenTime = -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CAEE0: retain original intervals and branches with QWORD monotonic tick producers/consumers.
void CIllusionTempleLeagueProcess::SetStatusRegenTime()
{
	this->m_StatusRegenTime = GetTickCount64() + 5000;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CAF10: same stone registration with a valid allocated object and bounded occupied slot0..9.
void CIllusionTempleLeagueProcess::AddITLOccupiedStonePos(WORD wNpcType, int index, int Count, BYTE byMapTagIndex)
{
	if(Count < 0 || Count >= 10 || ObjectMaxRange(index) == FALSE)
	{
		return;
	}
	LPOBJ lpStone = &gObj[index];
	if(wNpcType < 659 || wNpcType > 668)
	{
		return;
	}

	if(this->m_Occupied_StoneStatus[Count].m_nIndex == -1)
	{
		this->m_Occupied_StoneStatus[Count].m_nIndex = index;
		this->m_Occupied_StoneStatus[Count].m_wType = wNpcType;
		this->m_Occupied_StoneStatus[Count].m_wPosNum = Count;
		this->m_Occupied_StoneStatus[Count].m_byStatus = -1;
		this->m_Occupied_StoneStatus[Count].byMapTagIndex = byMapTagIndex;

		g_Log.Add("[ ITL ] (%d) [AddITLOccupiedStonePos] ArrayNum :[%d], wNpcType:[%d], index:[%d]",
				  this->m_nTempleNumber + 1, Count, wNpcType, index); // dump 1404CAF62
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CAFE0: same stone registration with a valid allocated object and bounded occupied slot0..9.
void CIllusionTempleLeagueProcess::AddITLCursedStonePos(WORD wNpcType, int index, BYTE byMapTagIndex)
{
	if(ObjectMaxRange(index) == FALSE)
	{
		return;
	}
	LPOBJ lpStone = &gObj[index];
	if(wNpcType != 658)
	{
		return;
	}

	this->m_Cursed_StoneStatus.m_wType = wNpcType;
	this->m_Cursed_StoneStatus.m_nIndex = index;
	this->m_Cursed_StoneStatus.m_wPosNum = 0;
	this->m_Cursed_StoneStatus.m_byStatus = 0;
	this->m_Cursed_StoneStatus.byMapTagIndex = byMapTagIndex;
	g_Log.Add("[ ITL ] (%d) [AddITLCursedStonePos] NpcType:[%d], index :[%d] ", this->m_nTempleNumber + 1, wNpcType, index);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB040: original eleven stone positions; only loaded records and one allocated-object binding, restoring the SDK position slot after monster initialization.
void CIllusionTempleLeagueProcess::SetNpc()
{
	int nOccCount = 0;

	for(int i = 0; i < this->m_byNpcCount && i < 11; i++)
	{
		int result = gObjAddMonster(this->m_ITLNpcInfo[i].byMapNumber);

		if(result >= 0)
		{
			LPOBJ lpNpc = &gObj[result];
			lpNpc->m_PosNum = i;
			lpNpc->X = this->m_ITLNpcInfo[i].byX;
			lpNpc->Y = this->m_ITLNpcInfo[i].byY;
			lpNpc->MapNumber = this->m_ITLNpcInfo[i].byMapNumber;
			lpNpc->TX = lpNpc->X;
			lpNpc->TY = lpNpc->Y;
			lpNpc->m_OldX = lpNpc->X;
			lpNpc->m_OldY = lpNpc->Y;
			lpNpc->Dir = this->m_ITLNpcInfo[i].byDir;
			lpNpc->StartX = lpNpc->X;
			lpNpc->StartY = lpNpc->Y;
			gObjSetMonster(result, this->m_ITLNpcInfo[i].wNpcType);
			lpNpc->m_PosNum = i;

			if(this->m_ITLNpcInfo[i].wNpcType == 658)
			{
				this->AddITLCursedStonePos(this->m_ITLNpcInfo[i].wNpcType, result, this->m_ITLNpcInfo[i].byMapTagIndex);
			}

			else if(this->m_ITLNpcInfo[i].wNpcType >= 659 && this->m_ITLNpcInfo[i].wNpcType <= 668)
			{
				this->AddITLOccupiedStonePos(this->m_ITLNpcInfo[i].wNpcType, result, nOccCount, this->m_ITLNpcInfo[i].byMapTagIndex);
				nOccCount++;
			}

			// S22 IGC.GameServer_R_dump.exe sub_1404CB040 (1404CB191): log per spawned NPC
			g_Log.Add("[ ITL ] (%d) SetNpc Name:[%s] , Map:[%d] , X:[%d] , Y:[%d]", this->m_nTempleNumber + 1, lpNpc->Name, lpNpc->MapNumber, lpNpc->X, lpNpc->Y);
		}
	}

	this->m_bIsSetNpc = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB390: original stone modes; do not dereference a missing/recycled stone index.
void CIllusionTempleLeagueProcess::RegenOccupiedStoneStatus()
{
	for(int i = 0; i < 10; i++)
	{
		if(this->m_Occupied_StoneStatus[i].m_nIndex != -1)
		{
			LPOBJ lpObj = this->GetStone(&this->m_Occupied_StoneStatus[i]);
			if(lpObj == NULL)
			{
				continue;
			}

			lpObj->m_PosNum = this->m_Occupied_StoneStatus[i].m_wPosNum;
			lpObj->Live = TRUE;
			lpObj->DieRegen = FALSE;
			lpObj->m_State = 1;

			if(this->m_Occupied_StoneStatus[i].m_byStatus == 10 ||
			   this->m_Occupied_StoneStatus[i].m_byStatus == 11 ||
			   this->m_Occupied_StoneStatus[i].m_byStatus == 100 ||
			   this->m_Occupied_StoneStatus[i].m_byStatus == 101 ||
			   this->m_Occupied_StoneStatus[i].m_byStatus == 254)
			{
				this->m_Occupied_StoneStatus[i].m_byStatus = -1;
				this->Send_ITL_StoneInfo(0, this->m_Occupied_StoneStatus[i].m_wType,
										 this->m_Occupied_StoneStatus[i].m_byStatus, this->m_Occupied_StoneStatus[i].m_nIndex,
										 this->m_Occupied_StoneStatus[i].byMapTagIndex);

				g_Log.Add("[ ITL ] (%d) [RegenOccupiedStoneStatus] Round [%d] NpcIndex:[%d],Type:[%d] MAKE NEUTRAL", // dump sub_1404CB390
						  this->m_nTempleNumber + 1, this->m_byITLRound, this->m_Occupied_StoneStatus[i].m_nIndex, this->m_Occupied_StoneStatus[i].m_wType);
			}
		}
	}

	this->m_StatusRegenTime = -1;
}

// Existing SDK League notice integration around S22 sub_1404C7050:
// send original notice only to this current room roster. No new native
// entry identity or packet is claimed.
void CIllusionTempleLeagueProcess::SendNoticeMessage(char* lpMsg)
{
	PMSG_NOTICE pNotice{};
	TNotice::MakeNoticeMsg(&pNotice, 0, lpMsg);

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser != NULL && lpUser->Connected == PLAYER_PLAYING)
		{
			if(lpUser->Connected > PLAYER_LOGGED)
			{
				IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pNotice, pNotice.h.size);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB490: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::Send_ITL_StoneInfo(int userindex, WORD wNpcType, BYTE byState, int NpcIndex, BYTE byMapTagIndex)
{
	PMSG_ITL_STONEINFO pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x6C, sizeof(pMsg));

	pMsg.byMapTagIndex = byMapTagIndex;
	pMsg.wOccupiedStoneType = wNpcType;
	pMsg.byOccupiedStoneState = byState;
	pMsg.nNpcIndex = NpcIndex;

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_nIndex != -1)
		{
			if(ITL_MAP_RANGE(lpUser->MapNumber))
			{
				IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pMsg, pMsg.h.size);
				g_Log.Add("[ ITL ][Send_ITL_StoneInfo] userindex:%d, npcType:%d, npcstate:%d ,npcindex:%d,MAPTAG:%d",
						  this->m_UserData[i].m_nIndex, wNpcType, byState, NpcIndex, byMapTagIndex);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB550: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::Send_ITL_PlayState(BYTE btTeam)
{
	if(this->m_nRemainTimeMsec < 0)
	{
		this->m_nRemainTimeMsec = 0;
	}

	PMSG_ITL_PLAY_STATE pMsg{};

	BYTE byAllied, byIllusion;
	this->GetOccupiedStoneCount(byAllied, byIllusion);

	pMsg.wRemainSec = this->m_nRemainTimeMsec / 1000;
	pMsg.byAlliedPoint = byAllied;
	pMsg.btIllusionPoint = byIllusion;
	pMsg.btMyTeam = btTeam;
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x62, sizeof(pMsg));

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
		{
			if(this->m_UserData[i].m_btTeam == btTeam)
			{
				IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pMsg, pMsg.h.size);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB660: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::SendIllusionTempleLeagueState(BYTE btTempleState, int nIndex)
{
	PMSG_ITL_STATE pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x60, sizeof(pMsg));

	pMsg.btTempleNumber = this->m_nTempleNumber;
	pMsg.btITLState = btTempleState;

	if(nIndex == -1)
	{
		for(int i = 0; i < 10; i++)
		{
			LPOBJ lpUser = this->GetUser(i);
			if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
			{
				continue;
			}

			if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
			{
				IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pMsg, pMsg.h.size);
			}
		}
	}

	else
	{
		if(ObjectMaxRange(nIndex) != FALSE)
		{
			LPOBJ lpUser = &gObj[nIndex];
			if(this->GetUser(lpUser->m_nITLIndex, true) == lpUser && lpUser->Connected == PLAYER_PLAYING)
			{
				IOCP.DataSend(nIndex, (LPBYTE)&pMsg, pMsg.h.size);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB710: original operation/values with one validated user role and bounded participant/storage access. Failed relic drops retain their item association.
BYTE CIllusionTempleLeagueProcess::GetUserTeam(int nIndex)
{
	if(!ObjectMaxRange(nIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return -1;
	}
	LPOBJ lpUser = &gObj[nIndex];
	if(lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL || this->GetUser(lpUser->m_nITLIndex, true) != lpUser)
	{
		return 0xFF;
	}

	if(lpUser->m_nITLIndex == -1 || this->m_UserData[lpUser->m_nITLIndex].m_nIndex != nIndex)
	{
		return -1;
	}

	if(lpUser->Connected < PLAYER_PLAYING)
	{
		return -1;
	}

	return this->m_UserData[lpUser->m_nITLIndex].m_btTeam;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB790: original operation/values with one validated user role and bounded participant/storage access. Failed relic drops retain their item association.
void CIllusionTempleLeagueProcess::IncUserKillCount(int nIndex)
{
	if(!ObjectMaxRange(nIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}
	LPOBJ lpUser = &gObj[nIndex];
	if(lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL || this->GetUser(lpUser->m_nITLIndex, true) != lpUser)
	{
		return;
	}

	if(lpUser->m_nITLIndex == -1 || this->m_UserData[lpUser->m_nITLIndex].m_nIndex != nIndex)
	{
		return;
	}

	if(lpUser->Connected < PLAYER_PLAYING)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITLIndex].m_btUserKillCount >= 255)
	{
		return;
	}

	g_Log.Add("[ ITL ][UserKill] map:%d, ACC:%s, NAME:%s ,KillCnt:%d -> %d",
			  this->m_nTempleNumber + 1, lpUser->AccountID, lpUser->Name,
			  this->m_UserData[lpUser->m_nITLIndex].m_btUserKillCount, this->m_UserData[lpUser->m_nITLIndex].m_btUserKillCount + 1);

	this->m_UserData[lpUser->m_nITLIndex].m_btUserKillCount++;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CB880: same original dispatch and four League skills; reuse the one validated caster for every read/log.
void CIllusionTempleLeagueProcess::ITL_UseSkill(int nIndex, WORD wSkillNumber, int nTargetIndex, BYTE btDis)
{
	if(!ObjectMaxRange(nIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	if(!ObjectMaxRange(nTargetIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[nIndex];
	LPOBJ lpTargetObj = &gObj[nTargetIndex];
	if(this->GetUser(lpObj->m_nITLIndex) != lpObj || this->GetUser(lpTargetObj->m_nITLIndex) != lpTargetObj)
	{
		return;
	}

	if(this->GetIllusionTempleLeagueState() != 2)
	{
		g_Log.Add("Process ITL_UseSkill Error #1 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	if(lpObj->Connected < PLAYER_PLAYING || lpTargetObj->Connected < PLAYER_PLAYING)
	{
		g_Log.Add("Process ITL_UseSkill Error #2 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	if(lpObj->MapNumber != lpTargetObj->MapNumber)
	{
		g_Log.Add("Process ITL_UseSkill Error #3 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	if(lpObj->m_nITLIndex == -1 || lpTargetObj->m_nITLIndex == -1)
	{
		g_Log.Add("Process ITL_UseSkill Error #4 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	int ret;

	switch(wSkillNumber)
	{
	case 618:
		ret = this->UseSkillProdection(lpObj);
		break;
	case 619:
		ret = this->UseSkillRestraint(lpObj, lpTargetObj);
		break;
	case 620:
		ret = this->UseSkillTeleport(lpObj);
		break;
	case 621:
		ret = this->UseSkillShieldBurn(lpObj, lpTargetObj);
		break;
	default:
		ret = 0;
		break;
	}

	if(ret == TRUE)
	{
		g_Log.Add("[ ITL ] (%d) Use Skill (%d), (%s)(%s), (%d)",
				  this->m_nTempleNumber + 1, wSkillNumber, lpObj->AccountID, lpObj->Name, -1);
	}

	if(wSkillNumber != 620)
	{
		if(ret == TRUE)
		{
			this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, TRUE);
		}

		else
		{
			g_Log.Add("Process ITL_UseSkill Error #5 iIndex :%d Name:%s", nIndex, lpObj->Name);
		}
	}

	if(ret == FALSE)
	{
		g_Log.Add("Process ITL_UseSkill Error #6 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, FALSE);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CBB90: original618..621 operation and duration cleanup, with participant bounds before skill counters.
void CIllusionTempleLeagueProcess::ITLSkillProc(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITLIndex) != lpObj)
	{
		return;
	}
	if(this->m_UserData[lpObj->m_nITLIndex].m_nIndex != lpObj->m_Index)
	{
		return;
	}

	if(this->m_UserData[lpObj->m_nITLIndex].m_dwSkillProdectionTime != 0)
	{
		this->m_UserData[lpObj->m_nITLIndex].m_dwSkillProdectionTime--;

		if(this->m_UserData[lpObj->m_nITLIndex].m_dwSkillProdectionTime == 0)
		{
			this->m_UserData[lpObj->m_nITLIndex].m_dwSkillProdectionTime = 0;
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_TEMPLE_PROTECTION);
			this->Send_ITL_SkillEnd(lpObj, 618);
		}
	}

	if(this->m_UserData[lpObj->m_nITLIndex].m_dwSkillRestraintTime != 0)
	{
		this->m_UserData[lpObj->m_nITLIndex].m_dwSkillRestraintTime--;

		if(this->m_UserData[lpObj->m_nITLIndex].m_dwSkillRestraintTime == 0)
		{
			this->m_UserData[lpObj->m_nITLIndex].m_dwSkillRestraintTime = 0;
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_RESTRICTION);
			this->Send_ITL_SkillEnd(lpObj, 619);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CBC60: original payload values with deterministic initialized packet bytes.
void CIllusionTempleLeagueProcess::Send_ITL_SkillEnd(OBJECTSTRUCT* lpObj, WORD wSkillNumber)
{
	PMSG_ITL_SKILL_END pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x63, sizeof(pMsg));

	pMsg.MagicNumberH = HIBYTE(wSkillNumber);
	pMsg.MagicNumberL = LOBYTE(wSkillNumber);
	pMsg.wObjIndex = lpObj->m_Index;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CBCD0: original618..621 operation and duration cleanup, with participant bounds before skill counters.
int CIllusionTempleLeagueProcess::UseSkillProdection(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITLIndex) != lpObj)
	{
		return FALSE;
	}
	this->m_UserData[lpObj->m_nITLIndex].m_dwSkillProdectionTime = 10;
	gObjAddBuffEffect(lpObj, BUFFTYPE_TEMPLE_PROTECTION, 0, 0, 0, 0, -10);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CBD30: nativeCBD8D passes targetRBX to buff65 andCBD90 stores caster index. SDK applied the buff to the caster despite counting/cleaning it on the target; restore both original arguments.
int CIllusionTempleLeagueProcess::UseSkillRestraint(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITLIndex) != lpObj || lpTargetObj == NULL || this->GetUser(lpTargetObj->m_nITLIndex) != lpTargetObj)
	{
		return FALSE;
	}
	if(gCheckSkillDistance(lpObj->m_Index, lpTargetObj->m_Index, 619) == FALSE)
	{
		return FALSE;
	}

	this->m_UserData[lpTargetObj->m_nITLIndex].m_dwSkillRestraintTime = 10;
	lpTargetObj->lpAttackObj = lpObj;
	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_RESTRICTION, 0, 0, 0, 0, -10, lpObj->m_Index);
	lpTargetObj->PathCount = 0;
	lpTargetObj->PathStartEnd = 0;
	gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CBDF0: original random carrier and fifty teleport attempts; exclude stale/nonparticipant carrier indices.
int CIllusionTempleLeagueProcess::UseSkillTeleport(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITLIndex) != lpObj)
	{
		return FALSE;
	}
	if(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) == TRUE)
	{
		g_Log.Add("UseSkillTeleport Error #1 iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 620, 0);

		return FALSE;
	}

	if(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) == TRUE)
	{
		g_Log.Add("UseSkillTeleport Error #2 iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 620, 0);

		return FALSE;
	}

	int tmpRelicsUserIndex = -1;
	int RelicsHaveUserCount = 0;

	for(int i = 0; i < 10; i++)
	{
		if(this->GetUser(i) != NULL && this->m_UserData[i].m_nRelicsInvenPos > 0)
		{
			RelicsHaveUserCount++;
		}
	}

	if(RelicsHaveUserCount > 0)
	{
		int nRand = rand() % RelicsHaveUserCount;

		if(nRand < 10)
		{
			int nRealCount = 0;

			for(int j = 0; j < 10; j++)
			{
				if(this->GetUser(j) != NULL && this->m_UserData[j].m_nRelicsInvenPos > 0)
				{
					if(nRealCount == nRand)
					{
						tmpRelicsUserIndex = this->m_UserData[j].m_nIndex;
					}

					nRealCount++;
				}
			}
		}
	}

	if(tmpRelicsUserIndex == -1)
	{
		g_Log.Add("UseSkillTeleport Error #3 iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 620, 0);

		return FALSE;
	}

	if(tmpRelicsUserIndex == lpObj->m_Index)
	{
		g_Log.Add("UseSkillTeleport Error #4 iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 620, 0);

		return FALSE;
	}

	LPOBJ lpCarrier = this->GetUser(this->FindITLUser(tmpRelicsUserIndex));
	if(lpCarrier == NULL)
	{
		return FALSE;
	}
	this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 620, TRUE);

	int addx = 0;
	int addy = 0;
	int count = 50;
	BOOL Find = FALSE;

	while(count-- != 0)
	{
		addx = lpCarrier->X + rand() % 3 - 1;
		addy = lpCarrier->Y + rand() % 3 - 1;

		if(gObjCheckTeleportArea(lpObj->m_Index, addx, addy))
		{
			Find = TRUE;
			break;
		}
	}

	if(Find == FALSE)
	{
		addx = lpCarrier->X;
		addy = lpCarrier->Y;
	}

	gObjTeleportMagicUse(lpObj->m_Index, addx, addy);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CC160: original618..621 operation and duration cleanup, with participant bounds before skill counters.
int CIllusionTempleLeagueProcess::UseSkillShieldBurn(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITLIndex) != lpObj || lpTargetObj == NULL || this->GetUser(lpTargetObj->m_nITLIndex) != lpTargetObj)
	{
		return FALSE;
	}
	if(gCheckSkillDistance(lpObj->m_Index, lpTargetObj->m_Index, 621) == FALSE)
	{
		return FALSE;
	}

	lpTargetObj->lpAttackObj = lpObj;

	if(lpTargetObj->iShield <= 1)
	{
		GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
		return TRUE;
	}

	int nShieldDamage = lpTargetObj->iShield / 2;

	lpTargetObj->iShield = nShieldDamage;

	GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, nShieldDamage);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CC1E0: same BF67 result/viewport fanout; initialize padding and bind the validated caster once.
void CIllusionTempleLeagueProcess::SendUseSkillResult(int nIndex, int nTargetIndex, WORD wSkillNumber, BYTE btResult)
{
	if(ObjectMaxRange(nIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpCaster = &gObj[nIndex];
	PMSG_ITL_USE_MAGIC_RESULT pResult{};
	PHeadSubSetB((LPBYTE)&pResult, 0xBF, 0x67, sizeof(pResult));

	pResult.btResult = btResult;
	pResult.MagicNumberH = HIBYTE(wSkillNumber);
	pResult.MagicNumberL = LOBYTE(wSkillNumber);
	pResult.wSourceObjIndex = nIndex;
	pResult.wTargetObjIndex = nTargetIndex;

	IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);

	if(btResult == TRUE)
	{
		GSProtocol.MsgSendV2(lpCaster, (LPBYTE)&pResult, pResult.h.size);
	}

	g_Log.Add("[ ITL ] SendUseSkillResult Success:[%d], Index:[%d], Target:[%d], Skill:[%d] ",
			  btResult, nIndex, nTargetIndex, wSkillNumber);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CC2C0: original618..621 operation and duration cleanup, with participant bounds before skill counters.
void CIllusionTempleLeagueProcess::ITLUserDie(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITLIndex) != lpObj)
	{
		return;
	}
	if(lpObj->m_nITLIndex == -1)
	{
		return;
	}

	if(this->m_UserData[lpObj->m_nITLIndex].m_nIndex != lpObj->m_Index)
	{
		return;
	}

	this->DropRelicsItem(lpObj->m_Index, 1);

	if(this->m_UserData[lpObj->m_nITLIndex].m_dwSkillProdectionTime != 0)
	{
		this->m_UserData[lpObj->m_nITLIndex].m_dwSkillProdectionTime = 0;
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_TEMPLE_PROTECTION);
		this->Send_ITL_SkillEnd(lpObj, 618);
	}

	if(this->m_UserData[lpObj->m_nITLIndex].m_dwSkillRestraintTime != 0)
	{
		this->m_UserData[lpObj->m_nITLIndex].m_dwSkillRestraintTime = 0;
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_RESTRICTION);
		this->Send_ITL_SkillEnd(lpObj, 619);
	}
}

void CIllusionTempleLeagueProcess::GetOccupiedStoneCount(BYTE &byAllied, BYTE &byIllusion)
{
	byAllied = 0;
	byIllusion = 0;

	for (int i = 0; i < 10; i++)
	{
		if (this->m_Occupied_StoneStatus[i].m_byStatus == 0)
		{
			byAllied++;
		}

		else if (this->m_Occupied_StoneStatus[i].m_byStatus == 1)
		{
			byIllusion++;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CC460: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::CalCursetTempleResult()
{
	this->CheckUsersOnConnect();

	int nAlliedExp = 0;
	int nIllusionExp = 0;
	BYTE byWinnerGuildIndex = -1;
	BYTE byLoseGuildIndex = -1;
	BYTE byWinGuildOccupiedCount = 0;
	BYTE byLoseGuildOccupiedCount = 0;
	BYTE byAlliedCnt = this->m_byAlliedTeamPoint;
	BYTE byIllusionCnt = this->m_byIllusionTeamPoint;

	if(byAlliedCnt <= byIllusionCnt)
	{
		if(byAlliedCnt >= byIllusionCnt)
		{
			if(byAlliedCnt == byIllusionCnt)
			{
				BYTE byAlliedTeamKillSum = 0;
				BYTE byIllusionTeamKillSum = 0;

				this->CalcKillCountByTeam(byAlliedTeamKillSum, byIllusionTeamKillSum);

				if(byAlliedTeamKillSum <= byIllusionTeamKillSum)
				{
					if(byAlliedTeamKillSum >= byIllusionTeamKillSum)
					{
						int nAlliedLevelSum = 0;
						int nIllusionLevelSum = 0;

						for(int i = 0; i < 10; i++)
						{
							LPOBJ lpUser = this->GetUser(i);
							if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
							{
								continue;
							}

							if(this->m_UserData[i].m_btTeam == 0)
							{
								nAlliedLevelSum += (lpUser->Level + lpUser->m_PlayerData->MasterLevel);
							}

							else if(this->m_UserData[i].m_btTeam == 1)
							{
								nIllusionLevelSum += (lpUser->Level + lpUser->m_PlayerData->MasterLevel);
							}
						}

						if(nAlliedLevelSum <= nIllusionLevelSum)
						{
							if(nAlliedLevelSum < nIllusionLevelSum)
							{
								this->m_btWinTeam = 0;
								this->m_btLoseTeam = 1;
								byWinGuildOccupiedCount = byAlliedCnt;
								byLoseGuildOccupiedCount = byIllusionCnt;
								byWinnerGuildIndex = 0;
								byLoseGuildIndex = 1;
							}
						}

						else
						{
							this->m_btWinTeam = 1;
							this->m_btLoseTeam = 0;
							byWinGuildOccupiedCount = byIllusionCnt;
							byLoseGuildOccupiedCount = byAlliedCnt;
							byWinnerGuildIndex = 1;
							byLoseGuildIndex = 0;
						}
					}

					else
					{
						this->m_btWinTeam = 1;
						this->m_btLoseTeam = 0;
						byWinGuildOccupiedCount = byIllusionCnt;
						byLoseGuildOccupiedCount = byAlliedCnt;
						byWinnerGuildIndex = 1;
						byLoseGuildIndex = 0;
					}
				}

				else
				{
					this->m_btWinTeam = 0;
					this->m_btLoseTeam = 1;
					byWinGuildOccupiedCount = byAlliedCnt;
					byLoseGuildOccupiedCount = byIllusionCnt;
					byWinnerGuildIndex = 0;
					byLoseGuildIndex = 1;
				}
			}
		}

		else
		{
			this->m_btWinTeam = 1;
			this->m_btLoseTeam = 0;
			byWinGuildOccupiedCount = byIllusionCnt;
			byLoseGuildOccupiedCount = byAlliedCnt;
			byWinnerGuildIndex = 1;
			byLoseGuildIndex = 0;
		}
	}

	else
	{
		this->m_btWinTeam = 0;
		this->m_btLoseTeam = 1;
		byWinGuildOccupiedCount = byAlliedCnt;
		byLoseGuildOccupiedCount = byIllusionCnt;
		byWinnerGuildIndex = 0;
		byLoseGuildIndex = 1;
	}

	if(byWinnerGuildIndex != 255 && byLoseGuildIndex != 255)
	{
		EnterCriticalSection(&this->m_criGuildData);
		this->m_GuildDataSave[byWinnerGuildIndex].byWin = TRUE;
		this->m_GuildDataSave[byWinnerGuildIndex].byLose = FALSE;
		this->m_GuildDataSave[byWinnerGuildIndex].byOccupiedCount = byWinGuildOccupiedCount;
		this->m_GuildDataSave[byLoseGuildIndex].byWin = FALSE;
		this->m_GuildDataSave[byLoseGuildIndex].byLose = TRUE;
		this->m_GuildDataSave[byLoseGuildIndex].byOccupiedCount = byLoseGuildOccupiedCount;
		LeaveCriticalSection(&this->m_criGuildData);

		g_Log.Add("[ ITL ] (%d) Result (WinTeam: %d)(Score:[%d][%d])", this->m_nTempleNumber + 1, this->m_btWinTeam, byAlliedCnt, byIllusionCnt);
	}

	else
	{
		g_Log.Add("[ ITL ] (%d) Result (Team: %d)(Score:[%d][%d]) byWinnerGuildIndex :%d,byLoseGuildIndex : %d ", this->m_nTempleNumber + 1, this->m_btWinTeam, byAlliedCnt, byIllusionCnt, byWinnerGuildIndex, byLoseGuildIndex);
		this->m_bNobodyWinLose = true;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CCA30: original operation/values with one validated user role and bounded participant/storage access. Failed relic drops retain their item association.
void CIllusionTempleLeagueProcess::DropChaosGem(int nIndex)
{
	if(!ObjectMaxRange(nIndex))
	{
		return;
	}
	LPOBJ lpUser = &gObj[nIndex];
	if(lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL || this->GetUser(lpUser->m_nITLIndex, true) != lpUser)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITLIndex].m_nIndex != nIndex)
	{
		return;
	}

	if(this->GetIllusionTempleLeagueState() != 3)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITLIndex].m_btTeam == 0xFF)
	{
		return;
	}

	if(this->m_btWinTeam == 0xFF)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITLIndex].m_btTeam != this->m_btWinTeam)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITLIndex].m_bReward == true)
	{
		return;
	}

	this->m_UserData[lpUser->m_nITLIndex].m_bReward = true;
	ItemSerialCreateSend(nIndex, lpUser->MapNumber, lpUser->X, lpUser->Y, ItemGetNumberMake(12, 30), 0, 0, 0, 0, 0, nIndex, 0, 0, 0, 0, 0);

	g_Log.Add("[ ITL ] (%d) [DropChaosGem] [ItemSerialCreateSend] Index:[%d],Name:[%s],Acc:[%s]", this->m_nTempleNumber + 1, nIndex, lpUser->Name, lpUser->AccountID);
}

// the notices go to every server of the group through the DataServer (dump Proc_ITLState_None -> 1404C4F00)
void CIllusionTempleLeagueProcess::SendAllUserAnyMsg(char *lpMsg)
{
	PMSG_NOTICE pNotice;
	TNotice::MakeNoticeMsg(&pNotice, 0, lpMsg);

	g_IllusionTempleLeagueEvent.GD_ITL_Relay((LPBYTE)&pNotice, ITL_RELAY_PACKET);
}
int CIllusionTempleLeagueProcess::GetRealRemainTimeMin()
{
	if (this->GetIllusionTempleLeagueState() != 0)
	{
		return 0;
	}

	return this->m_nRemainTimeMin;
}

BOOL CIllusionTempleLeagueProcess::CheckSkillProdection(int iIllusionTempleIndex)
{
	if (iIllusionTempleIndex < 0 || iIllusionTempleIndex > 9)
	{
		return FALSE;
	}

	if (this->m_UserData[iIllusionTempleIndex].m_nIndex != -1 && this->m_UserData[iIllusionTempleIndex].m_dwSkillProdectionTime != 0)
	{
		return TRUE;
	}

	else
	{
		return FALSE;
	}
}

BOOL CIllusionTempleLeagueProcess::CheckSkillRestraint(int iIllusionTempleIndex)
{
	if (iIllusionTempleIndex < 0 || iIllusionTempleIndex > 9)
	{
		return FALSE;
	}

	if (this->m_UserData[iIllusionTempleIndex].m_nIndex != -1 && this->m_UserData[iIllusionTempleIndex].m_dwSkillRestraintTime != 0)
	{
		return TRUE;
	}

	else
	{
		return FALSE;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CCBA0: same result/user/guild points and count increment once per match. Initialize draw winnerFF (nativeCCC47 reads uninitialized byte), publish actual serialized row count and skip empty guilds.
void CIllusionTempleLeagueProcess::SendITLResult()
{
	if(this->m_bSendResult == true)
	{
		return;
	}
	this->m_bSendResult = true;
	PMSG_ITL_USER_ADD_EXP pAddExpMsg{};
	PMSG_ITL_RESULT pMsg{};

	char SendByte[256]{};
	int nOffset = 0;

	pMsg.btUserCount = 0;
	pMsg.byWin = 0xFF;

	for(int i = 0; i < 2; i++)
	{
		if(this->m_GuildDataSave[i].byTeamIndex == 0)
		{
			memcpy(pMsg.szAlliedGuildName, this->m_GuildDataSave[i].szGName, MAX_GUILD_LEN + 1);
			gParty.ClearPartyAuthITL(this->m_GuildDataSave[i].nPartyNo);
		}

		else if(this->m_GuildDataSave[i].byTeamIndex == 1)
		{
			memcpy(pMsg.szIllusionGuildName, this->m_GuildDataSave[i].szGName, MAX_GUILD_LEN + 1);
			gParty.ClearPartyAuthITL(this->m_GuildDataSave[i].nPartyNo);
		}

		if(this->m_GuildDataSave[i].byWin == TRUE)
		{
			pMsg.byWin = this->m_GuildDataSave[i].byTeamIndex;
		}
	}

	BYTE byWIN_TEAM_INDEX = pMsg.byWin;
	nOffset += sizeof(pMsg);

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
		{
			memcpy(pAddExpMsg.GameID, lpUser->Name, MAX_ACCOUNT_LEN);
			pAddExpMsg.btMapNumber = this->m_nTempleNumber + 98;
			pAddExpMsg.btTeam = this->m_UserData[i].m_btTeam;
			pAddExpMsg.btClass = lpUser->Class;
			pAddExpMsg.btUserKillCount = this->m_UserData[i].m_btUserKillCount;

			memcpy(&SendByte[nOffset], &pAddExpMsg, sizeof(pAddExpMsg));
			nOffset += sizeof(pAddExpMsg);
			pMsg.btUserCount++;

			g_Log.Add("[ ITL ] (%d) ITL Result  (Account:%s, Name:%s, G.name:%s , Team:%d, Class:%d, UserKillCount:%d,InvalidationCount:%d,OccupiedCount:%d)",
					  this->m_nTempleNumber, lpUser->AccountID, lpUser->Name, lpUser->m_PlayerData->GuildName,
					  this->m_UserData[i].m_btTeam, lpUser->m_PlayerData->DbClass, this->m_UserData[i].m_btUserKillCount, this->m_UserData[i].m_byInvalidationCount,
					  this->m_UserData[i].m_byOccupiedCount);

			BYTE byWinTeam = byWIN_TEAM_INDEX == this->m_UserData[i].m_btTeam;

			if(g_IllusionTempleLeagueEvent.m_nITL_TYPE == 1)
			{
				lpUser->m_byEnterITLUserCount++;
			}

			this->GDSaveITLUserPoint(this->m_UserData[i].m_nIndex, lpUser->Name, lpUser->m_PlayerData->GuildName,
									 this->m_UserData[i].m_byOccupiedCount, this->m_UserData[i].m_btUserKillCount, this->m_UserData[i].m_byInvalidationCount,
									 g_IllusionTempleLeagueEvent.m_nITL_TYPE, 1, byWinTeam);
		}
	}

	if(this->m_bNobodyWinLose == false)
	{
		for(int i = 0; i < 2; i++)
		{
			if(this->m_GuildDataSave[i].bDBSave == false && this->m_GuildDataSave[i].nGuild > 0 && this->m_GuildDataSave[i].byTeamIndex < 2 && this->m_GuildDataSave[i].szGName[0] != 0)
			{
				this->GDSaveITLGuildPoint(this->m_GuildDataSave[i].szGName, this->m_GuildDataSave[i].byITLType, this->m_GuildDataSave[i].byWin,
										  this->m_GuildDataSave[i].byLose, this->m_GuildDataSave[i].byOccupiedCount, 1);

				EnterCriticalSection(&this->m_criGuildData);
				this->m_GuildDataSave[i].bDBSave = true;
				LeaveCriticalSection(&this->m_criGuildData);
			}
		}
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x64, nOffset);
	memcpy(SendByte, (LPBYTE)&pMsg, sizeof(pMsg));

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_btTeam != 0xFF && this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
		{
			IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)SendByte, pMsg.h.size);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD000: 0xFF for a guild number <= 0 (1404CD00F jg), 1 if the guild is not
// registered in the 2 slots, 2 if it is registered by the same request user, 0 if registered by another user
BYTE CIllusionTempleLeagueProcess::Find_SameGuild(int nGuildIdx, int &nUserIndex)
{
	int i;

	if (nGuildIdx <= 0)
	{
		return -1;
	}

	for (i = 0;; i++)
	{
		if (i >= 2)
		{
			return 1;
		}

		if (this->m_GuildDataSave[i].nGuild > 0 && this->m_GuildDataSave[i].nGuild == nGuildIdx)
		{
			break;
		}
	}

	if (this->m_GuildDataSave[i].nRequestUserIndex == nUserIndex)
	{
		return 2;
	}

	else
	{
		return 0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD080: guild number <= 0 (no guild) -> 0xFF, else the slot (2) holding it -> 0, none -> 0xFE
BYTE CIllusionTempleLeagueProcess::Find_GuildSlot(int nGuildIdx, BYTE &bySlotNum)
{
	if (nGuildIdx <= 0)
	{
		return -1;
	}

	for (int i = 0; i < 2; i++)
	{
		if (this->m_GuildDataSave[i].nGuild == nGuildIdx)
		{
			bySlotNum = i;
			return 0;
		}
	}

	return -2;
}

// Local SDK slot boundary around S22 sub_1404CD0D0/sub_1404CD1E0:
// only the two guild slots can be inspected before registration.
BYTE CIllusionTempleLeagueProcess::IsEmptySlot(BYTE bySlotNum)
{
	if(bySlotNum >= 2)
	{
		return 0xFE;
	}
	if(this->m_GuildDataSave[bySlotNum].nGuild != -1)
	{
		return -2;
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD0D0: guild number <= 0 -> 0xFF; first of the 2 slots whose guild is <= 0 -> slot, 0; else 0xFE
BYTE CIllusionTempleLeagueProcess::Find_EmptyGuildSlot(int nGuildNum, BYTE &byEmptySlot)
{
	if (nGuildNum <= 0)
	{
		return -1;
	}

	for (int i = 0; i < 2; i++)
	{
		if (this->m_GuildDataSave[i].nGuild <= 0)
		{
			byEmptySlot = i;
			return 0;
		}
	}

	return -2;
}

BYTE CIllusionTempleLeagueProcess::DeleteGuild(int nGuildIdx)
{
	for (int i = 0; i < 2; i++)
	{
		if (this->m_GuildDataSave[i].nGuild == nGuildIdx)
		{
			EnterCriticalSection(&this->m_criGuildData);

			this->m_GuildDataSave[i].bEntered = false;
			this->m_GuildDataSave[i].bRequest = false;
			this->m_GuildDataSave[i].byITLType = 0;
			this->m_GuildDataSave[i].nGuild = -1;
			this->m_GuildDataSave[i].nPartyNo = -1;
			memset(this->m_GuildDataSave[i].szGName, 0, MAX_GUILD_LEN + 1);
			this->m_GuildDataSave[i].bDBSave = false;
			this->m_GuildDataSave[i].byTeamIndex = -1;

			LeaveCriticalSection(&this->m_criGuildData);

			return 0;
		}
	}

	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD1E0: original0 success return (4CD2CE xor al,al) and exclusive two-slot table; do not return an indeterminate value after successful registration.
BYTE CIllusionTempleLeagueProcess::SetGuild(int nGuildIndex, BYTE bySlotOrder, BYTE byITLType, int nPartyIdx, int nUserIndex)
{
	if(nGuildIndex <= 0)
	{
		return -1;
	}

	_GUILD_INFO_STRUCT* lpG = Guild.SearchGuild_Number(nGuildIndex);

	if(!lpG)
	{
		return -2;
	}

	if(bySlotOrder >= 2)
	{
		return -3;
	}

	if(this->m_GuildDataSave[bySlotOrder].nGuild != -1)
	{
		return -4;
	}

	EnterCriticalSection(&this->m_criGuildData);

	this->m_GuildDataSave[bySlotOrder].nGuild = nGuildIndex;
	this->m_GuildDataSave[bySlotOrder].bRequest = true;
	this->m_GuildDataSave[bySlotOrder].byITLType = byITLType;
	this->m_GuildDataSave[bySlotOrder].nPartyNo = nPartyIdx;
	this->m_GuildDataSave[bySlotOrder].nRequestUserIndex = nUserIndex;
	memcpy(this->m_GuildDataSave[bySlotOrder].szGName, lpG->Name, MAX_GUILD_LEN + 1);

	LeaveCriticalSection(&this->m_criGuildData);
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD2F0: same paired DS F0 fields and procedure ordering; initialize all wire padding.
void CIllusionTempleLeagueProcess::GDSaveITLGuildPoint(char* GuildName, int Type, BYTE btWin, BYTE btLose, BYTE byOccCnt, BYTE byEnterCnt)
{
	_tagPMSG_REQ_SAVE_ITL_GUILDPOINT pMsg{};

	memcpy(pMsg.GuildName, GuildName, MAX_GUILD_LEN + 1);
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xA1;
	pMsg.byWin = btWin;
	pMsg.byLose = btLose;
	pMsg.nType = Type;
	pMsg.byOccCnt = byOccCnt;
	pMsg.byEnterCnt = byEnterCnt;

	wsDataCli.DataSend((char*)&pMsg, sizeof(pMsg));
	g_Log.Add("[ ITL ] (%d) [GDSaveITLGuildPoint]GName:[%s],Type:[%d],Win:[%d],Lose:[%d],OccCnt:[%d],EnterCnt:[%d]",
			  this->m_nTempleNumber + 1, GuildName, Type, btWin, btLose, byOccCnt, byEnterCnt);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD3D0: same paired DS F0 fields and procedure ordering; initialize all wire padding.
void CIllusionTempleLeagueProcess::GDSaveITLUserPoint(int index, char* UserName, char* GuildName, int nOccupiedCount, int KillPoint, int nInvalidationCount, int nType, int nEnterCount, int nWin)
{
	_tagPMSG_REQ_SAVE_ITL_USERPOINT pMsg{};

	memcpy(pMsg.UserName, UserName, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.GName, GuildName, MAX_GUILD_LEN + 1);

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xA2;
	pMsg.nOccupiedCount = nOccupiedCount;
	pMsg.nKillPoint = KillPoint;
	pMsg.nInvalidationCount = nInvalidationCount;
	pMsg.nType = nType;
	pMsg.nEnterCount = nEnterCount;
	pMsg.nWin = nWin;

	g_Log.Add("[ ITL ] (%d) [GDSaveITLUserPoint] Name:%s, G.Name:%s, OccCnt:%d, KillCnt:%d, InvalidationCnt:%d,Type:%d, EnterCnt:%d, Win:%d",
			  this->m_nTempleNumber + 1, UserName, GuildName, nOccupiedCount, KillPoint, nInvalidationCount, nType, nEnterCount, nWin);

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

BYTE CIllusionTempleLeagueProcess::FindSameNameIndex(char *Name)
{
	for (int i = 0; i < 10; i++)
	{
		if (!strcmp(this->m_EnteredPlayerName[i].PlayerName, Name))
		{
			return i;
		}
	}

	return -1;
}

void CIllusionTempleLeagueProcess::DeleteAllName()
{
	for (int i = 0; i < 10; i++)
	{
		this->m_EnteredPlayerName[i].EnteredIndex = -1;
		memset(this->m_EnteredPlayerName[i].PlayerName, 0, MAX_ACCOUNT_LEN + 1);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD680: preserve original state/team/timing/result order; read only current room participants and initialize complete outgoing packets.
void CIllusionTempleLeagueProcess::MoveToStartPoint_WhenRoundBreak()
{
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if(this->m_UserData[i].m_nIndex != -1 &&
		   lpUser->Connected > PLAYER_LOGGED &&
		   lpUser->MapNumber == this->m_nTempleNumber + 98)
		{
			if(this->m_UserData[i].m_btTeam == 0)
			{
				gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 446);
			}

			else if(this->m_UserData[i].m_btTeam == 1)
			{
				gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 448);
			}

			g_Log.Add("[ ITL ] (%d) [RoundBreak_Move2WaittingRoom]  Round [%d], UserIndex :[%d], Account:[%s] , Name :[%s] ",
					  this->m_nTempleNumber + 1, this->m_byITLRound, this->m_UserData[i].m_nIndex, lpUser->AccountID, lpUser->Name);
		}
	}
}

BYTE CIllusionTempleLeagueProcess::FindGuildInfo(int nGuildIdx, BYTE &byTeam, int &nPartyIndex)
{
	for (int i = 0; i < 2; i++)
	{
		if (this->m_GuildDataSave[i].nGuild == nGuildIdx)
		{
			byTeam = this->m_GuildDataSave[i].byTeamIndex;
			nPartyIndex = this->m_GuildDataSave[i].nPartyNo;
			return i;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CD850: restore native party/guild/team/enter flags, counters and state/NPC notifications missing in SDK (4CD9AE..DAEE). Gate owns map; a failed reentry cancels its local row.
BOOL CIllusionTempleLeagueProcess::ReEnterUserIllusionTempleLeague(int aIndex, BYTE btTempleIndex, int nGuildIdx, int nPartyIdx, int nUserArrayNo, BYTE TeamIdx)
{
	if(ObjectMaxRange(aIndex) == FALSE || btTempleIndex >= 2 || this->m_nTempleNumber != btTempleIndex || nUserArrayNo < 0 || nUserArrayNo >= 10 || TeamIdx >= 2)
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[aIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL || lpUser->m_nITLIndex != -1 || lpUser->PartyNumber != nPartyIdx || lpUser->m_PlayerData->GuildNumber != nGuildIdx)
	{
		return FALSE;
	}
	BYTE btState = this->GetIllusionTempleLeagueState();
	if(btState != ITL_STATE_READY && btState != ITL_STATE_PLAYING && btState != ITL_STATE_ROUNDBREAK)
	{
		return FALSE;
	}
	if(strcmp(this->m_EnteredPlayerName[nUserArrayNo].PlayerName, lpUser->Name) != 0 || this->m_GuildDataSave[TeamIdx].nGuild != nGuildIdx || this->m_GuildDataSave[TeamIdx].nPartyNo != nPartyIdx)
	{
		return FALSE;
	}
	EnterCriticalSection(&this->m_critUserData);
	if(this->m_UserData[nUserArrayNo].m_nIndex != -1)
	{
		LeaveCriticalSection(&this->m_critUserData);
		return FALSE;
	}
	this->ClearUserData(nUserArrayNo);
	this->m_UserData[nUserArrayNo].m_nIndex = aIndex;
	this->m_UserData[nUserArrayNo].m_nPartyIdx = nPartyIdx;
	this->m_UserData[nUserArrayNo].m_nGuildIdx = nGuildIdx;
	this->m_UserData[nUserArrayNo].m_btTeam = TeamIdx;
	this->m_UserData[nUserArrayNo].m_bEnterOk = true;
	lpUser->m_nITLIndex = nUserArrayNo;
	this->m_nUserCount++;
	if(TeamIdx == 0)
	{
		this->m_nAlliedUserCount++;
	}
	else
	{
		this->m_nIllusionUserCount++;
	}
	LeaveCriticalSection(&this->m_critUserData);
	BOOL bMoved = gObjMoveGate(aIndex, btTempleIndex + (TeamIdx == 0 ? 446 : 448));
	if(bMoved == FALSE)
	{
		this->LeaveUserIllusionTempleLeague(aIndex);
		return FALSE;
	}
	lpUser->m_Change = TeamIdx == 0 ? 404 : 405;
	int iRelic = this->SearchRelicsItem(aIndex);
	if(iRelic >= 0 && iRelic < INVENTORY_SIZE && lpUser->pInventory[iRelic].m_Type == ITEMGET(14, 223))
	{
		gObjInventoryDeleteItem(aIndex, iRelic);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, iRelic, 0);
	}
	this->CheckUsersOnConnect();
	this->SendIllusionTempleLeagueState(ITL_STATE_READY, aIndex);
	this->SendIllusionTempleLeagueState(btState, aIndex);
	gObjViewportListProtocolCreate(lpUser);
	g_SendNPCInfo.SendITLNpcCoordinate(aIndex, lpUser->MapNumber);
	for(int i = 0; i < 10; i++)
	{
		__ITL_OBJECT_DATA* lpInfo = &this->m_Occupied_StoneStatus[i];
		if(this->GetStone(lpInfo) != NULL)
		{
			this->Send_ITL_StoneInfo(aIndex, lpInfo->m_wType, lpInfo->m_byStatus, lpInfo->m_nIndex, lpInfo->byMapTagIndex);
		}
	}
	if(this->GetStone(&this->m_Cursed_StoneStatus) != NULL)
	{
		this->Send_ITL_StoneInfo(aIndex, this->m_Cursed_StoneStatus.m_wType, this->m_Cursed_StoneStatus.m_byStatus, this->m_Cursed_StoneStatus.m_nIndex, this->m_Cursed_StoneStatus.byMapTagIndex);
	}
	return TRUE;
}

void CIllusionTempleLeagueProcess::CalcKillCountByTeam(BYTE &byAlliedKillSum, BYTE &byIllusionKillSum)
{
	byAlliedKillSum = 0;
	byIllusionKillSum = 0;

	for (int i = 0; i < 10; i++)
	{
		if (this->m_UserData[i].m_btTeam == 0)
		{
			byAlliedKillSum += this->m_UserData[i].m_btUserKillCount;
		}

		else if (this->m_UserData[i].m_btTeam == 1)
		{
			byIllusionKillSum += this->m_UserData[i].m_btUserKillCount;
		}
	}
}

void CIllusionTempleLeagueProcess::ResetUserFlag_DoingRelicsThing(OBJECTSTRUCT *lpObj)
{
	if (!lpObj)
	{
		return;
	}

	g_Log.Add("[ ITL ][ResetUserFlag_DoingRelicsThing] NAME:%s, StoneState:%d, NPCTYPE:%d, GettingRelics:%d, RegisteringRelics:%d",
		lpObj->Name, lpObj->m_byStoneState, lpObj->m_wITLNpcType, lpObj->m_bGettingRelics, lpObj->m_bRegisteringRelics);

	lpObj->m_byStoneState = 99;
	lpObj->m_wITLNpcType = 0;
	lpObj->m_bGettingRelics = 0;
	lpObj->m_bRegisteringRelics = 0;
	lpObj->m_nITLRelicsTick = 0;

}

void CIllusionTempleLeagueProcess::CancleStoneStateProcess(WORD wNpcType, BYTE byState)
{
	int nNpcIndex = -1;
	BYTE SendState = 99;
	BYTE byMapTagIndex = -1;

	if (wNpcType == 658)
	{
		this->m_Cursed_StoneStatus.m_byStatus = 0;
		nNpcIndex = this->m_Cursed_StoneStatus.m_nIndex;
		SendState = this->m_Cursed_StoneStatus.m_byStatus;
		byMapTagIndex = this->m_Cursed_StoneStatus.byMapTagIndex;
	}

	else if (wNpcType >= 659 && wNpcType <= 668)
	{
		BYTE byGetRelicsCase = byState % 10;
		BYTE CASE = -1;

		if (byState == 10 || byState == 11)
		{
			CASE = 0;
		}

		for (int i = 0; i < 10; i++)
		{
			if (this->m_Occupied_StoneStatus[i].m_wType == wNpcType)
			{
				if (CASE != 0)
				{
					this->m_Occupied_StoneStatus[i].m_byStatus = -1;
					SendState = this->m_Occupied_StoneStatus[i].m_byStatus;
					nNpcIndex = this->m_Occupied_StoneStatus[i].m_nIndex;
					byMapTagIndex = this->m_Occupied_StoneStatus[i].byMapTagIndex;
					break;
				}

				if (byGetRelicsCase == 0 || byGetRelicsCase == 1)
				{
					if (byGetRelicsCase == 0)
					{
						byGetRelicsCase = 1;
					}

					else if (byGetRelicsCase == 1)
					{
						byGetRelicsCase = 0;
					}

					this->m_Occupied_StoneStatus[i].m_byStatus = byGetRelicsCase;
					SendState = this->m_Occupied_StoneStatus[i].m_byStatus;
					nNpcIndex = this->m_Occupied_StoneStatus[i].m_nIndex;
					byMapTagIndex = this->m_Occupied_StoneStatus[i].byMapTagIndex;
					break;
				}
			}
		}
	}

	this->Send_ITL_StoneInfo(0, wNpcType, SendState, nNpcIndex, byMapTagIndex);
}

int CIllusionTempleLeagueProcess::GetRelicsUserIndex(OBJECTSTRUCT *lpObj)
{
	if (!lpObj)
	{
		return -1;
	}

	// dump sub_1404CDEA0 indexes m_UserData with the FindITLUser result without testing it; -1 (not a league user) is
	// answered here instead of reading the entry before the array
	int nUserPos = this->FindITLUser(lpObj->m_Index);

	if (nUserPos == -1 || this->m_UserData[nUserPos].m_nRelicsInvenPos <= 0)
	{
		return -1;
	}

	return lpObj->m_Index;
}

void CIllusionTempleLeagueProcess::ResetTimeVariables()
{
	this->m_nRemainTimeMin = -1;
	this->m_nRemainTimeMsec = -1;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

