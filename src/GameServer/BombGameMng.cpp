//////////////////////////////////////////////////////////////////////
// BombGameMng.cpp
#include "stdafx.h"
#include "BombGameMng.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "ProtocolCodes.h"
#include "GremoryCase.h"
#include "configread.h"
#include "PeriodItemEx.h"

CBombGameMng g_BombGameMng;

static_assert(sizeof(PMSG_BOMBGAME_BOARD) == 11, "PMSG_BOMBGAME_BOARD must be 11 bytes");
static_assert(sizeof(PMSG_BOMBGAME_END) == 18, "PMSG_BOMBGAME_END must be 18 bytes");
static_assert(sizeof(SDHP_BOMBGAME_SCORE) == 32, "SDHP_BOMBGAME_SCORE must be 32 bytes");

// dump 1402FCB00 (defaults)
CBombGameMng::CBombGameMng()
{
	this->m_bEnable = true;
	this->m_iRows = 6;
	this->m_iCols = 8;
	this->m_iBombCount = 11;
	this->m_iPointClear = 500;
	this->m_iPointNumber = 10;
	this->m_iPointCorrectMark = 50;
	this->m_iPointWrongMark = 20;
	this->m_iPointStepOnBomb = 50;
}

CBombGameMng::~CBombGameMng()
{
}

// dump 1402FCBF0
void CBombGameMng::Load(LPSTR szFile)
{
	this->m_vtReward.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load error: %s", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("BombGame");
	pugi::xml_node board = main.child("GameBoard");
	pugi::xml_node point = main.child("PointPer");

	this->m_bEnable = main.attribute("Enable").as_bool(false);	// dump 1406EA4F0 (pugi as_bool)
	this->m_iCols = board.attribute("SizeX").as_int(0);
	this->m_iRows = board.attribute("SizeY").as_int(0);
	this->m_iBombCount = board.attribute("BombsCount").as_int(0);

	// the dump checks only > 10; the sizes <= 0 are a local guard (rand() % 0 in PlaceBombs, cells out of the board)
	if (this->m_iCols > BOMBGAME_MAX_SIZE || this->m_iRows > BOMBGAME_MAX_SIZE || this->m_iCols <= 0 || this->m_iRows <= 0)
	{
		g_Log.MsgBox("[BombGame] Error: Wrong Size of Board X:%d Y:%d", this->m_iCols, this->m_iRows);
		this->m_iRows = 6;
		this->m_iCols = 8;
	}

	if (this->m_iBombCount > this->m_iRows * this->m_iCols - 1)
	{
		g_Log.MsgBox("[BombGame] Error: BombsCount > Board Size (%d)", this->m_iBombCount);
		this->m_iBombCount = 1;
	}
	else if (this->m_iBombCount < 1)
	{
		g_Log.MsgBox("[BombGame] Error: BombsCount < 1 (%d)", this->m_iBombCount);
		this->m_iBombCount = 11;
	}

	this->m_iPointClear = point.attribute("Clear").as_int(0);
	this->m_iPointNumber = point.attribute("NumberMatch").as_int(0);
	this->m_iPointCorrectMark = point.attribute("CorrectBombCard").as_int(0);
	this->m_iPointWrongMark = point.attribute("BombCardFailure").as_int(0);
	this->m_iPointStepOnBomb = point.attribute("StepOnBomb").as_int(0);

	for (pugi::xml_node score = main.child("RewardSettings").child("Score"); score; score = score.next_sibling())
	{
		BOMBGAME_REWARD Reward;

		Reward.iMinPoint = score.attribute("MinPoint").as_int(0);
		Reward.iMaxPoint = (strcmp(score.attribute("MaxPoint").as_string(""), "MAX") == 0) ? 65000 : score.attribute("MaxPoint").as_int(0);
		Reward.iItemCode = ItemGetNumberMake(score.attribute("ItemCat").as_int(0), score.attribute("ItemIndex").as_int(0));	// dump 1406BBBA0

		if (Reward.iItemCode == -1)
		{
			g_Log.MsgBox("[BombGame] Error: Wrong Reward (%d - %d)", Reward.iMinPoint, Reward.iMaxPoint);
			continue;
		}

		this->m_vtReward.push_back(Reward);
	}
}

