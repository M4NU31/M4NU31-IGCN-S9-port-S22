//////////////////////////////////////////////////////////////////////
// FriendClass.cpp
// S22: CFriendClass of the dump (140044340..140045068).
#include "stdafx.h"
#include "FriendClass.h"
#include "EDSprotocol.h"
#include "TLog.h"

CFriendClass g_FriendClass;	// 14028CCF8

CFriendClass::CFriendClass()
{
	this->m_pHead = NULL;
	this->m_pTail = NULL;
	this->m_iUnk18 = 0;
	this->m_iCount = 0;
}

// 140044380
CFriendClass::~CFriendClass()
{
	this->AllDelete();
}

// 140044390
void CFriendClass::Init()
{
	this->m_iCount = 0;
}

// S22 IGC.DataServer_dump.exe sub_1400443A0. Local correction: initialize
// and refresh the primary backend as well as slot0, including EnsureFriendMaster.
FRIEND_MASTER * CFriendClass::AddFriendMaster(WORD wNumber, char * szName, BYTE btServerCode, WORD wServer)
{
	FRIEND_MASTER * lpMaster = this->SearchUser(szName);

	if ( lpMaster != NULL )
	{
		lpMaster->m_wNumber = wNumber;
		lpMaster->m_sServer = wServer;
		lpMaster->m_sFriendServer[0] = wServer;
		lpMaster->m_sFriendNumber[0] = wNumber;
		lpMaster->m_btFriendState[0] = btServerCode;
		return lpMaster;
	}

	lpMaster = (FRIEND_MASTER *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(FRIEND_MASTER));

	if ( lpMaster == NULL )
	{
		g_Log.Add(LOG_MAIN, "error-L1 : memory allocation error");
		return NULL;
	}

	strncpy(lpMaster->m_szName, szName, 11);
	strncpy(lpMaster->m_szFriendName[0], szName, 11);
	lpMaster->m_wNumber = wNumber;
	lpMaster->m_btFriendCount = 1;
	lpMaster->m_pNext = NULL;
	lpMaster->m_iOption = 1;

	for ( int i = 1; i < MAX_FRIEND; i++ )
	{
		lpMaster->m_sFriendNumber[i] = -1;
		lpMaster->m_btFriendState[i] = 0xFF;
		lpMaster->m_sFriendUnk[i] = -1;
		lpMaster->m_sFriendServer[i] = -1;
	}

	lpMaster->m_sServer = wServer;
	lpMaster->m_sFriendServer[0] = wServer;
	lpMaster->m_sFriendNumber[0] = wNumber;
	lpMaster->m_btFriendState[0] = btServerCode;

	this->AddTail(lpMaster);

	g_Log.Add(LOG_MAIN, "[%d] New Friend Master = %s", wNumber, szName);
	this->m_iCount++;

	return lpMaster;
}

// 1400446C0
void CFriendClass::AddTail(FRIEND_MASTER * lpMaster)
{
	lpMaster->m_pPrev = this->m_pTail;
	lpMaster->m_pNext = NULL;

	if ( this->m_pHead != NULL )
	{
		this->m_pTail->m_pNext = lpMaster;
		this->m_pTail = lpMaster;
		return;
	}

	this->m_pHead = lpMaster;
	this->m_pTail = lpMaster;
}

// 140044700
void CFriendClass::AllDelete()
{
	FRIEND_MASTER * lpMaster = this->m_pHead;

	while ( lpMaster != NULL )
	{
		FRIEND_MASTER * lpNext = lpMaster->m_pNext;
		HeapFree(GetProcessHeap(), 0, lpMaster);
		lpMaster = lpNext;
	}

	this->m_pHead = NULL;
	this->m_pTail = NULL;
}

