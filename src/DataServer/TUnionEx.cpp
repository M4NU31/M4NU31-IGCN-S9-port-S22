//////////////////////////////////////////////////////////////////////
// TUnionEx.cpp
// S22: TUnionEx / TUnionExInfo of the dump (14006FE10..140071720).
#include "stdafx.h"
#include "TUnionEx.h"
#include "GuildDB.h"
#include "EDSprotocol.h"

TUnionEx g_UnionEx;	// 14029B578

// ---------------------------------------------------------------------------------------------------
// TUnionExInfo

// 1400712A0
TUnionExInfo::TUnionExInfo()
{
	InitializeCriticalSection(&this->m_criti);
	memset(this->m_szMasterGuildName, 0, sizeof(this->m_szMasterGuildName));
	this->m_iMasterGuildNumber = 0;
	this->m_lpMasterGuild = NULL;
}

// 140071380
TUnionExInfo::~TUnionExInfo()
{
	this->Clear();
	DeleteCriticalSection(&this->m_criti);
}

// 140071450
void TUnionExInfo::Clear()
{
	EnterCriticalSection(&this->m_criti);
	this->m_mapUnionMember.clear();
	this->m_mapRivalMember.clear();
	LeaveCriticalSection(&this->m_criti);
}

// 140071490
BOOL TUnionExInfo::IsUnion()
{
	return this->m_mapUnionMember.size() >= 2;
}

