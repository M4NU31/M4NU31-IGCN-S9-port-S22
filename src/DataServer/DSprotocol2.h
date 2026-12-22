//////////////////////////////////////////////////////////////////////
// DSprotocol2.h
// Packets of the DataServer heads E0..FE and C3 (CDataServerProtocol, second part, DS-A2).
// Included by DSprotocol.h before the class. Layouts from the S22 dump (DataServer dispatcher 1400118E0),
// offsets in the comments, every struct packed.
#ifndef DSPROTOCOL2_H
#define DSPROTOCOL2_H

#pragma once

#pragma pack(push, 1)

//////////////////////////////////////////////////////////////////////
// E0..E3 Pentagram (errtel) jewels
//////////////////////////////////////////////////////////////////////

#define MAX_PENTAGRAM_JEWEL_DS	250

struct PENTAGRAM_JEWEL_INFO_DS	// 18 bytes
{
	BYTE btJewelPos;		// 0
	BYTE btJewelIndex;		// 1
	BYTE btMainAttribute;	// 2
	BYTE btItemType;		// 3
	WORD wItemIndex;		// 4
	BYTE btLevel;			// 6
	BYTE btRank1OptionNum;	// 7
	BYTE btRank1Level;		// 8
	BYTE btRank2OptionNum;	// 9
	BYTE btRank2Level;		// A
	BYTE btRank3OptionNum;	// B
	BYTE btRank3Level;		// C
	BYTE btRank4OptionNum;	// D
	BYTE btRank4Level;		// E
	BYTE btRank5OptionNum;	// F
	BYTE btRank5Level;		// 10
	BYTE btSetOption;		// 11 (S22)
};
static_assert(sizeof(PENTAGRAM_JEWEL_INFO_DS) == 18, "PENTAGRAM_JEWEL_INFO_DS size");

struct SDHP_REQ_PENTAGRAM_JEWEL_LOAD	// C1:E0 (14001F5A0)
{
	PBMSG_HEAD h;			// 0
	BYTE btPad03;			// 3
	int iUserIndex;			// 4
	BYTE btJewelPos;		// 8
	BYTE btPad09[3];		// 9
	int iUserGuid;			// C
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 10
	char szName[MAX_ACCOUNT_LEN + 1];		// 1B
	BYTE btPad26[2];		// 26
};
static_assert(sizeof(SDHP_REQ_PENTAGRAM_JEWEL_LOAD) == 0x28, "SDHP_REQ_PENTAGRAM_JEWEL_LOAD size");

struct SDHP_ANS_PENTAGRAM_JEWEL_LOAD	// C2:E0, header of btJewelCnt PENTAGRAM_JEWEL_INFO_DS
{
	PWMSG_HEAD h;			// 0
	BYTE btJewelCnt;		// 4
	BYTE btPad05[3];		// 5
	int iUserIndex;			// 8
	int iAnsType;			// C (btJewelPos of the request)
};
static_assert(sizeof(SDHP_ANS_PENTAGRAM_JEWEL_LOAD) == 0x10, "SDHP_ANS_PENTAGRAM_JEWEL_LOAD size");

struct SDHP_REQ_PENTAGRAM_JEWEL_SAVE	// C2:E1 (14001F9D0), header of btJewelCnt PENTAGRAM_JEWEL_INFO_DS
{
	PWMSG_HEAD h;			// 0
	BYTE btJewelCnt;		// 4
	BYTE btPad05[3];		// 5
	int iUserGuid;			// 8
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// C
	char szName[MAX_ACCOUNT_LEN + 1];		// 17
	BYTE btPad22[2];		// 22
};
static_assert(sizeof(SDHP_REQ_PENTAGRAM_JEWEL_SAVE) == 0x24, "SDHP_REQ_PENTAGRAM_JEWEL_SAVE size");

struct SDHP_REQ_PENTAGRAM_JEWEL_DELETE	// C1:E2 (14001FCB0)
{
	PBMSG_HEAD h;			// 0
	BYTE btPad03;			// 3
	int iUserGuid;			// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szName[MAX_ACCOUNT_LEN + 1];		// 13
	BYTE btJewelPos;		// 1E
	BYTE btJewelIndex;		// 1F
};
static_assert(sizeof(SDHP_REQ_PENTAGRAM_JEWEL_DELETE) == 0x20, "SDHP_REQ_PENTAGRAM_JEWEL_DELETE size");

struct SDHP_REQ_PENTAGRAM_JEWEL_INSERT	// C1:E3 (14001FDA0)
{
	PBMSG_HEAD h;			// 0
	BYTE btPad03;			// 3
	int iUserGuid;			// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szName[MAX_ACCOUNT_LEN + 1];		// 13
	BYTE btJewelPos;		// 1E
	BYTE btJewelIndex;		// 1F
	BYTE btItemType;		// 20
	BYTE btPad21[3];		// 21
	WORD wItemIndex;		// 24
	BYTE btPad26[2];		// 26
	BYTE btMainAttribute;	// 28
	BYTE btLevel;			// 29
	BYTE btRank1OptionNum;	// 2A
	BYTE btRank1Level;		// 2B
	BYTE btRank2OptionNum;	// 2C
	BYTE btRank2Level;		// 2D
	BYTE btRank3OptionNum;	// 2E
	BYTE btRank3Level;		// 2F
	BYTE btRank4OptionNum;	// 30
	BYTE btRank4Level;		// 31
	BYTE btRank5OptionNum;	// 32
	BYTE btRank5Level;		// 33
	BYTE btSetOption;		// 34
	BYTE btPad35[3];		// 35
};
static_assert(sizeof(SDHP_REQ_PENTAGRAM_JEWEL_INSERT) == 0x38, "SDHP_REQ_PENTAGRAM_JEWEL_INSERT size");

//////////////////////////////////////////////////////////////////////
// E4 Period buffs
//////////////////////////////////////////////////////////////////////

struct SDHP_REQ_PERIOD_BUFF_INSERT	// C1:E4:01 (14001EE60)
{
	PBMSG_HEAD2 h;			// 0
	WORD wUserIndex;		// 4
	char szCharacterName[MAX_ACCOUNT_LEN + 1];	// 6
	BYTE btPad11;			// 11
	WORD wBuffIndex;		// 12
	char btEffectType1;		// 14
	char btEffectType2;		// 15
	BYTE btPad16[2];		// 16
	DWORD dwDuration;		// 18
	BYTE btPad1C[4];		// 1C
	INT64 lExpireDate;		// 20
};
static_assert(sizeof(SDHP_REQ_PERIOD_BUFF_INSERT) == 0x28, "SDHP_REQ_PERIOD_BUFF_INSERT size");

struct SDHP_REQ_PERIOD_BUFF_DELETE	// C1:E4:02 (14001EEC0)
{
	PBMSG_HEAD2 h;			// 0
	WORD wUserIndex;		// 4
	WORD wBuffIndex;		// 6
	char szCharacterName[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btPad13;			// 13
};
static_assert(sizeof(SDHP_REQ_PERIOD_BUFF_DELETE) == 0x14, "SDHP_REQ_PERIOD_BUFF_DELETE size");

struct SDHP_REQ_PERIOD_BUFF_SELECT	// C1:E4:03 (14001EEF0)
{
	PBMSG_HEAD2 h;			// 0
	WORD wUserIndex;		// 4
	char szCharacterName[MAX_ACCOUNT_LEN + 1];	// 6
	BYTE btPad11;			// 11
};
static_assert(sizeof(SDHP_REQ_PERIOD_BUFF_SELECT) == 0x12, "SDHP_REQ_PERIOD_BUFF_SELECT size");

struct SDHP_ANS_PERIOD_BUFF_SELECT	// C1:E4:03, one per buff not expired
{
	PBMSG_HEAD2 h;			// 0
	WORD wUserIndex;		// 4
	char szCharacterName[MAX_ACCOUNT_LEN + 1];	// 6
	BYTE btResultCode;		// 11 (1)
	WORD wBuffIndex;		// 12
	BYTE btEffectType1;		// 14
	BYTE btEffectType2;		// 15
	BYTE btPad16[2];		// 16
	INT64 lExpireDate;		// 18
};
static_assert(sizeof(SDHP_ANS_PERIOD_BUFF_SELECT) == 0x20, "SDHP_ANS_PERIOD_BUFF_SELECT size");

//////////////////////////////////////////////////////////////////////
// E5 Arca Battle joined users
//////////////////////////////////////////////////////////////////////

#define MAX_ARCA_BATTLE_JOIN_USER_DS	200

struct ARCA_BATTLE_JOIN_USER_DS	// 0x1C bytes
{
	char szGuildName[MAX_GUILD_LEN + 1];	// 0
	BYTE btPad09[3];		// 9
	DWORD dwGuild;			// C
	char szUserName[MAX_ACCOUNT_LEN + 1];	// 10
	BYTE btPad1B;			// 1B
};
static_assert(sizeof(ARCA_BATTLE_JOIN_USER_DS) == 0x1C, "ARCA_BATTLE_JOIN_USER_DS size");

struct SDHP_ANS_ARCA_BATTLE_ALL_JOIN_USER	// C2:E5 (14001ECA0), header of btUserCnt ARCA_BATTLE_JOIN_USER_DS
{
	PWMSG_HEAD h;			// 0
	BYTE btUserCnt;			// 4
};
static_assert(sizeof(SDHP_ANS_ARCA_BATTLE_ALL_JOIN_USER) == 5, "SDHP_ANS_ARCA_BATTLE_ALL_JOIN_USER size");

//////////////////////////////////////////////////////////////////////
// E6/E7 Event inventory
//////////////////////////////////////////////////////////////////////

#define EVENT_INVENTORY_DB_SIZE	1024

struct SDHP_REQ_EVENT_INVENTORY_LOAD	// C1:E6 (1400209D0)
{
	PBMSG_HEAD h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 3
	char szName[MAX_ACCOUNT_LEN + 1];		// E
	BYTE btPad19;			// 19
	WORD aIndex;			// 1A
};
static_assert(sizeof(SDHP_REQ_EVENT_INVENTORY_LOAD) == 0x1C, "SDHP_REQ_EVENT_INVENTORY_LOAD size");

struct SDHP_ANS_EVENT_INVENTORY_LOAD	// C2:E6
{
	PWMSG_HEAD h;			// 0
	BYTE dbItems[EVENT_INVENTORY_DB_SIZE];	// 4
	WORD aIndex;			// 404
};
static_assert(sizeof(SDHP_ANS_EVENT_INVENTORY_LOAD) == 0x406, "SDHP_ANS_EVENT_INVENTORY_LOAD size");

struct SDHP_REQ_EVENT_INVENTORY_SAVE	// C2:E7 (140020B80)
{
	PWMSG_HEAD h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	BYTE dbInventory[EVENT_INVENTORY_DB_SIZE];	// 1A
};
static_assert(sizeof(SDHP_REQ_EVENT_INVENTORY_SAVE) == 0x41A, "SDHP_REQ_EVENT_INVENTORY_SAVE size");

//////////////////////////////////////////////////////////////////////
// E8 MuRummy (27 cards in S22: 24 + special cards)
//////////////////////////////////////////////////////////////////////

#define MAX_MURUMMY_CARD_DS			27
#define MURUMMY_NORMAL_CARD_DS		24
#define MAX_MURUMMY_SCORE_UPDATE_DS	4

struct MURUMMY_CARD_INFO_DS	// 5 bytes
{
	BYTE btColor;			// 0
	BYTE btNumber;			// 1
	BYTE btSlotNum;			// 2
	BYTE btSeq;				// 3
	BYTE btStatus;			// 4
};
static_assert(sizeof(MURUMMY_CARD_INFO_DS) == 5, "MURUMMY_CARD_INFO_DS size");

struct MURUMMY_CARD_UPDATE_DS	// 3 bytes
{
	BYTE btSlotNum;			// 0
	BYTE btSeq;				// 1
	BYTE btStatus;			// 2
};
static_assert(sizeof(MURUMMY_CARD_UPDATE_DS) == 3, "MURUMMY_CARD_UPDATE_DS size");

struct SDHP_REQ_MURUMMY_LOAD	// C1:E8:00 (140020C10)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	WORD aIndex;			// 1A
};
static_assert(sizeof(SDHP_REQ_MURUMMY_LOAD) == 0x1C, "SDHP_REQ_MURUMMY_LOAD size");

