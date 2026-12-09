//////////////////////////////////////////////////////////////////////
// PathSystem.cpp
// S22 Common.ini [MonsterMove] PathSystem (dump g_ConfigRead+0x54A): the server copies the client path finder near the
// players, times every step on a copy of the client walk, sends the full path (FA:5A) and catches up the steps already due
// before a new path. With PathSystem = 0 none of this runs and the 9.5 movement is kept.
//////////////////////////////////////////////////////////////////////
#include "StdAfx.h"
#include "PathSystem.h"
#include "MapClass.h"
#include "MapAttribute.h"
#include "GameMain.h"
#include "TLog.h"
#include "LogToFile.h"
#include "configread.h"
#include "BuffEffectSlot.h"
#include "FormulaData.h"
#include "MonsterAttr.h"
#include "winutil.h"
#include "giocp.h"

CPathSight g_PathSight;
CPathTrace g_PathTrace;

static thread_local CPathClientSearch g_PathClientSearch;	// the dump keeps it in TLS (offset 0x170)
static int g_iPathWalkTicks = 0;	// 142A5C178: simulated client ticks, read by the PerfLog report

#define PATH_SEARCH_INFINITE	0x743AA380
#define PATH_SEARCH_MAX_NODE	500

static const int s_iPathSearchDir[8][2] = { {-1,-1}, {0,-1}, {1,-1}, {-1,0}, {1,0}, {-1,1}, {0,1}, {1,1} };	// 1409CC880
static const int s_iPathWalkDir[8][2] = { {-1,-1}, {0,-1}, {1,-1}, {1,0}, {1,1}, {0,1}, {-1,1}, {-1,0} };	// 1409CC840
static const float s_fPathSpline[3][4] =	// 1409CC810: Catmull-Rom at t = 0.25 / 0.5 / 0.75
{
	{ -0.0703125f, 0.8671875f, 0.2265625f, -0.0234375f },
	{ -0.0625f, 0.5625f, 0.5625f, -0.0625f },
	{ -0.0234375f, 0.2265625f, 0.8671875f, -0.0703125f },
};

//////////////////////////////////////////////////////////////////////
// CPathClientSearch
//////////////////////////////////////////////////////////////////////

// dump 1406C0400
CPathClientSearch::CPathClientSearch()
{
	this->m_lpNode = NULL;
	this->m_lpTouched = NULL;
	this->m_lpHeap = NULL;
	this->m_iSize = 0;
	this->m_iTouchedCount = 0;
	this->m_iHeapCount = 0;
	this->m_iSeq = 0;
	this->m_bSearched = false;
	this->m_iBestX = 0;
	this->m_iBestY = 0;
	this->m_bWallHit = false;
	this->m_bCacheBuilt = false;
	this->m_bRecording = false;
	this->m_lpCacheVisit = NULL;
	memset(this->m_Cache, 0, sizeof(this->m_Cache));
}

// dump 1406C04B0
CPathClientSearch::~CPathClientSearch()
{
	delete[] this->m_lpNode;
	delete[] this->m_lpTouched;
	delete[] this->m_lpHeap;
	delete[] this->m_lpCacheVisit;
}

// dump 1406C0500
void CPathClientSearch::Reset(int iSize)
{
	if (this->m_iSize != iSize)
	{
		delete[] this->m_lpNode;
		delete[] this->m_lpTouched;
		delete[] this->m_lpHeap;

		this->m_lpNode = new NODE[iSize];
		memset(this->m_lpNode, 0, sizeof(NODE) * iSize);
		this->m_lpTouched = new int[iSize];
		this->m_lpHeap = new HEAP_ENTRY[iSize];
		this->m_iSize = iSize;
		this->m_iTouchedCount = 0;
	}

	for (int i = 0; i < this->m_iTouchedCount; i++)
	{
		this->m_lpNode[this->m_lpTouched[i]].btFlag = 0;
	}

	this->m_iTouchedCount = 0;
	this->m_iHeapCount = 0;
	this->m_iSeq = 0;
	this->m_bSearched = false;
}

// dump 1406C0610
void CPathClientSearch::Mark(int iNode, BYTE btFlag)
{
	if (this->m_lpNode[iNode].btFlag == 0)
	{
		this->m_lpTouched[this->m_iTouchedCount++] = iNode;
	}

	this->m_lpNode[iNode].btFlag |= btFlag;
}

// dump 1406C0640: by key, then by push order
bool CPathClientSearch::HeapLess(const HEAP_ENTRY & a, const HEAP_ENTRY & b)
{
	if (a.iKey < b.iKey)
	{
		return true;
	}

	return a.iKey == b.iKey && a.iSeq < b.iSeq;
}

// dump 1406C0660
void CPathClientSearch::HeapPush(int iNode, int iKey)
{
	HEAP_ENTRY Entry;
	Entry.iKey = iKey;
	Entry.iSeq = this->m_iSeq++;
	Entry.iNode = iNode;

	int iPos = this->m_iHeapCount++;

	while (iPos > 0)
	{
		int iParent = (iPos - 1) >> 1;

		if (HeapLess(Entry, this->m_lpHeap[iParent]) == false)
		{
			break;
		}

		this->m_lpHeap[iPos] = this->m_lpHeap[iParent];
		iPos = iParent;
	}

	this->m_lpHeap[iPos] = Entry;
}

// dump 1406C0710
int CPathClientSearch::HeapPop()
{
	int iNode = this->m_lpHeap[0].iNode;
	int iCount = --this->m_iHeapCount;
	HEAP_ENTRY Last = this->m_lpHeap[iCount];

	if (iCount == 0)
	{
		return iNode;
	}

	int iHole = 0;
	int iChild = 1;

	while (iChild < iCount)
	{
		if (iChild + 1 < iCount && HeapLess(this->m_lpHeap[iChild + 1], this->m_lpHeap[iChild]) == true)
		{
			iChild++;
		}

		if (HeapLess(this->m_lpHeap[iChild], Last) == false)
		{
			break;
		}

		this->m_lpHeap[iHole] = this->m_lpHeap[iChild];
		iHole = iChild;
		iChild = iChild * 2 + 1;
	}

	this->m_lpHeap[iHole] = Last;
	return iNode;
}

// dump 1406C0850
int CPathClientSearch::Estimate(int tx, int ty, int x, int y)
{
	int dx = abs(x - tx);
	int dy = abs(y - ty);
	int iMin = (dx < dy) ? dx : dy;

	return (iMin * 21 + abs(dx - dy) * 15 + 3) / 4;
}

// dump 1406C08A0
bool CPathClientSearch::Passable(BYTE btAttr, int iWall, BYTE btAttrMask)
{
	return (btAttr & 0x1E) < iWall && (btAttrMask & btAttr) == 0;
}

