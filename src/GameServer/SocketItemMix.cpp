//////////////////////////////////////////////////////////////////////
// SocketItemMix.cpp
#include "stdafx.h"
#include "SocketItemMix.h"
#include "ItemRestriction.h"
#include "ItemSocketOptionSystem.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "protocol.h"
#include "ProtocolCodes.h"
#include "DSProtocol.h"
#include "CastleSiegeSync.h"
#include "ObjCalCharacter.h"
#include "ChaosBox.h"
#include "LuckyItemManager.h"
#include "JewelOfHarmonySystem.h"

CSocketItemMix g_SocketItemMix;

static_assert(sizeof(PMSG_REQ_SOCKET_ITEM_UPGRADE) == 41, "PMSG_REQ_SOCKET_ITEM_UPGRADE must be 41 bytes");
static_assert(sizeof(PMSG_REQ_SEED_EXTRACT) == 33, "PMSG_REQ_SEED_EXTRACT must be 33 bytes");
static_assert(sizeof(PMSG_REQ_SEED_SPHERE_SET) == 25, "PMSG_REQ_SEED_SPHERE_SET must be 25 bytes");
static_assert(sizeof(PMSG_REQ_SEED_SPHERE_REMOVE) == 33, "PMSG_REQ_SEED_SPHERE_REMOVE must be 33 bytes");
static_assert(sizeof(PMSG_SOCKET_MIX_RESULT) == 7, "PMSG_SOCKET_MIX_RESULT must be 7 bytes");

CSocketItemMix::CSocketItemMix()
{
}

CSocketItemMix::~CSocketItemMix()
{
}

// dump CSocketItemMix load (Items\Sockets\SocketItem_Upgrade.xml)
void CSocketItemMix::LoadSocketItemUpgrade(LPSTR szFile)
{
	this->m_vtMaterial.clear();
	this->m_vtRequirement.clear();
	this->m_vtResult.clear();
	this->m_vtFail.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[SocketItemUpgrade] %s load fail (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("SocketItemUpgrade");
	char szName[16];

	for (pugi::xml_node node = main.child("CombinationMaterials").child("Combination"); node; node = node.next_sibling())
	{
		SOCKET_UPGRADE_MATERIAL Data;

		Data.iID = node.attribute("ID").as_int(-1);
		Data.iItemCode = ITEMGET(node.attribute("ItemCat").as_int(0), node.attribute("ItemIndex").as_int(0));
		Data.iMinLevel = node.attribute("ItemMinLevel").as_int(0);
		Data.iMaxLevel = node.attribute("ItemMaxLevel").as_int(15);
		Data.iReqSkill = node.attribute("ReqSkill").as_int(0);
		Data.iReqOption = node.attribute("ReqOption").as_int(0);
		Data.iAllowNonEmptySocket = node.attribute("AllowNonEmptySocket").as_int(0);
		Data.iMinSocketCount = node.attribute("MinSocketCount").as_int(0);
		Data.iReqMoney = node.attribute("ReqMoney").as_int(0);
		this->m_vtMaterial.push_back(Data);
	}

	for (pugi::xml_node node = main.child("CombinationRequirements").child("Combination"); node; node = node.next_sibling())
	{
		SOCKET_UPGRADE_REQUIREMENT Data;

		Data.iStartID = node.attribute("StartID").as_int(-1);
		Data.iEndID = node.attribute("EndID").as_int(-1);
		Data.iItemCode = ITEMGET(node.attribute("ItemCat").as_int(0), node.attribute("ItemIndex").as_int(0));
		Data.iItemLevel = node.attribute("ItemLevel").as_int(-1);
		Data.iItemCount = node.attribute("ItemCount").as_int(1);
		this->m_vtRequirement.push_back(Data);
	}

	for (pugi::xml_node node = main.child("CombinationResult").child("Combination"); node; node = node.next_sibling())
	{
		SOCKET_UPGRADE_RESULT Data;

		Data.iID = node.attribute("ID").as_int(-1);
		Data.iSuccessRate = node.attribute("SuccessRate").as_int(0);
		Data.iItemCode = ITEMGET(node.attribute("ItemCat").as_int(0), node.attribute("ItemIndex").as_int(0));
		Data.iItemLevel = node.attribute("ItemLevel").as_int(0);
		Data.iSkill = node.attribute("Skill").as_int(0);
		Data.iSkillRate = node.attribute("SkillRate").as_int(0);
		Data.iLuck = node.attribute("Luck").as_int(0);
		Data.iLuckRate = node.attribute("LuckRate").as_int(0);
		Data.iSlotCreateType = node.attribute("SlotCreateType").as_int(0);

		for (int i = 0; i < 5; i++)
		{
			sprintf(szName, "SlotRate%d", i + 1);
			Data.iSlotRate[i] = node.attribute(szName).as_int(0);
		}

		this->m_vtResult.push_back(Data);
	}

	for (pugi::xml_node node = main.child("CombinationFail").child("Combination"); node; node = node.next_sibling())
	{
		SOCKET_UPGRADE_FAIL Data;

		Data.iID = node.attribute("ID").as_int(-1);
		Data.iFailType = node.attribute("FailType").as_int(0);
		Data.iItemCode = ITEMGET(node.attribute("ItemCat").as_int(0), node.attribute("ItemIndex").as_int(0));
		this->m_vtFail.push_back(Data);
	}
}

// dump Items\Sockets\SeedSphere_Upgrade.xml (68-byte records at CSocketItemMix +595216)
void CSocketItemMix::LoadSeedSphereUpgrade(LPSTR szFile)
{
	this->m_vtSeedSphereUpgrade.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[SeedSphere] SeedSphereUpgrade Script file Load failed. (%s) (%s)", szFile, res.description());	// dump 140490B00
		return;
	}

	for (pugi::xml_node node = file.child("SeedSphereUpgrade").child("Upgrade"); node; node = node.next_sibling())
	{
		SEED_SPHERE_UPGRADE Data;
		int iSubCat = node.attribute("SubItemCat").as_int(0);

		Data.iID = node.attribute("ID").as_int(0);

		// dump 140490B00: every key is read first; an ID above 199 (unsigned) ends the load with the MsgBox and the count read so far
		if ((unsigned int)Data.iID > 199)
		{
			g_Log.MsgBox("[ERROR] MAX UpgradeSeedSphere_MainMeterial Info Data Overflow! [%d]", this->m_vtSeedSphereUpgrade.size());
			break;
		}

		Data.iMainItem = ITEMGET(node.attribute("MainItemCat").as_int(0), node.attribute("MainItemIndex").as_int(0));
		Data.iSubItemStart = ITEMGET(iSubCat, node.attribute("SubItemIndexStart").as_int(0));
		Data.iSubItemEnd = ITEMGET(iSubCat, node.attribute("SubItemIndexEnd").as_int(0));
		Data.iMaterialItem = ITEMGET(node.attribute("MaterialItemCat").as_int(0), node.attribute("MaterialItemIndex").as_int(0));
		Data.iMaterialCount = node.attribute("MaterialItemCount").as_int(0);
		Data.iSuccessRate = node.attribute("SuccessRate").as_int(0);
		Data.iReqMoney = node.attribute("ReqMoney").as_int(0);
		Data.iResultItem = ITEMGET(node.attribute("ResultItemCat").as_int(0), node.attribute("ResultItemIndex").as_int(0));
		this->m_vtSeedSphereUpgrade.push_back(Data);
	}
}

