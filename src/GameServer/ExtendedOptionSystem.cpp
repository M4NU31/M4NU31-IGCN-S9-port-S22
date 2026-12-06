//////////////////////////////////////////////////////////////////////
// ExtendedOptionSystem.cpp
#include "stdafx.h"
#include "ItemUpgradeRestriction.h"
#include "ExtendedOptionSystem.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "Lang.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "giocp.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "ItemSocketOptionSystem.h"
#include "LegendaryItem.h"
#include "MasteryItem.h"
#include "UseItemSystem.h"
#include "StaticOptionSystem.h"

CExtendedOptionSystem g_ExtendedOptionSystem;

static_assert(sizeof(PMSG_EXTENDED_OPTION_LIST) == 8, "PMSG_EXTENDED_OPTION_LIST must be 8 bytes");
static_assert(sizeof(PMSG_EXTENDED_OPTION_ITEM) == 2, "PMSG_EXTENDED_OPTION_ITEM must be 2 bytes");
static_assert(sizeof(PMSG_EXTENDED_OPTION_ENTRY) == 29, "PMSG_EXTENDED_OPTION_ENTRY must be 29 bytes");
static_assert(sizeof(SDHP_EXTENDED_OPTION_DB_ENTRY) == 8, "SDHP_EXTENDED_OPTION_DB_ENTRY must be 8 bytes");
static_assert(sizeof(SDHP_REQ_EXTENDED_OPTION_SAVE) == 14 + 8 * MAX_EXTENDED_OPTION_SLOT, "SDHP_REQ_EXTENDED_OPTION_SAVE must be 94 bytes");
static_assert(sizeof(SDHP_REQ_EXTENDED_OPTION_DELETE) == 12, "SDHP_REQ_EXTENDED_OPTION_DELETE must be 12 bytes");
static_assert(sizeof(SDHP_ANS_EXTENDED_OPTION_LIST) == 12, "SDHP_ANS_EXTENDED_OPTION_LIST must be 12 bytes");
static_assert(sizeof(SDHP_EXTENDED_OPTION_DB_ITEM) == 9, "SDHP_EXTENDED_OPTION_DB_ITEM must be 9 bytes");
static_assert(sizeof(EXTENDED_ITEM_OPTION) == 36, "EXTENDED_ITEM_OPTION must be 36 bytes");
static_assert(sizeof(EXTENDED_OPTION_EFFECT) == 28, "EXTENDED_OPTION_EFFECT must be 28 bytes");

CExtendedOptionSystem::CExtendedOptionSystem()
{
	this->m_bEnable = false;
	this->Clear();
}

CExtendedOptionSystem::~CExtendedOptionSystem()
{
}

void CExtendedOptionSystem::Clear()
{
	this->m_vtJewel.clear();
	this->m_mapOptionJewel.clear();
	this->m_vtDenyKindA.clear();
	this->m_vtDenyKindB.clear();
	this->m_vtCountLimit.clear();
	this->m_iMaxOptionCount = 10;
	this->m_iReduceEffectDuration = 5;
	this->m_iReduceEffectMaxRate = 50;
}

// dump 1406AF440: "0;9;12;" -> 0, 9, 12
void CExtendedOptionSystem::ReadKindList(const char * szValue, std::vector<int> & vtList)
{
	vtList.clear();

	char szTemp[512];
	strncpy_s(szTemp, szValue, _TRUNCATE);

	char * lpContext = NULL;
	char * lpToken = strtok_s(szTemp, ";", &lpContext);

	while (lpToken != NULL)
	{
		vtList.push_back(atoi(lpToken));
		lpToken = strtok_s(NULL, ";", &lpContext);
	}
}

static bool ExtOptLevelCompare(const EXTENDED_OPTION_LEVEL & a, const EXTENDED_OPTION_LEVEL & b)
{
	return a.fValue < b.fValue;	// dump 1400A7D20: rows sorted by Value
}

// dump 1400A5840
bool CExtendedOptionSystem::Load(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return false;
	}

	pugi::xml_node main = file.child("ExtendedOptionSystem");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iReduceEffectDuration = max(1, main.attribute("ReduceEffectDuration").as_int(5));
	this->m_iReduceEffectMaxRate = min(99, max(0, main.attribute("ReduceEffectMaxRate").as_int(50)));

	this->m_vtJewel.clear();
	this->m_mapOptionJewel.clear();
	this->m_vtDenyKindA.clear();
	this->m_vtDenyKindB.clear();
	this->m_vtCountLimit.clear();

	pugi::xml_node restrictions = main.child("GlobalRestrictions");

	this->ReadKindList(restrictions.attribute("DenyKindA").as_string(""), this->m_vtDenyKindA);
	this->ReadKindList(restrictions.attribute("DenyKindB").as_string(""), this->m_vtDenyKindB);
	this->m_iMaxOptionCount = min(10, max(1, restrictions.attribute("MaxOptionCount").as_int(10)));

	for (pugi::xml_node item = main.child("OptionCountLimit").child("Item"); item; item = item.next_sibling("Item"))
	{
		EXTENDED_OPTION_COUNT_LIMIT Limit;

		Limit.iKindA = item.attribute("KindA").as_int(-1);
		Limit.iKindB = item.attribute("KindB").as_int(-1);
		Limit.iType = item.attribute("Type").as_int(-1);
		Limit.iMaxOptionCount = min(10, max(1, item.attribute("MaxOptionCount").as_int(this->m_iMaxOptionCount)));

		this->m_vtCountLimit.push_back(Limit);
	}

	for (pugi::xml_node jewel = main.child("JewelMapping").child("Jewel"); jewel; jewel = jewel.next_sibling("Jewel"))
	{
		if (jewel.attribute("Enable").as_bool(true) == false)
		{
			continue;
		}

		EXTENDED_OPTION_JEWEL Jewel;

		Jewel.wItemType = ITEMGET(jewel.attribute("Cat").as_int(0), jewel.attribute("Index").as_int(0));
		Jewel.btOptionId = jewel.attribute("OptionId").as_int(0);
		Jewel.btBuffIndex = jewel.attribute("BuffIndex").as_int(0);
		Jewel.btBuffEffectType = jewel.attribute("BuffEffectType").as_int(0);
		Jewel.bEnable = true;

		pugi::xml_node restriction = jewel.child("Restrictions");

		Jewel.Restriction.bAllowExcellent = restriction.attribute("AllowExcellent").as_bool(true);
		Jewel.Restriction.bAllowSocket = restriction.attribute("AllowSocket").as_bool(true);
		Jewel.Restriction.bAllowAncient = restriction.attribute("AllowAncient").as_bool(true);
		Jewel.Restriction.bAllowLegendary = restriction.attribute("AllowLegendary").as_bool(true);
		Jewel.Restriction.bAllowMastery = restriction.attribute("AllowMastery").as_bool(true);
		this->ReadKindList(restriction.attribute("DenyKindA").as_string(""), Jewel.Restriction.vtDenyKindA);
		this->ReadKindList(restriction.attribute("DenyKindB").as_string(""), Jewel.Restriction.vtDenyKindB);

		for (pugi::xml_node option = jewel.child("Option"); option; option = option.next_sibling("Option"))
		{
			EXTENDED_OPTION_LEVEL Level;

			Level.btLevel = option.attribute("Level").as_int(0);
			Level.fValue = (float)option.attribute("Value").as_double(0.0);
			Level.btSuccessRate = option.attribute("SuccessRate").as_int(0);
			Level.btFailType = option.attribute("FailType").as_int(0);
			Level.fProbability = (float)option.attribute("OptionProbability").as_double(0.0);
			Level.sBuffValue = option.attribute("BuffValue").as_int(0);
			Level.btBuffProbability = option.attribute("BuffProbability").as_int(0);
			Level.wBuffDuration = option.attribute("BuffDuration").as_int(0);

			Jewel.vtLevel.push_back(Level);
		}

		std::sort(Jewel.vtLevel.begin(), Jewel.vtLevel.end(), ExtOptLevelCompare);

		if (Jewel.vtLevel.empty() == true)
		{
			g_Log.MsgBox("[ExtendedOpt] Jewel Type=%d has no <Level> rows, skipped", Jewel.wItemType);
			continue;
		}

		this->m_vtJewel.push_back(Jewel);
	}

	for (int i = 0; i < (int)this->m_vtJewel.size(); i++)
	{
		if (this->m_mapOptionJewel.insert(std::pair<int, int>(this->m_vtJewel[i].btOptionId, i)).second == false)
		{
			g_Log.MsgBox("[ExtendedOpt] OptionId %d granted by more than one jewel; stored options resolve ambiguously", this->m_vtJewel[i].btOptionId);
		}
	}

	g_Log.Add("[ExtendedOpt] %s loaded, Enable: %d, jewels: %d", szFile, this->m_bEnable, this->m_vtJewel.size());
	return true;
}

