// HarmonyOptionRenewal.h: S22 harmony options of weapons / armors (dump 140342820..140345CE0, protocol 14061F5F0..1406204E0),
// Data\Items\Harmony\HarmonyOptionRenewal.xml. An excellent or socket item +9 gets 1..3 random options of its harmony type with a
// Jewel of Harmony and 100.000 zen (client B1:09, confirmed with B1:3F), they go away with B1:3C (200.000 per option); with the
// three options above half of their maximum, Lower / Higher Refining Stones raise the bonus level 1..5. The options live in the
// DataServer by serial (7D:00 load, 7D:01 save, 7D:02 delete); m_ExtOption[0] of the item keeps the count (high nibble) and the
// bonus level (low nibble), 0xF = none. Also the inventory mixes of the harmony window: purity (B1:32) and smelt (B1:3D).
#ifndef HARMONYOPTIONRENEWAL_H
#define HARMONYOPTIONRENEWAL_H

#pragma once

#include <map>
#include <vector>
#include <string>
#include "prodef.h"

class OBJECTSTRUCT;
typedef OBJECTSTRUCT * LPOBJ;
class CItem;

#define MAX_HARMONY_RENEWAL_OPTION		3
#define MAX_HARMONY_RENEWAL_BONUS		5
#define HARMONY_RENEWAL_INTERFACE		22	// m_IfState.type of the harmony window (Elpis / Osbourne / Jerridon)
#define HARMONY_RENEWAL_MIX_MONEY		100000
#define HARMONY_RENEWAL_REMOVE_MONEY	200000	// per option
#define HARMONY_PURITY_MIX_MONEY		50000	// per Gemstone
#define HARMONY_SMELT_MIX_MONEY			150000	// per item

enum EN_HARMONY_RENEWAL_TYPE
{
	HARMONY_RENEWAL_TYPE_NONE = -1,
	HARMONY_RENEWAL_TYPE_PHYSICAL = 0,
	HARMONY_RENEWAL_TYPE_MAGICAL = 1,
	HARMONY_RENEWAL_TYPE_DEFENSIVE = 2,
	HARMONY_RENEWAL_TYPE_BOOK = 3,
};

enum EN_HARMONY_RENEWAL_STORAGE	// client 55:37
{
	HARMONY_STORAGE_INVENTORY = 0,
	HARMONY_STORAGE_TRADE = 1,
	HARMONY_STORAGE_WAREHOUSE = 2,
	HARMONY_STORAGE_CHAOSBOX = 3,
	HARMONY_STORAGE_TRADE_TARGET = 0x18,	// the item the trade partner put in
};

enum EN_HARMONY_RENEWAL_EFFECT	// USER_DATA::m_wHarmonyRenewalEffect (dump PlayerData+320)
{
	HARMONY_EFFECT_STRENGTH = 0,
	HARMONY_EFFECT_DEXTERITY = 1,
	HARMONY_EFFECT_VITALITY = 2,
	HARMONY_EFFECT_ENERGY = 3,
	HARMONY_EFFECT_ATTACK_RATE = 4,
	HARMONY_EFFECT_ATTACK_POWER = 5,
	HARMONY_EFFECT_CRITICAL_DAMAGE = 6,
	HARMONY_EFFECT_EXCELLENT_DAMAGE = 7,
	HARMONY_EFFECT_SKILL_ATTACK = 8,
	HARMONY_EFFECT_DURABILITY = 9,
	HARMONY_EFFECT_SD_DECREASE = 10,
	HARMONY_EFFECT_MANA_TO_ATTACK = 11,
	HARMONY_EFFECT_WIZARDRY = 12,
	HARMONY_EFFECT_MANA_TO_WIZARDRY = 13,
	HARMONY_EFFECT_DEFENSE = 14,
	HARMONY_EFFECT_MAX_AG = 15,
	HARMONY_EFFECT_MAX_HP = 16,
	HARMONY_EFFECT_MAX_MP = 17,
	HARMONY_EFFECT_LIFE_RECOVERY = 18,
	HARMONY_EFFECT_MANA_RECOVERY = 19,
	HARMONY_EFFECT_DAMAGE_REDUCTION = 20,
	HARMONY_EFFECT_SD_RATIO = 21,
	HARMONY_EFFECT_MANA_TO_LIFE = 22,
	HARMONY_EFFECT_CURSE = 23,
	HARMONY_EFFECT_MANA_TO_CURSE = 24,
	HARMONY_EFFECT_COUNT = 25,
};

