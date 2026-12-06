//////////////////////////////////////////////////////////////////////
// MuRummyMng.cpp
#include "stdafx.h"
#include "MuRummyMng.h"
#include "LargeRand.h"
#include "GameMain.h"
#include "user.h"
#include "winutil.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "IniReader.h"
#include "configread.h"
#include "AnniversaryEvent.h"
#include "PeriodItemEx.h"

static_assert(sizeof(_tagPMSG_ANS_MURUMMY_EVENT_OPEN) == 11, "C3:04 rummy open answer is 11 bytes");
static_assert(sizeof(_tagPMSG_ANS_MURUMMY_INFO) == 38, "C3:42 rummy start answer is 38 bytes");
static_assert(sizeof(_tagPMSG_ANS_REVEAL_CARD) == 24, "C3:38 rummy reveal answer is 24 bytes");
static_assert(sizeof(_tagPMSG_SEND_SLOTCARD_LIST) == 22, "C3:27 rummy card list is 22 bytes");
static_assert(sizeof(_tagPMSG_ANS_CARD_MATCH) == 9, "C3:11 rummy match answer is 9 bytes");
static_assert(sizeof(_tagPMSG_ANS_MURUMMY_SELECT_DS) == 146, "E8:00 answer is 146 bytes");
static_assert(sizeof(_tagPMSG_REQ_MURUMMY_INSERT_DS) == 166, "E8:01 is 166 bytes");
static_assert(sizeof(_tagPMSG_REQ_MURUMMY_SCORE_UPDATE_DS) == 44, "E8:02 is 44 bytes");
static_assert(sizeof(_tagPMSG_REQ_MURUMMY_UPDATE_DS) == 29, "E8:03 is 29 bytes");
static_assert(sizeof(_tagPMSG_REQ_MURUMMY_SLOTUPDATE_DS) == 29, "E8:05 is 29 bytes");
static_assert(sizeof(_tagPMSG_REQ_MURUMMY_INFO_UPDATE_DS) == 112, "E8:06 is 112 bytes");
static_assert(sizeof(_tagPMSG_REQ_MURUMMY_LOG_INSERT_DS) == 28, "E8:07 is 28 bytes");

CMuRummyMng g_CMuRummyMng;

CMuRummyMng::CMuRummyMng()
{
	this->m_iRewardScore1 = 0;
	this->m_iRewardScore2 = 0;
	this->m_bMuRummyEventOn = false;
	this->m_bMuRummyEventDBLog = false;
}

CMuRummyMng::~CMuRummyMng()
{
}

// dump 140531A90
void CMuRummyMng::LoadPreFixData(char *lpszFileName)
{
	CIniReader ReadMuRummy(lpszFileName);

	this->m_bMuRummyEventOn = ReadMuRummy.ReadInt("MuRummy", "Enable", 0) != 0;
	this->m_bMuRummyEventDBLog = ReadMuRummy.ReadInt("MuRummy", "SaveLogInDatabase", 0) != 0;
	this->m_iRewardScore1 = ReadMuRummy.ReadInt("MuRummy", "RewardScore_Second", 0);
	this->m_iRewardScore2 = ReadMuRummy.ReadInt("MuRummy", "RewardScore_Third", 0);

	if ((this->m_iRewardScore1 <= 0 || this->m_iRewardScore2 <= 0) && this->IsMuRummyEventOn() == true)
	{
		g_Log.MsgBox("MuRummy Error - Check Score configuration (cannot be zero)");
	}
}

// dump 140531BA0
void CMuRummyMng::SetCardDeck(CMuRummyInfo * pMuRummyInfo)
{
	int nCardArr = 0;

	if (!pMuRummyInfo)
	{
		return;
	}

	CMuRummyCardInfo * pCCardInfo = pMuRummyInfo->GetCardInfo();

	for (int nCardColor = 0; nCardColor < 3; nCardColor++)
	{
		for (int nCardNum = 0; nCardNum < 8; nCardNum++)
		{
			if (nCardArr < 0 || nCardArr > 23)
			{
				return;
			}

			pCCardInfo[nCardArr].SetColor(nCardColor + 1);
			pCCardInfo[nCardArr].SetNumber(nCardNum + 1);
			pCCardInfo[nCardArr].SetState(0);
			pCCardInfo[nCardArr].SetSlotNum(0);

			nCardArr++;
		}
	}

	memset(pMuRummyInfo->GetSlotIndexInfo(), 0xFF, MAX_MURUMMY_SLOT_CARD);
	pMuRummyInfo->SetCardDeckCnt(MAX_MURUMMY_CARD_INFO);
}

// dump 140536A60: GetSpecialCardCnt() different special cards out of the 11 kinds (9 jokers 1..9, x2, ignore color)
void CMuRummyMng::SetSpecialCardDeck(CMuRummyInfo *pMuRummyInfo)
{
	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s, %d]", __FILE__, __LINE__);
		return;
	}

	bool bSelected[11] = { false };
	int nType = 0;
	int nNumber = 0;
	CMuRummyCardInfo * pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();

	for (int i = 0; i < pMuRummyInfo->GetSpecialCardCnt() && i < MAX_MURUMMY_SPECIALCARD_INFO; i++)
	{
		int nNumeric = -1;

		for (int nTry = 0; nTry <= 50; nTry++)
		{
			int nRand = GetLargeRand() % 11;

			if (bSelected[nRand] == false)
			{
				bSelected[nRand] = true;
				nNumeric = nRand;
				break;
			}
		}

		if (nNumeric == -1)
		{
			for (int j = 0; j < 11; j++)
			{
				if (bSelected[j] == false)
				{
					bSelected[j] = true;
					nNumeric = j;
					break;
				}
			}
		}

		this->GetSelectSpecialCardType(nNumeric, nType, nNumber);
		pCSpecialCardInfo[i].SetColor(nType);
		pCSpecialCardInfo[i].SetNumber(nNumber);
		pCSpecialCardInfo[i].SetState(EN_MURUMMYCARD_STATE_NONE);
		pCSpecialCardInfo[i].SetSlotNum(0);
	}

	memset(pMuRummyInfo->GetSpecialSlotIndexInfo(), 0xFF, MAX_MURUMMY_SLOT_SPECIALCARD);
}

// dump 140536C30
void CMuRummyMng::GetSelectSpecialCardType(int nNumeric, int &nType, int &nSubType)
{
	nType = nNumeric / 9;
	nSubType = nNumeric % 9;

	if (nType == 0)
	{
		nType = EN_MURUMMYCARD_SP_TYPE_NUMBER;
		nSubType++;
	}

	else if (nType == 1)
	{
		if (nSubType == 0)
		{
			nType = EN_MURUMMYCARD_SP_TYPE_FUNCTION;
			nSubType = 1;
		}

		else if (nSubType == 1)
		{
			nType = EN_MURUMMYCARD_SP_TYPE_FUNCTION;
			nSubType = 2;
		}
	}
}

// dump 140531C50
void CMuRummyMng::CardShuffle(CMuRummyCardInfo *pCCardInfo)
{
	CMuRummyCardInfo CardInfoTmp;

	for (int nCnt = 0; nCnt < MAX_MURUMMY_CARD_INFO; nCnt++)
	{
		int iIndex = nCnt + GetLargeRand() % (MAX_MURUMMY_CARD_INFO - nCnt);

		if (iIndex < 0 || iIndex > 23)
		{
			return;
		}

		CardInfoTmp.m_iColor = pCCardInfo[nCnt].m_iColor;
		CardInfoTmp.m_iNumber = pCCardInfo[nCnt].m_iNumber;
		CardInfoTmp.m_iState = pCCardInfo[nCnt].m_iState;
		CardInfoTmp.m_iSlotNum = pCCardInfo[nCnt].m_iSlotNum;

		pCCardInfo[nCnt].m_iColor = pCCardInfo[iIndex].m_iColor;
		pCCardInfo[nCnt].m_iNumber = pCCardInfo[iIndex].m_iNumber;
		pCCardInfo[nCnt].m_iState = pCCardInfo[iIndex].m_iState;
		pCCardInfo[nCnt].m_iSlotNum = pCCardInfo[iIndex].m_iSlotNum;

		pCCardInfo[iIndex].m_iColor = CardInfoTmp.m_iColor;
		pCCardInfo[iIndex].m_iNumber = CardInfoTmp.m_iNumber;
		pCCardInfo[iIndex].m_iState = CardInfoTmp.m_iState;
		pCCardInfo[iIndex].m_iSlotNum = CardInfoTmp.m_iSlotNum;
	}
}

// dump 140531CF0: shown cards of the 8 slots, then the special cards of the 2 special slots
bool CMuRummyMng::SetPlayCardInfo(CMuRummyInfo *pMuRummyInfo, _tagMuRummyCardInfo *pOutCardInfo)
{
	int nCardCnt = 0;

	if (!pMuRummyInfo)
	{
		return false;
	}

	CMuRummyCardInfo *pCCardInfo = pMuRummyInfo->GetCardInfo();
	BYTE* pSlotIndexInfo = pMuRummyInfo->GetSlotIndexInfo();
	CMuRummyCardInfo *pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();
	BYTE* pSpecialSlotIndexInfo = pMuRummyInfo->GetSpecialSlotIndexInfo();

	for (int nCnt = 0; nCnt < MAX_MURUMMY_SLOT_CARD; nCnt++)
	{
		int nCardArr = pSlotIndexInfo[nCnt];

		if (nCardArr >= 0 && nCardArr <= 23 && pCCardInfo[nCardArr].GetState() == EN_MURUMMYCARD_STATE_SHOW)
		{
			if (nCardCnt > 4)
			{
				return false;
			}

			pOutCardInfo[nCardCnt].btColor = pCCardInfo[nCardArr].GetColor();
			pOutCardInfo[nCardCnt].btNumber = pCCardInfo[nCardArr].GetNumber();
			pOutCardInfo[nCardCnt].btSlotNum = pCCardInfo[nCardArr].GetSlotNum();
			nCardCnt++;
		}
	}

	if (pMuRummyInfo->IsSpecialGame() == true)
	{
		for (int nCnt = 0; nCnt < MAX_MURUMMY_SLOT_SPECIALCARD; nCnt++)
		{
			int nCardArr = pSpecialSlotIndexInfo[nCnt];

			if (nCardArr <= pMuRummyInfo->GetSpecialCardCnt() - 1 && pCSpecialCardInfo[nCardArr].GetState() == EN_MURUMMYCARD_STATE_SHOW)
			{
				if (nCardCnt > 5)
				{
					return false;
				}

				pOutCardInfo[nCardCnt].btColor = pCSpecialCardInfo[nCardArr].GetColor();
				pOutCardInfo[nCardCnt].btNumber = pCSpecialCardInfo[nCardArr].GetNumber();
				pOutCardInfo[nCardCnt].btSlotNum = pCSpecialCardInfo[nCardArr].GetSlotNum();
				nCardCnt++;
			}
		}
	}

	return true;
}

// dump 1405387E0 gCheckAvailableSpecialCard: 1 a special card item 14,277 (durability >= 1) in the event inventory
int CMuRummyMng::CheckAvailableSpecialCard(OBJECTSTRUCT *lpObj)
{
	if (!lpObj)
	{
		g_Log.Add("[][] Error - gCheckAvailableSpecialCard: lpObj is null.");
		return -1;
	}

	if (!lpObj->pEventInventory)
	{
		g_Log.Add("[%s][%s] Error - gCheckAvailableSpecialCard: pEventInventory is null.", lpObj->AccountID, lpObj->Name);
		return -2;
	}

	for (int i = 0; i < EVENT_INVENTORY_SIZE; i++)
	{
		if (lpObj->pEventInventory[i].IsItem() == TRUE && lpObj->pEventInventory[i].m_Type == MURUMMY_SPECIAL_CARD_ITEM && lpObj->pEventInventory[i].m_Durability >= 1.0f)
		{
			return 1;
		}
	}

	return 0;
}

