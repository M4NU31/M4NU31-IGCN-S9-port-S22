//////////////////////////////////////////////////////////////////////
// StarterInventory.cpp
#include "stdafx.h"
#include "StarterInventory.h"
#include "QuestInfo.h"
#include "MasteryItem.h"
#include "user.h"
#include "DSProtocol.h"
#include "protocol.h"
#include "TLog.h"
#include "configread.h"
#include "ItemDropControl.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "PentagramMixSystem.h"
#include "PeriodItemEx.h"
#include "MagicDamage.h"
#include "ObjCalCharacter.h"
#include "MasterLevelSkillTreeSystem.h"
#include "SkillTree4th.h"
#include "VipSys.h"
#include "ClassQuestZone.h"
#include "MuunSystem.h"
#include "GameMain.h"
#include "classdef.h"
#include "MonsterSoul.h"
#include "HarmonyOptionRenewal.h"

CStarterInventory g_StarterInventory;

static const char * g_szStarterInvEquipment[MAX_STARTERINV_EQUIPMENT] =
{
	"WeaponRight", "WeaponLeft", "Helm", "Armor", "Pants", "Gloves", "Boots", "Wings", "Helper", "Pendant",
	"RingRight", "RingLeft", "Pentagram", "EarringRight", "EarringLeft"
};

// dump 140498D20: equipment entries 12..14 go to 0xEC..0xEE
static const BYTE g_btStarterInvEquipmentPos[MAX_STARTERINV_EQUIPMENT] =
{
	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, INVENTORY_PENTAGRAM, 237, 238
};

static void StarterInvReadList(const char * szValue, int * lpValues, int iCount)
{
	for (int i = 0; i < iCount; i++)
	{
		lpValues[i] = -1;
	}

	char szTemp[1024];
	strncpy_s(szTemp, szValue, _TRUNCATE);

	char * lpContext = NULL;
	char * lpToken = strtok_s(szTemp, ";", &lpContext);

	for (int i = 0; lpToken != NULL && i < iCount; i++)
	{
		lpValues[i] = atoi(lpToken);
		lpToken = strtok_s(NULL, ";", &lpContext);
	}
}

STARTERINV_CLASS::STARTERINV_CLASS()
{
	this->bEnable = false;
	this->btEvo = 1;
	this->wLevel = 0;
	this->wMasterLevel = 0;
	this->iResets = 0;
	this->bMarlonFirstQuest = false;
	this->bMarlonSecondQuest = false;
	this->bGiantQuest = false;
	this->btGiantMountType = 0;
	this->iZen = 0;
	this->iRuud = 0;
	this->btInventoryExpansion = 0;
	this->wStrength = 0;
	this->wDexterity = 0;
	this->wVitality = 0;
	this->wEnergy = 0;
	this->wCommand = 0;
	this->iFreeStatPts = 0;
	this->iFreeMasterPts3rd = 0;
	this->iFreeMasterPts4th = 0;
	this->iMapNumber = -1;
	this->btStartX = 1;
	this->btEndX = 255;
	this->btStartY = 1;
	this->btEndY = 255;
	memset(this->iEquipment, -1, sizeof(this->iEquipment));
	memset(this->iSkill, -1, sizeof(this->iSkill));
	memset(this->iInventory, -1, sizeof(this->iInventory));
	memset(this->iEventInventory, -1, sizeof(this->iEventInventory));
	memset(this->iMuunInventory, -1, sizeof(this->iMuunInventory));
	memset(this->iBuff, -1, sizeof(this->iBuff));
}

CStarterInventory::CStarterInventory()
{
	this->m_bEnable = false;
}

CStarterInventory::~CStarterInventory()
{
}