// dump 1406C08C0
bool CPathClientSearch::Search(LPBYTE lpMap, int iWidth, int iHeight, int sx, int sy, int tx, int ty, bool bErrorCheck, int iWall, BYTE btAttrMask,
	int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum)
{
	if (this->m_bCacheBuilt == false)
	{
		this->BuildCache();
	}

	if (bErrorCheck == true && this->m_bRecording == false)
	{
		if (this->FastPath(lpMap, iWidth, iHeight, sx, sy, tx, ty, iWall, btAttrMask, iMaxPath, lpPathX, lpPathY, lpPathNum) == true)
		{
			return true;
		}
	}

	int iSize = iWidth * iHeight;
	this->Reset(iSize);

	if (sx == 0 || sy == 0)
	{
		return false;
	}

	int iEnd = ty * iWidth + tx;

	if (iEnd < 0 || iEnd >= iSize)
	{
		return false;
	}

	if (this->m_bRecording == true)
	{
		this->m_vecVisit.push_back((signed char)(tx - sx));
		this->m_vecVisit.push_back((signed char)(ty - sy));
	}

	if (bErrorCheck == true)	// 1406C0A5A: the goal must be walkable
	{
		BYTE btAttr = lpMap[iEnd];
		BYTE btMasked = btAttr & btAttrMask;

		if ((iWall <= btAttr && (btAttr & 0x20) == 0) || btMasked != 0)
		{
			if (iWall < 4 && (btAttr < 4 || (btAttr & 0x20) != 0) && btMasked == 0)
			{
				this->m_bWallHit = true;
			}

			return false;
		}
	}

	this->Mark(iEnd, 4);

	int iStart = sy * iWidth + sx;

	if (iStart < 0 || iStart >= iSize)
	{
		return false;
	}

	const int iOffset[8] = { -iWidth - 1, -iWidth, 1 - iWidth, -1, 1, iWidth - 1, iWidth, iWidth + 1 };
	static const int s_iRelaxCost[8] = { 7, 5, 7, 5, 5, 7, 5, 7 };
	int iBestX = sx;
	int iBestY = sy;
	int iBestCost = PATH_SEARCH_INFINITE;

	this->m_bSearched = true;
	this->HeapPush(iStart, 0);
	this->Mark(iStart, 1);

	int iIter = PATH_SEARCH_MAX_NODE;

	while (this->m_iHeapCount > 0 && iIter > 0)
	{
		int iCur = this->HeapPop();
		int cx = iCur % iWidth;
		int cy = iCur / iWidth;
		bool bInner = cx > 0 && cy > 0 && cx < iWidth - 1 && cy < iHeight - 1;
		NODE & Cur = this->m_lpNode[iCur];

		Cur.iCost = (iIter == PATH_SEARCH_MAX_NODE) ? 0 : PATH_SEARCH_INFINITE;

		// 1406C0C77: the cost comes from the closed neighbours (diagonal 7, straight 5)
		for (int k = 0; k < 8; k++)
		{
			int nx = cx + s_iPathSearchDir[k][0];
			int ny = cy + s_iPathSearchDir[k][1];

			if (bInner == false && (nx < 0 || ny < 0 || nx >= iWidth || ny >= iHeight))
			{
				continue;
			}

			NODE & Near = this->m_lpNode[iCur + iOffset[k]];

			if ((Near.btFlag & 2) != 0 && Near.iCost + s_iRelaxCost[k] < Cur.iCost)
			{
				Cur.iCost = Near.iCost + s_iRelaxCost[k];
				Cur.btParentX = nx;
				Cur.btParentY = ny;
			}
		}

		this->Mark(iCur, 2);

		if ((Cur.btFlag & 4) != 0)	// 1406C1191
		{
			return this->BackTrack(iWidth, sx, sy, cx, cy, iMaxPath, lpPathX, lpPathY, lpPathNum);
		}

		for (int k = 0; k < 8; k++)	// 1406C0EF0
		{
			int nx = cx + s_iPathSearchDir[k][0];
			int ny = cy + s_iPathSearchDir[k][1];

			if (bInner == false && (nx < 0 || ny < 0 || nx >= iWidth || ny >= iHeight))
			{
				continue;
			}

			int iNext = iCur + iOffset[k];

			if ((this->m_lpNode[iNext].btFlag & 1) != 0)
			{
				continue;
			}

			if (this->m_bRecording == true)
			{
				this->m_vecVisit.push_back((signed char)(nx - sx));
				this->m_vecVisit.push_back((signed char)(ny - sy));
			}

			BYTE btAttr = lpMap[iNext];

			if (Passable(btAttr, iWall, btAttrMask) == false)
			{
				if (iWall < 4 && Passable(btAttr, 4, btAttrMask) == true)
				{
					this->m_bWallHit = true;
				}

				continue;
			}

			this->HeapPush(iNext, Cur.iCost + Estimate(tx, ty, nx, ny));
			this->Mark(iNext, 1);
			this->m_lpNode[iNext].btParentX = cx;
			this->m_lpNode[iNext].btParentY = cy;
		}

		int iCost = Estimate(tx, ty, cx, cy);	// 1406C10B1: the closest tile, used when the goal is not reached

		if (iCost < iBestCost)
		{
			iBestCost = iCost;
			iBestX = cx;
			iBestY = cy;
		}

		iIter--;
	}

	this->m_iBestX = iBestX;
	this->m_iBestY = iBestY;

	if (bErrorCheck == true)
	{
		return false;
	}

	return this->BackTrack(iWidth, sx, sy, iBestX, iBestY, iMaxPath, lpPathX, lpPathY, lpPathNum);
}

// dump 1406C11F0
bool CPathClientSearch::BackTrackBest(int iWidth, int sx, int sy, int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum)
{
	return this->BackTrack(iWidth, sx, sy, this->m_iBestX, this->m_iBestY, iMaxPath, lpPathX, lpPathY, lpPathNum);
}

// dump 1406C1240: the first iMaxPath tiles from the start
bool CPathClientSearch::BackTrack(int iWidth, int sx, int sy, int ex, int ey, int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum)
{
	BYTE btX[PATH_SEARCH_MAX_NODE];
	BYTE btY[PATH_SEARCH_MAX_NODE];
	int iCount = 0;
	int x = ex;
	int y = ey;

	while (true)
	{
		btX[iCount] = x;
		btY[iCount] = y;
		iCount++;

		if (x == sx && y == sy)
		{
			break;
		}

		NODE & Node = this->m_lpNode[y * iWidth + x];
		x = Node.btParentX;
		y = Node.btParentY;

		if (iCount >= PATH_SEARCH_MAX_NODE)
		{
			return false;
		}
	}

	int iNum = (iCount < iMaxPath) ? iCount : iMaxPath;
	*lpPathNum = iNum;

	for (int i = 0; i < iNum; i++)
	{
		lpPathX[i] = btX[iCount - 1 - i];
		lpPathY[i] = btY[iCount - 1 - i];
	}

	return true;
}

// dump 1406C1370: searches on an open 64x64 map to every target within 8 tiles, with the tiles each one looked at; a real
// search over the same open tiles gives the same path (FastPath)
void CPathClientSearch::BuildCache()
{
	this->m_bCacheBuilt = true;
	this->m_bRecording = true;

	std::vector<BYTE> vecMap(0x1000, 0);
	std::vector<BYTE> vecSeen(0x1000, 0);
	std::vector<signed char> vecAll;
	BYTE btPathX[PATH_SEARCH_MAX_NODE];
	BYTE btPathY[PATH_SEARCH_MAX_NODE];

	for (int dy = -8; dy <= 8; dy++)
	{
		for (int dx = -8; dx <= 8; dx++)
		{
			CACHE_ENTRY & Entry = this->m_Cache[(dy + 8) * 17 + (dx + 8)];
			Entry.bValid = false;

			if (dx == 0 && dy == 0)
			{
				continue;
			}

			int iPathNum = 0;
			this->m_vecVisit.clear();

			if (this->Search(&vecMap[0], 64, 64, 32, 32, 32 + dx, 32 + dy, true, 2, 0, PATH_SEARCH_MAX_NODE, btPathX, btPathY, &iPathNum) == false || iPathNum > 16)
			{
				continue;
			}

			memset(&vecSeen[0], 0, vecSeen.size());

			size_t iBase = vecAll.size();
			bool bOk = true;

			for (size_t i = 0; i + 1 < this->m_vecVisit.size(); i += 2)
			{
				int x = this->m_vecVisit[i] + 32;
				int y = this->m_vecVisit[i + 1] + 32;

				if (x <= 0 || y <= 0 || x >= 63 || y >= 63)
				{
					bOk = false;
					break;
				}

				if (vecSeen[y * 64 + x] == 0)
				{
					vecSeen[y * 64 + x] = 1;
					vecAll.push_back(this->m_vecVisit[i]);
					vecAll.push_back(this->m_vecVisit[i + 1]);
				}
			}

			int iCount = (int)((vecAll.size() - iBase) / 2);

			if (bOk == false || iCount > 160)
			{
				vecAll.resize(iBase);
				continue;
			}

			Entry.iPathNum = iPathNum;
			Entry.iOffset = (int)(iBase / 2);
			Entry.iCount = iCount;

			for (int i = 0; i < iPathNum; i++)
			{
				Entry.btX[i] = (signed char)(btPathX[i] - 32);
				Entry.btY[i] = (signed char)(btPathY[i] - 32);
			}

			Entry.bValid = true;
		}
	}

	this->m_lpCacheVisit = new signed char[vecAll.size() + 2];

	if (vecAll.empty() == false)
	{
		memcpy(this->m_lpCacheVisit, &vecAll[0], vecAll.size());
	}

	std::vector<signed char>().swap(this->m_vecVisit);
	this->m_bRecording = false;
}

