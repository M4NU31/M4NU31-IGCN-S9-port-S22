//////////////////////////////////////////////////////////////////////
// ExtendedOption.cpp
#include "stdafx.h"
#include "ExtendedOption.h"
#include "HookManager.h"
#include "ItemExt.h"
#include "ItemStaticOption.h"
#include <climits>

CExtendedOption gExtendedOption;

typedef BYTE* (__cdecl* tMainInventoryObject)();
typedef BYTE* (__thiscall* tMainInventoryWindow)(BYTE* lpObject);
typedef BYTE* (__thiscall* tObjectGetItem)(BYTE* lpObject, int iPos);

static DWORD g_dwItemRemoveNext = MAIN_ITEM_REMOVE_NEXT;	// dump 10EDF8C8
static DWORD g_dwRemoveItem = (DWORD)&CExtendedOption::RemoveItem;

// integration helper (no dump address): the item getters of the main used by 10D318B0 / 10D31940 are thiscall with
// one argument that the caller removes (the dump leaves it on the stack as the second argument of 10D318F0)
static BYTE* CallMainItemGetter(DWORD dwAddress, BYTE* lpObject, int iPos)
{
	BYTE* lpResult;

	__asm
	{
		PUSH iPos;
		MOV ECX, lpObject;
		CALL dwAddress;
		ADD ESP, 4;
		MOV lpResult, EAX;
	}

	return lpResult;
}

// dump 10D31990 (entry of 0xC8ED90): RemoveItem (this of the main, item) and the replaced prologue
static void __declspec(naked) ItemRemoveHook()
{
	__asm
	{
		PUSH ECX;
		PUSH DWORD PTR SS:[ESP + 8];
		PUSH ECX;
		CALL DWORD PTR DS:[g_dwRemoveItem];
		POP ECX;
		PUSH EBP;
		MOV EBP, ESP;
		SUB ESP, 0x20;
		JMP DWORD PTR DS:[g_dwItemRemoveNext];
	}
}

// dump 10D31540
CExtendedOption::CExtendedOption()
{
	this->m_bEnabled = false;
}

// dump 10D316E0
CExtendedOption::~CExtendedOption()
{
}

// dump 10D31A90
void CExtendedOption::Init()
{
	SetOp(MAIN_ITEM_REMOVE, ASM_JMP, (DWORD)&ItemRemoveHook);
}

// dump 10D31750: the entries of every item, kept by the key of its position (GetSlotKey); a block that passes the end
// of the physical packet rejects the list before any cache mutation
void CExtendedOption::GCExtendedOptionListRecv(PMSG_EXTENDED_OPTION_LIST_RECV* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_EXTENDED_OPTION_LIST_RECV))
	{
		return;
	}

	if (lpMsg->h.c != 0xC2 || MAKEWORD(lpMsg->h.sizeL, lpMsg->h.sizeH) != iSize || lpMsg->h.headcode != 0xFA || lpMsg->h.subcode != 0xC2)
	{
		return;
	}

	BYTE* lpEnd = (BYTE*)lpMsg + iSize;
	BYTE* lpData = (BYTE*)lpMsg + sizeof(PMSG_EXTENDED_OPTION_LIST_RECV);

	// Validate every wire row before enabling the cache or replacing any entry.
	for (WORD i = 0; i < lpMsg->wItemCount; i++)
	{
		if ((size_t)(lpEnd - lpData) < sizeof(PMSG_EXTENDED_OPTION_ITEM))
		{
			return;
		}

		PMSG_EXTENDED_OPTION_ITEM* lpItem = (PMSG_EXTENDED_OPTION_ITEM*)lpData;
		BYTE* lpEntries = lpData + sizeof(PMSG_EXTENDED_OPTION_ITEM);
		size_t iEntriesSize = (size_t)lpItem->btCount * sizeof(PMSG_EXTENDED_OPTION_ENTRY);

		if (iEntriesSize > (size_t)(lpEnd - lpEntries))
		{
			return;
		}

		lpData = lpEntries + iEntriesSize;
	}

	lpData = (BYTE*)lpMsg + sizeof(PMSG_EXTENDED_OPTION_LIST_RECV);
	this->m_bEnabled = true;

	for (WORD i = 0; i < lpMsg->wItemCount; i++)
	{
		PMSG_EXTENDED_OPTION_ITEM* lpItem = (PMSG_EXTENDED_OPTION_ITEM*)lpData;
		PMSG_EXTENDED_OPTION_ENTRY* lpEntry = (PMSG_EXTENDED_OPTION_ENTRY*)(lpData + sizeof(PMSG_EXTENDED_OPTION_ITEM));

		if ((BYTE*)lpEntry > lpEnd)
		{
			break;
		}

		BYTE btCount = (lpItem->btCount > MAX_EXTENDED_OPTION) ? MAX_EXTENDED_OPTION : lpItem->btCount;

		lpData = (BYTE*)lpEntry + lpItem->btCount * sizeof(PMSG_EXTENDED_OPTION_ENTRY);

		if (lpData > lpEnd)
		{
			break;
		}

		DWORD dwKey = this->GetSlotKey(lpItem->btPos, lpMsg->btWindow);

		if (dwKey == 0)
		{
			continue;
		}

		EXTENDED_OPTION_INFO* lpInfo = &this->m_Option[dwKey];

		memset(lpInfo, 0, sizeof(EXTENDED_OPTION_INFO));

		lpInfo->bValid = true;
		lpInfo->btCount = btCount;
		memcpy(lpInfo->Entry, lpEntry, btCount * sizeof(PMSG_EXTENDED_OPTION_ENTRY));
	}
}