// dump 1402FC030
void CBombGameMng::InitInfo(BOMBGAME_INFO * lpInfo)
{
	memset(lpInfo, 0, sizeof(BOMBGAME_INFO));
	lpInfo->btState = BOMBGAME_STATE_STANDBY;

	for (int r = 0; r < BOMBGAME_MAX_SIZE; r++)
	{
		for (int c = 0; c < BOMBGAME_MAX_SIZE; c++)
		{
			lpInfo->Cell[r][c].btIndex = 0xFF;
		}
	}
}

// dump 1402FCA00 / 1402FCA60
void CBombGameMng::StartGame(BOMBGAME_INFO * lpInfo)
{
	this->InitInfo(lpInfo);
	lpInfo->bFirstMove = true;
	lpInfo->iRows = this->m_iRows;
	lpInfo->iCols = this->m_iCols;
	lpInfo->iBombCount = this->m_iBombCount;
	lpInfo->iLeftBombs = this->m_iBombCount;

	int iIndex = 0;

	for (int r = 0; r < lpInfo->iRows; r++)
	{
		for (int c = 0; c < lpInfo->iCols; c++)
		{
			lpInfo->Cell[r][c].btIndex = iIndex++;
		}
	}

	lpInfo->btState = BOMBGAME_STATE_PLAYING;
}

// dump 1402FC0C0: the bombs are placed on the first move, never on the opened cell
void CBombGameMng::PlaceBombs(BOMBGAME_INFO * lpInfo, int iSafeCell)
{
	int iLeft = lpInfo->iBombCount;

	while (iLeft > 0)
	{
		int r = rand() % lpInfo->iRows;
		int c = rand() % lpInfo->iCols;
		BOMBGAME_CELL * lpCell = &lpInfo->Cell[r][c];

		if (lpCell->btValue == BOMBGAME_BOMB || lpCell->btIndex == iSafeCell)
		{
			continue;
		}

		lpCell->btValue = BOMBGAME_BOMB;
		iLeft--;

		for (int nr = r - 1; nr <= r + 1; nr++)
		{
			for (int nc = c - 1; nc <= c + 1; nc++)
			{
				if (nr >= 0 && nc >= 0 && nr < lpInfo->iRows && nc < lpInfo->iCols && lpInfo->Cell[nr][nc].btValue != BOMBGAME_BOMB)
				{
					lpInfo->Cell[nr][nc].btValue++;
				}
			}
		}
	}
}

// dump 1402FC820
BOMBGAME_CELL * CBombGameMng::FindCell(BOMBGAME_INFO * lpInfo, int iCell, int & iRow, int & iCol)
{
	for (int r = 0; r < lpInfo->iRows; r++)
	{
		for (int c = 0; c < lpInfo->iCols; c++)
		{
			if (lpInfo->Cell[r][c].btIndex == iCell)
			{
				iRow = r;
				iCol = c;
				return &lpInfo->Cell[r][c];
			}
		}
	}

	return NULL;
}

// dump 1402FC8B0: every closed cell is a marked bomb
bool CBombGameMng::IsCleared(BOMBGAME_INFO * lpInfo)
{
	int iMarkedBombs = 0;
	int iOthers = 0;

	for (int r = 0; r < lpInfo->iRows; r++)
	{
		for (int c = 0; c < lpInfo->iCols; c++)
		{
			BOMBGAME_CELL * lpCell = &lpInfo->Cell[r][c];

			if (lpCell->bOpen == true)
			{
				continue;
			}

			if (lpCell->btValue == BOMBGAME_BOMB && lpCell->bMark == true)
			{
				iMarkedBombs++;
			}
			else
			{
				iOthers++;
			}
		}
	}

	return iMarkedBombs == lpInfo->iBombCount && iOthers == 0;
}

