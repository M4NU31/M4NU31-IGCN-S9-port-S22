//////////////////////////////////////////////////////////////////////
// LuckyItemManager.cpp
#include "StdAfx.h"
#include "LargeRand.h"
#include "TLog.h"
#include "ChaosBox.h"
#include "winutil.h"
#include "GameMain.h"
#include "SetItemOption.h"
#include "DSProtocol.h"
#include "LuckyItemManager.h"
#include "configread.h"
#include "ItemOptionTypeMng.h"
#include "ItemDropControl.h"

LuckyItemManager	g_LuckyItemManager;

LuckyItemManager::LuckyItemManager()
{
	this->m_iTicketCnt = 0;
}

LuckyItemManager::~LuckyItemManager()
{

}

int	LuckyItemManager::LoadLuckyItemEquipment(int iType, _LUCKY_ITEM_INFO * pLuckyItemInfo, char * lpszFileName)
{
	int counter									= 0;
	_LUCKY_ITEM_EQUIPMENT * pLuckyItemEquipment = NULL;

	for( int i = 0; i < this->m_iTicketCnt; i++ )
	{
		if( pLuckyItemInfo[i].iItemKind == iType )
		{
			pLuckyItemEquipment = pLuckyItemInfo[i].LuckyItemEquipment;
		}
	}

	if( !pLuckyItemEquipment )
	{
		g_Log.MsgBox("Load LuckyItem Script Error ItemType %d", iType);
		return false;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s File Load Error (%s)", lpszFileName, res.description());
		return false;
	}

	pugi::xml_node main = file.child("LuckyItem");
	pugi::xml_node ticket_list = main.child("TicketItemList");

	for (pugi::xml_node list = ticket_list.child("List"); list; list = list.next_sibling())
	{
		int iListID = list.attribute("ID").as_int();

		if (iListID == iType)
		{
			for (pugi::xml_node item = list.child("Item"); item; item = item.next_sibling())
			{
				if (counter >= MAX_LUCKYINFO_ITEMEQUIPMENT)	// dump 1405017A0 has no bound: guard the 16-entry array
				{
					g_Log.MsgBox("Error - (%s) too many items in List %d (max %d)", lpszFileName, iListID, MAX_LUCKYINFO_ITEMEQUIPMENT);
					break;
				}

				int iType = item.attribute("Cat").as_int();
				int iIndex = item.attribute("Index").as_int();

				pLuckyItemEquipment[counter].iItemNum = ITEMGET(iType, iIndex);
				pLuckyItemEquipment[counter].iSkill = item.attribute("Skill").as_int();
				pLuckyItemEquipment[counter].iLuckOption = item.attribute("Luck").as_int();
				pLuckyItemEquipment[counter].iAddOption = item.attribute("Option").as_int();
				pLuckyItemEquipment[counter].iClass = item.attribute("CharClass").as_int();

				// dump 140501A76..140501E31: the Exc string split by ';', each token by stoi, 9 at most (the rest stays -1)
				char szExc[256];
				char * lpContext = NULL;

				strncpy_s(szExc, item.attribute("Exc").as_string(""), _TRUNCATE);

				for (int i = 0; i < MAX_LUCKYINFO_EXC; i++)
				{
					pLuckyItemEquipment[counter].iExc[i] = -1;
				}

				char * lpToken = strtok_s(szExc, ";", &lpContext);

				for (int i = 0; lpToken != NULL && i < MAX_LUCKYINFO_EXC; i++)
				{
					pLuckyItemEquipment[counter].iExc[i] = atoi(lpToken);
					lpToken = strtok_s(NULL, ";", &lpContext);
				}

				counter++;
			}
		}
	}

	return true;
}

