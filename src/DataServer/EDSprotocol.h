//////////////////////////////////////////////////////////////////////
// EDSprotocol.h
// S22: ExDataServer protocol (CExDBProtocol, m_EXDSProtocol 1402686A0; 9.5 CExDataServerProtocol).
// Dispatcher 14002F950. Heads of this module: 00 02 30..39 42 50..54 60..66 70..74 A0 A2 A3 A4 C3 E1 E2 E5 E6 E9 EB F8 FA.
// Heads 4D 4E 77 7C BD BF FB FC FD go to ExDBSubsystemsProtocolCore (ExDBSubsystems.cpp).
// The guild / friend / union / gens / party matching objects that are members of the class in the dump
// are globals here (GuildClass.h, GuildDB.h, FriendClass.h, FriendDB.h, TUnionEx.h, GensSystemDS.h, PartyMatching.h).
#ifndef EDSPROTOCOL_H
#define EDSPROTOCOL_H

#pragma once

#include <thread>
#include "Base.h"
#include "prodef.h"
#include "CQueue.h"
#include "GuildClass.h"
#include "GuildDB.h"
#include "PartyMatching.h"
#include "GensSystemProtocol.h"
#include "Fprotocol.h"
#include "FriendClass.h"

#pragma pack(push, 1)

// ---------------------------------------------------------------------------------------------------
// 00 login

// 00 GS / ChatServer -> ExDB (140030980), 0x50 bytes
struct SDHP_EXDB_SERVERINFO
{
	PBMSG_HEAD h;				// +0x00
	BYTE Type;					// +0x03 1 = GameServer, 2 = ChatServer
	BYTE btUnk04[0x34];			// +0x04
	WORD ServerCode;			// +0x38
	WORD wUnk3A;				// +0x3A MuHelperPlus channel info
	BYTE btUnk3C[0x0A];			// +0x3C
	BYTE btUnk46;				// +0x46 MuHelperPlus channel info
	BYTE btUnk47;				// +0x47
	DWORD ServerKind;			// +0x48 0 Normal, 1 Siege, 2 Arca, 3 Market, 4 Battle Core, 5 Instance
	BYTE btUnk4C[4];			// +0x4C
};
static_assert(sizeof(SDHP_EXDB_SERVERINFO) == 0x50, "SDHP_EXDB_SERVERINFO size");

// 00 ExDB -> GS
struct SDHP_EXDB_SERVERINFO_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE Result;				// +0x03
	BYTE btPad04[8];			// +0x04
	int CanJoinPartyWhileOppositeGens;	// +0x0C
	int CanJoinGuildWhileOppositeGens;	// +0x10
	int CanJoinUnionWhileOppositeGens;	// +0x14
	int PersonalStoreCoinType;	// +0x18
};
static_assert(sizeof(SDHP_EXDB_SERVERINFO_RESULT) == 0x1C, "SDHP_EXDB_SERVERINFO_RESULT size");

// 02 GS -> ExDB (140030BC0), also sent back to the other GameServers
struct SDHP_USERCLOSE
{
	PBMSG_HEAD h;				// +0x00
	char CharName[10];			// +0x03
	char GuildName[8];			// +0x0D
	BYTE Type;					// +0x15
};
static_assert(sizeof(SDHP_USERCLOSE) == 0x16, "SDHP_USERCLOSE size");

// ---------------------------------------------------------------------------------------------------
// guild

// 30 GS -> ExDB (140030D50)
struct SDHP_GUILDCREATE
{
	PBMSG_HEAD h;				// +0x00
	char GuildName[9];			// +0x03
	char Master[11];			// +0x0C
	BYTE Mark[32];				// +0x17
	BYTE NumberH;				// +0x37
	BYTE NumberL;				// +0x38
	BYTE btGuildType;			// +0x39
};
static_assert(sizeof(SDHP_GUILDCREATE) == 0x3A, "SDHP_GUILDCREATE size");

// 30 ExDB -> GS
struct SDHP_GUILDCREATE_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE Result;				// +0x03
	BYTE Flag;					// +0x04
	BYTE btPad05[3];			// +0x05
	DWORD GuildNumber;			// +0x08
	BYTE NumberH;				// +0x0C
	BYTE NumberL;				// +0x0D
	char Master[11];			// +0x0E
	char GuildName[9];			// +0x19
	BYTE Mark[32];				// +0x22
	BYTE btGuildType;			// +0x42
	BYTE btPad43;				// +0x43
};
static_assert(sizeof(SDHP_GUILDCREATE_RESULT) == 0x44, "SDHP_GUILDCREATE_RESULT size");

// 31 GS -> ExDB (140031980)
struct SDHP_GUILDDESTROY
{
	PBMSG_HEAD h;				// +0x00
	BYTE NumberH;				// +0x03
	BYTE NumberL;				// +0x04
	char GuildName[8];			// +0x05
	char Master[10];			// +0x0D
};
static_assert(sizeof(SDHP_GUILDDESTROY) == 0x17, "SDHP_GUILDDESTROY size");

// 31 ExDB -> GS
struct SDHP_GUILDDESTROY_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE Result;				// +0x03
	BYTE Flag;					// +0x04
	BYTE NumberH;				// +0x05
	BYTE NumberL;				// +0x06
	char GuildName[9];			// +0x07
	char Master[11];			// +0x10
};
static_assert(sizeof(SDHP_GUILDDESTROY_RESULT) == 0x1B, "SDHP_GUILDDESTROY_RESULT size");

// 32 / 39 GS -> ExDB (140031C50 / 140031EC0)
struct SDHP_GUILDMEMBERADD
{
	PBMSG_HEAD h;				// +0x00
	char GuildName[9];			// +0x03
	char MemberID[11];			// +0x0C
	BYTE NumberH;				// +0x17
	BYTE NumberL;				// +0x18
};
static_assert(sizeof(SDHP_GUILDMEMBERADD) == 0x19, "SDHP_GUILDMEMBERADD size");

// 32 ExDB -> GS
struct SDHP_GUILDMEMBERADD_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE Result;				// +0x03
	BYTE Flag;					// +0x04
	BYTE NumberH;				// +0x05
	BYTE NumberL;				// +0x06
	char GuildName[9];			// +0x07
	char MemberID[11];			// +0x10
	BYTE btPad1B;				// +0x1B
	short pServer;				// +0x1C
};
static_assert(sizeof(SDHP_GUILDMEMBERADD_RESULT) == 0x1E, "SDHP_GUILDMEMBERADD_RESULT size");

// 39 ExDB -> GS (S22 layout of the dump; the GameServer port has GuildName at +0x07)
struct SDHP_GUILDMEMBERADD_RESULT_WITHOUT_USERINDEX
{
	PBMSG_HEAD h;				// +0x00
	BYTE Result;				// +0x03
	BYTE Flag;					// +0x04
	char GuildName[9];			// +0x05
	char MemberID[11];			// +0x0E
	BYTE btPad19;				// +0x19
	short pServer;				// +0x1A
	short Number;				// +0x1C
};
static_assert(sizeof(SDHP_GUILDMEMBERADD_RESULT_WITHOUT_USERINDEX) == 0x1E, "SDHP_GUILDMEMBERADD_RESULT_WITHOUT_USERINDEX size");

// 33 GS -> ExDB (140032180)
struct SDHP_GUILDMEMBERDEL
{
	PBMSG_HEAD h;				// +0x00
	BYTE NumberH;				// +0x03
	BYTE NumberL;				// +0x04
	char GuildName[8];			// +0x05
	char MemberID[10];			// +0x0D
};
static_assert(sizeof(SDHP_GUILDMEMBERDEL) == 0x17, "SDHP_GUILDMEMBERDEL size");

