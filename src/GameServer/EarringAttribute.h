//////////////////////////////////////////////////////////////////////
// EarringAttribute.h
// S22 earring options (dump CEarringAttribute 1403D2890..1403D47B0, Data\Items\EarringAttribute.xml).
// An earring (ItemKindA 19) keeps up to 5 options in CItem::m_SocketOption[0..4] as (option << 3) | value index, 0xFF = empty.
// The option of a slot must be one of the 5 Index/ValueIdx pairs of the OptionLinkSettings entry of the earring; its value is
// OptionSettings[edition][value index] (options 28..31: FormulaData earrings formula of that ID at the earring level).
// Wearing both earrings (inventory 237 / 238) with a LinkedOptionActivation pair adds up to 3 more options.
#ifndef EARRINGATTRIBUTE_H
#define EARRINGATTRIBUTE_H

#pragma once

#define MAX_EARRING_EDITION			9
#define MAX_EARRING_VALUE_INDEX		100
#define MAX_EARRING_OPTION			5
#define MAX_EARRING_LINK_OPTION		3

enum EARRING_CALC_PHASE
{
	EARRING_CALC_COMMON = 0,
	EARRING_CALC_STAT = 1,
};

enum EARRING_OPTION_TYPE	// dump 1403D40D0
{
	EARRING_OPT_ATTACK_SPEED = 9,
	EARRING_OPT_MAX_LIFE = 11,
	EARRING_OPT_MAX_MANA = 12,
	EARRING_OPT_AG_RECOVERY = 14,
	EARRING_OPT_CRITICAL_DAMAGE_RATE = 15,
	EARRING_OPT_CRITICAL_DAMAGE = 16,
	EARRING_OPT_EXCELLENT_DAMAGE_RATE = 17,
	EARRING_OPT_EXCELLENT_DAMAGE = 18,
	EARRING_OPT_SKILL_DAMAGE = 19,
	EARRING_OPT_DOUBLE_DAMAGE = 20,
	EARRING_OPT_IGNORE_DEFENSE = 21,
	EARRING_OPT_ATTACK_DAMAGE = 23,
	EARRING_OPT_ALL_STATS = 24,
	EARRING_OPT_ATTACK_MAGIC_DAMAGE_FORMULA = 28,
	EARRING_OPT_EXCELLENT_DAMAGE_FORMULA = 29,
	EARRING_OPT_CRITICAL_DAMAGE_FORMULA = 30,
	EARRING_OPT_ATTACK_DAMAGE_FORMULA = 31,
};

struct EARRING_EDITION	// EditionSettings
{
	int iID;
	int iOptionRate[MAX_EARRING_OPTION];	// 1..5 options, out of 100
};

struct EARRING_OPTION_LINK	// OptionLinkSettings, one per earring item
{
	int iLinkID;
	int iIndex[MAX_EARRING_OPTION];
	int iValueIdx[MAX_EARRING_OPTION];
	int iRate[MAX_EARRING_OPTION];	// out of 10000
	int iEdition;
	int iItemCode;
};

struct EARRING_LINKED_OPTION	// LinkedOptionActivation
{
	int iLinkID1;
	int iLinkID2;
	int iOptIdx[MAX_EARRING_LINK_OPTION];
	int iOptValIdx[MAX_EARRING_LINK_OPTION];
};

class CItem;
struct OBJECTSTRUCT;

class CEarringAttribute
{
public:
	CEarringAttribute();
	virtual ~CEarringAttribute();

	void Load(LPSTR szFile);	// dump 1403D2C20

	bool IsEarring(int iItemCode);	// dump 1403D38F0
	int GetOptionCount(LPBYTE lpSocketOption);	// dump 1403D47B0
	bool MakeRandomOptions(int iItemCode, LPBYTE lpSocketOption);	// dump 1403D43A0, count by EditionSettings
	bool MakeOptions(int iItemCode, LPBYTE lpSocketOption, int iCount, bool bRandomCount);	// dump 1403D45C0
	int GetOptionValue(int iOption, int iValueIdx, int iLevel, int iEdition);	// dump 1403D4060
	void CalcOption(OBJECTSTRUCT * lpObj, int iPhase);	// dump 1403D3910

private:
	EARRING_OPTION_LINK * GetOptionLink(int iItemCode);
	EARRING_EDITION * GetEdition(int iEdition);
	void AddOptions(EARRING_OPTION_LINK * lpLink, LPBYTE lpSocketOption, int iCount);
	void ApplyOption(OBJECTSTRUCT * lpObj, int iOption, int iValue, int iPhase);	// dump 1403D40D0

	bool m_bLoaded;
	std::map<int, EARRING_EDITION> m_mapEdition;
	std::map<int, EARRING_OPTION_LINK> m_mapOptionLink;	// by item code
	std::vector<EARRING_LINKED_OPTION> m_vtLinkedOption;
	int m_iOptionValue[MAX_EARRING_EDITION][MAX_EARRING_VALUE_INDEX];	// OptionSettings
};

extern CEarringAttribute g_EarringAttribute;

#endif