// S22 IGC.GameServer_R_dump.exe sub_140496480: Plugins\StarterInventory.xml (ItemList, BuffList, ServerList); the character entries
// are read by virtualized code (140496EF0), their layout is our own
void CStarterInventory::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_mapServer.clear();
	this->m_mapItem.clear();
	this->m_mapBuff.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("StarterInventory");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	for (pugi::xml_node server = main.child("ServerList").child("Server"); server; server = server.next_sibling("Server"))
	{
		int iCode = server.attribute("Code").as_int(-1);

		// dump 140496E08..140496E38: a second default entry (Code -1) is a configuration error: the message box, then the process ends
		// (xor ecx, ecx; call [1408FE338], exit code 0) as the other loaders of the dump do on a broken file
		if (iCode == -1 && this->m_mapServer.find(-1) != this->m_mapServer.end())
		{
			g_Log.MsgBox("[Starter Inventory] Duplicate info for Default Server Inventory (Code -1)");
			ExitProcess(0);
		}

		STARTERINV_SERVER & Server = this->m_mapServer[iCode];

		for (pugi::xml_node character = server.child("Character"); character; character = character.next_sibling("Character"))
		{
			int iClass = character.attribute("Class").as_int(-1);

			// dump 140496ED7 passes only the class to the two %d (server and class); both are given here
			if (iClass < 0 || iClass >= MAX_STARTERINV_CLASS)
			{
				g_Log.MsgBox("[Starter Inventory][Server %d] Invalid Character Class (%d)", iCode, iClass);
				continue;
			}

			STARTERINV_CLASS & Class = Server.Class[iClass];

			Class = STARTERINV_CLASS();
			Class.bEnable = true;
			Class.btEvo = character.attribute("Evo").as_int(1);
			Class.wLevel = character.attribute("Level").as_int(0);
			Class.wMasterLevel = character.attribute("MasterLevel").as_int(0);
			Class.iResets = character.attribute("Resets").as_int(0);
			Class.bMarlonFirstQuest = character.attribute("MarlonFirstQuest").as_bool(false);
			Class.bMarlonSecondQuest = character.attribute("MarlonSecondQuest").as_bool(false);
			Class.bGiantQuest = character.attribute("GiantQuest").as_bool(false);
			Class.btGiantMountType = character.attribute("GiantMountType").as_int(0);
			Class.iZen = character.attribute("Zen").as_int(0);
			Class.iRuud = character.attribute("Ruud").as_int(0);
			Class.btInventoryExpansion = character.attribute("InventoryExpansion").as_int(0);

			if (Class.btInventoryExpansion > 2)
			{
				Class.btInventoryExpansion = 2;
			}

			pugi::xml_node stats = character.child("Stats");

			Class.wStrength = stats.attribute("Strength").as_int(0);
			Class.wDexterity = stats.attribute("Dexterity").as_int(0);
			Class.wVitality = stats.attribute("Vitality").as_int(0);
			Class.wEnergy = stats.attribute("Energy").as_int(0);
			Class.wCommand = stats.attribute("Command").as_int(0);
			Class.iFreeStatPts = stats.attribute("FreeStatPts").as_int(0);
			Class.iFreeMasterPts3rd = stats.attribute("FreeMasterPts3rd").as_int(0);
			Class.iFreeMasterPts4th = stats.attribute("FreeMasterPts4th").as_int(0);

			pugi::xml_node equipment = character.child("Equipment");

			for (int i = 0; i < MAX_STARTERINV_EQUIPMENT; i++)
			{
				Class.iEquipment[i] = equipment.attribute(g_szStarterInvEquipment[i]).as_int(-1);
			}

			StarterInvReadList(character.child("Skills").attribute("List").as_string(""), Class.iSkill, MAX_STARTERINV_SKILL);
			StarterInvReadList(character.child("Inventory").attribute("List").as_string(""), Class.iInventory, MAX_STARTERINV_INVENTORY);
			StarterInvReadList(character.child("EventInventory").attribute("List").as_string(""), Class.iEventInventory, MAX_STARTERINV_EVENT);
			StarterInvReadList(character.child("MuunInventory").attribute("List").as_string(""), Class.iMuunInventory, MAX_STARTERINV_MUUN);
			StarterInvReadList(character.child("Buffs").attribute("List").as_string(""), Class.iBuff, MAX_STARTERINV_BUFF);

			pugi::xml_node location = character.child("Location");

			Class.iMapNumber = location.attribute("MapNumber").as_int(-1);
			Class.btStartX = location.attribute("StartX").as_int(1);
			Class.btEndX = location.attribute("EndX").as_int(255);
			Class.btStartY = location.attribute("StartY").as_int(1);
			Class.btEndY = location.attribute("EndY").as_int(255);

			if (Class.btEndX < Class.btStartX)
			{
				Class.btEndX = Class.btStartX;
			}

			if (Class.btEndY < Class.btStartY)
			{
				Class.btEndY = Class.btStartY;
			}
		}
	}

	for (pugi::xml_node item = main.child("ItemList").child("Item"); item; item = item.next_sibling("Item"))
	{
		STARTERINV_ITEM Item;

		Item.iType = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
		Item.btDurability = item.attribute("Durability").as_int(0);
		Item.btLevel = item.attribute("Level").as_int(0);
		Item.iSkill = item.attribute("Skill").as_int(0);
		Item.iLuck = item.attribute("Luck").as_int(0);
		Item.iOption = item.attribute("Option").as_int(0);
		StarterInvReadList(item.attribute("Exc").as_string(""), Item.iExc, MAX_STARTERINV_EXC);
		Item.iSetItem = item.attribute("SetItem").as_int(0);
		Item.iSocketCount = item.attribute("SocketCount").as_int(0);
		Item.iElement = item.attribute("ElementalItem").as_int(0);
		Item.iDuration = item.attribute("Duration").as_int(0);

		if (Item.btLevel > 15)
		{
			Item.btLevel = 15;
		}

		if (GetItemAttr(Item.iType) == NULL)
		{
			g_Log.MsgBox("[StarterInventory] Item Not Found (ID:%d, ItemID:%d)", item.attribute("ID").as_int(-1), Item.iType);
			continue;
		}

		this->m_mapItem[item.attribute("ID").as_int(-1)] = Item;
	}

	for (pugi::xml_node buff = main.child("BuffList").child("Buff"); buff; buff = buff.next_sibling("Buff"))
	{
		STARTERINV_BUFF Buff;

		Buff.wItemCode = ITEMGET(buff.attribute("ItemType").as_int(0), buff.attribute("ItemIndex").as_int(0));
		Buff.iDuration = buff.attribute("Duration").as_int(0);

		int iID = buff.attribute("ID").as_int(-1);

		// dump 140496D0F..140496D5B: the first entry of an ID is kept, a repeated one is reported
		if (this->m_mapBuff.insert(std::pair<int, STARTERINV_BUFF>(iID, Buff)).second == false)
		{
			g_Log.MsgBox("[Starter Inventory] Duplicate Buff Info Found (ID: %d)", iID);
		}
	}

	g_Log.Add("[Starter Inventory] %s file load OK", szFile);	// dump 140498841
	g_Log.Add("[StarterInventory] Loaded (Enable:%d, Servers:%d, Items:%d, Buffs:%d)", this->m_bEnable, this->m_mapServer.size(), this->m_mapItem.size(), this->m_mapBuff.size());
}

