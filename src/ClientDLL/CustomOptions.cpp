#include "stdafx.h"
#include "CustomOptions.h"

CCustomOptions gCustomOptions;

// S22 IGC_dump.dll sub_10D2DD40: four numeric cache ranges, all 0xFF.
// Window selectors 2 and 5 are recovered from the Clear jump table; their UI roles remain unidentified.
CCustomOptions::CCustomOptions()
{
	memset(this->m_Inventory, 0xFF, sizeof(this->m_Inventory));
	memset(this->m_Trade, 0xFF, sizeof(this->m_Trade));
	memset(this->m_CacheWindow2, 0xFF, sizeof(this->m_CacheWindow2));
	memset(this->m_CacheWindow5, 0xFF, sizeof(this->m_CacheWindow5));
}

// S22 IGC_dump.dll sub_10D2DFD0: cache arrays have no external lifetime.
CCustomOptions::~CCustomOptions()
{
}

// Local integration for the inventory/trade ranges addressed by sub_10D2E060 and sub_10D2E160.
CUSTOM_ITEM_OPTION_DATA* CCustomOptions::GetEntry(int iPosition, BYTE btWindow)
{
	if (iPosition < 0)
	{
		return NULL;
	}

	if (btWindow == 0 && iPosition < CUSTOM_OPTION_INVENTORY_SIZE)
	{
		return &this->m_Inventory[iPosition];
	}

	if (btWindow == 1 && iPosition < CUSTOM_OPTION_TRADE_SIZE)
	{
		return &this->m_Trade[iPosition];
	}

	if (btWindow == 2 && iPosition < CUSTOM_OPTION_WINDOW2_SIZE)
	{
		return &this->m_CacheWindow2[iPosition];
	}

	if (btWindow == 5 && iPosition < CUSTOM_OPTION_WINDOW5_SIZE)
	{
		return &this->m_CacheWindow5[iPosition];
	}

	return NULL;
}

// S22 IGC_dump.dll sub_10D2E160: selectors 0/1/2/5 clear one record.
// Selectors 3/4 and other values are inert; every SDK range is validated first.
void CCustomOptions::Clear(int iPosition, BYTE btWindow)
{
	CUSTOM_ITEM_OPTION_DATA* lpEntry = this->GetEntry(iPosition, btWindow);

	if (lpEntry != NULL)
	{
		memset(lpEntry, 0xFF, sizeof(*lpEntry));
	}
}

// S22 IGC_dump.dll sub_10D2E100: 7-byte prefix, 14-byte rows, 12-byte cache values.
void CCustomOptions::GCOptionListRecv(const PMSG_CUSTOM_OPTION_LIST_RECV* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(*lpMsg) || lpMsg->header.c != 0xC2 || MAKEWORD(lpMsg->header.sizeL, lpMsg->header.sizeH) != iSize || lpMsg->header.headcode != 0xFA || lpMsg->header.subcode != 0xC0)
	{
		return;
	}

	int iExpectedSize = sizeof(*lpMsg) + lpMsg->btCount * sizeof(PMSG_CUSTOM_OPTION_ITEM_RECV);

	if (iSize != iExpectedSize || lpMsg->btCount > CUSTOM_OPTION_INVENTORY_SIZE)
	{
		return;
	}

	// FA:C0 is the complete inventory list. Drop records from the previous list,
	// including when the new list is empty (the native receiver leaves them stale).
	memset(this->m_Inventory, 0xFF, sizeof(this->m_Inventory));

	const BYTE* lpData = (const BYTE*)(lpMsg + 1);

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		const PMSG_CUSTOM_OPTION_ITEM_RECV* lpInfo = (const PMSG_CUSTOM_OPTION_ITEM_RECV*)(lpData + i * sizeof(PMSG_CUSTOM_OPTION_ITEM_RECV));
		CUSTOM_ITEM_OPTION_DATA* lpEntry = this->GetEntry(lpInfo->btPosition, 0);

		if (lpEntry == NULL)
		{
			continue;
		}

		memcpy(lpEntry->btOptionData, lpInfo->btOptionData, sizeof(lpEntry->btOptionData));
		lpEntry->wItemType = lpInfo->wItemType;
	}
}

// S22 IGC_dump.dll sub_10D2E060. Correct the native inventory->trade clear, which
// uses the inventory source position against the 32-entry trade array instead.
void CCustomOptions::GCItemMoveRecv(const PMSG_CUSTOM_OPTION_MOVE_RECV* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(*lpMsg) || lpMsg->header.c != 0xC1 || lpMsg->header.size != iSize || lpMsg->header.headcode != 0xFA || lpMsg->header.subcode != 0xC1 || lpMsg->btSourceWindow != 0 || lpMsg->btTargetWindow > 1)
	{
		return;
	}

	CUSTOM_ITEM_OPTION_DATA* lpSource = this->GetEntry(lpMsg->btSourcePosition, lpMsg->btSourceWindow);
	CUSTOM_ITEM_OPTION_DATA* lpTarget = this->GetEntry(lpMsg->btTargetPosition, lpMsg->btTargetWindow);

	if (lpSource == NULL || lpTarget == NULL || lpSource == lpTarget)
	{
		return;
	}

	*lpTarget = *lpSource;
	this->Clear(lpMsg->btSourcePosition, lpMsg->btSourceWindow);
}
