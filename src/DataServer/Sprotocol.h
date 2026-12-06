//////////////////////////////////////////////////////////////////////
// Sprotocol.h
// S22: JoinServer of the dump. CLoginServerProtocol (RTTI, object m_JSProtocol 1403978E0, 0x92B470 bytes,
// constructor 1400689A0), CLoginServerData (RTTI, 1403C3110, constructor 140067430) and CLoginUserData
// (RTTI, 1403D5A80, constructor 140067820). Dispatcher 140068FD0 (called by the JS queue thread 14004AE40).
// 9.5 removed: the UDP keep alive to the ConnectServer (WzUdp, ConnectServerThread), the map move vector
// (S22 keeps the move data in the user entry), GetPrivateProfileString of IGCDS.ini.
#if !defined(AFX_SPROTOCOL_H__5309DA38_D6AD_420B_896B_CB391FCD3624__INCLUDED_)
#define AFX_SPROTOCOL_H__5309DA38_D6AD_420B_896B_CB391FCD3624__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <atomic>
#include <thread>
#include <stddef.h>

#define MAX_LOGIN_USER		45000	// 0xAFC8
#define MAX_LOGIN_SERVER	1001	// 0x3E9
#define MAX_CHANNEL_LIST	20		// 0x14
#define MAX_LOGIN_HWID_LEN	40		// HWID field of SDHP_IDPASS / PMSG_ANS_MAPSVRAUTH / tagJOIN_SERVER_USER_DATA, no terminator
#define MAX_JS_LUAQUERY_ROWS	32	// 0x20 rows per packet
#define JS_LUAQUERY_COLUMN_SIZE	95	// 0x5F

#pragma pack(push, 1)

// ---------------------------------------------------------------------------------------------
// GJ 0x00 GameServer login (140069210). 232 bytes as the GameServer port (GS dump 14063DC40).
struct SDHP_JOINSERVER_LOGIN
{
	PBMSG_HEAD h;				// +0
	BYTE Type;					// +3
	WORD Port;					// +4
	char ServerName[50];		// +6
	WORD ServerCode;			// +56 (0x38)
	short ServerVIP;			// +58 (0x3A) VIP level needed, < 0 no VIP server
	BYTE btType;				// +60 (0x3C) channel type (EC:00 list / EC:01 answer)
	BYTE btPad61;
	WORD IPLimitGeneral;		// +62 (0x3E)
	WORD IPLimitOffPlayer;		// +64 (0x40)
	WORD HWIDLimitGeneral;		// +66 (0x42)
	WORD HWIDLimitOffPlayer;	// +68 (0x44)
	BYTE btPad70[2];
	int ServerType;				// +72 (0x48) 0 Normal, 1 Siege, 2 Arca, 3 Market, 4 Battle Core, 5 Instance
	int PlayMode;				// +76 (0x4C)
	BYTE btUnk80[152];			// +80
};
static_assert(sizeof(SDHP_JOINSERVER_LOGIN) == 232, "SDHP_JOINSERVER_LOGIN size");

// JG 0x00 answer (28 bytes)
struct SDHP_JOINSERVER_LOGIN_RESULT
{
	PBMSG_HEAD h;				// +0
	BYTE Result;				// +3 1 ok, 0 server code already used
	BYTE btUnk4[24];			// +4 (zero)
};
static_assert(sizeof(SDHP_JOINSERVER_LOGIN_RESULT) == 0x1C, "SDHP_JOINSERVER_LOGIN_RESULT size");

// GJ 0x01 account login (140069400)
struct SDHP_IDPASS
{
	PBMSG_HEAD h;				// +0
	char Id[10];				// +3
	char Pass[20];				// +13 (0x0D)
	BYTE btPad33;
	short Number;				// +34 (0x22)
	char HWID[MAX_LOGIN_HWID_LEN];	// +36 (0x24) not terminated: IpAddress follows (see CopyHWID)
	char IpAddress[17];			// +76 (0x4C)
	BYTE btConnectMemberCheck;	// +93 (0x5D) ConnectMemberDB check (IsUseDBConnectMember)
};

// JG 0x01 answer (44 bytes)
struct SDHP_IDPASSRESULT
{
	PBMSG_HEAD h;				// +0
	BYTE result;				// +3
	short Number;				// +4
	char Id[10];				// +6
	int UserNumber;				// +16 (0x10)
	int DBNumber;				// +20 (0x14) memb_guid
	char JoominNumber[20];		// +24 (0x18) password of the packet
};
static_assert(sizeof(SDHP_IDPASSRESULT) == 0x2C, "SDHP_IDPASSRESULT size");