// dump 140536D50: special card items (durability = cards) of the event inventory that give the 3 cards of a special game
bool CMuRummyMng::GetSpecialRummyItemUseCnt(OBJECTSTRUCT *lpObj, int nOutCardItemInfoCnt, int *nUseCnt, _tagMuRummySpecialCardItem *pUseSpecialCardItemInfo, int *nErrorRet)
{
	*nUseCnt = 0;
	*nErrorRet = 0;

	if (!lpObj)
	{
		g_Log.Add("[MuRummy][Error] GetSpecialRummyItemUseCnt, Invalid user ptr.");
		*nErrorRet = -1;
		return false;
	}

	if (!pUseSpecialCardItemInfo)
	{
		g_Log.Add("[%s][%s][MuRummy][Error] GetSpecialRummyItemUseCnt, Invalid out data ptr(special item Info).", lpObj->AccountID, lpObj->Name);
		*nErrorRet = -2;
		return false;
	}

	if (!lpObj->pEventInventory)
	{
		g_Log.Add("[%s][%s][MuRummy][Error] GetSpecialRummyItemUseCnt, Invalid user event inventory.", lpObj->AccountID, lpObj->Name);
		*nErrorRet = -3;
		return false;
	}

	int nTempIndex = 0;

	for (int i = 0; i < EVENT_INVENTORY_SIZE; i++)
	{
		if (lpObj->pEventInventory[i].IsItem() == TRUE && lpObj->pEventInventory[i].m_Type == MURUMMY_SPECIAL_CARD_ITEM && lpObj->pEventInventory[i].m_Durability >= 1.0f)
		{
			pUseSpecialCardItemInfo[nTempIndex].fDurability = lpObj->pEventInventory[i].m_Durability;
			pUseSpecialCardItemInfo[nTempIndex].bIsUsed = true;
			pUseSpecialCardItemInfo[nTempIndex].dwItemSerial = lpObj->pEventInventory[i].m_Number;
			pUseSpecialCardItemInfo[nTempIndex].nItemPos = i;
			nTempIndex++;

			int nTempAccumulator = 0;

			for (int j = 0; j < nTempIndex; j++)
			{
				nTempAccumulator = (int)(nTempAccumulator + pUseSpecialCardItemInfo[j].fDurability);
			}

			if (nTempAccumulator >= MURUMMY_SPECIAL_CARD_USE)
			{
				break;
			}

			if (nTempIndex >= nOutCardItemInfoCnt)
			{
				g_Log.Add("[%s][%s][MuRummy][Error] GetSpecialRummyItemUseCnt, Unexpected error.(%s, %d)", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
				*nErrorRet = -4;
				return false;
			}
		}
	}

	if (nTempIndex == 0)
	{
		*nErrorRet = -5;
		return false;
	}

	int nAccumulatorChecker = 0;

	for (int i = 0; i < nTempIndex; i++)
	{
		float fSum = nAccumulatorChecker + pUseSpecialCardItemInfo[i].fDurability;

		if (fSum >= MURUMMY_SPECIAL_CARD_USE)
		{
			*nUseCnt = MURUMMY_SPECIAL_CARD_USE;

			if (fSum == MURUMMY_SPECIAL_CARD_USE)
			{
				pUseSpecialCardItemInfo[i].bIsDeleted = true;
			}

			else
			{
				pUseSpecialCardItemInfo[i].bIsDeleted = false;
				pUseSpecialCardItemInfo[i].nDeltaDurability = MURUMMY_SPECIAL_CARD_USE - nAccumulatorChecker;
			}
		}

		else
		{
			nAccumulatorChecker = (int)fSum;
			pUseSpecialCardItemInfo[i].bIsDeleted = true;
			*nUseCnt = nAccumulatorChecker;
		}
	}

	return true;
}

// dump 140531EB0
void CMuRummyMng::CGReqMuRummyEventOpen(_tagPMSG_REQ_MURUMMY_EVENT_OPEN *lpMsg, int aIndex)
{
	_tagPMSG_ANS_MURUMMY_EVENT_OPEN pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_OPEN, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseCount != -1)
	{
		return;
	}

	if (lpObj->m_IfState.use == 1 && (
		lpObj->m_IfState.type == 3 ||
		lpObj->m_IfState.type == 6 ||
		lpObj->m_IfState.type == 7 ||
		lpObj->m_IfState.type == 12 ||
		lpObj->m_IfState.type == 20 ||
		lpObj->m_IfState.type == 22 ||
		lpObj->m_IfState.type == 23 ||
		lpObj->m_IfState.type == 24 ||
		lpObj->m_IfState.type == 25))
	{
		g_Log.Add("[MuRummy][Error] [%s][%s] : not event time", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true || lpObj->ChaosLock == TRUE)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,556));
		g_Log.Add("[MuRummy][Error] [%s][%s] : Open Event Inventory while PShop is opened", lpObj->AccountID, lpObj->Name);
		return;
	}

	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]",
			lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (pMuRummyInfo->IsWaitReward() == true)
	{
		g_Log.Add("[MuRummy][DebugLog][%s][%s] Waiting Item Reward(Req Open)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,561), aIndex, 1);
		return;
	}

	if (this->IsMuRummyEventOn() == false)
	{
		return;
	}

	time_t tmEndTime;
	DWORD dw32EndTime;
	SystemTimeToUnixTime(&g_ConfigRead.data.common.EventEndDate, &tmEndTime);
	dw32EndTime = (DWORD)g_PeriodItemEx.GetLeftDate(tmEndTime);	// dump 140532072: the seconds left, not the end date

	pMsg.btEventType = MURUMMY_EVENT_TYPE;
	pMsg.btEventTime1 = SET_NUMBERH(SET_NUMBERHW(dw32EndTime));
	pMsg.btEventTime2 = SET_NUMBERL(SET_NUMBERHW(dw32EndTime));
	pMsg.btEventTime3 = SET_NUMBERH(SET_NUMBERLW(dw32EndTime));
	pMsg.btEventTime4 = SET_NUMBERL(SET_NUMBERLW(dw32EndTime));

	if (pMuRummyInfo->IsGetPlayCard() == true)
	{
		pMsg.btResult = 2;
		pMsg.btAvailableSpecialGame = pMuRummyInfo->IsSpecialGame() == true;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		this->CGReqMuRummyStart(NULL, aIndex);
		g_Log.Add("[MuRummy] [%s][%s] : Mini Game Open", lpObj->AccountID, lpObj->Name);
		return;
	}

	pMsg.btResult = 1;
	int iRet = this->CheckAvailableSpecialCard(lpObj);

	if (iRet == 1)
	{
		pMsg.btAvailableSpecialGame = TRUE;
	}

	else if (iRet != 0)
	{
		g_Log.Add("[MuRummy][Error] Special rummy card checking error. [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	g_Log.Add("[MuRummy] [%s][%s] : Mini Game Open", lpObj->AccountID, lpObj->Name);
}

// dump 1405321C0: lpMsg->btGameType 0 normal, 1 special (14,277 cards), 2 X3 (3 decks 14,216, 3 rewards), 3 special X3
void CMuRummyMng::CGReqMuRummyStart(_tagPMSG_REQ_MURUMMY_INFO *lpMsg, int aIndex)
{
	_tagPMSG_ANS_MURUMMY_INFO pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_START, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1)
	{
		return;
	}

	CMuRummyInfo *pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (!pMuRummyInfo->IsMuRummyInfoLoad())
	{
		g_Log.Add("[MuRummy][Error] IsMuRummyInfoLoad fail [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	_tagMuRummyCardInfo stCardInfo[MAX_MURUMMY_OUTCARD_INFO + MAX_MURUMMY_OUTSPECIALCARD_INFO];
	bool bNewGame = false;

	if (pMuRummyInfo->IsGetPlayCard() == true)
	{
		if (this->SetPlayCardInfo(pMuRummyInfo, stCardInfo) == true)
		{
			pMsg.btStartFlag = pMuRummyInfo->GetCardDeckCnt() != MAX_MURUMMY_CARD_INFO;

			const char * szTag = pMuRummyInfo->IsX3Game() == true ?
				(pMuRummyInfo->IsSpecialGame() == true ? "[SpecialGame][X3]" : "[X3]") :
				(pMuRummyInfo->IsSpecialGame() == true ? "[SpecialGame]" : "");

			g_Log.Add("[%s][%s][Mu Rummy]%s Event Open", lpObj->AccountID, lpObj->Name, szTag);

			if (pMuRummyInfo->IsSpecialGame() == true)
			{
				g_Log.Add("[%s][%s][Mu Rummy]%s Event Card Cnt(%d) (%d/%d)", lpObj->AccountID, lpObj->Name, szTag,
					pMuRummyInfo->GetCardDeckCnt(), pMuRummyInfo->GetSpecialCardUseCnt(), pMuRummyInfo->GetSpecialCardCnt());
			}

			else
			{
				g_Log.Add("[%s][%s][Mu Rummy]%s Event Card Cnt(%d)", lpObj->AccountID, lpObj->Name, szTag, pMuRummyInfo->GetCardDeckCnt());
			}

			g_Log.Add("[%s][%s][Mu Rummy]%s Event Point(%d)", lpObj->AccountID, lpObj->Name, szTag, pMuRummyInfo->GetScore());

			this->Slot5Log(lpObj, 1);
			this->Slot3Log(lpObj, 1);
			memcpy(pMsg.stMuRummyCardInfo, stCardInfo, sizeof(stCardInfo));
		}

		else
		{
			g_Log.Add("[MuRummy][Error] SetPlayCardInfo fail [%s][%s]", lpObj->AccountID, lpObj->Name);
		}
	}

	else
	{
		if (!lpMsg)
		{
			g_Log.Add("[%s][%s][MuRummy][Error] Not Rummy playing user and client msg is Null.(RummyGameState:%d)", lpObj->AccountID, lpObj->Name, pMuRummyInfo->IsGetPlayCard());
			return;
		}

		BYTE btGameType = lpMsg->btGameType;

		if (btGameType > EN_MURUMMY_GAME_SPECIAL_X3)
		{
			g_Log.Add("[%s][%s][MuRummy][Error] Event GameType is invalid.(GameType:%d)", lpObj->AccountID, lpObj->Name, btGameType);
			return;
		}

		bool bSpecial = btGameType == EN_MURUMMY_GAME_SPECIAL || btGameType == EN_MURUMMY_GAME_SPECIAL_X3;
		bool bX3 = btGameType == EN_MURUMMY_GAME_X3 || btGameType == EN_MURUMMY_GAME_SPECIAL_X3;
		const char * szTag = bX3 == true ? (bSpecial == true ? "[SpecialGame][X3]" : "[X3]") : (bSpecial == true ? "[SpecialGame]" : "");
		int iDeckPos[3] = { -1, -1, -1 };
		UINT64 iDeckSerial[3] = { 0, 0, 0 };
		int nDeckCnt = bX3 == true ? 3 : 1;
		int nFound = 0;

		for (int x = 0; x < EVENT_INVENTORY_SIZE && nFound < nDeckCnt; x++)
		{
			if (lpObj->pEventInventory[x].IsItem() == TRUE && lpObj->pEventInventory[x].m_Type == MURUMMY_DECK_ITEM)
			{
				iDeckPos[nFound] = x;
				iDeckSerial[nFound] = lpObj->pEventInventory[x].m_Number;
				nFound++;
			}
		}

		if (nFound < nDeckCnt)
		{
			g_Log.Add("[%s][%s][Mu Rummy]%s Event Start Fail (0)", lpObj->AccountID, lpObj->Name, bX3 == true ? "[X3]" : "");
			this->GCSendMsg(aIndex, 0, 0);
			return;
		}

		int iCheckSpecial = 0;
		int nSpecialCardCnt = 0;
		int nErrorRet = 0;
		_tagMuRummySpecialCardItem stSpecialCardItem[3];

		if (bSpecial == true)
		{
			iCheckSpecial = this->CheckAvailableSpecialCard(lpObj);

			if (iCheckSpecial != 1)
			{
				g_Log.Add("[%s][%s][Mu Rummy]%s Event Start Fali, Not enough special card item. (1)", lpObj->AccountID, lpObj->Name, szTag);
				this->GCSendMsg(aIndex, 12, 0);
				return;
			}

			if (this->GetSpecialRummyItemUseCnt(lpObj, 3, &nSpecialCardCnt, stSpecialCardItem, &nErrorRet) == false && nErrorRet == -5)
			{
				g_Log.Add("[%s][%s][Mu Rummy]%s Event Start Fali, Not enough special card item. (2)", lpObj->AccountID, lpObj->Name, szTag);
				this->GCSendMsg(aIndex, 12, 0);
				return;
			}
		}

		for (int i = 0; i < nDeckCnt; i++)
		{
			g_AnniversaryEvent.AddProgress(aIndex, -1, ANNIVERSARY_OBJ_CARD_DECK, lpObj->pEventInventory[iDeckPos[i]].m_Type);	// dump 1405329CF
			gObjEventInventoryDeleteItem(aIndex, iDeckPos[i]);
			GSProtocol.GCEventInventoryItemDeleteSend(aIndex, iDeckPos[i], 1);
		}

		g_Log.Add("[%s][%s][Mu Rummy]%s Event Start", lpObj->AccountID, lpObj->Name, szTag);
		g_Log.Add("[%s][%s][Mu Rummy]%s Event Card register success (%I64d)", lpObj->AccountID, lpObj->Name, szTag, iDeckSerial[0]);

		for (int i = 0; i < 3; i++)
		{
			if (stSpecialCardItem[i].bIsUsed == false)
			{
				continue;
			}

			int nPos = stSpecialCardItem[i].nItemPos;

			if (stSpecialCardItem[i].bIsDeleted == true)
			{
				g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Special Card register success(%d) - Delete (%I64d) (InvPos:%d)",
					lpObj->AccountID, lpObj->Name, i, stSpecialCardItem[i].dwItemSerial, nPos);
				gObjEventInventoryDeleteItem(aIndex, nPos);
				GSProtocol.GCEventInventoryItemDeleteSend(aIndex, nPos, 1);
			}

			else
			{
				g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Special Card register success(%d) -  (%I64d) (InvPos:%d) (Dur: %f - %d)",
					lpObj->AccountID, lpObj->Name, i, stSpecialCardItem[i].dwItemSerial, nPos, stSpecialCardItem[i].fDurability, stSpecialCardItem[i].nDeltaDurability);
				lpObj->pEventInventory[nPos].m_Durability -= stSpecialCardItem[i].nDeltaDurability;
				GSProtocol.GCEventItemDurSend(aIndex, nPos, (BYTE)lpObj->pEventInventory[nPos].m_Durability);
			}
		}

		pMuRummyInfo->Clear();
		pMuRummyInfo->SetGetPlayCard(true);
		this->SetCardDeck(pMuRummyInfo);
		this->CardShuffle(pMuRummyInfo->GetCardInfo());

		if (bSpecial == true && iCheckSpecial == 1 && nSpecialCardCnt > 0)
		{
			pMuRummyInfo->SetSpecialGame(true);
			pMuRummyInfo->SetSpecialCardCnt(nSpecialCardCnt);
			pMuRummyInfo->SetSpecialCardUseCnt(0);
			this->SetSpecialCardDeck(pMuRummyInfo);
		}

		else
		{
			pMuRummyInfo->SetSpecialGame(false);
			pMuRummyInfo->SetSpecialCardCnt(0);
			pMuRummyInfo->SetSpecialCardUseCnt(0);
		}

		pMuRummyInfo->SetX3Game(bX3);
		this->GDReqCardInfoInsert(lpObj);
		this->SetPlayCardInfo(pMuRummyInfo, stCardInfo);
		memcpy(pMsg.stMuRummyCardInfo, stCardInfo, sizeof(stCardInfo));
		pMsg.btStartFlag = 0;
		bNewGame = true;
	}

	pMsg.btTotScoreH = HIBYTE(pMuRummyInfo->GetScore());
	pMsg.btTotScoreL = LOBYTE(pMuRummyInfo->GetScore());
	pMsg.btCardDeckCnt = pMuRummyInfo->GetCardDeckCnt();
	pMsg.btSpecialCardDeckCnt = pMuRummyInfo->GetSpecialCardCnt() - pMuRummyInfo->GetSpecialCardUseCnt();
	pMsg.btGameType = pMuRummyInfo->GetGameType();
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	if (bNewGame == true)
	{
		this->GCSendMsg(aIndex, 1, 0);
	}
}

// dump 140532E40
void CMuRummyMng::CGReqCardReveal(_tagPMSG_REQ_REVEAL_CARD *lpMsg, int aIndex)
{
	_tagPMSG_ANS_REVEAL_CARD pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_CARD_REVEAL, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1)
	{
		return;
	}

	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	int iBeforeCardCnt = pMuRummyInfo->GetCardDeckCnt();

	if (iBeforeCardCnt == 0 && (pMuRummyInfo->IsSpecialGame() == false || pMuRummyInfo->GetSpecialCardCnt() == pMuRummyInfo->GetSpecialCardUseCnt()))
	{
		this->GCSendMsg(aIndex, 2, 0);
		return;
	}

	BYTE btSlotNum;

	if (pMuRummyInfo->IsSpecialGame() == true)
	{
		btSlotNum = this->GetTempCardShowSlotWithSpecialSlot(pMuRummyInfo->GetSlotIndexInfo(), pMuRummyInfo->GetSpecialSlotIndexInfo());
	}

	else
	{
		btSlotNum = this->GetTempCardShowSlot(pMuRummyInfo->GetSlotIndexInfo());
	}

	if (btSlotNum == 0xFF)
	{
		this->GCSendMsg(aIndex, 2, 0);
		return;
	}

	if (btSlotNum == 0xFE)
	{
		this->GCSendMsg(aIndex, 3, 0);
		return;
	}

	int iBeforeSpecialCardCnt = pMuRummyInfo->GetSpecialCardCnt() - pMuRummyInfo->GetSpecialCardUseCnt();
	_tagMuRummyCardInfo stCardInfo[MAX_MURUMMY_OUTCARD_INFO + MAX_MURUMMY_OUTSPECIALCARD_INFO];

	if (this->FillEmptySlotCard(pMuRummyInfo, stCardInfo, lpObj) == false)
	{
		return;
	}

	if (pMuRummyInfo->IsSpecialGame() == true)
	{
		g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Event Card Cnt(%d) (%d), Special Card Cnt(%d) (%d)", lpObj->AccountID, lpObj->Name,
			iBeforeCardCnt, pMuRummyInfo->GetCardDeckCnt(), iBeforeSpecialCardCnt, pMuRummyInfo->GetSpecialCardCnt() - pMuRummyInfo->GetSpecialCardUseCnt());
	}

	else
	{
		g_Log.Add("[%s][%s][Mu Rummy] Event Card Cnt(%d) (%d)", lpObj->AccountID, lpObj->Name, iBeforeCardCnt, pMuRummyInfo->GetCardDeckCnt());
	}

	this->Slot5Log(lpObj, 0);

	memcpy(pMsg.stMuRummyCardInfo, stCardInfo, sizeof(stCardInfo));
	pMsg.btCardDeckCnt = pMuRummyInfo->GetCardDeckCnt();
	pMsg.btSpecialCardDeckCnt = pMuRummyInfo->GetSpecialCardCnt() - pMuRummyInfo->GetSpecialCardUseCnt();
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 1405331F0: deck cards into the empty show slots 0..4, then the next special card into the special show slot 8
bool CMuRummyMng::FillEmptySlotCard(CMuRummyInfo *pMuRummyInfo, _tagMuRummyCardInfo *pOutCardInfo, OBJECTSTRUCT *lpObj)
{
	CMuRummyCardInfo * pCCardInfo = pMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pMuRummyInfo->GetSlotIndexInfo();
	CMuRummyCardInfo * pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pMuRummyInfo->GetSpecialSlotIndexInfo();
	int nCardArr = 0;

	if (pMuRummyInfo->IsSpecialGame() == false || pMuRummyInfo->GetCardDeckCnt() != 0)
	{
		for (int i = 0; i < MAX_MURUMMY_OUTCARD_INFO; i++)
		{
			if (pSlotIndexInfo[i] != 0xFF)
			{
				continue;
			}

			if (nCardArr > 4)
			{
				return false;
			}

			int nCardDeckCnt = pMuRummyInfo->GetCardDeckCnt();
			int nCardSeq = MAX_MURUMMY_CARD_INFO - nCardDeckCnt;

			if (nCardSeq >= MAX_MURUMMY_CARD_INFO)
			{
				g_Log.Add("[MuRummy][Error] Card Cnt Over [%d] [%s, %d]", nCardSeq, __FILE__, __LINE__);
				return false;
			}

			pCCardInfo[nCardSeq].SetSlotNum(i);
			pCCardInfo[nCardSeq].SetState(EN_MURUMMYCARD_STATE_SHOW);
			pSlotIndexInfo[i] = nCardSeq;

			pOutCardInfo[nCardArr].btColor = pCCardInfo[nCardSeq].GetColor();
			pOutCardInfo[nCardArr].btNumber = pCCardInfo[nCardSeq].GetNumber();
			pOutCardInfo[nCardArr].btSlotNum = pCCardInfo[nCardSeq].GetSlotNum();
			pMuRummyInfo->SetCardDeckCnt(nCardDeckCnt - 1);
			nCardArr++;

			if (pMuRummyInfo->GetCardDeckCnt() < 0)
			{
				g_Log.Add("[MuRummy][Error] CardDeck cnt [%d] [%s, %d]", pMuRummyInfo->GetCardDeckCnt(), __FILE__, __LINE__);
				return false;
			}

			this->GDReqSlotInfoUpdate(lpObj, nCardSeq, pCCardInfo[nCardSeq].GetSlotNum(), pCCardInfo[nCardSeq].GetState());

			if (pMuRummyInfo->GetCardDeckCnt() == 0 && (pMuRummyInfo->IsSpecialGame() == false || pMuRummyInfo->GetSpecialCardCnt() == pMuRummyInfo->GetSpecialCardUseCnt()))
			{
				return true;
			}
		}
	}

	if (pMuRummyInfo->IsSpecialGame() == false)
	{
		return true;
	}

	for (int i = 0; i < MAX_MURUMMY_OUTSPECIALCARD_INFO; i++)
	{
		if (pSpecialSlotIndexInfo[i] != 0xFF)
		{
			continue;
		}

		if (nCardArr > 5)
		{
			return false;
		}

		int nSpecialSeq = pMuRummyInfo->GetSpecialCardUseCnt();

		if (pMuRummyInfo->GetSpecialCardCnt() <= nSpecialSeq)
		{
			if (pMuRummyInfo->GetSpecialCardCnt() == nSpecialSeq)
			{
				return true;
			}

			g_Log.Add("[MuRummy][Error] Special card cnt over [%d] [%s, %d]", nSpecialSeq, __FILE__, __LINE__);
			return false;
		}

		if (nSpecialSeq >= 0)
		{
			pCSpecialCardInfo[nSpecialSeq].SetSlotNum(i + MAX_MURUMMY_SLOT_CARD);
			pCSpecialCardInfo[nSpecialSeq].SetState(EN_MURUMMYCARD_STATE_SHOW);
			pSpecialSlotIndexInfo[i] = nSpecialSeq;

			pOutCardInfo[nCardArr].btColor = pCSpecialCardInfo[nSpecialSeq].GetColor();
			pOutCardInfo[nCardArr].btNumber = pCSpecialCardInfo[nSpecialSeq].GetNumber();
			pOutCardInfo[nCardArr].btSlotNum = pCSpecialCardInfo[nSpecialSeq].GetSlotNum();
			nCardArr++;
			pMuRummyInfo->SetSpecialCardUseCnt(nSpecialSeq + 1);

			this->GDReqSlotInfoUpdate(lpObj, nSpecialSeq + MAX_MURUMMY_CARD_INFO, pCSpecialCardInfo[nSpecialSeq].GetSlotNum(), pCSpecialCardInfo[nSpecialSeq].GetState());
		}

		if (pMuRummyInfo->GetSpecialCardCnt() == pMuRummyInfo->GetSpecialCardUseCnt())
		{
			return true;
		}
	}

	return true;
}

