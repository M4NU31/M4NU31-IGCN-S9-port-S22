//////////////////////////////////////////////////////////////////////
// GuildDB.cpp
// S22: CGuildDB of the dump (14004C890..14004F12B). Replaces the guild SQL of the 9.5 CExDataServerProtocol
// (m_GuildDB, m_GuildMemberDB, m_UnionDB, m_GMatchingDB...).
#include "stdafx.h"
#include "GuildDB.h"
#include "GuildClass.h"
#include "TUnionEx.h"
#include "TLog.h"
#include "winutil.h"

CGuildDB g_GuildDB;	// 1402687F8

// 14004C890
CGuildDB::CGuildDB()
{
	InitializeCriticalSection(&this->m_UnionLock);
	InitializeCriticalSection(&this->m_MemberLock);
	InitializeCriticalSection(&this->m_UnusedLock);
	InitializeCriticalSection(&this->m_GuildLock);
}

CGuildDB::~CGuildDB()
{
	DeleteCriticalSection(&this->m_GuildLock);
	DeleteCriticalSection(&this->m_UnusedLock);
	DeleteCriticalSection(&this->m_MemberLock);
	DeleteCriticalSection(&this->m_UnionLock);
}

// 14004C9C0
BOOL CGuildDB::Connect()
{
	if ( this->m_GuildDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (GUILD)");
		return FALSE;
	}

	if ( this->m_GuildMemberDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (GUILDMEMBER)");
		return FALSE;
	}

	if ( this->m_GuildMarkDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (GUILDMARK)");
		return FALSE;
	}

	if ( this->m_UnionDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (UNION)");
		return FALSE;
	}

	return TRUE;
}

// 14004CBE0: 0 = created, 1 = WZ_GuildCreate error, 2 = guild name already used, 4 = query error,
// other = WZ_GuildCreate result
int CGuildDB::CreateDBGuild(char * szGuildName, char * szMaster, BYTE * lpMark)
{
	int iResult = 0;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("SELECT G_Name FROM Guild WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return 4;
	}

	short sqlRet = this->m_GuildMemberDB.Fetch();

	if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return 2;
	}

	this->m_GuildMemberDB.Close();

	EnterCriticalSection(&this->m_GuildLock);

	if ( this->m_GuildDB.ExecQuery("EXEC WZ_GuildCreate '%s','%s'", SQL_ESCAPE(szGuildName), SQL_ESCAPE(szMaster)) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] WZ_GuildCreate Exec error Guild:[%s] Master:[%s]", szGuildName, szMaster);
		this->m_GuildDB.Close();
		LeaveCriticalSection(&this->m_GuildLock);
		LeaveCriticalSection(&this->m_MemberLock);
		return 1;
	}

	sqlRet = this->m_GuildDB.Fetch();

	if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		iResult = this->m_GuildDB.GetAsInteger(0);
		this->m_GuildDB.Close();

		if ( iResult == 0 )
		{
			char szQuery[128];
			sprintf(szQuery, "UPDATE Guild SET G_Mark=? WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName));
			this->m_GuildDB.SetAsBinary(szQuery, lpMark, 32);
		}
	}
	else
	{
		this->m_GuildDB.Close();
	}

	LeaveCriticalSection(&this->m_GuildLock);
	LeaveCriticalSection(&this->m_MemberLock);

	return iResult;
}

