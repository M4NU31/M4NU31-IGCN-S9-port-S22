//////////////////////////////////////////////////////////////////////
// EventMapPointIntegrationDS.h
// S22: EventMapPointIntegrationDS of the dump (object g_EventMapPointIntegrationDS 140312F98, RTTI
// .?AVEventMapPointIntegrationDS@@, 0x7408 bytes, 140009640..1400098BB). Daily event map enter limit
// (IGC_EventMapEnterCount_Get / Set, table IGC_EventMapEnterLimit) and the relay of the event state between
// the GameServers of a server group. ExDataServer head FD: C2 FD:00 relay, C1 FD:01..04 event remain time /
// entry from another server, FD:FB enter count load, FD:FC save, FD:FE relay.
#ifndef EVENTMAPPOINTINTEGRATIONDS_H
#define EVENTMAPPOINTINTEGRATIONDS_H

#pragma once

#include <mutex>

#pragma pack(push, 1)
struct SDHP_REQ_EVENT_REMAIN_TIME	// C1 FD:01 GS -> ExDataServer, 32 bytes (14003C350)
{
	PBMSG_HEAD2 h;							// +0x00
	int aIndex;								// +0x04
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x08
	char szName[MAX_ACCOUNT_LEN+1];			// +0x13
	BYTE btEventType;						// +0x1E EVENT_REMAIN_TIME_TYPE of the GS
	BYTE btParam;							// +0x1F
};

struct SDHP_EVENT_REMAIN_TIME_QUERY	// C1 FD:01 ExDataServer -> server of the event, 36 bytes (14003C350)
{
	PBMSG_HEAD2 h;							// +0x00
	int iServerCode;						// +0x04 server of the user
	int aIndex;								// +0x08
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x0C
	char szName[MAX_ACCOUNT_LEN+1];			// +0x17
	BYTE btEventType;						// +0x22
	BYTE btParam;							// +0x23
};
static_assert(sizeof(SDHP_EVENT_REMAIN_TIME_QUERY) == 36, "SDHP_EVENT_REMAIN_TIME_QUERY size");

struct SDHP_EVENT_REMAIN_TIME_INFO	// C1 FD:02 server of the event -> ExDataServer, 44 bytes (14003C4A0)
{
	PBMSG_HEAD2 h;							// +0x00
	int iServerCode;						// +0x04 server of the user
	int aIndex;								// +0x08
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x0C
	char szName[MAX_ACCOUNT_LEN+1];			// +0x17
	BYTE btEventType;						// +0x22
	BYTE btParam;							// +0x23
	BYTE btEnteredUser;						// +0x24
	BYTE btUnk25;							// +0x25
	WORD wRemainTime;						// +0x26
	BYTE btExtra;							// +0x28
	BYTE btUnk29[3];						// +0x29
};

struct SDHP_ANS_EVENT_REMAIN_TIME	// C1 FD:02 ExDataServer -> server of the user, 40 bytes (14003C4A0)
{
	PBMSG_HEAD2 h;							// +0x00
	int aIndex;								// +0x04
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x08
	char szName[MAX_ACCOUNT_LEN+1];			// +0x13
	BYTE btEventType;						// +0x1E
	BYTE btParam;							// +0x1F
	BYTE btEnteredUser;						// +0x20
	BYTE btUnk21;							// +0x21
	WORD wRemainTime;						// +0x22
	BYTE btExtra;							// +0x24
	BYTE btUnk25[3];						// +0x25
};
static_assert(sizeof(SDHP_ANS_EVENT_REMAIN_TIME) == 40, "SDHP_ANS_EVENT_REMAIN_TIME size");

struct SDHP_REQ_EVENTMAP_ENTER	// C1 FD:03 GS -> ExDataServer (14003C600)
{
	PBMSG_HEAD2 h;							// +0x00
	int aIndex;								// +0x04
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x08
	char szName[MAX_ACCOUNT_LEN+1];			// +0x13
	BYTE btData[4];							// +0x1E event / level / ticket / pass
	BYTE btPad22[2]; // original request36 bytes
};

struct SDHP_EVENTMAP_ENTER	// C1 FD:03 ExDataServer -> server kind 3 (market) of the group, 40 bytes (14003C600)
{
	PBMSG_HEAD2 h;							// +0x00
	int iServerCode;						// +0x04 server of the user
	int aIndex;								// +0x08
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x0C
	char szName[MAX_ACCOUNT_LEN+1];			// +0x17
	BYTE btData[4];							// +0x22
	BYTE btUnk26[2];						// +0x26
};
static_assert(sizeof(SDHP_EVENTMAP_ENTER) == 40, "SDHP_EVENTMAP_ENTER size");

struct SDHP_EVENTMAP_ENTER_INFO	// C1 FD:04 market -> ExDataServer (14003C750)
{
	PBMSG_HEAD2 h;							// +0x00
	int iServerCode;						// +0x04 server of the user
	int aIndex;								// +0x08
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x0C
	char szName[MAX_ACCOUNT_LEN+1];			// +0x17
	BYTE btData[5];							// +0x22 event / level / ticket / pass / result
	BYTE btPad27; // original market reply40 bytes
};

