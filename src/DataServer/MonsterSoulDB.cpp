//////////////////////////////////////////////////////////////////////
// MonsterSoulDB.cpp
#include "stdafx.h"
#include "MonsterSoulDB.h"

// 140057A20
MonsterSoulDB::MonsterSoulDB()
{
}

// 140057A50 / 140057A90
MonsterSoulDB::~MonsterSoulDB()
{
}

// 140057AB0
BOOL MonsterSoulDB::Connect()
{
	if ( this->m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (MONSTERSOUL)");
		return FALSE;
	}

	return TRUE;
}

// 140057B50
bool MonsterSoulDB::LoadWeekInfo(MONSTERSOUL_WEEK_INFO * lpInfo)
{
	this->m_DBQuery.ExecQuery("SELECT * FROM IGC_MonsterSoul_Config");

	if ( this->m_DBQuery.Fetch() == SQL_NO_DATA )
	{
		this->m_DBQuery.Close();
		return false;
	}

	lpInfo->i64NextResetTime = this->m_DBQuery.GetAsInteger64("NextResetTime");

	for ( int iLevel = 0; iLevel < MAX_MONSTERSOUL_LEVEL; iLevel++ )
	{
		for ( int i = 0; i < MAX_MONSTERSOUL_WEEK_MONSTER; i++ )
		{
			char szColumn[100];

			sprintf_s(szColumn, "Level%dMonsterType%d", iLevel + 1, i + 1);
			lpInfo->iMonsterType[iLevel][i] = this->m_DBQuery.GetAsInteger(szColumn);
		}
	}

	this->m_DBQuery.Close();
	return true;
}

// 140057CD0
void MonsterSoulDB::SaveWeekInfo(MONSTERSOUL_WEEK_INFO * lpInfo)
{
	this->m_DBQuery.ExecQuery("DELETE FROM IGC_MonsterSoul_Config");
	this->m_DBQuery.Close();

	char szQuery[1024];

	sprintf_s(szQuery, "INSERT INTO IGC_MonsterSoul_Config (NextResetTime, Level1MonsterType1, Level1MonsterType2, Level1MonsterType3, Level1MonsterType4, Level2MonsterType1, Level2MonsterType2, Level2MonsterType3, Level2MonsterType4, Level3MonsterType1, Level3MonsterType2, Level3MonsterType3, Level3MonsterType4, Level4MonsterType1, Level4MonsterType2, Level4MonsterType3, Level4MonsterType4, Level5MonsterType1, Level5MonsterType2, Level5MonsterType3, Level5MonsterType4) VALUES (%I64d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)",
		lpInfo->i64NextResetTime,
		lpInfo->iMonsterType[0][0], lpInfo->iMonsterType[0][1], lpInfo->iMonsterType[0][2], lpInfo->iMonsterType[0][3],
		lpInfo->iMonsterType[1][0], lpInfo->iMonsterType[1][1], lpInfo->iMonsterType[1][2], lpInfo->iMonsterType[1][3],
		lpInfo->iMonsterType[2][0], lpInfo->iMonsterType[2][1], lpInfo->iMonsterType[2][2], lpInfo->iMonsterType[2][3],
		lpInfo->iMonsterType[3][0], lpInfo->iMonsterType[3][1], lpInfo->iMonsterType[3][2], lpInfo->iMonsterType[3][3],
		lpInfo->iMonsterType[4][0], lpInfo->iMonsterType[4][1], lpInfo->iMonsterType[4][2], lpInfo->iMonsterType[4][3]);

	this->m_DBQuery.ExecQuery(szQuery);
	this->m_DBQuery.Close();
}

// 140057E00
void MonsterSoulDB::SetBuyLimit(int iAvailablePurchases)
{
	this->m_DBQuery.ExecQuery("UPDATE IGC_MonsterSoul_ItemBuyLimit SET AvailablePurchases = %d", iAvailablePurchases);
	this->m_DBQuery.Close();
}
