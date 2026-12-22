// Database.cpp: SQL Server access of the DiscordBot through ODBC.
#include "Database.h"
#include "Config.h"
#include "Log.h"
#include "Util.h"

#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include <cstdlib>

#pragma comment(lib, "odbc32.lib")

Database g_Database;

std::string ClassName(int iClass)
{
	if (iClass < 0 || iClass > 15)
	{
		return Fmt("Clase %d", iClass);
	}

	return T(Fmt("class_%d", iClass).c_str());
}

static std::string Diag(SQLSMALLINT iType, SQLHANDLE h)
{
	std::string out;
	SQLCHAR szState[6] = {};
	SQLCHAR szMsg[512] = {};
	SQLINTEGER iNative = 0;
	SQLSMALLINT iLen = 0;

	for (SQLSMALLINT i = 1; i <= 3; i++)
	{
		if (SQLGetDiagRec(iType, h, i, szState, &iNative, szMsg, sizeof(szMsg), &iLen) != SQL_SUCCESS)
		{
			break;
		}

		if (!out.empty()) out += "; ";
		out += Fmt("[%s] %s", (const char*)szState, (const char*)szMsg);
	}

	return out;
}

// braces in values of the connection string
static std::string BraceValue(const std::string& strValue)
{
	return "{" + ReplaceAll(strValue, "}", "}}") + "}";
}

bool Database::Connect()
{
	Disconnect();

	if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, (SQLHANDLE*)&m_hEnv)))
	{
		m_strError = "SQLAllocHandle(ENV) failed";
		return false;
	}

	SQLSetEnvAttr((SQLHENV)m_hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);

	if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC, (SQLHENV)m_hEnv, (SQLHANDLE*)&m_hDbc)))
	{
		m_strError = "SQLAllocHandle(DBC) failed";
		m_hDbc = NULL;
		return false;
	}

	SQLSetConnectAttr((SQLHDBC)m_hDbc, SQL_ATTR_LOGIN_TIMEOUT, (SQLPOINTER)10, 0);

	const BotConfig& c = g_Config;
	std::string strConn = "DRIVER=" + BraceValue(c.DbDriver) + ";SERVER=" + BraceValue(c.DbServer) +
		";DATABASE=" + BraceValue(c.DbDatabase) + ";";

	if (c.DbTrusted)
	{
		strConn += "Trusted_Connection=Yes;";
	}
	else
	{
		strConn += "UID=" + BraceValue(c.DbUser) + ";PWD=" + BraceValue(c.DbPassword) + ";";
	}

	if (c.DbDriver.find("18") != std::string::npos)
	{
		strConn += "TrustServerCertificate=Yes;";
	}

	SQLCHAR szOut[1024] = {};
	SQLSMALLINT iOutLen = 0;
	SQLRETURN rc = SQLDriverConnect((SQLHDBC)m_hDbc, NULL, (SQLCHAR*)strConn.c_str(), SQL_NTS, szOut, sizeof(szOut), &iOutLen, SQL_DRIVER_NOPROMPT);

	if (!SQL_SUCCEEDED(rc))
	{
		m_strError = Diag(SQL_HANDLE_DBC, (SQLHDBC)m_hDbc);
		SQLFreeHandle(SQL_HANDLE_DBC, (SQLHDBC)m_hDbc);
		m_hDbc = NULL;
		return false;
	}

	m_strError.clear();
	return true;
}

void Database::Disconnect()
{
	if (m_hDbc)
	{
		SQLDisconnect((SQLHDBC)m_hDbc);
		SQLFreeHandle(SQL_HANDLE_DBC, (SQLHDBC)m_hDbc);
		m_hDbc = NULL;
	}

	if (m_hEnv)
	{
		SQLFreeHandle(SQL_HANDLE_ENV, (SQLHENV)m_hEnv);
		m_hEnv = NULL;
	}
}

