//////////////////////////////////////////////////////////////////////
// MuRummyMng.h
#ifndef MURUMMYMNG_H
#define MURUMMYMNG_H

#include "MuRummyInfo.h"
#include "protocol.h"

#define MURUMMY_EVENT_TYPE					7	// event inventory open type of the rummy (C3:04 [4]) and its event banner
#define MURUMMY_DECK_ITEM					ITEMGET(14, 216)
#define MURUMMY_SPECIAL_CARD_ITEM			ITEMGET(14, 277)
#define MURUMMY_REWARD_ITEM_1				ITEMGET(14, 367)
#define MURUMMY_REWARD_ITEM_2				ITEMGET(14, 368)
#define MURUMMY_REWARD_ITEM_3				ITEMGET(14, 369)
#define MURUMMY_REWARD_ITEM_MAP				225	// ItemSerialCreateSend map number of the end reward (DSProtocol ItemSerialCreateRecv)
#define MURUMMY_SPECIAL_CARD_USE			3	// special cards (durability of 14,277) one special game uses

enum EN_MURUMMYCARD_STATE
{
	EN_MURUMMYCARD_STATE_NONE = 0,
	EN_MURUMMYCARD_STATE_SHOW = 1,
	EN_MURUMMYCARD_STATE_DISCARD = 2,
	EN_MURUMMYCARD_STATE_MATCH_DIS = 3,
};

enum EN_MURUMMYCARD_SP_TYPE	// special card color
{
	EN_MURUMMYCARD_SP_TYPE_NUMBER = 4,		// joker number 1..9
	EN_MURUMMYCARD_SP_TYPE_FUNCTION = 5,	// 1 multiply x2, 2 ignore color
};

// special card item of the event inventory a special game uses (dump 140536D50 out records, 24 bytes)
struct _tagMuRummySpecialCardItem
{
	_tagMuRummySpecialCardItem()
	{
		this->bIsUsed = false;
		this->bIsDeleted = false;
		this->nItemPos = 0xFF;
		this->dwItemSerial = 0;
		this->fDurability = 0;
		this->nDeltaDurability = 0;
	}

	bool bIsUsed;
	bool bIsDeleted;
	int nItemPos;
	UINT64 dwItemSerial;
	float fDurability;
	int nDeltaDurability;
};

#pragma pack(push, 1)
struct _tagMuRummyCardInfo
{
	_tagMuRummyCardInfo()
	{
		this->btColor = -1;
		this->btNumber = -1;
		this->btSlotNum = -1;
	}

	BYTE btColor;
	BYTE btNumber;
	BYTE btSlotNum;
};

struct _tagPMSG_REQ_MURUMMY_EVENT_OPEN	// C3:04 (CGReqEventInvenOpen 140610CA0)
{
	PBMSG_HEAD2 h;
	BYTE btEventType;	// 7 rummy
};

struct _tagPMSG_ANS_MURUMMY_EVENT_OPEN	// C3:04, 11 bytes (dump 140531EB0)
{
	_tagPMSG_ANS_MURUMMY_EVENT_OPEN()
	{
		this->btResult = -1;
		this->btEventType = 0;
		this->btEventTime1 = 0;
		this->btEventTime2 = 0;
		this->btEventTime3 = 0;
		this->btEventTime4 = 0;
		this->btAvailableSpecialGame = 0;
	}

	PBMSG_HEAD2 h;
	BYTE btResult;
	BYTE btEventType;
	BYTE btEventTime1;
	BYTE btEventTime2;
	BYTE btEventTime3;
	BYTE btEventTime4;
	BYTE btAvailableSpecialGame;
};

struct _tagPMSG_REQ_MURUMMY_INFO	// C3:30
{
	PBMSG_HEAD2 h;
	BYTE btGameType;	// EN_MURUMMY_GAME_TYPE
};

struct _tagPMSG_ANS_MURUMMY_INFO	// C3:42, 38 bytes (dump 1405321C0)
{
	_tagPMSG_ANS_MURUMMY_INFO()
	{
		this->btTotScoreH = 0;
		this->btTotScoreL = 0;
		this->btCardDeckCnt = 0;
		this->btSpecialCardDeckCnt = 0;
		this->btGameType = 0;
		this->btStartFlag = 0;
		memset(this->btEnableSlot, 0x00, sizeof(this->btEnableSlot));
	}

