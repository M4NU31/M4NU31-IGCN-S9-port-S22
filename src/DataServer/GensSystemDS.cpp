//////////////////////////////////////////////////////////////////////
// GensSystemDS.cpp
// S22: Gens system of the ExDataServer (dump 140046350..140048A76). From the 9.5 GensSystem_EDS (EDSprotocol.cpp).
#include "stdafx.h"
#include "GensSystemDS.h"
#include "TLog.h"
#include "winutil.h"
#include "giocp.h"

CGensSystemDS g_GensSystemDS;	// 14029B5E8

// 140046350
CGensSystemDS::CGensSystemDS()
{
	InitializeCriticalSection(&this->m_criti);
	memset(this->m_RankingData, 0, sizeof(this->m_RankingData));
	this->m_mapDuprian.clear();
	this->m_mapVanert.clear();
	this->m_iDuprianMemberCount = 0;
	this->m_iVanertMemberCount = 0;
	this->m_iGensRankingMonth = 0;
	this->m_iRewardStartDay = 0;
	this->m_iRewardEndDay = 0;
	this->m_iMinRankToGainReward = 300;
	this->m_bCanJoinPartyWhileOppositeGens = 0;
	this->m_bCanJoinGuildWhileOppositeGens = 0;
	this->m_bCanJoinUnionWhileOppositeGens = 0;
	this->m_dwLastRankingTick = GetTickCount();
}

// 1400464D0
CGensSystemDS::~CGensSystemDS()
{
	DeleteCriticalSection(&this->m_criti);
}

// 140046580
BOOL CGensSystemDS::Init()
{
	if ( g_Config.UseExDataServer == false || g_Config.IsBattleCoreServer == true )
	{
		return FALSE;
	}

	g_Log.AddC(LOG_MAIN, 0xFFFF, "[ExDB][Gens System] Initializing Gens...");

	if ( this->m_GensDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (GENS)");
		return FALSE;
	}

	if ( this->m_RankingDB1.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (GENS RANKING 1)");
		return FALSE;
	}

	if ( this->m_RankingDB2.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (GENS RANKING 2)");
		return FALSE;
	}

	this->m_GensDB.ExecQuery("SELECT GensRankingMonth FROM GameServerInfo WHERE Number=0");
	this->m_GensDB.Fetch();
	this->m_iGensRankingMonth = this->m_GensDB.GetAsInteger("GensRankingMonth");
	this->m_GensDB.Close();

	g_Log.AddC(LOG_MAIN, 0xFFFF, "[ExDB][Gens System] Current Month: %d", this->m_iGensRankingMonth);

	this->MakeRanking();

	return TRUE;
}

