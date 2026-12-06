//////////////////////////////////////////////////////////////////////
// RankingDB.cpp
#include "stdafx.h"
#include "RankingDB.h"
#include "ServerEngine.h"
#include "winutil.h"

CRankingDB g_RankingDB;

// 140009DB0
CRankingDB::CRankingDB()
{
}

// 140009DE0
CRankingDB::~CRankingDB()
{
}

// 140009E40
BOOL CRankingDB::Connect()
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return FALSE;
	}

	if ( this->m_DBQuery.Connect((LPTSTR)g_Config.RankingDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (RANKING)");
		return FALSE;
	}

	this->m_DBQuery.ExecQuery("SELECT param_value FROM IGC_Config WHERE param_name = 'db_version'");
	this->m_DBQuery.Fetch();
	this->m_DBQuery.GetAsString("param_value", this->m_szDBVersion, sizeof(this->m_szDBVersion));
	this->m_DBQuery.Close();

	if ( strcmp("2.5.0", this->m_szDBVersion) != 0 )
	{
		char szMsg[1024];

		sprintf_s(szMsg, "%s Database or DataServer outdated. \nPlease run the update scripts from package or replace DataServer with proper version \nYour current DATABASE version = %s Required version is %s. IGC.Server Suite must be updated in full in order to work. Program will exit",
			g_Config.RankingDB.c_str(), this->m_szDBVersion, "2.5.0");
		g_Log.MsgBox("%s", szMsg);
		ExitProcess(0);
	}

	return TRUE;
}

// 140009FD0
void CRankingDB::SaveDevilSquareRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, INT64 i64Score)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveDevilSquareRanking %d, %d, '%s', '%s', %d, %I64d", iServerGroup, iLevel, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iClass, i64Score);
}

// 14000A020
void CRankingDB::SaveBloodCastleRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, INT64 i64Score, int iValue1, int iValue2)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveBloodCastleRanking %d, %d, '%s', '%s', %d, %I64d, %d, %d", iServerGroup, iLevel, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iClass, i64Score, iValue1, iValue2);
}

// 14000A080
void CRankingDB::SaveChaosCastleRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, int iPKillCount, int iMKillCount, INT64 i64Experience, int iWins)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveChaosCastleRanking %d, %d, '%s', '%s', %d, %d, %d, %I64d, %d", iServerGroup, iLevel, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iClass, iPKillCount, iMKillCount, i64Experience, iWins);
}

// 14000A0F0
void CRankingDB::SaveIllusionTempleRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, INT64 i64TotalScore, int iValue1, int iValue2, int iValue3, int iValue4, int iValue5)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveIllusionTempleRanking %d, %d, '%s', '%s', %d, %I64d, %d, %d, %d, %d, %d", iServerGroup, iLevel, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iClass, i64TotalScore, iValue1, iValue2, iValue3, iValue4, iValue5);
}

// 14000A170
void CRankingDB::SaveLastManStandingRanking(int iServerGroup, char * szAccountID, char * szName, int iValue1, int iValue2, int iValue3, int iValue4)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveLastManStandingRanking %d, '%s', '%s', %d, %d, %d, %d", iServerGroup, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iValue1, iValue2, iValue3, iValue4);
}

// 14000A1C0
void CRankingDB::SaveArcaBattleKillRanking(int iServerGroup, char * szAccountID, char * szName, char * szGuildName, int iValue1, int iValue2, int iValue3)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveArcaBattleKillRanking %d, '%s', '%s', '%s', %d, %d, %d", iServerGroup, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), SQL_ESCAPE(szGuildName), iValue1, iValue2, iValue3);
}

// 14000A220
void CRankingDB::SaveCastleSiegeKillRanking(int iServerGroup, char * szAccountID, char * szName, char * szGuildName, int iValue1, int iValue2, int iValue3)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveCastleSiegeKillRanking %d, '%s', '%s', '%s', %d, %d, %d", iServerGroup, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), SQL_ESCAPE(szGuildName), iValue1, iValue2, iValue3);
}