struct SDHP_ANS_MURUMMY_LOAD	// C1:E8:00
{
	PBMSG_HEAD2 h;			// 0
	WORD aIndex;			// 4
	WORD wScore;			// 6
	BYTE btResult;			// 8
	BYTE btGameType;		// 9
	BYTE btSpecialCardCnt;	// A
	MURUMMY_CARD_INFO_DS stCardInfo[MAX_MURUMMY_CARD_DS];	// B
};
static_assert(sizeof(SDHP_ANS_MURUMMY_LOAD) == 0x92, "SDHP_ANS_MURUMMY_LOAD size");

struct SDHP_REQ_MURUMMY_INSERT	// C1:E8:01 (140020E40)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	WORD aIndex;			// 1A
	BYTE btGameType;		// 1C
	BYTE btSpecialCardCnt;	// 1D
	MURUMMY_CARD_INFO_DS stCardInfo[MAX_MURUMMY_CARD_DS];	// 1E
};
static_assert(sizeof(SDHP_REQ_MURUMMY_INSERT) == 0xA5, "SDHP_REQ_MURUMMY_INSERT size");

struct SDHP_REQ_MURUMMY_SCORE_UPDATE	// C1:E8:02 (140020F50)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	WORD wScore;			// 1A
	BYTE btGameType;		// 1C
	BYTE btSpecialCardCnt;	// 1D
	BYTE btSpecialMode;		// 1E (1: 4 cards, sequence < 27)
	MURUMMY_CARD_UPDATE_DS stCardUpdate[MAX_MURUMMY_SCORE_UPDATE_DS];	// 1F
};
static_assert(sizeof(SDHP_REQ_MURUMMY_SCORE_UPDATE) == 0x2B, "SDHP_REQ_MURUMMY_SCORE_UPDATE size");

struct SDHP_REQ_MURUMMY_UPDATE	// C1:E8:03 (140021060)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	BYTE btSlotNum;			// 1A
	BYTE btStatus;			// 1B
	BYTE btSequence;		// 1C
};
static_assert(sizeof(SDHP_REQ_MURUMMY_UPDATE) == 0x1D, "SDHP_REQ_MURUMMY_UPDATE size");

struct SDHP_REQ_MURUMMY_DELETE	// C1:E8:04 (1400210C0)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
};
static_assert(sizeof(SDHP_REQ_MURUMMY_DELETE) == 0x1A, "SDHP_REQ_MURUMMY_DELETE size");

struct SDHP_REQ_MURUMMY_SLOT_UPDATE	// C1:E8:05 (140021100)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	MURUMMY_CARD_UPDATE_DS stCardUpdate;	// 1A
};
static_assert(sizeof(SDHP_REQ_MURUMMY_SLOT_UPDATE) == 0x1D, "SDHP_REQ_MURUMMY_SLOT_UPDATE size");

struct SDHP_REQ_MURUMMY_INFO_UPDATE	// C1:E8:06 (140021170)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	WORD wScore;			// 1A
	BYTE btGameType;		// 1C
	BYTE btSpecialCardCnt;	// 1D
	MURUMMY_CARD_UPDATE_DS stCardUpdate[MAX_MURUMMY_CARD_DS];	// 1E
};
static_assert(sizeof(SDHP_REQ_MURUMMY_INFO_UPDATE) == 0x6F, "SDHP_REQ_MURUMMY_INFO_UPDATE size");

struct SDHP_REQ_MURUMMY_LOG	// C1:E8:07 (140021280)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	WORD wScore;			// 1A
};
static_assert(sizeof(SDHP_REQ_MURUMMY_LOG) == 0x1C, "SDHP_REQ_MURUMMY_LOG size");

struct SDHP_REQ_BOMB_GAME_SCORE	// C1:E8:10 (140024830)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	BYTE btPad1A[2];		// 1A
	DWORD dwScore;			// 1C
};
static_assert(sizeof(SDHP_REQ_BOMB_GAME_SCORE) == 0x20, "SDHP_REQ_BOMB_GAME_SCORE size");

//////////////////////////////////////////////////////////////////////
// E9 DailyReward / ExtendedItemOption
//////////////////////////////////////////////////////////////////////

#define DAILY_REWARD_DATA_SIZE	36

struct SDHP_REQ_DAILY_REWARD_LOAD	// C1:E9:00 (14002C660)
{
	PBMSG_HEAD2 h;			// 0
	DWORD dwUserIndex;		// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btPad13;			// 13
	int iCharLevel;			// 14
};
static_assert(sizeof(SDHP_REQ_DAILY_REWARD_LOAD) == 0x18, "SDHP_REQ_DAILY_REWARD_LOAD size");

struct SDHP_ANS_DAILY_REWARD_LOAD	// C1:E9:00
{
	PBMSG_HEAD2 h;			// 0
	DWORD dwUserIndex;		// 4
	BYTE btPad08[11];		// 8 (not written by the dump)
	BYTE btData[DAILY_REWARD_DATA_SIZE];	// 13 daily_reward_data
	BYTE btCurrentMonth;	// 37
	DWORD dwOnlineHours;	// 38
	BYTE btCharLevelCheck;	// 3C IGC_DailyRewardCheckCharLevel Result != 0
	BYTE btCurrentDay;		// 3D
	BYTE btPad3E[2];		// 3E
	DWORD dwDailyHours;		// 40
};
static_assert(sizeof(SDHP_ANS_DAILY_REWARD_LOAD) == 0x44, "SDHP_ANS_DAILY_REWARD_LOAD size");

struct SDHP_REQ_DAILY_REWARD_SAVE	// C1:E9:01 (14002C880)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btData[DAILY_REWARD_DATA_SIZE];	// F
	BYTE btCurrentMonth;	// 33
	DWORD dwOnlineHours;	// 34
	BYTE btCurrentDay;		// 38
	BYTE btPad39[3];		// 39
	DWORD dwDailyHours;		// 3C
};
static_assert(sizeof(SDHP_REQ_DAILY_REWARD_SAVE) == 0x40, "SDHP_REQ_DAILY_REWARD_SAVE size");

struct SDHP_REQ_DAILY_REWARD_LOG	// C1:E9:02 (14002C980)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	char szIP[20];			// 1A
	BYTE btRewardType;		// 2E
	BYTE btRewardLevel;		// 2F
};
static_assert(sizeof(SDHP_REQ_DAILY_REWARD_LOG) == 0x30, "SDHP_REQ_DAILY_REWARD_LOG size");

#define MAX_EXTENDED_ITEM_OPTION	10

struct EXTENDED_ITEM_OPTION_VALUE	// 8 bytes
{
	int OptionId;			// 0
	int Level;				// 4
};

struct EXTENDED_ITEM_OPTION_DS	// 0x59 bytes, record of ExtendedItemOptionLoad (14002D290)
{
	UINT64 ItemSerial;		// 0
	BYTE btCount;			// 8 (highest OptionIndex + 1)
	EXTENDED_ITEM_OPTION_VALUE Option[MAX_EXTENDED_ITEM_OPTION];	// 9
};
static_assert(sizeof(EXTENDED_ITEM_OPTION_DS) == 0x59, "EXTENDED_ITEM_OPTION_DS size");

struct SDHP_EXTENDED_ITEM_OPTION_SAVE	// C2:E9:10 (14002D7C0)
{
	PWMSG_HEAD2 h;			// 0
	UINT64 ItemSerial;		// 5
	BYTE btCount;			// D (max 10)
	EXTENDED_ITEM_OPTION_VALUE Option[MAX_EXTENDED_ITEM_OPTION];	// E (OptionIndex = position)
};
static_assert(sizeof(SDHP_EXTENDED_ITEM_OPTION_SAVE) == 0x5E, "SDHP_EXTENDED_ITEM_OPTION_SAVE size");

struct SDHP_EXTENDED_ITEM_OPTION_LIST	// C2:E9:10 DS->GS (14002D610), records: UINT64 serial, BYTE count, count * {int OptionId, int Level}
{
	PWMSG_HEAD2 h;			// 0
	BYTE btType;			// 5 (0 inventory, 2 warehouse)
	int iUserIndex;			// 6
	WORD wCount;			// A
};
static_assert(sizeof(SDHP_EXTENDED_ITEM_OPTION_LIST) == 0xC, "SDHP_EXTENDED_ITEM_OPTION_LIST size");

struct SDHP_REQ_EXTENDED_ITEM_OPTION_DELETE	// C1:E9:11 (14002D770)
{
	PBMSG_HEAD2 h;			// 0
	UINT64 ItemSerial;		// 4
};
static_assert(sizeof(SDHP_REQ_EXTENDED_ITEM_OPTION_DELETE) == 0xC, "SDHP_REQ_EXTENDED_ITEM_OPTION_DELETE size");

struct SDHP_REQ_EXTENDED_ITEM_OPTION_SERIAL	// C1:E9:12 (14002D930)
{
	PBMSG_HEAD2 h;			// 0
	UINT64 OldSerial;		// 4
	UINT64 NewSerial;		// C
};
static_assert(sizeof(SDHP_REQ_EXTENDED_ITEM_OPTION_SERIAL) == 0x14, "SDHP_REQ_EXTENDED_ITEM_OPTION_SERIAL size");