// GJ 0x02 login fail (14006ACE0)
// Native GS sender transmits28bytes: padding17..19 is retained before its two reservation identifiers.
struct SDHP_JOINFAIL
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	short Number;				// +4
	char Id[11];				// +6
	BYTE btPad17[3];
	int UserNumber;				// +20 (0x14), native GS sub_14063E1C0
	int DBNumber;				// +24 (0x18), native GS sub_14063E1C0
};

// GJ 0x04 account block (14006AE00)
struct SDHP_COMMAND_BLOCK
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	short Number;				// +4
	char Id[11];				// +6
	BYTE btPad17;
	int UserNumber;				// +18
	int DBNumber;				// +22
	BYTE BlockCode;				// +26
};

// GJ 0x05 user close (14006AE70), GJ 0xFE kill user (14006C4D0)
struct SDHP_USERCLOSE_ID
{
	PBMSG_HEAD h;				// +0
	char szId[10];				// +3
	char szName[10];			// +13
	WORD Level;					// +23
	BYTE DbClass;				// +25
};

// GJ 0x06 bill search (14006B040)
struct SDHP_BILLSEARCH
{
	PBMSG_HEAD h;				// +0
	char Id[10];				// +3
	BYTE btPad13;
	short Number;				// +14 (0x0E)
};
static_assert(sizeof(SDHP_BILLSEARCH) == 0x10, "SDHP_BILLSEARCH size");

// JG 0x06 bill search answer (14006B040 / 14006B260), 40 bytes
struct SDHP_BILLSEARCH_RESULT
{
	PBMSG_HEAD h;				// +0
	char Id[10];				// +3
	BYTE btPad13;
	short Number;				// +14 (0x0E)
	BYTE cCertifyType;			// +16 (0x10)
	BYTE PayCode;				// +17 (0x11) 5 free, 4 VIP by date, 3 VIP by minutes
	char EndsDays[12];			// +18 (0x12) yyyymmdd
	BYTE btPad30[2];
	int EndTime;				// +32 (0x20) minutes
	WORD wVipType;				// +36 (0x24) (9.5: BYTE cVipType)
	BYTE btPad38[2];
};
static_assert(sizeof(SDHP_BILLSEARCH_RESULT) == 0x28, "SDHP_BILLSEARCH_RESULT size");

// JG 0x07 kill user (14006AF90), 20 bytes
struct SDHP_BILLKILLUSER
{
	PBMSG_HEAD h;				// +0
	char Id[10];				// +3
	BYTE btPad13;
	short Number;				// +14 (0x0E)
	int ForceDisconnect;		// +16 (0x10) 0 kill, 1 VIP expired, 2 VIP level too low (bool in the GameServer)
};
static_assert(sizeof(SDHP_BILLKILLUSER) == 0x14, "SDHP_BILLKILLUSER size");

// JG 0x08 other join (14006B460), 13 bytes
struct SDHP_OTHERJOINMSG
{
	PBMSG_HEAD h;				// +0
	char AccountID[10];			// +3
};
static_assert(sizeof(SDHP_OTHERJOINMSG) == 0x0D, "SDHP_OTHERJOINMSG size");

// GJ 0x30 love heart (14006B4C0)
struct SDHP_LOVEHEARTEVENT
{
	PBMSG_HEAD h;				// +0
	char Account[10];			// +3
	char Name[10];				// +13
};

// JG 0x30 love heart answer, 20 bytes
struct SDHP_LOVEHEARTEVENT_RESULT
{
	PBMSG_HEAD h;				// +0
	BYTE Result;				// +3
	char Name[10];				// +4
	BYTE btPad14[2];
	int Number;					// +16 (0x10)
};
static_assert(sizeof(SDHP_LOVEHEARTEVENT_RESULT) == 0x14, "SDHP_LOVEHEARTEVENT_RESULT size");

// GJ 0x31 love heart create (14006B770)
struct SDHP_LOVEHEARTCREATE
{
	PBMSG_HEAD h;				// +0
	BYTE x;						// +3
	BYTE y;						// +4
	BYTE MapNumber;				// +5
};

