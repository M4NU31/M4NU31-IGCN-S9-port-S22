//////////////////////////////////////////////////////////////////////
// RuudStore.cpp
#include "stdafx.h"
#include "RuudStore.h"
#include "MasteryItem.h"
#include "MonsterSoul.h"
#include "Shop.h"
#include "user.h"
#include "zzzitem.h"
#include "DSProtocol.h"
#include "protocol.h"
#include "ProtocolCodes.h"
#include "TLog.h"
#include "configread.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "ItemDropControl.h"
#include "MuunSystem.h"
#include "PeriodItemEx.h"
#include "giocp.h"
#include "winutil.h"
#include "LuaPlugin.h"

CRuudStore g_RuudStore;

static void RuudStoreReadTokens(const char * szValue, int * lpValues, int iCount)
{
	for (int i = 0; i < iCount; i++)
	{
		lpValues[i] = -1;
	}

	char szTemp[256];
	strncpy_s(szTemp, szValue, _TRUNCATE);

	char * lpContext = NULL;
	char * lpToken = strtok_s(szTemp, ";", &lpContext);

	for (int i = 0; lpToken != NULL && i < iCount; i++)
	{
		lpValues[i] = atoi(lpToken);
		lpToken = strtok_s(NULL, ";", &lpContext);
	}
}

CRuudStore::CRuudStore()
{
	this->m_bEnable = false;
	this->m_iShopTime = 60;
}

CRuudStore::~CRuudStore()
{
}

// dump 14053FD10
void CRuudStore::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_mapItem.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("RuudShop");
	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iShopTime = main.attribute("ShopTime").as_int(0);

	int iIndex = 0;

	for (pugi::xml_node character = main.child("Character"); character; character = character.next_sibling())
	{
		BYTE btClass = character.attribute("Class").as_int(0);

		for (pugi::xml_node item = character.child("Item"); item; item = item.next_sibling())
		{
			RUUDSTORE_ITEM Item;

			Item.btClass = btClass;
			Item.iItemNum = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
			Item.btLevel = item.attribute("Level").as_int(0);
			Item.btSkill = item.attribute("Skill").as_int(0);
			Item.btLuck = item.attribute("Luck").as_int(0);
			Item.btOption = item.attribute("Option").as_int(0);
			Item.btDurability = item.attribute("Durability").as_int(0);
			RuudStoreReadTokens(item.attribute("Exc").as_string(""), Item.iExc, RUUDSTORE_MAX_EXC);
			Item.btSetItem = item.attribute("SetItem").as_int(0);
			Item.btSocketCount = item.attribute("SocketCount").as_int(0);

			// dump 14053FD10: a socket item (1404E4A00) through 1406BE200, the socket necklaces (20,39..42) 3 sockets at most
			if (g_SocketOptionSystem.IsEnableSocketItem(Item.iItemNum) == true && Item.iItemNum >= ITEMGET(20,39) && Item.iItemNum <= ITEMGET(20,42) &&
				Item.btSocketCount > 3)
			{
				Item.btSocketCount = 3;
			}

			Item.btElement = item.attribute("Element").as_int(0);
			Item.iDuration = item.attribute("Duration").as_int(0);
			Item.iPrice = item.attribute("Price").as_int(0);

			// dump 1405410B0 (add item): the guid counts every <Item> row, also the rejected ones, so the guids of the
			// next rows keep their position in the list
			int iGuid = iIndex++;

			if (GetItemAttr(Item.iItemNum) == NULL)
			{
				g_Log.MsgBox("[Ruud Shop] Error: Item Not Found (Guid:%d) (ItemID:%d)", iGuid, Item.iItemNum);
				continue;
			}

			this->m_mapItem[iGuid] = Item;
		}
	}
}

