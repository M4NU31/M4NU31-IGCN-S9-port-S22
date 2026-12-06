// HarmonyOptionRenewal.cpp: S22 harmony options of weapons / armors (dump 140342820..140345CE0)
#include "stdafx.h"
#include "HarmonyOptionRenewal.h"
#include "ItemRestriction.h"
#include "ObjCalCharacter.h"
#include "user.h"
#include "protocol.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "configread.h"
#include "CastleSiegeSync.h"
#include "LuckyItemManager.h"
#include "JewelOfHarmonySystem.h"
#include "AnniversaryEvent.h"
#include "pugixml.hpp"

CHarmonyOptionRenewal g_HarmonyOptionRenewal;

static_assert(sizeof(PMSG_ANS_HARMONY_RENEWAL) == 14, "PMSG_ANS_HARMONY_RENEWAL");
static_assert(sizeof(PMSG_HARMONY_RENEWAL_LIST) == 8, "PMSG_HARMONY_RENEWAL_LIST");
static_assert(sizeof(PMSG_HARMONY_RENEWAL_ENTRY) == 10, "PMSG_HARMONY_RENEWAL_ENTRY");
static_assert(sizeof(PMSG_ANS_HARMONY_SMELT_MIX) == 9, "PMSG_ANS_HARMONY_SMELT_MIX");
static_assert(sizeof(SDHP_HARMONY_ITEM_HEAD) == 32, "SDHP_HARMONY_ITEM_HEAD");
static_assert(sizeof(SDHP_REQ_HARMONY_ITEM_LOAD) == 36, "SDHP_REQ_HARMONY_ITEM_LOAD");
static_assert(sizeof(SDHP_HARMONY_ITEM_SERIAL) == 16, "SDHP_HARMONY_ITEM_SERIAL");
static_assert(sizeof(SDHP_ANS_HARMONY_ITEM_LOAD_ENTRY) == 32, "SDHP_ANS_HARMONY_ITEM_LOAD_ENTRY");
static_assert(sizeof(SDHP_REQ_HARMONY_ITEM_SAVE) == 16, "SDHP_REQ_HARMONY_ITEM_SAVE");
static_assert(sizeof(SDHP_HARMONY_ITEM_SAVE_ENTRY) == 24, "SDHP_HARMONY_ITEM_SAVE_ENTRY");
static_assert(sizeof(SDHP_REQ_HARMONY_ITEM_DELETE) == 24, "SDHP_REQ_HARMONY_ITEM_DELETE");

// option index of the type -> USER_DATA::m_wHarmonyRenewalEffect (dump 1403437D0), -1 = no effect
static const int s_iHarmonyEffect[4][14] =
{
	// 0   1   2   3   4   5   6   7   8   9   10  11  12  13
	{ -1,  0,  1,  3,  4,  5,  6,  7,  8,  9, 10, 11, -1, -1 },	// physical
	{ -1,  0,  1,  3,  4, 12,  6,  7,  8,  9, 10, 13, -1, -1 },	// magical
	{ -1,  2, 14, -1, 15, 16, 17, 18, 19, 20,  9, 21, -1, 22 },	// defensive
	{ -1,  0,  1,  3,  4, 23,  6,  7,  8,  9, 10, 24, -1, -1 },	// books
};

CHarmonyOptionRenewal::CHarmonyOptionRenewal()
{
}

CHarmonyOptionRenewal::~CHarmonyOptionRenewal()
{
}

// dump 140342820
bool CHarmonyOptionRenewal::Load(const char * szFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFileName, res.description());
		return false;
	}

	this->m_mapOption.clear();
	this->m_mapBonus.clear();

	pugi::xml_node Root = file.child("HarmonySystem");

	for (pugi::xml_node Type = Root.child("Type"); Type; Type = Type.next_sibling("Type"))
	{
		std::vector<HARMONY_RENEWAL_OPTION_INFO> & vecOption = this->m_mapOption[Type.attribute("ID").as_int(-1)];

		for (pugi::xml_node Option = Type.child("Option"); Option; Option = Option.next_sibling())
		{
			HARMONY_RENEWAL_OPTION_INFO Info;

			Info.iIndex = Option.attribute("Index").as_int(0);
			Info.strName = Option.attribute("Name").as_string("");
			Info.iRandomWeight = Option.attribute("RandomWeight").as_int(0);
			Info.iRangeVal1 = Option.attribute("RangeVal1").as_int(0);
			Info.iRangeVal2 = Option.attribute("RangeVal2").as_int(0);
			Info.iRangeVal3 = Option.attribute("RangeVal3").as_int(0);
			Info.iMaxVal = Option.attribute("MaxVal").as_int(0);
			Info.iDisplayType = Option.attribute("DisplayType").as_int(0);
			vecOption.push_back(Info);
		}
	}

	for (pugi::xml_node Option = Root.child("Bonus").child("Option"); Option; Option = Option.next_sibling())
	{
		HARMONY_RENEWAL_BONUS Bonus;

		Bonus.iLevel = Option.attribute("Level").as_int(0);
		Bonus.iLowerStoneRate = Option.attribute("LowerStoneRate").as_int(10);
		Bonus.iHigherStoneRate = Option.attribute("HigherStoneRate").as_int(50);
		this->m_mapBonus[Bonus.iLevel] = Bonus;
	}

	g_Log.AddC(TColor::Purple, "[HarmonyOptionRenewal] File loaded");
	return true;
}

// dump 140342FC0: by ItemKindB (1406BE170: weapons 1..9 physical, staffs 12 / 13 magical, book 14, shields and armors 15..20 defensive)
int CHarmonyOptionRenewal::GetHarmonyType(int iItemType)
{
	if (iItemType < 0 || iItemType >= MAX_ITEMS)
	{
		return HARMONY_RENEWAL_TYPE_NONE;
	}

	switch (ItemAttribute[iItemType].ItemKindB)
	{
		case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 75: case 81: case 123:
			return HARMONY_RENEWAL_TYPE_PHYSICAL;
		case 12: case 13: case 78: case 84: case 89: case 90: case 114: case 115: case 124:
			return HARMONY_RENEWAL_TYPE_MAGICAL;
		case 15: case 16: case 17: case 18: case 19: case 20:
			return HARMONY_RENEWAL_TYPE_DEFENSIVE;
		case 14:
			return HARMONY_RENEWAL_TYPE_BOOK;
	}

	return HARMONY_RENEWAL_TYPE_NONE;
}

