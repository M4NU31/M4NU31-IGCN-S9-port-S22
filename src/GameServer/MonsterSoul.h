//////////////////////////////////////////////////////////////////////
// MonsterSoul.h
// S22 Monster Soul converters (dump CMonsterSoul 140450E30..140456380, Items\Drop\MonsterSoulConversion.xml /
// MonsterSoulReward.xml): the Ruud shop sells converters 14,460..464 (weekly purchase limit, closed around the
// weekly reset), each one collects souls of the monsters of the week (ExDataServer 4D:00 picks the areas) up to
// ReqSoulNumber per area; a complete converter is used for one reward of each RewardKind of a category.
// DataServer 4D:02..07 (IGC_MonsterSoulConverter* / IGC_MonsterSoulPurchases*), client head C3.
#ifndef MONSTERSOUL_H
#define MONSTERSOUL_H

#pragma once

#include "Bag.h"
#include "user.h"

#define MAX_MONSTER_SOUL_LEVEL		5
#define MAX_MONSTER_SOUL_AREA		50
#define MAX_MONSTER_SOUL_CATEGORY_KIND	2

struct MONSTER_SOUL_AREA
{
	int iID;	// -1 unused
	int iMapNumber;
	int iMonsterIndex;
	int iReqSoulNumber;
	int iDropRate;	// 1/1000000
};

struct MONSTER_SOUL_CONVERTER_INFO
{
	int iLevel;	// 0 unused
	int iItemCode;
	int iReqSoulNumber;	// soul types per converter
	MONSTER_SOUL_AREA Area[MAX_MONSTER_SOUL_AREA];
};

struct MONSTER_SOUL_REWARD
{
	BAG_ITEM Item;
	int iRate;	// 1/1000000
};

struct MONSTER_SOUL_REWARD_CATEGORY
{
	std::vector<MONSTER_SOUL_REWARD> vtKind[MAX_MONSTER_SOUL_CATEGORY_KIND];
};

#pragma pack (1)
struct SDHP_MONSTERSOUL_CONVERTER_INSERT	// C1 4D:02 GS -> DS, 88 bytes (dump 140452D20, IGC_MonsterSoulConverterInsert)
{
	PBMSG_HEAD2 h;
	WORD aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 6
	BYTE btUnk17;	// 17
	WORD wItemCode;	// 18
	BYTE btStatus;	// 20
	BYTE btUnk21[3];	// 21
	UINT64 i64Serial;	// 24
	int iExpireDateConvert;	// 32
	BYTE btUnk36[4];	// 36
	INT64 i64ExpireTime;	// 40
	int iLevel;	// 48
	int iGain[MAX_MONSTER_SOUL_GAIN * 2];	// 52 - type / count
	BYTE btUnk84[4];	// 84
};

struct SDHP_MONSTERSOUL_CONVERTER_UPDATE	// C1 4D:03 GS -> DS, 40 bytes (dump 140452E30, IGC_MonsterSoulConverterUpdate)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btUnk15;	// 15
	WORD aIndex;	// 16
	WORD wItemCode;	// 18
	BYTE btStatus;	// 20 - 255 deleted
	BYTE btUnk21[3];	// 21
	UINT64 i64Serial;	// 24
	BYTE btFlag;	// 32
	BYTE btUnk33[7];	// 33
};

struct SDHP_MONSTERSOUL_CONVERTER_GAIN	// C1 4D:04 GS -> DS, 64 bytes (dump 140452EF0, IGC_MonsterSoulConverterGainInfoSet)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btUnk15;	// 15
	WORD aIndex;	// 16
	WORD wItemCode;	// 18
	BYTE btStatus;	// 20
	BYTE btUnk21[3];	// 21
	UINT64 i64Serial;	// 24
	int iGain[MAX_MONSTER_SOUL_GAIN * 2];	// 32
};

struct SDHP_MONSTERSOUL_REQ	// C1 4D:05 / 4D:06 GS -> DS, 18 bytes (dump 140452FF0 / 140453460)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btUnk15;	// 15
	WORD aIndex;	// 16
};

struct SDHP_MONSTERSOUL_CONVERTER_LIST	// C2 4D:05 DS -> GS + count * 64 (DS 140026290, dump 140453090)
{
	PWMSG_HEAD2 h;
	BYTE btResult;	// 5
	WORD aIndex;	// 6
	BYTE btCount;	// 8
	BYTE btUnk9;	// 9
};

