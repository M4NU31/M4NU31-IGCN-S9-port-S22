// ItemUpgradeRestriction.h: S22 CItemUpgradeRestriction (dump 1400AC890..1400ACCE0, ItemUpgradeRestriction.xml)
// Per item (Cat / Index) the upgrades that are allowed: Bless / Soul / Life jewels, PlusItemMix (+10..+15 mixes) and
// CustomJewel (JewelsManager jewels and ExtendedOptionSystem jewels). Items not in the file, a missing file or Enable="0"
// allow everything (the suite 22.1.1.0 does not ship the file).
#ifndef ITEMUPGRADERESTRICTION_H
#define ITEMUPGRADERESTRICTION_H

#pragma once

enum ITEM_UPGRADE_TYPE
{
	ITEM_UPGRADE_BLESS = 0,
	ITEM_UPGRADE_SOUL = 1,
	ITEM_UPGRADE_LIFE = 2,
	ITEM_UPGRADE_PLUS_ITEM_MIX = 3,
	ITEM_UPGRADE_CUSTOM_JEWEL = 4,
	MAX_ITEM_UPGRADE_TYPE = 5,
};

class CItemUpgradeRestriction
{
public:
	CItemUpgradeRestriction();
	virtual ~CItemUpgradeRestriction();

	void Load(char * szFileName);	// dump 1400AC9D0
	bool IsAllowed(int iItemCode, int iUpgradeType);	// dump 1400ACCE0

private:
	bool m_bLoaded;
	bool m_bEnable;
	std::map<int, BYTE[MAX_ITEM_UPGRADE_TYPE]> m_mapItem;
};

extern CItemUpgradeRestriction g_ItemUpgradeRestriction;

#endif
