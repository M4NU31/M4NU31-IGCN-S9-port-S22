// Database.h: SQL Server access of the DiscordBot through ODBC (same driver style as the DataServer).
// Game data is read only (SELECT). The only writes are on the bot's own tables IGC_DiscordLink / IGC_DiscordLinkCode.
#pragma once

#include <string>
#include <vector>

struct CharInfo
{
	std::string Name;
	int Class = 0;			// Character.Class >> 4
	int Level = 0;			// cLevel
	int MasterLevel = 0;	// mLevel
	int Resets = 0;			// RESETS
	int GrandResets = 0;	// GrandResets
	std::string Guild;
	bool Online = false;
	int TotalLevel(bool bAddMaster) const { return Level + (bAddMaster ? MasterLevel : 0); }
};

struct LinkInfo
{
	std::string DiscordId;
	std::string Account;		// never sent to Discord
	std::string MainCharacter;
	std::string LastNick;
};

class Database
{
public:
	bool Connect();
	void Disconnect();
	bool IsConnected() const { return m_hDbc != NULL; }

	bool OnlineCount(int& iCount);
	bool Top(const std::string& strSort, int iCount, bool bAddMaster, std::vector<CharInfo>& out);
	bool Character(const std::string& strName, CharInfo& out, bool& bFound);
	bool AccountCharacters(const std::string& strAccount, std::vector<CharInfo>& out);

	// linking tables
	bool LinkTablesExist(bool& bExist);
	bool SaveCode(const std::string& strCode, const std::string& strDiscordId, int iExpireMinutes);
	bool GetLink(const std::string& strDiscordId, LinkInfo& out, bool& bFound);
	bool AccountLinkedToOther(const std::string& strAccount, const std::string& strDiscordId, bool& bTaken);
	bool SetLink(const std::string& strDiscordId, const std::string& strAccount, const std::string& strMainCharacter);
	bool SetMainCharacter(const std::string& strDiscordId, const std::string& strCharacter);
	bool SetLastNick(const std::string& strDiscordId, const std::string& strNick);
	bool DeleteLink(const std::string& strDiscordId);
	bool AllLinks(std::vector<LinkInfo>& out);
	bool LinkCount(int& iCount);
	bool MarkCodeUsed(const std::string& strCode, const std::string& strAccount, const std::string& strCharacter, const std::string& strResult);
	bool DeleteExpiredCodes();
	// state: 0 missing, 1 valid, 2 expired or used
	bool LookupCode(const std::string& strCode, std::string& strDiscordId, int& iState);

	std::string LastError() const { return m_strError; }

private:
	void* m_hEnv = NULL;
	void* m_hDbc = NULL;
	std::string m_strError;

	// Runs a statement with string parameters. Rows are returned as text columns.
	bool Execute(const char* szSql, const std::vector<std::string>& vParams, std::vector<std::vector<std::string>>* pRows);
};

extern Database g_Database;

// Class name from the texts (class_0 .. class_15).
std::string ClassName(int iClass);