// 1400467E0
void CGensSystemDS::LoadFile(const char * szFile)
{
	if ( szFile == NULL )
	{
		g_Log.MsgBox("[ GensRanking ] - File load error : File Name Error");
		return;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("[ GensRanking ] - Can't Load %s (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("GensSystem");
	pugi::xml_node general = main.child("General");
	pugi::xml_node reward = main.child("RewardSettings");

	this->m_iRewardStartDay = reward.attribute("StartDay").as_int(0);
	this->m_iRewardEndDay = reward.attribute("EndDay").as_int(0);
	this->m_iMinRankToGainReward = reward.attribute("MinRankToGainReward").as_int(300);

	this->m_bCanJoinPartyWhileOppositeGens = general.attribute("CanJoinPartyWhileOppositeGens").as_bool(false);
	this->m_bCanJoinGuildWhileOppositeGens = general.attribute("CanJoinGuildWhileOppositeGens").as_bool(false);
	this->m_bCanJoinUnionWhileOppositeGens = general.attribute("CanJoinUnionWhileOppositeGens").as_bool(false);

	pugi::xml_node ranking = main.child("RankingSettings");

	for ( pugi::xml_node gens = ranking.child("Gens"); gens; gens = gens.next_sibling() )
	{
		int iClass = gens.attribute("Class").as_int(0);

		if ( iClass < 1 || iClass > MAX_GENS_CLASS )
		{
			g_Log.MsgBox("Wrong Gens Class in %s file (%d)", szFile, iClass);
			continue;
		}

		GENS_RANKING_DATA * lpData = &this->m_RankingData[iClass - 1];

		lpData->iGensClass = iClass;
		lpData->iContributePoint = gens.attribute("ReqContributePoint").as_int(0);
		lpData->iRankingPosition = gens.attribute("RankingPosition").as_int(0);
		lpData->btRewardItemCat = gens.attribute("RewardItemCat").as_int(0);
		lpData->wRewardItemIndex = gens.attribute("RewardItemIndex").as_int(0);
		lpData->iRewardItemCount = gens.attribute("RewardItemCount").as_int(0);
	}

	g_Log.Add(LOG_MAIN, "%s file loaded OK", szFile);
}

// 140046B80: classes 1..9 by ranking position (class 9 points or more), 10..14 by contribution points, 0 = none
int CGensSystemDS::CalcGensClass(int iContributePoint, int iRank)
{
	if ( iContributePoint < this->m_RankingData[8].iContributePoint )
	{
		if ( iContributePoint >= this->m_RankingData[9].iContributePoint )
		{
			return 10;
		}

		if ( iContributePoint >= this->m_RankingData[10].iContributePoint )
		{
			return 11;
		}

		if ( iContributePoint >= this->m_RankingData[11].iContributePoint )
		{
			return 12;
		}

		if ( iContributePoint >= this->m_RankingData[12].iContributePoint )
		{
			return 13;
		}

		return ( iContributePoint < this->m_RankingData[13].iContributePoint ) ? 0 : 14;
	}

	for ( int i = 0; i < 8; i++ )
	{
		if ( iRank <= this->m_RankingData[i].iRankingPosition )
		{
			return i + 1;
		}
	}

	return 9;
}

// 140046C40
int CGensSystemDS::GetInfluence(char * szName)
{
	EnterCriticalSection(&this->m_criti);

	this->m_GensDB.ExecQuery("EXEC IGC_GensLoad '%s'", SQL_ESCAPE(szName));

	if ( this->m_GensDB.Fetch() == SQL_NO_DATA )
	{
		this->m_GensDB.Close();
		LeaveCriticalSection(&this->m_criti);
		return -1;
	}

	int iInfluence = this->m_GensDB.GetAsInteger("Influence");
	this->m_GensDB.Close();

	LeaveCriticalSection(&this->m_criti);

	return iInfluence;
}

// 140046D00
void CGensSystemDS::RankingTimer()
{
	if ( g_Config.IsBattleCoreServer == true || g_Config.UseExDataServer == false )
	{
		return;
	}

	if ( (GetTickCount() - this->m_dwLastRankingTick) < (DWORD)(g_Config.GensRankingUpdateTimeHour * 3600000) )
	{
		return;
	}

	this->MakeRanking();
	g_Log.AddC(LOG_MAIN, 0xFFFF, "[ExDB][Gens System] Processing Ranking Refresh (by Timer)");
	this->m_dwLastRankingTick = GetTickCount();
}

// 140046D70
void CGensSystemDS::GDReqGensInfo(int aIndex, _tagPMSG_REQ_ABUSING_INFO * aRecv)
{
	_tagPMSG_ANS_GENS_INFO_EXDB pMsg;

	EnterCriticalSection(&this->m_criti);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x02, sizeof(pMsg));

	this->m_GensDB.ExecQuery("EXEC IGC_GensLoad '%s'", SQL_ESCAPE(aRecv->Name));

	if ( this->m_GensDB.Fetch() == SQL_NO_DATA )
	{
		pMsg.bResult = 1;
		pMsg.bInfluence = 0;
		pMsg.iContributePoint = 0;
		pMsg.iGensRanking = 0;
		pMsg.iGensClass = 0;
	}
	else
	{
		pMsg.bResult = 0;
		pMsg.bInfluence = this->m_GensDB.GetAsInteger("Influence");
		pMsg.iContributePoint = this->m_GensDB.GetAsInteger("Points");
		pMsg.iGensClass = this->m_GensDB.GetAsInteger("Class");
		pMsg.iGensRanking = 0;

		if ( pMsg.bInfluence == DUPRIAN_INFLUENCE || pMsg.bInfluence == VANERT_INFLUENCE )
		{
			std::map<std::string, GENS_RANKING_USER> & mapRanking = ( pMsg.bInfluence == DUPRIAN_INFLUENCE ) ? this->m_mapDuprian : this->m_mapVanert;
			std::map<std::string, GENS_RANKING_USER>::iterator it = mapRanking.find(std::string(aRecv->Name));

			if ( it != mapRanking.end() )
			{
				pMsg.iGensRanking = it->second.iRank;
			}
		}

		g_Log.Add(LOG_MAIN, "[ExDB][Gens System] [%s] Get Data from DB [I:%d] [P:%d] [C:%d] [RANK:%d]", aRecv->Name, pMsg.bInfluence,
			pMsg.iContributePoint, pMsg.iGensClass, pMsg.iGensRanking);
	}

	this->m_GensDB.Close();

	pMsg.bIndexH = aRecv->bIndexH;
	pMsg.bIndexL = aRecv->bIndexL;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	LeaveCriticalSection(&this->m_criti);
}

// 1400470C0
void CGensSystemDS::GDReqRegGensMember(int aIndex, _tagPMSG_REQ_REG_GENS_MEMBER_EXDB * aRecv)
{
	_tagPMSG_ANS_REG_GENS_MEMBER_EXDB pMsg;

	EnterCriticalSection(&this->m_criti);

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x04, sizeof(pMsg));

	this->m_GensDB.ExecQuery("EXEC IGC_GensAdd '%s', %d, %d", SQL_ESCAPE(aRecv->Name), aRecv->bInfluence, g_Config.GensReJoinDaysLimit);
	this->m_GensDB.Fetch();
	pMsg.bResult = this->m_GensDB.GetResult(0);
	this->m_GensDB.Close();

	pMsg.bIndexH = aRecv->bIndexH;
	pMsg.bIndexL = aRecv->bIndexL;
	pMsg.bInfluence = aRecv->bInfluence;

	g_Log.Add(LOG_MAIN, "[Gens System] Request to Register: Name:%s Influence:%d -> RESULT: %d", aRecv->Name, aRecv->bInfluence, pMsg.bResult);

	if ( pMsg.bResult == 0 )
	{
		GENS_RANKING_USER stUser;

		memset(&stUser, 0, sizeof(stUser));
		memcpy(stUser.szName, aRecv->Name, 10);
		stUser.iContributePoint = 0;
		stUser.iGensClass = 14;
		stUser.iRank = 0;

		if ( pMsg.bInfluence == DUPRIAN_INFLUENCE )
		{
			this->m_mapDuprian[std::string(aRecv->Name)] = stUser;
			g_Log.AddC(LOG_MAIN, 0x90EE90, "[Gens System] Add New User (DUPRIAN) (NAME:%s)", stUser.szName);
		}
		else if ( pMsg.bInfluence == VANERT_INFLUENCE )
		{
			this->m_mapVanert[std::string(aRecv->Name)] = stUser;
			g_Log.AddC(LOG_MAIN, 0xE6D8AD, "[Gens System] Add New User (VANERT) (NAME:%s)", stUser.szName);
		}
	}

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	LeaveCriticalSection(&this->m_criti);
}