// dump: the settings of this server code, else the general rule (-1)
STARTERINV_CLASS * CStarterInventory::GetClassInfo(BYTE btClass)
{
	if (this->m_bEnable == false || btClass >= MAX_STARTERINV_CLASS)
	{
		return NULL;
	}

	std::map<int, STARTERINV_SERVER>::iterator It = this->m_mapServer.find(g_ConfigRead.server.GetGameServerCode());

	if (It == this->m_mapServer.end())
	{
		It = this->m_mapServer.find(-1);

		if (It == this->m_mapServer.end())
		{
			return NULL;
		}
	}

	STARTERINV_CLASS * lpClass = &It->second.Class[btClass];

	return (lpClass->bEnable == true) ? lpClass : NULL;
}

STARTERINV_ITEM * CStarterInventory::GetItem(int iID)
{
	if (iID == -1)
	{
		return NULL;
	}

	std::map<int, STARTERINV_ITEM>::iterator It = this->m_mapItem.find(iID);

	return (It != this->m_mapItem.end()) ? &It->second : NULL;
}

bool CStarterInventory::IsStarterInventory(BYTE btClass)
{
	return this->GetClassInfo(btClass) != NULL;
}

WORD CStarterInventory::GetLevel(BYTE btClassSkin)
{
	STARTERINV_CLASS * lpClass = this->GetClassInfo(btClassSkin >> 4);

	return (lpClass != NULL) ? lpClass->wLevel : 0;
}

// dump 140498BC0: Evo 2..5 adds the evolution bits; MG, DL, RF and GL start on the second evolution
BYTE CStarterInventory::GetClassSkin(BYTE btClassSkin)
{
	BYTE btClass = btClassSkin >> 4;
	STARTERINV_CLASS * lpClass = this->GetClassInfo(btClass);

	if (lpClass == NULL || lpClass->btEvo < 2)
	{
		return btClassSkin;
	}

	if (btClass <= CLASS_ELF || btClass == CLASS_SUMMONER || btClass >= 8)
	{
		btClassSkin |= 1;
	}

	if (lpClass->btEvo >= 3)
	{
		btClassSkin |= 2;
	}

	if (lpClass->btEvo >= 4)
	{
		btClassSkin |= 4;
	}

	if (lpClass->btEvo >= 5)
	{
		btClassSkin |= 8;
	}

	return btClassSkin;
}

// the item as the file defines it, same generator as CRuudStore::MakeItem
void CStarterInventory::MakeItem(STARTERINV_ITEM * lpData, CItem * lpItem)
{
	int iType = lpData->iType;
	int Option1 = (lpData->iSkill == -1) ? rand() % 2 : lpData->iSkill;
	int Option2 = (lpData->iLuck == -1) ? rand() % 2 : lpData->iLuck;
	int Option3 = (lpData->iOption == -1) ? rand() % (g_ConfigRead.data.common.Is28Opt == true ? 8 : 5) : lpData->iOption;
	BYTE btNewOption = 0;
	BYTE btSetOption = 0;
	BYTE btSocketOption[MAX_SOCKET_OPTION];
	BYTE btMainAttribute = 0;

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));

	// dump 140499913: SetItem -1 (0xFF) a random tier, 1..4 that tier (1406381F0), any other value none
	if (lpData->iSetItem == -1 || lpData->iSetItem == 0xFF)
	{
		btSetOption = gSetItemOption.GenSetOption(iType);
	}
	else if (lpData->iSetItem >= 1 && lpData->iSetItem <= 4)
	{
		btSetOption = gSetItemOption.GenSetOptionByTier(iType, lpData->iSetItem);
	}

	BYTE btLevel = lpData->btLevel;

	if (g_ItemDropControl.MakeBagSpecialOption(lpData->iExc, MAX_STARTERINV_EXC, iType, btSocketOption, lpItem->m_ExtOption, &btMainAttribute) == true)
	{
		// earrings, graded wings, guardians, artifacts and legendary weapons (dump 140498D20)
	}
	else if (g_SocketOptionSystem.IsEnableSocketItem(iType) == true)	// 1404E4A00: SocketCount 1..5 = up to that many slots, else SocketSystem rates
	{
		int iSocketCount = (lpData->iSocketCount >= 1 && lpData->iSocketCount <= MAX_SOCKET_OPTION) ? rand() % lpData->iSocketCount + 1 : g_SocketOptionSystem.GetMakeSocketSlotCount(iType);

		for (int i = 0; i < iSocketCount && i < MAX_SOCKET_OPTION; i++)
		{
			btSocketOption[i] = 0xFE;
		}

		btMainAttribute = 0xFF;
		btSetOption = 0;
		btNewOption = g_ItemDropControl.MakeBagExcOption(lpData->iExc, MAX_STARTERINV_EXC, iType, Option1, Option2, btSocketOption);
	}
	// dump 1404991A4..1404993DB: pentagrams by kind (1405BC520: KindA 25 / KindB 43) and errtels (1405BC610) get the element and
	// their slots / rank 1 option, mithril (1405BC740: 12,144 / 145 / 148) only the element
	else if (g_PentagramSystem.IsKindPentagram(iType) == true || g_PentagramSystem.IsErrtel(iType) == true || g_PentagramSystem.IsMithril(iType) == true)
	{
		btMainAttribute = ((lpData->iElement > 0 && lpData->iElement <= 5) ? lpData->iElement : 1 + rand() % 5) | 0x10;

		if (g_PentagramSystem.IsKindPentagram(iType) == true)	// SocketCount -2 = PentagramOption rates, else that many slots (0 = 1)
		{
			BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0, 0, 0, 0, 0 };

			if (lpData->iSocketCount == -2)
			{
				g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iType);
			}
			else
			{
				memset(btEnableSlot, TRUE, max(1, min(lpData->iSocketCount, MAX_SOCKET_OPTION)));
			}

			for (int i = 0; i < MAX_SOCKET_OPTION; i++)
			{
				btSocketOption[i] = (btEnableSlot[i] == TRUE) ? 0xFE : 0xFF;
			}
		}
		else if (g_PentagramSystem.IsErrtel(iType) == true)
		{
			g_PentagramMixSystem.MakeJewelOption(iType, btMainAttribute, btLevel, btSocketOption, btMainAttribute, 1);	// 1405C30B0
			btLevel = 0;	// dump 1404993D8: always, the level is the one of the rank 1 option
		}
	}
	else
	{
		btNewOption = g_ItemDropControl.MakeBagExcOption(lpData->iExc, MAX_STARTERINV_EXC, iType, Option1, Option2, btSocketOption);
	}

	MakeItemBonusOption(iType, btSocketOption[MASTERY_SOCKET_BONUS_OPTION]);	// dump 140498D20 / 1404996C0 / 14049A3B0: legendary / mastery bonus

	lpItem->m_Level = btLevel;
	lpItem->Convert(iType, Option1, Option2, Option3, btNewOption, btSetOption, 0, btSocketOption, btMainAttribute, 0, CURRENT_DB_VERSION);
	lpItem->m_Level = btLevel;
	lpItem->m_Durability = (lpData->btDurability != 0) ? lpData->btDurability : ItemGetDurability(iType, lpItem->m_Level, btNewOption, btSetOption);
}

