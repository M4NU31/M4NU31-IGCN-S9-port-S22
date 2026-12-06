//////////////////////////////////////////////////////////////////////
// PartyMatching.cpp
// S22: CPartyMatching (140059B30..14005AFCA) and CPartyMatchingDB (14005AFD0..14005D497) of the dump.
#include "stdafx.h"
#include "PartyMatching.h"
#include "GuildDB.h"
#include "EDSprotocol.h"
#include "ServerEngine.h"
#include "TLog.h"
#include "winutil.h"

CPartyMatching g_PartyMatching;			// 14029B788
CPartyMatchingDB g_PartyMatchingDB;		// 14029B7D8

// server code (channel) of a GameServer as stored by the party matching (ServerKind 1 -> 0xC7, 2 -> 0xC9, 3..5 -> 0xC8)
static int PartyMatchingServerCode(int iServerIndex, int iServerCode)
{
	switch ( g_ServerMng.GetServer(iServerIndex)->m_ServerKind )
	{
		case 1:
			return 0xC7;
		case 2:
			return 0xC9;
		case 3:
		case 4:
		case 5:
			return 0xC8;
	}

	return iServerCode;
}

// ---------------------------------------------------------------------------------------------------
// CPartyMatching

// 140059B30
CPartyMatching::CPartyMatching()
{
	this->m_iNextIndex = 0;
	this->Init();
}

// 140059BA0
CPartyMatching::~CPartyMatching()
{
	this->DeleteAllParty();
	DeleteCriticalSection(&this->m_criti);
}

// 140059BD0
void CPartyMatching::Init()
{
	this->m_pHead = NULL;
	this->m_pTail = NULL;
	this->m_iPartyCount = 0;
	InitializeCriticalSection(&this->m_criti);
}

// common tail of 140059BF0 / 14005A7C0: the party and its wait list are deleted
void CPartyMatching::DeletePartyWaitList(char * szLeaderName)
{
	_PARTY_MEMBER_WAIT_LIST stWaitList[10];

	g_PartyMatchingDB.DeletePartyMatchingList(szLeaderName);

	memset(stWaitList, 0, sizeof(stWaitList));
	int iCount = g_PartyMatchingDB.GetPartyMatchingWaitListForLeader(szLeaderName, stWaitList);

	this->DeleteParty(szLeaderName);
	g_PartyMatchingDB.DeleteParty(szLeaderName);

	if ( iCount > 0 && iCount < 10 )
	{
		for ( int i = 0; i < iCount; i++ )
		{
			g_PartyMatchingDB.DeleteWaitPartyMatchingList(stWaitList[i].szName);
		}
	}
}

// 140059BF0: parties without connected members unused for 30 days are deleted.
// The dump compares the last use time with now + 30 days and m_iFlag is never set, so nothing is deleted.
void CPartyMatching::Proc()
{
	EnterCriticalSection(&this->m_criti);

	PARTYMATCHING_PARTYDATA * lpParty = this->m_pHead;

	while ( lpParty != NULL )
	{
		PARTYMATCHING_PARTYDATA * lpNext = lpParty->m_pNext;

		if ( lpParty->m_iFlag == 1 )
		{
			BOOL bOnline = FALSE;

			for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
			{
				if ( lpParty->m_UserData[i].iUsedInfo == 1 && lpParty->m_UserData[i].iServerNumber != -1 )
				{
					bOnline = TRUE;
					break;
				}
			}

			if ( bOnline == FALSE && lpParty->m_LastUseTime > _time64(NULL) + 2592000 )
			{
				char szLeaderName[11];
				memcpy(szLeaderName, lpParty->m_UserData[0].szUserName, sizeof(szLeaderName));
				this->DeletePartyWaitList(szLeaderName);
			}
		}

		lpParty = lpNext;
	}

	LeaveCriticalSection(&this->m_criti);
}

// 140059D60
PARTYMATCHING_PARTYDATA * CPartyMatching::CreateParty(int iServerNumber, int iServerIndex, int iUserIndex, char * szLeaderName, int iLevel, BYTE btClass, BYTE btEnergyElf)
{
	if ( this->GetPartyDataByMaster(szLeaderName) != NULL )
	{
		return NULL;
	}

	EnterCriticalSection(&this->m_criti);

	this->m_pNew = (PARTYMATCHING_PARTYDATA *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(PARTYMATCHING_PARTYDATA));

	if ( this->m_pNew == NULL )
	{
		g_Log.Add(LOG_MAIN, "[PMATCHING][CreateParty]Leader:%s - Fail", szLeaderName);
		LeaveCriticalSection(&this->m_criti);
		return NULL;
	}

	PARTYMATCHING_PARTYUSERDATA * lpLeader = &this->m_pNew->m_UserData[0];

	lpLeader->iUsedInfo = 1;
	lpLeader->iUserConnected = 1;
	lpLeader->iServerNumber = iServerNumber;
	lpLeader->iUserIndex = iUserIndex;
	lpLeader->iServerIndex = iServerIndex;
	memcpy(lpLeader->szUserName, szLeaderName, 11);
	lpLeader->iLevel = iLevel;
	lpLeader->btClass = btClass;
	lpLeader->btEnergyElf = btEnergyElf;

	this->m_pNew->m_iUnk04 = 1;
	this->m_pNew->m_pNext = NULL;
	this->m_pNew->m_UserCount = 1;

	this->AddTail(this->m_pNew);
	this->m_iPartyCount++;

	if ( this->m_iNextIndex < 0 )
	{
		this->m_iNextIndex = 0;
	}

	this->m_pNew->m_PartyMatchingIndex = this->m_iNextIndex;
	this->m_pNew->m_LastUseTime = _time64(NULL);
	this->m_iNextIndex++;

	g_Log.Add(LOG_MAIN, "[PMATCHING][CreateParty]Leader:%s TotalPartyCnt:%d - Success", szLeaderName, this->m_iPartyCount);

	LeaveCriticalSection(&this->m_criti);

	return this->m_pNew;
}

