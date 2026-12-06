//////////////////////////////////////////////////////////////////////
// WingCoreSystem.cpp
#include "stdafx.h"
#include "WingCoreSystem.h"
#include "ItemRestriction.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "FormulaData.h"
#include "ProtocolCodes.h"
#include "protocol.h"
#include "ObjCalCharacter.h"
#include "configread.h"

CWingCoreSystem g_WingCoreSystem;

CWingCoreSystem::CWingCoreSystem()
{
	memset(this->m_LevelUp, 0, sizeof(this->m_LevelUp));
	memset(this->m_iOptionCountRate, 0, sizeof(this->m_iOptionCountRate));
	this->m_iMixRate = 0;
	this->m_iMixMoney = 0;
}

// dump 1404B7260 / 1404B7710
void CWingCoreSystem::Load(LPSTR szFile)
{
	this->m_vtCoreList.clear();
	this->m_vtOption.clear();
	memset(this->m_LevelUp, 0, sizeof(this->m_LevelUp));
	memset(this->m_iOptionCountRate, 0, sizeof(this->m_iOptionCountRate));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[WingCoreSystem] WingCoreSystem Script file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("WingCoreOption");

	for (pugi::xml_node option = main.child("OptionRandCount").child("Option"); option; option = option.next_sibling())
	{
		int iCount = option.attribute("Count").as_int(-1);

		if (iCount >= 0 && iCount < 3)
		{
			this->m_iOptionCountRate[iCount] = option.attribute("Rate").as_int(0);
		}
	}

	for (pugi::xml_node core = main.child("WingCoreList").child("Core"); core; core = core.next_sibling())
	{
		WINGCORE_LIST_DATA Data;

		Data.iIndex = core.attribute("Index").as_int(-1);
		Data.iType = core.attribute("Type").as_int(0);
		Data.iItemCode = ITEMGET(core.attribute("ItemCat").as_int(0), core.attribute("ItemIndex").as_int(0));
		Data.iOptionIndex = core.attribute("OptionIndex").as_int(0);
		Data.iFormulaGroup = core.attribute("FormulaGroup").as_int(0);
		Data.iFormulaID = core.attribute("FormulaID").as_int(0);

		this->m_vtCoreList.push_back(Data);
	}

	for (pugi::xml_node option = main.child("WingCoreOption").child("Option"); option; option = option.next_sibling())
	{
		WINGCORE_OPTION_DATA Data;

		Data.iCoreType = option.attribute("CoreType").as_int(0);
		Data.iIndex = option.attribute("Index").as_int(0);
		Data.iValue = option.attribute("Value").as_int(0);
		Data.iRate = option.attribute("Rate").as_int(0);

		this->m_vtOption.push_back(Data);
	}

	for (pugi::xml_node upgrade = main.child("WingCoreLevelUp").child("Upgrade"); upgrade; upgrade = upgrade.next_sibling())
	{
		int iLevel = upgrade.attribute("InitialLevel").as_int(-1);

		if (iLevel < 0 || iLevel >= MAX_WINGCORE_LEVEL)
		{
			continue;
		}

		this->m_LevelUp[iLevel].iReqMoney = upgrade.attribute("ReqMoney").as_int(0);
		this->m_LevelUp[iLevel].iReqItemCode = ITEMGET(upgrade.attribute("ReqItemCat").as_int(0), upgrade.attribute("ReqItemIndex").as_int(0));
		this->m_LevelUp[iLevel].iReqItemCount = upgrade.attribute("ReqItemCount").as_int(0);
		this->m_LevelUp[iLevel].iSuccessRate = upgrade.attribute("SuccessRate").as_int(0);
	}

	this->m_iMixRate = GetPrivateProfileInt("Wings", "WingCoreRate", 70, g_ConfigRead.GetPath("ChaosBox.ini"));
	this->m_iMixMoney = GetPrivateProfileInt("Wings", "WingCoreRequireMoney", 20000000, g_ConfigRead.GetPath("ChaosBox.ini"));

	g_Log.Add("[WingCoreSystem] %s loaded (Cores:%d Options:%d)", szFile, this->m_vtCoreList.size(), this->m_vtOption.size());
}

// WingCoreMix result type (dump CMixSystem +0x148 table of 10 cores)
int CWingCoreSystem::GetRandomCoreItem()
{
	std::vector<int> vtCode;

	for (std::vector<WINGCORE_LIST_DATA>::iterator It = this->m_vtCoreList.begin(); It != this->m_vtCoreList.end(); It++)
	{
		if (It->iType == 1)
		{
			vtCode.push_back(It->iItemCode);
		}
	}

	if (vtCode.empty() == true)
	{
		return -1;
	}

	return vtCode[rand() % vtCode.size()];
}

