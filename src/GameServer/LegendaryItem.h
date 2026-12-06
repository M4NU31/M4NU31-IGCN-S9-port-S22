//////////////////////////////////////////////////////////////////////
// LegendaryItem.h
// S22 legendary items (ItemList KindA 45..49 / 56, Temple Guard ...), Data\Items\Legendary:
// - LegendaryItemBonusOption.xml (dump CLegendaryItemBonusOption 1400AD1A0): the bonus option index (1..3) of the item, kept in
//   m_SocketOption[4], gives the armor / weapon option set (defense, extra defense, all stats, Nuke / Bolt / Wide Area power)
// - LegendaryWeaponSetOption.xml (dump CLegendarySetItemOption 1400B24B0): the options of the legendary weapons and shields, two
//   option numbers kept in m_SocketOption[3] (bits 3..5 and 0..2, 7 = none) plus the base option 255; only on set (ancient) items
// - LegendaryItemSetType.xml (dump CLegendarySetItemType 1400B3DB0): the legendary weapons that complete a set and enable the
//   LegendaryOptIdx options of ItemSetOption.xml (137..148 + 160 = set options 297..308: the extra damage rates / attack / defense;
//   the values are FormulaData.xml SetOption IDs with the level of the right hand weapon, dump 1406377C0 / 1406386B0)
// - LegendaryItemChangeOption_Regular / _Event.xml (dump 1400AE9E0): the Mysterious Stone (14,345 / 14,420) draws new options
//   for the item; when the item already has the maximum options it draws the bonus option
#ifndef LEGENDARYITEM_H
#define LEGENDARYITEM_H

#include "zzzitem.h"
#include <vector>

struct OBJECTSTRUCT;

#define LEGENDARY_BONUS_SET_COUNT		3
#define LEGENDARY_BONUS_OPTION_COUNT	4
#define LEGENDARY_BONUS_RATE_COUNT		40
#define LEGENDARY_WEAPON_OPTION_COUNT	6
#define LEGENDARY_WEAPON_OPTION_BASE	255	// always added
#define LEGENDARY_WEAPON_OPTION_EMPTY	56	// unused table entry (dump 1400B2180)
#define LEGENDARY_SET_TYPE_COUNT		50
#define LEGENDARY_CHANGE_ARMOR_COUNT	50
#define LEGENDARY_CHANGE_COUNT			200
#define LEGENDARY_SOCKET_WEAPON_OPTION	3	// m_SocketOption index
#define LEGENDARY_SOCKET_BONUS_OPTION	4

#define LEGENDARY_MYSTERIOUS_STONE		ITEMGET(14,345)
#define LEGENDARY_MYSTERIOUS_STONE_2	ITEMGET(14,420)

enum LEGENDARY_ITEM_GROUP	// the order of the LegendaryItemChangeOption.xml sections
{
	LEGENDARY_GROUP_ARMOR = 0,			// KindA 46
	LEGENDARY_GROUP_SHIELD = 1,			// KindA 47
	LEGENDARY_GROUP_FAIRY_SHIELD = 2,	// KindA 48
	LEGENDARY_GROUP_LANCER_SHIELD = 3,	// KindA 49
	LEGENDARY_GROUP_RUNEWIZARD_SHIELD = 4,	// KindA 56
	LEGENDARY_GROUP_WEAPON = 5,			// KindA 45
	LEGENDARY_GROUP_MAX = 6,
};

enum LEGENDARY_WEAPON_TABLE	// LegendaryWeaponSetOption.xml sections (dump 1400B3BE0)
{
	LEGENDARY_TABLE_WEAPON = 0,			// KindA 45
	LEGENDARY_TABLE_SHIELD = 1,			// KindA 47 / 56
	LEGENDARY_TABLE_FAIRY_SHIELD = 2,	// KindA 48
	LEGENDARY_TABLE_LANCER_SHIELD = 3,	// KindA 49
	LEGENDARY_TABLE_MAX = 4,
};

enum LEGENDARY_BONUS_OPTION	// LegendaryItemBonusOption.xml OptionList (dump 1400AE3E0)
{
	LEGENDARY_BONUS_DEFENSE = 1,
	LEGENDARY_BONUS_EXTRA_DEFENSE = 2,
	LEGENDARY_BONUS_ALL_STATS = 3,
	LEGENDARY_BONUS_NUKE_POWER = 4,
	LEGENDARY_BONUS_BOLT_POWER = 5,
	LEGENDARY_BONUS_WIDE_AREA_POWER = 6,
};

struct LEGENDARY_BONUS_OPTION_SET
{
	int iIndex;
	int iOptionNumber[LEGENDARY_BONUS_OPTION_COUNT];
	int iFormulaID[LEGENDARY_BONUS_OPTION_COUNT];
};

struct LEGENDARY_BONUS_OPTION_RATE
{
	int iNumber;
	int iIndex;
	int iRate;
};

struct LEGENDARY_WEAPON_OPTION
{
	BYTE btNumber;
	char szName[64];
	int iFormulaID;
	int iUnk1;
	int iUnk2;
	int iRate;	// n / 10000, drop only
};