// dump GameProtocol::CGReqUpgradeSocketItem 14061BCC0 .. CGReqDeleteSocket 14061C530: with the seed NPC interface open (use 1, type 7)
// every request marks the inventory for the game close and runs its mix; the seed sphere set and the socket delete always answer
// 78:01 with the result, the others only when it is not 1 (the created item answers a success)
void CSocketItemMix::CGReqSocketItemMix(BYTE * aRecv, int aIndex)	// dump 14061BCC0 / 14061BE60 / 14061BFC0 / 14061C120 / 14061C290 / 14061C3E0 / 14061C530 (78:01..07)
{
	if (gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	static const char * s_szHandler[8] =
	{
		NULL, "GameProtocol::CGReqUpgradeSocketItem", "GameProtocol::CGReqExtractSeedInven", "GameProtocol::CGReqSetSeedSphereInven",
		"GameProtocol::CGReqRemoveSeedSphereInven", "GameProtocol::CGReqCompositeSeedSphereInven", "GameProtocol::CGReqUpgradeSeedSphereInven",
		"GameProtocol::CGReqDeleteSocket",
	};

	BYTE btSubCode = aRecv[3];

	if (btSubCode < 0x01 || btSubCode > 0x07)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use != 1 || lpObj->m_IfState.type != 7)
	{
		g_Log.AddC(TColor::Red, "[ANTI-HACK] (%d)[%s][%s][%s] Try to use %s without Using NPC", aIndex, lpObj->AccountID, lpObj->Name,
			lpObj->m_PlayerData->Ip_addr, s_szHandler[btSubCode]);
		AntiHackLog->Output("[ANTI-HACK] (%d)[%s][%s][%s] Try to use %s without Using NPC", aIndex, lpObj->AccountID, lpObj->Name,
			lpObj->m_PlayerData->Ip_addr, s_szHandler[btSubCode]);
		AntiHackEvent(lpObj, "NPC_BYPASS", "function=%s", s_szHandler[btSubCode]);
		return;
	}

	lpObj->bIsChaosMixCompleted = true;	// dump 14061BCC0..14061C530: before every socket mix (inventory kept at game close)

	// the mixes take and release ChaosLock themselves; only the socket item upgrade looks at it first. The others would release a
	// lock taken by a chaos box mix still waiting for its item (original defect, guarded: refused while it is held)
	if (btSubCode != 0x01 && lpObj->ChaosLock == TRUE)
	{
		this->GCSendResult(aIndex, SOCKET_MIX_LOCKED);
		return;
	}

	int iResult = SOCKET_MIX_INVALID;
	bool bAlwaysSend = false;

	switch (btSubCode)
	{
		case 0x01:
			iResult = this->SocketItemUpgrade(lpObj, (PMSG_REQ_SOCKET_ITEM_UPGRADE *)aRecv);
			break;
		case 0x02:
			iResult = this->SeedExtract(lpObj, (PMSG_REQ_SEED_EXTRACT *)aRecv);
			break;
		case 0x03:
			iResult = this->SeedSphereSet(lpObj, (PMSG_REQ_SEED_SPHERE_SET *)aRecv);
			bAlwaysSend = true;
			break;
		case 0x04:
			iResult = this->SeedSphereRemove(lpObj, (PMSG_REQ_SEED_SPHERE_REMOVE *)aRecv);
			break;
		case 0x05:
			iResult = this->SeedSphereComposite(lpObj, (PMSG_REQ_SEED_SPHERE_COMPOSITE *)aRecv);
			break;
		case 0x06:
			iResult = this->SeedSphereUpgrade(lpObj, (PMSG_REQ_SEED_SPHERE_UPGRADE *)aRecv);
			break;
		case 0x07:
			iResult = this->SocketDelete(lpObj, (PMSG_REQ_SOCKET_DELETE *)aRecv);
			bAlwaysSend = true;
			break;
	}

	if (bAlwaysSend == true || iResult != SOCKET_MIX_SUCCESS)
	{
		this->GCSendResult(aIndex, iResult);
	}
}

// dump 14061BE20
void CSocketItemMix::GCSendResult(int aIndex, int iResult)
{
	PMSG_SOCKET_MIX_RESULT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, C2S_SOCKET_ITEM, 0x01, sizeof(pMsg));
	pMsg.btResult = iResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// the item of a mix position (0xFF none). The dump takes any position up to 203, the worn items too; the mixed items come from the
// main inventory here (a worn item would be deleted or changed with its stats applied, guarded)
CItem * CSocketItemMix::GetItem(LPOBJ lpObj, BYTE btPos)
{
	if (btPos < INVETORY_WEAR_SIZE || btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE)
	{
		return NULL;
	}

	return &lpObj->pInventory[btPos];
}

// the material lists are read in the order of the dump loops, index then list; a position listed again is read once here (the dump
// reads it every time: one stack paid two counts, original defect guarded)
bool CSocketItemMix::IsFirstListing(BYTE ** lpLists, int iListCount, int iList, int iIndex)
{
	BYTE btPos = lpLists[iList][iIndex];

	for (int i = 0; i <= iIndex; i++)
	{
		for (int l = 0; l < iListCount; l++)
		{
			if (i == iIndex && l >= iList)
			{
				break;
			}

			if (lpLists[l][i] == btPos)
			{
				return false;
			}
		}
	}

	return true;
}

// the jewels count by the durability of their stacks over every listed position up to 203 (0xFF none), whatever list holds them
int CSocketItemMix::CountListItem(LPOBJ lpObj, BYTE ** lpLists, int iListCount, int iItemCode)
{
	int iCount = 0;

	for (int i = 0; i < SOCKET_MIX_POS_LIST; i++)
	{
		for (int l = 0; l < iListCount; l++)
		{
			BYTE btPos = lpLists[l][i];

			if (btPos >= MAIN_INVENTORY_SIZE || this->IsFirstListing(lpLists, iListCount, l, i) == false)
			{
				continue;
			}

			CItem * lpItem = &lpObj->pInventory[btPos];

			if (lpItem->IsItem() == TRUE && lpItem->m_Type == iItemCode)
			{
				iCount = (int)((float)iCount + lpItem->m_Durability);
			}
		}
	}

	return iCount;
}

// the jewel of one of two positions (the dump takes it from the first one holding it)
int CSocketItemMix::CountPairItem(LPOBJ lpObj, BYTE btPos1, BYTE btPos2, int iItemCode)
{
	if (lpObj->pInventory[btPos1].m_Type == iItemCode)
	{
		return (int)lpObj->pInventory[btPos1].m_Durability;
	}

	if (lpObj->pInventory[btPos2].m_Type == iItemCode)
	{
		return (int)lpObj->pInventory[btPos2].m_Durability;
	}

	return 0;
}

// every listed position up to 203 loses the amount of its list, an item with no more than that is deleted, with the Delete / Minus
// Durability logs of the mix. The dump takes it from whatever item lies there; only the jewels of the recipe are touched here (guard)
void CSocketItemMix::ConsumeLists(LPOBJ lpObj, BYTE ** lpLists, int iListCount, const float * lpAmount, const int * lpRecipe, int iRecipeCount,
	const char * szDeleteLog, const char * szMinusLog)
{
	for (int i = 0; i < SOCKET_MIX_POS_LIST; i++)
	{
		for (int l = 0; l < iListCount; l++)
		{
			BYTE btPos = lpLists[l][i];

			if (btPos >= MAIN_INVENTORY_SIZE || this->IsFirstListing(lpLists, iListCount, l, i) == false ||
				lpObj->pInventory[btPos].IsItem() == FALSE)
			{
				continue;
			}

			bool bRecipe = false;

			for (int n = 0; n < iRecipeCount; n++)
			{
				if (lpObj->pInventory[btPos].m_Type == lpRecipe[n])
				{
					bRecipe = true;
				}
			}

			if (bRecipe == true)
			{
				this->ConsumePos(lpObj, btPos, lpAmount[l], szDeleteLog, szMinusLog);
			}
		}
	}
}