// dump 140541290
void CRuudStore::MakeItem(RUUDSTORE_ITEM * lpData, CItem * lpItem)
{
	int iType = lpData->iItemNum;
	int Option1 = (lpData->btSkill == -1) ? rand() % 2 : lpData->btSkill;
	int Option2 = (lpData->btLuck == -1) ? rand() % 2 : lpData->btLuck;
	int Option3 = (lpData->btOption == -1) ? rand() % (g_ConfigRead.data.common.Is28Opt == true ? 8 : 5) : lpData->btOption;
	BYTE btNewOption = 0;
	BYTE btSetOption = 0;
	BYTE btSocketOption[MAX_SOCKET_OPTION];
	BYTE btMainAttribute = 0;

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));

	if (lpData->btSetItem != 0 && gSetItemOption.IsSetItem(iType) != FALSE)
	{
		btSetOption = gSetItemOption.GenSetOption(iType);
	}

	if (g_SocketOptionSystem.IsEnableSocketItem(iType) == true)	// 1404E49D0
	{
		int iSocketCount = (lpData->btSocketCount != 0) ? lpData->btSocketCount : rand() % MAX_SOCKET_OPTION + 1;

		for (int i = 0; i < iSocketCount && i < MAX_SOCKET_OPTION; i++)
		{
			btSocketOption[i] = 0xFE;
		}

		btMainAttribute = 0xFF;
		btSetOption = 0;
	}
	else if (g_PentagramSystem.IsKindPentagram(iType) == true)	// 1405BC520 (KindA 25 / KindB 43, mastery pentagrams too): SocketCount slots (1405BE930), 0 = PentagramOption rates
	{
		BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0, 0, 0, 0, 0 };

		if (lpData->btSocketCount != 0)
		{
			memset(btEnableSlot, TRUE, min(lpData->btSocketCount, MAX_SOCKET_OPTION));
		}
		else
		{
			g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iType);	// 1405BE340
		}

		// dump 140541290 writes the raw 1 (open) / 0 (closed) flags of 1405BE340 into the item sockets (item+256) without the
		// 0xFE / 0xFF conversion, and nothing on the way to the buyer converts them: CRuudStore::CGReqBuyItem sends them to
		// GDReqItemCreate 1403B7980 (destination 217), the DataServer echoes them and ItemSerialCreateRecv 1403B80F0 case 217 /
		// CItem::Convert 1406B3270 copy them into the inventory item. The pentagram code reads a byte below 0xFE as the index of
		// an inserted errtel, so the dump's pentagram comes with all 5 slots taken by errtels #1 (open) / #0 (closed).
		// Port deviation: the flags are converted to 0xFE (open) / 0xFF (closed) as LuaCreateItemBagItem 1400C39A0 does
		for (int i = 0; i < MAX_SOCKET_OPTION; i++)
		{
			btSocketOption[i] = (btEnableSlot[i] == TRUE) ? 0xFE : 0xFF;
		}

		btMainAttribute = lpData->btElement | 0x10;
	}
	else if (g_ItemDropControl.MakeBagSpecialOption(lpData->iExc, RUUDSTORE_MAX_EXC, iType, btSocketOption, lpItem->m_ExtOption, &btMainAttribute) == false)
	{
		btNewOption = g_ItemDropControl.MakeBagExcOption(lpData->iExc, RUUDSTORE_MAX_EXC, iType, Option1, Option2, btSocketOption);	// 1404E1890
	}

	if (lpData->iExc[0] != ITEMDROP_EXC_MASTERY)	// the MasteryWeaponExcellentOption.xml draw sets its own
	{
		MakeItemBonusOption(iType, btSocketOption[MASTERY_SOCKET_BONUS_OPTION]);	// dump 140541290: legendary / mastery bonus
	}

	lpItem->m_Level = lpData->btLevel;
	lpItem->Convert(iType, Option1, Option2, Option3, btNewOption, btSetOption, 0, btSocketOption, btMainAttribute, 0, CURRENT_DB_VERSION);
	lpItem->m_Level = lpData->btLevel;
	lpItem->m_Durability = (lpData->btDurability != 0) ? lpData->btDurability : ItemGetDurability(iType, lpItem->m_Level, btNewOption, btSetOption);
}

// dump 140540660
bool CRuudStore::NpcTalk(OBJECTSTRUCT * lpNpc, OBJECTSTRUCT * lpObj)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE || (lpObj->m_IfState.use == 1) || this->m_bEnable == false)
	{
		return false;
	}

	lpObj->TargetNpcNumber = lpNpc->m_Index;
	lpObj->m_IfState.use = 1;
	lpObj->m_IfState.state = 0;
	lpObj->m_IfState.type = 3;
	lpObj->m_ShopTime = 0;
	this->m_mapPendingPrice.erase(lpObj->m_Index);	// a create answer lost with a previous user of the index

	PMSG_RUUDSTORE_TALK pTalk;

	memset(&pTalk, 0, sizeof(pTalk));
	PHeadSetBE((LPBYTE)&pTalk, S2C_NPC_TALK, sizeof(pTalk));
	pTalk.btResult = RUUDSTORE_TALK_RESULT;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pTalk, sizeof(pTalk));

	BYTE SendByte[sizeof(PMSG_SHOP_ITEM_LIST) + 255 * sizeof(PMSG_INVENTORYLIST)];
	PMSG_SHOP_ITEM_LIST * lpMsg = (PMSG_SHOP_ITEM_LIST *)SendByte;
	PMSG_INVENTORYLIST * lpEntry = (PMSG_INVENTORYLIST *)&SendByte[sizeof(PMSG_SHOP_ITEM_LIST)];
	int iCount = 0;

	for (std::map<int, RUUDSTORE_ITEM>::iterator it = this->m_mapItem.begin(); it != this->m_mapItem.end() && iCount < 255; it++)
	{
		if (it->second.btClass != lpObj->Class && it->second.btClass != 0xFF)
		{
			continue;
		}

		CItem Item;
		this->MakeItem(&it->second, &Item);

		lpEntry[iCount].Pos = it->first;
		ItemByteConvert(lpEntry[iCount].ItemInfo, Item);
		iCount++;
	}

	int iSize = sizeof(PMSG_SHOP_ITEM_LIST) + iCount * sizeof(PMSG_INVENTORYLIST);
	PHeadSetW(SendByte, 0x31, iSize);
	lpMsg->btType = RUUDSTORE_SHOP_TYPE;
	lpMsg->btCount = iCount;
	lpMsg->btTab = 0;

	IOCP.DataSend(lpObj->m_Index, SendByte, iSize);
	g_MonsterSoul.GCSendShopInfo(lpObj);	// dump 140540660 -> 140453810
	return true;
}

