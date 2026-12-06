//////////////////////////////////////////////////////////////////////
// ViewportExt.cpp
#include "stdafx.h"
#include "ViewportExt.h"

CViewportExt gViewportExt;

// dump 10DBA890
CViewportExt::CViewportExt()
{
	for (int i = 0; i < MAX_VIEWPORT_EXT; i++)
	{
		this->m_Info[i].wIndex = 0;
		this->m_Info[i].dwFlag = VIEWPORT_EXT_NO_FLAG;
		this->m_Info[i].lpEffect = NULL;
	}
}

// dump 10DBA8C0
CViewportExt::~CViewportExt()
{
}

// dump 10DBA900
int CViewportExt::Add(WORD wIndex)
{
	for (int i = 0; i < MAX_VIEWPORT_EXT; i++)
	{
		if (this->m_Info[i].wIndex == wIndex)
		{
			return i;
		}
	}

	for (int i = 0; i < MAX_VIEWPORT_EXT; i++)
	{
		if (this->m_Info[i].wIndex == 0)
		{
			this->m_Info[i].wIndex = wIndex;
			return i;
		}
	}

	return -1;
}

// dump 10DBA960
void CViewportExt::Remove(WORD wIndex)
{
	VIEWPORT_EXT_INFO* lpInfo = this->Get(wIndex);

	if (lpInfo == NULL)
	{
		return;
	}

	lpInfo->dwFlag = VIEWPORT_EXT_NO_FLAG;
	lpInfo->wIndex = 0;

	if (lpInfo->lpEffect != NULL)
	{
		free(lpInfo->lpEffect);
		lpInfo->lpEffect = NULL;
	}
}

// dump 10DBA9C0
VIEWPORT_EXT_INFO* CViewportExt::Get(WORD wIndex)
{
	for (int i = 0; i < MAX_VIEWPORT_EXT; i++)
	{
		if (this->m_Info[i].wIndex == wIndex)
		{
			return &this->m_Info[i];
		}
	}

	return NULL;
}

// dump 10DBA9F0
void CViewportExt::SetFlag(WORD wIndex, DWORD dwFlag)
{
	int iSlot = this->Add(wIndex);

	if (iSlot == -1)
	{
		return;
	}

	this->m_Info[iSlot].dwFlag = dwFlag;
}

// dump 10D7CA50 (GameProtocol, C2 12): index (bit 15 cleared) and flag byte +0x1A of every player block (0x48 bytes +
// 8 per byte +0x45)
bool CViewportExt::GCViewportPlayerRecv(BYTE* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < 5 || lpMsg[0] != 0xC2 || MAKEWORD(lpMsg[2], lpMsg[1]) != iSize || lpMsg[3] != 0x12)
	{
		return false;
	}

	int iOffset = 5;

	// Validate every variable-length entry before changing any cached player.
	for (int i = 0; i < lpMsg[4]; i++)
	{
		if (iSize - iOffset < 0x48)
		{
			return false;
		}

		int iEntrySize = 0x48 + lpMsg[iOffset + 0x45] * 8;

		if (iEntrySize > iSize - iOffset)
		{
			return false;
		}

		iOffset += iEntrySize;
	}

	iOffset = 5;

	for (int i = 0; i < lpMsg[4]; i++)
	{
		BYTE* lpData = lpMsg + iOffset;
		BYTE btIndexH = lpData[0] & 0x7F;

		this->SetFlag((WORD)(btIndexH * 256 + lpData[1]), lpData[0x1A] + VIEWPORT_EXT_FLAG_ITEM);

		iOffset += lpData[0x45] * 8 + 0x48;
	}

	return true;
}

// S22 sub_10D7CAD0 has a confirmed header-index defect. The paired GS
// gObjViewportListProtocolDestroy emits C1:14, count at3, then count two-byte
// indices. Decode those entries so stale flags/effects are actually released.
bool CViewportExt::GCViewportDestroyRecv(BYTE* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < 4 || lpMsg[0] != 0xC1 || lpMsg[1] != iSize || lpMsg[2] != 0x14 || lpMsg[3] > (iSize - 4) / 2)
	{
		return false;
	}

	for (int i = 0; i < lpMsg[3]; i++)
	{
		BYTE* lpEntry = lpMsg + 4 + i * 2;
		this->Remove(MAKEWORD(lpEntry[1], lpEntry[0]));
	}

	return true;
}

// dump 10D79D70 (GameProtocol, C1 41:11)
bool CViewportExt::GCFlagRecv(BYTE* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < 0x1D || lpMsg[0] != 0xC1 || lpMsg[1] != iSize || lpMsg[2] != 0x41 || lpMsg[3] != 0x11)
	{
		return false;
	}

	this->SetFlag(MAKEWORD(lpMsg[5], lpMsg[4]), lpMsg[0x1C] + VIEWPORT_EXT_FLAG_ITEM);
	return true;
}
