//////////////////////////////////////////////////////////////////////
// ItemOverlapUpgrade.cpp
#include "stdafx.h"
#include "ItemOverlapUpgrade.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "zzzitem.h"
#include "ItemSocketOptionSystem.h"
#include "StaticOptionSystem.h"

CItemOverlapUpgrade g_ItemOverlapUpgrade;

CItemOverlapUpgrade::CItemOverlapUpgrade()
{
	this->m_bEnable = false;
}

CItemOverlapUpgrade::~CItemOverlapUpgrade()
{
}

// dump 140330460: the socket necklaces keep 3 slots at most (1406BE200)
static void OverlapClampSocketCount(WORD wItemType, BYTE & btCount)
{
	if (g_SocketOptionSystem.IsEnableSocketItem(wItemType) == true && g_SocketOptionSystem.GetSlotCount(wItemType) == 3 && btCount > 3)
	{
		btCount = 3;
	}
}

void CItemOverlapUpgrade::Load(LPSTR szFile)
{
	this->m_vtLink.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node main = file.child("ItemOverlayAutomaticUpgrade");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);

	for (pugi::xml_node link = main.child("LinkId"); link; link = link.next_sibling())
	{
		ITEM_OVERLAP_UPGRADE Link;

		memset(&Link, 0, sizeof(Link));
		Link.wItemType = (WORD)ITEMGET(link.attribute("ItemCat").as_int(0), link.attribute("Index").as_int(0));
		Link.wSuccessRate = link.attribute("SuccessRate").as_int(10000);
		Link.btMinLevel = link.attribute("ItemMinLevel").as_int(0);
		Link.btMaxLevel = link.attribute("ItemMaxLevel").as_int(0);
		Link.btNoSkill = link.attribute("Skill").as_int(0);
		Link.btNoLuck = link.attribute("Luck").as_int(0);
		Link.btMinOption = link.attribute("Option").as_int(0);
		Link.btExcellent = link.attribute("Exc").as_int(0);
		Link.btSetItem = link.attribute("SetItem").as_int(0);
		Link.btSocketCount = link.attribute("SocketCount").as_int(0);
		OverlapClampSocketCount(Link.wItemType, Link.btSocketCount);
		Link.btElemental = link.attribute("ElementalItem").as_int(0);
		Link.iOverlap = link.attribute("Overlap").as_int(0);
		Link.wResultType = (WORD)ITEMGET(link.attribute("ResultItemCat").as_int(0), link.attribute("ResultIndex").as_int(0));
		Link.btResultMinLevel = link.attribute("ResultItemMinLevel").as_int(0);
		Link.btResultMaxLevel = link.attribute("ResultItemMaxLevel").as_int(0);
		Link.btResultSkill = link.attribute("ResultSkill").as_int(0);
		Link.btResultLuck = link.attribute("ResultLuck").as_int(0);
		Link.btResultOption = link.attribute("ResultOption").as_int(0);
		Link.btResultExcellent = link.attribute("ResultExc").as_int(0);
		Link.btResultSetItem = link.attribute("ResultSetItem").as_int(0);
		Link.btResultSocketCount = link.attribute("ResultSocketCount").as_int(0);
		OverlapClampSocketCount(Link.wResultType, Link.btResultSocketCount);
		Link.btResultElemental = link.attribute("ResultElementalItem").as_int(0);

		this->m_vtLink.push_back(Link);
	}
}

// dump 140330950: the first link with an item of the inventory that matches its conditions and Overlap items of its type and
// level range is done; the inventory needs a free 2x4 place (else BF:0D result 2, as the lucky coin trade)
bool CItemOverlapUpgrade::Upgrade(LPOBJ lpObj)
{
	if (this->m_bEnable == false)
	{
		return false;
	}

	int aIndex = lpObj->m_Index;

	if (CheckInventoryEmptySpace(lpObj, 4, 2) == FALSE)
	{
		GSProtocol.GCAnsLuckyCoinTrade(aIndex, 2);
		return true;
	}

	for (std::vector<ITEM_OVERLAP_UPGRADE>::iterator it = this->m_vtLink.begin(); it != this->m_vtLink.end(); it++)
	{
		for (int n = INVETORY_WEAR_SIZE; n < INVENTORY_SIZE; n++)
		{
			CItem * lpItem = &lpObj->pInventory[n];

			if (lpItem->IsItem() != TRUE || lpItem->m_Type != it->wItemType)
			{
				continue;
			}

			if (lpItem->m_Level < it->btMinLevel || lpItem->m_Level > it->btMaxLevel)
			{
				continue;
			}

			if (it->btExcellent != 0 && lpItem->m_NewOption != it->btExcellent)
			{
				continue;
			}

			if (it->btSetItem != 0 && lpItem->m_SetOption != it->btSetItem)
			{
				continue;
			}

			if (it->btSocketCount != 0 && GetItemSocketSlotCount(lpItem) < it->btSocketCount)
			{
				continue;
			}

			if (it->btElemental != 0 && lpItem->m_BonusSocketOption != it->btElemental)
			{
				continue;
			}

			if (it->btMinOption != 0 && lpItem->m_Option3 < it->btMinOption)
			{
				continue;
			}

			if ((it->btNoSkill != 0 && lpItem->m_Option1 == 1) || (it->btNoLuck != 0 && lpItem->m_Option2 == 1))
			{
				continue;
			}

			if (gObjGetItemCountLevelRange(aIndex, it->wItemType, it->btMinLevel, it->btMaxLevel) < it->iOverlap)
			{
				continue;
			}

			gObjDeleteItemCountLevelRange(aIndex, it->wItemType, it->btMinLevel, it->btMaxLevel, it->iOverlap);

			if (rand() % 10000 < it->wSuccessRate)
			{
				ItemCreate(aIndex, 222, 0, 0, it->wResultType, it->btResultMinLevel, 0, it->btResultSkill, it->btResultLuck,
					it->btResultOption, aIndex, it->btResultExcellent, it->btResultSetItem, 0, NULL, it->btResultElemental);	// 222: into the inventory
			}

			return true;
		}
	}

	return false;
}
