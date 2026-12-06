//////////////////////////////////////////////////////////////////////
// PartyMatching.h
// S22: party matching of the ExDataServer.
//  - CPartyMatching (g_PartyMatching 14029B788, 0x50 bytes): parties in memory (list of PARTYMATCHING_PARTYDATA)
//  - CPartyMatchingDB (14029B7D8, no RTTI): IGC_* party matching procedures (3 CQuery + lock)
// 9.5 CPartyMatchingData / m_PMatchingDB of CExDataServerProtocol replaced.
#ifndef PARTYMATCHING_H
#define PARTYMATCHING_H

#pragma once

#include "Query.h"

#define MAX_PARTYMATCHING_MEMBER	5

#pragma pack(push, 1)

// party list entry member (15 bytes)
struct _PARTY_MATCHING_MEMBER
{
	char szName[11];				// +0x00
	WORD wLevel;					// +0x0B
	WORD wClass;					// +0x0D
};

// party list entry (IGC_GetPartyMatchingList readers 14005B5E0 / 14005B800 / 14005BA40), 123 bytes
struct _PARTY_INFO_LIST
{
	char szTitle[41];				// +0x00
	BYTE btGensType;				// +0x29
	BYTE btUsePassword;				// +0x2A
	BYTE btCurPartyMemberCnt;		// +0x2B
	WORD nMinLevel;					// +0x2C
	WORD nMaxLevel;					// +0x2E
	_PARTY_MATCHING_MEMBER stMember[MAX_PARTYMATCHING_MEMBER];	// +0x30 ([0] = leader)
};
static_assert(sizeof(_PARTY_INFO_LIST) == 123, "_PARTY_INFO_LIST size");

// wait list entry (IGC_GetPartyMatchingWaitListForLeader 14005C3D0), 20 bytes
struct _PARTY_MEMBER_WAIT_LIST
{
	char szName[11];				// +0x00
	BYTE btClass;					// +0x0B
	int nLevel;						// +0x0C
	int nJoinType;					// +0x10
};
static_assert(sizeof(_PARTY_MEMBER_WAIT_LIST) == 20, "_PARTY_MEMBER_WAIT_LIST size");

#pragma pack(pop)

// party slot (0x28 bytes)
struct PARTYMATCHING_PARTYUSERDATA
{
	int iUsedInfo;					// +0x00
	int iUserConnected;				// +0x04
	int iUserIndex;					// +0x08 user index on the GameServer
	int iServerNumber;				// +0x0C server code (channel) of the user, -1 offline
	int iServerIndex;				// +0x10 ExDataServer index of the GameServer, -1 offline
	char szUserName[11];			// +0x14
	BYTE btPad1F;					// +0x1F
	int iLevel;						// +0x20
	BYTE btClass;					// +0x24
	BYTE btEnergyElf;				// +0x25
	BYTE btMuHelperAssist;			// +0x26
	BYTE btPad27;					// +0x27
};
static_assert(sizeof(PARTYMATCHING_PARTYUSERDATA) == 0x28, "PARTYMATCHING_PARTYUSERDATA size");

// party node (0xF0 bytes, HeapAlloc)
struct PARTYMATCHING_PARTYDATA
{
	int m_iFlag;					// +0x00 (never set in the dump, see Proc)
	int m_iUnk04;					// +0x04 1 when created
	int m_UserCount;				// +0x08
	int m_PartyMatchingIndex;		// +0x0C
	__int64 m_LastUseTime;			// +0x10
	PARTYMATCHING_PARTYUSERDATA m_UserData[MAX_PARTYMATCHING_MEMBER];	// +0x18 ([0] = leader)
	PARTYMATCHING_PARTYDATA * m_pPrev;	// +0xE0
	PARTYMATCHING_PARTYDATA * m_pNext;	// +0xE8
};
static_assert(sizeof(PARTYMATCHING_PARTYDATA) == 0xF0, "PARTYMATCHING_PARTYDATA size");