struct HARMONY_RENEWAL_OPTION_INFO	// HarmonyOptionRenewal.xml Type::Option, 64 bytes in the dump
{
	int iIndex;
	int iRandomWeight;
	int iRangeVal1;
	int iRangeVal2;
	int iRangeVal3;
	int iMaxVal;
	int iDisplayType;
	std::string strName;
};

struct HARMONY_RENEWAL_BONUS	// Bonus::Option
{
	int iLevel;
	int iLowerStoneRate;
	int iHigherStoneRate;
};

#pragma pack (1)
struct HARMONY_RENEWAL_PACKED_OPTION	// 3 bytes
{
	BYTE btIndex;	// 0: 0xFF = none
	WORD wValue;	// 1
};

struct HARMONY_RENEWAL_DB_OPTION	// 4 bytes (DataServer)
{
	BYTE btIndex;	// 0
	BYTE btReserved;	// 1
	WORD wValue;	// 2
};

struct PMSG_REQ_HARMONY_RENEWAL_MIX	// C1 B1:09
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btJewelPos;	// 5
};

struct PMSG_REQ_HARMONY_RENEWAL_CONFIRM	// C1 B1:3F
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btConfirm;	// 5: 1 keep the new options
};

struct PMSG_REQ_HARMONY_RENEWAL_REMOVE	// C1 B1:3C
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
};

struct PMSG_REQ_HARMONY_RENEWAL_ITEM	// C1 B1:3B
{
	PBMSG_HEAD2 h;
	BYTE btStorage;	// 4
	BYTE btPos;	// 5
};

struct PMSG_REQ_HARMONY_RENEWAL_LIST	// C1 B1:3E
{
	PBMSG_HEAD2 h;
	BYTE btStorage;	// 4
};

struct PMSG_REQ_HARMONY_INVENTORY_MIX	// C1 B1:32 purity / B1:3D smelt
{
	PBMSG_HEAD2 h;
	BYTE btPos[4];	// 4: inventory positions, 0xFF = none
};

struct PMSG_ANS_HARMONY_RENEWAL	// C1 55:3C, 14 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4: 0 new options to confirm, 1 closed / removed / failed
	HARMONY_RENEWAL_PACKED_OPTION Option[MAX_HARMONY_RENEWAL_OPTION];	// 5
};

struct PMSG_HARMONY_RENEWAL_LIST	// C2 55:37, PMSG_HARMONY_RENEWAL_ENTRY entries follow
{
	PWMSG_HEAD2 h;
	BYTE btStorage;	// 5
	WORD wCount;	// 6
};

struct PMSG_HARMONY_RENEWAL_ENTRY	// 10 bytes
{
	BYTE btPos;	// 0
	HARMONY_RENEWAL_PACKED_OPTION Option[MAX_HARMONY_RENEWAL_OPTION];	// 1
};

struct PMSG_ANS_HARMONY_SMELT_MIX	// C1 55:39, 9 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4: 0
	BYTE btExcItemCount;	// 5
	BYTE btHigherStoneCount;	// 6
	BYTE btNormalItemCount;	// 7
	BYTE btLowerStoneCount;	// 8
};

struct SDHP_HARMONY_ITEM_HEAD	// C2 7D:00 request and answer
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];	// 5
	int aIndex;	// 8
	int iStorage;	// 12: 0 inventory, 1 warehouse
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 16
	BYTE btReserved2;	// 27
	int iCount;	// 28
};

struct SDHP_REQ_HARMONY_ITEM_LOAD	// C2 7D:00, SDHP_HARMONY_ITEM_SERIAL entries follow
{
	SDHP_HARMONY_ITEM_HEAD Head;
	WORD wBattleCore;	// 32
	WORD wServerGroup;	// 34
};

struct SDHP_HARMONY_ITEM_SERIAL	// 16 bytes
{
	BYTE btPos;	// 0
	BYTE btReserved[7];	// 1
	UINT64 Serial;	// 8
};