void CSocketItemMix::ConsumePos(LPOBJ lpObj, BYTE btPos, float fAmount, const char * szDeleteLog, const char * szMinusLog)
{
	CItem * lpItem = &lpObj->pInventory[btPos];

	if (fAmount >= lpItem->m_Durability)
	{
		this->DeleteItem(lpObj, btPos, szDeleteLog);
		return;
	}

	g_Log.Add((char *)szMinusLog, lpObj->AccountID, lpObj->Name, lpItem->GetName(), btPos, lpItem->m_Number);
	lpItem->m_Durability -= fAmount;
	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btPos);
}

// SeedSphereRemove (dump 1404935BB..1404936EF): the count of a list taken over its positions in order, whole stacks deleted with no log.
// The dump sets the count only when the first position holds the jewel of the list and takes it from any item (a first position of
// another item paid nothing, any item lost durability: original defects guarded, only the jewel of the list is taken)
void CSocketItemMix::ConsumeListCount(LPOBJ lpObj, BYTE * lpList, int iItemCode, int iCount)
{
	for (int i = 0; i < SOCKET_MIX_POS_LIST && iCount > 0; i++)
	{
		BYTE btPos = lpList[i];

		if (btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE || lpObj->pInventory[btPos].m_Type != iItemCode)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[btPos];

		if ((float)iCount >= lpItem->m_Durability)
		{
			iCount = (int)((float)iCount - lpItem->m_Durability);
			this->DeleteItem(lpObj, btPos, NULL);
		}
		else
		{
			lpItem->m_Durability -= iCount;
			iCount = 0;
			GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btPos);
		}
	}
}

// the log of the mix (account, name, item name, position, serial), the item set empty, cleared and its delete sent
void CSocketItemMix::DeleteItem(LPOBJ lpObj, BYTE btPos, const char * szLog)
{
	if (szLog != NULL)
	{
		g_Log.Add((char *)szLog, lpObj->AccountID, lpObj->Name, lpObj->pInventory[btPos].GetName(), btPos, lpObj->pInventory[btPos].m_Number);
	}

	gObjInventoryItemSet(lpObj->m_Index, btPos, -1);
	lpObj->pInventory[btPos].Clear();
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, btPos, 1);
}

// dump 140490E70: the items of the mix positions (0xFF none) before the mix. The dump reads 5 positions, the 3 given, 0xFF and a stack
// byte never written (original defect, 3 read here)
void CSocketItemMix::LogMixItem(LPOBJ lpObj, const char * szType, BYTE btPos1, BYTE btPos2, BYTE btPos3)
{
	BYTE btPos[3] = { btPos1, btPos2, btPos3 };

	for (int i = 0; i < 3; i++)
	{
		if (btPos[i] >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos[i]].IsItem() == FALSE)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[btPos[i]];
		BYTE btExOption[MAX_EXOPTION_SIZE] = { 0 };

		ItemIsBufExOption(btExOption, lpItem);
		g_Log.Add("[%s] [%s][%s] SocketItemMix [%d,%s,%d,%d,%d,%d]serial:[%I64d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d] Set:[%d] 380:[%d] HO:[%d,%d] Socket[%d,%d,%d,%d,%d]",
			szType, lpObj->AccountID, lpObj->Name, btPos[i], lpItem->GetName(), lpItem->m_Level, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3,
			lpItem->m_Number, (int)lpItem->m_Durability, btExOption[0], btExOption[1], btExOption[2], btExOption[3], btExOption[4], btExOption[5],
			btExOption[6], btExOption[7], btExOption[8], btExOption[9], btExOption[10], lpItem->m_SetOption, lpItem->m_ItemOptionEx >> 7,
			g_kJewelOfHarmonySystem.GetItemStrengthenOption(lpItem), g_kJewelOfHarmonySystem.GetItemOptionLevel(lpItem),
			g_SocketOptionSystem.GetSocketSlot(lpItem, 0), g_SocketOptionSystem.GetSocketSlot(lpItem, 1), g_SocketOptionSystem.GetSocketSlot(lpItem, 2),
			g_SocketOptionSystem.GetSocketSlot(lpItem, 3), g_SocketOptionSystem.GetSocketSlot(lpItem, 4));
	}
}

// the zen of a mix with the chaos tax of the castle (14032D790), paid with the tribute (14032D860); 0 when it is short
int CSocketItemMix::GetMixMoney(LPOBJ lpObj, int iMoney, int * lpTax)
{
	int iTax = iMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iTax < 0)
	{
		iTax = 0;
	}

	*lpTax = iTax;
	return iMoney + iTax;
}

void CSocketItemMix::PayMoney(LPOBJ lpObj, int iCost, int iTax)
{
	lpObj->m_PlayerData->Money -= iCost;
	g_CastleSiegeSync.AddTributeMoney(iTax);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
}

// dump 1404921F4 / 140495002 / 140492E59 / 140493800 / 1404959CD: every socket mix creates its item with ItemCreateEx to destination 216
// (SOCKET_INVEN_MIX), whose answer (ItemSerialCreateRecv 1403BCA56) inserts it (Gremory Case with the inventory full), answers 78:01
// with the place and releases ChaosLock; the mix answers nothing more on success. The socket item upgrade sends durability 0 (the
// item create takes the durability of the kind) and no loot owner; the seed / seed sphere mixes durability 1, the user as loot owner
// and the main attribute 0 of the item create init (14009AB90)
void CSocketItemMix::CreateItem(LPOBJ lpObj, int iItemCode, BYTE btLevel, BYTE btDur, int iLootIndex, BYTE btSkill, BYTE btLuck, BYTE btNewOption, BYTE btSetOption, BYTE * lpSocket, BYTE btBonusSocket)
{
	ItemSerialCreateSend(lpObj->m_Index, ITEMCREATE_SOCKET_INVEN_MIX, 0, 0, iItemCode, btLevel, btDur, btSkill, btLuck, 0, iLootIndex,
		btNewOption, btSetOption, 0, lpSocket, btBonusSocket);
}

