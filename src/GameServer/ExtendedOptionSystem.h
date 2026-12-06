//////////////////////////////////////////////////////////////////////
// ExtendedOptionSystem.h
// S22 Plugins\ExtendedOptionSystem.xml (dump object 142B242B0, loader 1400A5840, functions 1400A5840..1400A8FA0): jewels
// that add or raise one "extended option" of the target item (up to 10 per item, kept in CItem and saved by the
// DataServer in the ExtendedItemOption table per item serial, C2 E9:10). The options of the equipped items are summed in
// the effect table of the character (PlayerData+73360) that the combat code reads (CGBeattackRecv 140561A80).
#ifndef EXTENDEDOPTIONSYSTEM_H
#define EXTENDEDOPTIONSYSTEM_H

#pragma once

#include <vector>
#include <map>
#include "prodef.h"

#define MAX_EXTENDED_OPTION_SLOT	10	// options of one item (CItem+320, 10 x 36 bytes, count at CItem+680)
#define MAX_EXTENDED_OPTION_EFFECT	57	// PlayerData+73360, 57 x 28 bytes (memset 1596 in 14009F180)
#define MAX_EXTENDED_OPTION_BUFF_EFFECT	52	// options with a buff rolled on hit (CGBeattackRecv loop 73360..74816)
#define EXTENDED_OPTION_PACKET_MAX	0xFFFF	// dump checks its 128000 bytes buffer, the C2 size is a WORD

enum EXTENDED_OPTION_TYPE	// <Jewel OptionId>, header of ExtendedOptionSystem.xml
{
	EXTOPT_REDUCE_MAX_HP = 0,	// target max HP -Value % for ReduceEffectDuration seconds (buff 177)
	EXTOPT_REDUCE_ATTACK_SPEED = 1,	// target attack speed -Value % (buff 176)
	EXTOPT_FREEZE = 2,
	EXTOPT_STUN = 3,
	EXTOPT_AUTO_COMBO = 4,
	EXTOPT_DOUBLE_DAMAGE = 5,
	EXTOPT_ATTACK_POWER = 6,
	EXTOPT_MAX_HP = 7,
	EXTOPT_DEFENSE = 8,
	EXTOPT_DAMAGE_REDUCTION = 9,
	EXTOPT_MAX_AG = 10,
	EXTOPT_ONE_SHOT_MONSTER = 11,
	EXTOPT_ONE_SHOT_PVP = 12,
	EXTOPT_REFLECT = 13,
	EXTOPT_POISON = 14,
	EXTOPT_FULL_RECOVERY = 15,
	EXTOPT_PVP_INVISIBLE = 16,
	EXTOPT_PVP_INSTANT_DEATH = 17,
	EXTOPT_PVP_LIFE_LOSS = 18,
	EXTOPT_PVP_FULL_REBOUND = 19,
	EXTOPT_EXCELLENT_RESISTANCE = 20,
	EXTOPT_CRITICAL_RESISTANCE = 21,
	EXTOPT_DOUBLE_RESISTANCE = 22,
	EXTOPT_TRUE_DAMAGE_RESISTANCE = 23,
	EXTOPT_COMBO_DAMAGE = 24,
	EXTOPT_PVP_ABSORB = 25,
	EXTOPT_EXCELLENT_RATE = 26,
	EXTOPT_CRITICAL_RATE = 27,
	EXTOPT_TRUE_DAMAGE_RATE = 28,
	EXTOPT_TRIPLE_DAMAGE_RATE = 29,
	EXTOPT_TRIPLE_RESISTANCE = 30,
	EXTOPT_INVINCIBLE = 31,
	EXTOPT_BLIND = 32,
	EXTOPT_ALL_STATS = 33,
	EXTOPT_IGNORE_SD = 34,
	EXTOPT_SKILL_DAMAGE = 35,
	EXTOPT_PARALYZE = 36,	// Value seconds of Paralysis (buff 240) on an elemental hit, CObjAttack::ElementalParalysis
	EXTOPT_ATTACK_SUCCESS_RATE = 37,
	EXTOPT_SD_RESISTANCE = 38,
	EXTOPT_STUN_RESISTANCE = 39,
	EXTOPT_COMBO_DAMAGE_DECREASE = 40,
	EXTOPT_TRIPLE_DAMAGE_INCREASE = 41,
	EXTOPT_ELEMENTAL_DAMAGE = 42,
	EXTOPT_ELEMENTAL_DEFENSE = 43,
	EXTOPT_BLOCKING = 45,	// not in the file header, 14009F1A0 adds it to the successful blocking (obj+2656)
	EXTOPT_STUN_4TH = 46,
	EXTOPT_TOTAL_INVINCIBILITY = 48,
	EXTOPT_CHAOS_MIX_RATE = 49,
	EXTOPT_EXP = 50,
	EXTOPT_ITEM_DROP = 51,
	EXTOPT_HUNT_POINT = 52,	// +Value % of the Inactive points won by killing a player in the hunt battle (CHuntPointSystem::BattleKill)
	EXTOPT_MAX_SD = 53,
	EXTOPT_ATTACK_SPEED = 54,
	EXTOPT_ELEMENTAL_CRITICAL_RATE = 55,
	EXTOPT_PVE_DAMAGE = 56,
};