// S22 IGC.GameServer_R_dump.exe sub_14049A3B0: with Character.SIC the character list shows the equipment the character will get.
// The 12 equipment items are made (event / muun inventory kinds skipped); when at least one was made the 48 preview bytes are
// rebuilt as the DataServer packs them: 4 bytes per slot = DB item bytes 0, 1, 7 and 9, an empty slot FF FF FF FF (14049AB23..14049AE08)
void CStarterInventory::MakePreview(BYTE btClass, BYTE * lpDbInventory)
{
	STARTERINV_CLASS * lpClass = this->GetClassInfo(btClass);

	if (lpClass == NULL)
	{
		return;
	}

	CItem Item[12];
	int iCount = 0;

	for (int i = 0; i < 12; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iEquipment[i]);

		if (lpData == NULL)
		{
			continue;
		}

		int iKindA = GetItemKindA(lpData->iType);

		if (iKindA == ITEM_KIND_A_EVENT_INVENTORY_ITEM || iKindA == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			continue;
		}

		this->MakeItem(lpData, &Item[i]);
		iCount++;
	}

	if (iCount <= 0)
	{
		return;
	}

	BYTE btDbItem[12 * MAX_DBITEM_INFO];

	ItemByteConvert32(btDbItem, Item, 12);
	memset(lpDbInventory, 0xFF, 12 * 4);

	for (int i = 0; i < 12; i++)
	{
		BYTE * lpDbItem = &btDbItem[i * MAX_DBITEM_INFO];

		if (lpDbItem[0] == 0xFF && (lpDbItem[7] & 0x80) == 0x80 && (lpDbItem[10] & 0xF0) == 0xF0)
		{
			continue;
		}

		lpDbInventory[i * 4 + 0] = lpDbItem[0];
		lpDbInventory[i * 4 + 1] = lpDbItem[1];
		lpDbInventory[i * 4 + 2] = lpDbItem[7];
		lpDbInventory[i * 4 + 3] = lpDbItem[9];
	}
}