bool Database::Execute(const char* szSql, const std::vector<std::string>& vParams, std::vector<std::vector<std::string>>* pRows)
{
	if (!m_hDbc)
	{
		m_strError = "not connected";
		return false;
	}

	SQLHSTMT hStmt = NULL;

	if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, (SQLHDBC)m_hDbc, &hStmt)))
	{
		m_strError = "SQLAllocHandle(STMT) failed";
		return false;
	}

	SQLSetStmtAttr(hStmt, SQL_ATTR_QUERY_TIMEOUT, (SQLPOINTER)15, 0);

	std::vector<SQLLEN> vLen(vParams.size(), SQL_NTS);
	bool bOk = true;

	for (size_t i = 0; i < vParams.size() && bOk; i++)
	{
		SQLRETURN rc = SQLBindParameter(hStmt, (SQLUSMALLINT)(i + 1), SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR,
			vParams[i].size() > 0 ? vParams[i].size() : 1, 0, (SQLPOINTER)vParams[i].c_str(), 0, &vLen[i]);
		bOk = SQL_SUCCEEDED(rc);
	}

	SQLRETURN rc = bOk ? SQLExecDirect(hStmt, (SQLCHAR*)szSql, SQL_NTS) : SQL_ERROR;

	if (!SQL_SUCCEEDED(rc) && rc != SQL_NO_DATA)
	{
		m_strError = Diag(SQL_HANDLE_STMT, hStmt);
		SQLFreeHandle(SQL_HANDLE_STMT, hStmt);

		// connection lost? SQLSTATE 08xxx
		if (m_strError.find("[08") != std::string::npos || m_strError.find("Communication link") != std::string::npos)
		{
			SQLDisconnect((SQLHDBC)m_hDbc);
			SQLFreeHandle(SQL_HANDLE_DBC, (SQLHDBC)m_hDbc);
			m_hDbc = NULL;
		}

		return false;
	}

	if (pRows)
	{
		pRows->clear();
		SQLSMALLINT iCols = 0;
		SQLNumResultCols(hStmt, &iCols);

		while (SQL_SUCCEEDED(SQLFetch(hStmt)))
		{
			std::vector<std::string> row;

			for (SQLSMALLINT iCol = 1; iCol <= iCols; iCol++)
			{
				char szValue[512];
				SQLLEN iInd = 0;
				SQLRETURN rcGet = SQLGetData(hStmt, (SQLUSMALLINT)iCol, SQL_C_CHAR, szValue, sizeof(szValue), &iInd);
				row.push_back((SQL_SUCCEEDED(rcGet) && iInd != SQL_NULL_DATA) ? ToUtf8(szValue) : std::string());
			}

			pRows->push_back(row);
		}
	}

	SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
	return true;
}

static int ToInt(const std::string& s) { return atoi(s.c_str()); }

bool Database::OnlineCount(int& iCount)
{
	std::vector<std::vector<std::string>> rows;

	if (!Execute("SELECT COUNT(*) FROM MEMB_STAT WHERE ConnectStat = 1", {}, &rows))
	{
		return false;
	}

	iCount = rows.empty() ? 0 : ToInt(rows[0][0]);
	return true;
}

// Character columns used by every character query.
#define CHAR_COLUMNS "c.Name, c.Class, ISNULL(c.cLevel,0), ISNULL(c.mLevel,0), ISNULL(c.RESETS,0), ISNULL(c.GrandResets,0), " \
	"ISNULL((SELECT TOP 1 gm.G_Name FROM GuildMember gm WHERE gm.Name = c.Name), ''), " \
	"CASE WHEN EXISTS (SELECT 1 FROM AccountCharacter a JOIN MEMB_STAT s ON s.memb___id = a.Id " \
	"WHERE a.Id = c.AccountID AND s.ConnectStat = 1 AND a.GameIDC = c.Name) THEN 1 ELSE 0 END"

static void ReadChar(const std::vector<std::string>& row, CharInfo& out)
{
	out.Name = Trim(row[0]);
	out.Class = ToInt(row[1]) >> 4;
	out.Level = ToInt(row[2]);
	out.MasterLevel = ToInt(row[3]);
	out.Resets = ToInt(row[4]);
	out.GrandResets = ToInt(row[5]);
	out.Guild = Trim(row[6]);
	out.Online = ToInt(row[7]) != 0;
}

