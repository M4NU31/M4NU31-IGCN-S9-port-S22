//////////////////////////////////////////////////////////////////////
// ItemBankMng.cpp
#include "stdafx.h"
#include "PersonalStore.h"
#include "GremoryCase.h"
#include "ItemBankMng.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "giocp.h"
#include "Lang.h"
#include "NewPVP.h"
#include "CollectItemCount.h"

CItemBankMng g_ItemBankMng;

#define ITEMBANK_RESULT_BUY_NEW			0
#define ITEMBANK_RESULT_BUY_UPGRADE		1
#define ITEMBANK_RESULT_OK				0	// store / withdraw done
#define ITEMBANK_RESULT_PARTIAL			1	// withdraw: more was asked than the bank holds, all of it was withdrawn
#define ITEMBANK_RESULT_INVALID_BANK	-1
#define ITEMBANK_RESULT_NOT_PURCHASED	-2	// store / withdraw
#define ITEMBANK_RESULT_NO_LEVEL		-2	// buy: upgrade level not found
#define ITEMBANK_RESULT_NO_BANK			-3	// buy: upgrade of a bank not bought
#define ITEMBANK_RESULT_BANK_EMPTY		-3	// withdraw
#define ITEMBANK_RESULT_NO_MONEY		-4
#define ITEMBANK_RESULT_NO_ITEM			-4	// store: not enough items in the inventory
#define ITEMBANK_RESULT_NO_UPGRADE		-3	// store: upgrade level of the bank not found
#define ITEMBANK_RESULT_NO_ATTRIBUTE	-5	// withdraw
#define ITEMBANK_RESULT_NO_SLOT			-5	// buy: the 300 slots are used
#define ITEMBANK_RESULT_LOWER_LEVEL		-6	// buy
#define ITEMBANK_RESULT_NO_SPACE		-6	// withdraw: inventory full
#define ITEMBANK_RESULT_UPGRADE_MONEY	-7

static BYTE ItemBankCoinType(int iCoinType)
{
	return (iCoinType < ITEM_BANK_COIN_ZEN || iCoinType > ITEM_BANK_COIN_RUUD) ? 0xFF : (BYTE)iCoinType;
}

CItemBankMng::CItemBankMng()
{
	this->m_bEnable = false;
}

CItemBankMng::~CItemBankMng()
{
}

void CItemBankMng::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_mapBank.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("ItemBank");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	for (pugi::xml_node bank = main.child("BankList").child("Bank"); bank; bank = bank.next_sibling("Bank"))
	{
		int iType = bank.attribute("Type").as_int(-1);

		if (iType < 0 || iType >= MAX_ITEM_BANK)
		{
			g_Log.MsgBox("[ItemBank] Invalid Bank Type %d", iType);
			continue;
		}

		ITEM_BANK_DATA Bank;

		Bank.bEnable = bank.attribute("Enable").as_bool(false);
		Bank.strName = bank.attribute("Name").as_string("");
		Bank.wItemType = ITEMGET(bank.attribute("ItemCat").as_int(0), bank.attribute("ItemIndex").as_int(0));
		Bank.btItemLevel = bank.attribute("ItemLevel").as_int(0);
		Bank.iBaseMaxItemCount = bank.attribute("BaseMaxItemCount").as_int(0);
		Bank.btPurchaseCoinType = ItemBankCoinType(bank.attribute("PurchaseCoinType").as_int(-1));
		Bank.iPurchasePrice = bank.attribute("PurchasePrice").as_int(0);

		pugi::xml_node withdraw = bank.child("Withdraw");

		Bank.btCommissionCoinType = ItemBankCoinType(withdraw.attribute("CommissionCoinType").as_int(-1));
		Bank.iCommissionValue = withdraw.attribute("CommissionValue").as_int(0);

		for (pugi::xml_node upgrade = bank.child("UpgradeList").child("Upgrade"); upgrade; upgrade = upgrade.next_sibling("Upgrade"))
		{
			ITEM_BANK_UPGRADE Upgrade;

			Upgrade.iLevel = upgrade.attribute("Level").as_int(0);
			Upgrade.iMaxItemCount = upgrade.attribute("MaxItemCount").as_int(0);
			Upgrade.btCoinType = ItemBankCoinType(upgrade.attribute("CoinType").as_int(-1));
			Upgrade.iPrice = upgrade.attribute("Price").as_int(0);

			Bank.mapUpgrade[Upgrade.iLevel] = Upgrade;
		}

		if (Bank.bEnable == false)
		{
			continue;
		}

		if (GetItemAttr(Bank.wItemType) == NULL)
		{
			g_Log.MsgBox("[ItemBank] Bank Type %d: Item Not Found (ItemID:%d)", iType, Bank.wItemType);
			continue;
		}

		this->m_mapBank[iType] = Bank;
	}

	g_Log.Add("[ItemBank] Loaded (Enable:%d, Banks:%d)", this->m_bEnable, this->m_mapBank.size());
}