// 1400473B0
void CGensSystemDS::GDReqSecedeGensMember(int aIndex, _tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB * aRecv)
{
	_tagPMSG_ANS_SECEDE_GENS_MEMBER_EXDB pMsg;

	EnterCriticalSection(&this->m_criti);

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x06, sizeof(pMsg));

	this->m_GensDB.ExecQuery("EXEC IGC_GensDelete '%s'", SQL_ESCAPE(aRecv->Name));
	this->m_GensDB.Fetch();
	pMsg.bResult = this->m_GensDB.GetResult(0);
	this->m_GensDB.Close();

	pMsg.bIndexH = aRecv->bIndexH;
	pMsg.bIndexL = aRecv->bIndexL;

	g_Log.Add(LOG_MAIN, "[Gens System] Request to Secede: Name:%s -> RESULT: %d", aRecv->Name, pMsg.bResult);

	if ( pMsg.bResult == 0 )
	{
		std::map<std::string, GENS_RANKING_USER>::iterator it = this->m_mapDuprian.find(std::string(aRecv->Name));

		if ( it != this->m_mapDuprian.end() )
		{
			this->m_mapDuprian.erase(it);
			g_Log.AddC(LOG_MAIN, 0x90EE90, "[Gens System] Delete User (DUPRIAN) (NAME:%s)", aRecv->Name);
		}
		else
		{
			it = this->m_mapVanert.find(std::string(aRecv->Name));

			if ( it != this->m_mapVanert.end() )
			{
				this->m_mapVanert.erase(it);
				g_Log.AddC(LOG_MAIN, 0xE6D8AD, "[Gens System] Delete User (VANERT) (NAME:%s)", aRecv->Name);
			}
		}
	}

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	LeaveCriticalSection(&this->m_criti);
}