bool Database::Top(const std::string& strSort, int iCount, bool bAddMaster, std::vector<CharInfo>& out)
{
	std::string strLevel = bAddMaster ? "(ISNULL(c.cLevel,0) + ISNULL(c.mLevel,0))" : "ISNULL(c.cLevel,0)";
	std::string strOrder;

	if (strSort == "resets")
	{
		strOrder = "ISNULL(c.RESETS,0) DESC, " + strLevel + " DESC, c.Experience DESC";
	}
	else if (strSort == "grandresets")
	{
		strOrder = "ISNULL(c.GrandResets,0) DESC, ISNULL(c.RESETS,0) DESC, " + strLevel + " DESC";
	}
	else
	{
		strOrder = strLevel + " DESC, ISNULL(c.RESETS,0) DESC, c.Experience DESC";
	}

	std::string strSql = Fmt("SELECT TOP %d ", iCount) + CHAR_COLUMNS + " FROM Character c WHERE ISNULL(c.CtlCode,0) < 8 ORDER BY " + strOrder;
	std::vector<std::vector<std::string>> rows;

	if (!Execute(strSql.c_str(), {}, &rows))
	{
		return false;
	}

	out.clear();
	for (size_t i = 0; i < rows.size(); i++)
	{
		CharInfo ci;
		ReadChar(rows[i], ci);
		out.push_back(ci);
	}

	return true;
}

bool Database::Character(const std::string& strName, CharInfo& out, bool& bFound)
{
	std::string strSql = "SELECT " CHAR_COLUMNS " FROM Character c WHERE c.Name = ?";
	std::vector<std::vector<std::string>> rows;

	if (!Execute(strSql.c_str(), { strName }, &rows))
	{
		return false;
	}

	bFound = !rows.empty();
	if (bFound)
	{
		ReadChar(rows[0], out);
	}

	return true;
}

bool Database::AccountCharacters(const std::string& strAccount, std::vector<CharInfo>& out)
{
	std::string strSql = "SELECT " CHAR_COLUMNS " FROM Character c WHERE c.AccountID = ? ORDER BY (ISNULL(c.cLevel,0) + ISNULL(c.mLevel,0)) DESC, ISNULL(c.RESETS,0) DESC";
	std::vector<std::vector<std::string>> rows;

	if (!Execute(strSql.c_str(), { strAccount }, &rows))
	{
		return false;
	}

	out.clear();
	for (size_t i = 0; i < rows.size(); i++)
	{
		CharInfo ci;
		ReadChar(rows[i], ci);
		out.push_back(ci);
	}

	return true;
}

// ---------------------------------------------------------------------------------------------------
// linking tables

bool Database::LinkTablesExist(bool& bExist)
{
	std::vector<std::vector<std::string>> rows;

	if (!Execute("SELECT COUNT(*) FROM INFORMATION_SCHEMA.TABLES WHERE TABLE_NAME IN ('IGC_DiscordLink', 'IGC_DiscordLinkCode')", {}, &rows))
	{
		return false;
	}

	bExist = !rows.empty() && ToInt(rows[0][0]) == 2;
	return true;
}

bool Database::SaveCode(const std::string& strCode, const std::string& strDiscordId, int iExpireMinutes)
{
	// one active code per Discord user
	if (!Execute("DELETE FROM IGC_DiscordLinkCode WHERE DiscordId = ? AND UsedAt IS NULL", { strDiscordId }, NULL))
	{
		return false;
	}

	std::string strSql = Fmt("INSERT INTO IGC_DiscordLinkCode (Code, DiscordId, CreatedAt, ExpiresAt) VALUES (?, ?, GETDATE(), DATEADD(minute, %d, GETDATE()))", iExpireMinutes);
	return Execute(strSql.c_str(), { strCode, strDiscordId }, NULL);
}

