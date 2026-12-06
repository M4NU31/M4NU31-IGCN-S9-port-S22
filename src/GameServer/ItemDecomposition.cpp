//////////////////////////////////////////////////////////////////////
// ItemDecomposition.cpp
#include "stdafx.h"
#include "ItemDecomposition.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "winutil.h"
#include "PentagramSystem.h"
#include "LuckyItemManager.h"
#include "ObjCalCharacter.h"
#include "CashShop.h"
#include "ItemSocketOptionSystem.h"
#include "JewelOfHarmonySystem.h"

CItemDecomposition g_ItemDecomposition;

#pragma pack (1)
struct PMSG_REQ_ITEM_DECOMPOSITION	// C1 81
{
	PBMSG_HEAD h;
	BYTE btPos;	// 3: inventory position
	BYTE btMode;	// 4: 1 manual, 2 auto
};

struct PMSG_ANS_ITEM_DECOMPOSITION	// C1 87, 12 bytes
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3
	int iItemType;	// 4
	int iItemCount;	// 8
};
#pragma pack ()

CItemDecomposition::CItemDecomposition()
{
	memset(this->m_Rate, 0, sizeof(this->m_Rate));
	memset(this->m_Reward, 0, sizeof(this->m_Reward));
}

CItemDecomposition::~CItemDecomposition()
{
}