// dump 1400A6270
EXTENDED_OPTION_JEWEL * CExtendedOptionSystem::GetJewel(WORD wItemType)
{
	for (std::vector<EXTENDED_OPTION_JEWEL>::iterator It = this->m_vtJewel.begin(); It != this->m_vtJewel.end(); It++)
	{
		if (It->wItemType == wItemType)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 1400A62A0
EXTENDED_OPTION_JEWEL * CExtendedOptionSystem::GetJewelByOption(int iOptionId)
{
	std::map<int, int>::iterator It = this->m_mapOptionJewel.find(iOptionId);

	if (It == this->m_mapOptionJewel.end())
	{
		return NULL;
	}

	return &this->m_vtJewel[It->second];
}

// dump 1400A6320
void CExtendedOptionSystem::SetOptionLevel(EXTENDED_ITEM_OPTION * lpOption, EXTENDED_OPTION_JEWEL * lpJewel, int iLevel)
{
	EXTENDED_OPTION_LEVEL * lpLevel = &lpJewel->vtLevel[iLevel];

	lpOption->iOptionId = lpJewel->btOptionId;
	lpOption->iLevel = iLevel;
	lpOption->fValue = lpLevel->fValue;
	lpOption->fProbability = lpLevel->fProbability;
	lpOption->iBuffIndex = lpJewel->btBuffIndex;
	lpOption->btBuffEffectType = lpJewel->btBuffEffectType;
	lpOption->iBuffValue = lpLevel->sBuffValue;
	lpOption->iBuffProbability = lpLevel->btBuffProbability;
	lpOption->iBuffDuration = lpLevel->wBuffDuration;
}

// dump 1400A6380: the DataServer keeps OptionId + Level, the rest comes from the jewel
bool CExtendedOptionSystem::ResolveOption(EXTENDED_ITEM_OPTION * lpOption)
{
	EXTENDED_OPTION_JEWEL * lpJewel = this->GetJewelByOption(lpOption->iOptionId);

	if (lpJewel == NULL || lpJewel->vtLevel.empty() == true)
	{
		g_Log.Add("[ExtendedOpt] ResolveOption failed, no jewel/levels, OptionId: %d", lpOption->iOptionId);
		return false;
	}

	int iLevel = max(0, lpOption->iLevel);
	iLevel = min(iLevel, (int)lpJewel->vtLevel.size() - 1);

	this->SetOptionLevel(lpOption, lpJewel, iLevel);
	return true;
}

// dump 1400A6410: the chance of the rolled options in n/10000 (dword_140A74814 = 100.0)
float CExtendedOptionSystem::GetOptionRate(EXTENDED_ITEM_OPTION * lpOption)
{
	switch (lpOption->iOptionId)
	{
		case EXTOPT_REDUCE_MAX_HP:
		case EXTOPT_REDUCE_ATTACK_SPEED:
		case EXTOPT_FREEZE:
		case EXTOPT_POISON:
		case EXTOPT_PVP_INVISIBLE:
		case EXTOPT_PVP_INSTANT_DEATH:
		case EXTOPT_PVP_LIFE_LOSS:
		case EXTOPT_INVINCIBLE:
		case EXTOPT_BLIND:
		case EXTOPT_PARALYZE:
		case EXTOPT_STUN_4TH:
			return lpOption->fProbability * 100.0f;
		case EXTOPT_AUTO_COMBO:
			return lpOption->fValue * 100.0f;
		default:
			return lpOption->fProbability;
	}
}

// dump 1400A64A0: the most specific <OptionCountLimit> rule, the first one on a tie
int CExtendedOptionSystem::GetMaxOptionCount(CItem * lpItem)
{
	if (lpItem == NULL || lpItem->IsItem() == FALSE)
	{
		return this->m_iMaxOptionCount;
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpItem->m_Type);

	if (lpAttr == NULL)
	{
		return this->m_iMaxOptionCount;
	}

	EXTENDED_OPTION_COUNT_LIMIT * lpRule = NULL;
	int iBest = 0;

	for (std::vector<EXTENDED_OPTION_COUNT_LIMIT>::iterator It = this->m_vtCountLimit.begin(); It != this->m_vtCountLimit.end(); It++)
	{
		if ((It->iKindA != -1 && It->iKindA != lpAttr->ItemKindA) || (It->iKindB != -1 && It->iKindB != lpAttr->ItemKindB) ||
			(It->iType != -1 && It->iType != lpAttr->ItemCategory))
		{
			continue;
		}

		int iCount = (It->iKindA != -1) + (It->iKindB != -1) + (It->iType != -1);

		if (iCount != 0 && iCount > iBest)
		{
			iBest = iCount;
			lpRule = &(*It);
		}
	}

	return (lpRule != NULL) ? lpRule->iMaxOptionCount : this->m_iMaxOptionCount;
}

static bool ExtOptListHas(std::vector<int> & vtList, int iValue)
{
	return std::find(vtList.begin(), vtList.end(), iValue) != vtList.end();
}

// dump 1400A7090
bool CExtendedOptionSystem::CanReceiveOption(CItem * lpItem, EXTENDED_OPTION_RESTRICTION * lpRestriction)
{
	if (lpItem == NULL || lpItem->IsItem() == FALSE)
	{
		return false;
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpItem->m_Type);

	if (lpAttr == NULL)
	{
		return false;
	}

	if (ExtOptListHas(this->m_vtDenyKindA, lpAttr->ItemKindA) == true || ExtOptListHas(this->m_vtDenyKindB, lpAttr->ItemKindB) == true ||
		ExtOptListHas(lpRestriction->vtDenyKindA, lpAttr->ItemKindA) == true || ExtOptListHas(lpRestriction->vtDenyKindB, lpAttr->ItemKindB) == true)
	{
		return false;
	}

	if (lpRestriction->bAllowExcellent == false && lpItem->IsExtItem() != FALSE)	// 1406BA490
	{
		return false;
	}

	if (lpRestriction->bAllowSocket == false && g_SocketOptionSystem.IsEnableSocketItem(lpItem) == true)	// 1404E4C30
	{
		return false;
	}

	if (lpRestriction->bAllowAncient == false && lpItem->IsSetItem() != FALSE)	// 1406B31E0
	{
		return false;
	}

	if (lpRestriction->bAllowLegendary == false && g_LegendaryItem.IsLegendaryItem(lpItem->m_Type) == true)	// 1406BE010
	{
		return false;
	}

	if (lpRestriction->bAllowMastery == false && g_MasteryItem.IsMasteryItem(lpItem->m_Type) == true)	// 1406BE040
	{
		return false;
	}

	return g_ItemUpgradeRestriction.IsAllowed(lpItem->m_Type, ITEM_UPGRADE_CUSTOM_JEWEL);	// dump 1400ACCE0
}

// dump 1400A65B0 (CGUseItemRecv, after JewelUpgradeSystem): false leaves the jewel to the other systems
bool CExtendedOptionSystem::ApplyJewel(OBJECTSTRUCT * lpObj, int iJewelPos, int iTargetPos)
{
	if (this->m_bEnable == false || lpObj == NULL || iJewelPos < 0 || iJewelPos > 238 || iTargetPos < 0 || iTargetPos > 238)
	{
		return false;
	}

	CItem * lpJewelItem = &lpObj->pInventory[iJewelPos];
	CItem * lpTarget = &lpObj->pInventory[iTargetPos];

	if (lpJewelItem->IsItem() == FALSE || lpTarget->IsItem() == FALSE)
	{
		return false;
	}

	EXTENDED_OPTION_JEWEL * lpJewel = this->GetJewel(lpJewelItem->m_Type);

	if (lpJewel == NULL || lpJewel->vtLevel.empty() == true)
	{
		return false;
	}

	int iLevelCount = lpJewel->vtLevel.size();

	g_Log.Add("[ExtendedOpt] ApplyJewel start, Index: %d, jewelPos: %d, targetPos: %d, jewelType: %d, targetType: %d, option: %d, levels: %d",
		lpObj->m_Index, iJewelPos, iTargetPos, lpJewelItem->m_Type, lpTarget->m_Type, lpJewel->btOptionId, iLevelCount);

	if (this->CanReceiveOption(lpTarget, &lpJewel->Restriction) == false)
	{
		g_Log.Add("[ExtendedOpt] ApplyJewel denied (CanReceiveOption failed), Index: %d, targetType: %d, option: %d",
			lpObj->m_Index, lpTarget->m_Type, lpJewel->btOptionId);
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 845));
		return false;
	}

	int iCount = lpTarget->m_btExtendedOptionCount;
	EXTENDED_ITEM_OPTION * lpOption = NULL;

	for (int i = 0; i < iCount; i++)
	{
		if (lpTarget->m_ExtendedOption[i].iOptionId == lpJewel->btOptionId)
		{
			lpOption = &lpTarget->m_ExtendedOption[i];
			break;
		}
	}

	int iCurLevel = (lpOption != NULL) ? lpOption->iLevel : -1;

	if (iCurLevel + 1 >= iLevelCount)
	{
		g_Log.Add("[ExtendedOpt] ApplyJewel max level reached, Index: %d, option: %d, curLevel: %d, maxLevel: %d",
			lpObj->m_Index, lpJewel->btOptionId, iCurLevel, iLevelCount - 1);
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 845));
		return false;
	}

	int iMaxCount = this->GetMaxOptionCount(lpTarget);

	if (lpOption == NULL && iCount >= iMaxCount)
	{
		g_Log.Add("[ExtendedOpt] ApplyJewel option slots full, Index: %d, targetPos: %d, count: %d, max: %d, option: %d",
			lpObj->m_Index, iTargetPos, iCount, iMaxCount, lpJewel->btOptionId);
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 684));
		return false;
	}

	EXTENDED_OPTION_LEVEL * lpNext = &lpJewel->vtLevel[iCurLevel + 1];
	int iRoll = rand() % 100 + 1;	// 1406AFB90(1, 100)

	g_Log.Add("[ExtendedOpt] ApplyJewel roll, Index: %d, option: %d, curLevel: %d, nextLevel: %d, roll: %d, successRate: %d, failType: %d, result: %s",
		lpObj->m_Index, lpJewel->btOptionId, iCurLevel, iCurLevel + 1, iRoll, lpNext->btSuccessRate, lpNext->btFailType,
		(iRoll <= lpNext->btSuccessRate) ? "SUCCESS" : "FAIL");

	if (iRoll <= lpNext->btSuccessRate)
	{
		if (lpOption == NULL)
		{
			lpOption = &lpTarget->m_ExtendedOption[lpTarget->m_btExtendedOptionCount];
			lpTarget->m_btExtendedOptionCount++;
			memset(lpOption, 0, sizeof(EXTENDED_ITEM_OPTION));
		}

		this->SetOptionLevel(lpOption, lpJewel, iCurLevel + 1);
		g_Log.Add("[ExtendedOpt] ApplyJewel success, Index: %d, targetPos: %d, option: %d, newLevel: %d",
			lpObj->m_Index, iTargetPos, lpJewel->btOptionId, lpOption->iLevel);
	}
	else if (lpNext->btFailType == EXTOPT_FAIL_DESTROY)
	{
		g_Log.Add("[ExtendedOpt] ApplyJewel fail: item destroyed, Index: %d, targetPos: %d, serial: %I64u, option: %d",
			lpObj->m_Index, iTargetPos, lpTarget->m_Number, lpJewel->btOptionId);
		this->GDReqDeleteOptions(lpTarget->m_Number);
		gObjInventoryDeleteItem(lpObj->m_Index, iTargetPos);
		GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iTargetPos, 1);
		return true;
	}
	else if (lpOption != NULL && (lpNext->btFailType == EXTOPT_FAIL_RESET || (lpNext->btFailType == EXTOPT_FAIL_DOWNGRADE && iCurLevel < 1)))
	{
		if (lpNext->btFailType == EXTOPT_FAIL_RESET)
		{
			g_Log.Add("[ExtendedOpt] ApplyJewel fail: option removed, Index: %d, targetPos: %d, option: %d", lpObj->m_Index, iTargetPos, lpJewel->btOptionId);
		}
		else
		{
			g_Log.Add("[ExtendedOpt] ApplyJewel fail: option removed at level 0, Index: %d, targetPos: %d, option: %d", lpObj->m_Index, iTargetPos, lpJewel->btOptionId);
		}

		// the last option takes the place of the removed one
		*lpOption = lpTarget->m_ExtendedOption[lpTarget->m_btExtendedOptionCount - 1];
		lpTarget->m_btExtendedOptionCount--;
	}
	else if (lpOption != NULL && lpNext->btFailType == EXTOPT_FAIL_DOWNGRADE)
	{
		g_Log.Add("[ExtendedOpt] ApplyJewel fail: level downgraded, Index: %d, targetPos: %d, option: %d, newLevel: %d",
			lpObj->m_Index, iTargetPos, lpJewel->btOptionId, iCurLevel - 1);
		this->SetOptionLevel(lpOption, lpJewel, iCurLevel - 1);
	}
	else
	{
		g_Log.Add("[ExtendedOpt] ApplyJewel fail: no state change, Index: %d, targetPos: %d, option: %d, failType: %d",
			lpObj->m_Index, iTargetPos, lpJewel->btOptionId, lpNext->btFailType);
		return true;
	}

	this->GDReqSaveOptions(lpTarget);
	this->GCSendExtendedOption(lpObj->m_Index, 0, iTargetPos, lpTarget);
	return true;
}

