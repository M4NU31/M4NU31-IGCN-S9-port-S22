//////////////////////////////////////////////////////////////////////
// BaseBallMng.cpp
#include "stdafx.h"
#include "BaseBallMng.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "ProtocolCodes.h"
#include "GremoryCase.h"
#include "LargeRand.h"
#include "configread.h"
#include "NewPVP.h"

CBaseBallMng g_BaseBallMng;

static_assert(sizeof(PMSG_BASEBALL_INFO) == 34, "PMSG_BASEBALL_INFO must be 34 bytes");
static_assert(sizeof(PMSG_BASEBALL_RESULT) == 22, "PMSG_BASEBALL_RESULT must be 22 bytes");

CBaseBallMng::CBaseBallMng()
{
	this->m_bEnable = false;
	this->m_iRewardScore[0] = 300;
	this->m_iRewardScore[1] = 450;
}

CBaseBallMng::~CBaseBallMng()
{
}

// dump 1402F0230
void CBaseBallMng::Load(LPSTR szFile)
{
	this->m_bEnable = GetPrivateProfileInt("NumericBaseBall", "EventEnable", 0, szFile) != 0;
	this->m_iRewardScore[0] = GetPrivateProfileInt("NumericBaseBall", "RewardScore_Second", 300, szFile);
	this->m_iRewardScore[1] = GetPrivateProfileInt("NumericBaseBall", "RewardScore_Third", 450, szFile);
}

// dump 1402F0180
void CBaseBallMng::InitInfo(BASEBALL_INFO * lpInfo)
{
	lpInfo->btState = BASEBALL_STATE_NONE;
	lpInfo->wScore = 0;
	memset(lpInfo->btAnswer, 0xFF, sizeof(lpInfo->btAnswer));
	memset(lpInfo->btBoard, 0xFF, sizeof(lpInfo->btBoard));
	memset(lpInfo->btStrike, 0xFF, sizeof(lpInfo->btStrike));
	memset(lpInfo->btBall, 0xFF, sizeof(lpInfo->btBall));
	lpInfo->iLeft = BASEBALL_BOARD;
}

// dump 1402F1030 (same window checks as the other mini-games)
bool CBaseBallMng::CheckUser(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use == 1 && (lpObj->m_IfState.type == 3 || lpObj->m_IfState.type == 6 || lpObj->m_IfState.type == 7 ||
		lpObj->m_IfState.type == 12 || lpObj->m_IfState.type == 20 || lpObj->m_IfState.type == 22 || lpObj->m_IfState.type == 23 ||
		lpObj->m_IfState.type == 24 || lpObj->m_IfState.type == 25))
	{
		g_Log.Add("[BaseBall][Error] [%s][%s] : not event time", lpObj->AccountID, lpObj->Name);
		return false;
	}

	// dump 1402F10EF..1402F1173: a user leaving the game, a duel observer (14055B2B0) or a user moving to another map server
	// (no personal store / chaos box check in the dump)
	if (lpObj->CloseType != -1)
	{
		g_Log.Add("[%s][%s][BaseBall] CloseType return %s %d", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return false;
	}

	if (g_NewPVP.IsObserver(*lpObj) != 0)
	{
		return false;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_State == 32 || lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[BaseBall] MapServerMove User. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return false;
	}

	return true;
}