// dump 1404BBA60: number of options (OptionRandCount) then each option by its rate, no repeats
void CWingCoreSystem::RollCoreOptions(BYTE * lpOption)
{
	lpOption[0] = 0xFF;
	lpOption[1] = 0xFF;
	lpOption[2] = 0xFF;

	int iRoll = rand() % 1000000 + 1;
	int iSum = 0;
	int iCount = 0;

	for (int i = 0; i < 3; i++)
	{
		iSum += this->m_iOptionCountRate[i];

		if (iRoll <= iSum)
		{
			iCount = i;
			break;
		}
	}

	if (this->m_vtOption.empty() == true)
	{
		return;
	}

	for (int n = 0; n < iCount && n < 2; n++)
	{
		for (int iTry = 0; iTry < 1000; iTry++)
		{
			bool bDone = false;

			for (std::vector<WINGCORE_OPTION_DATA>::iterator It = this->m_vtOption.begin(); It != this->m_vtOption.end(); It++)
			{
				if (It->iCoreType != 1 || (rand() % 1000000 + 1) > It->iRate || lpOption[0] == It->iIndex)
				{
					continue;
				}

				lpOption[n] = It->iIndex;
				bDone = true;
				break;
			}

			if (bDone == true)
			{
				break;
			}
		}
	}
}

// dump 1404BBBA0: iCount options (2 at most) of a wing core item, each by its rate and without repeats, in the free slots.
// The dump retries until all of them are placed, here 1000 tries as RollCoreOptions
bool CWingCoreSystem::RollCoreOptionCount(int iItemCode, BYTE * lpOption, int iCount)
{
	if (this->IsWingCoreItem(iItemCode) == false || this->GetCoreData(iItemCode) == NULL)
	{
		return false;
	}

	lpOption[0] = 0xFF;
	lpOption[1] = 0xFF;
	lpOption[2] = 0xFF;

	if (iCount < 0)
	{
		iCount = 0;
	}

	if (iCount > 2)
	{
		iCount = 2;
	}

	for (int iTry = 0; iCount > 0 && iTry < 1000; iTry++)
	{
		for (std::vector<WINGCORE_OPTION_DATA>::iterator It = this->m_vtOption.begin(); It != this->m_vtOption.end(); It++)
		{
			if (It->iCoreType != 1 || (rand() % 1000000 + 1) > It->iRate)
			{
				continue;
			}

			if (lpOption[0] == It->iIndex || lpOption[1] == It->iIndex || lpOption[2] == It->iIndex)	// 1404BBCB0
			{
				continue;
			}

			for (int n = 0; n < 3; n++)
			{
				if (lpOption[n] == 0xFF)
				{
					lpOption[n] = It->iIndex;
					break;
				}
			}

			iCount--;
			break;
		}
	}

	return true;
}

// dump 1404BBA10: Exc tokens of a wing core item (cash shop / bags), -2 random count (1404BBA60), -3;X X options (1404BBBA0)
void CWingCoreSystem::MakeScriptCoreOptions(int iItemCode, const int * lpExcTokens, int iTokenCount, BYTE * lpOption)
{
	if (this->IsWingCoreItem(iItemCode) == false || iTokenCount <= 0)
	{
		return;
	}

	if (lpExcTokens[0] == -2)
	{
		this->RollCoreOptions(lpOption);
	}
	else if (lpExcTokens[0] == -3)
	{
		this->RollCoreOptionCount(iItemCode, lpOption, (iTokenCount > 1) ? lpExcTokens[1] : 0);
	}
}

WINGCORE_LEVELUP_DATA * CWingCoreSystem::GetLevelUpData(int iLevel)
{
	if (iLevel < 0 || iLevel >= MAX_WINGCORE_LEVEL || this->m_LevelUp[iLevel].iReqItemCount <= 0)
	{
		return NULL;
	}

	return &this->m_LevelUp[iLevel];
}

