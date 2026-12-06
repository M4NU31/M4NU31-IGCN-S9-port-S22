//////////////////////////////////////////////////////////////////////
// JewelsManager.h
// Custom jewels 20,500..508 (Data\JewelsManager.ini read by the virtualized CConfigread::ReadConfig_5, used by CJewelManager
// dump 1404EA140 from CGUseItemRecv). Dark Bless / Dark Soul / Kundun set the item level, Dark Life the additional option,
// Excess rolls a new set of excellent options, Kondar makes the item full excellent, Luck adds Luck, Science adds Skill,
// Wisdom opens one more socket.
#ifndef JEWELSMANAGER_H
#define JEWELSMANAGER_H

#pragma once

#include <vector>
#include "prodef.h"
#include "zzzitem.h"

#define JEWEL_OF_DARK_BLESS	ITEMGET(20,500)	// dump 0x29F4
#define JEWEL_OF_DARK_SOUL	ITEMGET(20,501)
#define JEWEL_OF_DARK_LIFE	ITEMGET(20,502)
#define JEWEL_OF_EXCESS		ITEMGET(20,503)
#define JEWEL_OF_LUCK		ITEMGET(20,504)
#define JEWEL_OF_SCIENCE	ITEMGET(20,505)
#define JEWEL_OF_KUNDUN		ITEMGET(20,506)
#define JEWEL_OF_KONDAR		ITEMGET(20,507)
#define JEWEL_OF_WISDOM		ITEMGET(20,508)	// dump 0x29FC (0x29F2 / 0x29F3 / 0x29FD..0x29FF have no ItemList entry in S22)

enum JEWEL_USE_RESULT
{
	JEWEL_USE_INVALID = 0,	// target not allowed, the jewel stays
	JEWEL_USE_SUCCESS = 1,
	JEWEL_USE_FAIL = 2,		// rate roll failed, the jewel is consumed
};

enum JEWEL_EXC_TARGET	// the JewelsManager.ini key that allows Excess / Kondar on the item (dump 1404EA140)
{
	JEWEL_EXC_REGULAR = 0,
	JEWEL_EXC_REGULAR_SET,
	JEWEL_EXC_EXC_REGULAR,
	JEWEL_EXC_EXC_REGULAR_SET,
	JEWEL_EXC_MASTERY,
	JEWEL_EXC_MASTERY_SET,
	JEWEL_EXC_EXC_MASTERY,
	JEWEL_EXC_EXC_MASTERY_SET,
	JEWEL_EXC_LEGENDARY,		// legendary armor (KindA 46)
	JEWEL_EXC_LEGENDARY_SET,
	JEWEL_EXC_LEGENDARY_WEAPON,	// ancient legendary weapon (KindA 45)
	JEWEL_EXC_LEGENDARY_SHIELD,	// ancient legendary shield (KindA 47..49, 56)
	JEWEL_EXC_EXC_LEGENDARY,
	JEWEL_EXC_EXC_LEGENDARY_SET,
	JEWEL_EXC_TARGET_COUNT,
};

struct OBJECTSTRUCT;
class CItem;

class CJewelsManager
{
public:
	CJewelsManager();
	virtual ~CJewelsManager();

	void Load(LPSTR szFile);
	bool IsCustomJewel(int iType) { return this->m_bEnabled == true && iType >= JEWEL_OF_DARK_BLESS && iType <= JEWEL_OF_WISDOM; }
	int UseJewel(OBJECTSTRUCT * lpObj, int source, int target);	// JEWEL_USE_RESULT
	int GetDarkBlessMaxLevel() { return this->m_iDarkBlessMaxLevel; }	// sent in FA:A1
	int GetDarkSoulMaxLevel() { return this->m_iDarkSoulMaxLevel; }

private:
	int CheckExcJewelTarget(OBJECTSTRUCT * lpObj, CItem * lpItem, bool bExcess);	// 0 ok, else the lang text (541 / 684)
	void UseExcess(CItem * lpItem);
	void UseKondar(CItem * lpItem);
	bool IsAllowedKind(std::vector<int> & vtKind, int iKind);
	void ReadKindList(std::vector<int> & vtKind, const std::string & szList);

	bool m_bEnabled;
	bool m_bAllowExc[JEWEL_EXC_TARGET_COUNT];
	bool m_bAllowBoundItem;
	bool m_bAllowEventWings;
	int m_iDarkBlessRate;
	int m_iDarkBlessMaxLevel;
	int m_iDarkBlessToLevel;
	int m_iDarkSoulRate;
	int m_iDarkSoulMaxLevel;
	int m_iDarkSoulToLevel;
	int m_iDarkLifeRate;
	int m_iDarkLifeOptLevel;
	int m_iExcessRate;
	int m_iExcessRegularCount;
	int m_iExcessMasteryCount;
	int m_iExcessLegendarySetCount;
	int m_iExcessLegendaryWeaponCount;
	int m_iLuckRate;
	std::vector<int> m_vtLuckKindA;
	std::vector<int> m_vtLuckKindB;
	int m_iScienceRate;
	int m_iKundunRate;
	int m_iKondarRate;
	int m_iKondarSetAddStatUpgradeRate;	// g_ConfigRead+0x8A0: % of a +5 ancient stat becoming +10 after Kondar
	int m_iExcMaxOpt;	// +0x8A8: Excess / Kondar refuse an item with this many excellent options
	int m_iExcRate;	// +0x8AC: rate of the add-one-option jewels 0x29F2 / 0x29FD (no ItemList entry in S22)
	bool m_bExcJewelOnlyOnExcItem;	// +0x8B0: Excess only on excellent items
	int m_iWisdomRate;
};

extern CJewelsManager g_JewelsManager;

#endif