// 140059F00
void CPartyMatching::DeleteParty(char * szLeaderName)
{
	char szName[11];
	memcpy(szName, szLeaderName, 10);
	szName[10] = 0;

	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		return;
	}

	EnterCriticalSection(&this->m_criti);

	PARTYMATCHING_PARTYDATA * lpPrev = lpParty->m_pPrev;
	PARTYMATCHING_PARTYDATA * lpNext = lpParty->m_pNext;

	if ( lpPrev == NULL )
	{
		if ( lpNext == NULL )
		{
			HeapFree(GetProcessHeap(), 0, lpParty);
			this->m_pHead = NULL;
			this->m_pTail = NULL;
			lpParty = NULL;
		}
		else
		{
			lpNext->m_pPrev = NULL;
			this->m_pHead = lpNext;
		}
	}
	else if ( lpNext == NULL )
	{
		lpPrev->m_pNext = NULL;
		this->m_pTail = lpPrev;
	}
	else
	{
		lpPrev->m_pNext = lpNext;
		lpNext->m_pPrev = lpPrev;
	}

	if ( lpParty != NULL )
	{
		HeapFree(GetProcessHeap(), 0, lpParty);
	}

	this->m_iPartyCount--;

	g_Log.Add(LOG_MAIN, "[PMATCHING][DelParty]Leader:%s, TotalPartyCnt:%d", szName, this->m_iPartyCount);

	LeaveCriticalSection(&this->m_criti);
}

// 14005A020: 0 = added, -1 = no party, -2 = party full, -4 = already in a party
int CPartyMatching::AddPartyMember(int iServerNumber, int iServerIndex, int iUserIndex, char * szMemberName, char * szLeaderName, int iLevel, BYTE btClass, BYTE btEnergyElf, BYTE btMuHelperAssist)
{
	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		return -1;
	}

	if ( this->GetPartyDataByMember(szMemberName) != NULL )
	{
		return -4;
	}

	if ( iServerIndex == -1 )
	{
		iServerNumber = -1;
	}
	else
	{
		iServerNumber = PartyMatchingServerCode(iServerIndex, iServerNumber);
	}

	EnterCriticalSection(&this->m_criti);

	// the dump does not stop the search of a free slot at the 5th slot
	int iSlot = -1;

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		if ( lpParty->m_UserData[i].iUsedInfo == 0 )
		{
			iSlot = i;
			break;
		}
	}

	if ( iSlot < 0 )
	{
		LeaveCriticalSection(&this->m_criti);
		return -2;
	}

	lpParty->m_UserCount++;

	PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[iSlot];

	lpUser->iUserConnected = 1;
	lpUser->iUsedInfo = 1;
	lpUser->iServerNumber = iServerNumber;
	lpUser->iServerIndex = iServerIndex;
	lpUser->iUserIndex = iUserIndex;
	memcpy(lpUser->szUserName, szMemberName, 11);
	lpUser->iLevel = iLevel;
	lpUser->btClass = btClass;
	lpUser->btEnergyElf = btEnergyElf;
	lpUser->btMuHelperAssist = btMuHelperAssist;

	LeaveCriticalSection(&this->m_criti);

	g_Log.Add(LOG_MAIN, "[PMATCHING][AddPartyMember]Leader:%s, Member:%s, MemberCnt:%d", szLeaderName, szMemberName, lpParty->m_UserCount);

	return 0;
}

// 14005A1C0: 0 = deleted, -1 = no party, -2 = not a member
int CPartyMatching::DelPartyMember(char * szMemberName, char * szLeaderName)
{
	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		return -1;
	}

	int iResult = -2;

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

		if ( lpUser->iUsedInfo == 1 && strcmp(lpUser->szUserName, szMemberName) == 0 )
		{
			lpParty->m_UserCount--;

			lpUser->iUsedInfo = 0;
			lpUser->iUserConnected = 0;
			lpUser->iServerNumber = -1;
			lpUser->iServerIndex = -1;
			lpUser->iUserIndex = -1;
			memset(lpUser->szUserName, 0, sizeof(lpUser->szUserName));

			g_Log.Add(LOG_MAIN, "[PMATCHING][DelPartyMember]Leader:%s, Member:%s, MemberCnt:%d", szLeaderName, szMemberName, lpParty->m_UserCount);
			iResult = 0;
			break;
		}
	}

	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005A2D0
