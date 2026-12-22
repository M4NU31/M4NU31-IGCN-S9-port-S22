// BotDb.cpp: small database helpers of the bot worker (code lookup for the account linking).
#include "Database.h"

#include <cstdlib>
#include <windows.h>
#include <sql.h>
#include <sqlext.h>

// Uses Database::Execute through a friend-like wrapper: implemented with the public Execute? It is private.
// So this file defines the lookup as a method added to Database below. See Database.h (LookupCode).

bool Database::LookupCode(const std::string& strCode, std::string& strDiscordId, int& iState)
{
	std::vector<std::vector<std::string>> rows;

	if (!Execute("SELECT DiscordId, CASE WHEN UsedAt IS NULL AND ExpiresAt > GETDATE() THEN 1 ELSE 2 END FROM IGC_DiscordLinkCode WHERE Code = ?",
		{ strCode }, &rows))
	{
		return false;
	}

	if (rows.empty())
	{
		iState = 0;
		strDiscordId.clear();
		return true;
	}

	strDiscordId = rows[0][0];
	iState = atoi(rows[0][1].c_str());
	return true;
}