// JG 0x40 notice to all the GameServers (JSSendNoticeAll 14006C3C0), 66 bytes
struct SDHP_NOTICE
{
	PBMSG_HEAD h;				// +0
	char Notice[63];			// +3
};
static_assert(sizeof(SDHP_NOTICE) == 0x42, "SDHP_NOTICE size");

#define MAPSVR_SESSION_DATA_SIZE	36

// GJ 0x7A map server move (14006B790), 120 bytes (GS port layout)
struct PMSG_REQ_MAPSVRMOVE
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	int iIndex;					// +4
	char szAccountID[11];		// +8
	char szCharName[11];		// +19 (0x13)
	char szPassword[20];		// +30 (0x1E)
	BYTE btSecurityLock;		// +50 (0x32)
	BYTE btPad51;
	DWORD dwSecurityCode;		// +52 (0x34)
	BYTE btItemLockCheck;		// +56 (0x38)
	BYTE btPad57[3];
	DWORD dwItemLockCode;		// +60 (0x3C)
	WORD wMapSvrMoveData;		// +64 (0x40)
	WORD wCurMapSvrCode;		// +66 (0x42)
	WORD wDstMapSvrCode;		// +68 (0x44)
	WORD wMapNumber;			// +70 (0x46)
	BYTE btX;					// +72 (0x48)
	BYTE btY;					// +73 (0x49)
	BYTE btMoveType;			// +74 (0x4A)
	BYTE btPad75;
	WORD wChannelMoveArea;		// +76 (0x4C)
	BYTE btChannelMoveX;		// +78 (0x4E)
	BYTE btChannelMoveY;		// +79 (0x4F)
	int iChannelMoveData;		// +80 (0x50)
	BYTE btSessionData[MAPSVR_SESSION_DATA_SIZE];	// +84 (0x54) the first 32 bytes are sent back
};
static_assert(sizeof(PMSG_REQ_MAPSVRMOVE) == 120, "PMSG_REQ_MAPSVRMOVE size");

// JG 0x7A answer, 96 bytes
struct PMSG_ANS_MAPSVRMOVE
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	int iIndex;					// +4
	char szAccountID[11];		// +8
	char szCharName[11];		// +19 (0x13)
	WORD wMapSvrMoveData;		// +30 (0x1E)
	WORD wCurMapSvrCode;		// +32 (0x20)
	WORD wDstMapSvrCode;		// +34 (0x22)
	WORD wMapNumber;			// +36 (0x24)
	BYTE btX;					// +38 (0x26)
	BYTE btY;					// +39 (0x27)
	BYTE btMoveType;			// +40 (0x28)
	BYTE btPad41[3];
	int iResult;				// +44 (0x2C) 0 ok, 1 account, 2 server not found, 3 limit, 4 move pending
	int iJoinAuthCode1;			// +48 (0x30)
	int iJoinAuthCode2;			// +52 (0x34)
	int iJoinAuthCode3;			// +56 (0x38)
	int iJoinAuthCode4;			// +60 (0x3C)
	BYTE btSessionData[32];		// +64 (0x40)
};
static_assert(sizeof(PMSG_ANS_MAPSVRMOVE) == 96, "PMSG_ANS_MAPSVRMOVE size");

// GJ 0x7B map server auth (14006BD10), 84 bytes
struct PMSG_REQ_MAPSVRAUTH
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	int iIndex;					// +4
	char szAccountID[11];		// +8
	char szCharName[11];		// +19 (0x13)
	WORD wDstMapSvrCode;		// +30 (0x1E)
	int iJoinAuthCode1;			// +32 (0x20)
	int iJoinAuthCode2;			// +36 (0x24)
	int iJoinAuthCode3;			// +40 (0x28)
	int iJoinAuthCode4;			// +44 (0x2C)
	BYTE btSessionData[MAPSVR_SESSION_DATA_SIZE];	// +48 (0x30) the first 32 bytes are sent back
};
static_assert(sizeof(PMSG_REQ_MAPSVRAUTH) == 84, "PMSG_REQ_MAPSVRAUTH size");