PARTYMATCHING_PARTYDATA * CPartyMatching::GetPartyDataByMaster(char * szLeaderName)
{
	EnterCriticalSection(&this->m_criti);

	for ( PARTYMATCHING_PARTYDATA * lpParty = this->m_pHead; lpParty != NULL; lpParty = lpParty->m_pNext )
	{
		if ( strcmp(lpParty->m_UserData[0].szUserName, szLeaderName) == 0 )
		{
			LeaveCriticalSection(&this->m_criti);
			return lpParty;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return NULL;
}

// 14005A370
PARTYMATCHING_PARTYDATA * CPartyMatching::GetPartyDataByNumber(int iPartyMatchingIndex)
{
	EnterCriticalSection(&this->m_criti);

	for ( PARTYMATCHING_PARTYDATA * lpParty = this->m_pHead; lpParty != NULL; lpParty = lpParty->m_pNext )
	{
		if ( lpParty->m_PartyMatchingIndex == iPartyMatchingIndex )
		{
			LeaveCriticalSection(&this->m_criti);
			return lpParty;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return NULL;
}

// 14005A3F0
PARTYMATCHING_PARTYDATA * CPartyMatching::GetPartyDataByMember(char * szMemberName)
{
	EnterCriticalSection(&this->m_criti);

	for ( PARTYMATCHING_PARTYDATA * lpParty = this->m_pHead; lpParty != NULL; lpParty = lpParty->m_pNext )
	{
		for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
		{
			if ( strcmp(lpParty->m_UserData[i].szUserName, szMemberName) == 0 && lpParty->m_UserData[i].iUsedInfo == 1 )
			{
				LeaveCriticalSection(&this->m_criti);
				return lpParty;
			}
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return NULL;
}

// 14005A4C0
void CPartyMatching::AddTail(PARTYMATCHING_PARTYDATA * lpParty)
{
	EnterCriticalSection(&this->m_criti);

	lpParty->m_pPrev = this->m_pTail;
	lpParty->m_pNext = NULL;

	if ( this->m_pHead == NULL )
	{
		this->m_pHead = lpParty;
	}
	else
	{
		this->m_pTail->m_pNext = lpParty;
	}

	this->m_pTail = lpParty;

	LeaveCriticalSection(&this->m_criti);
}

// 14005A530
void CPartyMatching::DeleteAllParty()
{
	EnterCriticalSection(&this->m_criti);

	PARTYMATCHING_PARTYDATA * lpParty = this->m_pHead;

	while ( lpParty != NULL )
	{
		PARTYMATCHING_PARTYDATA * lpNext = lpParty->m_pNext;
		HeapFree(GetProcessHeap(), 0, lpParty);
		lpParty = lpNext;
	}

	this->m_pHead = NULL;
	this->m_pTail = NULL;
	this->m_iPartyCount = 0;

	LeaveCriticalSection(&this->m_criti);
}

// 14005A5B0: the member is in the party of the leader and on the server (channel) of the leader
BOOL CPartyMatching::IsMemberOnLeaderServer(char * szMemberName, char * szLeaderName)
{
	if ( szLeaderName == NULL || szMemberName == NULL )
	{
		return FALSE;
	}

	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		return FALSE;
	}

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		if ( strcmp(lpParty->m_UserData[i].szUserName, szMemberName) == 0 && lpParty->m_UserData[0].iServerNumber == lpParty->m_UserData[i].iServerNumber )
		{
			LeaveCriticalSection(&this->m_criti);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return FALSE;
}

// 14005A690: 1 = connected, 0 = not in the party slots, -1 = no party
int CPartyMatching::ConnectMember(char * szMemberName, int iServerNumber, int iServerIndex, int iUserIndex)
{
	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMember(szMemberName);

	if ( lpParty == NULL )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

		if ( strcmp(lpUser->szUserName, szMemberName) == 0 )
		{
			lpUser->iUserIndex = iUserIndex;
			lpUser->iServerNumber = PartyMatchingServerCode(iServerIndex, iServerNumber);
			lpUser->iServerIndex = iServerIndex;
			lpUser->iUserConnected = 1;
			lpParty->m_LastUseTime = _time64(NULL);

			g_Log.Add(LOG_MAIN, "[PMATCHING][ConnectMember]LeaderName:%s, ConnectMemberName:%s", lpParty->m_UserData[0].szUserName, szMemberName);

			LeaveCriticalSection(&this->m_criti);
			return 1;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return 0;
}

// S22 IGC.DataServer_dump.exe sub_14005A7C0. Local correction: match
// the originating backend before disconnecting; clear its transient user index too.
int CPartyMatching::DisconnectMember(char * szMemberName, int iServerIndex)
{
	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMember(szMemberName);

	if ( lpParty == NULL )
	{
		return -1;
	}

	char szLeaderName[11];
	memcpy(szLeaderName, lpParty->m_UserData[0].szUserName, 10);
	szLeaderName[10] = 0;

	int iResult = 0;
	BOOL bAllUnused = TRUE;

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

		if (strcmp(lpUser->szUserName, szMemberName) == 0 && lpUser->iServerIndex == iServerIndex)
		{
			lpUser->iUserIndex = -1;
			lpUser->iServerNumber = -1;
			lpUser->iServerIndex = -1;
			lpUser->iUserConnected = 0;
			lpParty->m_LastUseTime = _time64(NULL);

			g_Log.Add(LOG_MAIN, "[PMATCHING][DisConnectMember]LeaderName:%s, ConnectMemberName:%s", szLeaderName, szMemberName);
			iResult = 1;
		}

		if ( lpUser->iUsedInfo != 0 )
		{
			bAllUnused = FALSE;
		}
	}

	if ( lpParty->m_UserCount <= 0 || bAllUnused != FALSE )
	{
		this->DeletePartyWaitList(szLeaderName);
	}

	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// Local cleanup integration of S22 IGC.DataServer_dump.exe sub_1400672F0,
// sub_140030BC0 and sub_14005A7C0. No standalone native ServerDown method.
// EX entry owns m_UserDataLock; the party lock also protects the list traversal.
void CPartyMatching::ServerDown(int iServerIndex)
{
	EnterCriticalSection(&this->m_criti);

	for (PARTYMATCHING_PARTYDATA* lpParty = this->m_pHead; lpParty != NULL; lpParty = lpParty->m_pNext)
	{
		bool bChanged = false;

		for (int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++)
		{
			PARTYMATCHING_PARTYUSERDATA* lpUser = &lpParty->m_UserData[i];

			if (lpUser->iUsedInfo == 0 || lpUser->iServerIndex != iServerIndex)
			{
				continue;
			}

			lpUser->iUserIndex = -1;
			lpUser->iServerNumber = -1;
			lpUser->iServerIndex = -1;
			lpUser->iUserConnected = 0;
			lpParty->m_LastUseTime = _time64(NULL);
			bChanged = true;

			g_PartyMatchingDB.DisconnectPartyMember(lpParty->m_UserData[0].szUserName, lpUser->szUserName);
		}

		if (bChanged == true)
		{
			m_EXDSProtocol.SendPartyMemberList(lpParty->m_UserData[0].szUserName, FALSE);
		}
	}

	LeaveCriticalSection(&this->m_criti);
}

// 14005AB90: the leader is swapped with the first connected member (or with szNewLeaderName when bByName).
// szNewLeaderName receives the name of the new leader.
int CPartyMatching::ChangeLeader(char * szLeaderName, char * szNewLeaderName, BOOL bByName)
{
	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		return 0;
	}

	EnterCriticalSection(&this->m_criti);

	if ( strcmp(lpParty->m_UserData[0].szUserName, szLeaderName) != 0 )
	{
		LeaveCriticalSection(&this->m_criti);
		return 0;
	}

	int iSlot = -1;

	for ( int i = 1; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		if ( bByName != FALSE && strcmp(lpParty->m_UserData[i].szUserName, szNewLeaderName) != 0 )
		{
			continue;
		}

		if ( lpParty->m_UserData[i].iUserConnected == 1 && lpParty->m_UserData[i].iUsedInfo == 1 )
		{
			iSlot = i;
			break;
		}
	}

	if ( iSlot < 0 )
	{
		LeaveCriticalSection(&this->m_criti);
		return 0;
	}

	PARTYMATCHING_PARTYUSERDATA stNewLeader = lpParty->m_UserData[iSlot];
	PARTYMATCHING_PARTYUSERDATA * lpOldLeader = &lpParty->m_UserData[iSlot];

	*lpOldLeader = lpParty->m_UserData[0];
	lpOldLeader->btMuHelperAssist = 0;

	lpParty->m_UserData[0] = stNewLeader;
	lpParty->m_UserData[0].btMuHelperAssist = 0;

	memcpy(szNewLeaderName, stNewLeader.szUserName, 11);

	g_Log.Add(LOG_MAIN, "[PMATCHING][ChangeLeader]Leader: %s -> %s", lpOldLeader->szUserName, stNewLeader.szUserName);

	g_PartyMatchingDB.ChangePartyLeader(lpOldLeader->szUserName, stNewLeader.szUserName);
	g_PartyMatchingDB.UpdatePartyMatchingList(lpOldLeader->szUserName, stNewLeader.szUserName, stNewLeader.iServerNumber, (short)stNewLeader.iLevel, stNewLeader.btClass);

	if ( lpOldLeader->iServerNumber != lpParty->m_UserData[0].iServerNumber )
	{
		// A4:10 to the new leader and to the members on the server of the new leader
		m_EXDSProtocol.DGAnsAddRealPartyMember(lpParty->m_UserData[0].iUserIndex, lpParty->m_UserData[0].iUserIndex, lpParty->m_UserData[0].iServerIndex);

		for ( int i = 1; i < MAX_PARTYMATCHING_MEMBER; i++ )
		{
			PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

			if ( lpUser->iUserConnected != 0 && lpUser->iUsedInfo != 0 && lpUser->iServerIndex == stNewLeader.iServerIndex )
			{
				m_EXDSProtocol.DGAnsAddRealPartyMember(lpParty->m_UserData[0].iUserIndex, lpUser->iUserIndex, lpParty->m_UserData[0].iServerIndex);
			}
		}
	}

	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 14005AF20
int CPartyMatching::GetEnergyElfCount(char * szLeaderName)
{
	PARTYMATCHING_PARTYDATA * lpParty = this->GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		return 0;
	}

	int iCount = 0;

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		if ( lpParty->m_UserData[i].iUsedInfo == 1 && lpParty->m_UserData[i].btEnergyElf == 1 )
		{
			iCount++;
		}
	}

	LeaveCriticalSection(&this->m_criti);

	return iCount;
}

// ---------------------------------------------------------------------------------------------------
// CPartyMatchingDB

// 14005AFD0
CPartyMatchingDB::CPartyMatchingDB()
{
	InitializeCriticalSection(&this->m_criti);
}

// 14005B010
CPartyMatchingDB::~CPartyMatchingDB()
{
	DeleteCriticalSection(&this->m_criti);
}

// fetch + close of the procedures that only check for a row: 0 = row, -1 = none
int CPartyMatchingDB::ExecResult(CQuery * lpQuery)
{
	short sqlRet = lpQuery->Fetch();

	lpQuery->Close();

	if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
	{
		return -1;
	}

	return 0;
}

// 14005B050
BOOL CPartyMatchingDB::Connect()
{
	if ( this->m_ListDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (PARTY MATCHING)");
		return FALSE;
	}

	if ( this->m_PartyDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (PARTY)");
		return FALSE;
	}

	if ( this->m_MemberDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (PARTY MEMBER)");
		return FALSE;
	}

	this->DeleteAllPartyMatchingList();
	this->LoadPartyInfo();

	return TRUE;
}

// 14005B210: parties unused for 30 days are deleted (the dump compares with now + 30 days)
void CPartyMatchingDB::LoadPartyInfo()
{
	EnterCriticalSection(&this->m_criti);

	if ( this->m_PartyDB.ExecQuery("EXEC IGC_LoadPartyInfo") == FALSE )
	{
		this->m_PartyDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return;
	}

	short sqlRet = this->m_PartyDB.Fetch();

	while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		char szLeaderName[11] = { 0 };

		int iPartyId = this->m_PartyDB.GetAsInteger("Id");
		this->m_PartyDB.GetAsString("LeaderName", szLeaderName, 10);
		this->m_PartyDB.GetAsInteger("UserCount");
		__int64 iLastUse = this->m_PartyDB.GetAsInteger64("LastUseDateConvert");

		if ( iLastUse >= _time64(NULL) + 2592000 )
		{
			this->m_MemberDB.ExecQuery("EXEC IGC_DeleteParty '%s'", SQL_ESCAPE(szLeaderName));
		}
		else
		{
			this->m_MemberDB.ExecQuery("EXEC IGC_LoadPartyMemberInfo %d", iPartyId);

			short sqlMemberRet = this->m_MemberDB.Fetch();

			while ( sqlMemberRet != SQL_NO_DATA && sqlMemberRet != SQL_ERROR )
			{
				char szUserName[11] = { 0 };

				this->m_MemberDB.GetAsString("UserName", szUserName, 10);
				int iLevel = this->m_MemberDB.GetAsInteger("cLevel");
				int iClass = this->m_MemberDB.GetAsInteger("Class");
				int iIsLeader = this->m_MemberDB.GetAsInteger("IsLeader");
				int iEnergyElf = this->m_MemberDB.GetAsInteger("IsEnergyElf");
				int iMuHelperAssist = this->m_MemberDB.GetAsInteger("IsMuHelperAssist");

				if ( strcmp(szLeaderName, szUserName) == 0 && iIsLeader == 1 )
				{
					g_PartyMatching.CreateParty(-1, -1, -1, szLeaderName, iLevel, iClass, iEnergyElf);
				}
				else
				{
					g_PartyMatching.AddPartyMember(-1, -1, -1, szUserName, szLeaderName, iLevel, iClass, iEnergyElf, iMuHelperAssist);
				}

				sqlMemberRet = this->m_MemberDB.Fetch();
			}
		}

		this->m_MemberDB.Close();

		sqlRet = this->m_PartyDB.Fetch();
	}

	this->m_PartyDB.Close();
	LeaveCriticalSection(&this->m_criti);
}

// 14005B510: 0 = found (szLeaderName), -1 = none
int CPartyMatchingDB::GetRandomParty(int iLevel, BYTE btGensType, BYTE btEnergyElf, char * szLeaderName)
{
	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingRandom %d, %d, %d", iLevel, btEnergyElf, btGensType) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			this->m_ListDB.GetAsString("PartyLeaderName", szLeaderName, 10);
			this->m_ListDB.Close();
			LeaveCriticalSection(&this->m_criti);
			return 0;
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return -1;
}

// common reader of the party list procedures (max 6 entries); the members come from the parties in memory
int CPartyMatchingDB::ReadPartyList(_PARTY_INFO_LIST * lpList)
{
	int iCount = 0;
	short sqlRet = this->m_ListDB.Fetch();

	while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		_PARTY_INFO_LIST * lpEntry = &lpList[iCount];

		this->m_ListDB.GetAsString("PartyLeaderName", lpEntry->stMember[0].szName, 10);
		this->m_ListDB.GetAsString("Title", lpEntry->szTitle, 40);
		lpEntry->nMinLevel = this->m_ListDB.GetAsInteger("MinLevel");
		lpEntry->nMaxLevel = this->m_ListDB.GetAsInteger("MaxLevel");
		lpEntry->btCurPartyMemberCnt = this->m_ListDB.GetAsInteger("CurMemberCount");
		lpEntry->btUsePassword = this->m_ListDB.GetAsInteger("UsePassWord");
		lpEntry->btGensType = this->m_ListDB.GetAsInteger("GensType");

		PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(lpEntry->stMember[0].szName);

		if ( lpParty != NULL )
		{
			int iMember = 0;

			for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
			{
				if ( lpParty->m_UserData[i].iUsedInfo != 1 )
				{
					continue;
				}

				strncpy(lpEntry->stMember[iMember].szName, lpParty->m_UserData[i].szUserName, 11);
				lpEntry->stMember[iMember].wLevel = lpParty->m_UserData[i].iLevel;
				lpEntry->stMember[iMember].wClass = lpParty->m_UserData[i].btClass;
				iMember++;

				if ( iMember >= lpEntry->btCurPartyMemberCnt )
				{
					break;
				}
			}

			iCount++;
		}

		sqlRet = this->m_ListDB.Fetch();
	}

	return iCount;
}

// 14005B5E0
int CPartyMatchingDB::GetPartyMatchingList(int nPage, _PARTY_INFO_LIST * lpList)
{
	int iCount = 0;

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingList %d, %d", nPage, 6) == TRUE )
	{
		iCount = this->ReadPartyList(lpList);
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return iCount;
}

// 14005B800
int CPartyMatchingDB::GetPartyMatchingListKeyword(int nPage, char * szKeyword, _PARTY_INFO_LIST * lpList)
{
	if ( PercentSyntaxCheck(szKeyword) == FALSE )
	{
		return 0;
	}

	int iCount = 0;

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingListKeyword %d, %d, '%s'", nPage, 6, SQL_ESCAPE(szKeyword)) == TRUE )
	{
		iCount = this->ReadPartyList(lpList);
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return iCount;
}

// 14005BA40
int CPartyMatchingDB::GetPartyMatchingListJoinAble(int nPage, int iLevel, BYTE btGensType, BYTE btEnergyElf, _PARTY_INFO_LIST * lpList)
{
	int iCount = 0;

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingListJoinAble %d, %d, %d, %d, %d", iLevel, btGensType, btEnergyElf, nPage, 6) == TRUE )
	{
		iCount = this->ReadPartyList(lpList);
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return iCount;
}

// 14005BC80 (no lock in the dump)
int CPartyMatchingDB::GetPartyMatchingListJoinAbleTotalCount(int iLevel, BYTE btGensType, BYTE btEnergyElf)
{
	int iCount = 0;

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingListJoinAbleTotalCount %d, %d,%d", iLevel, btGensType, btEnergyElf) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iCount = this->m_ListDB.GetAsInteger("Count");
		}
	}

	this->m_ListDB.Close();

	return iCount;
}

// 14005BCF0 (no lock in the dump)
int CPartyMatchingDB::GetPartyMatchingListCount()
{
	int iCount = 0;

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingListCount") == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iCount = this->m_ListDB.GetAsInteger("Count");
		}
	}

	this->m_ListDB.Close();

	return iCount;
}

// 14005BD50: "result" column, -1 = error
int CPartyMatchingDB::InsertPartyMatchingList(char * szLeaderName, char * szTitle, char * szPassword, WORD wMinLevel, WORD wMaxLevel, BYTE btCount,
	BYTE btIsEnergyElfInParty, BYTE btUsePassword, BYTE btAcceptType, int iChannel, BYTE btGensType, BYTE btEnergyElfRequire, WORD wLeaderLevel, BYTE btLeaderClass)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szTitle) == FALSE || PercentSyntaxCheck(szPassword) == FALSE )
	{
		return -1;
	}

	char szTitleCopy[41];
	memcpy(szTitleCopy, szTitle, 40);
	szTitleCopy[40] = 0;

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_InsertPartyMatchingList '%s', '%s', '%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
		SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szTitleCopy), SQL_ESCAPE(szPassword), wMinLevel, wMaxLevel, btCount, btIsEnergyElfInParty, btUsePassword, btAcceptType, iChannel,
		btGensType, btEnergyElfRequire, wLeaderLevel, btLeaderClass) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			int iResult = this->m_ListDB.GetAsInteger("result");
			this->m_ListDB.Close();
			LeaveCriticalSection(&this->m_criti);
			return iResult;
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return -1;
}

