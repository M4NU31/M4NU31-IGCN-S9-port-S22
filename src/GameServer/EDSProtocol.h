//////////////////////////////////////////////////////////////////////
// EDSProtocol.h
#ifndef EDSPROTOCOL_H
#define EDSPROTOCOL_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "prodef.h"
#include "protocol.h"

// dump ExDataServerLoginResult 1403D5640: the ExDataServer login answer (C1 00), with the DataServer config.ini settings that the
// GameServer takes from it
#pragma pack(1)
struct SDHP_EXDB_LOGIN_RESULT
{
	PBMSG_HEAD h;
	BYTE Result;	// 3
	DWORD Unknown4;	// 4, not read
	int Unknown8;	// 8, not read
	int CanJoinPartyWhileOppositeGens;	// 12, GensSystem +0x29 (1403D56B0)
	int CanJoinGuildWhileOppositeGens;	// 16, GensSystem +0x2A (1403D56BC)
	int CanJoinUnionWhileOppositeGens;	// 20, GensSystem +0x2B (1403D56C8)
	BYTE PersonalStoreCoinType;	// 24, CPersonalStore::SetCoinType 14046DB70
};
#pragma pack()

extern BOOL ExDataServerConnected;	// dump 140D6D7FA

struct SDHP_USERCLOSE
{
	PBMSG_HEAD h;	//	
	char CharName[10];	//	3
	char GuildName[8];	//	D
	unsigned char Type;	//	15
};



struct SDHP_GUILDCREATE_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char Result;	//	3
	unsigned char Flag;	//	4
	unsigned long GuildNumber;	//	8
	unsigned char NumberH;	//	C
	unsigned char NumberL;	//	D
	char Master[11];	//	E
	char GuildName[9];	//	19
	unsigned char Mark[32];	//	22
	unsigned char btGuildType;	//	42
};


struct SDHP_GUILDDESTROY_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char Result;	//	3
	unsigned char Flag;	//	4
	unsigned char NumberH;	//	5
	unsigned char NumberL;	//	6
	char GuildName[9];	//	7
	char Master[11];	//	10
};



struct SDHP_GUILDMEMBERADD_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char Result;	//	3
	unsigned char Flag;	//	4
	unsigned char NumberH;	//	5
	unsigned char NumberL;	//	6
	char GuildName[9];	//	7
	char MemberID[11];	//	10
	short pServer;	//	1C
};

struct SDHP_GUILDMEMBERADD_RESULT_WITHOUT_USERINDEX
{
	PBMSG_HEAD h;	//	
	unsigned char Result;	//	3
	unsigned char Flag;	//	4
	char GuildName[9];	//	7
	char MemberID[11];	//	10
	short pServer;	//	1C
	short Number;
};


struct SDHP_GUILDMEMBERDEL_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char Result;	//	3
	unsigned char Flag;	//	4
	unsigned char NumberH;	//	5
	unsigned char NumberL;	//	6
	char GuildName[9];	//	7
	char MemberID[11];	//	10
};



struct SDHP_GUILDUPDATE
{
	PBMSG_HEAD h;	//	
	char GuildName[9];	//	3
	char Master[11];	//	C
	unsigned char Mark[32];	//	17
	int Score;	//	28
	unsigned char Count;	//	3C
};



struct SDHP_GUILDMEMBER_INFO
{
	PBMSG_HEAD h;	//	
	char GuildName[9];	//	3
	char MemberID[11];	//	C
	unsigned char btGuildStatus;	//	17
	unsigned char btGuildType;	//	18
	short pServer;	//	1A
};



struct SDHP_GUILDSCOREUPDATE
{
	PBMSG_HEAD h;	//	
	char GuildName[9];	//	3
	int Score;	//	C
};



#pragma pack (1)
struct SDHP_GUILDNOTICE	// C1 0x38 GS <-> ExDataServer, 0x48 bytes (dump 1403D7050 / 1403D7100, ExDataServer dump 140032470)
{
	PBMSG_HEAD h;	// 0
	char GuildName[9];	// 3
	char szGuildNotice[60];	// 0x0C (MAX_GUILD_NOTICE_LEN), not NUL terminated when 60 characters (the ExDataServer copies 60)
};
#pragma pack ()
static_assert(sizeof(SDHP_GUILDNOTICE) == 0x48, "SDHP_GUILDNOTICE must be 0x48 bytes");



struct SDHP_GUILDCREATED
{
	PBMSG_HEAD h;	//	
	unsigned short Number;	//	4
	char GuildName[9];	//	6
	char Master[11];	//	F
	unsigned char Mark[32];	//	1A
	int score;	//	3C
};



struct SDHP_GUILDLISTSTATE
{
	PBMSG_HEAD h;	//	
	unsigned char State;	//	3
	int Count;	//	4
};

struct EXSDHP_SERVERGROUP_GUILD_CHATTING_RECV
{
	PBMSG_HEAD h;	//	
	int iGuildNum;	//	4
	char szCharacterName[10];	//	8
	char szChattingMsg[90];	//	12
};



struct EXSDHP_SERVERGROUP_UNION_CHATTING_RECV
{
	PBMSG_HEAD h;	//	
	int iUnionNum;	//	4
	char szCharacterName[10];	//	8
	char szChattingMsg[90];	//	12
};

struct EXSDHP_SERVERGROUP_GENS_CHATTING_RECV
{
	PBMSG_HEAD h;	//	
	int iGensNum;	//	4
	char szCharacterName[10];	//	8
	char szChattingMsg[90];	//	12
};

#pragma pack (1)
// C1:53 GameServer -> ExDataServer: whisper to a character that is not on this server (dump 1403D7730, DataServer 140035800)
struct EXSDHP_SERVERGROUP_WHISPER_SEND
{
	PBMSG_HEAD h;	// +0x00 C1:53
	char szName[10];	// +0x03 sender
	char szTargetName[10];	// +0x0D
	char szMessage[62];	// +0x17
};
static_assert(sizeof(EXSDHP_SERVERGROUP_WHISPER_SEND) == 0x55, "EXSDHP_SERVERGROUP_WHISPER_SEND size");

// C1:53 ExDataServer -> GameServer (DataServer 140035800, dump 1403D7800): sent to the GameServer of the target
// (friend list user) with iResult 1, or back to the sender's one with iResult 0 when the target is not connected
struct EXSDHP_SERVERGROUP_WHISPER_RESULT
{
	PBMSG_HEAD h;	// +0x00 C1:53
	BYTE btPad03;	// +0x03
	int iResult;	// +0x04 1 target found, 0 not connected
	char szName[10];	// +0x08 sender
	char szTargetName[10];	// +0x12
	char szMessage[62];	// +0x1C
	BYTE btPad5A[2];	// +0x5A
};
static_assert(sizeof(EXSDHP_SERVERGROUP_WHISPER_RESULT) == 0x5C, "EXSDHP_SERVERGROUP_WHISPER_RESULT size");
#pragma pack ()

struct EXSDHP_GUILD_ASSIGN_STATUS_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char btFlag;	//	3
	unsigned short wUserIndex;	//	4
	unsigned char btType;	//	6
	unsigned char btResult;	//	7
	unsigned char btGuildStatus;	//	8
	char szGuildName[9];	//	9
	char szTargetName[11];	//	12
};



struct EXSDHP_GUILD_ASSIGN_TYPE_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char btFlag;	//	3
	unsigned short wUserIndex;	//	4
	unsigned char btGuildType;	//	6
	unsigned char btResult;	//	7
	char szGuildName[9];	//	8
};



struct EXSDHP_RELATIONSHIP_JOIN_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char btFlag;	//	3
	unsigned short wRequestUserIndex;	//	4
	unsigned short wTargetUserIndex;	//	6
	unsigned char btResult;	//	8
	unsigned char btRelationShipType;	//	9
	int iRequestGuildNum;	//	C
	int iTargetGuildNum;	//	10
	char szRequestGuildName[9];	//	14
	char szTargetGuildName[9];	//	1D
};



