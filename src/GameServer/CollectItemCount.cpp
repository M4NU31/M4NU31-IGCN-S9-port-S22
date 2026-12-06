//////////////////////////////////////////////////////////////////////
// CollectItemCount.cpp
#include "stdafx.h"
#include "CollectItemCount.h"
#include "user.h"
#include "protocol.h"
#include "MapClass.h"
#include "MapItem.h"
#include "GameMain.h"
#include "TLog.h"
#include "pugixml.hpp"

CCollectItemCount g_CollectItemCount;

CCollectItemCount::CCollectItemCount()
{
}

CCollectItemCount::~CCollectItemCount()
{
}

// dump 1402D3CC0
void CCollectItemCount::Load(char * szFileName)
{
	this->m_mapMaxCount.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file [%s]", szFileName, res.description());
		return;
	}

	for (pugi::xml_node item = file.child("CollectItemCount").child("Item"); item; item = item.next_sibling())
	{
		int iItemCode = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));

		this->m_mapMaxCount[iItemCode] = item.attribute("Count").as_int(0);
	}

	g_Log.Add("[CollectItemCount] %s file load", szFileName);
}

int CCollectItemCount::GetMaxCount(int iItemCode)
{
	std::map<int, int>::iterator it = this->m_mapMaxCount.find(iItemCode);

	return (it == this->m_mapMaxCount.end()) ? 0 : it->second;
}

bool CCollectItemCount::IsCollectItem(int iItemCode)
{
	return iItemCode >= 0 && iItemCode < MAX_ITEMS && ItemAttribute[iItemCode].ItemKindA == ITEM_KIND_A_HORN_CRYSTAL;
}

// a stack of the inventory (no equipment) of the same crystal, level 0 and room left
int CCollectItemCount::FindStack(int aIndex, int iItemCode, int iMaxCount)
{
	LPOBJ lpObj = &gObj[aIndex];

	for (int i = INVETORY_WEAR_SIZE; i < MAIN_INVENTORY_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == TRUE && lpItem->m_Type == iItemCode && lpItem->m_Level == 0 && CCollectItemCount::GetCount(lpItem) < iMaxCount)
		{
			return i;
		}
	}

	return -1;
}

// the crystal on the ground goes into the stacks of the inventory; a part that does not fit stays on the ground, -1 = not joined
int CCollectItemCount::JoinStack(int aIndex, int iMapNumber, int iItemNum, CMapItem * lpItem)
{
	int iMaxCount = this->GetMaxCount(lpItem->m_Type);

	if (iMaxCount <= 0)
	{
		return -1;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int n = 0; n < MAIN_INVENTORY_SIZE; n++)
	{
		int iPos = this->FindStack(aIndex, lpItem->m_Type, iMaxCount);

		if (iPos == -1)
		{
			break;
		}

		CItem * lpStack = &lpObj->pInventory[iPos];
		int iTotal = CCollectItemCount::GetCount(lpStack) + CCollectItemCount::GetCount(lpItem);

		if (iTotal > iMaxCount)
		{
			CCollectItemCount::SetCount(lpItem, iTotal - iMaxCount);
			CCollectItemCount::SetCount(lpStack, iMaxCount);
			GSProtocol.GCItemDurSend(aIndex, iPos, (BYTE)lpStack->m_Durability, 0, iMaxCount);
			continue;
		}

		if (MapC[iMapNumber].ItemGive(aIndex, iItemNum, true) == TRUE)
		{
			CCollectItemCount::SetCount(lpStack, iTotal);
			GSProtocol.GCItemDurSend(aIndex, iPos, (BYTE)lpStack->m_Durability, 0, iTotal);
			return iPos;
		}

		break;
	}

	return -1;
}