int LuckyItemManager::LoadLuckyItemInfo(char * lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s File Load Error (%s)", lpszFileName, res.description());
		return false;
	}
	
	this->m_iTicketCnt					= 0;
	int iTicketCount					= 0;
	_LUCKY_ITEM_INFO LuckyItemInfo[5];

	pugi::xml_node main = file.child("LuckyItem");
	pugi::xml_node ticket = main.child("TicketSettings");

	for (pugi::xml_node item = ticket.child("Item"); item; item = item.next_sibling())
	{
		int iType = item.attribute("Cat").as_int();
		int iIndex = item.attribute("Index").as_int();

		if (ItemGetNumberMake(iType, iIndex) == -1)
		{
			g_Log.MsgBox("Error: Wrong Item in %s file (Cat: %d Index: %d)", lpszFileName, iType, iIndex);
			continue;
		}

		if (iTicketCount >= 5)	// local LuckyItemInfo[5]
		{
			g_Log.MsgBox("Error: %s file - too many tickets (max 5)", lpszFileName);
			break;
		}

		LuckyItemInfo[iTicketCount].iItemNum = ITEMGET(iType, iIndex);
		LuckyItemInfo[iTicketCount].iItemKind = item.attribute("ListID").as_int();

		iTicketCount++;
		this->m_iTicketCnt = iTicketCount;
	}

	pugi::xml_node ticket_list = main.child("TicketItemList");

	for (pugi::xml_node list = ticket_list.child("List"); list; list = list.next_sibling())
	{
		int iListID = list.attribute("ID").as_int();

		if (!this->LoadLuckyItemEquipment(iListID, LuckyItemInfo, lpszFileName))
		{
			g_Log.MsgBox("Error - (%s) LoadLuckyItemEquipment fail (ListID: %d)", lpszFileName, iListID);
			return false;
		}
	}

	pugi::xml_node item_level = main.child("ItemLevelDrawSettings");

	for (pugi::xml_node list = item_level.child("List"); list; list = list.next_sibling())
	{
		int iListID = list.attribute("ID").as_int() - 1;

		if (iListID < 0 || iListID >= 5)
		{
			g_Log.MsgBox("Error: %s file - wrong List ID (%d)", lpszFileName, list.attribute("ID").as_int());
			continue;
		}

		int iCount = 0;

		for (pugi::xml_node item = list.child("Item"); item && iCount < MAX_LUCKYINFO_LEVELRATE; item = item.next_sibling())
		{
			LuckyItemInfo[iListID].ItemLevelRate[iCount].iLevel = item.attribute("Level").as_int();
			LuckyItemInfo[iListID].ItemLevelRate[iCount].iRate = item.attribute("SuccessRate").as_int();
			iCount++;
		}
	}

	pugi::xml_node item_option = main.child("ItemOptionDrawSettings");

	for (pugi::xml_node list = item_option.child("List"); list; list = list.next_sibling())
	{
		int iListID = list.attribute("ID").as_int() - 1;

		if (iListID < 0 || iListID >= 5)
		{
			g_Log.MsgBox("Error: %s file - wrong List ID (%d)", lpszFileName, list.attribute("ID").as_int());
			continue;
		}

		int iCount = 0;

		for (pugi::xml_node option = list.child("Option"); option && iCount < 7; option = option.next_sibling())
		{
			LuckyItemInfo[iListID].iAddOpt3Rate[iCount] = option.attribute("SuccessRate").as_int();
			iCount++;
		}
	}

	pugi::xml_node set_option = main.child("SetItemDrawSettings");

	for (pugi::xml_node list = set_option.child("List"); list; list = list.next_sibling())
	{
		int iListID = list.attribute("ID").as_int() - 1;

		if (iListID < 0 || iListID >= 5)
		{
			g_Log.MsgBox("Error: %s file - wrong List ID (%d)", lpszFileName, list.attribute("ID").as_int());
			continue;
		}

		LuckyItemInfo[iListID].iAddSetOptRate[0] = list.attribute("TierI").as_int();
		LuckyItemInfo[iListID].iAddSetOptRate[1] = list.attribute("TierII").as_int();
	}

	pugi::xml_node smelt_option = main.child("SmeltDrawSettings");

	for (pugi::xml_node list = smelt_option.child("List"); list; list = list.next_sibling())
	{
		int iListID = list.attribute("ID").as_int() - 1;

		if (iListID < 0 || iListID >= 5)
		{
			g_Log.MsgBox("Error: %s file - wrong List ID (%d)", lpszFileName, list.attribute("ID").as_int());
			continue;
		}

		int iCount = 0;

		for (pugi::xml_node option = list.child("Range"); option && iCount < MAX_LUCKYINFO_SMELTRATE; option = option.next_sibling())
		{
			LuckyItemInfo[iListID].SmeltRate[iCount].iMinDurab = option.attribute("MinDurability").as_int();
			LuckyItemInfo[iListID].SmeltRate[iCount].iMaxDurab = option.attribute("MaxDurability").as_int();
			LuckyItemInfo[iListID].SmeltRate[iCount].iSmeltRate = option.attribute("SmeltRate").as_int();
			iCount++;
		}
	}

	this->AddLuckyItemInfo(LuckyItemInfo, iTicketCount);
	return true;
}

void LuckyItemManager::AddLuckyItemInfo(_LUCKY_ITEM_INFO * pLuckyItemInfo, int iItemCnt)
{
	for( int i = 0; i < iItemCnt; i++ )
	{
		int iIndexID = pLuckyItemInfo[i].iItemNum;
		this->m_Map_LuckyItemInfo[iIndexID] = pLuckyItemInfo[i];
	}
}

_LUCKY_ITEM_INFO * LuckyItemManager::GetLuckyItemInfo(int iItemNum)
{
	std::map<int, _LUCKY_ITEM_INFO>::iterator Iter = this->m_Map_LuckyItemInfo.find(iItemNum);
	
	if( Iter == this->m_Map_LuckyItemInfo.end() )
	{
		return NULL;
	}
	
	return &Iter->second;
}

_LUCKY_ITEM_INFO * LuckyItemManager::GetCharClassLuckyItemInfo(int iItemNum, int iCharClass)
{
	if( iItemNum < 0 )
	{
		return NULL;
	}
	
	_LUCKY_ITEM_INFO * pLuckyItemInfo = this->GetLuckyItemInfo(iItemNum);
	
	if( !pLuckyItemInfo )
	{
		return NULL;
	}
	
	for( int i = 0; i < MAX_LUCKYINFO_ITEMEQUIPMENT; i++ )
	{
		if( pLuckyItemInfo->LuckyItemEquipment[i].iClass == iCharClass )
		{
			return pLuckyItemInfo;
		}
	}
	
	return NULL;
}