// dump 1402FC370: -1 invalid, 0 opened, 1 cleared, 2 bomb; a cell without near bombs opens its neighbours
int CBombGameMng::OpenCell(BOMBGAME_INFO * lpInfo, int iCell, int & iScore)
{
	int r, c;
	BOMBGAME_CELL * lpCell = this->FindCell(lpInfo, iCell, r, c);

	if (lpCell == NULL || lpCell->bOpen == true || lpCell->bMark == true)
	{
		return -1;
	}

	lpCell->bOpen = true;

	if (lpCell->btValue == BOMBGAME_BOMB)
	{
		return 2;
	}

	iScore += lpCell->btValue;
	lpInfo->iNumberScore += lpCell->btValue;

	if (this->IsCleared(lpInfo) == true)
	{
		return 1;
	}

	if (lpCell->btValue == 0)
	{
		static const int s_Near[8][2] = { { -1, 0 }, { 1, 0 }, { 0, 1 }, { 0, -1 }, { -1, 1 }, { -1, -1 }, { 1, 1 }, { 1, -1 } };

		for (int i = 0; i < 8; i++)
		{
			int nr = r + s_Near[i][0];
			int nc = c + s_Near[i][1];

			if (nr >= 0 && nc >= 0 && nr < lpInfo->iRows && nc < lpInfo->iCols && lpInfo->Cell[nr][nc].btValue != BOMBGAME_BOMB)
			{
				if (this->OpenCell(lpInfo, lpInfo->Cell[nr][nc].btIndex, iScore) == 1)
				{
					return 1;
				}
			}
		}
	}

	return 0;
}

// dump 1402FC6A0: 1 marked, 0 unmarked, -1 fail
int CBombGameMng::MarkCell(BOMBGAME_INFO * lpInfo, int iCell, int & iLeft)
{
	int r, c;
	BOMBGAME_CELL * lpCell = this->FindCell(lpInfo, iCell, r, c);

	if (lpCell == NULL || lpCell->bOpen == true)
	{
		return -1;
	}

	if (lpCell->bMark == true)
	{
		if (lpInfo->iLeftBombs < lpInfo->iBombCount)
		{
			lpCell->bMark = false;
			iLeft = ++lpInfo->iLeftBombs;
			return 0;
		}
	}
	else if (lpInfo->iLeftBombs > 0)
	{
		lpCell->bMark = true;
		iLeft = --lpInfo->iLeftBombs;
		return 1;
	}

	return -1;
}

// dump 1402FC220: (index, value) of the opened cells (and 0xFE for the marked ones)
int CBombGameMng::GetCells(BOMBGAME_INFO * lpInfo, LPBYTE lpOut, bool bMarked)
{
	int iCount = 0;

	for (int r = 0; r < lpInfo->iRows; r++)
	{
		for (int c = 0; c < lpInfo->iCols; c++)
		{
			BOMBGAME_CELL * lpCell = &lpInfo->Cell[r][c];

			if ((lpCell->bOpen == true || lpCell->bMark == true) && (bMarked == true || lpCell->bMark == false))
			{
				lpOut[iCount * 2] = lpCell->btIndex;
				lpOut[iCount * 2 + 1] = (lpCell->bMark == true) ? 0xFE : lpCell->btValue;
				iCount++;
			}
		}
	}

	return iCount;
}

void CBombGameMng::SendSimple(int aIndex, BYTE btSub, BYTE btResult)
{
	PMSG_BOMBGAME_RESULT_SIMPLE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, btSub, sizeof(pMsg));
	pMsg.btResult = btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump GCSendBombGameInfo 1402FDF90