	PBMSG_HEAD2 h;
	BYTE btTotScoreH;
	BYTE btTotScoreL;
	BYTE btCardDeckCnt;
	BYTE btSpecialCardDeckCnt;
	BYTE btGameType;
	BYTE btStartFlag;	// continued game with revealed cards
	BYTE btEnableSlot[MAX_MURUMMY_SLOT_CARD + MAX_MURUMMY_SLOT_SPECIALCARD];	// the dump sends them all 0
	_tagMuRummyCardInfo stMuRummyCardInfo[MAX_MURUMMY_OUTCARD_INFO + MAX_MURUMMY_OUTSPECIALCARD_INFO];
};

struct _tagPMSG_REQ_REVEAL_CARD	// C3:15
{
	PBMSG_HEAD2 h;
};

struct _tagPMSG_ANS_REVEAL_CARD	// C3:38, 24 bytes (dump 140532E40)
{
	_tagPMSG_ANS_REVEAL_CARD()
	{
		this->btCardDeckCnt = 0;
		this->btSpecialCardDeckCnt = 0;
	}

	PBMSG_HEAD2 h;
	_tagMuRummyCardInfo stMuRummyCardInfo[MAX_MURUMMY_OUTCARD_INFO + MAX_MURUMMY_OUTSPECIALCARD_INFO];
	BYTE btCardDeckCnt;
	BYTE btSpecialCardDeckCnt;
};

struct _tagPMSG_REQ_CARD_MOVE
{
	PBMSG_HEAD2 h;
	BYTE sSlot;
	BYTE tSlot;
};

struct _tagPMSG_ANS_CARD_MOVE	// C3:33, 8 bytes (dump 1405335D0)
{
	PBMSG_HEAD2 h;
	BYTE sSlot;
	BYTE tSlot;
	BYTE btColor;
	BYTE btNumber;
};

struct _tagPMSG_REQ_CARD_REMOVE	// C3:28
{
	PBMSG_HEAD2 h;
	BYTE btSlot;
};

struct _tagPMSG_ANS_CARD_REMOVE	// C3:48, 5 bytes (dump 140533AF0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct _tagPMSG_REQ_CARD_MATCH	// C3:3B (3 slots), C3:2A (3 slots + special slot)
{
	PBMSG_HEAD2 h;
};

struct _tagPMSG_ANS_CARD_MATCH	// C3:11, 9 bytes (dump 140533EF0, 140537740)
{
	PBMSG_HEAD2 h;
	BYTE btScoreH;
	BYTE btScoreL;
	BYTE btTotScoreH;
	BYTE btTotScoreL;
	BYTE btResult;
};

struct _tagPMSG_REQ_MURUMMY_END	// C3:23
{
	PBMSG_HEAD2 h;
};

struct _tagPMSG_ANS_MURUMMY_END	// C3:32, 5 bytes (DSProtocol ItemSerialCreateRecv 225)
{
	PBMSG_HEAD2 h;
	BYTE btResult;
};

struct _tagPMSG_SEND_SLOTCARD_LIST	// C3:27, 22 bytes (dump 1405348F0)
{
	PBMSG_HEAD2 h;
	_tagMuRummyCardInfo stMuRummyCardInfo[MAX_MURUMMY_OUTCARD_INFO + MAX_MURUMMY_OUTSPECIALCARD_INFO];
};

struct _tagPMSG_SEND_MURUMMY_MSG	// C3:26, 7 bytes (dump 140534BF0)
{
	PBMSG_HEAD2 h;
	BYTE btNotiIndex;
	BYTE btValueH;
	BYTE btValueL;
};

// DataServer E8 (layouts of the S22 GS sends and the DataServer handlers 140020C10..140021280)

struct _tagMuRummyCardUpdateDS
{
	_tagMuRummyCardUpdateDS()
	{
		this->btSlotNum = -1;
		this->btSeq = -1;
		this->btStatus = -1;
	}

	BYTE btSlotNum;
	BYTE btSeq;
	BYTE btStatus;
};

struct _tagMuRummyCardInfoDS
{
	_tagMuRummyCardInfoDS()
	{
		this->btColor = -1;
		this->btNumber = -1;
		this->btSlotNum = -1;
		this->btSeq = -1;
		this->btStatus = -1;
	}

	BYTE btColor;
	BYTE btNumber;
	BYTE btSlotNum;
	BYTE btSeq;
	BYTE btStatus;
};

struct _tagPMSG_REQ_MURUMMY_SELECT_DS	// E8:00, 28 bytes (dump 140534C60)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
	WORD aIndex;
};

