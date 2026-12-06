//////////////////////////////////////////////////////////////////////
// RealmItemDropDS.cpp
#include "stdafx.h"
#include "RealmItemDropDS.h"
#include "ServerEngine.h"
#include "winutil.h"

CRealmItemDropDS g_RealmItemDropDS;

// 1400533A0
CRealmItemDropDS::CRealmItemDropDS()
{
	this->m_btDayOfMonth = 0xFF;
	this->m_btDayOfWeek = 0xFF;
	this->m_btHour = 0xFF;
	this->m_btMin = 0xFF;
	InitializeCriticalSection(&this->m_cs);
	this->Clear();
}

// 140053490
CRealmItemDropDS::~CRealmItemDropDS()
{
	DeleteCriticalSection(&this->m_cs);
}

// 140053560
BOOL CRealmItemDropDS::Init()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return FALSE;
	}

	if ( this->m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (REALMITEMDROP)");
		return FALSE;
	}

	this->LoadCounts();
	return TRUE;
}

// 140053620
void CRealmItemDropDS::Clear()
{
	this->m_bEnable = false;
	this->m_mapConfig.clear();
	this->m_btDayOfMonth = 0xFF;
	this->m_btDayOfWeek = 0xFF;
	this->m_btHour = 0xFF;
	this->m_btMin = 0xFF;
	this->m_tLastReset = 0;
}

// 1400536B0: ItemDrop_Realm.xml
void CRealmItemDropDS::LoadFile(const char * szFile)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	this->Clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node RealmItemDrop = file.child("RealmItemDrop");

	this->m_bEnable = RealmItemDrop.attribute("Enable").as_bool(true);

	pugi::xml_node ResetTime = RealmItemDrop.child("ResetTime");

	this->m_btDayOfMonth = ResetTime.attribute("DayOfMonth").as_int(0);
	this->m_btDayOfWeek = ResetTime.attribute("DayOfWeek").as_int(0);
	this->m_btHour = ResetTime.attribute("Hour").as_int(0);
	this->m_btMin = ResetTime.attribute("Min").as_int(0);

	pugi::xml_node DropLimit = RealmItemDrop.child("DropLimit");

	for ( pugi::xml_node Item = DropLimit.child("Item"); Item; Item = Item.next_sibling() )
	{
		REALM_ITEM_DROP_INFO Info;

		Info.iDropID = Item.attribute("DropID").as_int(0);
		Info.iCount = Item.attribute("MaxCount").as_int(0);

		this->m_mapConfig.insert(std::pair<int, REALM_ITEM_DROP_INFO>(Info.iDropID, Info));
	}
}

// 1400539E0
void CRealmItemDropDS::LoadCounts()
{
	EnterCriticalSection(&this->m_cs);

	this->m_mapCount.clear();

	this->m_DBQuery.ExecQuery("SELECT item_drop_id, item_drop_count FROM IGC_RealmItemDrop");

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		REALM_ITEM_DROP_INFO Info;

		Info.iDropID = this->m_DBQuery.GetAsInteger("item_drop_id");
		Info.iCount = this->m_DBQuery.GetAsInteger("item_drop_count");

		this->m_mapCount.insert(std::pair<int, REALM_ITEM_DROP_INFO>(Info.iDropID, Info));
	}

	this->m_DBQuery.Close();

	LeaveCriticalSection(&this->m_cs);
}

// 140053B70: reset once at the ResetTime minute (DayOfMonth / DayOfWeek 0xFF = any day)
void CRealmItemDropDS::SecondProc()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	if ( this->m_bEnable == false )
	{
		return;
	}

	time_t tNow = time(NULL);
	tm tmNow;

	localtime_s(&tmNow, &tNow);

	if ( this->m_btDayOfMonth != 0xFF && this->m_btDayOfMonth != tmNow.tm_mday )
	{
		return;
	}

	if ( this->m_btDayOfWeek != 0xFF && this->m_btDayOfWeek != tmNow.tm_wday )
	{
		return;
	}

	if ( this->m_btHour != tmNow.tm_hour || this->m_btMin != tmNow.tm_min )
	{
		return;
	}

	if ( this->m_tLastReset != 0 )
	{
		tm tmLast;

		localtime_s(&tmLast, &this->m_tLastReset);

		if ( tmLast.tm_mday == tmNow.tm_mday && tmLast.tm_wday == tmNow.tm_wday && tmLast.tm_hour == tmNow.tm_hour && tmLast.tm_min == tmNow.tm_min )
		{
			return;
		}
	}

	this->Reset();
	this->m_tLastReset = tNow;
}

