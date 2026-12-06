//////////////////////////////////////////////////////////////////////
// GuildDB.h
// S22: CGuildDB of the dump (g_GuildDB 1402687F8, 0x1D0D0 bytes): guild / guild member / guild matching SQL.
// Dump layout: 4 locks (+0x10 / +0x40 / +0x70 / +0xA0, CRITICAL_SECTION + counter) and 4 CQuery
// (+0xD0 union / status / type, +0x74D0 GuildMember, +0xE8D0 GuildMark (binary), +0x15CD0 Guild).
#ifndef GUILDDB_H
#define GUILDDB_H

#pragma once

#include "Query.h"

#pragma pack(push, 1)

// Guild matching board entry (dump IGC_GetGuildMatchingList reader 14004E140). The S22 DataServer dump uses 0xDB bytes,
// but the S22 GameServer dump sends (A3:02, 1403DC030) and reads (A3:00 / A3:01 answers, 1403DBD30, stride 0xE3, copied
// as is to the client ED:00) 0xE3 bytes: 8 more bytes before nGuildMasterLevel. The port uses the GameServer layout
// (identical to GameServer protocol.h _stGuildMatchingList).
struct _stGuildMatchingList
{
	char szMemo[41];			// +0x00
	char szRegistrant[11];		// +0x29
	char szGuildName[9];		// +0x34
	BYTE btGuildMemberCnt;		// +0x3D
	BYTE btUnk3E[13];			// +0x3E: not filled (DS dump: 5 bytes here, the GameServer 13)
	int nGuildMasterLevel;		// +0x4B (DS dump +0x43)
	int nBoardNumber;			// +0x4F identNo
	int nGuildNumber;			// +0x53
	BYTE btGensType;			// +0x57
	char szDescription[101];	// +0x58
	WORD wReqMinLevel;			// +0xBD
	WORD wReqMaxLevel;			// +0xBF
	WORD wGuildAverageLevel;	// +0xC1
	BYTE btGuildMark[32];		// +0xC3
};
static_assert(sizeof(_stGuildMatchingList) == 0xE3, "_stGuildMatchingList size (GameServer protocol.h)");

// Applicant list entry of A3:07 (dump 14004EC40, IGC_GetWaitGuildMatching), 0x14 bytes
struct _stGuildMatchingAllowList
{
	char szName[11];			// +0x00
	BYTE btClass;				// +0x0B
	int nLevel;					// +0x0C
	int nReserved;				// +0x10 (never written by the dump)
};
static_assert(sizeof(_stGuildMatchingAllowList) == 0x14, "_stGuildMatchingAllowList size");

#pragma pack(pop)

// Applicant data of A3:04 (same layout as 9.5, default alignment), 0x18 bytes
struct _stGuildMatchingAllowListDB
{
	int nGuildNumber;			// +0x00
	char szApplicantName[11];	// +0x04
	BYTE btApplicantClass;		// +0x0F
	int nApplicantLevel;		// +0x10
	BYTE btState;				// +0x14
};
static_assert(sizeof(_stGuildMatchingAllowListDB) == 0x18, "_stGuildMatchingAllowListDB size");

// Output of GetGuildMemberInfo (dump 14004D720)
struct GUILD_MEMBER_DB_INFO
{
	char szGuildName[12];		// +0x00 G_Name (8 chars read)
	int iLevel;					// +0x0C G_Level
	int iStatus;				// +0x10 G_Status
};

class CGuildDB
{
public:
	CGuildDB();
	virtual ~CGuildDB();