// dump 1400A6D90: one item of the list, skipped when the packet is full
void CExtendedOptionSystem::AddOptionData(int aIndex, LPBYTE lpBuf, int & iOfs, BYTE btPos, CItem * lpItem)
{
	int iCount = lpItem->m_btExtendedOptionCount;

	if (iCount == 0)
	{
		return;
	}

	int iSize = sizeof(PMSG_EXTENDED_OPTION_ITEM) + sizeof(PMSG_EXTENDED_OPTION_ENTRY) * iCount;

	if (iOfs + iSize > EXTENDED_OPTION_PACKET_MAX)
	{
		PMSG_EXTENDED_OPTION_LIST * lpHead = (PMSG_EXTENDED_OPTION_LIST *)lpBuf;
		g_Log.Add("[ExtendedOpt] GCSendExtendedOptions buffer full (skipped), Index: %d, window: %d, pos: %d, offset: %d, entrySize: %d, max: %d",
			aIndex, lpHead->btWindow, btPos, iOfs, iSize, EXTENDED_OPTION_PACKET_MAX);
		return;
	}

	PMSG_EXTENDED_OPTION_ITEM * lpEntryHead = (PMSG_EXTENDED_OPTION_ITEM *)&lpBuf[iOfs];

	lpEntryHead->btPos = btPos;
	lpEntryHead->btCount = iCount;
	iOfs += sizeof(PMSG_EXTENDED_OPTION_ITEM);

	for (int i = 0; i < iCount; i++)
	{
		PMSG_EXTENDED_OPTION_ENTRY * lpEntry = (PMSG_EXTENDED_OPTION_ENTRY *)&lpBuf[iOfs];
		EXTENDED_ITEM_OPTION * lpOption = &lpItem->m_ExtendedOption[i];

		lpEntry->dwOptionId = lpOption->iOptionId;
		lpEntry->fValue = lpOption->fValue;
		lpEntry->fProbability = lpOption->fProbability;
		lpEntry->dwBuffIndex = lpOption->iBuffIndex;
		lpEntry->dwBuffValue = lpOption->iBuffValue;
		lpEntry->btBuffEffectType = lpOption->btBuffEffectType;
		lpEntry->dwBuffProbability = lpOption->iBuffProbability;
		lpEntry->dwBuffDuration = lpOption->iBuffDuration;
		iOfs += sizeof(PMSG_EXTENDED_OPTION_ENTRY);
	}

	((PMSG_EXTENDED_OPTION_LIST *)lpBuf)->wItemCount++;
}