void CRuudStore::SendResult(int aIndex, BYTE btResult, BYTE btPos, CItem * lpItem)
{
	PMSG_RUUDSTORE_BUY pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0xF0, sizeof(pMsg));
	pMsg.btResult = btResult;
	pMsg.btPos = btPos;
	memset(pMsg.ItemInfo, 0, sizeof(pMsg.ItemInfo));

	if (lpItem != NULL)
	{
		ItemByteConvert(pMsg.ItemInfo, *lpItem);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 140540930
void CRuudStore::CGReqBuyItem(PMSG_REQ_RUUDSTORE_BUY * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (GSProtocol.PacketCheckTime(aIndex) == FALSE || lpObj->CloseType != -1 || lpObj->TargetNpcNumber == -1)
	{
		this->SendResult(aIndex, 0xFF, 0xFF, NULL);
		return;
	}

	if (lpObj->m_PlayerData->m_bItemLockCheck == false)	// dump CRuudStore::CGReqBuyItem: item lock, PD+256
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,521));
		this->SendResult(aIndex, 0xFF, 0xFF, NULL);
		return;
	}

	if (gObjFixInventoryPointer(aIndex) == false)
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %s, %d", __FILE__, __LINE__);
	}

	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true)
	{
		return;
	}

	if (lpObj->m_ShopTime == 0)
	{
		lpObj->m_ShopTime = 1;
	}

	if (lpObj->m_ShopTime > this->m_iShopTime)
	{
		if (lpObj->m_IfState.use != 0 && lpObj->m_IfState.type == 3)
		{
			lpObj->TargetNpcNumber = -1;
			lpObj->m_IfState.use = 0;
			lpObj->m_IfState.state = 0;
			lpObj->m_IfState.type = 0;
		}

		this->SendResult(aIndex, 0xFE, 0xFF, NULL);
		return;
	}

	if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 3)
	{
		this->SendResult(aIndex, 0xFF, 0xFF, NULL);
		return;
	}

	if (this->m_mapPendingPrice.find(aIndex) != this->m_mapPendingPrice.end())
	{
		this->SendResult(aIndex, 0xFF, 0xFF, NULL);
		return;
	}

	std::map<int, RUUDSTORE_ITEM>::iterator it = this->m_mapItem.find(lpMsg->btIndex);

	if (it == this->m_mapItem.end())
	{
		this->SendResult(aIndex, 0xFD, 0xFF, NULL);
		return;
	}

	RUUDSTORE_ITEM * lpData = &it->second;

	if (lpData->iPrice <= 0)
	{
		this->SendResult(aIndex, 0xFA, 0xFF, NULL);
		return;
	}

	if (lpObj->m_PlayerData->Ruud < lpData->iPrice)
	{
		this->SendResult(aIndex, 0xFC, 0xFF, NULL);
		return;
	}

	CItem Item;
	this->MakeItem(lpData, &Item);

	BYTE btSoulResult = 0;

	if (g_MonsterSoul.CanBuyConverter(lpObj, Item.m_Type, btSoulResult) == false)	// dump 140540930: one converter of each level, weekly purchases
	{
		this->SendResult(aIndex, btSoulResult, 0xFF, NULL);
		return;
	}

	if (g_CMuunSystem.IsMuunItem(Item.m_Type) == false)
	{
		LPITEM_ATTRIBUTE p = GetItemAttr(Item.m_Type);

		if (p == NULL || CheckInventoryEmptySpace(lpObj, p->Height, p->Width) == FALSE)
		{
			this->SendResult(aIndex, 0xFB, 0xFF, NULL);
			return;
		}
	}

	lpObj->m_PlayerData->Ruud -= lpData->iPrice;

	if (lpObj->m_PlayerData->Ruud < 0)
	{
		lpObj->m_PlayerData->Ruud = 0;
	}

	GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, 0, false);
	GJSetCharacterInfo(lpObj, aIndex, FALSE);
	this->m_mapPendingPrice[aIndex] = lpData->iPrice;

	// dump 140540C98: the duration in seconds, an expiry date for a Muun (CPeriodItemEx::GetExpireDate)
	time_t lDuration = (time_t)lpData->iDuration * 60;

	if (g_CMuunSystem.IsMuunItem(Item.m_Type) == TRUE)
	{
		lDuration = g_PeriodItemEx.GetExpireDate((DWORD)lDuration);
	}

	ItemCreateEx(aIndex, RUUDSTORE_ITEM_CREATE_MAP, 0, 0, Item.m_Type, Item.m_Level, Item.m_Durability, Item.m_Option1, Item.m_Option2, Item.m_Option3,
		aIndex, Item.m_NewOption, Item.m_SetOption, lDuration, Item.m_SocketOption, Item.m_BonusSocketOption, Item.m_ExtOption);

	g_Log.Add("[Ruud Shop][%s][%s] Buy Item %d (%s) Level %d Price %d Ruud (left %d)", lpObj->AccountID, lpObj->Name,
		Item.m_Type, Item.GetName(), Item.m_Level, lpData->iPrice, lpObj->m_PlayerData->Ruud);

	LuaPlugin_OnShopBuyItem(aIndex, &Item);	// Plugins\LuaAPI (dump CRuudStore::CGReqBuyItem -> 140541AD0)
}