struct EXSDHP_RELATIONSHIP_BREAKOFF_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char btFlag;	//	3
	unsigned short wRequestUserIndex;	//	4
	unsigned short wTargetUserIndex;	//	6
	unsigned char btResult;	//	8
	unsigned char btRelationShipType;	//	9
	int iRequestGuildNum;	//	C
	int iTargetGuildNum;	//	10
};



struct EXSDHP_NOTIFICATION_RELATIONSHIP
{
	PWMSG_HEAD h;	//	
	unsigned char btFlag;	//	4
	unsigned char btUpdateFlag;	//	5
	unsigned char btGuildListCount;	//	6
	int iGuildList[100];	//	8
};



struct EXSDHP_UNION_RELATIONSHIP_LIST
{
	PWMSG_HEAD h;	//	
	unsigned char btFlag;	//	4
	unsigned char btRelationShipType;	//	5
	unsigned char btRelationShipMemberCount;	//	6
	char szUnionMasterGuildName[9];	//	7
	int iUnionMasterGuildNumber;	//	10
	int iRelationShipMember[100];	//	14
};



struct EXSDHP_KICKOUT_UNIONMEMBER_RESULT
{
	PBMSG_HEAD2 h;	//	
	unsigned char btFlag;	//	4
	unsigned short wRequestUserIndex;	//	5
	unsigned char btRelationShipType;	//	8
	unsigned char btResult;	//	9
	char szUnionMasterGuildName[9];	//	A
	char szUnionMemberGuildName[9];	//	13
};


struct FHP_WAITFRIENDLIST_COUNT
{
	PBMSG_HEAD h;	//	
	short Number;	//	4
	char Name[10];	//	6
	char FriendName[10];	//	10
};

struct PMSG_FRIEND_ADD_REQ
{
	PBMSG_HEAD h;
	char Name[10];	// 3
};


struct PMSG_FRIEND_STATE_C
{
	PBMSG_HEAD h;	//	
	unsigned char ChatVeto;	//	3
};



struct FHP_FRIEND_STATE
{
	PBMSG_HEAD h;	//	
	short Number;	//	4
	char Name[10];	//	6
	char FriendName[10];	//	10
	unsigned char State;	//	1A
};

struct FHP_FRIEND_ADD_RESULT
{
	PBMSG_HEAD h;
	short Number;	// 4
	unsigned char Result;	// 6
	char Name[10];	// 7
	char FriendName[10];	// 11
	unsigned char Server;	// 1B
};

struct PMSG_FRIEND_ADD_SIN_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char Result;	//	3
	char Name[10];	//	4
};



struct FHP_WAITFRIEND_ADD_RESULT
{
	PBMSG_HEAD h;	//	
	short Number;	//	4
	unsigned char Result;	//	6
	char Name[10];	//	7
	char FriendName[10];	//	11
	unsigned char pServer;	//	1B
};



struct PMSG_FRIEND_DEL_REQ
{
	PBMSG_HEAD h;	//	
	char Name[10];	//	3
};



struct FHP_FRIEND_DEL_RESULT
{
	PBMSG_HEAD h;	//	
	short Number;	//	4
	unsigned char Result;	//	6
	char Name[10];	//	7
	char FriendName[10];	//	11
};



struct PMSG_FRIEND_ROOMCREATE_REQ
{
	PBMSG_HEAD h;	//	
	char Name[10];	//	3
};



#pragma pack (push, 1)
struct FHP_FRIEND_CHATROOM_CREATE_RESULT	// ExDB 66, as the DataServer (Fprotocol.h) and the GS dump 1403DA010 read it
{
	PBMSG_HEAD h;
	BYTE Result;	// 3
	short Number;	// 4
	char Name[10];	// 6
	char FriendName[10];	// 10
	char ServerIp[16];	// 1A
	WORD Port;	// 2A - chat server port (the 9.5 struct read RoomNumber / Ticket / Type here, 2 bytes early)
	WORD RoomNumber;	// 2C
	BYTE btPad2E[2];
	DWORD Ticket;	// 30
	BYTE Type;	// 34
	BYTE btPad35[3];
};
#pragma pack (pop)
static_assert(sizeof(FHP_FRIEND_CHATROOM_CREATE_RESULT) == 0x38, "FHP_FRIEND_CHATROOM_CREATE_RESULT");


#pragma pack (1)

struct PMSG_FRIEND_MEMO	// C2 A9 (was C5) - dump FriendMemoSend 1403DA170
{
	PWMSG_HEAD h;	//	
	unsigned long WindowGuid;	//	4
	char Name[10];	//	8
	char Subject[32];	//	12 (S22 / ExDB: 32, the port had 60 and read Dir/Action/MemoSize/Memo at wrong offsets)
	unsigned char Dir;	//	32
	unsigned char Action;	//	33
	short MemoSize;	//	34
	char Memo[1000];	//	36
};
static_assert(sizeof(PMSG_FRIEND_MEMO) == 0x36 + 1000, "PMSG_FRIEND_MEMO");

#pragma pack ()



struct PMSG_JG_MEMO_SEND
{
	PWMSG_HEAD h;
	char Name[10];	// 4
	char TargetName[10];	// E
	char Subject[60];	// 18
	short MemoSize;	// 38
	char Memo[1000];	// 3A
};



struct FHP_FRIEND_MEMO_SEND_RESULT
{
	PBMSG_HEAD h;	//	
	short Number;	//	4
	char Name[10];	//	6
	unsigned char Result;	//	10
	unsigned long WindowGuid;	//	14
};



struct FHP_FRIEND_MEMO_LIST
{
	PWMSG_HEAD h;	//	
	unsigned short Number;	//	4
	unsigned short MemoIndex;	//	6
	char SendName[10];	//	8
	char RecvName[10];	//	12
	char Date[30];	//	1C
	char Subject[32];	//	3A (DataServer Fprotocol.h FHP_FRIEND_MEMO_LIST: 32)
	unsigned char read;	//	5A
};




struct PMSG_FRIEND_READ_MEMO_REQ
{
	PBMSG_HEAD h;	//	
	unsigned short MemoIndex;	//	4
};



struct FHP_FRIEND_MEMO_RECV	// ExDB 72, as the DataServer (Fprotocol.h, DS dump 140033D00: memo + 0x2A bytes, 20-byte photo)
{
	PWMSG_HEAD h;
	short Number;	// 4
	char Name[10];	// 6
	WORD MemoIndex;	// 10
	short MemoSize;	// 12
	BYTE Photo[20];	// 14 - the GS dump (1403DAAB0) reads 23 bytes here and the memo at +0x2D, the DS dump writes it at +0x2A
	BYTE Dir;	// 28
	BYTE Action;	// 29
	char Memo[1000];	// 2A
};
static_assert(sizeof(FHP_FRIEND_MEMO_RECV) == 0x412, "FHP_FRIEND_MEMO_RECV");



struct PMSG_FRIEND_MEMO_DEL_REQ
{
	PBMSG_HEAD h;	//	
	unsigned short MemoIndex;	//	4
};



struct FHP_FRIEND_MEMO_DEL_RESULT
{
	PBMSG_HEAD h;	//	
	unsigned char Result;	//	3
	unsigned short MemoIndex;	//	4
	short Number;	//	6
	char Name[10];	//	8
};


struct PMSG_ROOM_INVITATION
{
	PBMSG_HEAD h;	//	
	char Name[10];	//	3
	unsigned short RoomNumber;	//	E
	unsigned long WindowGuid;	//	10
};