// dump 1400A6BD0: window 0 inventory (239), 2 warehouse (240)
void CExtendedOptionSystem::GCSendExtendedOptions(OBJECTSTRUCT * lpObj, BYTE btWindow)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	std::vector<BYTE> vtBuf(EXTENDED_OPTION_PACKET_MAX);
	LPBYTE lpBuf = &vtBuf[0];
	PMSG_EXTENDED_OPTION_LIST * lpMsg = (PMSG_EXTENDED_OPTION_LIST *)lpBuf;
	int iOfs = sizeof(PMSG_EXTENDED_OPTION_LIST);

	lpMsg->wItemCount = 0;
	lpMsg->btWindow = btWindow;

	if (btWindow == 0)
	{
		for (int i = 0; i < INVENTORY_SIZE; i++)
		{
			if (lpObj->pInventory[i].IsItem() != FALSE)
			{
				this->AddOptionData(lpObj->m_Index, lpBuf, iOfs, i, &lpObj->pInventory[i]);
			}
		}
	}
	else if (btWindow == 2 && lpObj->pWarehouse != NULL)
	{
		for (int i = 0; i < WAREHOUSE_SIZE; i++)
		{
			if (lpObj->pWarehouse[i].IsItem() != FALSE)
			{
				this->AddOptionData(lpObj->m_Index, lpBuf, iOfs, i, &lpObj->pWarehouse[i]);
			}
		}
	}

	lpMsg->h.set(lpBuf, S2C_CUSTOM_FA, S2C_CUSTOM_FA_EXTENDED_OPTION, iOfs);
	IOCP.DataSend(lpObj->m_Index, lpBuf, iOfs);
}

// dump 1400A6EE0: the options of one item
void CExtendedOptionSystem::GCSendExtendedOption(int aIndex, BYTE btWindow, int iPos, CItem * lpItem)
{
	if (this->m_bEnable == false || lpItem == NULL)
	{
		return;
	}

	BYTE btBuf[sizeof(PMSG_EXTENDED_OPTION_LIST) + sizeof(PMSG_EXTENDED_OPTION_ITEM) + sizeof(PMSG_EXTENDED_OPTION_ENTRY) * MAX_EXTENDED_OPTION_SLOT];
	PMSG_EXTENDED_OPTION_LIST * lpMsg = (PMSG_EXTENDED_OPTION_LIST *)btBuf;
	PMSG_EXTENDED_OPTION_ITEM * lpItemHead = (PMSG_EXTENDED_OPTION_ITEM *)&btBuf[sizeof(PMSG_EXTENDED_OPTION_LIST)];
	int iCount = (lpItem->IsItem() != FALSE) ? min(MAX_EXTENDED_OPTION_SLOT, (int)lpItem->m_btExtendedOptionCount) : 0;

	lpMsg->wItemCount = 1;
	lpMsg->btWindow = btWindow;
	lpItemHead->btPos = iPos;
	lpItemHead->btCount = iCount;

	PMSG_EXTENDED_OPTION_ENTRY * lpEntry = (PMSG_EXTENDED_OPTION_ENTRY *)&btBuf[sizeof(PMSG_EXTENDED_OPTION_LIST) + sizeof(PMSG_EXTENDED_OPTION_ITEM)];

	for (int i = 0; i < iCount; i++, lpEntry++)
	{
		EXTENDED_ITEM_OPTION * lpOption = &lpItem->m_ExtendedOption[i];

		lpEntry->dwOptionId = lpOption->iOptionId;
		lpEntry->fValue = lpOption->fValue;
		lpEntry->fProbability = lpOption->fProbability;
		lpEntry->dwBuffIndex = lpOption->iBuffIndex;
		lpEntry->dwBuffValue = lpOption->iBuffValue;
		lpEntry->btBuffEffectType = lpOption->btBuffEffectType;
		lpEntry->dwBuffProbability = lpOption->iBuffProbability;
		lpEntry->dwBuffDuration = lpOption->iBuffDuration;
	}

	int iSize = sizeof(PMSG_EXTENDED_OPTION_LIST) + sizeof(PMSG_EXTENDED_OPTION_ITEM) + sizeof(PMSG_EXTENDED_OPTION_ENTRY) * iCount;

	lpMsg->h.set(btBuf, S2C_CUSTOM_FA, S2C_CUSTOM_FA_EXTENDED_OPTION, iSize);
	IOCP.DataSend(aIndex, btBuf, iSize);
}

// dump GCItemMoveResultSend 1405D6EE0: the options of the moved item (trade: also to the partner, window 30)
void CExtendedOptionSystem::GCSendItemMoveOptions(int aIndex, BYTE btResult, int iPos)
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	CItem * lpItem = NULL;

	if (btResult == 0 && iPos >= 0 && iPos < INVENTORY_SIZE)
	{
		lpItem = &lpObj->pInventory[iPos];
	}
	else if (btResult == 1 && iPos >= 0 && iPos < TRADE_BOX_SIZE && lpObj->Trade != NULL)
	{
		lpItem = &lpObj->Trade[iPos];

		if (ObjectMaxRange(lpObj->TargetNumber) == true)
		{
			this->GCSendExtendedOption(lpObj->TargetNumber, 30, iPos, lpItem);
		}
	}
	else if (btResult == 2 && iPos >= 0 && iPos < WAREHOUSE_SIZE && lpObj->pWarehouse != NULL)
	{
		lpItem = &lpObj->pWarehouse[iPos];
	}

	if (lpItem != NULL)
	{
		this->GCSendExtendedOption(aIndex, btResult, iPos, lpItem);
	}
}

// dump 1406A82C0: the item of a serial in the inventory, then in the warehouse
static CItem * ExtOptFindItemBySerial(LPOBJ lpObj, UINT64 Serial)
{
	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() != FALSE && lpObj->pInventory[i].m_Number == Serial)
		{
			return &lpObj->pInventory[i];
		}
	}

	if (lpObj->pWarehouse != NULL)
	{
		for (int i = 0; i < WAREHOUSE_SIZE; i++)
		{
			if (lpObj->pWarehouse[i].IsItem() != FALSE && lpObj->pWarehouse[i].m_Number == Serial)
			{
				return &lpObj->pWarehouse[i];
			}
		}
	}

	return NULL;
}

