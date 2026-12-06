//////////////////////////////////////////////////////////////////////
// JewelBingoMng.cpp
#include "stdafx.h"
#include "JewelBingoMng.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "ProtocolCodes.h"
#include "GremoryCase.h"
#include "configread.h"
#include <algorithm>
#include <random>

CJewelBingoMng g_JewelBingoMng;

static_assert(sizeof(PMSG_JEWELBINGO_BOARD) == 36, "PMSG_JEWELBINGO_BOARD must be 36 bytes");
static_assert(sizeof(PMSG_JEWELBINGO_PLAY) == 45, "PMSG_JEWELBINGO_PLAY must be 45 bytes");
static_assert(sizeof(PMSG_JEWELBINGO_RESULT) == 48, "PMSG_JEWELBINGO_RESULT must be 48 bytes");

static std::mt19937 s_Random(GetTickCount());

CJewelBingoMng::CJewelBingoMng()
{
	static const BYTE s_Set[3][24] = {	// dump unk_140B1FA30
		{ 0,0,0,0, 1,1,1,1, 2,2,2,2, 3,3,3,3, 4,4,4,4, 5,5,5,5 },
		{ 5,5,5,5, 4,4,4,4, 3,3,3,3, 2,2,2,2, 1,1,1,1, 0,0,0,0 },
		{ 1,1,1,1, 3,3,3,3, 5,5,5,5, 0,0,0,0, 2,2,2,2, 4,4,4,4 },
	};

	memcpy(this->m_btJewelSet, s_Set, sizeof(this->m_btJewelSet));
	this->m_bEnable = true;
	this->m_iRewardScore[0] = 700;
	this->m_iRewardScore[1] = 900;
	this->m_iRewardScore[2] = 1000;
	this->m_iLuckyLineScore = 312;
	this->m_iLineScore = 240;
	this->m_iJewelScore = 45;
}

CJewelBingoMng::~CJewelBingoMng()
{
}

// dump 1404E9370
void CJewelBingoMng::Load(LPSTR szFile)
{
	this->m_bEnable = GetPrivateProfileInt("JewelBingo", "EventEnable", 1, szFile) != 0;
	this->m_iRewardScore[0] = GetPrivateProfileInt("JewelBingo", "RewardScore_Second", 700, szFile);
	this->m_iRewardScore[1] = GetPrivateProfileInt("JewelBingo", "RewardScore_Third", 900, szFile);
	this->m_iRewardScore[2] = GetPrivateProfileInt("JewelBingo", "RewardScore_Fourth", 1000, szFile);
}

// dump 1404E89E0: empty board, the center is free (matched)
void CJewelBingoMng::InitInfo(JEWELBINGO_INFO * lpInfo)
{
	BYTE btSet = lpInfo->btJewelSet;

	memset(lpInfo, 0, sizeof(JEWELBINGO_INFO));
	memset(lpInfo->btCell, 0xFF, sizeof(lpInfo->btCell));
	lpInfo->btCell[JEWELBINGO_CENTER] = JEWELBINGO_MATCHED;
	memset(lpInfo->btLeft, 4, sizeof(lpInfo->btLeft));
	lpInfo->btJewelSet = btSet;
}

// dump 1404E8EC0
int CJewelBingoMng::GetEmptyCells(JEWELBINGO_INFO * lpInfo)
{
	int iCount = 0;

	for (int i = 0; i < JEWELBINGO_CELLS; i++)
	{
		if (i != JEWELBINGO_CENTER && lpInfo->btCell[i] == 0xFF)
		{
			iCount++;
		}
	}

	return iCount;
}

// dump 1404E8AF0: the jewels left go to the empty cells at random
void CJewelBingoMng::AutoPlace(JEWELBINGO_INFO * lpInfo)
{
	BYTE btEmpty[JEWELBINGO_CELLS];
	int iCount = 0;

	for (int i = 0; i < JEWELBINGO_CELLS; i++)
	{
		if (i != JEWELBINGO_CENTER && lpInfo->btCell[i] == 0xFF)
		{
			btEmpty[iCount++] = i;
		}
	}

	if (iCount == 0)
	{
		return;
	}

	std::shuffle(btEmpty, btEmpty + iCount, s_Random);

	int n = 0;

	for (int k = 0; k < JEWELBINGO_KINDS; k++)
	{
		for (int i = 0; i < lpInfo->btLeft[k] && n < iCount; i++)
		{
			lpInfo->btCell[btEmpty[n++]] = k;
		}

		lpInfo->btLeft[k] = 0;
	}
}