struct FHP_FRIEND_INVITATION_RET
{
	PBMSG_HEAD h;
	unsigned char Result;	// 3
	short Number;	// 4
	char Name[10];	// 6
	DWORD WindowGuid;	// 10
};

// Season 8 Ep3
// Guild Matching

struct _stReqGuildMatchingList
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nPage;
};

struct _stReqGuildMatchingListSearchWord
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nPage;
	char szSearchWord[11];
};

struct _stAnsGuildMatchingList
{
	PWMSG_HEAD2 h;
	int nUserIndex;
	int nPage;
	int nTotalPage;
	int nListCount;
	int nResult;
	_stGuildMatchingList stGuildMatchingList[9];	// +0x1C, S22 stride 0xE3 (dump DGAnsGuildMatchingList 1403DBD30)
};
static_assert(sizeof(_stAnsGuildMatchingList) == 0x818, "_stAnsGuildMatchingList size (DataServer EDSprotocol.h)");

struct _stReqDelGuildMatchingList
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nGuildNumber;
};

#pragma pack (1)
struct _stReqGuildMatchingData	// S22 C1 A3:02 GS -> ExDB, 0xEC bytes (dump GDReqRegGuildMatchingList 1403DC030; DataServer _stReqGuildMatchingData)
{
	PBMSG_HEAD2 h;					// +0x00
	int nUserIndex;					// +0x04
	_stGuildMatchingList _stGuildMatchingList;	// +0x08
	BYTE btPadEB;					// +0xEB
};
#pragma pack ()
static_assert(sizeof(_stReqGuildMatchingData) == 0xEC, "_stReqGuildMatchingData size");

struct _stGuildMatchingAllowListDB
{
	int nGuildNumber;
	char szApplicantName[MAX_ACCOUNT_LEN + 1];
	BYTE btApplicantClass;
	int nApplicantLevel;
	BYTE btState;
};

struct _stRegWaitGuildMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	_stGuildMatchingAllowListDB stAllowList;
};

struct _stReqDelWaitGuildMatchingList
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nType;
	char szName[MAX_ACCOUNT_LEN + 1];
};

struct _stAnsDelGuildMatchingList
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nResult;
};

struct _stAnsGuildMatchingData
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nResult;
};

struct _stAnsWaitGuildMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nResult;
};

struct _stAnsDelWaitGuildMatchingList
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nType;
	int nResult;
};

struct _stReqAllowJoinGuildMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nAllowType;
	char szName[MAX_ACCOUNT_LEN + 1];
	char szGuildName[MAX_GUILD_LEN + 1];
};

struct _stAnsAllowJoinGuildMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nAllowType;
	char szMemberName[MAX_ACCOUNT_LEN + 1];
	char szGuildName[MAX_GUILD_LEN + 1];
	int nResult;
};

struct _stReqWaitGuildMatchingList
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nGuildNumber;
};

struct _stGuildMatchingAllowList	// A3:07 entry of the ExDataServer (IGC_GetWaitGuildMatching, dump 14004EC40)
{
	char szName[MAX_ACCOUNT_LEN + 1];	// 0
	BYTE btClass;	// B
	int nLevel;	// C
	int nReserved;	// 10 - not written by the ExDataServer
};
static_assert(sizeof(_stGuildMatchingAllowList) == 20, "_stGuildMatchingAllowList");

struct _stAnsWaitGuildMatchingList
{
	PWMSG_HEAD2 h;
	int nUserIndex;
	int nListCount;
	int nResult;
	_stGuildMatchingAllowList stAllowList[80];	// 14 (ExDataServer dump 1400364E0: 80 x 20 bytes, C2 0x654)
};
static_assert(sizeof(_stAnsWaitGuildMatchingList) == 0x654, "_stAnsWaitGuildMatchingList");

struct GUILDMATCHING_WAIT_ENTRY	// client ED:07 entry: the GS dump (1403DCBD0) copies 24 bytes per entry from +0x14 of A3:07
{
	char szName[MAX_ACCOUNT_LEN + 1];	// 0
	BYTE btClass;	// B
	int nLevel;	// C
	BYTE btUnk10[8];	// 10
};
static_assert(sizeof(GUILDMATCHING_WAIT_ENTRY) == 24, "GUILDMATCHING_WAIT_ENTRY");

struct _stReqWaitStateListGuildMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	char szName[MAX_ACCOUNT_LEN + 1];

};

struct _stAnsWaitStateListGuildMatching
{
	PBMSG_HEAD2 h;
	char szGuildMasterName[MAX_ACCOUNT_LEN + 1];
	char szGuildName[MAX_GUILD_LEN + 1];
	int nUserIndex;
	int nResult;
};

struct _stAnsNotiGuildMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nResult;
};

struct _stAnsNotiGuildMatchingForGuildMaster
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nResult;
};

struct _stAnsUseGuildMatchingGuild
{
	PBMSG_HEAD2 h;
	int nUserIndex;
};

// Party Matching
#pragma pack (1)
struct _stReqRegWantedPartyMember	// C1 A4:00 GS -> ExDataServer, 80 bytes (dump 1403DD160, EDS 140036BB0 -> IGC_InsertPartyMatchingList)
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4
	char szPartyLeaderName[MAX_ACCOUNT_LEN + 1];	// 8
	char szTitle[41];	// 19
	char szPassword[5];	// 60
	BYTE btUnk65;	// 65
	WORD nMinLevel;	// 66
	WORD nMaxLevel;	// 68
	WORD nLeaderLevel;	// 70
	BYTE btUsePassWord;	// 72
	BYTE btCurrentPartyCnt;	// 73
	BYTE btAcceptType;	// 74
	BYTE btGensType;	// 75
	BYTE btEnergyElfRequire;	// 76
	BYTE btLeaderClass;	// 77
	BYTE btIsEnergyElfInParty;	// 78
	BYTE btUnk79;	// 79
};
static_assert(sizeof(_stReqRegWantedPartyMember) == 80, "_stReqRegWantedPartyMember must be 80 bytes");
#pragma pack ()

struct _stAnsRegWantedPartyMember
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nResult;
};

#pragma pack (1)
struct _stReqAddPartyMember	// C1 A4:05 GS -> ExDataServer, 56 bytes (dump GDReqAcceptMemberJoin 1403DEB20, DGAnsRegWantedPartyMember 1403DD3D0)
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4 - leader
	int nMemberIndex;	// 8
	BYTE btType;	// 12 - 0 refuse, 1 accept
	BYTE btManualJoin;	// 13
	BYTE btAlreadyParty;	// 14
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 15
	char szMemberName[MAX_ACCOUNT_LEN + 1];	// 26
	BYTE btUnk37[3];	// 37
	int nLeaderLevel;	// 40
	int nMemberLevel;	// 44
	BYTE btLeaderClass;	// 48
	BYTE btMemberClass;	// 49
	BYTE btLeaderEnergyElf;	// 50
	BYTE btMemberEnergyElf;	// 51
	BYTE btUnk52[4];	// 52
};
static_assert(sizeof(_stReqAddPartyMember) == 56, "_stReqAddPartyMember must be 56 bytes");

// MuHelper party (party matching assistance, summon / move to a member on any channel)
struct SDHP_REQ_MUHELPER_PARTY_ASSIST	// C1 A4:15 GS -> ExDataServer, 16 bytes (dump 1403DFA70)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btAssist;	// 15
};
static_assert(sizeof(SDHP_REQ_MUHELPER_PARTY_ASSIST) == 16, "SDHP_REQ_MUHELPER_PARTY_ASSIST must be 16 bytes");

struct SDHP_ANS_MUHELPER_PARTY_ASSIST	// C1 A4:14 ExDataServer -> GS (dump 1403DF930)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	BYTE btAssist;	// 8
	char szName[MAX_ACCOUNT_LEN + 1];	// 9
};