// 33 ExDB -> GS
struct SDHP_GUILDMEMBERDEL_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE Result;				// +0x03
	BYTE Flag;					// +0x04
	BYTE NumberH;				// +0x05
	BYTE NumberL;				// +0x06
	char GuildName[9];			// +0x07
	char MemberID[11];			// +0x10
};
static_assert(sizeof(SDHP_GUILDMEMBERDEL_RESULT) == 0x1B, "SDHP_GUILDMEMBERDEL_RESULT size");

// 35 GS -> ExDB (140031170)
struct SDHP_GUILDMEMBER_INFO_REQUEST
{
	PBMSG_HEAD h;				// +0x00
	WORD wUnk03;				// +0x03
	char MemberID[10];			// +0x05
};
static_assert(sizeof(SDHP_GUILDMEMBER_INFO_REQUEST) == 0x0F, "SDHP_GUILDMEMBER_INFO_REQUEST size");

// 35 ExDB -> GS (1400311E0)
struct SDHP_GUILDMEMBER_INFO
{
	PBMSG_HEAD h;				// +0x00
	char GuildName[9];			// +0x03
	char MemberID[11];			// +0x0C
	BYTE btGuildStatus;			// +0x17
	BYTE btGuildType;			// +0x18
	BYTE btPad19;				// +0x19
	short pServer;				// +0x1A
};
static_assert(sizeof(SDHP_GUILDMEMBER_INFO) == 0x1C, "SDHP_GUILDMEMBER_INFO size");

// 36 ExDB -> GS (1400313E0), C2 header + Count * SDHP_GUILDALL
struct SDHP_GUILDALL_COUNT
{
	PWMSG_HEAD h;				// +0x00
	int Number;					// +0x04
	char GuildName[9];			// +0x08
	char Master[11];			// +0x11
	BYTE Mark[32];				// +0x1C
	int score;					// +0x3C
	BYTE btGuildType;			// +0x40
	BYTE btPad41[3];			// +0x41
	int iGuildUnion;			// +0x44
	int iGuildRival;			// +0x48
	char szGuildRivalName[9];	// +0x4C
	BYTE Count;					// +0x55
	BYTE btPad56[2];			// +0x56
};
static_assert(sizeof(SDHP_GUILDALL_COUNT) == 0x58, "SDHP_GUILDALL_COUNT size");

struct SDHP_GUILDALL
{
	char MemberID[11];			// +0x00
	BYTE btGuildStatus;			// +0x0B
	short pServer;				// +0x0C
};
static_assert(sizeof(SDHP_GUILDALL) == 0x0E, "SDHP_GUILDALL size");

// 42 GS -> ExDB (1400316B0)
struct SDHP_GUILDMASTER_LIST_REQ
{
	PBMSG_HEAD h;				// +0x00
	char GuildName[8];			// +0x03
};

// 37 GS <-> ExDB (140032360 / 1400323E0)
struct SDHP_GUILDSCOREUPDATE
{
	PBMSG_HEAD h;				// +0x00
	char GuildName[9];			// +0x03
	int Score;					// +0x0C
};
static_assert(sizeof(SDHP_GUILDSCOREUPDATE) == 0x10, "SDHP_GUILDSCOREUPDATE size");

// 38 GS <-> ExDB (140032470)
struct SDHP_GUILDNOTICE
{
	PBMSG_HEAD h;				// +0x00
	char GuildName[9];			// +0x03
	char szGuildNotice[60];		// +0x0C
};
static_assert(sizeof(SDHP_GUILDNOTICE) == 0x48, "SDHP_GUILDNOTICE size");

// 50 / 51 / 52 GS -> ExDB -> GS (forwarded as received)
struct EXSDHP_SERVERGROUP_CHATTING_RECV
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iNumber;				// +0x04 guild / union / gens number
	char szCharacterName[10];	// +0x08
	char szChattingMsg[90];		// +0x12
};

// 53 GS -> ExDB (140035800)
struct EXSDHP_SERVERGROUP_WHISPER_RECV
{
	PBMSG_HEAD h;				// +0x00
	char szName[10];			// +0x03
	char szTargetName[10];		// +0x0D
	char szMessage[62];			// +0x17
};
static_assert(sizeof(EXSDHP_SERVERGROUP_WHISPER_RECV) == 0x55, "EXSDHP_SERVERGROUP_WHISPER_RECV size");

// 53 ExDB -> GS
struct EXSDHP_SERVERGROUP_WHISPER_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iResult;				// +0x04 1 = target found
	char szName[10];			// +0x08
	char szTargetName[10];		// +0x12
	char szMessage[62];			// +0x1C
	BYTE btPad5A[2];			// +0x5A
};
static_assert(sizeof(EXSDHP_SERVERGROUP_WHISPER_RESULT) == 0x5C, "EXSDHP_SERVERGROUP_WHISPER_RESULT size");

// 54:01 GS -> ExDB (1400358F0)
struct PMSG_REQ_GUILD_PERIODBUFF_INSERT
{
	PBMSG_HEAD2 h;				// +0x00
	char szGuildName[9];		// +0x04
	BYTE btPad0D;				// +0x0D
	WORD wBuffIndex;			// +0x0E
	BYTE btEffectType1;			// +0x10
	BYTE btEffectType2;			// +0x11
	BYTE btPad12[2];			// +0x12
	DWORD dwDuration;			// +0x14
	__int64 lExpireDate;		// +0x18
};
static_assert(sizeof(PMSG_REQ_GUILD_PERIODBUFF_INSERT) == 0x20, "PMSG_REQ_GUILD_PERIODBUFF_INSERT size");

// 54:02 GS -> ExDB (140035930)
struct PMSG_REQ_GUILD_PERIODBUFF_DELETE
{
	PBMSG_HEAD2 h;				// +0x00
	char btGuildCnt;			// +0x04
	BYTE btPad05;				// +0x05
	WORD wBuffIndex[5];			// +0x06
};
static_assert(sizeof(PMSG_REQ_GUILD_PERIODBUFF_DELETE) == 0x10, "PMSG_REQ_GUILD_PERIODBUFF_DELETE size");

// E1 GS -> ExDB (140034810)
struct EXSDHP_GUILD_ASSIGN_STATUS_REQ
{
	PBMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x03
	WORD wUserIndex;			// +0x04
	BYTE btType;				// +0x06
	BYTE btGuildStatus;			// +0x07
	char szGuildName[9];		// +0x08
	char szTargetName[11];		// +0x11
};
static_assert(sizeof(EXSDHP_GUILD_ASSIGN_STATUS_REQ) == 0x1C, "EXSDHP_GUILD_ASSIGN_STATUS_REQ size");

// E1 ExDB -> GS
struct EXSDHP_GUILD_ASSIGN_STATUS_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x03
	WORD wUserIndex;			// +0x04
	BYTE btType;				// +0x06
	BYTE btResult;				// +0x07
	BYTE btGuildStatus;			// +0x08
	char szGuildName[9];		// +0x09
	char szTargetName[11];		// +0x12
	BYTE btPad1D;				// +0x1D
};
static_assert(sizeof(EXSDHP_GUILD_ASSIGN_STATUS_RESULT) == 0x1E, "EXSDHP_GUILD_ASSIGN_STATUS_RESULT size");

// E2 GS -> ExDB (140034940)
struct EXSDHP_GUILD_ASSIGN_TYPE_REQ
{
	PBMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x03
	WORD wUserIndex;			// +0x04
	BYTE btGuildType;			// +0x06
	char szGuildName[9];		// +0x07
};
static_assert(sizeof(EXSDHP_GUILD_ASSIGN_TYPE_REQ) == 0x10, "EXSDHP_GUILD_ASSIGN_TYPE_REQ size");