	BOOL Connect();																	// 14004C9C0
	int CreateDBGuild(char * szGuildName, char * szMaster, BYTE * lpMark);			// 14004CBE0
	int GetDBGuildNumber(char * szGuildName);										// 14004CDB0
	void LoadUnion();																// 14004CE30
	BOOL LoadGuild();																// 14004CE70
	BOOL UpdateScore(char * szGuildName, int iScore);								// 14004D230
	BOOL SaveNotice(char * szGuildName, char * szNotice);							// 14004D300
	BOOL UpdateGuildMemberStatus(char * szGuildName, char * szMemberName, int iStatus);	// 14004D410
	BOOL UpdateGuildType(char * szGuildName, int iGuildType);						// 14004D4F0
	BOOL UpdateGuildUnion(int iGuildNumber, int iUnionNumber);						// 14004D5C0
	BOOL UpdateGuildRival(int iGuildNumber, int iRivalNumber);						// 14004D670
	BOOL GetGuildMemberInfo(char * szMemberName, GUILD_MEMBER_DB_INFO * lpInfo);	// 14004D720
	int GetGuildLeaveDays(char * szName);											// 14004D820
	int GetGuildAverageLevel(char * szGuildName);									// 14004D900
	BOOL DelDBGuild(char * szGuildName);											// 14004DA90
	BOOL IsDBGuildMemberExists(char * szName);										// 14004DB20
	BOOL IsDBGuildMasterExists(char * szName);										// 14004DBC0
	BOOL AddDBGuildMember(char * szGuildName, char * szMemberName);					// 14004DC60
	BOOL DelDBGuildMember(char * szMemberName);										// 14004DCF0
	BOOL DelAllDBGuildMember(char * szGuildName);									// 14004DD80
	BOOL SetGuildLeaveDate(char * szName);											// 14004DE10
	BOOL PeriodBuffInsert(char * szGuildName, WORD wBuffIndex, BYTE btEffectType1, BYTE btEffectType2, DWORD dwDuration, __int64 lExpireDate);	// 14004DEF0
	BOOL GuildMemberBuffDelete(WORD * lpBuffIndex, BYTE btCount);					// 14004E090
	int GetGuildMatchingList(int nPage, _stGuildMatchingList * lpList);				// 14004E140
	int GetGuildMatchingListKeyword(int nPage, char * szKeyword, _stGuildMatchingList * lpList);	// 14004E370
	int GetGuildMatchingListCount();												// 14004E5F0
	BOOL InsertGuildMatchingList(_stGuildMatchingList stList);						// 14004E680
	int GetGuildMatchingRegCheck(int nGuildNumber);									// 14004E880
	int DeleteGuildMatchingData(int nGuildNumber);									// 14004E920
	BOOL InsertGuildMatchingWaitList(_stGuildMatchingAllowListDB stAllowList);		// 14004E9C0
	int GetGuildMatchingWaitState(char * szName);									// 14004EAD0
	BOOL DelGuildMatchingWaitState(char * szName);									// 14004EB90
	int GetWaitGuildMatching(int nGuildNumber, _stGuildMatchingAllowList * lpList);	// 14004EC40
	int SetGuildMatchingWaitState(char * szName, int iState);						// 14004ED30
	BOOL GetGuildMatchingWaitStateList(char * szName, char * szGuildName, char * szGuildMasterName);	// 14004EDE0
	int GetGuildMatchingAcceptNRejectInfo(char * szName);							// 14004EEB0
	int IsApplicantListGuildMatching(int nGuildNumber);								// 14004EF50
	BOOL UpdateGuildMatchingMemberCount(char * szGuildName, int iCount);			// 14004EFF0
	int GetGuildBuff(int iGuildNumber, int * lpGuildBuff);							// 14004F080

	CQuery m_UnionDB;			// +0x00D0
	CQuery m_GuildMemberDB;		// +0x74D0
	CQuery m_GuildMarkDB;		// +0xE8D0
	CQuery m_GuildDB;			// +0x15CD0

private:
	CRITICAL_SECTION m_UnionLock;		// +0x10
	CRITICAL_SECTION m_MemberLock;		// +0x40
	CRITICAL_SECTION m_UnusedLock;		// +0x70
	CRITICAL_SECTION m_GuildLock;		// +0xA0
};

extern CGuildDB g_GuildDB;	// 1402687F8

#endif