// dump 1403D0A70: C2 E9:10, sent by the DataServer after the character (window 0) and warehouse (window 2) loads
void CExtendedOptionSystem::DGAnsLoadOptions(LPBYTE aRecv)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	SDHP_ANS_EXTENDED_OPTION_LIST * lpMsg = (SDHP_ANS_EXTENDED_OPTION_LIST *)aRecv;
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iSize = MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL);
	int iOfs = sizeof(SDHP_ANS_EXTENDED_OPTION_LIST);

	for (int n = 0; n < lpMsg->wItemCount; n++)
	{
		if (iOfs + (int)sizeof(SDHP_EXTENDED_OPTION_DB_ITEM) > iSize)
		{
			break;
		}

		SDHP_EXTENDED_OPTION_DB_ITEM * lpDbItem = (SDHP_EXTENDED_OPTION_DB_ITEM *)&aRecv[iOfs];
		int iCount = min(MAX_EXTENDED_OPTION_SLOT, (int)lpDbItem->btCount);

		iOfs += sizeof(SDHP_EXTENDED_OPTION_DB_ITEM);

		if (iOfs + iCount * (int)sizeof(SDHP_EXTENDED_OPTION_DB_ENTRY) > iSize)
		{
			break;
		}

		CItem * lpItem = ExtOptFindItemBySerial(lpObj, lpDbItem->Serial);
		int iLoaded = 0;

		for (int i = 0; i < iCount; i++)
		{
			SDHP_EXTENDED_OPTION_DB_ENTRY * lpEntry = (SDHP_EXTENDED_OPTION_DB_ENTRY *)&aRecv[iOfs];
			iOfs += sizeof(SDHP_EXTENDED_OPTION_DB_ENTRY);

			if (lpItem == NULL)
			{
				continue;
			}

			EXTENDED_ITEM_OPTION Option;

			memset(&Option, 0, sizeof(Option));
			Option.iOptionId = lpEntry->iOptionId;
			Option.iLevel = lpEntry->iLevel;

			if (this->ResolveOption(&Option) == true)
			{
				lpItem->m_ExtendedOption[iLoaded++] = Option;
			}
		}

		if (lpItem != NULL)
		{
			lpItem->m_btExtendedOptionCount = iLoaded;
		}
	}

	this->GCSendExtendedOptions(lpObj, lpMsg->btWindow);
}

// dump 1400A7050 / 1403D0CD0: C2 E9:10, the DataServer replaces the rows of the serial
void CExtendedOptionSystem::GDReqSaveOptions(CItem * lpItem)
{
	if (this->m_bEnable == false || lpItem == NULL || lpItem->IsItem() == FALSE || lpItem->m_Number == 0)
	{
		return;
	}

	SDHP_REQ_EXTENDED_OPTION_SAVE pMsg;
	int iCount = min(MAX_EXTENDED_OPTION_SLOT, (int)lpItem->m_btExtendedOptionCount);

	pMsg.Serial = lpItem->m_Number;
	pMsg.btCount = iCount;

	for (int i = 0; i < iCount; i++)
	{
		pMsg.Option[i].iOptionId = lpItem->m_ExtendedOption[i].iOptionId;
		pMsg.Option[i].iLevel = lpItem->m_ExtendedOption[i].iLevel;
	}

	int iSize = sizeof(pMsg) - sizeof(SDHP_EXTENDED_OPTION_DB_ENTRY) * (MAX_EXTENDED_OPTION_SLOT - iCount);

	pMsg.h.set((LPBYTE)&pMsg, 0xE9, 0x10, iSize);
	wsDataCli.DataSend((char *)&pMsg, iSize);
}

// dump 1400A7030 / 1403D0C70: C1 E9:11
void CExtendedOptionSystem::GDReqDeleteOptions(UINT64 Serial)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	SDHP_REQ_EXTENDED_OPTION_DELETE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xE9, 0x11, sizeof(pMsg));
	pMsg.Serial = Serial;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 14009F700: wear slots, earrings / pentagram, the active pets / charms and the UseInventoryItem items
void CExtendedOptionSystem::GetEquippedItems(OBJECTSTRUCT * lpObj, std::vector<BYTE> & vtPos)
{
	vtPos.clear();

	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		vtPos.push_back(i);
	}

	vtPos.push_back(INVENTORY_PENTAGRAM);
	vtPos.push_back(INVENTORY_EARRING_L);
	vtPos.push_back(INVENTORY_EARRING_R);

	BYTE btExtra[9] = { lpObj->m_btDarkSpiritPos, lpObj->m_btInvenPetPos, lpObj->m_PlayerData->m_btSculptPos, lpObj->m_PlayerData->m_btCharmPos,
		lpObj->m_PlayerData->m_btArtifactPos, lpObj->m_PlayerData->m_btExpUpCharmPos, lpObj->m_btGuardianPetPos, lpObj->m_btDarkHorsePos,
		(BYTE)lpObj->m_PlayerData->m_sEquipFlagPos };

	for (int i = 0; i < 9; i++)
	{
		if (btExtra[i] != 0)
		{
			vtPos.push_back(btExtra[i]);
		}
	}

	for (int i = INVETORY_WEAR_SIZE; i < MAIN_INVENTORY_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() != FALSE && g_UseItemSystem.IsUseItem(lpItem->m_Type) == true && lpItem->m_Durability == 254.0f)
		{
			vtPos.push_back(i);
		}
	}
}

// dump 14009F6A0: an equipped item counts while it has durability (or is the ridden inventory pet)
static bool ExtOptIsActiveItem(LPOBJ lpObj, int iPos)
{
	if (iPos < 0 || iPos >= INVENTORY_SIZE)
	{
		return false;
	}

	CItem * lpItem = &lpObj->pInventory[iPos];

	if (lpItem->IsItem() == FALSE)
	{
		return false;
	}

	return lpItem->m_Durability != 0.0f || (iPos == lpObj->m_btInvenPetPos && lpItem->m_JewelOfHarmonyOption == 1);
}

bool CExtendedOptionSystem::IsActiveItem(OBJECTSTRUCT * lpObj, int iPos)
{
	return ExtOptIsActiveItem(lpObj, iPos);
}

// dump 14009F620: the effect table is filled by Plugins\ExtendedOptionSystem.xml or Plugins\ItemOptionSystem_Exc.xml
bool CExtendedOptionSystem::IsAnyEnable()
{
	return g_StaticOptionSystem.IsEnable() == true || this->m_bEnable == true;
}

// dump 14009F640: options 0 / 1, capped by ReduceEffectMaxRate (of ItemOptionSystem_Exc.xml unless this system is enabled)
int CExtendedOptionSystem::GetReduceRate(OBJECTSTRUCT * lpObj, int iOptionId)
{
	int iMaxRate = (this->m_bEnable == true) ? this->m_iReduceEffectMaxRate : g_StaticOptionSystem.GetReduceEffectMaxRate();
	int iRate = (int)lpObj->m_PlayerData->m_ExtOptionEffect[iOptionId].fValue;
	return min(iRate, iMaxRate);
}

// dump 14009F680: duration of options 0 / 1
int CExtendedOptionSystem::GetReduceEffectDuration()
{
	return (this->m_bEnable == true) ? this->m_iReduceEffectDuration : g_StaticOptionSystem.GetReduceEffectDuration();
}

// dump 1400A71F0: one option of an equipped item, with the chance of 1400A6410
void CExtendedOptionSystem::AddEffect(OBJECTSTRUCT * lpObj, EXTENDED_ITEM_OPTION * lpOption)
{
	this->AddEffect(lpObj, lpOption->iOptionId, lpOption->fValue, this->GetOptionRate(lpOption), lpOption->iBuffIndex, lpOption->iBuffValue,
		lpOption->btBuffEffectType, lpOption->iBuffProbability, lpOption->iBuffDuration);
}

