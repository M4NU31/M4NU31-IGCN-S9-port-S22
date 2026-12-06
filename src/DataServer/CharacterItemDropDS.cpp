//////////////////////////////////////////////////////////////////////
// CharacterItemDropDS.cpp
#include "stdafx.h"
#include "CharacterItemDropDS.h"
#include "ExDBSubsystems.h"
#include "ServerEngine.h"
#include "winutil.h"

CCharacterItemDropDS g_CharacterItemDropDS;

// 1400092F0
CCharacterItemDropDS::CCharacterItemDropDS()
{
}

// 140009320
CCharacterItemDropDS::~CCharacterItemDropDS()
{
}

// 140009380
BOOL CCharacterItemDropDS::Connect()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return FALSE;
	}

	if ( this->m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (CHARACTERITEMDROP)");
		return FALSE;
	}

	return TRUE;
}

// 140009430: the GameServers reset the counters of the connected characters, the table is reset
void CCharacterItemDropDS::DailyReset()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	if ( g_Config.UseExDataServer == false )
	{
		return;
	}

	PMSG_CHARACTER_ITEM_DROP_RESET pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x12, sizeof(pMsg));

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( ExDBIsLoggedGameServer(i) == true )
		{
			DataSend(i, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}

	this->m_DBQuery.ExecQuery("EXEC IGC_CharacterItemDropReset");
}

// 1400094D0
int CCharacterItemDropDS::Load(int iCharacterID, CHARACTER_ITEM_DROP_INFO * lpInfo)
{
	int iCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_CharacterItemDropLoad %d", iCharacterID);

	short sqlReturn = this->m_DBQuery.Fetch();

	while ( sqlReturn != SQL_NO_DATA && sqlReturn != SQL_ERROR )
	{
		lpInfo[iCount].iDropID = this->m_DBQuery.GetAsInteger("item_drop_id");
		lpInfo[iCount].iDropCount = this->m_DBQuery.GetAsInteger("item_drop_count");
		iCount++;

		if ( iCount >= MAX_CHARACTER_ITEM_DROP )
		{
			break;
		}

		sqlReturn = this->m_DBQuery.Fetch();
	}

	this->m_DBQuery.Close();
	return iCount;
}

// 140009580
void CCharacterItemDropDS::Save(int iCharacterID, CHARACTER_ITEM_DROP_INFO * lpInfo)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_CharacterItemDropSave %d, %d, %d", iCharacterID, lpInfo->iDropID, lpInfo->iDropCount);
}

// 14003BD50: C1 4E:10 -> C2 4E:10 (entries filled with 0xFF beyond the count, as the dump)
void GDReqCharacterItemDropLoad(int aIndex, PMSG_REQ_CHARACTER_ITEM_DROP_LOAD * lpMsg)
{
	PMSG_ANS_CHARACTER_ITEM_DROP_LOAD pMsg;

	memset(&pMsg, 0, 0x14);
	memset(pMsg.m_Info, 0xFF, sizeof(pMsg.m_Info));

	CHARACTER_ITEM_DROP_INFO Info[MAX_CHARACTER_ITEM_DROP];
	memset(Info, 0xFF, sizeof(Info));

	int iCount = g_CharacterItemDropDS.Load(lpMsg->iCharacterID, Info);

	if ( iCount > MAX_CHARACTER_ITEM_DROP )
	{
		iCount = MAX_CHARACTER_ITEM_DROP;
	}

	memcpy(pMsg.m_Info, Info, iCount * sizeof(CHARACTER_ITEM_DROP_INFO));

	int iSize = 0x14 + iCount * sizeof(CHARACTER_ITEM_DROP_INFO);

	PHeadSubSetW((LPBYTE)&pMsg, 0x4E, 0x10, iSize);
	pMsg.aIndex = lpMsg->aIndex;
	pMsg.iCharacterID = lpMsg->iCharacterID;
	pMsg.iCount = iCount;

	DataSend(aIndex, (LPBYTE)&pMsg, iSize);
}

// 14003BE50: C2 4E:11, one IGC_CharacterItemDropSave per entry
void GDReqCharacterItemDropSave(int aIndex, PMSG_REQ_CHARACTER_ITEM_DROP_SAVE * lpMsg)
{
	for ( int i = 0; i < lpMsg->iCount; i++ )
	{
		g_CharacterItemDropDS.Save(lpMsg->iCharacterID, &lpMsg->m_Info[i]);
	}
}
