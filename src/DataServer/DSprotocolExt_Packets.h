//////////////////////////////////////////////////////////////////////
// DSprotocolExt_Packets.h
// S22: packets of the DataServer heads that are new in S22 (module DSprotocolExt).
// Layouts taken from the handlers of the dump (DataServer dispatcher 1400118E0); the offset of every field
// is the one the dump reads / writes. Only included by the DSprotocolExt*.cpp files.
#ifndef DSPROTOCOLEXT_PACKETS_H
#define DSPROTOCOLEXT_PACKETS_H

#pragma once

#include <stddef.h>

#pragma pack(push, 1)

// ---------------------------------------------------------------------------------------------
// 0x13 MuItems (no subcode, operation at +4). GS -> DS. Handler 140025830.
struct SDHP_REQ_MUITEMS_SAVE
{
	PBMSG_HEAD h;				// +0x00 C1:13
	BYTE btPad03;				// +0x03
	BYTE btType;				// +0x04 0 insert, 1 update, 2 delete
	BYTE btRealm;				// +0x05
	BYTE btStorage;				// +0x06
	BYTE btPad07;				// +0x07
	int iCharacterID;			// +0x08
	BYTE btPad0C[4];			// +0x0C
	int iAccountID;				// +0x10
	BYTE btPad14[4];			// +0x14
	INT64 i64Serial;			// +0x18 (<= 0 on insert: g_ItemSerial.GenerateSerial())
	WORD wPos;					// +0x20
	WORD wItemCode;				// +0x22
	BYTE btLevel;				// +0x24
	BYTE btDur;					// +0x25
	BYTE btSkill;				// +0x26
	BYTE btLuck;				// +0x27
	BYTE btLifeOpt;				// +0x28
	BYTE btSetOpt;				// +0x29
	BYTE btExcOpt;				// +0x2A
	BYTE btSocketBonus;			// +0x2B
	char szSocketOpt[20];		// +0x2C
	BYTE btHarmonyOpt;			// +0x40
	BYTE btOpt380;				// +0x41
	BYTE btPeriodOpt;			// +0x42
	BYTE btPad43[5];			// +0x43
};
static_assert(sizeof(SDHP_REQ_MUITEMS_SAVE) == 0x48, "SDHP_REQ_MUITEMS_SAVE size");
static_assert(offsetof(SDHP_REQ_MUITEMS_SAVE, szSocketOpt) == 0x2C, "SDHP_REQ_MUITEMS_SAVE socket");

// ---------------------------------------------------------------------------------------------
// 0x14 class quest monster kill
struct CLASSQUEST_MONSTERKILL
{
	short wMonsterIndex;		// +0x00
	short wKillCount;			// +0x02
};

struct SDHP_REQ_CLASSQUEST_MONSTERKILL_LOAD	// C1:14:00 GS -> DS (14001D700)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btPad13;				// +0x13
};
static_assert(sizeof(SDHP_REQ_CLASSQUEST_MONSTERKILL_LOAD) == 0x14, "SDHP_REQ_CLASSQUEST_MONSTERKILL_LOAD size");

struct SDHP_ANS_CLASSQUEST_MONSTERKILL_LOAD	// C1:14:00 DS -> GS, 0x2C
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btPad13;				// +0x13
	short wQuestIndex;			// +0x14
	CLASSQUEST_MONSTERKILL m_Data[5];	// +0x16
	BYTE btPad2A[2];			// +0x2A
};
static_assert(sizeof(SDHP_ANS_CLASSQUEST_MONSTERKILL_LOAD) == 0x2C, "SDHP_ANS_CLASSQUEST_MONSTERKILL_LOAD size");

struct SDHP_REQ_CLASSQUEST_MONSTERKILL_SAVE	// C1:14:01 GS -> DS (14001D8E0)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btPad0F;				// +0x0F
	short wQuestIndex;			// +0x10
	CLASSQUEST_MONSTERKILL m_Data[5];	// +0x12
};
static_assert(sizeof(SDHP_REQ_CLASSQUEST_MONSTERKILL_SAVE) == 0x26, "SDHP_REQ_CLASSQUEST_MONSTERKILL_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0x16 IGC_ChangeCharacterName (140017850). The two dumps disagree here: the DS dump reads 10 byte names at
// +0x08 / +0x12 / +0x1C and answers 0x28 bytes with the result at +0x26, while the GameServer dump (140622970)
// sends 0x2C bytes with 11 byte fields at +0x08 / +0x13 / +0x1E and reads the result at +0x29 (1403C61B0), so the
// original pair cannot work. The port uses the GameServer layout on both sides.
struct SDHP_REQ_CHARACTER_NAME_CHANGE	// C1:16 GS -> DS, 0x2C
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iIndex;					// +0x04
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	char szOldName[MAX_ACCOUNT_LEN + 1];	// +0x13
	char szNewName[MAX_ACCOUNT_LEN + 1];	// +0x1E
	BYTE btPad29[3];			// +0x29
};
static_assert(sizeof(SDHP_REQ_CHARACTER_NAME_CHANGE) == 0x2C, "SDHP_REQ_CHARACTER_NAME_CHANGE size");

struct SDHP_ANS_CHARACTER_NAME_CHANGE	// C1:16 DS -> GS, 0x2C
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iIndex;					// +0x04
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	char szOldName[MAX_ACCOUNT_LEN + 1];	// +0x13
	char szNewName[MAX_ACCOUNT_LEN + 1];	// +0x1E
	BYTE btResult;				// +0x29 0 ok, 1 bad name, 5 query error, else result of the procedure
	BYTE btPad2A[2];			// +0x2A
};
static_assert(sizeof(SDHP_ANS_CHARACTER_NAME_CHANGE) == 0x2C, "SDHP_ANS_CHARACTER_NAME_CHANGE size");

// ---------------------------------------------------------------------------------------------
// 0x3E evolution monster
struct EVOMON_KILL_INFO
{
	WORD wMonsterIndex;			// +0x00
	WORD wMonsterLevel;			// +0x02
	int iKillCount;				// +0x04
};

struct SDHP_REQ_EVOMON_INFO_LOAD	// C1:3E:01 GS -> DS (140022790)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x13
	BYTE btPad1E[2];			// +0x1E
};
static_assert(sizeof(SDHP_REQ_EVOMON_INFO_LOAD) == 0x20, "SDHP_REQ_EVOMON_INFO_LOAD size");

struct SDHP_ANS_EVOMON_INFO_LOAD	// C1:3E:01 DS -> GS, 0x40
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	EVOMON_KILL_INFO m_Info[5];	// +0x08 (no row: index 0xFFFF, level 0, count 0)
	INT64 i64AccumDmg;			// +0x30
	BYTE btUnk38;				// +0x38 always 0
	BYTE btPad39[7];			// +0x39
};
static_assert(sizeof(SDHP_ANS_EVOMON_INFO_LOAD) == 0x40, "SDHP_ANS_EVOMON_INFO_LOAD size");

