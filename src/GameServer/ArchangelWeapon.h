//////////////////////////////////////////////////////////////////////
// ArchangelWeapon.h
// S22 archangel weapon upgrade (dump CArchangelWeapon 14029D1F0..14029DC10): Data\Items\AngelWeaponUpgrade.xml.
// Chaos box mixes: Archangel's Hammer (14,343) from 10 Steel of Heaven (14,342), 10 Bless, 10 Soul, 1 Chaos and 1 Creation
// for 10kk zen; and Blessed Archangel weapon from an archangel weapon +15 with +16 option, 30 Bless, 30 Soul, 30 Life,
// 1 Chaos and the hammer for 100kk zen at SuccessRate (on failure only the weapon stays, at +0).
#ifndef ARCHANGELWEAPON_H
#define ARCHANGELWEAPON_H

#pragma once

#define MAX_ARCHANGEL_UPGRADE	15

struct ARCHANGEL_UPGRADE
{
	int iNeedItem;
	int iResultItem;
};

struct OBJECTSTRUCT;

class CArchangelWeapon
{
public:
	CArchangelWeapon();
	virtual ~CArchangelWeapon();

	void Load(LPSTR szFile);	// dump 14029D1F0
	void HammerMix(OBJECTSTRUCT * lpObj);	// dump 14029D420, chaos mix 134
	void WeaponMix(OBJECTSTRUCT * lpObj);	// dump 14029D730, chaos mix 135

private:
	void SendResult(OBJECTSTRUCT * lpObj, BYTE btResult);
	void WeaponMixFail(OBJECTSTRUCT * lpObj);	// dump 14029DC10

	bool m_bLoaded;
	BYTE m_btOptionUpgradeType;	// 0 full options, 1 copy from the source item
	int m_iSuccessRate;
	int m_iUpgradeCount;
	ARCHANGEL_UPGRADE m_Upgrade[MAX_ARCHANGEL_UPGRADE];
};

extern CArchangelWeapon g_ArchangelWeapon;

#endif