// dump CSocketItemMix::Making400LVSocketItemInventory 140491260: the first CombinationMaterials row of the item type, its
// CombinationRequirements (up to 4, each counted over the 4 lists, list k paid with the count of requirement k at every listed
// position), the zen with the chaos tax and the rate of its CombinationResult; a failure deletes the item unless CombinationFail
// FailType keeps it. ItemMinLevel / ItemMaxLevel, ReqOption and MinSocketCount are loaded but not checked by the dump (ReqSkill -1 draws
// the skill of the result)
int CSocketItemMix::SocketItemUpgrade(LPOBJ lpObj, PMSG_REQ_SOCKET_ITEM_UPGRADE * lpMsg)
{
	g_Log.Add("[SocketItemUpgrade] [%s][%s] Start Upgrade SocketItem!", lpObj->AccountID, lpObj->Name);

	if (lpObj->CloseType != -1)
	{
		g_Log.Add("[SocketItemUpgrade][Fail][%s][%s] Can not CloseType %d", lpObj->AccountID, lpObj->Name, lpObj->CloseType);
		return SOCKET_MIX_FAIL;
	}

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[SocketItemUpgrade][Fail][%s][%s] Can not MapSvrMoveReq", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_FAIL;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[SocketItemUpgrade][Fail][%s][%s] State is OBJST_DELCMD", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_FAIL;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[SocketItemUpgrade][Fail][%s][%s] Can not MapSvrMoveQuit", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_FAIL;
	}

	if (lpObj->ChaosLock == TRUE)
	{
		g_Log.Add("[SocketItemUpgrade] [%s][%s] Inventory MixLock ON! - Cannot SocketItemUpgrade.", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_LOCKED;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[SocketItemUpgrade] [%s][%s] is Already Opening PShop, SocketItemUpgrade Failed", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_PSHOP_OPEN;
	}

	lpObj->ChaosLock = TRUE;

	if (lpMsg->btItemPos >= MAIN_INVENTORY_SIZE)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[SocketItemUpgrade] [%s][%s] Invalid Pos Mix Source Item!", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_INVALID;
	}

	CItem * lpItem = this->GetItem(lpObj, lpMsg->btItemPos);
	SOCKET_UPGRADE_MATERIAL * lpMaterial = NULL;
	SOCKET_UPGRADE_RESULT * lpResult = NULL;
	SOCKET_UPGRADE_FAIL * lpFail = NULL;

	if (lpItem != NULL)
	{
		for (std::vector<SOCKET_UPGRADE_MATERIAL>::iterator it = this->m_vtMaterial.begin(); it != this->m_vtMaterial.end(); it++)
		{
			if (it->iItemCode == lpItem->m_Type)
			{
				lpMaterial = &(*it);
				break;
			}
		}
	}

	if (lpMaterial != NULL)
	{
		for (std::vector<SOCKET_UPGRADE_RESULT>::iterator it = this->m_vtResult.begin(); it != this->m_vtResult.end(); it++)
		{
			if (it->iID == lpMaterial->iID)	lpResult = &(*it);
		}

		for (std::vector<SOCKET_UPGRADE_FAIL>::iterator it = this->m_vtFail.begin(); it != this->m_vtFail.end(); it++)
		{
			if (it->iID == lpMaterial->iID)	lpFail = &(*it);
		}
	}

	if (lpMaterial == NULL || lpMaterial->iID == -1 || lpResult == NULL)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[SocketItemUpgrade] [%s][%s] Mix Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_INVALID;
	}

	SOCKET_UPGRADE_REQUIREMENT * lpReq[MAX_SOCKET_UPGRADE_REQ] = { NULL };
	int iReqCount = 0;

	for (std::vector<SOCKET_UPGRADE_REQUIREMENT>::iterator it = this->m_vtRequirement.begin(); it != this->m_vtRequirement.end(); it++)
	{
		if (lpMaterial->iID >= it->iStartID && lpMaterial->iID <= it->iEndID && iReqCount < MAX_SOCKET_UPGRADE_REQ)
		{
			lpReq[iReqCount++] = &(*it);
		}
	}

	BYTE * lpLists[MAX_SOCKET_UPGRADE_REQ] = { lpMsg->btReqPos[0], lpMsg->btReqPos[1], lpMsg->btReqPos[2], lpMsg->btReqPos[3] };
	float fAmount[MAX_SOCKET_UPGRADE_REQ] = { 0.0f };
	int iRecipe[MAX_SOCKET_UPGRADE_REQ] = { -1, -1, -1, -1 };
	bool bMatch = true;

	// dump 14049182F..140491968: no seed sphere in the 5 slots unless AllowNonEmptySocket
	if (lpMaterial->iAllowNonEmptySocket == 0)
	{
		for (int i = 0; i < 5; i++)
		{
			if (g_SocketOptionSystem.GetSocketSlot(lpItem, i) < SOCKET_SLOT_EMPTY)
			{
				bMatch = false;
			}
		}
	}

	for (int k = 0; k < iReqCount; k++)
	{
		fAmount[k] = (float)lpReq[k]->iItemCount;
		iRecipe[k] = lpReq[k]->iItemCode;

		if (this->CountListItem(lpObj, lpLists, MAX_SOCKET_UPGRADE_REQ, lpReq[k]->iItemCode) < lpReq[k]->iItemCount)
		{
			bMatch = false;
		}
	}

	if (bMatch == false)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[SocketItemUpgrade] [%s][%s] Mix Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_INVALID;
	}

	int iTax = 0;

	lpObj->ChaosMoney = this->GetMixMoney(lpObj, lpMaterial->iReqMoney, &iTax);

	if (lpObj->ChaosMoney < 0)
	{
		lpObj->ChaosMoney = 0;
	}

	if (lpObj->m_PlayerData->Money < lpObj->ChaosMoney)
	{
		g_Log.Add("[SocketItemUpgrade] [%s][%s] Inven Mix Not Enough Money [%d] need zen [%d]", lpObj->AccountID, lpObj->Name,
			lpObj->m_PlayerData->Money, lpObj->ChaosMoney);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_NOT_ENOUGH_MONEY;
	}

	this->PayMoney(lpObj, lpObj->ChaosMoney, iTax);

	static const char * s_szDelete = "[SocketItemUpgrade] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d";
	static const char * s_szMinus = "[SocketItemUpgrade] [%s][%s] Minus Durability : %s, InventoryPos : %d, Serial : %I64d";

	if (rand() % 10000 >= lpResult->iSuccessRate)
	{
		if (lpFail == NULL || lpFail->iFailType == 0 || lpFail->iItemCode != lpItem->m_Type)
		{
			this->DeleteItem(lpObj, lpMsg->btItemPos, s_szDelete);
		}

		this->ConsumeLists(lpObj, lpLists, MAX_SOCKET_UPGRADE_REQ, fAmount, iRecipe, iReqCount, s_szDelete, s_szMinus);
		g_Log.Add("[SocketItemUpgrade] [%s][%s] Fail !!", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_FAIL;
	}

	BYTE btSkill = 0;
	BYTE btLuck = 0;

	// dump 140491C6D: Skill 1 always gives the skill, a ReqSkill of -1 of the material draws it by SkillRate, otherwise the skill
	// of the source item stays (the shipped Skill="0" keeps it; the XML comment describes 0 / 1 / 2 differently)
	if (lpResult->iSkill == 1)
	{
		btSkill = 1;
	}
	else if (lpMaterial->iReqSkill == -1)
	{
		btSkill = (rand() % 10000) < lpResult->iSkillRate;
	}
	else
	{
		btSkill = lpItem->m_Option1;
	}

	// dump 140491CE3: Luck 1 always, -1 drawn by LuckRate, otherwise the luck of the source item
	if (lpResult->iLuck == 1)
	{
		btLuck = 1;
	}
	else if (lpResult->iLuck == -1)
	{
		btLuck = (rand() % 10000) < lpResult->iLuckRate;
	}
	else
	{
		btLuck = lpItem->m_Option2;
	}

	BYTE btSocket[5] = { SOCKET_SLOT_NONE, SOCKET_SLOT_NONE, SOCKET_SLOT_NONE, SOCKET_SLOT_NONE, SOCKET_SLOT_NONE };
	BYTE btNewOption = 0;
	BYTE btSetOption = 0;
	BYTE btBonusSocket = 0xFF;

	if (lpResult->iSlotCreateType == 0)
	{
		memcpy(btSocket, lpItem->m_SocketOption, sizeof(btSocket));
		btNewOption = lpItem->m_NewOption;
		btSetOption = lpItem->m_SetOption;
		btBonusSocket = lpItem->m_BonusSocketOption;
	}
	else if (lpResult->iSlotCreateType == 1)	// dump 140491BCA: any other type gives no socket
	{
		int iRate = rand() % 10000;
		int iSum = 0;

		for (int i = 0; i < 5; i++)
		{
			iSum += lpResult->iSlotRate[i];

			if (iRate < iSum)
			{
				memset(btSocket, SOCKET_SLOT_EMPTY, i + 1);
				break;
			}
		}
	}

	this->DeleteItem(lpObj, lpMsg->btItemPos, s_szDelete);
	this->ConsumeLists(lpObj, lpLists, MAX_SOCKET_UPGRADE_REQ, fAmount, iRecipe, iReqCount, s_szDelete, s_szMinus);
	this->CreateItem(lpObj, lpResult->iItemCode, lpResult->iItemLevel, 0, -1, btSkill, btLuck, btNewOption, btSetOption, btSocket, btBonusSocket);
	gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;
	g_Log.Add("[SocketItemUpgrade] [%s][%s] Success !!", lpObj->AccountID, lpObj->Name);
	return SOCKET_MIX_SUCCESS;
}

