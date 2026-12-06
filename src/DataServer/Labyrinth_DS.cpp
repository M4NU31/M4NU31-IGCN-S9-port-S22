//////////////////////////////////////////////////////////////////////
// Labyrinth_DS.cpp
#include "stdafx.h"
#include "Labyrinth_DS.h"
#include "ExDBSubsystems.h"
#include "ServerEngine.h"
#include "winutil.h"
#include <random>

Labyrinth_DS g_LabyrinthDS;

// 14004F130 (the dump compares with >= / <=; strict order here for std::sort)
static bool LabyrinthLeagueUserSort(const LABYRINTH_LEAGUE_USER & a, const LABYRINTH_LEAGUE_USER & b)
{
	if ( a.i64Point != b.i64Point )
	{
		return a.i64Point > b.i64Point;
	}

	return a.i64Unk28 < b.i64Unk28;
}

// 14004F150
Labyrinth_DS::Labyrinth_DS()
{
}

// 14004F180 / 14004F1C0
Labyrinth_DS::~Labyrinth_DS()
{
}

// 14004F1E0
BOOL Labyrinth_DS::Connect()
{
	if ( this->m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (LABYRINTH)");
		return FALSE;
	}

	return TRUE;
}

// 14004F280: 0 ok, Result of the procedure, 1 no row
BYTE Labyrinth_DS::GetUserInfo(char * szAccountID, char * szName, int * lpPoint, int * lpTodayClear, BYTE * lpVisitedFloor)
{
	if ( this->m_DBQuery.ExecQuery("EXEC IGC_Labyrinth_LoadUserInfo '%s', '%s'", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName)) == FALSE )
	{
		this->m_DBQuery.Close();
		return 1;
	}

	short sqlReturn = this->m_DBQuery.Fetch();

	if ( sqlReturn == SQL_ERROR || sqlReturn == SQL_NO_DATA )
	{
		this->m_DBQuery.Close();
		return 1;
	}

	BYTE btResult = this->m_DBQuery.GetAsInteger("Result");

	if ( btResult != 0 )
	{
		this->m_DBQuery.Close();
		return btResult;
	}

	*lpPoint = this->m_DBQuery.GetAsInteger("Point");
	*lpTodayClear = this->m_DBQuery.GetAsInteger("TodayClear");
	this->m_DBQuery.Close();

	char szQuery[256];

	sprintf_s(szQuery, "SELECT VisitedFloor FROM IGC_LabyrinthLeagueUser WHERE Name = '%s'", SQL_ESCAPE(szName));
	this->m_DBQuery.GetAsBinary(szQuery, lpVisitedFloor, MAX_LABYRINTH_FLOOR_DATA);
	this->m_DBQuery.Close();

	return 0;
}

// Ranks of a full group (inlined in 14004F3C0 and 14004F990): the members sorted by Point; the member with the name
// of position i gets rank i + 1 when the member at index i has points (the dump checks / flags index i, not the
// member found).
void Labyrinth_DS::RankGroup(LABYRINTH_LEAGUE_GROUP * lpGroup)
{
	std::vector<LABYRINTH_LEAGUE_USER> vtSorted;

	for ( int i = 0; i < lpGroup->iCount; i++ )
	{
		vtSorted.push_back(lpGroup->m_User[i]);
	}

	std::sort(vtSorted.begin(), vtSorted.end(), LabyrinthLeagueUserSort);

	for ( int n = 0; n < MAX_LABYRINTH_LEAGUE_MEMBER; n++ )
	{
		for ( int i = 0; i < lpGroup->iCount; i++ )
		{
			if ( strcmp(vtSorted[n].szName, lpGroup->m_User[i].szName) != 0 )
			{
				continue;
			}

			if ( lpGroup->m_User[n].i64Point > 0 )
			{
				lpGroup->m_User[n].btRanked = 1;
				lpGroup->m_User[i].wRank = n + 1;
			}
			else
			{
				lpGroup->m_User[n].btRanked = 0;
			}

			break;
		}
	}
}