// 14000A280
void CRankingDB::SaveCastleSiegeTimeRanking(int iServerGroup, char * szAccountID, char * szName, char * szGuildName, int iValue1, INT64 i64Time1, INT64 i64Time2)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_SaveCastleSiegeTimeRanking %d, '%s', '%s', '%s', %d, %I64d, %I64d", iServerGroup, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), SQL_ESCAPE(szGuildName), iValue1, i64Time1, i64Time2);
}

// 14000A2E0
void CRankingDB::GetBloodCastleRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_BC * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetBloodCastleRanking %d, %d", iServerGroup, btLevel);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].i64Point = this->m_DBQuery.GetAsInteger64("Point");
		lpInfo[*lpCount].iPlayCount = this->m_DBQuery.GetAsInteger("PlayCount");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14000A3E0
void CRankingDB::GetDevilSquareRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_DS * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetDevilSquareRanking %d, %d", iServerGroup, btLevel);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].i64Point = this->m_DBQuery.GetAsInteger64("Point");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14000A4C0
void CRankingDB::GetChaosCastleRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_CC * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetChaosCastleRanking %d, %d", iServerGroup, btLevel);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].iPKillCount = this->m_DBQuery.GetAsInteger("PKillCount");
		lpInfo[*lpCount].iMKillCount = this->m_DBQuery.GetAsInteger("MKillCount");
		lpInfo[*lpCount].i64Experience = this->m_DBQuery.GetAsInteger64("Experience");
		lpInfo[*lpCount].iWins = this->m_DBQuery.GetAsInteger("Wins");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14000A5F0
void CRankingDB::GetIllusionTempleRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_IT * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetIllusionTempleRanking %d, %d", iServerGroup, btLevel);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].isWinner = this->m_DBQuery.GetAsInteger("isWinner");
		lpInfo[*lpCount].i64TotalScore = this->m_DBQuery.GetAsInteger64("TotalScore");
		lpInfo[*lpCount].iKillCount = this->m_DBQuery.GetAsInteger("KillCount");
		lpInfo[*lpCount].iRelicsGivenCount = this->m_DBQuery.GetAsInteger("RelicsGivenCount");
		lpInfo[*lpCount].iStorageStealCount = this->m_DBQuery.GetAsInteger("StorageStealCount");
		lpInfo[*lpCount].iStatueDestroyCount = this->m_DBQuery.GetAsInteger("StatueDestroyCount");
		lpInfo[*lpCount].iPlayCount = this->m_DBQuery.GetAsInteger("PlayCount");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14000A780