struct SDHP_REQ_EVOMON_INFO_SAVE	// C1:3E:02 GS -> DS (1400229E0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x13
	short wMonsterIndex1;		// +0x1E (the dump reads the first slot here, not at +0x20)
	short wMonsterLevel1;		// +0x20
	BYTE btPad22[2];			// +0x22
	int iKillCount1;			// +0x24
	struct
	{
		short wMonsterIndex;	// +0x00
		short wMonsterLevel;	// +0x02
		int iKillCount;			// +0x04
	} m_Info[4];				// +0x28 slots 2..5
	INT64 i64AccumDmg;			// +0x48
};
static_assert(sizeof(SDHP_REQ_EVOMON_INFO_SAVE) == 0x50, "SDHP_REQ_EVOMON_INFO_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0x4D monster soul converter / purchases (C1, subcode at +3)
struct SDHP_REQ_MONSTERSOUL_CONVERTER_INSERT	// C1:4D:02 (140026100)
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btPad04[2];			// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x06
	BYTE btPad11;				// +0x11
	WORD wItemCode;				// +0x12
	char btItemStatus;			// +0x14
	BYTE btPad15[3];			// +0x15
	INT64 i64Serial;			// +0x18
	int iConverterLevel;		// +0x20
	BYTE btPad24[4];			// +0x24
	INT64 i64ExpireDate;		// +0x28
	int iData[9];				// +0x30
};
static_assert(sizeof(SDHP_REQ_MONSTERSOUL_CONVERTER_INSERT) == 0x54, "SDHP_REQ_MONSTERSOUL_CONVERTER_INSERT size");

struct SDHP_REQ_MONSTERSOUL_CONVERTER_UPDATE	// C1:4D:03 (1400261B0)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btPad0F[3];			// +0x0F
	WORD wItemCode;				// +0x12
	char btItemStatus;			// +0x14
	BYTE btPad15[3];			// +0x15
	INT64 i64Serial;			// +0x18
	char btValue;				// +0x20
	BYTE btPad21[3];			// +0x21
};
static_assert(sizeof(SDHP_REQ_MONSTERSOUL_CONVERTER_UPDATE) == 0x24, "SDHP_REQ_MONSTERSOUL_CONVERTER_UPDATE size");

struct SDHP_REQ_MONSTERSOUL_CONVERTER_GAININFO	// C1:4D:04 (140026200)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btPad0F[3];			// +0x0F
	WORD wItemCode;				// +0x12
	char btItemStatus;			// +0x14
	BYTE btPad15[3];			// +0x15
	INT64 i64Serial;			// +0x18
	int iGain[8];				// +0x20 GainType1, GainCount1, ... GainType4, GainCount4
};
static_assert(sizeof(SDHP_REQ_MONSTERSOUL_CONVERTER_GAININFO) == 0x40, "SDHP_REQ_MONSTERSOUL_CONVERTER_GAININFO size");

struct SDHP_REQ_MONSTERSOUL_SELECT	// C1:4D:05 (140026290) and C1:4D:06 (140026510)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btPad0F;				// +0x0F
	WORD wUserIndex;			// +0x10
	BYTE btPad12[2];			// +0x12
};
static_assert(sizeof(SDHP_REQ_MONSTERSOUL_SELECT) == 0x14, "SDHP_REQ_MONSTERSOUL_SELECT size");

struct MONSTERSOUL_CONVERTER_DATA	// 0x40
{
	WORD wItemCode;				// +0x00
	BYTE btItemStatus;			// +0x02
	BYTE btPad03[5];			// +0x03
	INT64 i64SerialCode;		// +0x08
	UINT64 u64ExpireDateConvert;	// +0x10 (DWORD of the column, zero extended)
	int iConverterLevel;		// +0x18
	int iGainType1;				// +0x1C
	int iGainCount1;			// +0x20
	int iGainType2;				// +0x24
	int iGainCount2;			// +0x28
	int iGainType3;				// +0x2C
	int iGainCount3;			// +0x30
	int iGainType4;				// +0x34
	int iGainCount4;			// +0x38
	BYTE btPad3C[4];			// +0x3C
};
static_assert(sizeof(MONSTERSOUL_CONVERTER_DATA) == 0x40, "MONSTERSOUL_CONVERTER_DATA size");

struct SDHP_ANS_MONSTERSOUL_CONVERTER_SELECT	// C2:4D:05 DS -> GS, 10 + 0x40 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btResult;				// +0x05 0 query error, 1 ok
	WORD wUserIndex;			// +0x06
	BYTE btCount;				// +0x08
	BYTE btPad09;				// +0x09
};
static_assert(sizeof(SDHP_ANS_MONSTERSOUL_CONVERTER_SELECT) == 0x0A, "SDHP_ANS_MONSTERSOUL_CONVERTER_SELECT size");

struct SDHP_ANS_MONSTERSOUL_PURCHASES_SELECT	// C1:4D:06 DS -> GS, 0x18
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btPad0F;				// +0x0F
	WORD wUserIndex;			// +0x10
	BYTE btResult;				// +0x12
	BYTE btPad13;				// +0x13
	int iAvailablePurchases;	// +0x14
};
static_assert(sizeof(SDHP_ANS_MONSTERSOUL_PURCHASES_SELECT) == 0x18, "SDHP_ANS_MONSTERSOUL_PURCHASES_SELECT size");

struct SDHP_REQ_MONSTERSOUL_PURCHASES_UPDATE	// C1:4D:07 (1400265F0)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btPad0F[5];			// +0x0F
	int iAvailablePurchases;	// +0x14
};
static_assert(sizeof(SDHP_REQ_MONSTERSOUL_PURCHASES_UPDATE) == 0x18, "SDHP_REQ_MONSTERSOUL_PURCHASES_UPDATE size");

// ---------------------------------------------------------------------------------------------
// 0x6D favourite warp
struct FAVORITE_WARP_DATA
{
	short wWarpIndex;			// +0x00
	short wWarpMapNum;			// +0x02
};

struct SDHP_REQ_FAVORITE_WARP_LOAD	// C1:6D:00 (140025400)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btPad13;				// +0x13
};
static_assert(sizeof(SDHP_REQ_FAVORITE_WARP_LOAD) == 0x14, "SDHP_REQ_FAVORITE_WARP_LOAD size");

struct SDHP_ANS_FAVORITE_WARP_LOAD	// C1:6D:00 DS -> GS, 0x28
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btCount;				// +0x13 5 when the row exists, else 0
	FAVORITE_WARP_DATA m_Data[5];	// +0x14
};
static_assert(sizeof(SDHP_ANS_FAVORITE_WARP_LOAD) == 0x28, "SDHP_ANS_FAVORITE_WARP_LOAD size");

