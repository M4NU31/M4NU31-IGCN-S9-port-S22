//////////////////////////////////////////////////////////////////////
// MonsterSoul_DS.cpp
#include "stdafx.h"
#include "MonsterSoul_DS.h"
#include "ExDBSubsystems.h"
#include "ServerEngine.h"
#include "winutil.h"

MonsterSoul_DS g_MonsterSoulDS;

// 140056BD0
MonsterSoul_DS::MonsterSoul_DS()
{
	this->m_WeekInfo.i64NextResetTime = 0;
	memset(this->m_WeekInfo.iMonsterType, 0xFF, sizeof(this->m_WeekInfo.iMonsterType));
	this->m_bLoaded = false;
	this->m_iWeeklyPurchasesNumber = 0;
	this->m_iResetDay = 0;
	this->m_iResetHour = 0;
	this->m_iResetMinute = 0;
	this->m_iResetSecond = 0;
	memset(this->m_Converter, 0, sizeof(this->m_Converter));
}

// 140056C60 / 140056CA0
MonsterSoul_DS::~MonsterSoul_DS()
{
}

// 140056CC0
void MonsterSoul_DS::Init()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	if ( this->m_DB.Connect() == FALSE )
	{
		return;
	}

	this->LoadWeekInfo();
}

// 140056D00: MonsterSoulConversion.xml
void MonsterSoul_DS::LoadFile(const char * szFile)
{
	for ( int n = 0; n < MAX_MONSTERSOUL_LEVEL; n++ )
	{
		this->m_Converter[n].iLevel = -1;
		this->m_Converter[n].iItemCode = -1;
		this->m_Converter[n].iReqSoulNumber = 0;

		for ( int i = 0; i < MAX_MONSTERSOUL_AREA; i++ )
		{
			this->m_Converter[n].m_Area[i].iID = -1;
			this->m_Converter[n].m_Area[i].iMapNumber = -1;
			this->m_Converter[n].m_Area[i].iMonsterIndex = -1;
			this->m_Converter[n].m_Area[i].iReqSoulNumber = 0;
			this->m_Converter[n].m_Area[i].iDropRate = 0;
		}
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node MonsterSoulConversion = file.child("MonsterSoulConversion");

	this->m_iWeeklyPurchasesNumber = MonsterSoulConversion.attribute("WeeklyPurchasesNumber").as_int(3);

	pugi::xml_node WeeklyReset = MonsterSoulConversion.child("WeeklyReset");

	this->m_iResetDay = WeeklyReset.attribute("Day").as_int(4);
	this->m_iResetHour = WeeklyReset.attribute("Hour").as_int(10);
	this->m_iResetMinute = WeeklyReset.attribute("Minute").as_int(30);
	this->m_iResetSecond = WeeklyReset.attribute("Second").as_int(0);

	pugi::xml_node ConverterSettings = MonsterSoulConversion.child("ConverterSettings");

	for ( pugi::xml_node Converter = ConverterSettings.child("Converter"); Converter; Converter = Converter.next_sibling() )
	{
		int iLevel = Converter.attribute("Level").as_int(0);

		if ( iLevel < 1 || iLevel > MAX_MONSTERSOUL_LEVEL )
		{
			continue;
		}

		MONSTERSOUL_CONVERTER_INFO * lpConverter = &this->m_Converter[iLevel - 1];

		lpConverter->iLevel = iLevel;
		lpConverter->iItemCode = Converter.attribute("Cat").as_int(0) * 512 + Converter.attribute("Index").as_int(0);
		lpConverter->iReqSoulNumber = Converter.attribute("ReqSoulNumber").as_int(0);
	}

	pugi::xml_node MonsterSettings = MonsterSoulConversion.child("MonsterSettings");

	for ( pugi::xml_node Converter = MonsterSettings.child("Converter"); Converter; Converter = Converter.next_sibling() )
	{
		int iLevel = Converter.attribute("Level").as_int(0);
		MONSTERSOUL_CONVERTER_INFO * lpConverter = this->GetConverter(iLevel);

		if ( lpConverter == NULL )
		{
			g_Log.MsgBox("[MonsterSoul] Error - Not found config for %d level converter", iLevel);
			continue;
		}

		for ( pugi::xml_node Area = Converter.child("Area"); Area; Area = Area.next_sibling() )
		{
			int iID = Area.attribute("ID").as_int(0);

			if ( (unsigned int)iID >= MAX_MONSTERSOUL_AREA )
			{
				continue;
			}

			MONSTERSOUL_AREA_INFO * lpArea = &lpConverter->m_Area[iID];

			lpArea->iID = iID;
			lpArea->iMapNumber = Area.attribute("MapNumber").as_int(0);
			lpArea->iMonsterIndex = Area.attribute("MonsterIndex").as_int(0);
			lpArea->iReqSoulNumber = Area.attribute("ReqSoulNumber").as_int(0);
			lpArea->iDropRate = Area.attribute("DropRate").as_int(0);
		}
	}
}

// 1400572E0: week of the database, a new one when the table is empty
void MonsterSoul_DS::LoadWeekInfo()
{
	if ( this->m_DB.LoadWeekInfo(&this->m_WeekInfo) == false )
	{
		this->InitWeekInfo();
		this->m_DB.SaveWeekInfo(&this->m_WeekInfo);
	}

	this->m_bLoaded = true;
}

// 140057340: ReqSoulNumber different areas at random (rand() % 50, only areas of the converter) for each level
void MonsterSoul_DS::InitWeekInfo()
{
	this->m_WeekInfo.i64NextResetTime = 0;
	memset(this->m_WeekInfo.iMonsterType, 0xFF, sizeof(this->m_WeekInfo.iMonsterType));

	this->m_WeekInfo.i64NextResetTime = this->GetNextResetTime();

	for ( int iLevel = 1; iLevel <= MAX_MONSTERSOUL_LEVEL; iLevel++ )
	{
		MONSTERSOUL_CONVERTER_INFO * lpConverter = this->GetConverter(iLevel);

		if ( lpConverter == NULL )
		{
			g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[MonsterSoul][Error] InitWeekInfo Not found config for %d level converter!!!", iLevel);
			continue;
		}

		int * lpType = this->m_WeekInfo.iMonsterType[iLevel - 1];
		int iCount = 0;

		while ( iCount < lpConverter->iReqSoulNumber )
		{
			int iID = rand() % MAX_MONSTERSOUL_AREA;
			bool bFound = false;

			for ( int i = 0; i < MAX_MONSTERSOUL_AREA; i++ )
			{
				if ( lpConverter->m_Area[i].iID == iID )
				{
					bFound = true;
					break;
				}
			}

			if ( bFound == false )
			{
				continue;
			}

			bool bUsed = false;

			for ( int i = 0; i < MAX_MONSTERSOUL_WEEK_MONSTER; i++ )
			{
				if ( lpType[i] == iID )
				{
					bUsed = true;
					break;
				}
			}

			if ( bUsed == true )
			{
				continue;
			}

			int iSlot = -1;

			for ( int i = 0; i < MAX_MONSTERSOUL_WEEK_MONSTER; i++ )
			{
				if ( lpType[i] == -1 )
				{
					iSlot = i;
					break;
				}
			}

			if ( iSlot == -1 )
			{
				// original defect, guarded: the dump (140057340) loops forever here when ReqSoulNumber > 4 (no free slot); the port stops
				break;
			}

			lpType[iSlot] = iID;
			iCount++;
		}
	}
}

// 1400577B0
bool MonsterSoul_DS::GetWeekInfo(MONSTERSOUL_WEEK_INFO * lpInfo)
{
	if ( this->m_bLoaded == false )
	{
		return false;
	}

	memcpy(lpInfo, &this->m_WeekInfo, sizeof(MONSTERSOUL_WEEK_INFO));
	return true;
}

// 1400577F0: new week at NextResetTime, broadcast 4D:00 to every GameServer and reset of the buy limit
void MonsterSoul_DS::SecondProc()
{
	if ( this->m_bLoaded == false )
	{
		return;
	}

	if ( g_Config.UseExDataServer == false )
	{
		return;
	}

	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	if ( time(NULL) < this->m_WeekInfo.i64NextResetTime )
	{
		return;
	}

	this->InitWeekInfo();
	this->m_DB.SaveWeekInfo(&this->m_WeekInfo);

	SDHP_MONSTERSOUL_WEEK_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x00, sizeof(pMsg));
	pMsg.btResult = 1;
	pMsg.btReset = 1;
	memcpy(&pMsg.m_WeekInfo, &this->m_WeekInfo, sizeof(pMsg.m_WeekInfo));

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		tagSERVER_ENGINE * lpServer = g_ServerMng.GetServer(i);

		if ( lpServer->m_Index == -1 || lpServer->m_Type != ST_EXDATASERVER )
		{
			continue;
		}

		DataSend(i, (LPBYTE)&pMsg, pMsg.h.size);
	}

	this->m_DB.SetBuyLimit(this->m_iWeeklyPurchasesNumber);
}

