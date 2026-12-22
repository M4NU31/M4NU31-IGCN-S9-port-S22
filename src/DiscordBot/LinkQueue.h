// LinkQueue.h: file queue between the DiscordBot and the GameServer for the account linking (/discord <code> in game).
// The GameServer has no SQL connection, so it talks to the bot through small files:
//   <QueuePath>\redeem\<CODE>_<tick>.txt    written by the GameServer: the code a player typed, with account and character.
// The bot answers in
//   <QueuePath>\result\<CODE>.txt           Result=ok | invalid | expired | taken | error, read by the GameServer a moment later.
// The bot stores the codes in the table IGC_DiscordLinkCode.
#pragma once

#include <string>
#include <vector>

struct RedeemRequest
{
	std::string Code;
	std::string Account;
	std::string Character;
	std::string File;
};

class LinkQueue
{
public:
	bool EnsureFolders();
	void ReadRequests(std::vector<RedeemRequest>& out);
	void WriteResult(const std::string& strCode, const char* szResult);
	void DeleteRequest(const RedeemRequest& req);
	// Removes result files older than 10 minutes.
	void CleanResults();
};

extern LinkQueue g_LinkQueue;

// Random code of iLength characters (A-Z, 2-9, without O/0/I/1).
std::string GenerateCode(int iLength);
// Upper case, only letters and digits.
std::string NormalizeCode(const std::string& strCode);
