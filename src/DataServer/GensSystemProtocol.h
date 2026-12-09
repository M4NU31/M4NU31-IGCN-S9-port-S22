//////////////////////////////////////////////////////////////////////
// GensSystemProtocol.h
// S22: packets of the Gens system between the GameServer and the ExDataServer (head F8).
// Layouts from the ExDataServer dump (handlers 140046D70..140047D99). 9.5 client side packets removed.
#ifndef GENSSYSTEMPROTOCOL_H
#define GENSSYSTEMPROTOCOL_H

#pragma once

#include "prodef.h"

enum INFLUENCE_TYPE
{
	LEAVED_INFLUENCE = -1,
	NONE_INFLUENCE = 0,
	DUPRIAN_INFLUENCE = 1,
	VANERT_INFLUENCE = 2,
};

#pragma pack(push, 1)

// F8:01 GS -> ExDB, gens info of a character (140046D70); also F8:09 / F8:0F
struct _tagPMSG_REQ_ABUSING_INFO
{
	PBMSG_HEAD2 h;			// +0x00
	char Name[11];			// +0x04
	BYTE bIndexH;			// +0x0F
	BYTE bIndexL;			// +0x10
};
static_assert(sizeof(_tagPMSG_REQ_ABUSING_INFO) == 0x11, "_tagPMSG_REQ_ABUSING_INFO size");

// F8:02 ExDB -> GS (140046D70)
struct _tagPMSG_ANS_GENS_INFO_EXDB
{
	PBMSG_HEAD2 h;			// +0x00 C1 F8:02
	BYTE bInfluence;		// +0x04
	BYTE btPad05[3];		// +0x05
	int iContributePoint;	// +0x08
	BYTE bIndexH;			// +0x0C
	BYTE bIndexL;			// +0x0D
	BYTE bResult;			// +0x0E 1 = not registered
	BYTE btPad0F;			// +0x0F
	int iGensRanking;		// +0x10
	int iGensClass;			// +0x14
	int iUnk18;				// +0x18
};
static_assert(sizeof(_tagPMSG_ANS_GENS_INFO_EXDB) == 0x1C, "_tagPMSG_ANS_GENS_INFO_EXDB size");

// F8:03 GS -> ExDB (1400470C0)
struct _tagPMSG_REQ_REG_GENS_MEMBER_EXDB
{
	PBMSG_HEAD2 h;			// +0x00
	char AccountID[11];		// +0x04
	char Name[11];			// +0x0F
	BYTE bInfluence;		// +0x1A
	BYTE btPad1B;			// +0x1B
	WORD wNumberH;			// +0x1C
	WORD wNumberL;			// +0x1E
	BYTE bIndexH;			// +0x20
	BYTE bIndexL;			// +0x21
};
static_assert(sizeof(_tagPMSG_REQ_REG_GENS_MEMBER_EXDB) == 0x22, "_tagPMSG_REQ_REG_GENS_MEMBER_EXDB size");

// F8:04 ExDB -> GS (1400470C0)
struct _tagPMSG_ANS_REG_GENS_MEMBER_EXDB
{
	PBMSG_HEAD2 h;			// +0x00 C1 F8:04
	BYTE bResult;			// +0x04
	BYTE bInfluence;		// +0x05
	BYTE bIndexH;			// +0x06
	BYTE bIndexL;			// +0x07
};
static_assert(sizeof(_tagPMSG_ANS_REG_GENS_MEMBER_EXDB) == 0x08, "_tagPMSG_ANS_REG_GENS_MEMBER_EXDB size");

// F8:05 GS -> ExDB (1400473B0)
struct _tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB
{
	PBMSG_HEAD2 h;			// +0x00
	char Name[11];			// +0x04
	BYTE btPad0F;			// +0x0F
	WORD wNumberH;			// +0x10
	WORD wNumberL;			// +0x12
	BYTE bIndexH;			// +0x14
	BYTE bIndexL;			// +0x15
};
static_assert(sizeof(_tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB) == 0x16, "_tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB size");

// F8:06 ExDB -> GS (1400473B0)
struct _tagPMSG_ANS_SECEDE_GENS_MEMBER_EXDB
{
	PBMSG_HEAD2 h;			// +0x00 C1 F8:06
	BYTE bResult;			// +0x04
	BYTE bIndexH;			// +0x05
	BYTE bIndexL;			// +0x06
};
static_assert(sizeof(_tagPMSG_ANS_SECEDE_GENS_MEMBER_EXDB) == 0x07, "_tagPMSG_ANS_SECEDE_GENS_MEMBER_EXDB size");

// F8:07 GS -> ExDB (1400476C0); S22: the class is at +0x18 (9.5: +0x14)
struct _tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB
{
	PBMSG_HEAD2 h;			// +0x00
	char Name[11];			// +0x04
	BYTE btPad0F;			// +0x0F
	int iContributePoint;	// +0x10
	int iUnk14;				// +0x14
	int iGensClass;			// +0x18
};
static_assert(sizeof(_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB) == 0x1C, "_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB size");