ITEM_BANK_DATA * CItemBankMng::GetBank(int iType)
{
	std::map<int, ITEM_BANK_DATA>::iterator It = this->m_mapBank.find(iType);

	return (It != this->m_mapBank.end()) ? &It->second : NULL;
}

ITEM_BANK_UPGRADE * CItemBankMng::GetUpgrade(int iType, int iLevel)
{
	ITEM_BANK_DATA * lpBank = this->GetBank(iType);

	if (lpBank == NULL)
	{
		return NULL;
	}

	std::map<int, ITEM_BANK_UPGRADE>::iterator It = lpBank->mapUpgrade.find(iLevel);

	return (It != lpBank->mapUpgrade.end()) ? &It->second : NULL;
}

int CItemBankMng::GetMaxItemCount(ITEM_BANK_DATA * lpBank, int iType, int iLevel)
{
	if (iLevel <= 0)
	{
		return lpBank->iBaseMaxItemCount;
	}

	ITEM_BANK_UPGRADE * lpUpgrade = this->GetUpgrade(iType, iLevel);

	return (lpUpgrade != NULL) ? lpUpgrade->iMaxItemCount : -1;
}

ITEM_BANK_INFO * CItemBankMng::GetUserBank(OBJECTSTRUCT * lpObj, int iType)
{
	for (int i = 0; i < MAX_ITEM_BANK; i++)
	{
		ITEM_BANK_INFO * lpInfo = &lpObj->m_PlayerData->m_ItemBankInfo[i];

		if (lpInfo->bEnable == true && lpInfo->iType == iType)
		{
			return lpInfo;
		}
	}

	return NULL;
}

// dump 1400AC130
bool CItemBankMng::HasCurrency(OBJECTSTRUCT * lpObj, BYTE btCoinType, int iPrice)
{
	if (btCoinType == 0xFF || iPrice <= 0)
	{
		return true;
	}

	switch (btCoinType)
	{
		case ITEM_BANK_COIN_ZEN:
			return lpObj->m_PlayerData->Money >= iPrice;
		case ITEM_BANK_COIN_WCOIN:
			return lpObj->m_PlayerData->m_WCoinC >= iPrice;
		case ITEM_BANK_COIN_GOBLINPOINT:
			return lpObj->m_PlayerData->m_GoblinPoint >= iPrice;
		case ITEM_BANK_COIN_RUUD:
			return lpObj->m_PlayerData->Ruud >= iPrice;
	}

	return true;
}