class CPartyMatching
{
public:
	CPartyMatching();								// 140059B30
	virtual ~CPartyMatching();						// 140059BA0

	void Init();									// 140059BD0
	void Proc();									// 140059BF0 (ExDBPartyMatchingProc)
	PARTYMATCHING_PARTYDATA * CreateParty(int iServerNumber, int iServerIndex, int iUserIndex, char * szLeaderName, int iLevel, BYTE btClass, BYTE btEnergyElf);	// 140059D60
	void DeleteParty(char * szLeaderName);			// 140059F00
	int AddPartyMember(int iServerNumber, int iServerIndex, int iUserIndex, char * szMemberName, char * szLeaderName, int iLevel, BYTE btClass, BYTE btEnergyElf, BYTE btMuHelperAssist);	// 14005A020
	int DelPartyMember(char * szMemberName, char * szLeaderName);	// 14005A1C0
	PARTYMATCHING_PARTYDATA * GetPartyDataByMaster(char * szLeaderName);	// 14005A2D0
	PARTYMATCHING_PARTYDATA * GetPartyDataByNumber(int iPartyMatchingIndex);	// 14005A370
	PARTYMATCHING_PARTYDATA * GetPartyDataByMember(char * szMemberName);	// 14005A3F0
	void DeleteAllParty();							// 14005A530
	BOOL IsMemberOnLeaderServer(char * szMemberName, char * szLeaderName);	// 14005A5B0
	int ConnectMember(char * szMemberName, int iServerNumber, int iServerIndex, int iUserIndex);	// 14005A690
	int DisconnectMember(char * szMemberName, int iServerIndex);		// 14005A7C0
	// Local GS-loss cleanup: preserve party membership; invalidate only the
	// failed EX connection, persist offline members and notify surviving peers.
	void ServerDown(int iServerIndex);
	int ChangeLeader(char * szLeaderName, char * szNewLeaderName, BOOL bByName);	// 14005AB90
	int GetEnergyElfCount(char * szLeaderName);		// 14005AF20

private:
	void AddTail(PARTYMATCHING_PARTYDATA * lpParty);	// 14005A4C0
	void DeletePartyWaitList(char * szLeaderName);		// common tail of Proc / DisconnectMember

	int m_iPartyCount;								// +0x08
	int m_iNextIndex;								// +0x0C
	PARTYMATCHING_PARTYDATA * m_pHead;				// +0x10
	PARTYMATCHING_PARTYDATA * m_pTail;				// +0x18
	PARTYMATCHING_PARTYDATA * m_pNew;				// +0x20
	CRITICAL_SECTION m_criti;						// +0x28
};

class CPartyMatchingDB
{
public:
	CPartyMatchingDB();								// 14005AFD0
	~CPartyMatchingDB();							// 14005B010