// 1400476C0
void CGensSystemDS::GDReqSaveContributePoint(_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB * aRecv)
{
	EnterCriticalSection(&this->m_criti);

	this->m_GensDB.ExecQuery("EXEC IGC_GensSave '%s', %d, %d", SQL_ESCAPE(aRecv->Name), aRecv->iContributePoint, aRecv->iGensClass);
	this->m_GensDB.Fetch();
	int iResult = this->m_GensDB.GetResult(0);
	this->m_GensDB.Close();

	if ( iResult == 1 )
	{
		g_Log.Add(LOG_MAIN, "[Gens System] Save Result: OK (Name:%s ContributePoint:%d GensClass:%d)", aRecv->Name, aRecv->iContributePoint, aRecv->iGensClass);
	}
	else
	{
		g_Log.Add(LOG_MAIN, "[Gens System] Save Result: FAIL (Name:%s ContributePoint:%d GensClass:%d)", aRecv->Name, aRecv->iContributePoint, aRecv->iGensClass);
	}

	LeaveCriticalSection(&this->m_criti);
}

// 1400477A0
void CGensSystemDS::GDReqSaveAbusingKillUserName(_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB * aRecv)
{
	EnterCriticalSection(&this->m_criti);

	this->m_GensDB.ExecQuery("DELETE FROM IGC_GensAbuse WHERE Name = '%s'", SQL_ESCAPE(aRecv->Name));
	this->m_GensDB.Close();

	if ( (DWORD)aRecv->iKillUserCount > 10 )
	{
		LeaveCriticalSection(&this->m_criti);
		return;
	}

	for ( int i = 0; i < aRecv->iKillUserCount; i++ )
	{
		if ( aRecv->KillInfo[i].bUse == 1 )
		{
			this->m_GensDB.ExecQuery("EXEC IGC_GensAbuseSave '%s', '%s', '%d'", SQL_ESCAPE(aRecv->Name), SQL_ESCAPE(aRecv->KillInfo[i].KillName), aRecv->KillInfo[i].KillCount);
			this->m_GensDB.Close();
		}
	}

	LeaveCriticalSection(&this->m_criti);
}

// 140047890
void CGensSystemDS::GDReqAbusingInfo(int aIndex, _tagPMSG_REQ_ABUSING_INFO * aRecv)
{
	_tagPMSG_ANS_ABUSING_INFO pMsg;

	EnterCriticalSection(&this->m_criti);

	memset(&pMsg, 0, sizeof(pMsg));

	this->m_GensDB.ExecQuery("EXEC IGC_GensAbuseLoad '%s'", SQL_ESCAPE(aRecv->Name));

	int iCount = 0;
	short sqlRet = this->m_GensDB.Fetch();

	while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		char szKillName[16] = { 0 };

		pMsg.KillInfo[iCount].bUse = 1;
		this->m_GensDB.GetAsString("KillName", szKillName, sizeof(szKillName));
		memcpy(pMsg.KillInfo[iCount].KillName, szKillName, sizeof(pMsg.KillInfo[iCount].KillName));
		pMsg.KillInfo[iCount].KillCount = this->m_GensDB.GetAsInteger("KillCount");
		iCount++;

		if ( iCount >= 10 )
		{
			break;
		}

		sqlRet = this->m_GensDB.Fetch();
	}

	this->m_GensDB.Close();

	pMsg.iKillUserCount = iCount;
	memcpy(pMsg.Name, aRecv->Name, sizeof(pMsg.Name));
	pMsg.bIndexH = aRecv->bIndexH;
	pMsg.bIndexL = aRecv->bIndexL;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x0A, sizeof(pMsg));

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	LeaveCriticalSection(&this->m_criti);
}