struct SDHP_MONSTERSOUL_CONVERTER_ENTRY	// 64 bytes
{
	WORD wItemCode;	// 0
	BYTE btStatus;	// 2
	BYTE btUnk3[5];	// 3
	UINT64 i64Serial;	// 8
	INT64 i64ExpireTime;	// 16
	int iLevel;	// 24
	int iGain[MAX_MONSTER_SOUL_GAIN * 2];	// 28
	BYTE btUnk60[4];	// 60
};

struct SDHP_MONSTERSOUL_PURCHASES	// C1 4D:06 DS -> GS, 24 bytes (DS 140026510, dump 140453500); 4D:07 GS -> DS update
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btUnk15;	// 15
	WORD aIndex;	// 16
	BYTE btResult;	// 18 - 1 found
	BYTE btUnk19;	// 19
	int iAvailablePurchases;	// 20
};

struct SDHP_MONSTERSOUL_WEEK_INFO	// C1 4D:00 ExDataServer -> GS, 96 bytes (EDS 14003B690, dump 140452BB0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 1 ok
	BYTE btReset;	// 5 - 1 new week: the purchases of every user are reset
	BYTE btUnk6[2];	// 6
	INT64 i64WeekEnd;	// 8
	int iArea[MAX_MONSTER_SOUL_LEVEL][MAX_MONSTER_SOUL_GAIN];	// 16 - area IDs of the week, -1 none
};

struct PMSG_MONSTERSOUL_LIST	// C2 C3:2E (Ruud shop) / C3:0F (inventory) GS -> client (dump 140453810 / 140453CC0)
{
	PWMSG_HEAD2 h;
	BYTE btUnk5[3];	// 5
	int iCount;	// 8
};

struct PMSG_MONSTERSOUL_SHOP_ENTRY	// 32 bytes + gains * 8
{
	int iLevel;	// 0
	int iItemCode;	// 4
	int iUnk8;	// 8
	int iWeekEnd;	// 12
	int iUnk16;	// 16
	int iReqSoulNumber;	// 20
	int iUnk24;	// 24
	int iUnk28;	// 28 - -1
};

struct PMSG_MONSTERSOUL_INVENTORY_ENTRY	// 32 bytes + gains * 8
{
	int iLevel;	// 0
	int iItemCode;	// 4
	int iLevel2;	// 8
	INT64 i64ExpireTime;	// 12
	int iGainCount;	// 20
	int iStatus;	// 24
	int iPos;	// 28
};

struct PMSG_MONSTERSOUL_GAIN_ENTRY	// 8 bytes
{
	int iAreaID;	// 0
	int iCount;	// 4
};

struct PMSG_MONSTERSOUL_CONVERTER	// C1 C3:2D GS -> client, 36 + gains * 8 (dump 140453F00)
{
	PBMSG_HEAD2 h;
	int iLevel;	// 4
	int iItemCode;	// 8
	int iUnk12;	// 12
	int iExpireTime;	// 16
	int iUnk20;	// 20
	int iGainCount;	// 24
	int iStatus;	// 28
	int iPos;	// 32
	PMSG_MONSTERSOUL_GAIN_ENTRY Gain[MAX_MONSTER_SOUL_GAIN];	// 36
};

struct PMSG_MONSTERSOUL_MOVE	// C1 C3:23 GS -> client, 12 bytes (dump 1404541B0)
{
	PBMSG_HEAD2 h;
	int iSourcePos;	// 4
	int iTargetPos;	// 8
};

struct PMSG_MONSTERSOUL_VALUE	// C1 C3:2C (5 bytes, buy possible) / C3:46 (8 bytes, purchases left)
{
	PBMSG_HEAD2 h;
	int iValue;	// 4
};

struct PMSG_MONSTERSOUL_REWARD	// C1 C3:34 GS -> client, 24 bytes (dump 140454320)
{
	PBMSG_HEAD2 h;
	int iLevel;	// 4
	int iCategory;	// 8
	int iItemCode;	// 12
	int iCount;	// 16
	int iLast;	// 20
};
#pragma pack ()

class CMonsterSoul
{
public:
	CMonsterSoul();
	virtual ~CMonsterSoul();

	void LoadConversion(LPSTR szFile);	// dump 1404511D0
	void LoadReward(LPSTR szFile);	// dump 1404517F0

	bool IsConverter(int iItemCode);	// dump 140455E60
	MONSTER_SOUL_CONVERTER_INFO * GetConverterInfo(int iLevel);	// dump 140455DE0
	MONSTER_SOUL_CONVERTER_INFO * GetConverterInfoByItem(int iItemCode);	// dump 140455E20

