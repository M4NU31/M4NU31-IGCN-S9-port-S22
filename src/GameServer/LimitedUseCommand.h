//////////////////////////////////////////////////////////////////////
// LimitedUseCommand.h
// S22 Plugins\LimitedUseCommand.xml (dump CLimitedUseCommand 140349750..14034BD80, data 140B20098): chat commands
// with a use count per account or character (DataServer C3:40 count, C3:41 increment, IGC_LimitedUseCommand), a coin
// price (WCoin / Goblin Point), item rewards to the Gremory Case, period buffs, Zen and Ruud. SpecialFunction 1 is the
// event info command: the DataServer passes C3:20 to the market server, its C3:21 answer gives BC / DS / CC / IT times.
#ifndef LIMITEDUSECOMMAND_H
#define LIMITEDUSECOMMAND_H

#pragma once

#include "prodef.h"

#define LIMITED_CMD_SPECIAL_EVENT_INFO	1
#define MAX_LIMITED_CMD_EVENT_STRING	4

enum LIMITED_CMD_EVENT_KIND
{
	LIMITED_CMD_EVENT_BLOOD_CASTLE = 0,
	LIMITED_CMD_EVENT_DEVIL_SQUARE = 1,
	LIMITED_CMD_EVENT_CHAOS_CASTLE = 2,
	LIMITED_CMD_EVENT_GOLDEN_DRAGON = 3,
	LIMITED_CMD_EVENT_GOD_OF_DARKNESS = 4,
	LIMITED_CMD_EVENT_LORD_OF_FEREA = 5,
	LIMITED_CMD_EVENT_MEDUSA = 6,
	LIMITED_CMD_EVENT_SELUPAN = 7,
	LIMITED_CMD_EVENT_LORD_SILVESTER = 8,
	LIMITED_CMD_EVENT_CORE_MAGRIFFY = 9,
	LIMITED_CMD_EVENT_NIX = 10,
	LIMITED_CMD_EVENT_ILLUSION_TEMPLE = 11,
	LIMITED_CMD_EVENT_DOPPELGANGER = 12,
	LIMITED_CMD_EVENT_ICE_WIND_VALLEY = 13,
	LIMITED_CMD_EVENT_KANTURU = 14,
	LIMITED_CMD_EVENT_RED_DRAGON = 15,
	LIMITED_CMD_EVENT_WHITE_WIZARD = 16,
};

struct LIMITED_CMD_ITEM	// dump 48 bytes
{
	bool bUseHex;	// +0
	BYTE btHex[32];	// +1, DB item bytes
	int iItemType;	// +33 cat / +34 index
	BYTE btLevel;	// +36
	int iExpireMinutes;	// +40
	bool bIsPeriod;	// +44
};

struct LIMITED_CMD_BUFF	// dump 12 bytes
{
	WORD wItemType;
	int iExpireMinutes;	// +4
	bool bIsPeriod;	// +8
};

struct LIMITED_CMD_DATA	// dump 200 bytes
{
	int iId;	// +0
	std::string strTag;	// +8
	int iUseCount;	// +40, 0 = no limit
	int iMinReset;	// +42, -1 = no check
	int iMinLevel;	// +44, level + master level
	int iMaxLevel;	// +46
	int iMinVipType;	// +48
	BYTE btUseCountLimitType;	// +52, 0 account, 1 character
	std::string strSuccessMessage;	// +56
	BYTE btSuccessRGB[3];	// +88
	std::string strFailMessage;	// +96
	BYTE btFailRGB[3];	// +128
	bool bFireworks;	// +131
	int iRuud;	// +132
	int iZen;	// +136
	int iCoinType;	// +140, 1 WCoin, 2 Goblin Point
	int iCoinValue;	// +144
	int iSpecialFunction;	// +148
	std::vector<LIMITED_CMD_ITEM> vtItem;	// +152
	std::vector<LIMITED_CMD_BUFF> vtBuff;	// +176
};

struct LIMITED_CMD_EVENT_LINE	// dump 48 bytes
{
	int iEventKind;
	int iEventType;
	bool bEnable;	// +8
	std::string strTag;	// +16
};