// 140047A60: 0 = reward available, 1 = out of the reward days, 2 = no reward, 4 = already taken, 6 = not a gens member
void CGensSystemDS::GDReqGensRewardCheck(int aIndex, _tagPMSG_REQ_GENS_REWARD_CHECK_EXDB * aRecv)
{
	_tagPMSG_ANS_GENS_REWARD_EXDB pMsg;
	SYSTEMTIME st;

	EnterCriticalSection(&this->m_criti);

	GetLocalTime(&st);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x0D, sizeof(pMsg));

	pMsg.bIndexH = aRecv->bIndexH;
	pMsg.bIndexL = aRecv->bIndexL;

	if ( aRecv->iInfluence == -1 || aRecv->iInfluence == 0 )
	{
		pMsg.bResult = 6;
	}
	else if ( st.wDay < this->m_iRewardStartDay || st.wDay > this->m_iRewardEndDay )
	{
		pMsg.bResult = 1;
	}
	else
	{
		this->m_GensDB.ExecQuery("EXEC IGC_GensRewardCheck '%s'", SQL_ESCAPE(aRecv->Name));
		this->m_GensDB.Fetch();
		pMsg.iGensClass = this->m_GensDB.GetAsInteger("Class");

		int iReward = this->m_GensDB.GetAsInteger("Reward");

		if ( iReward == 0 )
		{
			pMsg.bResult = 2;
		}
		else if ( iReward == 2 )
		{
			pMsg.bResult = 4;
		}
		else
		{
			pMsg.bResult = 0;
		}

		this->m_GensDB.Close();
	}

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	LeaveCriticalSection(&this->m_criti);
}

// 140047BC0
void CGensSystemDS::GDReqGensRewardComplete(_tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB * aRecv)
{
	EnterCriticalSection(&this->m_criti);

	this->m_GensDB.ExecQuery("EXEC IGC_GensReward '%s'", SQL_ESCAPE(aRecv->Name));
	this->m_GensDB.Close();

	LeaveCriticalSection(&this->m_criti);
}

// 140047C30
void CGensSystemDS::GDReqGensMemberCount(int aIndex, _tagPMSG_REQ_GENS_MEMBER_COUNT * aRecv)
{
	_tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB pMsg;

	EnterCriticalSection(&this->m_criti);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x10, sizeof(pMsg));

	pMsg.iDuprianMemberCount = this->m_iDuprianMemberCount;
	pMsg.iVanertMemberCount = this->m_iVanertMemberCount;
	pMsg.bIndexH = aRecv->bIndexH;
	pMsg.bIndexL = aRecv->bIndexL;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	LeaveCriticalSection(&this->m_criti);
}

// 140047CE0
void CGensSystemDS::GDReqGensRewardDay(int aIndex, _tagPMSG_REQ_GENS_REWARD_DAY * aRecv)
{
	_tagPMSG_ANS_GENS_REWARD_DAY_CHECK_EXDB pMsg;
	SYSTEMTIME st;

	EnterCriticalSection(&this->m_criti);

	GetLocalTime(&st);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF8, 0x14, sizeof(pMsg));

	pMsg.bIndexH = aRecv->bIndexH;
	pMsg.bIndexL = aRecv->bIndexL;
	pMsg.iRewardDay = 0;

	if ( st.wDay >= this->m_iRewardStartDay && st.wDay <= this->m_iRewardEndDay )
	{
		char szName[11] = { 0 };
		memcpy(szName, aRecv->Name, sizeof(szName) - 1);

		this->m_GensDB.ExecQuery("EXEC IGC_GensRewardCheck '%s'", SQL_ESCAPE(szName));

		if ( this->m_GensDB.Fetch() != SQL_NO_DATA )
		{
			int iReward = this->m_GensDB.GetAsInteger("Reward");
			int iClass = this->m_GensDB.GetAsInteger("Class");

			// the same test as the claim: flagged for a reward, and the class has a reward item
			pMsg.iRewardDay = ( iReward == 1 && iClass >= 1 && iClass <= MAX_GENS_CLASS && this->m_RankingData[iClass - 1].iRewardItemCount > 0 ) ? 1 : 0;
		}

		this->m_GensDB.Close();
	}

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	LeaveCriticalSection(&this->m_criti);
}

