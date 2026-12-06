//////////////////////////////////////////////////////////////////////
// CustomBuffSystem.cpp
#include "stdafx.h"
#include "CustomBuffSystem.h"
#include "user.h"
#include "TLog.h"
#include "BuffEffectSlot.h"
#include "giocp.h"
#include "winutil.h"

CCustomBuffSystem g_CustomBuffSystem;

static_assert(sizeof(CUSTOM_BUFF_RANGE) == 24, "CUSTOM_BUFF_RANGE must be 24 bytes");
static_assert(sizeof(PMSG_CUSTOM_BUFF_INFO) == 28, "PMSG_CUSTOM_BUFF_INFO must be 28 bytes");

CCustomBuffSystem::CCustomBuffSystem()
{
	this->m_bEnabled = false;
	this->m_iApplicationType = 0;
}

CCustomBuffSystem::~CCustomBuffSystem()
{
}

// dump 1402D3F30
void CCustomBuffSystem::Load(const char * szFile)
{
	this->m_bEnabled = false;
	this->m_vtRange.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;	// the plugin file is optional: the system stays off
	}

	pugi::xml_node main = file.child("CustomBuffSystem");

	this->m_bEnabled = main.attribute("Enabled").as_bool();
	this->m_iApplicationType = main.attribute("ApplicationType").as_int();

	for (pugi::xml_node range = main.child("Range"); range; range = range.next_sibling())
	{
		CUSTOM_BUFF_RANGE Data;

		Data.iMin = range.attribute("Min").as_int();
		Data.iMax = range.attribute("Max").as_int();
		Data.iDmgIncPvP = range.attribute("DmgIncPVP").as_int();
		Data.iDmgIncPvE = range.attribute("DmgIncPVE").as_int();
		Data.iDefInc = range.attribute("DefInc").as_int();
		Data.iHPInc = range.attribute("HPInc").as_int();
		this->m_vtRange.push_back(Data);
	}

	g_Log.Add("[CustomBuffSystem] Loaded %d ranges", (int)this->m_vtRange.size());
}

// dump 1402D4200 (from gObjCalCharacter 14057CF7F): the first range of the value, its increases on the user, the packet and the
// mark; out of every range the increases are 0
void CCustomBuffSystem::Apply(int aIndex)
{
	if (this->m_bEnabled == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iValue = (this->m_iApplicationType == 0) ? lpObj->Level + lpObj->m_PlayerData->MasterLevel : lpObj->m_PlayerData->m_iResets;

	for (size_t i = 0; i < this->m_vtRange.size(); i++)
	{
		CUSTOM_BUFF_RANGE * lpRange = &this->m_vtRange[i];

		if (iValue < lpRange->iMin || iValue > lpRange->iMax)
		{
			continue;
		}

		lpObj->m_PlayerData->m_iCustomBuffRange = i;
		lpObj->m_PlayerData->m_iCustomBuffDefInc = lpRange->iDefInc;
		lpObj->m_PlayerData->m_iCustomBuffDmgIncPvP = lpRange->iDmgIncPvP;
		lpObj->m_PlayerData->m_iCustomBuffDmgIncPvE = lpRange->iDmgIncPvE;
		lpObj->m_PlayerData->m_iCustomBuffHPInc = lpRange->iHPInc;

		this->SendInfo(aIndex, i);

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MUBLUE_MINIMUMVITALITY) == FALSE)
		{
			gObjAddBuffEffect(lpObj, BUFFTYPE_MUBLUE_MINIMUMVITALITY, 0, 0, 0, 0, -10);
		}

		return;
	}

	lpObj->m_PlayerData->m_iCustomBuffDefInc = 0;
	lpObj->m_PlayerData->m_iCustomBuffDmgIncPvP = 0;
	lpObj->m_PlayerData->m_iCustomBuffDmgIncPvE = 0;
	lpObj->m_PlayerData->m_iCustomBuffHPInc = 0;
}

// dump 1402D4370
void CCustomBuffSystem::SendInfo(int aIndex, int iRange)
{
	CUSTOM_BUFF_RANGE * lpRange = &this->m_vtRange[iRange];
	PMSG_CUSTOM_BUFF_INFO pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xB6, sizeof(pMsg));
	pMsg.iMin = lpRange->iMin;
	pMsg.iMax = lpRange->iMax;
	pMsg.iDmgIncPvP = lpRange->iDmgIncPvP;
	pMsg.iDmgIncPvE = lpRange->iDmgIncPvE;
	pMsg.iDefInc = lpRange->iDefInc;
	pMsg.iHPInc = lpRange->iHPInc;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}