// 14004F3C0: 0 ok, 1 no data
BYTE Labyrinth_DS::GetUserLeagueData(char * szAccountID, char * szName, BYTE btParam, LABYRINTH_LEAGUE_GROUP * lpGroup, int * lpTopLevelGroup)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_Labyrinth_LoadUserLeagueData '%s', '%s', %d", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), btParam);

	short sqlReturn = this->m_DBQuery.Fetch();

	if ( sqlReturn == SQL_ERROR || sqlReturn == SQL_NO_DATA )
	{
		this->m_DBQuery.Close();
		return 1;
	}

	lpGroup->iCount = 0;

	while ( sqlReturn == SQL_SUCCESS || sqlReturn == SQL_SUCCESS_WITH_INFO )
	{
		if ( lpGroup->iCount >= MAX_LABYRINTH_LEAGUE_MEMBER )	// no check in the dump
		{
			break;
		}

		LABYRINTH_LEAGUE_USER * lpUser = &lpGroup->m_User[lpGroup->iCount];

		lpUser->wRank = 0;
		lpUser->btClass = this->m_DBQuery.GetAsInteger("Class");
		lpUser->i64Point = (DWORD)this->m_DBQuery.GetAsInteger("Point");
		this->m_DBQuery.GetAsString("Name", lpUser->szName, sizeof(lpUser->szName));

		if ( strcmp(szName, lpUser->szName) == 0 )
		{
			lpGroup->iGroupNum = this->m_DBQuery.GetAsInteger("GroupNum");
			lpGroup->iGroupLevel = this->m_DBQuery.GetAsInteger("GroupLevel");
		}

		lpGroup->iCount++;
		sqlReturn = this->m_DBQuery.Fetch();
	}

	if ( lpGroup->iCount == MAX_LABYRINTH_LEAGUE_MEMBER )
	{
		RankGroup(lpGroup);
	}

	this->m_DBQuery.Close();

	if ( this->m_DBQuery.ExecQuery("EXEC IGC_Labyrinth_GetTopLevelGroup") == FALSE )
	{
		this->m_DBQuery.Close();
		return 1;
	}

	sqlReturn = this->m_DBQuery.Fetch();

	if ( sqlReturn == SQL_ERROR || sqlReturn == SQL_NO_DATA )
	{
		this->m_DBQuery.Close();
		return 1;
	}

	*lpTopLevelGroup = this->m_DBQuery.GetAsInteger("TopLevelGroup");
	this->m_DBQuery.Close();

	return 0;
}

// 14004F8A0
void Labyrinth_DS::LeagueLogSetSave(char * szAccountID, char * szName, int iValue1, int iValue2)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_LabyrinthLeagueLogSetSave '%s', '%s', %d, %d", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iValue1, iValue2);
	this->m_DBQuery.Close();
}

// 14004F8E0
void Labyrinth_DS::LeagueSavePoint(char * szAccountID, char * szName, int iValue, INT64 i64Point, BYTE * lpVisitedFloor)
{
	this->m_DBQuery.ExecQuery("EXEC IGC_LabyrinthLeagueSavePoint '%s', '%s', %d, %I64d", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iValue, i64Point);
	this->m_DBQuery.Close();

	char szQuery[256];

	sprintf_s(szQuery, "UPDATE IGC_LabyrinthLeagueUser SET VisitedFloor = ? WHERE AccountID = '%s' AND Name = '%s'", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName));
	this->m_DBQuery.SetAsBinary(szQuery, lpVisitedFloor, MAX_LABYRINTH_FLOOR_DATA);
}