// dump CItemBankMng::ChargeUser
void CItemBankMng::ChargeUser(OBJECTSTRUCT * lpObj, BYTE btCoinType, int iPrice)
{
	if (btCoinType == 0xFF || iPrice <= 0)
	{
		return;
	}

	switch (btCoinType)
	{
		case ITEM_BANK_COIN_ZEN:
			lpObj->m_PlayerData->Money -= iPrice;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
			break;
		case ITEM_BANK_COIN_WCOIN:
			lpObj->m_PlayerData->m_WCoinC -= iPrice;
			GDReqInGameShopPointAdd(lpObj->m_Index, 0, 0.0f - (float)iPrice);
			break;
		case ITEM_BANK_COIN_GOBLINPOINT:
			lpObj->m_PlayerData->m_GoblinPoint -= iPrice;
			GDReqInGameShopPointAdd(lpObj->m_Index, 1, 0.0f - (float)iPrice);
			break;
		case ITEM_BANK_COIN_RUUD:
			lpObj->m_PlayerData->Ruud -= iPrice;
			GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, 0, false);
			break;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1400A9970: existing ItemBank owner.
// Local correction: Validate index before the SDK object binding and avoid accessing absent PlayerData; request bytes unchanged.
void CItemBankMng::GDReqLoad(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bEnable == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	PMSG_REQ_ITEMBANK_LOAD pMsg{};

	PHeadSubSetB((LPBYTE)&pMsg, 0xFC, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1400A9B40: existing ItemBank owner.
// Local correction: Validate count/frame and current CharacterDbId before clearing the cache. Original entry is protected; no full native parity claimed.
void CItemBankMng::DGAnsLoad(PMSG_ANS_ITEMBANK_LOAD* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_ANS_ITEMBANK_LOAD) || lpMsg->h.c != 0xC2 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) != iSize || lpMsg->h.headcode != 0xFC || lpMsg->h.subcode != 0x00)
	{
		return;
	}

	if (lpMsg->iCount < 0 || lpMsg->iCount > MAX_ITEM_BANK || iSize < (int)sizeof(PMSG_ANS_ITEMBANK_LOAD) + lpMsg->iCount * (int)sizeof(PMSG_ITEMBANK_ENTRY))
	{
		return;
	}

	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || lpObj->m_PlayerData == NULL || lpObj->m_PlayerData->m_iCharacterDbNumber != lpMsg->iCharacterId)
	{
		return;
	}

	PMSG_ITEMBANK_ENTRY * lpEntry = (PMSG_ITEMBANK_ENTRY *)((LPBYTE)lpMsg + sizeof(PMSG_ANS_ITEMBANK_LOAD));
	int iCount = lpMsg->iCount;

	for (int i = 0; i < MAX_ITEM_BANK; i++)
	{
		lpObj->m_PlayerData->m_ItemBankInfo[i].Clear();
	}

	for (int i = 0; i < iCount; i++)
	{
		lpObj->m_PlayerData->m_ItemBankInfo[i].Set(lpEntry[i].iType, lpEntry[i].iLevel, lpEntry[i].iCount);
	}

	lpObj->m_PlayerData->m_bItemBankLoad = true;
	this->GCSendList(aIndex);
}

void CItemBankMng::GDReqSave(OBJECTSTRUCT * lpObj, ITEM_BANK_INFO * lpInfo)
{
	PMSG_REQ_ITEMBANK_SAVE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFC, 0x01, sizeof(pMsg));
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;
	pMsg.iType = lpInfo->iType;
	pMsg.iLevel = lpInfo->iLevel;
	pMsg.iCount = lpInfo->iCount;

	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1400AA360: existing ItemBank owner.
// Local correction: Use one validated SDK object binding; keep every enabled entry and original variable list bytes.
void CItemBankMng::GCSendList(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	BYTE btBuffer[sizeof(PMSG_ITEMBANK_LIST) + MAX_ITEM_BANK * sizeof(PMSG_ITEMBANK_ENTRY)];
	PMSG_ITEMBANK_LIST * lpMsg = (PMSG_ITEMBANK_LIST *)btBuffer;
	PMSG_ITEMBANK_ENTRY * lpEntry = (PMSG_ITEMBANK_ENTRY *)&btBuffer[sizeof(PMSG_ITEMBANK_LIST)];
	int iCount = 0;

	memset(lpMsg, 0, sizeof(PMSG_ITEMBANK_LIST));

	for (int i = 0; i < MAX_ITEM_BANK; i++)
	{
		ITEM_BANK_INFO * lpInfo = &lpObj->m_PlayerData->m_ItemBankInfo[i];

		if (lpInfo->bEnable == false)
		{
			continue;
		}

		lpEntry[iCount].iType = lpInfo->iType;
		lpEntry[iCount].iLevel = lpInfo->iLevel;
		lpEntry[iCount].iCount = lpInfo->iCount;
		iCount++;
	}

	int iSize = sizeof(PMSG_ITEMBANK_LIST) + iCount * sizeof(PMSG_ITEMBANK_ENTRY);

	PHeadSubSetW((LPBYTE)lpMsg, 0xFA, 0x2A, iSize);
	lpMsg->iCount = iCount;

	IOCP.DataSend(aIndex, btBuffer, iSize);
}