// E2 ExDB -> GS
struct EXSDHP_GUILD_ASSIGN_TYPE_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x03
	WORD wUserIndex;			// +0x04
	BYTE btGuildType;			// +0x06
	BYTE btResult;				// +0x07
	char szGuildName[9];		// +0x08
	BYTE btPad11;				// +0x11
};
static_assert(sizeof(EXSDHP_GUILD_ASSIGN_TYPE_RESULT) == 0x12, "EXSDHP_GUILD_ASSIGN_TYPE_RESULT size");

// E5 / E6 GS -> ExDB (140034A30 / 140034C60)
struct EXSDHP_RELATIONSHIP_REQ
{
	PBMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x03
	WORD wRequestUserIndex;		// +0x04
	WORD wTargetUserIndex;		// +0x06
	BYTE btRelationShipType;	// +0x08
	BYTE btPad09[3];			// +0x09
	int iRequestGuildNum;		// +0x0C
	int iTargetGuildNum;		// +0x10
};
static_assert(sizeof(EXSDHP_RELATIONSHIP_REQ) == 0x14, "EXSDHP_RELATIONSHIP_REQ size");

// E5 ExDB -> GS
struct EXSDHP_RELATIONSHIP_JOIN_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x03
	WORD wRequestUserIndex;		// +0x04
	WORD wTargetUserIndex;		// +0x06
	BYTE btResult;				// +0x08
	BYTE btRelationShipType;	// +0x09
	BYTE btPad0A[2];			// +0x0A
	int iRequestGuildNum;		// +0x0C
	int iTargetGuildNum;		// +0x10
	char szRequestGuildName[9];	// +0x14
	char szTargetGuildName[9];	// +0x1D
	BYTE btPad26[2];			// +0x26
};
static_assert(sizeof(EXSDHP_RELATIONSHIP_JOIN_RESULT) == 0x28, "EXSDHP_RELATIONSHIP_JOIN_RESULT size");

// E6 ExDB -> GS
struct EXSDHP_RELATIONSHIP_BREAKOFF_RESULT
{
	PBMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x03
	WORD wRequestUserIndex;		// +0x04
	WORD wTargetUserIndex;		// +0x06
	BYTE btResult;				// +0x08
	BYTE btRelationShipType;	// +0x09
	BYTE btPad0A[2];			// +0x0A
	int iRequestGuildNum;		// +0x0C
	int iTargetGuildNum;		// +0x10
};
static_assert(sizeof(EXSDHP_RELATIONSHIP_BREAKOFF_RESULT) == 0x14, "EXSDHP_RELATIONSHIP_BREAKOFF_RESULT size");

// E7 ExDB -> GS (1400351A0)
struct EXSDHP_UNION_RELATIONSHIP_LIST
{
	PWMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x04
	BYTE btRelationShipType;	// +0x05
	BYTE btRelationShipMemberCount;	// +0x06
	char szUnionMasterGuildName[9];	// +0x07
	int iUnionMasterGuildNumber;	// +0x10
	int iRelationShipMember[100];	// +0x14
};
static_assert(sizeof(EXSDHP_UNION_RELATIONSHIP_LIST) == 0x1A4, "EXSDHP_UNION_RELATIONSHIP_LIST size");

// E8 ExDB -> GS (1400350E0)
struct EXSDHP_NOTIFICATION_RELATIONSHIP
{
	PWMSG_HEAD h;				// +0x00
	BYTE btFlag;				// +0x04
	BYTE btUpdateFlag;			// +0x05
	BYTE btGuildListCount;		// +0x06
	BYTE btPad07;				// +0x07
	int iGuildList[100];		// +0x08
};
static_assert(sizeof(EXSDHP_NOTIFICATION_RELATIONSHIP) == 0x198, "EXSDHP_NOTIFICATION_RELATIONSHIP size");

// E9 GS -> ExDB (140034E20)
struct EXSDHP_UNION_LIST_REQ
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	WORD wRequestUserIndex;		// +0x04
	BYTE btPad06[2];			// +0x06
	int iUnionMasterGuildNumber;	// +0x08
};
static_assert(sizeof(EXSDHP_UNION_LIST_REQ) == 0x0C, "EXSDHP_UNION_LIST_REQ size");

// E9 ExDB -> GS, C2 header + count * EXSDHP_UNION_LIST
struct EXSDHP_UNION_LIST_COUNT
{
	PWMSG_HEAD h;				// +0x00
	BYTE btCount;				// +0x04
	BYTE btResult;				// +0x05
	WORD wRequestUserIndex;		// +0x06
	DWORD iTimeStamp;			// +0x08
	BYTE btPad0C[4];			// +0x0C
	BYTE btRivalMemberNum;		// +0x10
	BYTE btUnionMemberNum;		// +0x11
	BYTE btPad12[6];			// +0x12
};
static_assert(sizeof(EXSDHP_UNION_LIST_COUNT) == 0x18, "EXSDHP_UNION_LIST_COUNT size");

struct EXSDHP_UNION_LIST
{
	BYTE btMemberNum;			// +0x00
	BYTE Mark[32];				// +0x01
	char szGuildName[8];		// +0x21
};
static_assert(sizeof(EXSDHP_UNION_LIST) == 0x29, "EXSDHP_UNION_LIST size");

// EB:01 GS -> ExDB (140035460)
struct EXSDHP_KICKOUT_UNIONMEMBER_REQ
{
	PBMSG_HEAD2 h;				// +0x00
	WORD wRequestUserIndex;		// +0x04
	BYTE btRelationShipType;	// +0x06
	char szUnionMasterGuildName[8];	// +0x07
	char szUnionMemberGuildName[8];	// +0x0F
};
static_assert(sizeof(EXSDHP_KICKOUT_UNIONMEMBER_REQ) == 0x17, "EXSDHP_KICKOUT_UNIONMEMBER_REQ size");

// EB:01 ExDB -> GS
struct EXSDHP_KICKOUT_UNIONMEMBER_RESULT
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btFlag;				// +0x04
	BYTE btPad05;				// +0x05
	WORD wRequestUserIndex;		// +0x06
	BYTE btRelationShipType;	// +0x08
	BYTE btResult;				// +0x09
	char szUnionMasterGuildName[9];	// +0x0A
	char szUnionMemberGuildName[9];	// +0x13
};
static_assert(sizeof(EXSDHP_KICKOUT_UNIONMEMBER_RESULT) == 0x1C, "EXSDHP_KICKOUT_UNIONMEMBER_RESULT size");

// FA GS -> ExDB (14003BB70)
struct PMSG_REQ_GUILD_BUFF_INFO
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	short sUserIndex;			// +0x04
	BYTE btPad06[2];			// +0x06
	int iGuildNumber;			// +0x08
};
static_assert(sizeof(PMSG_REQ_GUILD_BUFF_INFO) == 0x0C, "PMSG_REQ_GUILD_BUFF_INFO size");

// FA ExDB -> GS
struct PMSG_ANS_GUILD_BUFF_INFO
{
	PBMSG_HEAD h;				// +0x00
	BYTE btResult;				// +0x03 1 = read, 0xFF = not found
	WORD wUserIndex;			// +0x04
	BYTE btPad06[2];			// +0x06
	int iGuildBuff;				// +0x08
};
static_assert(sizeof(PMSG_ANS_GUILD_BUFF_INFO) == 0x0C, "PMSG_ANS_GUILD_BUFF_INFO size");

// C3:00 / C3:01 GS -> ExDB -> GS of the same server group (14003BEA0 / 14003BFE0)
struct SDHP_SYSTEM_MESSAGE_MULTICAST
{
	PBMSG_HEAD2 h;				// +0x00
	WORD wServerGroup;			// +0x04
	BYTE btData[0x7E];			// +0x06
};
static_assert(sizeof(SDHP_SYSTEM_MESSAGE_MULTICAST) == 0x84, "SDHP_SYSTEM_MESSAGE_MULTICAST size");