// dump 1403433B0: excellent / socket / ancient items +9 of a harmony type
bool CHarmonyOptionRenewal::IsRenewalItem(CItem * lpItem)
{
	if (lpItem == NULL || lpItem->IsItem() == FALSE || this->GetHarmonyType(lpItem->m_Type) == HARMONY_RENEWAL_TYPE_NONE || lpItem->m_Level < 9)
	{
		return false;
	}

	if (lpItem->IsExtItem() != FALSE || lpItem->IsSetItem() != FALSE)
	{
		return true;
	}

	for (int i = 0; i < MAX_SOCKET_OPTION; i++)
	{
		if (lpItem->m_SocketOption[i] != 0xFF)
		{
			return true;
		}
	}

	return false;
}

bool CHarmonyOptionRenewal::HasOptions(CItem * lpItem)	// dump 1406BDBC0
{
	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		if (lpItem->m_btHarmonyOption[i] != 0xFF)
		{
			return true;
		}
	}

	return false;
}

HARMONY_RENEWAL_OPTION_INFO * CHarmonyOptionRenewal::GetOptionInfo(int iHarmonyType, int iIndex)	// dump 140343230
{
	std::map<int, std::vector<HARMONY_RENEWAL_OPTION_INFO> >::iterator it = this->m_mapOption.find(iHarmonyType);

	if (it == this->m_mapOption.end())
	{
		return NULL;
	}

	for (size_t i = 0; i < it->second.size(); i++)
	{
		if (it->second[i].iIndex == iIndex)
		{
			return &it->second[i];
		}
	}

	return NULL;
}

WORD CHarmonyOptionRenewal::GetServerGroup()
{
	return g_ConfigRead.server.GetGameServerCode() / 20;
}

CItem * CHarmonyOptionRenewal::GetStorageItem(LPOBJ lpObj, int iStorage, int iPos)
{
	switch (iStorage)
	{
		case HARMONY_STORAGE_INVENTORY:	return (iPos >= 0 && iPos < INVENTORY_SIZE) ? &lpObj->pInventory[iPos] : NULL;
		case HARMONY_STORAGE_TRADE:		return (iPos >= 0 && iPos < TRADE_BOX_SIZE) ? &lpObj->Trade[iPos] : NULL;
		case HARMONY_STORAGE_WAREHOUSE:	return (iPos >= 0 && iPos < WAREHOUSE_SIZE) ? &lpObj->pWarehouse[iPos] : NULL;
		case HARMONY_STORAGE_CHAOSBOX:	return (iPos >= 0 && iPos < CHAOS_BOX_SIZE && lpObj->pChaosBox != NULL) ? &lpObj->pChaosBox[iPos] : NULL;
	}

	return NULL;
}

// the item keeps the option count in the high nibble of m_ExtOption[0] (0xF = none), the bonus level in the low one
void CHarmonyOptionRenewal::SetOptionCount(CItem * lpItem)
{
	int iCount = 0;

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		if (lpItem->m_btHarmonyOption[i] != 0xFF)
		{
			iCount++;
		}
	}

	lpItem->m_ExtOption[0] = (lpItem->m_ExtOption[0] & 0x0F) | ((iCount != 0) ? (iCount << 4) : 0xF0);
}

void CHarmonyOptionRenewal::SendResult(int aIndex, BYTE btResult, BYTE * lpIndex, WORD * lpValue)	// 55:3C
{
	PMSG_ANS_HARMONY_RENEWAL pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x3C, sizeof(pMsg));
	pMsg.btResult = btResult;

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		pMsg.Option[i].btIndex = (lpIndex != NULL) ? lpIndex[i] : 0xFF;
		pMsg.Option[i].wValue = (lpValue != NULL) ? lpValue[i] : 0xFFFF;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 140345AF0: 1..3 options by RandomWeight without repeats; the value in [1, RangeVal1], [RangeVal1, RangeVal2],
// [RangeVal2, RangeVal3] or MaxVal with the same chance
void CHarmonyOptionRenewal::GenerateOptions(LPOBJ lpObj, int iHarmonyType, BYTE btItemPos, BYTE btJewelPos, UINT64 Serial)
{
	HARMONY_RENEWAL_PENDING & Pending = lpObj->m_PlayerData->m_HarmonyRenewalPending;
	std::vector<HARMONY_RENEWAL_OPTION_INFO> vecPool = this->m_mapOption[iHarmonyType];

	Pending.Clear();
	Pending.bActive = true;

	int iCount = rand() % MAX_HARMONY_RENEWAL_OPTION + 1;

	for (int n = 0; n < iCount; n++)
	{
		int iTotal = 0;

		for (size_t i = 0; i < vecPool.size(); i++)
		{
			iTotal += vecPool[i].iRandomWeight;
		}

		if (iTotal <= 0)
		{
			continue;
		}

		int iRand = rand() % iTotal;
		size_t iPick = 0;

		for (; iPick < vecPool.size(); iPick++)
		{
			if (iRand < vecPool[iPick].iRandomWeight)
			{
				break;
			}

			iRand -= vecPool[iPick].iRandomWeight;
		}

		if (iPick >= vecPool.size())
		{
			continue;
		}

		HARMONY_RENEWAL_OPTION_INFO & Info = vecPool[iPick];
		int iValue = 0;

		switch (rand() % 4)
		{
			case 0:	iValue = rand() % ((Info.iRangeVal1 < 1) ? 1 : Info.iRangeVal1) + 1; break;
			case 1:	iValue = Info.iRangeVal1 + rand() % (((Info.iRangeVal2 - Info.iRangeVal1 + 1) < 1) ? 1 : (Info.iRangeVal2 - Info.iRangeVal1 + 1)); break;
			case 2:	iValue = Info.iRangeVal2 + rand() % (((Info.iRangeVal3 - Info.iRangeVal2 + 1) < 1) ? 1 : (Info.iRangeVal3 - Info.iRangeVal2 + 1)); break;
			default:	iValue = Info.iMaxVal; break;
		}

		Pending.btIndex[n] = Info.iIndex;
		Pending.wValue[n] = iValue;
		vecPool.erase(vecPool.begin() + iPick);
	}

	Pending.Serial = Serial;
	Pending.btItemPos = btItemPos;
	Pending.btJewelPos = btJewelPos;
}