// dump 140533590
BYTE CMuRummyMng::GetTempCardShowSlot(BYTE *pSlotCardIndex)
{
	int iSlotCnt = 0;

	for (int i = 0; i < MAX_MURUMMY_SLOT_CARD; i++)
	{
		if (pSlotCardIndex[i] != 0xFF)
		{
			if (i >= MAX_MURUMMY_OUTCARD_INFO)
			{
				return 0xFE;
			}

			iSlotCnt++;
		}
	}

	if (iSlotCnt >= MAX_MURUMMY_OUTCARD_INFO)
	{
		return 0xFF;
	}

	for (int i = 0; i < MAX_MURUMMY_OUTCARD_INFO; i++)
	{
		if (pSlotCardIndex[i] == 0xFF)
		{
			return i;
		}
	}

	return 0xFF;
}

// dump 140536C90
BYTE CMuRummyMng::GetTempCardShowSlotWithSpecialSlot(BYTE *pSlotCardIndex, BYTE *pSpecialSlotCardIndex)
{
	int iSlotCnt = 0;
	int iSpecialSlotCnt = 0;

	for (int i = 0; i < MAX_MURUMMY_SLOT_CARD; i++)
	{
		if (pSlotCardIndex[i] != 0xFF)
		{
			if (i >= MAX_MURUMMY_OUTCARD_INFO)
			{
				return 0xFE;
			}

			iSlotCnt++;
		}
	}

	for (int j = 0; j < MAX_MURUMMY_SLOT_SPECIALCARD; j++)
	{
		if (pSpecialSlotCardIndex[j] != 0xFF)
		{
			if (j >= MAX_MURUMMY_OUTSPECIALCARD_INFO)
			{
				return 0xFE;
			}

			iSpecialSlotCnt++;
		}
	}

	if (iSlotCnt < MAX_MURUMMY_OUTCARD_INFO)
	{
		for (int i = 0; i < MAX_MURUMMY_OUTCARD_INFO; i++)
		{
			if (pSlotCardIndex[i] == 0xFF)
			{
				return i;
			}
		}
	}

	else if (iSpecialSlotCnt < MAX_MURUMMY_OUTSPECIALCARD_INFO)
	{
		for (int j = 0; j < MAX_MURUMMY_OUTSPECIALCARD_INFO; j++)
		{
			if (pSpecialSlotCardIndex[j] == 0xFF)
			{
				return j;
			}
		}
	}

	return 0xFF;
}