_LUCKY_ITEM_EQUIPMENT * LuckyItemManager::GetLuckyItemEquipment(_LUCKY_ITEM_INFO *const pLuckyItemInfo, int iCharClass)
{
	if( !pLuckyItemInfo )
	{
		return NULL;
	}
	
	for( int i = 0; i < MAX_LUCKYINFO_ITEMEQUIPMENT; i++ )
	{
		if( pLuckyItemInfo->LuckyItemEquipment[i].iClass == iCharClass )
		{
			return &pLuckyItemInfo->LuckyItemEquipment[i];
		}
	}
	
	return NULL;
}

int LuckyItemManager::IsLuckyItemTicket(int iItemNum)
{
	if( iItemNum < 0 )
	{
		return false;
	}
	
	std::map<int, _LUCKY_ITEM_INFO>::iterator Iter = this->m_Map_LuckyItemInfo.find(iItemNum);
	
	if( Iter == this->m_Map_LuckyItemInfo.end() )
	{
		return false;
	}
	
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140502BD0: an item code out of 0..0x2BFF is not lucky; an item of the ItemList Type 4
// (ITEMTYPE_LUCKY) is lucky without being listed in a lucky item info
int LuckyItemManager::IsLuckyItemEquipment(int iItemNum)
{
	if( iItemNum < 0 || iItemNum >= ITEMGET(22,0) )
	{
		return false;
	}

	if( ItemAttribute[iItemNum].ItemCategory == ITEMTYPE_LUCKY )
	{
		return true;
	}

	for( std::map<int, _LUCKY_ITEM_INFO>::iterator Iter = this->m_Map_LuckyItemInfo.begin(); Iter != this->m_Map_LuckyItemInfo.end(); Iter++ )
	{
		_LUCKY_ITEM_INFO * pLuckyItemInfo = &Iter->second;
		
		for( int i = 0; i < MAX_LUCKYINFO_ITEMEQUIPMENT; i++ )
		{
			if( pLuckyItemInfo->LuckyItemEquipment[i].iItemNum == iItemNum )
			{
				return true;
			}
		}
	}
	
	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140502C90 (GambleLuckyItemSmelting 140503EA6): the smelting rates of the lucky item
// info that lists the item, NULL for an item code out of 0..0x2BFF or not listed
_SMELT_RATE * LuckyItemManager::GetSmeltingRateInfo(int iItemNum)
{
	if( iItemNum < 0 || iItemNum >= ITEMGET(22, 0) )	// dump 140502C93: unsigned item code > 0x2BFF
	{
		return NULL;
	}
	
	for( std::map<int, _LUCKY_ITEM_INFO>::iterator Iter = this->m_Map_LuckyItemInfo.begin(); Iter != this->m_Map_LuckyItemInfo.end(); Iter++ )
	{
		_LUCKY_ITEM_INFO * pLuckyItemInfo = &Iter->second;
		
		for( int i = 0; i < MAX_LUCKYINFO_ITEMEQUIPMENT; i++ )
		{
			if( pLuckyItemInfo->LuckyItemEquipment[i].iItemNum == iItemNum )
			{
				return pLuckyItemInfo->SmeltRate;
			}
		}
	}
	
	return false;
}

// S22 70:00 (dump LuckyItemManager::LuckyItemTicketExchange_2): the ticket is used from the inventory, result
// 0 ok, 1 no 4x4 space, 2 not a ticket of the class, 4 error
BYTE LuckyItemManager::LuckyItemTicketExchange(LPOBJ lpObj, int iPos)
{
	_LUCKY_ITEM_INFO * pLuckyItemInfo				= 0;
	_ITEM_LEVEL_RATE * pItemLevelRandRate			= 0;
	_LUCKY_ITEM_EQUIPMENT * pLuckyItemEquipment		= 0;
	int * piAddSetOptRate							= NULL;

	if( !CheckInventoryEmptySpace(lpObj, 4, 4) )
	{
		g_Log.Add("[LuckyItem] - Fail - Not Empty Inventory [%s][%s] CharClass[%d]", lpObj->AccountID, lpObj->Name, lpObj->Class);
		return 1;
	}

	if( lpObj->pInventory[iPos].IsItem() == FALSE || this->IsLuckyItemTicket(lpObj->pInventory[iPos].m_Type) == FALSE )
	{
		return 2;
	}

	pLuckyItemInfo = this->GetCharClassLuckyItemInfo(lpObj->pInventory[iPos].m_Type, lpObj->Class);

	if( pLuckyItemInfo == NULL )
	{
		g_Log.Add("[LuckyItem] - Can Not be Exchanged [%s][%s] CharClass[%d] ItemNum[%d] ItemName[%s]", lpObj->AccountID, lpObj->Name, lpObj->Class,
			lpObj->pInventory[iPos].m_Type, ItemAttribute[lpObj->pInventory[iPos].m_Type].Name);
		return 2;
	}

	g_Log.Add("[LuckyItem] - Exchange Start");

	pItemLevelRandRate	= pLuckyItemInfo->ItemLevelRate;
	pLuckyItemEquipment = this->GetLuckyItemEquipment(pLuckyItemInfo, lpObj->Class);
	piAddSetOptRate	= pLuckyItemInfo->iAddSetOptRate;
	
	if( pLuckyItemEquipment == 0 || pItemLevelRandRate == 0 || piAddSetOptRate == 0)
	{
		g_Log.Add("[LuckyItem] --- Error --- [%s][%s] CharClass[%d] ItemNum[%d] ItemName[%s]", lpObj->AccountID, lpObj->Name, lpObj->Class,
			lpObj->pInventory[iPos].m_Type, ItemAttribute[lpObj->pInventory[iPos].m_Type].Name);
		return 4;
	}

	gObjInventoryDeleteItem(lpObj->m_Index, iPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 0);

	this->CreateLuckyItem(lpObj, pLuckyItemInfo, pLuckyItemEquipment, 235);	// dump 14050312D: to the inventory (235), not the chaos box
	return 0;
}

// the lucky item of the ticket for the class with the options of LuckyItem*.xml (level, skill, luck, additional option rates,
// excellent option, set option), created as the chaos mix result (0xFF, dump 140503713) or to the inventory (235, the inventory
// exchange 140502D30)
void LuckyItemManager::CreateLuckyItem(LPOBJ lpObj, _LUCKY_ITEM_INFO * pLuckyItemInfo, _LUCKY_ITEM_EQUIPMENT * pLuckyItemEquipment, BYTE btMapNumber)
{
	_ITEM_LEVEL_RATE * pItemLevelRandRate	= pLuckyItemInfo->ItemLevelRate;
	int * piAddSetOptRate					= pLuckyItemInfo->iAddSetOptRate;
	int Type			= 0;
	BYTE level			= 0;
	BYTE dur			= 0xFF;
	BYTE Op1			= 0;
	BYTE Op2			= 0;
	BYTE Op3			= 0;
	BYTE ExOption		= 0;
	int SetOption		= 0;

	Type		= pLuckyItemEquipment->iItemNum;
	SetOption	= gSetItemOption.LuckyItemGenSetOption(Type, piAddSetOptRate);
	level		= this->GambleGetLevel(pItemLevelRandRate, lpObj->m_Index);

	// dump 1405034FB..1405036FB: the dump compares the Skill / Luck / Option dwords with 0xFF / 0xFE, so the file's -1 / -2 never match:
	// it sends skill and luck 0xFF and the option 0xFE capped to the maximum. Ours reads -1 / -2 as the file describes (random 50 %,
	// random option, option by the ItemOptionDrawSettings rates)
	int iOption1 = (pLuckyItemEquipment->iSkill == -1) ? rand() % 2 : pLuckyItemEquipment->iSkill;
	int iOption2 = (pLuckyItemEquipment->iLuckOption == -1) ? rand() % 2 : pLuckyItemEquipment->iLuckOption;
	BYTE SocketOption[MAX_SOCKET_OPTION];

	memset(SocketOption, 0xFF, sizeof(SocketOption));

	if (pLuckyItemEquipment->iExc[0] != -1)	// dump 140503568: MakeBagExcOption 1404E1890 with the Exc tokens
	{
		ExOption = g_ItemDropControl.MakeBagExcOption(pLuckyItemEquipment->iExc, MAX_LUCKYINFO_EXC, Type, iOption1, iOption2, SocketOption);
	}

	Op1 = (BYTE)iOption1;
	Op2 = (BYTE)iOption2;

	DWORD dwOptionTemp = GetLargeRand() % 1000000;

	if (pLuckyItemEquipment->iAddOption == -1)
	{
		Op3 = rand() % 7;
	}
	else if (pLuckyItemEquipment->iAddOption != -2)
	{
		Op3 = pLuckyItemEquipment->iAddOption;
	}
	else
	{
		if( dwOptionTemp <= pLuckyItemInfo->iAddOpt3Rate[0] )
		{
			Op3 = 0;
		}
		
		else if( dwOptionTemp <= (pLuckyItemInfo->iAddOpt3Rate[0] + pLuckyItemInfo->iAddOpt3Rate[1]) )
		{
			Op3 = 1;
		}
		
		else if (dwOptionTemp <= (pLuckyItemInfo->iAddOpt3Rate[0] + pLuckyItemInfo->iAddOpt3Rate[1] + pLuckyItemInfo->iAddOpt3Rate[2]))
		{
			Op3 = 2;
		}
		
		else if (dwOptionTemp <= (pLuckyItemInfo->iAddOpt3Rate[0] + pLuckyItemInfo->iAddOpt3Rate[1] + pLuckyItemInfo->iAddOpt3Rate[2] + pLuckyItemInfo->iAddOpt3Rate[3]))
		{
			Op3 = 3;
		}

		else if (dwOptionTemp <= (pLuckyItemInfo->iAddOpt3Rate[0] + pLuckyItemInfo->iAddOpt3Rate[1] + pLuckyItemInfo->iAddOpt3Rate[2] + pLuckyItemInfo->iAddOpt3Rate[3] + pLuckyItemInfo->iAddOpt3Rate[4]))
		{
			Op3 = 4;
		}

		else if (dwOptionTemp <= (pLuckyItemInfo->iAddOpt3Rate[0] + pLuckyItemInfo->iAddOpt3Rate[1] + pLuckyItemInfo->iAddOpt3Rate[2] + pLuckyItemInfo->iAddOpt3Rate[3] + pLuckyItemInfo->iAddOpt3Rate[4] + pLuckyItemInfo->iAddOpt3Rate[5]))
		{
			Op3 = 5;
		}

		else if (dwOptionTemp <= (pLuckyItemInfo->iAddOpt3Rate[0] + pLuckyItemInfo->iAddOpt3Rate[1] + pLuckyItemInfo->iAddOpt3Rate[2] + pLuckyItemInfo->iAddOpt3Rate[3] + pLuckyItemInfo->iAddOpt3Rate[4] + pLuckyItemInfo->iAddOpt3Rate[5] + pLuckyItemInfo->iAddOpt3Rate[6]))
		{
			Op3 = 6;
		}

		else
		{
			Op3 = 7;
		}
	}

	BYTE btMaxOption = (g_ConfigRead.data.common.Is28Opt == true) ? 7 : 4;	// dump 1405036E8: 1404EBA30, the option is capped (ours forced 4)

	if (Op3 > btMaxOption)
	{
		Op3 = btMaxOption;
	}

	ItemSerialCreateSend(lpObj->m_Index, btMapNumber, 0, 0, Type, level, dur, Op1, Op2, Op3, lpObj->m_Index, ExOption, SetOption, 0, SocketOption, 0);
	
	int	tmpSetOption = 0;
	
	if( (SetOption & 0x01) != 0 )
	{
		tmpSetOption = 1;
	}
	else if( (SetOption & 0x02) != 0 )
	{
		tmpSetOption = 2;
	}
	
	char szSetItemName[48] = { 0 };
	strcpy(szSetItemName, gSetItemOption.GetSetOptionName(Type, tmpSetOption));
	strcat(szSetItemName, ItemAttribute[pLuckyItemEquipment->iItemNum].Name);
	g_Log.Add("[LuckyItem] - Exchange End [%s][%s][%d] ItemName[%s] ItemNum[%d] Level[%d] Dur[%d] skill[%d] luck[%d] option[%d] ExOpt[%d] SetOption[%d]",
		lpObj->AccountID, lpObj->Name, lpObj->Class, szSetItemName, Type, level, dur, Op1, Op2, Op3, ExOption, SetOption);
}

// dump 140503330 (LuckyItemManager::LuckyItemTicketExchange): chaos mix 51, one lucky ticket of the class in the chaos box and nothing
// else (32), a 4x4 space in the inventory (0xF1); the item comes as the chaos mix result
void LuckyItemManager::LuckyItemTicketExchange(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	if( !CheckInventoryEmptySpace(lpObj, 4, 4) )
	{
		g_Log.Add("[LuckyItem] - Fail - Not Empty Inventory [%s][%s] CharClass[%d]", lpObj->AccountID, lpObj->Name, lpObj->Class);
		pMsg.Result = CB_NOT_ENOUGH_EMPTY_SPACE;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	_LUCKY_ITEM_INFO * pLuckyItemInfo	= NULL;
	int iTicketCount					= 0;
	int iInvalidCount					= 0;
	int iPos							= -1;

	for( int n = 0; n < CHAOS_BOX_SIZE; n++ )
	{
		if( lpObj->pChaosBox[n].IsItem() == FALSE )
		{
			continue;
		}

		pLuckyItemInfo = this->GetCharClassLuckyItemInfo(lpObj->pChaosBox[n].m_Type, lpObj->Class);
		iPos = n;

		if( pLuckyItemInfo != NULL )
		{
			iTicketCount++;
		}
		else
		{
			iInvalidCount++;
		}
	}

	if( iPos == -1 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	CItem * lpTicket = &lpObj->pChaosBox[iPos];

	if( iTicketCount != 1 || iInvalidCount != 0 )
	{
		g_Log.Add("[LuckyItem] - Can Not be Exchanged [%s][%s] CharClass[%d] ItemNum[%d] ItemName[%s]", lpObj->AccountID, lpObj->Name, lpObj->Class,
			lpTicket->m_Type, ItemAttribute[lpTicket->m_Type].Name);
		pMsg.Result = 32;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	g_MixSystem.LogChaosItem(lpObj, "[LuckyItem] Item Exchange");
	g_Log.Add("[LuckyItem] - Exchange Start");

	_LUCKY_ITEM_EQUIPMENT * pLuckyItemEquipment = this->GetLuckyItemEquipment(pLuckyItemInfo, lpObj->Class);

	if( pLuckyItemEquipment == NULL )
	{
		g_Log.Add("[LuckyItem] --- Error --- [%s][%s] CharClass[%d] ItemNum[%d] ItemName[%s]", lpObj->AccountID, lpObj->Name, lpObj->Class,
			lpTicket->m_Type, ItemAttribute[lpTicket->m_Type].Name);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	this->CreateLuckyItem(lpObj, pLuckyItemInfo, pLuckyItemEquipment, 0xFF);
	gObjInventoryCommit(lpObj->m_Index);
}

BYTE LuckyItemManager::GambleGetLevel(_ITEM_LEVEL_RATE * pItemLevelRandRate, int iIndex)
{
	BYTE level			= 0;
	long dwRandRate		= GetLargeRand() % 1000000;
	long dwLevelTemp	= 0;
	
	for( int i = 0; i < MAX_LUCKYINFO_LEVELRATE; i++ )
	{
		dwLevelTemp += pItemLevelRandRate[i].iRate;
		
		if( dwRandRate <= dwLevelTemp )
		{
			level = pItemLevelRandRate[i].iLevel;
			break;
		}
	}
	
	return level;
}

// S22 70:01 (dump 1405039E0): smelting of a lucky item from the inventory into Jewel of Extension (14,160), result
// 0 ok, 1 failed (the item is lost), 2 not a lucky item
BYTE LuckyItemManager::LuckyItemSmelting(LPOBJ lpObj, int iPos)
{
	if( lpObj->pInventory[iPos].IsItem() == FALSE || this->IsLuckyItemEquipment(lpObj->pInventory[iPos].m_Type) == FALSE )
	{
		return 2;
	}

	g_Log.Add("[LuckyItemSmelting] - Smelting Start");

	int bGambleLuckyItemSmelting = this->GambleLuckyItemSmelting(lpObj->pInventory[iPos].m_Type, (int)lpObj->pInventory[iPos].m_Durability);
	this->GDReqLuckyItemDelete(lpObj->pInventory[iPos].m_Type, lpObj->pInventory[iPos].m_Number, lpObj->m_Index);

	gObjInventoryDeleteItem(lpObj->m_Index, iPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 0);

	if( !bGambleLuckyItemSmelting )
	{
		g_Log.Add("[LuckyItem][Smelt Item Mix] Mix Fail [%s][%s] ", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,505), lpObj->m_Index, 0x01);
		return 1;
	}

	int Type = ITEMGET(14, 160);
	ItemSerialCreateSend(lpObj->m_Index, 235, 0, 0, Type, 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);	// dump 140503AF2: to the inventory (235), durability of the kind

	g_Log.Add("[LuckyItem][Smelt Item Mix] Mix Success [%s][%s] ItemName[%s] ItemNum[%d]", lpObj->AccountID, lpObj->Name, ItemAttribute[Type].Name, Type);
	GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,504), lpObj->m_Index, 0x01);
	return 0;
}

// dump 140503BC0 (LuckyItemManager::LuckyItemSmelting): chaos mix 52, one lucky item in the chaos box and nothing else; the smelting
// rate of its durability makes a Jewel of Extension (14,160) as the chaos mix result, else the box is lost (texts 504 / 505)
void LuckyItemManager::LuckyItemSmelting(LPOBJ lpObj)
{
	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg.h, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	lpObj->ChaosLock = TRUE;

	int iLuckyCount		= 0;
	int iInvalidCount	= 0;
	int iPos			= -1;

	for( int n = 0; n < CHAOS_BOX_SIZE; n++ )
	{
		if( lpObj->pChaosBox[n].IsItem() == FALSE )
		{
			continue;
		}

		if( this->IsLuckyItemEquipment(lpObj->pChaosBox[n].m_Type) != FALSE )
		{
			iLuckyCount++;
			iPos = n;
		}
		else
		{
			iInvalidCount++;
		}
	}

	if( iLuckyCount != 1 || iInvalidCount != 0 || iPos == -1 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	g_Log.Add("[LuckyItemSmelting] - Smelting Start");
	g_MixSystem.LogChaosItem(lpObj, "[LuckyItem] Item Smelting");

	CItem * lpItem = &lpObj->pChaosBox[iPos];
	int bGambleLuckyItemSmelting = this->GambleLuckyItemSmelting(lpItem->m_Type, (int)lpItem->m_Durability);
	this->GDReqLuckyItemDelete(lpItem->m_Type, lpItem->m_Number, lpObj->m_Index);

	if( bGambleLuckyItemSmelting )
	{
		int Type = ITEMGET(14, 160);
		ItemSerialCreateSend(lpObj->m_Index, 0xFF, 0, 0, Type, 0, 0, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);
		g_Log.Add("[LuckyItem][Smelt Item Mix] Mix Success [%s][%s] ItemName[%s] ItemNum[%d] Level[%d] Dur[%d] skill[%d] luck[%d] option[%d] ExOpt[%d]",
			lpObj->AccountID, lpObj->Name, ItemAttribute[Type].Name, Type, 0, 0, 0, 0, 0, 0);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,504), lpObj->m_Index, 0x01);
		return;
	}

	g_MixSystem.ChaosBoxInit(lpObj);
	GSProtocol.GCUserChaosBoxSend(lpObj, 0);
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	g_Log.Add("[LuckyItem][Smelt Item Mix] Mix Fail [%s][%s] ", lpObj->AccountID, lpObj->Name);
	GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,505), lpObj->m_Index, 0x01);
	lpObj->ChaosLock = FALSE;
}

