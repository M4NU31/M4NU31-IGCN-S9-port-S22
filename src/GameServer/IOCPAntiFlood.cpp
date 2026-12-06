//////////////////////////////////////////////////////////////////////
// IOCPAntiFlood.cpp
#include "stdafx.h"
#include "IOCPAntiFlood.h"
#include "configread.h"
#include "TLog.h"

CIOCPAntiFlood g_IOCPAntiFlood;

CIOCPAntiFlood::CIOCPAntiFlood()
{
	InitializeCriticalSection(&this->m_criti);
	this->m_i64ResetTick = GetTickCount64();
}

CIOCPAntiFlood::~CIOCPAntiFlood()
{
	DeleteCriticalSection(&this->m_criti);
}

bool CIOCPAntiFlood::IsFlood(const char * szIP)
{
	if (strcmp(szIP, "127.0.0.1") == 0)	// the dump never matches it (a new entry every time)
	{
		return false;
	}

	EnterCriticalSection(&this->m_criti);

	for (std::vector<ANTIFLOOD_IP_INFO>::iterator It = this->m_vtIP.begin(); It != this->m_vtIP.end(); It++)
	{
		if (strcmp(szIP, It->szIP) != 0)
		{
			continue;
		}

		if (It->bBlocked == true)
		{
			LeaveCriticalSection(&this->m_criti);
			g_Log.AddC(TColor::Red, "[Anti-FLOOD] Flood Detected IP: %s BLOCKED", szIP);
			return true;
		}

		if (++It->iCount > g_ConfigRead.antihack.AntiFloodConnectionLimit)
		{
			It->bBlocked = true;
			LeaveCriticalSection(&this->m_criti);
			g_Log.AddC(TColor::Red, "[Anti-FLOOD] Flood Detected IP: %s", szIP);
			return true;
		}

		LeaveCriticalSection(&this->m_criti);
		return false;
	}

	ANTIFLOOD_IP_INFO Info;
	memset(&Info, 0, sizeof(Info));
	strncpy(Info.szIP, szIP, sizeof(Info.szIP) - 1);
	Info.iCount = 1;
	Info.bBlocked = false;
	this->m_vtIP.push_back(Info);

	LeaveCriticalSection(&this->m_criti);
	return false;
}

void CIOCPAntiFlood::RemoveIP(const char * szIP)
{
	EnterCriticalSection(&this->m_criti);

	for (std::vector<ANTIFLOOD_IP_INFO>::iterator It = this->m_vtIP.begin(); It != this->m_vtIP.end(); It++)
	{
		if (strcmp(szIP, It->szIP) == 0 && It->iCount > 0)
		{
			It->iCount--;
		}
	}

	LeaveCriticalSection(&this->m_criti);
}

void CIOCPAntiFlood::Run()
{
	if (GetTickCount64() - this->m_i64ResetTick <= ANTIFLOOD_RESET_TIME)
	{
		return;
	}

	this->m_i64ResetTick = GetTickCount64();

	EnterCriticalSection(&this->m_criti);

	for (std::vector<ANTIFLOOD_IP_INFO>::iterator It = this->m_vtIP.begin(); It != this->m_vtIP.end(); It++)
	{
		It->iCount = 0;
		It->bBlocked = false;
	}

	LeaveCriticalSection(&this->m_criti);
}
