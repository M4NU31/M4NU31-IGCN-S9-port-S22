//////////////////////////////////////////////////////////////////////
// TUnionEx.h
// S22: guild union / rival relationships of the ExDataServer (g_UnionEx 14029B578, TUnionEx 0x70 bytes,
// TUnionExInfo 0x70 bytes). New in S22 (9.5 kept the unions in a map of CExDataServerProtocol).
#ifndef TUNIONEX_H
#define TUNIONEX_H

#pragma once

#include <map>
#include "GuildClass.h"

class CGuildDB;

#define UNION_RELATIONSHIP_UNION	1
#define UNION_RELATIONSHIP_RIVAL	2

class TUnionExInfo
{
public:
	TUnionExInfo();										// 1400712A0
	virtual ~TUnionExInfo();							// 140071380

	void Clear();										// 140071450
	BOOL IsUnion();										// 140071490: 2 or more guilds
	int SetUnionMaster(int iMasterGuildNumber, GUILD_INFO_STRUCT * lpMasterGuild);	// 1400714A0
	int AddMember(GUILD_INFO_STRUCT * lpGuild);			// 140071520
	int DelMember(int iGuildNumber);					// 140071580
	int AddRival(GUILD_INFO_STRUCT * lpGuild);			// 1400715F0
	GUILD_INFO_STRUCT * SearchMember(int iGuildNumber);	// 140071640

	int m_iMasterGuildNumber;									// +0x08
	char m_szMasterGuildName[9];								// +0x0C
	GUILD_INFO_STRUCT * m_lpMasterGuild;						// +0x18
	std::map<int, GUILD_INFO_STRUCT *> m_mapUnionMember;		// +0x20
	std::map<int, GUILD_INFO_STRUCT *> m_mapRivalMember;		// +0x30
	CRITICAL_SECTION m_criti;									// +0x40
};

class TUnionEx
{
public:
	TUnionEx();											// 14006FE10
	virtual ~TUnionEx();								// 14006FED0

	int SetGuildDB(CGuildDB * lpGuildDB);				// 14006FF50
	int SetGuildClass(CGuildClass * lpGuildClass);		// 14006FF70
	int AddUnion(int iMasterGuildNumber, GUILD_INFO_STRUCT * lpMasterGuild);	// 14006FF90
	void DelAllUnion();									// 140070100
	int BreakOff(GUILD_INFO_STRUCT * lpGuild, int iRelationShipType);	// 1400701A0
	void RefreshAllUnion();								// 1400703C0
	int RefreshUnion(int iMasterGuildNumber);			// 140070460
	TUnionExInfo * SearchUnion(int iMasterGuildNumber);	// 140070600
	int AddUnionMember(int iMasterGuildNumber, int iGuildNumber);	// 140070690
	int AddUnionMember(int iMasterGuildNumber, GUILD_INFO_STRUCT * lpGuild, BOOL bUpdateDB);	// 1400706F0
	int DelUnionMember(int iMasterGuildNumber, int iGuildNumber);	// 140070770
	void NotificationSend(GUILD_INFO_STRUCT * lpGuild, int iType);	// 1400707F0 (0 = union + rivals, 1 = union, 2 = rivals)
	int SetUnionRelationShip(int iRequestGuildNumber, int iTargetGuildNumber, int iType);	// 140070AD0 (1 = join, 2 = break)
	int SetRivalRelationShip(int iRequestGuildNumber, int iTargetGuildNumber, int iType);	// 140070F70 (1 = join, 2 = break)
	void LoadUnion();									// 140071150

private:
	int BreakOffUnion(GUILD_INFO_STRUCT * lpGuild);		// 1400701D0
	int BreakOffRival(GUILD_INFO_STRUCT * lpGuild);		// 140070360

	std::map<int, TUnionExInfo *> m_mapUnion;			// +0x08
	CGuildClass * m_lpGuildClass;						// +0x30
	CGuildDB * m_lpGuildDB;								// +0x38
	CRITICAL_SECTION m_criti;							// +0x40
};

extern TUnionEx g_UnionEx;	// 14029B578

#endif