// 1400714A0
int TUnionExInfo::SetUnionMaster(int iMasterGuildNumber, GUILD_INFO_STRUCT * lpMasterGuild)
{
	if ( lpMasterGuild == NULL )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	this->m_iMasterGuildNumber = iMasterGuildNumber;
	this->m_lpMasterGuild = lpMasterGuild;
	memcpy(this->m_szMasterGuildName, lpMasterGuild->m_szGuildName, 8);
	this->m_mapUnionMember[lpMasterGuild->m_iNumber] = lpMasterGuild;

	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 140071520
int TUnionExInfo::AddMember(GUILD_INFO_STRUCT * lpGuild)
{
	EnterCriticalSection(&this->m_criti);

	lpGuild->m_iUnionGuild = this->m_iMasterGuildNumber;
	this->m_mapUnionMember[lpGuild->m_iNumber] = lpGuild;

	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 140071580
int TUnionExInfo::DelMember(int iGuildNumber)
{
	GUILD_INFO_STRUCT * lpGuild = this->SearchMember(iGuildNumber);

	if ( lpGuild == NULL )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	this->m_mapUnionMember.erase(lpGuild->m_iNumber);
	lpGuild->m_iUnionGuild = 0;

	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 1400715F0
int TUnionExInfo::AddRival(GUILD_INFO_STRUCT * lpGuild)
{
	EnterCriticalSection(&this->m_criti);
	this->m_mapRivalMember[lpGuild->m_iNumber] = lpGuild;
	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 140071640
GUILD_INFO_STRUCT * TUnionExInfo::SearchMember(int iGuildNumber)
{
	std::map<int, GUILD_INFO_STRUCT *>::iterator it = this->m_mapUnionMember.find(iGuildNumber);

	if ( it == this->m_mapUnionMember.end() )
	{
		return NULL;
	}

	return it->second;
}

// ---------------------------------------------------------------------------------------------------
// TUnionEx

// 14006FE10
TUnionEx::TUnionEx()
{
	this->m_lpGuildClass = NULL;
	this->m_lpGuildDB = NULL;
	InitializeCriticalSection(&this->m_criti);
}

// 14006FED0
TUnionEx::~TUnionEx()
{
	this->DelAllUnion();
	DeleteCriticalSection(&this->m_criti);
}

// 14006FF50
int TUnionEx::SetGuildDB(CGuildDB * lpGuildDB)
{
	if ( lpGuildDB == NULL )
	{
		return -1;
	}

	this->m_lpGuildDB = lpGuildDB;
	return 1;
}

// 14006FF70
int TUnionEx::SetGuildClass(CGuildClass * lpGuildClass)
{
	if ( lpGuildClass == NULL )
	{
		return -1;
	}

	this->m_lpGuildClass = lpGuildClass;
	return 1;
}

// 14006FF90: -1 when the union already exists
int TUnionEx::AddUnion(int iMasterGuildNumber, GUILD_INFO_STRUCT * lpMasterGuild)
{
	if ( this->SearchUnion(iMasterGuildNumber) != NULL )
	{
		return -1;
	}

	TUnionExInfo * lpUnion = new TUnionExInfo;

	if ( lpUnion == NULL )
	{
		return -1;
	}

	if ( lpUnion->SetUnionMaster(iMasterGuildNumber, lpMasterGuild) != 1 )
	{
		delete lpUnion;
		return -1;
	}

	EnterCriticalSection(&this->m_criti);
	this->m_mapUnion[iMasterGuildNumber] = lpUnion;
	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 140070100
void TUnionEx::DelAllUnion()
{
	for ( std::map<int, TUnionExInfo *>::iterator it = this->m_mapUnion.begin(); it != this->m_mapUnion.end(); ++it )
	{
		if ( it->second != NULL )
		{
			delete it->second;
		}
	}

	this->m_mapUnion.clear();
}

// 1400701A0
int TUnionEx::BreakOff(GUILD_INFO_STRUCT * lpGuild, int iRelationShipType)
{
	if ( lpGuild == NULL )
	{
		return -1;
	}

	if ( iRelationShipType == UNION_RELATIONSHIP_UNION )
	{
		return this->BreakOffUnion(lpGuild);
	}

	if ( iRelationShipType == UNION_RELATIONSHIP_RIVAL )
	{
		return this->BreakOffRival(lpGuild);
	}

	return 1;
}

// 1400701D0
int TUnionEx::BreakOffUnion(GUILD_INFO_STRUCT * lpGuild)
{
	if ( lpGuild == NULL || lpGuild->m_iUnionGuild == 0 )
	{
		return -1;
	}

	if ( lpGuild->m_iNumber != lpGuild->m_iUnionGuild )
	{
		// member guild: leaves the union
		this->SetUnionRelationShip(lpGuild->m_iNumber, lpGuild->m_iUnionGuild, 2);
		m_EXDSProtocol.DGRelationShipBreakOffSend(lpGuild->m_iNumber, lpGuild->m_iUnionGuild, UNION_RELATIONSHIP_UNION);
		return 1;
	}

	// union master: only when no other guild is left in the union
	TUnionExInfo * lpUnion = this->SearchUnion(lpGuild->m_iNumber);

	if ( lpUnion->m_mapUnionMember.size() > 1 )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = lpUnion->m_mapUnionMember.begin(); it != lpUnion->m_mapUnionMember.end(); ++it )
	{
		GUILD_INFO_STRUCT * lpMember = it->second;

		if ( lpMember != NULL && lpMember != lpGuild )
		{
			this->SetUnionRelationShip(lpMember->m_iNumber, lpMember->m_iUnionGuild, 2);
			m_EXDSProtocol.DGRelationShipBreakOffSend(lpMember->m_iNumber, lpMember->m_iUnionGuild, UNION_RELATIONSHIP_UNION);
		}
	}

	LeaveCriticalSection(&this->m_criti);

	return ( lpGuild->m_iUnionGuild != 0 ) ? -1 : 1;
}

// 140070360
int TUnionEx::BreakOffRival(GUILD_INFO_STRUCT * lpGuild)
{
	if ( lpGuild == NULL || lpGuild->m_iRivalGuild == 0 )
	{
		return -1;
	}

	this->SetRivalRelationShip(lpGuild->m_iNumber, lpGuild->m_iRivalGuild, 2);
	// the dump sends the union number (not the rival) as target guild
	m_EXDSProtocol.DGRelationShipBreakOffSend(lpGuild->m_iNumber, lpGuild->m_iUnionGuild, UNION_RELATIONSHIP_RIVAL);

	return 1;
}

// 1400703C0
void TUnionEx::RefreshAllUnion()
{
	for ( std::map<int, TUnionExInfo *>::iterator it = this->m_mapUnion.begin(); it != this->m_mapUnion.end(); ++it )
	{
		if ( it->second != NULL )
		{
			this->RefreshUnion(it->second->m_iMasterGuildNumber);
		}
	}
}

// 140070460: rebuilds the rival list of the union (every guild of the union of the rival of every member)
int TUnionEx::RefreshUnion(int iMasterGuildNumber)
{
	TUnionExInfo * lpUnion = this->SearchUnion(iMasterGuildNumber);

	if ( lpUnion == NULL )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	lpUnion->m_mapRivalMember.clear();

	for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = lpUnion->m_mapUnionMember.begin(); it != lpUnion->m_mapUnionMember.end(); ++it )
	{
		if ( it->second == NULL )
		{
			continue;
		}

		GUILD_INFO_STRUCT * lpRival = this->m_lpGuildClass->SearchGuild_Number(it->second->m_iRivalGuild);

		if ( lpRival == NULL )
		{
			continue;
		}

		TUnionExInfo * lpRivalUnion = this->SearchUnion(( lpRival->m_iUnionGuild != 0 ) ? lpRival->m_iUnionGuild : lpRival->m_iNumber);

		if ( lpRivalUnion == NULL )
		{
			continue;
		}

		for ( std::map<int, GUILD_INFO_STRUCT *>::iterator itRival = lpRivalUnion->m_mapUnionMember.begin(); itRival != lpRivalUnion->m_mapUnionMember.end(); ++itRival )
		{
			if ( itRival->second != NULL )
			{
				lpUnion->AddRival(itRival->second);
			}
		}
	}

	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 140070600
TUnionExInfo * TUnionEx::SearchUnion(int iMasterGuildNumber)
{
	EnterCriticalSection(&this->m_criti);

	std::map<int, TUnionExInfo *>::iterator it = this->m_mapUnion.find(iMasterGuildNumber);

	if ( it == this->m_mapUnion.end() )
	{
		LeaveCriticalSection(&this->m_criti);
		return NULL;
	}

	LeaveCriticalSection(&this->m_criti);
	return it->second;
}

// 140070690
int TUnionEx::AddUnionMember(int iMasterGuildNumber, int iGuildNumber)
{
	if ( this->m_lpGuildClass == NULL )
	{
		return -1;
	}

	GUILD_INFO_STRUCT * lpGuild = this->m_lpGuildClass->SearchGuild_Number(iGuildNumber);

	if ( lpGuild == NULL )
	{
		return -1;
	}

	return this->AddUnionMember(iMasterGuildNumber, lpGuild, TRUE);
}

// 1400706F0
int TUnionEx::AddUnionMember(int iMasterGuildNumber, GUILD_INFO_STRUCT * lpGuild, BOOL bUpdateDB)
{
	TUnionExInfo * lpUnion = this->SearchUnion(iMasterGuildNumber);

	if ( lpUnion == NULL || lpUnion->AddMember(lpGuild) != 1 )
	{
		return -1;
	}

	if ( bUpdateDB != FALSE && this->m_lpGuildDB != NULL )
	{
		this->m_lpGuildDB->UpdateGuildUnion(lpGuild->m_iNumber, iMasterGuildNumber);
	}

	this->RefreshUnion(iMasterGuildNumber);

	return 1;
}

// 140070770
int TUnionEx::DelUnionMember(int iMasterGuildNumber, int iGuildNumber)
{
	TUnionExInfo * lpUnion = this->SearchUnion(iMasterGuildNumber);

	if ( lpUnion == NULL || lpUnion->DelMember(iGuildNumber) != 1 )
	{
		return -1;
	}

	if ( this->m_lpGuildDB != NULL )
	{
		this->m_lpGuildDB->UpdateGuildUnion(iGuildNumber, 0);
	}

	this->RefreshUnion(iMasterGuildNumber);

	return 1;
}

// 1400707F0: C2 E8 (DGRelationShipNotificationSend) with the guild numbers of the union and / or the rivals
void TUnionEx::NotificationSend(GUILD_INFO_STRUCT * lpGuild, int iType)
{
	int iGuildList[300];
	int iCount = 0;

	memset(iGuildList, 0, sizeof(iGuildList));

	if ( lpGuild == NULL )
	{
		return;
	}

	TUnionExInfo * lpUnion = this->SearchUnion(( lpGuild->m_iUnionGuild != 0 ) ? lpGuild->m_iUnionGuild : lpGuild->m_iNumber);

	if ( lpUnion == NULL )
	{
		return;
	}

	EnterCriticalSection(&this->m_criti);

	if ( iType == 0 || iType == 1 )
	{
		for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = lpUnion->m_mapUnionMember.begin(); it != lpUnion->m_mapUnionMember.end(); ++it )
		{
			iGuildList[iCount++] = it->second->m_iNumber;
		}
	}

	if ( iType == 0 || iType == 2 )
	{
		for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = lpUnion->m_mapRivalMember.begin(); it != lpUnion->m_mapRivalMember.end(); ++it )
		{
			iGuildList[iCount++] = it->second->m_iNumber;
		}
	}

	LeaveCriticalSection(&this->m_criti);

	m_EXDSProtocol.DGRelationShipNotificationSend(1, iCount, iGuildList);
}

// 140070AD0
int TUnionEx::SetUnionRelationShip(int iRequestGuildNumber, int iTargetGuildNumber, int iType)
{
	if ( this->m_lpGuildClass == NULL || this->m_lpGuildDB == NULL || iRequestGuildNumber == iTargetGuildNumber )
	{
		return -1;
	}

	GUILD_INFO_STRUCT * lpReqGuild = this->m_lpGuildClass->SearchGuild_Number(iRequestGuildNumber);
	GUILD_INFO_STRUCT * lpTargGuild = this->m_lpGuildClass->SearchGuild_Number(iTargetGuildNumber);

	if ( iType == 1 )
	{
		if ( lpReqGuild == NULL || lpTargGuild == NULL )
		{
			return -1;
		}

		if ( lpTargGuild->m_iUnionGuild != 0 && lpTargGuild->m_iNumber != lpTargGuild->m_iUnionGuild )
		{
			return -1;
		}

		if ( this->AddUnionMember(iTargetGuildNumber, lpReqGuild->m_iNumber) == -1 )
		{
			return -1;
		}

		if ( lpTargGuild->m_iUnionGuild == 0 )
		{
			lpTargGuild->m_iUnionGuild = iTargetGuildNumber;
			this->m_lpGuildDB->UpdateGuildUnion(iTargetGuildNumber, iTargetGuildNumber);
		}

		m_EXDSProtocol.DGRelationShipListSend(lpTargGuild, UNION_RELATIONSHIP_UNION, 0, -1);
		m_EXDSProtocol.DGRelationShipListSend(lpTargGuild, UNION_RELATIONSHIP_RIVAL, 0, -1);
		this->NotificationSend(lpTargGuild, 0);

		EnterCriticalSection(&this->m_criti);

		TUnionExInfo * lpUnion = this->SearchUnion(lpTargGuild->m_iUnionGuild);

		for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = lpUnion->m_mapUnionMember.begin(); it != lpUnion->m_mapUnionMember.end(); ++it )
		{
			if ( it->second == NULL || it->second->m_iRivalGuild == 0 )
			{
				continue;
			}

			GUILD_INFO_STRUCT * lpRival = this->m_lpGuildClass->SearchGuild_Number(it->second->m_iRivalGuild);

			if ( lpRival == NULL )
			{
				continue;
			}

			this->RefreshUnion(( lpRival->m_iUnionGuild != 0 ) ? lpRival->m_iUnionGuild : lpRival->m_iNumber);
			m_EXDSProtocol.DGRelationShipListSend(lpRival, UNION_RELATIONSHIP_RIVAL, 0, -1);
			this->NotificationSend(lpRival, 1);
		}

		LeaveCriticalSection(&this->m_criti);

		return 1;
	}

	if ( iType == 2 )
	{
		if ( lpReqGuild == NULL || lpTargGuild == NULL )
		{
			return -1;
		}

		TUnionExInfo * lpUnion = this->SearchUnion(iTargetGuildNumber);

		if ( lpUnion == NULL )
		{
			return -1;
		}

		if ( this->DelUnionMember(iTargetGuildNumber, lpReqGuild->m_iNumber) == -1 )
		{
			return -1;
		}

		if ( lpUnion->IsUnion() == FALSE )
		{
			// the union is dissolved
			this->m_lpGuildDB->UpdateGuildUnion(iTargetGuildNumber, 0);
			m_EXDSProtocol.DGRelationShipNotificationSend(0x10, 1, &lpTargGuild->m_iUnionGuild);
			lpTargGuild->m_iUnionGuild = 0;
		}

		m_EXDSProtocol.DGRelationShipListSend(lpTargGuild, UNION_RELATIONSHIP_UNION, 0, -1);
		m_EXDSProtocol.DGRelationShipListSend(lpTargGuild, UNION_RELATIONSHIP_RIVAL, 0, -1);
		this->NotificationSend(lpTargGuild, 0);
		m_EXDSProtocol.DGRelationShipListSend(lpReqGuild, UNION_RELATIONSHIP_UNION, 0, -1);
		m_EXDSProtocol.DGRelationShipListSend(lpReqGuild, UNION_RELATIONSHIP_RIVAL, 0, -1);
		this->NotificationSend(lpReqGuild, 0);

		EnterCriticalSection(&this->m_criti);

		for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = lpUnion->m_mapUnionMember.begin(); it != lpUnion->m_mapUnionMember.end(); ++it )
		{
			if ( it->second == NULL || it->second->m_iRivalGuild == 0 )
			{
				continue;
			}

			GUILD_INFO_STRUCT * lpRival = this->m_lpGuildClass->SearchGuild_Number(it->second->m_iRivalGuild);

			if ( lpRival == NULL )
			{
				continue;
			}

			this->RefreshUnion(( lpRival->m_iUnionGuild != 0 ) ? lpRival->m_iUnionGuild : lpRival->m_iNumber);
			m_EXDSProtocol.DGRelationShipListSend(lpRival, UNION_RELATIONSHIP_RIVAL, 0, -1);
			this->NotificationSend(lpRival, 1);
		}

		LeaveCriticalSection(&this->m_criti);

		if ( lpReqGuild->m_iRivalGuild != 0 )
		{
			this->RefreshUnion(( lpReqGuild->m_iUnionGuild != 0 ) ? lpReqGuild->m_iUnionGuild : lpReqGuild->m_iNumber);
			m_EXDSProtocol.DGRelationShipListSend(lpReqGuild, UNION_RELATIONSHIP_RIVAL, 0, -1);
			this->NotificationSend(lpReqGuild, 1);

			GUILD_INFO_STRUCT * lpRival = this->m_lpGuildClass->SearchGuild_Number(lpReqGuild->m_iRivalGuild);

			if ( lpRival != NULL )
			{
				this->RefreshUnion(( lpRival->m_iUnionGuild != 0 ) ? lpRival->m_iUnionGuild : lpRival->m_iNumber);
				m_EXDSProtocol.DGRelationShipListSend(lpRival, UNION_RELATIONSHIP_RIVAL, 0, -1);
				this->NotificationSend(lpRival, 1);
			}
		}

		return 1;
	}

	return 1;
}