bool CItemDecomposition::Load(LPSTR szFile)
{
	// S22 IGC.GameServer_R_dump.exe sub_14033CA30: the 7 rate / reward entries cleared (reward items -1); a reward entry
	// here is only read while bEnable is set, and the load then writes every item (-1 when Cat/Index are missing)
	memset(this->m_Rate, 0, sizeof(this->m_Rate));
	memset(this->m_Reward, 0, sizeof(this->m_Reward));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemDecomposition] Item Decomposition Script file Load failed. (%s)(%s)", szFile, res.description());
		return false;
	}

	pugi::xml_node main = file.child("ItemDecomposition");

	for (pugi::xml_node decomposition = main.child("RateSettings").child("Decomposition"); decomposition; decomposition = decomposition.next_sibling())
	{
		int iType = decomposition.attribute("Type").as_int(0);

		if (iType < 1 || iType > MAX_DECOMPOSITION_TYPE)
		{
			continue;
		}

		DECOMPOSITION_RATE & Rate = this->m_Rate[iType];

		Rate.bEnable = true;
		Rate.iRate[0] = decomposition.attribute("Normal_Rate").as_int(0);
		Rate.iRate[1] = decomposition.attribute("Rare_Rate").as_int(0);
		Rate.iRate[2] = decomposition.attribute("Epic_Rate").as_int(0);
		Rate.iReqMoneyManual = decomposition.attribute("ReqMoneyManual").as_int(0);
		Rate.iReqMoneyAuto = decomposition.attribute("ReqMoneyAuto").as_int(0);

		if (Rate.iRate[0] + Rate.iRate[1] + Rate.iRate[2] > 10000)
		{
			g_Log.MsgBox("[ItemDecomposition] Sum of rates greater than 10000, Type: %d", iType);
		}
	}

	for (pugi::xml_node item = main.child("RewardSettings").child("Item"); item; item = item.next_sibling())
	{
		int iType = item.attribute("DecompositionType").as_int(0);

		if (iType < 1 || iType > MAX_DECOMPOSITION_TYPE)
		{
			continue;
		}

		DECOMPOSITION_REWARD & Reward = this->m_Reward[iType];
		char szCat[16], szIndex[16], szCount[16];

		Reward.bEnable = true;

		for (int i = 0; i < 3; i++)
		{
			sprintf_s(szCat, sizeof(szCat), "Cat%d", i + 1);
			sprintf_s(szIndex, sizeof(szIndex), "Index%d", i + 1);
			sprintf_s(szCount, sizeof(szCount), "Count%d", i + 1);

			int iCat = item.attribute(szCat).as_int(-1);
			int iIndex = item.attribute(szIndex).as_int(-1);

			Reward.iItem[i] = (iCat < 0 || iIndex < 0) ? -1 : ITEMGET(iCat, iIndex);
			Reward.iCount[i] = item.attribute(szCount).as_int(0);
		}
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_14033D030: 1 excellent, 2 set, 3 errtel (IsErrtel 1405BC610: mastery errtels and the
// PentagramJewelOptionValue ones, not the mithril), 4 pentagram (IsKindPentagram 1405BC520: KindA 25 / KindB 43),
// 5 guardian mount (KindB 79), 6 artifact (KindA 28), 7 expired period item
int CItemDecomposition::GetDecompositionType(CItem * lpItem)
{
	if (lpItem->IsExtItem() == TRUE)
	{
		return DECOMPOSITION_TYPE_EXCELLENT;
	}

	if (lpItem->IsSetItem() == TRUE)
	{
		return DECOMPOSITION_TYPE_SET;
	}

	if (g_PentagramSystem.IsErrtel(lpItem->m_Type) == true)	// 14033D096
	{
		return DECOMPOSITION_TYPE_ERRTEL;
	}

	if (g_PentagramSystem.IsKindPentagram(lpItem->m_Type) == true)	// 14033D0A9
	{
		return DECOMPOSITION_TYPE_PENTAGRAM;
	}

	if (ItemAttribute[lpItem->m_Type].ItemKindB == 79)
	{
		return DECOMPOSITION_TYPE_GUARDIAN_MOUNT;
	}

	if (ItemAttribute[lpItem->m_Type].ItemKindA == 28)
	{
		return DECOMPOSITION_TYPE_ARTIFACT;
	}

	if (lpItem->IsPeriodItem() == TRUE && lpItem->IsPeriodItemExpire() == TRUE)
	{
		return DECOMPOSITION_TYPE_EXPIRED;
	}

	return 0;
}

bool CItemDecomposition::Decompose(int aIndex, BYTE btPos, BYTE btMode, int & iItemType, int & iItemCount)
{
	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItem = &lpObj->pInventory[btPos];
	int iType = this->GetDecompositionType(lpItem);

	if (iType < 1 || iType > MAX_DECOMPOSITION_TYPE || this->m_Rate[iType].bEnable == false)
	{
		g_Log.Add("[ItemDecomposition][%s][%s] Fail - DecompositionInfo is NULL.", lpObj->AccountID, lpObj->Name);
		return false;
	}

	DECOMPOSITION_RATE & Rate = this->m_Rate[iType];
	int iMoney = (btMode == 1) ? Rate.iReqMoneyManual : ((btMode == 2) ? Rate.iReqMoneyAuto : 0);

	if (lpObj->m_PlayerData->Money < iMoney)
	{
		g_Log.Add("[ItemDecomposition][%s][%s] Fail - Not enough money.", lpObj->AccountID, lpObj->Name);
		return false;
	}

	int iRand = rand() % 10000 + 1;
	int iSum = 0;
	int iReward = 0;

	for (iReward = 0; iReward < 3; iReward++)
	{
		if (Rate.iRate[iReward] > 0)
		{
			iSum += Rate.iRate[iReward];
		}

		if (iRand <= iSum)
		{
			break;
		}
	}

	if (this->m_Reward[iType].bEnable == false)
	{
		g_Log.Add("[ItemDecomposition][%s][%s] Fail - RewardInfo is NULL", lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (iReward > 2)
	{
		g_Log.Add("[ItemDecomposition][%s][%s] Fail - RewardIndex beyond scope", lpObj->AccountID, lpObj->Name);
		return false;
	}

	iItemType = this->m_Reward[iType].iItem[iReward];
	iItemCount = this->m_Reward[iType].iCount[iReward];

	if (iItemType == -1)
	{
		g_Log.Add("[ItemDecomposition][%s][%s] Fail - Invalid RewardCount, DecompositionType: %d", lpObj->AccountID, lpObj->Name, iType);
		return false;
	}

	// dump 14033D3DB..14033D673: the full source item log (exc. options, 380, harmony, sockets and main attribute)
	BYTE ExOption[MAX_EXOPTION_SIZE];

	ItemIsBufExOption(ExOption, lpItem);

	g_Log.Add("[ItemDecomposition][%s][%s] ItemDecomposition SourceItem[SourceItem:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
		lpObj->AccountID, lpObj->Name, lpItem->GetName(), lpItem->m_Level, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_Number, (int)lpItem->m_Durability,
		ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], ExOption[7], ExOption[8], ExOption[9], ExOption[10],
		lpItem->m_SetOption, lpItem->m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemOptionLevel(lpItem), g_kJewelOfHarmonySystem.GetItemStrengthenOption(lpItem),
		g_SocketOptionSystem.GetSocketSlot(lpItem, 0), g_SocketOptionSystem.GetSocketSlot(lpItem, 1), g_SocketOptionSystem.GetSocketSlot(lpItem, 2), g_SocketOptionSystem.GetSocketSlot(lpItem, 3),
		g_SocketOptionSystem.GetSocketSlot(lpItem, 4), lpItem->m_BonusSocketOption);

	lpObj->m_PlayerData->Money -= iMoney;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	gObjInventoryDeleteItem(aIndex, btPos);
	GSProtocol.GCInventoryItemDeleteSend(aIndex, btPos, 1);

	for (int i = 0; i < iItemCount; i++)
	{
		ItemSerialCreateSend(aIndex, 235, 0, 0, iItemType, 0, 1, 0, 0, 0, aIndex, 0, 0, 0, NULL, 0);
	}

	g_Log.Add("[ItemDecomposition][%s][%s] Success! - ResultItemType:%d, ItemCount:%d", lpObj->AccountID, lpObj->Name, iItemType, iItemCount);
	g_SeasonPassMng.MissionProgress(lpObj->m_Index, SEASONPASS_MISSION_DECOMPOSE, 1);
	return true;
}

// C1 81 -> C1 87 (dump 14061CCC0): no reply when the packet comes too fast (PacketCheckTime); the item (position up to 204, no
// lower bound as the dump) must not be a cash / premium / living period / lucky item, a 12,222 / 232 / 242 / 252 one or of the
// ItemKindA 2 / 4 / 5 / 6 / 11 / 12 / 13 / 16 / 17
void CItemDecomposition::CGReqDecomposition(LPBYTE aRecv, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_REQ_ITEM_DECOMPOSITION * lpMsg = (PMSG_REQ_ITEM_DECOMPOSITION *)aRecv;
	BYTE btPos = lpMsg->btPos;
	PMSG_ANS_ITEM_DECOMPOSITION pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0x87, sizeof(pMsg));

	if (lpObj->CloseType != -1)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	if (GSProtocol.PacketCheckTime(aIndex) == false)	// 14061CD39
	{
		return;
	}

	// an empty slot fails as the dump's GetItemAttr (14061CDF4) of its type
	if (lpObj->m_PlayerData->m_bSecurityCheck == false || btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	CItem * lpItem = &lpObj->pInventory[btPos];
	int iType = lpItem->m_Type;
	BYTE btKindA = ItemAttribute[iType].ItemKindA;

	if (IsCashItem(iType) == TRUE || IsPremiumItem(iType) == TRUE || (lpItem->IsPeriodItem() == TRUE && lpItem->IsPeriodItemExpire() == FALSE) ||
		g_LuckyItemManager.IsLuckyItemEquipment(iType) == TRUE ||
		iType == ITEMGET(12,222) || iType == ITEMGET(12,232) || iType == ITEMGET(12,242) || iType == ITEMGET(12,252) ||
		btKindA == 2 || btKindA == 4 || btKindA == 5 || btKindA == 6 || btKindA == 11 || btKindA == 12 || btKindA == 13 || btKindA == 16 || btKindA == 17)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iItemType = 0;
	int iItemCount = 0;

	if (this->Decompose(aIndex, btPos, lpMsg->btMode, iItemType, iItemCount) == true)
	{
		pMsg.btResult = 1;
		pMsg.iItemType = iItemType;
		pMsg.iItemCount = iItemCount;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	gObjCalCharacter.CalcCharacter(aIndex);
}
