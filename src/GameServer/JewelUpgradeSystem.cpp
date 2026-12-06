//////////////////////////////////////////////////////////////////////
// JewelUpgradeSystem.cpp
#include "stdafx.h"
#include "JewelUpgradeSystem.h"
#include "ItemRestriction.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "Lang.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "ItemDropControl.h"
#include "StaticOptionSystem.h"
#include "LegendaryItem.h"
#include "WingGradedOption.h"
#include "ItemOptionTypeMng.h"
#include "PentagramMixSystem.h"

CJewelUpgradeSystem g_JewelUpgradeSystem;

static void JewelUpgradeReadTokens(const char * szValue, int * lpValues, int iCount)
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

CJewelUpgradeSystem::CJewelUpgradeSystem()
{
	this->m_bEnable = false;
}

CJewelUpgradeSystem::~CJewelUpgradeSystem()
{
}

void CJewelUpgradeSystem::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_vtIgnoreItem.clear();
	this->m_mapJewel.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node main = file.child("JewelUpgradeSystem");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	if (this->m_bEnable == false)
	{
		return;
	}

	for (pugi::xml_node item = main.child("IgnoreItemList").child("Item"); item; item = item.next_sibling("Item"))
	{
		this->m_vtIgnoreItem.push_back(ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0)));
	}

	for (pugi::xml_node jewel = main.child("Jewel"); jewel; jewel = jewel.next_sibling("Jewel"))
	{
		WORD wJewel = ITEMGET(jewel.attribute("Cat").as_int(0), jewel.attribute("Index").as_int(0));
		std::vector<JEWEL_UPGRADE_ITEM> & vtItem = this->m_mapJewel[wJewel];

		for (pugi::xml_node item = jewel.child("Item"); item; item = item.next_sibling("Item"))
		{
			JEWEL_UPGRADE_ITEM Item;

			Item.iType = item.attribute("Type").as_int(-1);
			Item.iKindA = item.attribute("KindA").as_int(-1);
			Item.iKindB = item.attribute("KindB").as_int(-1);

			int iCat = item.attribute("Cat").as_int(-1);
			int iIndex = item.attribute("Index").as_int(-1);

			Item.iItemType = (iCat == -1 || iIndex == -1) ? -1 : ITEMGET(iCat, iIndex);
			Item.iMinLevel = item.attribute("MinLevel").as_int(0);
			Item.iMaxLevel = item.attribute("MaxLevel").as_int(15);
			Item.iMinExcOpt = item.attribute("MinExcOpt").as_int(0);
			Item.iMaxExcOpt = item.attribute("MaxExcOpt").as_int(9);
			Item.iSetItem = item.attribute("SetItem").as_int(-1);
			Item.iSuccess = item.attribute("Success").as_int(0);

			int iRewardCat = item.attribute("RewardCat").as_int(-1);
			int iRewardIndex = item.attribute("RewardIndex").as_int(-1);

			Item.iRewardItemType = (iRewardCat == -1 || iRewardIndex == -1) ? -1 : ITEMGET(iRewardCat, iRewardIndex);
			Item.iRewardLevel = item.attribute("RewardLevel").as_int(0);
			Item.btRewardDurability = (BYTE)item.attribute("RewardItemDurability").as_int(0);
			Item.btRewardSetItem = (BYTE)item.attribute("RewardSetItem").as_int(0);
			Item.iRewardExc = item.attribute("RewardExc").as_int(0);
			Item.btRewardSocket = (BYTE)item.attribute("RewardSocket").as_int(0);
			Item.btRewardElement = (BYTE)item.attribute("RewardElement").as_int(-1);	// dump 1403463F7: default -1
			Item.iFailPenalty = item.attribute("FailPenalty").as_int(-1);
			Item.bResetExcOptions = item.attribute("ResetExcOptions").as_int(0) != 0;
			JewelUpgradeReadTokens(item.attribute("Exc").as_string(""), Item.iExc, MAX_JEWEL_UPGRADE_EXC);

			if (Item.btRewardSocket != 0 && Item.iRewardExc > 0)	// dump 1403468E4: unsigned socket byte
			{
				g_Log.AddC(TColor::Red, "[JewelUpgrade] RewardSocket and RewardExc cannot be configured at the same time, correct configuration, Jewel (%d/%d), Reward Item (%d/%d)",
					wJewel / 512, wJewel % 512, iRewardCat, iRewardIndex);
				continue;
			}

			vtItem.push_back(Item);
		}
	}

	g_Log.Add("[JewelUpgrade] Data Load OK");
}