// JG 0x7B answer, 168 bytes
struct PMSG_ANS_MAPSVRAUTH
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	int iIndex;					// +4
	char szAccountID[11];		// +8
	char szCharName[11];		// +19 (0x13)
	char szPassword[20];		// +30 (0x1E)
	char szHWID[MAX_LOGIN_HWID_LEN];	// +50 (0x32)
	BYTE btSecurityLock;		// +90 (0x5A)
	BYTE btPad91;
	DWORD dwSecurityCode;		// +92 (0x5C)
	BYTE btItemLockCheck;		// +96 (0x60)
	BYTE btPad97[3];
	DWORD dwItemLockCode;		// +100 (0x64)
	WORD wPrevMapSvrCode;		// +104 (0x68)
	WORD wMapSvrMoveData;		// +106 (0x6A)
	WORD wMapNumber;			// +108 (0x6C)
	BYTE btX;					// +110 (0x6E)
	BYTE btY;					// +111 (0x6F)
	int iResult;				// +112 (0x70)
	int iUserNumber;			// +116 (0x74)
	int iDBNumber;				// +120 (0x78)
	BYTE btBlockCode;			// +124 (0x7C)
	BYTE btPad125;
	WORD wChannelMoveArea;		// +126 (0x7E)
	BYTE btChannelMoveX;		// +128 (0x80)
	BYTE btChannelMoveY;		// +129 (0x81)
	BYTE btPad130[2];
	int iChannelMoveData;		// +132 (0x84)
	BYTE btSessionData[32];		// +136 (0x88)
};
static_assert(sizeof(PMSG_ANS_MAPSVRAUTH) == 168, "PMSG_ANS_MAPSVRAUTH size");

// GJ 0x7C user count of a GameServer (14006C300)
struct PMSG_NOTIFY_MAXUSER
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	int iSvrCode;				// +4 (WORD read)
	int iMaxUserCount;			// +8 (WORD stored)
	int iCurUserCount;			// +12 (WORD read)
};
static_assert(sizeof(PMSG_NOTIFY_MAXUSER) == 0x10, "PMSG_NOTIFY_MAXUSER size");

// GJ 0x80 off player state (14006C7A0)
struct PMSG_SET_OFFTRADE
{
	PBMSG_HEAD h;				// +0
	char szAccountID[11];		// +3
	char szName[11];			// +14 (0x0E)
	BYTE m_bState;				// +25 (0x19)
};

// JG 0x80 answer, 32 bytes
struct PMSG_ANS_SET_OFFTRADE
{
	PBMSG_HEAD h;				// +0
	char szAccountID[11];		// +3
	char szName[11];			// +14 (0x0E)
	BYTE m_bState;				// +25 (0x19)
	BYTE btPad26[2];
	int iResult;				// +28 (0x1C) 1 ok, 0 IP / HWID off player limit
};
static_assert(sizeof(PMSG_ANS_SET_OFFTRADE) == 0x20, "PMSG_ANS_SET_OFFTRADE size");

// JG 0x90 average connection wait time (14006CEF0), 8 bytes
struct PMSG_ANS_CONN_WAIT_TIME
{
	PBMSG_HEAD h;				// +0
	BYTE btPad3;
	float fResult;				// +4 IGC_GetAverageConnWaitTime
};
static_assert(sizeof(PMSG_ANS_CONN_WAIT_TIME) == 8, "PMSG_ANS_CONN_WAIT_TIME size");

// GJ 0xD3 VIP buy (14006CB90)
struct ISHOP_VIP_BUY
{
	PBMSG_HEAD h;				// +0
	char AccountID[11];			// +3
	WORD Type;					// +14 (0x0E) (9.5: BYTE)
	int Days;					// +16 (0x10)
};
static_assert(sizeof(ISHOP_VIP_BUY) == 0x14, "ISHOP_VIP_BUY size");

// GJ EC:00 channel list (14006CBD0), 20 bytes
struct PMSG_REQ_CHANNEL_LIST
{
	PBMSG_HEAD2 h;				// +0
	char szAccountID[11];		// +4
	BYTE btPad15;
	int iIndex;					// +16
};

struct PMSG_CHANNEL_LIST_ENTRY	// 10 bytes (CLoginServerData::GetChannelList 1400676A0)
{
	WORD wServerCode;			// +0 0xFFFF none
	WORD wMaxUserCount;			// +2 (GameServer port: user count)
	WORD wUserCount;			// +4 (GameServer port: max user count)
	BYTE btType;				// +6
	BYTE btPad7;
	short wVipType;				// +8
};

// JG EC:00 answer (C2), 216 bytes
struct PMSG_ANS_CHANNEL_LIST
{
	PWMSG_HEAD2 h;				// +0
	BYTE btPad5[3];
	int iIndex;					// +8
	BYTE btCount;				// +12
	BYTE btPad13;
	PMSG_CHANNEL_LIST_ENTRY Channel[MAX_CHANNEL_LIST];	// +14
	BYTE btPad214[2];
};
static_assert(sizeof(PMSG_ANS_CHANNEL_LIST) == 216, "PMSG_ANS_CHANNEL_LIST size");