void CBombGameMng::SendInfo(int aIndex, BOMBGAME_INFO * lpInfo)
{
	BYTE btBuff[256 + sizeof(PMSG_BOMBGAME_INFO)];
	PMSG_BOMBGAME_INFO * lpMsg = (PMSG_BOMBGAME_INFO *)btBuff;
	int iCount = 0;

	memset(btBuff, 0, sizeof(btBuff));

	if (this->m_bEnable == true && lpInfo->btState == BOMBGAME_STATE_PLAYING)
	{
		iCount = this->GetCells(lpInfo, &btBuff[sizeof(PMSG_BOMBGAME_INFO)], true);
		lpMsg->btState = lpInfo->btState;
		lpMsg->btLeftBombs = lpInfo->iLeftBombs;
		lpMsg->wNumberScore = this->m_iPointNumber * lpInfo->iNumberScore;
	}
	else if (this->m_bEnable == true)
	{
		lpMsg->btState = lpInfo->btState;
		lpMsg->btLeftBombs = this->m_iBombCount;
	}

	int iSize = sizeof(PMSG_BOMBGAME_INFO) + iCount * 2;

	PHeadSubSetB(btBuff, S2C_EVENT_INVENTORY, 0x18, iSize);
	lpMsg->wCount = iCount;
	IOCP.DataSend(aIndex, btBuff, iSize);
}

// dump 1402FE140: score of the game and the marked cells (5 = bomb, 1 = no bomb)
void CBombGameMng::SendEnd(int aIndex, BOMBGAME_INFO * lpInfo)
{
	int iCorrect = 0;
	int iWrong = 0;
	BYTE btBuff[256 + sizeof(PMSG_BOMBGAME_END)];
	PMSG_BOMBGAME_END * lpMsg = (PMSG_BOMBGAME_END *)btBuff;
	int iCount = 0;

	memset(btBuff, 0, sizeof(btBuff));

	for (int r = 0; r < lpInfo->iRows; r++)
	{
		for (int c = 0; c < lpInfo->iCols; c++)
		{
			BOMBGAME_CELL * lpCell = &lpInfo->Cell[r][c];

			if (lpCell->bMark == true)
			{
				btBuff[sizeof(PMSG_BOMBGAME_END) + iCount * 2] = lpCell->btIndex;
				btBuff[sizeof(PMSG_BOMBGAME_END) + iCount * 2 + 1] = (lpCell->btValue == BOMBGAME_BOMB) ? 5 : 1;
				iCount++;

				if (lpCell->btValue == BOMBGAME_BOMB)
				{
					iCorrect++;
				}
				else
				{
					iWrong++;
				}
			}
		}
	}

	bool bCleared = this->IsCleared(lpInfo);
	int iNumber = (WORD)(lpInfo->iNumberScore * this->m_iPointNumber);
	int iCorrectScore = (WORD)(iCorrect * this->m_iPointCorrectMark);
	int iWrongScore = (WORD)(iWrong * this->m_iPointWrongMark);
	int iExplodeScore = (WORD)((lpInfo->bSuccess == false ? 1 : 0) * this->m_iPointStepOnBomb);
	int iClearScore = (WORD)((bCleared ? 1 : 0) * this->m_iPointClear);
	int iTotal = iNumber + iCorrectScore - iWrongScore - iExplodeScore + iClearScore;

	if (iTotal < 0)
	{
		iTotal = 0;
	}

	lpInfo->iScore = iTotal;

	g_Log.Add("[BombGame][%s][%s] Result: Success:[%d] TotalScore:[%d] NumberScore:[%d] SuccessMark:[%d] FailedMark:[-%d] ExplodeBomb:[-%d] ClearScore:[%d]",
		gObj[aIndex].AccountID, gObj[aIndex].Name, bCleared ? 0 : 1, iTotal, iNumber, iCorrectScore, iWrongScore, iExplodeScore, iClearScore);

	int iSize = sizeof(PMSG_BOMBGAME_END) + iCount * 2;

	PHeadSubSetB(btBuff, S2C_EVENT_INVENTORY, 0x2B, iSize);
	lpMsg->btFail = bCleared ? 0 : 1;
	lpMsg->btCount = iCount;
	lpMsg->wNumberScore = iNumber;
	lpMsg->wCorrectMark = iCorrectScore;
	lpMsg->wWrongMark = iWrongScore;
	lpMsg->wExplode = iExplodeScore;
	lpMsg->wClear = iClearScore;
	lpMsg->wTotal = iTotal;
	IOCP.DataSend(aIndex, btBuff, iSize);
}

