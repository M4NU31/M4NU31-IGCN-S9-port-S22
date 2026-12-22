// LogWatcher.h: tails the GameServer log folders and reports lines that match the rules of DiscordBot_notifications.ini.
#pragma once

#include <map>
#include <string>
#include <vector>

struct LogMatch
{
	std::string Type;
	std::string Server;
	std::string Text;		// the line without the [HH:MM:SS]
	std::string Message;	// formatted rule message
};

class LogWatcher
{
public:
	// Starts at the end of the current files, so old lines are not posted.
	void Start();
	void Poll(std::vector<LogMatch>& out);

private:
	struct Cursor
	{
		std::string File;
		unsigned long long Offset = 0;
		std::string Partial;
	};
	std::map<std::string, Cursor> m_Cursors;	// by folder label
	bool m_bStarted = false;
};

extern LogWatcher g_LogWatcher;
