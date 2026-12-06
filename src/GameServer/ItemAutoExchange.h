//////////////////////////////////////////////////////////////////////
// ItemAutoExchange.h
// S22 Plugins\AutoExchange.xml (dump CItemAutoExchange 141299100, loader 1402E9A20, DoExchange 1402EA260 from
// CGItemGetRequest, switch 1402EA210 = Commands.ini AutoExchangeSwitchCMD 547): with the switch on, the items of the list
// picked up from the ground are exchanged for coins.
#ifndef ITEMAUTOEXCHANGE_H
#define ITEMAUTOEXCHANGE_H

#pragma once

#define AUTO_EXCHANGE_QUEST_BYTE	97	// the switch is m_Quest[97] (dump PlayerData+0xA9B3 = m_Quest +0x61), saved with the character; 1 on

enum AUTO_EXCHANGE_COIN	// <Item CoinType>, CGMMng::GetCoinName
{
	AUTO_EXCHANGE_COIN_WCOIN = 0,
	AUTO_EXCHANGE_COIN_GOBLIN_POINT = 1,
	AUTO_EXCHANGE_COIN_ZEN = 2,
	AUTO_EXCHANGE_COIN_RUUD = 3,
	AUTO_EXCHANGE_COIN_GENS_CONTRIBUTION = 4,
};

struct AUTO_EXCHANGE_ITEM	// dump 20 bytes
{
	WORD wItemType;	// +0 Cat * 512 + Index
	int iMinLevel;	// +4
	int iMaxLevel;	// +8
	BYTE btCoinType;	// +12
	int iCoinValue;	// +16
};

class CItemAutoExchange
{
public:
	CItemAutoExchange();	// dump 1402E9940
	virtual ~CItemAutoExchange();

	void Load(LPSTR szFile);	// dump 1402E9A20
	bool IsEnable() { return this->m_bEnable; }	// dump 1400B8530
	void SetSwitch(int aIndex, BYTE btSwitch);	// dump 1402EA210
	bool DoExchange(int aIndex, WORD wItemType, BYTE btItemLevel);	// dump 1402EA260

private:
	void Clear();	// dump 1402E99F0

	bool m_bEnable;	// +0
	std::vector<AUTO_EXCHANGE_ITEM> m_vtItem;	// +8
	std::string m_strMessage;	// +32: exchange notice (item name, value, coin name, goblin points)
	std::string m_strMessageOn;	// +64
	std::string m_strMessageOff;	// +96
	BYTE m_btRGB[3];	// +128 "R;G;B"
};

extern CItemAutoExchange g_ItemAutoExchange;

#endif