// 14005BF50: 0 = found, -1 = none
int CPartyMatchingDB::GetPartyMatchingPassWordInfo(char * szLeaderName, char * szPassword, BYTE * lpUsePassword, char * szTitle, BYTE * lpAcceptType, WORD * lpMinLevel, WORD * lpMaxLevel, BYTE * lpGensType)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szPassword) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingPassWordInfo '%s'", SQL_ESCAPE(szLeaderName)) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			this->m_ListDB.GetAsString("Title", szTitle, 40);
			this->m_ListDB.GetAsString("PassWord", szPassword, 4);
			*lpUsePassword = this->m_ListDB.GetAsInteger("UsePassWord");
			*lpAcceptType = this->m_ListDB.GetAsInteger("AcceptType");
			*lpMinLevel = this->m_ListDB.GetAsInteger("MinLevel");
			*lpMaxLevel = this->m_ListDB.GetAsInteger("MaxLevel");
			*lpGensType = this->m_ListDB.GetAsInteger("GensType");
			this->m_ListDB.Close();
			LeaveCriticalSection(&this->m_criti);
			return 0;
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return -1;
}

// 14005C0D0: "result" column, -1 = error
int CPartyMatchingDB::CheckPartyMatchingEnergyElf(char * szLeaderName, BYTE btEnergyElf)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_CheckPartyMatchingEnergyElf '%s', %d", SQL_ESCAPE(szLeaderName), btEnergyElf) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			int iResult = this->m_ListDB.GetAsInteger("result");
			this->m_ListDB.Close();
			LeaveCriticalSection(&this->m_criti);
			return iResult;
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return -1;
}