// dump 1404BC160 (type 1 cores)
WINGCORE_LIST_DATA * CWingCoreSystem::GetCoreData(int iItemCode)
{
	for (std::vector<WINGCORE_LIST_DATA>::iterator It = this->m_vtCoreList.begin(); It != this->m_vtCoreList.end(); It++)
	{
		if (It->iType == 1 && It->iItemCode == iItemCode)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 1404BC1D0
WINGCORE_OPTION_DATA * CWingCoreSystem::GetOptionData(int iCoreType, int iIndex)
{
	for (std::vector<WINGCORE_OPTION_DATA>::iterator It = this->m_vtOption.begin(); It != this->m_vtOption.end(); It++)
	{
		if (It->iCoreType == iCoreType && It->iIndex == iIndex)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 1404B7DC0 (CalcCharacter): options of the core of the worn wing
void CWingCoreSystem::CalcWingCore(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	memset(lpObj->m_PlayerData->m_iWingCoreOption, 0, sizeof(lpObj->m_PlayerData->m_iWingCoreOption));
	lpObj->m_PlayerData->m_btWingCoreType = 0xFF;
	lpObj->m_PlayerData->m_btWingCoreLevel = 0xFF;

	CItem * lpWing = &lpObj->pInventory[7];

	if (this->IsCoreWing(lpWing) == false || lpWing->m_IsValidItem == false || lpWing->m_SocketOption[0] >= 0xFE)
	{
		return;
	}

	WINGCORE_INFO * lpInfo = this->GetWingCoreInfo(lpObj->m_Index, WINGCORE_POS_INVENTORY, lpWing->m_SocketOption[0]);

	if (lpInfo == NULL)
	{
		return;
	}

	WINGCORE_LIST_DATA * lpCore = this->GetCoreData(lpInfo->wItemCode);

	if (lpCore == NULL)
	{
		return;
	}

	// dump 1404B7ED9 -> 1404BBE80: the core shown on the character (5th class only, 0xFF otherwise; it goes to the viewport and the
	// DataServer save)
	GCFillEquipmentWingCore(lpObj->m_Index, lpObj->m_PlayerData->m_btWingCoreType, lpObj->m_PlayerData->m_btWingCoreLevel);

	double dArg = lpInfo->btLevel;
	double dValue = 0.0;

	g_FormulaData.GetValue(FORMULA_TYPE_WINGCORE, lpCore->iFormulaID, &dArg, 1, dValue);

	if (lpCore->iOptionIndex >= 0 && lpCore->iOptionIndex < MAX_WINGCORE_OPTION)
	{
		lpObj->m_PlayerData->m_iWingCoreOption[lpCore->iOptionIndex] += (int)dValue;
	}

	BYTE btOption[2] = { lpInfo->btOption1, lpInfo->btOption2 };

	for (int i = 0; i < 2; i++)
	{
		if (btOption[i] == 0xFF)
		{
			continue;
		}

		WINGCORE_OPTION_DATA * lpOption = this->GetOptionData(1, btOption[i]);

		if (lpOption != NULL && lpOption->iIndex >= 0 && lpOption->iIndex < MAX_WINGCORE_OPTION)
		{
			lpObj->m_PlayerData->m_iWingCoreOption[lpOption->iIndex] += lpOption->iValue;
		}
	}
}

int CWingCoreSystem::GetOption(LPOBJ lpObj, int iOptionIndex)
{
	if (lpObj->Type != OBJ_USER || iOptionIndex < 0 || iOptionIndex >= MAX_WINGCORE_OPTION)
	{
		return 0;
	}

	return lpObj->m_PlayerData->m_iWingCoreOption[iOptionIndex];
}

// dump 1404BB870: which core fits which wing
bool CWingCoreSystem::IsCoreCompatible(int iWingCode, int iCoreCode)
{
	int iWingType = iWingCode >> 9;
	int iWing = iWingCode & 0x1FF;

	switch (iCoreCode & 0x1FF)
	{
		case 182: return iWing == 180 || (iWing >= 191 && iWing <= 193);
		case 183:
			if (iWingType == 12) return iWing == 181 || iWing == 186 || iWing == 190;
			return iWingType == 21 && iWing == 5;
		case 184: return iWing == 182 || iWing == 188;
		case 185: return iWing == 183 || iWing == 184 || iWing == 191;
		case 186:
			if (iWingType == 12) return iWing == 185 || iWing == 187 || iWing == 189;
			return iWingType == 21 && iWing == 5;
		case 187: return iWing == 182 || iWing == 188 || iWing == 198;
		case 188: return iWing == 185 || iWing == 187 || iWing == 189;
		case 189: return iWing == 181 || iWing == 183 || iWing == 186 || iWing == 190 || iWing == 193;
		case 190: return iWing == 180 || iWing == 184 || iWing == 192 || iWing == 193;
		case 191: return iWing == 188 || iWing == 198;
	}

	return false;
}

// common checks of 1404B93D0 / 1404BA170
bool CWingCoreSystem::CheckCoreState(LPOBJ lpObj, const char * szAction)
{
	if (lpObj->CloseType != -1)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not CloseType %d", szAction, lpObj->AccountID, lpObj->Name, lpObj->CloseType);
		return false;
	}

	if (lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not MapSvrMove / OBJST_DELCMD", szAction, lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[%s][Fail][%s][%s] Transaction == 1, IF_TYPE : %d", szAction, lpObj->AccountID, lpObj->Name, lpObj->m_IfState.type);
		return false;
	}

	// trade, chaos box, dark trainer, pentagram mix box
	if (lpObj->m_IfState.use == 1 && (lpObj->m_IfState.type == 1 || lpObj->m_IfState.type == 7 || lpObj->m_IfState.type == 13 ||
		lpObj->m_IfState.type == 21))
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not use window %d", szAction, lpObj->AccountID, lpObj->Name, lpObj->m_IfState.type);
		return false;
	}

	return true;
}

// 61:05 dump 1406215F0 / 1404B93D0: the core item goes into the empty core slot of a wing
void CWingCoreSystem::CGReqInsertCore(PMSG_REQ_WINGCORE_INSERT * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE ||
		gObj[aIndex].m_PlayerData->m_bSecurityCheck == false)	// dump 1406215F0: unlocked account
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_ANS_WINGCORE_INSERT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC5, 0x70, sizeof(pMsg));

	int iWingPos = lpMsg->iWingPos;
	int iCorePos = lpMsg->iCorePos;

	if (this->CheckCoreState(lpObj, "WingCore_IN") == false ||
		iWingPos < 0 || iWingPos >= MAIN_INVENTORY_SIZE || iCorePos < 0 || iCorePos >= MAIN_INVENTORY_SIZE || iWingPos == iCorePos)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	CItem * lpWing = &lpObj->pInventory[iWingPos];
	CItem * lpCore = &lpObj->pInventory[iCorePos];

	if (this->IsCoreWing(lpWing) == false || lpCore->IsItem() == FALSE || this->IsWingCoreItem(lpCore->m_Type) == false ||
		lpCore->IsPeriodItemExpire() == TRUE)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iCore = lpCore->m_Type & 0x1FF;

	if (iCore < 182 || iCore > 191 || lpWing->m_SocketOption[0] != 0xFE || this->IsCoreCompatible(lpWing->m_Type, lpCore->m_Type) == false)
	{
		g_Log.Add("[WingCore_IN][Fail][%s][%s] Invalid core %d for wing %d (slot %d)", lpObj->AccountID, lpObj->Name, lpCore->m_Type,
			lpWing->m_Type, lpWing->m_SocketOption[0]);
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iCoreIndex = this->GetFreeCoreIndex(aIndex, WINGCORE_POS_INVENTORY, NULL, 0);

	if (iCoreIndex == -1)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	BYTE btLevel = (BYTE)lpCore->m_Level;
	BYTE btOption1 = lpCore->m_ExtOption[0];
	BYTE btOption2 = lpCore->m_ExtOption[1];
	int iCoreCode = lpCore->m_Type;

	// the dump writes the entry in place and saves it even when the list is full (1404B93D0); the free index found above leaves a free
	// entry unless the list holds indices of 40 and more, then the port answers the failure and keeps the core (guard, item loss)
	if (this->AddWingCoreInfo(aIndex, WINGCORE_POS_INVENTORY, iCoreIndex, iCoreCode, btLevel, btOption1, btOption2) == false)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	lpWing->m_SocketOption[0] = iCoreIndex;
	g_ItemRestriction.InheritRestriction(lpObj, lpCore, lpWing);	// dump 1404B93D0: restricted core -> restricted wing

	gObjInventoryDeleteItem(aIndex, iCorePos);
	GSProtocol.GCInventoryItemDeleteSend(aIndex, iCorePos, 0);

	pMsg.btResult = 1;
	pMsg.btPos = WINGCORE_POS_INVENTORY;
	pMsg.btCoreIndex = iCoreIndex;
	pMsg.wItemCode = iCoreCode;
	pMsg.btLevel = btLevel;
	pMsg.btOption1 = btOption1;
	pMsg.btOption2 = btOption2;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	GSProtocol.GCInventoryItemOneSend(aIndex, iWingPos);

	if (iWingPos == 7)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}

	g_Log.Add("[WingCore_IN] User:%s(%s) Wing:(%d,%d) serial:[%I64d] CoreType:%d, CoreIndex:%d, Level:%d, 1N = %d, 2N = %d", lpObj->AccountID,
		lpObj->Name, lpWing->m_Type >> 9, lpWing->m_Type & 0x1FF, lpWing->m_Number, iCoreCode >> 9, iCoreCode & 0x1FF, btLevel, btOption1, btOption2);
}