enum EXTENDED_OPTION_FAIL_TYPE	// <Option FailType>
{
	EXTOPT_FAIL_NONE = 0,	// jewel burns, item untouched
	EXTOPT_FAIL_RESET = 1,	// option removed
	EXTOPT_FAIL_DESTROY = 2,	// item destroyed
	EXTOPT_FAIL_DOWNGRADE = 3,	// previous level (removed at the first one)
};

struct EXTENDED_ITEM_OPTION	// dump CItem+320, 36 bytes (filled by 1400A6320)
{
	int iOptionId;	// +0
	int iLevel;	// +4: row of the jewel (rows sorted by Value)
	float fValue;	// +8
	float fProbability;	// +12: OptionProbability
	int iBuffIndex;	// +16
	int iBuffValue;	// +20
	BYTE btBuffEffectType;	// +24
	int iBuffProbability;	// +28
	int iBuffDuration;	// +32
};

struct EXTENDED_OPTION_EFFECT	// dump PlayerData+73360 + 28 * OptionId (summed by 14009F1A0)
{
	float fValue;	// +0
	float fRate;	// +4: chance, n/10000 for the rolled options (1400A6410)
	WORD wBuffIndex;	// +8
	int iBuffValue;	// +12
	int iBuffEffectType;	// +16
	int iBuffRate;	// +20, n/10000
	int iBuffDuration;	// +24
};

struct EXTENDED_OPTION_LEVEL	// dump 24 bytes, one <Option> row
{
	BYTE btLevel;	// +0: label only
	float fValue;	// +4
	BYTE btSuccessRate;	// +8
	BYTE btFailType;	// +9
	float fProbability;	// +12
	short sBuffValue;	// +16
	BYTE btBuffProbability;	// +18: BYTE in the dump, the 10000 of the file is kept as 16
	WORD wBuffDuration;	// +20
};

struct EXTENDED_OPTION_RESTRICTION	// dump jewel+32
{
	bool bAllowExcellent;	// +32
	bool bAllowSocket;	// +33
	bool bAllowAncient;	// +34
	bool bAllowLegendary;	// +35
	bool bAllowMastery;	// +36
	std::vector<int> vtDenyKindA;	// +40
	std::vector<int> vtDenyKindB;	// +64
};

struct EXTENDED_OPTION_JEWEL	// dump 88 bytes
{
	WORD wItemType;	// +0
	BYTE btOptionId;	// +2
	BYTE btBuffIndex;	// +3: BYTE in the dump
	BYTE btBuffEffectType;	// +4
	bool bEnable;	// +5
	std::vector<EXTENDED_OPTION_LEVEL> vtLevel;	// +8
	EXTENDED_OPTION_RESTRICTION Restriction;	// +32
};

struct EXTENDED_OPTION_COUNT_LIMIT	// dump 16 bytes, <OptionCountLimit><Item>
{
	int iKindA;	// -1 any
	int iKindB;
	int iType;	// ItemList Type
	int iMaxOptionCount;
};