// dump 1406C1880
bool CPathClientSearch::FastPath(LPBYTE lpMap, int iWidth, int iHeight, int sx, int sy, int tx, int ty, int iWall, BYTE btAttrMask,
	int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum)
{
	int dx = tx - sx;
	int dy = ty - sy;

	if (sx == 0 || sy == 0)
	{
		return false;
	}

	if ((unsigned int)(dx + 8) > 16 || (unsigned int)(dy + 8) > 16)
	{
		return false;
	}

	CACHE_ENTRY & Entry = this->m_Cache[(dy + 8) * 17 + (dx + 8)];

	if (Entry.bValid == false || this->m_lpCacheVisit == NULL)
	{
		return false;
	}

	if (tx < 0 || ty < 0 || tx >= iWidth || ty >= iHeight)
	{
		return false;
	}

	BYTE btAttr = lpMap[ty * iWidth + tx];

	if (iWall <= btAttr && (btAttr & 0x20) == 0)
	{
		return false;
	}

	if ((btAttrMask & btAttr) != 0)
	{
		return false;
	}

	signed char * lpVisit = this->m_lpCacheVisit + Entry.iOffset * 2;

	for (int i = 0; i < Entry.iCount; i++)
	{
		int x = sx + lpVisit[i * 2];
		int y = sy + lpVisit[i * 2 + 1];

		if (x < 0 || y < 0 || x >= iWidth || y >= iHeight)
		{
			return false;
		}

		if (Passable(lpMap[y * iWidth + x], iWall, btAttrMask) == false)
		{
			return false;
		}
	}

	int iNum = (Entry.iPathNum < iMaxPath) ? Entry.iPathNum : iMaxPath;
	*lpPathNum = iNum;

	for (int i = 0; i < iNum; i++)
	{
		lpPathX[i] = sx + Entry.btX[i];
		lpPathY[i] = sy + Entry.btY[i];
	}

	return true;
}

// dump 1406C1A70
static bool PathClientFindWall(LPBYTE lpMap, int iWidth, int iHeight, int sx, int sy, int tx, int ty, int iWall, BYTE btAttrMask, int iMaxPath,
	LPBYTE lpPathX, LPBYTE lpPathY, int & iPathNum, bool * lpReached)
{
	CPathClientSearch & Search = g_PathClientSearch;
	iPathNum = 0;

	bool bReached = Search.Search(lpMap, iWidth, iHeight, sx, sy, tx, ty, true, iWall, btAttrMask, iMaxPath, lpPathX, lpPathY, &iPathNum);
	bool bResult = bReached;

	if (bReached == false)	// 1406C1B56: the nearest tile, or the tiles of the start / goal wall level
	{
		BYTE btEnd = lpMap[(BYTE)ty * iWidth + (BYTE)tx];
		BYTE btBoth = btEnd | lpMap[(BYTE)sy * iWidth + (BYTE)sx];
		int iWall2 = ((btBoth & 1) != 0 && (btEnd & 2) == 0) ? 4 : iWall;

		if (Search.m_bSearched == true && iWall2 == iWall)
		{
			bResult = Search.BackTrackBest(iWidth, sx, sy, iMaxPath, lpPathX, lpPathY, &iPathNum);
		}
		else
		{
			bResult = Search.Search(lpMap, iWidth, iHeight, sx, sy, tx, ty, false, iWall2, btAttrMask, iMaxPath, lpPathX, lpPathY, &iPathNum);
		}
	}

	if (lpReached != NULL)
	{
		*lpReached = bReached;
	}

	return bResult == true && iPathNum > 1;
}

// dump 1406C1D00
bool PathClientFind(int iMapNumber, LPBYTE lpMap, int iWidth, int iHeight, int sx, int sy, int tx, int ty, BYTE btAttrMask, int iMaxPath,
	LPBYTE lpPathX, LPBYTE lpPathY, int & iPathNum, bool * lpReached)
{
	int iWall = DG_MAP_RANGE(iMapNumber) ? 4 : 2;

	g_PathClientSearch.m_bWallHit = false;

	if (PathClientFindWall(lpMap, iWidth, iHeight, sx, sy, tx, ty, iWall, btAttrMask, iMaxPath, lpPathX, lpPathY, iPathNum, lpReached) == true)
	{
		return true;
	}

	if (iWall == 4 || g_PathClientSearch.m_bWallHit == false)
	{
		return false;
	}

	return PathClientFindWall(lpMap, iWidth, iHeight, sx, sy, tx, ty, 4, btAttrMask, iMaxPath, lpPathX, lpPathY, iPathNum, lpReached);
}

//////////////////////////////////////////////////////////////////////
// CPathClientWalk
//////////////////////////////////////////////////////////////////////

struct PATH_WALK_STATE	// 36 bytes on the dump stack
{
	float fX;
	float fY;
	float fDirX;
	float fDirY;
	int iSeg;
	int iSub;	// 4 spline points per step
	int iLastSeg;
	int iRun;
	bool bMoving;
};

// dump 1406C1F00: standing on (x, y) looking at iDir
void PathWalkStand(PATH_CLIENT_WALK & Walk, int x, int y, int iDir)
{
	int dx = s_iPathWalkDir[iDir & 7][0];
	int dy = s_iPathWalkDir[iDir & 7][1];
	float fLength = (dx != 0 && dy != 0) ? 1.4142135f : 1.0f;

	Walk.bValid = 0;
	Walk.btCount = 1;
	Walk.fPos[0] = ((float)x + 0.5f) * 100.0f;
	Walk.fPos[1] = ((float)y + 0.5f) * 100.0f;
	Walk.fPos[2] = (float)dx / fLength;
	Walk.fPos[3] = (float)dy / fLength;
	Walk.btX[0] = x;
	Walk.btY[0] = y;
	Walk.wStepTick[0] = 0;
	Walk.btRunTick = 0;
	Walk.i64BaseTime = 0;
	Walk.wTicks = 0;
}

// dump 1406C2220
ULONGLONG PathWalkStepTime(const PATH_CLIENT_WALK & Walk, int iStep)
{
	return Walk.i64BaseTime + (ULONGLONG)Walk.wStepTick[iStep] * 40;
}

// dump 1406C2240
int PathWalkTakeTicks()
{
	int iTicks = g_iPathWalkTicks;
	g_iPathWalkTicks = 0;
	return iTicks;
}

// dump 1406C2260
static void PathWalkState(const PATH_CLIENT_WALK & Walk, PATH_WALK_STATE & State)
{
	State.fX = Walk.fPos[0];
	State.fY = Walk.fPos[1];
	State.fDirX = Walk.fPos[2];
	State.fDirY = Walk.fPos[3];
	State.iSeg = 0;
	State.iSub = 0;
	State.iLastSeg = 0;
	State.iRun = Walk.btRunTick;
	State.bMoving = Walk.btCount > 1;
}

// dump 1406C2550: distance of one 40 ms client tick
static float PathWalkSpeed(const PATH_CLIENT_WALK & Walk, int iRun)
{
	float fSpeed = Walk.Speed.fSpeed;

	if (Walk.Speed.btMode == 1)
	{
		fSpeed = (iRun < 40) ? 12.0f : 15.0f;
	}
	else if (Walk.Speed.btMode == 2)
	{
		if (iRun < 10)
		{
			fSpeed = 15.0f;
		}
		else if (iRun < 20)
		{
			fSpeed = 16.0f;
		}
		else
		{
			fSpeed = Walk.Speed.fSpeedMax;
		}
	}

	return (fSpeed + Walk.Speed.fAdd) * Walk.Speed.fMul;
}

// dump 1406C25E0: spline point iSub (0..3) of step iSeg
static void PathWalkSplinePoint(const PATH_CLIENT_WALK & Walk, int iSeg, int iSub, float & fX, float & fY)
{
	int iLast = Walk.btCount - 1;
	float fPx[4];
	float fPy[4];

	for (int i = 0; i < 4; i++)
	{
		int iPoint = iSeg - 1 + i;

		if (iPoint < 0)
		{
			iPoint = 0;
		}
		else if (iPoint > iLast)
		{
			iPoint = iLast;
		}

		fPx[i] = ((float)Walk.btX[iPoint] + 0.5f) * 100.0f;
		fPy[i] = ((float)Walk.btY[iPoint] + 0.5f) * 100.0f;
	}

	if (iSub == 3)
	{
		fX = fPx[2];
		fY = fPy[2];
		return;
	}

	fX = fPx[1] * s_fPathSpline[iSub][1] + fPx[0] * s_fPathSpline[iSub][0] + fPx[2] * s_fPathSpline[iSub][2] + fPx[3] * s_fPathSpline[iSub][3];
	fY = fPy[1] * s_fPathSpline[iSub][1] + fPy[0] * s_fPathSpline[iSub][0] + fPy[2] * s_fPathSpline[iSub][2] + fPy[3] * s_fPathSpline[iSub][3];
}