// dump 1405335D0: slots 0..7 the deck cards, 8..9 the special cards of a special game
void CMuRummyMng::CGReqCardMove(_tagPMSG_REQ_CARD_MOVE *lpMsg, int aIndex)
{
	_tagPMSG_ANS_CARD_MOVE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_CARD_MOVE, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1)
	{
		return;
	}

	int sSlot = lpMsg->sSlot;
	int tSlot = lpMsg->tSlot;

	if (sSlot == tSlot)
	{
		return;
	}

	CMuRummyInfo * pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pCMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	CMuRummyCardInfo pCOutCardInfo;
	BYTE Ret;

	if (pCMuRummyInfo->IsSpecialGame() == true)
	{
		if (sSlot >= MAX_MURUMMY_SLOT_CARD + MAX_MURUMMY_SLOT_SPECIALCARD || tSlot >= MAX_MURUMMY_SLOT_CARD + MAX_MURUMMY_SLOT_SPECIALCARD)
		{
			return;
		}

		if (sSlot >= MAX_MURUMMY_SLOT_CARD)
		{
			if (tSlot < MAX_MURUMMY_SLOT_CARD)
			{
				return;
			}

			Ret = this->SpecialCardSlotMove(pCMuRummyInfo, sSlot, tSlot, &pCOutCardInfo, lpObj);
		}

		else
		{
			if (tSlot >= MAX_MURUMMY_SLOT_CARD)
			{
				return;
			}

			Ret = this->CardSlotMove(pCMuRummyInfo, sSlot, tSlot, &pCOutCardInfo, lpObj);
		}
	}

	else
	{
		if (sSlot >= MAX_MURUMMY_SLOT_CARD || tSlot >= MAX_MURUMMY_SLOT_CARD)
		{
			return;
		}

		Ret = this->CardSlotMove(pCMuRummyInfo, sSlot, tSlot, &pCOutCardInfo, lpObj);
	}

	if (Ret == 0xFF)
	{
		return;
	}

	if (Ret == 0xFE)
	{
		sSlot = 0xFF;
	}

	pMsg.sSlot = sSlot;
	pMsg.tSlot = pCOutCardInfo.GetSlotNum();
	pMsg.btColor = pCOutCardInfo.GetColor();
	pMsg.btNumber = pCOutCardInfo.GetNumber();
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 1405337A0
BYTE CMuRummyMng::CardSlotMove(CMuRummyInfo *pCMuRummyInfo, int sSlot, int tSlot, CMuRummyCardInfo *pCOutCardInfo, OBJECTSTRUCT *lpObj)
{
	CMuRummyCardInfo *pCCardInfo = pCMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pCMuRummyInfo->GetSlotIndexInfo();

	BYTE sCardArr = pSlotIndexInfo[sSlot];
	BYTE tCardArr = pSlotIndexInfo[tSlot];

	if (sCardArr == 0xFF)
	{
		return 0xFF;
	}

	if (tCardArr != 0xFF)
	{
		g_Log.Add("[MuRummy][Error] slot Not Empty [%s][%s] %d ", lpObj->AccountID, lpObj->Name, tCardArr);
		return 0xFE;
	}

	if (sCardArr > 23)
	{
		g_Log.Add("[MuRummy][Error] CardInfo Index is Overflow [%s][%s][%d] [%s, %d]", lpObj->AccountID, lpObj->Name, sCardArr, __FILE__, __LINE__);
		return 0xFE;
	}

	if (pCCardInfo[sCardArr].GetState() != EN_MURUMMYCARD_STATE_SHOW)
	{
		return 0xFF;
	}

	if (sSlot < 5 && tSlot >= 5)
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[5] - Move Slot[%d] %c : %d",
			lpObj->AccountID, lpObj->Name,
			pCCardInfo[sCardArr].GetSlotNum() + 1,
			this->GetColorName(pCCardInfo[sCardArr].GetColor() - 1),
			pCCardInfo[sCardArr].GetNumber());
	}

	if (sSlot >= 5 && tSlot < 5)
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[3] - Move Slot[%d] %c : %d",
			lpObj->AccountID, lpObj->Name,
			pCCardInfo[sCardArr].GetSlotNum() - 4,
			this->GetColorName(pCCardInfo[sCardArr].GetColor() - 1),
			pCCardInfo[sCardArr].GetNumber());
	}

	pSlotIndexInfo[sSlot] = 0xFF;
	pSlotIndexInfo[tSlot] = sCardArr;
	pCCardInfo[sCardArr].SetSlotNum(tSlot);
	*pCOutCardInfo = pCCardInfo[sCardArr];

	if (sSlot < 5 && tSlot >= 5)
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[3] - Register Slot[%d] %c : %d",
			lpObj->AccountID, lpObj->Name,
			pCCardInfo[sCardArr].GetSlotNum() - 4,
			this->GetColorName(pCCardInfo[sCardArr].GetColor() - 1),
			pCCardInfo[sCardArr].GetNumber());

		this->Slot3Log(lpObj, 0);
	}

	if (sSlot >= 5 && tSlot < 5)
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[5] - Register Slot[%d] %c : %d",
			lpObj->AccountID, lpObj->Name,
			pCCardInfo[sCardArr].GetSlotNum() + 1,
			this->GetColorName(pCCardInfo[sCardArr].GetColor() - 1),
			pCCardInfo[sCardArr].GetNumber());

		this->Slot5Log(lpObj, 0);
	}

	return 0;
}

// dump 1405371E0: special show slot 8 <-> special combine slot 9
BYTE CMuRummyMng::SpecialCardSlotMove(CMuRummyInfo *pCMuRummyInfo, int sSlot, int tSlot, CMuRummyCardInfo *pCOutCardInfo, OBJECTSTRUCT *lpObj)
{
	CMuRummyCardInfo *pCSpecialCardInfo = pCMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pCMuRummyInfo->GetSpecialSlotIndexInfo();
	int sSpecialSlot = sSlot - MAX_MURUMMY_SLOT_CARD;
	int tSpecialSlot = tSlot - MAX_MURUMMY_SLOT_CARD;

	if (sSpecialSlot < 0 || sSpecialSlot >= MAX_MURUMMY_SLOT_SPECIALCARD)
	{
		g_Log.Add("[MuRummy][Error] Source special slot index is not invalid. [%s][%s](%d) [%s, %d]", lpObj->AccountID, lpObj->Name, sSpecialSlot, __FILE__, __LINE__);
		return 0xFF;
	}

	if (tSpecialSlot < 0 || tSpecialSlot >= MAX_MURUMMY_SLOT_SPECIALCARD)
	{
		g_Log.Add("[MuRummy][Error] Target special slot index is not invalid. [%s][%s](%d) [%s, %d]", lpObj->AccountID, lpObj->Name, tSpecialSlot, __FILE__, __LINE__);
		return 0xFF;
	}

	BYTE sCardArr = pSpecialSlotIndexInfo[sSpecialSlot];
	BYTE tCardArr = pSpecialSlotIndexInfo[tSpecialSlot];

	if (sCardArr == 0xFF)
	{
		return 0xFF;
	}

	if (tCardArr != 0xFF)
	{
		g_Log.Add("[MuRummy][Error] slot Not Empty [%s][%s] %d ", lpObj->AccountID, lpObj->Name, tCardArr);
		return 0xFE;
	}

	if (sCardArr > 2)
	{
		g_Log.Add("[MuRummy][Error] CardInfo Index is Overflow [%s][%s][%d] [%s, %d]", lpObj->AccountID, lpObj->Name, sCardArr, __FILE__, __LINE__);
		return 0xFE;
	}

	CMuRummyCardInfo * pCard = &pCSpecialCardInfo[sCardArr];

	if (pCard->GetState() != EN_MURUMMYCARD_STATE_SHOW)
	{
		return 0xFF;
	}

	if (sSpecialSlot >= 1 && tSpecialSlot < 1)
	{
		g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Slot[Calc] - Move Slot[%d] %s : %d", lpObj->AccountID, lpObj->Name,
			pCard->GetSlotNum(), this->GetTypeName(pCard->GetColor() - 4, pCard->GetNumber()), pCard->GetNumber());
	}

	else if (sSpecialSlot < 1 && tSpecialSlot >= 1)
	{
		g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Slot[Show] - Move Slot[%d] %s : %d", lpObj->AccountID, lpObj->Name,
			pCard->GetSlotNum(), this->GetTypeName(pCard->GetColor() - 4, pCard->GetNumber()), pCard->GetNumber());
	}

	pSpecialSlotIndexInfo[sSpecialSlot] = 0xFF;
	pSpecialSlotIndexInfo[tSpecialSlot] = sCardArr;
	pCard->SetSlotNum(tSlot);
	*pCOutCardInfo = *pCard;

	if (sSpecialSlot >= 1 && tSpecialSlot < 1)
	{
		g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Slot[Calc] - Move Slot[%d] %s : %d", lpObj->AccountID, lpObj->Name,
			pCard->GetSlotNum(), this->GetTypeName(pCard->GetColor() - 4, pCard->GetNumber()), pCard->GetNumber());
		this->Slot5Log(lpObj, 0);
	}

	else if (sSpecialSlot < 1 && tSpecialSlot >= 1)
	{
		g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Slot[Show] - Move Slot[%d] %s : %d", lpObj->AccountID, lpObj->Name,
			pCard->GetSlotNum(), this->GetTypeName(pCard->GetColor() - 4, pCard->GetNumber()), pCard->GetNumber());
		this->Slot3Log(lpObj, 0);
	}

	return 0;
}

// dump 140533AF0
void CMuRummyMng::CGReqCardReMove(_tagPMSG_REQ_CARD_REMOVE *lpMsg, int aIndex)
{
	_tagPMSG_ANS_CARD_REMOVE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_CARD_REMOVE, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1)
	{
		return;
	}

	int sSlot = lpMsg->btSlot;
	CMuRummyInfo * pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pCMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	bool bSpecialSlot = pCMuRummyInfo->IsSpecialGame() == true && sSlot >= MAX_MURUMMY_SLOT_CARD && sSlot < MAX_MURUMMY_SLOT_CARD + MAX_MURUMMY_SLOT_SPECIALCARD;

	if (bSpecialSlot == false && sSlot >= MAX_MURUMMY_SLOT_CARD)
	{
		g_Log.Add("[MuRummy][Error] dump fail Slot Num [%d] [%s][%s] [%s, %d]", sSlot, lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	BYTE Ret = bSpecialSlot == true ? this->SpecialCardSlotReMove(pCMuRummyInfo, sSlot) : this->CardSlotReMove(pCMuRummyInfo, sSlot);

	if (Ret == 0xFF)
	{
		g_Log.Add("[MuRummy][Error] dump Card fail [%s][%s] ", lpObj->AccountID, lpObj->Name);
		return;
	}

	CMuRummyCardInfo * pCard;

	if (bSpecialSlot == true)
	{
		pCard = &pCMuRummyInfo->GetSpecialCardInfo()[Ret];
		this->GDReqCardInfoUpdate(lpObj, pCard, Ret + MAX_MURUMMY_CARD_INFO);
	}

	else
	{
		pCard = &pCMuRummyInfo->GetCardInfo()[Ret];
		this->GDReqCardInfoUpdate(lpObj, pCard, Ret);
	}

	pMsg.btResult = sSlot;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	this->GCSendMsg(aIndex, 4, 0);

	if (bSpecialSlot == true)
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[5] - Junk Slot[%d] %s : %d", lpObj->AccountID, lpObj->Name, sSlot,
			this->GetTypeName(pCard->GetColor() - 4, pCard->GetNumber()), pCard->GetNumber());
	}

	else
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[5] - Junk Slot[%d] %c : %d", lpObj->AccountID, lpObj->Name, sSlot,
			this->GetColorName(pCard->GetColor() - 1), pCard->GetNumber());
	}

	this->Slot5Log(lpObj, 0);
	this->Slot3Log(lpObj, 0);
}

// dump 140533DF0
BYTE CMuRummyMng::CardSlotReMove(CMuRummyInfo *pCMuRummyInfo, int sSlot)
{
	CMuRummyCardInfo *pCCardInfo = pCMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pCMuRummyInfo->GetSlotIndexInfo();

	if (pSlotIndexInfo[sSlot] == 0xFF)
	{
		g_Log.Add("[MuRummy][Error] Slot is Empty SlotNum [%d] [%s, %d]", sSlot, __FILE__, __LINE__);
		return 0xFF;
	}

	BYTE sCardArr = pSlotIndexInfo[sSlot];

	if (pCCardInfo[sCardArr].GetSlotNum() != sSlot)
	{
		g_Log.Add("[MuRummy][Error] Slot Num diff [%s, %d]", __FILE__, __LINE__);
		return 0xFF;
	}

	pCCardInfo[sCardArr].SetSlotNum(-1);
	pCCardInfo[sCardArr].SetState(EN_MURUMMYCARD_STATE_DISCARD);
	pSlotIndexInfo[sSlot] = 0xFF;
	return sCardArr;
}