// dump 10D31BC0: one CItemStaticOption line per entry (option color, option text with value / probability)
void CExtendedOption::AddLines(BYTE* lpItem)
{
	EXTENDED_OPTION_INFO* lpInfo = this->Find(lpItem);

	if (lpInfo == NULL)
	{
		return;
	}

	for (int i = 0; i < lpInfo->btCount; i++)
	{
		PMSG_EXTENDED_OPTION_ENTRY* lpEntry = &lpInfo->Entry[i];

		// Network floats must truncate to representable ints before text formatting.
		if (!((double)lpEntry->fValue > (double)INT_MIN - 1.0 && (double)lpEntry->fValue < (double)INT_MAX + 1.0 &&
			(double)lpEntry->fProbability > (double)INT_MIN - 1.0 && (double)lpEntry->fProbability < (double)INT_MAX + 1.0))
		{
			continue;
		}

		ITEM_OPTION_LINE Line;

		Line.Failed = false;
		Line.Color = gItemStaticOption.GetOptionColor((BYTE)lpEntry->dwOptionId);
		Line.Text = gItemStaticOption.GetOptionText((BYTE)lpEntry->dwOptionId, (int)lpEntry->fValue, (int)lpEntry->fProbability);

		gItemStaticOption.GetLines().push_back(Line);
	}
}

// dump 10D316F0
EXTENDED_OPTION_INFO* CExtendedOption::Find(BYTE* lpItem)
{
	DWORD dwKey = CExtendedOption::GetItemKey(lpItem);

	if (dwKey == 0)
	{
		return NULL;
	}

	std::unordered_map<DWORD, EXTENDED_OPTION_INFO>::iterator it = this->m_Option.find(dwKey);

	if (it == this->m_Option.end() || it->second.bValid == false)
	{
		return NULL;
	}

	return &it->second;
}

// dump 10D319B0 (window table 10D31A70): inventory 12..203 serial of the item, other positions the equipment slot key,
// trade boxes the key of the container cell, warehouse serial of the item
DWORD CExtendedOption::GetSlotKey(BYTE btPos, BYTE btWindow)
{
	BYTE* lpItem;

	switch (btWindow)
	{
		case EXTENDED_OPTION_WINDOW_INVENTORY:
			if ((DWORD)(btPos - 12) > 0xBF)
			{
				int iSlot = CItemExt::GetSlotKeyIndex(btPos);

				return ((DWORD)iSlot <= EXTENDED_OPTION_MAX_SLOT) ? (iSlot | EXTENDED_OPTION_SLOT_KEY) : 0;
			}

			lpItem = CExtendedOption::GetInventoryItem(btPos);

			return (lpItem != NULL) ? *(DWORD*)(lpItem + 0x64) : 0;

		case EXTENDED_OPTION_WINDOW_TRADE:
			return CExtendedOption::GetContainerKey(CExtendedOption::GetContainer(0xA8), btPos);

		case EXTENDED_OPTION_WINDOW_WAREHOUSE:
			lpItem = CExtendedOption::GetWarehouseItem(btPos);

			return (lpItem != NULL) ? *(DWORD*)(lpItem + 0x64) : 0;

		case EXTENDED_OPTION_WINDOW_TRADE_TARGET:
			return CExtendedOption::GetContainerKey(CExtendedOption::GetContainer(0xA4), btPos);
	}

	return 0;
}