struct SDHP_REQ_FAVORITE_WARP_SAVE	// C1:6D:01 (140025680)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btPad0F;				// +0x0F
	FAVORITE_WARP_DATA m_Data[5];	// +0x10
};
static_assert(sizeof(SDHP_REQ_FAVORITE_WARP_SAVE) == 0x24, "SDHP_REQ_FAVORITE_WARP_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0x6E block chat
#define MAX_BLOCKCHAT_COUNT	20

struct SDHP_REQ_BLOCKCHAT_LOAD	// C1:6E:00 (140023C20)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btPad13;				// +0x13
};
static_assert(sizeof(SDHP_REQ_BLOCKCHAT_LOAD) == 0x14, "SDHP_REQ_BLOCKCHAT_LOAD size");

struct SDHP_ANS_BLOCKCHAT_LOAD	// C2:6E:00 DS -> GS, 0xF4
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x0C
	BYTE btCount;				// +0x17
	char szBlockedName[MAX_BLOCKCHAT_COUNT][MAX_ACCOUNT_LEN + 1];	// +0x18
};
static_assert(sizeof(SDHP_ANS_BLOCKCHAT_LOAD) == 0xF4, "SDHP_ANS_BLOCKCHAT_LOAD size");

struct SDHP_REQ_BLOCKCHAT_SAVE	// C2:6E:01 (140023D30)
{
	PWMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x05
	BYTE btCount;				// +0x10
	char szBlockedName[MAX_BLOCKCHAT_COUNT][MAX_ACCOUNT_LEN + 1];	// +0x11
};
static_assert(sizeof(SDHP_REQ_BLOCKCHAT_SAVE) == 0xED, "SDHP_REQ_BLOCKCHAT_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0x78 season pass / experience recovery potion
struct SDHP_REQ_SEASONPASS_LOAD	// C1:78:00 (14002BD00), C1:78:03 (14002C1A0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iCharacterID;			// +0x04
	int iUserIndex;				// +0x08
};
static_assert(sizeof(SDHP_REQ_SEASONPASS_LOAD) == 0x0C, "SDHP_REQ_SEASONPASS_LOAD size");

struct SDHP_ANS_SEASONPASS_LOAD	// C1:78:00 DS -> GS, 0x38
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	BYTE btResult;				// +0x08 1 found, 0 no row, 2 query error
	BYTE btPad09[3];			// +0x09
	int iPassID;				// +0x0C
	BYTE btPassType;			// +0x10
	BYTE btPassLevel;			// +0x11
	BYTE btPad12[2];			// +0x12
	int iPassExperience;		// +0x14
	int iTicketCount;			// +0x18
	int iSpecialPoint;			// +0x1C
	int iCompleteMission;		// +0x20
	int iTodayExp;				// +0x24
	BYTE btMuPassReward;		// +0x28
	BYTE btGoldPassReward;		// +0x29
	BYTE btPremiumPassReward;	// +0x2A
	BYTE btPad2B[5];			// +0x2B
	INT64 i64LastLogin;			// +0x30
};
static_assert(sizeof(SDHP_ANS_SEASONPASS_LOAD) == 0x38, "SDHP_ANS_SEASONPASS_LOAD size");

struct SDHP_REQ_SEASONPASS_SAVE	// C1:78:01 (14002BF70)
{
	PBMSG_HEAD2 h;				// +0x00
	int iCharacterID;			// +0x04
	int iPassID;				// +0x08
	BYTE btPassType;			// +0x0C
	BYTE btPassLevel;			// +0x0D
	BYTE btPad0E[2];			// +0x0E
	int iPassExperience;		// +0x10
	int iTicketCount;			// +0x14
	int iSpecialPoint;			// +0x18
	int iCompleteMission;		// +0x1C
	int iTodayExp;				// +0x20
	BYTE btMuPassReward;		// +0x24
	BYTE btGoldPassReward;		// +0x25
	BYTE btPremiumPassReward;	// +0x26
	BYTE btPad27;				// +0x27
	INT64 i64LastLogin;			// +0x28
};
static_assert(sizeof(SDHP_REQ_SEASONPASS_SAVE) == 0x30, "SDHP_REQ_SEASONPASS_SAVE size");

struct SDHP_REQ_SEASONPASS_CHARACTER	// C1:78:02 (14002C160), C1:78:05 (14002C410)
{
	PBMSG_HEAD2 h;				// +0x00
	int iCharacterID;			// +0x04
};
static_assert(sizeof(SDHP_REQ_SEASONPASS_CHARACTER) == 0x08, "SDHP_REQ_SEASONPASS_CHARACTER size");

struct SEASONPASS_MISSION_DATA	// 8 bytes
{
	BYTE btMissionIndex;		// +0x00
	BYTE btMissionType;			// +0x01
	BYTE btCurrentStep;			// +0x02
	BYTE btPad03;				// +0x03
	int iCurrentAmount;			// +0x04
};
static_assert(sizeof(SEASONPASS_MISSION_DATA) == 0x08, "SEASONPASS_MISSION_DATA size");

struct SDHP_ANS_SEASONPASS_MISSION_LOAD	// C2:78:03 DS -> GS, 0x10 + 8 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	BYTE btResult;				// +0x0C 1 ok, 0 query error
	BYTE btCount;				// +0x0D
	BYTE btPad0E[2];			// +0x0E
};
static_assert(sizeof(SDHP_ANS_SEASONPASS_MISSION_LOAD) == 0x10, "SDHP_ANS_SEASONPASS_MISSION_LOAD size");

struct SDHP_REQ_SEASONPASS_MISSION_SAVE	// C2:78:04 (14002C370), 0x10 + 8 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iCharacterID;			// +0x08
	BYTE btCount;				// +0x0C
	BYTE btPad0D[3];			// +0x0D
};
static_assert(sizeof(SDHP_REQ_SEASONPASS_MISSION_SAVE) == 0x10, "SDHP_REQ_SEASONPASS_MISSION_SAVE size");

struct SDHP_REQ_EXP_RECOVERY_POTION_LOAD	// C1:78:20 (14002C450)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btPad13;				// +0x13
	DWORD dwJoinKey; // +0x14 SDK identity echo, request24 bytes
};

struct EXP_RECOVERY_POTION_DATA	// 0x10
{
	UINT64 u64Experience;		// +0x00
	INT64 i64DeathTime;			// +0x08 Unix epoch seconds of death
};
static_assert(sizeof(EXP_RECOVERY_POTION_DATA) == 0x10, "EXP_RECOVERY_POTION_DATA size");

struct SDHP_ANS_EXP_RECOVERY_POTION_LOAD	// C2:78:20 DS -> GS, SDK31 + 16*n (n0..10); native prefix16
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	BYTE btCount;				// +0x0C
	BYTE btPad0D[3];			// +0x0D
	char szName[MAX_ACCOUNT_LEN + 1]; // +0x10 SDK echo of request character
	DWORD dwJoinKey; // +0x1B existing client connection key; reply31+16*n
};

