//////////////////////////////////////////////////////////////////////
// LevelUpReward.cpp
// S22 Plugins\LevelUpReward.xml (dump LevelUpRewardCMD, see LevelUpReward.h for the file format)
#include "stdafx.h"
#include "LevelUpReward.h"
#include "user.h"
#include "TLog.h"
#include "zzzitem.h"
#include "GMMng.h"
#include "NoticeSystem.h"
#include "DSProtocol.h"
#include "MiracleBoxShop.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"

CLevelUpRewardCMD g_LevelUpReward;	// dump 1412D8B70 (destructor 140348510)

CLevelUpRewardCMD::CLevelUpRewardCMD()
{
	this->m_bEnabled = false;
	memset(this->m_btRGB, 0, sizeof(this->m_btRGB));
}

CLevelUpRewardCMD::~CLevelUpRewardCMD()
{
}

// dump 140348570: no log on a load error (the dump keeps the previous values); the dump does not clear the conditions
// either (loaded once at the start), the port clears them so a reload does not keep the old ones
void CLevelUpRewardCMD::LoadFile(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	this->m_mapCondition.clear();

	pugi::xml_node main = file.child("LevelUpReward");

	this->m_bEnabled = main.attribute("Enabled").as_bool(false);
	this->m_strMessage = main.attribute("Message").as_string("");
	this->m_strItemRewardMsg = main.attribute("ItemRewardMsg").as_string("");

	// dump 1403486A9: std::regex token split on ";" and std::stoi, 3 values at most
	std::string strRGB = main.attribute("RewardRGB").as_string("");
	size_t iPos = 0;
	int iColor = 0;

	while (iColor < 3 && iPos < strRGB.size())
	{
		size_t iEnd = strRGB.find(';', iPos);

		if (iEnd == std::string::npos)
		{
			iEnd = strRGB.size();
		}

		this->m_btRGB[iColor++] = (BYTE)atoi(strRGB.substr(iPos, iEnd - iPos).c_str());
		iPos = iEnd + 1;
	}

	if (this->m_bEnabled == false)
	{
		return;
	}

	for (pugi::xml_node condition = main.child("Condition"); condition; condition = condition.next_sibling())
	{
		LEVELUP_REWARD_CONDITION Condition;

		Condition.iLevel = condition.attribute("Level").as_int(0);
		Condition.iCoinType = condition.attribute("RewardCoinType").as_int(0);
		Condition.iCoinValue = condition.attribute("RewardCoinValue").as_int(0);

		for (pugi::xml_node item = condition.child("RewardItems").child("Item"); item; item = item.next_sibling())
		{
			LEVELUP_REWARD_ITEM Item;

			Item.wItemID = (WORD)(item.attribute("Cat").as_int(0) * MAX_SUBTYPE_ITEMS + item.attribute("Index").as_int(0));
			Item.btMinLevel = item.attribute("ItemMinLevel").as_int(0);
			Item.btMaxLevel = item.attribute("ItemMaxLevel").as_int(0);
			Item.btDurability = item.attribute("Durability").as_int(0);
			Item.btSkill = item.attribute("Skill").as_int(0);
			Item.btLuck = item.attribute("Luck").as_int(0);
			Item.btOption = item.attribute("Option").as_int(0);
			Item.btExc = item.attribute("Exc").as_int(0);
			Item.btSetItem = item.attribute("SetItem").as_int(0);
			Item.btSocketCount = item.attribute("SocketCount").as_int(0);

			// dump 140348DD0 (1406BE200): the socket necklaces have 3 slots at most
			if (g_SocketOptionSystem.IsEnableSocketItem(Item.wItemID) == true && Item.wItemID >= ITEMGET(20,39) && Item.wItemID <= ITEMGET(20,42) &&
				Item.btSocketCount > 3)
			{
				Item.btSocketCount = 3;
			}

			Item.btElemental = item.attribute("ElementalItem").as_int(0);
			Condition.vtItems.push_back(Item);
		}

		if (this->m_mapCondition.find(Condition.iLevel) == this->m_mapCondition.end())	// dump 140348FEF: a repeated Level is ignored
		{
			this->m_mapCondition.insert(std::pair<int, LEVELUP_REWARD_CONDITION>(Condition.iLevel, Condition));
		}
	}
}