struct SDHP_REQ_MUHELPER_PARTY_SETTINGS	// C1 A4:16 GS -> ExDataServer, 20 bytes (dump 1403DFAF0, from JGGetCharacterInfo)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btUnk15;	// 15
	int aIndex;	// 16
};
static_assert(sizeof(SDHP_REQ_MUHELPER_PARTY_SETTINGS) == 20, "SDHP_REQ_MUHELPER_PARTY_SETTINGS must be 20 bytes");

struct SDHP_ANS_MUHELPER_PARTY_SETTINGS	// C1 A4:16 ExDataServer -> GS (dump 1403DFB70)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iResult;	// 8 - 1 saved settings
	char szTitle[41];	// 12
	char szPassword[5];	// 53
	WORD wMinLevel;	// 58
	WORD wMaxLevel;	// 60
	BYTE btUsePassword;	// 62
	BYTE btAcceptType;	// 63
	BYTE btEnergyElfRequire;	// 64
};

struct SDHP_SAVE_MUHELPER_PARTY_SETTINGS	// C1 A4:17 GS -> ExDataServer, 70 bytes (dump 1403DFDF0)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	char szTitle[41];	// 15
	char szPassword[5];	// 56
	BYTE btUnk61;	// 61
	WORD wMinLevel;	// 62
	WORD wMaxLevel;	// 64
	BYTE btUsePassword;	// 66
	BYTE btAcceptType;	// 67
	BYTE btEnergyElfRequire;	// 68
	BYTE btUnk69;	// 69
};
static_assert(sizeof(SDHP_SAVE_MUHELPER_PARTY_SETTINGS) == 70, "SDHP_SAVE_MUHELPER_PARTY_SETTINGS must be 70 bytes");

struct SDHP_REQ_PARTY_MEMBER_MOVE	// C1 A4:18 GS -> ExDataServer, 28 bytes (dump 1403DFFC0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btUnk19;	// 19
	int iSlot;	// 20 - party slot (or map of a move continued after a channel change)
	BYTE btX;	// 24 - 0xFF: position of the member
	BYTE btY;	// 25
	BYTE btUnk26[2];	// 26
};
static_assert(sizeof(SDHP_REQ_PARTY_MEMBER_MOVE) == 28, "SDHP_REQ_PARTY_MEMBER_MOVE must be 28 bytes");

#define PARTY_MOVE_SUMMON_MAP	16	// map field of A4:18 / A4:19 for a summon to a point (dump 1403E0060)

struct SDHP_ANS_PARTY_MEMBER_MOVE	// C1 A4:18 ExDataServer -> GS (dump 1403E0060)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iResult;	// 8 - 1 found
	int iMapNumber;	// 12
	BYTE btX;	// 16
	BYTE btY;	// 17
	char szName[MAX_ACCOUNT_LEN + 1];	// 18 - target member
	BYTE btUnk29[3];	// 29
	int iServerCode;	// 32 - -1 offline
};

struct SDHP_REQ_PARTY_SUMMON	// C1 A4:19 GS -> ExDataServer, 24 bytes (dump 1403E0130)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 8 - leader
	BYTE btUnk19;	// 19
	WORD wMapNumber;	// 20
	BYTE btX;	// 22
	BYTE btY;	// 23
};
static_assert(sizeof(SDHP_REQ_PARTY_SUMMON) == 24, "SDHP_REQ_PARTY_SUMMON must be 24 bytes");

struct SDHP_ANS_PARTY_SUMMON	// C1 A4:19 ExDataServer -> GS, one per member (dump 1403E01C0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4 - member
	char szMemberName[MAX_ACCOUNT_LEN + 1];	// 8
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 19
	BYTE btUnk30[2];	// 30
	int iServerCode;	// 32 - server of the leader, -1 none
	WORD wMapNumber;	// 36
	BYTE btX;	// 38
	BYTE btY;	// 39
};

struct SDHP_REQ_MUHELPER_PARTY_INVITE	// C1 A4:20 GS -> ExDataServer, 32 bytes (dump 1403E0270)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 8
	char szTargetName[MAX_ACCOUNT_LEN + 1];	// 19
	BYTE btGensType;	// 30 - 100 any
	BYTE btUnk31;	// 31
};
static_assert(sizeof(SDHP_REQ_MUHELPER_PARTY_INVITE) == 32, "SDHP_REQ_MUHELPER_PARTY_INVITE must be 32 bytes");

struct SDHP_ANS_MUHELPER_PARTY_INVITE	// C1 A4:20 ExDataServer -> GS (dump 1403E0310)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iResult;	// 8 - -1..-7
};

struct SDHP_MUHELPER_PARTY_INVITE	// C1 A4:21 ExDataServer -> GS, invitation to the target (dump 1403E0420)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4 - target
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 8
	char szTargetName[MAX_ACCOUNT_LEN + 1];	// 19
	BYTE btGensType;	// 30
};

struct SDHP_MUHELPER_PARTY_INVITE_RESULT	// C1 A4:21 GS -> ExDataServer, 20 bytes (dump 1403E0420)
{
	PBMSG_HEAD2 h;
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btUnk15;	// 15
	int iResult;	// 16
};
static_assert(sizeof(SDHP_MUHELPER_PARTY_INVITE_RESULT) == 20, "SDHP_MUHELPER_PARTY_INVITE_RESULT must be 20 bytes");
#pragma pack ()

struct _stReqGetPartyMatchingList	// C1 A4:01 GS -> ExDataServer, 36 bytes (dump 1403DD710, EDS 140037000)
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4
	int nPage;	// 8
	int nType;	// 12 - 0 all, 1 matching my level / gens, 2 search word
	int nLevel;	// 16
	BYTE btGensType;	// 20 - 100: any
	BYTE btEnergyElf;	// 21
	char szSearchWord[11];	// 22
};

#pragma pack (1)
struct _PARTY_MATCHING_MEMBER	// 15 bytes
{
	char szName[MAX_ACCOUNT_LEN + 1];	// 0
	WORD wLevel;	// 11
	WORD wClass;	// 13
};

struct _PARTY_INFO_LIST	// ExDataServer party list entry, 123 bytes (EDS 14005B5E0, IGC_GetPartyMatchingList)
{
	char szTitle[41];	// 0
	BYTE btGensType;	// 41
	BYTE btUsePassword;	// 42
	BYTE btCurPartyMemberCnt;	// 43
	WORD nMinLevel;	// 44
	WORD nMaxLevel;	// 46
	_PARTY_MATCHING_MEMBER stMember[5];	// 48 - [0] leader
};
static_assert(sizeof(_PARTY_INFO_LIST) == 123, "_PARTY_INFO_LIST must be 123 bytes");

struct _stAnsGetPartyMatchingList	// C2 A4:01 ExDataServer -> GS, 768 bytes (EDS 140037000)
{
	PWMSG_HEAD2 h;
	BYTE btUnk5[3];	// 5
	int nUserIndex;	// 8
	int nListCount;	// 12
	int nPage;	// 16
	int nTotalPage;	// 20
	int nResult;	// 24
	_PARTY_INFO_LIST stPartyInfoList[6];	// 28
	BYTE btUnk766[2];	// 766
};
static_assert(sizeof(_stAnsGetPartyMatchingList) == 768, "_stAnsGetPartyMatchingList must be 768 bytes");
#pragma pack ()

