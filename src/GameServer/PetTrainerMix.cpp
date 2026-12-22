//////////////////////////////////////////////////////////////////////
// PetTrainerMix.cpp
#include "stdafx.h"
#include "PetTrainerMix.h"
#include "ItemRestriction.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "CastleSiegeSync.h"
#include "winutil.h"
#include "GameMain.h"
#include "configread.h"
#include "ItemOptionTypeMng.h"
#include "LargeRand.h"
#include "NewPVP.h"

// PHASE2 L4: the mixes change the inventory directly (no gObjInventoryTransaction), so the commit only logged
// "error-L3 : pTransaction(...) status2". Commit only when a transaction is really open.
static void PetTrainerInventoryCommit(LPOBJ lpObj)
{
	if (lpObj->pTransaction == 1)
	{
		gObjInventoryCommit(lpObj->m_Index);
	}
}

CPetTrainerMix g_PetTrainerMix;

#pragma pack (1)
struct PMSG_ANS_PET_TRAINER_MIX	// C1 34:0B, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE btMixType;	// 4
	BYTE btResult;	// 5
};
#pragma pack ()

CPetTrainerMix::CPetTrainerMix()
{
}

CPetTrainerMix::~CPetTrainerMix()
{
}

void CPetTrainerMix::ReadMaterial(pugi::xml_node & mix, PETTRAINER_MATERIAL * lpMaterial, const char * szCat, const char * szIndex, const char * szCount)
{
	char szAttr[32];

	for (int i = 0; i < PETTRAINER_MIX_MATERIAL; i++)
	{
		sprintf_s(szAttr, sizeof(szAttr), "%s%d", szCat, i + 1);
		int iCat = mix.attribute(szAttr).as_int(-1);
		sprintf_s(szAttr, sizeof(szAttr), "%s%d", szIndex, i + 1);
		int iIndex = mix.attribute(szAttr).as_int(-1);
		sprintf_s(szAttr, sizeof(szAttr), "%s%d", szCount, i + 1);
		int iCount = mix.attribute(szAttr).as_int(-1);

		lpMaterial[i].iItemCode = (iCat < 0 || iIndex < 0) ? -1 : ITEMGET(iCat, iIndex);
		lpMaterial[i].iCount = lpMaterial[i].iItemCode == -1 ? 0 : iCount;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402764A0: Data\GuardianItemMix.xml; the dump arrays (cleared by 140276060) are our vectors,
// with the same section limits; the five SubItem / Item materials are read as SubItemCat%d / SubItemIndex%d / SubItemDur%d and
// ItemCat%d / ItemIndex%d / ItemCount%d (ReadMaterial)
void CPetTrainerMix::Load(LPSTR szFile)
{
	this->m_vtPetCreation.clear();
	this->m_vtGuardianCreation.clear();
	this->m_vtGuardianLevelUp.clear();
	this->m_vtGuardianUpgrade.clear();
	this->m_vtGuardianUpgradeSpecial.clear();
	this->m_vtPetUpgrade.clear();
	this->m_vtPetUpgradeSpecial.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[GuardianItemMix] GuardianItemMix Script file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("GuardianItemMix");
	const char * szSections[4] = { "PetItemCreation", "GuardianItemCreation", "GuardianItemUpgrade", "PetItemUpgrade" };
	std::vector<PETTRAINER_CREATION_MIX> * lpLists[4] = { &this->m_vtPetCreation, &this->m_vtGuardianCreation, &this->m_vtGuardianUpgrade, &this->m_vtPetUpgrade };

	// dump 1402766D0 / 140276EB0 / 140277F82 / 1402788E1: the dump keeps each section in a fixed array indexed by the mix ID (0..9, 0..34,
	// 0..64, 0..1); an ID out of range (unsigned compare) stops reading that section, with a message box except GuardianItemUpgrade
	const int iMaxID[4] = { 9, 34, 64, 1 };
	const char * szOverflow[4] = { "[ERROR] MAX PetItemCreation Info Data Overflow! [%d]", "[ERROR] MAX GuardianItemCreation Info Data Overflow! [%d]", NULL,
		"[ERROR] MAX PetItemUpgrade Info Data Overflow! [%d]" };

	for (int n = 0; n < 4; n++)
	{
		for (pugi::xml_node mix = main.child(szSections[n]).child("Mix"); mix; mix = mix.next_sibling())
		{
			PETTRAINER_CREATION_MIX Mix;

			Mix.iID = mix.attribute("ID").as_int(-1);

			if ((unsigned int)Mix.iID > (unsigned int)iMaxID[n])
			{
				if (szOverflow[n] != NULL)
				{
					g_Log.MsgBox((char *)szOverflow[n], Mix.iID);
				}

				break;
			}

			Mix.iMainItem = ITEMGET(mix.attribute("MainItemCat").as_int(0), mix.attribute("MainItemIndex").as_int(0));
			Mix.iMainItemLevel = mix.attribute("MainItemLevel").as_int(0);
			Mix.iMainItemDur = mix.attribute("MainItemDur").as_int(0);
			this->ReadMaterial(mix, Mix.Material, "SubItemCat", "SubItemIndex", "SubItemDur");
			Mix.iReqMoney = mix.attribute("ReqMoney").as_int(0);
			Mix.iSuccessRate = mix.attribute("SuccessRate").as_int(0);
			Mix.iResultItem = (mix.attribute("ResultItemCat").as_int(-1) == -1) ? -1 : ITEMGET(mix.attribute("ResultItemCat").as_int(0), mix.attribute("ResultItemIndex").as_int(0));
			Mix.iResultItemLevel = mix.attribute("ResultItemLevel").as_int(0);

			lpLists[n]->push_back(Mix);
		}
	}

	for (pugi::xml_node mix = main.child("GuardianItemLevelUp").child("Mix"); mix; mix = mix.next_sibling())
	{
		PETTRAINER_LEVELUP_MIX Mix;

		Mix.iReqLevel = mix.attribute("ReqLevel").as_int(-1);

		if ((unsigned int)Mix.iReqLevel > 15)	// dump 14027763C: array of 16 by ReqLevel
		{
			g_Log.MsgBox("[ERROR] MAX GuardianLevelUp Info Data Overflow! [%d]", Mix.iReqLevel);
			break;
		}

		this->ReadMaterial(mix, Mix.Material, "ItemCat", "ItemIndex", "ItemCount");
		Mix.iReqMoney = mix.attribute("ReqMoney").as_int(0);
		Mix.iSuccessRate = mix.attribute("SuccessRate").as_int(0);
		Mix.iFailType = mix.attribute("FailType").as_int(0);

		this->m_vtGuardianLevelUp.push_back(Mix);
	}

	for (int n = 0; n < MAX_PETTRAINER_OPT_CHANGE; n++)
	{
		this->m_GuardianOptChange[n].iGuardianNum = -1;
		this->m_GuardianOptChange[n].iSubItemCat = -1;
		this->m_GuardianOptChange[n].iSubItemIndex = -1;
		this->m_GuardianOptChange[n].iMaxOptCount = 0;
	}

	// dump 140278720: 7 GuardianItemUpgradeSpecial results at most, the rest is not read
	for (pugi::xml_node result = main.child("GuardianItemUpgradeSpecial").child("Result"); result && this->m_vtGuardianUpgradeSpecial.size() < 7; result = result.next_sibling())
	{
		PETTRAINER_UPGRADE_SPECIAL Special;

		Special.iGuardianNum = result.attribute("ReqGuardianNum").as_int(-1);
		Special.iItemCode = ITEMGET(result.attribute("ItemCat").as_int(0), result.attribute("ItemIndex").as_int(0));
		Special.iProbability = result.attribute("Probability").as_int(0);

		this->m_vtGuardianUpgradeSpecial.push_back(Special);
	}

	// dump 1402790A0: 10 PetItemUpgradeSpecial results at most
	for (pugi::xml_node result = main.child("PetItemUpgradeSpecial").child("Result"); result && this->m_vtPetUpgradeSpecial.size() < 10; result = result.next_sibling())
	{
		PETTRAINER_PET_UPGRADE_SPECIAL Special;

		Special.iMixID = result.attribute("MixID").as_int(-1);
		Special.iItemCode = ITEMGET(result.attribute("ItemCat").as_int(0), result.attribute("ItemIndex").as_int(0));
		Special.iProbability = result.attribute("Probability").as_int(0);

		this->m_vtPetUpgradeSpecial.push_back(Special);
	}

	int iOptChange = 0;

	// dump 140277D97: each GuardianItemOptChange mix goes to the slot of its guardian number (1..8); another number ends the section. The
	// dump reads the sub item from ItemCat / ItemIndex, which GuardianItemMix.xml does not have (it writes SubItemCat / SubItemIndex); the
	// sub item is never checked, so ours keeps the names of the file
	for (pugi::xml_node mix = main.child("GuardianItemOptChange").child("Mix"); mix; mix = mix.next_sibling())
	{
		int iGuardianNum = mix.attribute("ReqGuardianNum").as_int(0);

		if (iGuardianNum < 1 || iGuardianNum > MAX_PETTRAINER_OPT_CHANGE)
		{
			break;
		}

		PETTRAINER_OPT_CHANGE & Mix = this->m_GuardianOptChange[iGuardianNum - 1];

		Mix.iGuardianNum = iGuardianNum;
		Mix.iSubItemCat = mix.attribute("SubItemCat").as_int(-1);
		Mix.iSubItemIndex = mix.attribute("SubItemIndex").as_int(-1);
		Mix.iMaxOptCount = mix.attribute("MaxOptCount").as_int(0);
		iOptChange++;
	}

	g_Log.Add("[GuardianItemMix] %s loaded (pet %d, guardian %d, level up %d, option change %d, upgrade %d)", szFile,
		this->m_vtPetCreation.size(), this->m_vtGuardianCreation.size(), this->m_vtGuardianLevelUp.size(), iOptChange, this->m_vtGuardianUpgrade.size());
}

// every material position of the five lists counts for every kind (dump loop over the 75 positions)
bool CPetTrainerMix::CheckMaterial(LPOBJ lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg, PETTRAINER_MATERIAL * lpMaterial)
{
	for (int k = 0; k < PETTRAINER_MIX_MATERIAL; k++)
	{
		if (lpMaterial[k].iItemCode == -1)
		{
			continue;
		}

		int iHave = 0;

		for (int m = 0; m < PETTRAINER_MIX_MATERIAL; m++)
		{
			for (int s = 0; s < PETTRAINER_MIX_SLOT; s++)
			{
				int iPos = lpMsg->btMaterialPos[m][s];

				if (iPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[iPos].IsItem() == TRUE && lpObj->pInventory[iPos].m_Type == lpMaterial[k].iItemCode)
				{
					iHave += (int)lpObj->pInventory[iPos].m_Durability;
				}
			}
		}

		if (iHave < lpMaterial[k].iCount)
		{
			return false;
		}
	}

	return true;
}

// dump 1402798E0 (one copy per mix): slot by slot (0..14), each list k spends the count of material k on the positions it sends,
// without checking the item again: an item with more durability than what is left loses that much (41:00 answer, 1405D21D0), the
// others are deleted and their durability is taken from the count; the positions after the count is spent lose 0
void CPetTrainerMix::DeleteMaterial(LPOBJ lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg, PETTRAINER_MATERIAL * lpMaterial, const char * szMix)
{
	int iNeed[PETTRAINER_MIX_MATERIAL];

	for (int k = 0; k < PETTRAINER_MIX_MATERIAL; k++)
	{
		iNeed[k] = lpMaterial[k].iCount;	// dump 140279455: the count of the recipe (0 for an unused material)
	}

	for (int s = 0; s < PETTRAINER_MIX_SLOT; s++)
	{
		for (int k = 0; k < PETTRAINER_MIX_MATERIAL; k++)
		{
			int iPos = lpMsg->btMaterialPos[k][s];

			if (iPos >= MAIN_INVENTORY_SIZE)
			{
				continue;
			}

			CItem * lpItem = &lpObj->pInventory[iPos];
			const char * szName = (lpItem->m_Type >= 0 && lpItem->m_Type < MAX_ITEMS) ? lpItem->GetName() : "";	// guard: the dump reads the name of an empty slot out of the table

			if ((float)iNeed[k] < lpItem->m_Durability)
			{
				g_Log.Add("[PetTrainerMix][%s] [%s][%s] Minus Durability : %s, InventoryPos : %d, Serial : %I64d", szMix, lpObj->AccountID, lpObj->Name, szName, iPos, lpItem->m_Number);
				lpItem->m_Durability -= (float)iNeed[k];
				GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iPos);
				iNeed[k] = 0;
			}
			else
			{
				g_Log.Add("[PetTrainerMix][%s] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d", szMix, lpObj->AccountID, lpObj->Name, szName, iPos, lpItem->m_Number);
				iNeed[k] = (int)((float)iNeed[k] - lpItem->m_Durability);
				gObjInventoryItemSet(lpObj->m_Index, iPos, -1);
				lpItem->Clear();
				GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
			}
		}
	}
}

void CPetTrainerMix::DeleteMainItem(LPOBJ lpObj, int iPos, const char * szMix)
{
	CItem * lpItem = &lpObj->pInventory[iPos];

	g_Log.Add("[PetTrainerMix][%s] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d", szMix, lpObj->AccountID, lpObj->Name, lpItem->GetName(), iPos, lpItem->m_Number);
	gObjInventoryItemSet(lpObj->m_Index, iPos, -1);
	lpItem->Clear();
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
}

// dump 14027968F (one copy per mix): ChaosMoney = zen + castle siege tax; the tax is a 32-bit product (1402796A1 imul ecx, ebx),
// it wraps like the dump for huge prices
bool CPetTrainerMix::PayMoney(LPOBJ lpObj, int iMoney, const char * szMix)
{
	int iTax = (int)((unsigned int)iMoney * (unsigned int)g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index)) / 100;

	if (iTax < 0)
	{
		iTax = 0;
	}

	lpObj->ChaosMoney = iMoney + iTax;

	if (lpObj->ChaosMoney < 0)
	{
		lpObj->ChaosMoney = 0;
	}

	int iNeed = lpObj->ChaosMoney;

	if (lpObj->m_PlayerData->Money < iNeed)
	{
		g_Log.Add("[PetTrainerMix][%s] [%s][%s] Inven Mix Not Enough Money [%d] need zen [%d]", szMix, lpObj->AccountID, lpObj->Name,
			lpObj->m_PlayerData->Money, iNeed);
		return false;
	}

	lpObj->m_PlayerData->Money -= iNeed;
	g_CastleSiegeSync.AddTributeMoney(iTax);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	return true;
}

