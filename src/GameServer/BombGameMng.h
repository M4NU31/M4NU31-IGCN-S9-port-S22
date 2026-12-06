//////////////////////////////////////////////////////////////////////
// BombGameMng.h
// S22 Bomb Game mini-game (dump CBombGameMng / CBombGameInfo, BombGameMng.cpp 1402FBF70..1402FE3C0, Events\MiniGames\BombGame.xml):
// minesweeper started with the Bomb Game card (14,216) of the event inventory, the score gives a Gremory Case reward
#ifndef BOMBGAMEMNG_H
#define BOMBGAMEMNG_H

#include "prodef.h"
#include <vector>

#define BOMBGAME_MAX_SIZE		10
#define BOMBGAME_BOMB			9	// cell value of a bomb
#define BOMBGAME_CARD			ITEMGET(14,216)

enum BOMBGAME_STATE
{
	BOMBGAME_STATE_NONE = 0,
	BOMBGAME_STATE_STANDBY = 1,
	BOMBGAME_STATE_PLAYING = 2,
	BOMBGAME_STATE_END = 3,
};

struct BOMBGAME_CELL	// CBombGameBoardData, 16 bytes in the dump
{
	BYTE btIndex;
	bool bOpen;
	bool bMark;
	BYTE btValue;	// near bombs, BOMBGAME_BOMB = bomb
};

struct BOMBGAME_INFO	// CBombGameInfo (USER_DATA +53712)
{
	BYTE btState;
	bool bSuccess;
	bool bFirstMove;
	int iNumberScore;	// sum of the opened numbers
	int iScore;	// final score
	int iBombCount;
	int iRows;
	int iCols;
	int iLeftBombs;	// marks left
	BOMBGAME_CELL Cell[BOMBGAME_MAX_SIZE][BOMBGAME_MAX_SIZE];
};

struct BOMBGAME_REWARD
{
	int iMinPoint;
	int iMaxPoint;
	int iItemCode;
};

#pragma pack (1)
struct PMSG_BOMBGAME_CELL_REQ	// C1 02:xx open / mark
{
	PBMSG_HEAD2 h;
	BYTE btCell;	// 4
};

struct PMSG_BOMBGAME_RESULT_SIMPLE	// C1 C3:29 start / C3:16 reward, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
};

struct PMSG_BOMBGAME_BOARD	// C1 C3:3C, 11 bytes (dump 1402FDEF0)
{
	PBMSG_HEAD2 h;
	BYTE btTime[4];	// 4 - big endian
	BYTE btCols;	// 8
	BYTE btRows;	// 9
	BYTE btBombs;	// 10
};

struct PMSG_BOMBGAME_INFO	// C1 C3:18 (dump GCSendBombGameInfo 1402FDF90), cells follow
{
	PBMSG_HEAD2 h;
	BYTE btState;	// 4
	BYTE btLeftBombs;	// 5
	WORD wCount;	// 6
	WORD wNumberScore;	// 8
};

struct PMSG_BOMBGAME_OPEN	// C1 C3:31 (dump CGReqBombGameOpenCell 1402FD670), cells follow
{
	PBMSG_HEAD2 h;
	BYTE btCell;	// 4
	BYTE btScoreH;	// 5
	BYTE btScoreL;	// 6
	BYTE btCount;	// 7
};

struct PMSG_BOMBGAME_MARK	// C3 C3:43, 7 bytes (dump CGReqBombGameMarkBomb 1402FD9C0)
{
	PBMSG_HEAD2 h;
	BYTE btCell;	// 4
	BYTE btResult;	// 5 - 1 marked, 0 unmarked, 0xFF fail
	BYTE btLeftBombs;	// 6
};

struct PMSG_BOMBGAME_END	// C1 C3:2B (dump 1402FE140), marked cells follow
{
	PBMSG_HEAD2 h;
	BYTE btFail;	// 4
	BYTE btCount;	// 5
	WORD wNumberScore;	// 6
	WORD wCorrectMark;	// 8
	WORD wWrongMark;	// 10
	WORD wExplode;	// 12
	WORD wClear;	// 14
	WORD wTotal;	// 16
};

struct SDHP_BOMBGAME_SCORE	// C1 E8:10, 32 bytes (DataServer T_BombGameScore)
{
	PBMSG_HEAD2 h;
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 15
	BYTE btPad[2];
	int iScore;	// 28
};
#pragma pack ()

class CBombGameMng
{
public:
	bool IsEnable() { return this->m_bEnable; }
	CBombGameMng();
	virtual ~CBombGameMng();

	void Load(LPSTR szFile);
	void InitInfo(BOMBGAME_INFO * lpInfo);

	void CGReqOpen(int aIndex);
	void CGReqStart(int aIndex);
	void CGReqOpenCell(PMSG_BOMBGAME_CELL_REQ * lpMsg, int aIndex);
	void CGReqMarkCell(PMSG_BOMBGAME_CELL_REQ * lpMsg, int aIndex);
	void CGReqGetReward(int aIndex);

private:
	bool CheckUser(struct OBJECTSTRUCT * lpObj, const char * szFunc);
	void StartGame(BOMBGAME_INFO * lpInfo);
	void PlaceBombs(BOMBGAME_INFO * lpInfo, int iSafeCell);
	BOMBGAME_CELL * FindCell(BOMBGAME_INFO * lpInfo, int iCell, int & iRow, int & iCol);
	int OpenCell(BOMBGAME_INFO * lpInfo, int iCell, int & iScore);
	int MarkCell(BOMBGAME_INFO * lpInfo, int iCell, int & iLeft);
	bool IsCleared(BOMBGAME_INFO * lpInfo);
	int GetCells(BOMBGAME_INFO * lpInfo, LPBYTE lpOut, bool bMarked);
	void SendInfo(int aIndex, BOMBGAME_INFO * lpInfo);
	void SendEnd(int aIndex, BOMBGAME_INFO * lpInfo);
	void SendSimple(int aIndex, BYTE btSub, BYTE btResult);

	bool m_bEnable;
	int m_iRows;	// SizeY
	int m_iCols;	// SizeX
	int m_iBombCount;
	int m_iPointNumber;
	int m_iPointClear;
	int m_iPointCorrectMark;
	int m_iPointWrongMark;
	int m_iPointStepOnBomb;
	std::vector<BOMBGAME_REWARD> m_vtReward;
};

extern CBombGameMng g_BombGameMng;

#endif