// 61:95 dump 140621700 / 1404BA170: the core of a wing goes back to the inventory as an item
void CWingCoreSystem::CGReqCoreOut(PMSG_REQ_WINGCORE_OUT * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE ||
		gObj[aIndex].m_PlayerData->m_bSecurityCheck == false)	// dump 140621700: unlocked account
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_ANS_WINGCORE_OUT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC5, 0x80, sizeof(pMsg));

	int iWingPos = lpMsg->iWingPos;

	if (this->CheckCoreState(lpObj, "WingCore_OUT") == false || lpMsg->btFlag != 0 || iWingPos < 0 || iWingPos >= MAIN_INVENTORY_SIZE)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	CItem * lpWing = &lpObj->pInventory[iWingPos];

	if (this->IsCoreWing(lpWing) == true && g_ItemRestriction.IsBlocked(lpObj, lpWing, g_ItemRestriction.m_bAllowWingCoreOut) == true)	// dump 1404BA3AC
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	if (this->IsCoreWing(lpWing) == false || lpWing->m_SocketOption[0] >= 0xFE)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iCoreIndex = lpWing->m_SocketOption[0];
	WINGCORE_INFO * lpInfo = this->GetWingCoreInfo(aIndex, WINGCORE_POS_INVENTORY, iCoreIndex);

	if (lpInfo == NULL)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	WINGCORE_INFO Info = *lpInfo;

	pMsg.btPos = Info.btPos;
	pMsg.btCoreIndex = Info.btCoreIndex;

	if (CheckInventoryEmptySpace(lpObj, ItemAttribute[Info.wItemCode].Height, ItemAttribute[Info.wItemCode].Width) == FALSE)
	{
		pMsg.btResult = 2;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	// the core item is created again with its level and options (dump 1403B7980, OptSlot = options)
	SDHP_ITEMCREATE pCreate;

	memset(&pCreate, 0, sizeof(pCreate));
	PHeadSetW((LPBYTE)&pCreate, 0x52, sizeof(pCreate));
	pCreate.aIndex = aIndex;
	pCreate.MapNumber = ITEMCREATE_WING_CORE_OUT;
	pCreate.Type = Info.wItemCode;
	pCreate.Level = Info.btLevel;
	pCreate.Dur = ItemGetDurability(Info.wItemCode, Info.btLevel, 0, 0);
	pCreate.lootindex = -1;
	memset(pCreate.SocketOption, 0xFF, sizeof(pCreate.SocketOption));
	pCreate.OptSlot[0] = Info.btOption1;
	pCreate.OptSlot[1] = Info.btOption2;
	pCreate.OptSlot[2] = 0xFF;
	pCreate.unk31 = 0xFF;
	pCreate.iDropID = -1;
	wsDataCli.DataSend((char *)&pCreate, sizeof(pCreate));

	g_Log.Add("[WingCore_OUT][%s][%s] WingCore Out Success - CoreDBIndex = %d, ItemType = %d, ItemIndex = %d", lpObj->AccountID, lpObj->Name,
		iCoreIndex, Info.wItemCode >> 9, Info.wItemCode & 0x1FF);

	lpWing->m_SocketOption[0] = 0xFE;
	this->DelWingCoreInfo(aIndex, WINGCORE_POS_INVENTORY, iCoreIndex);
	GSProtocol.GCInventoryItemOneSend(aIndex, iWingPos);

	pMsg.btResult = 1;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (iWingPos == 7)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}
}