// dump 1404E9150: lines 0..4 columns, 5..9 rows, 10 and 11 diagonals
bool CJewelBingoMng::IsLineMatched(JEWELBINGO_INFO * lpInfo, int iLine)
{
	int iStart = 0;
	int iStep = 0;

	if (iLine < 5)
	{
		iStart = iLine;
		iStep = 5;
	}
	else if (iLine < 10)
	{
		iStart = (iLine - 5) * 5;
		iStep = 1;
	}
	else if (iLine == 10)
	{
		iStart = 0;
		iStep = 6;
	}
	else
	{
		iStart = 4;
		iStep = 4;
	}

	for (int i = 0; i < 5; i++)
	{
		if ((lpInfo->btCell[iStart + i * iStep] & JEWELBINGO_MATCHED) == 0 || lpInfo->btCell[iStart + i * iStep] == 0xFF)
		{
			return false;
		}
	}

	return true;
}

// dump 1404E8A30: the lines through the center (column 2, row 2, diagonals) are lucky lines
void CJewelBingoMng::CheckLines(JEWELBINGO_INFO * lpInfo)
{
	for (int i = 0; i < JEWELBINGO_LINES; i++)
	{
		if (lpInfo->btLine[i] != 0 || this->IsLineMatched(lpInfo, i) == false)
		{
			continue;
		}

		lpInfo->btLine[i] = 1;

		if (i == 2 || i == 7 || i == 10 || i == 11)
		{
			lpInfo->wLuckyLineScore += this->m_iLuckyLineScore;
		}
		else
		{
			lpInfo->wLineScore += this->m_iLineScore;
		}
	}
}

// dump 1404E9020: the 3 sets are shuffled, the first 14 jewels of the chosen one are drawn (from the end)
void CJewelBingoMng::MakeSequence(JEWELBINGO_INFO * lpInfo)
{
	for (int i = 0; i < 3; i++)
	{
		std::shuffle(this->m_btJewelSet[i], this->m_btJewelSet[i] + 23, s_Random);
	}

	memcpy(lpInfo->btSequence, this->m_btJewelSet[lpInfo->btJewelSet], JEWELBINGO_DRAWS);
	lpInfo->btDraws = JEWELBINGO_DRAWS;
}

void CJewelBingoMng::FillPlay(JEWELBINGO_INFO * lpInfo, PMSG_JEWELBINGO_PLAY * lpMsg)
{
	memcpy(lpMsg->btCell, lpInfo->btCell, sizeof(lpMsg->btCell));
	memcpy(lpMsg->btLine, lpInfo->btLine, sizeof(lpMsg->btLine));
	lpMsg->btNextJewel = (lpInfo->btDraws != 0) ? lpInfo->btSequence[lpInfo->btDraws - 1] : 0;
	lpMsg->btDraws = lpInfo->btDraws;
}

void CJewelBingoMng::SendBoard(int aIndex, JEWELBINGO_INFO * lpInfo, BYTE btResult)
{
	PMSG_JEWELBINGO_BOARD pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x41, sizeof(pMsg));
	pMsg.btResult = btResult;
	memcpy(pMsg.btCell, lpInfo->btCell, sizeof(pMsg.btCell));
	memcpy(pMsg.btLeft, lpInfo->btLeft, sizeof(pMsg.btLeft));
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1404E94C0: C3:10 with the state and its packet
void CJewelBingoMng::SetState(int aIndex, BYTE btState)
{
	LPOBJ lpObj = &gObj[aIndex];
	JEWELBINGO_INFO * lpInfo = &lpObj->m_PlayerData->m_JewelBingoInfo;
	PMSG_JEWELBINGO_STATE pState;

	PHeadSubSetB((LPBYTE)&pState, S2C_EVENT_INVENTORY, 0x10, sizeof(pState));
	pState.btState = btState;
	IOCP.DataSend(aIndex, (LPBYTE)&pState, sizeof(pState));

	switch (btState)
	{
		case JEWELBINGO_STATE_START:
		case JEWELBINGO_STATE_PLACE:	// dump 1404E95E0
			this->InitInfo(lpInfo);
			this->SendBoard(aIndex, lpInfo, 0);
			lpInfo->btState = JEWELBINGO_STATE_PLACE;
			break;

		case JEWELBINGO_STATE_SELECT:	// dump 1404E9820
		{
			PBMSG_HEAD2 pMsg;

			PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x03, sizeof(pMsg));
			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
			lpInfo->btState = JEWELBINGO_STATE_SELECT;
			break;
		}

		case JEWELBINGO_STATE_PLAY:	// dump 1404E98D0
		{
			PMSG_JEWELBINGO_PLAY pMsg;

			memset(&pMsg, 0, sizeof(pMsg));
			PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x15, sizeof(pMsg));
			this->MakeSequence(lpInfo);
			this->FillPlay(lpInfo, &pMsg);
			pMsg.btJewelSet = lpInfo->btJewelSet;
			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
			lpInfo->btState = JEWELBINGO_STATE_PLAY;
			break;
		}

		case JEWELBINGO_STATE_REWARD:	// dump 1404E9BB0
		{
			PMSG_JEWELBINGO_RESULT pMsg;

			memset(&pMsg, 0, sizeof(pMsg));
			PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x39, sizeof(pMsg));
			memcpy(pMsg.btCell, lpInfo->btCell, sizeof(pMsg.btCell));
			memcpy(pMsg.btLine, lpInfo->btLine, sizeof(pMsg.btLine));
			pMsg.wLuckyLineScore = lpInfo->wLuckyLineScore;
			pMsg.wLineScore = lpInfo->wLineScore;
			pMsg.wJewelScore = lpInfo->wJewelScore;
			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
			lpInfo->btState = JEWELBINGO_STATE_REWARD;
			break;
		}

		case JEWELBINGO_STATE_END:
			lpInfo->btState = JEWELBINGO_STATE_NONE;
			break;
	}
}