// S22 IGC.GameServer_R_dump.exe sub_1403B80F0 case 0xD9 (ItemSerialCreateRecv, map 217): the bought item goes by its ItemKindA to the
// event inventory (11), the Muun inventory (12, with the expiry date of the create; a Muun without SetPeriod whose MuunInfo add
// option period is over is created expired) or the inventory, the client gets the item of that inventory and a Monster Soul
// converter is registered. Local guard: the Ruud of an item that could not be placed is returned (the dump only logs FAIL)
void CRuudStore::ItemCreateResult(int aIndex, CItem * lpItem, time_t lDuration)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iPrice = 0;
	std::map<int, int>::iterator it = this->m_mapPendingPrice.find(aIndex);

	if (it != this->m_mapPendingPrice.end())
	{
		iPrice = it->second;
		this->m_mapPendingPrice.erase(it);
	}

	int iKindA = GetItemKindA(lpItem->m_Type);
	BYTE btPos;

	if (iKindA == 11)
	{
		btPos = gObjEventInventoryInsertItem(aIndex, *lpItem);
	}

	else if (iKindA == 12)
	{
		CMuunInfo * pCMuunInfo = g_CMuunSystem.m_MuunInfoMng.GetMuunItemNumToMuunInfo(lpItem->m_Type);

		if (g_CMuunSystem.IsSetPeriodMuun(lpItem->m_Type) == false && g_CMuunSystem.IsMuunItem(lpItem->m_Type) == TRUE && pCMuunInfo != NULL &&
			g_CMuunSystem.IsAddOptionExpired(pCMuunInfo) == true)
		{
			lpItem->SetMuunItemPeriodExpire();
		}

		btPos = gObjMuunInventoryInsertItem(aIndex, *lpItem, lDuration);
	}

	else
	{
		btPos = gObjInventoryInsertItem(aIndex, *lpItem);
	}

	if (btPos == 0xFF)
	{
		lpObj->m_PlayerData->Ruud += iPrice;
		GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, 0, false);
		this->SendResult(aIndex, (iKindA == 12) ? 0xF8 : 0xFB, 0xFF, NULL);

		g_Log.Add("[Ruud Shop][ItemSerialCreateRecv][FAIL][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", ITEM_GET_TYPE(lpItem->m_Type),
			ITEM_GET_INDEX(lpItem->m_Type), lpItem->m_Level, lpItem->m_Number, lpObj->AccountID, lpObj->Name);
		return;
	}

	g_Log.Add("[Ruud Shop][ItemSerialCreateRecv][SUCCESS][Type:%d][Index:%d][Level:%d][Serial:%I64d][%s][%s]", ITEM_GET_TYPE(lpItem->m_Type),
		ITEM_GET_INDEX(lpItem->m_Type), lpItem->m_Level, lpItem->m_Number, lpObj->AccountID, lpObj->Name);

	if (iKindA == 11)
	{
		GSProtocol.GCEventInvenItemOneSend(aIndex, btPos);
	}

	else if (iKindA == 12)
	{
		GSProtocol.GCMuunInventoryItemOneSend(aIndex, btPos);
	}

	else
	{
		GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
	}

	if (g_MonsterSoul.IsConverter(lpItem->m_Type) == true)	// dump 1404550E0 / 140455EE0
	{
		g_MonsterSoul.AddConverter(lpObj, btPos);
	}

	this->SendResult(aIndex, 0, btPos, lpItem);
}