// S22 IGC.GameServer_R_dump.exe sub_1404943A0 (SeedExtractMix): an ancient item (msg +4, not a lucky item) and an excellent item (msg +5) of
// level 4+ with a jewel of chaos, harmony and creation counted over the three lists, the zen with the chaos tax; every listed jewel
// position gives one. Without seed data both items lose 0..2 levels and the jewels are paid
int CSocketItemMix::SeedExtract(LPOBJ lpObj, PMSG_REQ_SEED_EXTRACT * lpMsg)
{
	lpObj->ChaosLock = TRUE;
	g_Log.Add("[SeedExtract][%s][%s]SeedExtract Start", lpObj->AccountID, lpObj->Name);

	if (lpMsg->btSetItemPos >= MAIN_INVENTORY_SIZE || lpMsg->btExcItemPos >= MAIN_INVENTORY_SIZE)
	{
		g_Log.Add("[SeedExtract][%s][%s] Invalid Item Position)", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	CItem * lpSetItem = this->GetItem(lpObj, lpMsg->btSetItemPos);
	CItem * lpExcItem = this->GetItem(lpObj, lpMsg->btExcItemPos);

	// one item at both positions would pay the mix alone (the dump deletes the position twice: guarded)
	if (lpSetItem == NULL || lpExcItem == NULL || lpMsg->btSetItemPos == lpMsg->btExcItemPos)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	BYTE * lpLists[3] = { lpMsg->btChaosPos, lpMsg->btHarmonyPos, lpMsg->btCreationPos };
	bool bExcItem = lpExcItem->IsExtItem() == TRUE && lpExcItem->m_Level >= 4;	// dump 14049448D
	bool bLucky = g_LuckyItemManager.IsLuckyItemEquipment(lpSetItem->m_Type) != FALSE;	// 1404944C2
	bool bSetItem = lpSetItem->IsSetItem() == TRUE && lpSetItem->m_Level >= 4;	// 1404944CE

	if (bLucky == true || bExcItem == false || bSetItem == false || this->CountListItem(lpObj, lpLists, 3, ITEMGET(14,42)) < 1 ||
		this->CountListItem(lpObj, lpLists, 3, ITEMGET(12,15)) < 1 || this->CountListItem(lpObj, lpLists, 3, ITEMGET(14,22)) < 1)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	int iTax = 0;
	int iCost = this->GetMixMoney(lpObj, g_SocketOptionSystem.m_RequireMoneyForSeedExtract, &iTax);

	if (lpObj->m_PlayerData->Money < iCost)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_NOT_ENOUGH_MONEY;
	}

	this->LogMixItem(lpObj, "SeedExtract", lpMsg->btSetItemPos, lpMsg->btExcItemPos, 0xFF);
	this->PayMoney(lpObj, iCost, iTax);

	static const char * s_szDelete = "[SeedExtract] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d";
	static const char * s_szMinus = "[SeedExtract] [%s][%s] Minus Durability : %s, InventoryPos : %d, Serial : %I64d";
	static const float s_fAmount[3] = { 1.0f, 1.0f, 1.0f };
	static const int s_iRecipe[3] = { ITEMGET(12,15), ITEMGET(14,42), ITEMGET(14,22) };

	CSeedItem * lpSeedData = g_SocketOptionSystem.GetSeedData(g_SocketOptionSystem.GetExtractSeed());

	if (lpSeedData == NULL)
	{
		// the dump lowers the levels and sends neither item
		lpSetItem->m_Level -= rand() % 3;
		lpExcItem->m_Level -= rand() % 3;
		this->ConsumeLists(lpObj, lpLists, 3, s_fAmount, s_iRecipe, 3, s_szDelete, s_szMinus);
		g_Log.Add("[SeedExtract][%s][%s] Seed Extract Failed - SeedData is NULL", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_FAIL;
	}

	this->DeleteItem(lpObj, lpMsg->btSetItemPos, s_szDelete);
	this->DeleteItem(lpObj, lpMsg->btExcItemPos, s_szDelete);
	this->ConsumeLists(lpObj, lpLists, 3, s_fAmount, s_iRecipe, 3, s_szDelete, s_szMinus);
	this->CreateItem(lpObj, lpSeedData->m_ItemCode, lpSeedData->m_ItemLevel, 1, lpObj->m_Index, 0, 0, 0, 0, NULL, 0);
	lpObj->ChaosLock = FALSE;
	g_Log.Add("[SeedExtract][%s][%s] Seed Extract Success - SeedInfo ( Index : %d, Type : %d, Level : %d, ItemCode : %d )", lpObj->AccountID, lpObj->Name,
		lpSeedData->m_SeedIndex, lpSeedData->m_SeedType, lpSeedData->m_ItemLevel, lpSeedData->m_ItemCode);
	return SOCKET_MIX_SUCCESS;
}

// S22 IGC.GameServer_R_dump.exe sub_140493A20: a seed sphere into a socket slot of the item (any slot whose value is not 0; SetSocketSlot
// refuses one not empty after the zen is paid, result 1 with the materials kept), with a jewel of chaos and creation counted over the two
// lists and the zen with the chaos tax; every listed jewel position gives one
int CSocketItemMix::SeedSphereSet(LPOBJ lpObj, PMSG_REQ_SEED_SPHERE_SET * lpMsg)
{
	g_Log.Add("[SetSeedSphere] [%s][%s] Start Upgrade SocketItem!", lpObj->AccountID, lpObj->Name);	// dump 140493A95

	if (lpMsg->btSlot >= 5)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	if (lpMsg->btItemPos >= MAIN_INVENTORY_SIZE || lpMsg->btSeedSpherePos >= MAIN_INVENTORY_SIZE)
	{
		g_Log.Add("[SetSeedSphere][%s][%s] MixSetSeedSphereInventory Invalid Item Position", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	lpObj->ChaosLock = TRUE;

	CItem * lpItem = this->GetItem(lpObj, lpMsg->btItemPos);
	CItem * lpSeedSphere = this->GetItem(lpObj, lpMsg->btSeedSpherePos);
	bool bItem = lpItem != NULL && g_SocketOptionSystem.IsEnableSocketItem(lpItem) == true && g_SocketOptionSystem.GetSocketSlot(lpItem, lpMsg->btSlot) != 0;
	bool bSeedSphere = lpSeedSphere != NULL && g_SocketOptionSystem.IsSeedSphereItem(lpSeedSphere->m_Type) == true;
	BYTE * lpLists[2] = { lpMsg->btChaosPos, lpMsg->btCreationPos };
	WORD wSeedSphereIndex = (bSeedSphere == true) ? g_SocketOptionSystem.GetSeedSphereIndexForItemCode(lpSeedSphere->m_Type, lpSeedSphere->m_Level) : SEED_SPHERE_INDEX_NONE;

	if (bItem == false || bSeedSphere == false || this->CountListItem(lpObj, lpLists, 2, ITEMGET(12,15)) < 1 ||
		this->CountListItem(lpObj, lpLists, 2, ITEMGET(14,22)) < 1 ||
		(wSeedSphereIndex != SEED_SPHERE_INDEX_NONE && g_SocketOptionSystem.CheckItemForSameSeedType(lpItem, wSeedSphereIndex) == false))
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	int iTax = 0;
	int iCost = this->GetMixMoney(lpObj, g_SocketOptionSystem.m_RequireMoneyForSeedSphereSet, &iTax);

	if (lpObj->m_PlayerData->Money < iCost)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_NOT_ENOUGH_MONEY;
	}

	this->LogMixItem(lpObj, "SetSeedSphere", lpMsg->btItemPos, lpMsg->btSeedSpherePos, 0xFF);

	if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE)	// dump 140493F22
	{
		g_Log.Add("[SetSeedSphere][%s][%s] Set Seed Inven Mix Failed - SeedSphere is NULL", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_WRONG_ITEM_TYPE;
	}

	if (g_SocketOptionSystem.CheckSetSeedSphereItemType(lpItem, wSeedSphereIndex) == false)	// dump 140493F65
	{
		g_Log.Add("[SetSeedSphere][%s][%s] Set Seed Inven Mix Failed - Wrong Item Type for Set Socket", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_WRONG_ITEM_TYPE;
	}

	this->PayMoney(lpObj, iCost, iTax);

	if (g_SocketOptionSystem.SetSocketSlot(lpItem, wSeedSphereIndex, lpMsg->btSlot) == true)	// dump 140493FAE
	{
		static const char * s_szDelete = "[SetSeedSphere] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d";
		static const char * s_szMinus = "[SetSeedSphere] [%s][%s] Minus Durability ItemName : %s, InventoryPos : %d, Serial : %I64d";
		static const float s_fAmount[2] = { 1.0f, 1.0f };
		static const int s_iRecipe[2] = { ITEMGET(12,15), ITEMGET(14,22) };

		g_Log.Add("[SetSeedSphere] [%s][%s] SocketItemName : %s, SocketSlotIndex : %d, Serial : %I64d", lpObj->AccountID, lpObj->Name,
			lpItem->GetName(), lpMsg->btSlot, lpItem->m_Number);	// dump 140493FFA

		g_ItemRestriction.InheritRestriction(lpObj, lpSeedSphere, lpItem);	// dump 140493A20: restricted seed sphere -> restricted item
		this->DeleteItem(lpObj, lpMsg->btSeedSpherePos, s_szDelete);
		this->ConsumeLists(lpObj, lpLists, 2, s_fAmount, s_iRecipe, 2, s_szDelete, s_szMinus);
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, lpMsg->btItemPos);
		g_Log.Add("[SetSeedSphere] [%s][%s] Success!!", lpObj->AccountID, lpObj->Name);	// dump 140494315
	}
	else
	{
		g_Log.Add("[SetSeedSphere] [%s][%s] Fail!!", lpObj->AccountID, lpObj->Name);
	}

	lpObj->ChaosLock = FALSE;
	return SOCKET_MIX_SUCCESS;
}

// dump 1404931A0: the seed sphere of a slot comes back (RemoveSeedSphere success rate) for a Jewel of Guardian, 5 of harmony and 5 of
// chaos, each counted in its own list, and the zen with the chaos tax (paid before the slot is read: an empty slot fails with it)
int CSocketItemMix::SeedSphereRemove(LPOBJ lpObj, PMSG_REQ_SEED_SPHERE_REMOVE * lpMsg)
{
	lpObj->ChaosLock = TRUE;

	if (lpMsg->btSlot >= 5)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	if (lpMsg->btItemPos >= MAIN_INVENTORY_SIZE)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[RemoveSeedSphere][%s][%s] MixRemoveSeedSphereInventory Invalid Item Position", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_INVALID;
	}

	CItem * lpItem = this->GetItem(lpObj, lpMsg->btItemPos);

	if (lpItem != NULL && g_ItemRestriction.IsBlocked(lpObj, lpItem, g_ItemRestriction.m_bAllowSocketMix) == true)	// dump 1404932CC, text 846
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[RemoveSeedSphere][%s][%s] MixRemoveSeedSphereInventory Item Restricted", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_INVALID;
	}

	BYTE * lpGuardian[1] = { lpMsg->btGuardianPos };
	BYTE * lpHarmony[1] = { lpMsg->btHarmonyPos };
	BYTE * lpChaos[1] = { lpMsg->btChaosPos };

	if (lpItem == NULL || g_SocketOptionSystem.IsEnableSocketItem(lpItem) == false || this->CountListItem(lpObj, lpGuardian, 1, ITEMGET(14,31)) < 1 ||
		this->CountListItem(lpObj, lpHarmony, 1, ITEMGET(14,42)) < 5 || this->CountListItem(lpObj, lpChaos, 1, ITEMGET(12,15)) < 5)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	int iTax = 0;
	int iCost = this->GetMixMoney(lpObj, g_SocketOptionSystem.m_RequireMoneyForSeedSphereRemove, &iTax);

	if (lpObj->m_PlayerData->Money < iCost)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_NOT_ENOUGH_MONEY;
	}

	this->PayMoney(lpObj, iCost, iTax);

	WORD wSeedSphereIndex = g_SocketOptionSystem.GetSeedSphereIndex(lpItem, lpMsg->btSlot);
	CSeedSphereItem SeedSphere;

	if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE || g_SocketOptionSystem.MakeSeedSphere(&SeedSphere, wSeedSphereIndex % 50, wSeedSphereIndex / 50 + 1) == false ||
		SeedSphere.GetItemCode() == 0)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_FAIL;
	}

	this->LogMixItem(lpObj, "SeedSphereRemoveInventory", lpMsg->btItemPos, 0xFF, 0xFF);
	this->ConsumeListCount(lpObj, lpMsg->btGuardianPos, ITEMGET(14,31), 1);
	this->ConsumeListCount(lpObj, lpMsg->btHarmonyPos, ITEMGET(14,42), 5);
	this->ConsumeListCount(lpObj, lpMsg->btChaosPos, ITEMGET(12,15), 5);

	WORD wSlot[5];

	for (int i = 0; i < 5; i++)
	{
		wSlot[i] = g_SocketOptionSystem.GetSocketSlot(lpItem, i);
	}

	// dump 140361B90 on the global rate (dword_141A3F39C), so option 49 would pile up on it on every removal; a copy here
	int iRemoveRate = g_SocketOptionSystem.m_RemoveSeedSphereRate;

	if (g_MixSystem.RollMixSuccess(lpObj, iRemoveRate) == false)
	{
		g_Log.Add("[RemoveSeedSphere][%s][%s] SeedSphere Remove Fail (Inventory) - ItemInfo ( Name : %s, ItemCode : %d, Level : %d, SocketOption[%d,%d,%d,%d,%d], BonusOption : %d )",
			lpObj->AccountID, lpObj->Name, ItemAttribute[lpItem->m_Type].Name, lpItem->m_Type, lpItem->m_Level, wSlot[0], wSlot[1], wSlot[2], wSlot[3],
			wSlot[4], lpItem->m_BonusSocketOption);
		g_Log.Add("[RemoveSeedSphere][%s][%s] Fail !!", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_FAIL;
	}

	// the dump clears the slot (1404E7C00) and sends the item to nobody, the client refreshes it with the seed sphere answer
	g_SocketOptionSystem.ClearSocketSlot(lpItem, lpMsg->btSlot);
	this->CreateItem(lpObj, SeedSphere.GetItemCode(), SeedSphere.m_ItemLevel, 1, lpObj->m_Index, 0, 0, 0, 0, NULL, 0);
	g_Log.Add("[RemoveSeedSphere][%s][%s] SeedSphere Remove Success (Inventory) - ItemInfo ( Name : %s, ItemCode : %d, Level : %d, SocketOption[%d,%d,%d,%d,%d], BonusOption : %d ,Serial : %I64d, TargetSlot : %d)",
		lpObj->AccountID, lpObj->Name, ItemAttribute[lpItem->m_Type].Name, lpItem->m_Type, lpItem->m_Level, wSlot[0], wSlot[1], wSlot[2], wSlot[3],
		wSlot[4], lpItem->m_BonusSocketOption, lpItem->m_Number, lpMsg->btSlot);
	g_Log.Add("[RemoveSeedSphere][%s][%s] Success !!", lpObj->AccountID, lpObj->Name);
	lpObj->ChaosLock = FALSE;
	return SOCKET_MIX_SUCCESS;
}