// dump 1406C22A0: one 40 ms client tick
static void PathWalkTick(const PATH_CLIENT_WALK & Walk, PATH_WALK_STATE & State, int iTick, bool bRecord, WORD * lpStepTick)
{
	int iCount = Walk.btCount;

	g_iPathWalkTicks++;

	if (Walk.Speed.btRun == 1 && State.iRun < 40)
	{
		State.iRun++;
	}

	if (State.iSub == 0)
	{
		int iSeg = State.iSeg + 1;

		if (iSeg >= iCount - 1)
		{
			iSeg = iCount - 1;
		}

		if (iSeg != State.iLastSeg)
		{
			State.iLastSeg = iSeg;

			if (bRecord == true)
			{
				lpStepTick[iSeg] = (WORD)iTick;
			}
		}
	}

	float fTargetX;
	float fTargetY;
	PathWalkSplinePoint(Walk, State.iSeg, State.iSub, fTargetX, fTargetY);

	float fX = State.fX;
	float fY = State.fY;
	float fDx = fX - fTargetX;
	float fDy = fY - fTargetY;
	float fDist = sqrtf(fDy * fDy + fDx * fDx);
	float fBaseX = fX;
	float fBaseY = fY;
	bool bArrived = false;

	if ((int)fDist <= 30)
	{
		State.iSub++;

		if (State.iSub >= 4)
		{
			State.iSeg++;
			State.iSub = 0;

			if (State.iSeg >= iCount - 1)	// 1406C23CF: last tile, facing the last step
			{
				State.iSeg = iCount - 1;

				float fLastX = (float)(Walk.btX[iCount - 1] - Walk.btX[iCount - 2]);
				float fLastY = (float)(Walk.btY[iCount - 1] - Walk.btY[iCount - 2]);
				float fLength = sqrtf(fLastY * fLastY + fLastX * fLastX);

				State.fX = fTargetX;
				State.fY = fTargetY;
				State.fDirX = fLastX / fLength;
				State.fDirY = fLastY / fLength;
				State.bMoving = false;
				State.iRun = 0;
				fBaseX = fTargetX;
				fBaseY = fTargetY;
				bArrived = true;
			}
		}
	}

	if (bArrived == false && fDist > 0.0001f)	// 1406C243F: turn to the spline point, at most 45 degrees a tick
	{
		float fNx = -fDx / fDist;
		float fNy = -fDy / fDist;

		if (0.70710677f >= State.fDirY * fNy + State.fDirX * fNx)
		{
			State.fDirX = fNx;
			State.fDirY = fNy;
		}
		else
		{
			float fBx = State.fDirX + fNx;
			float fBy = State.fDirY + fNy;
			float fLength = sqrtf(fBy * fBy + fBx * fBx);

			State.fDirX = fBx / fLength;
			State.fDirY = fBy / fLength;
		}
	}

	float fSpeed = PathWalkSpeed(Walk, State.iRun);	// 1406C24EE
	State.fX = fSpeed * State.fDirX + fBaseX;
	State.fY = fSpeed * State.fDirY + fBaseY;
}

// dump 1406C1FC0: continues the previous walk up to i64StartTime, then simulates the new path to its end
bool PathWalkBuild(PATH_CLIENT_WALK & Walk, ULONGLONG i64StartTime, const short * lpPathX, const short * lpPathY, int iCount, const PATH_WALK_SPEED & Speed)
{
	PATH_WALK_STATE State;
	PathWalkState(Walk, State);

	if (State.bMoving == true && i64StartTime >= Walk.i64BaseTime)
	{
		ULONGLONG i64Ticks = (i64StartTime - Walk.i64BaseTime) / 40 + 1;

		if (i64Ticks >= Walk.wTicks)
		{
			State.fX = Walk.fEndPos[0];
			State.fY = Walk.fEndPos[1];
			State.fDirX = Walk.fEndPos[2];
			State.fDirY = Walk.fEndPos[3];
			State.iLastSeg = Walk.btCount - 1;
			State.iRun = 0;
			State.bMoving = false;
		}

		for (ULONGLONG i = 0; i < i64Ticks && i < 4000 && State.bMoving == true; i++)
		{
			PathWalkTick(Walk, State, (int)i, false, NULL);
		}
	}

	if (Walk.btX[State.iLastSeg] != (BYTE)lpPathX[0] || Walk.btY[State.iLastSeg] != (BYTE)lpPathY[0])	// 1406C20A2: the client jumps
	{
		State.fX = ((float)lpPathX[0] + 0.5f) * 100.0f;
		State.fY = ((float)lpPathY[0] + 0.5f) * 100.0f;
		State.iRun = 0;
	}

	int iNum = (iCount < 15) ? iCount : 15;
	Walk.btCount = iNum;

	for (int i = 0; i < iNum; i++)
	{
		Walk.btX[i] = (BYTE)lpPathX[i];
		Walk.btY[i] = (BYTE)lpPathY[i];
	}

	Walk.fPos[0] = State.fX;
	Walk.fPos[1] = State.fY;
	Walk.fPos[2] = State.fDirX;
	Walk.fPos[3] = State.fDirY;
	Walk.i64BaseTime = i64StartTime;
	Walk.Speed = Speed;
	Walk.btRunTick = (Speed.btRun == 1) ? (BYTE)State.iRun : 0;
	Walk.bValid = 0;

	PathWalkState(Walk, State);

	WORD wStepTick[15] = { 0 };	// the dump keeps it in the CPathClientWalk object (142A5C17C)
	int iTick = 0;

	while (State.bMoving == true)
	{
		PathWalkTick(Walk, State, iTick, true, wStepTick);
		iTick++;

		if (iTick >= 4000)
		{
			break;
		}
	}

	if (State.bMoving == true)
	{
		Walk.btCount = 1;
		return false;
	}

	memcpy(Walk.wStepTick, wStepTick, sizeof(Walk.wStepTick));
	Walk.wTicks = iTick;
	Walk.fEndPos[0] = State.fX;
	Walk.fEndPos[1] = State.fY;
	Walk.fEndPos[2] = State.fDirX;
	Walk.fEndPos[3] = State.fDirY;
	Walk.bValid = 1;
	return true;
}

//////////////////////////////////////////////////////////////////////
// CPathSight
//////////////////////////////////////////////////////////////////////

// dump 1406C2800
CPathSight::CPathSight()
{
	this->m_dwGeneration = 0;
	memset(this->m_dwCell, 0, sizeof(this->m_dwCell));
}

CPathSight::~CPathSight()
{
}

// dump 1406C2890 (MonsterAndMsgProc 1406545D3): the cells within view range + ClientPathRange of the playing characters
void CPathSight::Mark()
{
	if (g_ConfigRead.data.common.ClientPathRange < 0)
	{
		return;
	}

	this->m_dwGeneration++;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING)
		{
			continue;
		}

		if (lpObj->MapNumber < 0 || lpObj->MapNumber >= MAX_NUMBER_MAP)
		{
			continue;
		}

		if (lpObj->m_bOffLevel == true)	// 14053AA80
		{
			continue;
		}

		int iRange = g_ConfigRead.data.common.ClientPathRange + g_MapAttr.GetViewRange(lpObj->MapNumber);	// 1405082D0
		int x1 = lpObj->X - iRange;
		int x2 = lpObj->X + iRange;
		int y1 = lpObj->Y - iRange;
		int y2 = lpObj->Y + iRange;

		x1 = ((x1 > 0) ? x1 : 0) >> 3;
		y1 = ((y1 > 0) ? y1 : 0) >> 3;
		x2 = ((x2 < 255) ? x2 : 255) >> 3;
		y2 = ((y2 < 255) ? y2 : 255) >> 3;

		for (int y = y1; y <= y2; y++)
		{
			for (int x = x1; x <= x2; x++)
			{
				this->m_dwCell[lpObj->MapNumber][y][x] = this->m_dwGeneration;
			}
		}
	}
}

// dump 1406C2A20: marked by this pass or the previous one
bool CPathSight::IsNear(int iMapNumber, int x, int y)
{
	if (iMapNumber < 0 || iMapNumber >= MAX_NUMBER_MAP)
	{
		return false;
	}

	DWORD dwCell = this->m_dwCell[iMapNumber][(y >> 3) & 31][(x >> 3) & 31];

	return dwCell != 0 && dwCell + 1 >= this->m_dwGeneration;
}

//////////////////////////////////////////////////////////////////////
// CPathTrace
//////////////////////////////////////////////////////////////////////

// dump 1406C2A70
CPathTrace::CPathTrace()
{
	memset(this->m_Pass, 0, sizeof(this->m_Pass));

	LARGE_INTEGER Frequency;
	QueryPerformanceFrequency(&Frequency);

	this->m_i64Frequency = Frequency.QuadPart;
	this->m_i64LastReport = 0;
	this->m_iMoves = 0;
	this->m_iNoPath = 0;
	this->m_iSteps = 0;
	this->m_i64LateSum = 0;
	this->m_i64LateMax = 0;
	this->m_iSearches = 0;
	this->m_i64SearchTime = 0;
	this->m_iClientSearches = 0;
	this->m_i64ClientSearchTime = 0;
	this->m_iClientWalks = 0;
	this->m_i64ClientWalkTime = 0;
	this->m_lpTraceLog = NULL;
}

CPathTrace::~CPathTrace()
{
}