struct SDHP_REQ_EXP_RECOVERY_POTION_SAVE	// C2:78:21 (14002C5D0), 0x11 + 0x10 * n
{
	PWMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x05
	BYTE btCount;				// +0x10
	EXP_RECOVERY_POTION_DATA m_Data[1];	// +0x11 (btCount entries)
};
static_assert(offsetof(SDHP_REQ_EXP_RECOVERY_POTION_SAVE, m_Data) == 0x11, "SDHP_REQ_EXP_RECOVERY_POTION_SAVE data");

// ---------------------------------------------------------------------------------------------
// 0x79 play time event (load request, answer and save request share the layout)
struct SDHP_PLAYTIME_EVENT_INFO	// C1:79:01 GS -> DS (14002A7E0, only +4/+8 used) / DS -> GS 0x1C; C1:79:02 save (14002A920)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btCompleteGrade;		// +0x13
	BYTE btItemRecvGrade;		// +0x14
	BYTE btPad15[3];			// +0x15
	int iPlayTime;				// +0x18
};
static_assert(sizeof(SDHP_PLAYTIME_EVENT_INFO) == 0x1C, "SDHP_PLAYTIME_EVENT_INFO size");

// ---------------------------------------------------------------------------------------------
// 0x7A anniversary quest / reward
struct SDHP_REQ_ANNIVERSARY_INFO_LOAD	// C1:7A:00 (14002A960), C1:7A:02 (14002ABD0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btPad13;				// +0x13
};
static_assert(sizeof(SDHP_REQ_ANNIVERSARY_INFO_LOAD) == 0x14, "SDHP_REQ_ANNIVERSARY_INFO_LOAD size");

struct SDHP_ANS_ANNIVERSARY_INFO_LOAD	// C2:7A:00 / C2:7A:02 DS -> GS, 0x18 + 8 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x0C
	BYTE btCount;				// +0x17
};
static_assert(sizeof(SDHP_ANS_ANNIVERSARY_INFO_LOAD) == 0x18, "SDHP_ANS_ANNIVERSARY_INFO_LOAD size");

struct ANNIVERSARY_QUEST_DATA	// 8
{
	BYTE btQuestIndex;			// +0x00 (0xFF: skipped on save)
	BYTE btPad01[3];			// +0x01
	int iObjectiveCount;		// +0x04
};
static_assert(sizeof(ANNIVERSARY_QUEST_DATA) == 0x08, "ANNIVERSARY_QUEST_DATA size");

struct ANNIVERSARY_REWARD_DATA	// 8
{
	int iEventLevel;			// +0x00 (-1: skipped on save)
	BYTE btRewardStatus;		// +0x04
	BYTE btPad05[3];			// +0x05
};
static_assert(sizeof(ANNIVERSARY_REWARD_DATA) == 0x08, "ANNIVERSARY_REWARD_DATA size");

struct SDHP_REQ_ANNIVERSARY_INFO_SAVE	// C2:7A:01 (14002AAD0) / C2:7A:03 (14002AD40), 0x11 + 8 * n
{
	PWMSG_HEAD2 h;				// +0x00
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x05
	BYTE btCount;				// +0x10
	// +0x11 btCount x ANNIVERSARY_QUEST_DATA / ANNIVERSARY_REWARD_DATA
};
static_assert(sizeof(SDHP_REQ_ANNIVERSARY_INFO_SAVE) == 0x11, "SDHP_REQ_ANNIVERSARY_INFO_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0x7B blessing box
struct SDHP_BLESSINGBOX_REGEN	// C1:7B:00 load (14002AE40, answer 0x0C), C1:7B:01 save (14002AEF0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iValue;					// +0x04 (server code)
	BYTE btRegenMonster;		// +0x08
	BYTE btPad09[3];			// +0x09
};
static_assert(sizeof(SDHP_BLESSINGBOX_REGEN) == 0x0C, "SDHP_BLESSINGBOX_REGEN size");

struct SDHP_BLESSINGBOX_USER	// C1:7B:02 (14002AF20) request / answer 0x14
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btResult;				// +0x13 1 registered, 0 not
};
static_assert(sizeof(SDHP_BLESSINGBOX_USER) == 0x14, "SDHP_BLESSINGBOX_USER size");

struct SDHP_REQ_BLESSINGBOX_ADD_USER	// C1:7B:03 (14002AFF0), C1:7B:04 (14002B020, only the name)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btSkillGetType;		// +0x0F
};
static_assert(sizeof(SDHP_REQ_BLESSINGBOX_ADD_USER) == 0x10, "SDHP_REQ_BLESSINGBOX_ADD_USER size");

struct SDHP_REQ_BLESSINGBOX_RANKING	// C1:7B:05 (14002B050)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
};
static_assert(sizeof(SDHP_REQ_BLESSINGBOX_RANKING) == 0x08, "SDHP_REQ_BLESSINGBOX_RANKING size");

struct SDHP_ANS_BLESSINGBOX_RANKING	// C1:7B:05 DS -> GS, 0x6C
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szWaitName[5][MAX_ACCOUNT_LEN + 1];	// +0x08 TOP 5 SkillGetType = 0 by AcquireDate
	char szSpreadName[3][MAX_ACCOUNT_LEN + 1];	// +0x3F TOP 3 by SpreadCount
	int iSpreadCount[3];		// +0x60
};
static_assert(sizeof(SDHP_ANS_BLESSINGBOX_RANKING) == 0x6C, "SDHP_ANS_BLESSINGBOX_RANKING size");

// ---------------------------------------------------------------------------------------------
// 0x7D harmony item data / gremory case (C1 or C2: the dispatcher reads the subcode at +3 or +4)
struct HARMONY_ITEM_REQ_DATA	// 0x10
{
	BYTE btPos;					// +0x00
	BYTE btPad01[7];			// +0x01
	INT64 i64Serial;			// +0x08
};
static_assert(sizeof(HARMONY_ITEM_REQ_DATA) == 0x10, "HARMONY_ITEM_REQ_DATA size");

struct HARMONY_ITEM_DATA	// 0x20 (answers 7D:00 and 7D:11)
{
	BYTE btPos;					// +0x00 (7D:11: GremoryCaseIndex)
	BYTE btPad01[7];			// +0x01
	INT64 i64Serial;			// +0x08
	BYTE btOpt1;				// +0x10
	BYTE btPad11;				// +0x11
	WORD wOpt1Value;			// +0x12
	BYTE btOpt2;				// +0x14
	BYTE btPad15;				// +0x15
	WORD wOpt2Value;			// +0x16
	BYTE btOpt3;				// +0x18
	BYTE btPad19;				// +0x19
	WORD wOpt3Value;			// +0x1A
	BYTE btPad1C[4];			// +0x1C
};
static_assert(sizeof(HARMONY_ITEM_DATA) == 0x20, "HARMONY_ITEM_DATA size");