//////////////////////////////////////////////////////////////////////
// EB AbilityCard
//////////////////////////////////////////////////////////////////////

#define MAX_ABILITY_CARD_DS	530

struct ABILITY_CARD_INFO_DS	// 0x18 bytes
{
	WORD wItemCode;			// 0
	BYTE btPad02[6];		// 2
	UINT64 ItemSerial;		// 8
	BYTE btItemLevel;		// 10
	BYTE btOptionIndex;		// 11
	BYTE btAddOptionIndex;	// 12
	BYTE btPad13;			// 13
	WORD wItemCount;		// 14
	WORD wPos;				// 16
};
static_assert(sizeof(ABILITY_CARD_INFO_DS) == 0x18, "ABILITY_CARD_INFO_DS size");

struct SDHP_REQ_ABILITY_CARD_LOAD	// C1:EB:00 (140029200)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	WORD aIndex;			// 10
};
static_assert(sizeof(SDHP_REQ_ABILITY_CARD_LOAD) == 0x12, "SDHP_REQ_ABILITY_CARD_LOAD size");

struct SDHP_ANS_ABILITY_CARD_LOAD	// C2:EB:00, header of wCount ABILITY_CARD_INFO_DS
{
	PWMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 5
	WORD aIndex;			// 10
	WORD wCount;			// 12
};
static_assert(sizeof(SDHP_ANS_ABILITY_CARD_LOAD) == 0x14, "SDHP_ANS_ABILITY_CARD_LOAD size");

struct SDHP_REQ_ABILITY_CARD_SAVE	// C1:EB:01 (140029400)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btMode;			// F (0 delete, 1 insert/update)
	WORD wItemCode;			// 10
	BYTE btPad12[6];		// 12
	UINT64 ItemSerial;		// 18
	BYTE btItemLevel;		// 20
	BYTE btOptionIndex;		// 21
	BYTE btAddOptionIndex;	// 22
	BYTE btPad23;			// 23
	WORD wItemCount;		// 24
	WORD wPos;				// 26
};
static_assert(sizeof(SDHP_REQ_ABILITY_CARD_SAVE) == 0x28, "SDHP_REQ_ABILITY_CARD_SAVE size");

//////////////////////////////////////////////////////////////////////
// F1 Muun inventory (103 slots), periods and conditions
//////////////////////////////////////////////////////////////////////

#define MUUN_INVENTORY_SLOTS_DS		103
#define MUUN_INVENTORY_DB_SIZE		(MUUN_INVENTORY_SLOTS_DS * 32)
#define MAX_MUUN_CONDITION_DS		3

struct SDHP_REQ_MUUN_INVENTORY_LOAD	// C1:F1:00 (1400203A0)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	WORD aIndex;			// 10
};
static_assert(sizeof(SDHP_REQ_MUUN_INVENTORY_LOAD) == 0x12, "SDHP_REQ_MUUN_INVENTORY_LOAD size");

struct SDHP_ANS_MUUN_INVENTORY_LOAD	// C2:F1:00
{
	PWMSG_HEAD2 h;			// 0
	BYTE dbItems[MUUN_INVENTORY_DB_SIZE];	// 5
	BYTE btUnkCE5;			// CE5 (not written by the dump)
	WORD aIndex;			// CE6
};
static_assert(sizeof(SDHP_ANS_MUUN_INVENTORY_LOAD) == 0xCE8, "SDHP_ANS_MUUN_INVENTORY_LOAD size");

struct SDHP_REQ_MUUN_INVENTORY_SAVE	// C2:F1:01 (140020560)
{
	PWMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 5
	BYTE dbInventory[MUUN_INVENTORY_DB_SIZE];	// 10
};
static_assert(sizeof(SDHP_REQ_MUUN_INVENTORY_SAVE) == 0xCF0, "SDHP_REQ_MUUN_INVENTORY_SAVE size");

struct SDHP_REQ_MUUN_INFO_LOAD	// C1:F1:02 (1400205F0), C1:F1:03 (140020890), C1:F1:05 (1400209A0)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	WORD aIndex;			// 10
};
static_assert(sizeof(SDHP_REQ_MUUN_INFO_LOAD) == 0x12, "SDHP_REQ_MUUN_INFO_LOAD size");

struct SDHP_ANS_MUUN_PERIOD_INFO_SELECT	// C2:F1:02, header of btCount SDHP_MUUN_PERIOD_INFO
{
	PWMSG_HEAD2 h;			// 0
	BYTE btResult;			// 5 (0 query failed)
	WORD aIndex;			// 6
	BYTE btCount;			// 8 (max 103)
	BYTE btPad09;			// 9
};
static_assert(sizeof(SDHP_ANS_MUUN_PERIOD_INFO_SELECT) == 0xA, "SDHP_ANS_MUUN_PERIOD_INFO_SELECT size");

struct SDHP_MUUN_PERIOD_INFO	// 0x18 bytes
{
	WORD wItemType;			// 0
	BYTE btPad02[6];		// 2
	UINT64 Serial;			// 8
	INT64 lExpireDate;		// 10 ExpireDateConvert
};
static_assert(sizeof(SDHP_MUUN_PERIOD_INFO) == 0x18, "SDHP_MUUN_PERIOD_INFO size");

struct SDHP_MUUN_CONDITION_INFO	// 4 bytes
{
	BYTE btConditionType;	// 0 (0xFF unused)
	BYTE btSlotIndex;		// 1
	WORD wValue;			// 2
};
static_assert(sizeof(SDHP_MUUN_CONDITION_INFO) == 4, "SDHP_MUUN_CONDITION_INFO size");

struct SDHP_ANS_MUUN_CONDITION_INFO_LOAD	// C1:F1:03
{
	PBMSG_HEAD2 h;			// 0
	WORD aIndex;			// 4
	SDHP_MUUN_CONDITION_INFO Info[MAX_MUUN_CONDITION_DS];	// 6
};
static_assert(sizeof(SDHP_ANS_MUUN_CONDITION_INFO_LOAD) == 0x12, "SDHP_ANS_MUUN_CONDITION_INFO_LOAD size");

struct SDHP_REQ_MUUN_CONDITION_INFO_SAVE	// C1:F1:04 (140020820)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	SDHP_MUUN_CONDITION_INFO Info[MAX_MUUN_CONDITION_DS];	// 10
};
static_assert(sizeof(SDHP_REQ_MUUN_CONDITION_INFO_SAVE) == 0x1C, "SDHP_REQ_MUUN_CONDITION_INFO_SAVE size");

struct SDHP_REQ_MUUN_PERIOD_INFO_INSERT	// C1:F1:06 (140020780)
{
	PBMSG_HEAD2 h;			// 0
	WORD aIndex;			// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 6
	BYTE btPad11;			// 11
	WORD wItemType;			// 12
	BYTE btPad14[4];		// 14
	UINT64 Serial;			// 18
	DWORD dwItemDuration;	// 20
	BYTE btPad24[4];		// 24
	INT64 lExpireDate;		// 28
};
static_assert(sizeof(SDHP_REQ_MUUN_PERIOD_INFO_INSERT) == 0x30, "SDHP_REQ_MUUN_PERIOD_INFO_INSERT size");

struct SDHP_REQ_MUUN_PERIOD_INFO_UPDATE	// C1:F1:07 (1400207D0)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	WORD aIndex;			// 10
	WORD wItemType;			// 12
	BYTE btPad14[4];		// 14
	UINT64 Serial;			// 18
	char btUsedInfo;		// 20
	BYTE btPad21[7];		// 21
};
static_assert(sizeof(SDHP_REQ_MUUN_PERIOD_INFO_UPDATE) == 0x28, "SDHP_REQ_MUUN_PERIOD_INFO_UPDATE size");

//////////////////////////////////////////////////////////////////////
// F3 Unity Battle Field (Battle Core)
//////////////////////////////////////////////////////////////////////

struct SDHP_REQ_BATTLECORE_USERINFO	// C1:F3:01 (140021900)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szName[MAX_ACCOUNT_LEN + 1];		// 13
	BYTE btPad1E[2];		// 1E
	int iServerCode;		// 20
	int IsUnityBattleFieldServer;	// 24
	BYTE btObserverMode;	// 28
	BYTE btPad29[3];		// 29
};
static_assert(sizeof(SDHP_REQ_BATTLECORE_USERINFO) == 0x2C, "SDHP_REQ_BATTLECORE_USERINFO size");

struct SDHP_ANS_BATTLECORE_USERINFO	// C1:F3:01
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	BYTE btResult;			// 8
	BYTE btRegisterState;	// 9
	BYTE btRegisterMonth;	// A
	BYTE btRegisterDay;		// B
	BYTE btObserverMode;	// C
	BYTE btPad0D[3];		// D
};
static_assert(sizeof(SDHP_ANS_BATTLECORE_USERINFO) == 0x10, "SDHP_ANS_BATTLECORE_USERINFO size");

struct SDHP_REQ_BATTLECORE_REGISTER	// C1:F3:02 (140021A20)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	char szBattleFieldName[MAX_ACCOUNT_LEN + 1];	// 1A
	BYTE btPad25[3];		// 25
	int iUserIndex;			// 28
	WORD ServerCode;		// 2C
	BYTE btRegisterState;	// 2E
	BYTE btRegisterMonth;	// 2F
	BYTE btRegisterDay;		// 30
	BYTE btPad31[3];		// 31
};
static_assert(sizeof(SDHP_REQ_BATTLECORE_REGISTER) == 0x34, "SDHP_REQ_BATTLECORE_REGISTER size");

struct SDHP_ANS_BATTLECORE_REGISTER	// C1:F3:02
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	BYTE btResult;			// 8
	BYTE btPad09;			// 9
	WORD nLeftSec;			// A
};
static_assert(sizeof(SDHP_ANS_BATTLECORE_REGISTER) == 0xC, "SDHP_ANS_BATTLECORE_REGISTER size");

struct SDHP_REQ_BATTLECORE_COPY	// C1:F3:03 (140021B30)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szName[MAX_ACCOUNT_LEN + 1];		// 13
	WORD ServerCode;		// 1E
	BYTE btPromotionCode;	// 20
	BYTE btPad21[3];		// 21
};
static_assert(sizeof(SDHP_REQ_BATTLECORE_COPY) == 0x24, "SDHP_REQ_BATTLECORE_COPY size");

