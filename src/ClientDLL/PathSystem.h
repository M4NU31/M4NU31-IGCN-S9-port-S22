#ifndef CLIENT_PATHSYSTEM_H
#define CLIENT_PATHSYSTEM_H

#include <vector>
#include "protocol.h"
#include "MainGame.h"

#define MAIN_FIND_PATH 0x0106AE3C
#define MAIN_PATH_GENERATE 0x0106B3BD
#define MAIN_PATH_SET_END_NODES 0x0106B786
#define MAIN_PATH_OCCUPANCY 0x0BA574E8
#define MAX_COUNT_PATH 500
#define MAX_PATH_FIND 15
#define SERVER_PATH_CACHE_SIZE 64
#define SERVER_PATH_EXPIRE_MS 2000
#define MAX_INT_FORPATH 1950000000

// Names MAX_COUNT_PATH/MAX_PATH_FIND/MAX_INT_FORPATH and PATH_* match S5
// _define.h; all values and uses are independently verified in the S22 DLL.
// SDK view of the main's PATH, named in S5 ZzzPath.h and verified against
// S22 main sub_106AE3C/106B3BD/106B5CF and DLL sub_10D86BC0/10D87030.
// Borrowed prefix only: the main owns the object, map, arrays and open tree
// beyond this prefix. The DLL never allocates/copies/destroys a PATH.
class PATH
{
public:
	int m_iWidth;
	int m_iHeight;
	int m_iSize;
	WORD* m_pbyMap;
	int m_iNumPath;
	BYTE m_xPath[MAX_COUNT_PATH];
	BYTE m_yPath[MAX_COUNT_PATH];
	short m_sEndX;	// +3FC, actual end coordinate, -1 for a supplied server path.
	short m_sEndY;	// +3FE.
	BYTE* m_pbyClosed;	// +400: PATH_NODE_FLAG per map cell.
	int m_iMinClosed;	// +404, range to clear before the next search.
	int m_iMaxClosed;
	int* m_piCostToStart;
	int* m_pxPrev;
	int* m_pyPrev;
};

enum PATH_NODE_FLAG
{
	PATH_INTESTLIST = 1,
	PATH_TESTED = 2,
	PATH_END = 4,
};

// S22 main BA574E8 / sub_14B3D91, consumed by DLL sub_10D86E64.
enum TERRAIN_OBJECT_OCCUPANCY_FLAG
{
	TERRAIN_OBJECT_OCCUPIED = 1,
};

#pragma pack(push, 1)
// GameServer PathSystem.h PMSG_PATH_SYSTEM_PATH -> DLL sub_10D86720.
struct PMSG_PATH_SYSTEM_PATH_RECV
{
	PBMSG_HEAD2 header;	// C1:FA:5A
	BYTE btNumberH;
	BYTE btNumberL;
	BYTE btX;
	BYTE btY;
	BYTE btCount;	// 2..15 positions, including the starting position.
	BYTE btDirection[7];	// Count-1 steps, high nibble first, direction & 7.
};

// GameServer GCPathSystemSend, sent at join; DLL sub_10D86830.
struct PMSG_PATH_SYSTEM_STATE_RECV
{
	PBMSG_HEAD2 header;	// C1:FA:5B
	BYTE btEnable;
};
#pragma pack(pop)

struct SERVER_PATH_CACHE
{
	int iObjectIndex;	// -1 empty/consumed; otherwise GS object index (two packet bytes).
	int iCount;
	BYTE btX[MAX_PATH_FIND];
	BYTE btY[MAX_PATH_FIND];
	ULONGLONG ullReceivedAt;	// GetTickCount64 milliseconds, valid for <=2000 ms.
};

struct PATH_OPEN_NODE
{
	int iCost;
	int iSequence;	// FIFO tie-break for equal cost.
	int iIndex;
};

// Local owner for the original free path helpers (10D866D0..10D871B6).
// No RTTI owner name was found for these helpers. This owns only PathSystem;
// the other operations of the original engine object 10FDB520 remain separate.
class CPathSystem
{
public:
	CPathSystem();
	~CPathSystem();

	void Initialize();
	void UpdateHook();
	void SetEnabled(bool bEnabled);
	void GCPathRecv(const PMSG_PATH_SYSTEM_PATH_RECV* lpMsg, int iSize);
	void GCStateRecv(const PMSG_PATH_SYSTEM_STATE_RECV* lpMsg, int iSize);

	static bool __fastcall FindPathHook(PATH* lpPath, void* lpUnused, int xStart, int yStart, int xEnd, int yEnd,
		bool bErrorCheck, int iWall, bool bClearTarget, float fDistance, int iMaxCheckCount, WORD wWallMask);
	bool FindPath(PATH* lpPath, int xStart, int yStart, int xEnd, int yEnd,
		bool bErrorCheck, int iWall, bool bClearTarget, float fDistance, int iMaxCheckCount, WORD wWallMask);
	bool TryServerPath(PATH* lpPath, int xStart, int yStart, int xEnd, int yEnd);

private:
	void ClearCache();
	int FindStart(const SERVER_PATH_CACHE* lpInfo, int x, int y, bool* lpExact) const;
	void Reset(PATH* lpPath);
	void Mark(PATH* lpPath, int iIndex);
	void HeapPush(int iIndex, int iCost);
	int HeapPop();
	bool HeapLess(const PATH_OPEN_NODE* lpLeft, const PATH_OPEN_NODE* lpRight) const;
	int Estimate(int x, int y, int xEnd, int yEnd) const;

	bool m_bInitialized;
	bool m_bEnabled;
	BYTE m_OriginalCode[5];
	SERVER_PATH_CACHE m_Cache[SERVER_PATH_CACHE_SIZE];
	std::vector<PATH_OPEN_NODE> m_Open;
	int m_iOpenCount;
	int m_iSequence;
	static const int m_SearchDirection[8][2];
	static const int m_PacketDirection[8][2];
};

extern CPathSystem gPathSystem;

#endif