// 14005C1B0: "result" column, -1 = error
int CPartyMatchingDB::InsertWaitPartyMatching(char * szLeaderName, char * szMemberName, BYTE btClass, int iLevel, int iDBNumber, BYTE btEnergyElf, BYTE btMuHelperAssist, BYTE btJoinType)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_InsertWaitPartyMatching '%s','%s', %d, %d, %d, %d, %d, %d", SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szMemberName), btClass, iLevel, iDBNumber,
		btEnergyElf, btMuHelperAssist, btJoinType) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			int iResult = this->m_ListDB.GetAsInteger("result");
			this->m_ListDB.Close();
			LeaveCriticalSection(&this->m_criti);
			return iResult;
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return -1;
}

// 14005C2E0: 0 = the member waits for the party of szLeaderName, -1 = not waiting
int CPartyMatchingDB::GetPartyMatchingWaitList(char * szMemberName, char * szLeaderName)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingWaitList '%s'", SQL_ESCAPE(szMemberName)) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			this->m_ListDB.GetAsString("LeaderName", szLeaderName, 10);
			this->m_ListDB.Close();
			LeaveCriticalSection(&this->m_criti);
			return 0;
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return -1;
}

// 14005C3D0: number of entries
int CPartyMatchingDB::GetPartyMatchingWaitListForLeader(char * szLeaderName, _PARTY_MEMBER_WAIT_LIST * lpList)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		return -1;
	}

	int iCount = 0;

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingWaitListForLeader '%s'", SQL_ESCAPE(szLeaderName)) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			this->m_ListDB.GetAsString("MemberName", lpList[iCount].szName, 10);
			lpList[iCount].btClass = this->m_ListDB.GetAsInteger("Class");
			lpList[iCount].nLevel = this->m_ListDB.GetAsInteger("MemberLevel");
			lpList[iCount].nJoinType = this->m_ListDB.GetAsInteger("JoinType");
			iCount++;

			sqlRet = this->m_ListDB.Fetch();
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return iCount;
}

