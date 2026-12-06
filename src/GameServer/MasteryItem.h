//////////////////////////////////////////////////////////////////////
// MasteryItem.h
// S22 mastery items (ItemList KindA 14 / 15 / 18 / 27 / 33 / 55, Bloodangel / Darkangel ...), Data\Items\Mastery:
// - MasteryItemBonusOption.xml (dump CMasteryItemBonusOption 14044B0E0): the bonus option index (1..3) of the item, kept in
//   m_SocketOption[4], with the item KindA gives the option: 1 damage decrease (flat, armors / shields), 2 all stats (weapons)
// - MasteryItemChangeOption_Regular / _Event.xml (dump CMasteryItemChangeOption 14044C730 / 140450860): the Mysterious Stone on
//   a mastery item draws new excellent options (numbers 6.. in the sockets), set +7/+15 (armors), luck and bonus option; when
//   the item has the maximum options it draws the bonus option
#ifndef MASTERYITEM_H
#define MASTERYITEM_H

#include "zzzitem.h"
#include <vector>

struct OBJECTSTRUCT;

#define MASTERY_BONUS_OPTION_COUNT		6
#define MASTERY_BONUS_KIND_COUNT		5
#define MASTERY_CHANGE_ARMOR_COUNT		50
#define MASTERY_CHANGE_COUNT			100
#define MASTERY_SOCKET_BONUS_OPTION		4	// m_SocketOption index
#define MASTERY_BONUS_RATE_COUNT		40	// OptionRate entries per group (dump 14198E468, 12 bytes each)

enum MASTERY_ITEM_GROUP	// MasteryItemChangeOption.xml sections
{
	MASTERY_GROUP_ARMOR = 0,			// KindA 15 / 18 (not shields)
	MASTERY_GROUP_SHIELD = 1,			// KindB 15
	MASTERY_GROUP_FAIRY_SHIELD = 2,		// KindA 27
	MASTERY_GROUP_LANCER_SHIELD = 3,	// KindA 33
	MASTERY_GROUP_RUNEWIZARD_SHIELD = 4,	// KindA 55
	MASTERY_GROUP_WEAPON = 5,			// KindA 14
	MASTERY_GROUP_MAX = 6,
};

enum MASTERY_BONUS_OPTION	// dump 14044C180
{
	MASTERY_BONUS_DAMAGE_DECREASE = 1,
	MASTERY_BONUS_ALL_STATS = 2,
};

struct MASTERY_BONUS_OPTION_INFO
{
	int iNumber;
	int iIndex;
	int iOperator;
	int iValue;
	int iFormulaID;
	int iKindA[MASTERY_BONUS_KIND_COUNT];
};

struct MASTERY_BONUS_OPTION_RATE	// OptionRate Armors / Shields / FairyShields / LancerShields / Weapons
{
	int iNumber;
	int iIndex;
	int iRate;	// n / 1000000
};

struct MASTERY_CHANGE_OPTION
{
	BYTE btExc[9];	// ExcellentOptions.xml Common Number
	BYTE btSet;		// armors: 1 all stats +7 (bit 4), 2 all stats +15 (bit 8)
	BYTE btLuck;
	BYTE btBonusOption;
	int iRate;		// n / 1000000
};

struct MASTERY_CHANGE_BONUS
{
	BYTE btBonusOption;
	int iRate;
};

struct MASTERY_CHANGE_GROUP
{
	int iMaxExcOption;
	std::vector<MASTERY_CHANGE_OPTION> vtOption[2];	// CommonItem, PeriodItem
	std::vector<MASTERY_CHANGE_BONUS> vtBonus[2];
};

class CMasteryItem
{
public:
	CMasteryItem();
	virtual ~CMasteryItem();

	void Load();

	bool IsMasteryItem(int iType);	// KindA 14 / 15 / 18 / 27 / 33 / 55
	void CalcBonusOption(OBJECTSTRUCT * lpObj, bool bStat);	// dump 14044C010
	bool UseMysteriousStone(OBJECTSTRUCT * lpObj, int iStonePos, int iTargetPos);	// dump 140450860
	BYTE MakeBonusOption(int iType);	// dump 14044BCA0 / 14044BD90 / 14044BEA0, 0xFF none

private:
	bool LoadBonusOption(const char * szFile);
	bool LoadChangeOption(const char * szFile);

	MASTERY_BONUS_OPTION_INFO * GetBonusOption(int iType, int iIndex);
	int GetChangeGroup(int iType);	// dump 14044F7F0
	int GetExcOptionCount(CItem * lpItem);
	bool IsMaxOption(CItem * lpItem, int iGroup);	// dump 1404503A0

	MASTERY_BONUS_OPTION_INFO m_BonusOption[MASTERY_BONUS_OPTION_COUNT];
	std::vector<MASTERY_BONUS_OPTION_RATE> m_vtBonusRate[MASTERY_GROUP_MAX];
	MASTERY_CHANGE_GROUP m_ChangeGroup[MASTERY_GROUP_MAX];
};

extern CMasteryItem g_MasteryItem;

// the bonus option (m_SocketOption[4]) a new legendary or mastery item gets (mixes, RuudStore, StarterInventory, MonsterSoul);
// false when the item kind has none
bool MakeItemBonusOption(int iType, BYTE & btBonus);

#endif
