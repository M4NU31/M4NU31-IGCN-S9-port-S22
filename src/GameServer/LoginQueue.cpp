//////////////////////////////////////////////////////////////////////
// LoginQueue.cpp
#include "stdafx.h"
#include "LoginQueue.h"
#include "SProtocol.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "giocp.h"
#include "winutil.h"
#include "protocol.h"
#include "wsJoinServerCli.h"
#include "GameMain.h"
#include <math.h>
#include <limits.h>

CLoginQueue g_LoginQueue;

static_assert(sizeof(PMSG_LOGIN_QUEUE_INFO) == 12, "PMSG_LOGIN_QUEUE_INFO must be 12 bytes");

// dump 1400B4380
CLoginQueue::CLoginQueue()
{
	InitializeCriticalSection(&this->m_Critical);
	this->m_ui64PositionTick = 0;
	this->m_ui64JoinServerTick = 0;
	this->m_fAverageMinutes = 0.0f;
}

CLoginQueue::~CLoginQueue()
{
	DeleteCriticalSection(&this->m_Critical);
}

// dump 1400B4440 (from GJServerLogin 14063DDA2)
void CLoginQueue::Init()
{
	this->m_ui64PositionTick = GetTickCount64();
	this->m_ui64JoinServerTick = GetTickCount64();
	this->m_vtQueue.clear();
	this->GJSendQueueInfo();
}

// dump 1400B4480 (the 1 second timer 140538CA2)
void CLoginQueue::Run()
{
	if (GetTickCount64() - this->m_ui64PositionTick >= 15000)
	{
		this->m_ui64PositionTick = GetTickCount64();
		this->UpdatePositions();
	}

	if (GetTickCount64() - this->m_ui64JoinServerTick >= 1800000)
	{
		this->m_ui64JoinServerTick = GetTickCount64();
		this->GJSendQueueInfo();
	}

	this->Process();
}

// dump 1400B44F0: GJ C1 03 90
void CLoginQueue::GJSendQueueInfo()
{
	PBMSG_HEAD pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x90, sizeof(pMsg));
	wsJServerCli.DataSend((char *)&pMsg, pMsg.size);
}

// dump 1400B4530: the JoinServer 0x90 answer (IGC.DataServer 14006CEF0, IGC_GetAverageConnWaitTime) is the minutes a place takes
void CLoginQueue::JGAnsQueueInfo(PMSG_ANS_CONN_WAIT_TIME * lpMsg)
{
	this->m_fAverageMinutes = lpMsg->fAverageMinutes;
}

// S22 IGC.GameServer_R_dump.exe sub_1406826D0 (UpdateInfoBar 140D96F80): logged users that are not bots nor in the queue
int CLoginQueue::GetLoggedUserCount()
{
	int iCount = 0;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Type == OBJ_USER && lpObj->Connected >= PLAYER_LOGGED && lpObj->m_PlayerData->ISBOT == false && lpObj->m_bInLoginQueue == false)
		{
			iCount++;
		}
	}

	return iCount;
}

// dump 140D96F70
int CLoginQueue::GetQueueUserCount()
{
	EnterCriticalSection(&this->m_Critical);
	int iCount = (int)this->m_vtQueue.size();
	LeaveCriticalSection(&this->m_Critical);

	return iCount;
}