#pragma pack (1)
struct PMSG_EXTENDED_OPTION_LIST	// C2 FA:C2 (dump 1400A6BD0 / 1400A6EE0), 8 bytes + items
{
	PWMSG_HEAD2 h;
	WORD wItemCount;	// 5
	BYTE btWindow;	// 7: 0 inventory, 1 / 30 trade, 2 warehouse
};

struct PMSG_EXTENDED_OPTION_ITEM	// 2 bytes + btCount entries
{
	BYTE btPos;	// 0
	BYTE btCount;	// 1
};

struct PMSG_EXTENDED_OPTION_ENTRY	// 29 bytes (1400A6D90)
{
	DWORD dwOptionId;	// 0
	float fValue;	// 4
	float fProbability;	// 8
	DWORD dwBuffIndex;	// 12
	DWORD dwBuffValue;	// 16
	BYTE btBuffEffectType;	// 20
	DWORD dwBuffProbability;	// 21
	DWORD dwBuffDuration;	// 25
};

struct SDHP_EXTENDED_OPTION_DB_ENTRY	// 8 bytes, row of ExtendedItemOption (OptionIndex = position)
{
	int iOptionId;	// 0
	int iLevel;	// 4
};

struct SDHP_REQ_EXTENDED_OPTION_SAVE	// C2 E9:10 to the DataServer (dump 1403D0CD0, DS 14002D7C0), 14 + 8 * count bytes
{
	PWMSG_HEAD2 h;
	UINT64 Serial;	// 5
	BYTE btCount;	// 13
	SDHP_EXTENDED_OPTION_DB_ENTRY Option[MAX_EXTENDED_OPTION_SLOT];	// 14
};

struct SDHP_REQ_EXTENDED_OPTION_DELETE	// C1 E9:11 to the DataServer (dump 1403D0C70, DS 14002D770)
{
	PBMSG_HEAD2 h;
	UINT64 Serial;	// 4
};

struct SDHP_ANS_EXTENDED_OPTION_LIST	// C2 E9:10 from the DataServer (DS 14002D610 after the character / warehouse load, GS 1403D0A70)
{
	PWMSG_HEAD2 h;
	BYTE btWindow;	// 5: 0 inventory, 2 warehouse
	int aIndex;	// 6
	WORD wItemCount;	// 10
};

struct SDHP_EXTENDED_OPTION_DB_ITEM	// 9 bytes + btCount entries
{
	UINT64 Serial;	// 0
	BYTE btCount;	// 8
};
#pragma pack ()

struct OBJECTSTRUCT;
class CItem;

class CExtendedOptionSystem
{
public:
	CExtendedOptionSystem();
	virtual ~CExtendedOptionSystem();

	bool Load(LPSTR szFile);	// dump 1400A5840
	bool IsEnable() { return this->m_bEnable; }	// byte_142B24658
	bool IsAnyEnable();	// dump 14009F620: this system or Plugins\ItemOptionSystem_Exc.xml (CStaticOptionSystem)

	bool ApplyJewel(OBJECTSTRUCT * lpObj, int iJewelPos, int iTargetPos);	// dump 1400A65B0 (CGUseItemRecv), true: the jewel is spent
	void GCSendExtendedOptions(OBJECTSTRUCT * lpObj, BYTE btWindow);	// dump 1400A6BD0
	void GCSendExtendedOption(int aIndex, BYTE btWindow, int iPos, CItem * lpItem);	// dump 1400A6EE0
	void GCSendItemMoveOptions(int aIndex, BYTE btResult, int iPos);	// dump GCItemMoveResultSend 1405D6EE0
	void DGAnsLoadOptions(LPBYTE aRecv);	// dump 1403D0A70
	void GDReqSaveOptions(CItem * lpItem);	// dump 1400A7050 / 1403D0CD0
	void GDReqDeleteOptions(UINT64 Serial);	// dump 1400A7030 / 1403D0C70