// dump 140537640
BYTE CMuRummyMng::SpecialCardSlotReMove(CMuRummyInfo *pCMuRummyInfo, int sSlot)
{
	CMuRummyCardInfo *pCSpecialCardInfo = pCMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pCMuRummyInfo->GetSpecialSlotIndexInfo();
	int sSpecialSlot = sSlot - MAX_MURUMMY_SLOT_CARD;

	if (pSpecialSlotIndexInfo[sSpecialSlot] == 0xFF)
	{
		g_Log.Add("[MuRummy][Error] Special Slot is Empty SlotNum [%d] [%s, %d]", sSlot, __FILE__, __LINE__);
		return 0xFF;
	}

	BYTE sCardArr = pSpecialSlotIndexInfo[sSpecialSlot];

	if (pCSpecialCardInfo[sCardArr].GetSlotNum() != sSlot)
	{
		g_Log.Add("[MuRummy][Error] Slot Num diff [%s, %d]", __FILE__, __LINE__);
		return 0xFF;
	}

	pCSpecialCardInfo[sCardArr].SetSlotNum(-1);
	pCSpecialCardInfo[sCardArr].SetState(EN_MURUMMYCARD_STATE_DISCARD);
	pSpecialSlotIndexInfo[sSpecialSlot] = 0xFF;
	return sCardArr;
}

// dump 140537740: combine of the three slots and the special combine slot of the special rummy game, answer C3:11 like
// the normal combine
void CMuRummyMng::CGReqCardMatch4Slot(int aIndex)
{
	_tagPMSG_ANS_CARD_MATCH pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_CARD_MATCH, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false || !gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		g_Log.Add("[MuRummy][Error] lpObj is NULL [%s, %d]", __FILE__, __LINE__);
		return;
	}

	CMuRummyInfo * pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pCMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (pCMuRummyInfo->IsSpecialGame() == false)
	{
		g_Log.Add("[MuRummy][Error] CGReqCardMatch4Slot, this game state is not special rummy game. [%s][%s] [%s, %d]",
			lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	int nScore = 0;
	_tagMuRummyCardUpdateDS stCardUpdateDS[4];

	if (this->CardMatchCheck4Slot(pCMuRummyInfo, &nScore, stCardUpdateDS, lpObj) != 0)
	{
		this->GCSendMsg(aIndex, 6, 0);
		g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Slot[3] - Combine Fail", lpObj->AccountID, lpObj->Name);
	}

	else
	{
		pCMuRummyInfo->SetScore(nScore + pCMuRummyInfo->GetScore());
		pMsg.btResult = 1;
		pMsg.btScoreH = HIBYTE(nScore);
		pMsg.btScoreL = LOBYTE(nScore);
		pMsg.btTotScoreH = HIBYTE(pCMuRummyInfo->GetScore());
		pMsg.btTotScoreL = LOBYTE(pCMuRummyInfo->GetScore());
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		this->GCSendMsg(aIndex, 5, 0);
		this->GDReqScoreUpdate(lpObj, pCMuRummyInfo->GetScore(), stCardUpdateDS, pCMuRummyInfo->GetGameType(), pCMuRummyInfo->GetSpecialCardCnt(), TRUE);

		g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Slot[3] - Combine Success Gain Point(%d) (%d)",
			lpObj->AccountID, lpObj->Name, nScore, pCMuRummyInfo->GetScore());
	}

	this->GCSendCardList(aIndex);
}

// dump 1405379D0: 3 combine slots and the special combine slot 9 (joker number card or function card x2 / ignore color)
BYTE CMuRummyMng::CardMatchCheck4Slot(CMuRummyInfo *pCMuRummyInfo, int *iOutScore, _tagMuRummyCardUpdateDS *pOutCardUpdateDS, OBJECTSTRUCT *lpObj)
{
	CMuRummyCardInfo *pCCardInfo = pCMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pCMuRummyInfo->GetSlotIndexInfo();
	CMuRummyCardInfo *pCSpecialCardInfo = pCMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pCMuRummyInfo->GetSpecialSlotIndexInfo();

	CMuRummyCardInfo CCardInfoTmp[3];
	CMuRummyCardInfo CSpecialCardInfoTmp;
	int nChkCnt = 0;
	int nChkSpecialCnt = 0;

	for (int nCnt = MAX_MURUMMY_OUTCARD_INFO; nCnt < MAX_MURUMMY_SLOT_CARD; nCnt++)
	{
		if (pSlotIndexInfo[nCnt] != 0xFF)
		{
			CCardInfoTmp[nChkCnt] = pCCardInfo[pSlotIndexInfo[nCnt]];
			nChkCnt++;
		}
	}

	if (pSpecialSlotIndexInfo[1] != 0xFF)
	{
		CSpecialCardInfoTmp = pCSpecialCardInfo[pSpecialSlotIndexInfo[1]];
		nChkSpecialCnt = 1;
	}

	if (nChkCnt != 3 || nChkSpecialCnt != 1)
	{
		return 0xFF;
	}

	this->Slot3Log(lpObj, 0);
	*iOutScore = 0;

	const char * szTypeDesc = this->GetTypeName(CSpecialCardInfoTmp.GetColor() - 4, CSpecialCardInfoTmp.GetNumber());
	bool bMatchSuccess = true;

	if (CSpecialCardInfoTmp.GetColor() == EN_MURUMMYCARD_SP_TYPE_NUMBER)
	{
		bool bUseCardInfo[4] = { false, false, false, false };
		this->CardMatchWithSpecialNumberCard(CCardInfoTmp, &CSpecialCardInfoTmp, iOutScore, bUseCardInfo);

		if (*iOutScore > 0)
		{
			char szTemp[1024] = { 0 };
			char szLog[1024] = { 0 };

			for (int i = 0; i < 3; i++)
			{
				if (bUseCardInfo[i] == true)
				{
					sprintf(szTemp, "%c(%d)", this->GetColorName(CCardInfoTmp[i].GetColor() - 1), CCardInfoTmp[i].GetNumber());
					strcat(szLog, szTemp);

					if (i != 2)
					{
						strcat(szLog, ", ");
					}
				}
			}

			if (bUseCardInfo[3] == true)
			{
				strcat(szLog, ", ");
				sprintf(szTemp, "%s(%d)", szTypeDesc, CSpecialCardInfoTmp.GetNumber());
				strcat(szLog, szTemp);
			}

			g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Match Info: [ %s ] Score(%d)", lpObj->AccountID, lpObj->Name, szLog, *iOutScore);
		}

		else
		{
			bMatchSuccess = false;
		}
	}

	else
	{
		int nRetCardColor = this->IsCardSameColor(CCardInfoTmp);
		int nRetCardNum = this->IsCardNumber(CCardInfoTmp);
		bool bIgnoreColor = CSpecialCardInfoTmp.GetColor() == EN_MURUMMYCARD_SP_TYPE_FUNCTION && CSpecialCardInfoTmp.GetNumber() == 2;

		if (nRetCardColor == 1 && nRetCardNum == 3)
		{
			if (bIgnoreColor == true)
			{
				*iOutScore = 10 * (CCardInfoTmp[0].GetNumber() + 4);
				g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Do special card. (%s:%d)", lpObj->AccountID, lpObj->Name, szTypeDesc, CSpecialCardInfoTmp.GetNumber());
			}

			else
			{
				*iOutScore = 10 * CCardInfoTmp[0].GetNumber();
			}
		}

		else if (nRetCardColor == 2 && nRetCardNum == 3)
		{
			*iOutScore = 10 * (CCardInfoTmp[0].GetNumber() + 4);
		}

		else if (nRetCardColor == 1 && nRetCardNum == 4)
		{
			*iOutScore = 10 * (CCardInfoTmp[0].GetNumber() + 1);
		}

		else
		{
			bMatchSuccess = false;
			*iOutScore = 0;
		}

		if (CSpecialCardInfoTmp.GetColor() == EN_MURUMMYCARD_SP_TYPE_FUNCTION && CSpecialCardInfoTmp.GetNumber() == 1 && bMatchSuccess == true)
		{
			*iOutScore *= 2;
			g_Log.Add("[%s][%s][Mu Rummy][SpecialGame] Do special card. (%s:%d)", lpObj->AccountID, lpObj->Name, szTypeDesc, 1);
		}
	}

	if (bMatchSuccess == false)
	{
		int nSlotNum = MAX_MURUMMY_OUTCARD_INFO;

		for (int n = 0; n < MAX_MURUMMY_OUTCARD_INFO; n++)
		{
			if (pSlotIndexInfo[n] == 0xFF)
			{
				if (nSlotNum > 7)
				{
					return 0xFE;
				}

				pSlotIndexInfo[n] = pSlotIndexInfo[nSlotNum];
				pCCardInfo[pSlotIndexInfo[n]].SetSlotNum(n);
				pSlotIndexInfo[nSlotNum] = 0xFF;
				nSlotNum++;
			}
		}

		nSlotNum = MAX_MURUMMY_OUTSPECIALCARD_INFO;

		for (int n = 0; n < MAX_MURUMMY_OUTSPECIALCARD_INFO; n++)
		{
			if (pSpecialSlotIndexInfo[n] == 0xFF)
			{
				if (nSlotNum > 1)
				{
					return 0xFE;
				}

				pSpecialSlotIndexInfo[n] = pSpecialSlotIndexInfo[nSlotNum];
				int nCardArr = pSpecialSlotIndexInfo[n];

				if (nCardArr > 2)
				{
					g_Log.Add("[MuRummy][Error] pSpecialCardInfo Index is Overflow [%s][%s][%d] [%s, %d]", lpObj->AccountID, lpObj->Name, nCardArr, __FILE__, __LINE__);
					return 0xFE;
				}

				pCSpecialCardInfo[nCardArr].SetSlotNum(n + MAX_MURUMMY_SLOT_CARD);
				pSpecialSlotIndexInfo[nSlotNum] = 0xFF;
				nSlotNum++;
			}
		}

		return 0xFF;
	}

	int iCnt = 0;

	for (int n = MAX_MURUMMY_OUTCARD_INFO; n < MAX_MURUMMY_SLOT_CARD; n++)
	{
		if (pSlotIndexInfo[n] != 0xFF)
		{
			int nCardArr = pSlotIndexInfo[n];

			if (nCardArr > 23)
			{
				g_Log.Add("[MuRummy][Error] Combine CardInfo Index is Overflow [%s][%s][%d] [%s, %d]", lpObj->AccountID, lpObj->Name, nCardArr, __FILE__, __LINE__);
				return 0xFE;
			}

			pCCardInfo[nCardArr].SetSlotNum(-1);
			pCCardInfo[nCardArr].SetState(EN_MURUMMYCARD_STATE_MATCH_DIS);
			pSlotIndexInfo[n] = 0xFF;
			pOutCardUpdateDS[iCnt].btSeq = nCardArr;
			pOutCardUpdateDS[iCnt].btSlotNum = pCCardInfo[nCardArr].GetSlotNum();
			pOutCardUpdateDS[iCnt].btStatus = pCCardInfo[nCardArr].GetState();
			iCnt++;
		}
	}

	for (int n = MAX_MURUMMY_OUTSPECIALCARD_INFO; n < MAX_MURUMMY_SLOT_SPECIALCARD; n++)
	{
		if (pSpecialSlotIndexInfo[n] != 0xFF)
		{
			int nCardArr = pSpecialSlotIndexInfo[n];

			if (nCardArr > 2)
			{
				g_Log.Add("[MuRummy][Error] Combine Special CardInfo Index is Overflow [%s][%s][%d] [%s, %d]", lpObj->AccountID, lpObj->Name, nCardArr, __FILE__, __LINE__);
				return 0xFE;
			}

			if (iCnt > 3)
			{
				g_Log.Add("[MuRummy][Error] DS information(Out cardInfo) index is overflow [%s][%s][%d] [%s, %d]", lpObj->AccountID, lpObj->Name, nCardArr, __FILE__, __LINE__);
				return 0xFE;
			}

			pCSpecialCardInfo[nCardArr].SetSlotNum(-1);
			pCSpecialCardInfo[nCardArr].SetState(EN_MURUMMYCARD_STATE_MATCH_DIS);
			pSpecialSlotIndexInfo[n] = 0xFF;
			pOutCardUpdateDS[iCnt].btSeq = nCardArr + MAX_MURUMMY_CARD_INFO;
			pOutCardUpdateDS[iCnt].btSlotNum = pCSpecialCardInfo[nCardArr].GetSlotNum();
			pOutCardUpdateDS[iCnt].btStatus = pCSpecialCardInfo[nCardArr].GetState();
			iCnt++;
		}
	}

	return 0;
}