#pragma pack (1)
struct _stReqJoinMemberPartyMatching	// C1 A4:02 GS -> ExDataServer, 52 bytes (dump 1403DDA00, EDS 140037220 -> IGC_InsertWaitPartyMatching)
{
	PBMSG_HEAD2 h;
	char szMemberName[MAX_ACCOUNT_LEN + 1];	// 4
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 15
	char szPassword[5];	// 26
	BYTE btUnk31;	// 31
	int nUserIndex;	// 32
	int nUserDBNumber;	// 36
	int nLevel;	// 40
	BYTE btRandomParty;	// 44
	BYTE btGensType;	// 45 - 100: any
	BYTE btClass;	// 46 - class | change up bits
	BYTE btEnergyElf;	// 47
	BYTE btMuHelperAssist;	// 48
	BYTE btJoinType;	// 49 - 1: MuHelper invitation (no level / password check, no approval)
	BYTE btUnk50[2];	// 50
};
static_assert(sizeof(_stReqJoinMemberPartyMatching) == 52, "_stReqJoinMemberPartyMatching must be 52 bytes");

struct _stAnsJoinMemberPartyMatching	// C1 A4:02 ExDataServer -> GS, 68 bytes (EDS 140037220)
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4
	int nResult;	// 8
	BYTE btUsePassword;	// 12
	BYTE btGensType;	// 13
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 14
	char szTitle[41];	// 25
	BYTE btUnk66[2];	// 66: the ExDataServer sends 0x44 bytes (the GS reads up to +65)
};
static_assert(sizeof(_stAnsJoinMemberPartyMatching) == 68, "_stAnsJoinMemberPartyMatching must be 68 bytes");
#pragma pack ()

struct _stReqJoinMemberStateListPartyMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	char szMemberName[MAX_ACCOUNT_LEN + 1];
};

#pragma pack (1)
struct _stAnsJoinMemberStateListPartyMatching	// C1 A4:03 ExDataServer -> GS, 68 bytes (EDS 1400378A0)
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4
	int nResult;	// 8
	BYTE btLeaderChannel;	// 12 - 0xFF unknown
	char szLeaderName[MAX_ACCOUNT_LEN + 1];	// 13
	BYTE btUsePassword;	// 24
	BYTE btGensType;	// 25
	char szTitle[41];	// 26
	BYTE btUnk67;	// 67
};
static_assert(sizeof(_stAnsJoinMemberStateListPartyMatching) == 68, "_stAnsJoinMemberStateListPartyMatching must be 68 bytes");
#pragma pack ()

struct _stReqWaitListPartyMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	char szLeaderName[MAX_ACCOUNT_LEN + 1];
};

#pragma pack (1)
struct _PARTY_MEMBER_WAIT_LIST	// ExDataServer wait list entry, 20 bytes (EDS 14005C3D0, IGC_GetPartyMatchingWaitListForLeader)
{
	char szName[MAX_ACCOUNT_LEN + 1];	// 0
	BYTE btClass;	// 11
	int nLevel;	// 12
	int nJoinType;	// 16
};
static_assert(sizeof(_PARTY_MEMBER_WAIT_LIST) == 20, "_PARTY_MEMBER_WAIT_LIST must be 20 bytes");

struct _stAnsWaitListPartyMatching	// C2 A4:04 ExDataServer -> GS, 220 bytes (EDS 1400379B0)
{
	PWMSG_HEAD2 h;
	BYTE btUnk5[3];	// 5
	int nUserIndex;	// 8
	int nListCount;	// 12
	int nResult;	// 16
	_PARTY_MEMBER_WAIT_LIST stList[10];	// 20
};
static_assert(sizeof(_stAnsWaitListPartyMatching) == 220, "_stAnsWaitListPartyMatching must be 220 bytes");
#pragma pack ()

struct _SEND_PARTYMEMBER_INFO	// 32 bytes (dump DGAnsSendPartyMemberListPartyMatching)
{
	int bUse;	// 0
	int bFlag;	// 4 - on this server
	char Name[MAX_ACCOUNT_LEN + 1];	// 8
	int nUserIndex;	// 14
	int nServerChannel;	// 18
	int nMuHelperAssist;	// 1C
};
static_assert(sizeof(_SEND_PARTYMEMBER_INFO) == 32, "_SEND_PARTYMEMBER_INFO must be 32 bytes");

struct _stAnsSendPartyMemberList	// C1 A4:11 ExDataServer -> GS
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4
	int nMemberCount;	// 8
	int nPartyMatchingIndex;	// C
	_SEND_PARTYMEMBER_INFO stList[5];	// 10
};

struct _stReqCancelPartyMatching
{
	PBMSG_HEAD2 h;
	BYTE btType;
	char szName[MAX_ACCOUNT_LEN + 1];
	int nUserIndex;
};

struct _stAnsCancelPartyMatching
{
	PBMSG_HEAD2 h;
	BYTE btType;
	int nUserIndex;
	int nResult;
};

struct _stAnsAddPartyMember
{
	PBMSG_HEAD2 h;
	int nResult;
	int nUserIndex;
	int nMemberIndex;
	BYTE btType;
	BYTE btSendType;
	BYTE btManualJoin;
	char szMemberName[MAX_ACCOUNT_LEN + 1];
};

struct _stAnsAddRealPartyMember	// C1 A4:10 ExDataServer -> GS, 16 bytes (EDS 140038BE0, dump 1403DEF00)
{
	PBMSG_HEAD2 h;
	int nLeaderUserIndex;	// 4
	int nMemberUserIndex;	// 8
	BYTE btMuHelperAssist;	// C - read by the GS, but the ExDataServer leaves it unset (A4:11 fixes it)
	BYTE btPad13[3];
};

struct _stReqDelPartyUserPartyMatching	// C1 A4:07, 24 bytes (dump 1403DF0C0)
{
	PBMSG_HEAD2 h;
	char szTargetName[MAX_ACCOUNT_LEN + 1];	// 4
	int nUserIndex;	// 10
	BYTE btDelType;	// 14 - CGPartyDelUser btDelType
};

static_assert(sizeof(_stReqDelPartyUserPartyMatching) == 24, "_stReqDelPartyUserPartyMatching must be 24 bytes");

struct _stAnsRequestJoinPartyMatchingNoti
{
	PBMSG_HEAD2 h;
	int nUserIndex;
};

struct _stAnsDelPartyUserPartyMatching
{
	PBMSG_HEAD2 h;
	int nUserIndex;
	int nTargetIndex;
	int nResult;
	BYTE btType;
};

struct _stReqChattingPartyMatching
{
	PBMSG_HEAD2 h;
	int nPartyIndex;
	char szChat[63];
	char szSendCharName[MAX_ACCOUNT_LEN + 1];
};

struct _stAnsChattingPartyMatching
{
	PBMSG_HEAD2 h;
	int nRecvUserIndex;
	int nPartyIndex;
	char szChat[63];
	char szSendCharName[MAX_ACCOUNT_LEN + 1];
};

struct _stReqSendPartyMemberList
{
	PBMSG_HEAD2 h;
	char szLeaderName[MAX_ACCOUNT_LEN + 1];
};

enum EVENT_REMAIN_TIME_TYPE	// ExDataServer FD:01 (dump 1403E91B0), the ExDataServer asks the server that runs the event (DataServer dump 1400098C0)
{
	EVENT_REMAIN_CHAOSCASTLE = 1,
	EVENT_REMAIN_BLOODCASTLE = 2,
	EVENT_REMAIN_DEVILSQUARE = 3,
	EVENT_REMAIN_IMPERIALGUARDIAN = 4,
	EVENT_REMAIN_ILLUSIONTEMPLE = 6,
	EVENT_REMAIN_DOPPELGANGER = 7,
	EVENT_REMAIN_BOSSBATTLE = 8,
	EVENT_REMAIN_CRYWOLF = 9,
};

#pragma pack (1)
struct SDHP_REQ_EVENT_REMAIN_TIME	// C1 FD:01 GameServer -> ExDataServer, 32 bytes (dump 1403EAB60)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// 19
	BYTE btEventType;	// 30 - EVENT_REMAIN_TIME_TYPE
	BYTE btParam;	// 31 - event level
};