struct SDHP_ANS_BATTLECORE_RESULT	// C1:F3:03 / C1:F3:07
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	BYTE btResult;			// 8
	BYTE btSubResult;		// 9
	BYTE btPad0A[2];		// A
};
static_assert(sizeof(SDHP_ANS_BATTLECORE_RESULT) == 0xC, "SDHP_ANS_BATTLECORE_RESULT size");

struct SDHP_REQ_BATTLECORE_GET_REWARD	// C1:F3:06 (140021E70)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iServerCode;		// 8
	BYTE btBattleKind;		// C
	BYTE btContentsType;	// D
	char szName[MAX_ACCOUNT_LEN + 1];	// E
	BYTE btPad19[3];		// 19
};
static_assert(sizeof(SDHP_REQ_BATTLECORE_GET_REWARD) == 0x1C, "SDHP_REQ_BATTLECORE_GET_REWARD size");

struct SDHP_ANS_BATTLECORE_GET_REWARD	// C1:F3:06
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	BYTE btReturn;			// 8 Result
	BYTE btContentsType;	// 9
	BYTE btCountCCF[4];		// A CCF_Reward_PreLeague/SemiLeague/FinalLeague/LastWinner
	BYTE btCountDSF[4];		// E DSF_Reward_PreLeague/SemiLeague/FinalLeague/LastWinner
	BYTE btCountCC[2];		// 12 CC_Reward_General/LastWinner
	BYTE btCountDSN[14];	// 14 DSN_Reward_Type_1..14
	BYTE btPad22[2];		// 22
};
static_assert(sizeof(SDHP_ANS_BATTLECORE_GET_REWARD) == 0x24, "SDHP_ANS_BATTLECORE_GET_REWARD size");

struct SDHP_REQ_BATTLECORE_CANCEL	// C1:F3:07 (140021D10)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	BYTE btPad1A[2];		// 1A
	int iUserIndex;			// 1C
	WORD ServerCode;		// 20
	BYTE btCanceled;		// 22 (1: answer)
	BYTE btPad23;			// 23
};
static_assert(sizeof(SDHP_REQ_BATTLECORE_CANCEL) == 0x24, "SDHP_REQ_BATTLECORE_CANCEL size");

// Fields in the order of "EXEC IGC_BattleCore_Set_RewardInfo %d, '%s', '%s', %d, %d, %d, %d, %d, %d" (1400221A0); the comments
// give the parameter of the procedure (@ServerKind TINYINT, @AccountID, @Name, @ServerCode SMALLINT, @ContentsType TINYINT,
// @SubContentsType TINYINT, @ItemCode INT, @ItemCount SMALLINT, @TakeState TINYINT) and the GS PMSG_REQ_UBF_SAVE_REWARD_INFO name
struct SDHP_REQ_BATTLECORE_SET_REWARD	// C1:F3:09 (1400221A0)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	BYTE btServerKind;		// 8 @ServerKind: 0 normal server (@Name is the name), 1 BattleCore (@Name is the UniqueKey); GS btBattleCore
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 9 @AccountID
	char szName[MAX_ACCOUNT_LEN + 1];		// 14 @Name
	BYTE btPad1F;			// 1F
	short sServerCode;		// 20 @ServerCode (movsx)
	BYTE btContentsType;	// 22 @ContentsType (IGC_BattleCoreReward.ContentsType); GS btContentsType (UBF_REWARD_KIND)
	BYTE btSubContentsType;	// 23 @SubContentsType (ContentsSubType); GS btSubContentsType
	int iItemCode;			// 24 @ItemCode (ItemCode); GS iItemCode
	BYTE btItemCount;		// 28 @ItemCount (ItemCount); GS btItemCount
	BYTE btTakeState;		// 29 @TakeState (TookState); GS btReserved
	BYTE btPad2A[2];		// 2A
};
static_assert(sizeof(SDHP_REQ_BATTLECORE_SET_REWARD) == 0x2C, "SDHP_REQ_BATTLECORE_SET_REWARD size");

struct SDHP_ANS_BATTLECORE_SET_REWARD	// C1:F3:09
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	BYTE btResult;			// 8 "Result" of the procedure: 0 inserted, 2 no IGC_BattleCoreUser, 3 insert failed (0 also when the query fails)
	BYTE btContentsType;	// 9 ContentsType
	BYTE btSubContentsType;	// A SubContentsType
	BYTE btPad0B;			// B
	int iItemCode;			// C ItemCode
	BYTE btItemCount;		// 10 ItemCount
	BYTE btPad11[3];		// 11
};
static_assert(sizeof(SDHP_ANS_BATTLECORE_SET_REWARD) == 0x14, "SDHP_ANS_BATTLECORE_SET_REWARD size");

struct SDHP_BATTLECORE_COPY_ITEM	// C2:F3:0A / C2:F3:0B (140021C30 / 140021CA0), header of btCount SDHP_BATTLECORE_COPY_ITEM_INFO
{
	PWMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN];	// 5
	BYTE btPad0F;			// F
	int iUserIndex;			// 10
	BYTE btCount;			// 14
	BYTE btPad15[3];		// 15
	int IsUnityBattleFieldServer;	// 18
	int ServerCode;			// 1C
};
static_assert(sizeof(SDHP_BATTLECORE_COPY_ITEM) == 0x20, "SDHP_BATTLECORE_COPY_ITEM size");

struct SDHP_BATTLECORE_COPY_ITEM_INFO	// 0x10 bytes
{
	BYTE btItemPos;			// 0
	BYTE btPad01[7];		// 1
	UINT64 ItemSerial;		// 8
};
static_assert(sizeof(SDHP_BATTLECORE_COPY_ITEM_INFO) == 0x10, "SDHP_BATTLECORE_COPY_ITEM_INFO size");

//////////////////////////////////////////////////////////////////////
// F4 GremoryCase (storages 1 account 50, 2 character 50, 4 personal store 150)
//////////////////////////////////////////////////////////////////////

#define GREMORY_CASE_LIST_LIMIT_ACCOUNT		50
#define GREMORY_CASE_LIST_LIMIT_CHARACTER	50
#define GREMORY_CASE_LIST_LIMIT_PSTORE		150

struct GREMORY_CASE_ITEM_DS	// 0x40 bytes
{
	BYTE btStorageType;		// 0 GCType
	BYTE btRewardSource;	// 1 GiveType
	BYTE btItemType;		// 2
	BYTE btPad03;			// 3
	WORD wItemIndex;		// 4
	BYTE btLevel;			// 6
	BYTE btDurability;		// 7
	BYTE btSkill;			// 8
	BYTE btLuck;			// 9
	BYTE btOption;			// A
	BYTE btSetOption;		// B
	BYTE btExcOption;		// C ItemOptionEx
	BYTE btJOHOption;		// D
	WORD wNewOption;		// E NewOpt
	BYTE btBonusSocketOption;	// 10
	BYTE btSocketOption[5];	// 11
	BYTE btOptSlot[3];		// 16
	BYTE btPad19[3];		// 19
	DWORD dwSerial;			// 1C
	INT64 lRecvDate;		// 20 RecvDateConvert
	INT64 lRecvExpireDate;	// 28 RecvExpireDateConvert
	INT64 lItemExpireDate;	// 30 ItemExpireDateConvert
	UINT64 ItemSerial;		// 38 (personal store only)
};
static_assert(sizeof(GREMORY_CASE_ITEM_DS) == 0x40, "GREMORY_CASE_ITEM_DS size");

struct SDHP_REQ_GREMORY_CASE_LIST	// C1:F4:10 (1400231D0)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	WORD aIndex;			// 1A
};
static_assert(sizeof(SDHP_REQ_GREMORY_CASE_LIST) == 0x1C, "SDHP_REQ_GREMORY_CASE_LIST size");

struct SDHP_ANS_GREMORY_CASE_LIST	// C2:F4:10, header of wCount GREMORY_CASE_ITEM_DS
{
	PWMSG_HEAD2 h;			// 0
	BYTE btResult;			// 5 (1)
	WORD aIndex;			// 6
	WORD wCount;			// 8
};
static_assert(sizeof(SDHP_ANS_GREMORY_CASE_LIST) == 0xA, "SDHP_ANS_GREMORY_CASE_LIST size");

struct SDHP_REQ_GREMORY_CASE_ADD	// C1:F4:00 (140022AE0)
{
	PBMSG_HEAD2 h;			// 0
	WORD aIndex;			// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 6
	char szName[MAX_ACCOUNT_LEN + 1];		// 11
	BYTE btStorageType;		// 1C
	BYTE btRewardSource;	// 1D
	BYTE btItemType;		// 1E
	BYTE btPad1F;			// 1F
	WORD wItemIndex;		// 20
	BYTE btLevel;			// 22
	BYTE btDurability;		// 23
	BYTE btSkill;			// 24
	BYTE btLuck;			// 25
	BYTE btOption;			// 26
	BYTE btSetOption;		// 27
	BYTE btExcOption;		// 28
	BYTE btJOHOption;		// 29
	WORD wNewOption;		// 2A
	BYTE btBonusSocketOption;	// 2C
	BYTE btSocketOption[5];	// 2D
	BYTE btOptSlot[3];		// 32
	BYTE btPad35[3];		// 35
	DWORD dwRecvExpirePeriod;	// 38 (%u)
	DWORD dwItemExpirePeriod;	// 3C (%u)
	INT64 lRecvDate;		// 40
	INT64 lRecvExpireDate;	// 48
	INT64 lItemExpireDate;	// 50
	UINT64 ItemSerial;		// 58 (zen (14,15): stored serial; personal store: item serial)
};
static_assert(sizeof(SDHP_REQ_GREMORY_CASE_ADD) == 0x60, "SDHP_REQ_GREMORY_CASE_ADD size");

struct SDHP_ANS_GREMORY_CASE_ADD	// C1:F4:00
{
	PBMSG_HEAD2 h;			// 0
	WORD aIndex;			// 4
	BYTE btResult;			// 6
	BYTE btStorageType;		// 7
	BYTE btRewardSource;	// 8
	BYTE btItemType;		// 9
	WORD wItemIndex;		// A
	BYTE btLevel;			// C
	BYTE btDurability;		// D
	BYTE btSkill;			// E
	BYTE btLuck;			// F
	BYTE btOption;			// 10
	BYTE btSetOption;		// 11
	BYTE btExcOption;		// 12
	BYTE btJOHOption;		// 13
	WORD wNewOption;		// 14
	BYTE btBonusSocketOption;	// 16
	BYTE btSocketOption[5];	// 17
	BYTE btOptSlot[3];		// 1C
	BYTE btPad1F;			// 1F
	DWORD dwSerial;			// 20
	BYTE btPad24[4];		// 24
	INT64 lRecvDate;		// 28
	INT64 lRecvExpireDate;	// 30
	INT64 lItemExpireDate;	// 38
	UINT64 ItemSerial;		// 40
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// SDK +0x48: identity echoed from the existing request
	char szName[MAX_ACCOUNT_LEN + 1];		// SDK +0x53: character, reply94 bytes; original prefix72
};

