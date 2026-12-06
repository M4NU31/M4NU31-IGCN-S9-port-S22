//////////////////////////////////////////////////////////////////////
// Fprotocol.h
// S22: friend / mail / chat room packets of the ExDataServer (heads 60..66, 70..74 GameServer <-> ExDB,
// A0..A2 ChatServer <-> ExDB). The handlers are members of CExDBProtocol (Fprotocol.cpp).
// Layouts from the dump handlers 140032560..1400347FA.
#ifndef FPROTOCOL_H
#define FPROTOCOL_H

#pragma once

#include "prodef.h"

#pragma pack(push, 1)

// 60 GS -> ExDB (friend login, queued: 1400328F0); 71 GS -> ExDB (mail list, queued: 140033B80)
struct FHP_FRIENDLIST_REQ
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
};
static_assert(sizeof(FHP_FRIENDLIST_REQ) == 0x10, "FHP_FRIENDLIST_REQ size");

// 60 ExDB -> GS (140032560): C2 header + count * FHP_FRIENDLIST
struct FHP_FRIENDLIST_COUNT
{
	PWMSG_HEAD h;			// +0x00
	short Number;			// +0x04
	char Name[10];			// +0x06
	BYTE Count;				// +0x10
	BYTE MailCount;			// +0x11
	BYTE Server;			// +0x12 server code of the user (0xC7 / 0xC8 / 0xC9 special servers)
	BYTE btUnk13;			// +0x13
};
static_assert(sizeof(FHP_FRIENDLIST_COUNT) == 0x14, "FHP_FRIENDLIST_COUNT size");

struct FHP_FRIENDLIST
{
	char Name[10];			// +0x00
	BYTE Server;			// +0x0A
};
static_assert(sizeof(FHP_FRIENDLIST) == 0x0B, "FHP_FRIENDLIST size");

// 61 ExDB -> GS (140032820)
struct FHP_WAITFRIENDLIST_COUNT
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	char FriendName[10];	// +0x10
};
static_assert(sizeof(FHP_WAITFRIENDLIST_COUNT) == 0x1A, "FHP_WAITFRIENDLIST_COUNT size");

// 62 GS -> ExDB (queued: 140033030)
struct FHP_FRIEND_STATE_C
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	BYTE State;				// +0x10 1 = online, 2 = chat veto, other = offline
};
static_assert(sizeof(FHP_FRIEND_STATE_C) == 0x11, "FHP_FRIEND_STATE_C size");

// 62 ExDB -> GS (140032D40)
struct FHP_FRIEND_STATE
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	char FriendName[10];	// +0x10
	BYTE State;				// +0x1A
	BYTE btPad1B;			// +0x1B
};
static_assert(sizeof(FHP_FRIEND_STATE) == 0x1C, "FHP_FRIEND_STATE size");

// 63 / 65 GS -> ExDB (queued: 1400330C0 / 1400336F0); 66 GS -> ExDB (140033F60)
struct FHP_FRIEND_ADD_REQ
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	char FriendName[10];	// +0x10
};
static_assert(sizeof(FHP_FRIEND_ADD_REQ) == 0x1A, "FHP_FRIEND_ADD_REQ size");

// 63 / 64 / 65 ExDB -> GS
struct FHP_FRIEND_ADD_RESULT
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	BYTE Result;			// +0x06
	char Name[10];			// +0x07
	char FriendName[10];	// +0x11
	BYTE Server;			// +0x1B
};
static_assert(sizeof(FHP_FRIEND_ADD_RESULT) == 0x1C, "FHP_FRIEND_ADD_RESULT size");

// 64 GS -> ExDB (queued: 1400334E0)
struct FHP_WAITFRIEND_ADD_REQ
{
	PBMSG_HEAD h;			// +0x00
	BYTE Result;			// +0x03 0 = reject
	short Number;			// +0x04
	char Name[10];			// +0x06
	char FriendName[10];	// +0x10
};
static_assert(sizeof(FHP_WAITFRIEND_ADD_REQ) == 0x1A, "FHP_WAITFRIEND_ADD_REQ size");

// 70 GS -> ExDB (queued: 140033880), C2
struct FHP_FRIEND_MEMO_SEND
{
	PWMSG_HEAD h;			// +0x00
	short Number;			// +0x04
	BYTE btPad06[2];		// +0x06
	DWORD WindowGuid;		// +0x08
	char Name[10];			// +0x0C
	char ToName[10];		// +0x16
	char Subject[32];		// +0x20
	BYTE Dir;				// +0x40
	BYTE Action;			// +0x41
	short MemoSize;			// +0x42
	BYTE Photo[20];			// +0x44
	char Memo[1000];		// +0x58
};
static_assert(sizeof(FHP_FRIEND_MEMO_SEND) == 0x440, "FHP_FRIEND_MEMO_SEND size");

// 70 ExDB -> GS
struct FHP_FRIEND_MEMO_SEND_RESULT
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	BYTE Result;			// +0x10
	BYTE btPad11[3];		// +0x11
	DWORD WindowGuid;		// +0x14
};
static_assert(sizeof(FHP_FRIEND_MEMO_SEND_RESULT) == 0x18, "FHP_FRIEND_MEMO_SEND_RESULT size");

// 71 ExDB -> GS (140033C10), C2
struct FHP_FRIEND_MEMO_LIST
{
	PWMSG_HEAD h;			// +0x00
	WORD Number;			// +0x04
	WORD MemoIndex;			// +0x06
	char SendName[10];		// +0x08
	char RecvName[10];		// +0x12
	char Date[30];			// +0x1C
	char Subject[32];		// +0x3A
	BYTE read;				// +0x5A
	BYTE btPad5B;			// +0x5B
};
static_assert(sizeof(FHP_FRIEND_MEMO_LIST) == 0x5C, "FHP_FRIEND_MEMO_LIST size");