struct SDHP_REQ_HARMONY_ITEM_LOAD	// C2:7D:00 (140029E00), 0x24 + 0x10 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	int iValue;					// +0x0C
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x10 (10 bytes copied to the answer)
	BYTE btPad1B;				// +0x1B
	int iCount;					// +0x1C
	WORD wType;					// +0x20 0 IGC_HarmonyItemData, else IGC_BattleCore_JewelOfHarmony*
	WORD wServerCode;			// +0x22
	// +0x24 iCount x HARMONY_ITEM_REQ_DATA
};
static_assert(sizeof(SDHP_REQ_HARMONY_ITEM_LOAD) == 0x24, "SDHP_REQ_HARMONY_ITEM_LOAD size");

struct SDHP_ANS_HARMONY_ITEM_LOAD	// C2:7D:00 DS -> GS, 0x20 * (n + 1)
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	int iValue;					// +0x0C
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x10
	BYTE btPad1B;				// +0x1B
	int iCount;					// +0x1C
};
static_assert(sizeof(SDHP_ANS_HARMONY_ITEM_LOAD) == 0x20, "SDHP_ANS_HARMONY_ITEM_LOAD size");

struct HARMONY_ITEM_SAVE_DATA	// 0x18
{
	INT64 i64Serial;			// +0x00
	BYTE btOpt1;				// +0x08
	BYTE btPad09;				// +0x09
	short wOpt1Value;			// +0x0A
	BYTE btOpt2;				// +0x0C
	BYTE btPad0D;				// +0x0D
	short wOpt2Value;			// +0x0E
	BYTE btOpt3;				// +0x10
	BYTE btPad11;				// +0x11
	short wOpt3Value;			// +0x12
	BYTE btPad14[4];			// +0x14
};
static_assert(sizeof(HARMONY_ITEM_SAVE_DATA) == 0x18, "HARMONY_ITEM_SAVE_DATA size");

struct SDHP_REQ_HARMONY_ITEM_SAVE	// C2:7D:01 (14002A100), 0x10 + 0x18 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iCount;					// +0x08
	WORD wType;					// +0x0C
	WORD wServerCode;			// +0x0E
	// +0x10 iCount x HARMONY_ITEM_SAVE_DATA
};
static_assert(sizeof(SDHP_REQ_HARMONY_ITEM_SAVE) == 0x10, "SDHP_REQ_HARMONY_ITEM_SAVE size");

struct SDHP_REQ_HARMONY_ITEM_DELETE	// C1:7D:02 (14002A2B0)
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btPad04[4];			// +0x04
	INT64 i64Serial;			// +0x08
	WORD wType;					// +0x10 0 delete, 1 battle core delete
	WORD wServerCode;			// +0x12
	BYTE btPad14[4];			// +0x14
};
static_assert(sizeof(SDHP_REQ_HARMONY_ITEM_DELETE) == 0x18, "SDHP_REQ_HARMONY_ITEM_DELETE size");

struct SDHP_REQ_GREMORYCASE_HARMONY_LOAD	// C1:7D:11 (14002A320)
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btPad04[4];			// +0x04
	int iUserIndex;				// +0x08
	BYTE btStorageType;			// +0x0C
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x0D
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x18
	BYTE btPad23;				// +0x23
};
static_assert(sizeof(SDHP_REQ_GREMORYCASE_HARMONY_LOAD) == 0x24, "SDHP_REQ_GREMORYCASE_HARMONY_LOAD size");

struct SDHP_ANS_GREMORYCASE_HARMONY_LOAD	// C2:7D:11 DS -> GS, 0x2C + 0x20 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	BYTE btStorageType;			// +0x0C
	BYTE btPad0D[3];			// +0x0D
	int iCount;					// +0x10
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x14
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x1F
	BYTE btPad2A[2];			// +0x2A
};
static_assert(sizeof(SDHP_ANS_GREMORYCASE_HARMONY_LOAD) == 0x2C, "SDHP_ANS_GREMORYCASE_HARMONY_LOAD size");

// ---------------------------------------------------------------------------------------------
// 0x7F wing voucher (C1 or C2)
struct WING_VOUCHER_DATA	// 0x18 (answer 7F:00)
{
	BYTE btPos;					// +0x00
	BYTE btPad01[7];			// +0x01
	INT64 i64Serial;			// +0x08
	BYTE btSelectedWing;		// +0x10
	BYTE btRandOptionList;		// +0x11
	BYTE btPad12[6];			// +0x12
};
static_assert(sizeof(WING_VOUCHER_DATA) == 0x18, "WING_VOUCHER_DATA size");

struct SDHP_REQ_WING_VOUCHER_LOAD	// C2:7F:00 (14002BA60), 0x1C + 0x10 * n (HARMONY_ITEM_REQ_DATA)
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x0C (10 bytes copied to the answer)
	BYTE btPad17;				// +0x17
	int iCount;					// +0x18
};
static_assert(sizeof(SDHP_REQ_WING_VOUCHER_LOAD) == 0x1C, "SDHP_REQ_WING_VOUCHER_LOAD size");

struct SDHP_ANS_WING_VOUCHER_LOAD	// C2:7F:00 DS -> GS, 0x1C + 0x18 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x0C
	BYTE btPad17;				// +0x17
	int iCount;					// +0x18
};
static_assert(sizeof(SDHP_ANS_WING_VOUCHER_LOAD) == 0x1C, "SDHP_ANS_WING_VOUCHER_LOAD size");

struct WING_VOUCHER_SAVE_DATA	// 0x10
{
	INT64 i64Serial;			// +0x00
	BYTE btSelectedWing;		// +0x08
	BYTE btRandOptionList;		// +0x09
	BYTE btPad0A[6];			// +0x0A
};
static_assert(sizeof(WING_VOUCHER_SAVE_DATA) == 0x10, "WING_VOUCHER_SAVE_DATA size");

struct SDHP_REQ_WING_VOUCHER_SAVE	// C2:7F:01 (14002BBF0), 0x0C + 0x10 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iCount;					// +0x08
	// +0x0C iCount x WING_VOUCHER_SAVE_DATA
};
static_assert(sizeof(SDHP_REQ_WING_VOUCHER_SAVE) == 0x0C, "SDHP_REQ_WING_VOUCHER_SAVE size");

struct SDHP_REQ_WING_VOUCHER_DELETE	// C1:7F:02 (14002BCD0)
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btPad04[4];			// +0x04
	INT64 i64Serial;			// +0x08
};
static_assert(sizeof(SDHP_REQ_WING_VOUCHER_DELETE) == 0x10, "SDHP_REQ_WING_VOUCHER_DELETE size");