// B1:09 (dump 14061F8D0 / 1403430C0)
void CHarmonyOptionRenewal::CGReqMix(PMSG_REQ_HARMONY_RENEWAL_MIX * lpMsg, int aIndex)
{
	if (lpMsg->btItemPos >= INVENTORY_SIZE || lpMsg->btJewelPos >= INVENTORY_SIZE || ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItem = &lpObj->pInventory[lpMsg->btItemPos];
	CItem * lpJewel = &lpObj->pInventory[lpMsg->btJewelPos];
	bool bFail = true;

	if (lpObj->m_PlayerData->Money < HARMONY_RENEWAL_MIX_MONEY)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Not enough zen.", lpObj->AccountID, lpObj->Name);
	}
	else if (lpJewel->IsItem() == FALSE || lpJewel->m_Type != ITEMGET(14,42))
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Harmony Jewel not found.", lpObj->AccountID, lpObj->Name);
	}
	else if (lpItem->IsItem() == TRUE && lpItem->IsSetItem() != FALSE && g_ConfigRead.data.common.AncHarmonyLimit == false)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Ancient Item can't be used (AncHarmonyLimit)", lpObj->AccountID, lpObj->Name);
	}
	else if (g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) == TRUE)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Lucky Item can't be used", lpObj->AccountID, lpObj->Name);
	}
	else if (lpItem->m_Number == 0)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Item with Serial 0 can't be used", lpObj->AccountID, lpObj->Name);
	}
	else if (g_ItemRestriction.IsBlocked(lpObj, lpItem, g_ItemRestriction.m_bAllowJewelOfHarmonyMix) == true)	// dump 14061FA93
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Restricted Item can't be used", lpObj->AccountID, lpObj->Name);
	}
	else if (this->IsRenewalItem(lpItem) == true)
	{
		bFail = false;
	}

	if (bFail == true)
	{
		this->SendResult(aIndex, 1, NULL, NULL);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,837), aIndex, 1);
		return;
	}

	this->GenerateOptions(lpObj, this->GetHarmonyType(lpItem->m_Type), lpMsg->btItemPos, lpMsg->btJewelPos, lpItem->m_Number);

	HARMONY_RENEWAL_PENDING & Pending = lpObj->m_PlayerData->m_HarmonyRenewalPending;

	g_Log.Add("[HarmonyOptionRenewal] [%s][%s] Generated Harmony Options Item[%s][Serial:%I64d] Opt:[%d][%d][%d][%d][%d][%d]", lpObj->AccountID,
		lpObj->Name, ItemAttribute[lpItem->m_Type].Name, lpItem->m_Number, Pending.btIndex[0], Pending.wValue[0], Pending.btIndex[1],
		Pending.wValue[1], Pending.btIndex[2], Pending.wValue[2]);

	lpObj->m_PlayerData->Money -= HARMONY_RENEWAL_MIX_MONEY;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	gObjDeleteItemCount(&gObj[aIndex], ITEMGET(14,42), 1, "Harmony UI Mix");	// dump 14061FBD9

	this->SendResult(aIndex, 0, Pending.btIndex, Pending.wValue);
}

// B1:3F (dump 14061FC70; the confirmation itself is virtualized): keep or drop the generated options
void CHarmonyOptionRenewal::CGReqConfirm(PMSG_REQ_HARMONY_RENEWAL_CONFIRM * lpMsg, int aIndex)
{
	if (lpMsg->btItemPos >= INVENTORY_SIZE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.AddC(TColor::Red, "[HarmonyOptionRenewal]error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->ChaosLock == TRUE)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Already Used Chaos", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_IfState.use != 1 || lpObj->m_IfState.type != HARMONY_RENEWAL_INTERFACE)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Hack-Attempt to confirm Options without using NPC.", lpObj->AccountID, lpObj->Name);
		return;
	}

	HARMONY_RENEWAL_PENDING & Pending = lpObj->m_PlayerData->m_HarmonyRenewalPending;
	CItem * lpItem = &lpObj->pInventory[lpMsg->btItemPos];

	if (lpMsg->btConfirm != 1 || Pending.bActive == false || Pending.btItemPos != lpMsg->btItemPos || lpItem->IsItem() == FALSE ||
		lpItem->m_Number != Pending.Serial)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Cancel mix. ", lpObj->AccountID, lpObj->Name);
		Pending.Clear();
		GJSetCharacterInfo(lpObj, aIndex, FALSE);
		this->SendResult(aIndex, 1, NULL, NULL);
		return;
	}

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		lpItem->m_btHarmonyOption[i] = Pending.btIndex[i];
		lpItem->m_wHarmonyValue[i] = Pending.wValue[i];
	}

	lpItem->m_bHarmonyData = true;
	lpItem->m_ExtOption[0] |= 0x0F;	// new options, no bonus level
	this->SetOptionCount(lpItem);
	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
		lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, lpItem->m_PeriodItemOption, CURRENT_DB_VERSION);

	g_Log.Add("[HarmonyOptionRenewal][%s][%s] Confirm mix. Item[%s][Serial:%I64d] Opt:[%d][%d][%d][%d][%d][%d]", lpObj->AccountID, lpObj->Name,
		ItemAttribute[lpItem->m_Type].Name, lpItem->m_Number, Pending.btIndex[0], Pending.wValue[0], Pending.btIndex[1], Pending.wValue[1],
		Pending.btIndex[2], Pending.wValue[2]);

	g_AnniversaryEvent.AddProgress(aIndex, -1, ANNIVERSARY_OBJ_HARMONY, -1);	// dump 1406203A2

	Pending.Clear();
	GSProtocol.GCInventoryItemOneSend(aIndex, lpMsg->btItemPos);
	this->GDReqSave(aIndex, HARMONY_STORAGE_INVENTORY);
	GJSetCharacterInfo(lpObj, aIndex, FALSE);
	this->SendResult(aIndex, 1, NULL, NULL);
	this->GCSendItemOption(aIndex, HARMONY_STORAGE_INVENTORY, lpMsg->btItemPos);

	if (lpMsg->btItemPos < INVETORY_WEAR_SIZE)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}
}

