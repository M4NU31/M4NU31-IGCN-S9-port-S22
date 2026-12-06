//////////////////////////////////////////////////////////////////////
// PathSystem.h
// S22 Common.ini [MonsterMove] PathSystem: improved monster movement (dump CPathClientSearch / CPathClientWalk /
// CPathSight / CPathTrace 1406C0400..1406C3658 and the object helpers around gObjMonsterBaseAct 14042AD40..14042B652)
//////////////////////////////////////////////////////////////////////
#ifndef PATHSYSTEM_H
#define PATHSYSTEM_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "user.h"
#include "zzzpath.h"
#include "MapClass.h"
#include "prodef.h"

class CLogToFile;

#pragma pack(push, 1)
// S2C FA:5A: the server path of a moving object, sent next to the C1:D4 move (dump 1406551A0)
struct PMSG_PATH_SYSTEM_PATH
{
	PBMSG_HEAD2 h;	// C1:FA:5A
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
	BYTE X;	// 6
	BYTE Y;	// 7
	BYTE Count;	// 8: path points, 2..15
	BYTE Dir[7];	// 9: GetPathPacketDirPos of every step, high nibble first
};
static_assert(sizeof(PMSG_PATH_SYSTEM_PATH) == 16, "PMSG_PATH_SYSTEM_PATH size");

// S2C FA:5B: PathSystem state, sent when the character enters the game (dump 140655400, JGGetCharacterInfo 1403B4F1B)
struct PMSG_PATH_SYSTEM_STATE
{
	PBMSG_HEAD2 h;	// C1:FA:5B
	BYTE Enable;	// 4
};
static_assert(sizeof(PMSG_PATH_SYSTEM_STATE) == 5, "PMSG_PATH_SYSTEM_STATE size");
#pragma pack(pop)

// Copy of the client path finder (RTTI .?AVCPathClientSearch@@, ctor 1406C0400, 0x3690 bytes, thread_local in the dump)
class CPathClientSearch
{
public:
	CPathClientSearch();
	virtual ~CPathClientSearch();

	bool Search(LPBYTE lpMap, int iWidth, int iHeight, int sx, int sy, int tx, int ty, bool bErrorCheck, int iWall, BYTE btAttrMask,
		int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum);
	bool BackTrackBest(int iWidth, int sx, int sy, int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum);

	bool m_bSearched;	// +30: the last Search expanded nodes
	bool m_bWallHit;	// +3C: a tile was refused only for its wall level (retried with wall 4)

private:
	struct NODE	// 8 bytes
	{
		int iCost;
		BYTE btFlag;	// 1 opened, 2 closed, 4 goal
		BYTE btParentX;
		BYTE btParentY;
		BYTE btPad;
	};

	struct HEAP_ENTRY	// 12 bytes
	{
		int iKey;
		int iSeq;
		int iNode;
	};

	struct CACHE_ENTRY	// 0x30 bytes: search of an open 64x64 map from its centre to (dx, dy)
	{
		bool bValid;
		int iPathNum;
		signed char btX[16];
		signed char btY[16];
		int iOffset;	// in m_lpCacheVisit, pairs
		int iCount;
	};

	void Reset(int iSize);
	void Mark(int iNode, BYTE btFlag);
	static bool HeapLess(const HEAP_ENTRY & a, const HEAP_ENTRY & b);
	void HeapPush(int iNode, int iKey);
	int HeapPop();
	static int Estimate(int tx, int ty, int x, int y);
	static bool Passable(BYTE btAttr, int iWall, BYTE btAttrMask);
	bool BackTrack(int iWidth, int sx, int sy, int ex, int ey, int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum);
	void BuildCache();
	bool FastPath(LPBYTE lpMap, int iWidth, int iHeight, int sx, int sy, int tx, int ty, int iWall, BYTE btAttrMask,
		int iMaxPath, LPBYTE lpPathX, LPBYTE lpPathY, int * lpPathNum);

	NODE * m_lpNode;	// +8
	int * m_lpTouched;	// +10
	HEAP_ENTRY * m_lpHeap;	// +18
	int m_iSize;	// +20
	int m_iTouchedCount;	// +24
	int m_iHeapCount;	// +28
	int m_iSeq;	// +2C
	int m_iBestX;	// +34
	int m_iBestY;	// +38
	bool m_bCacheBuilt;	// +3D
	bool m_bRecording;	// +3E
	std::vector<signed char> m_vecVisit;	// +40
	CACHE_ENTRY m_Cache[17 * 17];	// +58
	signed char * m_lpCacheVisit;	// +3688
};

// Client path on a map attribute buffer (dump 1406C1D00, PATH member there): wall 2 (4 in the DoppelGanger maps), again
// with wall 4 when a tile was refused for its wall level; lpReached = the first search got to (tx, ty)
bool PathClientFind(int iMapNumber, LPBYTE lpMap, int iWidth, int iHeight, int sx, int sy, int tx, int ty, BYTE btAttrMask, int iMaxPath,
	LPBYTE lpPathX, LPBYTE lpPathY, int & iPathNum, bool * lpReached);

