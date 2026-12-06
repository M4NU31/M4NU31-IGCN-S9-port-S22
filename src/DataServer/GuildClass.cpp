//////////////////////////////////////////////////////////////////////
// GuildClass.cpp
// S22: CGuildClass of the dump (14004B160..14004C5C0). Replaces the 9.5 guild map of CExDataServerProtocol
// (m_MapGuildManager / tagGUILD_INFO_STRUCT with a map of GUILD_MEMBER).
#include "stdafx.h"
#include "GuildClass.h"
#include "TLog.h"

CGuildClass g_GuildClass;	// 140268790

// 14004B160
CGuildClass::CGuildClass()
{
	this->m_pHead = NULL;
	this->m_pTail = NULL;
	this->m_iGuildCount = 0;
	InitializeCriticalSection(&this->m_criti);
}

// 14004B270
CGuildClass::~CGuildClass()
{
	this->AllDelete();
	DeleteCriticalSection(&this->m_criti);
}

// 14004B320
void CGuildClass::Init()
{
	this->m_iGuildCount = 0;
	this->m_mapGuild.clear();
	this->m_mapGuildNumber.clear();
}

// 14004B380 (ExDBServerConnect): the member lists are sent again to the GameServers (head 42)
void CGuildClass::ServerConnect()
{
	for ( GUILD_INFO_STRUCT * lpGuild = this->m_pHead; lpGuild != NULL; lpGuild = lpGuild->m_pNext )
	{
		lpGuild->m_bGSHasData = FALSE;
	}
}

// 14004B3B0
GUILD_INFO_STRUCT * CGuildClass::AddGuild(int iNumber, char * szGuildName, BYTE * lpMark, char * szMaster, char * szNotice, int iScore)
{
	if ( this->SearchGuild(szGuildName) != NULL )
	{
		return NULL;
	}

	GUILD_INFO_STRUCT * lpGuild = (GUILD_INFO_STRUCT *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(GUILD_INFO_STRUCT));

	if ( lpGuild == NULL )
	{
		return NULL;
	}

	strcpy(lpGuild->m_szGuildName, szGuildName);
	strcpy(lpGuild->m_szMemberName[0], szMaster);

	if ( lpMark != NULL )
	{
		memcpy(lpGuild->m_Mark, lpMark, sizeof(lpGuild->m_Mark));
	}

	lpGuild->m_iScore = iScore;
	lpGuild->m_iNumber = iNumber;
	lpGuild->m_btCount = 1;
	lpGuild->m_btUnk490 = 0;
	lpGuild->m_pNext = NULL;
	lpGuild->m_bGSHasData = FALSE;
	lpGuild->m_iUnionGuild = 0;
	lpGuild->m_iRivalGuild = 0;

	if ( szNotice != NULL && strlen(szNotice) != 0 )
	{
		strcpy(lpGuild->m_szNotice, szNotice);
	}
	else
	{
		memset(lpGuild->m_szNotice, 0, sizeof(lpGuild->m_szNotice));
	}

	for ( int i = 1; i < MAX_MEMBER_GUILD; i++ )
	{
		lpGuild->m_btUse[i] = 0;
		lpGuild->m_sServer[i] = -1;
		lpGuild->m_iStatus[i] = -1;
	}

	lpGuild->m_btUse[0] = 1;
	lpGuild->m_sServer[0] = -1;
	lpGuild->m_iStatus[0] = 0x80;

	EnterCriticalSection(&this->m_criti);
	this->AddTail(lpGuild);
	g_Log.Add(LOG_MAIN, "[%s] Create Guild Master = %s", szGuildName, szMaster);
	this->m_iGuildCount++;
	LeaveCriticalSection(&this->m_criti);

	return lpGuild;
}