CWingCoreSystem::~CWingCoreSystem()
{
}

// dump 1404B7CC0: the core items (ItemList KindA 34, KindB 107)
bool CWingCoreSystem::IsWingCoreItem(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	return ItemAttribute[iItemCode].ItemKindA == 34 && ItemAttribute[iItemCode].ItemKindB == 107;
}

// dump 1404B7D20: the wings that hold a core (ItemList KindA 6, KindB 106)
bool CWingCoreSystem::IsCoreWing(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	return ItemAttribute[iItemCode].ItemKindA == 6 && ItemAttribute[iItemCode].ItemKindB == 106;
}

// dump 1404B7CF0
bool CWingCoreSystem::IsCoreWing(CItem * lpItem)
{
	return lpItem != NULL && lpItem->IsItem() == TRUE && this->IsCoreWing(lpItem->m_Type);
}

// S22 IGC.GameServer_R_dump.exe sub_1404B86F0: JGGetCharacterInfo; an explicit load resets the persistence gate.
void CWingCoreSystem::GDReqWingCoreInfo(LPOBJ lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING ||
		lpObj->m_PlayerData == NULL)
	{
		return;
	}

	lpObj->m_PlayerData->m_bWingCoreLoaded = false;

	SDHP_REQ_WINGCORE_INFO pMsg{};

	PHeadSetB((LPBYTE)&pMsg, 0xC5, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	pMsg.iUserGuid = lpObj->DBNumber;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404B8780. Local correction: complete rows/state before clearing; Q4 preserves request order.
void CWingCoreSystem::DGAnsWingCoreInfo(LPBYTE lpRecv)
{
	SDHP_ANS_WINGCORE_INFO * lpMsg = (SDHP_ANS_WINGCORE_INFO *)lpRecv;
	int iSize = MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL);

	if (lpMsg->h.c != 0xC2 || iSize < sizeof(*lpMsg) || lpMsg->h.headcode != 0xC5)
	{
		return;
	}

	if (lpMsg->btCount > MAX_WINGCORE_INFO * 2 || lpMsg->btCount > (iSize - sizeof(*lpMsg)) / sizeof(WINGCORE_INFO) ||
		ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];
	int aIndex = lpObj->m_Index;

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (lpObj->pInventory == NULL || lpObj->m_PlayerData->m_bWingCoreLoaded == true)
	{
		return;
	}

	// the dump fills the lists of the character init without clearing them; cleared here against a second answer
	for (int i = 0; i < MAX_WINGCORE_INFO; i++)
	{
		lpObj->m_PlayerData->m_WingCoreInfo_Inven[i].Clear();
		lpObj->m_PlayerData->m_WingCoreInfo_Warehouse[i].Clear();
	}

	WINGCORE_INFO * lpInfo = (WINGCORE_INFO *)(lpRecv + sizeof(SDHP_ANS_WINGCORE_INFO));

	// each row takes the first free entry of its list, a wrong position or a full list drops it with no log (dump 1404B8780)
	for (int i = 0; i < lpMsg->btCount; i++)
	{
		this->InsertWingCoreInfo(lpObj, lpInfo[i].btPos, lpInfo[i].btCoreIndex, lpInfo[i].wItemCode, lpInfo[i].btLevel, lpInfo[i].btOption1,
			lpInfo[i].btOption2);
	}

	lpObj->m_PlayerData->m_bWingCoreLoaded = true;

	this->CheckItemCores(aIndex, WINGCORE_POS_INVENTORY);

	// dump 1404B8975..1404B89A2: with a core wing worn its core is applied and the character calculated again
	if (this->IsCoreWing(&lpObj->pInventory[7]) == true)
	{
		this->CalcWingCore(lpObj);
		gObjCalCharacter.CalcCharacter(aIndex);
	}

	this->GCWingCoreInfo(aIndex);
}