// B1:3C (dump 1406204E0): 200.000 zen per option, also the old harmony option
void CHarmonyOptionRenewal::CGReqRemove(PMSG_REQ_HARMONY_RENEWAL_REMOVE * lpMsg, int aIndex)
{
	if (lpMsg->btItemPos >= INVENTORY_SIZE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.AddC(TColor::Red, "[HarmonyOptionRenewal]error-L3 [%s][%d]", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItem = &lpObj->pInventory[lpMsg->btItemPos];

	if (lpObj->ChaosLock == TRUE)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Already Used Chaos", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_IfState.use != 1)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Hack-Attempt to confirm Options without using NPC", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpItem->IsItem() == FALSE)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Item Dont exist Pos: %d", lpObj->AccountID, lpObj->Name, lpMsg->btItemPos);
		return;
	}

	if ((this->IsRenewalItem(lpItem) == false || this->HasOptions(lpItem) == false) && g_kJewelOfHarmonySystem.IsStrengthenByJewelOfHarmony(lpItem) == FALSE)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Item is not Harmony Strengthened Pos: %d", lpObj->AccountID, lpObj->Name, lpMsg->btItemPos);
		return;
	}

	int iMoney = 0;

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		if (lpItem->m_btHarmonyOption[i] != 0xFF)
		{
			iMoney += HARMONY_RENEWAL_REMOVE_MONEY;
		}
	}

	if (lpObj->m_PlayerData->Money < iMoney)
	{
		g_Log.Add("[HarmonyOptionRenewal][%s][%s] Not enough zen.", lpObj->AccountID, lpObj->Name);
		return;
	}

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		lpItem->m_btHarmonyOption[i] = 0xFF;
		lpItem->m_wHarmonyValue[i] = 0xFFFF;
	}

	lpItem->m_JewelOfHarmonyOption = 0;
	lpItem->m_bHarmonyData = false;
	lpItem->m_ExtOption[0] = 0xFF;

	g_Log.Add("[HarmonyOptionRenewal][%s][%s] Removed Harmony Strengthened options for %s Serial %I64d", lpObj->AccountID, lpObj->Name,
		ItemAttribute[lpItem->m_Type].Name, lpItem->m_Number);

	GSProtocol.GCInventoryItemOneSend(aIndex, lpMsg->btItemPos);
	lpObj->m_PlayerData->Money -= iMoney;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	gObjDeleteItemCount(&gObj[aIndex], ITEMGET(14,44), 1, "Harmony UI Mix");	// dump 1406207AE
	this->SendResult(aIndex, 1, NULL, NULL);
	this->GDReqDelete(aIndex, lpItem->m_Number);

	if (lpMsg->btItemPos < INVETORY_WEAR_SIZE)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}
}

// B1:3B
void CHarmonyOptionRenewal::CGReqItemOption(PMSG_REQ_HARMONY_RENEWAL_ITEM * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	this->GCSendItemOption(aIndex, lpMsg->btStorage, lpMsg->btPos);
}

// B1:3E (dump 140344EE0)
void CHarmonyOptionRenewal::CGReqOptionList(PMSG_REQ_HARMONY_RENEWAL_LIST * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	this->GCSendOptionList(aIndex, lpMsg->btStorage);
}

// C2 55:37 with one item, the header alone when the item has no options
void CHarmonyOptionRenewal::GCSendItemOption(int aIndex, int iStorage, int iPos)
{
	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItem = this->GetStorageItem(lpObj, iStorage, iPos);
	BYTE btBuf[sizeof(PMSG_HARMONY_RENEWAL_LIST) + sizeof(PMSG_HARMONY_RENEWAL_ENTRY)];
	PMSG_HARMONY_RENEWAL_LIST * lpMsg = (PMSG_HARMONY_RENEWAL_LIST *)btBuf;
	PMSG_HARMONY_RENEWAL_ENTRY * lpEntry = (PMSG_HARMONY_RENEWAL_ENTRY *)&btBuf[sizeof(PMSG_HARMONY_RENEWAL_LIST)];

	memset(btBuf, 0, sizeof(btBuf));
	lpMsg->btStorage = iStorage;

	if (lpItem != NULL && lpItem->IsItem() == TRUE && lpItem->m_Number != 0 && this->IsRenewalItem(lpItem) == true && this->HasOptions(lpItem) == true)
	{
		lpEntry->btPos = iPos;

		for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
		{
			lpEntry->Option[i].btIndex = lpItem->m_btHarmonyOption[i];
			lpEntry->Option[i].wValue = lpItem->m_wHarmonyValue[i];
		}

		lpMsg->wCount = 1;
	}

	int iSize = sizeof(PMSG_HARMONY_RENEWAL_LIST) + lpMsg->wCount * sizeof(PMSG_HARMONY_RENEWAL_ENTRY);
	PHeadSubSetW(btBuf, 0x55, 0x37, iSize);
	IOCP.DataSend(aIndex, btBuf, iSize);
}

// C2 55:37 with every item of the inventory (storage 0) or the warehouse (storage 2) that has options
void CHarmonyOptionRenewal::GCSendOptionList(int aIndex, int iStorage)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iMax = (iStorage == HARMONY_STORAGE_WAREHOUSE) ? WAREHOUSE_SIZE : ((iStorage == HARMONY_STORAGE_INVENTORY) ? INVENTORY_SIZE : 0);
	static BYTE btBuf[sizeof(PMSG_HARMONY_RENEWAL_LIST) + WAREHOUSE_SIZE * sizeof(PMSG_HARMONY_RENEWAL_ENTRY)];
	PMSG_HARMONY_RENEWAL_LIST * lpMsg = (PMSG_HARMONY_RENEWAL_LIST *)btBuf;
	PMSG_HARMONY_RENEWAL_ENTRY * lpEntry = (PMSG_HARMONY_RENEWAL_ENTRY *)&btBuf[sizeof(PMSG_HARMONY_RENEWAL_LIST)];

	memset(btBuf, 0, sizeof(PMSG_HARMONY_RENEWAL_LIST));
	lpMsg->btStorage = iStorage;

	for (int i = 0; i < iMax; i++)
	{
		CItem * lpItem = this->GetStorageItem(lpObj, iStorage, i);

		if (lpItem == NULL || lpItem->IsItem() == FALSE || lpItem->m_Number == 0 || this->IsRenewalItem(lpItem) == false || this->HasOptions(lpItem) == false)
		{
			continue;
		}

		PMSG_HARMONY_RENEWAL_ENTRY & Entry = lpEntry[lpMsg->wCount++];

		Entry.btPos = i;

		for (int n = 0; n < MAX_HARMONY_RENEWAL_OPTION; n++)
		{
			Entry.Option[n].btIndex = lpItem->m_btHarmonyOption[n];
			Entry.Option[n].wValue = lpItem->m_wHarmonyValue[n];
		}
	}

	int iSize = sizeof(PMSG_HARMONY_RENEWAL_LIST) + lpMsg->wCount * sizeof(PMSG_HARMONY_RENEWAL_ENTRY);
	PHeadSubSetW(btBuf, 0x55, 0x37, iSize);
	IOCP.DataSend(aIndex, btBuf, iSize);
}

