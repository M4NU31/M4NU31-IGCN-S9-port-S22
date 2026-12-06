//////////////////////////////////////////////////////////////////////
// IllusionTempleProcess_Renewal.cpp
#include "stdafx.h"
#include "EventMapPoint.h"
#include "IllusionTempleProcess_Renewal.h"
#include "IllusionTempleEvent_Renewal.h"
#include "PartyClass.h"
#include "GensSystem.h"
#include "GameMain.h"
#include "TLog.h"
#include "winutil.h"
#include "SendNPCInfo.h"
#include "user.h"
#include "protocol.h"
#include "BuffEffectSlot.h"
#include "TNotice.h"
#include "DSProtocol.h"
#include "MapServerManager.h"
#include "CashShop.h"
#include "configread.h"

// S22 IGC.GameServer_R_dump.exe sub_1404CDF00: initialize local roster/party counters before use, without reading world objects during construction.
CIllusionTempleProcess_Renewal::CIllusionTempleProcess_Renewal()
{
	this->m_nTempleNumber = -1;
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
	for(int i = 0; i < 2; i++)
	{
		this->m_PartyTeam[i].nPartyIndex = -1;
		this->m_PartyTeam[i].nTeamIndex = -1;
	}
	for(int i = 0; i < 10; i++)
	{
		this->ClearUserData(i);
	}
	this->ResetITRNpcInfo();
	this->m_btIllusionTempleState = 0;
	this->m_bPartyPointCalc = false;
	this->m_iPartyPointSum = 0;
	this->m_iPartyPointCount = 0;
	this->m_byITRRound = 1;
	this->m_bITRRoundStartFail = false;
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
	this->m_nRemainTimeMsec = -1;
	this->ResetITRPosNum();
}

// Local SDK ownership predicate around S22 IGC.GameServer_R_dump.exe
// sub_1404D0650/sub_1404D01E0: validate the slot and its object/map backlink.
LPOBJ CIllusionTempleProcess_Renewal::GetUser(int iSlot)
{
	if(iSlot < 0 || iSlot >= 10 || this->m_nTempleNumber < 0 || this->m_nTempleNumber >= 5)
	{
		return NULL;
	}
	int iUser = this->m_UserData[iSlot].m_nIndex;
	if(ObjectMaxRange(iUser) == FALSE)
	{
		return NULL;
	}
	LPOBJ lpUser = &gObj[iUser];
	if(lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->m_nITR_Index != iSlot || lpUser->MapNumber != MAP_INDEX_ILLUSIONTEMPLE1 + this->m_nTempleNumber)
	{
		return NULL;
	}
	return lpUser;
}

// Local SDK reset integration of S22 IGC.GameServer_R_dump.exe
// sub_1404CF3B0/sub_1404CFC20: close only the still-owned user slots before
// reset/reload. No actor from another map/registration loses its state.
void CIllusionTempleProcess_Renewal::CloseUsers()
{
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL)
		{
			continue;
		}
		if(this->m_UserData[i].m_dwSkillProdectionTime != 0)
		{
			gObjRemoveBuffEffect(lpUser, BUFFTYPE_TEMPLE_PROTECTION);
		}
		if(this->m_UserData[i].m_dwSkillRestraintTime != 0)
		{
			gObjRemoveBuffEffect(lpUser, BUFFTYPE_RESTRICTION);
		}
		int iRelic = this->m_UserData[i].m_nRelicsInvenPos;
		if(lpUser->pInventory != NULL && iRelic > 0 && iRelic < INVENTORY_SIZE && lpUser->pInventory[iRelic].m_Type == ITEMGET(14, 223))
		{
			gObjInventoryDeleteItem(lpUser->m_Index, iRelic);
			if(lpUser->Connected == PLAYER_PLAYING)
			{
				GSProtocol.GCInventoryItemDeleteSend(lpUser->m_Index, iRelic, 0);
			}
		}
		this->ResetUserFlag_DoingRelicsThing(lpUser);
		lpUser->m_nITR_Index = -1;
		lpUser->m_Change = -1;
		g_EventMapPoint.ResetPoint(lpUser);
		if(lpUser->Connected == PLAYER_PLAYING)
		{
			gObjMoveGate(lpUser->m_Index, 333);
			gObjViewportListProtocolCreate(lpUser);
		}
	}
}

// Local SDK ownership check for S22 IGC.GameServer_R_dump.exe
// sub_1404D16B0/sub_1404D2F20: a stone index must still match class and map.
LPOBJ CIllusionTempleProcess_Renewal::GetStone(__ITR_OBJECT_DATA* lpInfo)
{
	if(lpInfo == NULL || ObjectMaxRange(lpInfo->m_nIndex) == FALSE)
	{
		return NULL;
	}
	LPOBJ lpStone = &gObj[lpInfo->m_nIndex];
	if(lpStone->Class != lpInfo->m_wType || lpStone->MapNumber != MAP_INDEX_ILLUSIONTEMPLE1 + this->m_nTempleNumber)
	{
		return NULL;
	}
	return lpStone;
}

// Local SDK ownership check for S22 IGC.GameServer_R_dump.exe
// sub_1404D3190/sub_1404D2AB0: native runtime entries retain class and slot.
LPOBJ CIllusionTempleProcess_Renewal::GetMonster(ITR_MONSTER_DATA* lpInfo)
{
	if(lpInfo == NULL || ObjectMaxRange(lpInfo->m_nIndex) == FALSE)
	{
		return NULL;
	}
	LPOBJ lpMonster = &gObj[lpInfo->m_nIndex];
	if(lpMonster->Type != OBJ_MONSTER || lpMonster->Class != lpInfo->m_wType || lpMonster->MapNumber != MAP_INDEX_ILLUSIONTEMPLE1 + this->m_nTempleNumber || (lpMonster->m_PosNum != -1 && lpMonster->m_PosNum != lpInfo->m_wPosNum))
	{
		return NULL;
	}
	return lpMonster;
}

// Local SDK identity boundary for S22 IGC.GameServer_R_dump.exe
// sub_1404D1980/sub_1404D2520: the action must name this process's stone.
bool CIllusionTempleProcess_Renewal::IsStone(LPOBJ lpNpc)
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