// dump 10D31AB0: equipped items (+0x6C == 1) by slot (+0x6B), the others by serial (+0x64)
DWORD CExtendedOption::GetItemKey(BYTE* lpItem)
{
	if (lpItem == NULL)
	{
		return 0;
	}

	if (lpItem[0x6C] == 1)
	{
		return lpItem[0x6B] | EXTENDED_OPTION_SLOT_KEY;
	}

	return *(DWORD*)(lpItem + 0x64);
}

// dump 10D31AE0: the entry of the serial goes when the item is in the list of the owner (+0x04) and no other item of
// the list has the same serial
void __stdcall CExtendedOption::RemoveItem(BYTE* lpOwner, BYTE* lpItem)
{
	if (lpItem == NULL)
	{
		return;
	}

	BYTE* lpHead = *(BYTE**)(lpOwner + 4);
	bool bFound = false;

	for (BYTE* lpNode = *(BYTE**)lpHead; lpNode != lpHead; lpNode = *(BYTE**)lpNode)
	{
		BYTE* lpOther = *(BYTE**)(lpNode + 8);

		if (lpOther == lpItem)
		{
			bFound = true;
		}
		else if (lpOther != NULL && *(DWORD*)(lpOther + 0x64) == *(DWORD*)(lpItem + 0x64))
		{
			return;
		}
	}

	if (bFound == false)
	{
		return;
	}

	gExtendedOption.m_Option.erase(*(DWORD*)(lpItem + 0x64));
}

// dump 10D318B0
BYTE* CExtendedOption::GetInventoryItem(int iPos)
{
	BYTE* lpObject = ((tMainInventoryObject)MAIN_INVENTORY_OBJECT)();

	if (lpObject == NULL || (static_cast<DWORD>(iPos) - 12u) > 0xBF)
	{
		return NULL;
	}

	return CExtendedOption::GetObjectItem(CallMainItemGetter(MAIN_INVENTORY_GET, lpObject, iPos - 12), iPos - 12);
}

// dump 10D31940
BYTE* CExtendedOption::GetWarehouseItem(int iPos)
{
	BYTE* lpObject = ((tMainInventoryObject)MAIN_INVENTORY_OBJECT)();

	if (lpObject == NULL)
	{
		return NULL;
	}

	if (iPos >= 0x78)
	{
		return CExtendedOption::GetObjectItem(CallMainItemGetter(MAIN_WAREHOUSE_GET2, lpObject, iPos - 0x78), iPos - 0x78);
	}

	return CExtendedOption::GetObjectItem(CallMainItemGetter(MAIN_WAREHOUSE_GET, lpObject, iPos), iPos);
}

// dump 10D31910
BYTE* CExtendedOption::GetContainer(int iOffset)
{
	BYTE* lpObject = ((tMainInventoryObject)MAIN_INVENTORY_OBJECT)();

	if (lpObject == NULL)
	{
		return NULL;
	}

	BYTE* lpWindow = ((tMainInventoryWindow)MAIN_INVENTORY_WINDOW)(lpObject);

	if (lpWindow == NULL)
	{
		return NULL;
	}

	return *(BYTE**)(lpWindow + iOffset);
}

// dump 10D31D60: cell iPos of the container (width +0x2C, height +0x30, cells +0x38)
DWORD CExtendedOption::GetContainerKey(BYTE* lpContainer, int iPos)
{
	if (lpContainer == NULL || iPos < 0)
	{
		return 0;
	}

	// Native IMUL keeps the low 32 bits before its signed comparison.
	DWORD dwCount = static_cast<DWORD>(*(int*)(lpContainer + 0x30))
		* static_cast<DWORD>(*(int*)(lpContainer + 0x2C));
	int iCount;
	memcpy(&iCount, &dwCount, sizeof(iCount));

	if (iPos >= iCount)
	{
		return 0;
	}

	DWORD* lpCell = *(DWORD**)(lpContainer + 0x38);

	if (lpCell == NULL)
	{
		return 0;
	}

	return lpCell[iPos];
}

// dump 10D318F0: virtual 0x68 of the object returned by the main getter
BYTE* CExtendedOption::GetObjectItem(BYTE* lpObject, int iPos)
{
	if (lpObject == NULL)
	{
		return NULL;
	}

	return ((tObjectGetItem)(*(DWORD**)lpObject)[0x68 / 4])(lpObject, iPos);
}