struct SDHP_ANS_HARMONY_ITEM_LOAD_ENTRY	// 32 bytes (the answer header is 32 bytes too)
{
	BYTE btPos;	// 0
	BYTE btReserved[7];	// 1
	UINT64 Serial;	// 8
	HARMONY_RENEWAL_DB_OPTION Option[MAX_HARMONY_RENEWAL_OPTION];	// 16
	BYTE btReserved2[4];	// 28
};

struct SDHP_REQ_HARMONY_ITEM_SAVE	// C2 7D:01, SDHP_HARMONY_ITEM_SAVE_ENTRY entries follow
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];	// 5
	int iCount;	// 8
	WORD wBattleCore;	// 12
	WORD wServerGroup;	// 14
};

struct SDHP_HARMONY_ITEM_SAVE_ENTRY	// 24 bytes
{
	UINT64 Serial;	// 0
	HARMONY_RENEWAL_DB_OPTION Option[MAX_HARMONY_RENEWAL_OPTION];	// 8
	BYTE btReserved[4];	// 20
};

struct SDHP_REQ_HARMONY_ITEM_DELETE	// C1 7D:02, 24 bytes
{
	PBMSG_HEAD2 h;
	BYTE btReserved[4];	// 4
	UINT64 Serial;	// 8
	WORD wBattleCore;	// 16
	WORD wServerGroup;	// 18
	BYTE btReserved2[4];	// 20
};
#pragma pack ()

class CHarmonyOptionRenewal
{
public:
	CHarmonyOptionRenewal();
	virtual ~CHarmonyOptionRenewal();

	bool Load(const char * szFileName);
	int GetHarmonyType(int iItemType);
	bool IsRenewalItem(CItem * lpItem);
	bool HasOptions(CItem * lpItem);
	HARMONY_RENEWAL_OPTION_INFO * GetOptionInfo(int iHarmonyType, int iIndex);

	void CGReqMix(PMSG_REQ_HARMONY_RENEWAL_MIX * lpMsg, int aIndex);
	void CGReqConfirm(PMSG_REQ_HARMONY_RENEWAL_CONFIRM * lpMsg, int aIndex);
	void CGReqRemove(PMSG_REQ_HARMONY_RENEWAL_REMOVE * lpMsg, int aIndex);
	void CGReqItemOption(PMSG_REQ_HARMONY_RENEWAL_ITEM * lpMsg, int aIndex);
	void CGReqOptionList(PMSG_REQ_HARMONY_RENEWAL_LIST * lpMsg, int aIndex);
	void CGReqPurityMix(PMSG_REQ_HARMONY_INVENTORY_MIX * lpMsg, int aIndex);
	void CGReqSmeltMix(PMSG_REQ_HARMONY_INVENTORY_MIX * lpMsg, int aIndex);
	bool UseRefiningStone(int aIndex, int iSourcePos, int iTargetPos);

	void CalcCharacter(LPOBJ lpObj, bool bStat);
	void GCSendItemOption(int aIndex, int iStorage, int iPos);
	void GCSendOptionList(int aIndex, int iStorage);
	void GCSendTradeItemOption(int aIndex, int iOwnerIndex, int iPos);

	void GDReqLoad(int aIndex, int iStorage);
	void DGAnsLoad(LPBYTE aRecv);
	void GDReqSave(int aIndex, int iStorage);
	void GDReqDelete(int aIndex, UINT64 Serial);

private:
	void GenerateOptions(LPOBJ lpObj, int iHarmonyType, BYTE btItemPos, BYTE btJewelPos, UINT64 Serial);
	void SetOptionCount(CItem * lpItem);
	void AddItemEffect(CItem * lpItem, WORD * lpEffect);
	bool CanUseMix(LPOBJ lpObj, const char * szLog);
	void SendResult(int aIndex, BYTE btResult, BYTE * lpIndex, WORD * lpValue);
	void CreateStacks(int aIndex, int iItemType, int iCount);
	CItem * GetStorageItem(LPOBJ lpObj, int iStorage, int iPos);
	WORD GetServerGroup();

	std::map<int, std::vector<HARMONY_RENEWAL_OPTION_INFO> > m_mapOption;
	std::map<int, HARMONY_RENEWAL_BONUS> m_mapBonus;
};

extern CHarmonyOptionRenewal g_HarmonyOptionRenewal;

#endif