struct SDHP_EVENT_REMAIN_TIME_QUERY	// C1 FD:01 ExDataServer -> server of the event, 36 bytes (ExDataServer dump 14003C350)
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4 - server of the user
	int aIndex;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 12
	char szName[MAX_ACCOUNT_LEN+1];	// 23
	BYTE btEventType;	// 34
	BYTE btParam;	// 35
};

struct SDHP_EVENT_REMAIN_TIME_INFO	// C1 FD:02 server of the event -> ExDataServer, 44 bytes (dump 1403EAC30)
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4
	int aIndex;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 12
	char szName[MAX_ACCOUNT_LEN+1];	// 23
	BYTE btEventType;	// 34
	BYTE btParam;	// 35
	BYTE btEnteredUser;	// 36
	BYTE btUnk37;
	WORD wRemainTime;	// 38 - minutes, 0 entry open
	BYTE btExtra;	// 40
	BYTE btUnk41[3];
};

struct SDHP_ANS_EVENT_REMAIN_TIME	// C1 FD:02 ExDataServer -> server of the user, 40 bytes (ExDataServer dump 14003C4A0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// 19
	BYTE btEventType;	// 30
	BYTE btParam;	// 31
	BYTE btEnteredUser;	// 32
	BYTE btUnk33;
	WORD wRemainTime;	// 34
	BYTE btExtra;	// 36
	BYTE btUnk37[3];
};

struct PMSG_ANS_EVENT_REMAIN_TIME	// C1 23, 8 bytes (dump 1403EAE30, was 0x91)
{
	PBMSG_HEAD h;
	BYTE btEventType;	// 3 - 1 DS, 2 BC, 4 CC, 5 IT, 9 DG, 10 IG, 11 Crywolf
	BYTE btRemainTimeH;	// 4
	BYTE btExtra;	// 5 - BC / IG
	BYTE btRemainTimeL;	// 6
	BYTE btUnk7;
};

struct PMSG_ANS_CRYWOLF_REMAIN_TIME	// C3 A7:23, 13 bytes (dump 1403EAE30)
{
	PBMSG_HEAD2 h;
	BYTE btExtra;	// 4
	BYTE btRemainTime;	// 5
	BYTE btUnk6[7];
};
#pragma pack ()

void GDReqEventRemainTime(int aIndex, BYTE btEventType, BYTE btParam);
void DGReqEventRemainTime(SDHP_EVENT_REMAIN_TIME_QUERY * lpMsg);
void DGAnsEventRemainTime(SDHP_ANS_EVENT_REMAIN_TIME * lpMsg);
void GCSendEventRemainTime(int aIndex, BYTE btEventType, WORD wRemainTime, BYTE btExtra);

void ExDataServerProtocolCore(BYTE protoNum, LPBYTE aRecv, int aLen);
void ExDataServerLogin();
void GDCharClose(int type, LPSTR GuildName, LPSTR Name);
void ExDataServerLoginResult(SDHP_EXDB_LOGIN_RESULT * lpMsg);
void GDCharCloseRecv( SDHP_USERCLOSE* lpMsg);
void GDGuildCreateSend(int aIndex, LPSTR Name, LPSTR Master, LPBYTE Mark, int iGuildType);
void GDGuildCreateRecv( SDHP_GUILDCREATE_RESULT* lpMsg);
void GDGuildDestroySend(int aIndex, LPSTR Name, LPSTR Master);
void GDGuildDestroyRecv( SDHP_GUILDDESTROY_RESULT* lpMsg);
void GDGuildMemberAdd(int aIndex, LPSTR Name, LPSTR MemberId);
void GDGuildMemberAddWithoutUserIndex(LPSTR Name, LPSTR MemberId);
void GDGuildMemberAddResult( SDHP_GUILDMEMBERADD_RESULT* lpMsg);
void GDGuildMemberAddResultWithoutUserIndex(SDHP_GUILDMEMBERADD_RESULT_WITHOUT_USERINDEX * lpMsg);
void GDGuildMemberDel(int aIndex, LPSTR Name, LPSTR MemberId);
void GDGuildMemberDelResult( SDHP_GUILDMEMBERDEL_RESULT* lpMsg);
void DGGuildUpdateRecv( SDHP_GUILDUPDATE* lpMsg);
void DGGuildMemberInfoRequest(int aIndex);
void DGGuildMemberInfo( SDHP_GUILDMEMBER_INFO* lpMsg);
void GDGuildInfoSendRequest(char *szGuildName);
void DGGuildMasterListRecv(LPBYTE lpData);
void DGGuildScoreUpdate(LPSTR guildname, int score);
void GDGuildScoreUpdateRecv( SDHP_GUILDSCOREUPDATE* lpMsg);
void GDGuildNoticeSave(LPSTR guild_name, LPSTR guild_notice);
void DGGuildNoticeRecv( SDHP_GUILDNOTICE* lpMsg);
void DGGuildList( SDHP_GUILDCREATED* lpMsg);
int __stdcall GuildListDlgProc( HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam);
void DGGuildListState( SDHP_GUILDLISTSTATE* lpMsg);
void GDGuildServerGroupChattingSend(int iGuildNum,  PMSG_CHATDATA* lpChatData);
void DGGuildServerGroupChattingRecv( EXSDHP_SERVERGROUP_GUILD_CHATTING_RECV* lpMsg);
void GDUnionServerGroupChattingSend(int iUnionNum,  PMSG_CHATDATA* lpChatData);
void DGUnionServerGroupChattingRecv( EXSDHP_SERVERGROUP_UNION_CHATTING_RECV* lpMsg);
void GDGensServerGroupChattingSend(int iGensInfluence, PMSG_CHATDATA* lpChatData);
void DGGensServerGroupChattingRecv(EXSDHP_SERVERGROUP_GENS_CHATTING_RECV *lpMsg);
void GDServerGroupWhisperSend(LPSTR szName, PMSG_CHATDATA_WHISPER * lpMsg);	// 1403D7730
void DGServerGroupWhisperRecv(EXSDHP_SERVERGROUP_WHISPER_RESULT * lpMsg);	// 1403D7800
void GDGuildReqAssignStatus(int aIndex, int iAssignType, LPSTR szTagetName, int iGuildStatus);
void DGGuildAnsAssignStatus( EXSDHP_GUILD_ASSIGN_STATUS_RESULT* lpMsg);
void DGGuildAnsAssignType( EXSDHP_GUILD_ASSIGN_TYPE_RESULT* lpMsg);
void GDRelationShipReqJoin(int aIndex, int iTargetUserIndex, int iRelationShipType);
void DGRelationShipAnsJoin( EXSDHP_RELATIONSHIP_JOIN_RESULT* lpMsg);
void GDUnionBreakOff(int aIndex, int iUnionNumber);
void DGUnionBreakOff( EXSDHP_RELATIONSHIP_BREAKOFF_RESULT* lpMsg);
void GDRelationShipReqBreakOff(int aIndex, int iTargetUserIndex, int iRelationShipType);
void DGRelationShipAnsBreakOff( EXSDHP_RELATIONSHIP_BREAKOFF_RESULT* lpMsg);
void DGRelationShipNotificationRecv( EXSDHP_NOTIFICATION_RELATIONSHIP* lpMsg);
void DGRelationShipListRecv( EXSDHP_UNION_RELATIONSHIP_LIST* lpMsg);
void GDUnionListSend(int iUserIndex, int iUnionMasterGuildNumber);
void DGUnionListRecv(LPBYTE aRecv);
void GDRelationShipReqKickOutUnionMember(int aIndex, LPSTR szTargetGuildName);
void DGRelationShipAnsKickOutUnionMember( EXSDHP_KICKOUT_UNIONMEMBER_RESULT* lpMsg);
void FriendListRequest(int aIndex);
void FriendListResult(LPBYTE lpMsg);
void WaitFriendListResult( FHP_WAITFRIENDLIST_COUNT* lpMsg);
void FriendStateClientRecv( PMSG_FRIEND_STATE_C* lpMsg, int aIndex);
void FriendStateRecv( FHP_FRIEND_STATE* lpMsg);
void FriendAddRequest( PMSG_FRIEND_ADD_REQ * lpMsg, int aIndex);
void FriendAddResult( FHP_FRIEND_ADD_RESULT* lpMsg);
void WaitFriendAddRequest( PMSG_FRIEND_ADD_SIN_RESULT* lpMsg, int aIndex);
void WaitFriendAddResult( FHP_WAITFRIEND_ADD_RESULT* lpMsg);
void FriendDelRequest( PMSG_FRIEND_DEL_REQ* lpMsg, int aIndex);
void FriendDelResult( FHP_FRIEND_DEL_RESULT* lpMsg);
void FriendChatRoomCreateReq( PMSG_FRIEND_ROOMCREATE_REQ* lpMsg, int aIndex);
void FriendChatRoomCreateResult( FHP_FRIEND_CHATROOM_CREATE_RESULT* lpMsg);
void FriendMemoSend( PMSG_FRIEND_MEMO* lpMsg, int aIndex);
void MngFriendMemoSend( PMSG_JG_MEMO_SEND* lpMsg);
BOOL WithdrawUserMoney(LPSTR Type, struct OBJECTSTRUCT* lpObj, int Withdraw_Money);
void FriendMemoSendResult( FHP_FRIEND_MEMO_SEND_RESULT* lpMsg);
void FriendMemoList( FHP_FRIEND_MEMO_LIST* lpMsg);
void FriendMemoReadReq( PMSG_FRIEND_READ_MEMO_REQ* lpMsg, int aIndex);
void FriendMemoRead( FHP_FRIEND_MEMO_RECV* lpMsg);
void FriendMemoDelReq( PMSG_FRIEND_MEMO_DEL_REQ* lpMsg, int aIndex);
void FriendMemoDelResult( FHP_FRIEND_MEMO_DEL_RESULT* lpMsg);
void FriendRoomInvitationReq( PMSG_ROOM_INVITATION* lpMsg, int aIndex);
void FriendRoomInvitationRecv( FHP_FRIEND_INVITATION_RET* lpMsg);
void DGAnsGensInfo(_tagPMSG_ANS_GENS_INFO_EXDB *lpMsg);
void DGAnsRegGensMember(_tagPMSG_ANS_REG_GENS_MEMBER_EXDB *lpMsg);
void DGAnsSecedeGensMember(_tagPMSG_ANS_SECEDE_GENS_MEMBER_EXDB *lpMsg);
void DGAnsAbusingInfo(_tagPMSG_ANS_ABUSING_INFO *lpMsg);
void DGAnsGensReward(_tagPMSG_ANS_GENS_REWARD_EXDB *lpMsg);
void DGAnsGensMemberCount(_tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB *lpMsg);
void DGAnsGensRewardDayCheck(_tagPMSG_ANS_GENS_REWARD_DAY_CHECK_EXDB *lpMsg);