// the dump enables its log type 17 "PathTrace" from Common.ini [MonsterMove] PathDebug (14037F770, log setup 1402A4FA4) and
// takes its folder from GameServer.ini [Logs] PathTracePath (default ".\Log")
void CPathTrace::SetTraceLog(bool bEnable)
{
	if (bEnable == false || this->m_lpTraceLog != NULL)
	{
		return;
	}

	static char s_szName[] = "PATH_TRACE_LOG";
	static char s_szPath[MAX_PATH];

	GetPrivateProfileString("Logs", "PathTracePath", ".\\Log", s_szPath, sizeof(s_szPath), ".\\GameServer.ini");
	this->m_lpTraceLog = new CLogToFile(s_szName, s_szPath, g_ConfigRead.server.GetLogMaxFileSize());
}

bool CPathTrace::IsActive()
{
	return g_ConfigRead.data.common.PathPerfLog == true || (g_ConfigRead.data.common.PathDebug == true && this->m_lpTraceLog != NULL);
}

// dump 1406C2BB0: characters, and monsters somebody sees
bool CPathTrace::IsTraced(LPOBJ lpObj)
{
	if (g_ConfigRead.data.common.PathDebug == false || this->m_lpTraceLog == NULL)
	{
		return false;
	}

	if (lpObj->Type == OBJ_USER)
	{
		return true;
	}

	return lpObj->VPCount2 >= 1;
}

LONGLONG CPathTrace::Counter()
{
	LARGE_INTEGER Counter;
	QueryPerformanceCounter(&Counter);
	return Counter.QuadPart;
}

// dump 1406C2BE0
void CPathTrace::Move(LPOBJ lpObj, int sx, int sy, int tx, int ty, bool bOk, PATH_t * lpPath, int iCount)
{
	if (g_ConfigRead.data.common.PathPerfLog == true)
	{
		this->m_iMoves++;

		if (bOk == false)
		{
			this->m_iNoPath++;
		}
	}

	if (this->IsTraced(lpObj) == false)
	{
		return;
	}

	char szPath[121] = { 0 };
	int iLen = 0;

	if (bOk == true)
	{
		for (int i = 0; i < iCount && i < 15; i++)
		{
			iLen += sprintf_s(szPath + iLen, sizeof(szPath) - iLen, "%d,%d ", lpPath->PathX[i], lpPath->PathY[i]);
		}
	}

	this->m_lpTraceLog->Output("MOVE tick=%I64u idx=%d cls=%d type=%d map=%d from=%d,%d to=%d,%d alg=%s ok=%d path=%s",
		GetTickCount64(), lpObj->m_Index, lpObj->Class, lpObj->Type, lpObj->MapNumber, sx, sy, tx, ty,
		(g_ConfigRead.data.common.PathSystem == true) ? "client" : "server", bOk, szPath);
}

// dump 1406C2DD0
void CPathTrace::Step(LPOBJ lpObj, int iStep, __int64 i64Late)
{
	if (g_ConfigRead.data.common.PathPerfLog == true)
	{
		this->m_iSteps++;
		this->m_i64LateSum += i64Late;

		if (i64Late > this->m_i64LateMax)
		{
			this->m_i64LateMax = i64Late;
		}
	}

	if (this->IsTraced(lpObj) == false)
	{
		return;
	}

	this->m_lpTraceLog->Output("STEP tick=%I64u idx=%d map=%d at=%d,%d step=%d late=%I64d",
		GetTickCount64(), lpObj->m_Index, lpObj->MapNumber, lpObj->X, lpObj->Y, iStep, i64Late);
}

// dump 1406C2EA0
void CPathTrace::Sight(LPOBJ lpObj)
{
	if (this->IsTraced(lpObj) == false)
	{
		return;
	}

	char szPath[121] = { 0 };
	int iLen = 0;

	for (int i = 0; i < lpObj->PathCount && i < 15; i++)
	{
		iLen += sprintf_s(szPath + iLen, sizeof(szPath) - iLen, "%d,%d ", lpObj->PathX[i], lpObj->PathY[i]);
	}

	this->m_lpTraceLog->Output("SIGHT tick=%I64u idx=%d map=%d from=%d,%d to=%d,%d ok=1 path=%s",
		GetTickCount64(), lpObj->m_Index, lpObj->MapNumber, lpObj->X, lpObj->Y, lpObj->TX, lpObj->TY, szPath);
}

// dump 1406C3040
void CPathTrace::Search(LONGLONG i64Start, bool bClient)
{
	LONGLONG i64Time = Counter() - i64Start;

	this->m_iSearches++;
	this->m_i64SearchTime += i64Time;

	if (bClient == true)
	{
		this->m_iClientSearches++;
		this->m_i64ClientSearchTime += i64Time;
	}
}

// dump 1406C30A0
void CPathTrace::ClientWalk(LONGLONG i64Start)
{
	this->m_iClientWalks++;
	this->m_i64ClientWalkTime += Counter() - i64Start;
}

// dump 1406C30E0 (TimerProcQueue 1405399A2)
void CPathTrace::Pass(int iKind, LONGLONG i64Start)
{
	if (iKind < 0 || iKind > 2)
	{
		return;
	}

	LONGLONG i64Time = Counter() - i64Start;
	PASS & Pass = this->m_Pass[iKind];

	if (Pass.i64Last != 0)
	{
		LONGLONG i64Interval = i64Start - Pass.i64Last;
		Pass.i64IntervalSum += i64Interval;

		if (i64Interval > Pass.i64IntervalMax)
		{
			Pass.i64IntervalMax = i64Interval;
		}
	}

	Pass.iCount++;
	Pass.i64TimeSum += i64Time;
	Pass.i64Last = i64Start;

	if (i64Time > Pass.i64TimeMax)
	{
		Pass.i64TimeMax = i64Time;
	}

	ULONGLONG i64Now = GetTickCount64();

	if (this->m_i64LastReport != 0)
	{
		if (i64Now - this->m_i64LastReport < 60000)
		{
			return;
		}

		this->Report();
	}

	this->m_i64LastReport = i64Now;
}

// dump 1406C31A0: one line a minute, then the counters restart
void CPathTrace::Report()
{
	double dMs = 1000.0 / (double)this->m_i64Frequency;
	PASS & AI = this->m_Pass[0];
	PASS & Move = this->m_Pass[1];
	PASS & Other = this->m_Pass[2];

	double dBusy = (double)(Other.i64TimeSum + Move.i64TimeSum + AI.i64TimeSum) * 100.0 * dMs / 60000.0;
	double dLateAvg = (this->m_iSteps > 0) ? (double)this->m_i64LateSum / (double)this->m_iSteps : 0.0;
	double dSearchEach = (this->m_iSearches > 0) ? (double)this->m_i64SearchTime * 1000.0 * dMs / (double)this->m_iSearches : 0.0;
	double dMoveEvery = 0.0;
	double dMoveTime = 0.0;
	double dAIEvery = 0.0;
	double dAITime = 0.0;

	if (Move.iCount > 0)
	{
		dMoveTime = (double)Move.i64TimeSum * dMs / (double)Move.iCount;

		if (Move.iCount > 1)
		{
			dMoveEvery = (double)Move.i64IntervalSum * dMs / (double)(Move.iCount - 1);
		}
	}

	if (AI.iCount > 0)
	{
		dAITime = (double)AI.i64TimeSum * dMs / (double)AI.iCount;

		if (AI.iCount > 1)
		{
			dAIEvery = (double)AI.i64IntervalSum * dMs / (double)(AI.iCount - 1);
		}
	}

	g_Log.Add("[MonsterMove] busy %.0f%%, move pass x%d every %.0f ms (max %.0f) taking %.1f ms (max %.1f), AI pass x%d every %.0f ms (max %.0f) taking %.1f ms (max %.1f), other %.1f ms, moves %d (no path %d), searches %d taking %.1f ms (%.1f us each), client searches %d taking %.1f ms, client walks %d (%d ticks) taking %.1f ms, steps %d late %.0f ms avg (max %I64d)",
		dBusy, Move.iCount, dMoveEvery, (double)Move.i64IntervalMax * dMs, dMoveTime, (double)Move.i64TimeMax * dMs,
		AI.iCount, dAIEvery, (double)AI.i64IntervalMax * dMs, dAITime, (double)AI.i64TimeMax * dMs,
		(double)Other.i64TimeSum * dMs, this->m_iMoves, this->m_iNoPath,
		this->m_iSearches, (double)this->m_i64SearchTime * dMs, dSearchEach,
		this->m_iClientSearches, (double)this->m_i64ClientSearchTime * dMs,
		this->m_iClientWalks, PathWalkTakeTicks(), (double)this->m_i64ClientWalkTime * dMs,
		this->m_iSteps, dLateAvg, this->m_i64LateMax);

	for (int i = 0; i < 3; i++)	// the start of the last pass is kept
	{
		LONGLONG i64Last = this->m_Pass[i].i64Last;
		memset(&this->m_Pass[i], 0, sizeof(this->m_Pass[i]));
		this->m_Pass[i].i64Last = i64Last;
	}

	this->m_iMoves = 0;
	this->m_iNoPath = 0;
	this->m_iSteps = 0;
	this->m_i64LateSum = 0;
	this->m_i64LateMax = 0;
	this->m_iSearches = 0;
	this->m_i64SearchTime = 0;
	this->m_iClientSearches = 0;
	this->m_i64ClientSearchTime = 0;
	this->m_iClientWalks = 0;
	this->m_i64ClientWalkTime = 0;
}