// dump 1403451D0: the options of an item the trade partner put in the trade box
void CHarmonyOptionRenewal::GCSendTradeItemOption(int aIndex, int iOwnerIndex, int iPos)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(iOwnerIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[iOwnerIndex].Type != OBJ_USER)
	{
		return;
	}

	CItem * lpItem = this->GetStorageItem(&gObj[iOwnerIndex], HARMONY_STORAGE_TRADE, iPos);

	if (lpItem == NULL || lpItem->IsItem() == FALSE || lpItem->m_Number == 0 || this->IsRenewalItem(lpItem) == false || this->HasOptions(lpItem) == false)
	{
		return;
	}

	BYTE btBuf[sizeof(PMSG_HARMONY_RENEWAL_LIST) + sizeof(PMSG_HARMONY_RENEWAL_ENTRY)];
	PMSG_HARMONY_RENEWAL_LIST * lpMsg = (PMSG_HARMONY_RENEWAL_LIST *)btBuf;
	PMSG_HARMONY_RENEWAL_ENTRY * lpEntry = (PMSG_HARMONY_RENEWAL_ENTRY *)&btBuf[sizeof(PMSG_HARMONY_RENEWAL_LIST)];

	PHeadSubSetW(btBuf, 0x55, 0x37, sizeof(btBuf));
	lpMsg->btStorage = HARMONY_STORAGE_TRADE_TARGET;
	lpMsg->wCount = 1;
	lpEntry->btPos = iPos;

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		lpEntry->Option[i].btIndex = lpItem->m_btHarmonyOption[i];
		lpEntry->Option[i].wValue = lpItem->m_wHarmonyValue[i];
	}

	IOCP.DataSend(aIndex, btBuf, sizeof(btBuf));
}

bool CHarmonyOptionRenewal::CanUseMix(LPOBJ lpObj, const char * szLog)
{
	if (lpObj->CloseType != -1)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not CloseType %d", szLog, lpObj->AccountID, lpObj->Name, lpObj->CloseType);
		return false;
	}

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not MapSvrMoveReq", szLog, lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[%s][Fail][%s][%s] State is OBJST_DELCMD", szLog, lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not MapSvrMoveQuit", szLog, lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->ChaosLock == TRUE)
	{
		g_Log.Add("[%s] [%s][%s] Inventory ChaosLock ON! - Cannot %s.", szLog, lpObj->AccountID, lpObj->Name, szLog);
		return false;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[%s] [%s][%s] is Already Opening PShop, Mix Failed", szLog, lpObj->AccountID, lpObj->Name);
		return false;
	}

	return true;
}

void CHarmonyOptionRenewal::CreateStacks(int aIndex, int iItemType, int iCount)	// full stacks of the item, the rest in one more
{
	int iOverlap = ItemAttribute[iItemType].ItemOverlap;

	if (iOverlap <= 0)
	{
		iOverlap = 1;
	}

	while (iCount > 0)
	{
		int iStack = (iCount > iOverlap) ? iOverlap : iCount;

		ItemSerialCreateSend(aIndex, 235, 0, 0, iItemType, 0, iStack, 0, 0, 0, aIndex, 0, 0, 0, NULL, 0);
		iCount -= iStack;
	}
}

// B1:32 (dump 140343F00): up to 4 Gemstone stacks of the inventory, 50.000 zen + tax per Gemstone, each one becomes a Jewel of
// Harmony with 80 %
void CHarmonyOptionRenewal::CGReqPurityMix(PMSG_REQ_HARMONY_INVENTORY_MIX * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CanUseMix(lpObj, "PurityJewelOfHarmonyInventory") == false)
	{
		return;
	}

	int iCount = 0;

	lpObj->ChaosLock = TRUE;

	for (int i = 0; i < 4; i++)
	{
		BYTE btPos = lpMsg->btPos[i];

		if (btPos >= INVENTORY_SIZE)
		{
			continue;
		}

		if (lpObj->pInventory[btPos].IsItem() == FALSE || lpObj->pInventory[btPos].m_Type != ITEMGET(14,41))
		{
			iCount = 0;
			break;
		}

		iCount += (int)lpObj->pInventory[btPos].m_Durability;
	}

	if (iCount <= 0)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[PurityJewelOfHarmonyInventory] [%s][%s] Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return;
	}

	int iMoney = HARMONY_PURITY_MIX_MONEY * iCount;
	int iTax = iMoney * g_CastleSiegeSync.GetTaxRateChaos(aIndex) / 100;

	if (iTax < 0)
	{
		iTax = 0;
	}

	if (lpObj->m_PlayerData->Money < iMoney + iTax)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[PurityJewelOfHarmonyInventory] [%s][%s] Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return;
	}

	lpObj->m_PlayerData->Money -= iMoney + iTax;
	g_CastleSiegeSync.AddTributeMoney(iTax);
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

	int iSuccess = 0;

	for (int i = 0; i < iCount; i++)
	{
		if (rand() % 10000 < 8000)
		{
			iSuccess++;
		}
	}

	for (int i = 0; i < 4; i++)
	{
		if (lpMsg->btPos[i] < INVENTORY_SIZE)
		{
			gObjInventoryDeleteItem(aIndex, lpMsg->btPos[i]);
			GSProtocol.GCInventoryItemDeleteSend(aIndex, lpMsg->btPos[i], 1);
		}
	}

	this->CreateStacks(aIndex, ITEMGET(14,42), iSuccess);

	PMSG_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x30, sizeof(pMsg));
	pMsg.result = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	g_Log.Add("[PurityJewelOfHarmonyInventory] [%s][%s] Gemstones:%d Jewels:%d", lpObj->AccountID, lpObj->Name, iCount, iSuccess);
	lpObj->ChaosLock = FALSE;
}

