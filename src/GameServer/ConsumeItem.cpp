//////////////////////////////////////////////////////////////////////
// ConsumeItem.cpp
#include "stdafx.h"
#include "ConsumeItem.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"

CConsumeItem g_ConsumeItem;

CConsumeItem::CConsumeItem()
{
	this->m_bEnable = false;
	this->m_iMaxRewardPoint = 0;
}

CConsumeItem::~CConsumeItem()
{
}

void CConsumeItem::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_mapItem.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node main = file.child("ConsumeItemSystem");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);
	this->m_iMaxRewardPoint = main.attribute("MaxRewardPoint").as_int(1000000);
	this->m_strUseSuccessMsg = main.attribute("UseSuccessMsg").as_string("");
	this->m_strUseFailMessage = main.attribute("UseFailMessage").as_string("");

	if (this->m_bEnable == false)
	{
		return;
	}

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling("Item"))
	{
		this->m_mapItem[ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0))] = item.attribute("RewardPoints").as_int(0);
	}
}

bool CConsumeItem::UseItem(OBJECTSTRUCT * lpObj, int iPos)
{
	if (this->m_bEnable == false || iPos < 0 || iPos >= INVENTORY_SIZE || lpObj->pInventory[iPos].IsItem() == FALSE)
	{
		return false;
	}

	std::map<WORD, int>::iterator It = this->m_mapItem.find(lpObj->pInventory[iPos].m_Type);

	if (It == this->m_mapItem.end())
	{
		return false;
	}

	if (It->second + lpObj->m_PlayerData->m_iCJL > this->m_iMaxRewardPoint)
	{
		MsgOutput(lpObj->m_Index, (char *)this->m_strUseFailMessage.c_str(), this->m_iMaxRewardPoint);
		return false;
	}

	lpObj->m_PlayerData->LevelUpPoint += It->second;
	lpObj->m_PlayerData->m_iCJL += It->second;

	MsgOutput(lpObj->m_Index, (char *)this->m_strUseSuccessMsg.c_str(), It->second);
	GSProtocol.GCLevelUpPointSend(lpObj->m_Index);

	g_Log.Add("[ConsumeItem][%s][%s] Item %d +%d Level Up Points (total %d)", lpObj->AccountID, lpObj->Name, It->first, It->second, lpObj->m_PlayerData->m_iCJL);
	return true;
}

void CConsumeItem::ResetStatRefund(OBJECTSTRUCT * lpObj)
{
	if (lpObj->m_PlayerData->m_iCJL > 0)
	{
		lpObj->m_PlayerData->LevelUpPoint += lpObj->m_PlayerData->m_iCJL;
	}
}