// dump 1404B8A10 (CGWarehouseUseEnd): every core of the player
void CWingCoreSystem::GDReqSaveWingCoreInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	// port guard (the dump 1404B8A10 has none): GJSetCharacterInfo saves on every character save, so the empty list of a
	// character whose DGAnsWingCoreInfo has not arrived yet must not replace the cores saved in the DB
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bWingCoreLoaded == false)
	{
		return;
	}

	BYTE SendBuff[sizeof(SDHP_REQ_WINGCORE_SAVE) + MAX_WINGCORE_INFO * 2 * sizeof(WINGCORE_INFO)];
	SDHP_REQ_WINGCORE_SAVE pMsg;
	int iSize = sizeof(pMsg);
	int iCount = 0;

	memset(&pMsg, 0, sizeof(pMsg));

	// dump 1404B8AF3: only the inventory cores (btPos 0) go in the C6 list; the warehouse list (PlayerData +0x14A70) is only logged
	// there, its cores are written one by one by C8 (AddWingCoreInfo). The DataServer (DSExt_WingCoreSaveAll 140028E40) drops a list
	// of 40 or more entries, so both lists together (up to 80) lost the whole save
	for (int i = 0; i < MAX_WINGCORE_INFO; i++)
	{
		WINGCORE_INFO * lpInfo = &lpObj->m_PlayerData->m_WingCoreInfo_Inven[i];

		if (lpInfo->btPos != WINGCORE_POS_INVENTORY || lpInfo->btCoreIndex == 0xFF)
		{
			continue;
		}

		memcpy(&SendBuff[iSize], lpInfo, sizeof(WINGCORE_INFO));
		iSize += sizeof(WINGCORE_INFO);
		iCount++;
	}

	if (iCount == 0)
	{
		return;
	}

	PHeadSetW((LPBYTE)&pMsg, 0xC6, iSize);
	pMsg.btCount = iCount;
	pMsg.iUserGuid = lpObj->DBNumber;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	wsDataCli.DataSend((char *)SendBuff, iSize);
}

// dump 1404B8240 (called by SwitchWingCore only): the core takes the first free entry of the list (0 inventory, 1 warehouse) and the
// DataServer saves it
bool CWingCoreSystem::AddWingCoreInfo(int aIndex, int iPos, int iCoreIndex, int iItemCode, int iLevel, int iOption1, int iOption2)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	// a wrong position or a full list: the dump logs and returns 1 with no entry and no save, so the caller takes the core as
	// stored (original defect, item loss: guarded with false)
	if (this->InsertWingCoreInfo(lpObj, iPos, iCoreIndex, iItemCode, iLevel, iOption1, iOption2) == false)
	{
		g_Log.Add("[AddWingCoreInfo] - Error - [%s] [%d]", __FILE__, __LINE__);
		return false;
	}

	this->GDReqAddWingCoreInfo(lpObj, iPos, iCoreIndex, iItemCode, iLevel, iOption1, iOption2);
	return true;
}

// dump 1404B8470: the entry of the core leaves the list (only the inventory list logs it) and the DataServer deletes it
bool CWingCoreSystem::DelWingCoreInfo(int aIndex, int iPos, int iCoreIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	WINGCORE_INFO * lpInfo = this->GetWingCoreInfo(aIndex, iPos, iCoreIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[DelWingCoreInfo] - Error - [%s] [%d]", __FILE__, __LINE__);
		return false;
	}

	if (iPos == WINGCORE_POS_INVENTORY)
	{
		g_Log.Add("[DelWingCoreInfo][%s][%s] Before DelWingCoreInfo[CorePos:%d, CoreIndex:%d, ItemType:%d, ItemIndex:%d, Level:%d, Option1Num:%d, Option2Num:%d]",
			lpObj->AccountID, lpObj->Name, lpInfo->btPos, lpInfo->btCoreIndex, lpInfo->wItemCode >> 9, lpInfo->wItemCode & 0x1FF, lpInfo->btLevel,
			lpInfo->btOption1, lpInfo->btOption2);
	}

	lpInfo->Clear();
	this->GDReqDelWingCoreInfo(lpObj, iPos, iCoreIndex);
	return true;
}

