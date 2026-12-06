//////////////////////////////////////////////////////////////////////
// CollectItemCount.h
// S22 Items\CollectitemCount.xml (dump CollectItemCount 1402D3C30..1402D3F30): the Mastery Horn Crystals (ItemKindA 29)
// keep a count in CItem::m_ExtOption[1..2] (big endian, CItem+281/282) instead of the durability, and the stacks of the
// same crystal join up to the Count of this file
#ifndef COLLECTITEMCOUNT_H
#define COLLECTITEMCOUNT_H

#include "zzzitem.h"

class CMapItem;

class CCollectItemCount
{
public:
	CCollectItemCount();
	virtual ~CCollectItemCount();

	void Load(char * szFileName);
	int GetMaxCount(int iItemCode);	// dump 1402D3EC0, 0 = not a collect item

	static bool IsCollectItem(int iItemCode);
	static int GetCount(CItem * lpItem) { return (lpItem->m_ExtOption[1] << 8) | lpItem->m_ExtOption[2]; }
	static void SetCount(CItem * lpItem, int iCount) { lpItem->m_ExtOption[1] = HIBYTE(iCount); lpItem->m_ExtOption[2] = LOBYTE(iCount); }

	int FindStack(int aIndex, int iItemCode, int iMaxCount);	// dump 140698040
	int JoinStack(int aIndex, int iMapNumber, int iItemNum, CMapItem * lpItem);	// dump 1406980F0

private:
	std::map<int, int> m_mapMaxCount;	// item code -> max count
};

extern CCollectItemCount g_CollectItemCount;

#endif