// ---------------------------------------------------------------------------------------------
// 0xBC hunting record
struct HUNTING_RECORD_DATA	// 0x5B (packed)
{
	BYTE btMapIndex;			// +0x00
	int iYear;					// +0x01
	BYTE btMonth;				// +0x05
	BYTE btDay;					// +0x06
	int iCurrentLevel;			// +0x07
	int iHuntingAccrueSecond;	// +0x0B
	INT64 i64NormalAccrueDamage;	// +0x0F
	INT64 i64PentagramAccrueDamage;	// +0x17
	int iHealAccrueValue;		// +0x1F
	int iMonsterKillCount;		// +0x23
	INT64 i64AccrueExp;			// +0x27
	INT64 i64BaseExp;			// +0x2F
	INT64 i64BonusExp;			// +0x37
	int iClass;					// +0x3F
	int iMaxNormalDamage;		// +0x43
	int iMinNormalDamage;		// +0x47
	int iMaxPentagramDamage;	// +0x4B
	int iMinPentagramDamage;	// +0x4F
	int iGetNormalAccrueDamage;	// +0x53
	int iGetPentagramAccrueDamage;	// +0x57
};
static_assert(sizeof(HUNTING_RECORD_DATA) == 0x5B, "HUNTING_RECORD_DATA size");

struct SDHP_REQ_HUNTING_RECORD	// C1:BC:10 / 12 / 13 / 14 / 15 (140023DA0 .. 140024790)
{
	PBMSG_HEAD2 h;				// +0x00
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x0F
	BYTE btPad1A[2];			// +0x1A
	int iUserIndex;				// +0x1C
	BYTE btMapIndex;			// +0x20 (13: UserOpen)
	BYTE btValue21;				// +0x21
	BYTE btValue22;				// +0x22
	BYTE btPad23;				// +0x23
	int iYear;					// +0x24
	BYTE btMonth;				// +0x28
	BYTE btDay;					// +0x29
	BYTE btValue2A;				// +0x2A
	BYTE btPad2B;				// +0x2B
};
static_assert(sizeof(SDHP_REQ_HUNTING_RECORD) == 0x2C, "SDHP_REQ_HUNTING_RECORD size");

struct SDHP_ANS_HUNTING_RECORD_LOAD	// C2:BC:10 DS -> GS, 0x10 + 0x5B * n (max 200)
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	BYTE btCount;				// +0x08
	BYTE btMapIndex;			// +0x09
	BYTE btValue21;				// +0x0A
	BYTE btValue22;				// +0x0B
	int iUserIndex;				// +0x0C
};
static_assert(sizeof(SDHP_ANS_HUNTING_RECORD_LOAD) == 0x10, "SDHP_ANS_HUNTING_RECORD_LOAD size");

struct SDHP_ANS_HUNTING_RECORD_USER_OPEN	// C1:BC:12 DS -> GS, 0x10
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btResult;				// +0x04 always 1 (no answer when no row)
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	BYTE btUserOpen;			// +0x0C
	BYTE btPad0D[3];			// +0x0D
};
static_assert(sizeof(SDHP_ANS_HUNTING_RECORD_USER_OPEN) == 0x10, "SDHP_ANS_HUNTING_RECORD_USER_OPEN size");

struct SDHP_ANS_HUNTING_RECORD_CURRENT	// C2:BC:14 DS -> GS, 0x70
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	BYTE btValue2A;				// +0x0C
	BYTE btCount;				// +0x0D rows read (only the last one is sent)
	HUNTING_RECORD_DATA m_Data;	// +0x0E
	BYTE btPad69[7];			// +0x69
};
static_assert(sizeof(SDHP_ANS_HUNTING_RECORD_CURRENT) == 0x70, "SDHP_ANS_HUNTING_RECORD_CURRENT size");

struct SDHP_REQ_HUNTING_RECORD_SAVE	// C2:BC:11 (1400241F0), 0x1C + 0x5B * n
{
	PWMSG_HEAD2 h;				// +0x00
	char btCount;				// +0x05 (signed)
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x06
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x11
	// +0x1C btCount x HUNTING_RECORD_DATA
};
static_assert(sizeof(SDHP_REQ_HUNTING_RECORD_SAVE) == 0x1C, "SDHP_REQ_HUNTING_RECORD_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0xC0 artifact
struct ARTIFACT_INFO	// 0x20
{
	BYTE btPosition;			// +0x00
	BYTE btPad01[7];			// +0x01
	INT64 i64Serial;			// +0x08
	BYTE btArtifactLevel;		// +0x10
	BYTE btArtifactType;		// +0x11
	BYTE btOption1Index;		// +0x12
	BYTE btOption1Value;		// +0x13
	BYTE btOption2Index;		// +0x14
	BYTE btOption2Value;		// +0x15
	BYTE btOption3Index;		// +0x16
	BYTE btOption3Value;		// +0x17
	BYTE btInventoryType;		// +0x18 (not filled by the load)
	BYTE btPage;				// +0x19
	BYTE btRI;					// +0x1A
	BYTE btPad1B[5];			// +0x1B
};
static_assert(sizeof(ARTIFACT_INFO) == 0x20, "ARTIFACT_INFO size");

struct SDHP_REQ_ARTIFACT_LOAD	// C1:C0:00 (14002B580)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08 (10 bytes copied to the answer)
	BYTE btPad13;				// +0x13
};
static_assert(sizeof(SDHP_REQ_ARTIFACT_LOAD) == 0x14, "SDHP_REQ_ARTIFACT_LOAD size");

struct SDHP_ARTIFACT_INFO_LIST	// C2:C0:00 DS -> GS answer, C2:C0:01 GS -> DS save (14002B7D0), 0x18 + 0x20 * n
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x0C
	BYTE btCount;				// +0x17
};
static_assert(sizeof(SDHP_ARTIFACT_INFO_LIST) == 0x18, "SDHP_ARTIFACT_INFO_LIST size");

struct SDHP_REQ_ARTIFACT_UPDATE	// C1:C0:02 (14002B930)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04
	BYTE btMode;				// +0x0F 0 delete, 1 update
	ARTIFACT_INFO m_Info;		// +0x10
};
static_assert(sizeof(SDHP_REQ_ARTIFACT_UPDATE) == 0x30, "SDHP_REQ_ARTIFACT_UPDATE size");

// ---------------------------------------------------------------------------------------------
// 0xC1 moss lottery log (140029550)
struct SDHP_REQ_MOSS_LOTTERY_LOG	// C1:C1
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iCharacterID;			// +0x04
	int iSectionID;				// +0x08
	BYTE btItemType;			// +0x0C
	BYTE btPad0D;				// +0x0D
	WORD wItemIndex;			// +0x0E
	BYTE btDurability;			// +0x10
	BYTE btSkill;				// +0x11
	BYTE btLuck;				// +0x12
	BYTE btOption;				// +0x13
	BYTE btExOption[20];		// +0x14
	BYTE btSetOption;			// +0x28
	BYTE btSocket[5];			// +0x29
	BYTE btMainAttribute;		// +0x2E
	BYTE btPad2F;				// +0x2F
};
static_assert(sizeof(SDHP_REQ_MOSS_LOTTERY_LOG) == 0x30, "SDHP_REQ_MOSS_LOTTERY_LOG size");