struct SDHP_REQ_GREMORY_CASE_USE	// C1:F4:01 expire (140022E10), F4:02 receive (140022F50), F4:04 delete oldest (140023090)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];		// F
	WORD aIndex;			// 1A
	BYTE btStorageType;		// 1C
	BYTE btItemType;		// 1D
	WORD wItemIndex;		// 1E
	BYTE btLevel;			// 20
	BYTE btPad21[7];		// 21
	UINT64 Serial;			// 28 @ItemSerial (column Serial), formatted with %u (low 32 bits) by 140022E10 / 140022F50
	INT64 lRecvDate;		// 30 @RecvDate (RecvDateConvert), %u
	BYTE btUsedInfo;		// 38 @UsedInfo (last %d of IGC_GremoryCaseDelete / IGC_GremoryCaseItemRecv): 2 expired, 3 deleted; GS btUsedInfo
	BYTE btPad39[7];		// 39
	UINT64 ItemSerial;		// 40 not used by the query, returned in the answer (GS i64Param)
};
static_assert(sizeof(SDHP_REQ_GREMORY_CASE_USE) == 0x48, "SDHP_REQ_GREMORY_CASE_USE size");

struct SDHP_ANS_GREMORY_CASE_USE	// C1:F4:01 / 02 / 04
{
	PBMSG_HEAD2 h;			// 0
	WORD aIndex;			// 4
	BYTE btResult;			// 6
	BYTE btItemType;		// 7
	WORD wItemIndex;		// 8
	BYTE btLevel;			// A
	BYTE btPad0B[5];		// B
	UINT64 Serial;			// 10
	INT64 lRecvDate;		// 18
	UINT64 ItemSerial;		// 20
};
static_assert(sizeof(SDHP_ANS_GREMORY_CASE_USE) == 0x28, "SDHP_ANS_GREMORY_CASE_USE size");

//////////////////////////////////////////////////////////////////////
// F6 MuQuest / GuideQuest (9.5 QuestExp)
//////////////////////////////////////////////////////////////////////

#define MAX_QUEST_INFO_DS	500

struct MU_QUEST_INFO_DS	// 0x10 bytes
{
	WORD wQuestId;			// 0 quest_id
	BYTE btState;			// 2 state
	BYTE btPad03;			// 3
	WORD wObjective;		// 4 objective
	BYTE btPad06[2];		// 6
	INT64 lDate;			// 8 date
};
static_assert(sizeof(MU_QUEST_INFO_DS) == 0x10, "MU_QUEST_INFO_DS size");

struct GUIDE_QUEST_INFO_DS	// 0x18 bytes
{
	WORD wQuestId;			// 0 quest_id
	BYTE btPad02[2];		// 2
	DWORD dwCount;			// 4 count
	BYTE btState;			// 8 state
	BYTE btPad09[7];		// 9
	INT64 lDate;			// 10 date
};
static_assert(sizeof(GUIDE_QUEST_INFO_DS) == 0x18, "GUIDE_QUEST_INFO_DS size");

struct SDHP_REQ_QUEST_INFO_LOAD	// C1:F6:00 (140025AD0), C1:F6:10 (140025D30)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iCharacterId;		// 8
};
static_assert(sizeof(SDHP_REQ_QUEST_INFO_LOAD) == 0xC, "SDHP_REQ_QUEST_INFO_LOAD size");

struct SDHP_ANS_QUEST_INFO_LOAD	// C2:F6:00 / C2:F6:10, header of iCount entries
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05[3];		// 5
	int iUserIndex;			// 8
	int iCharacterId;		// C
	int iCount;				// 10
};
static_assert(sizeof(SDHP_ANS_QUEST_INFO_LOAD) == 0x14, "SDHP_ANS_QUEST_INFO_LOAD size");

struct SDHP_REQ_QUEST_INFO_SAVE	// C2:F6:01 (140025C80), C2:F6:11 (140025EF0), header of iCount entries
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05[3];		// 5
	int iCharacterId;		// 8
	int iCount;				// C
};
static_assert(sizeof(SDHP_REQ_QUEST_INFO_SAVE) == 0x10, "SDHP_REQ_QUEST_INFO_SAVE size");

struct SDHP_REQ_QUEST_INFO_DELETE	// C1:F6:02 (140025D00), C1:F6:12 (140025F70)
{
	PBMSG_HEAD2 h;			// 0
	int iCharacterId;		// 4
	WORD wQuestId;			// 8
	BYTE btPad0A[2];		// A
};
static_assert(sizeof(SDHP_REQ_QUEST_INFO_DELETE) == 0xC, "SDHP_REQ_QUEST_INFO_DELETE size");

//////////////////////////////////////////////////////////////////////
// F8 Arca Battle / Acheron Guardian
//////////////////////////////////////////////////////////////////////

struct SDHP_REQ_ARCA_GUILD_JOIN	// C1:F8:30 (14001D990), C1:F8:32 (14001DA40)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4 guild master (30) / character (32)
	char szGuildName[MAX_GUILD_LEN + 1];	// F
	DWORD dwGuild;			// 18
	WORD wNumber;			// 1C
	BYTE btPad1E[2];		// 1E
};
static_assert(sizeof(SDHP_REQ_ARCA_GUILD_JOIN) == 0x20, "SDHP_REQ_ARCA_GUILD_JOIN size");

struct SDHP_ANS_ARCA_RESULT	// C1:F8:31 / 33 / 2B
{
	PBMSG_HEAD2 h;			// 0
	BYTE btResult;			// 4
	BYTE btPad05;			// 5
	WORD wNumber;			// 6
};
static_assert(sizeof(SDHP_ANS_ARCA_RESULT) == 8, "SDHP_ANS_ARCA_RESULT size");

struct SDHP_REQ_ARCA_ENTER	// C1:F8:34 (14001DAF0)
{
	PBMSG_HEAD2 h;			// 0
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btEnterSeq;		// F
	WORD wNumber;			// 10
};
static_assert(sizeof(SDHP_REQ_ARCA_ENTER) == 0x12, "SDHP_REQ_ARCA_ENTER size");

struct SDHP_ANS_ARCA_ENTER	// C1:F8:35
{
	PBMSG_HEAD2 h;			// 0
	BYTE btResult;			// 4
	BYTE btEnterSeq;		// 5
	WORD wNumber;			// 6
};
static_assert(sizeof(SDHP_ANS_ARCA_ENTER) == 8, "SDHP_ANS_ARCA_ENTER size");

#define MAX_ARCA_WIN_GUILD_DS	5

struct ARCA_WIN_GUILD_INFO_DS	// 0x14 bytes
{
	char szGuildName[MAX_GUILD_LEN + 1];	// 0
	BYTE btPad09[3];		// 9
	DWORD dwGuild;			// C
	WORD wOccupyObelisk;	// 10
	WORD wObeliskGroup;		// 12
};
static_assert(sizeof(ARCA_WIN_GUILD_INFO_DS) == 0x14, "ARCA_WIN_GUILD_INFO_DS size");

struct SDHP_REQ_ARCA_WIN_GUILD_INSERT	// C1:F8:38 (14001DBA0)
{
	PBMSG_HEAD2 h;			// 0
	BYTE btGuildCnt;		// 4
	BYTE btPad05;			// 5
	WORD wMapSvrNum;		// 6
	ARCA_WIN_GUILD_INFO_DS stInfo[MAX_ARCA_WIN_GUILD_DS];	// 8
};
static_assert(sizeof(SDHP_REQ_ARCA_WIN_GUILD_INSERT) == 0x6C, "SDHP_REQ_ARCA_WIN_GUILD_INSERT size");

struct SDHP_ANS_ARCA_WIN_GUILD_INFO	// C1:F8:3A
{
	PBMSG_HEAD2 h;			// 0
	BYTE btGuildCnt;		// 4
	BYTE btPad05[3];		// 5
	ARCA_WIN_GUILD_INFO_DS stInfo[MAX_ARCA_WIN_GUILD_DS];	// 8
};
static_assert(sizeof(SDHP_ANS_ARCA_WIN_GUILD_INFO) == 0x6C, "SDHP_ANS_ARCA_WIN_GUILD_INFO size");

struct SDHP_REQ_ARCA_MAPSVR	// C1:F8:3E (14001DF70), 41, 47, F0 (btValue: proc state / play)
{
	PBMSG_HEAD2 h;			// 0
	WORD wMapSvrNum;		// 4
	BYTE btValue;			// 6
	BYTE btPad07;			// 7
};
static_assert(sizeof(SDHP_REQ_ARCA_MAPSVR) == 8, "SDHP_REQ_ARCA_MAPSVR size");

struct SDHP_ARCA_GM_COMMAND	// ARCACMD: C1:F8:56 GS -> DS, C1:F8:57 DS -> GS
{
	PBMSG_HEAD2 h;			// 0
	WORD wMapSvrNum;		// 4
	BYTE btCmd;				// 6
	BYTE btState;			// 7
};
static_assert(sizeof(SDHP_ARCA_GM_COMMAND) == 8, "SDHP_ARCA_GM_COMMAND size");

struct SDHP_ANS_ARCA_PROC_STATE	// C1:F8:40 / C1:F8:F1 (Acheron play)
{
	PBMSG_HEAD2 h;			// 0
	BYTE btValue;			// 4
};
static_assert(sizeof(SDHP_ANS_ARCA_PROC_STATE) == 5, "SDHP_ANS_ARCA_PROC_STATE size");

#define MAX_ARCA_GUILD_NAMES_DS	6

struct ARCA_GUILD_UNDER_MEMBER_DS	// 10 bytes
{
	BYTE btGuildMemberCnt;	// 0
	char szGuildName[MAX_GUILD_LEN + 1];	// 1
};

struct SDHP_ANS_ARCA_JOIN_MEMBER_UNDER	// C1:F8:42
{
	PBMSG_HEAD2 h;			// 0
	BYTE btGuildCnt;		// 4
	ARCA_GUILD_UNDER_MEMBER_DS stInfo[MAX_ARCA_GUILD_NAMES_DS];	// 5
};
static_assert(sizeof(SDHP_ANS_ARCA_JOIN_MEMBER_UNDER) == 0x41, "SDHP_ANS_ARCA_JOIN_MEMBER_UNDER size");

struct SDHP_REQ_ARCA_JOIN_CANCEL	// C1:F8:43 (14001E2A0)
{
	PBMSG_HEAD2 h;			// 0
	BYTE btMinGuildMemNum;	// 4
	BYTE btPad05;			// 5
	WORD wMapSvrNum;		// 6
};
static_assert(sizeof(SDHP_REQ_ARCA_JOIN_CANCEL) == 8, "SDHP_REQ_ARCA_JOIN_CANCEL size");