CIllusionTempleProcess_Renewal::~CIllusionTempleProcess_Renewal()
{
	DeleteCriticalSection(&this->m_critUserData);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CDFF0 reset values and QWORD tick.
// Local SDK reload integration closes the old owned roster/objects and also
// resets state/round/spawn flags; otherwise an interrupted game keeps PLAY
// and done-spawn flags after all its objects have been removed.
void CIllusionTempleProcess_Renewal::ITR_ProcessInit(int nTempleNum)
{
	this->CloseUsers();
	this->RemoveAllObj();
	this->m_nUserCount = 0;
	this->m_btIllusionTempleState = 0;
	this->m_nRoundBreakCount = 0;
	this->m_bRoundBreak = false;
	this->m_bITRRoundStartFail = false;
	this->m_bIsSetNpc = false;
	this->m_bFirstRegen_CursedStone = false;
	this->m_bFirstRegen_OccStone = false;
	this->m_bIsSetMonster = false;
	if(this->m_nTempleNumber == -1)
	{
		this->m_nTempleNumber = nTempleNum;
	}

	for(int i = 0; i < 10; i++)
	{
		this->ClearUserData(i);
	}

	this->m_nTickCount = GetTickCount64();
	this->m_nAlliedUserCount = 0;
	this->m_nIllusionUserCount = 0;
	this->m_StatusRegenTime = -1;
	this->m_btWinTeam = -1;
	this->m_btLoseTeam = -1;
	this->m_bEntrance = FALSE;
	this->m_nRemainTimeMsec = -1;
	this->m_bGameEndPosMove = false;
	this->m_bSendMsgBeforeReady = false;
	this->m_bSendMsgBeforePlay = false;
	this->m_nEventEndRemainTime = 0;
	this->CheckSync();
	this->m_bAllCheckSync = false;
	this->m_bSendResult = false;
	this->m_bNobodyWinLose = false;
	this->m_byITRRound = 1;
	this->m_byIllusionTeamPoint = 0;
	this->m_byAlliedTeamPoint = 0;
	this->m_bPartyPointCalc = false;
	this->m_iPartyPointSum = 0;
	this->m_iPartyPointCount = 0;

	for(int i = 0; i < 2; i++)
	{
		if(this->m_PartyTeam[i].nPartyIndex > -1)
		{
			gParty.ClearPartyAuthITR(this->m_PartyTeam[i].nPartyIndex);
		}
	}

	for(int i = 0; i < 2; i++)
	{
		this->m_PartyTeam[i].nPartyIndex = -1;
		this->m_PartyTeam[i].nTeamIndex = -1;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CE0F0: clear a roster slot0..9, not a world-object index. Preserve all slot reset values.
void CIllusionTempleProcess_Renewal::ClearUserData(int nIndex)
{
	if(nIndex < 0 || nIndex >= 10)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	this->m_UserData[nIndex].m_dwSkillProdectionTime = 0;
	this->m_UserData[nIndex].m_dwSkillRestraintTime = 0;
	this->m_UserData[nIndex].m_nIndex = -1;
	this->m_UserData[nIndex].m_btTeam = -1;
	this->m_UserData[nIndex].m_btUserKillCount = 0;
	this->m_UserData[nIndex].m_bReward = 0;
	this->m_UserData[nIndex].m_bEnterOk = 0;
	this->m_UserData[nIndex].m_nPartyIdx = -1;
	this->m_UserData[nIndex].m_nRelicsInvenPos = -1;
	this->m_UserData[nIndex].m_byInvalidationCount = 0;
	this->m_UserData[nIndex].m_byOccupiedCount = 0;
	this->m_UserData[nIndex].m_byCursedStoneCount = 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CE170: all S22 date/wildcard rows use the existing SDK scheduler, next occurrence after now, QWORD clocks and native minutes+1. Retain SDK400-day search bound.
void CIllusionTempleProcess_Renewal::CheckSync()
{
	int iRemainSec = 0;
	int iHour = 0;
	int iMinute = 0;
	SYSTEMTIME now{};
	GetLocalTime(&now);
	this->m_nNextTimeMin = GetTickCount64() + 60000 - now.wSecond * 1000;
	if(EventScheduleFindNext(g_IT_Event.m_lstALLITR_TIME, &_ITR_STARTTIME::nHour, &_ITR_STARTTIME::nMin, 0, iRemainSec, iHour, iMinute) == false)
	{
		this->m_nRemainTimeMin = (EVENT_SCHEDULE_SEARCH_DAYS + 1) * 24 * 60;
		g_Log.Add("[ ITR ] (%d) No Schedule Time Data", this->m_nTempleNumber + 1);
		return;
	}
	this->m_nRemainTimeMin = (INT64)iRemainSec / 60 + 1;
	g_Log.Add("[ ITR ] (%d) Sync Open Time. [%I64d]min remain", this->m_nTempleNumber + 1, this->m_nRemainTimeMin);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CE340: QWORD event/relic clocks, original intervals and state flow. Restore native deadline/current-time comparison and PLAY capture where applicable.
void CIllusionTempleProcess_Renewal::Proc_ITR(INT64 nCurTime)
{
	switch(this->m_btIllusionTempleState)
	{
	case 0:
		this->Proc_ITRState_None(nCurTime);
		break;
	case 1:
		this->Proc_ITRState_Ready(nCurTime);
		break;
	case 2:
		this->Proc_ITRState_Playing(nCurTime);
		break;
	case 3:
		this->Proc_ITRState_End(nCurTime);
		break;
	case 4:
		this->Proc_ITRState_RoundBreak(nCurTime);
		break;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CE380: QWORD event/relic clocks, original intervals and state flow. Restore native deadline/current-time comparison and PLAY capture where applicable.
void CIllusionTempleProcess_Renewal::Proc_ITRState_RoundBreak(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;

	if(iTICK_MSEC >= 1000)
	{
		this->m_nRemainTimeMsec -= iTICK_MSEC;
		this->m_nTickCount = nCurTime;
		this->m_nRoundBreakCount++;

		if(this->m_nRoundBreakCount == 5)
		{
			this->m_byITRRound++;
			this->Set_ITRState(2);
			this->m_nRoundBreakCount = 0;
			this->m_bRoundBreak = false;
		}

		this->Send_ITR_PlayState(0);
		this->Send_ITR_PlayState(1);
	}

	if(!this->m_nUserCount)
	{
		this->Set_ITRState(3);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CE410: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::Proc_ITRState_None(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;

	if(this->m_nNextTimeMin < nCurTime)
	{
		this->m_nRemainTimeMin--;
		this->m_nNextTimeMin = nCurTime + 60000;
		if(this->m_nRemainTimeMin <= g_IT_Event.m_nITROpenTime)
		{
			if(this->m_nRemainTimeMin > 0 && this->m_nTempleNumber == 0) // dump 1404CE4E4: the group shows it
			{
				NOTICE_LANG NoticeLang;
				TNotice::MakeNoticeLangID(&NoticeLang, 0, 496, this->m_nRemainTimeMin);

				g_EventMapPoint.GDSendEventMapNotice(EVENTMAP_STATE_ILLUSIONTEMPLE, &NoticeLang, 0);
				g_EventMapPoint.GDSendEventMapInfo(EVENTMAP_STATE_ILLUSIONTEMPLE, EVENTMAP_STATE_OPEN); // dump 1404CE507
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

		if(this->m_nRemainTimeMin <= g_IT_Event.m_nITROpenTime + 1 && this->m_nRemainTimeMsec == -1)
		{
			this->m_nRemainTimeMsec = 60000 * (g_IT_Event.m_nITROpenTime + 1);
		}

		if(this->m_nRemainTimeMin <= g_IT_Event.m_nITROpenTime && this->m_nRemainTimeMsec > 5000 && this->m_bEntrance == false)
		{
			this->m_bEntrance = 1;
		}

		if(this->m_nRemainTimeMsec <= 30000 && this->m_nRemainTimeMsec > 0 && this->m_nTempleNumber == 0 && this->m_bSendMsgBeforeReady == false)
		{
			this->m_bSendMsgBeforeReady = true;

			// dump 1404CE5DB: the group shows the countdown (C1 92 type 14 in the Loren Market), the entry closes
			g_EventMapPoint.GDSendEventMapNotice(EVENTMAP_STATE_ILLUSIONTEMPLE, NULL, 1);
			g_EventMapPoint.GDSendEventMapInfo(EVENTMAP_STATE_ILLUSIONTEMPLE, EVENTMAP_STATE_CLOSED);
		}

		if(this->m_nRemainTimeMsec <= 5000)
		{
			if(this->m_bEntrance == true)
			{
				this->m_bEntrance = false;

				if(this->m_nTempleNumber == 0) // dump 1404CE664: the group shows it
				{
					NOTICE_LANG NoticeLang;
					TNotice::MakeNoticeLangID(&NoticeLang, 0, 497, this->m_nRemainTimeMin);

					g_EventMapPoint.GDSendEventMapNotice(EVENTMAP_STATE_ILLUSIONTEMPLE, &NoticeLang, 0);
				}
			}
		}
	}

	if(this->m_nRemainTimeMin <= 0)
	{
		this->m_bEntrance = false;
		this->CheckUsersOnConnect();

		if(g_IT_Event.m_bITR_AlternativeMode == true)
		{
			this->StartAlternativeMode();
			return;
		}

		BYTE byAllied = 0;
		BYTE byIllusion = 0;
		bool bCanStart = this->CanStartITRBattle(byAllied, byIllusion);

		if(this->m_nUserCount >= 2 && bCanStart)
		{
			this->m_nAlliedUserCount = 0;
			this->m_nIllusionUserCount = 0;
			for(int nG = 0; nG < 2; nG++)
			{
				this->m_PartyTeam[nG].nTeamIndex = nG;
			}

			for(int i = 0; i < 10; i++)
			{
				LPOBJ lpUser = this->GetUser(i);
				if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
				{
					continue;
				}
				if(this->m_UserData[i].m_nIndex != -1 && lpUser->m_nITR_Index == i)
				{
					if(this->m_UserData[i].m_btTeam == 1)
					{
						g_SendNPCInfo.SendITLNpcCoordinate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 45);
						gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 154);
						lpUser->m_Change = 405;
						gObjViewportListProtocolCreate(lpUser);
						this->m_nIllusionUserCount++;
					}

					else if(this->m_UserData[i].m_btTeam == 0)
					{
						g_SendNPCInfo.SendITLNpcCoordinate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 45);
						gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 148);
						lpUser->m_Change = 404;
						gObjViewportListProtocolCreate(lpUser);
						this->m_nAlliedUserCount++;
					}
				}
			}

			this->Set_ITRState(1);
		}

		else
		{
			BYTE byWinTeamIndex = -1;

			if(byAllied == 0 && byIllusion == 1)
			{
				byWinTeamIndex = 1;
			}

			else if(byAllied == 1 && byIllusion == 0)
			{
				byWinTeamIndex = 0;
			}

			g_Log.Add("[ ITR ] START FAIL ALLIED:ILLUSION == [%d VS %d],WINTEAM : [%d]",
					  byAllied, byIllusion, byWinTeamIndex);

			for(int nIndex = 0; nIndex < 10; nIndex++)
			{
				LPOBJ lpUser = this->GetUser(nIndex);
				if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
				{
					continue;
				}
				if(this->m_UserData[nIndex].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED && lpUser->MapNumber == this->m_nTempleNumber + 45)
				{
					gObjMoveGate(this->m_UserData[nIndex].m_nIndex, 333);
					g_EventMapPoint.ResetPoint(lpUser); // dump Proc_ITRState_None
					this->ClearUserData(nIndex);
				}
			}

			g_Log.Add("[ ITR ] (%d) Failed to Start ITR (UserCount: %d) (m_nRemainTimeMin:%d)(m_nRemainTimeMsec:%d)",
					  this->m_nTempleNumber + 1, this->m_nUserCount, this->m_nRemainTimeMin, this->m_nRemainTimeMsec);

			this->Set_ITRState(3);
			this->m_bITRRoundStartFail = true;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CEF30: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::Proc_ITRState_Ready(INT64 nCurTime)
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

			pMsg.Type = 15; // dump 1404CEF30

			for(int i = 0; i < 10; i++)
			{
				LPOBJ lpUser = this->GetUser(i);
				if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
				{
					continue;
				}
				if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
				{
					if(lpUser->MapNumber == this->m_nTempleNumber + 45)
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
			this->Set_ITRState(2);
			this->Send_ITR_PlayState(0);
			this->Send_ITR_PlayState(1);
		}
	}

	else
	{
		this->Set_ITRState(3);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CF060: QWORD event/relic clocks, original intervals and state flow. Restore native deadline/current-time comparison and PLAY capture where applicable.
void CIllusionTempleProcess_Renewal::Proc_ITRState_Playing(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;
	this->m_bRoundBreak = false;

	if(iTICK_MSEC >= 1000)
	{
		this->m_nRemainTimeMsec -= iTICK_MSEC;
		this->m_nTickCount = nCurTime;

		if(this->m_nRemainTimeMsec > 0)
		{
			this->Send_ITR_PlayState(0);
			this->Send_ITR_PlayState(1);
		}

		if(this->m_StatusRegenTime != -1)
		{
			if(this->m_StatusRegenTime < nCurTime)
			{
				this->RegenCursedStoneStatus(this->m_byITRRound);
			}
		}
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

			this->Send_ITR_PlayState(0);
			this->Send_ITR_PlayState(1);
			this->Set_ITRState(3);
		}
	}

	else
	{
		this->Set_ITRState(3);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CF150: original end timing/result order; bound the carried relic slot before deleting it, with the current participant role.
void CIllusionTempleProcess_Renewal::Proc_ITRState_End(INT64 nCurTime)
{
	INT64 iTICK_MSEC = nCurTime - this->m_nTickCount;

	if(iTICK_MSEC >= 1000)
	{
		this->m_nRemainTimeMsec -= iTICK_MSEC;
		this->m_nTickCount = nCurTime;

		if(this->m_nRemainTimeMsec <= 60000 * g_IT_Event.m_nITREndTime - 3000)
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
					if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED && lpUser->MapNumber == this->m_nTempleNumber + 45)
					{
						if(this->m_UserData[i].m_btTeam == 1)
						{
							gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 154);
						}

						else if(this->m_UserData[i].m_btTeam == 0)
						{
							gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 148);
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

				if(this->m_bITRRoundStartFail == false)
				{
					this->CalCursetTempleResult();
				}
			}
		}
	}

	if(this->m_nRemainTimeMsec <= 60000 * g_IT_Event.m_nITREndTime - 6000 && this->m_nRemainTimeMsec > 0 && this->m_bGameEndPosMove == true && this->m_bSendResult == false)
	{
		if(this->m_bITRRoundStartFail == false)
		{
			this->SendITRResult();
		}

		this->m_bSendResult = true;
	}

	if(this->m_nRemainTimeMsec <= 0)
	{
		this->Set_ITRState(0);
	}
}

void CIllusionTempleProcess_Renewal::Set_ITRState(BYTE btState)
{
	this->m_btIllusionTempleState = btState;

	switch (btState)
	{
		case 0:
			this->Set_ITRState_None();
			break;
		case 1:
			this->Set_ITRState_Ready();
			break;
		case 2:
			this->Set_ITRState_Playing();
			break;
		case 3:
			this->Set_ITRState_End();
			break;
		case 4:
			this->Set_ITRState_RoundBreak();
			break;
	}
}

BYTE CIllusionTempleProcess_Renewal::GetIllusionTempleState()
{
	return this->m_btIllusionTempleState;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CF3B0: original NONE notification and reset. Common local init closes the owned users before clearing the roster.
void CIllusionTempleProcess_Renewal::Set_ITRState_None()
{
	this->SendIllusionTempleState(0, -1);
	this->ITR_ProcessInit(this->m_nTempleNumber);
}

void CIllusionTempleProcess_Renewal::Set_ITRState_Ready()
{
	this->m_nRemainTimeMsec = 60000 * g_IT_Event.m_nITRReadyTime;
	this->m_bITRRoundStartFail = false;
	this->SendIllusionTempleState(1, -1);
}

void CIllusionTempleProcess_Renewal::Set_ITRState_RoundBreak()
{
	if (this->m_bRoundBreak == false)
	{
		this->MoveToStartPoint_WhenRoundBreak();
		this->DeleteAllRelicsItem();
		this->RegenCursedStoneStatus(this->m_byITRRound);
		this->RegenOccupiedStoneStatus();
		this->m_bRoundBreak = true;
	}

	this->SendIllusionTempleState(4, -1);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CF5D0: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::Set_ITRState_Playing()
{
	if(this->m_byITRRound == 1)
	{
		this->m_nRemainTimeMsec = 60000 * g_IT_Event.m_nITRPlayTime;

		for(int i = 0; i < 10; i++)
		{
			LPOBJ lpUser = this->GetUser(i);
			if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
			{
				continue;
			}
			if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED)
			{
				if(lpUser->MapNumber == this->m_nTempleNumber + 45)
				{
					g_EventMapPoint.AddEnterCount(lpUser, EVENTMAP_ILLUSIONTEMPLE);
					g_Log.Add("[ ITR ] MAP:[%d], ACC:[%s], NAME:[%s], TEAM:[%d], CLASS:[%d]",
							  this->m_nTempleNumber, lpUser->AccountID, lpUser->Name,
							  this->m_UserData[i].m_btTeam, lpUser->m_PlayerData->DbClass);
				}
			}
		}
	}

	if(this->m_bIsSetNpc == false)
	{
		this->SetNpc();
	}

	if(this->m_bFirstRegen_CursedStone == false)
	{
		this->FirstRegen_CursedStone();
		g_Log.Add("[ ITR ][FirstRegen_CursedStone]");
	}

	if(this->m_bFirstRegen_OccStone == false)
	{
		this->FirstRegen_OccupiedStone();
		g_Log.Add("[ ITR ][FirstRegen_OccupiedStone]");
	}

	if(this->m_bIsSetMonster == false) // dump 1404CF6FE: own flag +0x57B, after the stones
	{
		this->SetMonster();
	}

	this->SetStatusRegenTime();
	this->SendIllusionTempleState(2, -1);
}

// S22 IGC.GameServer_R_dump.exe sub_1404CF750: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::Set_ITRState_End()
{
	this->m_nRemainTimeMsec = 60000 * g_IT_Event.m_nITREndTime;
	this->SendIllusionTempleState(3, -1);

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}
		if(this->m_UserData[i].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED && lpUser->MapNumber == this->m_nTempleNumber + 45)
		{
			if(this->m_UserData[i].m_dwSkillProdectionTime != 0)
			{
				this->m_UserData[i].m_dwSkillProdectionTime = 0;
				gObjRemoveBuffEffect(lpUser, BUFFTYPE_TEMPLE_PROTECTION);
				this->Send_ITR_SkillEnd(lpUser, 210);
			}

			if(this->m_UserData[i].m_dwSkillRestraintTime != 0)
			{
				this->m_UserData[i].m_dwSkillRestraintTime = 0;
				gObjRemoveBuffEffect(lpUser, BUFFTYPE_RESTRICTION);
				this->Send_ITR_SkillEnd(lpUser, 211);
			}

			// dump 1404CF750: a user still opening a stone or carrying / registering the relics gives the stone back
			// (CancleStoneStateProcess 1404D5710 at 1404CF88B) and his relics state is cleared

			if(lpUser->m_nITR_RelicsTick > 0 || lpUser->m_wITR_NpcType != 0 || lpUser->m_byITR_StoneState != 99 ||
			   lpUser->m_bITR_RegisteringRelics == true || lpUser->m_bITR_GettingRelics == true)
			{
				this->CancleStoneStateProcess(lpUser->m_wITR_NpcType, lpUser->m_byITR_StoneState);
				lpUser->m_nITR_RelicsTick = 0;
				lpUser->m_bITR_GettingRelics = false;
				lpUser->m_bITR_RegisteringRelics = false;
				lpUser->m_wITR_NpcType = 0;
				lpUser->m_byITR_StoneState = 99;
			}
		}
	}

	this->GetOccupiedStoneCount(this->m_byAlliedTeamPoint, this->m_byIllusionTeamPoint);
	g_Log.Add("[ ITR ][WarResult] Allied Team : %d , IllusionTeam :%d", this->m_byAlliedTeamPoint, this->m_byIllusionTeamPoint);

	this->RemoveAllObj();
	this->m_bIsSetNpc = false;
	this->m_bFirstRegen_CursedStone = false;
	this->m_bFirstRegen_OccStone = false;
	this->m_bIsSetMonster = false; // dump 1404CF923: dword +0x578 clears the four flags
}

// Local split of S22 IGC.GameServer_R_dump.exe sub_1404CF940/sub_1404CFC20:
// remove the current alternative-mode member through the SDK party owner.
static void ITR_LeaveParty(int aIndex)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->m_PlayerData == NULL || lpObj->PartyNumber < 0)
	{
		return;
	}

	int iSlot = gParty.GetIndex(lpObj->PartyNumber, aIndex, lpObj->DBNumber);

	if(iSlot >= 0)
	{
		PMSG_PARTYDELUSER pMsg{};
		pMsg.Number = iSlot;
		memcpy(pMsg.szTargetName, lpObj->Name, MAX_ACCOUNT_LEN + 1);

		if(lpObj->m_PlayerData->m_bUsePartyMatching == true) // dump 1404CFAD8 / 1404CFE30
		{
			GSProtocol.CGPartyDelUser(&pMsg, aIndex, 1, 2);
		}
		else
		{
			GSProtocol.CGPartyDelUser(&pMsg, aIndex, 0, 0);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CF940: reserve one valid original user slot before side effects; native team counters and alternative-mode leave occur once.
BOOL CIllusionTempleProcess_Renewal::EnterUserIllusionTemple(int aIndex, BYTE btTempleIndex, int nPartyIdx)
{
	if(ObjectMaxRange(aIndex) == FALSE || btTempleIndex >= 5 || this->m_nTempleNumber != btTempleIndex)
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[aIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL)
	{
		return FALSE;
	}
	if(this->GetIllusionTempleState() != 0 || this->GetEntrance() == false || lpUser->m_nITR_Index != -1)
	{
		return FALSE;
	}
	BYTE btTeam = 0xFF;
	if(g_IT_Event.m_bITR_AlternativeMode == false)
	{
		for(int i = 0; i < 2; i++)
		{
			if(nPartyIdx >= 0 && this->m_PartyTeam[i].nPartyIndex == nPartyIdx && lpUser->PartyNumber == nPartyIdx)
			{
				btTeam = i;
				break;
			}
		}
		if(btTeam == 0xFF)
		{
			return FALSE;
		}
	}
	EnterCriticalSection(&this->m_critUserData);
	int iSlot = -1;
	if(this->GetIllusionTempleState() == 0 && this->GetEntrance() != false && lpUser->m_nITR_Index == -1)
	{
		for(int i = 0; i < 10; i++)
		{
			if(this->m_UserData[i].m_nIndex == -1)
			{
				iSlot = i;
				break;
			}
		}
	}
	if(iSlot < 0)
	{
		LeaveCriticalSection(&this->m_critUserData);
		return FALSE;
	}
	this->ClearUserData(iSlot);
	this->m_UserData[iSlot].m_nIndex = aIndex;
	this->m_UserData[iSlot].m_nPartyIdx = g_IT_Event.m_bITR_AlternativeMode ? -1 : nPartyIdx;
	this->m_UserData[iSlot].m_bEnterOk = true;
	this->m_UserData[iSlot].m_btTeam = btTeam;
	lpUser->m_nITR_Index = iSlot;
	this->m_nUserCount++;
	if(btTeam == 0)
	{
		this->m_nAlliedUserCount++;
	}
	else if(btTeam == 1)
	{
		this->m_nIllusionUserCount++;
	}
	LeaveCriticalSection(&this->m_critUserData);
	int iRelic = this->SearchRelicsItem(aIndex);
	if(iRelic >= 0)
	{
		gObjInventoryDeleteItem(aIndex, iRelic);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, iRelic, 0);
	}
	if(g_IT_Event.m_bITR_AlternativeMode)
	{
		ITR_LeaveParty(aIndex);
	}
	g_EventMapPoint.ResetPoint(lpUser);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CFC20: owned departure or immediate failed-entry cancellation on market79. Other-map/new-registration cleanup remains rejected.
BOOL CIllusionTempleProcess_Renewal::LeaveUserIllusionTemple(int aIndex)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[aIndex];
	int iSlot = lpUser->m_nITR_Index;
	if((this->GetUser(iSlot) != lpUser) && (this->GetIllusionTempleState() != 0 || lpUser->MapNumber != MAP_INDEX_LORENMARKET || iSlot < 0 || iSlot >= 10 || this->m_UserData[iSlot].m_nIndex != aIndex))
	{
		return FALSE;
	}
	BYTE btTeam = this->m_UserData[iSlot].m_btTeam;
	int iParty = this->m_UserData[iSlot].m_nPartyIdx;
	if(this->m_UserData[iSlot].m_dwSkillProdectionTime != 0)
	{
		gObjRemoveBuffEffect(lpUser, BUFFTYPE_TEMPLE_PROTECTION);
		this->Send_ITR_SkillEnd(lpUser, 210);
	}
	if(this->m_UserData[iSlot].m_dwSkillRestraintTime != 0)
	{
		gObjRemoveBuffEffect(lpUser, BUFFTYPE_RESTRICTION);
		this->Send_ITR_SkillEnd(lpUser, 211);
	}
	this->ResetUserFlag_DoingRelicsThing(lpUser);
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
	lpUser->m_nITR_Index = -1;
	if(this->m_nUserCount > 0)
	{
		this->m_nUserCount--;
	}
	if(iParty >= 0 && ((btTeam == 0 && this->m_nAlliedUserCount == 0) || (btTeam == 1 && this->m_nIllusionUserCount == 0)))
	{
		this->DeletePartyInfo(iParty);
	}
	LeaveCriticalSection(&this->m_critUserData);
	if(g_IT_Event.m_bITR_AlternativeMode && gObjIsConnected(aIndex) == TRUE)
	{
		ITR_LeaveParty(aIndex);
	}
	lpUser->m_Change = -1;
	if(lpUser->Connected == PLAYER_PLAYING)
	{
		gObjViewportListProtocolCreate(lpUser);
	}
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404CFF40: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
bool CIllusionTempleProcess_Renewal::CanStartITRBattle(BYTE& ALLIED, BYTE& ILLUSION)
{
	int nAlliedCount = 0;
	int nIllusionCount = 0;

	for(int i = 0; i < 10; i++)
	{
		if(this->m_UserData[i].m_nIndex != -1 &&
		   this->m_UserData[i].m_bEnterOk == true &&
		   this->GetUser(i) != NULL && gObjIsConnected(this->m_UserData[i].m_nIndex))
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
		g_Log.Add("[ ITR ][%d] [CanStartITRBattle] FALSE nAlliedCount:%d,nIllusionCount:%d ", // dump 1404D01A0
				  this->m_nTempleNumber + 1, nAlliedCount, nIllusionCount);

		ALLIED = nAlliedCount;
		ILLUSION = nIllusionCount;

		return FALSE;
	}

	else
	{
		g_Log.Add("[ ITR ][%d] [CanStartITRBattle] TRUE nAlliedCount:%d,nIllusionCount:%d ", // dump 1404D0174
				  this->m_nTempleNumber + 1, nAlliedCount, nIllusionCount);

		ALLIED = nAlliedCount;
		ILLUSION = nIllusionCount;

		return TRUE;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D01E0: reconcile the actual current roster/counts; a stale slot cannot clear the backlink of another temple registration.
void CIllusionTempleProcess_Renewal::CheckUsersOnConnect()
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

// S22 IGC.GameServer_R_dump.exe sub_1404D02B0: retain native BYTE minute result and open-time subtraction, using the same S22 schedule in all date/daily branches.
int CIllusionTempleProcess_Renewal::GetEnterRemainTimeMin()
{
	if(this->GetIllusionTempleState() == 0)
	{
		return this->GetEntrance() ? 0 : (BYTE)(this->m_nRemainTimeMin - g_IT_Event.m_nITROpenTime);
	}
	int iRemainSec = 0;
	int iHour = 0;
	int iMinute = 0;
	if(EventScheduleFindNext(g_IT_Event.m_lstALLITR_TIME, &_ITR_STARTTIME::nHour, &_ITR_STARTTIME::nMin, 0, iRemainSec, iHour, iMinute) == false)
	{
		return 0;
	}
	BYTE btMinutes = (BYTE)(iRemainSec / 60 + 1);
	if(btMinutes > g_IT_Event.m_nITROpenTime)
	{
		btMinutes -= g_IT_Event.m_nITROpenTime;
	}
	SYSTEMTIME now{};
	GetLocalTime(&now);
	this->m_nNextTimeMin = GetTickCount64() + 60000 - now.wSecond * 1000;
	return btMinutes;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D0490: original actor operation and values with validated storage/roster bounds; keep a failed relic drop linked to its existing item.
int CIllusionTempleProcess_Renewal::SearchRelicsItem(int iIndex)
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

// S22 IGC.GameServer_R_dump.exe sub_1404D0540: delete only the current participant's bounded relic slot; no copied actor alias or out-of-inventory read.
void CIllusionTempleProcess_Renewal::DeleteAllRelicsItem()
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

					g_Log.Add("[ ITR ] (%d) (%s)(%s) to Delete All Relics Item [Serial:%I64d]",
							  this->m_nTempleNumber + 1, lpUser->AccountID, lpUser->Name, lpUser->pInventory[this->m_UserData[i].m_nRelicsInvenPos].m_Number);

					gObjInventoryDeleteItem(this->m_UserData[i].m_nIndex, this->m_UserData[i].m_nRelicsInvenPos);
					GSProtocol.GCInventoryItemDeleteSend(this->m_UserData[i].m_nIndex, this->m_UserData[i].m_nRelicsInvenPos, 0);
					this->m_UserData[i].m_nRelicsInvenPos = -1;
				}
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D0650: original ten-slot lookup with SDK map/backlink validation; -1 is not a match for a free slot.
int CIllusionTempleProcess_Renewal::FindITRUser(int index)
{
	if(ObjectMaxRange(index) == FALSE)
	{
		return -1;
	}
	for(int i = 0; i < 10; i++)
	{
		if(this->m_UserData[i].m_nIndex == index && this->GetUser(i) != NULL)
		{
			return i;
		}
	}
	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D0680: original drop properties and SDK64 serial; pass the existing item by pointer to the actual Harmony/extra-option APIs.
void CIllusionTempleProcess_Renewal::DropRelicsItem(int iIndex, BYTE byAct)
{
	if(!ObjectMaxRange(iIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[iIndex];
	int nITR_USER_ARRAY = this->FindITRUser(iIndex);

	if(nITR_USER_ARRAY == -1)
	{
		return;
	}

	int iItemPos = this->m_UserData[nITR_USER_ARRAY].m_nRelicsInvenPos;

	if(iItemPos <= 0 || iItemPos >= INVENTORY_SIZE || lpObj->pInventory == NULL)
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
		g_Log.Add("[ ITR ] (%d) (%s)(%s) to Drop Relics Item [Serial:%I64d]", this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->Name, lpObj->pInventory[iItemPos].m_Number);

		gObjInventoryDeleteItem(iIndex, iItemPos);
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

	if(pResult.Result == TRUE)
	{
		this->m_UserData[nITR_USER_ARRAY].m_nRelicsInvenPos = -1;
	}
	IOCP.DataSend(iIndex, (LPBYTE)&pResult, pResult.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D0BB0: record only a valid inventory slot for an owned relic carrier; keep BYTE input and internal -1 sentinel.
void CIllusionTempleProcess_Renewal::SetRelicsInventoryPos(int aIndex, BYTE btPos)
{
	if(!ObjectMaxRange(aIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	int nITR_USER_ARRAY = this->FindITRUser(aIndex);

	if(nITR_USER_ARRAY != -1 && btPos > 0 && btPos < INVENTORY_SIZE)
	{
		this->m_UserData[nITR_USER_ARRAY].m_nRelicsInvenPos = btPos;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D0C10: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::SendRelicsUserInfo(LPOBJ lpObj, BYTE byGet)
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

	g_Log.Add("[ ITR ][SendRelicsUserInfo] NAME:%s, ACT:%d", lpObj->Name, byGet);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D0CF0: native eleven-entry cap is exclusive; reject slot11 before writing the NPC array.
void CIllusionTempleProcess_Renewal::AddITRNpcInfo(WORD wNpcType, BYTE byMapNumber, BYTE byDistance, BYTE byX, BYTE byY, BYTE byDir)
{
	if(this->m_byNpcCount >= 11)
	{
		g_Log.Add("[ ITR ][AddITRNpcInfo] Over NpcCount :%d ", this->m_byNpcCount);
		return;
	}

	BYTE byMapTagNpcIdentNo = -1;

	if(wNpcType == 658 || (wNpcType >= 659 && wNpcType <= 668))
	{
		this->m_ITRNpcInfo[this->m_byNpcCount].wNpcType = wNpcType;
		this->m_ITRNpcInfo[this->m_byNpcCount].byMapNumber = byMapNumber;
		this->m_ITRNpcInfo[this->m_byNpcCount].byDistance = byDistance;
		this->m_ITRNpcInfo[this->m_byNpcCount].byX = byX;
		this->m_ITRNpcInfo[this->m_byNpcCount].byY = byY;
		this->m_ITRNpcInfo[this->m_byNpcCount].byDir = byDir;

		g_SendNPCInfo.Find_ITL_Npc(byMapNumber, wNpcType, byMapTagNpcIdentNo);
		this->m_ITRNpcInfo[this->m_byNpcCount].byMapTagIndex = byMapTagNpcIdentNo;

		g_Log.Add("[ ITR ][AddITRNpcInfo] NpcID:%d, Map:%d, Dis:%d, X:%d, Y:%d, Dir:%d ,byMapTagNpcIdentNo:%d",
				  wNpcType, byMapNumber, byDistance, byX, byY, byDir, byMapTagNpcIdentNo);

		this->m_byNpcCount++;
	}
}

void CIllusionTempleProcess_Renewal::ResetITRNpcInfo()
{
	for (int i = 0; i < 11; i++)
	{
		this->m_ITRNpcInfo[i].wNpcType = -1;
		this->m_ITRNpcInfo[i].byMapNumber = -1;
		this->m_ITRNpcInfo[i].byDistance = -1;
		this->m_ITRNpcInfo[i].byX = -1;
		this->m_ITRNpcInfo[i].byY = -1;
		this->m_ITRNpcInfo[i].byDir = -1;
		this->m_ITRNpcInfo[i].byMapTagIndex = -1;
	}

	this->m_byNpcCount = 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D1360 (CIllusionTempleEvent_Renewal::ResetPosNum 1404C1E40): cursed stone (+0x1B0) and the 10 occupied stones (+0x1BC, 12 bytes)
// get index, type, position, status and map tag -1. The 32 monster slots the dump also clears are our m_vtMonsterInfo
// (cleared by RemoveAllObj).
void CIllusionTempleProcess_Renewal::ResetITRPosNum()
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

// S22 IGC.GameServer_R_dump.exe sub_1404D16B0: remove owned stone/monster objects then clear metadata. An index recycled for another class/map/slot is preserved.
void CIllusionTempleProcess_Renewal::RemoveAllObj()
{
	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpStone = this->GetStone(&this->m_Occupied_StoneStatus[i]);
		if(lpStone != NULL)
		{
			gObjDel(lpStone->m_Index);
		}
	}
	LPOBJ lpCursedStone = this->GetStone(&this->m_Cursed_StoneStatus);
	if(lpCursedStone != NULL)
	{
		gObjDel(lpCursedStone->m_Index);
	}
	for(std::vector<ITR_MONSTER_DATA>::iterator it = this->m_vtMonsterInfo.begin(); it != this->m_vtMonsterInfo.end(); it++)
	{
		LPOBJ lpMonster = this->GetMonster(&*it);
		if(lpMonster != NULL)
		{
			gObjDel(lpMonster->m_Index);
		}
	}
	this->m_vtMonsterInfo.clear();
	this->ResetITRPosNum();
	g_Log.Add("[ ITR ] (%d) Remove All Object", this->m_nTempleNumber + 1);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3360: same dead initial monsters and QWORD producer60; retain class/index/slot as native1404D3190 does for later regen/cleanup.
void CIllusionTempleProcess_Renewal::SetMonster()
{
	if(g_IT_Event.m_bITR_SpawnMonster == false)
	{
		return;
	}

	for(int i = 0; i < g_IT_Event.m_iITR_MonsterCount; i++)
	{
		ITR_NPC_POSITION* lpPosition = &g_IT_Event.m_ITR_Monster[i];

		if(lpPosition->wMapNumber != this->m_nTempleNumber + 45)
		{
			continue;
		}

		if(this->m_vtMonsterInfo.size() >= MAX_ITR_TEMPLE_MONSTER)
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

		ITR_MONSTER_DATA data{};
		data.m_nIndex = result;
		data.m_wType = lpPosition->wNpcType;
		data.m_wPosNum = (short)this->m_vtMonsterInfo.size();
		this->m_vtMonsterInfo.push_back(data);
	}

	this->m_bIsSetMonster = true;
	g_Log.Add("[ ITR ] (%d) Set Monster count:%d", this->m_nTempleNumber + 1, this->m_vtMonsterInfo.size());
}

// S22 IGC.GameServer_R_dump.exe sub_1404D2AB0: same SpawnMonster/dead-slot activation; a recycled object is not another temple monster to resurrect.
void CIllusionTempleProcess_Renewal::RegenMonster()
{
	if(g_IT_Event.m_bITR_SpawnMonster == false)
	{
		return;
	}

	for(size_t nSlot = 0; nSlot < this->m_vtMonsterInfo.size(); nSlot++)
	{
		ITR_MONSTER_DATA* lpInfo = &this->m_vtMonsterInfo[nSlot];
		LPOBJ lpMonster = this->GetMonster(lpInfo);
		if(lpMonster != NULL && lpMonster->m_PosNum == -1)
		{
			lpMonster->m_PosNum = lpInfo->m_wPosNum;
			lpMonster->DieRegen = 2;
		}
	}
}

void CIllusionTempleProcess_Renewal::SendRelicsError(OBJECTSTRUCT *lpNpc, int index, BYTE byError, BYTE byAct)
{
	if (!lpNpc)
	{
		g_Log.Add("[ ITR ][SendRelicsError] lpNpc Is NULL,index:%d Error:%d,Act:%d", index, byError, byAct);
		return;
	}

	PMSG_ANS_ITL_RELATE_RELICS pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x6A, sizeof(pMsg));

	pMsg.wNpcType = lpNpc->Class;
	pMsg.byNumberH = HIBYTE(lpNpc->m_Index);
	pMsg.byNumberL = LOBYTE(lpNpc->m_Index);
	pMsg.byError = byError;
	pMsg.byAct = byAct;

	IOCP.DataSend(index, (LPBYTE)&pMsg, pMsg.h.size);
	g_Log.Add("[ ITR ][SendRelicsError]index:%d, Error:%d,Act:%d,NPC_Class:%d,NpcNumber:%d",
		index, byError, byAct, lpNpc->Class, lpNpc->m_Index);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D1980: original two-phase capture on a retained stone instance, a current participant and valid inventory. Preserve ten-second timing and errors.
void CIllusionTempleProcess_Renewal::Check_GetRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj, WORD wNpcType)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleState() != 2 || this->FindITRUser(lpObj->m_Index) < 0 || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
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

	BYTE byUserTeamIndex = this->m_UserData[this->FindITRUser(lpObj->m_Index)].m_btTeam;

	if(lpObj->m_bITR_GettingRelics == true)
	{
		g_Log.Add("[ ITR ][Check_GetRelics]NAME:%s,m_bITR_GettingRelics%d", lpObj->Name, lpObj->m_bITR_GettingRelics);
		return;
	}

	if(lpObj->m_byITR_StoneState != 99)
	{
		g_Log.Add("[ ITR ][Check_GetRelics]NAME:%s,byStoneState%d", lpObj->Name, lpObj->m_byITR_StoneState);
		return;
	}

	if(lpObj->m_nITR_RelicsTick != 0)
	{
		this->SendRelicsError(lpNpc, lpObj->m_Index, 1, -1);
		lpObj->m_nITR_RelicsTick = 0;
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
					lpObj->m_byITR_StoneState = byUserTeamIndex + 10;
					lpObj->m_nITR_RelicsTick = GetTickCount64() + 10000;
					lpObj->m_bITR_GettingRelics = true;
					lpObj->m_wITR_NpcType = this->m_Occupied_StoneStatus[i].m_wType;

					this->Send_ITR_StoneInfo(lpObj->m_Index,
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
			lpObj->m_nITR_RelicsTick = 0;
		}

		else
		{
			lpObj->m_nITR_RelicsTick = GetTickCount64() + 10000;
			this->m_Cursed_StoneStatus.m_byStatus = byUserTeamIndex + 10;
			lpObj->m_byITR_StoneState = byUserTeamIndex + 10;
			lpObj->m_nITR_RelicsTick = GetTickCount64() + 10000;
			lpObj->m_bITR_GettingRelics = 1;
			lpObj->m_wITR_NpcType = this->m_Cursed_StoneStatus.m_wType;

			this->Send_ITR_StoneInfo(lpObj->m_Index,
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
		lpObj->m_nITR_RelicsTick = 0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D1D50: original two-phase capture on a retained stone instance, a current participant and valid inventory. Preserve ten-second timing and errors.
void CIllusionTempleProcess_Renewal::GetRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj, WORD wNpcType)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleState() != 2 || this->FindITRUser(lpObj->m_Index) < 0 || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}
	if(!lpNpc || !lpObj)
	{
		return;
	}

	BOOL bFail = FALSE;

	if(lpObj->m_wITR_NpcType < 0)
	{
		lpObj->m_wITR_NpcType = 0;
		g_Log.Add("[ITR ][GetRelics] ERROR CASE 1");
		bFail = TRUE;
	}

	if(lpObj->m_bITR_GettingRelics == false)
	{
		g_Log.Add("[ITR ][GetRelics] ERROR CASE 2");
		bFail = TRUE;
	}

	if(bFail == TRUE)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(lpNpc->m_State == 0 || lpNpc->m_PosNum == -1)
	{
		g_Log.Add("[ITR ][GetRelics] ERROR CASE 3");
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(abs(lpObj->Y - lpNpc->Y) > 3 || abs(lpObj->X - lpNpc->X) > 3)
	{
		g_Log.Add("[ITR ][GetRelics] ERROR CASE 4");
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(lpObj->m_nITR_RelicsTick > GetTickCount64())
	{
		g_Log.Add("[ITR ][GetRelics] ERROR CASE 5");
		this->SendRelicsError(lpNpc, lpObj->m_Index, 7, -1);
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	BOOL bCanGetRelics = FALSE;
	int nUserIndex = this->FindITRUser(lpObj->m_Index);
	BYTE byUserTeamIndex = this->m_UserData[nUserIndex].m_btTeam;

	if(wNpcType == 658 && wNpcType == lpObj->m_wITR_NpcType)
	{
		if(this->m_Cursed_StoneStatus.m_byStatus - 10 != byUserTeamIndex ||
		   lpObj->m_byITR_StoneState != this->m_Cursed_StoneStatus.m_byStatus)
		{
			g_Log.Add("[ITR ][GetRelics] ERROR CASE 6");
			this->SendRelicsError(lpNpc, lpObj->m_Index, 11, -1);
			this->ResetUserFlag_DoingRelicsThing(lpObj);
			return;
		}

		bCanGetRelics = TRUE;
		this->m_Cursed_StoneStatus.m_byStatus = -1;
		lpObj->m_bITR_GettingRelics = 0;

		this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 2);
		this->Send_ITR_StoneInfo(lpObj->m_Index,
								 this->m_Cursed_StoneStatus.m_wType,
								 this->m_Cursed_StoneStatus.m_byStatus,
								 this->m_Cursed_StoneStatus.m_nIndex,
								 this->m_Cursed_StoneStatus.byMapTagIndex);

		g_Log.Add("[ ITR ][GetRelics] Get Relics from Cursed Stone OK MAP:%d, IDX:%d,NAME:%s,NpcType:%d, NPCx:%d,NPCy:%d",
				  this->m_nTempleNumber + 1, lpObj->m_Index, lpObj->Name, 658, lpNpc->X, lpNpc->Y); // dump 1404D1F3C

		lpNpc->m_PosNum = -1;
		lpNpc->Life = 0.0;

		gObjLifeCheck(lpNpc, lpObj, 0, 1, 0, 0, 0, 0, 0);
		this->m_UserData[nUserIndex].m_byCursedStoneCount++; // dump GetRelics: user entry +0x12
	}

	else if((wNpcType >= 659 && wNpcType <= 668) && wNpcType == lpObj->m_wITR_NpcType)
	{
		for(int i = 0; i < 10; i++)
		{
			if(lpNpc->Class == this->m_Occupied_StoneStatus[i].m_wType)
			{
				if(this->m_Occupied_StoneStatus[i].m_byStatus != 10 &&
				   this->m_Occupied_StoneStatus[i].m_byStatus != 11)
				{
					g_Log.Add("[ITR ][GetRelics] ERROR CASE 8");
					this->SendRelicsError(lpNpc, lpObj->m_Index, 10, -1);
					this->ResetUserFlag_DoingRelicsThing(lpObj);
					return;
				}

				if(this->m_Occupied_StoneStatus[i].m_byStatus - 10 == byUserTeamIndex)
				{
					bCanGetRelics = TRUE;

					this->m_Occupied_StoneStatus[i].m_byStatus = -2;
					lpObj->m_nITR_RelicsTick = 0;
					lpObj->m_bITR_GettingRelics = false;

					this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 2);
					this->Send_ITR_StoneInfo(lpObj->m_Index,
											 this->m_Occupied_StoneStatus[i].m_wType,
											 this->m_Occupied_StoneStatus[i].m_byStatus,
											 this->m_Occupied_StoneStatus[i].m_nIndex,
											 this->m_Occupied_StoneStatus[i].byMapTagIndex);

					g_Log.Add("[ ITR ][GetRelics] Get Relics from Occupied Stone OK MAP:%d,IDX:%d,NAME:%s,NpcType:%d,NPCx:%d,NPCy:%d",
							  this->m_nTempleNumber + 1, lpObj->m_Index, lpObj->Name, wNpcType, lpNpc->X, lpNpc->Y); // dump 1404D2125

					this->m_UserData[nUserIndex].m_byInvalidationCount++;
					g_EventMapPoint.AddUserPoint(lpObj, g_EventMapPoint.GetPoint(EVENTMAP_PNT_IT_STATUENEUTRALIZE), "IT_R][Invalidation"); // dump GetRelics
					break;
				}
			}
		}
	}

	else
	{
		g_Log.Add("[ITR ][GetRelics] ERROR CASE 9");
		this->SendRelicsError(lpNpc, lpObj->m_Index, 8, -1);
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(bCanGetRelics == TRUE)
	{
		ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, lpNpc->X, lpNpc->Y, ItemGetNumberMake(14, 223), 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);

		// S22 IGC.GameServer_R_dump.exe sub_1404D1D50 (1404D21D4..1404D2211): log of the relic drop, then the dead temple
		// monsters come back (sub_1404D2AB0)
		g_Log.Add("[ ITR ] (%d) [%s][%s] Click To Status (X:%d, Y:%d)", this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->Name, lpNpc->X, lpNpc->Y);
		this->RegenMonster();
	}

	this->ResetUserFlag_DoingRelicsThing(lpObj);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D2280: original two-phase capture on a retained stone instance, a current participant and valid inventory. Preserve ten-second timing and errors.
void CIllusionTempleProcess_Renewal::Check_RegisterRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleState() != 2 || this->FindITRUser(lpObj->m_Index) < 0 || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}
	if(!lpNpc || !lpObj)
	{
		g_Log.AddC(TColor::Red, "[ITR] Error (%s) - lpNpc or lpObj == NULL", __FUNCTION__);
		return;
	}

	if(abs(lpObj->Y - lpNpc->Y) > 3 || abs(lpObj->X - lpNpc->X) > 3)
	{
		g_Log.AddC(TColor::Red, "[ITR] Error (%s) - abs > 3 (%d/%d) (%d/%d)", __FUNCTION__, lpObj->Y, lpNpc->Y, lpObj->X, lpNpc->X);
		return;
	}

	BOOL bFail = FALSE;

	if(lpObj->m_bITR_RegisteringRelics == true)
	{
		g_Log.AddC(TColor::Red, "[ITR] Error (%s) lpObj->m_bITR_RegisteringRelics == true", __FUNCTION__);
		bFail = TRUE;
	}

	if(lpObj->m_wITR_NpcType)
	{
		bFail = TRUE;
	}
	if(lpObj->m_byITR_StoneState != 99)
	{
		bFail = TRUE;
	}

	if(bFail == TRUE)
	{
		return;
	}

	int nITR_USER_ARRAY = this->FindITRUser(lpObj->m_Index);

	if(this->m_UserData[nITR_USER_ARRAY].m_nRelicsInvenPos <= 0 || this->m_UserData[nITR_USER_ARRAY].m_nRelicsInvenPos >= INVENTORY_SIZE ||
	   lpObj->pInventory[this->m_UserData[nITR_USER_ARRAY].m_nRelicsInvenPos].m_Type != ITEMGET(14, 223))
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
			if(this->m_Occupied_StoneStatus[i].m_byStatus == 0xFF)
			{
				if(lpObj->m_nITR_RelicsTick != 0)
				{
					this->SendRelicsError(lpNpc, lpObj->m_Index, 16, -1);
				}

				else
				{
					this->m_Occupied_StoneStatus[i].m_byStatus = this->m_UserData[nITR_USER_ARRAY].m_btTeam + 100;
					lpObj->m_byITR_StoneState = this->m_UserData[nITR_USER_ARRAY].m_btTeam + 100;
					lpObj->m_wITR_NpcType = this->m_Occupied_StoneStatus[i].m_wType;
					lpObj->m_nITR_RelicsTick = GetTickCount64() + 10000;
					lpObj->m_bITR_RegisteringRelics = TRUE;

					this->SendRelicsError(lpNpc, lpObj->m_Index, 0, 3);
					this->Send_ITR_StoneInfo(lpObj->m_Index,
											 this->m_Occupied_StoneStatus[i].m_wType,
											 this->m_Occupied_StoneStatus[i].m_byStatus,
											 this->m_Occupied_StoneStatus[i].m_nIndex,
											 this->m_Occupied_StoneStatus[i].byMapTagIndex);
				}
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D2520: original two-phase capture on a retained stone instance, a current participant and valid inventory. Preserve ten-second timing and errors.
void CIllusionTempleProcess_Renewal::RegisterRelics(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj)
{
	if(this->IsStone(lpNpc) == false || lpObj == NULL || this->GetIllusionTempleState() != 2 || this->FindITRUser(lpObj->m_Index) < 0 || lpObj->pInventory == NULL || lpNpc->MapNumber != lpObj->MapNumber)
	{
		return;
	}
	if(this->GetIllusionTempleState() != 2)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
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

	int nRegisterRelicsUserArray = this->FindITRUser(lpObj->m_Index);

	if(nRegisterRelicsUserArray == -1)
	{
		this->ResetUserFlag_DoingRelicsThing(lpObj);
		return;
	}

	if(this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos > 0 && this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos < INVENTORY_SIZE &&
	   lpObj->pInventory[this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos].m_Type == ITEMGET(14, 223))
	{
		bool bFail = false;

		if(lpObj->m_bITR_RegisteringRelics == false)
		{
			bFail = true;
		}

		if(lpObj->m_wITR_NpcType < 0)
		{
			bFail = true;
		}

		if(lpObj->m_byITR_StoneState == 99)
		{
			bFail = true;
		}

		if(bFail == true)
		{
			this->ResetUserFlag_DoingRelicsThing(lpObj);
		}

		else
		{
			if(lpObj->m_nITR_RelicsTick <= GetTickCount64())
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
							this->Send_ITR_StoneInfo(lpObj->m_Index,
													 this->m_Occupied_StoneStatus[i].m_wType,
													 this->m_Occupied_StoneStatus[i].m_byStatus,
													 this->m_Occupied_StoneStatus[i].m_nIndex,
													 this->m_Occupied_StoneStatus[i].byMapTagIndex);

							lpObj->m_bITR_RegisteringRelics = 0;

							if(this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos > 0)
							{
								if(lpObj->pInventory[this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos].m_Type == ITEMGET(14, 223))
								{
									this->SendRelicsUserInfo(lpObj, 1);
									g_Log.Add("[ ITR ][RegisterRelics] (%d) (%s)(%s) to Delete Relics Item [Serial:%I64d]",
											  this->m_nTempleNumber + 1, lpObj->AccountID, lpObj->Name, lpObj->pInventory[this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos].m_Number);

									gObjInventoryDeleteItem(lpObj->m_Index, this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos);
									GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos, 0);
									this->m_UserData[nRegisterRelicsUserArray].m_nRelicsInvenPos = -1;
								}
							}

							break;
						}
					}

					g_EventMapPoint.AddUserPoint(lpObj, g_EventMapPoint.GetPoint(EVENTMAP_PNT_IT_STATUEDESTROY), "IT_R][StatueKill"); // dump RegisterRelics
					this->Set_ITRState(4);
					this->ResetUserFlag_DoingRelicsThing(lpObj);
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

// S22 IGC.GameServer_R_dump.exe sub_1404D2820: original stone state transitions, applied only to a validated currently owned object.
void CIllusionTempleProcess_Renewal::FirstRegen_OccupiedStone()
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

// S22 IGC.GameServer_R_dump.exe sub_1404D2ED0: original stone state transitions, applied only to a validated currently owned object.
void CIllusionTempleProcess_Renewal::FirstRegen_CursedStone()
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

// S22 IGC.GameServer_R_dump.exe sub_1404D2F20: preserve the original probability and stone modes. Restore native1404D30BD deadline reset so one scheduled respawn is not repeated every tick.
void CIllusionTempleProcess_Renewal::RegenCursedStoneStatus(BYTE btRound)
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

	LPOBJ lpObj = this->GetStone(&this->m_Cursed_StoneStatus);
	if(lpObj == NULL)
	{
		this->m_StatusRegenTime = -1;
		return;
	}

	if((rand() % 100) > (100 - g_IT_Event.m_iITR_StatueSpawnRateReductionPerPoint * byOccupiedStoneCnt))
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

	this->Send_ITR_StoneInfo(0, this->m_Cursed_StoneStatus.m_wType,
							 this->m_Cursed_StoneStatus.m_byStatus,
							 this->m_Cursed_StoneStatus.m_nIndex,
							 this->m_Cursed_StoneStatus.byMapTagIndex);

	g_Log.Add("[ ITR ][RegenCursedStoneStatus] Create NPC Status Map:%d, Round:%d,RegenStatus:%d, X:%d,Y:%d",
			  this->m_nTempleNumber + 1, btRound, this->m_Cursed_StoneStatus.m_byStatus, lpObj->X, lpObj->Y);
	this->m_StatusRegenTime = -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D30E0: QWORD event/relic clocks, original intervals and state flow. Restore native deadline/current-time comparison and PLAY capture where applicable.
void CIllusionTempleProcess_Renewal::SetStatusRegenTime()
{
	this->m_StatusRegenTime = GetTickCount64() + 5000;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3110: record a valid occupied-stone slot0..9 and object index; do not index a failed allocation or Count10.
void CIllusionTempleProcess_Renewal::AddITROccupiedStonePos(WORD wNpcType, int index, int Count, BYTE byMapTagIndex)
{
	if(wNpcType < 659 || wNpcType > 668 || Count < 0 || Count >= 10 || ObjectMaxRange(index) == FALSE)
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

		g_Log.Add("[ ITR ][AddITROccupiedStonePos] ArrayNum :%d wNpcType:%d, index:%d ", // dump 1404D3152
				  Count, wNpcType, index);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D31C0: same cursed-stone registration with a valid allocated index.
void CIllusionTempleProcess_Renewal::AddITRCursedStonePos(WORD wNpcType, int index, BYTE byMapTagIndex)
{
	if(wNpcType != 658 || ObjectMaxRange(index) == FALSE)
	{
		return;
	}

	this->m_Cursed_StoneStatus.m_wType = wNpcType;
	this->m_Cursed_StoneStatus.m_nIndex = index;
	this->m_Cursed_StoneStatus.m_wPosNum = 0;
	this->m_Cursed_StoneStatus.m_byStatus = 0;
	this->m_Cursed_StoneStatus.byMapTagIndex = byMapTagIndex;
	g_Log.Add("[ ITR ][AddITRCursedStonePos] NpcType:%d, index :%d ", wNpcType, index);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3210: same eleven stone classes/positions. Walk loaded NPC entries only and bind the allocated object once; retain its local position after SDK initialization.
void CIllusionTempleProcess_Renewal::SetNpc()
{
	int nOccCount = 0;

	for(int i = 0; i < this->m_byNpcCount && i < 11; i++)
	{
		int result = gObjAddMonster(this->m_ITRNpcInfo[i].byMapNumber);

		if(result >= 0) // dump 1404D3254: only a negative index is a failure
		{
			LPOBJ lpNpc = &gObj[result];
			lpNpc->m_PosNum = i;
			lpNpc->X = this->m_ITRNpcInfo[i].byX;
			lpNpc->Y = this->m_ITRNpcInfo[i].byY;
			lpNpc->MapNumber = this->m_ITRNpcInfo[i].byMapNumber;
			lpNpc->TX = lpNpc->X;
			lpNpc->TY = lpNpc->Y;
			lpNpc->m_OldX = lpNpc->X;
			lpNpc->m_OldY = lpNpc->Y;
			lpNpc->Dir = this->m_ITRNpcInfo[i].byDir;
			lpNpc->StartX = lpNpc->X;
			lpNpc->StartY = lpNpc->Y;
			gObjSetMonster(result, this->m_ITRNpcInfo[i].wNpcType);
			lpNpc->m_PosNum = i;

			if(this->m_ITRNpcInfo[i].wNpcType == 658)
			{
				this->AddITRCursedStonePos(this->m_ITRNpcInfo[i].wNpcType, result, this->m_ITRNpcInfo[i].byMapTagIndex);
			}

			else if(this->m_ITRNpcInfo[i].wNpcType >= 659 && this->m_ITRNpcInfo[i].wNpcType <= 668)
			{
				this->AddITROccupiedStonePos(this->m_ITRNpcInfo[i].wNpcType, result, nOccCount, this->m_ITRNpcInfo[i].byMapTagIndex);
				nOccCount++;
			}
		}
	}

	this->m_bIsSetNpc = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D34E0: original stone state transitions, applied only to a validated currently owned object.
void CIllusionTempleProcess_Renewal::RegenOccupiedStoneStatus()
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
				this->Send_ITR_StoneInfo(0, this->m_Occupied_StoneStatus[i].m_wType,
										 this->m_Occupied_StoneStatus[i].m_byStatus, this->m_Occupied_StoneStatus[i].m_nIndex,
										 this->m_Occupied_StoneStatus[i].byMapTagIndex);

				g_Log.Add("[ ITR ][RegenOccupiedStoneStatus] Round [%d] NpcIndex:[%d],Type:[%d] MAKE NEUTRAL",
						  this->m_byITRRound, this->m_Occupied_StoneStatus[i].m_nIndex, this->m_Occupied_StoneStatus[i].m_wType);
			}
		}
	}

	this->m_StatusRegenTime = -1;
}

void CIllusionTempleProcess_Renewal::SendNoticeMessage(char *lpMsg)
{
	PMSG_NOTICE pNotice;
	TNotice::MakeNoticeMsg(&pNotice, 0, lpMsg);

	for (int i = 0; i < 10; i++)
	{
		if (this->m_UserData[i].m_nIndex != -1)
		{
			if (gObj[this->m_UserData[i].m_nIndex].Connected > PLAYER_LOGGED)
			{
				IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pNotice, pNotice.h.size);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D35C0: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::Send_ITR_StoneInfo(int userindex, WORD wNpcType, BYTE byState, int NpcIndex, BYTE byMapTagIndex)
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
			if(IT_MAP_RANGE(lpUser->MapNumber))
			{
				IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)&pMsg, pMsg.h.size);
				g_Log.Add("[ ITR ][Send_ITR_StoneInfo] userindex:%d, npcType:%d, npcstate:%d ,npcindex:%d,MAPTAG:%d",
						  this->m_UserData[i].m_nIndex, wNpcType, byState, NpcIndex, byMapTagIndex);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D36C0: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::Send_ITR_PlayState(BYTE btTeam)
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

// S22 IGC.GameServer_R_dump.exe sub_1404D37C0: broadcast only to current temple recipients; the one entry reply may precede its market79 gate move, with matching roster backlink.
void CIllusionTempleProcess_Renewal::SendIllusionTempleState(BYTE btTempleState, int nIndex)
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
			int iSlot = lpUser->m_nITR_Index;
			if(lpUser->Type == OBJ_USER && lpUser->Connected == PLAYER_PLAYING && iSlot >= 0 && iSlot < 10 && this->m_UserData[iSlot].m_nIndex == nIndex && (lpUser->MapNumber == MAP_INDEX_LORENMARKET || lpUser->MapNumber == MAP_INDEX_ILLUSIONTEMPLE1 + this->m_nTempleNumber))
			{
				IOCP.DataSend(nIndex, (LPBYTE)&pMsg, pMsg.h.size);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3870: original actor operation and values with validated storage/roster bounds; keep a failed relic drop linked to its existing item.
BYTE CIllusionTempleProcess_Renewal::GetUserTeam(int nIndex)
{
	if(!ObjectMaxRange(nIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return -1;
	}

	LPOBJ lpUser = &gObj[nIndex];
	if(this->GetUser(lpUser->m_nITR_Index) != lpUser)
	{
		return -1;
	}

	if(lpUser->Connected < PLAYER_PLAYING)
	{
		return -1;
	}

	return this->m_UserData[lpUser->m_nITR_Index].m_btTeam;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D38F0: original actor operation and values with validated storage/roster bounds; keep a failed relic drop linked to its existing item.
void CIllusionTempleProcess_Renewal::IncUserKillCount(int nIndex)
{
	if(!ObjectMaxRange(nIndex))
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpUser = &gObj[nIndex];
	if(this->GetUser(lpUser->m_nITR_Index) != lpUser)
	{
		return;
	}

	if(lpUser->Connected < PLAYER_PLAYING)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITR_Index].m_btUserKillCount >= 255)
	{
		return;
	}

	g_Log.Add("[ ITR ][UserKill] map:%d, ACC:%s, NAME:%s ,KillCnt:%d -> %d",
			  this->m_nTempleNumber + 1, lpUser->AccountID, lpUser->Name,
			  this->m_UserData[lpUser->m_nITR_Index].m_btUserKillCount, this->m_UserData[lpUser->m_nITR_Index].m_btUserKillCount + 1);

	this->m_UserData[lpUser->m_nITR_Index].m_btUserKillCount++;
	g_EventMapPoint.AddUserPoint(lpUser, g_EventMapPoint.GetPoint(EVENTMAP_PNT_IT_PLAYERKILL), "IT_R][UserKill"); // dump IncUserKillCount
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3A40: four original skills210..213; validate both roster backlinks before dispatch. No invented friendly-fire or duration policy.
void CIllusionTempleProcess_Renewal::ITR_UseSkill(int nIndex, WORD wSkillNumber, int nTargetIndex, BYTE btDis)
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

	if(this->GetIllusionTempleState() != 2)
	{
		g_Log.Add("Process ITR_UseSkill Error #1 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	if(lpObj->Connected < PLAYER_PLAYING || lpTargetObj->Connected < PLAYER_PLAYING)
	{
		g_Log.Add("Process ITR_UseSkill Error #2 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	if(lpObj->MapNumber != lpTargetObj->MapNumber)
	{
		g_Log.Add("Process ITR_UseSkill Error #3 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	if(this->GetUser(lpObj->m_nITR_Index) != lpObj || this->GetUser(lpTargetObj->m_nITR_Index) != lpTargetObj)
	{
		g_Log.Add("Process ITR_UseSkill Error #4 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	if(nIndex == nTargetIndex && (wSkillNumber == 211 || wSkillNumber == 213))
	{
		g_Log.Add("Process ITR_UseSkill Error #5 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, 0);

		return;
	}

	int ret;

	switch(wSkillNumber)
	{
	case 210:
		ret = this->UseSkillProdection(lpObj);
		break;
	case 211:
		ret = this->UseSkillRestraint(lpObj, lpTargetObj);
		break;
	case 212:
		ret = this->UseSkillTeleport(lpObj);
		break;
	case 213:
		ret = this->UseSkillShieldBurn(lpObj, lpTargetObj);
		break;
	default:
		ret = 0;
		break;
	}

	if(ret == TRUE)
	{
		g_Log.Add("[ ITR ] (%d) Use Skill (%d), (%s)(%s), (%d)",
				  this->m_nTempleNumber + 1, wSkillNumber, lpObj->AccountID, lpObj->Name, -1);
	}

	if(wSkillNumber != 212)
	{
		if(ret == TRUE)
		{
			this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, TRUE);
		}

		else
		{
			g_Log.Add("Process ITR_UseSkill Error #6 iIndex :%d Name:%s", nIndex, lpObj->Name);
		}
	}

	if(ret == FALSE)
	{
		g_Log.Add("Process ITR_UseSkill Error #7 iIndex :%d Name:%s", nIndex, lpObj->Name);
		this->SendUseSkillResult(nIndex, nTargetIndex, wSkillNumber, FALSE);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3CB0: original skill/death operation with validated participant slots before duration counters. Preserve original effects, distance and team policy.
void CIllusionTempleProcess_Renewal::ITRSkillProc(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITR_Index) != lpObj)
	{
		return;
	}
	if(this->m_UserData[lpObj->m_nITR_Index].m_nIndex != lpObj->m_Index)
	{
		return;
	}

	if(this->m_UserData[lpObj->m_nITR_Index].m_dwSkillProdectionTime != 0)
	{
		this->m_UserData[lpObj->m_nITR_Index].m_dwSkillProdectionTime--;

		if(this->m_UserData[lpObj->m_nITR_Index].m_dwSkillProdectionTime == 0)
		{
			this->m_UserData[lpObj->m_nITR_Index].m_dwSkillProdectionTime = 0;
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_TEMPLE_PROTECTION);
			this->Send_ITR_SkillEnd(lpObj, 210);
		}
	}

	if(this->m_UserData[lpObj->m_nITR_Index].m_dwSkillRestraintTime != 0)
	{
		this->m_UserData[lpObj->m_nITR_Index].m_dwSkillRestraintTime--;

		if(this->m_UserData[lpObj->m_nITR_Index].m_dwSkillRestraintTime == 0)
		{
			this->m_UserData[lpObj->m_nITR_Index].m_dwSkillRestraintTime = 0;
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_RESTRICTION);
			this->Send_ITR_SkillEnd(lpObj, 211);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404CBC60: ICF-shared original skill-end packet BF63 for210/211. Deterministic payload/padding, same receivers.
void CIllusionTempleProcess_Renewal::Send_ITR_SkillEnd(OBJECTSTRUCT* lpObj, WORD wSkillNumber)
{
	PMSG_ITL_SKILL_END pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x63, sizeof(pMsg));

	pMsg.MagicNumberH = HIBYTE(wSkillNumber);
	pMsg.MagicNumberL = LOBYTE(wSkillNumber);
	pMsg.wObjIndex = lpObj->m_Index;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3D80: original skill/death operation with validated participant slots before duration counters. Preserve original effects, distance and team policy.
int CIllusionTempleProcess_Renewal::UseSkillProdection(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITR_Index) != lpObj)
	{
		return FALSE;
	}
	this->m_UserData[lpObj->m_nITR_Index].m_dwSkillProdectionTime = 10;
	gObjAddBuffEffect(lpObj, BUFFTYPE_TEMPLE_PROTECTION, 0, 0, 0, 0, -10);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3DE0: original skill/death operation with validated participant slots before duration counters. Preserve original effects, distance and team policy.
int CIllusionTempleProcess_Renewal::UseSkillRestraint(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITR_Index) != lpObj || lpTargetObj == NULL || this->GetUser(lpTargetObj->m_nITR_Index) != lpTargetObj)
	{
		return FALSE;
	}
	if(gCheckSkillDistance(lpObj->m_Index, lpTargetObj->m_Index, 211) == FALSE)
	{
		return FALSE;
	}

	this->m_UserData[lpTargetObj->m_nITR_Index].m_dwSkillRestraintTime = 10;
	gObjAddBuffEffect(lpTargetObj, BUFFTYPE_RESTRICTION, 0, 0, 0, 0, -10, lpObj->m_Index);
	lpTargetObj->PathCount = 0;
	lpTargetObj->PathStartEnd = 0;
	gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D3EA0: original random carrier/50-position teleport. Stale carrier metadata cannot teleport toward an unrelated world object.
int CIllusionTempleProcess_Renewal::UseSkillTeleport(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITR_Index) != lpObj)
	{
		return FALSE;
	}
	if(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_STUN) == TRUE)
	{
		g_Log.Add("UseSkillTeleport Error #1 iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 212, 0);

		return FALSE;
	}

	if(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SLEEP) == TRUE)
	{
		g_Log.Add("UseSkillTeleport Error #2 iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 212, 0);

		return FALSE;
	}

	int tmpRelicsUserIndex = -1;
	int RelicsHaveUserCount = 0;

	for(int i = 0; i < 10; i++)
	{
		if(this->m_UserData[i].m_nRelicsInvenPos > 0 && this->GetUser(i) != NULL)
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
				if(this->m_UserData[j].m_nRelicsInvenPos > 0 && this->GetUser(j) != NULL)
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
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 212, 0);

		return FALSE;
	}

	LPOBJ lpCarrier = this->GetUser(this->FindITRUser(tmpRelicsUserIndex));
	if(lpCarrier == NULL)
	{
		return FALSE;
	}

	if(tmpRelicsUserIndex == lpObj->m_Index)
	{
		g_Log.Add("UseSkillTeleport Error #4 iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
		this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 212, 0);

		return FALSE;
	}

	this->SendUseSkillResult(lpObj->m_Index, lpObj->m_Index, 212, TRUE);

	int addx = 0;
	int addy = 0;
	int count = 50; // ebp14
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

	// S22 IGC.GameServer_R_dump.exe sub_1404D3EA0 (1404D418C / 1404D41A7): log of the search result before the teleport
	if(Find == FALSE)
	{
		g_Log.Add("UseSkillTeleport Find = FALSE iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
	}

	else
	{
		g_Log.Add("UseSkillTeleport Find = TRUE iIndex :%d Name:%s", lpObj->m_Index, lpObj->Name);
	}

	gObjTeleportMagicUse(lpObj->m_Index, addx, addy);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D4210: original skill/death operation with validated participant slots before duration counters. Preserve original effects, distance and team policy.
int CIllusionTempleProcess_Renewal::UseSkillShieldBurn(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITR_Index) != lpObj || lpTargetObj == NULL || this->GetUser(lpTargetObj->m_nITR_Index) != lpTargetObj)
	{
		return FALSE;
	}
	if(gCheckSkillDistance(lpObj->m_Index, lpTargetObj->m_Index, 213) == FALSE)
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

// S22 IGC.GameServer_R_dump.exe sub_1404D4290: same BF02 skill result and viewport fanout; initialize the full packet and bind the caster once.
void CIllusionTempleProcess_Renewal::SendUseSkillResult(int nIndex, int nTargetIndex, WORD wSkillNumber, BYTE btResult)
{
	if(ObjectMaxRange(nIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpCaster = &gObj[nIndex];
	PMSG_ILLUSION_TEMPLE_USE_MAGIC_RESULT pResult{};
	PHeadSubSetB((LPBYTE)&pResult, 0xBF, 0x02, sizeof(pResult)); // dump 1404D42C5: ITR keeps BF:02 (BF:67 is the league one)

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

	g_Log.Add("[ ITR ] SendUseSkillResult Success:[%d], Index:[%d], Target:[%d], Skill:[%d] ",
			  btResult, nIndex, nTargetIndex, wSkillNumber);
}

// S22 IGC.GameServer_R_dump.exe sub_1404D4370: original routine and checked slot boundary; exact entry verified in NativeGS bounded/full disassembly.
void CIllusionTempleProcess_Renewal::ITRUserDie(LPOBJ lpObj)
{
	if(lpObj == NULL || this->GetUser(lpObj->m_nITR_Index) != lpObj)
	{
		return;
	}
	if(lpObj->m_nITR_Index == -1)
	{
		return;
	}

	if(this->m_UserData[lpObj->m_nITR_Index].m_nIndex != lpObj->m_Index)
	{
		return;
	}

	this->DropRelicsItem(lpObj->m_Index, 1);

	if(this->m_UserData[lpObj->m_nITR_Index].m_dwSkillProdectionTime != 0)
	{
		this->m_UserData[lpObj->m_nITR_Index].m_dwSkillProdectionTime = 0;
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_TEMPLE_PROTECTION);
		this->Send_ITR_SkillEnd(lpObj, 210);
	}

	if(this->m_UserData[lpObj->m_nITR_Index].m_dwSkillRestraintTime != 0)
	{
		this->m_UserData[lpObj->m_nITR_Index].m_dwSkillRestraintTime = 0;
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_RESTRICTION);
		this->Send_ITR_SkillEnd(lpObj, 211);
	}
}

void CIllusionTempleProcess_Renewal::GetOccupiedStoneCount(BYTE &byAllied, BYTE &byIllusion)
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

// S22 IGC.GameServer_R_dump.exe sub_1404D4510: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::CalCursetTempleResult()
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
		g_Log.Add("[ ITR ] (%d) Result (WinTeam: %d)(Score:[%d][%d])", this->m_nTempleNumber + 1, this->m_btWinTeam, byAlliedCnt, byIllusionCnt);
	}

	else
	{
		g_Log.Add("[ ITR ] (%d) Result (Team: %d)(Score:[%d][%d]) byWinnerGuildIndex :%d,byLoseGuildIndex : %d ", this->m_nTempleNumber + 1, this->m_btWinTeam, byAlliedCnt, byIllusionCnt, byWinnerGuildIndex, byLoseGuildIndex);
		this->m_bNobodyWinLose = true;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D49D0: claim one current winning user reward; original item14:236+temple, configured expiry/source3, integration points, coin6 and Gens amount.
void CIllusionTempleProcess_Renewal::DropITR_RewardBox(int nIndex)
{
	if(!ObjectMaxRange(nIndex))
	{
		return;
	}

	LPOBJ lpUser = &gObj[nIndex];
	if(this->GetUser(lpUser->m_nITR_Index) != lpUser || lpUser->Connected != PLAYER_PLAYING)
	{
		return;
	}

	if(this->GetIllusionTempleState() != 3)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITR_Index].m_btTeam == 0xFF)
	{
		return;
	}

	if(this->m_btWinTeam == 0xFF)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITR_Index].m_btTeam != this->m_btWinTeam)
	{
		return;
	}

	if(this->m_UserData[lpUser->m_nITR_Index].m_bReward == true)
	{
		return;
	}

	this->m_UserData[lpUser->m_nITR_Index].m_bReward = true;

	_stGremoryCaseItem stItem{};
	stItem.btStorageType = GC_STORAGE_CHARACTER;
	stItem.btRewardSource = GC_REWARD_ILLUSION_TEMPLE;
	stItem.wItemID = ItemGetNumberMake(14, this->m_nTempleNumber + 236);

	g_GremoryCase.GDReqAddItemToGremoryCase(nIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_ILLUSION_TEMPLE));

	// dump DropITR_RewardBox: integration points of the master level winners (the energy elf gets the average points of
	// the party, counted once per game), then the mastery boxes of the temple
	if(this->m_bPartyPointCalc == false)
	{
		g_EventMapPoint.GetPartyPoint(lpUser, this->m_iPartyPointSum, this->m_iPartyPointCount);
		this->m_bPartyPointCalc = true;
	}

	if(g_EventMapPoint.IsPointUser(lpUser) == true)
	{
		if(g_EventMapPoint.IsEnergyElf(nIndex) == true && this->m_iPartyPointCount > 0)
		{
			g_EventMapPoint.AddUserPoint(lpUser, this->m_iPartyPointSum / this->m_iPartyPointCount, "IT_R][EnergyElf");
		}

		g_EventMapPoint.AddUserPoint(lpUser, g_EventMapPoint.GetPoint(EVENTMAP_PNT_IT_WINNING), "IT_R][winner");
		g_EventMapPoint.GiveReward(lpUser, EVENTMAP_POINT_ILLUSIONTEMPLE, this->m_nTempleNumber, GC_REWARD_ILLUSION_TEMPLE, "IT");
	}

	g_Log.Add("[ ITR ][DropITR_RewardBox]Index:%d,Name:%s,Acc:%s", nIndex, lpUser->Name, lpUser->AccountID);

	g_EventMapPoint.ResetPoint(lpUser);
	// Native AddCoin140316250 receives6: the SDK CashShop maps6 to CoinAddIT.
	g_CashShop.AddCoin(lpUser, EVENT_CW);

	if(g_IT_Event.m_iITR_WinContributeReward > 0) // dump DropITR_RewardBox: gens contribution of the winners
	{
		g_GensSystem.AddContributePoint(lpUser, g_IT_Event.m_iITR_WinContributeReward);
	}
}

void CIllusionTempleProcess_Renewal::SendAllUserAnyMsg(char *lpMsg)
{
	PMSG_NOTICE pNotice;
	TNotice::MakeNoticeMsg(&pNotice, 0, lpMsg);

	for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		if (gObj[i].Connected == PLAYER_PLAYING && gObj[i].Type == OBJ_USER)
		{
			if (!DG_MAP_RANGE(gObj[i].MapNumber))
			{
				IOCP.DataSend(i, (LPBYTE)&pNotice, pNotice.h.size);
			}
		}
	}
}

int CIllusionTempleProcess_Renewal::GetRealRemainTimeMin()
{
	if (this->GetIllusionTempleState() != 0)
	{
		return 0;
	}

	return this->m_nRemainTimeMin;
}

BOOL CIllusionTempleProcess_Renewal::CheckSkillProdection(int iIllusionTempleIndex)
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

BOOL CIllusionTempleProcess_Renewal::CheckSkillRestraint(int iIllusionTempleIndex)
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


// S22 IGC.GameServer_R_dump.exe sub_1404D5030: actual serialized BF04 row count; existing72-byte BD03 ranking, zero reserved bytes, one current-player role per row.
void CIllusionTempleProcess_Renewal::SendITRResult()
{
	PMSG_ITR_RESULT pMsg{};
	PMSG_ITR_USER_ADD_EXP pAddExpMsg{};
	int nOffset = 0;
	char SendByte[256]{};

	pMsg.btUserCount = 0;
	pMsg.byWinTeamIndex = this->m_btWinTeam;
	pMsg.btAlliedPoint = this->m_byAlliedTeamPoint;
	pMsg.btIllusionPoint = this->m_byIllusionTeamPoint;

	nOffset = sizeof(PMSG_ITR_RESULT);

	for(int j = 0; j < 10; j++)
	{
		LPOBJ lpUser = this->GetUser(j);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}
		if(this->m_UserData[j].m_nIndex != -1)
		{
			if(lpUser->Connected > PLAYER_LOGGED)
			{
				memcpy(pAddExpMsg.GameID, lpUser->Name, MAX_ACCOUNT_LEN);
				pAddExpMsg.btMapNumber = this->m_nTempleNumber + 45;
				pAddExpMsg.btTeam = this->m_UserData[j].m_btTeam;
				pAddExpMsg.btClass = lpUser->Class;
				pAddExpMsg.btUserKillCount = this->m_UserData[j].m_btUserKillCount;

				memcpy(&SendByte[nOffset], &pAddExpMsg, sizeof(pAddExpMsg));
				nOffset += sizeof(PMSG_ITR_USER_ADD_EXP);
				pMsg.btUserCount++;

				g_Log.Add("[ ITR ] MAP:(%d) ITR Result  (Account:%s, Name:%s, G.Name:%s Team:%d, Class:%d, UserKillCount:%d,InvalidationCount:%d,OccupiedCount:%d)",
						  this->m_nTempleNumber + 1, lpUser->AccountID, lpUser->Name, lpUser->m_PlayerData->GuildName,
						  this->m_UserData[j].m_btTeam, lpUser->m_PlayerData->DbClass, this->m_UserData[j].m_btUserKillCount, this->m_UserData[j].m_byInvalidationCount,
						  this->m_UserData[j].m_byOccupiedCount);
			}
		}
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x04, nOffset);
	memcpy(SendByte, &pMsg, sizeof(PMSG_ITR_RESULT));

	for(int i = 0; i < 10; i++)
	{
		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
		{
			continue;
		}
		if(this->m_UserData[i].m_btTeam != 0xFF &&
		   this->m_UserData[i].m_nIndex != -1 &&
		   lpUser->Connected > PLAYER_LOGGED)
		{
			IOCP.DataSend(this->m_UserData[i].m_nIndex, (LPBYTE)SendByte, pMsg.h.size);
		}
	}

	// dump 1404D5230: IllusionTemple_Renewal.xml SaveRankingPoint, one BD:03 per user to the ExDataServer
	if(g_IT_Event.m_bITR_SaveRankingPoint == true)
	{
		for(int i = 0; i < 10; i++)
		{
			LPOBJ lpUser = this->GetUser(i);
			if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
			{
				continue;
			}
			if(this->m_UserData[i].m_btTeam == 0xFF || ObjectMaxRange(this->m_UserData[i].m_nIndex) == false ||
			   lpUser->Connected <= PLAYER_LOGGED)
			{
				continue;
			}

			PMSG_REQ_SAVE_ITR_RANKING pRank{};

			memset(&pRank, 0, sizeof(pRank));
			PHeadSubSetB((LPBYTE)&pRank, 0xBD, 0x03, sizeof(pRank));
			memcpy(pRank.AccountID, lpUser->AccountID, MAX_ACCOUNT_LEN);
			memcpy(pRank.GameID, lpUser->Name, MAX_ACCOUNT_LEN);
			pRank.ServerCode = g_ConfigRead.server.GetGameServerCode();
			pRank.i64TotalScore = (this->m_UserData[i].m_btTeam == 0) ? this->m_byAlliedTeamPoint : this->m_byIllusionTeamPoint;
			pRank.Class = lpUser->Class << 4;
			pRank.iTempleNumber = this->m_nTempleNumber + 1;
			pRank.iUserKillCount = this->m_UserData[i].m_btUserKillCount;
			pRank.iOccupiedCount = this->m_UserData[i].m_byOccupiedCount;
			pRank.iCursedStoneCount = this->m_UserData[i].m_byCursedStoneCount;
			pRank.iInvalidationCount = this->m_UserData[i].m_byInvalidationCount;
			pRank.bWin = (this->m_UserData[i].m_btTeam == this->m_btWinTeam);

			wsExDbCli.DataSend((char*)&pRank, pRank.h.size);
		}
	}

	for(int i = 0; i < 2; i++)
	{
		if(this->m_PartyTeam[i].nPartyIndex > -1)
		{
			gParty.ClearPartyAuthITR(this->m_PartyTeam[i].nPartyIndex);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404D53B0: preserve original state/reward/packet order; roster readers act only on the current temple user. Keep native timers and team policy.
void CIllusionTempleProcess_Renewal::MoveToStartPoint_WhenRoundBreak()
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
		   lpUser->MapNumber == this->m_nTempleNumber + 45)
		{
			if(this->m_UserData[i].m_btTeam == 0)
			{
				gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 148);
			}

			else if(this->m_UserData[i].m_btTeam == 1)
			{
				gObjMoveGate(this->m_UserData[i].m_nIndex, this->m_nTempleNumber + 154);
			}

			g_Log.Add("[ ITR ][ RoundBreak_Move2WaittingRoom] Round [%d] UserIndex :%d",
					  this->m_byITRRound, this->m_UserData[i].m_nIndex);
		}
	}
}

void CIllusionTempleProcess_Renewal::CalcKillCountByTeam(BYTE &byAlliedKillSum, BYTE &byIllusionKillSum)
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

void CIllusionTempleProcess_Renewal::ResetUserFlag_DoingRelicsThing(OBJECTSTRUCT *lpObj)
{
	if (!lpObj)
	{
		return;
	}

	g_Log.Add("[ ITR ][ResetUserFlag_DoingRelicsThing] NAME:%s, StoneState:%d, NPCTYPE:%d, GettingRelics:%d, RegisteringRelics:%d",
		lpObj->Name, lpObj->m_byITR_StoneState, lpObj->m_wITR_NpcType, lpObj->m_bITR_GettingRelics, lpObj->m_bITR_RegisteringRelics);

	lpObj->m_byITR_StoneState = 99;
	lpObj->m_wITR_NpcType = 0;
	lpObj->m_bITR_GettingRelics = 0;
	lpObj->m_bITR_RegisteringRelics = 0;
	lpObj->m_nITR_RelicsTick = 0;

}

void CIllusionTempleProcess_Renewal::CancleStoneStateProcess(WORD wNpcType, BYTE byState)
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

	this->Send_ITR_StoneInfo(0, wNpcType, SendState, nNpcIndex, byMapTagIndex);
}

int CIllusionTempleProcess_Renewal::GetRelicsUserIndex(OBJECTSTRUCT *lpObj)
{
	if (!lpObj)
	{
		return -1;
	}

	// dump sub_1404D5840 indexes m_UserData with the FindITRUser result without testing it; -1 (not a temple user) is
	// answered here instead of reading the entry before the array
	int nUserPos = this->FindITRUser(lpObj->m_Index);

	if (nUserPos == -1 || this->m_UserData[nUserPos].m_nRelicsInvenPos <= 0)
	{
		return -1;
	}

	return lpObj->m_Index;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D5880: 0xFF for a party < 0, 0xFD if the party is already registered, 0 and the
// first free slot, 0xFE if both slots are taken. The dump checks both conditions in one loop, so with slot 0 free and the
// same party in slot 1 it returns slot 0 and registers that party twice; the party check is kept before the free slot search
BYTE CIllusionTempleProcess_Renewal::FindEmptyPartySlot(int partyindex, BYTE &byEmptySlot)
{
	if (partyindex < 0)
	{
		return -1;
	}

	for (int i = 0; i < 2; i++)
	{
		if (this->m_PartyTeam[i].nPartyIndex == partyindex)
		{
			return -3;
		}
	}

	for (int i = 0; i < 2; i++)
	{
		if (this->m_PartyTeam[i].nPartyIndex == -1)
		{
			byEmptySlot = i;
			return 0;
		}
	}

	return -2;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D58C0: original routine and checked slot boundary; exact entry verified in NativeGS bounded/full disassembly.
BYTE CIllusionTempleProcess_Renewal::SetPartyTeam(BYTE bySlotOrder, int nPartyIdx, int nUserIndex)
{
	if(bySlotOrder >= 2 || nPartyIdx < 0)
	{
		return -3;
	}

	if(this->m_PartyTeam[bySlotOrder].nPartyIndex != -1)
	{
		return -4;
	}

	this->m_PartyTeam[bySlotOrder].nPartyIndex = nPartyIdx;
	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404D58F0: 0 when the party had a team (team slot reset to -1), 1 otherwise
BYTE CIllusionTempleProcess_Renewal::DeletePartyInfo(int partyindex)
{
	for (int i = 0; i < 2; i++)
	{
		if (this->m_PartyTeam[i].nPartyIndex == partyindex)
		{
			this->m_PartyTeam[i].nPartyIndex = -1;
			this->m_PartyTeam[i].nTeamIndex = -1;
			return 0;
		}
	}

	return 1;
}

BYTE CIllusionTempleProcess_Renewal::Find_SameParty(int partyindex, int &nUserIndex)
{
	if (partyindex < 0)
	{
		return -1;
	}

	for (int i = 0; i < 2; i++)
	{
		if (this->m_PartyTeam[i].nPartyIndex == partyindex)
		{
			return 0;
		}
	}

	return 1;
}

BYTE CIllusionTempleProcess_Renewal::Find_PartySlot(int partyindex, BYTE &bySlotNum)
{
	if (partyindex < 0)
	{
		return -1;
	}

	for (int i = 0; i < 2; i++)
	{
		if (this->m_PartyTeam[i].nPartyIndex == partyindex)
		{
			bySlotNum = i;
			return 0;
		}
	}

	return 1;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

// Local split of S22 IGC.GameServer_R_dump.exe sub_1404CE410 alternative
// branch: preserve per-class/team balancing, RNG and party creation. One
// validated current-player binding is shared by each member operation.
void CIllusionTempleProcess_Renewal::StartAlternativeMode()
{
	if(this->m_nUserCount < 2)
	{
		for(int nIndex = 0; nIndex < 10; nIndex++)
		{
			LPOBJ lpUser = this->GetUser(nIndex);
			if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING)
			{
				continue;
			}
			if(this->m_UserData[nIndex].m_nIndex != -1 && lpUser->Connected > PLAYER_LOGGED && lpUser->MapNumber == this->m_nTempleNumber + 45)
			{
				gObjMoveGate(this->m_UserData[nIndex].m_nIndex, 333);
				this->ClearUserData(nIndex);
			}
		}

		g_Log.Add("[ ITR ] (%d) Failed to Start ITR (UserCount: %d) (m_nRemainTimeMin:%d)(m_nRemainTimeMsec:%d)",
				  this->m_nTempleNumber + 1, this->m_nUserCount, this->m_nRemainTimeMin, this->m_nRemainTimeMsec);

		this->Set_ITRState(3);
		this->m_bITRRoundStartFail = true;
		return;
	}

	g_Log.Add("[IllusionTempleRenewal] (%d) IllusionTempleRenewal Quest Start (UserCount:%d)", this->m_nTempleNumber + 1, this->m_nUserCount);

	this->m_nAlliedUserCount = 0;
	this->m_nIllusionUserCount = 0;
	int iClassCount[2][MAX_TYPE_PLAYER];
	memset(iClassCount, 0, sizeof(iClassCount));

	int iParty[2] = {-1, -1};

	for(int i = 0; i < 10; i++)
	{
		int aIndex = this->m_UserData[i].m_nIndex;

		LPOBJ lpUser = this->GetUser(i);
		if(lpUser == NULL || lpUser->Connected != PLAYER_PLAYING || lpUser->Class < 0 || lpUser->Class >= MAX_TYPE_PLAYER)
		{
			continue;
		}

		int iClass = lpUser->Class;
		BYTE btTeam;

		if(iClassCount[0][iClass] == iClassCount[1][iClass])
		{
			btTeam = this->m_nAlliedUserCount == this->m_nIllusionUserCount ? rand() % 2 : (this->m_nAlliedUserCount > this->m_nIllusionUserCount);
		}

		else
		{
			btTeam = iClassCount[0][iClass] > iClassCount[1][iClass];
		}

		this->m_UserData[i].m_btTeam = btTeam;
		iClassCount[btTeam][iClass]++;

		if(iParty[btTeam] == -1 && lpUser->PartyNumber < 0)
		{
			iParty[btTeam] = gParty.Create(aIndex, lpUser->DBNumber, lpUser->Level);

			if(iParty[btTeam] == -1)
			{
				g_Log.Add("[ ITR ] (%d) Party Create Error, (Team: %d)", this->m_nTempleNumber + 1, btTeam);
			}

			lpUser->PartyNumber = iParty[btTeam];
		}

		else if(iParty[btTeam] >= 0 && gParty.Add(iParty[btTeam], aIndex, lpUser->DBNumber, lpUser->Level) >= 0)
		{
			lpUser->PartyNumber = iParty[btTeam];
		}

		else
		{
			g_Log.Add("[ ITR ] (%d) Party Add Error, (Team: %d)", this->m_nTempleNumber + 1, btTeam);
		}

		this->m_UserData[i].m_nPartyIdx = lpUser->PartyNumber;
		g_SendNPCInfo.SendITLNpcCoordinate(aIndex, this->m_nTempleNumber + 45);

		if(btTeam == 1)
		{
			gObjMoveGate(aIndex, this->m_nTempleNumber + 154);
			lpUser->m_Change = 405;
			this->m_nIllusionUserCount++;
			g_Log.Add("[Illusion Team] Name:%s, Map:%d", lpUser->Name, this->m_nTempleNumber + 1);
		}

		else
		{
			gObjMoveGate(aIndex, this->m_nTempleNumber + 148);
			lpUser->m_Change = 404;
			this->m_nAlliedUserCount++;
			g_Log.Add("[Allied Team] Name:%s, Map:%d", lpUser->Name, this->m_nTempleNumber + 1);
		}

		gObjViewportListProtocolCreate(lpUser);
	}

	for(int nG = 0; nG < 2; nG++)
	{
		this->m_PartyTeam[nG].nPartyIndex = iParty[nG];
		this->m_PartyTeam[nG].nTeamIndex = nG;

		if(iParty[nG] >= 0)
		{
			GSProtocol.CGPartyListAll(iParty[nG]);
		}
	}

	this->Set_ITRState(1);
}