// GJ EC:01 channel change (14006CCB0), 28 bytes
struct PMSG_REQ_CHANNEL_CHANGE
{
	PBMSG_HEAD2 h;				// +0
	char szAccountID[11];		// +4
	BYTE btPad15;
	int iIndex;					// +16
	WORD wServerCode;			// +20
	WORD wChannelMoveArea;		// +22
	BYTE btChannelMoveX;		// +24
	BYTE btChannelMoveY;		// +25
	BYTE btPad26[2];
};

// JG EC:01 answer, 32 bytes
struct PMSG_ANS_CHANNEL_CHANGE
{
	PBMSG_HEAD2 h;				// +0
	BYTE btPad4[12];
	int iIndex;					// +16
	BYTE btResult;				// +20 1 ok, 0 not found / other group, 2 VIP, 3 full
	BYTE btPad21;
	WORD wServerCode;			// +22
	BYTE btServerType;			// +24
	BYTE btPad25;
	WORD wChannelMoveArea;		// +26
	BYTE btChannelMoveX;		// +28
	BYTE btChannelMoveY;		// +29
	BYTE btPad30[2];
};
static_assert(sizeof(PMSG_ANS_CHANNEL_CHANGE) == 32, "PMSG_ANS_CHANNEL_CHANGE size");

// GJ 0xFC LuaQuery of the GameServer LuaPlugin (DB.QueryJS, 14006CF80)
struct PMSG_REQ_JS_LUAQUERY		// 1040 bytes
{
	PWMSG_HEAD2 h;				// +0 FC:00
	BYTE btPad5[3];
	DWORD dwQueryId1;			// +8
	DWORD dwQueryId2;			// +12
	char szQuery[1024];			// +16
};

// JG 0xFC answer (C2), header of 24 bytes followed by the rows
struct PMSG_ANS_JS_LUAQUERY_HEAD
{
	PWMSG_HEAD2 h;				// +0 FC:00
	BYTE btPad5[3];
	DWORD dwQueryId1;			// +8
	DWORD dwQueryId2;			// +12
	BYTE btSuccess;				// +16
	BYTE btLastPacket;			// +17
	BYTE btRowCount;			// +18
	BYTE btColCount;			// +19
	BYTE btPacketIndex;			// +20
	BYTE btPad21[3];
};
static_assert(sizeof(PMSG_ANS_JS_LUAQUERY_HEAD) == 0x18, "PMSG_ANS_JS_LUAQUERY_HEAD size");

struct JS_LUAQUERY_COLUMN		// 95 bytes
{
	char szName[30];			// +0
	BYTE btType;				// +30 CQuery::GetValueType
	char szValue[64];			// +31
};
static_assert(sizeof(JS_LUAQUERY_COLUMN) == JS_LUAQUERY_COLUMN_SIZE, "JS_LUAQUERY_COLUMN size");

// GJ 0xFD account ban update (14006CE80)
struct PMSG_REQ_ACCOUNT_BAN_UPDATE
{
	PBMSG_HEAD h;				// +0
	char szAccountID[10];		// +3 (read as a string by the dump)
	BYTE btBanType;				// +13 (0x0D)
	BYTE btBanReason;			// +14 (0x0E)
	BYTE btPad15;
	int iBanSeconds;			// +16 (0x10) added to time(NULL)
};

#pragma pack(pop)

static_assert(offsetof(SDHP_IDPASS, HWID) == 0x24, "SDHP_IDPASS HWID");
static_assert(offsetof(SDHP_IDPASS, IpAddress) == 0x4C, "SDHP_IDPASS IpAddress");
static_assert(offsetof(SDHP_IDPASS, btConnectMemberCheck) == 0x5D, "SDHP_IDPASS btConnectMemberCheck");
static_assert(offsetof(SDHP_JOINFAIL, Id) == 6, "SDHP_JOINFAIL Id");
static_assert(offsetof(PMSG_REQ_JS_LUAQUERY, szQuery) == 0x10, "PMSG_REQ_JS_LUAQUERY szQuery");
static_assert(offsetof(PMSG_REQ_ACCOUNT_BAN_UPDATE, iBanSeconds) == 0x10, "PMSG_REQ_ACCOUNT_BAN_UPDATE iBanSeconds");