// 14005C500
void CPartyMatchingDB::GetPartyMatchingLeaderTitle(char * szLeaderName, char * szTitle)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		strcpy(szTitle, "Bad Syntax");
		return;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingLeaderTitle '%s'", SQL_ESCAPE(szLeaderName)) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			this->m_ListDB.GetAsString("Title", szTitle, 41);
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);
}

// 14005C5E0
void CPartyMatchingDB::DeleteAllPartyMatchingList()
{
	EnterCriticalSection(&this->m_criti);
	this->m_ListDB.ExecQuery("EXEC IGC_DeleteAllPartyMatchingList");
	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);
}

// 14005C630: 1 = ok, 0 = query error, -1 = bad name
int CPartyMatchingDB::DeletePartyMatchingList(char * szLeaderName)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	BOOL bResult = this->m_ListDB.ExecQuery("EXEC IGC_DeletePartyMatchingList '%s'", SQL_ESCAPE(szLeaderName));
	this->m_ListDB.Close();

	LeaveCriticalSection(&this->m_criti);

	return ( bResult == FALSE ) ? 0 : 1;
}

// 14005C6E0: 1 = ok, 0 = query error, -1 = bad name
int CPartyMatchingDB::DeleteWaitPartyMatchingList(char * szMemberName)
{
	if ( PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	BOOL bResult = this->m_ListDB.ExecQuery("EXEC IGC_DeleteWaitPartyMatchingList '%s'", SQL_ESCAPE(szMemberName));
	this->m_ListDB.Close();

	LeaveCriticalSection(&this->m_criti);

	return ( bResult == FALSE ) ? 0 : 1;
}

// 14005C790
int CPartyMatchingDB::UpdatePartyMatchingMemberCount(char * szLeaderName, int iCount)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	BOOL bResult = this->m_ListDB.ExecQuery("EXEC IGC_UpdatePartyMatchingMemberCount '%s', %d ", SQL_ESCAPE(szLeaderName), iCount);
	this->m_ListDB.Close();

	LeaveCriticalSection(&this->m_criti);

	return ( bResult == FALSE ) ? 0 : 1;
}