// before gObjSetCharacter: stats, money and location go through the normal character load
void CStarterInventory::SetCharacterData(SDHP_DBCHAR_INFORESULT * lpMsg)
{
	if (lpMsg->StarterInventory != 1)
	{
		return;
	}

	STARTERINV_CLASS * lpClass = this->GetClassInfo(lpMsg->Class >> 4);

	if (lpClass == NULL)
	{
		return;
	}

	if (lpClass->iResets > 0)
	{
		lpMsg->resets = lpClass->iResets;
	}

	if (lpClass->iZen > 0)
	{
		lpMsg->Money = lpClass->iZen;
	}

	if (lpClass->iRuud > 0)
	{
		lpMsg->Ruud = lpClass->iRuud;
	}

	if (lpClass->btInventoryExpansion > lpMsg->InventoryExpansion)
	{
		lpMsg->InventoryExpansion = lpClass->btInventoryExpansion;
	}

	// S22 dump gObjSetCharacter 14065E64E..14065E735 (starter flag PlayerData+0x14790): with a start Level the experience is the
	// one of that level, with a start MasterLevel the master level, its experience and the master points are the starter ones.
	// The dump writes gLevelExperience[Level] (14065E68C), the experience of the next level: the first experience gained would
	// level the character up. gLevelExperience[Level - 1] is the start of the level (gObjLevelUp keeps Experience = NextExp =
	// gLevelExperience[Level] when it raises Level), so that value is used
	if (lpClass->wLevel > 0 && lpMsg->Level >= 1 && gLevelExperience != NULL)
	{
		lpMsg->Exp = gLevelExperience[lpMsg->Level - 1];
	}

	// the dump sets table[ML] / table[ML + 1] (cumulative, 14065E6E0 / 14065E70F, read past the table at the top master level);
	// our master experience is per level (CMasterLevelSystem::SetLoadedExp), 0 of table[ML + 1] - table[ML]
	if (lpClass->wMasterLevel > 0 && g_MasterLevelSkillTreeSystem.gMasterExperience != NULL)
	{
		int iMasterLevel = (lpClass->wMasterLevel > g_ConfigRead.data.common.MLUserMaxLevel) ? g_ConfigRead.data.common.MLUserMaxLevel : lpClass->wMasterLevel;

		lpMsg->mLevel = iMasterLevel;
		lpMsg->mlExp = 0;
		lpMsg->mlNextExp = (iMasterLevel < g_ConfigRead.data.common.MLUserMaxLevel) ? g_MasterLevelSkillTreeSystem.gMasterExperience[iMasterLevel + 1] - g_MasterLevelSkillTreeSystem.gMasterExperience[iMasterLevel] : 0;
		lpMsg->mlPoint = lpClass->iFreeMasterPts3rd;	// dump 14065E71E: word +0x34 of the starter data, written with the master level
	}

	if (lpClass->wStrength > 0)
	{
		lpMsg->Str = lpClass->wStrength;
	}

	if (lpClass->wDexterity > 0)
	{
		lpMsg->Dex = lpClass->wDexterity;
	}

	if (lpClass->wVitality > 0)
	{
		lpMsg->Vit = lpClass->wVitality;
	}

	if (lpClass->wEnergy > 0)
	{
		lpMsg->Energy = lpClass->wEnergy;
	}

	if (lpClass->wCommand > 0)
	{
		lpMsg->Leadership = lpClass->wCommand;
	}

	if (lpClass->iFreeStatPts > 0)
	{
		lpMsg->LevelUpPoint = lpClass->iFreeStatPts;
	}

	if (lpClass->iFreeMasterPts4th > 0)
	{
		lpMsg->i4thSkillPoint = lpClass->iFreeMasterPts4th;
	}

	if (lpClass->iMapNumber != -1 && MAX_MAP_RANGE(lpClass->iMapNumber) == TRUE)
	{
		lpMsg->MapNumber = lpClass->iMapNumber;
		lpMsg->MapX = lpClass->btStartX + rand() % (lpClass->btEndX - lpClass->btStartX + 1);
		lpMsg->MapY = lpClass->btStartY + rand() % (lpClass->btEndY - lpClass->btStartY + 1);
	}
}

// after gObjSetCharacter (end of JGGetCharacterInfo)
void CStarterInventory::SetCharacter(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_btStarterInventory != 1)
	{
		return;
	}

	lpObj->m_PlayerData->m_btStarterInventory = 0;	// saved with the character (Character.SIC)

	STARTERINV_CLASS * lpClass = this->GetClassInfo(lpObj->Class);

	if (lpClass == NULL)
	{
		return;
	}

	g_Log.Add("[StarterInventory][%s][%s] Set Starter Inventory (Class:%d)", lpObj->AccountID, lpObj->Name, lpObj->Class);
	this->ClearPending(aIndex);

	// the master level and its points come from SetCharacterData, the quests from SetQuest (inside gObjSetCharacter as the dump)
	this->SetEquipment(lpObj, lpClass);
	this->SetInventory(lpObj, lpClass);
	this->SetSkill(lpObj, lpClass);
	this->SetBuff(lpObj, lpClass);

	// the event and Muun inventories were requested before, their loads give their items (dump 140499E50 / 14049A050)
	lpObj->m_PlayerData->m_btStarterInventoryPending = STARTERINV_PENDING_EVENT | STARTERINV_PENDING_MUUN;
}