struct SDHP_ANS_ARCA_JOIN_CANCEL	// C1:F8:44
{
	PBMSG_HEAD2 h;			// 0
	BYTE btGuildCnt;		// 4
	char szGuildNames[MAX_ARCA_GUILD_NAMES_DS][MAX_GUILD_LEN + 1];	// 5
};
static_assert(sizeof(SDHP_ANS_ARCA_JOIN_CANCEL) == 0x3B, "SDHP_ANS_ARCA_JOIN_CANCEL size");

struct SDHP_REQ_ARCA_REG_MEMBER_CNT	// C1:F8:45 (14001E4B0)
{
	PBMSG_HEAD2 h;			// 0
	int iIndex;				// 4
	int iGuildNumber;		// 8
};
static_assert(sizeof(SDHP_REQ_ARCA_REG_MEMBER_CNT) == 0xC, "SDHP_REQ_ARCA_REG_MEMBER_CNT size");

struct SDHP_ANS_ARCA_REG_MEMBER_CNT	// C1:F8:46
{
	PBMSG_HEAD2 h;			// 0
	WORD wNumber;			// 4
	BYTE btRegMemCnt;		// 6
	BYTE btPad07;			// 7
};
static_assert(sizeof(SDHP_ANS_ARCA_REG_MEMBER_CNT) == 8, "SDHP_ANS_ARCA_REG_MEMBER_CNT size");

struct SDHP_REQ_ARCA_GUILD_NUMBER	// C1:F8:4D (14001E5E0), 51, 53, 54
{
	PBMSG_HEAD2 h;			// 0
	WORD wNumber;			// 4
	BYTE btPad06[2];		// 6
	DWORD dwGuildNum;		// 8
};
static_assert(sizeof(SDHP_REQ_ARCA_GUILD_NUMBER) == 0xC, "SDHP_REQ_ARCA_GUILD_NUMBER size");

struct SDHP_ANS_ARCA_MARK_CNT	// C1:F8:4E
{
	PBMSG_HEAD2 h;			// 0
	BYTE btResult;			// 4
	BYTE btPad05;			// 5
	WORD wNumber;			// 6
	DWORD dwMarkCnt;		// 8
};
static_assert(sizeof(SDHP_ANS_ARCA_MARK_CNT) == 0xC, "SDHP_ANS_ARCA_MARK_CNT size");

struct SDHP_REQ_ARCA_MARK_REG	// C1:F8:4F (14001E6A0)
{
	PBMSG_HEAD2 h;			// 0
	WORD wNumber;			// 4
	char szGuildMaster[MAX_ACCOUNT_LEN + 1];	// 6
	char szGuildName[MAX_GUILD_LEN + 1];	// 11
	BYTE btPad1A[2];		// 1A
	DWORD dwMarkCnt;		// 1C
	DWORD dwGuildNum;		// 20
};
static_assert(sizeof(SDHP_REQ_ARCA_MARK_REG) == 0x24, "SDHP_REQ_ARCA_MARK_REG size");

struct SDHP_ANS_ARCA_MARK_REG	// C1:F8:50
{
	PBMSG_HEAD2 h;			// 0
	WORD wNumber;			// 4
	BYTE btPad06[2];		// 6
};
static_assert(sizeof(SDHP_ANS_ARCA_MARK_REG) == 8, "SDHP_ANS_ARCA_MARK_REG size");

struct ARCA_MARK_TOP_RANK_DS	// 0x10 bytes
{
	BYTE btRank;			// 0
	char szGuildName[MAX_GUILD_LEN + 1];	// 1
	BYTE btPad0A[2];		// A
	DWORD dwMarkCnt;		// C
};
static_assert(sizeof(ARCA_MARK_TOP_RANK_DS) == 0x10, "ARCA_MARK_TOP_RANK_DS size");

struct SDHP_ANS_ARCA_MARK_RANK	// C1:F8:52
{
	PBMSG_HEAD2 h;			// 0
	WORD wNumber;			// 4
	BYTE btRank;			// 6
	BYTE btPad07;			// 7
	DWORD dwMarkCnt;		// 8
	BYTE btGuildCnt;		// C
	BYTE btPad0D[3];		// D
	ARCA_MARK_TOP_RANK_DS stTopRank[MAX_ARCA_GUILD_NAMES_DS];	// 10
};
static_assert(sizeof(SDHP_ANS_ARCA_MARK_RANK) == 0x70, "SDHP_ANS_ARCA_MARK_RANK size");

struct SDHP_REQ_ARCA_MARK_REG_SET	// C1:F8:FD (14001EC30)
{
	PBMSG_HEAD2 h;			// 0
	DWORD dwGuildNum;		// 4
	DWORD dwMarkCnt;		// 8
};
static_assert(sizeof(SDHP_REQ_ARCA_MARK_REG_SET) == 0xC, "SDHP_REQ_ARCA_MARK_REG_SET size");

#define MAX_ARCA_ALL_GUILD_MARK_DS	250

struct ARCA_GUILD_MARK_DS	// 0x10 bytes
{
	char szGuildName[MAX_GUILD_LEN + 1];	// 0
	BYTE btPad09[3];		// 9
	DWORD dwMarkCnt;		// C
};
static_assert(sizeof(ARCA_GUILD_MARK_DS) == 0x10, "ARCA_GUILD_MARK_DS size");

struct SDHP_ANS_ARCA_ALL_GUILD_MARK_CNT	// C2:F8:FC (answer of C2:F8:FB 14001EAA0), header of wGuildCnt ARCA_GUILD_MARK_DS
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05;			// 5
	WORD wGuildCnt;			// 6
};
static_assert(sizeof(SDHP_ANS_ARCA_ALL_GUILD_MARK_CNT) == 8, "SDHP_ANS_ARCA_ALL_GUILD_MARK_CNT size");

//////////////////////////////////////////////////////////////////////
// F9 Chaos Castle Final
//////////////////////////////////////////////////////////////////////

#define MAX_CCF_RANK_DS	50

struct SDHP_REQ_CCF_SAVE	// C1:F9:A1 (14001FFD0)
{
	PBMSG_HEAD2 h;			// 0
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	int nPoint;				// 10
	int nCharClass;			// 14
	int nCharLevel;			// 18
	BYTE btPad1C[4];		// 1C
	UINT64 nCharExp;		// 20
	BYTE byCCFType;			// 28
	BYTE btPad29[7];		// 29
};
static_assert(sizeof(SDHP_REQ_CCF_SAVE) == 0x30, "SDHP_REQ_CCF_SAVE size");

struct SDHP_REQ_CCF_PERMISSION	// C1:F9:A2 (140020030)
{
	PBMSG_HEAD2 h;			// 0
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE byCCFType;			// F
	int nIndex;				// 10
};
static_assert(sizeof(SDHP_REQ_CCF_PERMISSION) == 0x14, "SDHP_REQ_CCF_PERMISSION size");

struct SDHP_ANS_CCF_PERMISSION	// C1:F9:A3 (sic)
{
	PBMSG_HEAD2 h;			// 0
	int nResult;			// 4
	int nIndex;				// 8
};
static_assert(sizeof(SDHP_ANS_CCF_PERMISSION) == 0xC, "SDHP_ANS_CCF_PERMISSION size");

struct SDHP_REQ_CCF_TYPE	// C1:F9:A3 (1400200F0) rank, C1:F9:A4 (140020270) renew
{
	PBMSG_HEAD2 h;			// 0
	BYTE byCCFType;			// 4
};
static_assert(sizeof(SDHP_REQ_CCF_TYPE) == 5, "SDHP_REQ_CCF_TYPE size");

struct CCF_RANK_INFO_DS	// 0x10 bytes
{
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 0 mName
	BYTE byRank;			// B mRank
	int nPoint;				// C mPoint
};
static_assert(sizeof(CCF_RANK_INFO_DS) == 0x10, "CCF_RANK_INFO_DS size");

struct SDHP_ANS_CCF_RANK	// C2:F5 (answer of F9:A3)
{
	PWMSG_HEAD h;			// 0
	BYTE byUserCnt;			// 4
	BYTE btPad05[3];		// 5
	CCF_RANK_INFO_DS RankingInfo[MAX_CCF_RANK_DS];	// 8
};
static_assert(sizeof(SDHP_ANS_CCF_RANK) == 0x328, "SDHP_ANS_CCF_RANK size");

struct SDHP_REQ_CCF_INFO_ALL_SERVER	// C1:F9:A5 (1400202B0)
{
	PBMSG_HEAD2 h;			// 0
	int nMin;				// 4
	int nType;				// 8
	WORD wMapSvrNum;		// C
	BYTE btPad0E[2];		// E
};
static_assert(sizeof(SDHP_REQ_CCF_INFO_ALL_SERVER) == 0x10, "SDHP_REQ_CCF_INFO_ALL_SERVER size");

struct SDHP_ANS_CCF_INFO_ALL_SERVER	// C1:F9:A4 (multicast)
{
	PBMSG_HEAD2 h;			// 0
	int nMin;				// 4
	int nType;				// 8
};
static_assert(sizeof(SDHP_ANS_CCF_INFO_ALL_SERVER) == 0xC, "SDHP_ANS_CCF_INFO_ALL_SERVER size");

//////////////////////////////////////////////////////////////////////
// FA CtlCode, FB SecCode / ILC
//////////////////////////////////////////////////////////////////////

struct SDHP_REQ_SET_CTLCODE	// C1:FA (14001D3B0)
{
	PBMSG_HEAD h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 3
	BYTE btCtlCode;			// E
};
static_assert(sizeof(SDHP_REQ_SET_CTLCODE) == 0xF, "SDHP_REQ_SET_CTLCODE size");

struct SDHP_REQ_ACCOUNT_LOCK_CODE	// C1:FB:00 SecCode (14001D3E0), C1:FB:01 ILC (14001D450)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	int iCode;				// 10
};
static_assert(sizeof(SDHP_REQ_ACCOUNT_LOCK_CODE) == 0x14, "SDHP_REQ_ACCOUNT_LOCK_CODE size");

//////////////////////////////////////////////////////////////////////
// FC Devil Square Final (9.5 head FD)
//////////////////////////////////////////////////////////////////////