// dump 1402F02F0 (event inventory open, type 11)
void CBaseBallMng::GCSendInfo(int aIndex)
{
	if (this->CheckUser(aIndex) == false)
	{
		return;
	}

	BASEBALL_INFO * lpInfo = &gObj[aIndex].m_PlayerData->m_BaseBallInfo;
	PMSG_BASEBALL_INFO pMsg;

	memset(&pMsg, 0xFF, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x2A, sizeof(pMsg));
	pMsg.btPad = 0;
	pMsg.wScore = 0;

	if (lpInfo->btState != BASEBALL_STATE_NONE)
	{
		pMsg.btState = 2;
		pMsg.wScore = lpInfo->wScore;
		memcpy(pMsg.btStrike, lpInfo->btStrike, sizeof(pMsg.btStrike));
		memcpy(pMsg.btBall, lpInfo->btBall, sizeof(pMsg.btBall));
		memcpy(pMsg.btBoard, lpInfo->btBoard, sizeof(pMsg.btBoard));
	}
	else
	{
		pMsg.btState = 1;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1402F04C0: the event card (14,216) starts the game with 3 different digits
void CBaseBallMng::CGReqStart(int aIndex)
{
	if (this->m_bEnable == false || this->CheckUser(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BASEBALL_INFO * lpInfo = &lpObj->m_PlayerData->m_BaseBallInfo;

	if (lpInfo->btState != BASEBALL_STATE_NONE)
	{
		return;
	}

	PMSG_BASEBALL_START pMsg;
	int iPos = -1;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x35, sizeof(pMsg));

	for (int i = 0; i < EVENT_INVENTORY_SIZE; i++)
	{
		if (lpObj->pEventInventory[i].IsItem() == TRUE && lpObj->pEventInventory[i].m_Type == BASEBALL_CARD)
		{
			iPos = i;
			break;
		}
	}

	if (iPos == -1)
	{
		pMsg.btResult = 14;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		g_Log.Add("[%s][%s][BaseBall] Event Start Fail (0)", lpObj->AccountID, lpObj->Name);
		return;
	}

	g_Log.Add("[%s][%s][BaseBall] Event Card register success (%I64d)", lpObj->AccountID, lpObj->Name, lpObj->pEventInventory[iPos].m_Number);

	gObjEventInventoryDeleteItem(aIndex, iPos);
	GSProtocol.GCEventInventoryItemDeleteSend(aIndex, iPos, 1);

	pMsg.btResult = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	this->InitInfo(lpInfo);

	// dump 1402F0C30
	int iCount = 0;

	while (iCount < BASEBALL_DIGITS)
	{
		BYTE btDigit = GetLargeRand() % 10;
		bool bUsed = false;

		for (int i = 0; i < iCount; i++)
		{
			if (lpInfo->btAnswer[i] == btDigit)
			{
				bUsed = true;
			}
		}

		if (bUsed == false)
		{
			lpInfo->btAnswer[iCount++] = btDigit;
		}
	}

	lpInfo->iLeft = BASEBALL_BOARD;
	lpInfo->btState = BASEBALL_STATE_PLAY;
}

// dump 1402F0CE0: the board of the client has one new number; 0 invalid, 1 ok, 2 home-run
int CBaseBallMng::Click(int aIndex, BASEBALL_INFO * lpInfo, LPBYTE lpBoard)
{
	int iPos = 0;

	while (iPos < BASEBALL_BOARD && lpInfo->btBoard[iPos] == lpBoard[iPos])
	{
		iPos++;
	}

	if (iPos >= BASEBALL_BOARD)
	{
		return 0;
	}

	int iRow = iPos / BASEBALL_DIGITS;
	BYTE btNumber = lpBoard[iPos];

	g_Log.Add("[%s][%s][BaseBall] Ball Pos:%d/%d Number:%d", gObj[aIndex].AccountID, gObj[aIndex].Name, iRow, iPos % BASEBALL_DIGITS, btNumber);

	for (int i = 0; i < BASEBALL_DIGITS; i++)
	{
		if (lpInfo->btBoard[iRow * BASEBALL_DIGITS + i] == btNumber)
		{
			return 0;
		}
	}

	lpInfo->btBoard[iPos] = btNumber;
	lpInfo->iLeft--;

	BYTE * lpRow = &lpInfo->btBoard[iRow * BASEBALL_DIGITS];

	for (int i = 0; i < BASEBALL_DIGITS; i++)
	{
		if (lpRow[i] == 0xFF)
		{
			return 1;
		}
	}

	int iStrike = 0;
	int iBall = 0;

	for (int i = 0; i < BASEBALL_DIGITS; i++)
	{
		if (lpRow[i] == lpInfo->btAnswer[i])
		{
			iStrike++;
		}
		else if (lpRow[i] == lpInfo->btAnswer[(i + 1) % 3] || lpRow[i] == lpInfo->btAnswer[(i + 2) % 3])
		{
			iBall++;
		}
	}

	g_Log.Add("[%s][%s][BaseBall] Strike:%d Ball:%d", gObj[aIndex].AccountID, gObj[aIndex].Name, iStrike, iBall);

	lpInfo->btStrike[iRow] = iStrike;
	lpInfo->btBall[iRow] = iBall;

	if (iStrike != BASEBALL_DIGITS)
	{
		lpInfo->wScore += 10 * (iBall + 4 * iStrike);
		return 1;
	}

	static const int s_HomeRun[BASEBALL_ROWS] = { 600, 500, 400, 320, 285 };

	lpInfo->wScore += s_HomeRun[iRow];
	return 2;
}

// dump 1402F0900: Gremory Case reward (type 17), (14,423)..(14,425)
void CBaseBallMng::EndGame(int aIndex, BASEBALL_INFO * lpInfo)
{
	LPOBJ lpObj = &gObj[aIndex];
	PMSG_BASEBALL_RESULT pMsg;

	g_Log.Add("[%s][%s][BaseBall][Result] Score:%d Numbers:%d/%d/%d", lpObj->AccountID, lpObj->Name, lpInfo->wScore, lpInfo->btAnswer[0],
		lpInfo->btAnswer[1], lpInfo->btAnswer[2]);

	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x28, sizeof(pMsg));
	pMsg.btResult = lpInfo->btState;
	memcpy(pMsg.btStrike, lpInfo->btStrike, sizeof(pMsg.btStrike));
	memcpy(pMsg.btBall, lpInfo->btBall, sizeof(pMsg.btBall));
	memcpy(pMsg.btAnswer, lpInfo->btAnswer, sizeof(pMsg.btAnswer));
	pMsg.wState = lpInfo->btState;
	pMsg.wScore = lpInfo->wScore;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	int iItemCode = ITEMGET(14,424);

	if (lpInfo->wScore < this->m_iRewardScore[0])
	{
		iItemCode = ITEMGET(14,423);
	}
	else if (lpInfo->wScore > this->m_iRewardScore[1])
	{
		iItemCode = ITEMGET(14,425);
	}

	_stGremoryCaseItem stItem;

	stItem.btStorageType = GC_STORAGE_CHARACTER;
	stItem.btRewardSource = GC_REWARD_EVENT_ITEMS;
	stItem.wItemID = iItemCode;
	stItem.btItemDurability = 1;
	g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS));	// dump 1402F0B15 (Use Type 17)

	g_Log.Add("[%s][%s][BaseBall] Event Reward Result [Point : %d]", lpObj->AccountID, lpObj->Name, lpInfo->wScore);

	this->InitInfo(lpInfo);
}

