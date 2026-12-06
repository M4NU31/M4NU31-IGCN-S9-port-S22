//////////////////////////////////////////////////////////////////////
// PlayerTop100.cpp
#include "stdafx.h"
#include "PlayerTop100.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "GameMain.h"
#include "winutil.h"
#include "giocp.h"

CPlayerTop100 g_PlayerTop100;

static_assert(sizeof(PLAYER_TOP100_INFO) == 40, "PLAYER_TOP100_INFO must be 40 bytes");
static_assert(sizeof(PMSG_REQ_PLAYER_TOP100) == 4, "PMSG_REQ_PLAYER_TOP100 must be 4 bytes");
static_assert(sizeof(PMSG_PLAYER_TOP100) == 0xFAC, "PMSG_PLAYER_TOP100 must be 0xFAC bytes");
static_assert(sizeof(PMSG_REQ_PLAYER_TOP100_CLASS) == 5, "PMSG_REQ_PLAYER_TOP100_CLASS must be 5 bytes");

CPlayerTop100::CPlayerTop100()
{
	this->m_iCount = 0;

	for (int i = 0; i < MAX_PLAYER_TOP100; i++)
	{
		InitInfo(&this->m_Info[i]);
	}

	for (int n = 0; n < MAX_PLAYER_TOP100_CLASS; n++)
	{
		this->m_iClassCount[n] = 0;

		for (int i = 0; i < MAX_PLAYER_TOP100; i++)
		{
			InitInfo(&this->m_ClassInfo[n][i]);
		}
	}

	InitializeCriticalSection(&this->m_cs);
}

CPlayerTop100::~CPlayerTop100()
{
	DeleteCriticalSection(&this->m_cs);
}

void CPlayerTop100::InitInfo(PLAYER_TOP100_INFO * lpInfo)
{
	memset(lpInfo, 0, sizeof(PLAYER_TOP100_INFO));
	lpInfo->btRank = 0xFF;
	lpInfo->btClass = 0xFF;
}

void CPlayerTop100::GDReqRanking()
{
	PMSG_REQ_PLAYER_TOP100 pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFB, 0x00, sizeof(pMsg));
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CPlayerTop100::GDReqClassRanking()
{
	PMSG_REQ_PLAYER_TOP100 pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFB, 0x01, sizeof(pMsg));
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// the list is copied whole (count +8, 100 entries from +0xC), also sent every 5 minutes by the ExDataServer
void CPlayerTop100::DGAnsRanking(PMSG_PLAYER_TOP100 * lpMsg)
{
	EnterCriticalSection(&this->m_cs);
	this->m_iCount = lpMsg->iCount;
	memcpy(this->m_Info, lpMsg->m_Info, sizeof(this->m_Info));
	LeaveCriticalSection(&this->m_cs);
}

// one packet per class, class index at +5; stored like FB:00 in the class tables FA:22 reads (+0xFAC / +0xFEC)
void CPlayerTop100::DGAnsClassRanking(PMSG_PLAYER_TOP100 * lpMsg)
{
	if (lpMsg->btClass >= MAX_PLAYER_TOP100_CLASS)
	{
		return;
	}

	EnterCriticalSection(&this->m_cs);
	this->m_iClassCount[lpMsg->btClass] = lpMsg->iCount;
	memcpy(this->m_ClassInfo[lpMsg->btClass], lpMsg->m_Info, sizeof(this->m_ClassInfo[lpMsg->btClass]));
	LeaveCriticalSection(&this->m_cs);
}

void CPlayerTop100::SendList(int aIndex, BYTE btSub, int iCount, PLAYER_TOP100_INFO * lpInfo)
{
	PMSG_PLAYER_TOP100 pMsg;

	memset(&pMsg, 0, 0x0C);

	for (int i = 0; i < MAX_PLAYER_TOP100; i++)
	{
		InitInfo(&pMsg.m_Info[i]);
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0xFA, btSub, sizeof(pMsg));
	pMsg.iCount = iCount;
	memcpy(pMsg.m_Info, lpInfo, sizeof(pMsg.m_Info));

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CPlayerTop100::CGReqRanking(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)	// inferred: the VM check is not visible
	{
		return;
	}

	EnterCriticalSection(&this->m_cs);
	this->SendList(aIndex, 0x21, this->m_iCount, this->m_Info);
	LeaveCriticalSection(&this->m_cs);
}

void CPlayerTop100::CGReqClassRanking(int aIndex, PMSG_REQ_PLAYER_TOP100_CLASS * lpMsg)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)	// inferred: the VM check is not visible
	{
		return;
	}

	if (lpMsg->btClass >= MAX_PLAYER_TOP100_CLASS)
	{
		return;
	}

	EnterCriticalSection(&this->m_cs);
	this->SendList(aIndex, 0x22, this->m_iClassCount[lpMsg->btClass], this->m_ClassInfo[lpMsg->btClass]);
	LeaveCriticalSection(&this->m_cs);
}