// 14004F990: new league groups. The groups of 5 are ranked; level 0: ranks 1-2 up; level 1: 1-2 up, 3-4 stay,
// others down; level 2: 1-2 up, 3-4 stay, others (or not ranked) down; level 3: ranks 1-4 stay, others down.
// With iCheckMonth == 1 and a new month (IGC_LabyrinthLeagueInfo CurMonth) every user is a prize winner with the
// new level. Each level is shuffled (mt19937 seeded with GetTickCount64) and re-added with IGC_Labyrinth_LeagueAddUser.
void Labyrinth_DS::LeagueUpdate(int iCheckMonth, int iMonth, std::vector<LABYRINTH_LEAGUE_WINNER> * lpWinner)
{
	std::map<int, LABYRINTH_LEAGUE_GROUP> mapGroup[MAX_LABYRINTH_LEAGUE_LEVEL];
	LABYRINTH_LEAGUE_GROUP Group;
	int iCurLevel = -1;
	int iCurNum = -1;
	bool bEnd = false;

	memset(&Group, 0, sizeof(Group));

	this->m_DBQuery.ExecQuery("SELECT * FROM IGC_LabyrinthLeagueUser ORDER BY GroupLevel ASC, GroupNum ASC");

	while ( true )
	{
		int iGroupNum = -1;
		int iGroupLevel = -1;

		if ( this->m_DBQuery.Fetch() == SQL_NO_DATA )
		{
			bEnd = true;
		}
		else
		{
			iGroupNum = this->m_DBQuery.GetAsInteger("GroupNum");
			iGroupLevel = this->m_DBQuery.GetAsInteger("GroupLevel");
		}

		if ( bEnd == true || iCurNum != iGroupNum || iCurLevel != iGroupLevel )
		{
			if ( iCurLevel != -1 && iCurNum != -1 )
			{
				if ( Group.iCount == MAX_LABYRINTH_LEAGUE_MEMBER )
				{
					RankGroup(&Group);
				}

				if ( iCurLevel >= 0 && iCurLevel < MAX_LABYRINTH_LEAGUE_LEVEL )
				{
					mapGroup[iCurLevel].insert(std::pair<int, LABYRINTH_LEAGUE_GROUP>(iCurNum, Group));
				}
			}

			if ( bEnd == true )
			{
				break;
			}

			iCurNum = iGroupNum;
			iCurLevel = iGroupLevel;

			memset(&Group, 0, sizeof(Group));
			Group.iGroupNum = iGroupNum;
			Group.iGroupLevel = iGroupLevel;
			Group.iCount = 0;
		}

		if ( Group.iCount >= MAX_LABYRINTH_LEAGUE_MEMBER )	// no check in the dump
		{
			continue;
		}

		LABYRINTH_LEAGUE_USER * lpUser = &Group.m_User[Group.iCount];

		memset(lpUser, 0, sizeof(LABYRINTH_LEAGUE_USER));
		lpUser->wRank = 0;
		lpUser->btClass = this->m_DBQuery.GetAsInteger("Class");
		lpUser->i64Point = (DWORD)this->m_DBQuery.GetAsInteger("Point");
		this->m_DBQuery.GetAsString("AccountID", lpUser->szAccountID, sizeof(lpUser->szAccountID));
		this->m_DBQuery.GetAsString("Name", lpUser->szName, sizeof(lpUser->szName));
		Group.iCount++;
	}

	this->m_DBQuery.Close();
	this->m_DBQuery.ExecQuery("DELETE FROM IGC_LabyrinthLeagueUser");

	std::vector<LABYRINTH_LEAGUE_USER> vtLevel[MAX_LABYRINTH_LEAGUE_LEVEL];

	for ( std::map<int, LABYRINTH_LEAGUE_GROUP>::iterator it = mapGroup[0].begin(); it != mapGroup[0].end(); it++ )
	{
		for ( int i = 0; i < it->second.iCount; i++ )
		{
			LABYRINTH_LEAGUE_USER & User = it->second.m_User[i];

			if ( User.btRanked != 0 && (WORD)(User.wRank - 1) <= 1 )
			{
				vtLevel[1].push_back(User);
			}
			else
			{
				vtLevel[0].push_back(User);
			}
		}
	}

	for ( std::map<int, LABYRINTH_LEAGUE_GROUP>::iterator it = mapGroup[1].begin(); it != mapGroup[1].end(); it++ )
	{
		for ( int i = 0; i < it->second.iCount; i++ )
		{
			LABYRINTH_LEAGUE_USER & User = it->second.m_User[i];

			if ( User.btRanked != 0 && (WORD)(User.wRank - 1) <= 1 )
			{
				vtLevel[2].push_back(User);
			}
			else if ( User.btRanked != 0 && (WORD)(User.wRank - 3) <= 1 )
			{
				vtLevel[1].push_back(User);
			}
			else
			{
				vtLevel[0].push_back(User);
			}
		}
	}

	for ( std::map<int, LABYRINTH_LEAGUE_GROUP>::iterator it = mapGroup[2].begin(); it != mapGroup[2].end(); it++ )
	{
		for ( int i = 0; i < it->second.iCount; i++ )
		{
			LABYRINTH_LEAGUE_USER & User = it->second.m_User[i];

			if ( User.btRanked != 0 && (WORD)(User.wRank - 1) <= 1 )
			{
				vtLevel[3].push_back(User);
			}
			else if ( User.btRanked != 0 && (WORD)(User.wRank - 3) <= 1 )
			{
				vtLevel[2].push_back(User);
			}
			else
			{
				vtLevel[1].push_back(User);
			}
		}
	}

	for ( std::map<int, LABYRINTH_LEAGUE_GROUP>::iterator it = mapGroup[3].begin(); it != mapGroup[3].end(); it++ )
	{
		for ( int i = 0; i < it->second.iCount; i++ )
		{
			LABYRINTH_LEAGUE_USER & User = it->second.m_User[i];

			if ( User.btRanked != 0 && (WORD)(User.wRank - 1) <= 3 )
			{
				vtLevel[3].push_back(User);
			}
			else
			{
				vtLevel[2].push_back(User);
			}
		}
	}

	if ( iCheckMonth == 1 )
	{
		bool bNewMonth = false;

		this->m_DBQuery.ExecQuery("SELECT CurMonth FROM IGC_LabyrinthLeagueInfo");

		if ( this->m_DBQuery.Fetch() == SQL_NO_DATA )
		{
			this->m_DBQuery.Close();
			this->m_DBQuery.ExecQuery("INSERT INTO IGC_LabyrinthLeagueInfo (CurMonth) VALUES (%d)", iMonth);
			bNewMonth = true;
		}
		else
		{
			int iCurMonth = this->m_DBQuery.GetAsInteger("CurMonth");

			this->m_DBQuery.Close();

			if ( iCurMonth != iMonth )
			{
				this->m_DBQuery.ExecQuery("UPDATE IGC_LabyrinthLeagueInfo SET CurMonth = %d", iMonth);
				bNewMonth = true;
			}
		}

		if ( bNewMonth == true )
		{
			for ( int n = 0; n < MAX_LABYRINTH_LEAGUE_LEVEL; n++ )
			{
				for ( size_t i = 0; i < vtLevel[n].size(); i++ )
				{
					LABYRINTH_LEAGUE_WINNER Winner;

					memset(&Winner, 0, sizeof(Winner));
					memcpy(Winner.szAccountID, vtLevel[n][i].szAccountID, sizeof(Winner.szAccountID));
					memcpy(Winner.szName, vtLevel[n][i].szName, sizeof(Winner.szName));
					Winner.iLevel = n;

					lpWinner->push_back(Winner);
				}
			}
		}
	}

	for ( int n = 0; n < MAX_LABYRINTH_LEAGUE_LEVEL; n++ )
	{
		std::mt19937 gen((unsigned int)GetTickCount64());

		std::shuffle(vtLevel[n].begin(), vtLevel[n].end(), gen);
	}

	for ( int n = 0; n < MAX_LABYRINTH_LEAGUE_LEVEL; n++ )
	{
		while ( vtLevel[n].empty() == false )
		{
			LABYRINTH_LEAGUE_USER & User = vtLevel[n].front();

			this->m_DBQuery.ExecQuery("EXEC IGC_Labyrinth_LeagueAddUser '%s', '%s', %d, %d", SQL_ESCAPE(User.szAccountID), SQL_ESCAPE(User.szName), User.btClass, n);
			this->m_DBQuery.Close();

			vtLevel[n].erase(vtLevel[n].begin());
		}
	}
}