// ---------------------------------------------------------------------------------------------
// 0xC4 mix lost item info (140025FA0)
struct SDHP_REQ_MIX_LOST_ITEM_INFO	// C2:C4
{
	PWMSG_HEAD h;				// +0x00
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x0F
	BYTE btPad1A[2];			// +0x1A
	int iLostItemCount;			// +0x1C
	BYTE btItemInfo[0x400];		// +0x20
};
static_assert(sizeof(SDHP_REQ_MIX_LOST_ITEM_INFO) == 0x420, "SDHP_REQ_MIX_LOST_ITEM_INFO size");

// ---------------------------------------------------------------------------------------------
// 0xC5..0xC8 wing core
#define MAX_WING_CORE_INFO	40

struct WING_CORE_INFO	// 7 (packed)
{
	BYTE btStorage;				// +0x00 0 / 1 (second IGC_WingCoreInfoSelect)
	BYTE btCoreIndex;			// +0x01
	WORD wItemType;				// +0x02
	BYTE btCoreLevel;			// +0x04
	BYTE btOption1;				// +0x05
	BYTE btOption2;				// +0x06
};
static_assert(sizeof(WING_CORE_INFO) == 0x07, "WING_CORE_INFO size");

struct SDHP_REQ_WING_CORE_LOAD	// C1:C5 (140028A80)
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iUserIndex;				// +0x04
	int iCharacterID;			// +0x08
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x0C
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x17
	BYTE btPad22[2];			// +0x22
};
static_assert(sizeof(SDHP_REQ_WING_CORE_LOAD) == 0x24, "SDHP_REQ_WING_CORE_LOAD size");

struct SDHP_ANS_WING_CORE_LOAD	// C2:C5 DS -> GS, 0x0C + 7 * n
{
	PWMSG_HEAD h;				// +0x00
	BYTE btCount;				// +0x04
	BYTE btPad05[3];			// +0x05
	int iUserIndex;				// +0x08
};
static_assert(sizeof(SDHP_ANS_WING_CORE_LOAD) == 0x0C, "SDHP_ANS_WING_CORE_LOAD size");

struct SDHP_REQ_WING_CORE_SAVE_ALL	// C2:C6 (140028E40), 0x24 + 7 * n
{
	PWMSG_HEAD h;				// +0x00
	BYTE btCount;				// +0x04: 0..80 rows
	BYTE btPad05[3];			// +0x05
	int iCharacterID;			// +0x08
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x0C
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x17
	BYTE btPad22[2];			// +0x22
	WING_CORE_INFO m_Info[MAX_WING_CORE_INFO * 2];	// +0x24: variable rows, up to 40 inventory + 40 warehouse
};

struct SDHP_REQ_WING_CORE_DELETE	// C1:C7 (140028FF0)
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iCharacterID;			// +0x04
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x13
	BYTE btStorage;				// +0x1E
	BYTE btCoreIndex;			// +0x1F
};
static_assert(sizeof(SDHP_REQ_WING_CORE_DELETE) == 0x20, "SDHP_REQ_WING_CORE_DELETE size");

struct SDHP_REQ_WING_CORE_SAVE	// C1:C8 (1400290E0)
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	int iCharacterID;			// +0x04
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x13
	WING_CORE_INFO m_Info;		// +0x1E
	BYTE btPad25[3];			// +0x25
};
static_assert(sizeof(SDHP_REQ_WING_CORE_SAVE) == 0x28, "SDHP_REQ_WING_CORE_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0xDD item bank (IBS) item list search (14001BC50)
#define MAX_IBS_SEARCH_ITEM	100

struct SDHP_REQ_IBS_ITEMLIST_SEARCH	// C1:DD
{
	PBMSG_HEAD h;				// +0x00
	BYTE btPad03;				// +0x03
	WORD wUserIndex;			// +0x04
	BYTE btInventoryType;		// +0x06 (2: gift, reads GiftName / Message)
	BYTE btValue07;				// +0x07
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x08
	char szSearch[51];			// +0x13
};
static_assert(sizeof(SDHP_REQ_IBS_ITEMLIST_SEARCH) == 0x46, "SDHP_REQ_IBS_ITEMLIST_SEARCH size");

struct IBS_SEARCH_ITEM	// 0x4C
{
	int iUniqueCode;			// +0x00
	int iAuthCode;				// +0x04
	int iUniqueID1;				// +0x08
	int iUniqueID2;				// +0x0C
	int iUniqueID3;				// +0x10
	BYTE btInventoryType;		// +0x14
	char szGiftName[MAX_ACCOUNT_LEN + 1];	// +0x15
	char szMessage[41];			// +0x20
	BYTE btPad49[3];			// +0x49
};
static_assert(sizeof(IBS_SEARCH_ITEM) == 0x4C, "IBS_SEARCH_ITEM size");

struct SDHP_ANS_IBS_ITEMLIST_SEARCH	// C2:DD DS -> GS, 0x50 + 0x4C * n
{
	PWMSG_HEAD h;				// +0x00
	BYTE btSubCode;				// +0x04 0
	BYTE btPad05;				// +0x05
	WORD wUserIndex;			// +0x06
	BYTE btInventoryType;		// +0x08
	BYTE btValue07;				// +0x09
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// +0x0A
	char szSearch[51];			// +0x15
	int iResult;				// +0x48 0 invalid search string, 1 ok
	int iCount;					// +0x4C
};
static_assert(sizeof(SDHP_ANS_IBS_ITEMLIST_SEARCH) == 0x50, "SDHP_ANS_IBS_ITEMLIST_SEARCH size");

// ---------------------------------------------------------------------------------------------
// 0xEE ManualPlayServer play time
struct SDHP_REQ_MANUAL_PLAY_TIME_LOAD	// C1:EE:00 (14002C9C0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	BYTE btValue;				// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x09
};
static_assert(sizeof(SDHP_REQ_MANUAL_PLAY_TIME_LOAD) == 0x14, "SDHP_REQ_MANUAL_PLAY_TIME_LOAD size");

struct SDHP_ANS_MANUAL_PLAY_TIME_LOAD	// C1:EE:00 DS -> GS, 0x28
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	BYTE btValue;				// +0x08
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x09
	BYTE btPad14[4];			// +0x14
	INT64 i64Value1;			// +0x18 column 0
	INT64 i64Value2;			// +0x20 column 1
};
static_assert(sizeof(SDHP_ANS_MANUAL_PLAY_TIME_LOAD) == 0x28, "SDHP_ANS_MANUAL_PLAY_TIME_LOAD size");