void CRankingDB::GetLastManStandingRanking(int iServerGroup, EVENT_RANKING_LMS * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetLastManStandingRanking %d", iServerGroup);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].iWins = this->m_DBQuery.GetAsInteger("Wins");
		lpInfo[*lpCount].iLoses = this->m_DBQuery.GetAsInteger("Loses");
		lpInfo[*lpCount].iKillCount = this->m_DBQuery.GetAsInteger("KillCount");
		lpInfo[*lpCount].iDeathCount = this->m_DBQuery.GetAsInteger("DeathCount");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14000A8B0
void CRankingDB::GetArcaBattleKillRanking(int iServerGroup, EVENT_RANKING_KILL * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetArcaBattleKillRanking %d", iServerGroup);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		this->m_DBQuery.GetAsString("GuildName", lpInfo[*lpCount].szGuildName, sizeof(lpInfo[*lpCount].szGuildName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].iKillCount = this->m_DBQuery.GetAsInteger("KillCount");
		lpInfo[*lpCount].iDeathCount = this->m_DBQuery.GetAsInteger("DeathCount");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14000A9D0
void CRankingDB::GetCastleSiegeKillRanking(int iServerGroup, EVENT_RANKING_KILL * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetCastleSiegeKillRanking %d", iServerGroup);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		this->m_DBQuery.GetAsString("GuildName", lpInfo[*lpCount].szGuildName, sizeof(lpInfo[*lpCount].szGuildName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].iKillCount = this->m_DBQuery.GetAsInteger("KillCount");
		lpInfo[*lpCount].iDeathCount = this->m_DBQuery.GetAsInteger("DeathCount");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14000AAF0
void CRankingDB::GetCastleSiegeTimeRanking(int iServerGroup, EVENT_RANKING_CS_TIME * lpInfo, int * lpCount)
{
	*lpCount = 0;

	this->m_DBQuery.ExecQuery("EXEC IGC_GetCastleSiegeTimeRanking %d", iServerGroup);

	while ( this->m_DBQuery.Fetch() == SQL_SUCCESS )
	{
		this->m_DBQuery.GetAsString("Name", lpInfo[*lpCount].szName, sizeof(lpInfo[*lpCount].szName));
		this->m_DBQuery.GetAsString("GuildName", lpInfo[*lpCount].szGuildName, sizeof(lpInfo[*lpCount].szGuildName));
		lpInfo[*lpCount].btClass = this->m_DBQuery.GetAsInteger("Class");
		lpInfo[*lpCount].i64CrownTime = this->m_DBQuery.GetAsInteger64("CrownTime");
		lpInfo[*lpCount].i64SwitchTime = this->m_DBQuery.GetAsInteger64("SwitchTime");
		(*lpCount)++;

		if ( *lpCount >= MAX_EVENT_RANKING )
		{
			break;
		}
	}

	this->m_DBQuery.Close();
}

// 14003A670
void GDReqSaveDevilSquareRanking(int aIndex, SDHP_SAVE_DS_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveDevilSquareRanking(lpMsg->iServerCode / 20, lpMsg->iLevel, lpMsg->szAccountID, lpMsg->szName, lpMsg->iClass, lpMsg->i64Score);
}

// 14003A6D0
void GDReqSaveBloodCastleRanking(int aIndex, SDHP_SAVE_BC_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveBloodCastleRanking(lpMsg->iServerCode / 20, lpMsg->iLevel, lpMsg->szAccountID, lpMsg->szName, lpMsg->iClass, lpMsg->i64Score, lpMsg->iValue30, lpMsg->iValue34);
}

// 14003A740
void GDReqSaveChaosCastleRanking(int aIndex, SDHP_SAVE_CC_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveChaosCastleRanking(lpMsg->iServerCode / 20, lpMsg->iLevel, lpMsg->szAccountID, lpMsg->szName, lpMsg->iClass, lpMsg->iPKillCount, lpMsg->iMKillCount, lpMsg->i64Experience, lpMsg->iWins);
}

// 14003A7B0
void GDReqSaveIllusionTempleRanking(int aIndex, SDHP_SAVE_IT_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveIllusionTempleRanking(lpMsg->iServerCode / 20, lpMsg->iLevel, lpMsg->szAccountID, lpMsg->szName, lpMsg->iClass, lpMsg->i64TotalScore,
		lpMsg->iValue[0], lpMsg->iValue[1], lpMsg->iValue[2], lpMsg->iValue[3], lpMsg->iValue[4]);
}

// 14003A830
void GDReqSaveLastManStandingRanking(int aIndex, SDHP_SAVE_LMS_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveLastManStandingRanking(lpMsg->iServerCode / 20, lpMsg->szAccountID, lpMsg->szName, lpMsg->iValue[0], lpMsg->iValue[1], lpMsg->iValue[2], lpMsg->iValue[3]);
}

// 14003A890
void GDReqSaveArcaBattleKillRanking(int aIndex, SDHP_SAVE_KILL_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveArcaBattleKillRanking(lpMsg->iServerCode / 20, lpMsg->szAccountID, lpMsg->szName, lpMsg->szGuildName, lpMsg->iValue[0], lpMsg->iValue[1], lpMsg->iValue[2]);
}

// 14003A8F0
void GDReqSaveCastleSiegeKillRanking(int aIndex, SDHP_SAVE_KILL_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveCastleSiegeKillRanking(lpMsg->iServerCode / 20, lpMsg->szAccountID, lpMsg->szName, lpMsg->szGuildName, lpMsg->iValue[0], lpMsg->iValue[1], lpMsg->iValue[2]);
}

// 14003A950
void GDReqSaveCastleSiegeTimeRanking(int aIndex, SDHP_SAVE_CS_TIME_RANKING * lpMsg)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_RankingDB.SaveCastleSiegeTimeRanking(lpMsg->iServerCode / 20, lpMsg->szAccountID, lpMsg->szName, lpMsg->szGuildName, lpMsg->iValue28, lpMsg->i64Time1, lpMsg->i64Time2);
}

// 14003A9B0: C1 BD:10 -> C2 BD:10 with the 100 entries of the type (BattleCore / unknown type: header only)
void GDReqEventRanking(int aIndex, SDHP_REQ_EVENT_RANKING * lpMsg)
{
	SDHP_ANS_EVENT_RANKING pMsg;
	BYTE btBuffer[MAX_EVENT_RANKING * sizeof(EVENT_RANKING_IT)];
	int iCount = 0;
	int iSize = 0x14;

	memset(&pMsg, 0, sizeof(pMsg));
	memset(btBuffer, 0, sizeof(btBuffer));

	if ( g_Config.IsBattleCoreServer == false )
	{
		int iServerGroup = lpMsg->iServerCode / 20;
		int iEntrySize = 0;

		switch ( lpMsg->btType )
		{
			case EVENT_RANKING_BLOODCASTLE:
				g_RankingDB.GetBloodCastleRanking(iServerGroup, lpMsg->btLevel, (EVENT_RANKING_BC *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_BC);
				break;
			case EVENT_RANKING_DEVILSQUARE:
				g_RankingDB.GetDevilSquareRanking(iServerGroup, lpMsg->btLevel, (EVENT_RANKING_DS *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_DS);
				break;
			case EVENT_RANKING_CHAOSCASTLE:
				g_RankingDB.GetChaosCastleRanking(iServerGroup, lpMsg->btLevel, (EVENT_RANKING_CC *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_CC);
				break;
			case EVENT_RANKING_ILLUSIONTEMPLE:
				g_RankingDB.GetIllusionTempleRanking(iServerGroup, lpMsg->btLevel, (EVENT_RANKING_IT *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_IT);
				break;
			case EVENT_RANKING_LASTMANSTANDING:
				g_RankingDB.GetLastManStandingRanking(iServerGroup, (EVENT_RANKING_LMS *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_LMS);
				break;
			case EVENT_RANKING_ARCABATTLE_KILL:
				g_RankingDB.GetArcaBattleKillRanking(iServerGroup, (EVENT_RANKING_KILL *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_KILL);
				break;
			case EVENT_RANKING_CASTLESIEGE_KILL:
				g_RankingDB.GetCastleSiegeKillRanking(iServerGroup, (EVENT_RANKING_KILL *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_KILL);
				break;
			case EVENT_RANKING_CASTLESIEGE_TIME:
				g_RankingDB.GetCastleSiegeTimeRanking(iServerGroup, (EVENT_RANKING_CS_TIME *)btBuffer, &iCount);
				iEntrySize = sizeof(EVENT_RANKING_CS_TIME);
				break;
		}

		if ( iEntrySize != 0 )
		{
			memcpy(pMsg.btData, btBuffer, MAX_EVENT_RANKING * iEntrySize);
			iSize = 0x14 + MAX_EVENT_RANKING * iEntrySize;
		}
	}

	PHeadSubSetW((LPBYTE)&pMsg, 0xBD, 0x10, iSize);
	pMsg.aIndex = lpMsg->aIndex;
	pMsg.btType = lpMsg->btType;
	pMsg.btLevel = lpMsg->btLevel;
	pMsg.iCount = iCount;

	DataSend(aIndex, (LPBYTE)&pMsg, iSize);
}