// 140044750 (the user count is not decremented in the dump)
BOOL CFriendClass::DelFriendMaster(char * szName)
{
	FRIEND_MASTER * lpMaster = this->SearchUser(szName);

	if ( lpMaster == NULL )
	{
		return FALSE;
	}

	FRIEND_MASTER * lpPrev = lpMaster->m_pPrev;
	FRIEND_MASTER * lpNext = lpMaster->m_pNext;

	if ( lpPrev == NULL )
	{
		if ( lpNext == NULL )
		{
			HeapFree(GetProcessHeap(), 0, lpMaster);
			this->m_pHead = NULL;
			this->m_pTail = NULL;
			return TRUE;
		}

		lpNext->m_pPrev = NULL;
		this->m_pHead = lpNext;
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

	HeapFree(GetProcessHeap(), 0, lpMaster);

	return TRUE;
}

// 140044810
FRIEND_MASTER * CFriendClass::SearchUser(char * szName)
{
	for ( FRIEND_MASTER * lpMaster = this->m_pHead; lpMaster != NULL; lpMaster = lpMaster->m_pNext )
	{
		if ( lpMaster->m_szName[0] == szName[0] && lpMaster->m_szName[1] == szName[1] && strcmp(lpMaster->m_szName, szName) == 0 )
		{
			return lpMaster;
		}
	}

	return NULL;
}

// S22 IGC.DataServer_dump.exe sub_140044870. Local correction under EX
// ownership: normal wait-list logout and secondary routing invalidation before reuse.
void CFriendClass::ServerDown(int aIndex)
{
	FRIEND_MASTER * lpMaster = this->m_pHead;

	if ( lpMaster == NULL )
	{
		g_Log.Add(LOG_MAIN, "CFriendClass::ServerDownDelMember pNode is NULL Server:%d ", aIndex);
		return;
	}

	while ( lpMaster != NULL )
	{
		char szName[11];
		memcpy(szName, lpMaster->m_szName, 11);

		int iServer = lpMaster->m_sServer;
		lpMaster = lpMaster->m_pNext;

		if ( iServer == aIndex )
		{
			g_PartyMatchingDB.DeleteWaitPartyMatchingList(szName);
			m_EXDSProtocol.FriendLogout(szName, aIndex);
		}
	}

	for (lpMaster = this->m_pHead; lpMaster != NULL; lpMaster = lpMaster->m_pNext)
	{
		for (int i = 1; i < MAX_FRIEND; i++)
		{
			if (lpMaster->m_sFriendServer[i] == aIndex)
			{
				lpMaster->m_sFriendServer[i] = -1;
				lpMaster->m_btFriendState[i] = 0xFF;
			}
		}
	}
}

// 140044900
int CFriendClass::GetFriendNumber(FRIEND_MASTER * lpMaster, char * szFriendName, int * lpSlot, short * lpState, int * lpUnk)
{
	if ( lpMaster == NULL )
	{
		return -1;
	}

	for ( int i = 0; i < MAX_FRIEND; i++ )
	{
		if ( lpMaster->m_sFriendNumber[i] >= 0 && lpMaster->m_szFriendName[i][0] == szFriendName[0] && strcmp(lpMaster->m_szFriendName[i], szFriendName) == 0 )
		{
			*lpSlot = i;
			*lpState = (char)lpMaster->m_btFriendState[i];
			*lpUnk = lpMaster->m_sFriendUnk[i];
			return i;
		}
	}

	return -1;
}

// 1400449C0
BOOL CFriendClass::IsFriend(char * szName, char * szFriendName)
{
	return this->IsFriend(this->SearchUser(szName), szFriendName);
}

// 140044A60
BOOL CFriendClass::IsFriend(FRIEND_MASTER * lpMaster, char * szFriendName)
{
	if ( lpMaster == NULL )
	{
		return FALSE;
	}

	for ( int i = 1; i < MAX_FRIEND; i++ )
	{
		if ( lpMaster->m_sFriendNumber[i] >= 0 && lpMaster->m_szFriendName[i][0] == szFriendName[0] && strcmp(lpMaster->m_szFriendName[i], szFriendName) == 0 )
		{
			return TRUE;
		}
	}

	return FALSE;
}

// 140044B00
FRIEND_MASTER * CFriendClass::AddFriend(FRIEND_MASTER * lpMaster, char * szFriendName, BYTE btState, WORD wNumber, WORD wServer)
{
	if ( lpMaster == NULL )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : Friend Add member null pointer %s", szFriendName);
		return NULL;
	}

	if ( (char)lpMaster->m_btFriendCount >= MAX_FRIEND )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : Friend Add member max %d", (char)lpMaster->m_btFriendCount);
		return NULL;
	}

	int iBlank = -1;

	for ( int i = 0; i < MAX_FRIEND; i++ )
	{
		if ( lpMaster->m_sFriendNumber[i] < 0 )
		{
			if ( iBlank < 0 )
			{
				iBlank = i;
			}
		}
		else if ( strcmp(lpMaster->m_szFriendName[i], szFriendName) == 0 )
		{
			g_Log.Add(LOG_MAIN, "error-L3 : Friend member %s : %s", lpMaster->m_szFriendName[i], szFriendName);
			return NULL;
		}
	}

	if ( iBlank < 0 )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : Friend not blank %s : %s", lpMaster->m_szName, szFriendName);
		return NULL;
	}

	strncpy(lpMaster->m_szFriendName[iBlank], szFriendName, 11);
	lpMaster->m_sFriendNumber[iBlank] = wNumber;
	lpMaster->m_btFriendState[iBlank] = btState;
	lpMaster->m_sFriendServer[iBlank] = wServer;
	lpMaster->m_btFriendCount++;

	g_Log.Add(LOG_MAIN, "[%s] Frined Member Add (%d) %s", lpMaster->m_szName, iBlank, szFriendName);

	return lpMaster;
}

