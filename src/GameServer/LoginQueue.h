//////////////////////////////////////////////////////////////////////
// LoginQueue.h
// S22 login queue (dump CLoginQueue 1400B4380..1400B52B0, object 1410AE2C0): while the logged users fill OnlinePlayerCount a
// login (JG 01) or a map server move (JG 0x7B) waits; every queued user gets its place and the expected minutes (C1 C3:3B),
// the first one goes on when a slot frees. GameServer.ini [LoginQueue] MinQueueTime / MaxQueueTime / QueueDebugLog.
#ifndef LOGINQUEUE_H
#define LOGINQUEUE_H

#pragma once

#include <vector>
#include "prodef.h"
#include "SProtocol.h"

enum LOGIN_QUEUE_TYPE
{
	LOGIN_QUEUE_ACCOUNT = 0,	// JGPAccountRequest: GCJoinResult when it goes on
	LOGIN_QUEUE_MAPSVRAUTH = 1,	// JGAnsMapSvrAuth: the kept answer goes on (dump 1400B50C0)
};

struct LOGIN_QUEUE_INFO	// dump entry of 0xD0 bytes
{
	int iPosition;	// 0: place in the queue, 1 the first
	int iPrevPosition;	// 4: place before the last move (the delay is only counted while it does not change)
	BYTE btType;	// 8: LOGIN_QUEUE_TYPE
	ULONGLONG ui64QueueTick;	// 10: GetTickCount64 when it entered
	int aIndex;	// 18 (dump: the object)
	PMSG_ANS_MAPSVRAUTH MapSvrAuth;	// 20: the JG 0x7B answer of LOGIN_QUEUE_MAPSVRAUTH
};

#pragma pack (1)
struct PMSG_LOGIN_QUEUE_INFO	// C1:C3:3B, GS -> client, 12 bytes (dump 140621590)
{
	PBMSG_HEAD2 h;	// C1:C3:3B
	int iPosition;	// 4: place in the queue
	int iWaitTime;	// 8: expected minutes
};
#pragma pack ()

class CLoginQueue
{
public:

	CLoginQueue();
	virtual ~CLoginQueue();

	void Init();
	void Run();
	int Add(int aIndex, BYTE btType, PMSG_ANS_MAPSVRAUTH * lpMsg);
	void Delete(int aIndex);
	int GetLoggedUserCount();
	int GetQueueUserCount();
	void JGAnsQueueInfo(struct PMSG_ANS_CONN_WAIT_TIME * lpMsg);	// dump 1400B4530 (JoinServer 0x90)

private:

	bool IsInQueue(int aIndex);
	void Process();
	int GetWaitTime(int aIndex);
	void UpdatePositions();
	void SendInfo(int aIndex, int iPosition, int iWaitTime);
	void GJSendQueueInfo();

	CRITICAL_SECTION m_Critical;	// dump +0x20
	std::vector<LOGIN_QUEUE_INFO> m_vtQueue;	// dump +0x08
	ULONGLONG m_ui64PositionTick;	// dump 1410AE308: positions every 15 seconds
	ULONGLONG m_ui64JoinServerTick;	// dump 1410AE310: JoinServer C1 90 every 30 minutes
	float m_fAverageMinutes;	// dump 1410AE318: minutes a place takes, from the JoinServer 0x90 answer (1400B4530)
};

extern CLoginQueue g_LoginQueue;

#endif