// C3:10 GS -> ExDB -> GS of the server code (14003C120)
struct SDHP_SERVER_WHISPER
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btServerCode;			// +0x04
	BYTE btUnk05;				// +0x05
	char szName[11];			// +0x06
	char szTargetName[11];		// +0x11
	WORD wUnk1C;				// +0x1C
	BYTE btUnk1E;				// +0x1E
	char szMessage[62];			// +0x1F
};
static_assert(sizeof(SDHP_SERVER_WHISPER) == 0x5D, "SDHP_SERVER_WHISPER size");

// ---------------------------------------------------------------------------------------------------
// A3 guild matching

// A3:00 / A3:01 GS -> ExDB (140035A20 / 140035B30)
struct _stReqGuildMatchingList
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nPage;					// +0x08
	char szSearchWord[32];		// +0x0C (A3:01)
};

// A3:00 / A3:01 ExDB -> GS, C2 0x818 (DS dump 0x7D0 with 0xDB entries; the GameServer dump 1403DBD30 reads 0xE3 entries)
struct _stAnsGuildMatchingList
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int nUserIndex;				// +0x08
	int nPage;					// +0x0C
	int nTotalPage;				// +0x10
	int nListCount;				// +0x14
	int nResult;				// +0x18
	_stGuildMatchingList stGuildMatchingList[9];	// +0x1C
	BYTE btPad817;				// +0x817
};
static_assert(sizeof(_stAnsGuildMatchingList) == 0x818, "_stAnsGuildMatchingList size (GameServer EDSProtocol.h)");

// A3:02 GS -> ExDB (140035C90), C1 0xEC (GameServer dump GDReqRegGuildMatchingList 1403DC030)
struct _stReqGuildMatchingData
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	_stGuildMatchingList stGuildMatchingList;	// +0x08
	BYTE btPadEB;				// +0xEB
};
static_assert(sizeof(_stReqGuildMatchingData) == 0xEC, "_stReqGuildMatchingData size (GameServer EDSProtocol.h)");

// A3:02..A3:05 ExDB -> GS (result answers)
struct _stAnsGuildMatchingResult
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nResult;				// +0x08
};
static_assert(sizeof(_stAnsGuildMatchingResult) == 0x0C, "_stAnsGuildMatchingResult size");

// A3:03 GS -> ExDB (140036190)
struct _stReqDelGuildMatchingList
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nGuildNumber;			// +0x08
};

// A3:04 GS -> ExDB (140036320)
struct _stRegWaitGuildMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	_stGuildMatchingAllowListDB stAllowList;	// +0x08
};

// A3:05 GS -> ExDB (140036450)
struct _stReqDelWaitGuildMatchingList
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nType;					// +0x08
	char szName[11];			// +0x0C
};

// A3:05 ExDB -> GS
struct _stAnsDelWaitGuildMatchingList
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nType;					// +0x08
	int nResult;				// +0x0C
};
static_assert(sizeof(_stAnsDelWaitGuildMatchingList) == 0x10, "_stAnsDelWaitGuildMatchingList size");

// A3:06 GS -> ExDB (140036690)
struct _stReqAllowJoinGuildMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nAllowType;				// +0x08
	char szName[11];			// +0x0C
	char szGuildName[9];		// +0x17
};
static_assert(sizeof(_stReqAllowJoinGuildMatching) == 0x20, "_stReqAllowJoinGuildMatching size");

// A3:06 ExDB -> GS
struct _stAnsAllowJoinGuildMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nAllowType;				// +0x08
	char szMemberName[11];		// +0x0C
	char szGuildName[9];		// +0x17
	int nResult;				// +0x20
};
static_assert(sizeof(_stAnsAllowJoinGuildMatching) == 0x24, "_stAnsAllowJoinGuildMatching size");

// A3:07 GS -> ExDB (1400364E0)
struct _stReqWaitGuildMatchingList
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nGuildNumber;			// +0x08
};

// A3:07 ExDB -> GS, C2 0x654
struct _stAnsWaitGuildMatchingList
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int nUserIndex;				// +0x08
	int nListCount;				// +0x0C
	int nResult;				// +0x10
	_stGuildMatchingAllowList stAllowList[80];	// +0x14
};
static_assert(sizeof(_stAnsWaitGuildMatchingList) == 0x654, "_stAnsWaitGuildMatchingList size");

// A3:08 GS -> ExDB (1400365A0)
struct _stReqWaitStateListGuildMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	char szName[11];			// +0x08
};

// A3:08 ExDB -> GS
struct _stAnsWaitStateListGuildMatching
{
	PBMSG_HEAD2 h;				// +0x00
	char szGuildMasterName[11];	// +0x04
	char szGuildName[9];		// +0x0F
	int nUserIndex;				// +0x18
	int nResult;				// +0x1C
};
static_assert(sizeof(_stAnsWaitStateListGuildMatching) == 0x20, "_stAnsWaitStateListGuildMatching size");

// A3:09 / A3:10 ExDB -> GS (notifications)
struct _stAnsNotiGuildMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nResult;				// +0x08
};
static_assert(sizeof(_stAnsNotiGuildMatching) == 0x0C, "_stAnsNotiGuildMatching size");

// A3:11 ExDB -> GS (1400369B0)
struct _stAnsUseGuildMatchingGuild
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
};
static_assert(sizeof(_stAnsUseGuildMatchingGuild) == 0x08, "_stAnsUseGuildMatchingGuild size");

// ---------------------------------------------------------------------------------------------------
// A4 party matching

// A4:00 GS -> ExDB (140036BB0)
struct _stReqRegWantedPartyMember
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	char szPartyLeaderName[11];	// +0x08
	char szTitle[41];			// +0x13
	char szPassword[5];			// +0x3C
	BYTE btUnk41;				// +0x41
	WORD nMinLevel;				// +0x42
	WORD nMaxLevel;				// +0x44
	WORD nLeaderLevel;			// +0x46
	BYTE btUsePassWord;			// +0x48
	BYTE btCurrentPartyCnt;		// +0x49
	BYTE btAcceptType;			// +0x4A
	BYTE btGensType;			// +0x4B
	BYTE btEnergyElfRequire;	// +0x4C
	BYTE btLeaderClass;			// +0x4D
	BYTE btIsEnergyElfInParty;	// +0x4E
	BYTE btUnk4F;				// +0x4F
};
static_assert(sizeof(_stReqRegWantedPartyMember) == 0x50, "_stReqRegWantedPartyMember size");

// A4:00 / A4:20 ExDB -> GS
struct _stAnsPartyMatchingResult
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nResult;				// +0x08
};
static_assert(sizeof(_stAnsPartyMatchingResult) == 0x0C, "_stAnsPartyMatchingResult size");

// A4:01 GS -> ExDB (140037000)
struct _stReqGetPartyMatchingList
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nPage;					// +0x08
	int nType;					// +0x0C 0 all, 1 join able, 2 keyword
	int nLevel;					// +0x10
	BYTE btGensType;			// +0x14
	BYTE btEnergyElf;			// +0x15
	char szSearchWord[11];		// +0x16
	BYTE btPad21[3];			// +0x21
};
static_assert(sizeof(_stReqGetPartyMatchingList) == 0x24, "_stReqGetPartyMatchingList size");