int LuckyItemManager::GambleLuckyItemSmelting(int iItemNum, int iDur)
{
	int iRandRate			= 0;
	_SMELT_RATE * SmeltRate = this->GetSmeltingRateInfo(iItemNum);

	if (SmeltRate == NULL)	// dump 140503EAE: no lucky item info, no smelting
	{
		return false;
	}

	for( int i = 0; i < MAX_LUCKYINFO_SMELTRATE; i++ )
	{
		if( iDur <= SmeltRate[i].iMaxDurab && iDur >= SmeltRate[i].iMinDurab )
		{
			iRandRate = SmeltRate[i].iSmeltRate;
			break;
		}
	}
	
	int iRand = rand() % 100;
	g_Log.Add("[LuckyItem] - Gamble Smelting iRand %d iRandRate %d Dur %d", iRand, iRandRate, iDur);
	
	if( iRand < iRandRate )
	{
		return true;
	}

	return false;
}

int LuckyItemManager::GetLuckyItemDurabilityTime()
{
	return g_ConfigRead.data.common.LuckyItemDurabilityTime;
}

BYTE LuckyItemManager::GetLevel(int iMinLv, int iMaxLv)
{
	if( iMinLv == iMaxLv )
	{
		return iMinLv;
	}
	
	int sub		= iMaxLv - iMinLv + 1;
	int level	= rand() % sub + iMinLv;
	
	return level;
}