// Guild Matching
void GDReqGuildMatchingList(int nUserIndex, int nPage);
void GDReqGuildMatchingListSearchWord(int nUserIndex, int nPage, char *szSearchWord);
void DGAnsGuildMatchingList(_stAnsGuildMatchingList *lpMsg);
void GDReqDelMatchingList(int nUserIndex, int nGuildNum);
void DGAnsDelMatchingList(_stAnsDelGuildMatchingList *lpMsg);
void GDReqRegGuildMatchingList(int nUserIndex, _stGuildMatchingList stGuildMatchingList);
void DGAnsRegGuildMatchingList(_stAnsGuildMatchingData *lpMsg);
void GDReqJoinGuildMatchingList(int nUserIndex, _stGuildMatchingAllowListDB stAllowList);
void DGAnsJoinGuildMatching(_stAnsWaitGuildMatching *lpMsg);
void GDReqCancelJoinGuildMatching(int nUserIndex, char *szName, int nType);
void DGAnsCancelJoinGuildMatching(_stAnsDelWaitGuildMatchingList *lpMsg);
void GDReqAllowJoinGuildMatching(int nUserIndex, int nAllowType, char *szName, char *szGuildName);
void DGAnsAllowJoinGuildMatching(_stAnsAllowJoinGuildMatching *lpMsg);
void GDReqWaitGuildMatchingList(int nGuildNumber, int nUserIndex);
void DGAnsWaitGuildMatchingList(_stAnsWaitGuildMatchingList *lpMsg);
void GDReqGetWaitStateListGuildMatching(int nUserIndex, char* szApplicantName);
void DGAnsGetWaitStateListGuildMatching(_stAnsWaitStateListGuildMatching *lpMsg);
void DGAnsNotiGuildMatching(_stAnsNotiGuildMatching *lpMsg);
void DGAnsNotiGuildMatchingForGuildMaster(_stAnsNotiGuildMatchingForGuildMaster *lpMsg);
void DGAnsUseGuildMatchingGuild(_stAnsUseGuildMatchingGuild *lpMsg);

// Party Matching
void GDReqRegWantedPartyMember(_PARTY_INFO_LISTDB *lpList, int nUserIndex);
void DGAnsRegWantedPartyMember(_stAnsRegWantedPartyMember *lpMsg);
void GDReqGetPartyMatchingList(int nPage, char *szSearchWord, int nType, int nUserIndex);
void DGAnsGetPartyMatchingList(_stAnsGetPartyMatchingList *lpMsg);
void GDReqJoinMemberPartyMatching(char *szMemberName, char *szLeaderName, char *szPassWord, int nUserIndex, int nUserDBNumber, int nLevel, BYTE btRandomParty, BYTE btGensType, BYTE btClass, BYTE btEnergyElf, BYTE btMuHelperAssist, BYTE btJoinType);
void DGAnsJoinMemberPartyMatching(_stAnsJoinMemberPartyMatching *lpMsg);
void GDReqMemberJoinStateList(char *szMemberName, int nUserIndex);
void DGAnsMemberJoinStateList(_stAnsJoinMemberStateListPartyMatching *lpMsg);
void GDReqMemberJoinStateListLeader(char *szLeaderName, int nUserIndex);
void DGAnsMemberJoinStateListLeader(_stAnsWaitListPartyMatching *lpMsg);
void DGAnsSendPartyMemberListPartyMatching(_stAnsSendPartyMemberList *lpMsg);
void GDReqCancelPartyMatching(int nUserIndex, BYTE btType);
void DGAnsCancelPartyMatching(_stAnsCancelPartyMatching *lpMsg);
void GDReqAcceptMemberJoin(int nUserIndex, BYTE btType, char *szLeaderName, char *szMemberName, BYTE btManual, int nMemberIndex);
BYTE GetPartyMatchingClass(LPOBJ lpObj);
void GDReqMuHelperPartyAssist(int aIndex, BYTE btAssist);
void DGAnsMuHelperPartyAssist(SDHP_ANS_MUHELPER_PARTY_ASSIST *lpMsg);
void GDReqMuHelperPartySettings(int aIndex);
void DGAnsMuHelperPartySettings(SDHP_ANS_MUHELPER_PARTY_SETTINGS *lpMsg);
void GDSaveMuHelperPartySettings(int aIndex, char *szTitle, char *szPassword, WORD wMinLevel, WORD wMaxLevel, BYTE btUsePassword, BYTE btAcceptType, BYTE btEnergyElfRequire);
void GDReqPartyMemberMove(int aIndex, int iSlot, BYTE btX, BYTE btY);
void DGAnsPartyMemberMove(SDHP_ANS_PARTY_MEMBER_MOVE *lpMsg);
void GDReqPartySummon(int aIndex, WORD wMapNumber, BYTE btX, BYTE btY);
void DGAnsPartySummon(SDHP_ANS_PARTY_SUMMON *lpMsg);
void GDReqMuHelperPartyInvite(int aIndex, char *szTargetName);
void DGAnsMuHelperPartyInvite(SDHP_ANS_MUHELPER_PARTY_INVITE *lpMsg);
void DGMuHelperPartyInvite(SDHP_MUHELPER_PARTY_INVITE *lpMsg);
BYTE IsPartyMatchingEnergyElf(LPOBJ lpObj);
void DGAnsAcceptMemberJoin(_stAnsAddPartyMember *lpMsg);
void DGFixAddPartyMember(_stAnsAddRealPartyMember *lpMsg);
void GDReqDeletePartyUser(int nUserIndex, char *szTargetName, BYTE btDelType);
void DGAnsRequestJoinPartyMatchingNoti(_stAnsRequestJoinPartyMatchingNoti *lpMsg);
void DGAnsDeletePartyUser(_stAnsDelPartyUserPartyMatching *lpMsg);
void GDSendChatMsgPartyMatching(char *szMsg, char *szName, int nPartyMatchingIndex);
void DGRecvChatMsgPartyMatching(_stAnsChattingPartyMatching *lpMsg);
void GDReqSendPartyMemberList(char *szLeaderName);

