#include "stdafx.h"
#include "PathSystem.h"
#include "HookManager.h"

CPathSystem gPathSystem;

// S22 IGC_dump.dll tables 10E8C170 (search order) and 10E8C1B0 (packet encoding).
const int CPathSystem::m_SearchDirection[8][2] =
{
	{-1, -1}, {0, -1}, {1, -1}, {-1, 0}, {1, 0}, {-1, 1}, {0, 1}, {1, 1},
};

const int CPathSystem::m_PacketDirection[8][2] =
{
	{-1, -1}, {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0},
};

// Local owner initialization for S22 IGC_dump.dll sub_10D87000 and sub_10D86B10 globals.
CPathSystem::CPathSystem()
{
	this->m_bInitialized = false;
	this->m_bEnabled = false;
	memset(this->m_OriginalCode, 0, sizeof(this->m_OriginalCode));
	this->m_iOpenCount = 0;
	this->m_iSequence = 0;
	this->ClearCache();
}

// Local lifetime of the owned cache/heap used by sub_10D86B10.
CPathSystem::~CPathSystem()
{
}

// Local integration of the path portion of sub_10D82430, called before the
// main frame by sub_10DBBF80. sub_10D82230 restores these five saved bytes.
void CPathSystem::Initialize()
{
	if (this->m_bInitialized)
	{
		return;
	}

	memcpy(this->m_OriginalCode, (const void*)MAIN_FIND_PATH, sizeof(this->m_OriginalCode));
	this->m_bInitialized = true;
}

// S22 IGC_dump.dll sub_10D825C0: store PathSystem state, update an initialized engine.
void CPathSystem::SetEnabled(bool bEnabled)
{
	this->m_bEnabled = bEnabled;

	if (this->m_bInitialized)
	{
		this->UpdateHook();
	}
}

// S22 IGC_dump.dll sub_10D82230 (protected): isolated VM execution confirms
// enabled JMP 106AE3C->10D86860, disabled restore 5 bytes from owner+18.
void CPathSystem::UpdateHook()
{
	if (this->m_bEnabled)
	{
		SetOp(MAIN_FIND_PATH, ASM_JMP, (DWORD)&CPathSystem::FindPathHook);
	}
	else
	{
		SetMemory(MAIN_FIND_PATH, this->m_OriginalCode, sizeof(this->m_OriginalCode));
	}
}

// S22 IGC_dump.dll sub_10D87000: invalidate all 64 cached object paths.
void CPathSystem::ClearCache()
{
	for (int i = 0; i < SERVER_PATH_CACHE_SIZE; i++)
	{
		this->m_Cache[i].iObjectIndex = -1;
	}
}

// S22 IGC_dump.dll sub_10D86720.
void CPathSystem::GCPathRecv(const PMSG_PATH_SYSTEM_PATH_RECV* lpMsg, int iSize)
{
	if (iSize < (int)sizeof(*lpMsg) || lpMsg->btCount < 2 || lpMsg->btCount > MAX_PATH_FIND)
	{
		return;
	}

	int iObjectIndex = (lpMsg->btNumberH << 8) | lpMsg->btNumberL;
	SERVER_PATH_CACHE* lpSelected = &this->m_Cache[0];

	for (int i = 0; i < SERVER_PATH_CACHE_SIZE; i++)
	{
		SERVER_PATH_CACHE* lpInfo = &this->m_Cache[i];

		if (lpInfo->iObjectIndex == iObjectIndex)
		{
			lpSelected = lpInfo;
			break;
		}

		if (lpSelected->iObjectIndex >= 0 && (lpInfo->iObjectIndex < 0 || lpInfo->ullReceivedAt < lpSelected->ullReceivedAt))
		{
			lpSelected = lpInfo;
		}
	}

	int x = lpMsg->btX;
	int y = lpMsg->btY;
	lpSelected->btX[0] = (BYTE)x;
	lpSelected->btY[0] = (BYTE)y;

	for (int i = 1; i < lpMsg->btCount; i++)
	{
		int iStep = i - 1;
		BYTE btDirection = lpMsg->btDirection[iStep / 2];
		btDirection = (iStep & 1) == 0 ? btDirection >> 4 : btDirection;
		btDirection &= 7;
		x += this->m_PacketDirection[btDirection][0];
		y += this->m_PacketDirection[btDirection][1];
		lpSelected->btX[i] = (BYTE)x;
		lpSelected->btY[i] = (BYTE)y;
	}

	lpSelected->iObjectIndex = iObjectIndex;
	lpSelected->iCount = lpMsg->btCount;
	lpSelected->ullReceivedAt = GetTickCount64();
}

