//////////////////////////////////////////////////////////////////////
// LevelUpCompensation.cpp
#include "stdafx.h"
#include "LevelUpCompensation.h"
#include "user.h"
#include "TLog.h"
#include "GremoryCase.h"

CLevelUpCompensation g_LevelUpCompensation;

static time_t CompensationReadDate(const char * szDate)
{
	int iYear = 0, iMonth = 0, iDay = 0, iHour = 0, iMinute = 0;

	if (sscanf(szDate, "%d-%d-%d %d:%d", &iYear, &iMonth, &iDay, &iHour, &iMinute) < 3)
	{
		return 0;
	}

	struct tm tmDate;
	memset(&tmDate, 0, sizeof(tmDate));
	tmDate.tm_year = iYear - 1900;
	tmDate.tm_mon = iMonth - 1;
	tmDate.tm_mday = iDay;
	tmDate.tm_hour = iHour;
	tmDate.tm_min = iMinute;
	tmDate.tm_isdst = -1;
	return mktime(&tmDate);
}

CLevelUpCompensation::CLevelUpCompensation()
{
	this->m_bEnable = false;
	this->m_bIgnoreResets = false;
}

CLevelUpCompensation::~CLevelUpCompensation()
{
}

void CLevelUpCompensation::Load(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Level Up Compensation] Load File Error [%s][%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("LevelUpCompensation");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_bIgnoreResets = main.attribute("IgnoreResets").as_bool(false);
	this->m_vtCompensation.clear();

	for (pugi::xml_node comp = main.child("Compensation"); comp; comp = comp.next_sibling())
	{
		LEVELUP_COMPENSATION Compensation;

		Compensation.iLevel = comp.attribute("Level").as_int(0);
		Compensation.tStart = CompensationReadDate(comp.attribute("StartDate").as_string(""));
		Compensation.tEnd = CompensationReadDate(comp.attribute("EndDate").as_string(""));

		for (int i = 0; i < 16; i++)
		{
			Compensation.btClass[i] = comp.attribute(GetCharacterClassName(i, true)).as_int(0);	// dump 1403478B0: 1406A2E50 short names
		}

		for (pugi::xml_node item = comp.child("Item"); item; item = item.next_sibling())
		{
			LEVELUP_COMPENSATION_ITEM Item;

			Item.btCat = item.attribute("Cat").as_int(0);
			Item.wIndex = item.attribute("Index").as_int(0);
			Item.btLevel = item.attribute("Level").as_int(0);
			Item.btDurability = item.attribute("Durability").as_int(0);
			Compensation.vtItem.push_back(Item);
		}

		this->m_vtCompensation.push_back(Compensation);
	}

	g_Log.Add("[Level Up Compensation] %s file loaded", szFile);
}

void CLevelUpCompensation::LevelUp(int aIndex)
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (this->m_bIgnoreResets == false && (lpObj->m_PlayerData->m_iResets > 0 || lpObj->m_PlayerData->m_iGrandResets > 0))
	{
		return;
	}

	if (lpObj->Class < 0 || lpObj->Class >= 16)
	{
		return;
	}

	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
	time_t tNow = time(NULL);

	for (std::vector<LEVELUP_COMPENSATION>::iterator it = this->m_vtCompensation.begin(); it != this->m_vtCompensation.end(); it++)
	{
		if (it->iLevel != iLevel || it->tStart > tNow || it->tEnd < tNow || it->btClass[lpObj->Class] == 0)
		{
			continue;
		}

		for (std::vector<LEVELUP_COMPENSATION_ITEM>::iterator item = it->vtItem.begin(); item != it->vtItem.end(); item++)
		{
			_stGremoryCaseItem stItem;
			stItem.btStorageType = GC_STORAGE_CHARACTER;
			stItem.btRewardSource = GC_REWARD_EVENT_ITEMS;
			stItem.wItemID = ITEMGET(item->btCat, item->wIndex);
			stItem.btItemLevel = item->btLevel;
			stItem.btItemDurability = item->btDurability;
			g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS));	// dump 140347E5C: the expiry of reward type 17

			g_Log.Add("[Level Up Compensation][%s][%s] Level %d reward item (%d,%d) level %d", lpObj->AccountID, lpObj->Name, iLevel,
				item->btCat, item->wIndex, item->btLevel);
		}
	}
}