// dump 14009F1A0: adds one option to the effect table and to the stats it raises (also the Plugins\ItemOptionSystem_Exc.xml
// options, CStaticOptionSystem 14033FA20)
void CExtendedOptionSystem::AddEffect(OBJECTSTRUCT * lpObj, int iOptionId, float fValue, float fRate, WORD wBuffIndex, int iBuffValue,
	int iBuffEffectType, int iBuffRate, int iBuffDuration)
{
	if (iOptionId < 0 || iOptionId >= MAX_EXTENDED_OPTION_EFFECT)
	{
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;
	EXTENDED_OPTION_EFFECT * lpEffect = &lpData->m_ExtOptionEffect[iOptionId];

	lpEffect->fValue += fValue;
	lpEffect->fRate += fRate;

	if (iBuffRate > 0)
	{
		lpEffect->wBuffIndex = wBuffIndex;
		lpEffect->iBuffEffectType = iBuffEffectType;
		lpEffect->iBuffValue = iBuffValue;
		lpEffect->iBuffDuration = iBuffDuration;
		lpEffect->iBuffRate = iBuffRate;
	}

	switch (iOptionId)
	{
		case EXTOPT_STUN:	lpData->m_iExtOptStunRate = (int)lpEffect->fRate; break;	// +73292
		case EXTOPT_DOUBLE_DAMAGE:	lpData->SetOpDoubleDamage = (int)((float)lpData->SetOpDoubleDamage + fValue); break;	// +42993
		case EXTOPT_ATTACK_POWER:	lpData->m_dAddDamagePercent += fValue; break;	// +73272 (14009F2A9), shared with buff effect 51 / HuntPoint
		case EXTOPT_DEFENSE:	lpObj->m_Defense = (int)((float)lpObj->m_Defense + fValue); break;	// obj+2648
		case EXTOPT_DAMAGE_REDUCTION:	lpObj->DamageMinus = (int)((float)lpObj->DamageMinus + fValue); break;	// obj+264
		case EXTOPT_MAX_AG:	lpObj->AddBP = (int)((float)lpObj->AddBP + fValue); break;	// obj+188
		case EXTOPT_REFLECT:	lpObj->DamageReflect = (int)((float)lpObj->DamageReflect + fValue); break;	// obj+272
		case EXTOPT_FULL_RECOVERY:	lpData->m_WingExcOption.iWingOpRecoveryHP = (int)((float)lpData->m_WingExcOption.iWingOpRecoveryHP + fValue); break;	// +53784
		case EXTOPT_EXCELLENT_RESISTANCE:	lpData->m_Resistance_Excellent = (int)((float)lpData->m_Resistance_Excellent + fValue); break;	// +53756
		case EXTOPT_CRITICAL_RESISTANCE:	lpData->m_Resistance_Critical = (int)((float)lpData->m_Resistance_Critical + fValue); break;	// +53760
		case EXTOPT_DOUBLE_RESISTANCE:	lpData->m_Resistance_Double = (int)((float)lpData->m_Resistance_Double + fValue); break;	// +53744
		case EXTOPT_TRUE_DAMAGE_RESISTANCE:	lpData->m_Resistance_Perfect = (int)((float)lpData->m_Resistance_Perfect + fValue); break;	// +53748
		case EXTOPT_COMBO_DAMAGE:	lpData->m_fExtOptComboDamage += fValue; break;	// +73284
		case EXTOPT_EXCELLENT_RATE:	lpObj->m_ExcelentDamage = (int)((float)lpObj->m_ExcelentDamage + fValue); break;	// obj+2688
		case EXTOPT_CRITICAL_RATE:	lpObj->m_CriticalDamage = (int)((float)lpObj->m_CriticalDamage + fValue); break;	// obj+2684
		case EXTOPT_TRUE_DAMAGE_RATE:	lpData->SetOpIgnoreDefense = (int)((float)lpData->SetOpIgnoreDefense + fValue); break;	// +42992
		case EXTOPT_TRIPLE_DAMAGE_RATE:	lpData->m_btSetOpTripleDamage = (int)((float)lpData->m_btSetOpTripleDamage + fValue); break;	// +42994
		case EXTOPT_IGNORE_SD:	lpData->m_JewelOfHarmonyEffect.HJOpAddIgnoreSDRate = (int)((float)lpData->m_JewelOfHarmonyEffect.HJOpAddIgnoreSDRate + fValue); break;	// +284
		case EXTOPT_SKILL_DAMAGE:	lpData->m_iExtOptSkillDamage = (int)((float)lpData->m_iExtOptSkillDamage + fValue); break;	// +73296
		case EXTOPT_PARALYZE:	lpData->m_iExtOptParalyzeTime = (int)((float)lpData->m_iExtOptParalyzeTime + fValue); break;	// +44536
		case EXTOPT_SD_RESISTANCE:	lpData->m_Resistance_SD = (int)((float)lpData->m_Resistance_SD + fValue); break;	// +53752
		case EXTOPT_STUN_RESISTANCE:	lpData->m_Resistance_Stun = (int)((float)lpData->m_Resistance_Stun + fValue); break;	// +53740
		case EXTOPT_COMBO_DAMAGE_DECREASE:	lpData->m_iExtOptComboDamageDecrease = (int)((float)lpData->m_iExtOptComboDamageDecrease + fValue); break;	// +73268
		case EXTOPT_ELEMENTAL_DAMAGE:	lpData->m_iElementalDamagePercent = (int)((float)lpData->m_iElementalDamagePercent + fValue); break;	// +73264 (14009F54D)
		case EXTOPT_ELEMENTAL_DEFENSE:	lpData->m_iExtOptElementalDefense = (int)((float)lpData->m_iExtOptElementalDefense + fValue); break;	// +44548
		case EXTOPT_BLOCKING:	lpObj->m_SuccessfulBlocking = (int)((float)lpObj->m_SuccessfulBlocking + fValue); break;	// obj+2656
		default: break;
	}
}

// dump 1400A7510 (CalcCharacter, after the ability card options): option 33 adds Value to every stat
void CExtendedOptionSystem::CalcStatOption(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	std::vector<BYTE> vtPos;
	this->GetEquippedItems(lpObj, vtPos);

	for (std::vector<BYTE>::iterator It = vtPos.begin(); It != vtPos.end(); It++)
	{
		if (ExtOptIsActiveItem(lpObj, *It) == false)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[*It];

		for (int i = 0; i < lpItem->m_btExtendedOptionCount; i++)
		{
			if (lpItem->m_ExtendedOption[i].iOptionId != EXTOPT_ALL_STATS)
			{
				continue;
			}

			float fValue = lpItem->m_ExtendedOption[i].fValue;

			lpObj->AddStrength = (int)((float)lpObj->AddStrength + fValue);	// PlayerData+128
			lpObj->AddDexterity = (int)((float)lpObj->AddDexterity + fValue);	// +132
			lpObj->AddVitality = (int)((float)lpObj->AddVitality + fValue);	// +136
			lpObj->AddEnergy = (int)((float)lpObj->AddEnergy + fValue);	// +140

			if (lpObj->Class == CLASS_DARKLORD)
			{
				lpObj->AddLeadership = (int)((float)lpObj->AddLeadership + fValue);	// +144
			}
		}
	}
}

// dump CalcCharacter 140584590..1405845AE: 14009F180 (reset), 14033FA20 (ItemOptionSystem_Exc.xml), 1400A71F0 (sum of the
// equipped items); options 7 / 53 / 54 are applied later by CalcCharacterOption
void CExtendedOptionSystem::CalcCharacter(OBJECTSTRUCT * lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;

	memset(lpData->m_ExtOptionEffect, 0, sizeof(lpData->m_ExtOptionEffect));	// 14009F180 (+73264 is reset at the start of CalcCharacter, 14057C736)
	lpData->m_iExtOptComboDamageDecrease = 0;
	lpData->m_fExtOptComboDamage = 0.0f;
	lpData->m_iExtOptStunRate = 0;
	lpData->m_iExtOptSkillDamage = 0;
	lpData->m_iExtOptParalyzeTime = 0;
	lpData->m_iExtOptElementalDefense = 0;

	g_StaticOptionSystem.CalcCharacter(lpObj);	// dump 14033FA20: Plugins\ItemOptionSystem_Exc.xml

	if (this->m_bEnable == true)	// dump 1400A71F0
	{
		std::vector<BYTE> vtPos;
		this->GetEquippedItems(lpObj, vtPos);

		for (std::vector<BYTE>::iterator It = vtPos.begin(); It != vtPos.end(); It++)
		{
			if (ExtOptIsActiveItem(lpObj, *It) == false)
			{
				continue;
			}

			CItem * lpItem = &lpObj->pInventory[*It];

			for (int i = 0; i < lpItem->m_btExtendedOptionCount; i++)
			{
				this->AddEffect(lpObj, &lpItem->m_ExtendedOption[i]);
			}
		}
	}
}

// dump CalcCharacter 140584609..1405846B7 (after the HuntPoint buffs 1402CE3F0 and the guild buff 14058A750): option 7 max life
// (obj+0xE0), 53 max SD (obj+0xF0), 54 attack and magic speed (obj+0xA4C / +0xA50), each one only with a positive value
void CExtendedOptionSystem::CalcCharacterOption(OBJECTSTRUCT * lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (this->IsAnyEnable() == false)	// dump 14009F620
	{
		return;
	}

	EXTENDED_OPTION_EFFECT * lpEffect = lpObj->m_PlayerData->m_ExtOptionEffect;

	if (lpEffect[EXTOPT_MAX_HP].fValue > 0.0f)
	{
		lpObj->AddLife = (int)((float)lpObj->AddLife + lpEffect[EXTOPT_MAX_HP].fValue);	// obj+224
	}

	if (lpEffect[EXTOPT_MAX_SD].fValue > 0.0f)
	{
		lpObj->iAddShield = (int)((float)lpObj->iAddShield + lpEffect[EXTOPT_MAX_SD].fValue);	// obj+240
	}

	if (lpEffect[EXTOPT_ATTACK_SPEED].fValue > 0.0f)
	{
		lpObj->m_AttackSpeed = (int)((float)lpObj->m_AttackSpeed + lpEffect[EXTOPT_ATTACK_SPEED].fValue);	// obj+2636
		lpObj->m_MagicSpeed = (int)((float)lpObj->m_MagicSpeed + lpEffect[EXTOPT_ATTACK_SPEED].fValue);	// obj+2640
	}
}

// dump 1400A7380 (after CalcCharacter in CGInventoryItemMove / CGInventoryEquipment / gObjMakePreviewCharSet): the positive
// buffs of the equipped options with BuffProbability 10000 stay while the item is worn
void CExtendedOptionSystem::ApplyItemBuffs(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	std::vector<BYTE> vtPos;
	this->GetEquippedItems(lpObj, vtPos);

	for (std::vector<BYTE>::iterator It = vtPos.begin(); It != vtPos.end(); It++)
	{
		if (ExtOptIsActiveItem(lpObj, *It) == false)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[*It];

		for (int i = 0; i < lpItem->m_btExtendedOptionCount; i++)
		{
			EXTENDED_ITEM_OPTION * lpOption = &lpItem->m_ExtendedOption[i];

			if (lpOption->iBuffIndex <= 0)
			{
				continue;
			}

			LPBUFF_EFFECT_DATE lpBuffData = g_BuffEffectSlot.GetEffectData(lpOption->iBuffIndex);

			// the dump keeps BuffProbability in a BYTE, so the 10000 of the file never matches here
			if (lpBuffData == NULL || lpBuffData->BuffType != BUFFEFFECT_TYPE_POSITIVE || lpOption->iBuffProbability != 10000)
			{
				continue;
			}

			lpItem->m_wExtendedOptionBuff = lpOption->iBuffIndex;
			gObjAddBuffEffect(lpObj, lpOption->iBuffIndex, lpOption->btBuffEffectType, lpOption->iBuffValue, 0, 0, -10);
		}
	}
}

float CExtendedOptionSystem::GetValue(OBJECTSTRUCT * lpObj, int iOptionId)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || iOptionId < 0 || iOptionId >= MAX_EXTENDED_OPTION_EFFECT)
	{
		return 0.0f;
	}

	return lpObj->m_PlayerData->m_ExtOptionEffect[iOptionId].fValue;
}

