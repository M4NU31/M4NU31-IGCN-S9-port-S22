//////////////////////////////////////////////////////////////////////
// PlayerTop100_DS.cpp
#include "stdafx.h"
#include "PlayerTop100_DS.h"
#include "ExDBSubsystems.h"
#include "ServerEngine.h"
#include "winutil.h"

CPlayerTop100_DS g_PlayerTop100DS;

void CPlayerTop100_DS::InitInfo(PLAYER_TOP100_INFO * lpInfo)
{
	memset(lpInfo, 0, sizeof(PLAYER_TOP100_INFO));
	lpInfo->btRank = 0xFF;
	lpInfo->btClass = 0xFF;
}

// 140052730
CPlayerTop100_DS::CPlayerTop100_DS()
{
	for ( int i = 0; i < MAX_PLAYER_TOP100; i++ )
	{
		InitInfo(&this->m_Info[i]);
	}

	for ( int n = 0; n < MAX_PLAYER_TOP100_CLASS; n++ )
	{
		for ( int i = 0; i < MAX_PLAYER_TOP100; i++ )
		{
			InitInfo(&this->m_ClassInfo[n][i]);
		}
	}

	InitializeCriticalSection(&this->m_cs);
	this->m_ui64LastUpdateTime = 0;
	this->m_bLoaded = false;
}

// 1400527F0 / 140052830
CPlayerTop100_DS::~CPlayerTop100_DS()
{
	DeleteCriticalSection(&this->m_cs);
}

// 140052870
void CPlayerTop100_DS::Init()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	if ( this->Connect() == FALSE )
	{
		return;
	}

	this->m_ui64LastUpdateTime = GetTickCount64();
	this->LoadRanking();
	this->m_bLoaded = true;
}

// 1400528B0
BOOL CPlayerTop100_DS::Connect()
{
	if ( this->m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (TOP100)");
		return FALSE;
	}

	return TRUE;
}

// 140052960
void CPlayerTop100_DS::SecondProc()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	if ( this->m_bLoaded == false )
	{
		return;
	}

	if ( GetTickCount64() - this->m_ui64LastUpdateTime < PLAYER_TOP100_UPDATE_TIME )
	{
		return;
	}

	this->m_ui64LastUpdateTime = GetTickCount64();
	this->LoadRanking();
	this->SendRankingToAll();
}

// 1400529C0
void CPlayerTop100_DS::LoadRanking()
{
	EnterCriticalSection(&this->m_cs);

	this->m_iCount = 0;

	for ( int i = 0; i < MAX_PLAYER_TOP100; i++ )
	{
		InitInfo(&this->m_Info[i]);
	}

	for ( int n = 0; n < MAX_PLAYER_TOP100_CLASS; n++ )
	{
		this->m_iClassCount[n] = 0;

		for ( int i = 0; i < MAX_PLAYER_TOP100; i++ )
		{
			InitInfo(&this->m_ClassInfo[n][i]);
		}
	}

	this->m_DBQuery.ExecQuery("EXEC IGC_PlayerTop100_GetRanking");

	BYTE btRank = 1;

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		PLAYER_TOP100_INFO * lpInfo = &this->m_Info[this->m_iCount];

		lpInfo->btRank = btRank;
		this->m_DBQuery.GetAsString("Name", lpInfo->szName, sizeof(lpInfo->szName));
		this->m_DBQuery.GetAsString("GuildName", lpInfo->szGuildName, sizeof(lpInfo->szGuildName));
		lpInfo->btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo->iTotalLevel = this->m_DBQuery.GetAsInteger("TotalLevel");
		lpInfo->iResets = this->m_DBQuery.GetAsInteger("Resets");
		lpInfo->iGrandResets = this->m_DBQuery.GetAsInteger("GrandResets");
		lpInfo->wMapNumber = this->m_DBQuery.GetAsInteger("MapNumber");
		btRank++;
		this->m_iCount++;

		if ( this->m_iCount >= MAX_PLAYER_TOP100 )
		{
			break;
		}
	}

	this->m_DBQuery.Close();

	for ( int n = 0; n < MAX_PLAYER_TOP100_CLASS; n++ )
	{
		this->m_DBQuery.ExecQuery("EXEC IGC_PlayerTop100_GetClassRanking %d", n * 16);

		btRank = 1;

		while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
		{
			PLAYER_TOP100_INFO * lpInfo = &this->m_ClassInfo[n][this->m_iClassCount[n]];

			lpInfo->btRank = btRank;
			this->m_DBQuery.GetAsString("Name", lpInfo->szName, sizeof(lpInfo->szName));
			this->m_DBQuery.GetAsString("GuildName", lpInfo->szGuildName, sizeof(lpInfo->szGuildName));
			lpInfo->btClass = this->m_DBQuery.GetAsInteger("Class");
			lpInfo->iTotalLevel = this->m_DBQuery.GetAsInteger("TotalLevel");
			lpInfo->iResets = this->m_DBQuery.GetAsInteger("Resets");
			lpInfo->iGrandResets = this->m_DBQuery.GetAsInteger("GrandResets");
			lpInfo->wMapNumber = this->m_DBQuery.GetAsInteger("MapNumber");
			btRank++;
			this->m_iClassCount[n]++;

			if ( this->m_iClassCount[n] >= MAX_PLAYER_TOP100 )
			{
				break;
			}
		}

		this->m_DBQuery.Close();
	}

	LeaveCriticalSection(&this->m_cs);
}

// 140053120
void CPlayerTop100_DS::SendRankingToAll()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( ExDBIsLoggedGameServer(i) == false )
		{
			continue;
		}

		this->SendRanking(i);
		this->SendClassRanking(i);
	}
}

// 140053190: C2 FB:00
void CPlayerTop100_DS::SendRanking(int aIndex)
{
	PMSG_ANS_PLAYER_TOP100 pMsg;

	memset(&pMsg, 0, 0x0C);

	for ( int i = 0; i < MAX_PLAYER_TOP100; i++ )
	{
		InitInfo(&pMsg.m_Info[i]);
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0xFB, 0x00, sizeof(pMsg));

	EnterCriticalSection(&this->m_cs);
	pMsg.iCount = this->m_iCount;
	memcpy(pMsg.m_Info, this->m_Info, sizeof(pMsg.m_Info));
	LeaveCriticalSection(&this->m_cs);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140053280: C2 FB:01, one packet per class
void CPlayerTop100_DS::SendClassRanking(int aIndex)
{
	PMSG_ANS_PLAYER_TOP100 pMsg;

	memset(&pMsg, 0, 0x0C);

	for ( int i = 0; i < MAX_PLAYER_TOP100; i++ )
	{
		InitInfo(&pMsg.m_Info[i]);
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0xFB, 0x01, sizeof(pMsg));

	EnterCriticalSection(&this->m_cs);

	for ( int n = 0; n < MAX_PLAYER_TOP100_CLASS; n++ )
	{
		pMsg.iCount = this->m_iClassCount[n];
		pMsg.btClass = n;
		memcpy(pMsg.m_Info, this->m_ClassInfo[n], sizeof(pMsg.m_Info));

		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}

	LeaveCriticalSection(&this->m_cs);
}