struct _tagPMSG_ANS_MURUMMY_SELECT_DS	// E8:00, 146 bytes (dump 140534D10, DataServer 140020C10)
{
	PBMSG_HEAD2 h;
	WORD aIndex;
	WORD wScore;
	BYTE btResult;
	BYTE btGameType;
	BYTE btSpecialCardCnt;
	_tagMuRummyCardInfoDS stMuRummyCardInfoDS[MAX_MURUMMY_CARD_INFO + MAX_MURUMMY_SPECIALCARD_INFO];
};

struct _tagPMSG_REQ_MURUMMY_INSERT_DS	// E8:01, 166 bytes (dump 1405351C0, DataServer 140020E40)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
	WORD aIndex;
	BYTE btGameType;
	BYTE btSpecialCardCnt;
	_tagMuRummyCardInfoDS stMuRummyCardInfoDS[MAX_MURUMMY_CARD_INFO + MAX_MURUMMY_SPECIALCARD_INFO];
	BYTE btPadding;	// dump size (WORD aligned)
};

struct _tagPMSG_REQ_MURUMMY_SCORE_UPDATE_DS	// E8:02, 44 bytes (dump 1405356D0, DataServer 140020F50)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
	WORD wScore;
	BYTE btGameType;
	BYTE btSpecialCardCnt;
	BYTE bt4SlotMatch;	// 4 card updates (special card) instead of 3
	_tagMuRummyCardUpdateDS stCardUpdateDS[4];
	BYTE btPadding;	// dump size (WORD aligned)
};

struct _tagPMSG_REQ_MURUMMY_UPDATE_DS	// E8:03, 29 bytes (dump 140535790)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
	BYTE btSlotNum;
	BYTE btStatus;
	BYTE btSequence;
};

struct _tagPMSG_REQ_MURUMMY_DELETE_DS	// E8:04, 26 bytes (dump 140535830)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
};

struct _tagPMSG_REQ_MURUMMY_SLOTUPDATE_DS	// E8:05, 29 bytes (dump 1405358B0)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
	_tagMuRummyCardUpdateDS stCardUpdateDS;
};

struct _tagPMSG_REQ_MURUMMY_INFO_UPDATE_DS	// E8:06, 112 bytes (dump 140535A30, DataServer 140021170)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
	WORD wScore;
	BYTE btGameType;
	BYTE btSpecialCardCnt;
	_tagMuRummyCardUpdateDS stMuRummyCardUpdateDS[MAX_MURUMMY_CARD_INFO + MAX_MURUMMY_SPECIALCARD_INFO];
	BYTE btPadding;	// dump size (WORD aligned)
};

struct _tagPMSG_REQ_MURUMMY_LOG_INSERT_DS	// E8:07, 28 bytes (dump 1405369B0)
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	char Name[11];
	WORD wScore;
};
#pragma pack(pop)

#pragma once
class CMuRummyMng
{
public:
	CMuRummyMng();
	virtual ~CMuRummyMng();

	bool IsMuRummyEventOn() { return this->m_bMuRummyEventOn; }

	void LoadPreFixData(char *lpszFileName);

	int GetRewardScore1() { return this->m_iRewardScore1; }
	int GetRewardScore2() { return this->m_iRewardScore2; }