// dump 140538310: best score of the joker number card in place of each of the 3 cards (+10), of the 3 cards alone and of the
// 4 cards together (the 4 card score takes the lowest number of the 3 cards, not of the 4)
void CMuRummyMng::CardMatchWithSpecialNumberCard(CMuRummyCardInfo *pCCardInfo, CMuRummyCardInfo *pCSpecialCardInfo, int *iOutScore, bool *bCardUseInfo)
{
	CMuRummyCardInfo CCardInfoTmp[3];

	for (int nTryCnt = 0; nTryCnt < 4; nTryCnt++)
	{
		bool bUsingSpecialCard = false;
		int nSpecialCardBonusScore = 0;
		int nTempScore = 0;

		for (int i = 0; i < 3; i++)
		{
			CCardInfoTmp[i] = pCCardInfo[i];
		}

		if (nTryCnt < 3)
		{
			CCardInfoTmp[nTryCnt] = *pCSpecialCardInfo;
			bUsingSpecialCard = true;
			nSpecialCardBonusScore = 10;
		}

		int nRetCardNum = this->IsCardNumber(CCardInfoTmp);

		if (nRetCardNum == 0)
		{
			continue;
		}

		int nRetCardColor = bUsingSpecialCard == true ? this->IsCardSameColorWithSpecialCard(CCardInfoTmp) : this->IsCardSameColor(CCardInfoTmp);

		if (nRetCardColor == 1 && nRetCardNum == 3)
		{
			nTempScore = nSpecialCardBonusScore + 10 * CCardInfoTmp[0].GetNumber();
		}

		else if (nRetCardColor == 1 && nRetCardNum == 4)
		{
			nTempScore = nSpecialCardBonusScore + 10 * (CCardInfoTmp[0].GetNumber() + 1);
		}

		else if (nRetCardColor == 2 && nRetCardNum == 3)
		{
			nTempScore = nSpecialCardBonusScore + 10 * (CCardInfoTmp[0].GetNumber() + 4);
		}

		if (*iOutScore < nTempScore)
		{
			*iOutScore = nTempScore;

			for (int i = 0; i < 4; i++)
			{
				bCardUseInfo[i] = i != nTryCnt;
			}
		}
	}

	CMuRummyCardInfo CCardInfoTmp4Slot[4];

	for (int i = 0; i < 3; i++)
	{
		CCardInfoTmp4Slot[i] = pCCardInfo[i];
	}

	CCardInfoTmp4Slot[3] = *pCSpecialCardInfo;

	int nRetCardNum = this->IsCardNumberMultiSlot(CCardInfoTmp4Slot, 4);

	if (nRetCardNum != 0)
	{
		int nRetCardColor = this->IsCardSameColor(pCCardInfo);
		int nTempScore = 0;

		if (nRetCardColor == 1 && nRetCardNum == 3)
		{
			nTempScore = 10 * (CCardInfoTmp[0].GetNumber() + 2);
		}

		else if (nRetCardColor == 1 && nRetCardNum == 4)
		{
			nTempScore = 10 * (CCardInfoTmp[0].GetNumber() + 3);
		}

		else if (nRetCardColor == 2 && nRetCardNum == 3)
		{
			nTempScore = 10 * (CCardInfoTmp[0].GetNumber() + 6);
		}

		if (*iOutScore < nTempScore)
		{
			*iOutScore = nTempScore;

			for (int i = 0; i < 4; i++)
			{
				bCardUseInfo[i] = true;
			}
		}
	}
}

// dump 140533EF0
void CMuRummyMng::CGReqCardMatch(_tagPMSG_REQ_CARD_MATCH *lpMsg, int aIndex)
{
	_tagPMSG_ANS_CARD_MATCH pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_CARD_MATCH, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CMuRummyInfo * pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pCMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]",
			lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	int nScore = 0;
	_tagMuRummyCardUpdateDS stCardUpdateDS[4];

	if (this->CardMatchCheck(pCMuRummyInfo, &nScore, stCardUpdateDS, lpObj) != 0)
	{
		this->GCSendMsg(aIndex, 6, 0);
		g_Log.Add("[%s][%s][Mu Rummy] Slot[3] - Combine Fail", lpObj->AccountID, lpObj->Name);
	}

	else
	{
		pCMuRummyInfo->SetScore(nScore + pCMuRummyInfo->GetScore());
		pMsg.btResult = 1;
		pMsg.btScoreH = HIBYTE(nScore);
		pMsg.btScoreL = LOBYTE(nScore);
		pMsg.btTotScoreH = HIBYTE(pCMuRummyInfo->GetScore());
		pMsg.btTotScoreL = LOBYTE(pCMuRummyInfo->GetScore());
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		this->GCSendMsg(aIndex, 5, 0);
		this->GDReqScoreUpdate(lpObj, pCMuRummyInfo->GetScore(), stCardUpdateDS, pCMuRummyInfo->GetGameType(), pCMuRummyInfo->GetSpecialCardCnt(), FALSE);

		g_Log.Add("[%s][%s][Mu Rummy] Slot[3] - Combine Success Gain Point(%d) (%d)",
			lpObj->AccountID,
			lpObj->Name,
			nScore,
			pCMuRummyInfo->GetScore());
	}

	this->GCSendCardList(aIndex);
}

// dump 140534160
BYTE CMuRummyMng::CardMatchCheck(CMuRummyInfo *pCMuRummyInfo, int *iOutScore, _tagMuRummyCardUpdateDS *pOutCardUpdateDS, OBJECTSTRUCT *lpObj)
{
	CMuRummyCardInfo *pCCardInfo = pCMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pCMuRummyInfo->GetSlotIndexInfo();

	CMuRummyCardInfo CCardInfoTmp[3];
	int nChkCnt = 0;

	for (int nCnt = MAX_MURUMMY_OUTCARD_INFO; nCnt < MAX_MURUMMY_SLOT_CARD; nCnt++)
	{
		if (pSlotIndexInfo[nCnt] != 0xFF)
		{
			CCardInfoTmp[nChkCnt].m_iColor = pCCardInfo[pSlotIndexInfo[nCnt]].m_iColor;
			CCardInfoTmp[nChkCnt].m_iNumber = pCCardInfo[pSlotIndexInfo[nCnt]].m_iNumber;
			nChkCnt++;
		}
	}

	if (nChkCnt != 3)
	{
		return 0xFF;
	}

	this->Slot3Log(lpObj, 1);

	int nRetCardColor = this->IsCardSameColor(CCardInfoTmp);
	int nRetCardNum = this->IsCardNumber(CCardInfoTmp);

	bool bMatch = false;

	if (nRetCardColor == 1 && nRetCardNum == 3)
	{
		*iOutScore = 10 * CCardInfoTmp[0].GetNumber();
		bMatch = true;
	}

	else if (nRetCardColor == 1 && nRetCardNum == 4)
	{
		*iOutScore = 10 * (CCardInfoTmp[0].GetNumber() + 1);
		bMatch = true;
	}

	else if (nRetCardColor == 2 && nRetCardNum == 3)
	{
		*iOutScore = 10 * (CCardInfoTmp[0].GetNumber() + 4);
		bMatch = true;
	}

	if (bMatch)
	{
		int iCnt = 0;

		for (int i = MAX_MURUMMY_OUTCARD_INFO; i < MAX_MURUMMY_SLOT_CARD; i++)
		{
			if (pSlotIndexInfo[i] != 0xFF)
			{
				int nArrNum = pSlotIndexInfo[i];

				if (nArrNum > 23)
				{
					g_Log.Add("[MuRummy][Error] Combine CardInfo Index is Overflow [%s][%s][%d] [%s, %d]",
						lpObj->AccountID, lpObj->Name, nArrNum, __FILE__, __LINE__);

					return 0xFE;
				}

				pCCardInfo[nArrNum].SetSlotNum(-1);
				pCCardInfo[nArrNum].SetState(EN_MURUMMYCARD_STATE_MATCH_DIS);
				pSlotIndexInfo[i] = 0xFF;
				pOutCardUpdateDS[iCnt].btSeq = nArrNum;
				pOutCardUpdateDS[iCnt].btSlotNum = pCCardInfo[nArrNum].GetSlotNum();
				pOutCardUpdateDS[iCnt].btStatus = pCCardInfo[nArrNum].GetState();
				iCnt++;
			}
		}

		return 0;
	}

	int nSlotNum = MAX_MURUMMY_OUTCARD_INFO;

	for (int n = 0; n < MAX_MURUMMY_OUTCARD_INFO; n++)
	{
		if (pSlotIndexInfo[n] == 0xFF)
		{
			if (nSlotNum > 7)
			{
				return 0xFE;
			}

			pSlotIndexInfo[n] = pSlotIndexInfo[nSlotNum];
			int nArrNum = pSlotIndexInfo[n];

			if (nArrNum > 23)
			{
				g_Log.Add("[MuRummy][Error] CardInfo Index is Overflow [%s][%s][%d] [%s, %d]",
					lpObj->AccountID, lpObj->Name, nArrNum, __FILE__, __LINE__);

				return 0xFE;
			}

			pCCardInfo[nArrNum].SetSlotNum(n);
			pSlotIndexInfo[nSlotNum] = 0xFF;
			nSlotNum++;
		}
	}

	*iOutScore = 0;
	return 0xFF;
}

// dump 140538750 (4 cards), 140534460 (3 cards)
void CMuRummyMng::CardSortMultiAscending(CMuRummyCardInfo *pCCardInfo, int nChkSlotCnt)
{
	CMuRummyCardInfo CCardInfoTmp;

	for (int i = 0; i < nChkSlotCnt - 1; i++)
	{
		for (int j = 0; j < nChkSlotCnt - i - 1; j++)
		{
			if (pCCardInfo[j].GetNumber() > pCCardInfo[j + 1].GetNumber())
			{
				CCardInfoTmp = pCCardInfo[j];
				pCCardInfo[j] = pCCardInfo[j + 1];
				pCCardInfo[j + 1] = CCardInfoTmp;
			}
		}
	}
}

// dump 1405344F0
int CMuRummyMng::IsCardSameColor(CMuRummyCardInfo *pCCardInfo)
{
	for (int i = 0; i < 2; i++)
	{
		if (pCCardInfo[i].GetColor() != pCCardInfo[i + 1].GetColor())
		{
			return 1;
		}
	}

	return 2;
}

// dump 1405385C0: color of the 2 deck cards next to the joker number card
int CMuRummyMng::IsCardSameColorWithSpecialCard(CMuRummyCardInfo *pCCardInfo)
{
	CMuRummyCardInfo CCardInfoTmp[2];
	int nArrIndex = 0;

	for (int i = 0; i < 3; i++)
	{
		if (pCCardInfo[i].GetColor() > 3)
		{
			continue;
		}

		if (nArrIndex >= 2)
		{
			g_Log.Add("[MuRummy] IsCardSameColorWithSpecialCard, Check index overflow [%s, %d]", __FILE__, __LINE__);
			return 1;
		}

		CCardInfoTmp[nArrIndex] = pCCardInfo[i];
		nArrIndex++;
	}

	if (CCardInfoTmp[0].GetColor() != CCardInfoTmp[1].GetColor())
	{
		return 1;
	}

	return 2;
}

// dump 140534530
int CMuRummyMng::IsCardNumber(CMuRummyCardInfo *pCCardInfo)
{
	return this->IsCardNumberMultiSlot(pCCardInfo, 3);
}

// dump 1405386C0 (4 cards), 140534530 (3 cards): 4 same numbers, 3 consecutive numbers (sorted), 0 none
int CMuRummyMng::IsCardNumberMultiSlot(CMuRummyCardInfo *pCCardInfo, int nChkSlotCnt)
{
	for (int i = 0; i < nChkSlotCnt - 1; i++)
	{
		if (pCCardInfo[i].GetNumber() != pCCardInfo[i + 1].GetNumber())
		{
			this->CardSortMultiAscending(pCCardInfo, nChkSlotCnt);

			for (int j = 0; j < nChkSlotCnt - 1; j++)
			{
				if (pCCardInfo[j + 1].GetNumber() - pCCardInfo[j].GetNumber() != 1)
				{
					return 0;
				}
			}

			return 3;
		}
	}

	return 4;
}