float CExtendedOptionSystem::GetRate(OBJECTSTRUCT * lpObj, int iOptionId)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || iOptionId < 0 || iOptionId >= MAX_EXTENDED_OPTION_EFFECT)
	{
		return 0.0f;
	}

	return lpObj->m_PlayerData->m_ExtOptionEffect[iOptionId].fRate;
}

// dump 140561E3A / 140572736 / 140395F40 / 14054F0A8: a player with option 48 cannot be attacked
bool CExtendedOptionSystem::IsTotalInvincible(OBJECTSTRUCT * lpTargetObj)
{
	return this->GetValue(lpTargetObj, EXTOPT_TOTAL_INVINCIBILITY) > 0.0f;
}

static bool ExtOptRoll(float fRate)
{
	return (float)(rand() % 10000) < fRate;
}

// dump CGBeattackRecv 140561A80 (14056232F..140562A13): buffs and the on-hit options before the damage
bool CExtendedOptionSystem::AttackBefore(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, int MSBFlag)
{
	if (lpObj->Type == OBJ_USER)
	{
		for (int i = 0; i < MAX_EXTENDED_OPTION_BUFF_EFFECT; i++)
		{
			EXTENDED_OPTION_EFFECT * lpEffect = &lpObj->m_PlayerData->m_ExtOptionEffect[i];

			if (lpEffect->iBuffRate <= 0)
			{
				continue;
			}

			LPBUFF_EFFECT_DATE lpBuffData = g_BuffEffectSlot.GetEffectData(lpEffect->wBuffIndex);

			if (lpBuffData == NULL || rand() % 10000 >= lpEffect->iBuffRate)
			{
				continue;
			}

			LPOBJ lpBuffObj = (lpBuffData->BuffType == BUFFEFFECT_TYPE_NEGATIVE) ? lpTargetObj : lpObj;

			if (gObjCheckUsedBuffEffect(lpBuffObj, lpEffect->wBuffIndex) == false)
			{
				gObjAddBuffEffect(lpBuffObj, lpEffect->wBuffIndex, lpEffect->iBuffEffectType, lpEffect->iBuffValue, 0, 0, lpEffect->iBuffDuration);
			}
		}

		// 14: poison, 5 seconds
		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_POISON) == false && ExtOptRoll(this->GetRate(lpObj, EXTOPT_POISON)) == true &&
			retResistance(lpTargetObj, 1) == 0)
		{
			lpTargetObj->lpAttackObj = lpObj;
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, (int)this->GetValue(lpObj, EXTOPT_POISON), 0, 0, 5);
		}

		// 0: max HP -Value % (buff 177, effect 81), 1: attack speed -Value % (buff 176, effect 84)
		if (ExtOptRoll(this->GetRate(lpObj, EXTOPT_REDUCE_MAX_HP)) == true && gObjCheckUsedBuffEffect(lpTargetObj, 177) == false)
		{
			gObjAddBuffEffect(lpTargetObj, 177, EFFECTTYPE_REDUCE_HP_HALF, this->GetReduceRate(lpObj, EXTOPT_REDUCE_MAX_HP), 0, 0, this->GetReduceEffectDuration());
		}

		if (ExtOptRoll(this->GetRate(lpObj, EXTOPT_REDUCE_ATTACK_SPEED)) == true && gObjCheckUsedBuffEffect(lpTargetObj, 176) == false)
		{
			gObjAddBuffEffect(lpTargetObj, 176, EFFECTTYPE_REDUCE_ATTACK_SPEED_RATE, this->GetReduceRate(lpObj, EXTOPT_REDUCE_ATTACK_SPEED), 0, 0, this->GetReduceEffectDuration());
		}
	}

	// 31: the attacked player becomes invincible (buff 133) for Value seconds
	if (lpTargetObj->Type == OBJ_USER && gObjCheckUsedBuffEffect(lpTargetObj, 133) == false && ExtOptRoll(this->GetRate(lpTargetObj, EXTOPT_INVINCIBLE)) == true)
	{
		gObjAddBuffEffect(lpTargetObj, 133, 0, 0, 0, 0, (int)this->GetValue(lpTargetObj, EXTOPT_INVINCIBLE));

		if (lpObj->Type != OBJ_USER)
		{
			return true;
		}

		gObjCheckSelfDefense(lpObj, lpTargetObj->m_Index);
	}

	if (lpObj->Type != OBJ_USER)
	{
		return true;
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		// 16: the attacked player turns invisible (buff 18) for Value seconds
		if (ExtOptRoll(this->GetRate(lpTargetObj, EXTOPT_PVP_INVISIBLE)) == true)
		{
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_INVISABLE, 0, 0, 0, 0, (int)this->GetValue(lpTargetObj, EXTOPT_PVP_INVISIBLE));
		}

		// 32: blind (buff 242) for 3 seconds; the dump also passes Value as its 8th argument
		if (ExtOptRoll(this->GetRate(lpObj, EXTOPT_BLIND)) == true)
		{
			gObjAddBuffEffect(lpTargetObj, 242, 0, (int)this->GetValue(lpObj, EXTOPT_BLIND), 0, 0, 3);
		}

		// 18: the target loses Value % of its current life
		if (ExtOptRoll(this->GetRate(lpObj, EXTOPT_PVP_LIFE_LOSS)) == true)
		{
			int iDamage = (int)(this->GetValue(lpObj, EXTOPT_PVP_LIFE_LOSS) * lpTargetObj->Life / 100.0);

			lpTargetObj->Life -= iDamage;
			gObjLifeCheck(lpTargetObj, lpObj, iDamage, 0, MSBFlag, 0, 0, 0, 1);
		}

		// 12: one-shot PvP
		if (ExtOptRoll(this->GetRate(lpObj, EXTOPT_ONE_SHOT_PVP)) == true)
		{
			lpTargetObj->Life = 0.0;
			gObjLifeCheck(lpTargetObj, lpObj, (int)lpTargetObj->MaxLife, 0, MSBFlag, 0, 0, 0, 1);
			return false;
		}

		// 17: the attacker dies
		if (ExtOptRoll(this->GetRate(lpTargetObj, EXTOPT_PVP_INSTANT_DEATH)) == true)
		{
			lpObj->Life = 0.0;
			gObjLifeCheck(lpObj, lpTargetObj, (int)lpObj->MaxLife, 0, MSBFlag, 0, 0, 0, 1);
			return false;
		}
	}
	else if (lpTargetObj->Type == OBJ_MONSTER)
	{
		// 11: one-shot monster, except the ItemOptionSystem_Exc.xml OneShotPVE ImmuneMonsters (dump 140340640)
		if (ExtOptRoll(this->GetRate(lpObj, EXTOPT_ONE_SHOT_MONSTER)) == true && g_StaticOptionSystem.IsOneShotImmune(lpTargetObj->Class) == false)
		{
			lpTargetObj->Life = 0.0;
			gObjLifeCheck(lpTargetObj, lpObj, (int)lpTargetObj->MaxLife, 0, MSBFlag, 0, 0, 0, 1);
			return false;
		}
	}

	return true;
}