// S22 IGC_dump.dll sub_10D86830.
void CPathSystem::GCStateRecv(const PMSG_PATH_SYSTEM_STATE_RECV* lpMsg, int iSize)
{
	if (iSize >= (int)sizeof(*lpMsg))
	{
		this->SetEnabled(lpMsg->btEnable != 0);
	}
}

// S22 IGC_dump.dll sub_10D868E0: last exact point, else last adjacent point.
int CPathSystem::FindStart(const SERVER_PATH_CACHE* lpInfo, int x, int y, bool* lpExact) const
{
	*lpExact = false;
	int iAdjacent = -1;

	for (int i = lpInfo->iCount - 1; i >= 0; i--)
	{
		if (lpInfo->btX[i] == x && lpInfo->btY[i] == y)
		{
			*lpExact = true;
			return i;
		}

		if (iAdjacent < 0)
		{
			DWORD dwX = static_cast<DWORD>(lpInfo->btX[i]) - static_cast<DWORD>(x);

			if (dwX <= 1u || dwX == 0xFFFFFFFFu || dwX == 0x80000000u)
			{
				DWORD dwY = static_cast<DWORD>(lpInfo->btY[i]) - static_cast<DWORD>(y);

				if (dwY <= 1u || dwY == 0xFFFFFFFFu || dwY == 0x80000000u)
				{
					iAdjacent = i;
				}
			}
		}
	}

	return iAdjacent;
}

// S22 IGC_dump.dll sub_10D87030: consume one matching path, at most 15 points.
bool CPathSystem::TryServerPath(PATH* lpPath, int xStart, int yStart, int xEnd, int yEnd)
{
	ULONGLONG ullNow = GetTickCount64();

	for (int i = 0; i < SERVER_PATH_CACHE_SIZE; i++)
	{
		SERVER_PATH_CACHE* lpInfo = &this->m_Cache[i];

		if (lpInfo->iObjectIndex < 0 || ullNow - lpInfo->ullReceivedAt > SERVER_PATH_EXPIRE_MS)
		{
			continue;
		}

		if (lpInfo->btX[lpInfo->iCount - 1] != xEnd || lpInfo->btY[lpInfo->iCount - 1] != yEnd)
		{
			continue;
		}

		bool bExact = false;
		int iStart = this->FindStart(lpInfo, xStart, yStart, &bExact);

		if (iStart < 0)
		{
			continue;
		}

		lpInfo->iObjectIndex = -1;
		BYTE btX[MAX_PATH_FIND];
		BYTE btY[MAX_PATH_FIND];
		int iCount = 0;

		if (bExact == false)
		{
			btX[iCount] = (BYTE)xStart;
			btY[iCount] = (BYTE)yStart;
			iCount++;
		}

		for (int n = iStart; n < lpInfo->iCount && iCount < MAX_PATH_FIND; n++)
		{
			btX[iCount] = lpInfo->btX[n];
			btY[iCount] = lpInfo->btY[n];
			iCount++;
		}

		if (iCount < 2)
		{
			return false;
		}

		lpPath->m_iNumPath = iCount;
		lpPath->m_sEndX = -1;
		lpPath->m_sEndY = -1;
		memcpy(lpPath->m_xPath + MAX_COUNT_PATH - iCount, btX, iCount);
		memcpy(lpPath->m_yPath + MAX_COUNT_PATH - iCount, btY, iCount);
		return true;
	}

	return false;
}