// ---------------------------------------------------------------------------------------------
// Server entry of CLoginServerData (0x4C bytes)
struct tagJOIN_SERVER_SERVER_DATA
{
	int m_ServerIndex;					// +0x00 slot of g_ServerMng (-1)
	char m_szServerName[50];			// +0x04
	WORD m_wServerCode;					// +0x36 (0xFFFF)
	WORD m_wPort;						// +0x38
	WORD m_wCurrentUser;				// +0x3A (GJ 0x7C)
	WORD m_wMaxUser;					// +0x3C (GJ 0x7C)
	short m_VipServer;					// +0x3E VIP level, < 0 not a VIP server
	BYTE m_btType;						// +0x40 channel type
	WORD m_wIPLimitGeneral;				// +0x42 (packet +62)
	WORD m_wIPLimitOffPlayer;			// +0x44 (packet +64)
	WORD m_wHWIDLimitGeneral;			// +0x46 (packet +66)
	WORD m_wHWIDLimitOffPlayer;			// +0x48 (packet +68)
};
static_assert(sizeof(tagJOIN_SERVER_SERVER_DATA) == 0x4C, "tagJOIN_SERVER_SERVER_DATA size");

// User entry of CLoginUserData (0xD0 bytes)
struct tagJOIN_SERVER_USER_DATA
{
	int iUserNumber;					// +0x00 (-1 free)
	int iIndex;							// +0x04 user index in the GameServer
	char m_AccoundID[11];				// +0x08
	char m_szPassword[20];				// +0x13 map server move
	char m_HWID[MAX_LOGIN_HWID_LEN];	// +0x27 not terminated: m_Ip follows (see CopyHWID)
	char m_Ip[17];						// +0x4F
	WORD m_ServerCode;					// +0x60
	WORD m_ServerGroup;					// +0x62
	DWORD dwPlayTime;					// +0x64 VIP minutes
	int iPayCode;						// +0x68 5 free, 4 VIP by date, 3 VIP by minutes
	int iUsedTime;						// +0x6C
	char szEndDays[9];					// +0x70
	ULONGLONG dwCheckTime;				// +0x80 VIP check tick (5 min)
	WORD wVipType;						// +0x88
	bool m_bOffTrade;					// +0x8A off player / off trade
	BYTE btSecurityLock;				// +0x8B map server move
	DWORD dwSecurityCode;				// +0x8C
	BYTE btItemLockCheck;				// +0x90
	DWORD dwItemLockCode;				// +0x94
	bool m_bRequestMapSvrMove;			// +0x98
	ULONGLONG dwMapSvrMoveTick;			// +0xA0
	WORD wCurMapSvrCode;				// +0xA8
	WORD wDstMapSvrCode;				// +0xAA
	WORD wMapSvrMoveData;				// +0xAC
	WORD wMapNumber;					// +0xAE
	BYTE btX;							// +0xB0
	BYTE btY;							// +0xB1
	WORD wChannelMoveArea;				// +0xB2
	BYTE btChannelMoveX;				// +0xB4
	BYTE btChannelMoveY;				// +0xB5
	int iChannelMoveData;				// +0xB8
	int iJoinAuthCode[4];				// +0xBC
	int iDBNumber;						// +0xCC memb_guid
};
static_assert(sizeof(tagJOIN_SERVER_USER_DATA) == 0xD0, "tagJOIN_SERVER_USER_DATA size");
static_assert(offsetof(tagJOIN_SERVER_USER_DATA, dwCheckTime) == 0x80, "tagJOIN_SERVER_USER_DATA dwCheckTime");
static_assert(offsetof(tagJOIN_SERVER_USER_DATA, m_bOffTrade) == 0x8A, "tagJOIN_SERVER_USER_DATA m_bOffTrade");
static_assert(offsetof(tagJOIN_SERVER_USER_DATA, dwItemLockCode) == 0x94, "tagJOIN_SERVER_USER_DATA dwItemLockCode");
static_assert(offsetof(tagJOIN_SERVER_USER_DATA, dwMapSvrMoveTick) == 0xA0, "tagJOIN_SERVER_USER_DATA dwMapSvrMoveTick");
static_assert(offsetof(tagJOIN_SERVER_USER_DATA, iChannelMoveData) == 0xB8, "tagJOIN_SERVER_USER_DATA iChannelMoveData");

// ---------------------------------------------------------------------------------------------
class CLoginServerData
{
public:

	CLoginServerData();				// 140067430
	virtual ~CLoginServerData();	// 1400674B0

	void Init();					// 1400674C0
	int MuLoginFindServer(WORD ServerCode);	// 140067530
	int MuLoginAddServer(int ServerIndex, char * ServerName, WORD ServerCode, WORD Port, short ServerVIP, BYTE btType,
		WORD IPLimitGeneral, WORD IPLimitOffPlayer, WORD HWIDLimitGeneral, WORD HWIDLimitOffPlayer);	// 140067570
	int GetChannelList(PMSG_CHANNEL_LIST_ENTRY * lpList);	// 1400676A0
	void MuLoginDeleteServer(WORD ServerCode);	// 1400677B0

	tagJOIN_SERVER_SERVER_DATA * GetServer(int iServerIndex) { return &this->m_MuLoginServerData[iServerIndex]; }

	tagJOIN_SERVER_SERVER_DATA m_MuLoginServerData[MAX_LOGIN_SERVER];	// +0x08
	int m_MuLoginServerDataCount;		// +0x12934
};

class CLoginUserData
{
public:

	CLoginUserData();				// 140067820
	virtual ~CLoginUserData();		// 1400678C0

	void Init();					// 140067950 (also starts the map server move timeout thread)
	void MapServerMoveTimeOutProc();	// thread 140067A60
	unsigned long MakeAccountKey(char * lpszAccountID);	// 140067B60
	int MuLoginAddUser(WORD ServerCode, WORD ServerGroup, char * szAccountID, int UserIndex, char * szIp, char * szHWID, int iDBNumber);	// 140067BC0
	int MuLoginFindUser(char * szAccountID);	// 140067DD0
	void MuLoginDeleteUser(char * szAccountID);	// 140067EA0
	void MuLoginDeleteUser(WORD ServerCode, WORD ServerGroup);	// 140067FF0
	int CheckAccountID(char * szAccountID);		// 1400680E0
	int CheckDBNumber(int iDBNumber);			// 1400681B0
	bool CheckIPLimit_Group(WORD ServerGroup, char * szIp);	// 140068230
	bool CheckIPLimit_Local(WORD ServerCode, char * szIp, DWORD dwMaxUse, int iExcludeIndex);	// 1400682F0
	bool CheckIPLimit_OffPlayer_Group(WORD ServerGroup, char * szIp);	// 1400683C0
	bool CheckIPLimit_OffPlayer_Local(WORD ServerCode, char * szIp, DWORD dwMaxUse);	// 140068480
	bool CheckHWIDLimit_Group(WORD ServerGroup, char * szHWID);	// 140068530
	bool CheckHWIDLimit_Local(WORD ServerCode, char * szHWID, DWORD dwMaxUse, int iExcludeIndex);	// 1400685E0
	bool CheckHWIDLimit_OffPlayer_Group(WORD ServerGroup, char * szHWID);	// 1400686B0
	bool CheckHWIDLimit_OffPlayer_Local(WORD ServerCode, char * szHWID, DWORD dwMaxUse);	// 140068760
	int SetVIPData(char * szAccountID, int VIPType, WORD wVipLevel, char * szDate, int Minutes);	// 140068810
	int GetConnectedUserCount();	// 14006CE40

	tagJOIN_SERVER_USER_DATA * GetUser(int iUserIndex) { return &this->m_MuLoginUserData[iUserIndex]; }

	CRITICAL_SECTION critUserData;		// +0x08
	int m_MuLoginUserDataCount;			// +0x30
	tagJOIN_SERVER_USER_DATA m_MuLoginUserData[MAX_LOGIN_USER];	// +0x38
	int m_iUserNumber;					// +0x8ED2B8
	std::thread * m_pTimeOutThread;		// +0x8ED2C0
	std::atomic<bool> m_bStopThread;	// +0x8ED2C8
};

class CLoginServerProtocol
{
public:

	CLoginServerProtocol();				// 1400689A0
	virtual ~CLoginServerProtocol();	// 140068A70

	BOOL Init();						// 140068B40
	void ProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);	// 140068FD0
	int DisconnectAccount(char * szAccountID);	// 14006C350 (JSDisconnectAccount)
	int SendNoticeAll(char * szMessage);		// 14006C3C0 (JSSendNoticeAll)
	void DisconnectServer(WORD ServerCode);		// 14006C490 (JSServerDown, head 0xFF)
	void CheckVIPTimeProc();					// 14006C520 (JSSecondProc)