// the first free entry of the list takes the core, as the dump writes it in place (1404B8240 / 1404B8780 / 1404B93D0 / 14046BCB0 /
// 1406995A0); false for a wrong position or a full list
bool CWingCoreSystem::InsertWingCoreInfo(LPOBJ lpObj, int iPos, int iCoreIndex, int iItemCode, int iLevel, int iOption1, int iOption2)
{
	if (iPos != WINGCORE_POS_INVENTORY && iPos != WINGCORE_POS_WAREHOUSE)
	{
		return false;
	}

	WINGCORE_INFO * lpList = (iPos == WINGCORE_POS_INVENTORY) ? lpObj->m_PlayerData->m_WingCoreInfo_Inven : lpObj->m_PlayerData->m_WingCoreInfo_Warehouse;

	for (int i = 0; i < MAX_WINGCORE_INFO; i++)
	{
		if (lpList[i].btCoreIndex != 0xFF)
		{
			continue;
		}

		lpList[i].btPos = iPos;
		lpList[i].btCoreIndex = iCoreIndex;
		lpList[i].wItemCode = iItemCode;
		lpList[i].btLevel = iLevel;
		lpList[i].btOption1 = iOption1;
		lpList[i].btOption2 = iOption2;
		return true;
	}

	return false;
}

// dump 1404B92F0: C8, the DataServer adds the core row
void CWingCoreSystem::GDReqAddWingCoreInfo(LPOBJ lpObj, int iPos, int iCoreIndex, int iItemCode, int iLevel, int iOption1, int iOption2)
{
	SDHP_REQ_WINGCORE_ADD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0xC8, sizeof(pMsg));
	pMsg.iUserGuid = lpObj->DBNumber;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btPos = iPos;
	pMsg.btCoreIndex = iCoreIndex;
	pMsg.wItemCode = iItemCode;
	pMsg.btLevel = iLevel;
	pMsg.btOption1 = iOption1;
	pMsg.btOption2 = iOption2;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 1404B9240: C7, the DataServer deletes the core row
void CWingCoreSystem::GDReqDelWingCoreInfo(LPOBJ lpObj, int iPos, int iCoreIndex)
{
	SDHP_REQ_WINGCORE_DEL pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0xC7, sizeof(pMsg));
	pMsg.iUserGuid = lpObj->DBNumber;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btPos = iPos;
	pMsg.btCoreIndex = iCoreIndex;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

WINGCORE_INFO * CWingCoreSystem::GetWingCoreInfo(int aIndex, int iPos, int iCoreIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || iCoreIndex >= 0xFE || (iPos != WINGCORE_POS_INVENTORY && iPos != WINGCORE_POS_WAREHOUSE))
	{
		return NULL;
	}

	WINGCORE_INFO * lpList = (iPos == WINGCORE_POS_INVENTORY) ? lpObj->m_PlayerData->m_WingCoreInfo_Inven : lpObj->m_PlayerData->m_WingCoreInfo_Warehouse;

	for (int i = 0; i < MAX_WINGCORE_INFO; i++)
	{
		if (lpList[i].btCoreIndex == iCoreIndex)
		{
			return &lpList[i];
		}
	}

	return NULL;
}