// A4:01 ExDB -> GS, C2 0x300
struct _stAnsGetPartyMatchingList
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btUnk5[3];				// +0x05
	int nUserIndex;				// +0x08
	int nListCount;				// +0x0C
	int nPage;					// +0x10
	int nTotalPage;				// +0x14
	int nResult;				// +0x18
	_PARTY_INFO_LIST stPartyInfoList[6];	// +0x1C
	BYTE btUnk2FE[2];			// +0x2FE
};
static_assert(sizeof(_stAnsGetPartyMatchingList) == 0x300, "_stAnsGetPartyMatchingList size");

// A4:02 GS -> ExDB (140037220)
struct _stReqJoinMemberPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	char szMemberName[11];		// +0x04
	char szLeaderName[11];		// +0x0F
	char szPassword[5];			// +0x1A
	BYTE btUnk1F;				// +0x1F
	int nUserIndex;				// +0x20
	int nUserDBNumber;			// +0x24
	int nLevel;					// +0x28
	BYTE btRandomParty;			// +0x2C
	BYTE btGensType;			// +0x2D 100: any
	BYTE btClass;				// +0x2E
	BYTE btEnergyElf;			// +0x2F
	BYTE btMuHelperAssist;		// +0x30
	BYTE btJoinType;			// +0x31 1: MuHelper invitation
	BYTE btUnk32[2];			// +0x32
};
static_assert(sizeof(_stReqJoinMemberPartyMatching) == 0x34, "_stReqJoinMemberPartyMatching size");

// A4:02 ExDB -> GS
struct _stAnsJoinMemberPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nResult;				// +0x08
	BYTE btUsePassword;			// +0x0C
	BYTE btGensType;			// +0x0D
	char szLeaderName[11];		// +0x0E
	char szTitle[41];			// +0x19
	BYTE btUnk42[2];			// +0x42
};
static_assert(sizeof(_stAnsJoinMemberPartyMatching) == 0x44, "_stAnsJoinMemberPartyMatching size");

// A4:03 GS -> ExDB (1400378A0); A4:04 GS -> ExDB (1400379B0)
struct _stReqPartyMatchingName
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	char szName[11];			// +0x08
};

// A4:03 ExDB -> GS
struct _stAnsJoinMemberStateListPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nResult;				// +0x08
	BYTE btLeaderChannel;		// +0x0C
	char szLeaderName[11];		// +0x0D
	BYTE btUsePassword;			// +0x18
	BYTE btGensType;			// +0x19
	char szTitle[41];			// +0x1A
	BYTE btFlag;				// +0x43 1 when sent by A4:02 (join type 1)
};
static_assert(sizeof(_stAnsJoinMemberStateListPartyMatching) == 0x44, "_stAnsJoinMemberStateListPartyMatching size");

// A4:04 ExDB -> GS, C2 0xDC
struct _stAnsWaitListPartyMatching
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btUnk5[3];				// +0x05
	int nUserIndex;				// +0x08
	int nListCount;				// +0x0C
	int nResult;				// +0x10
	_PARTY_MEMBER_WAIT_LIST stList[10];	// +0x14
};
static_assert(sizeof(_stAnsWaitListPartyMatching) == 0xDC, "_stAnsWaitListPartyMatching size");

// A4:05 GS -> ExDB (1400383C0)
struct _stReqAddPartyMember
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04 leader
	int nMemberIndex;			// +0x08
	BYTE btType;				// +0x0C 1 accept, 2 refuse, 3 add
	BYTE btManualJoin;			// +0x0D
	BYTE btAlreadyParty;		// +0x0E
	char szLeaderName[11];		// +0x0F
	char szMemberName[11];		// +0x1A
	BYTE btUnk25[3];			// +0x25
	int nLeaderLevel;			// +0x28
	int nMemberLevel;			// +0x2C
	BYTE btLeaderClass;			// +0x30
	BYTE btMemberClass;			// +0x31
	BYTE btLeaderEnergyElf;		// +0x32
	BYTE btMemberEnergyElf;		// +0x33
	BYTE btMemberMuHelperAssist;	// +0x34
	BYTE btUnk35[3];			// +0x35
};
static_assert(sizeof(_stReqAddPartyMember) == 0x38, "_stReqAddPartyMember size");

// A4:05 ExDB -> GS
struct _stAnsAddPartyMember
{
	PBMSG_HEAD2 h;				// +0x00
	int nResult;				// +0x04
	int nUserIndex;				// +0x08
	int nMemberIndex;			// +0x0C
	BYTE btType;				// +0x10
	BYTE btSendType;			// +0x11
	BYTE btManualJoin;			// +0x12
	char szMemberName[11];		// +0x13
	BYTE btPad1E[2];			// +0x1E
};
static_assert(sizeof(_stAnsAddPartyMember) == 0x20, "_stAnsAddPartyMember size");

// A4:06 GS -> ExDB (140037AF0)
struct _stReqCancelPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btType;				// +0x04 0 = leader (party list), 1 = waiting member
	char szName[11];			// +0x05
	int nUserIndex;				// +0x10
};
static_assert(sizeof(_stReqCancelPartyMatching) == 0x14, "_stReqCancelPartyMatching size");

// A4:06 ExDB -> GS
struct _stAnsCancelPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btType;				// +0x04
	BYTE btPad05[3];			// +0x05
	int nUserIndex;				// +0x08
	int nResult;				// +0x0C
};
static_assert(sizeof(_stAnsCancelPartyMatching) == 0x10, "_stAnsCancelPartyMatching size");

// A4:07 GS -> ExDB (1400390B0)
struct _stReqDelPartyUserPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	char szTargetName[11];		// +0x04
	BYTE btPad0F;				// +0x0F
	int nUserIndex;				// +0x10
	BYTE btDelType;				// +0x14
	BYTE btPad15[3];			// +0x15
};
static_assert(sizeof(_stReqDelPartyUserPartyMatching) == 0x18, "_stReqDelPartyUserPartyMatching size");

// A4:07 ExDB -> GS
struct _stAnsDelPartyUserPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nTargetIndex;			// +0x08
	int nResult;				// +0x0C
	BYTE btType;				// +0x10
	BYTE btPad11[3];			// +0x11
};
static_assert(sizeof(_stAnsDelPartyUserPartyMatching) == 0x14, "_stAnsDelPartyUserPartyMatching size");

// A4:08 ExDB -> GS (join request notification to the leader)
struct _stAnsRequestJoinPartyMatchingNoti
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
};
static_assert(sizeof(_stAnsRequestJoinPartyMatchingNoti) == 0x08, "_stAnsRequestJoinPartyMatchingNoti size");

// A4:10 ExDB -> GS (140038BE0)
struct _stAnsAddRealPartyMember
{
	PBMSG_HEAD2 h;				// +0x00
	int nLeaderUserIndex;		// +0x04
	int nMemberUserIndex;		// +0x08
	BYTE btMuHelperAssist;		// +0x0C (left unset by the dump)
	BYTE btPad0D[3];			// +0x0D
};
static_assert(sizeof(_stAnsAddRealPartyMember) == 0x10, "_stAnsAddRealPartyMember size");

// A4:11 GS -> ExDB (140039740)
struct _stReqSendPartyMemberList
{
	PBMSG_HEAD2 h;				// +0x00
	char szLeaderName[11];		// +0x04
};

// A4:11 ExDB -> GS (140038C30)
struct _SEND_PARTYMEMBER_INFO
{
	int bUse;					// +0x00
	int bFlag;					// +0x04 on the server of the receiver
	char Name[11];				// +0x08
	BYTE btPad13;				// +0x13
	int nUserIndex;				// +0x14
	int nServerChannel;			// +0x18 server code + 1
	int nMuHelperAssist;		// +0x1C
};
static_assert(sizeof(_SEND_PARTYMEMBER_INFO) == 0x20, "_SEND_PARTYMEMBER_INFO size");