// S22 IGC.GameServer_R_dump.exe sub_14065B0F0 (gObjSetCharacter tramo 14065F70E..14065FA5D): with the starter flag
// (PlayerData+0x14790 = Character.SIC) the class quests of the start evolution are cleared (Evo 2: quests 0 / 1, except MG, DL, RF
// and GL that start on the second class; Evo 3: 4..6; Evo 4: 7..9; Evo 5: 10..12), MarlonFirstQuest clears quest 2 (stat points),
// MarlonSecondQuest quest 3 (combo skill) and GiantQuest the quests 13 / 14 with the giant mount: GiantMountType 1..3, else the
// type of the quest reward 208 (VIP rates or 5thQuestArea.xml, 14065F9C8..14065FA1C). Runs after the quest bytes are checked
void CStarterInventory::SetQuest(OBJECTSTRUCT * lpObj)
{
	if (lpObj->m_PlayerData->m_btStarterInventory != 1)
	{
		return;
	}

	STARTERINV_CLASS * lpClass = this->GetClassInfo(lpObj->Class);

	if (lpClass == NULL)
	{
		return;
	}

	if (lpClass->btEvo >= 2 && lpObj->Class != CLASS_MAGUMSA && lpObj->Class != CLASS_DARKLORD && lpObj->Class != CLASS_RAGEFIGHTER && lpObj->Class != CLASS_GROWLANCER)
	{
		g_QuestInfo.SetQuestStateRaw(lpObj, 0, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 1, 2);
	}

	if (lpClass->btEvo >= 3)
	{
		g_QuestInfo.SetQuestStateRaw(lpObj, 4, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 5, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 6, 2);
	}

	if (lpClass->btEvo >= 4)
	{
		g_QuestInfo.SetQuestStateRaw(lpObj, 7, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 8, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 9, 2);
	}

	if (lpClass->btEvo >= 5)
	{
		g_QuestInfo.SetQuestStateRaw(lpObj, 10, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 11, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 12, 2);
	}

	if (lpClass->bMarlonFirstQuest == true)
	{
		g_QuestInfo.SetQuestStateRaw(lpObj, 2, 2);
		lpObj->m_PlayerData->PlusStatQuestClear = true;	// dump PlayerData+0xA875
	}

	if (lpClass->bMarlonSecondQuest == true)
	{
		g_QuestInfo.SetQuestStateRaw(lpObj, 3, 2);
		lpObj->m_PlayerData->ComboSkillquestClear = true;	// dump PlayerData+0xA876
	}

	if (lpClass->bGiantQuest == true)
	{
		g_QuestInfo.SetQuestStateRaw(lpObj, 13, 2);
		g_QuestInfo.SetQuestStateRaw(lpObj, 14, 2);

		BYTE btGiantType = (lpClass->btGiantMountType >= 1 && lpClass->btGiantMountType <= MAX_VIP_GIANT_TYPE) ? lpClass->btGiantMountType : g_5thClassQuest.GetGiantType(lpObj);

		lpObj->m_PlayerData->m_bGiantMountQuest = true;	// dump PlayerData+0x14D14
		lpObj->m_PlayerData->m_btGiantMountGrade = btGiantType;	// +0x14D15
		lpObj->m_PlayerData->m_bGiantMountRide = false;	// +0x14D16
	}
}

void CStarterInventory::ItemCreateRequest(OBJECTSTRUCT * lpObj, int iID, BYTE btPos, bool bLast)
{
	STARTERINV_ITEM * lpData = this->GetItem(iID);

	if (lpData == NULL)
	{
		return;
	}

	STARTERINV_PENDING Pending;

	this->MakeItem(lpData, &Pending.Item);
	Pending.btPos = btPos;
	Pending.bLast = bLast;
	Pending.iDuration = lpData->iDuration;
	Pending.lMuunExpireDate = 0;

	// dump 140499D8F..140499DB2: a Muun with Duration is requested with its expiry date (CPeriodItemEx::GetExpireDate 14043A220,
	// now + Duration) instead of the seconds; the Muun inventory keeps that date (SetPeriod Muuns, gObjMuunInventoryInsertItem)
	if (lpData->iDuration != 0 && g_CMuunSystem.IsMuunItem(Pending.Item.m_Type) == true)
	{
		Pending.lMuunExpireDate = g_PeriodItemEx.GetExpireDate(lpData->iDuration);
	}

	this->m_mapPending[lpObj->m_Index].push_back(Pending);

	CItem & Item = Pending.Item;
	time_t lDuration = (Pending.lMuunExpireDate != 0) ? Pending.lMuunExpireDate : lpData->iDuration;

	ItemCreateEx(lpObj->m_Index, ITEMCREATE_STARTER_INVENTORY, btPos, bLast, Item.m_Type, Item.m_Level, Item.m_Durability, Item.m_Option1, Item.m_Option2, Item.m_Option3,
		lpObj->m_Index, Item.m_NewOption, Item.m_SetOption, lDuration, Item.m_SocketOption, Item.m_BonusSocketOption, Item.m_ExtOption);
}

// dump 140498D20: the wear slots are emptied, then every equipment entry is created on its slot
void CStarterInventory::SetEquipment(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass)
{
	for (int i = 0; i < 12; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE)
		{
			gObjInventoryDeleteItem(lpObj->m_Index, i);
			GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, i, 1);
		}
	}

	int iLast = -1;

	for (int i = 0; i < MAX_STARTERINV_EQUIPMENT; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iEquipment[i]);

		if (lpData != NULL && GetItemKindA(lpData->iType) != ITEM_KIND_A_EVENT_INVENTORY_ITEM && GetItemKindA(lpData->iType) != ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			iLast = i;
		}
	}

	for (int i = 0; i < MAX_STARTERINV_EQUIPMENT; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iEquipment[i]);

		if (lpData == NULL || GetItemKindA(lpData->iType) == ITEM_KIND_A_EVENT_INVENTORY_ITEM || GetItemKindA(lpData->iType) == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			continue;
		}

		// dump 140498D20: the last equipment request carries the "last" flag (the item / period / soul lists and the equipment follow
		// its answer), whatever the inventory entries
		this->ItemCreateRequest(lpObj, lpClass->iEquipment[i], g_btStarterInvEquipmentPos[i], i == iLast);
	}
}