private:

	void InsertDataMuLog(char * ServerName, WORD ServerCode, char * AccountID, char * Ip, char * State, char * HWID);	// 140068AF0
	void JoinServerLogin(int aIndex, SDHP_JOINSERVER_LOGIN * lpMsg);		// 140069210 (0x00)
	void JGPAccountRequest(int aIndex, SDHP_IDPASS * aRecv);				// 140069400 (0x01)
	void GJPAccountFail(int aIndex, SDHP_JOINFAIL * aRecv);				// 14006ACE0 (0x02)
	void GJPAccountBlock(int aIndex, SDHP_COMMAND_BLOCK * aRecv);			// 14006AE00 (0x04)
	void GJPUserClose(int aIndex, SDHP_USERCLOSE_ID * aRecv);				// 14006AE70 (0x05)
	void GCUserKillSend(int MuLoginIndex, int iReason);					// 14006AF90 (JG 0x07)
	void GCJoinBillCheckSend(int aIndex, SDHP_BILLSEARCH * aRecv);		// 14006B040 (0x06)
	void GCJoinBillCheckSend(int aIndex, char * szAccountID, short Number);	// 14006B260 (JG 0x06 from the VIP timer)
	void JGOtherJoin(int aIndex, char * szAccountID);						// 14006B460 (JG 0x08)
	void LoveHeartEventRecv(int aIndex, SDHP_LOVEHEARTEVENT * aRecv);		// 14006B4C0 (0x30)
	void LoveHeartCreateSend(int aIndex, SDHP_LOVEHEARTCREATE * aRecv);	// 14006B770 (0x31)
	void GJReqMapSvrMove(int aIndex, PMSG_REQ_MAPSVRMOVE * aRecv);		// 14006B790 (0x7A)
	void GJReqMapSvrAuth(int aIndex, PMSG_REQ_MAPSVRAUTH * aRecv);		// 14006BD10 (0x7B)
	void GJNotifyMaxUserCount(int aIndex, PMSG_NOTIFY_MAXUSER * aRecv);	// 14006C300 (0x7C)
	void WJKillUser(int aIndex, SDHP_USERCLOSE_ID * aRecv);				// 14006C4D0 (0xFE)
	void GJReqSetOffTrade(int aIndex, PMSG_SET_OFFTRADE * aRecv);			// 14006C7A0 (0x80)
	void GJReqVipAdd(int aIndex, ISHOP_VIP_BUY * aRecv);					// 14006CB90 (0xD3)
	void GJReqChannelList(int aIndex, PMSG_REQ_CHANNEL_LIST * aRecv);		// 14006CBD0 (EC:00)
	void GJReqChannelChange(int aIndex, PMSG_REQ_CHANNEL_CHANGE * aRecv);	// 14006CCB0 (EC:01)
	void GJReqAccountBanUpdate(int aIndex, PMSG_REQ_ACCOUNT_BAN_UPDATE * aRecv);	// 14006CE80 (0xFD)
	void GJReqAverageConnWaitTime(int aIndex);							// 14006CEF0 (0x90)
	void GJReqLuaQuery(int aIndex, PMSG_REQ_JS_LUAQUERY * aRecv);			// 14006CF80 (0xFC)
	void SendBillCheck(CQuery & Query, int aIndex, char * szAccountID, short Number);	// common part of 14006B040 / 14006B260

	CRITICAL_SECTION userCheck;		// +0x08
	CQuery m_AccountDB;				// +0x30 MEMB_INFO, login, VIP, love heart, bans
	CQuery m_DisconnectDB;			// +0x7430 WZ_DISCONNECT_MEMB of DisconnectAccount
	CQuery m_LogDB;					// +0xE830 ConnectionHistory, IGC_GetAverageConnWaitTime
	CQuery m_VIPDB;					// +0x15C30 VIP timer
	CQuery m_ConfigDB;				// +0x1D030 IGC_Config db_version
	CQuery m_LuaQueryDB;			// +0x24430 LuaQuery

public:

	CLoginServerData m_ServerData;	// +0x2B830
	char m_szDBVersion[50];			// +0x3E168
	CLoginUserData m_UserData;		// +0x3E1A0
};

extern CLoginServerProtocol m_JSProtocol;	// 1403978E0

#endif // !defined(AFX_SPROTOCOL_H__5309DA38_D6AD_420B_896B_CB391FCD3624__INCLUDED_)
