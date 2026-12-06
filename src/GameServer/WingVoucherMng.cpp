//////////////////////////////////////////////////////////////////////
// WingVoucherMng.cpp
#include "stdafx.h"
#include "WingVoucherMng.h"
#include "WingGradedOption.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "TLog.h"
#include "winutil.h"
#include "LargeRand.h"
#include "configread.h"

CWingVoucherMng g_WingVoucherMng;

#pragma pack (1)
struct PMSG_WINGVOUCHER_WINDOW	// C1 34:3C, 9 bytes
{
	PBMSG_HEAD2 h;
	BYTE btVoucherID;	// 4
	BYTE btReward;	// 5: selected wing
	BYTE btOptionSet;	// 6
	BYTE btDurability;	// 7
	BYTE btReserved;	// 8
};

struct PMSG_WINGVOUCHER_OPTION_SET	// C1 34:32, 7 bytes
{
	PBMSG_HEAD2 h;
	BYTE btVoucherID;	// 4
	BYTE btOptionSet;	// 5
	BYTE btDurability;	// 6
};

struct SDHP_WINGVOUCHER_LOAD_HEAD	// C2 7F:00 request and answer
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];	// 5
	int aIndex;	// 8
	char AccountID[MAX_ACCOUNT_LEN];	// 12
	BYTE btReserved2[2];	// 22
	int iCount;	// 24
};

struct SDHP_REQ_WINGVOUCHER_LOAD_ENTRY	// 16 bytes
{
	BYTE btPos;	// 0
	BYTE btReserved[7];	// 1
	UINT64 Serial;	// 8
};

struct SDHP_ANS_WINGVOUCHER_LOAD_ENTRY	// 24 bytes
{
	BYTE btPos;	// 0
	BYTE btReserved[7];	// 1
	UINT64 Serial;	// 8
	BYTE btReward;	// 16
	BYTE btOptionSet;	// 17
	BYTE btReserved2[6];	// 18
};

struct SDHP_REQ_WINGVOUCHER_SAVE	// C2 7F:01, SDHP_WINGVOUCHER_SAVE_ENTRY entries follow
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];	// 5
	int iCount;	// 8
};

struct SDHP_WINGVOUCHER_SAVE_ENTRY	// 16 bytes
{
	UINT64 Serial;	// 0
	BYTE btReward;	// 8
	BYTE btOptionSet;	// 9
	BYTE btReserved[6];	// 10
};

struct SDHP_REQ_WINGVOUCHER_DELETE	// C1 7F:02, 16 bytes
{
	PBMSG_HEAD2 h;
	BYTE btReserved[4];	// 4
	UINT64 Serial;	// 8
};
#pragma pack ()

static_assert(sizeof(SDHP_WINGVOUCHER_LOAD_HEAD) == 28, "SDHP_WINGVOUCHER_LOAD_HEAD");
static_assert(sizeof(SDHP_REQ_WINGVOUCHER_LOAD_ENTRY) == 16, "SDHP_REQ_WINGVOUCHER_LOAD_ENTRY");
static_assert(sizeof(SDHP_ANS_WINGVOUCHER_LOAD_ENTRY) == 24, "SDHP_ANS_WINGVOUCHER_LOAD_ENTRY");
static_assert(sizeof(SDHP_REQ_WINGVOUCHER_SAVE) == 12, "SDHP_REQ_WINGVOUCHER_SAVE");
static_assert(sizeof(SDHP_WINGVOUCHER_SAVE_ENTRY) == 16, "SDHP_WINGVOUCHER_SAVE_ENTRY");
static_assert(sizeof(SDHP_REQ_WINGVOUCHER_DELETE) == 16, "SDHP_REQ_WINGVOUCHER_DELETE");

CWingVoucherMng::CWingVoucherMng()
{
	this->m_bEnable = false;
}

CWingVoucherMng::~CWingVoucherMng()
{
}

