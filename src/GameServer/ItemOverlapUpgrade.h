//////////////////////////////////////////////////////////////////////
// ItemOverlapUpgrade.h
// S22 Plugins\ItemOverlapUpgrade.xml <ItemOverlayAutomaticUpgrade> (dump object 1412CFC58, loader 140330460, upgrade
// 140330950 = Commands.ini OverlapCMD 545): Overlap items of a link (type, level range and options) are taken from the
// inventory and, by SuccessRate / 10000, the result item is created in the inventory.
#ifndef ITEMOVERLAPUPGRADE_H
#define ITEMOVERLAPUPGRADE_H

#pragma once

struct ITEM_OVERLAP_UPGRADE	// dump 32 bytes
{
	WORD wItemType;	// +0 ItemCat * 512 + Index
	BYTE btMinLevel;	// +2
	BYTE btMaxLevel;	// +3
	BYTE btNoSkill;	// +4 Skill: the item must not have the skill
	BYTE btNoLuck;	// +5 Luck: the item must not have luck
	BYTE btMinOption;	// +6 Option
	BYTE btExcellent;	// +7 Exc: m_NewOption, 0 any
	BYTE btSetItem;	// +8 SetItem: m_SetOption, 0 any
	BYTE btSocketCount;	// +9 SocketCount: minimum slots
	BYTE btElemental;	// +10 ElementalItem: m_BonusSocketOption, 0 any
	int iOverlap;	// +12 items taken
	WORD wResultType;	// +16
	BYTE btResultMinLevel;	// +18
	BYTE btResultMaxLevel;	// +19 (not used by the dump)
	BYTE btResultSkill;	// +20
	BYTE btResultLuck;	// +21
	BYTE btResultOption;	// +22
	BYTE btResultExcellent;	// +23
	BYTE btResultSetItem;	// +24
	BYTE btResultSocketCount;	// +25 (not used by the dump)
	BYTE btResultElemental;	// +26
	WORD wSuccessRate;	// +30 n / 10000
};

struct OBJECTSTRUCT;

class CItemOverlapUpgrade
{
public:
	CItemOverlapUpgrade();	// dump 140330430
	virtual ~CItemOverlapUpgrade();

	void Load(LPSTR szFile);	// dump 140330460
	bool IsEnable() { return this->m_bEnable; }	// dump 1400B8530
	bool Upgrade(OBJECTSTRUCT * lpObj);	// dump 140330950

private:
	bool m_bEnable;	// +0
	std::vector<ITEM_OVERLAP_UPGRADE> m_vtLink;	// +8
};

extern CItemOverlapUpgrade g_ItemOverlapUpgrade;

#endif
