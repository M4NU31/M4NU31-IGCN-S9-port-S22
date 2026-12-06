// ItemUpgradeRestriction.cpp: S22 CItemUpgradeRestriction (dump 1400AC890..1400ACCE0)
#include "stdafx.h"
#include "ItemUpgradeRestriction.h"
#include "TLog.h"
#include "zzzitem.h"

CItemUpgradeRestriction g_ItemUpgradeRestriction;

CItemUpgradeRestriction::CItemUpgradeRestriction()
{
	this->m_bLoaded = false;
	this->m_bEnable = false;
}

CItemUpgradeRestriction::~CItemUpgradeRestriction()
{
}

// dump 1400AC9D0: <ItemUpgradeRestriction Enable> with <Item Cat Index Bless Soul Life PlusItemMix CustomJewel>, the first
// row of an item is kept
void CItemUpgradeRestriction::Load(char * szFileName)
{
	this->m_bLoaded = false;
	this->m_bEnable = false;
	this->m_mapItem.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.Add("[ItemUpgradeRestriction] %s not loaded (%s), every upgrade is allowed", szFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("ItemUpgradeRestriction");
	this->m_bEnable = main.attribute("Enable").as_int(0) != 0;

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling())
	{
		int iItemCode = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));

		if (this->m_mapItem.find(iItemCode) != this->m_mapItem.end())
		{
			continue;
		}

		BYTE * lpAllow = this->m_mapItem[iItemCode];

		lpAllow[ITEM_UPGRADE_BLESS] = item.attribute("Bless").as_int(0) != 0;
		lpAllow[ITEM_UPGRADE_SOUL] = item.attribute("Soul").as_int(0) != 0;
		lpAllow[ITEM_UPGRADE_LIFE] = item.attribute("Life").as_int(0) != 0;
		lpAllow[ITEM_UPGRADE_PLUS_ITEM_MIX] = item.attribute("PlusItemMix").as_int(0) != 0;
		lpAllow[ITEM_UPGRADE_CUSTOM_JEWEL] = item.attribute("CustomJewel").as_int(0) != 0;
	}

	this->m_bLoaded = true;
	g_Log.Add("[ItemUpgradeRestriction] %s loaded, Enable %d, %d items", szFileName, this->m_bEnable, (int)this->m_mapItem.size());
}

// dump 1400ACCE0
bool CItemUpgradeRestriction::IsAllowed(int iItemCode, int iUpgradeType)
{
	if (this->m_bLoaded == false || this->m_bEnable == false)
	{
		return true;
	}

	std::map<int, BYTE[MAX_ITEM_UPGRADE_TYPE]>::iterator it = this->m_mapItem.find(iItemCode);

	if (it == this->m_mapItem.end() || iUpgradeType < 0 || iUpgradeType >= MAX_ITEM_UPGRADE_TYPE)
	{
		return true;
	}

	return it->second[iUpgradeType] != 0;
}