struct _stAnsSendPartyMemberList
{
	PBMSG_HEAD2 h;				// +0x00
	int nUserIndex;				// +0x04
	int nMemberCount;			// +0x08
	int nPartyMatchingIndex;	// +0x0C
	_SEND_PARTYMEMBER_INFO stList[5];	// +0x10
};
static_assert(sizeof(_stAnsSendPartyMemberList) == 0xB0, "_stAnsSendPartyMemberList size");

// A4:12 GS -> ExDB (140039560)
struct _stReqChattingPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nPartyIndex;			// +0x04
	char szChat[63];			// +0x08
	char szSendCharName[11];	// +0x47
};
static_assert(sizeof(_stReqChattingPartyMatching) == 0x52, "_stReqChattingPartyMatching size");

// A4:12 ExDB -> GS
struct _stAnsChattingPartyMatching
{
	PBMSG_HEAD2 h;				// +0x00
	int nRecvUserIndex;			// +0x04
	int nPartyIndex;			// +0x08
	char szChat[63];			// +0x0C
	char szSendCharName[11];	// +0x4B
	BYTE btPad56[2];			// +0x56
};
static_assert(sizeof(_stAnsChattingPartyMatching) == 0x58, "_stAnsChattingPartyMatching size");

// A4:13 GS -> ExDB (140039A20)
struct SDHP_REQ_PARTY_LEADER_CHANGE
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szLeaderName[11];		// +0x08
	char szNewLeaderName[11];	// +0x13
	BYTE btPad1E[2];			// +0x1E
};
static_assert(sizeof(SDHP_REQ_PARTY_LEADER_CHANGE) == 0x20, "SDHP_REQ_PARTY_LEADER_CHANGE size");

// A4:13 ExDB -> GS
struct SDHP_ANS_PARTY_LEADER_CHANGE
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	int iNewLeaderIndex;		// +0x08
	int iResult;				// +0x0C
	BYTE btFlag;				// +0x10 0 same channel, 1 / 2 other channel
	BYTE btPad11[3];			// +0x11
};
static_assert(sizeof(SDHP_ANS_PARTY_LEADER_CHANGE) == 0x14, "SDHP_ANS_PARTY_LEADER_CHANGE size");

// A4:14 ExDB -> GS (1400398E0)
struct SDHP_PARTY_MEMBER_REMOVED
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	BYTE btDelType;				// +0x08
	char szTargetName[11];		// +0x09
};
static_assert(sizeof(SDHP_PARTY_MEMBER_REMOVED) == 0x14, "SDHP_PARTY_MEMBER_REMOVED size");

// A4:15 GS -> ExDB (140039CA0)
struct SDHP_REQ_MUHELPER_PARTY_ASSIST
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[11];			// +0x04
	BYTE btAssist;				// +0x0F
};
static_assert(sizeof(SDHP_REQ_MUHELPER_PARTY_ASSIST) == 0x10, "SDHP_REQ_MUHELPER_PARTY_ASSIST size");

// A4:16 GS -> ExDB (140039D90)
struct SDHP_REQ_MUHELPER_PARTY_SETTINGS
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[11];			// +0x04
	BYTE btUnk0F;				// +0x0F
	int aIndex;					// +0x10
};
static_assert(sizeof(SDHP_REQ_MUHELPER_PARTY_SETTINGS) == 0x14, "SDHP_REQ_MUHELPER_PARTY_SETTINGS size");

// A4:16 ExDB -> GS
struct SDHP_ANS_MUHELPER_PARTY_SETTINGS
{
	PBMSG_HEAD2 h;				// +0x00
	int aIndex;					// +0x04
	int iResult;				// +0x08 1 = saved settings
	char szTitle[41];			// +0x0C
	char szPassword[5];			// +0x35
	WORD wMinLevel;				// +0x3A
	WORD wMaxLevel;				// +0x3C
	BYTE btUsePassword;			// +0x3E
	BYTE btAcceptType;			// +0x3F
	BYTE btEnergyElfRequire;	// +0x40
	BYTE btPad41[3];			// +0x41
};
static_assert(sizeof(SDHP_ANS_MUHELPER_PARTY_SETTINGS) == 0x44, "SDHP_ANS_MUHELPER_PARTY_SETTINGS size");

// A4:17 GS -> ExDB (140039E70)
struct SDHP_SAVE_MUHELPER_PARTY_SETTINGS
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[11];			// +0x04
	char szTitle[41];			// +0x0F
	char szPassword[5];			// +0x38
	BYTE btUnk3D;				// +0x3D
	WORD wMinLevel;				// +0x3E
	WORD wMaxLevel;				// +0x40
	BYTE btUsePassword;			// +0x42
	BYTE btAcceptType;			// +0x43
	BYTE btEnergyElfRequire;	// +0x44
	BYTE btUnk45;				// +0x45
};
static_assert(sizeof(SDHP_SAVE_MUHELPER_PARTY_SETTINGS) == 0x46, "SDHP_SAVE_MUHELPER_PARTY_SETTINGS size");

// A4:18 GS -> ExDB (14003A0C0)
struct SDHP_REQ_PARTY_MEMBER_MOVE
{
	PBMSG_HEAD2 h;				// +0x00
	int aIndex;					// +0x04
	char szName[11];			// +0x08
	BYTE btUnk13;				// +0x13
	int iSlot;					// +0x14 party slot, 16 = leader
	BYTE btX;					// +0x18
	BYTE btY;					// +0x19
	BYTE btUnk1A[2];			// +0x1A
};
static_assert(sizeof(SDHP_REQ_PARTY_MEMBER_MOVE) == 0x1C, "SDHP_REQ_PARTY_MEMBER_MOVE size");

// A4:18 ExDB -> GS
struct SDHP_ANS_PARTY_MEMBER_MOVE
{
	PBMSG_HEAD2 h;				// +0x00
	int aIndex;					// +0x04
	int iResult;				// +0x08 1 found
	int iSlot;					// +0x0C (request iSlot)
	BYTE btX;					// +0x10
	BYTE btY;					// +0x11
	char szName[11];			// +0x12
	BYTE btUnk1D[3];			// +0x1D
	int iServerCode;			// +0x20 -1 offline
};
static_assert(sizeof(SDHP_ANS_PARTY_MEMBER_MOVE) == 0x24, "SDHP_ANS_PARTY_MEMBER_MOVE size");

// A4:19 GS -> ExDB (14003A1F0)
struct SDHP_REQ_PARTY_SUMMON
{
	PBMSG_HEAD2 h;				// +0x00
	int aIndex;					// +0x04
	char szName[11];			// +0x08
	BYTE btUnk13;				// +0x13
	WORD wMapNumber;			// +0x14
	BYTE btX;					// +0x16
	BYTE btY;					// +0x17
};
static_assert(sizeof(SDHP_REQ_PARTY_SUMMON) == 0x18, "SDHP_REQ_PARTY_SUMMON size");

// A4:19 ExDB -> GS
struct SDHP_ANS_PARTY_SUMMON
{
	PBMSG_HEAD2 h;				// +0x00
	int aIndex;					// +0x04
	char szMemberName[11];		// +0x08
	char szLeaderName[11];		// +0x13
	BYTE btUnk1E[2];			// +0x1E
	int iServerCode;			// +0x20
	WORD wMapNumber;			// +0x24
	BYTE btX;					// +0x26
	BYTE btY;					// +0x27
};
static_assert(sizeof(SDHP_ANS_PARTY_SUMMON) == 0x28, "SDHP_ANS_PARTY_SUMMON size");