// dump 1400B49A0
bool CLoginQueue::IsInQueue(int aIndex)
{
	EnterCriticalSection(&this->m_Critical);

	for (size_t i = 0; i < this->m_vtQueue.size(); i++)
	{
		if (this->m_vtQueue[i].aIndex == aIndex)
		{
			LeaveCriticalSection(&this->m_Critical);
			return true;
		}
	}

	LeaveCriticalSection(&this->m_Critical);
	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_1400B4540: 0 the login goes on, 1 queued, -1 not a logged user, -2 already in the queue
int CLoginQueue::Add(int aIndex, BYTE btType, PMSG_ANS_MAPSVRAUTH * lpMsg)
{
	this->Process();

	if (aIndex < g_ConfigRead.server.GetObjectStartUserIndex() || ObjectMaxRange(aIndex) == false)
	{
		return -1;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_LOGGED)
	{
		return -1;
	}

	if (lpObj->m_bInLoginQueue == true)
	{
		g_Log.Add("[LoginQueue] [%s][%d] Error -> Account Already in Queue #1", lpObj->AccountID, aIndex);
		return -2;
	}

	if (this->IsInQueue(aIndex) == true)
	{
		g_Log.Add("[LoginQueue] [%s][%d] Error -> Account Already in Queue #2", lpObj->AccountID, aIndex);
		return -2;
	}

	EnterCriticalSection(&this->m_Critical);

	if (this->GetLoggedUserCount() < g_ConfigRead.server.GetObjectMaxOnlineUser())
	{
		g_Log.Add("[LoginQueue] [%s][%d] Allow Account Login", lpObj->AccountID, aIndex);
		LeaveCriticalSection(&this->m_Critical);
		return 0;
	}

	LOGIN_QUEUE_INFO Info;

	memset(&Info, 0, sizeof(Info));
	Info.iPosition = (int)this->m_vtQueue.size() + 1;
	Info.iPrevPosition = Info.iPosition;
	Info.btType = (lpMsg != NULL) ? btType : LOGIN_QUEUE_ACCOUNT;
	Info.aIndex = aIndex;

	if (lpMsg != NULL)
	{
		memcpy(&Info.MapSvrAuth, lpMsg, sizeof(Info.MapSvrAuth));
	}

	Info.ui64QueueTick = GetTickCount64();
	lpObj->m_bInLoginQueue = true;
	this->m_vtQueue.push_back(Info);

	int iWaitTime = this->GetWaitTime(aIndex);

	LeaveCriticalSection(&this->m_Critical);

	this->SendInfo(aIndex, Info.iPosition, iWaitTime);
	g_Log.Add("[LoginQueue] [%s][%d] Add To LoginQueue [Count: %d]", lpObj->AccountID, aIndex, this->GetQueueUserCount());
	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1400B48A0 (also gObjDel sub_140665717): remove a queued index; local invalid-index cleanup.
void CLoginQueue::Delete(int aIndex)
{
	EnterCriticalSection(&this->m_Critical);

	for (std::vector<LOGIN_QUEUE_INFO>::iterator it = this->m_vtQueue.begin(); it != this->m_vtQueue.end(); it++)
	{
		if (it->aIndex != aIndex)
		{
			continue;
		}

		this->m_vtQueue.erase(it);

		if (aIndex >= g_ConfigRead.server.GetObjectStartUserIndex() && ObjectMaxRange(aIndex) == true)
		{
			LPOBJ lpObj = &gObj[aIndex];

			lpObj->m_bInLoginQueue = false;
			LeaveCriticalSection(&this->m_Critical);

			this->UpdatePositions();
			g_Log.Add("[LoginQueue] [%s][%d] Delete From LoginQueue [Count: %d]", lpObj->AccountID, aIndex, this->GetQueueUserCount());
		}
		else
		{
			LeaveCriticalSection(&this->m_Critical);

			this->UpdatePositions();
			g_Log.Add("[LoginQueue] [%d] Removed invalid queued index [Count: %d]", aIndex, this->GetQueueUserCount());
		}

		return;
	}

	LeaveCriticalSection(&this->m_Critical);
}

// S22 IGC.GameServer_R_dump.exe sub_1400B4CE0: first queued user proceeds when a slot is free; local bounds correction before object access.
void CLoginQueue::Process()
{
	if (this->GetLoggedUserCount() >= g_ConfigRead.server.GetObjectMaxOnlineUser())
	{
		return;
	}

	EnterCriticalSection(&this->m_Critical);

	if (this->m_vtQueue.empty() == true)
	{
		LeaveCriticalSection(&this->m_Critical);
		return;
	}

	LOGIN_QUEUE_INFO Info = this->m_vtQueue.front();
	int aIndex = Info.aIndex;

	LeaveCriticalSection(&this->m_Critical);

	// Local correction: the native/old SDK branch reads the slot even when its bound check fails.
	if (aIndex < g_ConfigRead.server.GetObjectStartUserIndex() || ObjectMaxRange(aIndex) == false)
	{
		this->Delete(aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	bool bInvalid = lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_LOGGED;
	bool bInQueue = lpObj->m_bInLoginQueue;

	this->Delete(aIndex);

	if (bInQueue == false || bInvalid == true)
	{
		return;
	}

	lpObj->m_bInLoginQueue = false;

	if (Info.btType == LOGIN_QUEUE_MAPSVRAUTH)
	{
		JGAnsMapSvrAuthJoin(aIndex, &Info.MapSvrAuth, true);
	}
	else
	{
		GSProtocol.GCJoinResult(1, aIndex);
	}

	this->UpdatePositions();
	g_Log.Add("[LoginQueue] [%s][%d] Queued Account Login OK [Count: %d]", lpObj->AccountID, aIndex, this->GetQueueUserCount());
}

// dump 1400B4A10: expected minutes = average * place + the minutes waited by the ones before, plus the delay of the user while its
// place did not change; MinQueueTime / MaxQueueTime (-1 off), at least 1
int CLoginQueue::GetWaitTime(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].m_bInLoginQueue == false)
	{
		return 0;
	}

	int iPosition = 1;
	int iTotalWait = 0;
	int iUserWait = 0;
	int iDelay = 0;
	float fAverage = roundf(this->m_fAverageMinutes);

	for (size_t i = 0; i < this->m_vtQueue.size(); i++)
	{
		LOGIN_QUEUE_INFO * lpInfo = &this->m_vtQueue[i];

		iTotalWait += (int)((GetTickCount64() - lpInfo->ui64QueueTick) / 60000);

		if (lpInfo->aIndex != aIndex)
		{
			continue;
		}

		if (lpInfo->iPosition == lpInfo->iPrevPosition)
		{
			float fRound = this->m_fAverageMinutes * 60000.0f;
			int iRounds = (fRound > 0.0f) ? (int)((float)(GetTickCount64() - lpInfo->ui64QueueTick) / fRound) : INT_MIN;	// 0 average: the dump divides by 0

			iUserWait = (int)((GetTickCount64() - lpInfo->ui64QueueTick) / 60000);
			iDelay = (iRounds > 0) ? (int)((float)iUserWait - fAverage) : -iUserWait;
		}

		iPosition = lpInfo->iPosition;
		break;
	}

	int iWaitTime = (int)(fAverage * (float)iPosition + (float)(iTotalWait - iUserWait) + (float)iDelay);

	if (g_ConfigRead.server.GetMinQueueTime() != -1 && iWaitTime < g_ConfigRead.server.GetMinQueueTime())
	{
		iWaitTime = g_ConfigRead.server.GetMinQueueTime();
	}

	if (g_ConfigRead.server.GetMaxQueueTime() != -1 && iWaitTime > g_ConfigRead.server.GetMaxQueueTime())
	{
		iWaitTime = g_ConfigRead.server.GetMaxQueueTime();
	}

	if (iWaitTime < 1)
	{
		iWaitTime = 1;
	}

	if (g_ConfigRead.server.IsQueueDebugLog() == true)
	{
		g_Log.Add("[%s] Average: %f QueuePos: %d QueueDelayTime: %d TotalWaitTime: %d UserWaitTime: %d", gObj[aIndex].AccountID,
			this->m_fAverageMinutes, iPosition, iDelay, iTotalWait, iUserWait);
	}

	return iWaitTime;
}

// dump 1400B4F40: places from 1 in order, then the new place and minutes to each one
void CLoginQueue::UpdatePositions()
{
	struct QUEUE_SEND
	{
		int aIndex;
		int iPosition;
		int iWaitTime;
	};

	std::vector<QUEUE_SEND> vtSend;

	EnterCriticalSection(&this->m_Critical);

	for (size_t i = 0; i < this->m_vtQueue.size(); i++)
	{
		LOGIN_QUEUE_INFO * lpInfo = &this->m_vtQueue[i];
		int iPosition = (int)i + 1;

		if (lpInfo->iPosition != iPosition)
		{
			lpInfo->iPrevPosition = lpInfo->iPosition;
		}

		lpInfo->iPosition = iPosition;

		QUEUE_SEND Send = { lpInfo->aIndex, iPosition, this->GetWaitTime(lpInfo->aIndex) };
		vtSend.push_back(Send);
	}

	LeaveCriticalSection(&this->m_Critical);

	for (size_t i = 0; i < vtSend.size(); i++)
	{
		this->SendInfo(vtSend[i].aIndex, vtSend[i].iPosition, vtSend[i].iWaitTime);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140621590: queue position/minutes; local index bound before sending.
void CLoginQueue::SendInfo(int aIndex, int iPosition, int iWaitTime)
{
	if (aIndex < g_ConfigRead.server.GetObjectStartUserIndex() || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	PMSG_LOGIN_QUEUE_INFO pMsg{};

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x3B, sizeof(pMsg));
	pMsg.iPosition = iPosition;
	pMsg.iWaitTime = iWaitTime;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