// 140057940
MONSTERSOUL_CONVERTER_INFO * MonsterSoul_DS::GetConverter(int iLevel)
{
	for ( int i = 0; i < MAX_MONSTERSOUL_LEVEL; i++ )
	{
		if ( this->m_Converter[i].iLevel == iLevel )
		{
			return &this->m_Converter[i];
		}
	}

	return NULL;
}

// 140057980: next WeeklyReset day (tm_wday) at Hour:Minute:Second, starting from tomorrow
time_t MonsterSoul_DS::GetNextResetTime()
{
	time_t tNow = time(NULL);
	tm tmTime;

	localtime_s(&tmTime, &tNow);

	tmTime.tm_hour = this->m_iResetHour;
	tmTime.tm_min = this->m_iResetMinute;
	tmTime.tm_sec = this->m_iResetSecond;

	time_t tNext;
	tm tmNext;

	do
	{
		tmTime.tm_mday++;
		tNext = mktime(&tmTime);
		localtime_s(&tmNext, &tNext);
	}
	while ( tmNext.tm_wday != this->m_iResetDay );

	return tNext;
}

// 14003B690: C1 4D:00 -> C1 4D:00 (result 0 when the week is not loaded)
void GDReqMonsterSoulWeekInfo(int aIndex, PMSG_REQ_MONSTERSOUL_WEEK_INFO * lpMsg)
{
	SDHP_MONSTERSOUL_WEEK_INFO pMsg;
	MONSTERSOUL_WEEK_INFO WeekInfo;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x00, sizeof(pMsg));

	WeekInfo.i64NextResetTime = 0;
	memset(WeekInfo.iMonsterType, 0xFF, sizeof(WeekInfo.iMonsterType));

	if ( g_MonsterSoulDS.GetWeekInfo(&WeekInfo) == false )
	{
		pMsg.btResult = 0;
	}
	else
	{
		pMsg.btResult = 1;
		pMsg.btReset = 0;
		memcpy(&pMsg.m_WeekInfo, &WeekInfo, sizeof(pMsg.m_WeekInfo));
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