// S22 IGC_dump.dll sub_10D86860; __fastcall bridge preserves the original
// thiscall ECX and ten stack arguments (callee pops 40 bytes).
bool __fastcall CPathSystem::FindPathHook(PATH* lpPath, void* lpUnused, int xStart, int yStart, int xEnd, int yEnd,
	bool bErrorCheck, int iWall, bool bClearTarget, float fDistance, int iMaxCheckCount, WORD wWallMask)
{
	if (iMaxCheckCount == MAX_COUNT_PATH && gPathSystem.TryServerPath(lpPath, xStart, yStart, xEnd, yEnd))
	{
		return true;
	}

	return gPathSystem.FindPath(lpPath, xStart, yStart, xEnd, yEnd, bErrorCheck, iWall, bClearTarget, fDistance, iMaxCheckCount, wWallMask);
}

// S22 IGC_dump.dll sub_10D866D0.
void CPathSystem::Reset(PATH* lpPath)
{
	if (lpPath->m_iMinClosed == MAX_INT_FORPATH)
	{
		return;
	}

	memset(lpPath->m_pbyClosed + lpPath->m_iMinClosed, 0, lpPath->m_iMaxClosed - lpPath->m_iMinClosed + 1);
	lpPath->m_iMinClosed = MAX_INT_FORPATH;
	lpPath->m_iMaxClosed = -1;
	lpPath->m_sEndX = 0;
	lpPath->m_sEndY = 0;
}

// S22 IGC_dump.dll sub_10D86960.
void CPathSystem::Mark(PATH* lpPath, int iIndex)
{
	if (iIndex >= 0 && iIndex < lpPath->m_iSize)
	{
		lpPath->m_iMinClosed = iIndex < lpPath->m_iMinClosed ? iIndex : lpPath->m_iMinClosed;
		lpPath->m_iMaxClosed = iIndex > lpPath->m_iMaxClosed ? iIndex : lpPath->m_iMaxClosed;
	}
}

// S22 IGC_dump.dll sub_10D86A80 / sub_10D869A0: integer priority, FIFO ties.
bool CPathSystem::HeapLess(const PATH_OPEN_NODE* lpLeft, const PATH_OPEN_NODE* lpRight) const
{
	return lpLeft->iCost < lpRight->iCost || (lpLeft->iCost == lpRight->iCost && lpLeft->iSequence < lpRight->iSequence);
}

// S22 IGC_dump.dll sub_10D86A80.
void CPathSystem::HeapPush(int iIndex, int iCost)
{
	PATH_OPEN_NODE info{};
	info.iCost = iCost;
	info.iSequence = this->m_iSequence;
	DWORD dwSequence = static_cast<DWORD>(info.iSequence) + 1u;
	memcpy(&this->m_iSequence, &dwSequence, sizeof(dwSequence));
	info.iIndex = iIndex;
	int iPosition = this->m_iOpenCount++;

	while (iPosition > 0)
	{
		int iParent = (iPosition - 1) / 2;

		if (this->HeapLess(&info, &this->m_Open[iParent]) == false)
		{
			break;
		}

		this->m_Open[iPosition] = this->m_Open[iParent];
		iPosition = iParent;
	}

	this->m_Open[iPosition] = info;
}

// S22 IGC_dump.dll sub_10D869A0.
int CPathSystem::HeapPop()
{
	int iIndex = this->m_Open[0].iIndex;
	PATH_OPEN_NODE info = this->m_Open[--this->m_iOpenCount];
	int iPosition = 0;

	while (iPosition * 2 + 1 < this->m_iOpenCount)
	{
		int iChild = iPosition * 2 + 1;

		if (iChild + 1 < this->m_iOpenCount && this->HeapLess(&this->m_Open[iChild + 1], &this->m_Open[iChild]))
		{
			iChild++;
		}

		if (this->HeapLess(&this->m_Open[iChild], &info) == false)
		{
			break;
		}

		this->m_Open[iPosition] = this->m_Open[iChild];
		iPosition = iChild;
	}

	this->m_Open[iPosition] = info;
	return iIndex;
}

