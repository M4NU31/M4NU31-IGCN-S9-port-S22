//////////////////////////////////////////////////////////////////////
// JewelUpgradeSystem.h
// S22 Plugins\JewelUpgradeSystem.xml (dump object 1412D8B10, loader 140345DB0, use 140346CE0): jewels 19,210..240 that
// turn a matching item (type / kind / item / level / excellent count / set) into a reward item: level, durability,
// ancient, extra excellent options or sockets, element; on failure the FailPenalty lowers the level or destroys it.
#ifndef JEWELUPGRADESYSTEM_H
#define JEWELUPGRADESYSTEM_H

#pragma once

#define MAX_JEWEL_UPGRADE_EXC	9

struct JEWEL_UPGRADE_ITEM	// dump 64 bytes
{
	int iKindA;	// +2, -1 any
	int iKindB;	// +4
	int iType;	// +6, ItemList Type
	int iItemType;	// +8 / +10, -1 any
	int iMinLevel;	// +12
	int iMaxLevel;	// +13
	int iMinExcOpt;	// +14
	int iMaxExcOpt;	// +16
	int iSetItem;	// +18: -1 any, 0 not set, 1 set
	int iSuccess;	// +20, n/100
	int iRewardItemType;	// +22, -1 same item
	int iRewardLevel;	// +28
	BYTE btRewardDurability;	// +29 (byte of the file value: -1 = 255), 0 automatic
	BYTE btRewardSetItem;	// +30: 0 none, 1..4 ancient option of that tier (GenSetOptionByTier), 0xFF any ancient option
	int iRewardExc;	// +32: > 0 new excellent options, 0 none kept (socket items keep theirs), -1 unchanged, other: RewardSocket
	BYTE btRewardSocket;	// +36: slots to add (only with RewardExc below -1), 0xFE pentagram slots drawn
	BYTE btRewardElement;	// +37: 1..5 pentagram / errtel element, 0xFF random, 0 keep
	int iFailPenalty;	// +40: -1 none, 0 destroy, 1..15 level down
	int iExc[MAX_JEWEL_UPGRADE_EXC];	// +44 'Exc' tokens
	bool bResetExcOptions;	// +60
};

struct OBJECTSTRUCT;
class CItem;

class CJewelUpgradeSystem
{
public:
	CJewelUpgradeSystem();
	virtual ~CJewelUpgradeSystem();

	void Load(LPSTR szFile);	// dump 140345DB0
	bool UseJewel(OBJECTSTRUCT * lpObj, int iJewelPos, int iTargetPos);	// dump 140346CE0, true: the jewel is spent

private:
	int CountExcOptions(BYTE btNewOption);
	void AddSocketSlot(CItem * lpItem);	// dump 1406BD6D0

	bool m_bEnable;	// 1412D8B38
	std::vector<WORD> m_vtIgnoreItem;	// 1412D8B20
	std::map<WORD, std::vector<JEWEL_UPGRADE_ITEM> > m_mapJewel;	// 1412D8B10
};

extern CJewelUpgradeSystem g_JewelUpgradeSystem;

#endif