CPathSearchTimer::CPathSearchTimer(bool bClient)
{
	this->m_i64Start = (g_ConfigRead.data.common.PathPerfLog == true) ? CPathTrace::Counter() : 0;
	this->m_bClient = bClient;
}

CPathSearchTimer::~CPathSearchTimer()
{
	if (this->m_i64Start != 0)
	{
		g_PathTrace.Search(this->m_i64Start, this->m_bClient);
	}
}

//////////////////////////////////////////////////////////////////////
// Objects
//////////////////////////////////////////////////////////////////////

// dump 140654C10: characters the server walks itself (bots and off-level)
bool gObjPathIsServerDriven(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return false;
	}

	return lpObj->m_PlayerData->ISBOT == true || lpObj->m_bOffLevel == true;
}

// dump 140654C50: guardian mounts of the client ride speed
static bool gObjPathIsSpeedGuardian(int iType)
{
	unsigned int uIndex = (unsigned int)(iType - ITEMGET(12,51));

	if (uIndex <= 0x2B && ((0xC030300003FULL >> uIndex) & 1) != 0)	// 12,51..56 / 75 / 76 / 83 / 84 / 93 / 94
	{
		return true;
	}

	return iType == ITEMGET(12,471) || iType == ITEMGET(12,483) || iType == ITEMGET(12,484);
}

static const int s_iPathSlowBuff[6] = { 56, 184, 186, 209, 210, 240 };	// FREEZE, ARCA_DEATHPENALTY, CONFUSION, 209, 210, PARALYSIS
static const int s_iPathRunBuff[16] = { 208, 307, 322, 323, 374, 375, 403, 404, 418, 419, 434, 435, 444, 445, 459, 460 };	// mount buffs

static float gObjPathBuffValue()	// Dex Booster 395: FormulaData Character 39 (dump 1403FCB60(8, 39))
{
	double dArg = 0.0;
	double dValue = 0.0;
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 39, &dArg, 1, dValue);
	return (float)dValue;
}

// dump 140654C90: the client walk speed of a character (mount, wings, Chaos Castle, slows, run)
float gObjPathPlayerSpeed(LPOBJ lpObj, PATH_WALK_SPEED & Speed)
{
	Speed.btMode = 1;
	Speed.btRun = 0;
	Speed.fSpeed = 15.0f;
	Speed.fSpeedMax = 17.0f;
	Speed.fAdd = 0.0f;
	Speed.fMul = 1.0f;

	bool bSafeZone = (MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) != 0;
	CItem * lpPet = &lpObj->pInventory[lpObj->m_btInvenPetPos];
	WORD wPet = lpPet->m_Type;

	if (gObjPathIsSpeedGuardian(lpObj->pInventory[lpObj->m_btGuardianPetPos].m_Type) == true)
	{
		Speed.btMode = 2;
	}
	else if (wPet == ITEMGET(13,37))	// Fenrir: 19 with an option
	{
		Speed.fSpeedMax = (lpPet->m_NewOption == 0) ? 17.0f : 19.0f;
		Speed.btMode = 2;
	}
	else if (lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Type == ITEMGET(13,4))
	{
		Speed.fSpeed = 17.0f;
		Speed.btMode = bSafeZone ? 2 : 0;
	}
	else if ((WORD)(wPet - ITEMGET(13,2)) <= 1)	// Uniria, Dinorant
	{
		Speed.btMode = 0;
		Speed.fSpeed = 15.0f;
	}
	else if (lpObj->pInventory[7].IsItem() == TRUE && bSafeZone == false)	// wings
	{
		WORD wWing = lpObj->pInventory[7].m_Type;

		Speed.btMode = 0;
		Speed.fSpeed = (wWing == ITEMGET(12,5) || wWing == ITEMGET(12,36) || wWing == ITEMGET(12,423) || wWing == ITEMGET(12,431)) ? 16.0f : 15.0f;
	}

	if ((lpObj->MapNumber >= 18 && lpObj->MapNumber <= 23) || lpObj->MapNumber == 53 || lpObj->MapNumber == 97)	// Chaos Castle
	{
		Speed.btMode = 0;
		Speed.fSpeed = 15.0f;
	}

	if (lpObj->m_PlayerData->m_bGiantMountRide == true)
	{
		Speed.btMode = 0;
		Speed.fSpeed = 17.0f;
		return 17.0f;
	}

	if (lpObj->m_BuffEffectCount > 0)
	{
		// ours S22DB-001: no Dex Booster walk speed in a safe zone (as the wings above)
		if (bSafeZone == false && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEX_BOOSTER) == true)
		{
			Speed.fAdd = gObjPathBuffValue();
		}

		bool bSlow = false;

		for (int i = 0; i < 6; i++)
		{
			if (gObjCheckUsedBuffEffect(lpObj, s_iPathSlowBuff[i]) == true)
			{
				bSlow = true;
				break;
			}
		}

		if (bSlow == true)
		{
			Speed.fMul = 0.5f;
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_COLD) == true)
		{
			Speed.fMul = 0.33f;
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CHILLING) == true || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZING) == true)
		{
			Speed.fMul = 0.5f;
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_TEMPLE_QUICKNESS) == true)
		{
			Speed.btMode = 0;
			Speed.fSpeed = 20.0f;
			Speed.fAdd = 0.0f;
			Speed.fMul = 1.0f;
		}

		for (int i = 0; i < 16; i++)
		{
			if (gObjCheckUsedBuffEffect(lpObj, s_iPathRunBuff[i]) == true)
			{
				Speed.btRun = 1;
			}
		}
	}

	if (Speed.btRun == 0)	// 140655083: MG / DL / RF / GL run, the others need +5 boots (gloves in Atlans and Kalima)
	{
		int iMap = lpObj->MapNumber;
		bool bCheck = true;
		int iSlot = 6;

		if (bSafeZone == true)
		{
			bCheck = (iMap == 132);
		}
		else if (iMap == 7 || (iMap >= 24 && iMap <= 29))
		{
			iSlot = 5;
		}

		if (bCheck == true && iSlot == 6 && iMap >= 30 && (iMap == 36 || (iMap >= 128 && iMap <= 130)))
		{
			iSlot = 5;
		}

		if (bCheck == true)
		{
			int iClass = lpObj->Class;

			if (iClass == CLASS_MAGUMSA || iClass == CLASS_DARKLORD || iClass == CLASS_RAGEFIGHTER || iClass == CLASS_GROWLANCER)
			{
				Speed.btRun = 1;
			}
			else if (lpObj->pInventory[iSlot].IsItem() == TRUE && lpObj->pInventory[iSlot].m_Level >= 5)
			{
				Speed.btRun = 1;
			}
		}
	}

	float fSpeed = Speed.fSpeed;

	if (Speed.btMode == 1)
	{
		fSpeed = (Speed.btRun == 1) ? 15.0f : 12.0f;
	}
	else if (Speed.btMode == 2)
	{
		fSpeed = (Speed.btRun == 1) ? Speed.fSpeedMax : 15.0f;
	}

	return (fSpeed + Speed.fAdd) * Speed.fMul;
}

