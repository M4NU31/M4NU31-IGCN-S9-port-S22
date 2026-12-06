//////////////////////////////////////////////////////////////////////
// CustomMapRequirements.h
// S22 Plugins\CustomMapRequirements.xml (dump 14009E9A0 / 14009ED20 / 14009EED0 / 14009EFD0, object 1410A3160): a map
// costs coins / zen and items to enter by the warp window and every RenewTime seconds to stay; without them the user goes
// to MoveGate
#ifndef CUSTOMMAPREQUIREMENTS_H
#define CUSTOMMAPREQUIREMENTS_H

#pragma once

#include <string>

#define MAX_CUSTOM_MAP_REQUIREMENTS	200	// dump 14009EAE7 (0xC8 maps)

struct CUSTOM_MAP_REQUIREMENT	// 24 bytes (dump 14009E940)
{
	BYTE btMapNumber;	// 0: 0xFF no entry
	BYTE btCoinType;	// 1: 0 / 1 coins of CGMMng::CoinCheck, 2 zen
	int iCoinValue;	// 4: 0 none
	short sItem;	// 8: ItemCat * 512 + ItemIndex, -1 none
	BYTE btItemLevel;	// A
	int iItemCount;	// C: 0 none
	int iRenewTime;	// 10: seconds between charges
	int iMoveGate;	// 14: gate without the requirements, -1 none
};

class CCustomMapRequirements
{
public:

	CCustomMapRequirements();
	virtual ~CCustomMapRequirements();

	void Load(const char * szFile);	// dump 14009E9A0 (the caller and the file name are protected code)
	bool IsEnabled() { return this->m_bEnabled; }
	bool IsRequirementMap(int iMapNumber);
	bool CheckRequirement(int aIndex, BYTE btMapNumber);	// dump 14009ED20
	void ChargeRequirement(int aIndex, BYTE btMapNumber);	// dump 14009EED0
	void Run();	// dump 14009EFD0, every second

private:

	void Clear();	// dump 14009E940
	void SendTimer(int aIndex, int iSeconds);	// dump 14009ECE0

	CUSTOM_MAP_REQUIREMENT m_Map[MAX_CUSTOM_MAP_REQUIREMENTS];	// dump +0
	bool m_bEnabled;	// dump +0x12C0
	std::string m_strItemReqMsg;	// dump +0x12C8: format of the missing items text (item name, level, count)
};

extern CCustomMapRequirements g_CustomMapRequirements;

#endif
