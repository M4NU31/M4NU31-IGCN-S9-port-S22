//////////////////////////////////////////////////////////////////////
// IOCPAntiFlood.h
// S22 anti-flood of the game server listen socket (dump CIOCPAntiFlood 14033C720..14033C900, AntiHack.ini [AntiFlood]):
// every accepted connection counts for its IP; an IP over ConnectionLimit is blocked until the counters reset (every
// 2 minutes); a successful account login takes one connection back.
#ifndef IOCPANTIFLOOD_H
#define IOCPANTIFLOOD_H

#pragma once

#define ANTIFLOOD_RESET_TIME	120000

struct ANTIFLOOD_IP_INFO	// dump 24 bytes
{
	char szIP[16];
	int iCount;
	bool bBlocked;
};

class CIOCPAntiFlood
{
public:
	CIOCPAntiFlood();
	virtual ~CIOCPAntiFlood();

	bool IsFlood(const char * szIP);	// dump 14033C7D0, called by the accept loop
	void RemoveIP(const char * szIP);	// dump 14033C900, account login
	void Run();	// dump 14033C770

private:
	std::vector<ANTIFLOOD_IP_INFO> m_vtIP;
	ULONGLONG m_i64ResetTick;
	CRITICAL_SECTION m_criti;
};

extern CIOCPAntiFlood g_IOCPAntiFlood;

#endif