// dump 1403491A0: gObjSetCharacter and the normal level up (after Level++)
void CLevelUpRewardCMD::CheckReward(LPOBJ lpObj)
{
	if (this->m_bEnabled == false)
	{
		return;
	}

	BYTE & btStep = lpObj->m_PlayerData->m_Quest[LEVELUP_REWARD_QUEST_BYTE];

	if (btStep == 0xFF)
	{
		btStep = 0;
	}

	int iPos = 0;

	for (std::map<int, LEVELUP_REWARD_CONDITION>::iterator It = this->m_mapCondition.begin(); It != this->m_mapCondition.end(); It++, iPos++)
	{
		if (It->second.iLevel <= lpObj->Level && btStep <= iPos)
		{
			this->Reward(lpObj, It->second.iLevel);
			btStep = iPos + 1;
		}
	}
}

// dump 1403492A0
void CLevelUpRewardCMD::Reward(LPOBJ lpObj, int iLevel)
{
	std::map<int, LEVELUP_REWARD_CONDITION>::iterator It = this->m_mapCondition.find(iLevel);

	if (It == this->m_mapCondition.end())
	{
		return;
	}

	LEVELUP_REWARD_CONDITION & Condition = It->second;
	char szMsg[256];

	if (Condition.iCoinValue > 0)
	{
		cManager.CoinAdd(lpObj->m_Index, Condition.iCoinType - 1, Condition.iCoinValue, "LevelUpRewardCMD::Reward", 0);	// dump CoinMng 1402D3860

		// dump 140349375: Message gets (coin value, coin name)
		_snprintf(szMsg, sizeof(szMsg) - 1, this->m_strMessage.c_str(), Condition.iCoinValue, cManager.GetCoinName(Condition.iCoinType - 1));
		szMsg[sizeof(szMsg) - 1] = 0;
		g_NoticeSystem.SendColorNotice(lpObj->m_Index, szMsg, this->m_btRGB);	// dump 14040A010
	}

	for (std::vector<LEVELUP_REWARD_ITEM>::iterator Item = Condition.vtItems.begin(); Item != Condition.vtItems.end(); Item++)
	{
		BYTE btLevel = Item->btMinLevel;
		int iRange = Item->btMaxLevel - Item->btMinLevel;

		if (iRange > 0)
		{
			btLevel += rand() % iRange;	// dump 1403493C5: ItemMaxLevel itself is never rolled
		}

		BYTE btSetOption = 0;

		if (Item->btSetItem != 0)
		{
			btSetOption = gSetItemOption.GenSetOption(Item->wItemID);	// dump 1403493D9
		}

		BYTE btSocketOption[MAX_SOCKET_OPTION];
		memset(btSocketOption, 0xFF, sizeof(btSocketOption));

		if (Item->btSocketCount != 0)
		{
			memset(btSocketOption, 0xFE, min(Item->btSocketCount, MAX_SOCKET_OPTION));	// dump 140349409: empty slots
		}

		// dump 140349519 (1403B7980): map 213 = the MiracleBoxShop answer of ItemSerialCreateRecv, LootIndex = aIndex, no
		// period. Dump bug fixed: Exc is loaded but the dump always sends NewOption 0; the port sends it.
		ItemCreateEx(lpObj->m_Index, MIRACLEBOX_ITEM_CREATE_MAP, (BYTE)lpObj->X, (BYTE)lpObj->Y, Item->wItemID, btLevel, Item->btDurability,
			Item->btSkill, Item->btLuck, Item->btOption, lpObj->m_Index, Item->btExc, btSetOption, 0, btSocketOption, Item->btElemental, NULL, -1);

		_snprintf(szMsg, sizeof(szMsg) - 1, this->m_strItemRewardMsg.c_str(), (Item->wItemID < MAX_ITEMS) ? ItemAttribute[Item->wItemID].Name : "");	// dump 140349548
		szMsg[sizeof(szMsg) - 1] = 0;
		g_NoticeSystem.SendColorNotice(lpObj->m_Index, szMsg, this->m_btRGB);
	}
}