// state checks of the requests (text 556 with a personal store or a mix)
bool CBombGameMng::CheckUser(LPOBJ lpObj, const char * szFunc)
{
	if (lpObj->Type != OBJ_USER || lpObj->CloseType != -1)
	{
		return false;
	}

	if (lpObj->m_IfState.use == 1 && (lpObj->m_IfState.type == 3 || lpObj->m_IfState.type == 7 || lpObj->m_IfState.type == 6 ||
		lpObj->m_IfState.type == 12 || lpObj->m_IfState.type == 20 || lpObj->m_IfState.type == 22 || lpObj->m_IfState.type == 23 ||
		lpObj->m_IfState.type == 24 || lpObj->m_IfState.type == 25))
	{
		g_Log.Add("[BombGame][Error] [%s][%s] : not event time", lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true || lpObj->ChaosLock == TRUE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,556), lpObj->m_Index, 1);
		g_Log.Add("[BombGame][Error] [%s][%s] : %s while PShop is opened", lpObj->AccountID, lpObj->Name, szFunc);
		return false;
	}

	return true;
}

// dump 1402FD060: event inventory window
void CBombGameMng::CGReqOpen(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckUser(lpObj, "Open Event Inventory") == false)
	{
		return;
	}

	BOMBGAME_INFO * lpInfo = &lpObj->m_PlayerData->m_BombGameInfo;
	PMSG_BOMBGAME_BOARD pBoard;

	// dump 1402FDEF0 (C3:3C send, inline): the seconds left of the event inventory (GetLeftDate of the event end time,
	// 1402FDF38), big endian, as the other event windows (140610D41 / 14053206B)
	time_t tmEndTime;
	SystemTimeToUnixTime(&g_ConfigRead.data.common.EventEndDate, &tmEndTime);
	DWORD dwLeftTime = (DWORD)g_PeriodItemEx.GetLeftDate(tmEndTime);

	PHeadSubSetB((LPBYTE)&pBoard, S2C_EVENT_INVENTORY, 0x3C, sizeof(pBoard));
	pBoard.btTime[0] = SET_NUMBERH(SET_NUMBERHW(dwLeftTime));
	pBoard.btTime[1] = SET_NUMBERL(SET_NUMBERHW(dwLeftTime));
	pBoard.btTime[2] = SET_NUMBERH(SET_NUMBERLW(dwLeftTime));
	pBoard.btTime[3] = SET_NUMBERL(SET_NUMBERLW(dwLeftTime));
	pBoard.btCols = this->m_iCols;
	pBoard.btRows = this->m_iRows;
	pBoard.btBombs = this->m_iBombCount;
	IOCP.DataSend(aIndex, (LPBYTE)&pBoard, sizeof(pBoard));

	if (lpInfo->btState == BOMBGAME_STATE_PLAYING)
	{
		g_Log.Add("[BombGame] [%s][%s] Game continue LeftBomb:[%d] NumScore:[%d]", lpObj->AccountID, lpObj->Name, lpInfo->iLeftBombs,
			this->m_iPointNumber * lpInfo->iNumberScore);
	}

	this->SendInfo(aIndex, lpInfo);
	g_Log.Add("[BombGame] [%s][%s] : Bomb Game Open", lpObj->AccountID, lpObj->Name);
}