// 14004B5A0
void CGuildClass::AddTail(GUILD_INFO_STRUCT * lpGuild)
{
	EnterCriticalSection(&this->m_criti);

	lpGuild->m_pPrev = this->m_pTail;
	lpGuild->m_pNext = NULL;

	if ( this->m_pHead == NULL )
	{
		this->m_pHead = lpGuild;
	}
	else
	{
		this->m_pTail->m_pNext = lpGuild;
	}

	this->m_pTail = lpGuild;

	this->m_mapGuild[std::string(lpGuild->m_szGuildName)] = lpGuild;
	this->m_mapGuildNumber[lpGuild->m_iNumber] = lpGuild;

	LeaveCriticalSection(&this->m_criti);
}

// 14004B7D0
void CGuildClass::AllDelete()
{
	GUILD_INFO_STRUCT * lpGuild = this->m_pHead;

	while ( lpGuild != NULL )
	{
		GUILD_INFO_STRUCT * lpNext = lpGuild->m_pNext;
		HeapFree(GetProcessHeap(), 0, lpGuild);
		lpGuild = lpNext;
	}

	this->m_pHead = NULL;
	this->m_pTail = NULL;
	this->m_mapGuild.clear();
	this->m_mapGuildNumber.clear();
}

// 14004B870
BOOL CGuildClass::DeleteGuild(char * szGuildName)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		return FALSE;
	}

	EnterCriticalSection(&this->m_criti);

	std::map<std::string, GUILD_INFO_STRUCT *>::iterator itName = this->m_mapGuild.find(std::string(szGuildName));

	if ( itName != this->m_mapGuild.end() )
	{
		this->m_mapGuild.erase(itName);
	}

	std::map<int, GUILD_INFO_STRUCT *>::iterator itNumber = this->m_mapGuildNumber.find(lpGuild->m_iNumber);

	if ( itNumber != this->m_mapGuildNumber.end() )
	{
		this->m_mapGuildNumber.erase(itNumber);
	}

	GUILD_INFO_STRUCT * lpPrev = lpGuild->m_pPrev;
	GUILD_INFO_STRUCT * lpNext = lpGuild->m_pNext;

	if ( lpPrev == NULL )
	{
		if ( lpNext == NULL )
		{
			HeapFree(GetProcessHeap(), 0, lpGuild);
			this->m_pHead = NULL;
			this->m_pTail = NULL;
			this->m_iGuildCount--;
			LeaveCriticalSection(&this->m_criti);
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

	HeapFree(GetProcessHeap(), 0, lpGuild);
	this->m_iGuildCount--;
	LeaveCriticalSection(&this->m_criti);

	return TRUE;
}

// 14004BAE0
GUILD_INFO_STRUCT * CGuildClass::SearchGuild(char * szGuildName)
{
	EnterCriticalSection(&this->m_criti);

	std::map<std::string, GUILD_INFO_STRUCT *>::iterator it = this->m_mapGuild.find(std::string(szGuildName));

	if ( it == this->m_mapGuild.end() )
	{
		LeaveCriticalSection(&this->m_criti);
		return NULL;
	}

	LeaveCriticalSection(&this->m_criti);
	return it->second;
}

// 14004BC40
GUILD_INFO_STRUCT * CGuildClass::SearchGuild_Number(int iNumber)
{
	EnterCriticalSection(&this->m_criti);

	std::map<int, GUILD_INFO_STRUCT *>::iterator it = this->m_mapGuildNumber.find(iNumber);

	if ( it == this->m_mapGuildNumber.end() )
	{
		LeaveCriticalSection(&this->m_criti);
		return NULL;
	}

	LeaveCriticalSection(&this->m_criti);
	return it->second;
}

// 14004BCE0
GUILD_INFO_STRUCT * CGuildClass::AddMember(char * szGuildName, char * szMemberName, int iStatus)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		return NULL;
	}

	EnterCriticalSection(&this->m_criti);

	int iBlank = -1;

	for ( int i = 0; i < MAX_MEMBER_GUILD; i++ )
	{
		if ( lpGuild->m_btUse[i] == 1 )
		{
			if ( strcmp(lpGuild->m_szMemberName[i], szMemberName) == 0 )
			{
				LeaveCriticalSection(&this->m_criti);
				return NULL;
			}
		}
		else if ( iBlank < 0 )
		{
			iBlank = i;
		}
	}

	if ( iBlank < 0 )
	{
		LeaveCriticalSection(&this->m_criti);
		return NULL;
	}

	strncpy(lpGuild->m_szMemberName[iBlank], szMemberName, 11);
	lpGuild->m_btUse[iBlank] = 1;
	lpGuild->m_sServer[iBlank] = -1;
	lpGuild->m_iStatus[iBlank] = iStatus;
	lpGuild->m_btCount++;

	g_Log.Add(LOG_MAIN, "[%s] Guild Member Add (%d) %s", szGuildName, iBlank, szMemberName);

	LeaveCriticalSection(&this->m_criti);
	return lpGuild;
}