// 140044CC0
FRIEND_MASTER * CFriendClass::AddFriend(char * szName, char * szFriendName, BYTE btState, WORD wNumber, WORD wServer)
{
	return this->AddFriend(this->SearchUser(szName), szFriendName, btState, wNumber, wServer);
}

// 140044E90
FRIEND_MASTER * CFriendClass::DelFriend(char * szName, char * szFriendName)
{
	FRIEND_MASTER * lpMaster = this->SearchUser(szName);

	if ( lpMaster == NULL )
	{
		return NULL;
	}

	for ( int i = 0; i < MAX_FRIEND; i++ )
	{
		if ( lpMaster->m_sFriendNumber[i] >= 0 && strcmp(lpMaster->m_szFriendName[i], szFriendName) == 0 )
		{
			lpMaster->m_sFriendNumber[i] = -1;
			lpMaster->m_btFriendCount--;
			return lpMaster;
		}
	}

	g_Log.Add(LOG_MAIN, "Friend Member not found! %s", szFriendName);

	return NULL;
}

// 140044F50: a deleted friend (30000) keeps its number and gets the state 0xFF
BOOL CFriendClass::SetFriendState(FRIEND_MASTER * lpMaster, char * szFriendName, WORD wNumber, BYTE btState, WORD wServer)
{
	if ( lpMaster == NULL )
	{
		return FALSE;
	}

	for ( int i = 0; i < MAX_FRIEND; i++ )
	{
		short sNumber = lpMaster->m_sFriendNumber[i];

		if ( sNumber >= 0 && lpMaster->m_szFriendName[i][0] == szFriendName[0] && strcmp(lpMaster->m_szFriendName[i], szFriendName) == 0 )
		{
			if ( sNumber == FRIEND_NUMBER_DELETED )
			{
				btState = 0xFF;
			}
			else
			{
				lpMaster->m_sFriendNumber[i] = wNumber;
			}

			lpMaster->m_btFriendState[i] = btState;
			lpMaster->m_sFriendServer[i] = wServer;
			return TRUE;
		}
	}

	return FALSE;
}

// 140045030
void CFriendClass::SetChatVetoDefault(FRIEND_MASTER * lpMaster)
{
	lpMaster->m_cChatVeto = (char)0xFD;
}

// 140045040
int CFriendClass::GetChatVeto(FRIEND_MASTER * lpMaster)
{
	return lpMaster->m_cChatVeto;
}

// 140045050
void CFriendClass::SetOption(FRIEND_MASTER * lpMaster, int iOption)
{
	lpMaster->m_iOption = iOption;
}

// 140045060
int CFriendClass::GetOption(FRIEND_MASTER * lpMaster)
{
	return lpMaster->m_iOption;
}

// ExDBSubsystems.h: ExDataServer index of the GameServer of a connected user (140044810 + node +6), -1 = offline
int ExDBGetUserServerIndex(char * szName)
{
	FRIEND_MASTER * lpMaster = g_FriendClass.SearchUser(szName);

	if ( lpMaster == NULL )
	{
		return -1;
	}

	return lpMaster->m_sServer;
}