#pragma pack (1)
struct SDHP_REQ_PARTY_LEADER_CHANGE	// C1 A4:13, 32 bytes (dump 1403DF560)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szLeaderName[MAX_ACCOUNT_LEN+1];	// 8
	char szNewLeaderName[MAX_ACCOUNT_LEN+1];	// 19
	BYTE btUnk30[2];
};

struct SDHP_ANS_PARTY_LEADER_CHANGE	// C1 A4:13, 20 bytes (ExDataServer dump 140039A20)
{
	PBMSG_HEAD2 h;
	int iOldLeaderIndex;	// 4
	int iNewLeaderIndex;	// 8 - index in the server of the new leader
	int iResult;	// 12 - 1 changed
	BYTE btType;	// 16 - 0 both in the server, 1 to the server of the old leader, 2 to the server of the new leader
	BYTE btUnk17[3];
};

struct PMSG_ANS_PARTY_LEADER_CHANGE	// C1 EF:07, 6 bytes (dump 14060E1E0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btNewLeader;	// 5 - 1 to the new leader
};
#pragma pack ()

void GDReqPartyLeaderChange(int aIndex, char * szNewLeaderName);
void DGAnsPartyLeaderChange(SDHP_ANS_PARTY_LEADER_CHANGE * lpMsg);
void GCPartyLeaderChangeResult(int aIndex, BYTE btResult, BYTE btNewLeader);

#pragma pack (1)
struct SDHP_SYSTEM_MESSAGE_MULTICAST	// C1 C3:01, 132 bytes (dump 1403E0D70 / 1403E0EB0, ExDataServer 14003BFE0): notice to all the servers of the group
{
	PBMSG_HEAD2 h;
	WORD wMapSvrGroup;	// 4
	char szName[MAX_ACCOUNT_LEN];	// 6
	char szServerName[50];	// 16
	BYTE btColorRGB[3];	// 66
	char szMessage[62];	// 69
	BYTE btPad;	// 131
};
#pragma pack ()

static_assert(sizeof(SDHP_SYSTEM_MESSAGE_MULTICAST) == 132, "SDHP_SYSTEM_MESSAGE_MULTICAST must be 132 bytes");

#pragma pack (1)
struct SDHP_SERVER_WHISPER	// C1 C3:10, 93 bytes: the ExDataServer (GDServerWhisper) gives it to the GameServer of btServerCode
{
	PBMSG_HEAD2 h;
	BYTE btServerCode;	// 4
	BYTE btType;	// 5 - SERVER_WHISPER_TYPE
	char szName[MAX_ACCOUNT_LEN + 1];	// 6
	char szTargetName[MAX_ACCOUNT_LEN + 1];	// 11
	BYTE btColorRGB[3];	// 1C
	char szMessage[62];	// 1F
};
#pragma pack ()

static_assert(sizeof(SDHP_SERVER_WHISPER) == 93, "SDHP_SERVER_WHISPER must be 93 bytes");

enum SERVER_WHISPER_TYPE	// dump 1403E10B0, on the player szName unless said
{
	SERVER_WHISPER_CHAT = 0,	// whisper of szName to szTargetName
	SERVER_WHISPER_POST = 1,	// post of szName on this server
	SERVER_WHISPER_GLOBAL_POST = 2,	// global post of szName to the server group
	SERVER_WHISPER_NOTICE = 3,	// "name : message" notice to every user
	SERVER_WHISPER_MUBOT = 4,	// MuBot switch request (status 0)
	SERVER_WHISPER_OFFLEVEL = 5,	// /offlevel
	SERVER_WHISPER_TELEPORT = 6,	// "map x y" in the message
	SERVER_WHISPER_RESET = 7,	// legacy [ResetCMD] reset
	SERVER_WHISPER_MESSAGE = 8,	// FA:10 type 2 message to szTargetName
	SERVER_WHISPER_RELOAD_MONSTER = 9,	// GameMonsterAllCloseAndReLoad
};

void DGServerWhisper(SDHP_SERVER_WHISPER * lpMsg);	// dump 1403E10B0

void GDReqSystemMessageMultiCast(int aIndex, char * szMessage, BYTE * btRGB);	// dump 1403E0D70
void GDReqGlobalPostMultiCast(int aIndex, char * szMessage);	// C3:00, dump 1403E0910
void GDSendGlobalPostMultiCast(char * szName, char * szMessage, BYTE * btColorRGB);	// C3:00 of a name / color, dump 1403E0A50
void DGAnsGlobalPostMultiCast(SDHP_SYSTEM_MESSAGE_MULTICAST * lpMsg);	// dump 1403E0B50
void GDReqSaveKillRanking(int aIndex, BYTE btSubCode, bool bDeath);	// BD:05 Arca Battle 14029CED0 / BD:06 Castle Siege 14032A9F0
void DGAnsSystemMessageMultiCast(SDHP_SYSTEM_MESSAGE_MULTICAST * lpMsg);	// dump 1403E0EB0

// S22 guild buff level (ExDataServer FA, DataServer 14003BB70: SELECT G_Buff FROM Guild WHERE Number = %d)
#pragma pack (1)
struct SDHP_REQ_GUILD_BUFF_INFO	// C1 FA, 12 bytes (dump 1403E0700)
{
	PBMSG_HEAD h;
	BYTE btPad;	// 3, not set by the dump
	WORD wIndex;	// 4
	WORD wPad;	// 6
	int iGuildNumber;	// 8
};

struct SDHP_ANS_GUILD_BUFF_INFO	// C1 FA, 12 bytes (dump 1403E0780, DataServer 14003BB70)
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3, the query result
	short wIndex;	// 4
	WORD wPad;	// 6
	int iGuildBuffLevel;	// 8, Guild.G_Buff
};
#pragma pack ()

static_assert(sizeof(SDHP_REQ_GUILD_BUFF_INFO) == 12, "SDHP_REQ_GUILD_BUFF_INFO must be 12 bytes");
static_assert(sizeof(SDHP_ANS_GUILD_BUFF_INFO) == 12, "SDHP_ANS_GUILD_BUFF_INFO must be 12 bytes");

void GDReqGuildBuffInfo(int aIndex);	// dump 1403E0700
void DGAnsGuildBuffInfo(SDHP_ANS_GUILD_BUFF_INFO * lpMsg);	// dump 1403E0780
bool IsGuildBuffBlockedMap(int iMapNumber);	// maps 18..23, 53 and 64 of the dump checks
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