void CItemBankMng::GCSendResult(int aIndex, BYTE btSubCode, int iType, int iValue, int iResult)
{
	PMSG_ANS_ITEMBANK_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, btSubCode, sizeof(pMsg));
	pMsg.iType = iType;
	pMsg.iValue = iValue;
	pMsg.iResult = iResult;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1400AACD0 / 1400AB5A0: the account lock, open interfaces and pending transactions block the bank
// busy-interface chain of CGReqItemBankStoreItem (dump 1400AACD0) and CGReqItemBankWithdrawItem (dump 1400AB5A0);
// both say "Can't Withdraw" in the map move logs
bool CItemBankMng::CheckInterface(OBJECTSTRUCT * lpObj, const char * szFunc)
{
	if (lpObj->m_PlayerData->m_bSecurityCheck == false || lpObj->m_PlayerData->m_bItemLockCheck == false)	// PD+248 / PD+256
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,521), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->m_bMapSvrMoveReq == true)	// obj+3265
	{
		g_Log.Add("[%s] MapServerMove User. Can't Withdraw. return!! [%s], IP [%s]", szFunc, lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return false;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)	// obj+3264
	{
		g_Log.Add("[%s] m_bMapSvrMoveQuit is true . Can't Withdraw. return!! [%s], IP [%s]", szFunc, lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return false;
	}

	if (lpObj->CloseType >= 0 || lpObj->m_PlayerData->m_bPStoreOpen == true)	// obj+11 / PD+0x12688
	{
		return false;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)	// 14043A1D0 (dump 1400AAD99 / 1400AB674)
	{
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting Item Reward(%s)", lpObj->AccountID, lpObj->Name, szFunc);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), lpObj->m_Index, 1);
		return false;
	}

	if (g_PersonalStore.IsTransaction(lpObj) == true)	// 14046DA90
	{
		g_Log.Add("[PersonalStore][DebugLog][%s][%s] Waiting DB Transaction(%s)", lpObj->AccountID, lpObj->Name, szFunc);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,864), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->m_PlayerData->m_JoinUnityBattle == 1 && g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)	// dump 1400AAE58 / 1400AB733, PD+0xD24C
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,618), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->m_IfState.use == 1 || lpObj->m_PlayerData->m_bIsMining == true)	// PD+0xD204
	{
		return false;
	}

	if (ObjectMaxRange(lpObj->m_iDuelUser) == true || ObjectMaxRange(lpObj->m_iDuelUserReserved) == true ||
		ObjectMaxRange(lpObj->m_iDuelUserRequested) == true || g_NewPVP.IsObserver(*lpObj) != FALSE)	// obj+0xC40 / +0xC38 / +0xC3C, 14055B2B0
	{
		return false;
	}

	if (gObjFixInventoryPointer(lpObj->m_Index) == false)
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %s, %d", __FILE__, __LINE__);
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[%s][%s] %s() Failed : Transaction == 1, IF_TYPE : %d", lpObj->AccountID, lpObj->Name, szFunc, lpObj->m_IfState.type);
		return false;
	}

	return true;
}

