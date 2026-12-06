//////////////////////////////////////////////////////////////////////
// ItemBankDS.cpp
#include "stdafx.h"
#include "ItemBankDS.h"
#include "ServerEngine.h"
#include "winutil.h"

CItemBankDS g_ItemBankDS;

// 140009B90
CItemBankDS::CItemBankDS()
{
}

// 140009BC0
CItemBankDS::~CItemBankDS()
{
}

// 140009C20
BOOL CItemBankDS::Connect()
{
	if ( this->m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (ITEMBANK)");
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_140009CC0: existing ItemBank owner.
// Local correction: Return internal -1 on SQL/Fetch failure; successful empty load remains zero. The native 300-row cap stays.
int CItemBankDS::Load(int iCharacterID, ITEMBANK_INFO* lpInfo)
{
	if (this->m_DBQuery.ExecQuery("EXEC IGC_LoadItemBankInfo %d", iCharacterID) == FALSE)
	{
		this->m_DBQuery.Close();
		return -1;
	}

	int iCount = 0;

	while (true)
	{
		short sResult = this->m_DBQuery.Fetch();

		if (sResult == SQL_NO_DATA)
		{
			break;
		}

		if (sResult != SQL_SUCCESS && sResult != SQL_SUCCESS_WITH_INFO)
		{
			this->m_DBQuery.Close();
			return -1;
		}

		lpInfo[iCount].iBankType = this->m_DBQuery.GetAsInteger("bank_type");
		lpInfo[iCount].iBankLevel = this->m_DBQuery.GetAsInteger("bank_level");
		lpInfo[iCount].iItemCount = this->m_DBQuery.GetAsInteger("cur_item_count");
		iCount++;

		if (iCount >= MAX_ITEMBANK_INFO)
		{
			break;
		}
	}

	this->m_DBQuery.Close();
	return iCount;
}

// 140009D80
void CItemBankDS::Save(int iCharacterID, ITEMBANK_INFO * lpInfo)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveItemBankInfo %d, %d, %d, %d", iCharacterID, lpInfo->iBankType, lpInfo->iBankLevel, lpInfo->iItemCount);
}

// S22 IGC.DataServer_dump.exe sub_14003BC20: existing ItemBank owner.
// Local correction: Validate the physical request and omit an authoritative empty/partial reply after failed loading; wire unchanged.
void GDReqItemBankLoad(int aIndex, PMSG_REQ_ITEMBANK_LOAD* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_REQ_ITEMBANK_LOAD) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFC || lpMsg->h.subcode != 0x00)
	{
		return;
	}

	PMSG_ANS_ITEMBANK_LOAD pMsg{};
	ITEMBANK_INFO Info[MAX_ITEMBANK_INFO];

	memset(Info, 0xFF, sizeof(Info));

	int iCount = g_ItemBankDS.Load(lpMsg->iCharacterID, Info);

	if (iCount < 0)
	{
		return;
	}

	if (iCount > MAX_ITEMBANK_INFO)
	{
		iCount = MAX_ITEMBANK_INFO;
	}

	memcpy(pMsg.m_Info, Info, iCount * sizeof(ITEMBANK_INFO));

	int iPacketSize = offsetof(PMSG_ANS_ITEMBANK_LOAD, m_Info) + iCount * sizeof(ITEMBANK_INFO);

	PHeadSubSetW((LPBYTE)&pMsg, 0xFC, 0x00, iPacketSize);
	pMsg.aIndex = lpMsg->aIndex;
	pMsg.iCharacterID = lpMsg->iCharacterID;
	pMsg.iCount = iCount;

	DataSend(aIndex, (LPBYTE)&pMsg, iPacketSize);
}

// S22 IGC.DataServer_dump.exe sub_14003BD30: existing ItemBank owner.
// Local correction: Check the physical request before passing its fixed payload to the existing fire-and-forget saver.
void GDReqItemBankSave(int aIndex, PMSG_REQ_ITEMBANK_SAVE* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_REQ_ITEMBANK_SAVE) || lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xFC || lpMsg->h.subcode != 0x01)
	{
		return;
	}

	g_ItemBankDS.Save(lpMsg->iCharacterID, &lpMsg->m_Info);
}