// 14004CDB0
int CGuildDB::GetDBGuildNumber(char * szGuildName)
{
	EnterCriticalSection(&this->m_GuildLock);

	this->m_GuildDB.ExecQuery("SELECT Number FROM Guild WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName));
	this->m_GuildDB.Fetch();
	int iNumber = this->m_GuildDB.GetAsInteger(0);
	this->m_GuildDB.Close();

	LeaveCriticalSection(&this->m_GuildLock);

	return iNumber;
}

// 14004CE30
void CGuildDB::LoadUnion()
{
	g_UnionEx.SetGuildDB(this);
	g_UnionEx.SetGuildClass(&g_GuildClass);
	g_UnionEx.LoadUnion();
}

// 14004CE70
BOOL CGuildDB::LoadGuild()
{
	int iRival = 0;
	int iUnion = 0;
	ULONGLONG dwStartTick = GetTickCount64();

	if ( this->m_GuildDB.ExecQuery("SELECT * FROM Guild") == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: Guild Data Load Fail!");
		this->m_GuildDB.Close();
		return FALSE;
	}

	char szGuildName[11] = { 0 };
	char szMaster[11] = { 0 };
	char szMember[11] = { 0 };
	char szNotice[61] = { 0 };
	BYTE btMark[32] = { 0 };
	char szQuery[256];

	short sqlRet = this->m_GuildDB.Fetch();

	while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		int iNumber = this->m_GuildDB.GetAsInteger("Number");
		this->m_GuildDB.GetAsString("G_Name", szGuildName, 8);
		this->m_GuildDB.GetAsString("G_Master", szMaster, 10);
		this->m_GuildDB.GetAsString("G_Notice", szNotice, 60);
		int iScore = this->m_GuildDB.GetAsInteger("G_Score");

		sprintf(szQuery, "SELECT G_Notice FROM Guild WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName));
		this->m_GuildMarkDB.GetAsBinary(szQuery, (LPBYTE)szNotice, 60);

		sprintf(szQuery, "SELECT G_Mark FROM Guild WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName));
		this->m_GuildMarkDB.GetAsBinary(szQuery, btMark, 32);

		GUILD_INFO_STRUCT * lpGuild = g_GuildClass.AddGuild(iNumber, szGuildName, btMark, szMaster, szNotice, iScore);

		if ( lpGuild == NULL )
		{
			// the dump logs the rival / union of the previous guild
			g_Log.Add(LOG_MAIN, "[ExDB] Error: Can't add Guild [%s][%s][%d][%d]", szGuildName, szMaster, iRival, iUnion);
		}
		else
		{
			iRival = this->m_GuildDB.GetAsInteger("G_Rival");
			iUnion = this->m_GuildDB.GetAsInteger("G_Union");
			lpGuild->m_iUnionGuild = iUnion;
			lpGuild->m_iRivalGuild = iRival;

			g_GuildClass.SetGuildType(szGuildName, this->m_GuildDB.GetAsInteger("G_Type"));

			this->m_GuildMemberDB.ExecQuery("SELECT * FROM GuildMember WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName));

			short sqlMemberRet = this->m_GuildMemberDB.Fetch();

			while ( sqlMemberRet != SQL_NO_DATA && sqlMemberRet != SQL_ERROR )
			{
				int iStatus = this->m_GuildMemberDB.GetAsInteger("G_Status");
				this->m_GuildMemberDB.GetAsString("G_Name", szGuildName, 8);
				this->m_GuildMemberDB.GetAsString("Name", szMember, 10);

				g_GuildClass.AddMember(szGuildName, szMember, (BYTE)iStatus);

				sqlMemberRet = this->m_GuildMemberDB.Fetch();
			}

			this->m_GuildMemberDB.Close();
		}

		sqlRet = this->m_GuildDB.Fetch();
	}

	this->m_GuildMarkDB.Close();
	this->m_GuildDB.Close();

	g_Log.Add(LOG_MAIN, "[ExDB] Guild Load Completed, total:%d, Time:%I64d ms", g_GuildClass.GetCount(), GetTickCount64() - dwStartTick);

	this->LoadUnion();

	return TRUE;
}

// 14004D230
BOOL CGuildDB::UpdateScore(char * szGuildName, int iScore)
{
	EnterCriticalSection(&this->m_GuildLock);

	if ( this->m_GuildDB.ExecQuery("UPDATE Guild SET G_Score=%d WHERE G_Name = '%s'", iScore, SQL_ESCAPE(szGuildName)) == FALSE )
	{
		this->m_GuildDB.Close();
		LeaveCriticalSection(&this->m_GuildLock);
		return FALSE;
	}

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error : %s Guild not found", szGuildName);
		this->m_GuildDB.Close();
		LeaveCriticalSection(&this->m_GuildLock);
		return FALSE;
	}

	lpGuild->m_iScore = iScore;
	g_Log.Add(LOG_MAIN, "[ExDB] [%s] Guild Score Update %d", lpGuild->m_szGuildName, iScore);

	this->m_GuildDB.Close();
	LeaveCriticalSection(&this->m_GuildLock);

	return TRUE;
}

// 14004D300
BOOL CGuildDB::SaveNotice(char * szGuildName, char * szNotice)
{
	// original defect, guarded: the dump doubles the quotes in place (SQLSyntexCheckConvert 140071A00) in the packet of
	// 140032470, so a notice with quotes ran past its 60 bytes and the doubled text went to the guild cache and to every
	// GameServer (head 38). The notice is kept as it comes (60 bytes) and only the statement gets the escaped copy.
	if ( szNotice == NULL )
	{
		return FALSE;
	}

	EnterCriticalSection(&this->m_GuildLock);

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: %s Guild not found", szGuildName);
		this->m_GuildDB.Close();
		LeaveCriticalSection(&this->m_GuildLock);
		return FALSE;
	}

	if ( this->m_GuildDB.ExecQuery("UPDATE Guild SET G_Notice='%s' WHERE G_Name = '%s'", SQL_ESCAPE(szNotice), SQL_ESCAPE(szGuildName)) == FALSE )
	{
		this->m_GuildDB.Close();
		LeaveCriticalSection(&this->m_GuildLock);
		return FALSE;
	}

	g_Log.Add(LOG_MAIN, "[ExDB] [%s] Guild Notice Update: %s", szGuildName, szNotice);
	strncpy(lpGuild->m_szNotice, szNotice, 60);

	this->m_GuildDB.Close();
	LeaveCriticalSection(&this->m_GuildLock);

	return TRUE;
}

// 14004D410
BOOL CGuildDB::UpdateGuildMemberStatus(char * szGuildName, char * szMemberName, int iStatus)
{
	EnterCriticalSection(&this->m_UnionLock);

	if ( this->m_UnionDB.ExecQuery("UPDATE GuildMember SET G_Status = %d WHERE Name = '%s'", iStatus, SQL_ESCAPE(szMemberName)) == FALSE )
	{
		this->m_UnionDB.Close();
		LeaveCriticalSection(&this->m_UnionLock);
		return FALSE;
	}

	g_Log.Add(LOG_MAIN, "[ExDB] Update Guild Member Status : %d", iStatus);

	if ( g_GuildClass.SetGuildMemberStatus(szGuildName, szMemberName, iStatus) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: Guild Member Status : %s Guild not found", szGuildName);
		this->m_UnionDB.Close();
		LeaveCriticalSection(&this->m_UnionLock);
		return FALSE;
	}

	this->m_UnionDB.Close();
	LeaveCriticalSection(&this->m_UnionLock);

	return TRUE;
}

// 14004D4F0
BOOL CGuildDB::UpdateGuildType(char * szGuildName, int iGuildType)
{
	EnterCriticalSection(&this->m_UnionLock);

	if ( this->m_UnionDB.ExecQuery("UPDATE Guild SET G_Type=%d WHERE G_Name = '%s'", iGuildType, SQL_ESCAPE(szGuildName)) == FALSE )
	{
		this->m_UnionDB.Close();
		LeaveCriticalSection(&this->m_UnionLock);
		return FALSE;
	}

	g_Log.Add(LOG_MAIN, "[ExDB] Update Guild Additional Info #GuildType: %d", iGuildType);

	if ( g_GuildClass.SetGuildType(szGuildName, iGuildType) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: Guild Additional Info #GuildType: %s Guild not found", szGuildName);
		this->m_UnionDB.Close();
		LeaveCriticalSection(&this->m_UnionLock);
		return FALSE;
	}

	this->m_UnionDB.Close();
	LeaveCriticalSection(&this->m_UnionLock);

	return TRUE;
}

// 14004D5C0
BOOL CGuildDB::UpdateGuildUnion(int iGuildNumber, int iUnionNumber)
{
	EnterCriticalSection(&this->m_UnionLock);

	if ( this->m_UnionDB.ExecQuery("UPDATE Guild SET G_Union=%d WHERE Number=%d", iUnionNumber, iGuildNumber) == FALSE )
	{
		this->m_UnionDB.Close();
		LeaveCriticalSection(&this->m_UnionLock);
		return FALSE;
	}

	g_Log.Add(LOG_MAIN, "[ExDB] Update Guild Union [ %d ] Join to [ %d ]", iGuildNumber, iUnionNumber);

	this->m_UnionDB.Close();
	LeaveCriticalSection(&this->m_UnionLock);

	return TRUE;
}

// 14004D670
BOOL CGuildDB::UpdateGuildRival(int iGuildNumber, int iRivalNumber)
{
	EnterCriticalSection(&this->m_UnionLock);

	if ( this->m_UnionDB.ExecQuery("UPDATE Guild SET G_Rival=%d WHERE Number=%d", iRivalNumber, iGuildNumber) == FALSE )
	{
		this->m_UnionDB.Close();
		LeaveCriticalSection(&this->m_UnionLock);
		return FALSE;
	}

	g_Log.Add(LOG_MAIN, "[ExDB] Update Guild Rival [ %d ] Join to [ %d ]", iGuildNumber, iRivalNumber);

	this->m_UnionDB.Close();
	LeaveCriticalSection(&this->m_UnionLock);

	return TRUE;
}

// 14004D720
BOOL CGuildDB::GetGuildMemberInfo(char * szMemberName, GUILD_MEMBER_DB_INFO * lpInfo)
{
	char szName[11];

	EnterCriticalSection(&this->m_MemberLock);

	memcpy(szName, szMemberName, 10);
	szName[10] = 0;

	if ( this->m_GuildMemberDB.ExecQuery("SELECT G_Name, G_Level, G_Status FROM GuildMember WHERE Name='%s'", SQL_ESCAPE(szName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	short sqlRet = this->m_GuildMemberDB.Fetch();

	if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.GetAsString("G_Name", lpInfo->szGuildName, 8);
	lpInfo->iLevel = this->m_GuildMemberDB.GetAsInteger("G_Level");
	lpInfo->iStatus = this->m_GuildMemberDB.GetAsInteger("G_Status");

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004D820: days since the last guild leave, -1 = never left a guild
int CGuildDB::GetGuildLeaveDays(char * szName)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("SELECT last_leave_date_convert FROM IGC_GuildLeaveDate WHERE name = '%s'", SQL_ESCAPE(szName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return -1;
	}

	short sqlRet = this->m_GuildMemberDB.Fetch();

	if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return -1;
	}

	__int64 iLeaveDate = this->m_GuildMemberDB.GetAsInteger64("last_leave_date_convert");
	int iDays = (int)((_time64(NULL) - iLeaveDate) / 86400);

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iDays;
}

// 14004D900
int CGuildDB::GetGuildAverageLevel(char * szGuildName)
{
	char szName[11] = { 0 };
	int iTotalLevel = 0;
	int iCount = 0;

	EnterCriticalSection(&this->m_MemberLock);
	EnterCriticalSection(&this->m_GuildLock);

	if ( this->m_GuildMemberDB.ExecQuery("SELECT Name FROM GuildMember WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName)) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			this->m_GuildMemberDB.GetAsString("Name", szName, 11);

			this->m_GuildDB.ExecQuery("SELECT cLevel, mLevel FROM Character WHERE Name = '%s'", SQL_ESCAPE(szName));

			short sqlCharRet = this->m_GuildDB.Fetch();

			if ( sqlCharRet != SQL_NO_DATA && sqlCharRet != SQL_ERROR )
			{
				iTotalLevel += this->m_GuildDB.GetAsInteger("cLevel");
				iTotalLevel += this->m_GuildDB.GetAsInteger("mLevel");
				iCount++;
			}

			this->m_GuildDB.Close();

			sqlRet = this->m_GuildMemberDB.Fetch();
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_GuildLock);
	LeaveCriticalSection(&this->m_MemberLock);

	// the dump divides without checking the member count (division by zero for a guild without members)
	if ( iCount == 0 )
	{
		return 0;
	}

	return iTotalLevel / iCount;
}

// 14004DA90
BOOL CGuildDB::DelDBGuild(char * szGuildName)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("DELETE FROM Guild WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004DB20
BOOL CGuildDB::IsDBGuildMemberExists(char * szName)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("SELECT Name FROM GuildMember WHERE Name='%s'", SQL_ESCAPE(szName)) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			this->m_GuildMemberDB.Close();
			LeaveCriticalSection(&this->m_MemberLock);
			return TRUE;
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return FALSE;
}

// 14004DBC0
BOOL CGuildDB::IsDBGuildMasterExists(char * szName)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("SELECT G_Master FROM Guild WHERE G_Master='%s'", SQL_ESCAPE(szName)) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			this->m_GuildMemberDB.Close();
			LeaveCriticalSection(&this->m_MemberLock);
			return TRUE;
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return FALSE;
}

// 14004DC60
BOOL CGuildDB::AddDBGuildMember(char * szGuildName, char * szMemberName)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("INSERT GuildMember (Name, G_Name) VALUES ('%s','%s')", SQL_ESCAPE(szMemberName), SQL_ESCAPE(szGuildName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004DCF0
BOOL CGuildDB::DelDBGuildMember(char * szMemberName)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("DELETE FROM GuildMember WHERE Name='%s'", SQL_ESCAPE(szMemberName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004DD80
BOOL CGuildDB::DelAllDBGuildMember(char * szGuildName)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("DELETE FROM GuildMember WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004DE10
BOOL CGuildDB::SetGuildLeaveDate(char * szName)
{
	EnterCriticalSection(&this->m_MemberLock);

	this->m_GuildMemberDB.ExecQuery("SELECT name FROM IGC_GuildLeaveDate WHERE name = '%s'", SQL_ESCAPE(szName));

	short sqlRet = this->m_GuildMemberDB.Fetch();

	if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		this->m_GuildMemberDB.Close();
		this->m_GuildMemberDB.ExecQuery("UPDATE IGC_GuildLeaveDate SET last_leave_date = GETDATE(), last_leave_date_convert = %I64d WHERE name = '%s'", _time64(NULL), SQL_ESCAPE(szName));
	}
	else
	{
		this->m_GuildMemberDB.Close();
		this->m_GuildMemberDB.ExecQuery("INSERT INTO IGC_GuildLeaveDate (name, last_leave_date, last_leave_date_convert) VALUES ('%s', GETDATE(), %I64d)", SQL_ESCAPE(szName), _time64(NULL));
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004DEF0: the buff is inserted for every member of the guild
BOOL CGuildDB::PeriodBuffInsert(char * szGuildName, WORD wBuffIndex, BYTE btEffectType1, BYTE btEffectType2, DWORD dwDuration, __int64 lExpireDate)
{
	EnterCriticalSection(&this->m_MemberLock);

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

	if ( lpGuild == NULL )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][PeriodBuff] Error: %s Guild not found", szGuildName);
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	int iQueryCount = 0;

	for ( int i = 0; i < MAX_MEMBER_GUILD; i++ )
	{
		if ( strlen(lpGuild->m_szMemberName[i]) == 0 || lpGuild->m_btUse[i] != 1 )
		{
			continue;
		}

		if ( iQueryCount == 10 )
		{
			iQueryCount = 0;
			Sleep(1);
		}

		iQueryCount++;

		if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_PeriodBuffInsert '%s', %d, %d, %d, %d, %I64d", SQL_ESCAPE(lpGuild->m_szMemberName[i]), wBuffIndex, btEffectType1, btEffectType2, dwDuration, lExpireDate) == FALSE )
		{
			this->m_GuildMemberDB.Close();
			// the dump logs the name of the guild master (slot 0)
			g_Log.Add(LOG_MAIN, "[ExDB] Error: Period Buff Insert Name [%s] GuildName [%s]", lpGuild->m_szMemberName[0], lpGuild->m_szGuildName);
			LeaveCriticalSection(&this->m_MemberLock);
			return FALSE;
		}

		this->m_GuildMemberDB.Close();
	}

	LeaveCriticalSection(&this->m_MemberLock);
	return TRUE;
}

// 14004E090
BOOL CGuildDB::GuildMemberBuffDelete(WORD * lpBuffIndex, BYTE btCount)
{
	EnterCriticalSection(&this->m_MemberLock);

	for ( int i = 0; i < btCount; i++ )
	{
		if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GuildMemberBuffDelete %d", lpBuffIndex[i]) == FALSE )
		{
			this->m_GuildMemberDB.Close();
			LeaveCriticalSection(&this->m_MemberLock);
			return FALSE;
		}

		this->m_GuildMemberDB.Close();
	}

	LeaveCriticalSection(&this->m_MemberLock);
	return TRUE;
}

// reader of one guild matching board entry (shared by 14004E140 / 14004E370)
static void ReadGuildMatchingListEntry(CQuery * lpQuery, CQuery * lpMarkQuery, _stGuildMatchingList * lpEntry)
{
	char szQuery[64];

	lpEntry->nBoardNumber = lpQuery->GetAsInteger("identNo");
	lpQuery->GetAsString("GuildName", lpEntry->szGuildName, 9);
	lpQuery->GetAsString("GuildMasterName", lpEntry->szRegistrant, 11);
	lpEntry->nGuildNumber = lpQuery->GetAsInteger("GuildNum");
	lpEntry->nGuildMasterLevel = lpQuery->GetAsInteger("GuildMasterLevel");
	lpEntry->btGuildMemberCnt = lpQuery->GetAsInteger("GuildMemberCnt");
	lpQuery->GetAsString("Memo", lpEntry->szMemo, 41);
	lpEntry->btGensType = lpQuery->GetAsInteger("GensType");
	lpQuery->GetAsString("Description", lpEntry->szDescription, 101);
	lpEntry->wReqMinLevel = lpQuery->GetAsInteger("ReqMinLevel");
	lpEntry->wReqMaxLevel = lpQuery->GetAsInteger("ReqMaxLevel");
	lpEntry->wGuildAverageLevel = lpQuery->GetAsInteger("GuildAverageLevel");

	sprintf(szQuery, "SELECT G_Mark FROM Guild WHERE G_Name = '%s'", SQL_ESCAPE(lpEntry->szGuildName));
	lpMarkQuery->GetAsBinary(szQuery, lpEntry->btGuildMark, 32);
}

// 14004E140: number of entries read (max 9)
int CGuildDB::GetGuildMatchingList(int nPage, _stGuildMatchingList * lpList)
{
	int iCount = 0;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetGuildMatchingList %d, %d", nPage, 9) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			ReadGuildMatchingListEntry(&this->m_GuildMemberDB, &this->m_GuildMarkDB, &lpList[iCount]);
			iCount++;

			if ( iCount >= 9 )
			{
				break;
			}

			sqlRet = this->m_GuildMemberDB.Fetch();
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iCount;
}

// 14004E370: -1 = bad keyword, 0 = no keyword. The dump returns 1 (not the entry count) after the query.
int CGuildDB::GetGuildMatchingListKeyword(int nPage, char * szKeyword, _stGuildMatchingList * lpList)
{
	if ( PercentSyntaxCheck(szKeyword) == FALSE )
	{
		return -1;
	}

	EnterCriticalSection(&this->m_MemberLock);

	if ( szKeyword == NULL )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return 0;
	}

	int iCount = 0;

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetGuildMatchingListKeyword %d, %d, '%s'", nPage, 9, SQL_ESCAPE(szKeyword)) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			ReadGuildMatchingListEntry(&this->m_GuildMemberDB, &this->m_GuildMarkDB, &lpList[iCount]);
			iCount++;

			if ( iCount >= 9 )
			{
				break;
			}

			sqlRet = this->m_GuildMemberDB.Fetch();
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return 1;
}

// 14004E5F0
int CGuildDB::GetGuildMatchingListCount()
{
	int iCount = 0;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetGuildMatchingListCount") == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iCount = this->m_GuildMemberDB.GetAsInteger("Count");
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iCount;
}

// 14004E680
BOOL CGuildDB::InsertGuildMatchingList(_stGuildMatchingList stList)
{
	char szGuildName[9];
	char szRegistrant[11];
	char szMemo[41];
	char szDescription[101];

	EnterCriticalSection(&this->m_MemberLock);

	memcpy(szGuildName, stList.szGuildName, 8);
	szGuildName[8] = 0;
	memcpy(szRegistrant, stList.szRegistrant, 10);
	szRegistrant[10] = 0;
	memcpy(szMemo, stList.szMemo, 40);
	szMemo[40] = 0;
	memcpy(szDescription, stList.szDescription, 100);
	szDescription[100] = 0;

	BOOL bResult = this->m_GuildMemberDB.ExecQuery("EXEC IGC_InsertGuildMatchingList '%s', '%s', %d, %d, %d, \"%s\", %d, \"%s\", %d, %d, %d",
		SQL_ESCAPE(szGuildName), SQL_ESCAPE(szRegistrant), stList.nGuildNumber, stList.nGuildMasterLevel, stList.btGuildMemberCnt,
		SQL_ESCAPE_DQ(szMemo), stList.btGensType, SQL_ESCAPE_DQ(szDescription), stList.wReqMinLevel, stList.wReqMaxLevel, stList.wGuildAverageLevel);

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return bResult;
}

// 14004E880
int CGuildDB::GetGuildMatchingRegCheck(int nGuildNumber)
{
	int iCount = 0;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetGuildMatchingRegCheck %d", nGuildNumber) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iCount = this->m_GuildMemberDB.GetAsInteger("Count");
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iCount;
}

// 14004E920
int CGuildDB::DeleteGuildMatchingData(int nGuildNumber)
{
	int iResult = 0;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_DeleteGuildMatchingData %d", nGuildNumber) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iResult = this->m_GuildMemberDB.GetAsInteger("Result");
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iResult;
}

// 14004E9C0
BOOL CGuildDB::InsertGuildMatchingWaitList(_stGuildMatchingAllowListDB stAllowList)
{
	char szName[11];

	EnterCriticalSection(&this->m_MemberLock);

	memcpy(szName, stAllowList.szApplicantName, 10);
	szName[10] = 0;

	if ( strcmp(szName, "") == 0 )
	{
		// the dump returns without leaving the lock
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_InsertGuildMatchingWaitList %d,'%s',%d,%d,%d", stAllowList.nGuildNumber, SQL_ESCAPE(szName),
		stAllowList.btApplicantClass, stAllowList.nApplicantLevel, stAllowList.btState) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004EAD0: -1 = not in a wait list
int CGuildDB::GetGuildMatchingWaitState(char * szName)
{
	char szCharName[11];
	int iState = -1;

	EnterCriticalSection(&this->m_MemberLock);

	memcpy(szCharName, szName, 10);
	szCharName[10] = 0;

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetGuildMatchingWaitState '%s', %d", SQL_ESCAPE(szCharName), 0) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iState = this->m_GuildMemberDB.GetAsInteger("State");
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iState;
}

// 14004EB90
BOOL CGuildDB::DelGuildMatchingWaitState(char * szName)
{
	char szCharName[11];

	EnterCriticalSection(&this->m_MemberLock);

	memcpy(szCharName, szName, 10);
	szCharName[10] = 0;

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_DelGuildMatchingWaitState '%s'", SQL_ESCAPE(szCharName)) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004EC40: number of applicants read
int CGuildDB::GetWaitGuildMatching(int nGuildNumber, _stGuildMatchingAllowList * lpList)
{
	int iCount = 0;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetWaitGuildMatching %d, %d", nGuildNumber, 0) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			lpList[iCount].btClass = this->m_GuildMemberDB.GetAsInteger("ApplicantClass");
			lpList[iCount].nLevel = this->m_GuildMemberDB.GetAsInteger("ApplicantLevel");
			this->m_GuildMemberDB.GetAsString("ApplicantName", lpList[iCount].szName, 10);
			iCount++;

			sqlRet = this->m_GuildMemberDB.Fetch();
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iCount;
}

// 14004ED30
int CGuildDB::SetGuildMatchingWaitState(char * szName, int iState)
{
	int iResult = 0;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_SetGuildMatchingWaitState '%s', %d", SQL_ESCAPE(szName), iState) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iResult = this->m_GuildMemberDB.GetAsInteger("result");
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iResult;
}

// 14004EDE0
BOOL CGuildDB::GetGuildMatchingWaitStateList(char * szName, char * szGuildName, char * szGuildMasterName)
{
	BOOL bResult = FALSE;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetGuildMatchingWaitStateList '%s'", SQL_ESCAPE(szName)) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			this->m_GuildMemberDB.GetAsString("GuildName", szGuildName, 8);
			this->m_GuildMemberDB.GetAsString("GuildMasterName", szGuildMasterName, 10);
			bResult = TRUE;
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return bResult;
}

// 14004EEB0: -1 = no answer
int CGuildDB::GetGuildMatchingAcceptNRejectInfo(char * szName)
{
	int iState = -1;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_GetGuildMatchingAcceptNRejectInfo '%s'", SQL_ESCAPE(szName)) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iState = this->m_GuildMemberDB.GetAsInteger("State");
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iState;
}

// 14004EF50
int CGuildDB::IsApplicantListGuildMatching(int nGuildNumber)
{
	int iResult = -1;

	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_IsApplicantListGuildMatching %d", nGuildNumber) == TRUE )
	{
		short sqlRet = this->m_GuildMemberDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			iResult = this->m_GuildMemberDB.GetAsInteger("result");
		}
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return iResult;
}

// 14004EFF0
BOOL CGuildDB::UpdateGuildMatchingMemberCount(char * szGuildName, int iCount)
{
	EnterCriticalSection(&this->m_MemberLock);

	if ( this->m_GuildMemberDB.ExecQuery("EXEC IGC_UpdateGuildMatchingMemberCount '%s', %d", SQL_ESCAPE(szGuildName), iCount) == FALSE )
	{
		this->m_GuildMemberDB.Close();
		LeaveCriticalSection(&this->m_MemberLock);
		return FALSE;
	}

	this->m_GuildMemberDB.Close();
	LeaveCriticalSection(&this->m_MemberLock);

	return TRUE;
}

// 14004F080: 1 = read, -1 = not found
int CGuildDB::GetGuildBuff(int iGuildNumber, int * lpGuildBuff)
{
	EnterCriticalSection(&this->m_GuildLock);

	if ( this->m_GuildDB.ExecQuery("SELECT G_Buff FROM Guild WHERE Number = %d", iGuildNumber) == TRUE && this->m_GuildDB.Fetch() != SQL_NO_DATA )
	{
		*lpGuildBuff = this->m_GuildDB.GetAsInteger("G_Buff");
		this->m_GuildDB.Close();
		// original defect, guarded: the dump (14004F080) calls the lock function again here instead of the unlock (the lock
		// stays taken and the other ExDataServer queue thread blocks); the lock is released here
		LeaveCriticalSection(&this->m_GuildLock);
		return 1;
	}

	this->m_GuildDB.Close();
	// original defect, guarded: same double lock of the dump
	LeaveCriticalSection(&this->m_GuildLock);

	return -1;
}