int LuckyItemManager::LuckyItemRepaire(OBJECTSTRUCT * lpObj, int source, int target)
{
	int iAddDur = 255;
	
	if( source < 0 || source > MAIN_INVENTORY_SIZE-1 )
	{
		return false;
	}
	
	if( target < 0 || target > MAIN_INVENTORY_SIZE-1 )
	{
		return false;
	}
	
	if( !lpObj->pInventory[source].IsItem() || !lpObj->pInventory[target].IsItem() )
	{
		return false;
	}
	
	CItem * LuckyItemEquipment	= &lpObj->pInventory[target];
	int	bLuckyItemEquipment		= this->IsLuckyItemEquipment(LuckyItemEquipment->m_Type);
	
	if( !bLuckyItemEquipment )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,506), lpObj->m_Index, 1);
		g_Log.Add("[LuckyItem][RepaireItemUsed] - Fail - Not LuckyItem Equipment [%s][%s] Serial[%I64d]",
			lpObj->AccountID, lpObj->Name, LuckyItemEquipment->m_serial);
		return false;
	}
	
	if( LuckyItemEquipment->m_Durability == 0.0f )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,507), lpObj->m_Index, 1);
		g_Log.Add("[LuckyItem][RepaireItemUsed] - Fail - Durability Zero [%s][%s] Serial[%I64d]",
			lpObj->AccountID, lpObj->Name, LuckyItemEquipment->m_serial);
		return false;
	}
	
	if( ItemAttribute[LuckyItemEquipment->m_Type].Durability < LuckyItemEquipment->m_Durability )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,508), lpObj->m_Index, 1);
		g_Log.Add("[LuckyItem][RepaireItemUsed] - Fail - Equipment Full Durability [%s][%s] Serial[%I64d]",
			lpObj->AccountID, lpObj->Name, LuckyItemEquipment->m_serial);
		return false;
	}
	
	if( ItemAttribute[LuckyItemEquipment->m_Type].Durability >= LuckyItemEquipment->m_Durability + 255.0f )
	{
		LuckyItemEquipment->m_Durability += 255.0f;
	}
	else
	{
		LuckyItemEquipment->m_Durability = ItemAttribute[LuckyItemEquipment->m_Type].Durability;
	}
	
	GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,509), lpObj->m_Index, 1);
	g_Log.Add("[LuckyItem][RepaireItemUsed] - Success - [%s][%s] Serial[%I64d]",
		lpObj->AccountID, lpObj->Name, LuckyItemEquipment->m_serial);
	
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1405041C0 (-> sub_1405041F0, D0:22): the dump reads the CItem byte +8 (m_serial, the
// "has serial" flag) as the serial, so the row gets serial 0/1 and never matches the D0:23 delete / D0:24 save that use
// m_Number. Original defect not reproduced: the real item serial m_Number is sent
// S22 IGC.GameServer_R_dump.exe sub_1405041C0: code, serial and small durability of the item to sub_1405041F0.
// Original defect not reproduced: the dump passes the byte CItem+0x8 (m_serial) as the serial instead of m_Number (+0x0),
// so the DataServer row would not match the item; ours sends m_Number, the serial GDReqLuckyItemInsert2nd (1405042A0) and
// GDReqLuckyItemDelete use for the same item.
int LuckyItemManager::GDReqLuckyItemInsert(CItem * pItem, int iObjIndex)
{
	WORD wItemCode			= pItem->m_Type;
	UINT64 Serial			= pItem->m_Number;
	WORD wDurabilitySmall	= pItem->m_DurabilitySmall;
	
	return this->GDReqLuckyItemInsert(wItemCode, Serial, wDurabilitySmall, iObjIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1405041F0: C1 D0:22 0x30 bytes (DBNumber, 11 byte name, code +0x18, serial +0x20,
// small durability +0x28) to the DataServer
int LuckyItemManager::GDReqLuckyItemInsert(short wItemCode, UINT64 Serial, short wDurabilitySmall, int iObjIndex)
{
	LPOBJ lpObj = &gObj[iObjIndex];
	PMSG_REQ_LUCKYITEM_INSERT pMsg;
	
	pMsg.dwUserGuid	= lpObj->DBNumber;
	memcpy(pMsg.szCharName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	pMsg.LuckyItemDBInfo.wItemCode			= wItemCode;
	pMsg.LuckyItemDBInfo.Serial			= Serial;
	pMsg.LuckyItemDBInfo.wDurabilitySmall	= wDurabilitySmall;
	
	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x22, sizeof(PMSG_REQ_LUCKYITEM_INSERT));
	wsDataCli.DataSend((char *)&pMsg, pMsg.head.size);
	return true;
}

void LuckyItemManager::GDReqLuckyItemInsert2nd(int iObjIndex)
{
	int	iItemType[5];
	
	LPOBJ lpObj		= &gObj[iObjIndex];
	iItemType[0]	= 2;
	iItemType[1]	= 3;
	iItemType[2]	= 4;
	iItemType[3]	= 5;
	iItemType[4]	= 6;
	int iItemCnt	= 0;
	
	PMSG_REQ_LUCKYITEM_INSERT_2ND pMsg;
	
	for( int i = 0; i < 5; i++ )
	{
		CItem pItem = lpObj->pInventory[iItemType[i]];
		
		if( this->IsLuckyItemEquipment(pItem.m_Type) )
		{
			pMsg.LuckyItemDBInfo[iItemCnt].Serial			= pItem.m_Number;
			pMsg.LuckyItemDBInfo[iItemCnt].wDurabilitySmall	= pItem.m_DurabilitySmall;
			pMsg.LuckyItemDBInfo[iItemCnt].wItemCode		= pItem.m_Type;
			iItemCnt++;
		}
	}
	
	pMsg.btItemCnt	= iItemCnt;
	pMsg.dwUserGuid	= lpObj->DBNumber;
	memcpy(pMsg.szCharName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	
 	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x24, sizeof(PMSG_REQ_LUCKYITEM_INSERT_2ND));
 	wsDataCli.DataSend((LPSTR)&pMsg, pMsg.head.size);
}

void LuckyItemManager::GDReqLuckyItemDelete(short wItemCode, UINT64 Serial, int iObjIndex)
{
	LPOBJ lpObj = &gObj[iObjIndex];
	PMSG_REQ_LUCKYITEM_DELETE pMsg;
	
	pMsg.wUserIndex = lpObj->m_Index;
	memcpy(pMsg.szCharName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	pMsg.wItemCode	= wItemCode;
	pMsg.Serial	= Serial;
	
	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x23, sizeof(PMSG_REQ_LUCKYITEM_DELETE));
	wsDataCli.DataSend((char *)&pMsg, pMsg.head.size);
	
	g_Log.Add("[LuckyItem] GDReqLuckyItemDelete [%s][%s] ItemCode[%d] Serial[%I64d]",
		lpObj->AccountID, lpObj->Name, wItemCode, Serial);
}

void LuckyItemManager::DGAnsLuckyItemList(PMSG_ANS_LUCKYITEM_SELECT * lpRecv)
{
	BYTE iItemCnt	= lpRecv->btItemCnt;
	WORD iObjIndex	= lpRecv->wUserIndex;

	if( iItemCnt <= 0 )
	{
		return;
	}
	
	if( !ObjectMaxRange(iObjIndex) || !gObjIsConnected(iObjIndex) )
	{
		return;
	}
	
	BYTE * iDeleteItemList = new BYTE[iItemCnt];
	memset(iDeleteItemList, 0, iItemCnt);
	PMSG_LUCKYITME_DB_INFO LuckyItemList[45];
	memcpy(LuckyItemList, &lpRecv[1], iItemCnt * sizeof(PMSG_LUCKYITME_DB_INFO));
	
	for( int iInven = 0; iInven < MAIN_INVENTORY_SIZE; iInven++ )
	{
		if( gObj[iObjIndex].pInventory[iInven].IsItem() )
		{
			CItem * pItem = &gObj[iObjIndex].pInventory[iInven];

			for( int i = 0; i < iItemCnt; i++ )
			{
				if( pItem->m_Type == LuckyItemList[i].wItemCode 
					&& pItem->m_Number == LuckyItemList[i].Serial )
				{
					pItem->m_DurabilitySmall = LuckyItemList[i].wDurabilitySmall;
					iDeleteItemList[i]		= 1;
					break;
				}
			}
		}
	}
	
	for( int j = 0; j < iItemCnt; j++ )
	{
		if( iDeleteItemList[j] == 0 )
		{
			this->GDReqLuckyItemDelete(LuckyItemList[j].wItemCode, LuckyItemList[j].Serial, iObjIndex);
		}
	}

	delete[] iDeleteItemList;
}

void LuckyItemManager::GDReqLuckyItemSelect(OBJECTSTRUCT * lpObj)
{
	PMSG_REQ_LUCKYITEM_SELECT pMsg;
	
	pMsg.wUserIndex = lpObj->m_Index;
	memcpy(pMsg.chCharacterName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	
	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x20, sizeof(PMSG_REQ_LUCKYITEM_SELECT));
	wsDataCli.DataSend((char *)&pMsg, pMsg.head.size);
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