// 140047DB0
void CGensSystemDS::ReloadCurrentMonth()
{
	EnterCriticalSection(&this->m_criti);

	this->m_RankingDB1.ExecQuery("SELECT GensRankingMonth FROM GameServerInfo WHERE Number=0");
	this->m_RankingDB1.Fetch();
	this->m_iGensRankingMonth = this->m_RankingDB1.GetAsInteger("GensRankingMonth");
	this->m_RankingDB1.Close();

	LeaveCriticalSection(&this->m_criti);
}

// 140047E30
void CGensSystemDS::MakeRanking()
{
	EnterCriticalSection(&this->m_criti);

	g_Log.AddC(LOG_MAIN, 0xFFFF, "[Gens System] Ranking Making [START]");
	g_Log.AddFile(LOG_GENS, "--------------- [ GENS RANKING START ] ---------------");

	this->m_mapDuprian.clear();
	this->m_mapVanert.clear();

	for ( int iInfluence = DUPRIAN_INFLUENCE; iInfluence <= VANERT_INFLUENCE; iInfluence++ )
	{
		std::map<std::string, GENS_RANKING_USER> & mapRanking = ( iInfluence == DUPRIAN_INFLUENCE ) ? this->m_mapDuprian : this->m_mapVanert;
		int iRank = 1;

		if ( iInfluence == DUPRIAN_INFLUENCE )
		{
			this->m_RankingDB1.ExecQuery("SELECT * From IGC_Gens WHERE Influence=1 ORDER By Points DESC");
		}
		else
		{
			this->m_RankingDB1.ExecQuery("SELECT * From IGC_Gens WHERE Influence=2 ORDER By Points DESC");
		}

		while ( this->m_RankingDB1.Fetch() != SQL_NO_DATA )
		{
			GENS_RANKING_USER stUser;

			memset(&stUser, 0, sizeof(stUser));

			stUser.iContributePoint = this->m_RankingDB1.GetAsInteger("Points");
			stUser.iRank = iRank;

			int iOldClass = this->m_RankingDB1.GetAsInteger("Class");
			int iOldRank = this->m_RankingDB1.GetAsInteger("Rank");

			stUser.iGensClass = this->CalcGensClass(stUser.iContributePoint, iRank);

			if ( iInfluence == VANERT_INFLUENCE )
			{
				// the Duprian loop of the dump does not read the Reward column (stale stack value)
				stUser.iReward = this->m_RankingDB1.GetAsInteger("Reward");
			}

			this->m_RankingDB1.GetAsString("Name", stUser.szName, 10);

			if ( stUser.iGensClass != iOldClass )
			{
				this->m_RankingDB2.ExecQuery("UPDATE IGC_Gens SET Class=%d WHERE Name = '%s'", stUser.iGensClass, SQL_ESCAPE(stUser.szName));
			}

			if ( iRank != iOldRank )
			{
				this->m_RankingDB2.ExecQuery("UPDATE IGC_Gens SET Rank=%d WHERE Name = '%s'", iRank, SQL_ESCAPE(stUser.szName));
			}

			mapRanking[std::string(stUser.szName)] = stUser;

			iRank++;
		}

		this->m_RankingDB1.Close();
	}

	SYSTEMTIME st;
	GetLocalTime(&st);

	if ( this->m_iGensRankingMonth != st.wMonth )
	{
		this->m_iGensRankingMonth = st.wMonth;
		this->m_RankingDB2.ExecQuery("UPDATE GameServerInfo SET GensRankingMonth=%d WHERE Number=0", st.wMonth);

		if ( st.wDay >= this->m_iRewardStartDay && st.wDay <= this->m_iRewardEndDay )
		{
			for ( int iInfluence = DUPRIAN_INFLUENCE; iInfluence <= VANERT_INFLUENCE; iInfluence++ )
			{
				std::map<std::string, GENS_RANKING_USER> & mapRanking = ( iInfluence == DUPRIAN_INFLUENCE ) ? this->m_mapDuprian : this->m_mapVanert;

				for ( std::map<std::string, GENS_RANKING_USER>::iterator it = mapRanking.begin(); it != mapRanking.end(); ++it )
				{
					GENS_RANKING_USER * lpUser = &it->second;

					// the dump reads the reward item count of entry (class - 1) without checking the class
					if ( lpUser->iRank <= this->m_iMinRankToGainReward && lpUser->iGensClass >= 1 && lpUser->iGensClass <= MAX_GENS_CLASS &&
						this->m_RankingData[lpUser->iGensClass - 1].iRewardItemCount > 0 )
					{
						if ( iInfluence == DUPRIAN_INFLUENCE )
						{
							g_Log.AddC(LOG_MAIN, 0x90EE90, "[Gens System] [DUPRIAN] [%s] Reward available [RANK:%d]", it->first.c_str(), lpUser->iRank);
						}
						else
						{
							g_Log.AddC(LOG_MAIN, 0xE6D8AD, "[Gens System] [VANERT] [%s] Reward available [RANK:%d]", it->first.c_str(), lpUser->iRank);
						}

						this->m_RankingDB2.ExecQuery("UPDATE IGC_Gens SET Reward = 1 WHERE Name = '%s'", SQL_ESCAPE(it->first.c_str()));
					}
					else
					{
						this->m_RankingDB2.ExecQuery("UPDATE IGC_Gens SET Reward = 0 WHERE Name = '%s'", SQL_ESCAPE(it->first.c_str()));
					}
				}
			}
		}
	}

	for ( std::map<std::string, GENS_RANKING_USER>::iterator it = this->m_mapDuprian.begin(); it != this->m_mapDuprian.end(); ++it )
	{
		g_Log.AddC(LOG_MAIN, 0x90EE90, "[Gens System] RANKING (DUPRIAN): [NAME:%s] [CONTRIBUTION:%d] [CLASS:%d] [RANK:%d]", it->second.szName,
			it->second.iContributePoint, it->second.iGensClass, it->second.iRank);
		g_Log.AddFile(LOG_GENS, "RANKING (DUPRIAN): [NAME:%s] [CONTRIBUTION:%d] [CLASS:%d] [RANK:%d]", it->second.szName,
			it->second.iContributePoint, it->second.iGensClass, it->second.iRank);
	}

	for ( std::map<std::string, GENS_RANKING_USER>::iterator it = this->m_mapVanert.begin(); it != this->m_mapVanert.end(); ++it )
	{
		g_Log.AddC(LOG_MAIN, 0xE6D8AD, "[Gens System] RANKING (VANERT): [NAME:%s] [CONTRIBUTION:%d] [CLASS:%d] [RANK:%d]", it->second.szName,
			it->second.iContributePoint, it->second.iGensClass, it->second.iRank);
		g_Log.AddFile(LOG_GENS, "RANKING (VANERT): [NAME:%s] [CONTRIBUTION:%d] [CLASS:%d] [RANK:%d]", it->second.szName,
			it->second.iContributePoint, it->second.iGensClass, it->second.iRank);
	}

	// the dump always logs 0.0 for both influences
	g_Log.AddC(LOG_MAIN, 0xFFFF, "[Gens System] (D:%0.2f) VS (V:%0.2f)", 0.0, 0.0);
	g_Log.AddFile(LOG_GENS, "RANKING RESULTS: (D:%f) VS (V:%f)", 0.0, 0.0);
	g_Log.AddC(LOG_MAIN, 0xFFFF, "[Gens System] Ranking Making [END]");
	g_Log.AddFile(LOG_GENS, "--------------- [ GENS RANKING END ] ---------------");

	LeaveCriticalSection(&this->m_criti);
}

// 140048A80
void CGensSystemDS::ManualRefreshRanking(BYTE btType)
{
	if ( g_Config.IsBattleCoreServer == true )
	{
		return;
	}

	g_Log.AddC(LOG_MAIN, 0xFFFF, "[Gens System] Processing Ranking refresh (Manual, by: %s)", ( btType == 0 ) ? "System Administrator" : "Game Master");

	this->ReloadCurrentMonth();
	this->MakeRanking();
}
