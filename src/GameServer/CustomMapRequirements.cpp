//////////////////////////////////////////////////////////////////////
// CustomMapRequirements.cpp
#include "stdafx.h"
#include "CustomMapRequirements.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "GMMng.h"
#include "protocol.h"
#include "zzzitem.h"
#include "MapClass.h"

CCustomMapRequirements g_CustomMapRequirements;

static_assert(sizeof(CUSTOM_MAP_REQUIREMENT) == 24, "CUSTOM_MAP_REQUIREMENT must be 24 bytes");

// local helper: an empty entry (dump 14009E940)
static void ResetMapRequirement(CUSTOM_MAP_REQUIREMENT & Data)
{
	Data.btMapNumber = 0xFF;
	Data.btCoinType = 0xFF;
	Data.iCoinValue = 0;
	Data.sItem = -1;
	Data.btItemLevel = 0;
	Data.iItemCount = 0;
	Data.iRenewTime = 0;
	Data.iMoveGate = -1;
}

CCustomMapRequirements::CCustomMapRequirements()
{
	this->m_bEnabled = false;

	for (int i = 0; i < MAX_CUSTOM_MAP_REQUIREMENTS; i++)
	{
		ResetMapRequirement(this->m_Map[i]);
	}
}

CCustomMapRequirements::~CCustomMapRequirements()
{
}

void CCustomMapRequirements::Clear()
{
	for (int i = 0; i < MAX_CUSTOM_MAP_REQUIREMENTS; i++)
	{
		ResetMapRequirement(this->m_Map[i]);
	}

	g_Log.Add("[CustomMapRequirements] Clear Data");
}

void CCustomMapRequirements::Load(const char * szFile)
{
	this->m_bEnabled = false;
	this->Clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;	// the plugin file is optional: the system stays off
	}

	pugi::xml_node main = file.child("CustomMapRequirements");

	this->m_bEnabled = main.attribute("Enabled").as_bool();
	this->m_strItemReqMsg = main.attribute("ItemReqMsg").as_string("");

	int iCount = 0;

	for (pugi::xml_node map = main.child("Map"); map; map = map.next_sibling())
	{
		int iMapNumber = map.attribute("Number").as_int();

		if ((BYTE)iMapNumber >= MAX_CUSTOM_MAP_REQUIREMENTS)
		{
			g_Log.MsgBox("%s load fail INVALID MAP NUBMER: %d", szFile, (BYTE)iMapNumber);
			this->m_bEnabled = false;
			return;
		}

		if (MAX_MAP_RANGE((BYTE)iMapNumber) == FALSE)	// dump 14009EAF2 (validation in protected code)
		{
			continue;
		}

		CUSTOM_MAP_REQUIREMENT & Data = this->m_Map[(BYTE)iMapNumber];
		int iItem = map.attribute("ItemCat").as_int() * 512 + map.attribute("ItemIndex").as_int();

		Data.btMapNumber = (BYTE)iMapNumber;
		Data.btCoinType = (BYTE)map.attribute("CoinType").as_int();
		Data.iCoinValue = map.attribute("CoinValue").as_int();
		Data.sItem = ((short)iItem < 0) ? -1 : (short)iItem;
		Data.btItemLevel = (BYTE)map.attribute("ItemLevel").as_int();
		Data.iItemCount = map.attribute("ItemCount").as_int();
		Data.iRenewTime = map.attribute("RenewTime").as_int();
		Data.iMoveGate = map.attribute("MoveGate").as_int();
		iCount++;
	}

	g_Log.Add("[CustomMapRequirements] Loaded %d map settings", iCount);
}

// local helper: the map has an entry (dump CGReqMapMove 1405F67B8 / 14009F063)
bool CCustomMapRequirements::IsRequirementMap(int iMapNumber)
{
	return iMapNumber >= 0 && iMapNumber < MAX_CUSTOM_MAP_REQUIREMENTS && this->m_Map[iMapNumber].btMapNumber == iMapNumber;
}