// 14003B820: C2 77:00 -> C2 77:00
void GDReqLabyrinthInfo(int aIndex, SDHP_REQ_LABYRINTH_INFO * lpMsg)
{
	SDHP_ANS_LABYRINTH_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x77, 0x00, sizeof(pMsg));
	pMsg.aIndex = lpMsg->aIndex;

	pMsg.btResult = g_LabyrinthDS.GetUserInfo(lpMsg->szAccountID, lpMsg->szName, &pMsg.iPoint, &pMsg.iTodayClear, pMsg.btVisitedFloor);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14003B8E0: C2 77:01 -> C2 77:01
void GDReqLabyrinthLeagueInfo(int aIndex, SDHP_REQ_LABYRINTH_INFO * lpMsg)
{
	SDHP_ANS_LABYRINTH_LEAGUE_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x77, 0x01, sizeof(pMsg));
	pMsg.aIndex = lpMsg->aIndex;

	pMsg.btResult = g_LabyrinthDS.GetUserLeagueData(lpMsg->szAccountID, lpMsg->szName, lpMsg->btParam, &pMsg.m_Group, &pMsg.iTopLevelGroup);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14003B980: C2 77:02
void GDReqLabyrinthLeagueLog(int aIndex, SDHP_REQ_LABYRINTH_LEAGUE_LOG * lpMsg)
{
	g_LabyrinthDS.LeagueLogSetSave(lpMsg->szAccountID, lpMsg->szName, lpMsg->iValue1, lpMsg->iValue2);
}