	void Run();	// every second, dump 140452560
	void GDReqWeekInfo();	// EDS 4D:00, dump 140452B70: TimerProcQueue timer 1002 while the week state is 0
	int GetWeekState() { return this->m_iWeekState; }	// dump dword_14199349C
	void DGAnsWeekInfo(SDHP_MONSTERSOUL_WEEK_INFO * lpMsg);	// dump 140452BB0

	void AddUser(OBJECTSTRUCT * lpObj);	// character loaded: purchases and converters from the DataServer
	void DelUser(OBJECTSTRUCT * lpObj);	// dump 140452940
	void SaveConverters(OBJECTSTRUCT * lpObj);	// dump 140455510, from GJSetCharacterInfo
	void DGAnsConverterList(BYTE * aRecv);	// DS 4D:05, dump 140453090
	void DGAnsPurchases(SDHP_MONSTERSOUL_PURCHASES * lpMsg);	// DS 4D:06, dump 140453500

	bool CanBuyConverter(OBJECTSTRUCT * lpObj, int iItemCode, BYTE & btResult);	// Ruud shop, dump CRuudStore::CGReqBuyItem
	void AddConverter(OBJECTSTRUCT * lpObj, int iPos);	// bought converter created, dump 1404550E0 / 140455EE0
	bool DelConverter(OBJECTSTRUCT * lpObj, WORD wItemCode, UINT64 i64Serial);	// sold, dump 1404552E0: memory only
	void UseConverter(OBJECTSTRUCT * lpObj, int iPos, int iCategory);	// dump 140454320
	int MakeRewardItem(OBJECTSTRUCT * lpObj, MONSTER_SOUL_REWARD * lpReward);	// dump 140454840: creates the reward (inventory, 235), -1 invalid item
	void MonsterDie(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpMonster);	// dump 1404555B0 / 140455B20
	void ItemMove(OBJECTSTRUCT * lpObj, int iSourcePos, int iTargetPos);	// C3:23, dump 1404541B0

	void GCSendShopInfo(OBJECTSTRUCT * lpObj);	// C3:2E, dump 140453810
	void GCSendInventoryList(OBJECTSTRUCT * lpObj);	// C3:0F, dump 140453CC0
	void GCSendConverter(OBJECTSTRUCT * lpObj, int iPos);	// C3:2D, dump 140453F00
	void GCSendValue(int aIndex, BYTE btSubCode, int iValue);	// C3:2C / C3:46

private:
	MONSTER_SOUL_CONVERTER * FindConverter(OBJECTSTRUCT * lpObj, WORD wItemCode, UINT64 i64Serial);
	int FindItemPos(OBJECTSTRUCT * lpObj, WORD wItemCode, UINT64 i64Serial);	// dump 140456000
	bool IsComplete(OBJECTSTRUCT * lpObj, MONSTER_SOUL_CONVERTER * lpConverter);	// dump 140455860
	bool IsBuyTime(time_t tNow);	// dump 140455F70
	void GainSoul(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpMonster);
	void GDInsertConverter(OBJECTSTRUCT * lpObj, MONSTER_SOUL_CONVERTER * lpConverter);	// 4D:02
	void GDUpdateConverter(OBJECTSTRUCT * lpObj, WORD wItemCode, UINT64 i64Serial, BYTE btStatus, BYTE btFlag);	// 4D:03
	void GDSaveGain(OBJECTSTRUCT * lpObj, MONSTER_SOUL_CONVERTER * lpConverter);	// 4D:04
	void GDReqConverterList(OBJECTSTRUCT * lpObj);	// 4D:05
	void GDReqPurchases(OBJECTSTRUCT * lpObj);	// 4D:06
	void GDSavePurchases(OBJECTSTRUCT * lpObj);	// 4D:07, dump 140453730

	bool m_bLoad;
	int m_iWeeklyPurchases;
	int m_iResetDay;
	int m_iResetHour;
	int m_iResetMinute;
	int m_iResetSecond;
	MONSTER_SOUL_CONVERTER_INFO m_ConverterInfo[MAX_MONSTER_SOUL_LEVEL];
	std::map<int, MONSTER_SOUL_REWARD_CATEGORY> m_mapReward[MAX_MONSTER_SOUL_LEVEL];

	int m_iWeekState;	// 0 none, 1 requested, 2 received
	bool m_bBuyPossible;
	INT64 m_i64WeekEnd;
	int m_iWeekArea[MAX_MONSTER_SOUL_LEVEL][MAX_MONSTER_SOUL_GAIN];
};

extern CMonsterSoul g_MonsterSoul;

#endif