// A4:20 GS -> ExDB (14003A490)
struct SDHP_REQ_MUHELPER_PARTY_INVITE
{
	PBMSG_HEAD2 h;				// +0x00
	int aIndex;					// +0x04
	char szLeaderName[11];		// +0x08
	char szTargetName[11];		// +0x13
	BYTE btGensType;			// +0x1E
	BYTE btUnk1F;				// +0x1F
};
static_assert(sizeof(SDHP_REQ_MUHELPER_PARTY_INVITE) == 0x20, "SDHP_REQ_MUHELPER_PARTY_INVITE size");

// A4:21 ExDB -> GS (invitation to the target)
struct SDHP_MUHELPER_PARTY_INVITE
{
	PBMSG_HEAD2 h;				// +0x00
	int aIndex;					// +0x04
	char szLeaderName[11];		// +0x08
	char szTargetName[11];		// +0x13
	BYTE btGensType;			// +0x1E
	BYTE btUnk1F;				// +0x1F
};
static_assert(sizeof(SDHP_MUHELPER_PARTY_INVITE) == 0x20, "SDHP_MUHELPER_PARTY_INVITE size");

// A4:21 GS -> ExDB (14003A5D0)
struct SDHP_MUHELPER_PARTY_INVITE_RESULT
{
	PBMSG_HEAD2 h;				// +0x00
	char szLeaderName[11];		// +0x04
	BYTE btUnk0F;				// +0x0F
	int iResult;				// +0x10
};
static_assert(sizeof(SDHP_MUHELPER_PARTY_INVITE_RESULT) == 0x14, "SDHP_MUHELPER_PARTY_INVITE_RESULT size");

#pragma pack(pop)

// ---------------------------------------------------------------------------------------------------

class CExDBProtocol
{
public:
	CExDBProtocol();
	virtual ~CExDBProtocol();