// 72 / 73 GS -> ExDB (queued: 140033D00 / 140033E70)
struct FHP_FRIEND_MEMO_RECV_REQ
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	WORD MemoIndex;			// +0x06
	char Name[10];			// +0x08
};
static_assert(sizeof(FHP_FRIEND_MEMO_RECV_REQ) == 0x12, "FHP_FRIEND_MEMO_RECV_REQ size");

// 72 ExDB -> GS (140033D00), C2, size = MemoSize + 0x2A
struct FHP_FRIEND_MEMO_RECV
{
	PWMSG_HEAD h;			// +0x00
	short Number;			// +0x04
	char Name[10];			// +0x06
	WORD MemoIndex;			// +0x10
	short MemoSize;			// +0x12
	BYTE Photo[20];			// +0x14
	BYTE Dir;				// +0x28
	BYTE Action;			// +0x29
	char Memo[1000];		// +0x2A
};
static_assert(sizeof(FHP_FRIEND_MEMO_RECV) == 0x412, "FHP_FRIEND_MEMO_RECV size");

// 73 ExDB -> GS
struct FHP_FRIEND_MEMO_DEL_RESULT
{
	PBMSG_HEAD h;			// +0x00
	BYTE Result;			// +0x03
	WORD MemoIndex;			// +0x04
	short Number;			// +0x06
	char Name[10];			// +0x08
};
static_assert(sizeof(FHP_FRIEND_MEMO_DEL_RESULT) == 0x12, "FHP_FRIEND_MEMO_DEL_RESULT size");

// 66 ExDB -> GS (1400345B0 / 140034400)
struct FHP_FRIEND_CHATROOM_CREATE_RESULT
{
	PBMSG_HEAD h;			// +0x00
	BYTE Result;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	char FriendName[10];	// +0x10
	char ServerIp[16];		// +0x1A
	WORD Port;				// +0x2A
	WORD RoomNumber;		// +0x2C
	BYTE btPad2E[2];		// +0x2E
	DWORD Ticket;			// +0x30
	BYTE Type;				// +0x34
	BYTE btPad35[3];		// +0x35
};
static_assert(sizeof(FHP_FRIEND_CHATROOM_CREATE_RESULT) == 0x38, "FHP_FRIEND_CHATROOM_CREATE_RESULT size");

// A0 ExDB -> ChatServer (140034330)
struct FCHP_CHATROOM_CREATE_REQ
{
	PBMSG_HEAD h;			// +0x00
	char Name[10];			// +0x03
	char FriendName[10];	// +0x0D
	BYTE btPad17;			// +0x17
	short Number;			// +0x18
	short ServerId;			// +0x1A
	short FriendNumber;		// +0x1C
	short FriendServerId;	// +0x1E
};
static_assert(sizeof(FCHP_CHATROOM_CREATE_REQ) == 0x20, "FCHP_CHATROOM_CREATE_REQ size");

// A0 ChatServer -> ExDB (1400345B0)
struct FCHP_CHATROOM_CREATE_RESULT
{
	PBMSG_HEAD h;			// +0x00
	BYTE Result;			// +0x03
	WORD RoomNumber;		// +0x04
	char Name[10];			// +0x06
	char FriendName[10];	// +0x10
	short Number;			// +0x1A
	short ServerId;			// +0x1C
	BYTE btPad1E[2];		// +0x1E
	DWORD Ticket;			// +0x20
	DWORD Trash;			// +0x24
	BYTE Type;				// +0x28
	BYTE btPad29[3];		// +0x29
};
static_assert(sizeof(FCHP_CHATROOM_CREATE_RESULT) == 0x2C, "FCHP_CHATROOM_CREATE_RESULT size");

// A1 ExDB -> ChatServer (140034750)
struct FCHP_CHATROOM_INVITATION_REQ
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	WORD RoomNumber;		// +0x04
	char Name[10];			// +0x06
	short Number;			// +0x10
	short ServerId;			// +0x12
	BYTE Type;				// +0x14
	BYTE btPad15;			// +0x15
};
static_assert(sizeof(FCHP_CHATROOM_INVITATION_REQ) == 0x16, "FCHP_CHATROOM_INVITATION_REQ size");

// A2 ChatServer -> ExDB (140034400)
struct FCHP_CHATROOM_INVITATION_RESULT
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	WORD RoomNumber;		// +0x04
	char Name[10];			// +0x06
	DWORD Ticket;			// +0x10
};
static_assert(sizeof(FCHP_CHATROOM_INVITATION_RESULT) == 0x14, "FCHP_CHATROOM_INVITATION_RESULT size");

// 74 GS -> ExDB (140034160)
struct FHP_FRIEND_INVITATION_REQ
{
	PBMSG_HEAD h;			// +0x00
	BYTE btPad03;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	char FriendName[10];	// +0x10
	WORD RoomNumber;		// +0x1A
	DWORD WindowGuid;		// +0x1C
};
static_assert(sizeof(FHP_FRIEND_INVITATION_REQ) == 0x20, "FHP_FRIEND_INVITATION_REQ size");

// 74 ExDB -> GS
struct FHP_FRIEND_INVITATION_RET
{
	PBMSG_HEAD h;			// +0x00
	BYTE Result;			// +0x03
	short Number;			// +0x04
	char Name[10];			// +0x06
	DWORD WindowGuid;		// +0x10
};
static_assert(sizeof(FHP_FRIEND_INVITATION_RET) == 0x14, "FHP_FRIEND_INVITATION_RET size");

#pragma pack(pop)

#endif