	BOOL Connect();									// 14005B050
	void LoadPartyInfo();							// 14005B210
	int GetRandomParty(int iLevel, BYTE btGensType, BYTE btEnergyElf, char * szLeaderName);	// 14005B510
	int GetPartyMatchingList(int nPage, _PARTY_INFO_LIST * lpList);		// 14005B5E0
	int GetPartyMatchingListKeyword(int nPage, char * szKeyword, _PARTY_INFO_LIST * lpList);	// 14005B800
	int GetPartyMatchingListJoinAble(int nPage, int iLevel, BYTE btGensType, BYTE btEnergyElf, _PARTY_INFO_LIST * lpList);	// 14005BA40
	int GetPartyMatchingListJoinAbleTotalCount(int iLevel, BYTE btGensType, BYTE btEnergyElf);	// 14005BC80
	int GetPartyMatchingListCount();				// 14005BCF0
	int InsertPartyMatchingList(char * szLeaderName, char * szTitle, char * szPassword, WORD wMinLevel, WORD wMaxLevel, BYTE btCount,
		BYTE btIsEnergyElfInParty, BYTE btUsePassword, BYTE btAcceptType, int iChannel, BYTE btGensType, BYTE btEnergyElfRequire, WORD wLeaderLevel, BYTE btLeaderClass);	// 14005BD50
	int GetPartyMatchingPassWordInfo(char * szLeaderName, char * szPassword, BYTE * lpUsePassword, char * szTitle, BYTE * lpAcceptType, WORD * lpMinLevel, WORD * lpMaxLevel, BYTE * lpGensType);	// 14005BF50
	int CheckPartyMatchingEnergyElf(char * szLeaderName, BYTE btEnergyElf);	// 14005C0D0
	int InsertWaitPartyMatching(char * szLeaderName, char * szMemberName, BYTE btClass, int iLevel, int iDBNumber, BYTE btEnergyElf, BYTE btMuHelperAssist, BYTE btJoinType);	// 14005C1B0
	int GetPartyMatchingWaitList(char * szMemberName, char * szLeaderName);	// 14005C2E0: 0 = in a wait list
	int GetPartyMatchingWaitListForLeader(char * szLeaderName, _PARTY_MEMBER_WAIT_LIST * lpList);	// 14005C3D0
	void GetPartyMatchingLeaderTitle(char * szLeaderName, char * szTitle);	// 14005C500
	void DeleteAllPartyMatchingList();				// 14005C5E0
	int DeletePartyMatchingList(char * szLeaderName);	// 14005C630
	int DeleteWaitPartyMatchingList(char * szMemberName);	// 14005C6E0
	int UpdatePartyMatchingMemberCount(char * szLeaderName, int iCount);	// 14005C790
	int UpdatePartyMatchingEnergyElfStatus(char * szLeaderName, int iCount);	// 14005C840
	int SetPartyMemberMuHelperAssist(char * szName, BYTE btAssist);	// 14005C8F0
	int UpdatePartyMatchingList(char * szLeaderName, char * szNewLeaderName, int iChannel, short sLevel, BYTE btClass);	// 14005C9A0
	int GetPartyMatchingWaitMemberInfo(char * szMemberName, int * lpLevel, BYTE * lpClass, BYTE * lpEnergyElf, BYTE * lpMuHelperAssist);	// 14005CA80
	int PartyMatchingInfoLoad(char * szName, char * szTitle, char * szPassword, WORD * lpMinLevel, WORD * lpMaxLevel, BYTE * lpUsePassword, BYTE * lpAcceptType, BYTE * lpEnergyElfRequire);	// 14005CBA0
	int PartyMatchingInfoSave(char * szName, char * szTitle, char * szPassword, WORD wMinLevel, WORD wMaxLevel, BYTE btUsePassword, BYTE btAcceptType, BYTE btEnergyElfRequire);	// 14005CD30
	int CreateParty(char * szLeaderName, int iChannel, int iLevel, WORD wClass, BYTE btEnergyElf);	// 14005CE40
	int DeleteParty(char * szLeaderName);			// 14005CF30
	int AddPartyMember(char * szLeaderName, char * szMemberName, int iLevel, WORD wClass, BYTE btEnergyElf, BYTE btMuHelperAssist, int iChannel);	// 14005CFF0
	int DelPartyMember(char * szLeaderName, char * szMemberName);	// 14005D100
	int ConnectPartyMember(char * szLeaderName, char * szMemberName, int iChannel);	// 14005D1E0
	int DisconnectPartyMember(char * szLeaderName, char * szMemberName);	// 14005D2D0
	int ChangePartyLeader(char * szLeaderName, char * szNewLeaderName);	// 14005D3C0

private:
	int ReadPartyList(_PARTY_INFO_LIST * lpList);	// common reader of the 3 list procedures
	int ExecResult(CQuery * lpQuery);				// fetch + close, 0 = row read, -1 = no row

	CQuery m_ListDB;								// +0x00000
	CQuery m_PartyDB;								// +0x07400
	CQuery m_MemberDB;								// +0x0E800
	CRITICAL_SECTION m_criti;						// +0x15C00
};

extern CPartyMatching g_PartyMatching;			// 14029B788
extern CPartyMatchingDB g_PartyMatchingDB;		// 14029B7D8

#endif