// 14005C840
int CPartyMatchingDB::UpdatePartyMatchingEnergyElfStatus(char * szLeaderName, int iCount)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	BOOL bResult = this->m_ListDB.ExecQuery("EXEC IGC_UpdatePartyMatchingEnergyElfStatus '%s', %d", SQL_ESCAPE(szLeaderName), iCount);
	this->m_ListDB.Close();

	LeaveCriticalSection(&this->m_criti);

	return ( bResult == FALSE ) ? 0 : 1;
}

// 14005C8F0
int CPartyMatchingDB::SetPartyMemberMuHelperAssist(char * szName, BYTE btAssist)
{
	if ( PercentSyntaxCheck(szName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	BOOL bResult = this->m_ListDB.ExecQuery("EXEC IGC_SetPartyMemberMuHelperAssist '%s', %d", SQL_ESCAPE(szName), btAssist);
	this->m_ListDB.Close();

	LeaveCriticalSection(&this->m_criti);

	return ( bResult == FALSE ) ? 0 : 1;
}

// 14005C9A0: 0 = ok, -1 = error
int CPartyMatchingDB::UpdatePartyMatchingList(char * szLeaderName, char * szNewLeaderName, int iChannel, short sLevel, BYTE btClass)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szNewLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	BOOL bResult = this->m_ListDB.ExecQuery("EXEC IGC_UpdatePartyMatchingList '%s', '%s', %d, %d, %d", SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szNewLeaderName), iChannel + 1, sLevel, btClass);
	this->m_ListDB.Close();

	LeaveCriticalSection(&this->m_criti);

	return ( bResult == FALSE ) ? -1 : 0;
}

// 14005CA80: 0 = found, -1 = none
int CPartyMatchingDB::GetPartyMatchingWaitMemberInfo(char * szMemberName, int * lpLevel, BYTE * lpClass, BYTE * lpEnergyElf, BYTE * lpMuHelperAssist)
{
	if ( PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_GetPartyMatchingWaitMemberInfo '%s'", SQL_ESCAPE(szMemberName)) == TRUE )
	{
		short sqlRet = this->m_ListDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			*lpClass = this->m_ListDB.GetAsInteger("Class");
			*lpLevel = this->m_ListDB.GetAsInteger("MemberLevel");
			*lpEnergyElf = this->m_ListDB.GetAsInteger("MemberEnergyElf");
			*lpMuHelperAssist = this->m_ListDB.GetAsInteger("MemberMuHelperAssist");
			this->m_ListDB.Close();
			LeaveCriticalSection(&this->m_criti);
			return 0;
		}
	}

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return -1;
}