struct LEGENDARY_SET_TYPE
{
	int iSetOptionID;
	int iCat[4];
	int iIndex[4];
};

struct LEGENDARY_CHANGE_OPTION
{
	BYTE btExc[9];	// armors: ExcellentOptions.xml Common Number, weapons / shields: LegendaryWeaponSetOption.xml Number (2)
	BYTE btSet;		// 1: all stats +7 (bit 4), 2: all stats +15 (bit 8)
	BYTE btLuck;
	BYTE btBonusOption;
	int iRate;		// n / 1000000
};

struct LEGENDARY_CHANGE_BONUS
{
	BYTE btBonusOption;
	int iRate;
};

struct LEGENDARY_CHANGE_GROUP
{
	int iMaxExcOption;
	std::vector<LEGENDARY_CHANGE_OPTION> vtOption[2];	// CommonItem, PeriodItem
	std::vector<LEGENDARY_CHANGE_BONUS> vtBonus[2];
};

class CLegendaryItem
{
public:
	CLegendaryItem();
	virtual ~CLegendaryItem();

	void Load();

	bool IsLegendaryItem(int iType);	// dump 1406BE010
	bool IsLegendaryArmor(int iType);	// dump 1406BDF70
	bool IsLegendaryWeapon(int iType);	// dump 1406BDFE0: weapons and shields

	void CalcBonusOption(OBJECTSTRUCT * lpObj, bool bStat);	// dump 1400AE0B0
	void CalcWeaponOption(OBJECTSTRUCT * lpObj);	// dump 1400B3340
	bool IsSetWeaponEquipped(OBJECTSTRUCT * lpObj, int iSetOptionID);	// dump 1400B40B0
	void ExtraAdditionalAttack(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, int iDamage, int MsgDamage);	// dump 140572DC0

	bool MakeWeaponOption(int iType, const int * lpExcTokens, int iTokenCount, BYTE * lpSocketOption);	// dump 1400B37E0
	bool MakeRandomWeaponOption(int iType, BYTE * lpSocketOption, int iCount);	// dump 1400B3980
	BYTE ConvertExcToWeaponOption(BYTE btNewOption, const BYTE * lpSocketOption, int iKindA);	// dump 1400B2B90
	BYTE GetExcToWeaponOptionNumber(BYTE btExcNumber, int iKindA);	// dump 1400B31E0
	int GetWeaponOptionCount(BYTE btOption);
	int GetWeaponOptionMatchCount(CItem * lpItem);	// dump 1400B3050 (ItemOptionSystem_Exc LegendaryWeapon)

	bool UseMysteriousStone(OBJECTSTRUCT * lpObj, int iStonePos, int iTargetPos);	// dump 1400B1B10
	BYTE MakeBonusOption(int iType);	// dump 1400ADC60 .. 1400ADF60 (OptionRate), 0xFF none

private:
	bool LoadBonusOption(const char * szFile);
	bool LoadWeaponOption(const char * szFile);
	bool LoadSetType(const char * szFile);
	bool LoadChangeOption(const char * szFile);

	LEGENDARY_BONUS_OPTION_SET * GetBonusOptionSet(int iType, int iIndex);
	void ApplyBonusOption(OBJECTSTRUCT * lpObj, int iOption, int iValue, bool bStat);	// dump 1400AE3E0
	LEGENDARY_WEAPON_OPTION * GetWeaponOptionTable(int iKindA);
	int GetWeaponOptionValue(OBJECTSTRUCT * lpObj, int iType, BYTE btNumber);	// dump 1400B3740
	void ApplyWeaponOption(OBJECTSTRUCT * lpObj, BYTE btNumber, int iValue, int iKindA, int iKindB);	// dump 1400B3510
	bool HasWeaponOption(BYTE btOption, BYTE btNumber, int iKindA);	// dump 1400B3170
	int GetChangeGroup(int iKindA);
	bool IsMaxOption(CItem * lpItem, int iKindA);	// dump 1400B16D0
	bool IsMaxBonusOption(CItem * lpItem);	// dump 1400B1AC0

	LEGENDARY_BONUS_OPTION_SET m_ArmorBonus[LEGENDARY_BONUS_SET_COUNT];
	LEGENDARY_BONUS_OPTION_SET m_WeaponBonus[LEGENDARY_BONUS_SET_COUNT];
	std::vector<LEGENDARY_BONUS_OPTION_RATE> m_vtBonusRate[LEGENDARY_GROUP_MAX];	// OptionRate Armors .. Weapons
	LEGENDARY_WEAPON_OPTION m_WeaponOption[LEGENDARY_TABLE_MAX][LEGENDARY_WEAPON_OPTION_COUNT];
	LEGENDARY_SET_TYPE m_SetType[LEGENDARY_SET_TYPE_COUNT];
	int m_iSetTypeCount;
	LEGENDARY_CHANGE_GROUP m_ChangeGroup[LEGENDARY_GROUP_MAX];
};

extern CLegendaryItem g_LegendaryItem;

#endif