// 14004BE20
BOOL CGuildClass::DelMember(char * szGuildName, char * szMemberName)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		return FALSE;
	}

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_MEMBER_GUILD; i++ )
	{
		if ( lpGuild->m_btUse[i] == 1 && strcmp(lpGuild->m_szMemberName[i], szMemberName) == 0 )
		{
			lpGuild->m_btUse[i] = 0;
			lpGuild->m_btCount--;
			LeaveCriticalSection(&this->m_criti);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return FALSE;
}

// 14004BEF0 (no lock in the dump; the last matching slot wins)
BOOL CGuildClass::SetGuildMemberStatus(char * szGuildName, char * szMemberName, int iStatus)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		return FALSE;
	}

	int iSlot = -1;

	for ( int i = 0; i < MAX_MEMBER_GUILD; i++ )
	{
		if ( lpGuild->m_btUse[i] == 1 && strcmp(lpGuild->m_szMemberName[i], szMemberName) == 0 )
		{
			iSlot = i;
		}
	}

	if ( iSlot < 0 )
	{
		return FALSE;
	}

	lpGuild->m_iStatus[iSlot] = iStatus;
	return TRUE;
}

// 14004C390
BOOL CGuildClass::SetGuildType(char * szGuildName, BYTE btGuildType)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		return FALSE;
	}

	lpGuild->m_btGuildType = btGuildType;
	return TRUE;
}

// 14004C3C0
BOOL CGuildClass::SetUserIndex(char * szGuildName, char * szMemberName, int aIndex)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		return FALSE;
	}

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_MEMBER_GUILD; i++ )
	{
		if ( lpGuild->m_btUse[i] == 1 && strcmp(lpGuild->m_szMemberName[i], szMemberName) == 0 )
		{
			lpGuild->m_sServer[i] = aIndex;
			LeaveCriticalSection(&this->m_criti);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return FALSE;
}

// S22 IGC.DataServer_dump.exe sub_14004C480. Local correction: a late
// character close cannot clear a guild member rebound to another backend.
BOOL CGuildClass::ResetUserIndex(char * szGuildName, char * szMemberName, int iServerIndex)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		return FALSE;
	}

	EnterCriticalSection(&this->m_criti);

	for ( int i = 0; i < MAX_MEMBER_GUILD; i++ )
	{
		if ( lpGuild->m_btUse[i] == 1 && strcmp(lpGuild->m_szMemberName[i], szMemberName) == 0 && lpGuild->m_sServer[i] == iServerIndex )
		{
			lpGuild->m_sServer[i] = -1;
			LeaveCriticalSection(&this->m_criti);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->m_criti);
	return FALSE;
}
// Local cleanup integration of S22 IGC.DataServer_dump.exe sub_1400672F0 and
// sub_14004C480. No standalone native ServerDown method. EX entry owns the
// common cache lifetime lock; these indices are transient, not guild membership.
void CGuildClass::ServerDown(int iServerIndex)
{
	EnterCriticalSection(&this->m_criti);

	for (GUILD_INFO_STRUCT* lpGuild = this->m_pHead; lpGuild != NULL; lpGuild = lpGuild->m_pNext)
	{
		for (int i = 0; i < MAX_MEMBER_GUILD; i++)
		{
			if (lpGuild->m_btUse[i] == 1 && lpGuild->m_sServer[i] == iServerIndex)
			{
				lpGuild->m_sServer[i] = -1;
			}
		}
	}

	LeaveCriticalSection(&this->m_criti);
}