BYTE CPetTrainerMix::Mix(LPOBJ lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg)
{
	g_Log.Add("[PetTrainerMix] [%s][%s] Start Mix PetTrainer!", lpObj->AccountID, lpObj->Name);

	if (lpObj->CloseType != -1 || lpObj->m_bMapSvrMoveReq == true || lpObj->m_State == 32 || lpObj->m_bMapSvrMoveQuit == true)
	{
		return PETTRAINER_RESULT_ERROR;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[PetTrainerMix] [%s][%s] is Already Opening PShop, PetTrainerMix Failed", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	int iMainPos = lpMsg->btMainPos;

	if (iMainPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMainPos].IsItem() == FALSE)
	{
		g_Log.Add("[PetTrainerMix] [%s][%s] Invalid Pos Mix Source Item!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	CItem * lpMain = &lpObj->pInventory[iMainPos];

	if (g_ItemRestriction.IsBlocked(lpObj, lpMain, g_ItemRestriction.m_bAllowPetTrainer) == true)	// dump 1402792A8
	{
		g_Log.Add("[PetTrainerMix] [%s][%s] Source Item is Restricted!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (lpMsg->btMixType == PETTRAINER_MIX_PET_CREATION ||lpMsg->btMixType == PETTRAINER_MIX_GUARDIAN_CREATION)
	{
		std::vector<PETTRAINER_CREATION_MIX> & vtList = lpMsg->btMixType == PETTRAINER_MIX_PET_CREATION ? this->m_vtPetCreation : this->m_vtGuardianCreation;
		const char * szMix = lpMsg->btMixType == PETTRAINER_MIX_PET_CREATION ? "ResurrectMix" : "GuardianCreateMix";
		PETTRAINER_CREATION_MIX * lpMix = NULL;

		for (std::vector<PETTRAINER_CREATION_MIX>::iterator it = vtList.begin(); it != vtList.end(); it++)
		{
			if (it->iID == lpMsg->btMixID && it->iMainItem == lpMain->m_Type && it->iMainItemLevel == lpMain->m_Level)
			{
				lpMix = &(*it);
				break;
			}
		}

		if (lpMix == NULL)
		{
			g_Log.Add("[PetTrainerMix][%s] [%s][%s] Mix Source Item Not Match!", szMix, lpObj->AccountID, lpObj->Name);
			return PETTRAINER_RESULT_ERROR;
		}

		if (this->CheckMaterial(lpObj, lpMsg, lpMix->Material) == false)
		{
			g_Log.Add("[PetTrainerMix][%s] [%s][%s] Mix Sub Item Not Match!", szMix, lpObj->AccountID, lpObj->Name);
			return PETTRAINER_RESULT_MATERIAL;
		}

		// dump 140279661 / 14027A9C6: the width of the result is passed as the height (and the height as the width)
		if (CheckInventoryEmptySpace(lpObj, ItemAttribute[lpMix->iResultItem].Width, ItemAttribute[lpMix->iResultItem].Height) == FALSE)
		{
			g_Log.Add("[PetTrainerMix][%s] [%s][%s] Inventory is not empty!", szMix, lpObj->AccountID, lpObj->Name);
			return PETTRAINER_RESULT_INVENTORY;
		}

		if (this->PayMoney(lpObj, lpMix->iReqMoney, szMix) == false)
		{
			return PETTRAINER_RESULT_MONEY;
		}

		bool bSuccess = (rand() % 1000) * 1000 + rand() % 1000 < lpMix->iSuccessRate;

		this->DeleteMainItem(lpObj, iMainPos, szMix);
		this->DeleteMaterial(lpObj, lpMsg, lpMix->Material, szMix);

		if (bSuccess == false)
		{
			PetTrainerInventoryCommit(lpObj);
			g_Log.Add("[PetTrainerMix][%s] [%s][%s] Fail !!", szMix, lpObj->AccountID, lpObj->Name);
			return PETTRAINER_RESULT_FAIL;
		}

		if (lpMsg->btMixType == PETTRAINER_MIX_PET_CREATION)	// Dark Horse / Dark Raven options of the 9.5 chaos mix
		{
			BYTE btLuck = (rand() % 5) == 0;
			BYTE btOption = 0;
			int iRate = rand() % 100;

			switch (rand() % 3)
			{
				case 0: if (iRate < 4) btOption = 3; break;
				case 1: if (iRate < 10) btOption = 2; break;
				case 2: if (iRate < 20) btOption = 1; break;
			}

			// dump 1402797A8: the skill comes with every pet kind of 1406BE960 (dark horse, dark raven and their S22 forms)
			BYTE btSkill = ChaosMixGetPetItemType(lpMix->iResultItem) != -1;

			PetItemSerialCreateSend(lpObj->m_Index, ITEMCREATE_PET_TRAINER_MIX, 0, 0, lpMix->iResultItem, lpMix->iResultItemLevel, 0, btSkill, btLuck, btOption, -1, 0, 0);
		}
		else
		{
			BYTE btSocket[5];

			memset(btSocket, 0xFF, sizeof(btSocket));
			g_ItemOptionTypeMng.MakeGuardianOption(lpMix->iResultItem, btSocket, -1, 2);	// dump GuardianCreateMix: options by OptionRate + elite set
			ItemSerialCreateSend(lpObj->m_Index, ITEMCREATE_PET_TRAINER_MIX, 0, 0, lpMix->iResultItem, lpMix->iResultItemLevel, 0, 0, 0, 0, -1, 0, 0, 0, btSocket, 0);	// dump 14027B2DA: no loot index
		}

		PetTrainerInventoryCommit(lpObj);
		g_Log.Add("[PetTrainerMix][%s] [%s][%s] Success !!", szMix, lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_SUCCESS;
	}

	if (lpMsg->btMixType == PETTRAINER_MIX_GUARDIAN_UPGRADE)
	{
		return this->GuardianUpgradeMix(lpObj, lpMsg);
	}

	if (lpMsg->btMixType == PETTRAINER_MIX_PET_UPGRADE)
	{
		return this->PetUpgradeMix(lpObj, lpMsg);
	}

	if (lpMsg->btMixType != PETTRAINER_MIX_GUARDIAN_LEVELUP)
	{
		return PETTRAINER_RESULT_ERROR;
	}

	PETTRAINER_LEVELUP_MIX * lpMix = NULL;

	for (std::vector<PETTRAINER_LEVELUP_MIX>::iterator it = this->m_vtGuardianLevelUp.begin(); it != this->m_vtGuardianLevelUp.end(); it++)
	{
		if (it->iReqLevel == lpMsg->btMixID)
		{
			lpMix = &(*it);
			break;
		}
	}

	if (lpMix == NULL || ItemAttribute[lpMain->m_Type].ItemKindB != ITEM_KIND_B_RIDE_PET || lpMain->m_Level != lpMsg->btMixID || lpMain->IsPeriodItem() == TRUE)
	{
		g_Log.Add("[PetTrainerMix][GuardianLevelUpMix] [%s][%s] Mix Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (this->CheckMaterial(lpObj, lpMsg, lpMix->Material) == false)
	{
		g_Log.Add("[PetTrainerMix][GuardianLevelUpMix] [%s][%s] Mix Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_MATERIAL;
	}

	if (this->PayMoney(lpObj, lpMix->iReqMoney, "GuardianLevelUpMix") == false)
	{
		return PETTRAINER_RESULT_MONEY;
	}

	bool bSuccess = (rand() % 1000) * 1000 + rand() % 1000 < lpMix->iSuccessRate;

	this->DeleteMaterial(lpObj, lpMsg, lpMix->Material, "GuardianLevelUpMix");

	BYTE btResult = PETTRAINER_RESULT_SUCCESS;

	if (bSuccess == true)
	{
		lpMain->m_Level++;
		g_Log.Add("[PetTrainerMix][GuardianLevelUpMix] [%s][%s] Success !! Level:%d", lpObj->AccountID, lpObj->Name, lpMain->m_Level);
	}
	else if (lpMix->iFailType == 1)
	{
		g_Log.Add("[PetTrainerMix][GuardianLevelUpMix] [%s][%s] LevelUpgrade Fail - LevelDown %d -> %d", lpObj->AccountID, lpObj->Name, lpMain->m_Level, lpMain->m_Level - 1);
		lpMain->m_Level = lpMain->m_Level > 0 ? lpMain->m_Level - 1 : 0;
		btResult = PETTRAINER_RESULT_FAIL_LEVEL_DOWN;
	}
	else if (lpMix->iFailType == 2)
	{
		g_Log.Add("[PetTrainerMix][GuardianLevelUpMix] [%s][%s] LevelUpgrade Fail - LevelZero", lpObj->AccountID, lpObj->Name);
		lpMain->m_Level = 0;
		btResult = PETTRAINER_RESULT_FAIL_LEVEL_ZERO;
	}
	else
	{
		g_Log.Add("[PetTrainerMix][GuardianLevelUpMix] [%s][%s] LevelUpgrade Fail - Level:%d", lpObj->AccountID, lpObj->Name, lpMain->m_Level);
		btResult = PETTRAINER_RESULT_FAIL;
	}

	lpMain->Convert(lpMain->m_Type, lpMain->m_Option1, lpMain->m_Option2, lpMain->m_Option3, lpMain->m_NewOption, lpMain->m_SetOption,
		lpMain->m_ItemOptionEx, lpMain->m_SocketOption, lpMain->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
	PetTrainerInventoryCommit(lpObj);
	return btResult;
}

// dump 140279110 (PetTrainerMixInventory type 4): GuardianItemUpgrade mix of the recipe ID and main item (not a period item).
// The result is replaced by the first GuardianItemUpgradeSpecial entry of its guardian number that wins its Probability. On
// success the main item and the materials are used and the result gets new options by OptionRate (at least 2 when the source
// had 3 or more) and an elite set; on failure the materials are used and the main item drops to level 0.
BYTE CPetTrainerMix::GuardianUpgradeMix(LPOBJ lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;
	CItem * lpMain = &lpObj->pInventory[iMainPos];
	PETTRAINER_CREATION_MIX * lpMix = NULL;

	for (std::vector<PETTRAINER_CREATION_MIX>::iterator it = this->m_vtGuardianUpgrade.begin(); it != this->m_vtGuardianUpgrade.end(); it++)
	{
		if (it->iID == lpMsg->btMixID && it->iMainItem == lpMain->m_Type)
		{
			lpMix = &(*it);
			break;
		}
	}

	if (lpMix == NULL || lpMain->IsPeriodItem() == TRUE)
	{
		g_Log.Add("[PetTrainerMix][GuardianUpgradeMix] [%s][%s] Mix Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (this->CheckMaterial(lpObj, lpMsg, lpMix->Material) == false)
	{
		g_Log.Add("[PetTrainerMix][GuardianUpgradeMix] [%s][%s] Mix Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_MATERIAL;
	}

	int iResultItem = lpMix->iResultItem;
	int iResultNumber = g_ItemOptionTypeMng.GetGuardianNumber(iResultItem);

	if (iResultNumber > 0)
	{
		for (std::vector<PETTRAINER_UPGRADE_SPECIAL>::iterator it = this->m_vtGuardianUpgradeSpecial.begin(); it != this->m_vtGuardianUpgradeSpecial.end(); it++)
		{
			if (it->iGuardianNum == iResultNumber && (int)(GetLargeRand() % 1000000 + 1) <= it->iProbability)
			{
				iResultItem = it->iItemCode;
				break;
			}
		}
	}

	// dump 14027D088: the width of the result is passed as the height (and the height as the width)
	if (CheckInventoryEmptySpace(lpObj, ItemAttribute[iResultItem].Width, ItemAttribute[iResultItem].Height) == FALSE)
	{
		g_Log.Add("[PetTrainerMix][GuardianUpgradeMix][%s][%s] Inventory is not empty!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_INVENTORY;
	}

	if (this->PayMoney(lpObj, lpMix->iReqMoney, "GuardianUpgradeMix") == false)
	{
		return PETTRAINER_RESULT_MONEY;
	}

	if ((int)(GetLargeRand() % 1000000) >= lpMix->iSuccessRate)
	{
		g_Log.Add("[PetTrainerMix][GuardianUpgradeMix][%s][%s] Downgrade level ItemName : %s, InventoryPos : %d, Serial : %I64d",
			lpObj->AccountID, lpObj->Name, lpMain->GetName(), iMainPos, lpMain->m_Number);
		lpMain->m_Level = 0;
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMainPos);
		this->DeleteMaterial(lpObj, lpMsg, lpMix->Material, "GuardianUpgradeMix");
		PetTrainerInventoryCommit(lpObj);
		g_Log.Add("[PetTrainerMix][GuardianUpgradeMix] [%s][%s] Fail !!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_FAIL;
	}

	BYTE btSocket[5];
	int iMinOption = -1;
	int iSourceCount = g_ItemOptionTypeMng.GetGuardianOptionCount(g_ItemOptionTypeMng.GetGuardianNumber(lpMain->m_Type), lpMain->m_SocketOption);

	if (iSourceCount >= 3)
	{
		iMinOption = 2;
		g_Log.Add("[PetTrainerMix][GuardianUpgradeMix] [%s][%s] Source item option num: %d, result item minimum options set to 2",
			lpObj->AccountID, lpObj->Name, iSourceCount);
	}

	memset(btSocket, 0xFF, sizeof(btSocket));
	g_ItemOptionTypeMng.MakeGuardianOption(iResultItem, btSocket, iMinOption, 2);

	this->DeleteMainItem(lpObj, iMainPos, "GuardianUpgradeMix");
	this->DeleteMaterial(lpObj, lpMsg, lpMix->Material, "GuardianUpgradeMix");

	ItemSerialCreateSend(lpObj->m_Index, ITEMCREATE_PET_TRAINER_MIX, 0, 0, iResultItem, lpMix->iResultItemLevel, 0, 0, 0, 0, -1, 0, 0, 0, btSocket, 0);	// dump 14027D9B6: no loot index
	PetTrainerInventoryCommit(lpObj);
	g_Log.Add("[PetTrainerMix][GuardianUpgradeMix] [%s][%s] Success !! Result (%d,%d)", lpObj->AccountID, lpObj->Name,
		ITEM_GET_TYPE(iResultItem), ITEM_GET_INDEX(iResultItem));
	return PETTRAINER_RESULT_SUCCESS;
}

// dump 140279110 (PetTrainerMixInventory type 6): PetItemUpgrade mix of the recipe ID and main item, pet level >= MainItemLevel,
// not a period item. A result of -1 is drawn from the PetItemUpgradeSpecial entries of the recipe ID (cumulative Probability).
// The main item and the materials are used in any case; the result gets skill (rand % 100 < SuccessRate / 50000 + 6), luck
// (1 / 5) and the option of the resurrect mix.
BYTE CPetTrainerMix::PetUpgradeMix(LPOBJ lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg)
{
	int iMainPos = lpMsg->btMainPos;
	CItem * lpMain = &lpObj->pInventory[iMainPos];
	PETTRAINER_CREATION_MIX * lpMix = NULL;

	for (std::vector<PETTRAINER_CREATION_MIX>::iterator it = this->m_vtPetUpgrade.begin(); it != this->m_vtPetUpgrade.end(); it++)
	{
		if (it->iID == lpMsg->btMixID && it->iMainItem == lpMain->m_Type && it->iMainItemLevel <= lpMain->m_PetItem_Level)
		{
			lpMix = &(*it);
			break;
		}
	}

	if (lpMix == NULL || lpMain->IsPeriodItem() == TRUE)
	{
		g_Log.Add("[PetTrainerMix][PetItemUpgradeMix] [%s][%s] Mix Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (this->CheckMaterial(lpObj, lpMsg, lpMix->Material) == false)
	{
		g_Log.Add("[PetTrainerMix][PetItemUpgradeMix] [%s][%s] Mix Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_MATERIAL;
	}

	int iResultItem = lpMix->iResultItem;

	if (iResultItem == -1)
	{
		int iRand = GetLargeRand() % 1000000 + 1;
		int iSum = 0;

		for (std::vector<PETTRAINER_PET_UPGRADE_SPECIAL>::iterator it = this->m_vtPetUpgradeSpecial.begin(); it != this->m_vtPetUpgradeSpecial.end(); it++)
		{
			if (it->iMixID != lpMsg->btMixID)
			{
				continue;
			}

			iSum += it->iProbability;

			if (iRand < iSum)
			{
				iResultItem = it->iItemCode;
				break;
			}
		}
	}

	if (IsItem(iResultItem) == FALSE)	// the dump goes on with the -1 result
	{
		g_Log.Add("[PetTrainerMix][PetItemUpgradeMix] [%s][%s] No result item for mix %d", lpObj->AccountID, lpObj->Name, lpMsg->btMixID);
		return PETTRAINER_RESULT_ERROR;
	}

	// dump 14027E579: the width of the result is passed as the height (and the height as the width)
	if (CheckInventoryEmptySpace(lpObj, ItemAttribute[iResultItem].Width, ItemAttribute[iResultItem].Height) == FALSE)
	{
		g_Log.Add("[PetTrainerMix][PetItemUpgradeMix][%s][%s] Inventory is not empty!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_INVENTORY;
	}

	if (this->PayMoney(lpObj, lpMix->iReqMoney, "PetItemUpgradeMix") == false)
	{
		return PETTRAINER_RESULT_MONEY;
	}

	if ((int)(GetLargeRand() % 1000000) >= lpMix->iSuccessRate)
	{
		this->DeleteMainItem(lpObj, iMainPos, "PetItemUpgradeMix");
		this->DeleteMaterial(lpObj, lpMsg, lpMix->Material, "PetItemUpgradeMix");
		PetTrainerInventoryCommit(lpObj);
		g_Log.Add("[PetTrainerMix][PetItemUpgradeMix] [%s][%s] Fail !!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_FAIL;
	}

	BYTE btSkill = (rand() % 100) < (lpMix->iSuccessRate / 50000 + 6);
	BYTE btLuck = (rand() % 5) == 0;
	BYTE btOption = 0;
	int iRate = rand() % 100;

	switch (rand() % 3)
	{
		case 1: btOption = (iRate < 10) ? 2 : 0; break;
		case 2: btOption = (iRate < 20) ? 1 : 0; break;
		default: btOption = (iRate < 4) ? 3 : 0; break;
	}

	this->DeleteMainItem(lpObj, iMainPos, "PetItemUpgradeMix");
	this->DeleteMaterial(lpObj, lpMsg, lpMix->Material, "PetItemUpgradeMix");

	PetItemSerialCreateSend(lpObj->m_Index, ITEMCREATE_PET_TRAINER_MIX, 0, 0, iResultItem, lpMix->iResultItemLevel, 0, btSkill, btLuck, btOption, -1, 0, 0);
	PetTrainerInventoryCommit(lpObj);
	g_Log.Add("[PetTrainerMix][PetItemUpgradeMix] [%s][%s] Success !! Result (%d,%d)", lpObj->AccountID, lpObj->Name,
		ITEM_GET_TYPE(iResultItem), ITEM_GET_INDEX(iResultItem));
	return PETTRAINER_RESULT_SUCCESS;
}

void CPetTrainerMix::CGReqMix(PMSG_REQ_PETTRAINER_MIX * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	BYTE btResult = PETTRAINER_RESULT_ERROR;

	lpObj->bIsChaosMixCompleted = true;	// dump 14061EF00

	if (lpObj->ChaosLock == TRUE)
	{
		g_Log.Add("[PetTrainerMix] [%s][%s] Inventory MixLock ON! - Cannot PetTrainerMix.", lpObj->AccountID, lpObj->Name);
	}
	else
	{
		lpObj->ChaosLock = TRUE;
		btResult = this->Mix(lpObj, lpMsg);
		lpObj->ChaosLock = FALSE;
	}

	PMSG_ANS_PET_TRAINER_MIX pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x34, 0x0B, sizeof(pMsg));
	pMsg.btMixType = lpMsg->btMixType;
	pMsg.btResult = btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 14027F6D0: the elite option set (m_SocketOption[4]) of a guardian drawn again, one durability of the sub item used
BYTE CPetTrainerMix::GuardianOptChange(LPOBJ lpObj, int iGuardianNum, int iGuardianPos, int iMaterialPos)
{
	g_Log.Add("[GuardianChangeOptMix] [%s][%s] Start Mix GuardianItem ChangeOpt!", lpObj->AccountID, lpObj->Name);

	if (lpObj->CloseType != -1)
	{
		g_Log.Add("[GuardianChangeOptMix][Fail][%s][%s] Can not CloseType %d", lpObj->AccountID, lpObj->Name, lpObj->CloseType);
		return PETTRAINER_RESULT_ERROR;
	}

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[GuardianChangeOptMix][Fail][%s][%s] Can not MapSvrMoveReq", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[GuardianChangeOptMix][Fail][%s][%s] State is OBJST_DELCMD", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[GuardianChangeOptMix][Fail][%s][%s] Can not MapSvrMoveQuit", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (lpObj->ChaosLock == TRUE)
	{
		g_Log.Add("[GuardianChangeOptMix] [%s][%s] Inventory MixLock ON! - Cannot GuardianChangeOptMix.", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[GuardianChangeOptMix] [%s][%s] is Already Opening PShop, GuardianChangeOptMix Failed", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	lpObj->ChaosLock = TRUE;

	if (iGuardianPos >= MAIN_INVENTORY_SIZE)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[GuardianChangeOptMix] [%s][%s] Invalid Pos Mix Source Item!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	CItem * lpGuardian = &lpObj->pInventory[iGuardianPos];

	if (lpGuardian->IsItem() == TRUE && g_ItemRestriction.IsBlocked(lpObj, lpGuardian, g_ItemRestriction.m_bAllowPetTrainer) == true)	// message 846
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[GuardianChangeOptMix] [%s][%s] Source Item is Restricted!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	PETTRAINER_OPT_CHANGE * lpMix = NULL;

	for (int n = 0; n < MAX_PETTRAINER_OPT_CHANGE; n++)
	{
		if (this->m_GuardianOptChange[n].iGuardianNum == iGuardianNum)
		{
			lpMix = &this->m_GuardianOptChange[n];
			break;
		}
	}

	if (lpMix == NULL || lpGuardian->IsItem() == FALSE || ItemAttribute[lpGuardian->m_Type].ItemKindB != ITEM_KIND_B_RIDE_PET ||
		lpGuardian->IsPeriodItem() == TRUE || g_ItemOptionTypeMng.GetGuardianNumber(lpGuardian->m_Type) != iGuardianNum || lpMix->iMaxOptCount <= 0)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[GuardianChangeOptMix] [%s][%s] Mix Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_ERROR;
	}

	// dump 14027F8FE: the sub item needs 1 durability (its kind is not checked). The dump reads any position 0..255 and only spends a
	// sub item of the main inventory (14027F94C), so one in the slots 204..238 re-rolled the option for free (original defect):
	// a sub item past the main inventory is refused here
	if (iMaterialPos >= MAIN_INVENTORY_SIZE || (int)lpObj->pInventory[iMaterialPos].m_Durability < 1)
	{
		lpObj->ChaosLock = FALSE;
		g_Log.Add("[GuardianChangeOptMix] [%s][%s] Mix Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PETTRAINER_RESULT_MATERIAL;
	}

	// dump 14027F94C: only a sub item of the main inventory (0..203) is used, one past it is left as it is
	if (iMaterialPos < MAIN_INVENTORY_SIZE)
	{
		CItem * lpMaterial = &lpObj->pInventory[iMaterialPos];

		if (lpMaterial->m_Durability > 1.0f)
		{
			g_Log.Add("[GuardianChangeOptMix] [%s][%s] Minus Durability : %s, InventoryPos : %d, Serial : %I64d",
				lpObj->AccountID, lpObj->Name, lpMaterial->GetName(), iMaterialPos, lpMaterial->m_Number);
			lpMaterial->m_Durability -= 1.0f;
			GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iMaterialPos);
		}
		else
		{
			g_Log.Add("[GuardianChangeOptMix] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d",
				lpObj->AccountID, lpObj->Name, lpMaterial->GetName(), iMaterialPos, lpMaterial->m_Number);
			gObjInventoryItemSet(lpObj->m_Index, iMaterialPos, -1);
			lpMaterial->Clear();
			GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iMaterialPos, 1);
		}
	}

	lpGuardian->m_SocketOption[4] = rand() % lpMix->iMaxOptCount;	// CItem+260, elite option set
	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iGuardianPos);
	lpObj->ChaosLock = FALSE;
	g_Log.Add("[GuardianChangeOptMix] [%s][%s] Success !!", lpObj->AccountID, lpObj->Name);
	return PETTRAINER_RESULT_SUCCESS;
}

void CPetTrainerMix::CGReqGuardianOptChange(PMSG_REQ_GUARDIAN_OPT_CHANGE * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	PMSG_ANS_GUARDIAN_OPT_CHANGE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x34, 0x03, sizeof(pMsg));
	pMsg.btResult = this->GuardianOptChange(&gObj[aIndex], lpMsg->btGuardianNum, lpMsg->btGuardianPos, lpMsg->btMaterialPos);
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CPetTrainerMix::CGReqGuardianRepair(PMSG_REQ_GUARDIAN_REPAIR * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bSecurityCheck == false && g_ConfigRead.data.common.CustomLockCaoz == false)	// dump 14061F080
	{
		return;
	}

	if (lpObj->CloseType != -1 || lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 3)
	{
		return;
	}

	if (gObjFixInventoryPointer(aIndex) == false)	// dump 14061F080
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %s, %d", __FILE__, __LINE__);
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[%s][%s] CGReqGuardianRepair() Failed : Transaction == 1, IF_TYPE : %d", lpObj->AccountID, lpObj->Name, lpObj->m_IfState.type);
		return;
	}

	if (g_NewPVP.IsObserver(*lpObj) != FALSE)
	{
		return;
	}

	int iGuardianPos = lpMsg->iGuardianPos;
	int iJewelPos = lpMsg->iJewelPos;

	if (iGuardianPos < 0 || iGuardianPos >= MAIN_INVENTORY_SIZE || iJewelPos < 0 || iJewelPos >= MAIN_INVENTORY_SIZE)
	{
		return;
	}

	CItem * lpGuardian = &lpObj->pInventory[iGuardianPos];
	CItem * lpJewel = &lpObj->pInventory[iJewelPos];

	if (lpGuardian->IsItem() == FALSE || ItemAttribute[lpGuardian->m_Type].ItemKindA != ITEM_KIND_A_RIDE_PET || lpGuardian->m_Durability >= lpGuardian->m_BaseDurability)
	{
		return;
	}

	if (lpJewel->IsItem() == FALSE || lpJewel->m_Type != ITEMGET(14,13) || lpJewel->m_Durability < 1.0f)
	{
		return;
	}

	lpGuardian->m_Durability = lpGuardian->m_BaseDurability;
	GSProtocol.GCItemDurSend(aIndex, iGuardianPos, (BYTE)lpGuardian->m_Durability, 0);

	lpJewel->m_Durability -= 1.0f;

	if (lpJewel->m_Durability > 0.0f)
	{
		GSProtocol.GCItemDurSend(aIndex, iJewelPos, (BYTE)lpJewel->m_Durability, 0);
	}
	else
	{
		gObjInventoryItemSet(aIndex, iJewelPos, -1);
		lpJewel->Clear();
		GSProtocol.GCInventoryItemDeleteSend(aIndex, iJewelPos, 1);
	}

	g_Log.Add("[%s][%s] CGReqGuardianRepair() guardian %d repaired", lpObj->AccountID, lpObj->Name, lpGuardian->m_Type);
}