// dump 140699DA0 / 1404B7FF0: lowest index not used in the list nor reserved
int CWingCoreSystem::GetFreeCoreIndex(int aIndex, int iPos, BYTE * lpReserved, int iReservedCount)
{
	for (int idx = 0; idx < MAX_WINGCORE_INFO; idx++)
	{
		if (this->GetWingCoreInfo(aIndex, iPos, idx) != NULL)
		{
			continue;
		}

		bool bReserved = false;

		for (int n = 0; n < iReservedCount; n++)
		{
			if (lpReserved[n] == idx)
			{
				bReserved = true;
				break;
			}
		}

		if (bReserved == false)
		{
			return idx;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404BAD30 (gObjTradeOkButton 140681094): every core wing of each trade box needs a free
// core index in the inventory list of the other player, otherwise the trade is cancelled with result 7 (as the pentagram
// jewels). Port fix: the dump only checks that one free index exists for each wing, so two core wings with a single free
// index pass and the second one keeps a stale index in TradeitemInventoryPut; the indexes taken by the previous wings of the
// same box are reserved here.
bool CWingCoreSystem::IsEnableTransWingCoreInfo(int aIndex, int targetIndex)
{
	bool bResult = true;

	for (int n = 0; n < 2; n++)
	{
		LPOBJ lpObj = &gObj[(n == 0) ? aIndex : targetIndex];
		LPOBJ lpTarget = &gObj[(n == 0) ? targetIndex : aIndex];
		BYTE btReserved[TRADE_BOX_SIZE];
		int iReservedCount = 0;

		for (int i = 0; i < TRADE_BOX_SIZE; i++)
		{
			CItem * lpItem = &lpObj->Trade[i];

			if (this->IsCoreWing(lpItem) == false || lpItem->m_SocketOption[0] >= 0xFE)
			{
				continue;
			}

			int iFree = this->GetFreeCoreIndex(lpTarget->m_Index, WINGCORE_POS_INVENTORY, btReserved, iReservedCount);

			if (iFree == -1)
			{
				g_Log.Add("[IsEnableTransWingCoreInfo][%s][%s] WingCoreIndex Area Not Exist!!", lpTarget->AccountID, lpTarget->Name);
				bResult = false;
				continue;
			}

			btReserved[iReservedCount++] = iFree;
		}
	}

	return bResult;
}

// dump 1404B7FF0: the coreof a core wing (the caller checks the wing, 1404B7CF0) moves from the other list to the target list (0
// inventory, 1 warehouse) under the first index free there, which the wing takes, and leaves the other list. It fails only for a
// non-user; a wing without a core (0xFE / 0xFF), another target or a full target list change nothing and succeed
bool CWingCoreSystem::SwitchWingCore(int aIndex, CItem * lpItem, int iTargetPos)
{
	if (gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	if ((iTargetPos != WINGCORE_POS_INVENTORY && iTargetPos != WINGCORE_POS_WAREHOUSE) || lpItem->m_SocketOption[0] >= 0xFE)
	{
		return true;
	}

	int iSourcePos = (iTargetPos == WINGCORE_POS_INVENTORY) ? WINGCORE_POS_WAREHOUSE : WINGCORE_POS_INVENTORY;
	WINGCORE_INFO * lpInfo = this->GetWingCoreInfo(aIndex, iSourcePos, lpItem->m_SocketOption[0]);
	int iNewIndex = this->GetFreeCoreIndex(aIndex, iTargetPos, NULL, 0);

	if (iNewIndex == -1)
	{
		return true;
	}

	lpItem->m_SocketOption[0] = iNewIndex;

	// a core missing from the other list: the dump still adds an entry with item code, level and options -1 (1404B8240 at the
	// target, saved to the DataServer) and deletes core index -1 (the "[DelWingCoreInfo] - Error" log). Original defect guarded:
	// that entry would make the core out read ItemAttribute[0xFFFF], past the item table; only the delete and its log are kept
	if (lpInfo == NULL)
	{
		this->DelWingCoreInfo(aIndex, iSourcePos, -1);
		return true;
	}

	WINGCORE_INFO Info = *lpInfo;

	this->AddWingCoreInfo(aIndex, iTargetPos, iNewIndex, Info.wItemCode, Info.btLevel, Info.btOption1, Info.btOption2);
	this->DelWingCoreInfo(aIndex, iSourcePos, Info.btCoreIndex);
	return true;
}

// dump 1404BBFA0: a wing whose core is not in the list has an empty core slot
void CWingCoreSystem::CheckItemCores(int aIndex, int iPos)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	CItem * lpItems = (iPos == WINGCORE_POS_INVENTORY) ? lpObj->pInventory : lpObj->pWarehouse;
	int iCount = (iPos == WINGCORE_POS_INVENTORY) ? INVENTORY_SIZE : WAREHOUSE_SIZE;

	if (lpItems == NULL)
	{
		return;
	}

	for (int i = 0; i < iCount; i++)
	{
		if (this->IsCoreWing(&lpItems[i]) == true && lpItems[i].m_SocketOption[0] < 0xFE &&
			this->GetWingCoreInfo(aIndex, iPos, lpItems[i].m_SocketOption[0]) == NULL)
		{
			lpItems[i].m_SocketOption[0] = 0xFE;
		}
	}
}

// dump 1404BA600
void CWingCoreSystem::GCWingCoreInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	BYTE SendBuff[sizeof(PMSG_WINGCORE_INFO) + MAX_WINGCORE_INFO * 2 * sizeof(WINGCORE_INFO)];
	PMSG_WINGCORE_INFO pMsg;
	int iSize = sizeof(pMsg);
	int iCount = 0;

	for (int n = 0; n < 2; n++)
	{
		WINGCORE_INFO * lpList = (n == 0) ? lpObj->m_PlayerData->m_WingCoreInfo_Inven : lpObj->m_PlayerData->m_WingCoreInfo_Warehouse;

		for (int i = 0; i < MAX_WINGCORE_INFO; i++)
		{
			if (lpList[i].btPos != n || lpList[i].btCoreIndex == 0xFF)
			{
				continue;
			}

			memcpy(&SendBuff[iSize], &lpList[i], sizeof(WINGCORE_INFO));
			iSize += sizeof(WINGCORE_INFO);
			iCount++;
		}
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0xC5, 0x96, iSize);
	pMsg.btCount = iCount;
	memcpy(SendBuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, SendBuff, iSize);
}