struct SDHP_ANS_EVENTMAP_ENTER	// C1 FD:04 ExDataServer -> server of the user, 36 bytes (14003C750)
{
	PBMSG_HEAD2 h;							// +0x00
	int aIndex;								// +0x04
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x08
	char szName[MAX_ACCOUNT_LEN+1];			// +0x13
	BYTE btData[5];							// +0x1E
	BYTE btUnk23;							// +0x23
};
static_assert(sizeof(SDHP_ANS_EVENTMAP_ENTER) == 36, "SDHP_ANS_EVENTMAP_ENTER size");

struct PMSG_REQ_EVENTMAP_ENTERCOUNT	// C1 FD:FB GS -> ExDataServer (14003C8A0)
{
	PBMSG_HEAD2 h;							// +0x00
	int aIndex;								// +0x04
	char szName[MAX_ACCOUNT_LEN+1];			// +0x08
	BYTE btPad13; // original FD:FB request20 bytes
};

struct PMSG_EVENTMAP_ENTERCOUNT	// C1 FD:FB ExDataServer -> GS (answer, 14003C8A0) and C1 FD:FC GS -> ExDataServer (save, 14003C990), 28 bytes
{
	PBMSG_HEAD2 h;							// +0x00
	char szName[MAX_ACCOUNT_LEN+1];			// +0x04
	BYTE btPad0F;							// +0x0F
	int aIndex;								// +0x10
	BYTE btBloodCastle;						// +0x14
	BYTE btChaosCastle;						// +0x15
	BYTE btDevilSquare;						// +0x16
	BYTE btDoppelGanger;					// +0x17
	BYTE btImperialGuardian;				// +0x18
	BYTE btIllusionTempleRenewal;			// +0x19
	BYTE btBossBattle;						// +0x1A
	BYTE btLabyrinth;						// +0x1B
};
static_assert(sizeof(PMSG_EVENTMAP_ENTERCOUNT) == 28, "PMSG_EVENTMAP_ENTERCOUNT size");

struct PMSG_EVENTMAP_RELAY	// C1 FD:FE GS -> ExDataServer -> every GS of the server group of +0x06 (14003C9F0)
{
	PBMSG_HEAD2 h;							// +0x00
	WORD wUnk04;							// +0x04
	WORD wServerGroup;						// +0x06
};
#pragma pack(pop)

class EventMapPointIntegrationDS
{
public:
	EventMapPointIntegrationDS();			// 1400095B0
	virtual ~EventMapPointIntegrationDS();	// 1400095E0

	BOOL Connect();							// 140009640
	bool GetEnterCount(char * szName, BYTE * btBloodCastle, BYTE * btChaosCastle, BYTE * btDevilSquare, BYTE * btDoppelGanger,
		BYTE * btImperialGuardian, BYTE * btIllusionTempleRenewal, BYTE * btBossBattle, BYTE * btLabyrinth);	// 1400096E0
	void SetEnterCount(char * szName, BYTE btBloodCastle, BYTE btChaosCastle, BYTE btDevilSquare, BYTE btDoppelGanger,
		BYTE btImperialGuardian, BYTE btIllusionTempleRenewal, BYTE btBossBattle, BYTE btLabyrinth);	// 140009810
	void ResetEnterLimit();					// 1400098B0 (menu "EventMapEnterLimit Reset")

	std::mutex m_QueryLock; // serializes this owner's whole SQL operations
	CQuery m_DBQuery;						// native query at+0x08; SDK layout is local
};

extern EventMapPointIntegrationDS g_EventMapPointIntegrationDS;

int EventRemainTimeGetServerKind(int iEventType);	// 1400098C0

void GDEventMapRelayGroup(int aIndex, LPBYTE aRecv);								// C2 FD:00 14003C2B0
void GDReqEventRemainTime(int aIndex, SDHP_REQ_EVENT_REMAIN_TIME * lpMsg);			// FD:01 14003C350
void GDAnsEventRemainTime(int aIndex, SDHP_EVENT_REMAIN_TIME_INFO * lpMsg);			// FD:02 14003C4A0
void GDReqEventMapEnter(int aIndex, SDHP_REQ_EVENTMAP_ENTER * lpMsg);				// FD:03 14003C600
void GDAnsEventMapEnter(int aIndex, SDHP_EVENTMAP_ENTER_INFO * lpMsg);				// FD:04 14003C750
void GDReqEventMapEnterCount(int aIndex, PMSG_REQ_EVENTMAP_ENTERCOUNT * lpMsg);		// FD:FB 14003C8A0
void GDReqEventMapEnterCountSave(int aIndex, PMSG_EVENTMAP_ENTERCOUNT * lpMsg);		// FD:FC 14003C990
void GDEventMapRelayServerGroup(int aIndex, PMSG_EVENTMAP_RELAY * lpMsg);			// FD:FE 14003C9F0

#endif