// abusing kill entry (F8:08 / F8:0A), 16 bytes
struct GENS_ABUSING_KILL_INFO
{
	BYTE bUse;				// +0x00
	char KillName[11];		// +0x01
	int KillCount;			// +0x0C
};
static_assert(sizeof(GENS_ABUSING_KILL_INFO) == 0x10, "GENS_ABUSING_KILL_INFO size");

// F8:08 GS -> ExDB (1400477A0)
struct _tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB
{
	PBMSG_HEAD2 h;			// +0x00
	char AccountID[11];		// +0x04
	char Name[11];			// +0x0F
	BYTE btPad1A[2];		// +0x1A
	int iKillUserCount;		// +0x1C
	GENS_ABUSING_KILL_INFO KillInfo[10];	// +0x20
};
static_assert(sizeof(_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB) == 0xC0, "_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB size");

// F8:0A ExDB -> GS (140047890)
struct _tagPMSG_ANS_ABUSING_INFO
{
	PBMSG_HEAD2 h;			// +0x00 C1 F8:0A
	char Name[11];			// +0x04
	BYTE bIndexH;			// +0x0F
	BYTE bIndexL;			// +0x10
	BYTE btPad11[3];		// +0x11
	int iKillUserCount;		// +0x14
	GENS_ABUSING_KILL_INFO KillInfo[10];	// +0x18
};
static_assert(sizeof(_tagPMSG_ANS_ABUSING_INFO) == 0xB8, "_tagPMSG_ANS_ABUSING_INFO size");

// F8:0C GS -> ExDB (140047A60)
struct _tagPMSG_REQ_GENS_REWARD_CHECK_EXDB
{
	PBMSG_HEAD2 h;			// +0x00
	char Name[11];			// +0x04
	BYTE btPad0F;			// +0x0F
	int iInfluence;			// +0x10
	BYTE bIndexH;			// +0x14
	BYTE bIndexL;			// +0x15
};
static_assert(sizeof(_tagPMSG_REQ_GENS_REWARD_CHECK_EXDB) == 0x16, "_tagPMSG_REQ_GENS_REWARD_CHECK_EXDB size");

// F8:0D ExDB -> GS (140047A60)
struct _tagPMSG_ANS_GENS_REWARD_EXDB
{
	PBMSG_HEAD2 h;			// +0x00 C1 F8:0D
	BYTE bResult;			// +0x04
	BYTE btPad05[3];		// +0x05
	int iGensClass;			// +0x08
	BYTE bIndexH;			// +0x0C
	BYTE bIndexL;			// +0x0D
	BYTE btPad0E[2];		// +0x0E
};
static_assert(sizeof(_tagPMSG_ANS_GENS_REWARD_EXDB) == 0x10, "_tagPMSG_ANS_GENS_REWARD_EXDB size");

// F8:0E GS -> ExDB (140047BC0)
struct _tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB
{
	PBMSG_HEAD2 h;			// +0x00
	char Name[11];			// +0x04
};

// F8:0F GS -> ExDB (140047C30): _tagPMSG_REQ_ABUSING_INFO layout
typedef _tagPMSG_REQ_ABUSING_INFO _tagPMSG_REQ_GENS_MEMBER_COUNT;

// F8:10 ExDB -> GS (140047C30)
struct _tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB
{
	PBMSG_HEAD2 h;			// +0x00 C1 F8:10
	int iDuprianMemberCount;	// +0x04
	int iVanertMemberCount;	// +0x08
	BYTE bIndexH;			// +0x0C
	BYTE bIndexL;			// +0x0D
	BYTE btPad0E[2];		// +0x0E
};
static_assert(sizeof(_tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB) == 0x10, "_tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB size");

// F8:13 GS -> ExDB (140047CE0)
struct _tagPMSG_REQ_GENS_REWARD_DAY
{
	PBMSG_HEAD2 h;			// +0x00
	BYTE bIndexH;			// +0x04
	BYTE bIndexL;			// +0x05
	char Name[11];		// +0x06 the character, to check its reward
};

// F8:14 ExDB -> GS (140047CE0)
struct _tagPMSG_ANS_GENS_REWARD_DAY_CHECK_EXDB
{
	PBMSG_HEAD2 h;			// +0x00 C1 F8:14
	BYTE bIndexH;			// +0x04
	BYTE bIndexL;			// +0x05
	BYTE btPad06[2];		// +0x06
	int iRewardDay;			// +0x08
};
static_assert(sizeof(_tagPMSG_ANS_GENS_REWARD_DAY_CHECK_EXDB) == 0x0C, "_tagPMSG_ANS_GENS_REWARD_DAY_CHECK_EXDB size");

#pragma pack(pop)

#endif