void CWingVoucherMng::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_mapVoucher.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[WingVoucher] %s Load Fail [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("VoucherItemExchange");
	char szAttr[32];

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	for (pugi::xml_node voucher = main.child("VoucherSettings").child("Voucher"); voucher; voucher = voucher.next_sibling())
	{
		WINGVOUCHER_INFO Info;

		Info.iID = voucher.attribute("ID").as_int(0);
		Info.iItemCode = ITEMGET(voucher.attribute("ItemCat").as_int(0), voucher.attribute("ItemIndex").as_int(0));
		Info.iMaxUseCount = voucher.attribute("MaxUseCount").as_int(0);

		for (pugi::xml_node reward = voucher.child("RewardItemList").child("Reward"); reward; reward = reward.next_sibling())
		{
			WINGVOUCHER_REWARD Reward;

			Reward.iID = reward.attribute("ID").as_int(0);
			Reward.iItemCode = ITEMGET(reward.attribute("ItemCat").as_int(0), reward.attribute("ItemIndex").as_int(0));
			Reward.btLevel = reward.attribute("ItemLevel").as_int(0);
			Reward.btLuck = reward.attribute("Luck").as_int(0);
			Reward.btOption = reward.attribute("Option").as_int(0);
			Reward.iDuration = reward.attribute("Duration").as_int(0);

			int iMaxOption = (g_ConfigRead.data.common.Is28Opt == true) ? 7 : 4;

			if (Reward.btOption > iMaxOption)
			{
				Reward.btOption = iMaxOption;
			}

			Info.mapReward.insert(std::pair<int, WINGVOUCHER_REWARD>(Reward.iID, Reward));
		}

		for (pugi::xml_node set = voucher.child("RewardItemOptions").child("OptionSet"); set; set = set.next_sibling())
		{
			WINGVOUCHER_OPTION_SET OptionSet;

			OptionSet.iID = set.attribute("ID").as_int(0);

			for (int i = 0; i < 4; i++)
			{
				sprintf_s(szAttr, sizeof(szAttr), "OptionID%d", i + 1);
				OptionSet.iOptionID[i] = set.attribute(szAttr).as_int(-1);
				sprintf_s(szAttr, sizeof(szAttr), "OptionVal%d", i + 1);
				OptionSet.iOptionVal[i] = set.attribute(szAttr).as_int(-1);
			}

			OptionSet.iShuffleEffect = set.attribute("ShuffleEffect").as_int(0);
			OptionSet.iRate = set.attribute("Rate").as_int(0);
			Info.mapOptionSet.insert(std::pair<int, WINGVOUCHER_OPTION_SET>(OptionSet.iID, OptionSet));
		}

		this->m_mapVoucher.insert(std::pair<int, WINGVOUCHER_INFO>(Info.iID, Info));
	}

	g_Log.Add("[WingVoucher] %s Load OK", szFile);
}

WINGVOUCHER_INFO * CWingVoucherMng::GetVoucherByItem(int iItemCode)
{
	for (std::map<int, WINGVOUCHER_INFO>::iterator it = this->m_mapVoucher.begin(); it != this->m_mapVoucher.end(); it++)
	{
		if (it->second.iItemCode == iItemCode)
		{
			return &it->second;
		}
	}

	return NULL;
}

WINGVOUCHER_INFO * CWingVoucherMng::GetVoucherByID(int iID)
{
	std::map<int, WINGVOUCHER_INFO>::iterator it = this->m_mapVoucher.find(iID);

	return (it == this->m_mapVoucher.end()) ? NULL : &it->second;
}

bool CWingVoucherMng::IsVoucherItem(int iItemCode)
{
	return this->GetVoucherByItem(iItemCode) != NULL;
}

// the voucher window must be open (interface 24) on a voucher of the inventory
bool CWingVoucherMng::CheckWindow(LPOBJ lpObj, CItem *& lpItem, WINGVOUCHER_INFO *& lpVoucher)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING ||
		lpObj->m_IfState.use == 0 || lpObj->m_IfState.type != WINGVOUCHER_INTERFACE_TYPE)
	{
		return false;
	}

	int iPos = lpObj->m_PlayerData->m_btWingVoucherPos;

	if (iPos < INVETORY_WEAR_SIZE || iPos >= MAIN_INVENTORY_SIZE)
	{
		return false;
	}

	lpItem = &lpObj->pInventory[iPos];

	if (lpItem->IsItem() == FALSE || (lpItem->IsPeriodItem() == TRUE && lpItem->IsPeriodItemExpire() == TRUE))
	{
		return false;
	}

	lpVoucher = this->GetVoucherByItem(lpItem->m_Type);
	return lpVoucher != NULL;
}