struct SDHP_REQ_DSF_CAN_PARTY_ENTER	// C1:FC:00 (1400222D0)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	char szAccountID1[MAX_ACCOUNT_LEN + 1];	// 8
	char szUserName1[MAX_ACCOUNT_LEN + 1];	// 13
	char szAccountID2[MAX_ACCOUNT_LEN + 1];	// 1E
	char szUserName2[MAX_ACCOUNT_LEN + 1];	// 29
	BYTE btDSFType;			// 34
	BYTE btPad35[3];		// 35
};
static_assert(sizeof(SDHP_REQ_DSF_CAN_PARTY_ENTER) == 0x38, "SDHP_REQ_DSF_CAN_PARTY_ENTER size");

struct SDHP_ANS_DSF_CAN_PARTY_ENTER	// C1:FC:00
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	BYTE btCount;			// 8 EnterCount
	BYTE btResult;			// 9 Result
	BYTE btPad0A[2];		// A
};
static_assert(sizeof(SDHP_ANS_DSF_CAN_PARTY_ENTER) == 0xC, "SDHP_ANS_DSF_CAN_PARTY_ENTER size");

struct SDHP_REQ_DSF_SAVE_PARTY_POINT	// C1:FC:02 (1400223B0)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID1[MAX_ACCOUNT_LEN + 1];	// 4
	char szUserName1[MAX_ACCOUNT_LEN + 1];	// F
	BYTE btPad1A[2];		// 1A
	int nUserLevel1;		// 1C
	char szAccountID2[MAX_ACCOUNT_LEN + 1];	// 20
	char szUserName2[MAX_ACCOUNT_LEN + 1];	// 2B
	BYTE btPad36[2];		// 36
	int nUserLevel2;		// 38
	int nDSFType;			// 3C
	int nPoint;				// 40
	BYTE btEnterCnt;		// 44
	BYTE btPad45[3];		// 45
};
static_assert(sizeof(SDHP_REQ_DSF_SAVE_PARTY_POINT) == 0x48, "SDHP_REQ_DSF_SAVE_PARTY_POINT size");

struct SDHP_REQ_DSF_TYPE	// C1:FC:03 renew (140022430), C1:FC:05 go final party (1400224A0)
{
	PBMSG_HEAD2 h;			// 0
	BYTE btDSFType;			// 4
};
static_assert(sizeof(SDHP_REQ_DSF_TYPE) == 5, "SDHP_REQ_DSF_TYPE size");

struct SDHP_ANS_DSF_PARTY_RANK_RENEW	// C1:FC:03
{
	PBMSG_HEAD2 h;			// 0
	BYTE btResult;			// 4 (1)
};
static_assert(sizeof(SDHP_ANS_DSF_PARTY_RANK_RENEW) == 5, "SDHP_ANS_DSF_PARTY_RANK_RENEW size");

struct SDHP_ANS_DSF_GO_FINAL_PARTY	// C2:FC:05, header of btPartyCnt DSF_FINAL_PARTY_DS
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPartyCnt;		// 5
	BYTE btDSFType;			// 6
};
static_assert(sizeof(SDHP_ANS_DSF_GO_FINAL_PARTY) == 7, "SDHP_ANS_DSF_GO_FINAL_PARTY size");

struct DSF_FINAL_PARTY_DS	// 0x28 bytes
{
	char szUserName1[MAX_ACCOUNT_LEN + 1];	// 0
	char szUserName2[MAX_ACCOUNT_LEN + 1];	// B
	WORD wServerCode1;		// 16
	WORD wServerCode2;		// 18
	BYTE btRank;			// 1A
	BYTE btDSFType;			// 1B
	int iPoint;				// 1C
	int iEnterYear;			// 20
	BYTE btEnterMonth;		// 24
	BYTE btEnterDay;		// 25
	BYTE btPad26[2];		// 26
};
static_assert(sizeof(DSF_FINAL_PARTY_DS) == 0x28, "DSF_FINAL_PARTY_DS size");

//////////////////////////////////////////////////////////////////////
// FD LuaQuery
//////////////////////////////////////////////////////////////////////

#define LUA_QUERY_MAX_COLUMNS	100
#define LUA_QUERY_MAX_ROWS		32
#define LUA_QUERY_MAX_DATA		0xFFE7

struct SDHP_REQ_LUA_QUERY	// C2:FD (14002CD90), the statement follows the header
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05[3];		// 5
	DWORD dwParam1;			// 8 (returned)
	DWORD dwParam2;			// C (returned)
	char szQuery[1];		// 10
};

struct SDHP_ANS_LUA_QUERY	// C2:FD:00, header of btRowCount * btColCount LUA_QUERY_CELL
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05[3];		// 5
	DWORD dwParam1;			// 8
	DWORD dwParam2;			// C
	BYTE btResult;			// 10 (0 error, 1 ok)
	BYTE btLast;			// 11 (1 last packet of the result)
	BYTE btRowCount;		// 12
	BYTE btColCount;		// 13
	BYTE btPacketIndex;		// 14
	BYTE btPad15[3];		// 15
};
static_assert(sizeof(SDHP_ANS_LUA_QUERY) == 0x18, "SDHP_ANS_LUA_QUERY size");

struct LUA_QUERY_CELL	// 0x5F bytes
{
	char szColName[30];		// 0
	BYTE btValueType;		// 1E CQuery::GetValueType
	char szValue[64];		// 1F
};
static_assert(sizeof(LUA_QUERY_CELL) == 0x5F, "LUA_QUERY_CELL size");

//////////////////////////////////////////////////////////////////////
// FE MonsterKillCount / PlayerKiller log
//////////////////////////////////////////////////////////////////////

#define MAX_MONSTER_KILL_COUNT_DS	1024

struct MONSTER_KILL_COUNT_DS	// 8 bytes
{
	int iMonsterId;			// 0
	int iKillCount;			// 4
};

struct SDHP_REQ_MONSTER_KILL_COUNT_LOAD	// C1:FE:00 (14001D4C0)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iCharacterId;		// 8
};
static_assert(sizeof(SDHP_REQ_MONSTER_KILL_COUNT_LOAD) == 0xC, "SDHP_REQ_MONSTER_KILL_COUNT_LOAD size");

struct SDHP_ANS_MONSTER_KILL_COUNT_LOAD	// C2:FE:00, header of iCount MONSTER_KILL_COUNT_DS
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05[3];		// 5
	int iUserIndex;			// 8
	int iCharacterId;		// C
	int iCount;				// 10
};
static_assert(sizeof(SDHP_ANS_MONSTER_KILL_COUNT_LOAD) == 0x14, "SDHP_ANS_MONSTER_KILL_COUNT_LOAD size");

struct SDHP_REQ_MONSTER_KILL_COUNT_SAVE	// C2:FE:01 (14001D640), header of iCount MONSTER_KILL_COUNT_DS
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05[3];		// 5
	int iCharacterId;		// 8
	int iCount;				// C
};
static_assert(sizeof(SDHP_REQ_MONSTER_KILL_COUNT_SAVE) == 0x10, "SDHP_REQ_MONSTER_KILL_COUNT_SAVE size");

struct SDHP_REQ_PLAYER_KILLER_SAVE	// C1:FE:10 (14001D6B0)
{
	PBMSG_HEAD2 h;			// 0
	char szVictim[MAX_ACCOUNT_LEN + 1];	// 4
	char szKiller[MAX_ACCOUNT_LEN + 1];	// F
	BYTE btServerType;		// 1A
	BYTE btPad1B;			// 1B
	WORD wServerCode;		// 1C
	WORD wMapNumber;		// 1E
};
static_assert(sizeof(SDHP_REQ_PLAYER_KILLER_SAVE) == 0x20, "SDHP_REQ_PLAYER_KILLER_SAVE size");

//////////////////////////////////////////////////////////////////////
// C3 miscellaneous (S22)
//////////////////////////////////////////////////////////////////////

struct SDHP_DISCONNECT_OTHER_CHANNEL	// C1:C3:04 (1400226C0), relayed to the map server group
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	WORD wMapSvrGroup;		// 10
};
static_assert(sizeof(SDHP_DISCONNECT_OTHER_CHANNEL) == 0x12, "SDHP_DISCONNECT_OTHER_CHANNEL size");

struct SDHP_REQ_DUEL_LOG	// C1:C3:11 (1400257F0)
{
	PBMSG_HEAD2 h;			// 0
	char szPlayer1[MAX_ACCOUNT_LEN + 1];	// 4
	char szPlayer2[MAX_ACCOUNT_LEN + 1];	// F
	BYTE btScore1;			// 1A
	BYTE btScore2;			// 1B
	BYTE btWinner;			// 1C
};
static_assert(sizeof(SDHP_REQ_DUEL_LOG) == 0x1D, "SDHP_REQ_DUEL_LOG size");

struct SDHP_GRAND_RESET_REWARD	// C1:C3:12 GS->DS save (140026790) and DS->GS load (140026620)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iCharacterId;		// 8
	int iAllStats;			// C
	int iStrength;			// 10
	int iDexterity;			// 14
	int iVitality;			// 18
	int iEnergy;			// 1C
	int iBonusCoin;			// 20
};
static_assert(sizeof(SDHP_GRAND_RESET_REWARD) == 0x24, "SDHP_GRAND_RESET_REWARD size");

struct SDHP_SERVER_RELAY_VALUE	// C1:C3:20 (140026800): GS -> DS -> map server kind 3 of the same group
{
	PBMSG_HEAD2 h;			// 0
	int iServerCode;		// 4 (answer: server code of the sender)
	int iValue;				// 8
};
static_assert(sizeof(SDHP_SERVER_RELAY_VALUE) == 0xC, "SDHP_SERVER_RELAY_VALUE size");

struct SDHP_SERVER_RELAY_DATA	// C1:C3:21 (1400268E0): GS -> DS -> server iServerCode of the same group
{
	PBMSG_HEAD2 h;			// 0
	int iServerCode;		// 4
	DWORD dwData[6];		// 8
};
static_assert(sizeof(SDHP_SERVER_RELAY_DATA) == 0x20, "SDHP_SERVER_RELAY_DATA size");

struct SDHP_PK_CLEAR_COOLDOWN	// C1:C3:30 GS->DS save (1400269E0) and DS->GS load (140026A20)
{
	PBMSG_HEAD2 h;			// 0
	int iUnk04;				// 4
	int iIndex;				// 8 (save: character id, load answer: user index)
	BYTE btPad0C[4];		// C
	INT64 lEpoch;			// 10
};
static_assert(sizeof(SDHP_PK_CLEAR_COOLDOWN) == 0x18, "SDHP_PK_CLEAR_COOLDOWN size");

struct SDHP_LIMITED_USE_COMMAND	// C1:C3:40 load (140026B10), C1:C3:41 increment (140026C20)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iCmdId;				// 8
	int iCharacterId;		// C
	int iMembGuid;			// 10
	int iUseCount;			// 14 (answer)
	int iType;				// 18 (0: by memb_guid, else by character_id)
};
static_assert(sizeof(SDHP_LIMITED_USE_COMMAND) == 0x1C, "SDHP_LIMITED_USE_COMMAND size");