// the coins / zen of the entry, then the items (missing ones show ItemReqMsg with the item name, level and count)
bool CCustomMapRequirements::CheckRequirement(int aIndex, BYTE btMapNumber)
{
	CUSTOM_MAP_REQUIREMENT & Data = this->m_Map[btMapNumber];
	LPOBJ lpObj = &gObj[aIndex];

	if (Data.iCoinValue > 0)
	{
		switch (Data.btCoinType)
		{
			case 0:
			case 1:
				if (cManager.CoinCheck(aIndex, Data.btCoinType, Data.iCoinValue, false) == false)
				{
					return false;
				}
				break;
			case 2:
				if (lpObj->m_PlayerData->Money < Data.iCoinValue)
				{
					return false;
				}
				break;
			default:
				return false;
		}
	}

	if (Data.iItemCount > 0 && gObjGetItemCountInIventory(aIndex, ITEM_GET_TYPE(Data.sItem), ITEM_GET_INDEX(Data.sItem), Data.btItemLevel) < Data.iItemCount)
	{
		MsgOutput(aIndex, (char *)this->m_strItemReqMsg.c_str(), ItemAttribute[Data.sItem].Name, Data.btItemLevel, Data.iItemCount);
		return false;
	}

	return true;
}

void CCustomMapRequirements::ChargeRequirement(int aIndex, BYTE btMapNumber)
{
	CUSTOM_MAP_REQUIREMENT & Data = this->m_Map[btMapNumber];
	LPOBJ lpObj = &gObj[aIndex];

	if (Data.iCoinValue > 0)
	{
		if (Data.btCoinType == 2)
		{
			lpObj->m_PlayerData->Money -= Data.iCoinValue;
			GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
		}
		else
		{
			cManager.CoinCharge(aIndex, Data.btCoinType, Data.iCoinValue, (LPSTR)"CCustomMapRequirements][ChargeRequirement", 0);
		}
	}

	if (Data.iItemCount > 0)
	{
		gObjDeleteItemCount(lpObj, Data.sItem, Data.iItemCount, "CCustomMapRequirements][ChargeRequirement");
	}
}

// the A5:01 timer with the seconds left, stopped at 0
void CCustomMapRequirements::SendTimer(int aIndex, int iSeconds)
{
	GSProtocol.GCEventTimerSend(aIndex, iSeconds * 1000, 0, 0, (iSeconds == 0) ? 1 : 0);
}

// each second in a map of the file the stay time grows; at RenewTime the requirements are charged again or the user goes to
// MoveGate
void CCustomMapRequirements::Run()
{
	if (this->m_bEnabled == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnectedGP(n) == FALSE)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[n];
		BYTE btMapNumber = (BYTE)lpObj->MapNumber;

		if (btMapNumber > MAX_CUSTOM_MAP_REQUIREMENTS)
		{
			g_Log.AddC(TColor::Red, "[%s][%s] INVALID MAP NUMBER %d", lpObj->AccountID, lpObj->Name, btMapNumber);
			continue;
		}

		if (this->IsRequirementMap(lpObj->MapNumber) == false)
		{
			continue;
		}

		CUSTOM_MAP_REQUIREMENT & Data = this->m_Map[btMapNumber];

		lpObj->m_PlayerData->m_iCustomMapStayTime++;

		if (lpObj->m_PlayerData->m_iCustomMapStayTime < Data.iRenewTime)
		{
			this->SendTimer(n, Data.iRenewTime - lpObj->m_PlayerData->m_iCustomMapStayTime);
			continue;
		}

		lpObj->m_PlayerData->m_iCustomMapStayTime = 0;

		if (this->CheckRequirement(n, btMapNumber) == true)
		{
			this->ChargeRequirement(n, btMapNumber);
			this->SendTimer(n, Data.iRenewTime);
		}
		else
		{
			gObjMoveGate(n, Data.iMoveGate);
			this->SendTimer(n, 0);
		}
	}
}