// dump 14042AE80: the client walk speed of a monster
float gObjPathMonsterSpeed(LPOBJ lpObj)
{
	WORD wClass = lpObj->Class;
	float fSpeed;

	if ((WORD)(wClass - 817) <= 3)
	{
		fSpeed = 8.0f;
	}
	else
	{
		fSpeed = 10.0f;

		if (wClass >= 855)
		{
			fSpeed = (wClass < 859) ? 8.0f : 10.0f;
		}
	}

	if ((WORD)(wClass - 884) <= 3 || (WORD)(wClass - 901) <= 3 || (WORD)(wClass - 933) <= 3 || (WORD)(wClass - 951) <= 3)
	{
		fSpeed = 8.0f;
	}

	if (wClass > 988)	// MonsterList MoveSpeed of the new monsters
	{
		LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(wClass);

		if (lpAttr != NULL && lpAttr->m_MoveSpeed > 0)
		{
			fSpeed = (float)(4000 / lpAttr->m_MoveSpeed);
		}
	}

	if ((lpObj->MapNumber >= 18 && lpObj->MapNumber <= 23) || lpObj->MapNumber == 53 || lpObj->MapNumber == 97)
	{
		fSpeed = 15.0f;
	}

	if (lpObj->m_BuffEffectCount > 0)
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEX_BOOSTER) == true)
		{
			fSpeed += gObjPathBuffValue();
		}

		bool bSlow = false;

		for (int i = 0; i < 6; i++)
		{
			if (gObjCheckUsedBuffEffect(lpObj, s_iPathSlowBuff[i]) == true)
			{
				bSlow = true;
				break;
			}
		}

		if (bSlow == true)
		{
			fSpeed *= 0.5f;
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_COLD) == true)
		{
			fSpeed *= 0.33f;
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CHILLING) == true || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FREEZING) == true)
		{
			fSpeed *= 0.5f;
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_TEMPLE_QUICKNESS) == true)
		{
			fSpeed = 20.0f;
		}
	}

	return (fSpeed > 1.0f) ? fSpeed : 1.0f;
}

// dump 14042AE30
void gObjPathSpeedParams(LPOBJ lpObj, PATH_WALK_SPEED & Speed)
{
	if (lpObj->Type == OBJ_USER)
	{
		gObjPathPlayerSpeed(lpObj, Speed);
		return;
	}

	float fSpeed = gObjPathMonsterSpeed(lpObj);

	Speed.btMode = 0;
	Speed.btRun = 0;
	Speed.fSpeed = fSpeed;
	Speed.fSpeedMax = fSpeed;
	Speed.fAdd = 0.0f;
	Speed.fMul = 1.0f;
}

// dump 14042B0F0: ms of one step at the client speed
int gObjPathStepTime(LPOBJ lpObj, BYTE btDir)
{
	float fDistance = ((btDir & 1) != 0) ? 100.0f : 141.42136f;
	float fSpeed;

	if (lpObj->Type == OBJ_USER)
	{
		PATH_WALK_SPEED Speed;
		fSpeed = gObjPathPlayerSpeed(lpObj, Speed);
	}
	else
	{
		fSpeed = gObjPathMonsterSpeed(lpObj);
	}

	return (int)(fDistance * 40.0f / fSpeed + 0.5f);
}

// dump 14042B170: the client path finder is copied near the players only (everywhere with ClientPathRange < 0)
bool gObjPathUseClientSearch(LPOBJ lpObj)
{
	if (g_ConfigRead.data.common.ClientPathRange < 0)
	{
		return true;
	}

	return g_PathSight.IsNear(lpObj->MapNumber, lpObj->X, lpObj->Y);
}

// dump 14042B1A0 (after PMoveProc in PathFindMoveMsgSend / FindPathToMoveMonster): the first step waits for the client
// S22 IGC.GameServer_R_dump.exe sub_14042B1A0: first client step stores the complete QWORD PathWalkStepTime at14042B2B9.
void gObjPathBuildWalk(LPOBJ lpObj, bool bClientSearch)
{
	lpObj->m_PathWalk.bValid = 0;

	if (bClientSearch == false)
	{
		return;
	}

	if (lpObj->Type == OBJ_USER)
	{
		if (gObjPathIsServerDriven(lpObj) == false)
		{
			return;
		}
	}
	else if (lpObj->Type == OBJ_MONSTER)
	{
		if (lpObj->m_RecallMon >= 100)
		{
			return;
		}
	}

	if (lpObj->PathCount < 2)
	{
		return;
	}

	LONGLONG i64Start = (g_ConfigRead.data.common.PathPerfLog == true) ? CPathTrace::Counter() : 0;
	PATH_WALK_SPEED Speed;

	gObjPathSpeedParams(lpObj, Speed);

	if (PathWalkBuild(lpObj->m_PathWalk, GetTickCount64() + g_ConfigRead.data.common.StepDelay, lpObj->PathX, lpObj->PathY, lpObj->PathCount, Speed) == true)
	{
		lpObj->PathTime = PathWalkStepTime(lpObj->m_PathWalk, 1);
	}

	if (i64Start != 0)
	{
		g_PathTrace.ClientWalk(i64Start);
	}
}

// dump 14042B2E0: the walk was built for the current path
bool gObjPathWalkValid(LPOBJ lpObj)
{
	PATH_CLIENT_WALK & Walk = lpObj->m_PathWalk;
	int iCount = Walk.btCount;

	if (Walk.bValid == 0 || iCount != lpObj->PathCount || iCount < 2)
	{
		return false;
	}

	return Walk.btX[0] == (BYTE)lpObj->PathX[0] && Walk.btY[0] == (BYTE)lpObj->PathY[0] &&
		Walk.btX[iCount - 1] == (BYTE)lpObj->PathX[iCount - 1] && Walk.btY[iCount - 1] == (BYTE)lpObj->PathY[iCount - 1];
}

// dump 14042B350 (ViewportAdd2 140683983): what the first real player sees of the monster
void gObjPathSightSnapshot(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_MONSTER || lpObj->m_State != 2 || DG_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}

	PATH_CLIENT_WALK & Walk = lpObj->m_PathWalk;
	bool bMoving = lpObj->PathCount != 0 && lpObj->PathCur < lpObj->PathCount;

	Walk.btSightX = (BYTE)lpObj->X;
	Walk.btSightY = (BYTE)lpObj->Y;
	Walk.btSightTX = bMoving ? (BYTE)lpObj->TX : (BYTE)lpObj->X;
	Walk.btSightTY = bMoving ? (BYTE)lpObj->TY : (BYTE)lpObj->Y;
	Walk.btSightDir = lpObj->Dir;
	Walk.btSightStep = bMoving ? (BYTE)(lpObj->PathCur - 1) : 0;
	Walk.i64SightTime = GetTickCount64();
}

// dump 14042B430: the client created the monster where the snapshot was taken, the rest of its path starts from there
// S22 IGC.GameServer_R_dump.exe sub_14042B430: rebase a visible path with QWORD sight+delay at14042B593.
void gObjPathApplySight(LPOBJ lpObj)
{
	PATH_CLIENT_WALK* lpWalk = &lpObj->m_PathWalk;
	ULONGLONG i64Sight = lpWalk->i64SightTime;

	if (i64Sight == 0)
	{
		return;
	}

	int iStep = lpWalk->btSightStep;

	PathWalkStand(*lpWalk, lpWalk->btSightX, lpWalk->btSightY, lpWalk->btSightDir);
	lpWalk->i64SightTime = 0;

	if (lpObj->m_State != 2)
	{
		return;
	}

	if (lpWalk->btSightTX == lpWalk->btSightX && lpWalk->btSightTY == lpWalk->btSightY)
	{
		return;
	}

	if (lpObj->TX != lpWalk->btSightTX || lpObj->TY != lpWalk->btSightTY)
	{
		return;
	}

	if (iStep >= lpObj->PathCount - 1)
	{
		return;
	}

	if (lpObj->PathX[iStep] != lpWalk->btSightX || lpObj->PathY[iStep] != lpWalk->btSightY)
	{
		return;
	}

	for (int i = iStep; i < lpObj->PathCount; i++)
	{
		lpObj->PathX[i - iStep] = lpObj->PathX[i];
		lpObj->PathY[i - iStep] = lpObj->PathY[i];
		lpObj->PathDir[i - iStep] = lpObj->PathDir[i];
	}

	lpObj->PathCount -= iStep;
	lpObj->PathCur = 1;
	lpObj->PathTime = i64Sight + g_ConfigRead.data.common.StepDelay;

	g_PathTrace.Sight(lpObj);

	if (lpObj->m_RecallMon >= 100)
	{
		return;
	}

	PATH_WALK_SPEED Speed;
	gObjPathSpeedParams(lpObj, Speed);
	PathWalkBuild(*lpWalk, i64Sight + g_ConfigRead.data.common.StepDelay, lpObj->PathX, lpObj->PathY, lpObj->PathCount, Speed);
}

// dump 14042B600 (gObjViewportListProtocol 14068B12D): the rest of the path to a new viewer
void gObjPathSendToViewer(LPOBJ lpObj, int aIndex)
{
	int iCur = lpObj->PathCur;

	if (lpObj->PathCount == 0 || iCur < 1 || iCur >= lpObj->PathCount)
	{
		return;
	}

	if (lpObj->PathX[iCur - 1] != lpObj->X || lpObj->PathY[iCur - 1] != lpObj->Y)
	{
		return;
	}

	gObjPathSendFrom(lpObj, iCur - 1, aIndex);
}