// B1:3D (dump 140344400 / 140344BA0): up to 4 harmony items +4 without options; 150.000 zen + tax each, a normal item gives a
// Lower Refining Stone with 20 %, an excellent one a Higher Refining Stone with 50 %
void CHarmonyOptionRenewal::CGReqSmeltMix(PMSG_REQ_HARMONY_INVENTORY_MIX * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CanUseMix(lpObj, "SmeltMixInventory") == false)
	{
		return;
	}

	int iNormal = 0;
	int iExc = 0;
	bool bValid = true;

	lpObj->ChaosLock = TRUE;

	for (int i = 0; i < 4 && bValid == true; i++)
	{
		BYTE btPos = lpMsg->btPos[i];

		if (btPos >= INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[btPos];

		if (lpItem->m_Type / MAX_SUBTYPE_ITEMS > 11 || g_kJewelOfHarmonySystem.IsEnableToMakeSmeltingStoneItem(lpItem) == FALSE ||
			this->GetHarmonyType(lpItem->m_Type) == HARMONY_RENEWAL_TYPE_NONE || this->HasOptions(lpItem) == true || lpItem->m_Level < 4)
		{
			bValid = false;
			break;
		}

		if (lpItem->IsExtItem() != FALSE)
		{
			iExc++;
		}
		else
		{
			iNormal++;
		}
	}

	if (bValid == false || (iNormal <= 0 && iExc <= 0))
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[SmeltMixInventory] [%s][%s] Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return;
	}

	int iMoney = HARMONY_SMELT_MIX_MONEY * (iNormal + iExc);
	int iTax = iMoney * g_CastleSiegeSync.GetTaxRateChaos(aIndex) / 100;

	if (iTax < 0)
	{
		iTax = 0;
	}

	if (lpObj->m_PlayerData->Money < iMoney + iTax)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[SmeltMixInventory] [%s][%s] Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return;
	}

	lpObj->m_PlayerData->Money -= iMoney + iTax;
	g_CastleSiegeSync.AddTributeMoney(iTax);
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

	int iLower = 0;
	int iHigher = 0;

	for (int i = 0; i < 4; i++)
	{
		BYTE btPos = lpMsg->btPos[i];

		if (btPos >= INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE)
		{
			continue;
		}

		if (lpObj->pInventory[btPos].IsExtItem() != FALSE)
		{
			iHigher += (rand() % 10000 < 5000) ? 1 : 0;
		}
		else
		{
			iLower += (rand() % 10000 < 2000) ? 1 : 0;
		}

		gObjInventoryDeleteItem(aIndex, btPos);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, btPos, 1);
	}

	PMSG_ANS_HARMONY_SMELT_MIX pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x39, sizeof(pMsg));
	pMsg.btResult = 0;
	pMsg.btExcItemCount = iExc;
	pMsg.btHigherStoneCount = iHigher;
	pMsg.btNormalItemCount = iNormal;
	pMsg.btLowerStoneCount = iLower;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	this->CreateStacks(aIndex, ITEMGET(14,43), iLower);
	this->CreateStacks(aIndex, ITEMGET(14,44), iHigher);

	g_Log.Add("[SmeltMixInventory] [%s][%s] Normal:%d Exc:%d -> Lower:%d Higher:%d", lpObj->AccountID, lpObj->Name, iNormal, iExc, iLower, iHigher);
	lpObj->ChaosLock = FALSE;
}

// CGUseItemRecv (dump 140343B30): Lower / Higher Refining Stone on an item whose options are all above half of their maximum, the
// bonus level goes up by Bonus Level rate, a failure takes it away. true = the stone is spent
bool CHarmonyOptionRenewal::UseRefiningStone(int aIndex, int iSourcePos, int iTargetPos)
{
	if (iSourcePos < 0 || iSourcePos >= MAIN_INVENTORY_SIZE || iTargetPos < 0 || iTargetPos >= MAIN_INVENTORY_SIZE)	// dump 140343B30: slots 0..0xCB
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpStone = &lpObj->pInventory[iSourcePos];
	CItem * lpItem = &lpObj->pInventory[iTargetPos];

	if (lpStone->IsItem() == FALSE || lpItem->IsItem() == FALSE || (lpItem->m_PeriodItemOption & 1) != 0 || this->HasOptions(lpItem) == false)
	{
		return false;
	}

	int iHarmonyType = this->GetHarmonyType(lpItem->m_Type);

	if (iHarmonyType == HARMONY_RENEWAL_TYPE_NONE)
	{
		return false;
	}

	int iHighOptions = 0;

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		HARMONY_RENEWAL_OPTION_INFO * lpInfo = (lpItem->m_btHarmonyOption[i] != 0xFF) ? this->GetOptionInfo(iHarmonyType, lpItem->m_btHarmonyOption[i]) : NULL;

		if (lpInfo != NULL && lpInfo->iMaxVal > 0 && 100 * lpItem->m_wHarmonyValue[i] / lpInfo->iMaxVal > 50)
		{
			iHighOptions++;
		}
	}

	if (iHighOptions != MAX_HARMONY_RENEWAL_OPTION)
	{
		return false;
	}

	int iLevel = ((lpItem->m_ExtOption[0] & 0x0F) == 0x0F) ? 1 : (lpItem->m_ExtOption[0] & 0x0F) + 1;

	if (iLevel > MAX_HARMONY_RENEWAL_BONUS)
	{
		return false;
	}

	std::map<int, HARMONY_RENEWAL_BONUS>::iterator it = this->m_mapBonus.find(iLevel);
	int iRate = 0;

	if (lpStone->m_Type == ITEMGET(14,43))
	{
		iRate = (it != this->m_mapBonus.end()) ? it->second.iLowerStoneRate : 10;
	}
	else if (lpStone->m_Type == ITEMGET(14,44))
	{
		iRate = (it != this->m_mapBonus.end()) ? it->second.iHigherStoneRate : 50;
	}
	else
	{
		return false;
	}

	if (rand() % 100 < iRate)
	{
		lpItem->m_ExtOption[0] = (lpItem->m_ExtOption[0] & 0xF0) | iLevel;
	}
	else
	{
		lpItem->m_ExtOption[0] = (lpItem->m_ExtOption[0] & 0xF0) | 0x0F;
	}

	g_Log.Add("[HarmonyOptionRenewal][%s][%s] Bonus level Item[%s][Serial:%I64d] Stone:%d Level:%d Result:%d", lpObj->AccountID, lpObj->Name,
		ItemAttribute[lpItem->m_Type].Name, lpItem->m_Number, lpStone->m_Type, iLevel, lpItem->m_ExtOption[0] & 0x0F);

	gObjMakePreviewCharSet(aIndex);
	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
		lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, lpItem->m_PeriodItemOption, CURRENT_DB_VERSION);
	return true;
}

void CHarmonyOptionRenewal::AddItemEffect(CItem * lpItem, WORD * lpEffect)	// dump 1403437D0
{
	int iHarmonyType = this->GetHarmonyType(lpItem->m_Type);

	if (iHarmonyType == HARMONY_RENEWAL_TYPE_NONE)
	{
		return;
	}

	for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
	{
		int iIndex = lpItem->m_btHarmonyOption[i];

		if (iIndex == 0xFF || iIndex >= 14 || s_iHarmonyEffect[iHarmonyType][iIndex] == -1)
		{
			continue;
		}

		lpEffect[s_iHarmonyEffect[iHarmonyType][iIndex]] += lpItem->m_wHarmonyValue[i];
	}
}