	void CalcStatOption(OBJECTSTRUCT * lpObj);	// dump 1400A7510 (CalcCharacter): option 33
	void CalcCharacter(OBJECTSTRUCT * lpObj);	// dump 14009F180 + 14033FA20 + 1400A71F0: effect table of the equipped items
	void CalcCharacterOption(OBJECTSTRUCT * lpObj);	// dump CalcCharacter 140584609: options 7 / 53 / 54 (after the guild buff)
	void ApplyItemBuffs(OBJECTSTRUCT * lpObj);	// dump 1400A7380: permanent buffs of the equipped items

	// combat (dump CGBeattackRecv 140561A80 and the functions it calls)
	float GetValue(OBJECTSTRUCT * lpObj, int iOptionId);
	float GetRate(OBJECTSTRUCT * lpObj, int iOptionId);
	bool IsTotalInvincible(OBJECTSTRUCT * lpTargetObj);	// option 48
	bool AttackBefore(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, int MSBFlag);	// false: the attack stops
	void AttackAfterDamage(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, INT64 & AttackDamage);	// options 2 / 3 / 46 / 6 / 56
	void ApplyPvPAbsorb(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, INT64 & AttackDamage);	// option 25
	int GetMixSuccessRate(OBJECTSTRUCT * lpObj, int iSuccessRate);	// option 49 (140361B90 / 1404A1010)
	int GetDropBonus(OBJECTSTRUCT * lpObj, int iBonus);	// option 51
	double GetExpBonus(OBJECTSTRUCT * lpObj, double dExp);	// option 50 (ExpSystemCalc MiscExp)

	// shared with CStaticOptionSystem (Plugins\ItemOptionSystem_Exc.xml)
	void GetEquippedItems(OBJECTSTRUCT * lpObj, std::vector<BYTE> & vtPos);	// 14009F700
	bool IsActiveItem(OBJECTSTRUCT * lpObj, int iPos);	// 14009F6A0
	void AddEffect(OBJECTSTRUCT * lpObj, int iOptionId, float fValue, float fRate, WORD wBuffIndex, int iBuffValue, int iBuffEffectType,
		int iBuffRate, int iBuffDuration);	// 14009F1A0

private:
	void Clear();
	void ReadKindList(const char * szValue, std::vector<int> & vtList);	// 1406AF440
	EXTENDED_OPTION_JEWEL * GetJewel(WORD wItemType);	// 1400A6270
	EXTENDED_OPTION_JEWEL * GetJewelByOption(int iOptionId);	// 1400A62A0
	void SetOptionLevel(EXTENDED_ITEM_OPTION * lpOption, EXTENDED_OPTION_JEWEL * lpJewel, int iLevel);	// 1400A6320
	bool ResolveOption(EXTENDED_ITEM_OPTION * lpOption);	// 1400A6380
	float GetOptionRate(EXTENDED_ITEM_OPTION * lpOption);	// 1400A6410
	int GetMaxOptionCount(CItem * lpItem);	// 1400A64A0
	bool CanReceiveOption(CItem * lpItem, EXTENDED_OPTION_RESTRICTION * lpRestriction);	// 1400A7090
	void AddEffect(OBJECTSTRUCT * lpObj, EXTENDED_ITEM_OPTION * lpOption);	// 1400A71F0
	int GetReduceRate(OBJECTSTRUCT * lpObj, int iOptionId);	// 14009F640
	int GetReduceEffectDuration();	// 14009F680
	void AddOptionData(int aIndex, LPBYTE lpBuf, int & iOfs, BYTE btPos, CItem * lpItem);	// 1400A6D90

	bool m_bEnable;	// 142B24658
	std::vector<EXTENDED_OPTION_JEWEL> m_vtJewel;	// +0
	std::map<int, int> m_mapOptionJewel;	// +24: OptionId -> index in m_vtJewel (unordered_map in the dump)
	std::vector<int> m_vtDenyKindA;	// +88
	std::vector<int> m_vtDenyKindB;	// +112
	int m_iMaxOptionCount;	// +136
	int m_iReduceEffectDuration;	// +140
	int m_iReduceEffectMaxRate;	// +144
	std::vector<EXTENDED_OPTION_COUNT_LIMIT> m_vtCountLimit;	// +152
};

extern CExtendedOptionSystem g_ExtendedOptionSystem;

#endif