struct SDHP_REQ_MANUAL_PLAY_TIME_SAVE	// C1:EE:01 (14002CAD0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x08
	BYTE btPad13[5];			// +0x13
	INT64 i64Value1;			// +0x18
	INT64 i64Value2;			// +0x20
};
static_assert(sizeof(SDHP_REQ_MANUAL_PLAY_TIME_SAVE) == 0x28, "SDHP_REQ_MANUAL_PLAY_TIME_SAVE size");

// ---------------------------------------------------------------------------------------------
// 0xF0 Illusion Temple League (answers use head 0x7E)
#define MAX_ITL_GUILD_RANK		56
#define MAX_ITL_TOURNAMENT_RANK	6
#define MAX_ITL_USER_REWARD		6

struct SDHP_REQ_ITL_SAVE_GUILD_POINT	// C1:F0:A1 (140027420)
{
	PBMSG_HEAD2 h;				// +0x00
	char szGuildName[MAX_GUILD_LEN + 1];	// +0x04
	BYTE btPad0D[3];			// +0x0D
	int iITLType;					// +0x10
	BYTE btWin;				// +0x14
	BYTE btLose;				// +0x15
	BYTE btOccupiedCount;				// +0x16
	BYTE btEnterCount;				// +0x17
};

struct SDHP_REQ_ITL_SAVE_USER_POINT	// C1:F0:A2 (140027480)
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x04
	char szGuildName[MAX_GUILD_LEN + 1];	// +0x0F
	int iOccupiedCount;				// +0x18 (2nd number of the query)
	int iKillPoint;				// +0x1C (3rd)
	int iInvalidationCount;				// +0x20 (4th)
	int iITLType;				// +0x24 (1st)
	int iEnterCount;				// +0x28 (5th)
	int iWin;				// +0x2C (6th)
};

struct SDHP_REQ_ITL_BYTE	// C1:F0:A5 (1400273F0), C1:F0:A7 (1400270B0)
{
	PBMSG_HEAD2 h;				// +0x00
	BYTE btValue;				// +0x04
};

struct ITL_GUILD_RANK	// 13 (packed)
{
	char szGuildName[MAX_GUILD_LEN + 1];	// +0x00
	BYTE btRank;				// +0x09
	BYTE btITLType;				// +0x0A (0 in F0:A6)
	BYTE btWin;					// +0x0B
	BYTE btLose;				// +0x0C
};

struct SDHP_ANS_ITL_RANK	// C2:7E:01 (F0:A6) / C2:7E:02 (F0:A7) / C2:7E:09 (F0:A9) DS -> GS
{
	PWMSG_HEAD2 h;				// +0x00
	BYTE btCount;				// +0x05
};

struct ITL_USER_REWARD	// 0x18
{
	BYTE btRank;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];		// +0x01
	char szGuildName[MAX_GUILD_LEN + 1];	// +0x0C
	BYTE btEnterCount;			// +0x15
	BYTE btPoint;				// +0x16
	BYTE btGotReward;			// +0x17
};

// GS -> DS C1:F0:AA,15 bytes. Claim names have no user-index tail.
struct SDHP_REQ_ITL_REWARD
{
	PBMSG_HEAD2 h; // C1:F0:AA
	char szName[MAX_ACCOUNT_LEN + 1];
};

// GS -> DS C1:F0:AB,24 bytes. Guild name9, player index16,
// original map-server group20; response7E04 retains only player index/count.
struct SDHP_REQ_ITL_GUILD_COUNT
{
	PBMSG_HEAD2 h; // C1:F0:AB
	char szGuildName[MAX_GUILD_LEN + 1];
	BYTE btPad0D[3];
	int iUserIndex;
	WORD wMapSvrNum;
	BYTE btPad16[2];
};

struct SDHP_REQ_ITL_NAME // C1:F0:AC (1400277F0),20 bytes; user count only
{
	PBMSG_HEAD2 h;				// +0x00
	char szName[MAX_ACCOUNT_LEN + 1];	// +0x04 (AB: guild name)
	BYTE btPad0F;				// +0x0F
	int iUserIndex;				// +0x10
};

struct SDHP_ANS_ITL_ENTER_COUNT	// C1:7E:04 (F0:AB) / C1:7E:05 (F0:AC) DS -> GS, 0x0C
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	BYTE btCount;				// +0x08
	BYTE btPad09[3];			// +0x09
};

// ---------------------------------------------------------------------------------------------
// 0xFF EG quest system
struct SDHP_ANS_EGQUEST_LOAD	// C1:FF:00 DS -> GS, 0x1C (140027950, called by the character info load)
{
	PBMSG_HEAD2 h;				// +0x00
	int iUserIndex;				// +0x04
	int iCharacterID;			// +0x08
	int iQuestIndex;			// +0x0C
	int iQuestState;			// +0x10
	int iQuestVar;				// +0x14
	int iQuestStat;				// +0x18
};
static_assert(sizeof(SDHP_ANS_EGQUEST_LOAD) == 0x1C, "SDHP_ANS_EGQUEST_LOAD size");

struct SDHP_REQ_EGQUEST_SAVE	// C1:FF:1A (140027AB0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iCharacterID;			// +0x04
	int iQuestIndex;			// +0x08
	int iQuestVar;				// +0x0C
	BYTE btQuestState;			// +0x10
	BYTE btPad11[3];			// +0x11
};
static_assert(sizeof(SDHP_REQ_EGQUEST_SAVE) == 0x14, "SDHP_REQ_EGQUEST_SAVE size");

struct SDHP_REQ_EGQUEST_INDEX_INFO	// C1:FF:1B (140027B90)
{
	PBMSG_HEAD2 h;				// +0x00
	int iTopCount;				// +0x04
};
static_assert(sizeof(SDHP_REQ_EGQUEST_INDEX_INFO) == 0x08, "SDHP_REQ_EGQUEST_INDEX_INFO size");

struct SDHP_ANS_EGQUEST_INDEX_INFO	// C1:FF:01 DS -> GS, 0x0C
{
	PBMSG_HEAD2 h;				// +0x00
	int iQuestIndexSum;			// +0x04
	int iResult;				// +0x08
};
static_assert(sizeof(SDHP_ANS_EGQUEST_INDEX_INFO) == 0x0C, "SDHP_ANS_EGQUEST_INDEX_INFO size");

struct SDHP_REQ_EGQUEST_ADD_STAT	// C1:FF:1C (140027CC0)
{
	PBMSG_HEAD2 h;				// +0x00
	int iCharacterID;			// +0x04
	int iStat;					// +0x08
};
static_assert(sizeof(SDHP_REQ_EGQUEST_ADD_STAT) == 0x0C, "SDHP_REQ_EGQUEST_ADD_STAT size");

#pragma pack(pop)

#endif