// 14005CBA0: 1 = loaded, -2 = no saved settings, -1 = error
int CPartyMatchingDB::PartyMatchingInfoLoad(char * szName, char * szTitle, char * szPassword, WORD * lpMinLevel, WORD * lpMaxLevel, BYTE * lpUsePassword, BYTE * lpAcceptType, BYTE * lpEnergyElfRequire)
{
	if ( PercentSyntaxCheck(szName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_PartyMatchingInfoLoad '%s'", SQL_ESCAPE(szName)) == FALSE )
	{
		this->m_ListDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	short sqlRet = this->m_ListDB.Fetch();

	if ( sqlRet == SQL_ERROR || sqlRet == SQL_NO_DATA )
	{
		this->m_ListDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -2;
	}

	this->m_ListDB.GetAsString("Title", szTitle, 40);
	this->m_ListDB.GetAsString("PassWord", szPassword, 4);
	*lpMinLevel = this->m_ListDB.GetAsInteger("MinLevel");
	*lpMaxLevel = this->m_ListDB.GetAsInteger("MaxLevel");
	*lpUsePassword = this->m_ListDB.GetAsInteger("UsePassWord");
	*lpAcceptType = this->m_ListDB.GetAsInteger("AcceptType");
	*lpEnergyElfRequire = this->m_ListDB.GetAsInteger("EnergyElfRequire");

	this->m_ListDB.Close();
	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 14005CD30: 0 = saved, -1 = error
int CPartyMatchingDB::PartyMatchingInfoSave(char * szName, char * szTitle, char * szPassword, WORD wMinLevel, WORD wMaxLevel, BYTE btUsePassword, BYTE btAcceptType, BYTE btEnergyElfRequire)
{
	if ( PercentSyntaxCheck(szName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_ListDB.ExecQuery("EXEC IGC_PartyMatchingInfoSave '%s', '%s', '%s', %d, %d, %d, %d, %d", SQL_ESCAPE(szName), SQL_ESCAPE(szTitle), SQL_ESCAPE(szPassword), wMinLevel, wMaxLevel,
		btUsePassword, btAcceptType, btEnergyElfRequire) == FALSE )
	{
		this->m_ListDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_ListDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005CE40
int CPartyMatchingDB::CreateParty(char * szLeaderName, int iChannel, int iLevel, WORD wClass, BYTE btEnergyElf)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_PartyDB.ExecQuery("EXEC IGC_CreateParty '%s', %d, %d, %d, %d, %I64d", SQL_ESCAPE(szLeaderName), iChannel, iLevel, wClass, btEnergyElf, _time64(NULL)) == FALSE )
	{
		this->m_PartyDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_PartyDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005CF30
int CPartyMatchingDB::DeleteParty(char * szLeaderName)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_PartyDB.ExecQuery("EXEC IGC_DeleteParty '%s'", SQL_ESCAPE(szLeaderName)) == FALSE )
	{
		this->m_PartyDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_PartyDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005CFF0
int CPartyMatchingDB::AddPartyMember(char * szLeaderName, char * szMemberName, int iLevel, WORD wClass, BYTE btEnergyElf, BYTE btMuHelperAssist, int iChannel)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_MemberDB.ExecQuery("EXEC IGC_AddPartyMember '%s', '%s', %d, %d, %d, %d, %d", SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szMemberName), iChannel, iLevel, wClass, btEnergyElf, btMuHelperAssist) == FALSE )
	{
		this->m_MemberDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_MemberDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005D100
int CPartyMatchingDB::DelPartyMember(char * szLeaderName, char * szMemberName)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_MemberDB.ExecQuery("EXEC IGC_DelPartyMember '%s', '%s'", SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szMemberName)) == FALSE )
	{
		this->m_MemberDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_MemberDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005D1E0
int CPartyMatchingDB::ConnectPartyMember(char * szLeaderName, char * szMemberName, int iChannel)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_MemberDB.ExecQuery("EXEC IGC_ConnectPartyMember '%s', '%s', %d, %I64d", SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szMemberName), iChannel, _time64(NULL)) == FALSE )
	{
		this->m_MemberDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_MemberDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005D2D0
int CPartyMatchingDB::DisconnectPartyMember(char * szLeaderName, char * szMemberName)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szMemberName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_MemberDB.ExecQuery("EXEC IGC_DisconnectPartyMember '%s', '%s', %I64d", SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szMemberName), _time64(NULL)) == FALSE )
	{
		this->m_MemberDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_MemberDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}

// 14005D3C0
int CPartyMatchingDB::ChangePartyLeader(char * szLeaderName, char * szNewLeaderName)
{
	if ( PercentSyntaxCheck(szLeaderName) == FALSE || PercentSyntaxCheck(szNewLeaderName) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( this->m_MemberDB.ExecQuery("EXEC IGC_ChangePartyLeader '%s', '%s'", SQL_ESCAPE(szLeaderName), SQL_ESCAPE(szNewLeaderName)) == FALSE )
	{
		this->m_MemberDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iResult = this->ExecResult(&this->m_MemberDB);
	LeaveCriticalSection(&this->m_criti);

	return iResult;
}