// 140070F70
int TUnionEx::SetRivalRelationShip(int iRequestGuildNumber, int iTargetGuildNumber, int iType)
{
	if ( this->m_lpGuildClass == NULL || this->m_lpGuildDB == NULL )
	{
		return -1;
	}

	GUILD_INFO_STRUCT * lpReqGuild = this->m_lpGuildClass->SearchGuild_Number(iRequestGuildNumber);
	GUILD_INFO_STRUCT * lpTargGuild = this->m_lpGuildClass->SearchGuild_Number(iTargetGuildNumber);

	if ( lpReqGuild == NULL || lpTargGuild == NULL )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	if ( iType == 1 )
	{
		if ( lpReqGuild->m_iRivalGuild != 0 || lpTargGuild->m_iRivalGuild != 0 )
		{
			LeaveCriticalSection(&this->m_criti);
			return -1;
		}

		lpReqGuild->m_iRivalGuild = lpTargGuild->m_iNumber;
		lpTargGuild->m_iRivalGuild = lpReqGuild->m_iNumber;

		this->RefreshUnion(( lpReqGuild->m_iUnionGuild != 0 ) ? lpReqGuild->m_iUnionGuild : lpReqGuild->m_iNumber);
		this->RefreshUnion(( lpTargGuild->m_iUnionGuild != 0 ) ? lpTargGuild->m_iUnionGuild : lpTargGuild->m_iNumber);

		this->m_lpGuildDB->UpdateGuildRival(iRequestGuildNumber, iTargetGuildNumber);
		this->m_lpGuildDB->UpdateGuildRival(iTargetGuildNumber, iRequestGuildNumber);
	}
	else if ( iType == 2 )
	{
		lpReqGuild->m_iRivalGuild = 0;
		lpTargGuild->m_iRivalGuild = 0;

		this->RefreshUnion(( lpReqGuild->m_iUnionGuild != 0 ) ? lpReqGuild->m_iUnionGuild : lpReqGuild->m_iNumber);
		this->RefreshUnion(( lpTargGuild->m_iUnionGuild != 0 ) ? lpTargGuild->m_iUnionGuild : lpTargGuild->m_iNumber);

		this->m_lpGuildDB->UpdateGuildRival(iRequestGuildNumber, 0);
		this->m_lpGuildDB->UpdateGuildRival(iTargetGuildNumber, 0);
	}
	else
	{
		LeaveCriticalSection(&this->m_criti);
		return 1;
	}

	m_EXDSProtocol.DGRelationShipListSend(lpReqGuild, UNION_RELATIONSHIP_RIVAL, 0, -1);
	m_EXDSProtocol.DGRelationShipListSend(lpTargGuild, UNION_RELATIONSHIP_RIVAL, 0, -1);
	this->NotificationSend(lpReqGuild, 0);
	this->NotificationSend(lpTargGuild, 0);

	LeaveCriticalSection(&this->m_criti);

	return 1;
}

// 140071150: one union per guild, then the members of the unions, then the rival lists
void TUnionEx::LoadUnion()
{
	if ( this->m_lpGuildClass == NULL || this->m_lpGuildDB == NULL )
	{
		return;
	}

	std::map<int, GUILD_INFO_STRUCT *> & mapGuild = this->m_lpGuildClass->GetNumberMap();

	for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = mapGuild.begin(); it != mapGuild.end(); ++it )
	{
		if ( it->second != NULL )
		{
			this->AddUnion(it->second->m_iNumber, it->second);
		}
	}

	for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = mapGuild.begin(); it != mapGuild.end(); ++it )
	{
		GUILD_INFO_STRUCT * lpGuild = it->second;

		if ( lpGuild != NULL && lpGuild->m_iUnionGuild != 0 && lpGuild->m_iNumber != lpGuild->m_iUnionGuild )
		{
			this->AddUnionMember(lpGuild->m_iUnionGuild, lpGuild, FALSE);
		}
	}

	this->RefreshAllUnion();
}