// 14003B9B0: C2 77:03
void GDReqLabyrinthSavePoint(int aIndex, SDHP_REQ_LABYRINTH_SAVE_POINT * lpMsg)
{
	g_LabyrinthDS.LeagueSavePoint(lpMsg->szAccountID, lpMsg->szName, lpMsg->iValue, lpMsg->i64Point, lpMsg->btVisitedFloor);
}

// 14003B9F0: C2 77:04, one C2 77:05 per prize winner to the GameServer of the winner (CFriendClass user list), or to
// the requesting GameServer with iOffline = 1
void GDReqLabyrinthLeagueUpdate(int aIndex, SDHP_REQ_LABYRINTH_LEAGUE_UPDATE * lpMsg)
{
	std::vector<LABYRINTH_LEAGUE_WINNER> vtWinner;

	g_LabyrinthDS.LeagueUpdate(lpMsg->iCheckMonth, lpMsg->iMonth, &vtWinner);

	for ( std::vector<LABYRINTH_LEAGUE_WINNER>::iterator it = vtWinner.begin(); it != vtWinner.end(); it++ )
	{
		int iServerIndex = ExDBGetUserServerIndex(it->szName);
		int iOffline;

		if ( iServerIndex != -1 )
		{
			iOffline = 0;
		}
		else
		{
			iServerIndex = aIndex;
			iOffline = 1;
		}

		SDHP_LABYRINTH_LEAGUE_WINNER pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetW((LPBYTE)&pMsg, 0x77, 0x05, sizeof(pMsg));
		memcpy(pMsg.szAccountID, it->szAccountID, sizeof(pMsg.szAccountID));
		memcpy(pMsg.szName, it->szName, sizeof(pMsg.szName));
		pMsg.iLevel = it->iLevel;
		pMsg.iOffline = iOffline;

		DataSend(iServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}