// CalcCharacter (dump 140343450): the stats first (bStat), the rest after the harmony options of the Jewel of Harmony
void CHarmonyOptionRenewal::CalcCharacter(LPOBJ lpObj, bool bStat)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	WORD * lpEffect = lpObj->m_PlayerData->m_wHarmonyRenewalEffect;

	if (bStat == true)
	{
		memset(lpObj->m_PlayerData->m_wHarmonyRenewalEffect, 0, sizeof(lpObj->m_PlayerData->m_wHarmonyRenewalEffect));

		for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
		{
			CItem * lpItem = &lpObj->pInventory[i];

			if (lpItem->IsItem() == TRUE && lpItem->m_IsValidItem == true && this->HasOptions(lpItem) == true)
			{
				this->AddItemEffect(lpItem, lpEffect);
			}
		}

		lpObj->AddStrength += lpEffect[HARMONY_EFFECT_STRENGTH];
		lpObj->AddDexterity += lpEffect[HARMONY_EFFECT_DEXTERITY];
		lpObj->AddVitality += lpEffect[HARMONY_EFFECT_VITALITY];
		lpObj->AddEnergy += lpEffect[HARMONY_EFFECT_ENERGY];
		return;
	}

	int iAttack = lpEffect[HARMONY_EFFECT_ATTACK_POWER] + lpEffect[HARMONY_EFFECT_MANA_TO_ATTACK];

	lpObj->m_AttackDamageMinLeft += iAttack;
	lpObj->m_AttackDamageMaxLeft += iAttack;
	lpObj->m_AttackDamageMinRight += iAttack;
	lpObj->m_AttackDamageMaxRight += iAttack;
	lpObj->m_MagicDamageMin += lpEffect[HARMONY_EFFECT_WIZARDRY] + lpEffect[HARMONY_EFFECT_MANA_TO_WIZARDRY];
	lpObj->m_MagicDamageMax += lpEffect[HARMONY_EFFECT_WIZARDRY] + lpEffect[HARMONY_EFFECT_MANA_TO_WIZARDRY];
	lpObj->m_CurseDamageMin += lpEffect[HARMONY_EFFECT_CURSE] + lpEffect[HARMONY_EFFECT_MANA_TO_CURSE];
	lpObj->m_CurseDamageMax += lpEffect[HARMONY_EFFECT_CURSE] + lpEffect[HARMONY_EFFECT_MANA_TO_CURSE];
	lpObj->m_Defense += 10 * lpEffect[HARMONY_EFFECT_DEFENSE] / 20;
	lpObj->AddLife += lpEffect[HARMONY_EFFECT_MAX_HP] + lpEffect[HARMONY_EFFECT_MANA_TO_LIFE];
	lpObj->AddMana += lpEffect[HARMONY_EFFECT_MAX_MP];
	lpObj->AddBP += lpEffect[HARMONY_EFFECT_MAX_AG];
	lpObj->DamageMinus += lpEffect[HARMONY_EFFECT_DAMAGE_REDUCTION];
	// HARMONY_EFFECT_ATTACK_RATE (PlayerData+0x148) is not added here: dump 140343450 never reads it, only MissCheck 14057AFBC adds it
	// to the attack rate of the hit (ObjBaseAttack.cpp), so adding it to m_AttackRating counted it twice

	// the combat values the Jewel of Harmony options already have
	lpObj->m_PlayerData->SetOpAddCriticalDamage += lpEffect[HARMONY_EFFECT_CRITICAL_DAMAGE];
	lpObj->m_PlayerData->SetOpAddExDamage += lpEffect[HARMONY_EFFECT_EXCELLENT_DAMAGE];
	lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSkillAttack += lpEffect[HARMONY_EFFECT_SKILL_ATTACK];
	lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpDecreaseSDRate += lpEffect[HARMONY_EFFECT_SD_DECREASE];
	lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSDRate += lpEffect[HARMONY_EFFECT_SD_RATIO];
	lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddRefillHP += lpEffect[HARMONY_EFFECT_LIFE_RECOVERY];
	lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddRefillMP += lpEffect[HARMONY_EFFECT_MANA_RECOVERY];

	// "x % of mana converted": 5 % for each attack conversion, 10 % for the life one
	int iManaRate = ((lpEffect[HARMONY_EFFECT_MANA_TO_ATTACK] != 0) ? 5 : 0) + ((lpEffect[HARMONY_EFFECT_MANA_TO_WIZARDRY] != 0) ? 5 : 0) +
		((lpEffect[HARMONY_EFFECT_MANA_TO_CURSE] != 0) ? 5 : 0) + ((lpEffect[HARMONY_EFFECT_MANA_TO_LIFE] != 0) ? 10 : 0);

	// dump 140343700..140343794: the rate is taken from the added mana as a percent of the base maximum mana (obj+0xA8, without the
	// added mana), the mana is capped to the new maximum and the client gets the new maximum (0xFE) and the mana (0xFF)
	if (iManaRate != 0)
	{
		lpObj->AddMana = (int)((double)lpObj->AddMana - (double)iManaRate * lpObj->MaxMana / 100.0);

		double dMaxMana = (double)lpObj->AddMana + lpObj->MaxMana;

		if (lpObj->Mana > dMaxMana)
		{
			lpObj->Mana = dMaxMana;
		}

		GSProtocol.GCManaSend(lpObj->m_Index, (int)dMaxMana, 0xFE, 0, lpObj->MaxBP + lpObj->AddBP);
		GSProtocol.GCManaSend(lpObj->m_Index, (int)lpObj->Mana, 0xFF, 0, lpObj->BP);
	}
}

