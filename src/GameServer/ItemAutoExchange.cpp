//////////////////////////////////////////////////////////////////////
// ItemAutoExchange.cpp
#include "stdafx.h"
#include "ItemAutoExchange.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "GMMng.h"
#include "GensSystem.h"
#include "NoticeSystem.h"
#include "zzzitem.h"

CItemAutoExchange g_ItemAutoExchange;

CItemAutoExchange::CItemAutoExchange()
{
	this->m_bEnable = false;
	memset(this->m_btRGB, 0, sizeof(this->m_btRGB));
}

CItemAutoExchange::~CItemAutoExchange()
{
}

void CItemAutoExchange::Clear()
{
	this->m_vtItem.clear();
	this->m_strMessage.clear();
}

void CItemAutoExchange::Load(LPSTR szFile)
{
	this->Clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;	// the dump keeps the old switch and messages
	}

	pugi::xml_node main = file.child("AutoExchange");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);

	if (this->m_bEnable == false)
	{
		return;
	}

	this->m_strMessage = main.attribute("Message").as_string("");
	this->m_strMessageOn = main.attribute("MessageOn").as_string("");
	this->m_strMessageOff = main.attribute("MessageOff").as_string("");

	std::string strRGB = main.attribute("RGB").as_string("");	// boost char_separator ";", empty tokens dropped
	size_t iPos = 0;
	int iColor = 0;

	while (iColor < 3 && iPos < strRGB.size())
	{
		size_t iEnd = strRGB.find(';', iPos);

		if (iEnd == std::string::npos)
		{
			iEnd = strRGB.size();
		}

		if (iEnd > iPos)
		{
			this->m_btRGB[iColor++] = (BYTE)atoi(strRGB.substr(iPos, iEnd - iPos).c_str());
		}

		iPos = iEnd + 1;
	}

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling())
	{
		AUTO_EXCHANGE_ITEM Item;

		Item.wItemType = (WORD)ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
		Item.iMinLevel = item.attribute("ItemMinLevel").as_int(0);
		Item.iMaxLevel = item.attribute("ItemMaxLevel").as_int(15);
		Item.btCoinType = item.attribute("CoinType").as_int(0);
		Item.iCoinValue = item.attribute("CoinValue").as_int(0);

		this->m_vtItem.push_back(Item);
	}

	g_Log.AddC(TColor::BurlyWood, "[ItemAutoExchange] File Loaded");
}

// dump 1402EA210: AutoExchangeSwitchCMD <0 | 1>, PlayerData +43443
void CItemAutoExchange::SetSwitch(int aIndex, BYTE btSwitch)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	gObj[aIndex].m_PlayerData->m_Quest[AUTO_EXCHANGE_QUEST_BYTE] = btSwitch;	// dump 1402EA226: PlayerData+43443

	g_NoticeSystem.SendColorNotice(aIndex, (LPSTR)((btSwitch == 1) ? this->m_strMessageOn : this->m_strMessageOff).c_str(), this->m_btRGB);
}

// dump 1402EA260: true when the picked up item was exchanged (the caller removes it from the inventory), also true for an
// item of the list out of its level range
bool CItemAutoExchange::DoExchange(int aIndex, WORD wItemType, BYTE btItemLevel)
{
	if (this->m_bEnable == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_Quest[AUTO_EXCHANGE_QUEST_BYTE] != 1)
	{
		return false;
	}

	for (std::vector<AUTO_EXCHANGE_ITEM>::iterator it = this->m_vtItem.begin(); it != this->m_vtItem.end(); it++)
	{
		if (it->wItemType != wItemType)
		{
			continue;
		}

		if (btItemLevel < it->iMinLevel || btItemLevel > it->iMaxLevel)
		{
			return true;
		}

		switch (it->btCoinType)
		{
			case AUTO_EXCHANGE_COIN_WCOIN:
			case AUTO_EXCHANGE_COIN_GOBLIN_POINT:
				{
					cManager.CoinAdd(aIndex, it->btCoinType, it->iCoinValue, "CItemAutoExchange::DoExchange", 0);

					char szMsg[512];

					sprintf(szMsg, this->m_strMessage.c_str(), ItemAttribute[wItemType].Name, it->iCoinValue,
						cManager.GetCoinName(it->btCoinType), lpObj->m_PlayerData->m_GoblinPoint);
					g_NoticeSystem.SendColorNotice(aIndex, szMsg, this->m_btRGB);
				}
				return true;

			case AUTO_EXCHANGE_COIN_ZEN:
				{
					__int64 iMoney = (__int64)lpObj->m_PlayerData->Money + it->iCoinValue;

					lpObj->m_PlayerData->Money = (iMoney < 2000000000) ? (int)iMoney : 2000000000;
					GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
				}
				return true;

			case AUTO_EXCHANGE_COIN_RUUD:
				{
					__int64 iRuud = (__int64)lpObj->m_PlayerData->Ruud + it->iCoinValue;

					lpObj->m_PlayerData->Ruud = (iRuud <= 2000000000) ? (int)iRuud : 2000000000;
					GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, it->iCoinValue, true);
				}
				return true;

			case AUTO_EXCHANGE_COIN_GENS_CONTRIBUTION:
				lpObj->m_PlayerData->m_ContributePoint += it->iCoinValue;
				g_GensSystem.GDReqSaveContributePoint(lpObj);	// dump 1402DD0A0
				return true;
		}
	}

	return false;
}