void CWingVoucherMng::GCSendWindowOpen(int aIndex, int iPos)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].Connected != PLAYER_PLAYING)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bEnable == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID, 833));
		return;
	}

	if (iPos < INVETORY_WEAR_SIZE || iPos >= MAIN_INVENTORY_SIZE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iPos];

	if (lpItem->IsItem() == FALSE || (lpItem->IsPeriodItem() == TRUE && lpItem->IsPeriodItemExpire() == TRUE))
	{
		return;
	}

	WINGVOUCHER_INFO * lpVoucher = this->GetVoucherByItem(lpItem->m_Type);

	if (lpVoucher == NULL)
	{
		return;
	}

	if (lpItem->m_iVoucherState == 0)
	{
		lpItem->m_iVoucherState = 1;
		lpItem->m_btVoucherReward = 0xFF;
		lpItem->m_btVoucherOptionSet = 0xFF;
	}

	lpObj->m_IfState.use = 1;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type = WINGVOUCHER_INTERFACE_TYPE;
	lpObj->m_PlayerData->m_btWingVoucherPos = iPos;

	PMSG_WINGVOUCHER_WINDOW pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x34, 0x3C, sizeof(pMsg));
	pMsg.btVoucherID = lpVoucher->iID;
	pMsg.btReward = lpItem->m_btVoucherReward;
	pMsg.btOptionSet = lpItem->m_btVoucherOptionSet;
	pMsg.btDurability = (BYTE)lpItem->m_Durability;
	pMsg.btReserved = 0;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CWingVoucherMng::CGReqWindowClose(int aIndex)
{
	if (gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use != 0 && lpObj->m_IfState.type == WINGVOUCHER_INTERFACE_TYPE)
	{
		lpObj->m_IfState.use = 0;
		lpObj->m_IfState.state = 0;
		lpObj->m_IfState.type = 0;
		lpObj->m_PlayerData->m_btWingVoucherPos = 0xFF;
	}
}

void CWingVoucherMng::CGReqSelectReward(PMSG_REQ_WINGVOUCHER_SELECT * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnectedGP(aIndex) == FALSE)
	{
		return;
	}

	CItem * lpItem = NULL;
	WINGVOUCHER_INFO * lpVoucher = NULL;

	if (this->CheckWindow(&gObj[aIndex], lpItem, lpVoucher) == false)
	{
		return;
	}

	WINGVOUCHER_INFO * lpSelected = this->GetVoucherByID(lpMsg->btVoucherID);

	if (lpSelected == NULL || lpSelected->mapReward.find(lpMsg->btRewardID) == lpSelected->mapReward.end() || lpItem->m_iVoucherState == 0)
	{
		return;
	}

	lpItem->m_btVoucherReward = lpMsg->btRewardID;
	lpItem->m_btVoucherOptionSet = 0xFF;
}