// common checks of the three requests: system enabled, bank loaded, bank type
bool CItemBankMng::CheckUser(OBJECTSTRUCT * lpObj, int iType, ITEM_BANK_DATA ** lpBank, ITEM_BANK_INFO ** lpInfo, BYTE btSubCode)
{
	if (lpObj->m_PlayerData->m_bItemBankLoad == false)
	{
		g_Log.Add("[ItemBank][%s][%s] Error -> m_bLoadItemBankInfo == false [%s %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return false;
	}

	if (iType < 0 || iType >= MAX_ITEM_BANK)
	{
		g_Log.Add("[ItemBank][%s][%s] Error -> Invalid BankType[%d] [%s %d]", lpObj->AccountID, lpObj->Name, iType, __FILE__, __LINE__);
		this->GCSendResult(lpObj->m_Index, btSubCode, -1, -1, ITEMBANK_RESULT_INVALID_BANK);
		return false;
	}

	*lpBank = this->GetBank(iType);

	if (*lpBank == NULL)
	{
		g_Log.Add("[ItemBank][%s][%s] Error -> BankType[%d] not found [%s %d]", lpObj->AccountID, lpObj->Name, iType, __FILE__, __LINE__);
		this->GCSendResult(lpObj->m_Index, btSubCode, -1, -1, ITEMBANK_RESULT_INVALID_BANK);
		return false;
	}

	*lpInfo = this->GetUserBank(lpObj, iType);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1400AA470: existing ItemBank request owner.
// Local physical-frame correction; iSize must be the reconstructed frame length from the paired transport.
// A missing current PlayerData is rejected before CheckUser/CheckInterface; valid owner flow is unchanged.
void CItemBankMng::CGReqBuy(PMSG_REQ_ITEMBANK* lpMsg, int aIndex, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_REQ_ITEMBANK) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFA || lpMsg->h.subcode != 0x2B)
	{
		return;
	}

	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || GSProtocol.PacketCheckTime(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	ITEM_BANK_DATA * lpBank = NULL;
	ITEM_BANK_INFO * lpInfo = NULL;

	if (this->CheckUser(lpObj, lpMsg->iType, &lpBank, &lpInfo, 0x2B) == false)
	{
		return;
	}

	int iLevel = lpMsg->iValue;
	ITEM_BANK_UPGRADE * lpUpgrade = NULL;

	if (iLevel > 0)
	{
		lpUpgrade = this->GetUpgrade(lpMsg->iType, iLevel);

		if (lpUpgrade == NULL)
		{
			g_Log.Add("[ItemBank][%s][%s] Error -> BankType[%d] UpgradeLevel[%d] not found [%s %d]", lpObj->AccountID, lpObj->Name, lpMsg->iType, iLevel, __FILE__, __LINE__);
			this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_NO_LEVEL);
			return;
		}
	}

	if (lpInfo == NULL)
	{
		if (iLevel != 0)
		{
			g_Log.Add("[ItemBank][%s][%s] Error -> Trying to Upgrade not exisiting ItemBank Type[%d] [%s %d]", lpObj->AccountID, lpObj->Name, lpMsg->iType, __FILE__, __LINE__);
			this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_NO_BANK);
			return;
		}

		if (this->HasCurrency(lpObj, lpBank->btPurchaseCoinType, lpBank->iPurchasePrice) == false)
		{
			g_Log.Add("[ItemBank][%s][%s] ItemBank Buy [New] Failed -> Not enough currency. Type[%d]", lpObj->AccountID, lpObj->Name, lpMsg->iType);
			this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_NO_MONEY);
			return;
		}

		for (int i = 0; i < MAX_ITEM_BANK; i++)
		{
			ITEM_BANK_INFO * lpSlot = &lpObj->m_PlayerData->m_ItemBankInfo[i];

			if (lpSlot->bEnable == true)
			{
				continue;
			}

			lpSlot->Set(lpMsg->iType, 0, 0);
			this->ChargeUser(lpObj, lpBank->btPurchaseCoinType, lpBank->iPurchasePrice);
			this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_BUY_NEW);
			g_Log.Add("[ItemBank][%s][%s] ItemBank Buy Success [New] Type[%d]", lpObj->AccountID, lpObj->Name, lpMsg->iType);
			this->GDReqSave(lpObj, lpSlot);
			this->GCSendList(aIndex);
			return;
		}

		g_Log.Add("[ItemBank][%s][%s] Error -> Buy ItemBank Type[%d] failed, no empty space [%s %d]", lpObj->AccountID, lpObj->Name, lpMsg->iType, __FILE__, __LINE__);
		this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_NO_SLOT);
		return;
	}

	if (lpInfo->iLevel >= iLevel)
	{
		g_Log.Add("[ItemBank][%s][%s] Error -> Trying to upgrade exising ItemBank Type[%d] with lower Level [%d/%d] [%s %d]", lpObj->AccountID, lpObj->Name, lpMsg->iType,
			lpInfo->iLevel, iLevel, __FILE__, __LINE__);
		this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_LOWER_LEVEL);
		return;
	}

	if (this->HasCurrency(lpObj, lpUpgrade->btCoinType, lpUpgrade->iPrice) == false)
	{
		g_Log.Add("[ItemBank][%s][%s] ItemBank Buy [Upgrade] Failed -> Not enough currency. Type[%d]", lpObj->AccountID, lpObj->Name, lpMsg->iType);
		this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_UPGRADE_MONEY);
		return;
	}

	lpInfo->iLevel = iLevel;
	this->ChargeUser(lpObj, lpUpgrade->btCoinType, lpUpgrade->iPrice);
	this->GCSendResult(aIndex, 0x2B, lpMsg->iType, iLevel, ITEMBANK_RESULT_BUY_UPGRADE);
	g_Log.Add("[ItemBank][%s][%s] ItemBank Buy Success [Upgrade] Type[%d] Level[%d]", lpObj->AccountID, lpObj->Name, lpMsg->iType, iLevel);
	this->GDReqSave(lpObj, lpInfo);
	this->GCSendList(aIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1400AACD0: existing ItemBank request owner.
// Local physical-frame correction; iSize must be the reconstructed frame length from the paired transport.
// A missing current PlayerData is rejected before CheckUser/CheckInterface; valid owner flow is unchanged.
// Native sub_1400AACD0 emits result1 when capacity accepts fewer items; compare requested/accepted counts without a new sum.
void CItemBankMng::CGReqStoreItem(PMSG_REQ_ITEMBANK* lpMsg, int aIndex, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_REQ_ITEMBANK) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFA || lpMsg->h.subcode != 0x2C)
	{
		return;
	}

	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || GSProtocol.PacketCheckTime(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || this->CheckInterface(lpObj, "CGReqItemBankStoreItem") == false)
	{
		return;
	}

	ITEM_BANK_DATA * lpBank = NULL;
	ITEM_BANK_INFO * lpInfo = NULL;

	if (this->CheckUser(lpObj, lpMsg->iType, &lpBank, &lpInfo, 0x2C) == false)
	{
		return;
	}

	if (lpInfo == NULL)
	{
		g_Log.Add("[ItemBank][%s][%s] Error -> ItemBank not purchased Type[%d] [%s %d]", lpObj->AccountID, lpObj->Name, lpMsg->iType, __FILE__, __LINE__);
		this->GCSendResult(aIndex, 0x2C, -1, -1, ITEMBANK_RESULT_NOT_PURCHASED);
		return;
	}

	int iMaxItemCount = this->GetMaxItemCount(lpBank, lpInfo->iType, lpInfo->iLevel);

	if (iMaxItemCount < 0)
	{
		g_Log.Add("[ItemBank][%s][%s] Error -> BankType[%d] UpgradeLevel[%d] not found [%s %d]", lpObj->AccountID, lpObj->Name, lpMsg->iType, lpInfo->iLevel, __FILE__, __LINE__);
		this->GCSendResult(aIndex, 0x2C, lpInfo->iType, lpInfo->iCount, ITEMBANK_RESULT_NO_UPGRADE);
		return;
	}

	int iAddCount = iMaxItemCount - lpInfo->iCount;

	if (lpMsg->iValue + lpInfo->iCount <= iMaxItemCount)
	{
		iAddCount = lpMsg->iValue;
	}

	if (iAddCount <= 0 || gObjGetItemCountInIventory(aIndex, lpBank->wItemType / MAX_SUBTYPE_ITEMS, lpBank->wItemType % MAX_SUBTYPE_ITEMS, lpBank->btItemLevel) < iAddCount)	// dump 1400AB2B3 -> 1406925F0
	{
		g_Log.Add("[ItemBank][%s][%s] ItemBank Store Item Failed -> Not enough items in Inventory. BankType[%d] ItemName[%s] AddItemCount[%d]", lpObj->AccountID, lpObj->Name,
			lpMsg->iType, ItemAttribute[lpBank->wItemType].Name, iAddCount);
		this->GCSendResult(aIndex, 0x2C, lpInfo->iType, lpInfo->iCount, ITEMBANK_RESULT_NO_ITEM);
		return;
	}

	gObjDeleteItemCountLevelRange(aIndex, lpBank->wItemType, lpBank->btItemLevel, lpBank->btItemLevel, iAddCount);	// dump 1400AB379 -> 140692B40
	lpInfo->iCount += iAddCount;

	g_Log.Add("[ItemBank][%s][%s] ItemBank Store Item Success. BankType[%d] ItemName[%s] AddItemCount[%d] Count[%d]", lpObj->AccountID, lpObj->Name,
		lpMsg->iType, ItemAttribute[lpBank->wItemType].Name, iAddCount, lpInfo->iCount);

	this->GCSendResult(aIndex, 0x2C, lpInfo->iType, lpInfo->iCount, (lpMsg->iValue > iAddCount) ? ITEMBANK_RESULT_PARTIAL : ITEMBANK_RESULT_OK);
	this->GDReqSave(lpObj, lpInfo);
	this->GCSendList(aIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1400AB5A0: existing ItemBank request owner.
// Local physical-frame correction; iSize must be the reconstructed frame length from the paired transport.
// A missing current PlayerData is rejected before CheckUser/CheckInterface; valid owner flow is unchanged.
void CItemBankMng::CGReqWithdrawItem(PMSG_REQ_ITEMBANK* lpMsg, int aIndex, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_REQ_ITEMBANK) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFA || lpMsg->h.subcode != 0x2D)
	{
		return;
	}

	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || GSProtocol.PacketCheckTime(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || this->CheckInterface(lpObj, "CGReqItemBankWithdrawItem") == false)
	{
		return;
	}

	ITEM_BANK_DATA * lpBank = NULL;
	ITEM_BANK_INFO * lpInfo = NULL;

	if (this->CheckUser(lpObj, lpMsg->iType, &lpBank, &lpInfo, 0x2D) == false)
	{
		return;
	}

	if (lpInfo == NULL)
	{
		g_Log.Add("[ItemBank][%s][%s] Error -> ItemBank not purchased Type[%d] [%s %d]", lpObj->AccountID, lpObj->Name, lpMsg->iType, __FILE__, __LINE__);
		this->GCSendResult(aIndex, 0x2D, -1, -1, ITEMBANK_RESULT_NOT_PURCHASED);
		return;
	}

	if (lpInfo->iCount <= 0 || lpMsg->iValue <= 0)
	{
		g_Log.Add("[ItemBank][%s][%s] ItemBank Withdraw Item Failed -> Bank is empty. BankType[%d]", lpObj->AccountID, lpObj->Name, lpMsg->iType);
		this->GCSendResult(aIndex, 0x2D, -1, -1, ITEMBANK_RESULT_BANK_EMPTY);
		return;
	}

	int iCount = (lpInfo->iCount - lpMsg->iValue >= 0) ? lpMsg->iValue : lpInfo->iCount;
	int iResult = (lpInfo->iCount - lpMsg->iValue < 0) ? ITEMBANK_RESULT_PARTIAL : ITEMBANK_RESULT_OK;	// dump 1400ABB49 / 1400ABE58

	if (this->HasCurrency(lpObj, lpBank->btCommissionCoinType, lpBank->iCommissionValue) == false)
	{
		g_Log.Add("[ItemBank][%s][%s] ItemBank Withdraw Failed -> Not enough currency for commision. Type[%d]", lpObj->AccountID, lpObj->Name, lpMsg->iType);
		this->GCSendResult(aIndex, 0x2D, lpMsg->iType, lpInfo->iCount, ITEMBANK_RESULT_NO_MONEY);
		return;
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpBank->wItemType);

	if (lpAttr == NULL)
	{
		g_Log.Add("[ItemBank][%s][%s] ItemBank Withdraw Failed -> ItemAttribute not found Type[%d]", lpObj->AccountID, lpObj->Name, lpBank->wItemType);
		this->GCSendResult(aIndex, 0x2D, lpMsg->iType, lpInfo->iCount, ITEMBANK_RESULT_NO_ATTRIBUTE);
		return;
	}

	int iOverlap = (lpAttr->ItemOverlap > 255) ? 255 : lpAttr->ItemOverlap;

	// dump 1400ABD20 / 1402D3EC0: a Horn Crystal (ItemKindA 29) stacks up to its CollectitemCount.xml count. The durability of
	// ItemCreateEx is a BYTE here, so the stack stays at 255 at most; a crystal missing in the xml keeps the item overlap (the dump
	// takes 0 and never leaves the loop)
	if (iOverlap > 0 && lpAttr->ItemKindA == ITEM_KIND_A_HORN_CRYSTAL && g_CollectItemCount.GetMaxCount(lpBank->wItemType) > 0)
	{
		iOverlap = (g_CollectItemCount.GetMaxCount(lpBank->wItemType) > 255) ? 255 : g_CollectItemCount.GetMaxCount(lpBank->wItemType);
	}

	int iSlotCount = (iOverlap > 0) ? (iCount + iOverlap - 1) / iOverlap : iCount;

	if (CheckInventoryEmptySpaceCount(lpObj, lpAttr->Height, lpAttr->Width) < iSlotCount)
	{
		g_Log.Add("[ItemBank][%s][%s] ItemBank Withdraw Failed -> No empty space in Inventory", lpObj->AccountID, lpObj->Name);
		this->GCSendResult(aIndex, 0x2D, lpMsg->iType, lpInfo->iCount, ITEMBANK_RESULT_NO_SPACE);
		return;
	}

	this->ChargeUser(lpObj, lpBank->btCommissionCoinType, lpBank->iCommissionValue);
	lpInfo->iCount -= iCount;

	if (lpInfo->iCount < 0)
	{
		lpInfo->iCount = 0;
	}

	// dump: ItemSerialCreate 204 into the inventory, one item each or stacks of the overlap
	for (int iLeft = iCount; iLeft > 0; )
	{
		int iDur = (iOverlap > 0) ? ((iLeft > iOverlap) ? iOverlap : iLeft) : ItemGetDurability(lpBank->wItemType, lpBank->btItemLevel, 0, 0);

		ItemSerialCreateSend(aIndex, ITEMCREATE_ITEM_BANK, lpObj->X, lpObj->Y, lpBank->wItemType, lpBank->btItemLevel, iDur, 0, 0, 0, aIndex, 0, 0, 0, NULL, 0);
		iLeft -= (iOverlap > 0) ? iDur : 1;
	}

	g_Log.Add("[ItemBank][%s][%s] ItemBank Withdraw Item Success. BankType[%d] ItemName[%s] DecItemCount[%d] CurItemCount[%d]", lpObj->AccountID, lpObj->Name,
		lpMsg->iType, ItemAttribute[lpBank->wItemType].Name, iCount, lpInfo->iCount);

	this->GCSendResult(aIndex, 0x2D, lpInfo->iType, lpInfo->iCount, iResult);
	this->GDReqSave(lpObj, lpInfo);
	this->GCSendList(aIndex);
}