#pragma pack (1)
struct SDHP_REQ_LIMITED_CMD_COUNT	// C1 C3:40 / C3:41 to the DataServer (DS dump 140026B10 / 140026C20)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCommandId;	// 8
	int iCharacterId;	// C
	int iAccountId;	// 10
	BYTE btPad[4];
	int iLimitType;	// 18
};

struct SDHP_ANS_LIMITED_CMD_COUNT	// C1 C3:40 from the DataServer
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCommandId;	// 8
	BYTE btPad[8];
	int iUseCount;	// 14
	BYTE btPad2[4];
};

struct SDHP_REQ_EVENT_INFO	// C1 C3:20 to the DataServer (dump 14034B8B0), passed to the market server as 12 bytes
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4 - set by the DataServer
	int aIndex;	// 8
	BYTE btPad[24];
};

struct SDHP_EVENT_INFO_REMAIN	// C1 C3:21 market server -> DataServer -> requesting server (dump 1403CD7D0 / 14034B920)
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4
	int aIndex;	// 8
	int iBloodCastle;	// C - seconds (bridge 0 remaining msec / 1000)
	int iDevilSquare;	// 10 - minutes (dump 1403CD847 writes +0x10, 14034BD21 logs +0x10 as DS)
	int iChaosCastle;	// 14 - minutes (dump 1403CD83E writes +0x14, 14034BD29 logs +0x14 as CC)
	int iIllusionTemple;	// 18 - minutes
	int iDoppelganger;	// 1C
};
#pragma pack ()

static_assert(sizeof(SDHP_REQ_LIMITED_CMD_COUNT) == 28, "SDHP_REQ_LIMITED_CMD_COUNT must be 28 bytes");
static_assert(sizeof(SDHP_ANS_LIMITED_CMD_COUNT) == 28, "SDHP_ANS_LIMITED_CMD_COUNT must be 28 bytes");
static_assert(sizeof(SDHP_REQ_EVENT_INFO) == 36, "SDHP_REQ_EVENT_INFO must be 36 bytes");
static_assert(sizeof(SDHP_EVENT_INFO_REMAIN) == 32, "SDHP_EVENT_INFO_REMAIN must be 32 bytes");

struct OBJECTSTRUCT;

class CLimitedUseCommand
{
public:
	CLimitedUseCommand();
	virtual ~CLimitedUseCommand();

	void Load(LPSTR szFile);
	bool CheckCommand(int aIndex, LPSTR szCmd);	// dump 14034A910, chat "/..." before the GM commands
	void DGAnsUseCount(SDHP_ANS_LIMITED_CMD_COUNT * lpMsg);	// dump 1403CDA80
	void DGReqEventInfo(SDHP_REQ_EVENT_INFO * lpMsg);	// dump 1403CD7D0, market server
	void DGAnsEventInfo(SDHP_EVENT_INFO_REMAIN * lpMsg);	// dump 14034B920
	void CGReqEventInfo(int aIndex);	// FA:20 type 5 (dump 140622BD0 -> 14034B710)

private:
	LIMITED_CMD_DATA * GetCommand(int iId);
	bool TryReward(int aIndex, int iUsedCount, int iCommandId);	// dump CLimitedUseCommand::TryReward
	bool GiveItems(OBJECTSTRUCT * lpObj, LIMITED_CMD_DATA * lpCmd);	// dump 14034AAC0
	void GDReqUseCount(OBJECTSTRUCT * lpObj, LIMITED_CMD_DATA * lpCmd);	// dump 1403CD9C0
	void GDReqUseCountAdd(OBJECTSTRUCT * lpObj, int iCommandId);	// dump 1403CDAC0
	void GDReqEventInfo(int aIndex);	// dump 14034B8B0
	void SendEventMessage(int aIndex, BYTE btType, LPSTR szMsg);

	bool m_bLoad;	// 140B20098
	std::vector<LIMITED_CMD_DATA> m_vtCommand;	// 140B200A0
	std::vector<LIMITED_CMD_EVENT_LINE> m_vtEventLine;	// 140B200B8
	std::string m_strEventString[MAX_LIMITED_CMD_EVENT_STRING];	// 140B200D0
};

extern CLimitedUseCommand g_LimitedUseCommand;

#endif