bool Database::GetLink(const std::string& strDiscordId, LinkInfo& out, bool& bFound)
{
	std::vector<std::vector<std::string>> rows;

	if (!Execute("SELECT DiscordId, AccountID, ISNULL(MainCharacter,''), ISNULL(LastNick,'') FROM IGC_DiscordLink WHERE DiscordId = ?", { strDiscordId }, &rows))
	{
		return false;
	}

	bFound = !rows.empty();
	if (bFound)
	{
		out.DiscordId = rows[0][0];
		out.Account = Trim(rows[0][1]);
		out.MainCharacter = Trim(rows[0][2]);
		out.LastNick = rows[0][3];
	}

	return true;
}

bool Database::AccountLinkedToOther(const std::string& strAccount, const std::string& strDiscordId, bool& bTaken)
{
	std::vector<std::vector<std::string>> rows;

	if (!Execute("SELECT COUNT(*) FROM IGC_DiscordLink WHERE AccountID = ? AND DiscordId <> ?", { strAccount, strDiscordId }, &rows))
	{
		return false;
	}

	bTaken = !rows.empty() && ToInt(rows[0][0]) > 0;
	return true;
}

bool Database::SetLink(const std::string& strDiscordId, const std::string& strAccount, const std::string& strMainCharacter)
{
	return Execute("IF EXISTS (SELECT 1 FROM IGC_DiscordLink WHERE DiscordId = ?) "
		"UPDATE IGC_DiscordLink SET AccountID = ?, MainCharacter = ?, UpdatedAt = GETDATE() WHERE DiscordId = ? "
		"ELSE INSERT INTO IGC_DiscordLink (DiscordId, AccountID, MainCharacter) VALUES (?, ?, ?)",
		{ strDiscordId, strAccount, strMainCharacter, strDiscordId, strDiscordId, strAccount, strMainCharacter }, NULL);
}

bool Database::SetMainCharacter(const std::string& strDiscordId, const std::string& strCharacter)
{
	return Execute("UPDATE IGC_DiscordLink SET MainCharacter = ?, UpdatedAt = GETDATE() WHERE DiscordId = ?", { strCharacter, strDiscordId }, NULL);
}

bool Database::SetLastNick(const std::string& strDiscordId, const std::string& strNick)
{
	return Execute("UPDATE IGC_DiscordLink SET LastNick = ? WHERE DiscordId = ?", { strNick, strDiscordId }, NULL);
}

bool Database::DeleteLink(const std::string& strDiscordId)
{
	return Execute("DELETE FROM IGC_DiscordLink WHERE DiscordId = ?", { strDiscordId }, NULL);
}

bool Database::AllLinks(std::vector<LinkInfo>& out)
{
	std::vector<std::vector<std::string>> rows;

	if (!Execute("SELECT DiscordId, AccountID, ISNULL(MainCharacter,''), ISNULL(LastNick,'') FROM IGC_DiscordLink", {}, &rows))
	{
		return false;
	}

	out.clear();
	for (size_t i = 0; i < rows.size(); i++)
	{
		LinkInfo li;
		li.DiscordId = rows[i][0];
		li.Account = Trim(rows[i][1]);
		li.MainCharacter = Trim(rows[i][2]);
		li.LastNick = rows[i][3];
		out.push_back(li);
	}

	return true;
}

bool Database::LinkCount(int& iCount)
{
	std::vector<std::vector<std::string>> rows;

	if (!Execute("SELECT COUNT(*) FROM IGC_DiscordLink", {}, &rows))
	{
		return false;
	}

	iCount = rows.empty() ? 0 : ToInt(rows[0][0]);
	return true;
}

bool Database::MarkCodeUsed(const std::string& strCode, const std::string& strAccount, const std::string& strCharacter, const std::string& strResult)
{
	return Execute("UPDATE IGC_DiscordLinkCode SET UsedAt = GETDATE(), AccountID = ?, CharacterName = ?, Result = ? WHERE Code = ?",
		{ strAccount, strCharacter, strResult, strCode }, NULL);
}

bool Database::DeleteExpiredCodes()
{
	return Execute("DELETE FROM IGC_DiscordLinkCode WHERE ExpiresAt < DATEADD(day, -1, GETDATE())", {}, NULL);
}