// DataServer 7D:00 (dump 1403CEBC0): the serials of the harmony items of the inventory (0) or the warehouse (1)
void CHarmonyOptionRenewal::GDReqLoad(int aIndex, int iStorage)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItems = (iStorage == 1) ? lpObj->pWarehouse : lpObj->pInventory;
	int iMax = (iStorage == 1) ? WAREHOUSE_SIZE : INVENTORY_SIZE;
	static BYTE btBuf[sizeof(SDHP_REQ_HARMONY_ITEM_LOAD) + WAREHOUSE_SIZE * sizeof(SDHP_HARMONY_ITEM_SERIAL)];
	SDHP_REQ_HARMONY_ITEM_LOAD * lpMsg = (SDHP_REQ_HARMONY_ITEM_LOAD *)btBuf;
	SDHP_HARMONY_ITEM_SERIAL * lpEntry = (SDHP_HARMONY_ITEM_SERIAL *)&btBuf[sizeof(SDHP_REQ_HARMONY_ITEM_LOAD)];

	if (lpItems == NULL)
	{
		return;
	}

	memset(btBuf, 0, sizeof(btBuf));

	for (int i = 0; i < iMax; i++)
	{
		if (lpItems[i].IsItem() == FALSE || lpItems[i].m_Number == 0 || this->IsRenewalItem(&lpItems[i]) == false)
		{
			continue;
		}

		lpEntry[lpMsg->Head.iCount].btPos = i;
		lpEntry[lpMsg->Head.iCount].Serial = lpItems[i].m_Number;
		lpMsg->Head.iCount++;
	}

	if (lpMsg->Head.iCount == 0)
	{
		return;
	}

	int iSize = sizeof(SDHP_REQ_HARMONY_ITEM_LOAD) + lpMsg->Head.iCount * sizeof(SDHP_HARMONY_ITEM_SERIAL);
	PHeadSubSetW(btBuf, 0x7D, 0x00, iSize);
	lpMsg->Head.aIndex = aIndex;
	lpMsg->Head.iStorage = iStorage;
	memcpy(lpMsg->Head.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	lpMsg->wBattleCore = (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE) ? 1 : 0;
	lpMsg->wServerGroup = this->GetServerGroup();
	wsDataCli.DataSend((char *)btBuf, iSize);
}

// DataServer 7D:00 answer (dump 1403CEE80)
void CHarmonyOptionRenewal::DGAnsLoad(LPBYTE aRecv)
{
	SDHP_HARMONY_ITEM_HEAD * lpMsg = (SDHP_HARMONY_ITEM_HEAD *)aRecv;
	SDHP_ANS_HARMONY_ITEM_LOAD_ENTRY * lpEntry = (SDHP_ANS_HARMONY_ITEM_LOAD_ENTRY *)&aRecv[sizeof(SDHP_HARMONY_ITEM_HEAD)];
	int aIndex = lpMsg->aIndex;

	if (gObjIsAccontConnect(aIndex, lpMsg->AccountID) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItems = (lpMsg->iStorage == 1) ? lpObj->pWarehouse : lpObj->pInventory;
	int iMax = (lpMsg->iStorage == 1) ? WAREHOUSE_SIZE : INVENTORY_SIZE;
	bool bWear = false;

	if (lpItems == NULL)
	{
		return;
	}

	for (int n = 0; n < lpMsg->iCount; n++, lpEntry++)
	{
		if (lpEntry->btPos >= iMax || lpItems[lpEntry->btPos].IsItem() == FALSE || lpItems[lpEntry->btPos].m_Number != lpEntry->Serial)
		{
			continue;
		}

		CItem * lpItem = &lpItems[lpEntry->btPos];

		for (int i = 0; i < MAX_HARMONY_RENEWAL_OPTION; i++)
		{
			lpItem->m_btHarmonyOption[i] = (lpEntry->Option[i].btIndex != 0) ? lpEntry->Option[i].btIndex : 0xFF;
			lpItem->m_wHarmonyValue[i] = (lpEntry->Option[i].btIndex != 0) ? lpEntry->Option[i].wValue : 0xFFFF;
		}

		this->SetOptionCount(lpItem);
		lpItem->m_bHarmonyData = true;
		lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption,
			lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, lpItem->m_PeriodItemOption, CURRENT_DB_VERSION);

		if (lpMsg->iStorage == 0 && lpEntry->btPos < INVETORY_WEAR_SIZE)
		{
			bWear = true;
		}
	}

	if (bWear == true)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}

	this->GCSendOptionList(aIndex, (lpMsg->iStorage == 1) ? HARMONY_STORAGE_WAREHOUSE : HARMONY_STORAGE_INVENTORY);
}

// DataServer 7D:01 (dump 1403CF390): the items with options of the inventory (0) or the warehouse (1)
void CHarmonyOptionRenewal::GDReqSave(int aIndex, int iStorage)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItems = (iStorage == 1) ? lpObj->pWarehouse : lpObj->pInventory;
	int iMax = (iStorage == 1) ? WAREHOUSE_SIZE : INVENTORY_SIZE;
	static BYTE btBuf[sizeof(SDHP_REQ_HARMONY_ITEM_SAVE) + WAREHOUSE_SIZE * sizeof(SDHP_HARMONY_ITEM_SAVE_ENTRY)];
	SDHP_REQ_HARMONY_ITEM_SAVE * lpMsg = (SDHP_REQ_HARMONY_ITEM_SAVE *)btBuf;
	SDHP_HARMONY_ITEM_SAVE_ENTRY * lpEntry = (SDHP_HARMONY_ITEM_SAVE_ENTRY *)&btBuf[sizeof(SDHP_REQ_HARMONY_ITEM_SAVE)];

	if (lpItems == NULL)
	{
		return;
	}

	memset(btBuf, 0, sizeof(btBuf));

	for (int i = 0; i < iMax; i++)
	{
		CItem * lpItem = &lpItems[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_Number == 0 || this->IsRenewalItem(lpItem) == false || lpItem->m_bHarmonyData == false)
		{
			continue;
		}

		SDHP_HARMONY_ITEM_SAVE_ENTRY & Entry = lpEntry[lpMsg->iCount++];

		Entry.Serial = lpItem->m_Number;

		for (int n = 0; n < MAX_HARMONY_RENEWAL_OPTION; n++)
		{
			Entry.Option[n].btIndex = (lpItem->m_btHarmonyOption[n] != 0xFF) ? lpItem->m_btHarmonyOption[n] : 0;
			Entry.Option[n].wValue = (lpItem->m_btHarmonyOption[n] != 0xFF) ? lpItem->m_wHarmonyValue[n] : 0;
		}
	}

	if (lpMsg->iCount == 0)
	{
		return;
	}

	int iSize = sizeof(SDHP_REQ_HARMONY_ITEM_SAVE) + lpMsg->iCount * sizeof(SDHP_HARMONY_ITEM_SAVE_ENTRY);
	PHeadSubSetW(btBuf, 0x7D, 0x01, iSize);
	lpMsg->wBattleCore = (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE) ? 1 : 0;
	lpMsg->wServerGroup = this->GetServerGroup();
	wsDataCli.DataSend((char *)btBuf, iSize);
}

// DataServer 7D:02 (dump 1403CF6C0)
void CHarmonyOptionRenewal::GDReqDelete(int aIndex, UINT64 Serial)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	SDHP_REQ_HARMONY_ITEM_DELETE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7D, 0x02, sizeof(pMsg));
	pMsg.Serial = Serial;
	pMsg.wBattleCore = (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE) ? 1 : 0;
	pMsg.wServerGroup = this->GetServerGroup();
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}