// CPathClientWalk (RTTI .?AVCPathClientWalk@@, global 142A5C170): when the client draws every step of a path
void PathWalkStand(PATH_CLIENT_WALK & Walk, int x, int y, int iDir);
bool PathWalkBuild(PATH_CLIENT_WALK & Walk, ULONGLONG i64StartTime, const short * lpPathX, const short * lpPathY, int iCount, const PATH_WALK_SPEED & Speed);
ULONGLONG PathWalkStepTime(const PATH_CLIENT_WALK & Walk, int iStep);
int PathWalkTakeTicks();

// CPathSight (RTTI .?AVCPathSight@@, 142A5C1A0): 8x8 tile cells around the players, refreshed every AI pass
class CPathSight
{
public:
	CPathSight();
	virtual ~CPathSight();

	void Mark();
	bool IsNear(int iMapNumber, int x, int y);

private:
	DWORD m_dwGeneration;	// +8
	DWORD m_dwCell[MAX_NUMBER_MAP][32][32];	// +C
};

// CPathTrace (RTTI .?AVCPathTrace@@, 142B241B0): PerfLog timings and the PathDebug trace
class CPathTrace
{
public:
	CPathTrace();
	virtual ~CPathTrace();

	void SetTraceLog(bool bEnable);
	bool IsActive();
	bool IsTraced(LPOBJ lpObj);
	void Move(LPOBJ lpObj, int sx, int sy, int tx, int ty, bool bOk, PATH_t * lpPath, int iCount);
	void Step(LPOBJ lpObj, int iStep, __int64 i64Late);
	void Sight(LPOBJ lpObj);
	void Search(LONGLONG i64Start, bool bClient);
	void ClientWalk(LONGLONG i64Start);
	void Pass(int iKind, LONGLONG i64Start);
	static LONGLONG Counter();

private:
	void Report();

	struct PASS	// 48 bytes: 0 AI (MonsterAndMsgProc), 1 move (MoveMonsterProc), 2 the other MuTimer1 events
	{
		int iCount;
		LONGLONG i64Last;
		LONGLONG i64IntervalSum;
		LONGLONG i64IntervalMax;
		LONGLONG i64TimeSum;
		LONGLONG i64TimeMax;
	};

	PASS m_Pass[3];	// +8
	LONGLONG m_i64Frequency;	// +98
	ULONGLONG m_i64LastReport;	// +A0
	int m_iMoves;	// +A8
	int m_iNoPath;	// +AC
	int m_iSteps;	// +B0
	LONGLONG m_i64LateSum;	// +B8
	LONGLONG m_i64LateMax;	// +C0
	int m_iSearches;	// +C8
	LONGLONG m_i64SearchTime;	// +D0
	int m_iClientSearches;	// +D8
	LONGLONG m_i64ClientSearchTime;	// +E0
	int m_iClientWalks;	// +E8
	LONGLONG m_i64ClientWalkTime;	// +F0
	CLogToFile * m_lpTraceLog;	// the dump writes log type 17 (PathTrace) of its log object
};

// PerfLog time of one path search (dump 14050A019..14050A14A and the PathFinding2 / 3 / 4 copies)
class CPathSearchTimer
{
public:
	CPathSearchTimer(bool bClient);
	~CPathSearchTimer();

private:
	LONGLONG m_i64Start;
	bool m_bClient;
};

extern CPathSight g_PathSight;
extern CPathTrace g_PathTrace;

bool gObjPathIsServerDriven(LPOBJ lpObj);
float gObjPathPlayerSpeed(LPOBJ lpObj, PATH_WALK_SPEED & Speed);
float gObjPathMonsterSpeed(LPOBJ lpObj);
void gObjPathSpeedParams(LPOBJ lpObj, PATH_WALK_SPEED & Speed);
int gObjPathStepTime(LPOBJ lpObj, BYTE btDir);
bool gObjPathUseClientSearch(LPOBJ lpObj);
void gObjPathBuildWalk(LPOBJ lpObj, bool bClientSearch);
bool gObjPathWalkValid(LPOBJ lpObj);
void gObjPathSightSnapshot(LPOBJ lpObj);
void gObjPathApplySight(LPOBJ lpObj);
void gObjPathSendToViewer(LPOBJ lpObj, int aIndex);
// Monotonic elapsed is signed64 (a future deadline is negative); step duration/result remain signed32 milliseconds.
int gObjPathScheduleStep(LPOBJ lpObj, bool bPathMode, bool bWalkTimed, LONGLONG iElapsed, int iMoveTime);
BOOL gObjMonsterChaseAroundWalls(LPOBJ lpObj, LPOBJ lpTargetObj);
void gObjPathSend(LPOBJ lpObj, const int * lpX, const int * lpY, int iCount, int aIndex);
void gObjPathSendFrom(LPOBJ lpObj, int iStart, int aIndex);
void GCPathSystemSend(int aIndex);
bool gObjMoveStep(LPOBJ lpObj);

#endif
