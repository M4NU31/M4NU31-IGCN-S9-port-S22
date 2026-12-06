//////////////////////////////////////////////////////////////////////
// BaseBallMng.h
// S22 Numeric BaseBall mini-game (dump CBaseBallMng / CBaseBallInfo, BaseBallMng.cpp 1402F0120..1402F1030,
// Events\MiniGames\NumericBaseBall.ini): guess 3 different digits in 5 rows of 3 numbers; strike = right digit and place,
// ball = right digit in another place
#ifndef BASEBALLMNG_H
#define BASEBALLMNG_H

#include "prodef.h"

#define BASEBALL_ROWS		5
#define BASEBALL_DIGITS		3
#define BASEBALL_BOARD		15	// BASEBALL_ROWS * BASEBALL_DIGITS
#define BASEBALL_CARD		ITEMGET(14,216)

enum BASEBALL_STATE	// CBaseBallInfo +8
{
	BASEBALL_STATE_NONE = 0,
	BASEBALL_STATE_PLAY = 1,
	BASEBALL_STATE_OUT = 2,
	BASEBALL_STATE_HOMERUN = 3,
};

struct BASEBALL_INFO	// CBaseBallInfo (USER_DATA +53728)
{
	BYTE btState;	// +8
	WORD wScore;	// +10
	BYTE btAnswer[BASEBALL_DIGITS];	// +12
	BYTE btBoard[BASEBALL_BOARD];	// +15 - 0xFF = empty
	BYTE btStrike[BASEBALL_ROWS];	// +30
	BYTE btBall[BASEBALL_ROWS];	// +35
	int iLeft;	// +40 - numbers left to put
};

#pragma pack (1)
struct PMSG_REQ_BASEBALL_CLICK	// C1 02:xx (dump 1402F0710)
{
	PBMSG_HEAD2 h;
	BYTE btBoard[BASEBALL_BOARD];	// 4
};

struct PMSG_BASEBALL_INFO	// C1 C3:2A, 34 bytes (dump 1402F02F0)
{
	PBMSG_HEAD2 h;
	BYTE btState;	// 4 - 2 playing, 1 not
	BYTE btPad;
	WORD wScore;	// 6
	BYTE btStrike[BASEBALL_ROWS];	// 8
	BYTE btBall[BASEBALL_ROWS];	// 13
	BYTE btBoard[BASEBALL_BOARD];	// 18
	BYTE btPad2;
};

struct PMSG_BASEBALL_START	// C1 C3:35, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 0 ok, 14 no card
};

struct PMSG_BASEBALL_RESULT	// C1 C3:05 click / C3:28 end, 22 bytes (dump 1402F0710 / 1402F0900)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 0 on a click, the state at the end
	BYTE btStrike[BASEBALL_ROWS];	// 5
	BYTE btBall[BASEBALL_ROWS];	// 10
	BYTE btAnswer[BASEBALL_DIGITS];	// 15 - 0xFF on a click
	WORD wState;	// 18
	WORD wScore;	// 20
};
#pragma pack ()

class CBaseBallMng
{
public:
	bool IsEnable() { return this->m_bEnable; }
	CBaseBallMng();
	virtual ~CBaseBallMng();

	void Load(LPSTR szFile);
	void InitInfo(BASEBALL_INFO * lpInfo);

	void GCSendInfo(int aIndex);
	void CGReqStart(int aIndex);
	void CGReqClick(PMSG_REQ_BASEBALL_CLICK * lpMsg, int aIndex);

private:
	bool CheckUser(int aIndex);
	int Click(int aIndex, BASEBALL_INFO * lpInfo, LPBYTE lpBoard);
	void EndGame(int aIndex, BASEBALL_INFO * lpInfo);

	bool m_bEnable;
	int m_iRewardScore[2];	// second, third reward
};

extern CBaseBallMng g_BaseBallMng;

#endif