	void SetCardDeck(CMuRummyInfo *pMuRummyInfo);
	void SetSpecialCardDeck(CMuRummyInfo *pMuRummyInfo);
	void GetSelectSpecialCardType(int nNumeric, int &nType, int &nSubType);
	void CardShuffle(CMuRummyCardInfo *pCCardInfo);
	bool SetPlayCardInfo(CMuRummyInfo *pMuRummyInfo, _tagMuRummyCardInfo *pOutCardInfo);
	bool FillEmptySlotCard(CMuRummyInfo *pMuRummyInfo, _tagMuRummyCardInfo *pOutCardInfo, OBJECTSTRUCT *lpObj);
	BYTE GetTempCardShowSlot(BYTE *pSlotCardIndex);
	BYTE GetTempCardShowSlotWithSpecialSlot(BYTE *pSlotCardIndex, BYTE *pSpecialSlotCardIndex);
	BYTE CardSlotMove(CMuRummyInfo *pCMuRummyInfo, int sSlot, int tSlot, CMuRummyCardInfo *pCOutCardInfo, OBJECTSTRUCT *lpObj);
	BYTE SpecialCardSlotMove(CMuRummyInfo *pCMuRummyInfo, int sSlot, int tSlot, CMuRummyCardInfo *pCOutCardInfo, OBJECTSTRUCT *lpObj);
	BYTE CardSlotReMove(CMuRummyInfo *pCMuRummyInfo, int sSlot);
	BYTE SpecialCardSlotReMove(CMuRummyInfo *pCMuRummyInfo, int sSlot);
	BYTE CardMatchCheck(CMuRummyInfo *pCMuRummyInfo, int *iOutScore, _tagMuRummyCardUpdateDS *pOutCardUpdateDS, OBJECTSTRUCT *lpObj);
	BYTE CardMatchCheck4Slot(CMuRummyInfo *pCMuRummyInfo, int *iOutScore, _tagMuRummyCardUpdateDS *pOutCardUpdateDS, OBJECTSTRUCT *lpObj);
	void CardMatchWithSpecialNumberCard(CMuRummyCardInfo *pCCardInfo, CMuRummyCardInfo *pCSpecialCardInfo, int *iOutScore, bool *bCardUseInfo);
	void CardSortMultiAscending(CMuRummyCardInfo *pCCardInfo, int nChkSlotCnt);
	int IsCardSameColor(CMuRummyCardInfo *pCCardInfo);
	int IsCardSameColorWithSpecialCard(CMuRummyCardInfo *pCCardInfo);
	int IsCardNumber(CMuRummyCardInfo *pCCardInfo);
	int IsCardNumberMultiSlot(CMuRummyCardInfo *pCCardInfo, int nChkSlotCnt);
	BYTE GetColorName(int iColorNum);
	const char * GetTypeName(int nTypeName, int nTypeNum);
	int CheckAvailableSpecialCard(OBJECTSTRUCT *lpObj);
	bool GetSpecialRummyItemUseCnt(OBJECTSTRUCT *lpObj, int nOutCardItemInfoCnt, int *nUseCnt, _tagMuRummySpecialCardItem *pUseSpecialCardItemInfo, int *nErrorRet);

	void CGReqMuRummyEventOpen(_tagPMSG_REQ_MURUMMY_EVENT_OPEN *lpMsg, int aIndex);
	void CGReqMuRummyStart(_tagPMSG_REQ_MURUMMY_INFO *lpMsg, int aIndex);
	void CGReqCardReveal(_tagPMSG_REQ_REVEAL_CARD *lpMsg, int aIndex);
	void CGReqCardMove(_tagPMSG_REQ_CARD_MOVE *lpMsg, int aIndex);
	void CGReqCardReMove(_tagPMSG_REQ_CARD_REMOVE *lpMsg, int aIndex);
	void CGReqCardMatch(_tagPMSG_REQ_CARD_MATCH *lpMsg, int aIndex);
	void CGReqCardMatch4Slot(int aIndex);	// C3 event inventory 2A, dump 140537740
	void CGReqMuRummyEnd(_tagPMSG_REQ_MURUMMY_END *lpMsg, int aIndex);

	void GCSendCardList(int aIndex);
	void GCSendMsg(int aIndex, BYTE btNotiIndex, int iValue);

	void GDReqCardInfo(OBJECTSTRUCT *lpObj);
	void GDAnsCardInfo(_tagPMSG_ANS_MURUMMY_SELECT_DS *lpMsg);
	void GDReqCardInfoInsert(OBJECTSTRUCT *lpObj);
	void GDReqScoreUpdate(OBJECTSTRUCT *lpObj, WORD wScore, _tagMuRummyCardUpdateDS *pCardUpdateDS, BYTE btGameType, BYTE btSpecialCardCnt, BYTE bt4SlotMatch);
	void GDReqCardInfoUpdate(OBJECTSTRUCT *lpObj, CMuRummyCardInfo *pCCardInfo, int iSeq);
	void GDReqScoreDelete(OBJECTSTRUCT *lpObj);
	void GDReqSlotInfoUpdate(OBJECTSTRUCT *lpObj, BYTE btSeq, BYTE btSlotNum, BYTE btStatus);
	void GDReqMuRummyInfoUpdate(OBJECTSTRUCT *lpObj);
	void GDReqMuRummyDBLog(OBJECTSTRUCT *lpObj, int iScore);

	void Slot3Log(OBJECTSTRUCT *lpObj, int iLogType);
	void Slot5Log(OBJECTSTRUCT *lpObj, int iLogType);

private:
	int m_iRewardScore1;	// RewardScore_Second
	int m_iRewardScore2;	// RewardScore_Third
	bool m_bMuRummyEventOn;
	bool m_bMuRummyEventDBLog;
};

extern CMuRummyMng g_CMuRummyMng;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

