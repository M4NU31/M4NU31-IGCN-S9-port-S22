//////////////////////////////////////////////////////////////////////
// GuildClass.h
// S22: CGuildClass of the dump (g_GuildClass 140268790, 0x68 bytes). Guild cache of the ExDataServer:
// double linked list of GUILD_INFO_STRUCT nodes (HeapAlloc 0x638) + map<string> (name) + map<int> (number).
#ifndef GUILDCLASS_H
#define GUILDCLASS_H

#pragma once

#include <map>
#include <string>

#define MAX_MEMBER_GUILD	80

// GUILD_INFO_STRUCT: node of the dump (0x638 bytes, HEAP_ZERO_MEMORY)
struct GUILD_INFO_STRUCT
{
	int m_iNumber;							// +0x000
	char m_szGuildName[11];					// +0x004
	BYTE m_Mark[32];						// +0x00F
	BYTE m_btCount;							// +0x02F
	char m_szMemberName[MAX_MEMBER_GUILD][11];	// +0x030 ([0] = guild master)
	BYTE m_btUse[MAX_MEMBER_GUILD];			// +0x3A0
	short m_sServer[MAX_MEMBER_GUILD];		// +0x3F0 ExDataServer index of the GameServer of the member (-1 = offline)
	BYTE m_btUnk490;						// +0x490
	int m_iScore;							// +0x494
	char m_szNotice[60];					// +0x498
	int m_bGSHasData;						// +0x4D4 member list already sent to the GameServers (head 42)
	int m_iStatus[MAX_MEMBER_GUILD];		// +0x4D8 G_Status (master 0x80, others -1 when added)
	BYTE m_btGuildType;						// +0x618
	int m_iUnionGuild;						// +0x61C
	int m_iRivalGuild;						// +0x620
	GUILD_INFO_STRUCT * m_pPrev;			// +0x628
	GUILD_INFO_STRUCT * m_pNext;			// +0x630
};
static_assert(sizeof(GUILD_INFO_STRUCT) == 0x638, "GUILD_INFO_STRUCT size");

class CGuildClass
{
public:
	CGuildClass();
	virtual ~CGuildClass();

	void Init();																// 14004B320
	void ServerConnect();														// 14004B380 (ExDBServerConnect)
	GUILD_INFO_STRUCT * AddGuild(int iNumber, char * szGuildName, BYTE * lpMark, char * szMaster, char * szNotice, int iScore);	// 14004B3B0
	void AllDelete();															// 14004B7D0
	BOOL DeleteGuild(char * szGuildName);										// 14004B870
	GUILD_INFO_STRUCT * SearchGuild(char * szGuildName);						// 14004BAE0
	GUILD_INFO_STRUCT * SearchGuild_Number(int iNumber);						// 14004BC40
	GUILD_INFO_STRUCT * AddMember(char * szGuildName, char * szMemberName, int iStatus);	// 14004BCE0
	BOOL DelMember(char * szGuildName, char * szMemberName);					// 14004BE20
	BOOL SetGuildMemberStatus(char * szGuildName, char * szMemberName, int iStatus);	// 14004BEF0
	BOOL SetGuildType(char * szGuildName, BYTE btGuildType);					// 14004C390
	BOOL SetUserIndex(char * szGuildName, char * szMemberName, int aIndex);		// 14004C3C0
	BOOL ResetUserIndex(char * szGuildName, char * szMemberName, int iServerIndex);				// 14004C480

	// Local GS-loss cleanup of transient member routing. Guild data persists.
	void ServerDown(int iServerIndex);

	int GetCount()
	{
		return this->m_iGuildCount;
	}

	std::map<int, GUILD_INFO_STRUCT *> & GetNumberMap()
	{
		return this->m_mapGuildNumber;
	}

	GUILD_INFO_STRUCT * GetHead()
	{
		return this->m_pHead;
	}

private:
	void AddTail(GUILD_INFO_STRUCT * lpGuild);									// 14004B5A0

	GUILD_INFO_STRUCT * m_pHead;						// +0x08
	GUILD_INFO_STRUCT * m_pTail;						// +0x10
	std::map<std::string, GUILD_INFO_STRUCT *> m_mapGuild;	// +0x18
	std::map<int, GUILD_INFO_STRUCT *> m_mapGuildNumber;	// +0x28
	int m_iGuildCount;									// +0x38
	CRITICAL_SECTION m_criti;							// +0x40
};

extern CGuildClass g_GuildClass;	// 140268790

#endif