// S22 IGC_dump.dll sub_10D86BC0 at 10D86E78..10D86EC0 and 10D86F40..10D86F80.
int CPathSystem::Estimate(int x, int y, int xEnd, int yEnd) const
{
	DWORD dwX = static_cast<DWORD>(x) - static_cast<DWORD>(xEnd);
	DWORD dwY = static_cast<DWORD>(y) - static_cast<DWORD>(yEnd);
	dwX = (dwX ^ (0u - (dwX >> 31))) - (0u - (dwX >> 31));
	dwY = (dwY ^ (0u - (dwY >> 31))) - (0u - (dwY >> 31));
	int dx;
	int dy;
	memcpy(&dx, &dwX, sizeof(dx));
	memcpy(&dy, &dwY, sizeof(dy));

	DWORD dwDifference = dwX - dwY;
	dwDifference = (dwDifference ^ (0u - (dwDifference >> 31))) - (0u - (dwDifference >> 31));
	DWORD dwCost = dwDifference * 15u + static_cast<DWORD>(dx < dy ? dx : dy) * 21u + 3u;
	int iCost;
	memcpy(&iCost, &dwCost, sizeof(iCost));
	return iCost / 4;
}

// S22 IGC_dump.dll sub_10D86BC0. Main sub_106B786 marks ranged goals;
// sub_106B3BD constructs the final PATH from the predecessor arrays.
bool CPathSystem::FindPath(PATH* lpPath, int xStart, int yStart, int xEnd, int yEnd,
	bool bErrorCheck, int iWall, bool bClearTarget, float fDistance, int iMaxCheckCount, WORD wWallMask)
{
	this->Reset(lpPath);

	if (xStart == 0 || yStart == 0)
	{
		return false;
	}

	lpPath->m_sEndX = -1;
	lpPath->m_sEndY = -1;
	DWORD dwGoal = static_cast<DWORD>(xEnd) + static_cast<DWORD>(yEnd) * static_cast<DWORD>(lpPath->m_iWidth);
	int iGoal;
	memcpy(&iGoal, &dwGoal, sizeof(iGoal));

	if (fDistance == 0.0f)
	{
		if (iGoal < 0 || iGoal >= lpPath->m_iSize)
		{
			return false;
		}

		if (bClearTarget)
		{
			lpPath->m_pbyMap[iGoal] = 0;
		}

		WORD wAttribute = lpPath->m_pbyMap[iGoal];

		if (bErrorCheck && iWall <= wAttribute && (wAttribute & TW_ACTION) == 0)
		{
			return false;
		}

		lpPath->m_pbyClosed[iGoal] = PATH_END;
		this->Mark(lpPath, iGoal);
	}
	else
	{
		((void(__thiscall*)(PATH*, bool, int, int, int, float))MAIN_PATH_SET_END_NODES)(lpPath, bErrorCheck, iWall, xEnd, yEnd, fDistance);
	}

	DWORD dwStart = static_cast<DWORD>(xStart) + static_cast<DWORD>(yStart) * static_cast<DWORD>(lpPath->m_iWidth);
	int iStart;
	memcpy(&iStart, &dwStart, sizeof(iStart));

	if (iStart < 0 || iStart >= lpPath->m_iSize)
	{
		return false;
	}

	this->m_Open.resize(lpPath->m_iSize + 1);
	this->m_iOpenCount = 0;
	this->m_iSequence = 0;
	this->HeapPush(iStart, 0);
	lpPath->m_pbyClosed[iStart] |= PATH_INTESTLIST;
	this->Mark(lpPath, iStart);
	int iRemaining = iMaxCheckCount;
	int iBestCost = MAX_INT_FORPATH;
	int xBest = xStart;
	int yBest = yStart;

	while (this->m_iOpenCount > 0 && iRemaining > 0)
	{
		int iCurrent = this->HeapPop();
		int x = iCurrent % lpPath->m_iWidth;
		int y = iCurrent / lpPath->m_iWidth;
		lpPath->m_piCostToStart[iCurrent] = iRemaining == iMaxCheckCount ? 0 : MAX_INT_FORPATH;

		for (int i = 0; i < 8; i++)
		{
			int dx = this->m_SearchDirection[i][0];
			int dy = this->m_SearchDirection[i][1];
			int nx = x + dx;
			int ny = y + dy;

			if (nx < 0 || ny < 0 || nx >= lpPath->m_iWidth || ny >= lpPath->m_iHeight)
			{
				continue;
			}

			DWORD dwNeighbor = static_cast<DWORD>(nx) + static_cast<DWORD>(ny) * static_cast<DWORD>(lpPath->m_iWidth);
			int iNeighbor;
			memcpy(&iNeighbor, &dwNeighbor, sizeof(iNeighbor));

			if ((lpPath->m_pbyClosed[iNeighbor] & PATH_TESTED) == 0)
			{
				continue;
			}

			DWORD dwCost = static_cast<DWORD>(lpPath->m_piCostToStart[iNeighbor]) + (dx != 0 && dy != 0 ? 7u : 5u);
			int iCost;
			memcpy(&iCost, &dwCost, sizeof(iCost));

			if (iCost < lpPath->m_piCostToStart[iCurrent])
			{
				lpPath->m_piCostToStart[iCurrent] = iCost;
				lpPath->m_pxPrev[iCurrent] = nx;
				lpPath->m_pyPrev[iCurrent] = ny;
			}
		}

		lpPath->m_pbyClosed[iCurrent] |= PATH_TESTED;

		if ((lpPath->m_pbyClosed[iCurrent] & PATH_END) != 0)
		{
			return ((bool(__thiscall*)(PATH*, int, int, int, int, bool))MAIN_PATH_GENERATE)(lpPath, xStart, yStart, x, y, iMaxCheckCount > MAX_COUNT_PATH);
		}

		for (int i = 0; i < 8; i++)
		{
			int nx = x + this->m_SearchDirection[i][0];
			int ny = y + this->m_SearchDirection[i][1];

			if (nx < 0 || ny < 0 || nx >= lpPath->m_iWidth || ny >= lpPath->m_iHeight)
			{
				continue;
			}

			DWORD dwNeighbor = static_cast<DWORD>(nx) + static_cast<DWORD>(ny) * static_cast<DWORD>(lpPath->m_iWidth);
			int iNeighbor;
			memcpy(&iNeighbor, &dwNeighbor, sizeof(iNeighbor));

			if ((lpPath->m_pbyClosed[iNeighbor] & PATH_INTESTLIST) != 0 || iWall <= (lpPath->m_pbyMap[iNeighbor] & wWallMask))
			{
				continue;
			}

			if ((((const DWORD*)MAIN_PATH_OCCUPANCY)[iNeighbor] & TERRAIN_OBJECT_OCCUPIED) != 0 && iNeighbor != iGoal)
			{
				continue;
			}

			DWORD dwPriority = static_cast<DWORD>(lpPath->m_piCostToStart[iCurrent]) + static_cast<DWORD>(this->Estimate(nx, ny, xEnd, yEnd));
			int iPriority;
			memcpy(&iPriority, &dwPriority, sizeof(iPriority));
			this->HeapPush(iNeighbor, iPriority);
			lpPath->m_pbyClosed[iNeighbor] |= PATH_INTESTLIST;
			this->Mark(lpPath, iNeighbor);
			lpPath->m_pxPrev[iNeighbor] = x;
			lpPath->m_pyPrev[iNeighbor] = y;
		}

		if (bErrorCheck == false)
		{
			int iCost = this->Estimate(x, y, xEnd, yEnd);

			if (iCost < iBestCost)
			{
				iBestCost = iCost;
				xBest = x;
				yBest = y;
			}
		}

		iRemaining--;
	}

	if (bErrorCheck)
	{
		return false;
	}

	return ((bool(__thiscall*)(PATH*, int, int, int, int, bool))MAIN_PATH_GENERATE)(lpPath, xStart, yStart, xBest, yBest, false);
}