struct SDHP_VALUE_LIMIT	// C1:C3:42 DS->GS load (140026C50), C1:C3:43 GS->DS save (140026D70)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iKind;				// 8
	int iCharacterId;		// C
	int iValue;				// 10
};
static_assert(sizeof(SDHP_VALUE_LIMIT) == 0x14, "SDHP_VALUE_LIMIT size");

// C1:C3:50 DS->GS load/broadcast; C1:C3:53 GS->DS save. Original DS 140027F30/140028080.
// Three signed INT values; final four bytes are reserved, not LastSiegeDate (which stays DB-only).
struct SDHP_ICE_WIND_CASTLE_DATA
{
	PBMSG_HEAD2 h;			// C1:C3:50 or C1:C3:53
	int iCastleState;		// 4
	int iOwnerGuildNumber;	// 8
	int iOccupied;			// C
	BYTE btPad10[4];		// 10: reserved, emitted as zero by the SDK
};

// Physical C2:51 capacity: 12 prefix bytes plus 16380 signed INT guild numbers = 65532 bytes.
// This is a packet capacity, not an event registration limit. No partial list is authoritative.
#define MAX_ICE_WIND_REG_GUILD	16380

struct SDHP_ANS_ICE_WIND_GUILD_LIST
{
	PWMSG_HEAD2 h;			// C2:C3:51 DS->GS, original DS 140027E20
	BYTE btPad05;			// 5: reserved
	WORD wCount;			// 6: number of trailing signed INT guild numbers
	BYTE btPad08[4];		// 8: reserved
};

struct SDHP_REQ_ICE_WIND_GUILD_REGISTER
{
	PBMSG_HEAD2 h;			// C1:C3:52 GS->DS, original DS 140027D70
	int iGuildNumber;		// 4
};

struct SDHP_CHARACTER_NAME_DS	// C1:C3:60 divorce (140028170), C1:C3:61 -> C3:62 broadcast (140028190)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
};
static_assert(sizeof(SDHP_CHARACTER_NAME_DS) == 0xF, "SDHP_CHARACTER_NAME_DS size");

#define HUNT_POINT_TEXT_SIZE		300
#define HUNT_POINT_QUEST_STATE_SIZE	100

struct SDHP_REQ_HUNT_POINT_LOAD	// C1:C3:70 (140028260)
{
	PBMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	int iUserIndex;			// 10
};
static_assert(sizeof(SDHP_REQ_HUNT_POINT_LOAD) == 0x14, "SDHP_REQ_HUNT_POINT_LOAD size");

struct SDHP_ANS_HUNT_POINT_LOAD	// C2:C3:70
{
	PWMSG_HEAD2 h;			// 0
	BYTE btPad05[3];		// 5
	int iUserIndex;			// 8
	char szName[MAX_ACCOUNT_LEN + 1];	// C
	BYTE btPad17;			// 17
	int iHuntPoint;			// 18
	int iMonsters;			// 1C
	char szBuffs[HUNT_POINT_TEXT_SIZE];	// 20
	int iInactive;			// 14C
	char szQuest[HUNT_POINT_TEXT_SIZE];	// 150
	BYTE btQuestState[HUNT_POINT_QUEST_STATE_SIZE];	// 27C
	int iWeekMonsters;		// 2E0
};
static_assert(sizeof(SDHP_ANS_HUNT_POINT_LOAD) == 0x2E4, "SDHP_ANS_HUNT_POINT_LOAD size");

struct SDHP_REQ_HUNT_POINT_SAVE	// C2:C3:71 (1400284E0), the dispatcher requires exactly 0x2DC bytes
{
	PWMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 5
	int iHuntPoint;			// 10
	int iMonsters;			// 14
	char szBuffs[HUNT_POINT_TEXT_SIZE];	// 18
	int iInactive;			// 144
	char szQuest[HUNT_POINT_TEXT_SIZE];	// 148
	BYTE btQuestState[HUNT_POINT_QUEST_STATE_SIZE];	// 274
	int iWeekMonsters;		// 2D8
};
static_assert(sizeof(SDHP_REQ_HUNT_POINT_SAVE) == 0x2DC, "SDHP_REQ_HUNT_POINT_SAVE size");

struct SDHP_REQ_HUNT_POINT_WEEK_RESET	// C1:C3:72 (1400286E0)
{
	PBMSG_HEAD2 h;			// 0
	int iPercent;			// 4
	int iMinWeekMonsters;	// 8
};
static_assert(sizeof(SDHP_REQ_HUNT_POINT_WEEK_RESET) == 0xC, "SDHP_REQ_HUNT_POINT_WEEK_RESET size");

struct SDHP_CUSTOM_QUEST_INFO	// C1:C3:80 GS->DS save (140027000) and DS->GS load (140026EC0)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iCharacterId;		// 8
	int iQuestId;			// C
	int iState;				// 10
	int iCount;				// 14
	int iSavePoints;		// 18
};
static_assert(sizeof(SDHP_CUSTOM_QUEST_INFO) == 0x1C, "SDHP_CUSTOM_QUEST_INFO size");

struct SDHP_REQ_CHARACTER_INFO_DS	// C1:C3:81 (140026EC0), C3:90 (140028740), C3:B0 (14002CB10)
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iCharacterId;		// 8
};
static_assert(sizeof(SDHP_REQ_CHARACTER_INFO_DS) == 0xC, "SDHP_REQ_CHARACTER_INFO_DS size");

struct SDHP_ANS_RESET_INFO	// C1:C3:90
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iCharacterId;		// 8
	int iResetsToday;		// C
};
static_assert(sizeof(SDHP_ANS_RESET_INFO) == 0x10, "SDHP_ANS_RESET_INFO size");

struct SDHP_REQ_RESET_INFO_SAVE	// C1:C3:91 (140028810), C1:C3:92 (140028830)
{
	PBMSG_HEAD2 h;			// 0
	int iCharacterId;		// 4
	int iValue;				// 8
};
static_assert(sizeof(SDHP_REQ_RESET_INFO_SAVE) == 0xC, "SDHP_REQ_RESET_INFO_SAVE size");

#define MAX_RESTRICTED_ITEM_DS	500

struct SDHP_REQ_RESTRICTED_ITEM_LIST	// C1:C3:A0 (140028850)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F;			// F
	int iUserIndex;			// 10
	int iValue;				// 14
};
static_assert(sizeof(SDHP_REQ_RESTRICTED_ITEM_LIST) == 0x18, "SDHP_REQ_RESTRICTED_ITEM_LIST size");

struct SDHP_ANS_RESTRICTED_ITEM_LIST	// C2:C3:A0, header of iCount RESTRICTED_ITEM_DS
{
	PWMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 5
	int iUserIndex;			// 10
	int iValue;				// 14
	int iCount;				// 18
};
static_assert(sizeof(SDHP_ANS_RESTRICTED_ITEM_LIST) == 0x1C, "SDHP_ANS_RESTRICTED_ITEM_LIST size");

struct RESTRICTED_ITEM_DS	// 0x10 bytes
{
	int iItemCode;			// 0
	BYTE btPad04[4];		// 4
	INT64 ItemSerial;		// 8
};
static_assert(sizeof(RESTRICTED_ITEM_DS) == 0x10, "RESTRICTED_ITEM_DS size");

struct SDHP_REQ_RESTRICTED_ITEM_ADD	// C1:C3:A1 (140028A00)
{
	PBMSG_HEAD2 h;			// 0
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad0F[1];		// F
	INT64 ItemSerial;		// 10
	int iItemCode;			// 18
	char szItemName[96];	// 1C GS dump 1403CFF10: 0x60 bytes copied to +0x1C (no terminator guaranteed, see 140028A00)
	BYTE btPad7C[4];		// 7C
};
static_assert(sizeof(SDHP_REQ_RESTRICTED_ITEM_ADD) == 0x80, "SDHP_REQ_RESTRICTED_ITEM_ADD size");	// GS dump 1403CFF10: C1 size 0x80

struct SDHP_ANS_AUTO_STAT	// C1:C3:B0
{
	PBMSG_HEAD2 h;			// 0
	int iUserIndex;			// 4
	int iFound;				// 8
	BYTE btEnabled;			// C
	BYTE btPercentage;		// D
	BYTE btStopAtTarget;	// E
	BYTE btPad0F;			// F
	WORD wFreePointsMin;	// 10
	BYTE btPad12[2];		// 12
	int iStatValue[5];		// 14 strength, dexterity, vitality, energy, command
	int iStatTarget[5];		// 28
};
static_assert(sizeof(SDHP_ANS_AUTO_STAT) == 0x3C, "SDHP_ANS_AUTO_STAT size");

struct SDHP_REQ_AUTO_STAT_SAVE	// C1:C3:B1 (14002CD00)
{
	PBMSG_HEAD2 h;			// 0
	int iCharacterId;		// 4
	BYTE btEnabled;			// 8
	BYTE btPercentage;		// 9
	BYTE btStopAtTarget;	// A
	BYTE btPad0B;			// B
	WORD wFreePointsMin;	// C
	BYTE btPad0E[2];		// E
	int iStatValue[5];		// 10
	int iStatTarget[5];		// 24
};
static_assert(sizeof(SDHP_REQ_AUTO_STAT_SAVE) == 0x38, "SDHP_REQ_AUTO_STAT_SAVE size");

#define STATS_SYSTEM_SECTION_COUNT	8

struct SDHP_STATS_SYSTEM	// C2:C3:91 GS->DS save (14002B3E0), C2:C3:90 DS->GS load (14002B230); header of the sum of iIdCount STATS_SYSTEM_ENTRY_DS
{
	PWMSG_HEAD2 h;			// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 5 (not written by the load of the dump)
	int iIdCount[STATS_SYSTEM_SECTION_COUNT];	// 10 rows by Id (0..7)
	int iUserIndex;			// 30 (load)
};
static_assert(sizeof(SDHP_STATS_SYSTEM) == 0x34, "SDHP_STATS_SYSTEM size");

struct STATS_SYSTEM_ENTRY_DS	// 0x14 bytes
{
	int iId;				// 0
	int iCount;				// 4
	int iGoal;				// 8 0 on both sides (DS 14002B230 writes 0, 14002B3E0 does not read it); GS STATS_SYSTEM_ENTRY::iGoal
	int iSection;			// C
	BYTE btAwarded;			// 10
	BYTE btPad11[3];		// 11
};
static_assert(sizeof(STATS_SYSTEM_ENTRY_DS) == 0x14, "STATS_SYSTEM_ENTRY_DS size");

#pragma pack(pop)

#endif