void CWingVoucherMng::CGReqShuffleOptions(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnectedGP(aIndex) == FALSE || GSProtocol.PacketCheckTime(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItem = NULL;
	WINGVOUCHER_INFO * lpVoucher = NULL;

	if (this->CheckWindow(lpObj, lpItem, lpVoucher) == false || lpItem->m_iVoucherState == 0 || lpItem->m_btVoucherReward == 0xFF ||
		lpItem->m_Durability < 1.0f)
	{
		return;
	}

	int iTotal = 0;

	for (std::map<int, WINGVOUCHER_OPTION_SET>::iterator it = lpVoucher->mapOptionSet.begin(); it != lpVoucher->mapOptionSet.end(); it++)
	{
		iTotal += it->second.iRate;
	}

	if (iTotal < 1)
	{
		return;
	}

	int iRand = GetLargeRand() % iTotal;
	WINGVOUCHER_OPTION_SET * lpSet = NULL;

	for (std::map<int, WINGVOUCHER_OPTION_SET>::iterator it = lpVoucher->mapOptionSet.begin(); it != lpVoucher->mapOptionSet.end(); it++)
	{
		if (iRand < it->second.iRate)
		{
			lpSet = &it->second;
			break;
		}

		iRand -= it->second.iRate;
	}

	if (lpSet == NULL)
	{
		return;
	}

	int iPos = lpObj->m_PlayerData->m_btWingVoucherPos;

	lpItem->m_btVoucherOptionSet = lpSet->iID;
	lpItem->m_Durability -= 1.0f;
	GSProtocol.GCItemDurSend(aIndex, iPos, (BYTE)lpItem->m_Durability, 0);

	PMSG_WINGVOUCHER_OPTION_SET pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x34, 0x32, sizeof(pMsg));
	pMsg.btVoucherID = lpVoucher->iID;
	pMsg.btOptionSet = lpItem->m_btVoucherOptionSet;
	pMsg.btDurability = (BYTE)lpItem->m_Durability;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CWingVoucherMng::CGReqExchange(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnectedGP(aIndex) == FALSE || GSProtocol.PacketCheckTime(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItem = NULL;
	WINGVOUCHER_INFO * lpVoucher = NULL;

	if (this->CheckWindow(lpObj, lpItem, lpVoucher) == false || lpItem->m_iVoucherState == 0 ||
		lpItem->m_btVoucherReward == 0xFF || lpItem->m_btVoucherOptionSet == 0xFF)
	{
		return;
	}

	std::map<int, WINGVOUCHER_REWARD>::iterator ItReward = lpVoucher->mapReward.find(lpItem->m_btVoucherReward);
	std::map<int, WINGVOUCHER_OPTION_SET>::iterator ItSet = lpVoucher->mapOptionSet.find(lpItem->m_btVoucherOptionSet);

	if (ItReward == lpVoucher->mapReward.end() || ItSet == lpVoucher->mapOptionSet.end())
	{
		return;
	}

	PMSG_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x34, 0x07, sizeof(pMsg));

	if (CheckInventoryEmptySpace(lpObj, 4, 4) == FALSE)
	{
		pMsg.result = 1;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	pMsg.result = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	int iPos = lpObj->m_PlayerData->m_btWingVoucherPos;
	WINGVOUCHER_REWARD & Reward = ItReward->second;
	WINGVOUCHER_OPTION_SET & Set = ItSet->second;

	this->GDReqDelete(lpObj, lpItem->m_Number);
	g_Log.Add("[WingVoucher][%s][%s] Exchange voucher %d (serial %I64d) -> item %d, option set %d", lpObj->AccountID, lpObj->Name,
		lpVoucher->iID, lpItem->m_Number, Reward.iItemCode, Set.iID);

	gObjInventoryDeleteItem(aIndex, iPos);
	GSProtocol.GCInventoryItemDeleteSend(aIndex, iPos, 1);

	BYTE btSpec[8];
	BYTE btSocket[5];
	BYTE btExt[MAX_ITEM_EXTOPTION];

	for (int i = 0; i < 4; i++)
	{
		btSpec[i * 2] = (BYTE)Set.iOptionID[i];
		btSpec[i * 2 + 1] = (BYTE)Set.iOptionVal[i];
	}

	memset(btSocket, 0xFF, sizeof(btSocket));
	memset(btExt, 0xFF, sizeof(btExt));
	g_WingGradedOption.ApplyScriptOptions(Reward.iItemCode, btSpec, btSocket, btExt);

	ItemCreateEx(aIndex, 235, lpObj->X, lpObj->Y, Reward.iItemCode, Reward.btLevel, 0, 0, Reward.btLuck, Reward.btOption, aIndex,
		0, 0, Reward.iDuration, btSocket, 0xFF, btExt);

	lpObj->m_IfState.use = 0;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type = 0;
	lpObj->m_PlayerData->m_btWingVoucherPos = 0xFF;
}

// C2 7F:00
void CWingVoucherMng::GDReqLoad(LPOBJ lpObj)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	BYTE btBuf[sizeof(SDHP_WINGVOUCHER_LOAD_HEAD) + sizeof(SDHP_REQ_WINGVOUCHER_LOAD_ENTRY) * INVENTORY_SIZE];
	SDHP_WINGVOUCHER_LOAD_HEAD * lpMsg = (SDHP_WINGVOUCHER_LOAD_HEAD *)btBuf;
	SDHP_REQ_WINGVOUCHER_LOAD_ENTRY * lpEntry = (SDHP_REQ_WINGVOUCHER_LOAD_ENTRY *)&btBuf[sizeof(SDHP_WINGVOUCHER_LOAD_HEAD)];
	int iCount = 0;

	memset(btBuf, 0, sizeof(btBuf));

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_Number == 0 || this->IsVoucherItem(lpItem->m_Type) == false)
		{
			continue;
		}

		lpEntry[iCount].btPos = i;
		lpEntry[iCount].Serial = lpItem->m_Number;
		iCount++;
	}

	if (iCount == 0)
	{
		return;
	}

	int iSize = sizeof(SDHP_WINGVOUCHER_LOAD_HEAD) + sizeof(SDHP_REQ_WINGVOUCHER_LOAD_ENTRY) * iCount;
	PHeadSubSetW(btBuf, 0x7F, 0x00, iSize);
	lpMsg->aIndex = lpObj->m_Index;
	memcpy(lpMsg->AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	lpMsg->iCount = iCount;

	wsDataCli.DataSend((char *)btBuf, iSize);
}