// dump CObjAttack::Attack 140564616..140564906 (player attacker, not a reflect): freeze, stun, 4th tree stun, attack power, PvE damage
// Local extraction of S22 IGC.GameServer_R_dump.exe sub_140561A80, 140564616..140564906; signed64 damage, original float/double arithmetic retained.
void CExtendedOptionSystem::AttackAfterDamage(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, INT64 & AttackDamage)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;

	if (this->IsAnyEnable() == true)	// 14009F620
	{
		// 2: freeze for Value seconds
		if (this->GetRate(lpObj, EXTOPT_FREEZE) > 0.0f && ExtOptRoll(this->GetRate(lpObj, EXTOPT_FREEZE)) == true &&
			gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_FREEZE) == false)
		{
			lpTargetObj->lpAttackObj = lpObj;
			lpTargetObj->DelayLevel = 1;
			lpTargetObj->DelayActionTime = 1000;
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FREEZE, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, (int)this->GetValue(lpObj, EXTOPT_FREEZE));
		}

		// 3: stun for Value seconds, OptionProbability n/100 minus the stun resistance of a player
		int iStunRate = lpData->m_iExtOptStunRate;

		if (iStunRate > 0)
		{
			if (lpTargetObj->Type == OBJ_USER)
			{
				iStunRate -= lpTargetObj->m_PlayerData->m_Resistance_Stun;
			}

			if (rand() % 100 < iStunRate)
			{
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, (int)this->GetValue(lpObj, EXTOPT_STUN));
			}
		}

		// 46: 4th tree stun (buff 280, effect 105, value 30)
		float fRate = this->GetRate(lpObj, EXTOPT_STUN_4TH);

		if (fRate > 0.0f)
		{
			int iRate = (int)fRate;

			if (lpTargetObj->Type == OBJ_USER)
			{
				iRate -= lpTargetObj->m_PlayerData->m_Resistance_Stun;
			}

			if (rand() % 10000 < iRate)
			{
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN_280, 105, 30, 0, 0, (int)this->GetValue(lpObj, EXTOPT_STUN_4TH));
			}
		}
	}
	else if (lpData->m_iExtOptStunRate > 0)	// dump 14056481B: without the systems the stun rate still rolls, no resistance, 3 seconds
	{
		if (rand() % 100 < lpData->m_iExtOptStunRate)
		{
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 3);
		}
	}

	// dump 140564881: attack damage % (PlayerData+73272: option 6, buff effect 51, HuntPoint Damage), also with the options disabled
	if (lpData->m_dAddDamagePercent > 0.0)
	{
		AttackDamage = (INT64)(lpData->m_dAddDamagePercent * AttackDamage / 100.0 + AttackDamage);
	}

	// 56: PvE damage +Value %
	if (this->IsAnyEnable() == true && lpTargetObj->Type == OBJ_MONSTER && this->GetValue(lpObj, EXTOPT_PVE_DAMAGE) > 0.0f)
	{
		AttackDamage = (INT64)((float)AttackDamage * this->GetValue(lpObj, EXTOPT_PVE_DAMAGE) / 100.0f + (float)AttackDamage);
	}
}

// dump 14056517D: option 25 of the attacked player absorbs Value % of the PvP damage (all of it above 100)
// Local extraction of S22 IGC.GameServer_R_dump.exe sub_140561A80, 14056517D..1405651DD; signed64 damage, original float/double arithmetic retained.
void CExtendedOptionSystem::ApplyPvPAbsorb(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, INT64 & AttackDamage)
{
	if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return;
	}

	int iAbsorb = (int)this->GetValue(lpTargetObj, EXTOPT_PVP_ABSORB);

	if (iAbsorb <= 0)
	{
		return;
	}

	if (iAbsorb > 100)
	{
		AttackDamage = 0;
		return;
	}

	float fRate = (float)(100.0 - iAbsorb);

	if (fRate > 0.0f)
	{
		AttackDamage = (INT64)((float)AttackDamage * fRate / 100.0f);
	}
}

// dump 140361B90 / 1404A1010: option 49 adds Value to the mix success rate, kept in 0..100
int CExtendedOptionSystem::GetMixSuccessRate(OBJECTSTRUCT * lpObj, int iSuccessRate)
{
	if (this->IsAnyEnable() == true)	// 14009F620
	{
		iSuccessRate = (int)((float)iSuccessRate + this->GetValue(lpObj, EXTOPT_CHAOS_MIX_RATE));
	}

	return min(100, max(0, iSuccessRate));
}

// dump gObjMonster_MainItemDropControl 14042F2C0: option 51 adds Value to the drop bonus percent
int CExtendedOptionSystem::GetDropBonus(OBJECTSTRUCT * lpObj, int iBonus)
{
	if (this->IsAnyEnable() == false)	// 14009F620
	{
		return iBonus;
	}

	return (int)((float)iBonus + this->GetValue(lpObj, EXTOPT_ITEM_DROP));
}

// dump 14066F450 / 14066FC80: option 50 is the MiscExp of ExpCalc.lua ExpSystemCalc (Exp + Exp * MiscExp / 100)
double CExtendedOptionSystem::GetExpBonus(OBJECTSTRUCT * lpObj, double dExp)
{
	float fBonus = (this->IsAnyEnable() == true) ? this->GetValue(lpObj, EXTOPT_EXP) : 0.0f;

	if (fBonus > 0.0f)
	{
		dExp += dExp * fBonus / 100.0;
	}

	return dExp;
}