// dump 1404996C0: regular inventory, next free slots; items that do not fit are not added
void CStarterInventory::SetInventory(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass)
{
	int iLast = -1;

	for (int i = 0; i < MAX_STARTERINV_INVENTORY; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iInventory[i]);

		if (lpData != NULL && GetItemKindA(lpData->iType) != ITEM_KIND_A_EVENT_INVENTORY_ITEM && GetItemKindA(lpData->iType) != ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			iLast = i;
		}
	}

	for (int i = 0; i <= iLast; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iInventory[i]);

		if (lpData == NULL || GetItemKindA(lpData->iType) == ITEM_KIND_A_EVENT_INVENTORY_ITEM || GetItemKindA(lpData->iType) == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			continue;
		}

		this->ItemCreateRequest(lpObj, lpClass->iInventory[i], STARTERINV_POS_INVENTORY, false);	// dump 1404996C0: no position, no "last" flag
	}
}

// dump 140499E50: called when the event inventory is loaded
void CStarterInventory::SetEventInventory(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if ((lpObj->m_PlayerData->m_btStarterInventoryPending & STARTERINV_PENDING_EVENT) == 0)
	{
		return;
	}

	lpObj->m_PlayerData->m_btStarterInventoryPending &= ~STARTERINV_PENDING_EVENT;

	STARTERINV_CLASS * lpClass = this->GetClassInfo(lpObj->Class);

	if (lpClass == NULL)
	{
		return;
	}

	int iLast = -1;

	for (int i = 0; i < MAX_STARTERINV_EVENT; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iEventInventory[i]);

		if (lpData != NULL && GetItemKindA(lpData->iType) == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
		{
			iLast = i;
		}
	}

	for (int i = 0; i <= iLast; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iEventInventory[i]);

		if (lpData != NULL && GetItemKindA(lpData->iType) == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
		{
			this->ItemCreateRequest(lpObj, lpClass->iEventInventory[i], STARTERINV_POS_EVENT, i == iLast);
		}
	}
}