// C2 7F:00
void CWingVoucherMng::DGAnsLoad(LPBYTE aRecv)
{
	SDHP_WINGVOUCHER_LOAD_HEAD * lpMsg = (SDHP_WINGVOUCHER_LOAD_HEAD *)aRecv;
	int aIndex = lpMsg->aIndex;
	char szAccountID[MAX_ACCOUNT_LEN + 1];

	memset(szAccountID, 0, sizeof(szAccountID));
	memcpy(szAccountID, lpMsg->AccountID, MAX_ACCOUNT_LEN);

	if (gObjIsAccontConnect(aIndex, szAccountID) == FALSE)
	{
		g_Log.AddC(TColor::Red, "Request to receive wingvoucheritem infomation doesn't match the user %s", szAccountID);
		IOCP.CloseClient(aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	SDHP_ANS_WINGVOUCHER_LOAD_ENTRY * lpEntry = (SDHP_ANS_WINGVOUCHER_LOAD_ENTRY *)&aRecv[sizeof(SDHP_WINGVOUCHER_LOAD_HEAD)];

	for (int i = 0; i < lpMsg->iCount; i++, lpEntry++)
	{
		BYTE btPos = lpEntry->btPos;
		UINT64 Serial = lpEntry->Serial;

		if (btPos >= INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE || lpObj->pInventory[btPos].m_Number != Serial)
		{
			continue;
		}

		lpObj->pInventory[btPos].m_btVoucherReward = lpEntry->btReward;
		lpObj->pInventory[btPos].m_btVoucherOptionSet = lpEntry->btOptionSet;
		lpObj->pInventory[btPos].m_iVoucherState = 1;
	}
}

// C2 7F:01
void CWingVoucherMng::GDReqSave(LPOBJ lpObj)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	BYTE btBuf[sizeof(SDHP_REQ_WINGVOUCHER_SAVE) + sizeof(SDHP_WINGVOUCHER_SAVE_ENTRY) * INVENTORY_SIZE];
	SDHP_REQ_WINGVOUCHER_SAVE * lpMsg = (SDHP_REQ_WINGVOUCHER_SAVE *)btBuf;
	SDHP_WINGVOUCHER_SAVE_ENTRY * lpEntry = (SDHP_WINGVOUCHER_SAVE_ENTRY *)&btBuf[sizeof(SDHP_REQ_WINGVOUCHER_SAVE)];
	int iCount = 0;

	memset(btBuf, 0, sizeof(btBuf));

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_Number == 0 || this->IsVoucherItem(lpItem->m_Type) == false || lpItem->m_iVoucherState == 0)
		{
			continue;
		}

		lpEntry[iCount].Serial = lpItem->m_Number;
		lpEntry[iCount].btReward = lpItem->m_btVoucherReward;
		lpEntry[iCount].btOptionSet = lpItem->m_btVoucherOptionSet;
		iCount++;
	}

	if (iCount == 0)
	{
		return;
	}

	int iSize = sizeof(SDHP_REQ_WINGVOUCHER_SAVE) + sizeof(SDHP_WINGVOUCHER_SAVE_ENTRY) * iCount;
	PHeadSubSetW(btBuf, 0x7F, 0x01, iSize);
	lpMsg->iCount = iCount;

	wsDataCli.DataSend((char *)btBuf, iSize);
}

// C1 7F:02
void CWingVoucherMng::GDReqDelete(LPOBJ lpObj, UINT64 Serial)
{
	SDHP_REQ_WINGVOUCHER_DELETE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7F, 0x02, sizeof(pMsg));
	pMsg.Serial = Serial;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}