// 140053C80
void CRealmItemDropDS::Reset()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	if ( this->m_bEnable == false )
	{
		return;
	}

	EnterCriticalSection(&this->m_cs);

	this->m_mapCount.clear();
	this->m_DBQuery.ExecQuery("EXEC IGC_RealmItemDropReset");

	LeaveCriticalSection(&this->m_cs);
}

// 140053CE0
bool CRealmItemDropDS::CheckDrop(int iDropID)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return false;
	}

	if ( this->m_bEnable == false )
	{
		return false;
	}

	REALM_ITEM_DROP_INFO * lpConfig = this->GetConfig(iDropID);

	if ( lpConfig == NULL )
	{
		return false;
	}

	if ( lpConfig->iCount > 0 )
	{
		REALM_ITEM_DROP_INFO * lpCount = this->GetCount(iDropID);

		if ( lpCount != NULL && lpCount->iCount >= lpConfig->iCount )
		{
			return false;
		}
	}

	this->IncreaseCount(iDropID);
	return true;
}

// 140053D60
void CRealmItemDropDS::IncreaseCount(int iDropID)
{
	EnterCriticalSection(&this->m_cs);

	REALM_ITEM_DROP_INFO * lpConfig = this->GetConfig(iDropID);

	if ( lpConfig != NULL && lpConfig->iCount > 0 )
	{
		int iCount;
		REALM_ITEM_DROP_INFO * lpCount = this->GetCount(iDropID);

		if ( lpCount == NULL )
		{
			REALM_ITEM_DROP_INFO Info;

			Info.iDropID = lpConfig->iDropID;
			Info.iCount = 1;
			iCount = 1;

			this->m_mapCount.insert(std::pair<int, REALM_ITEM_DROP_INFO>(Info.iDropID, Info));
		}
		else
		{
			lpCount->iCount++;
			iCount = lpCount->iCount;
		}

		this->m_DBQuery.ExecQuery("EXEC IGC_RealmItemDropUpdate %d, %d", lpConfig->iDropID, iCount);
	}

	LeaveCriticalSection(&this->m_cs);
}

// 140053E30
REALM_ITEM_DROP_INFO * CRealmItemDropDS::GetConfig(int iDropID)
{
	REALM_ITEM_DROP_INFO * lpInfo = NULL;

	EnterCriticalSection(&this->m_cs);

	std::map<int, REALM_ITEM_DROP_INFO>::iterator it = this->m_mapConfig.find(iDropID);

	if ( it != this->m_mapConfig.end() )
	{
		lpInfo = &it->second;
	}

	LeaveCriticalSection(&this->m_cs);
	return lpInfo;
}

// 140053ED0
REALM_ITEM_DROP_INFO * CRealmItemDropDS::GetCount(int iDropID)
{
	REALM_ITEM_DROP_INFO * lpInfo = NULL;

	EnterCriticalSection(&this->m_cs);

	std::map<int, REALM_ITEM_DROP_INFO>::iterator it = this->m_mapCount.find(iDropID);

	if ( it != this->m_mapCount.end() )
	{
		lpInfo = &it->second;
	}

	LeaveCriticalSection(&this->m_cs);
	return lpInfo;
}

// 14003B790: C1 4E:00 -> C1 4E:00
void GDReqRealmItemDrop(int aIndex, PMSG_REQ_REALM_ITEM_DROP * lpMsg)
{
	PMSG_ANS_REALM_ITEM_DROP pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x00, sizeof(pMsg));

	pMsg.aIndex = lpMsg->aIndex;
	memcpy(pMsg.szName, lpMsg->szName, sizeof(pMsg.szName));
	pMsg.iDropID = lpMsg->iDropID;
	pMsg.btResult = g_RealmItemDropDS.CheckDrop(lpMsg->iDropID);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