// dump CMixSystem::SeedSphereCompositeMix 1404950E0: a seed (12,60..12,65) and the sphere (12,70) make a level 1 seed sphere with a jewel of
// chaos and creation in the two jewel positions (either order) and the zen with the chaos tax; without seed sphere data the materials
// are paid all the same
int CSocketItemMix::SeedSphereComposite(LPOBJ lpObj, PMSG_REQ_SEED_SPHERE_COMPOSITE * lpMsg)
{
	lpObj->ChaosLock = TRUE;
	g_Log.Add("[CompositeSeedSphere][%s][%s] Composite SeedSphere Start)", lpObj->AccountID, lpObj->Name);

	if (lpMsg->btSeedPos >= MAIN_INVENTORY_SIZE || lpMsg->btSpherePos >= MAIN_INVENTORY_SIZE || lpMsg->btChaosPos >= MAIN_INVENTORY_SIZE ||
		lpMsg->btCreationPos >= MAIN_INVENTORY_SIZE)
	{
		g_Log.Add("[CompositeSeedSphere][%s][%s] MixCompositeSeedSphereInventory Invalid Item Position)", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	CItem * lpSeed = this->GetItem(lpObj, lpMsg->btSeedPos);
	CItem * lpSphere = this->GetItem(lpObj, lpMsg->btSpherePos);

	if (lpSeed == NULL || lpSphere == NULL || this->GetItem(lpObj, lpMsg->btChaosPos) == NULL || this->GetItem(lpObj, lpMsg->btCreationPos) == NULL ||
		g_SocketOptionSystem.IsSeedItem(lpSeed->m_Type) == false || lpSeed->m_Type < ITEMGET(12,60) || lpSeed->m_Type > ITEMGET(12,65) ||
		g_SocketOptionSystem.IsSphereItem(lpSphere->m_Type) == false ||
		this->CountPairItem(lpObj, lpMsg->btChaosPos, lpMsg->btCreationPos, ITEMGET(12,15)) < 1 ||
		this->CountPairItem(lpObj, lpMsg->btChaosPos, lpMsg->btCreationPos, ITEMGET(14,22)) < 1)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	int iTax = 0;
	int iCost = this->GetMixMoney(lpObj, g_SocketOptionSystem.m_RequireMoneyForSeedSphereComposite, &iTax);

	if (lpObj->m_PlayerData->Money < iCost)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_NOT_ENOUGH_MONEY;
	}

	this->LogMixItem(lpObj, "SeedSphereComposite", lpMsg->btSeedPos, lpMsg->btSpherePos, 0xFF);
	this->PayMoney(lpObj, iCost, iTax);

	CSeedSphereItem SeedSphere;
	bool bMade = g_SocketOptionSystem.MakeSeedSphere(&SeedSphere, g_SocketOptionSystem.GetSeedIndex(lpSeed->m_Type, lpSeed->m_Level), 1) == true &&
		SeedSphere.GetItemCode() != 0;

	static const char * s_szDelete = "[CompositeSeedSphere] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d";
	static const char * s_szMinus = "[CompositeSeedSphere] [%s][%s] Minus Durability ItemName : %s, InventoryPos : %d, Serial : %I64d";

	this->DeleteItem(lpObj, lpMsg->btSeedPos, s_szDelete);
	this->DeleteItem(lpObj, lpMsg->btSpherePos, s_szDelete);
	this->ConsumePos(lpObj, lpMsg->btChaosPos, 1.0f, s_szDelete, s_szMinus);
	this->ConsumePos(lpObj, lpMsg->btCreationPos, 1.0f, s_szDelete, s_szMinus);

	if (bMade == false)
	{
		g_Log.Add("[%s][%s] SeedSphere Composite Mix Failed - SeedSphere Data is NULL", lpObj->AccountID, lpObj->Name);
		g_Log.Add("[CompositeSeedSphere] [%s][%s] Fail !!", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_FAIL;
	}

	this->CreateItem(lpObj, SeedSphere.GetItemCode(), SeedSphere.m_ItemLevel, 1, lpObj->m_Index, 0, 0, 0, 0, NULL, 0);
	g_Log.Add("[%s][%s] SeedSphere Composite Mix Success - SeedSphere Info ( Index : %d, Type : %d, Level : %d, ItemCode : %d )", lpObj->AccountID, lpObj->Name,
		SeedSphere.m_SeedSphereIndex, SeedSphere.m_SeedType, SeedSphere.m_SphereLevel, SeedSphere.GetItemCode());
	lpObj->ChaosLock = FALSE;
	g_Log.Add("[CompositeSeedSphere] [%s][%s] Success !!", lpObj->AccountID, lpObj->Name);
	return SOCKET_MIX_SUCCESS;
}

// dump 1404927E0: SeedSphere_Upgrade.xml, the last row of the main seed sphere, a sub seed sphere of its range and the material counted
// over the whole inventory (0..203) from the first stacks that reach the count; the stacks taken are deleted whole and the rest comes
// back as (12,401). The dump takes the material type of whatever item lies at the material position; the row material is required here
// (guard). A failure keeps the main seed sphere
int CSocketItemMix::SeedSphereUpgrade(LPOBJ lpObj, PMSG_REQ_SEED_SPHERE_UPGRADE * lpMsg)
{
	if (lpMsg->btMaterialPos >= MAIN_INVENTORY_SIZE || lpMsg->btSubPos >= MAIN_INVENTORY_SIZE || lpMsg->btMainPos >= MAIN_INVENTORY_SIZE)
	{
		g_Log.Add("[UpgradeSeedSphere][%s][%s] UpgradeSeedSphere Invalid Item Position", lpObj->AccountID, lpObj->Name);
		return SOCKET_MIX_INVALID;
	}

	lpObj->ChaosLock = TRUE;

	CItem * lpMain = this->GetItem(lpObj, lpMsg->btMainPos);
	CItem * lpSub = this->GetItem(lpObj, lpMsg->btSubPos);
	CItem * lpMaterial = this->GetItem(lpObj, lpMsg->btMaterialPos);
	SEED_SPHERE_UPGRADE * lpUpgrade = NULL;

	// one seed sphere as main and sub would pay the mix alone (guard)
	if (lpMain != NULL && lpMsg->btMainPos != lpMsg->btSubPos)
	{
		for (std::vector<SEED_SPHERE_UPGRADE>::iterator it = this->m_vtSeedSphereUpgrade.begin(); it != this->m_vtSeedSphereUpgrade.end(); it++)
		{
			if (it->iMainItem == lpMain->m_Type)
			{
				lpUpgrade = &(*it);
			}
		}
	}

	bool bSub = lpUpgrade != NULL && lpSub != NULL && lpSub->m_Type >= lpUpgrade->iSubItemStart && lpSub->m_Type <= lpUpgrade->iSubItemEnd;
	BYTE btMaterialPos[MAIN_INVENTORY_SIZE];
	int iMaterialPosCount = 0;
	int iMaterial = 0;

	if (lpUpgrade != NULL && lpMaterial != NULL && lpMaterial->m_Type == lpUpgrade->iMaterialItem)
	{
		for (int n = 0; n < MAIN_INVENTORY_SIZE; n++)
		{
			if (lpObj->pInventory[n].IsItem() == TRUE && lpObj->pInventory[n].m_Type == lpUpgrade->iMaterialItem)
			{
				iMaterial = (int)((float)iMaterial + lpObj->pInventory[n].m_Durability);
				btMaterialPos[iMaterialPosCount++] = n;

				if (iMaterial >= lpUpgrade->iMaterialCount)
				{
					break;
				}
			}
		}
	}

	if (bSub == false || iMaterial < lpUpgrade->iMaterialCount)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	int iTax = 0;
	int iCost = this->GetMixMoney(lpObj, lpUpgrade->iReqMoney, &iTax);

	if (lpObj->m_PlayerData->Money < iCost)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_NOT_ENOUGH_MONEY;
	}

	g_Log.Add("[UpgradeSeedSphere][%s][%s] UpgradeSeedSphere Start", lpObj->AccountID, lpObj->Name);
	this->LogMixItem(lpObj, "UpgradeSeedSphereInventory", lpMsg->btMainPos, lpMsg->btSubPos, lpMsg->btMaterialPos);
	this->PayMoney(lpObj, iCost, iTax);

	int iMainLevel = lpMain->m_Level;
	int iSubLevel = lpSub->m_Level;
	bool bSuccess = rand() % 10000 < lpUpgrade->iSuccessRate;

	// the dump logs the level of the sub seed sphere for both
	if (bSuccess == true)
	{
		g_Log.Add("[UpgradeSeedSphere] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d, Level :%d", lpObj->AccountID, lpObj->Name,
			lpMain->GetName(), lpMsg->btMainPos, lpMain->m_Number, iSubLevel);
		this->DeleteItem(lpObj, lpMsg->btMainPos, NULL);
	}

	g_Log.Add("[UpgradeSeedSphere] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d, Level :%d", lpObj->AccountID, lpObj->Name,
		lpSub->GetName(), lpMsg->btSubPos, lpSub->m_Number, iSubLevel);
	this->DeleteItem(lpObj, lpMsg->btSubPos, NULL);

	for (int i = 0; i < iMaterialPosCount; i++)
	{
		this->DeleteItem(lpObj, btMaterialPos[i], "[UpgradeSeedSphere] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d");
	}

	int iRefund = iMaterial - lpUpgrade->iMaterialCount;

	if (iRefund > 0)
	{
		CItem Refund;

		Refund.Convert(ITEMGET(12,401), 0, 0, 0, 0, 0, 0, NULL, 0xFF, 0, CURRENT_DB_VERSION);
		Refund.m_Durability = (float)iRefund;

		BYTE btPos = gObjInventoryInsertItem(lpObj->m_Index, Refund);

		// a full inventory: the dump sends and logs position 0xFF (past the inventory, guarded)
		if (btPos != 0xFF)
		{
			GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btPos);
			g_Log.Add("[UpgradeSeedSphere] [%s][%s] Refund ItemName : %s, InventoryPos : %d, Count : %d", lpObj->AccountID, lpObj->Name,
				lpObj->pInventory[btPos].GetName(), btPos, iRefund);
		}
	}

	if (bSuccess == false)
	{
		g_Log.Add("[UpgradeSeedSphere][%s][%s] UpgradeSeedSphere Mix Failed", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_FAIL;
	}

	this->CreateItem(lpObj, lpUpgrade->iResultItem, iMainLevel, 1, lpObj->m_Index, 0, 0, 0, 0, NULL, 0);
	g_Log.Add("[UpgradeSeedSphere][%s][%s] UpgradeSeedSphere Success - SeedSphere Info (Level : %d, ItemCode : %d )", lpObj->AccountID, lpObj->Name,
		iMainLevel, lpUpgrade->iResultItem);
	lpObj->ChaosLock = FALSE;
	return SOCKET_MIX_SUCCESS;
}

// dump 140495AD0 (DeleteSocketInventory): an item with 4 or 5 EMPTY slots (1404E4A20, no seed sphere set) goes back to 3 empty slots for
// a jewel of chaos and creation in the two jewel positions (either order, 140495BD6) and the zen with no tax
int CSocketItemMix::SocketDelete(LPOBJ lpObj, PMSG_REQ_SOCKET_DELETE * lpMsg)
{
	lpObj->ChaosLock = TRUE;
	g_Log.Add("[%s][%s] [DeleteSocketInventory] Delete Socket Item Start", lpObj->AccountID, lpObj->Name);

	if (lpMsg->btItemPos >= MAIN_INVENTORY_SIZE || lpMsg->btChaosPos >= MAIN_INVENTORY_SIZE || lpMsg->btCreationPos >= MAIN_INVENTORY_SIZE)
	{
		g_Log.Add("[%s][%s] [DeleteSocketInventory] MixDeleteSocketInventory Invalid Item Position", lpObj->AccountID, lpObj->Name);
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	CItem * lpItem = this->GetItem(lpObj, lpMsg->btItemPos);

	if (lpItem == NULL || this->GetItem(lpObj, lpMsg->btChaosPos) == NULL || this->GetItem(lpObj, lpMsg->btCreationPos) == NULL ||
		g_SocketOptionSystem.IsEnableSocketItem(lpItem) == false || g_SocketOptionSystem.GetEmptySlotCount(lpItem) <= 3 ||
		this->CountPairItem(lpObj, lpMsg->btChaosPos, lpMsg->btCreationPos, ITEMGET(12,15)) < 1 ||
		this->CountPairItem(lpObj, lpMsg->btChaosPos, lpMsg->btCreationPos, ITEMGET(14,22)) < 1)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_INVALID;
	}

	if (lpObj->m_PlayerData->Money < g_SocketOptionSystem.m_RequireMoneyForDeleteSocket)
	{
		lpObj->ChaosLock = FALSE;
		return SOCKET_MIX_NOT_ENOUGH_MONEY;
	}

	this->PayMoney(lpObj, g_SocketOptionSystem.m_RequireMoneyForDeleteSocket, 0);
	g_SocketOptionSystem.DeleteSockets(lpItem);
	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, lpMsg->btItemPos);

	static const char * s_szDelete = "[%s][%s] [DeleteSocketInventory] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d";
	static const char * s_szMinus = "[%s][%s] [DeleteSocketInventory] Minus Durability ItemName : %s, InventoryPos : %d, Serial : %I64d";

	this->ConsumePos(lpObj, lpMsg->btChaosPos, 1.0f, s_szDelete, s_szMinus);
	this->ConsumePos(lpObj, lpMsg->btCreationPos, 1.0f, s_szDelete, s_szMinus);
	lpObj->ChaosLock = FALSE;
	g_Log.Add("[%s][%s] [DeleteSocketInventory] Success !!", lpObj->AccountID, lpObj->Name);
	return SOCKET_MIX_SUCCESS;
}