// dump 1402F0710
void CBaseBallMng::CGReqClick(PMSG_REQ_BASEBALL_CLICK * lpMsg, int aIndex)
{
	if (this->CheckUser(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BASEBALL_INFO * lpInfo = &lpObj->m_PlayerData->m_BaseBallInfo;

	if (lpInfo->btState != BASEBALL_STATE_PLAY)
	{
		return;
	}

	int iResult = this->Click(aIndex, lpInfo, lpMsg->btBoard);

	if (iResult == 0)
	{
		return;
	}

	if (iResult == 2)
	{
		g_Log.Add("[%s][%s][BaseBall][LBClick] Result: Home-Run", lpObj->AccountID, lpObj->Name);
		lpInfo->btState = BASEBALL_STATE_HOMERUN;
		this->EndGame(aIndex, lpInfo);
		return;
	}

	if (lpInfo->iLeft <= 0)
	{
		lpInfo->btState = BASEBALL_STATE_OUT;
		this->EndGame(aIndex, lpInfo);
		return;
	}

	PMSG_BASEBALL_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x05, sizeof(pMsg));
	pMsg.btResult = 0;
	memcpy(pMsg.btStrike, lpInfo->btStrike, sizeof(pMsg.btStrike));
	memcpy(pMsg.btBall, lpInfo->btBall, sizeof(pMsg.btBall));
	memset(pMsg.btAnswer, 0xFF, sizeof(pMsg.btAnswer));
	pMsg.wState = lpInfo->btState;
	pMsg.wScore = lpInfo->wScore;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