// dump 1404E9E20: the event card (14,216) of the event inventory starts the game
void CJewelBingoMng::CGReqStart(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bEnable == false || lpObj->Type != OBJ_USER || lpObj->CloseType != -1)
	{
		return;
	}

	if (lpObj->m_IfState.use == 1 && (lpObj->m_IfState.type == 3 || lpObj->m_IfState.type == 6 || lpObj->m_IfState.type == 7 ||
		lpObj->m_IfState.type == 12 || lpObj->m_IfState.type == 20 || lpObj->m_IfState.type == 22 || lpObj->m_IfState.type == 23 ||
		lpObj->m_IfState.type == 24 || lpObj->m_IfState.type == 25))
	{
		g_Log.Add("[JewelBingo][Error] [%s][%s] : not event time", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true || lpObj->ChaosLock == TRUE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,556), aIndex, 1);
		g_Log.Add("[JewelBingo][Error] [%s][%s] : JewelBingo Start while PShop is opened", lpObj->AccountID, lpObj->Name);
		return;
	}

	int iPos = -1;

	for (int i = 0; i < EVENT_INVENTORY_SIZE; i++)
	{
		if (lpObj->pEventInventory[i].IsItem() == TRUE && lpObj->pEventInventory[i].m_Type == JEWELBINGO_CARD)
		{
			iPos = i;
			break;
		}
	}

	if (iPos == -1)
	{
		g_Log.Add("[%s][%s][JewelBingo] Event Start Fail (0)", lpObj->AccountID, lpObj->Name);
		this->SetState(aIndex, 14);
		return;
	}

	g_Log.Add("[%s][%s][JewelBingo] Event Card register success (%I64d)", lpObj->AccountID, lpObj->Name, lpObj->pEventInventory[iPos].m_Number);

	gObjEventInventoryDeleteItem(aIndex, iPos);
	GSProtocol.GCEventInventoryItemDeleteSend(aIndex, iPos, 1);

	this->SetState(aIndex, JEWELBINGO_STATE_NONE);
	this->SetState(aIndex, JEWELBINGO_STATE_PLACE);
}

// dump 1404E96C0: one jewel on a cell, or all the jewels left at random
void CJewelBingoMng::CGReqSelectJewel(PMSG_REQ_JEWELBINGO_SELECT * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	JEWELBINGO_INFO * lpInfo = &gObj[aIndex].m_PlayerData->m_JewelBingoInfo;

	if (lpInfo->btState != JEWELBINGO_STATE_PLACE)
	{
		return;
	}

	if (lpMsg->btKind >= JEWELBINGO_KINDS)
	{
		g_Log.AddC(TColor::Red, "[JewelBingo] Error lpMsg->JewelKind: %d", lpMsg->btKind);
		return;
	}

	BYTE btResult = 0;

	if (lpMsg->btAuto != 0)
	{
		this->AutoPlace(lpInfo);
	}
	else if (lpMsg->btCell < JEWELBINGO_CELLS && lpMsg->btCell != JEWELBINGO_CENTER && lpInfo->btLeft[lpMsg->btKind] != 0 &&
		lpInfo->btCell[lpMsg->btCell] == 0xFF)
	{
		lpInfo->btCell[lpMsg->btCell] = lpMsg->btKind;
		lpInfo->btLeft[lpMsg->btKind]--;
	}
	else
	{
		btResult = 0xFF;
	}

	this->SendBoard(aIndex, lpInfo, btResult);

	if (this->GetEmptyCells(lpInfo) == 0)
	{
		this->SetState(aIndex, JEWELBINGO_STATE_SELECT);
	}
}