// dump 1405345C0: 1 (X3: 3) Plus Rummy box by the score (RewardScore_Second, RewardScore_Third), created in the inventory
// (DSProtocol ItemSerialCreateRecv 225 ends the game)
void CMuRummyMng::CGReqMuRummyEnd(_tagPMSG_REQ_MURUMMY_END *lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1)
	{
		return;
	}

	CMuRummyInfo *pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pCMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]",
			lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (pCMuRummyInfo->IsGetPlayCard() == false)
	{
		g_Log.Add("[MuRummy][Error] MuRummy not started [%s][%s] [%s, %d]",
			lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (pCMuRummyInfo->IsWaitReward() == true)
	{
		g_Log.Add("[MuRummy][DebugLog][%s][%s] Waiting Item Reward(Req End)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,561), aIndex, 1);
		return;
	}

	int nRewardCnt = pCMuRummyInfo->IsX3Game() == true ? 3 : 1;

	if (CheckInventoryEmptySpaceCount(lpObj, 1, 1) < nRewardCnt)
	{
		this->GCSendMsg(aIndex, 7, 0);
		g_Log.Add("[%s][%s][MuRummy] Event Reward fail (1)", lpObj->AccountID, lpObj->Name);
		return;
	}

	pCMuRummyInfo->SetGetPlayCard(false);

	int iRewardItem;

	if (pCMuRummyInfo->GetScore() < this->GetRewardScore1())
	{
		iRewardItem = MURUMMY_REWARD_ITEM_1;
	}

	else if (pCMuRummyInfo->GetScore() < this->GetRewardScore2())
	{
		iRewardItem = MURUMMY_REWARD_ITEM_2;
	}

	else
	{
		iRewardItem = MURUMMY_REWARD_ITEM_3;
	}

	for (int i = 0; i < nRewardCnt; i++)
	{
		ItemSerialCreateSend(aIndex, MURUMMY_REWARD_ITEM_MAP, 0, 0, iRewardItem, 0, 1, 0, 0, 0, aIndex, 0, 0, 0, 0, 0);
	}

	pCMuRummyInfo->SetWaitReward(true);
}

// dump 1405348F0
void CMuRummyMng::GCSendCardList(int aIndex)
{
	_tagPMSG_SEND_SLOTCARD_LIST pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_CARD_LIST, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CMuRummyInfo *pCMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pCMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pCMuRummyInfo is NULL [%s][%s] [%s, %d]",
			lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	CMuRummyCardInfo * pCCardInfo = pCMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pCMuRummyInfo->GetSlotIndexInfo();
	CMuRummyCardInfo * pCSpecialCardInfo = pCMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pCMuRummyInfo->GetSpecialSlotIndexInfo();
	int nSlotNum = 0;

	for (int i = 0; i < MAX_MURUMMY_SLOT_CARD; i++)
	{
		if (pSlotIndexInfo[i] != 0xFF)
		{
			if (nSlotNum > 4)
			{
				return;
			}

			int nArrNum = pSlotIndexInfo[i];
			pMsg.stMuRummyCardInfo[nSlotNum].btColor = pCCardInfo[nArrNum].GetColor();
			pMsg.stMuRummyCardInfo[nSlotNum].btNumber = pCCardInfo[nArrNum].GetNumber();
			pMsg.stMuRummyCardInfo[nSlotNum].btSlotNum = pCCardInfo[nArrNum].GetSlotNum();
			nSlotNum++;
		}
	}

	if (pCMuRummyInfo->IsSpecialGame() == true)
	{
		for (int i = 0; i < MAX_MURUMMY_SLOT_SPECIALCARD; i++)
		{
			if (pSpecialSlotIndexInfo[i] != 0xFF)
			{
				if (nSlotNum > 5)
				{
					return;
				}

				int nArrNum = pSpecialSlotIndexInfo[i];
				pMsg.stMuRummyCardInfo[nSlotNum].btColor = pCSpecialCardInfo[nArrNum].GetColor();
				pMsg.stMuRummyCardInfo[nSlotNum].btNumber = pCSpecialCardInfo[nArrNum].GetNumber();
				pMsg.stMuRummyCardInfo[nSlotNum].btSlotNum = pCSpecialCardInfo[nArrNum].GetSlotNum();
				nSlotNum++;
			}
		}
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 140534BF0
void CMuRummyMng::GCSendMsg(int aIndex, BYTE btNotiIndex, int iValue)
{
	_tagPMSG_SEND_MURUMMY_MSG pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, S2C_EVENTINV_MURUMMY_MSG, sizeof(pMsg));

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	pMsg.btNotiIndex = btNotiIndex;
	pMsg.btValueH = HIBYTE(iValue);
	pMsg.btValueL = LOBYTE(iValue);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 140534C60
void CMuRummyMng::GDReqCardInfo(LPOBJ lpObj)
{
	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	if (gObjIsConnected(lpObj->m_Index) == false)
	{
		return;
	}

	if (this->IsMuRummyEventOn() == true)
	{
		_tagPMSG_REQ_MURUMMY_SELECT_DS pMsg;
		memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
		memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
		pMsg.aIndex = lpObj->m_Index;
		pMsg.h.c = 0xC1;
		pMsg.h.size = sizeof(pMsg);
		pMsg.h.headcode = 0xE8;
		pMsg.h.subcode = 0x00;
		wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
	}
}

// dump 140534D10: the 24 deck cards, then the special cards (seq 24..26) of a special game
void CMuRummyMng::GDAnsCardInfo(_tagPMSG_ANS_MURUMMY_SELECT_DS *lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (!gObjIsConnected(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]",
			lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	CMuRummyCardInfo * pCCardInfo = pMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pMuRummyInfo->GetSlotIndexInfo();
	CMuRummyCardInfo * pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pMuRummyInfo->GetSpecialSlotIndexInfo();

	GSProtocol.GCSendEventBanner(lpObj->m_Index, MURUMMY_EVENT_TYPE);

	if (!lpMsg->btResult)
	{
		pMuRummyInfo->SetGetPlayCard(false);
		pMuRummyInfo->SetMuRummyInfoLoad(true);
		return;
	}

	pMuRummyInfo->SetScore(lpMsg->wScore);
	pMuRummyInfo->SetSpecialGame(lpMsg->btGameType == EN_MURUMMY_GAME_SPECIAL || lpMsg->btGameType == EN_MURUMMY_GAME_SPECIAL_X3);
	pMuRummyInfo->SetX3Game(lpMsg->btGameType == EN_MURUMMY_GAME_X3 || lpMsg->btGameType == EN_MURUMMY_GAME_SPECIAL_X3);
	pMuRummyInfo->SetSpecialCardCnt(lpMsg->btSpecialCardCnt);
	memset(pSlotIndexInfo, 0xFF, MAX_MURUMMY_SLOT_CARD);

	int iCardCnt = 0;

	for (int i = 0; i < MAX_MURUMMY_CARD_INFO; i++)
	{
		_tagMuRummyCardInfoDS * lpInfo = &lpMsg->stMuRummyCardInfoDS[i];
		int nArr = lpInfo->btSeq;

		if (nArr >= MAX_MURUMMY_CARD_INFO)
		{
			continue;
		}

		pCCardInfo[nArr].SetColor(lpInfo->btColor);
		pCCardInfo[nArr].SetNumber(lpInfo->btNumber);
		pCCardInfo[nArr].SetState(lpInfo->btStatus);
		pCCardInfo[nArr].SetSlotNum(lpInfo->btSlotNum);

		if (lpInfo->btSlotNum < MAX_MURUMMY_SLOT_CARD && lpInfo->btStatus == EN_MURUMMYCARD_STATE_SHOW)
		{
			pSlotIndexInfo[lpInfo->btSlotNum] = nArr;
		}

		if (pCCardInfo[nArr].GetState() == EN_MURUMMYCARD_STATE_NONE)
		{
			iCardCnt++;
		}

		g_Log.Add("[MuRummy] MuRummy Card Info Load [%s][%s] Seq:[%d] [%d][%c][%d][%d]",
			lpObj->AccountID, lpObj->Name, nArr, pCCardInfo[nArr].GetSlotNum(), this->GetColorName(pCCardInfo[nArr].GetColor() - 1),
			pCCardInfo[nArr].GetNumber(), pCCardInfo[nArr].GetState());
	}

	memset(pSpecialSlotIndexInfo, 0xFF, MAX_MURUMMY_SLOT_SPECIALCARD);

	int iSpecialUseCnt = 0;

	for (int i = MAX_MURUMMY_CARD_INFO; i < MAX_MURUMMY_CARD_INFO + pMuRummyInfo->GetSpecialCardCnt(); i++)
	{
		_tagMuRummyCardInfoDS * lpInfo = &lpMsg->stMuRummyCardInfoDS[i];
		int nArr = lpInfo->btSeq - MAX_MURUMMY_CARD_INFO;

		if (i >= MAX_MURUMMY_CARD_INFO + MAX_MURUMMY_SPECIALCARD_INFO || nArr < 0 || nArr >= MAX_MURUMMY_SPECIALCARD_INFO)
		{
			g_Log.Add("[MuRummy][Error] MuRummy Card Info Load Error. [%s][%s] Seq:[%d]", lpObj->AccountID, lpObj->Name, nArr);
			return;
		}

		pCSpecialCardInfo[nArr].SetColor(lpInfo->btColor);
		pCSpecialCardInfo[nArr].SetNumber(lpInfo->btNumber);
		pCSpecialCardInfo[nArr].SetState(lpInfo->btStatus);
		pCSpecialCardInfo[nArr].SetSlotNum(lpInfo->btSlotNum);

		if (lpInfo->btSlotNum >= MAX_MURUMMY_SLOT_CARD && lpInfo->btSlotNum < MAX_MURUMMY_SLOT_CARD + MAX_MURUMMY_SLOT_SPECIALCARD && lpInfo->btStatus == EN_MURUMMYCARD_STATE_SHOW)
		{
			pSpecialSlotIndexInfo[lpInfo->btSlotNum - MAX_MURUMMY_SLOT_CARD] = nArr;
		}

		if (pCSpecialCardInfo[nArr].GetState() != EN_MURUMMYCARD_STATE_NONE)
		{
			iSpecialUseCnt++;
		}

		g_Log.Add("[MuRummy] MuRummy Card Info Load [%s][%s] Seq:[%d] [%d][%s][%d][%d]",
			lpObj->AccountID, lpObj->Name, lpInfo->btSeq, pCSpecialCardInfo[nArr].GetSlotNum(),
			this->GetTypeName(pCSpecialCardInfo[nArr].GetColor() - 4, pCSpecialCardInfo[nArr].GetNumber()),
			pCSpecialCardInfo[nArr].GetNumber(), pCSpecialCardInfo[nArr].GetState());
	}

	g_Log.Add("[MuRummy] MuRummy Card Info Load [%s][%s] CardDeckCnt:[%d] SpecialGame:[%d] SpecialCardCnt:[%d/%d]",
		lpObj->AccountID, lpObj->Name, iCardCnt, lpMsg->btGameType, iSpecialUseCnt, pMuRummyInfo->GetSpecialCardCnt());

	pMuRummyInfo->SetSpecialCardUseCnt(iSpecialUseCnt);
	pMuRummyInfo->SetCardDeckCnt(iCardCnt);
	pMuRummyInfo->SetGetPlayCard(true);
	pMuRummyInfo->SetMuRummyInfoLoad(true);
}

// dump 1405351C0
void CMuRummyMng::GDReqCardInfoInsert(OBJECTSTRUCT *lpObj)
{
	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	if (gObjIsConnected(lpObj->m_Index) == false)
	{
		return;
	}

	if (this->IsMuRummyEventOn() == false)
	{
		return;
	}

	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (pMuRummyInfo->IsGetPlayCard() == false)
	{
		return;
	}

	CMuRummyCardInfo * pCCardInfo = pMuRummyInfo->GetCardInfo();
	CMuRummyCardInfo * pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();

	_tagPMSG_REQ_MURUMMY_INSERT_DS pMsg;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	pMsg.btPadding = 0;

	for (int i = 0; i < MAX_MURUMMY_CARD_INFO; i++)
	{
		pMsg.stMuRummyCardInfoDS[i].btColor = pCCardInfo[i].GetColor();
		pMsg.stMuRummyCardInfoDS[i].btNumber = pCCardInfo[i].GetNumber();
		pMsg.stMuRummyCardInfoDS[i].btSlotNum = pCCardInfo[i].GetSlotNum();
		pMsg.stMuRummyCardInfoDS[i].btStatus = pCCardInfo[i].GetState();
		pMsg.stMuRummyCardInfoDS[i].btSeq = i;
	}

	pMsg.btGameType = pMuRummyInfo->IsX3Game() == true ? EN_MURUMMY_GAME_X3 : EN_MURUMMY_GAME_NORMAL;
	pMsg.btSpecialCardCnt = 0;

	if (pMuRummyInfo->IsSpecialGame() == true)
	{
		for (int i = 0; i < pMuRummyInfo->GetSpecialCardCnt() && i < MAX_MURUMMY_SPECIALCARD_INFO; i++)
		{
			_tagMuRummyCardInfoDS * lpInfo = &pMsg.stMuRummyCardInfoDS[MAX_MURUMMY_CARD_INFO + i];
			lpInfo->btColor = pCSpecialCardInfo[i].GetColor();
			lpInfo->btNumber = pCSpecialCardInfo[i].GetNumber();
			lpInfo->btSlotNum = pCSpecialCardInfo[i].GetSlotNum();
			lpInfo->btStatus = pCSpecialCardInfo[i].GetState();
			lpInfo->btSeq = MAX_MURUMMY_CARD_INFO + i;
		}

		pMsg.btSpecialCardCnt = pMuRummyInfo->GetSpecialCardCnt();
		pMsg.btGameType = pMuRummyInfo->GetGameType();
	}

	pMsg.aIndex = lpObj->m_Index;
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xE8;
	pMsg.h.subcode = 0x01;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 1405356D0
void CMuRummyMng::GDReqScoreUpdate(LPOBJ lpObj, WORD wScore, _tagMuRummyCardUpdateDS *pCardUpdateDS, BYTE btGameType, BYTE btSpecialCardCnt, BYTE bt4SlotMatch)
{
	_tagPMSG_REQ_MURUMMY_SCORE_UPDATE_DS pMsg;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.stCardUpdateDS, pCardUpdateDS, sizeof(pMsg.stCardUpdateDS));

	pMsg.wScore = wScore;
	pMsg.btGameType = btGameType;
	pMsg.btSpecialCardCnt = btSpecialCardCnt;
	pMsg.bt4SlotMatch = bt4SlotMatch;
	pMsg.btPadding = 0;
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xE8;
	pMsg.h.subcode = 0x02;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 140535790
void CMuRummyMng::GDReqCardInfoUpdate(OBJECTSTRUCT *lpObj, CMuRummyCardInfo *pCCardInfo, int iSeq)
{
	_tagPMSG_REQ_MURUMMY_UPDATE_DS pMsg;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);

	pMsg.btSlotNum = pCCardInfo->GetSlotNum();
	pMsg.btStatus = pCCardInfo->GetState();
	pMsg.btSequence = iSeq;
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xE8;
	pMsg.h.subcode = 0x03;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140535830
void CMuRummyMng::GDReqScoreDelete(OBJECTSTRUCT *lpObj)
{
	_tagPMSG_REQ_MURUMMY_DELETE_DS pMsg;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xE8;
	pMsg.h.subcode = 0x04;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1405358B0: show slots 0..4, special show slot 8 (9 too) of a special game
void CMuRummyMng::GDReqSlotInfoUpdate(OBJECTSTRUCT *lpObj, BYTE btSeq, BYTE btSlotNum, BYTE btStatus)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL. [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (btSlotNum > 4 && (pMuRummyInfo->IsSpecialGame() == false || btSlotNum < MAX_MURUMMY_SLOT_CARD || btSlotNum >= MAX_MURUMMY_SLOT_CARD + MAX_MURUMMY_SLOT_SPECIALCARD))
	{
		g_Log.Add("[MuRummy][Error] btSlotNum[%d]  [%s][%s] [%s, %d]",
			btSlotNum, lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	_tagPMSG_REQ_MURUMMY_SLOTUPDATE_DS pMsg;
	pMsg.stCardUpdateDS.btSeq = btSeq;
	pMsg.stCardUpdateDS.btStatus = btStatus;
	pMsg.stCardUpdateDS.btSlotNum = btSlotNum;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xE8;
	pMsg.h.subcode = 0x05;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 140535A30 (the dump leaves btGameType and btSpecialCardCnt unset, the DataServer 140021170 reads them)
void CMuRummyMng::GDReqMuRummyInfoUpdate(OBJECTSTRUCT *lpObj)
{
	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	if (gObjIsConnected(lpObj->m_Index) == false)
	{
		return;
	}

	if (this->IsMuRummyEventOn() == false)
	{
		return;
	}

	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (pMuRummyInfo->IsGetPlayCard() == false)
	{
		return;
	}

	CMuRummyCardInfo * pCCardInfo = pMuRummyInfo->GetCardInfo();
	CMuRummyCardInfo * pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();

	_tagPMSG_REQ_MURUMMY_INFO_UPDATE_DS pMsg;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	pMsg.wScore = pMuRummyInfo->GetScore();
	pMsg.btGameType = pMuRummyInfo->GetGameType();
	pMsg.btSpecialCardCnt = pMuRummyInfo->IsSpecialGame() == true ? pMuRummyInfo->GetSpecialCardCnt() : 0;
	pMsg.btPadding = 0;

	for (int i = 0; i < MAX_MURUMMY_CARD_INFO; i++)
	{
		pMsg.stMuRummyCardUpdateDS[i].btSlotNum = pCCardInfo[i].GetSlotNum();
		pMsg.stMuRummyCardUpdateDS[i].btStatus = pCCardInfo[i].GetState();
		pMsg.stMuRummyCardUpdateDS[i].btSeq = i;

		if (pCCardInfo[i].GetColor() != 255)
		{
			g_Log.Add("[MuRummy] MuRummy Info Save [%s][%s] [%d][%c][%d][%d] ",
				lpObj->AccountID, lpObj->Name,
				pCCardInfo[i].GetSlotNum(),
				this->GetColorName(pCCardInfo[i].GetColor() - 1),
				pCCardInfo[i].GetNumber(),
				pCCardInfo[i].GetState());
		}
	}

	if (pMuRummyInfo->IsSpecialGame() == true)
	{
		for (int i = 0; i < pMuRummyInfo->GetSpecialCardCnt() && i < MAX_MURUMMY_SPECIALCARD_INFO; i++)
		{
			_tagMuRummyCardUpdateDS * lpInfo = &pMsg.stMuRummyCardUpdateDS[MAX_MURUMMY_CARD_INFO + i];
			lpInfo->btSlotNum = pCSpecialCardInfo[i].GetSlotNum();
			lpInfo->btStatus = pCSpecialCardInfo[i].GetState();
			lpInfo->btSeq = MAX_MURUMMY_CARD_INFO + i;

			g_Log.Add("[MuRummy] MuRummy Info Save [%s][%s] [%d][%s][%d][%d] ",
				lpObj->AccountID, lpObj->Name,
				pCSpecialCardInfo[i].GetSlotNum(),
				this->GetTypeName(pCSpecialCardInfo[i].GetColor() - 4, pCSpecialCardInfo[i].GetNumber()),
				pCSpecialCardInfo[i].GetNumber(),
				pCSpecialCardInfo[i].GetState());
		}
	}

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xE8;
	pMsg.h.subcode = 0x06;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 140535D60
BYTE CMuRummyMng::GetColorName(int iColorNum)
{
	static const char szColor[4] = { 'R', 'B', 'Y', 'E' };

	if (iColorNum < 3 && iColorNum >= 0)
	{
		return szColor[iColorNum];
	}

	return szColor[3];
}

// dump 140536D20: nTypeName = special card color - 4 (0 joker number, 1 function: 1 multiply, 2 ignore color)
const char * CMuRummyMng::GetTypeName(int nTypeName, int nTypeNum)
{
	static const char * szRummySPCardTypeDesc[3] = { "SpNumber", "SpMultiply", "SpIgnoreColor" };

	if (nTypeName == 1)
	{
		nTypeName = nTypeNum;
	}

	if (nTypeName < 0 || nTypeName > 2)
	{
		return "SpError";
	}

	return szRummySPCardTypeDesc[nTypeName];
}

// dump 140535D80: show slots 0..4 and the special show slot 8
void CMuRummyMng::Slot5Log(OBJECTSTRUCT *lpObj, int iLogType)
{
	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	CMuRummyCardInfo * pCCardInfo = pMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pMuRummyInfo->GetSlotIndexInfo();
	CMuRummyCardInfo * pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pMuRummyInfo->GetSpecialSlotIndexInfo();

	char szSlotInfo[1024];
	memset(szSlotInfo, 0x00, sizeof(szSlotInfo));
	char szTemp[1024];
	memset(szTemp, 0x00, sizeof(szTemp));

	for (int n = 0; n < MAX_MURUMMY_OUTCARD_INFO; n++)
	{
		if (pSlotIndexInfo[n] == 0xFF)
		{
			strcat(szTemp, "None");
		}

		else
		{
			sprintf(szSlotInfo, "%c(%d)", this->GetColorName(pCCardInfo[pSlotIndexInfo[n]].GetColor() - 1), pCCardInfo[pSlotIndexInfo[n]].GetNumber());
			strcat(szTemp, szSlotInfo);
		}

		if (n != 4)
		{
			strcat(szTemp, " ,");
		}
	}

	if (pMuRummyInfo->IsSpecialGame() == true)
	{
		strcat(szTemp, ", ");

		if (pSpecialSlotIndexInfo[0] == 0xFF)
		{
			strcat(szTemp, "None");
		}

		else
		{
			CMuRummyCardInfo * pCard = &pCSpecialCardInfo[pSpecialSlotIndexInfo[0]];
			sprintf(szSlotInfo, "%s(%d)", this->GetTypeName(pCard->GetColor() - 4, pCard->GetNumber()), pCard->GetNumber());
			strcat(szTemp, szSlotInfo);
		}
	}

	if (iLogType)
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[5] - Register Result [ %s ]", lpObj->AccountID, lpObj->Name, szTemp);
	}

	else
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[5] - [ %s ]", lpObj->AccountID, lpObj->Name, szTemp);
	}
}

// dump 140536460: combine slots 5..7 and the special combine slot 9
void CMuRummyMng::Slot3Log(OBJECTSTRUCT *lpObj, int iLogType)
{
	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	CMuRummyInfo * pMuRummyInfo = lpObj->m_PlayerData->m_pCMuRummyInfo;

	if (!pMuRummyInfo)
	{
		g_Log.Add("[MuRummy][Error] pMuRummyInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	CMuRummyCardInfo * pCCardInfo = pMuRummyInfo->GetCardInfo();
	BYTE *pSlotIndexInfo = pMuRummyInfo->GetSlotIndexInfo();
	CMuRummyCardInfo * pCSpecialCardInfo = pMuRummyInfo->GetSpecialCardInfo();
	BYTE *pSpecialSlotIndexInfo = pMuRummyInfo->GetSpecialSlotIndexInfo();

	char szSlotInfo[1024];
	memset(szSlotInfo, 0x00, sizeof(szSlotInfo));
	char szTemp[1024];
	memset(szTemp, 0x00, sizeof(szTemp));

	for (int n = MAX_MURUMMY_OUTCARD_INFO; n < MAX_MURUMMY_SLOT_CARD; n++)
	{
		if (pSlotIndexInfo[n] == 0xFF)
		{
			strcat(szTemp, "None");
		}

		else
		{
			sprintf(szSlotInfo, "%c(%d)", this->GetColorName(pCCardInfo[pSlotIndexInfo[n]].GetColor() - 1), pCCardInfo[pSlotIndexInfo[n]].GetNumber());
			strcat(szTemp, szSlotInfo);
		}

		if (n != 7)
		{
			strcat(szTemp, " ,");
		}
	}

	if (pMuRummyInfo->IsSpecialGame() == true)
	{
		strcat(szTemp, ", ");

		if (pSpecialSlotIndexInfo[1] == 0xFF)
		{
			strcat(szTemp, "None");
		}

		else
		{
			CMuRummyCardInfo * pCard = &pCSpecialCardInfo[pSpecialSlotIndexInfo[1]];
			sprintf(szSlotInfo, "%s(%d)", this->GetTypeName(pCard->GetColor() - 4, pCard->GetNumber()), pCard->GetNumber());
			strcat(szTemp, szSlotInfo);
		}
	}

	if (iLogType)
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[3] - Register Result [ %s ]", lpObj->AccountID, lpObj->Name, szTemp);
	}

	else
	{
		g_Log.Add("[%s][%s][Mu Rummy] Slot[3] - [ %s ]", lpObj->AccountID, lpObj->Name, szTemp);
	}
}

// dump 1405369B0
void CMuRummyMng::GDReqMuRummyDBLog(OBJECTSTRUCT *lpObj, int iScore)
{
	if (ObjectMaxRange(lpObj->m_Index) == false)
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	if (this->IsMuRummyEventOn() == false)
	{
		return;
	}

	if (this->m_bMuRummyEventDBLog == false)
	{
		return;
	}

	if (iScore)
	{
		_tagPMSG_REQ_MURUMMY_LOG_INSERT_DS pMsg;

		memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
		memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
		pMsg.wScore = iScore;

		pMsg.h.c = 0xC1;
		pMsg.h.size = sizeof(pMsg);
		pMsg.h.headcode = 0xE8;
		pMsg.h.subcode = 0x07;

		wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