// MoveMonsterProc step 1406547D0 / TMonsterAI::MonsterMove 140642399: when the next step is due, returns the step time
// Local extraction of S22 IGC.GameServer_R_dump.exe sub_140642200 (140642399..1406423F6) and sub_1406547D0 (140654B0E..140654B71).
// Elapsed/deadline are64; returned step duration remains32. This helper has no separate native entry.
int gObjPathScheduleStep(LPOBJ lpObj, bool bPathMode, bool bWalkTimed, LONGLONG iElapsed, int iMoveTime)
{
	int iStep = iMoveTime;

	if (bWalkTimed == true && lpObj->PathCur + 1 < lpObj->PathCount) // as the client walks
	{
		ULONGLONG i64Next = PathWalkStepTime(lpObj->m_PathWalk, lpObj->PathCur + 1);

		lpObj->PathTime = i64Next;
		iStep = (int)(i64Next - PathWalkStepTime(lpObj->m_PathWalk, lpObj->PathCur));
	}
	else if (bPathMode == true) // PathTime is the time of the next step: the cadence is kept unless one step late
	{
		if (iElapsed >= iMoveTime)
		{
			lpObj->PathTime = GetTickCount64() + iMoveTime;
		}
		else
		{
			lpObj->PathTime += iMoveTime;
		}
	}
	else
	{
		lpObj->PathTime = GetTickCount64();
	}

	return iStep;
}

// dump 14042AD40 (gObjMonsterBaseAct 14042C17E, MonsterHerd 14054696C, CImperialGuardian 1404DAE35 / 1404DAF1B):
// MTX / MTY sees the target but not the monster: chase when a path really gets there
BOOL gObjMonsterChaseAroundWalls(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (g_ConfigRead.data.common.PathSystem == false || g_ConfigRead.data.common.ChaseAroundWalls == false || lpTargetObj == NULL)
	{
		return FALSE;
	}

	if (MAX_MAP_RANGE(lpObj->MapNumber) == FALSE)
	{
		return FALSE;
	}

	if (MapC[lpObj->MapNumber].CheckWall(lpObj->MTX, lpObj->MTY, lpTargetObj->X, lpTargetObj->Y) == FALSE)
	{
		return FALSE;
	}

	return MapC[lpObj->MapNumber].PathReach(lpObj->X, lpObj->Y, lpObj->MTX, lpObj->MTY, lpObj->m_bIsInMonsterHerd != false, gObjPathUseClientSearch(lpObj)) == true;
}

// dump 1406551A0: FA:5A to aIndex, or to the characters of the viewport with aIndex < 0
void gObjPathSend(LPOBJ lpObj, const int * lpX, const int * lpY, int iCount, int aIndex)
{
	if (iCount < 2)
	{
		return;
	}

	if (iCount > 15)
	{
		iCount = 15;
	}

	PMSG_PATH_SYSTEM_PATH pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x5A, sizeof(pMsg));

	pMsg.NumberH = SET_NUMBERH(lpObj->m_Index);
	pMsg.NumberL = SET_NUMBERL(lpObj->m_Index);
	pMsg.X = lpX[0];
	pMsg.Y = lpY[0];
	pMsg.Count = iCount;

	for (int i = 0; i < iCount - 1; i++)
	{
		BYTE btDir = GetPathPacketDirPos(lpX[i + 1] - lpX[i], lpY[i + 1] - lpY[i]);

		if ((i & 1) == 0)
		{
			btDir <<= 4;
		}

		pMsg.Dir[i / 2] |= btDir;
	}

	if (aIndex >= 0)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	int MVL = (lpObj->Type == OBJ_MONSTER) ? MaxViewportMonster : MAX_VIEWPORT;

	for (int n = 0; n < MVL; n++)
	{
		if (lpObj->VpPlayer2[n].state != 1)
		{
			continue;
		}

		int number = lpObj->VpPlayer2[n].number;

		if (number < 0)
		{
			continue;
		}

		if (gObj[number].Connected > PLAYER_CONNECTED && gObj[number].Live != FALSE && gObj[number].Type == OBJ_USER)
		{
			IOCP.DataSend(number, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

// dump 140655320: FA:5A of the path from step iStart (PMoveProc 1405F3312 sends it from 0 to the viewport)
void gObjPathSendFrom(LPOBJ lpObj, int iStart, int aIndex)
{
	if (lpObj->PathCount - iStart < 2 || iStart < 0)
	{
		return;
	}

	int iX[15];
	int iY[15];
	int iCount = 0;

	for (int i = iStart; i < lpObj->PathCount && iCount < 15; i++)
	{
		iX[iCount] = lpObj->PathX[i];
		iY[iCount] = lpObj->PathY[i];
		iCount++;
	}

	gObjPathSend(lpObj, iX, iY, iCount, aIndex);
}

// dump 140655400 (JGGetCharacterInfo 1403B4F1B)
void GCPathSystemSend(int aIndex)
{
	PMSG_PATH_SYSTEM_STATE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x5B, sizeof(pMsg));
	pMsg.Enable = (g_ConfigRead.data.common.PathSystem == true) ? 1 : 0;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 1406547D0: one step of MoveMonsterProc (the 9.5 loop body, used with PathSystem = 1)
// S22 IGC.GameServer_R_dump.exe sub_1406547D0: one movement step, QWORD PathTime and signed64 elapsed, original int step duration.
bool gObjMoveStep(LPOBJ lpObj)
{
	if (lpObj->PathCount == 0)
	{
		return false;
	}

	int iDelay = (lpObj->DelayLevel != 0) ? 300 : 0;

	if (lpObj->Type == OBJ_MONSTER && lpObj->m_RecallMon >= 100)
	{
		lpObj->m_MoveSpeed = 200;
	}
	else
	{
		lpObj->m_MoveSpeed = 400;
	}

	int iMoveTime = lpObj->m_MoveSpeed + iDelay;
	BYTE btDir = lpObj->PathDir[lpObj->PathCur];

	if ((btDir & 1) == 0)
	{
		iMoveTime = (int)((double)iMoveTime * 1.3);
	}

	bool bPathMode = false;
	bool bWalkTimed = false;

	if (g_ConfigRead.data.common.PathSystem == true && (lpObj->Type != OBJ_USER || gObjPathIsServerDriven(lpObj) == true))
	{
		bPathMode = true;

		if (lpObj->Type != OBJ_MONSTER || lpObj->m_RecallMon < 100)
		{
			iMoveTime = gObjPathStepTime(lpObj, btDir);
		}

		bWalkTimed = gObjPathWalkValid(lpObj);
	}

	LONGLONG iElapsed = (LONGLONG)(GetTickCount64() - lpObj->PathTime);
	bool bReady = bPathMode ? (iElapsed >= 0) : (iElapsed > iMoveTime);

	if (bReady == false || lpObj->PathCur >= 14)
	{
		return false;
	}

	int nextX = lpObj->PathX[lpObj->PathCur];
	int nextY = lpObj->PathY[lpObj->PathCur];
	BYTE attr = MapC[lpObj->MapNumber].GetAttr(nextX, nextY);

	if (lpObj->Type == OBJ_USER && (attr & 0x0C) != 0)
	{
		g_Log.Add("[CHECK POSITION] MoveMosterProc [%s][%s] Map[%d]-(%d,%d) User(%d,%d) Can not Move Position Attr[%d]",
				  lpObj->AccountID, lpObj->Name, lpObj->MapNumber, nextX, nextY, lpObj->X, lpObj->Y, attr);

		for (int n = 0; n < 15; n++)
		{
			lpObj->PathX[n] = 0;
			lpObj->PathY[n] = 0;
			lpObj->PathOri[n] = 0;
		}

		lpObj->PathCount = 0;
		lpObj->PathCur = 0;
		lpObj->PathTime = GetTickCount64();
		gObjSetPosition(lpObj->m_Index, lpObj->X, lpObj->Y);
		return false;
	}

	lpObj->X = nextX;
	lpObj->Y = nextY;
	lpObj->Dir = lpObj->PathDir[lpObj->PathCur];

	int iStep = gObjPathScheduleStep(lpObj, bPathMode, bWalkTimed, iElapsed, iMoveTime);

	lpObj->PathCur++;

	if (g_PathTrace.IsActive() == true)
	{
		g_PathTrace.Step(lpObj, iStep, bPathMode ? iElapsed : iElapsed - iStep);
	}

	if (lpObj->PathCur >= lpObj->PathCount)
	{
		lpObj->PathCur = 0;
		lpObj->PathCount = 0;

		if (lpObj->Type == OBJ_MONSTER || lpObj->Type == OBJ_NPC)
		{
			lpObj->PathStartEnd = 0;
		}
	}

	return true;
}