// dump 1404E9880: jewel set 0..2
void CJewelBingoMng::CGReqJewelSet(PMSG_REQ_JEWELBINGO_SET * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	JEWELBINGO_INFO * lpInfo = &gObj[aIndex].m_PlayerData->m_JewelBingoInfo;

	if (lpInfo->btState != JEWELBINGO_STATE_SELECT || lpMsg->btJewelSet > 2)
	{
		return;
	}

	lpInfo->btJewelSet = lpMsg->btJewelSet;
	this->SetState(aIndex, JEWELBINGO_STATE_PLAY);
}

// dump 1404E99F0: the drawn jewel goes on a cell of its kind (the dump does not check the drawn kind)
void CJewelBingoMng::CGReqPlaceJewel(PMSG_REQ_JEWELBINGO_PLACE * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	JEWELBINGO_INFO * lpInfo = &lpObj->m_PlayerData->m_JewelBingoInfo;

	if (lpInfo->btState != JEWELBINGO_STATE_PLAY)
	{
		g_Log.Add("[JewelBingo][%s][%s] Game State not set to GAME_STATE_PLAY Current State:[%d]", lpObj->AccountID, lpObj->Name, lpInfo->btState);
		return;
	}

	if (lpMsg->btKind >= JEWELBINGO_KINDS)
	{
		g_Log.AddC(TColor::Red, "[JewelBingo] Error lpMsg->JewelKind: %d", lpMsg->btKind);
		return;
	}

	PMSG_JEWELBINGO_PLAY pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x15, sizeof(pMsg));

	if (lpInfo->btDraws == 0 || lpMsg->btCell >= JEWELBINGO_CELLS || lpMsg->btKind != lpInfo->btSequence[lpInfo->btDraws - 1] ||
		lpInfo->btCell[lpMsg->btCell] != lpMsg->btKind)
	{
		pMsg.btResult = 0xFF;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	lpInfo->btCell[lpMsg->btCell] |= JEWELBINGO_MATCHED;
	lpInfo->wJewelScore += this->m_iJewelScore;
	lpInfo->btDraws--;
	this->CheckLines(lpInfo);

	this->FillPlay(lpInfo, &pMsg);
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (lpInfo->btDraws == 0)
	{
		this->SetState(aIndex, JEWELBINGO_STATE_REWARD);
	}
}

// dump 1404E9CD0: Gremory Case reward (type 17) by the total score, (14,408)..(14,411)
void CJewelBingoMng::CGReqGetReward(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	JEWELBINGO_INFO * lpInfo = &lpObj->m_PlayerData->m_JewelBingoInfo;

	if (lpInfo->btState != JEWELBINGO_STATE_REWARD)
	{
		g_Log.Add("[JewelBingo][%s][%s] Game State not set to GAME_STATE_REWARD Current State:[%d]", lpObj->AccountID, lpObj->Name, lpInfo->btState);
		return;
	}

	int iScore = lpInfo->wLuckyLineScore + lpInfo->wLineScore + lpInfo->wJewelScore;
	int iItemCode = ITEMGET(14,411);

	if (iScore < this->m_iRewardScore[2])
	{
		iItemCode = (iScore < this->m_iRewardScore[1]) ? ((iScore < this->m_iRewardScore[0]) ? ITEMGET(14,408) : ITEMGET(14,409)) : ITEMGET(14,410);
	}

	_stGremoryCaseItem stItem;

	stItem.btStorageType = GC_STORAGE_CHARACTER;
	stItem.btRewardSource = GC_REWARD_EVENT_ITEMS;
	stItem.wItemID = iItemCode;
	stItem.btItemDurability = 1;
	g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS));	// dump 14043A280 at 1404E9D5C

	g_Log.Add("[JewelBingo][%s][%s] Reward Score:[%d] Item:(%d,%d)", lpObj->AccountID, lpObj->Name, iScore, iItemCode >> 9, iItemCode & 0x1FF);

	this->SetState(aIndex, JEWELBINGO_STATE_END);
}

// dump 1404E9460 (event inventory open, type 9)
void CJewelBingoMng::GCSendState(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	PMSG_JEWELBINGO_STATE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x10, sizeof(pMsg));
	pMsg.btState = gObj[aIndex].m_PlayerData->m_JewelBingoInfo.btState;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