// dump 14049A050: called when the Muun inventory is loaded
void CStarterInventory::SetMuunInventory(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if ((lpObj->m_PlayerData->m_btStarterInventoryPending & STARTERINV_PENDING_MUUN) == 0)
	{
		return;
	}

	lpObj->m_PlayerData->m_btStarterInventoryPending &= ~STARTERINV_PENDING_MUUN;

	STARTERINV_CLASS * lpClass = this->GetClassInfo(lpObj->Class);

	if (lpClass == NULL)
	{
		return;
	}

	int iLast = -1;

	for (int i = 0; i < MAX_STARTERINV_MUUN; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iMuunInventory[i]);

		if (lpData != NULL && GetItemKindA(lpData->iType) == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			iLast = i;
		}
	}

	for (int i = 0; i <= iLast; i++)
	{
		STARTERINV_ITEM * lpData = this->GetItem(lpClass->iMuunInventory[i]);

		if (lpData != NULL && GetItemKindA(lpData->iType) == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
		{
			this->ItemCreateRequest(lpObj, lpClass->iMuunInventory[i], STARTERINV_POS_MUUN, i == iLast);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404995A0: skills of the class with the energy check off (gObjMagicAddEnergyCheckOnOff
// sub_14068ED60 0 / 1 around the loop); master (CheckMasterLevelSkill), 4th tree (IsTreeSkill) and side (IsSideSkill) skills
// are not given. The magic list send is local: our SetCharacter runs after gObjSetCharacter, the dump adds them inside it
void CStarterInventory::SetSkill(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass)
{
	bool bAdded = false;

	gObjMagicAddEnergyCheckOnOff(0);

	for (int i = 0; i < MAX_STARTERINV_SKILL; i++)
	{
		int iSkill = lpClass->iSkill[i];

		if (iSkill == -1)
		{
			continue;
		}

		if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(iSkill) != FALSE || g_SkillTree4th.IsTreeSkill(iSkill) == true || g_SkillTree4th.IsSideSkill(iSkill) == true)
		{
			continue;
		}

		if (gObjMagicAdd(lpObj, iSkill, 0) >= 0)
		{
			bAdded = true;
		}
	}

	gObjMagicAddEnergyCheckOnOff(1);

	if (bAdded == true)
	{
		GSProtocol.GCMagicListMultiSend(lpObj, 0);
	}
}

// dump 14049A250: buffs of the BuffList as period buff items
void CStarterInventory::SetBuff(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass)
{
	for (int i = 0; i < MAX_STARTERINV_BUFF; i++)
	{
		if (lpClass->iBuff[i] == -1)
		{
			continue;
		}

		std::map<int, STARTERINV_BUFF>::iterator It = this->m_mapBuff.find(lpClass->iBuff[i]);

		if (It == this->m_mapBuff.end() || It->second.iDuration <= 0)
		{
			continue;
		}

		g_PeriodItemEx.SetPeriodItemInfo(lpObj, It->second.wItemCode, 0, It->second.iDuration);
	}
}

// ItemSerialCreateRecv ITEMCREATE_STARTER_INVENTORY (dump "[StarterInventory][...][ItemSerialCreateRecv]")
void CStarterInventory::ItemCreateResult(SDHP_ITEMCREATERECV * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	std::map<int, std::deque<STARTERINV_PENDING> >::iterator It = this->m_mapPending.find(aIndex);

	if (It == this->m_mapPending.end() || It->second.empty() == true)
	{
		return;
	}

	STARTERINV_PENDING Pending = It->second.front();
	It->second.pop_front();

	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnected(aIndex) == FALSE || lpObj->Type != OBJ_USER)
	{
		return;
	}

	CItem & Item = Pending.Item;

	if (Item.m_Type != (int)lpMsg->Type)	// a request lost with a previous user of the index
	{
		It->second.clear();
		return;
	}

	Item.m_Number = lpMsg->m_Number;

	BYTE btPos = 0xFF;

	if (Pending.btPos == STARTERINV_POS_EVENT)
	{
		btPos = gObjEventInventoryInsertItem(aIndex, Item);
	}
	else if (Pending.btPos == STARTERINV_POS_MUUN)
	{
		btPos = gObjMuunInventoryInsertItem(aIndex, Item, Pending.lMuunExpireDate);
	}
	else if (Pending.btPos == STARTERINV_POS_INVENTORY)
	{
		btPos = gObjInventoryInsertItem(aIndex, Item);
	}
	else
	{
		btPos = gObjInventoryInsertItemPos(aIndex, Item, Pending.btPos, FALSE);

		if (btPos != Pending.btPos)
		{
			btPos = 0xFF;
		}
	}

	BYTE ExOption[MAX_EXOPTION_SIZE];
	ItemIsBufExOption(ExOption, &Item);

	if (Pending.btPos == STARTERINV_POS_INVENTORY || Pending.btPos == STARTERINV_POS_EVENT || Pending.btPos == STARTERINV_POS_MUUN)	// the answers without position
	{
		g_Log.Add("[StarterInventory][%s][%s][ItemSerialCreateRecv][%s] Item:[%s,%d,%d,%d,%d]serial:[%I64d] Dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set:[%d] Pos:[%d]",
			lpObj->AccountID, lpObj->Name, (btPos != 0xFF) ? "SUCCESS" : "FAIL", Item.GetName(), Item.m_Level, Item.m_Option1, Item.m_Option2, Item.m_Option3,
			Item.m_Number, (int)Item.m_Durability, ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], ExOption[6], Item.m_SetOption, btPos);
	}

	// dump ItemSerialCreateRecv 206 (1403C040A..1403C0679). The port keeps the target of each request in its pending queue, the dump
	// reads it back from the answer (+0x31); the flows are the dump's: without position the item goes by ItemKindA to the event (11),
	// Muun (12) or regular inventory and only that item is sent; with a position (equipment) the item gets its period and, out of the
	// wear slots, its item packet, and the answer with the "last" flag (+10) sends the lists after it
	if (Pending.btPos == STARTERINV_POS_EVENT)
	{
		if (btPos != 0xFF)
		{
			GSProtocol.GCEventInvenItemOneSend(aIndex, btPos);	// 140612B90
		}

		return;
	}

	if (Pending.btPos == STARTERINV_POS_MUUN)
	{
		if (btPos != 0xFF)
		{
			GSProtocol.GCMuunInventoryItemOneSend(aIndex, btPos);	// 14060F8B0
		}

		return;
	}

	if (Pending.btPos == STARTERINV_POS_INVENTORY)
	{
		if (btPos != 0xFF)
		{
			if (Pending.iDuration > 0)
			{
				g_PeriodItemEx.SetPeriodItemInfo(lpObj, Item.m_Type, Item.m_Number, Pending.iDuration);	// 1405C4680
			}

			if (ChaosMixGetPetItemType(Item.m_Type) != -1)	// 1406BE960 -> 1403C39B0
			{
				gObjRequestPetItemInfo(aIndex, 0);
			}

			if (g_HarmonyOptionRenewal.IsRenewalItem(&Item) == true)	// 1403433B0 -> 1403CEBC0
			{
				g_HarmonyOptionRenewal.GDReqLoad(aIndex, 0);
			}

			GSProtocol.GCInventoryItemOneSend(aIndex, btPos);	// 1405D21D0
		}

		return;
	}

	if (btPos != 0xFF)
	{
		if (Pending.iDuration > 0)
		{
			g_PeriodItemEx.SetPeriodItemInfo(lpObj, Item.m_Type, Item.m_Number, Pending.iDuration);
		}

		if (btPos >= INVETORY_WEAR_SIZE)	// 1403C05C5
		{
			GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
		}
	}

	g_Log.Add("[StarterInventory][Pos][%s][%s] Item Make InventoryPos %s! (itemtype:%d, count:%d)", lpObj->AccountID, lpObj->Name,
		(btPos != 0xFF) ? "Success" : "Error", Item.m_Type, (int)Item.m_Durability);

	if (Pending.bLast == false)
	{
		return;
	}

	// dump 1403C0629..1403C0674: after the last equipment item the item list, the period list, the soul list and the equipment
	GCItemListSend(aIndex);
	g_PeriodItemEx.OnRequestPeriodItemList(lpObj);
	g_MonsterSoul.GCSendInventoryList(lpObj);
	GSProtocol.GCEquipmentSend(aIndex);
}

void CStarterInventory::ClearPending(int aIndex)
{
	this->m_mapPending.erase(aIndex);
}