int CJewelUpgradeSystem::CountExcOptions(BYTE btNewOption)
{
	int iCount = 0;

	for (int i = 0; i < 6; i++)
	{
		if ((btNewOption & (1 << i)) != 0)
		{
			iCount++;
		}
	}

	return iCount;
}

// S22 IGC.GameServer_R_dump.exe sub_140346CE0 (CGUseItemRecv): false leaves the jewel to the other systems
bool CJewelUpgradeSystem::UseJewel(OBJECTSTRUCT * lpObj, int iJewelPos, int iTargetPos)
{
	if (this->m_bEnable == false || iJewelPos < 0 || iJewelPos >= INVENTORY_SIZE || iTargetPos < 0 || iTargetPos >= INVENTORY_SIZE)
	{
		return false;
	}

	CItem * lpJewel = &lpObj->pInventory[iJewelPos];
	CItem * lpTarget = &lpObj->pInventory[iTargetPos];

	if (lpJewel->IsItem() == FALSE || lpTarget->IsItem() == FALSE)
	{
		return false;
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpTarget, g_ItemRestriction.m_bAllowUseCustomJewel) == true)	// dump 140346D6A
	{
		return false;
	}

	std::map<WORD, std::vector<JEWEL_UPGRADE_ITEM> >::iterator ItJewel = this->m_mapJewel.find(lpJewel->m_Type);

	if (ItJewel == this->m_mapJewel.end())
	{
		return false;
	}

	for (std::vector<WORD>::iterator It = this->m_vtIgnoreItem.begin(); It != this->m_vtIgnoreItem.end(); It++)
	{
		if (*It == lpTarget->m_Type)
		{
			return false;
		}
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpTarget->m_Type);

	if (lpAttr == NULL)
	{
		return false;
	}

	int iExcCount = GetItemExcellentOptionCount(lpTarget);	// dump 140346F29: 1406BD840, with the socket necklace options
	bool bSetItem = lpTarget->IsSetItem() != FALSE;
	JEWEL_UPGRADE_ITEM * lpRule = NULL;

	for (std::vector<JEWEL_UPGRADE_ITEM>::iterator It = ItJewel->second.begin(); It != ItJewel->second.end(); It++)
	{
		if ((It->iType != -1 && It->iType != lpAttr->ItemCategory) || (It->iKindA != -1 && It->iKindA != lpAttr->ItemKindA) ||
			(It->iKindB != -1 && It->iKindB != lpAttr->ItemKindB) || (It->iItemType != -1 && It->iItemType != lpTarget->m_Type))
		{
			continue;
		}

		if (lpTarget->m_Level < It->iMinLevel || lpTarget->m_Level > It->iMaxLevel || iExcCount < It->iMinExcOpt || iExcCount > It->iMaxExcOpt)
		{
			continue;
		}

		if ((It->iSetItem == 0 && bSetItem == true) || (It->iSetItem == 1 && bSetItem == false))
		{
			continue;
		}

		// dump 140346F62: a reward item without ItemList entry skips the rule, one with an entry needs room in the inventory
		if (It->iRewardItemType != -1)
		{
			LPITEM_ATTRIBUTE lpRewardAttr = GetItemAttr(It->iRewardItemType);

			if (lpRewardAttr == NULL)
			{
				continue;
			}

			if (CheckInventoryEmptySpace(lpObj, lpRewardAttr->Height, lpRewardAttr->Width) == FALSE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,834));
				return false;
			}
		}

		lpRule = &(*It);
		break;
	}

	if (lpRule == NULL)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,845));
		return false;
	}

	int iRewardType = (lpRule->iRewardItemType != -1) ? lpRule->iRewardItemType : lpTarget->m_Type;

	if (rand() % 100 + 1 > lpRule->iSuccess)	// failure
	{
		// dump 1403476E7: a level at or under FailPenalty goes to 0 without an item one send (the client keeps the old level): ours
		// sends it in both cases
		if (lpRule->iFailPenalty > 0)
		{
			if (lpTarget->m_Level >= 1 && lpTarget->m_Level <= 15)
			{
				lpTarget->m_Level = (lpTarget->m_Level > lpRule->iFailPenalty) ? lpTarget->m_Level - rand() % lpRule->iFailPenalty : 0;
				GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iTargetPos);
			}
		}
		else if (lpRule->iFailPenalty == 0)
		{
			gObjInventoryDeleteItem(lpObj->m_Index, iTargetPos);
			GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iTargetPos, 1);
		}

		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,815));
		g_Log.Add("[JewelUpgrade][%s][%s] Upgrade Fail Item (%d) Jewel (%d)", lpObj->AccountID, lpObj->Name, lpTarget->m_Type, lpJewel->m_Type);
		return true;
	}

	// dump 140347025..1403475C6: the reward is a copy of the item (serial, ext / harmony options and period kept) with the new type and
	// level; RewardSetItem 0xFF draws an ancient option, 1..4 one of that tier. Then one option kind, in this order: the Exc tokens of a
	// legendary weapon, RewardExc > 0 new excellent options (graded 4th wing / wing / other items, the old ones cleared when the kind
	// changes or ResetExcOptions), RewardExc 0 no excellent options (socket items keep theirs), RewardExc -1 nothing, and any other
	// RewardExc the RewardSocket slots (socket items up to 5, pentagram slots / element, errtel jewel options)
	CItem NewItem = *lpTarget;
	int iOldType = lpTarget->m_Type;
	int iExcTokens = 0;

	for (int i = 0; i < MAX_JEWEL_UPGRADE_EXC; i++)
	{
		if (lpRule->iExc[i] != -1)
		{
			iExcTokens++;
		}
	}

	NewItem.m_Type = iRewardType;
	NewItem.m_Level = lpRule->iRewardLevel;

	if (lpRule->btRewardSetItem == 0xFF)
	{
		NewItem.m_SetOption = gSetItemOption.GenSetOption(iRewardType);	// 140637FE0
	}
	else if (lpRule->btRewardSetItem >= 1 && lpRule->btRewardSetItem <= 4)
	{
		NewItem.m_SetOption = gSetItemOption.GenSetOptionByTier(iRewardType, lpRule->btRewardSetItem);	// 1406381F0
	}

	if (iExcTokens > 0 && g_LegendaryItem.IsLegendaryWeapon(iRewardType) == true)
	{
		g_LegendaryItem.MakeWeaponOption(iRewardType, lpRule->iExc, iExcTokens, NewItem.m_SocketOption);	// 1400B37E0
	}
	else if (lpRule->iRewardExc > 0)
	{
		if (g_SocketOptionSystem.IsEnableSocketItem(lpTarget) == true)
		{
			NewItem.m_NewOption = 0;
			NewItem.m_SetOption = 0;

			if (iExcCount > 0)
			{
				memset(NewItem.m_SocketOption, 0xFF, sizeof(NewItem.m_SocketOption));
			}
		}

		if (GetItemKindB(iRewardType) == ITEM_KIND_B_WING_2_5)
		{
			if (GetItemKindB(lpTarget->m_Type) != ITEM_KIND_B_WING_2_5 || lpRule->bResetExcOptions == true)
			{
				NewItem.m_SetOption = 0;
				NewItem.m_NewOption = 0;
				memset(NewItem.m_SocketOption, 0xFF, sizeof(NewItem.m_SocketOption));
				NewItem.m_BonusSocketOption = 0xFF;
			}

			g_WingGradedOption.MakeRandomOptions(iRewardType, NewItem.m_SocketOption, NewItem.m_ExtOption, lpRule->iRewardExc);	// 1404BD830
		}
		else if (GetItemKindA(iRewardType) == ITEM_KIND_A_WING)
		{
			if (GetItemKindA(lpTarget->m_Type) != ITEM_KIND_A_WING || lpRule->bResetExcOptions == true)
			{
				NewItem.m_SetOption = 0;
				NewItem.m_NewOption = 0;
				memset(NewItem.m_SocketOption, 0xFF, sizeof(NewItem.m_SocketOption));
				NewItem.m_BonusSocketOption = 0xFF;
			}

			g_ItemOptionTypeMng.MakeWingExcOptionCount(iRewardType, lpRule->iRewardExc, NewItem.m_NewOption, NewItem.m_SocketOption);	// 1404E0300
		}
		else
		{
			if (GetItemKindA(iRewardType) != GetItemKindA(lpTarget->m_Type) || lpRule->bResetExcOptions == true)
			{
				NewItem.m_NewOption = 0;
				memset(NewItem.m_SocketOption, 0xFF, sizeof(NewItem.m_SocketOption));
				NewItem.m_BonusSocketOption = 0xFF;
			}

			g_ItemOptionTypeMng.MakeExcOptionCount(iRewardType, lpRule->iRewardExc, NewItem.m_NewOption, NewItem.m_SocketOption);	// 1404DF550
		}
	}
	else if (lpRule->iRewardExc == 0)
	{
		if (g_SocketOptionSystem.IsEnableSocketItem(lpTarget) == false)
		{
			NewItem.m_NewOption = 0;
			memset(NewItem.m_SocketOption, 0xFF, sizeof(NewItem.m_SocketOption));
			NewItem.m_BonusSocketOption = 0xFF;
		}
	}
	else if (lpRule->iRewardExc != -1 && lpRule->btRewardSocket != 0)
	{
		if (g_SocketOptionSystem.IsEnableSocketItem(iRewardType) == true)
		{
			if (iExcCount > 0)
			{
				NewItem.m_NewOption = 0;
				NewItem.m_SetOption = 0;
				NewItem.m_BonusSocketOption = 0xFF;
				memset(NewItem.m_SocketOption, 0xFF, sizeof(NewItem.m_SocketOption));
			}

			int iSlots = (g_SocketOptionSystem.IsEnableSocketItem(lpTarget) == true) ? GetItemSocketSlotCount(lpTarget) : 0;	// 1404E4AF0
			int iAdd = (iSlots + lpRule->btRewardSocket <= MAX_SOCKET_OPTION) ? lpRule->btRewardSocket : MAX_SOCKET_OPTION - iSlots;

			for (int n = 0; n < iAdd; n++)
			{
				this->AddSocketSlot(&NewItem);
			}
		}
		else if (g_PentagramSystem.IsKindPentagram(iRewardType) == true || g_PentagramSystem.IsErrtel(iRewardType) == true)
		{
			// dump 140347464: RewardElement 0 / -1 draws one element (1..5) but stores it in the rule (+0x25) instead of the item, so the
			// first item keeps its own and every later one gets that first draw. Ours gives the drawn element to this item for -1 and
			// leaves the rule as loaded; 0 keeps the element of the item (as the first use of the dump)
			if (lpRule->btRewardElement != 0 && lpRule->btRewardElement != 0xFF)
			{
				NewItem.m_BonusSocketOption = lpRule->btRewardElement | 0x10;
			}
			else if (lpRule->btRewardElement == 0xFF)
			{
				NewItem.m_BonusSocketOption = (rand() % 5 + 1) | 0x10;
			}

			BYTE btSocket[MAX_SOCKET_OPTION];

			memset(btSocket, 0xFF, sizeof(btSocket));

			if (g_PentagramSystem.IsKindPentagram(iRewardType) == true)
			{
				if (lpRule->btRewardSocket == 0xFE)
				{
					BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0, 0, 0, 0, 0 };

					g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iRewardType);	// 1405BE340

					for (int i = 0; i < MAX_SOCKET_OPTION; i++)
					{
						btSocket[i] = (btEnableSlot[i] == 1) ? 0xFE : 0xFF;
					}
				}
				else
				{
					// dump 140347538: at least one open slot; the dump fills RewardSocket bytes of the 5 byte buffer, ours at most 5
					int iCount = (lpRule->btRewardSocket == 0xFF) ? 0 : lpRule->btRewardSocket;

					if (iCount < 1)
					{
						iCount = 1;
					}

					if (iCount > MAX_SOCKET_OPTION)
					{
						iCount = MAX_SOCKET_OPTION;
					}

					memset(btSocket, 0xFE, iCount);
				}
			}
			else
			{
				g_PentagramMixSystem.MakeJewelOption(iRewardType, NewItem.m_BonusSocketOption, (BYTE)lpRule->iRewardLevel, btSocket, NewItem.m_BonusSocketOption, 1);	// 1405C30B0
			}

			memcpy(NewItem.m_SocketOption, btSocket, sizeof(NewItem.m_SocketOption));
		}
	}

	NewItem.Convert(iRewardType, NewItem.m_Option1, NewItem.m_Option2, NewItem.m_Option3, NewItem.m_NewOption, NewItem.m_SetOption, NewItem.m_ItemOptionEx,
		NewItem.m_SocketOption, NewItem.m_BonusSocketOption, NewItem.m_PeriodItemOption, CURRENT_DB_VERSION);
	NewItem.m_Level = lpRule->iRewardLevel;

	// dump 140347127: a RewardItemDurability byte (the file's -1 is 255) is the durability, 0 keeps the base durability of the copied item,
	// which is the durability of the old type: ours computes the one of the reward item
	if (lpRule->btRewardDurability != 0)
	{
		NewItem.m_Durability = lpRule->btRewardDurability;
	}
	else
	{
		NewItem.m_Durability = ItemGetDurability(iRewardType, NewItem.m_Level, (NewItem.m_NewOption & 0x7F) != 0, NewItem.m_SetOption);
	}

	gObjInventoryDeleteItem(lpObj->m_Index, iTargetPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iTargetPos, 1);

	BYTE btPos = gObjInventoryInsertItem(lpObj->m_Index, NewItem);

	if (btPos != 0xFF)	// the dump sends the item one also for 0xFF
	{
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btPos);
	}

	g_Log.Add("[JewelUpgrade][%s][%s] Upgrade Success Item (%d) -> (%d) Level %d Exc %d Pos %d", lpObj->AccountID, lpObj->Name, iOldType, iRewardType,
		NewItem.m_Level, NewItem.m_NewOption, btPos);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1406BD6D0 (UseJewel 140347437): the first 0xFF slot becomes 0xFE and the two high bits of that
// slot (m_SetOption 0xC0 / 0x30 / 0x0C / 0x03, m_NewOption 0x30 for the fifth slot) are cleared
void CJewelUpgradeSystem::AddSocketSlot(CItem * lpItem)
{
	for (int i = 0; i < MAX_SOCKET_OPTION; i++)
	{
		if (lpItem->m_SocketOption[i] != 0xFF)
		{
			continue;
		}

		lpItem->m_SocketOption[i] = 0xFE;

		switch (i)
		{
			case 0:
			{
				lpItem->m_SetOption &= 0x3F;
				break;
			}
			case 1:
			{
				lpItem->m_SetOption &= 0xCF;
				break;
			}
			case 2:
			{
				lpItem->m_SetOption &= 0xF3;
				break;
			}
			case 3:
			{
				lpItem->m_SetOption &= 0xFC;
				break;
			}
			case 4:
			{
				lpItem->m_NewOption &= 0xCF;
				break;
			}
		}

		return;
	}
}
