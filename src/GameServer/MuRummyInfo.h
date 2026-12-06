//////////////////////////////////////////////////////////////////////
// MuRummyInfo.h

#include "MuRummyCardInfo.h"

#pragma once

#define MAX_MURUMMY_CARD_INFO				24	// deck cards (3 colors x 8 numbers)
#define MAX_MURUMMY_SLOT_CARD				8	// slots 0..4 show, 5..7 combine
#define MAX_MURUMMY_OUTCARD_INFO			5	// show slots
#define MAX_MURUMMY_SPECIALCARD_INFO		3	// special cards of a special game
#define MAX_MURUMMY_SLOT_SPECIALCARD		2	// special slots 8 (show) and 9 (combine)
#define MAX_MURUMMY_OUTSPECIALCARD_INFO		1	// special show slots

enum EN_MURUMMY_GAME_TYPE	// client start type, DataServer mGameType
{
	EN_MURUMMY_GAME_NORMAL = 0,
	EN_MURUMMY_GAME_SPECIAL = 1,
	EN_MURUMMY_GAME_X3 = 2,
	EN_MURUMMY_GAME_SPECIAL_X3 = 3,
};

// dump CMuRummyInfo (696 bytes): +8 score, +12 deck count, +16 play card, +17 info load, +18 wait reward, +19 special game,
// +20 special card count, +24 used special cards, +29 X3 game, +32 cards[24], +608 slot index[8], +616 special cards[3],
// +688 special slot index[2]
class CMuRummyInfo
{
public:
	CMuRummyInfo();
	virtual ~CMuRummyInfo();

	void Init();
	void Clear();	// dump 140531710

	CMuRummyCardInfo * GetCardInfo() { return this->m_CCardInfo; }					// dump 1402BAD00
	BYTE * GetSlotIndexInfo() { return this->m_btSlotCardIndex; }					// dump 1405319A0
	CMuRummyCardInfo * GetSpecialCardInfo() { return this->m_CSpecialCardInfo; }	// dump 140531990
	BYTE * GetSpecialSlotIndexInfo() { return this->m_btSpecialSlotCardIndex; }		// dump 1405319B0

	void SetScore(int iScore) { this->m_iScore = iScore; }
	void SetCardDeckCnt(int iCardDeckCnt) { this->m_iCardDeckCnt = iCardDeckCnt; }
	void SetSpecialCardCnt(int iSpecialCardCnt) { this->m_iSpecialCardCnt = iSpecialCardCnt; }
	void SetSpecialCardUseCnt(int iSpecialCardUseCnt) { this->m_iSpecialCardUseCnt = iSpecialCardUseCnt; }
	void SetGetPlayCard(bool bPlayCard) { this->m_bPlayCard = bPlayCard; }
	void SetMuRummyInfoLoad(bool bMuRummyInfoLoad) { this->m_bMuRummyInfoLoad = bMuRummyInfoLoad; }
	void SetWaitReward(bool bWaitReward) { this->m_bWaitReward = bWaitReward; }
	void SetSpecialGame(bool bGame) { this->m_bSpecialGame = bGame; }
	void SetX3Game(bool bGame) { this->m_bX3Game = bGame; }
	int GetScore() { return this->m_iScore; }
	int GetCardDeckCnt() { return this->m_iCardDeckCnt; }
	int GetSpecialCardCnt() { return this->m_iSpecialCardCnt; }
	int GetSpecialCardUseCnt() { return this->m_iSpecialCardUseCnt; }
	bool IsGetPlayCard() { return this->m_bPlayCard; }
	bool IsMuRummyInfoLoad() { return this->m_bMuRummyInfoLoad; }
	bool IsWaitReward() { return this->m_bWaitReward; }
	bool IsSpecialGame() { return this->m_bSpecialGame; }
	bool IsX3Game() { return this->m_bX3Game; }

	// game type sent to the client and the DataServer: X3 ? 2 + special : special
	BYTE GetGameType() { return (this->m_bX3Game == true ? EN_MURUMMY_GAME_X3 : EN_MURUMMY_GAME_NORMAL) + (this->m_bSpecialGame == true ? 1 : 0); }

private:
	int							m_iScore;
	int							m_iCardDeckCnt;
	bool						m_bPlayCard;
	bool						m_bMuRummyInfoLoad;
	bool						m_bWaitReward;
	bool						m_bSpecialGame;
	int							m_iSpecialCardCnt;
	int							m_iSpecialCardUseCnt;
	bool						m_bX3Game;
	CMuRummyCardInfo			m_CCardInfo[MAX_MURUMMY_CARD_INFO];
	BYTE						m_btSlotCardIndex[MAX_MURUMMY_SLOT_CARD];
	CMuRummyCardInfo			m_CSpecialCardInfo[MAX_MURUMMY_SPECIALCARD_INFO];
	BYTE						m_btSpecialSlotCardIndex[MAX_MURUMMY_SLOT_SPECIALCARD];
};



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

