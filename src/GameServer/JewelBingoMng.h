//////////////////////////////////////////////////////////////////////
// JewelBingoMng.h
// S22 Jewel Bingo mini-game (dump JewelBingoMng.cpp 1404E89B0..1404E9E20, Events\MiniGames\JewelBingo.ini): the player puts 24 jewels
// (4 of each of the 6 kinds) on a 5x5 board (the center is free), chooses one of 3 jewel sets and 14 jewels of the set are drawn;
// matched cells score, full lines score more (the 4 lines through the center are lucky lines)
#ifndef JEWELBINGOMNG_H
#define JEWELBINGOMNG_H

#include "prodef.h"

#define JEWELBINGO_CELLS		25
#define JEWELBINGO_CENTER		12
#define JEWELBINGO_KINDS		6
#define JEWELBINGO_LINES		12
#define JEWELBINGO_DRAWS		14
#define JEWELBINGO_MATCHED		0x10
#define JEWELBINGO_CARD			ITEMGET(14,216)

enum JEWELBINGO_STATE	// USER_DATA JewelBingo info +77
{
	JEWELBINGO_STATE_NONE = 0,
	JEWELBINGO_STATE_START = 1,
	JEWELBINGO_STATE_PLACE = 2,	// the player puts the jewels
	JEWELBINGO_STATE_SELECT = 3,	// the player chooses the jewel set
	JEWELBINGO_STATE_PLAY = 4,
	JEWELBINGO_STATE_REWARD = 5,
	JEWELBINGO_STATE_END = 6,
};

struct JEWELBINGO_INFO	// USER_DATA +53720
{
	WORD wLuckyLineScore;	// +12
	WORD wLineScore;	// +14
	WORD wJewelScore;	// +16
	BYTE btCell[JEWELBINGO_CELLS];	// +18 - kind, | JEWELBINGO_MATCHED, 0xFF empty
	BYTE btLeft[JEWELBINGO_KINDS];	// +43 - jewels left to put
	BYTE btLine[JEWELBINGO_LINES];	// +49
	BYTE btJewelSet;	// +61
	BYTE btDraws;	// +62 - jewels left to draw
	BYTE btSequence[JEWELBINGO_DRAWS];	// +63 - drawn from the end
	BYTE btState;	// +77
};

#pragma pack (1)
struct PMSG_REQ_JEWELBINGO_SELECT	// C1 02:xx (dump 1404E96C0)
{
	PBMSG_HEAD2 h;
	BYTE btAuto;	// 4
	BYTE btKind;	// 5
	BYTE btCell;	// 6
};

struct PMSG_REQ_JEWELBINGO_SET	// C1 02:xx (dump 1404E9880)
{
	PBMSG_HEAD2 h;
	BYTE btJewelSet;	// 4
};

struct PMSG_REQ_JEWELBINGO_PLACE	// C1 02:xx (dump 1404E99F0)
{
	PBMSG_HEAD2 h;
	BYTE btKind;	// 4
	BYTE btCell;	// 5
};

struct PMSG_JEWELBINGO_STATE	// C1 C3:10, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btState;	// 4
};

struct PMSG_JEWELBINGO_BOARD	// C1 C3:41, 36 bytes (dump 1404E95E0 / 1404E96C0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btCell[JEWELBINGO_CELLS];	// 5
	BYTE btLeft[JEWELBINGO_KINDS];	// 30
};

struct PMSG_JEWELBINGO_PLAY	// C1 C3:15, 45 bytes (dump 1404E98D0 / 1404E99F0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btCell[JEWELBINGO_CELLS];	// 5
	BYTE btLine[JEWELBINGO_LINES];	// 30
	BYTE btNextJewel;	// 42
	BYTE btDraws;	// 43
	BYTE btJewelSet;	// 44
};

struct PMSG_JEWELBINGO_RESULT	// C1 C3:39, 48 bytes (dump 1404E9BB0)
{
	PBMSG_HEAD2 h;
	BYTE btCell[JEWELBINGO_CELLS];	// 4
	BYTE btLine[JEWELBINGO_LINES];	// 29
	BYTE btPad;
	WORD wLuckyLineScore;	// 42
	WORD wLineScore;	// 44
	WORD wJewelScore;	// 46
};
#pragma pack ()

class CJewelBingoMng
{
public:
	bool IsEnable() { return this->m_bEnable; }
	CJewelBingoMng();
	virtual ~CJewelBingoMng();

	void Load(LPSTR szFile);
	void InitInfo(JEWELBINGO_INFO * lpInfo);

	void CGReqStart(int aIndex);
	void CGReqSelectJewel(PMSG_REQ_JEWELBINGO_SELECT * lpMsg, int aIndex);
	void CGReqJewelSet(PMSG_REQ_JEWELBINGO_SET * lpMsg, int aIndex);
	void CGReqPlaceJewel(PMSG_REQ_JEWELBINGO_PLACE * lpMsg, int aIndex);
	void CGReqGetReward(int aIndex);
	void GCSendState(int aIndex);

private:
	void SetState(int aIndex, BYTE btState);
	void AutoPlace(JEWELBINGO_INFO * lpInfo);
	int GetEmptyCells(JEWELBINGO_INFO * lpInfo);
	bool IsLineMatched(JEWELBINGO_INFO * lpInfo, int iLine);
	void CheckLines(JEWELBINGO_INFO * lpInfo);
	void MakeSequence(JEWELBINGO_INFO * lpInfo);
	void FillPlay(JEWELBINGO_INFO * lpInfo, PMSG_JEWELBINGO_PLAY * lpMsg);
	void SendBoard(int aIndex, JEWELBINGO_INFO * lpInfo, BYTE btResult);

	bool m_bEnable;
	int m_iRewardScore[3];	// second, third, fourth reward
	int m_iLuckyLineScore;	// dump CJewelBingoInfo constructor: 312
	int m_iLineScore;	// 240
	int m_iJewelScore;	// 45
	BYTE m_btJewelSet[3][24];	// dump unk_140B1FA30
};

extern CJewelBingoMng g_JewelBingoMng;

#endif