// dump 1402FD2E0: the Bomb Game card of the event inventory is used
void CBombGameMng::CGReqStart(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bEnable == false || this->CheckUser(lpObj, "BombGame Start") == false)
	{
		return;
	}

	BOMBGAME_INFO * lpInfo = &lpObj->m_PlayerData->m_BombGameInfo;

	if (lpInfo->btState != BOMBGAME_STATE_STANDBY)
	{
		g_Log.Add("[BombGame][Error] State != BOMBGAME_STATE_STANDBY [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	int iPos = -1;

	for (int i = 0; i < EVENT_INVENTORY_SIZE; i++)
	{
		if (lpObj->pEventInventory[i].IsItem() == TRUE && lpObj->pEventInventory[i].m_Type == BOMBGAME_CARD)
		{
			iPos = i;
			break;
		}
	}

	if (iPos == -1)
	{
		g_Log.Add("[%s][%s][Bomb Game] Event Start Fail (0)", lpObj->AccountID, lpObj->Name);
		this->SendSimple(aIndex, 0x29, 1);
		return;
	}

	g_Log.Add("[%s][%s][Bomb Game] Event Card register success (%I64d)", lpObj->AccountID, lpObj->Name, lpObj->pEventInventory[iPos].m_Number);

	gObjEventInventoryDeleteItem(aIndex, iPos);
	GSProtocol.GCEventInventoryItemDeleteSend(aIndex, iPos, 1);

	this->StartGame(lpInfo);
	this->SendSimple(aIndex, 0x29, 0);

	g_Log.Add("[%s][%s][Bomb Game] Event Start Width:[%d] Height:[%d] BombCount:[%d]", lpObj->AccountID, lpObj->Name, this->m_iCols,
		this->m_iRows, this->m_iBombCount);
}

// dump CGReqBombGameOpenCell 1402FD670
void CBombGameMng::CGReqOpenCell(PMSG_BOMBGAME_CELL_REQ * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BOMBGAME_INFO * lpInfo = &lpObj->m_PlayerData->m_BombGameInfo;

	if (lpInfo->btState != BOMBGAME_STATE_PLAYING)
	{
		g_Log.Add("[BombGame][Error] State != BOMBGAME_STATE_PLAYING [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpInfo->bFirstMove == true)
	{
		this->PlaceBombs(lpInfo, lpMsg->btCell);
		lpInfo->bFirstMove = false;
	}

	int iScore = 0;
	int iResult = this->OpenCell(lpInfo, lpMsg->btCell, iScore);

	if (iResult == -1)
	{
		g_Log.Add("[BombGame][Error] Result == -1 Cell:[%d] [%s][%s]", lpMsg->btCell, lpObj->AccountID, lpObj->Name);
		return;
	}

	BYTE btBuff[256 + sizeof(PMSG_BOMBGAME_OPEN)];
	PMSG_BOMBGAME_OPEN * lpOpen = (PMSG_BOMBGAME_OPEN *)btBuff;
	int iCount = 0;
	int iPoint = this->m_iPointNumber * iScore;

	memset(btBuff, 0, sizeof(btBuff));

	if (iResult == 2)
	{
		lpInfo->btState = BOMBGAME_STATE_END;
		lpInfo->bSuccess = false;
		g_Log.Add("[BombGame][%s][%s] Event Result: Fail CellIndex:[%d]", lpObj->AccountID, lpObj->Name, lpMsg->btCell);
	}
	else
	{
		if (iResult == 1)
		{
			lpInfo->btState = BOMBGAME_STATE_END;
			lpInfo->bSuccess = true;
			g_Log.Add("[BombGame][%s][%s] Event Result: Success", lpObj->AccountID, lpObj->Name);
		}

		iCount = this->GetCells(lpInfo, &btBuff[sizeof(PMSG_BOMBGAME_OPEN)], false);
	}

	int iSize = sizeof(PMSG_BOMBGAME_OPEN) + iCount * 2;

	PHeadSubSetB(btBuff, S2C_EVENT_INVENTORY, 0x31, iSize);
	lpOpen->btCell = lpMsg->btCell;
	lpOpen->btScoreH = HIBYTE(iPoint);
	lpOpen->btScoreL = LOBYTE(iPoint);
	lpOpen->btCount = iCount;
	IOCP.DataSend(aIndex, btBuff, iSize);

	if (iResult == 1 || iResult == 2)
	{
		this->SendEnd(aIndex, lpInfo);
	}
}

// dump CGReqBombGameMarkBomb 1402FD9C0
void CBombGameMng::CGReqMarkCell(PMSG_BOMBGAME_CELL_REQ * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BOMBGAME_INFO * lpInfo = &lpObj->m_PlayerData->m_BombGameInfo;

	if (lpInfo->btState != BOMBGAME_STATE_PLAYING)
	{
		g_Log.Add("[BombGame][Error] State != BOMBGAME_STATE_PLAYING [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpInfo->bFirstMove == true)
	{
		g_Log.Add("[BombGame][Error] FirstMove == true [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	PMSG_BOMBGAME_MARK pMsg;
	int iLeft = 0;
	int iResult = this->MarkCell(lpInfo, lpMsg->btCell, iLeft);

	PHeadSubSetB((LPBYTE)&pMsg, S2C_EVENT_INVENTORY, 0x43, sizeof(pMsg));
	pMsg.btCell = lpMsg->btCell;
	pMsg.btResult = (BYTE)iResult;
	pMsg.btLeftBombs = iLeft;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	g_Log.Add("[BombGame][%s][%s] Mark Cell Index:[%d] IsBomb:[%d] LeftBombs:[%d]", lpObj->AccountID, lpObj->Name, lpMsg->btCell, iResult, iLeft);

	if (this->IsCleared(lpInfo) == true)
	{
		g_Log.Add("[BombGame][%s][%s] Event Result: Success", lpObj->AccountID, lpObj->Name);
		lpInfo->btState = BOMBGAME_STATE_END;
		lpInfo->bSuccess = true;
		this->SendEnd(aIndex, lpInfo);
	}
}

// dump 1402FDBF0: Gremory Case reward (type 17, event items) by the score range, the score goes to T_BombGameScore
void CBombGameMng::CGReqGetReward(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BOMBGAME_INFO * lpInfo = &lpObj->m_PlayerData->m_BombGameInfo;

	if (lpInfo->btState != BOMBGAME_STATE_END)
	{
		g_Log.Add("[BombGame][Error] State != BOMBGAME_STATE_END [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	int iScore = lpInfo->iScore;

	for (std::vector<BOMBGAME_REWARD>::iterator It = this->m_vtReward.begin(); It != this->m_vtReward.end(); It++)
	{
		if (iScore >= It->iMinPoint && iScore <= It->iMaxPoint)
		{
			_stGremoryCaseItem stItem;

			stItem.btStorageType = GC_STORAGE_CHARACTER;
			stItem.btRewardSource = GC_REWARD_EVENT_ITEMS;
			stItem.wItemID = It->iItemCode;
			g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS));	// dump 14043A280 at 1402FDD59
			break;
		}
	}

	g_Log.Add("[BombGame][%s][%s] EndGame GetReward Score:[%d]", lpObj->AccountID, lpObj->Name, iScore);

	this->InitInfo(lpInfo);
	this->SendSimple(aIndex, 0x16, 0);

	SDHP_BOMBGAME_SCORE pScore;

	memset(&pScore, 0, sizeof(pScore));
	PHeadSubSetB((LPBYTE)&pScore, 0xE8, 0x10, sizeof(pScore));
	memcpy(pScore.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pScore.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pScore.iScore = iScore;
	wsDataCli.DataSend((char *)&pScore, sizeof(pScore));
}