	BOOL Init();								// 14002F700
	void Close();								// 14002F900
	void ProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);	// 14002F950

	// server helpers
	static BOOL IsGameServer(int aIndex);		// m_Index valid, Type ExDataServer, State SS_GUILD
	static BOOL SendToGameServer(int aIndex, LPBYTE lpMsg, int iSize);	// only if aIndex is a logged GameServer
	static void SendToAllGameServers(LPBYTE lpMsg, int iSize, int iExceptIndex);
	static int GetServerCode(int aIndex);		// ServerCode % 20
	static int GetServerChannel(int aIndex);	// ServerCode % 20, special servers by ServerKind: 1 0xC7, 2 0xC9, 3..5 0xC8
	int GetChatServer();						// 1400308D0
	void SendToChatServer(LPBYTE lpMsg, int iSize);	// 140030920

	// 00 / 02
	void ExDataServerLogin(int aIndex, SDHP_EXDB_SERVERINFO * aRecv);	// 140030980
	void GDCharCloseRecv(int aIndex, SDHP_USERCLOSE * aRecv);			// 140030BC0

	// guild
	void GDGuildCreateSend(int aIndex, SDHP_GUILDCREATE * aRecv);		// 140030D50
	void GDGuildMemberInfoRequest(int aIndex, SDHP_GUILDMEMBER_INFO_REQUEST * aRecv);	// 140031170
	void DGGuildMemberInfoSend(int aIndex, char * szName, int iServer);	// 1400311E0
	void DGGuildMasterListSend(char * szGuildName);					// 1400313E0 (head 42: 1400316B0)
	void GDGuildDestroyRecv(int aIndex, SDHP_GUILDDESTROY * aRecv);		// 140031980
	void GDGuildMemberAdd(int aIndex, SDHP_GUILDMEMBERADD * aRecv);		// 140031C50
	void GDGuildMemberAddWithoutUserIndex(int aIndex, SDHP_GUILDMEMBERADD * aRecv);	// 140031EC0
	void GDGuildMemberDel(int aIndex, SDHP_GUILDMEMBERDEL * aRecv);		// 140032180
	void GDGuildScoreUpdate(int aIndex, SDHP_GUILDSCOREUPDATE * aRecv);	// 140032360
	void DGGuildScoreUpdate(char * szGuildName, int iScore);			// 1400323E0
	void GDGuildNoticeSave(int aIndex, SDHP_GUILDNOTICE * aRecv);		// 140032470
	void GDGuildServerGroupChattingSend(int aIndex, EXSDHP_SERVERGROUP_CHATTING_RECV * aRecv);	// 140035670
	void GDUnionServerGroupChattingSend(int aIndex, EXSDHP_SERVERGROUP_CHATTING_RECV * aRecv);	// 140035700
	void GDGensServerGroupChattingSend(int aIndex, EXSDHP_SERVERGROUP_CHATTING_RECV * aRecv);	// 140035790
	void GDServerGroupWhisperSend(int aIndex, EXSDHP_SERVERGROUP_WHISPER_RECV * aRecv);	// 140035800
	void GDReqGuildPeriodBuffInsert(PMSG_REQ_GUILD_PERIODBUFF_INSERT * aRecv);	// 1400358F0
	void GDReqGuildPeriodBuffDelete(PMSG_REQ_GUILD_PERIODBUFF_DELETE * aRecv);	// 140035930
	void GDGuildReqAssignStatus(int aIndex, EXSDHP_GUILD_ASSIGN_STATUS_REQ * aRecv);	// 140034810
	void GDGuildReqAssignType(int aIndex, EXSDHP_GUILD_ASSIGN_TYPE_REQ * aRecv);		// 140034940
	void GDRelationShipReqJoin(int aIndex, EXSDHP_RELATIONSHIP_REQ * aRecv);	// 140034A30
	void GDRelationShipReqBreakOff(int aIndex, EXSDHP_RELATIONSHIP_REQ * aRecv);	// 140034C60
	void DGRelationShipBreakOffSend(int iRequestGuild, int iTargetGuild, int iType);	// 140035040
	void DGRelationShipNotificationSend(BYTE btUpdateFlag, int iCount, int * lpGuildList);	// 1400350E0
	void DGRelationShipListSend(GUILD_INFO_STRUCT * lpGuild, int iType, BYTE bSingle, int aIndex);	// 1400351A0
	void GDUnionListRecv(int aIndex, EXSDHP_UNION_LIST_REQ * aRecv);	// 140034E20
	void GDRelationShipReqKickOutUnionMember(int aIndex, EXSDHP_KICKOUT_UNIONMEMBER_REQ * aRecv);	// 140035460
	void GDReqGuildBuffInfo(int aIndex, PMSG_REQ_GUILD_BUFF_INFO * aRecv);	// 14003BB70
	void GDSystemMessageMulticast(int aIndex, SDHP_SYSTEM_MESSAGE_MULTICAST * aRecv);	// 14003BEA0 / 14003BFE0
	void GDServerWhisper(int aIndex, SDHP_SERVER_WHISPER * aRecv);		// 14003C120

	// friend / mail / chat (Fprotocol.cpp)
	void FriendListSend(int aIndex, FRIEND_MASTER * lpMaster);			// 140032560
	BOOL WaitFriendListSend(int iGuid, char * szName, WORD wNumber, int aIndex);	// 140032820
	void FriendLogin(int aIndex, FHP_FRIENDLIST_REQ * aRecv);			// 1400328F0
	void FriendStateSend(char * szName, char * szFriendName, BYTE btState, WORD wNumber, int aIndex);	// 140032D40
	void FriendLogout(char * szName, int iServerIndex);									// 140032DE0
	void FriendStateNotifyAll(FRIEND_MASTER * lpMaster);				// 140032EB0
	void FriendStateNotifyAll(FRIEND_MASTER * lpMaster, BYTE btState);	// 140032F70
	void FriendStateRecv(FHP_FRIEND_STATE_C * aRecv);					// 140033030
	void FriendAddRequest(int aIndex, FHP_FRIEND_ADD_REQ * aRecv);		// 1400330C0
	BYTE FriendAddAccept(char * szName, char * szFriendName, BYTE btServerCode, BYTE * lpServer, int aIndex);	// 140033380
	void WaitFriendAddRequest(int aIndex, FHP_WAITFRIEND_ADD_REQ * aRecv);	// 1400334E0
	void FriendDelRequest(int aIndex, FHP_FRIEND_ADD_REQ * aRecv);		// 1400336F0
	void FriendMemoSend(int aIndex, FHP_FRIEND_MEMO_SEND * aRecv);		// 140033880
	void FriendMemoListReq(int aIndex, FHP_FRIENDLIST_REQ * aRecv);		// 140033B80
	void FriendMemoListSend(int aIndex, WORD wNumber, WORD wMemoIndex, char * szSendName, char * szRecvName, char * szDate, char * szSubject, BYTE btRead);	// 140033C10
	void FriendMemoReadReq(int aIndex, FHP_FRIEND_MEMO_RECV_REQ * aRecv);	// 140033D00
	void FriendMemoDelReq(int aIndex, FHP_FRIEND_MEMO_RECV_REQ * aRecv);	// 140033E70
	void FriendChatRoomCreateReq(int aIndex, FHP_FRIEND_ADD_REQ * aRecv);	// 140033F60
	void FriendChatRoomInvitationReq(int aIndex, FHP_FRIEND_INVITATION_REQ * aRecv);	// 140034160
	void FCHChatRoomCreateReq(char * szName, short sNumber, char * szFriendName, WORD wFriendNumber, int aIndex, WORD wFriendServer);	// 140034330
	void FCHChatRoomCreateResult(FCHP_CHATROOM_CREATE_RESULT * aRecv);	// 1400345B0 (A0)
	void FCHChatRoomInvitationResult(FCHP_CHATROOM_INVITATION_RESULT * aRecv);	// 140034400 (A2)
	void FCHChatRoomInvitationReq(char * szName, WORD wRoomNumber, WORD wServer, WORD wNumber);	// 140034750

	// guild matching (A3)
	void GDReqGuildMatchingList(int aIndex, _stReqGuildMatchingList * aRecv);	// 140035A20
	void GDReqGuildMatchingListSearchWord(int aIndex, _stReqGuildMatchingList * aRecv);	// 140035B30
	void GDReqRegGuildMatchingList(int aIndex, _stReqGuildMatchingData * aRecv);	// 140035C90
	void GDReqDelMatchingList(int aIndex, _stReqDelGuildMatchingList * aRecv);	// 140036190
	void GDReqJoinGuildMatchingList(int aIndex, _stRegWaitGuildMatching * aRecv);	// 140036320
	void GDReqCancelJoinGuildMatching(int aIndex, _stReqDelWaitGuildMatchingList * aRecv);	// 140036450
	void GDReqAllowJoinGuildMatching(int aIndex, _stReqAllowJoinGuildMatching * aRecv);	// 140036690
	void GDReqWaitGuildMatchingList(int aIndex, _stReqWaitGuildMatchingList * aRecv);	// 1400364E0
	void GDReqGetWaitStateListGuildMatching(int aIndex, _stReqWaitStateListGuildMatching * aRecv);	// 1400365A0
	void GuildMatchingSendAcceptAndRejectInfo(char * szUserName, int nUserIndex, int nServerIndex);	// 140036920
	void SendGuildMatchingRegisteredNoti(int nGuildNumber);			// 1400369B0 (A3:11)
	void SendGuildMatchingApplicantNoti(int nGuildNumber);			// 140036AA0 (A3:10)

	// party matching (A4)
	void GDReqRegWantedPartyMember(int aIndex, _stReqRegWantedPartyMember * aRecv);	// 140036BB0
	void GDReqGetPartyMatchingList(int aIndex, _stReqGetPartyMatchingList * aRecv);	// 140037000
	void GDReqJoinMemberPartyMatching(int aIndex, _stReqJoinMemberPartyMatching * aRecv);	// 140037220
	void GDReqJoinMemberStateList(int aIndex, _stReqPartyMatchingName * aRecv);	// 1400378A0
	void GDReqWaitListPartyMatching(int aIndex, _stReqPartyMatchingName * aRecv);	// 1400379B0
	void GDReqCancelPartyMatching(int aIndex, _stReqCancelPartyMatching * aRecv);	// 140037AF0
	void AutoAddPartyMember(char * szLeaderName, char * szMemberName, int iUserIndex, int aIndex, int iLevel, BYTE btClass, BYTE btEnergyElf, BYTE btMuHelperAssist);	// 140038020
	void GDReqAcceptMemberJoin(int aIndex, _stReqAddPartyMember * aRecv);	// 1400383C0
	void DGAnsAddRealPartyMember(int iLeaderUserIndex, int iMemberUserIndex, int aIndex);	// 140038BE0 (A4:10)
	void SendPartyMemberList(char * szLeaderName, BOOL bEmpty);		// 140038C30 (A4:11)
	void SendEmptyPartyMemberList(char * szName);					// 140038F00
	void GDReqDeletePartyUser(int aIndex, _stReqDelPartyUserPartyMatching * aRecv);	// 1400390B0
	void EnsureFriendMaster(int iUserIndex, char * szName, int aIndex);	// 140039490
	void GDReqChattingPartyMatching(_stReqChattingPartyMatching * aRecv);	// 140039560
	void GDReqSendPartyMemberList(_stReqSendPartyMemberList * aRecv);	// 140039740
	void NotifyPartyWaitListCancel(char * szLeaderName);			// 140039780
	void SendPartyMemberRemoved(char * szLeaderName, char * szTargetName, BYTE btDelType);	// 1400398E0 (A4:14)
	void GDReqPartyLeaderChange(int aIndex, SDHP_REQ_PARTY_LEADER_CHANGE * aRecv);	// 140039A20
	void GDReqMuHelperPartyAssist(SDHP_REQ_MUHELPER_PARTY_ASSIST * aRecv);	// 140039CA0
	void GDReqMuHelperPartySettings(int aIndex, SDHP_REQ_MUHELPER_PARTY_SETTINGS * aRecv);	// 140039D90
	void GDSaveMuHelperPartySettings(SDHP_SAVE_MUHELPER_PARTY_SETTINGS * aRecv);	// 140039E70
	void GDReqPartyMemberMove(int aIndex, SDHP_REQ_PARTY_MEMBER_MOVE * aRecv);	// 14003A0C0
	void GDReqPartySummon(SDHP_REQ_PARTY_SUMMON * aRecv);			// 14003A1F0
	void GDReqMuHelperPartyInvite(int aIndex, SDHP_REQ_MUHELPER_PARTY_INVITE * aRecv);	// 14003A490
	void GDMuHelperPartyInviteResult(SDHP_MUHELPER_PARTY_INVITE_RESULT * aRecv);	// 14003A5D0

private:
	void FriendQueueThread();					// 1400305B0
	void MailQueueThread();						// 1400307A0

public:
	CQueue m_FriendQueue;						// +0x08 heads 02, 60, 62..65
	CQueue m_MailQueue;							// +0x58 heads 70..73
	CRITICAL_SECTION m_RelationShipLock;		// +0xA8
	std::thread * m_pFriendThread;				// +0xD8
	std::thread * m_pMailThread;				// +0xE0
	bool m_bFriendThreadStop;					// +0xE8
	bool m_bMailThreadStop;						// +0xE9
	int m_iFriendMax;							// +0xEC 50

	// Local recursive ownership lock for EX dispatch, Friend/Mail workers,
	// PartyMatching timer and Down. Hold across cache lookup, use and sends;
	// registry/I/O code never waits for this lock while retaining its locks.
	base::Mutex m_UserDataLock;
};

extern CExDBProtocol m_EXDSProtocol;	// 1402686A0

#endif
