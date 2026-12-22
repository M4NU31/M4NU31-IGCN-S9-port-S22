// Config.h: DiscordBot.ini, the texts file and DiscordBot_notifications.ini.
#pragma once

#include <map>
#include <string>
#include <vector>

struct ServerCheck
{
	std::string Name;
	std::string Host;
	int Port = 0;
};

struct EventSource
{
	std::string Name;
	std::string File;			// relative to IGCDataPath or absolute
	int DayOfWeekBase = 1;		// 1: the file uses 1 = Sunday (most event files); 0: 0 = Sunday (InvasionManager)
	bool Announce = true;
};

// One notification type -> one Discord channel.
struct NotifyChannel
{
	bool Enable = false;
	std::string ChannelId;
};

struct LogRule
{
	std::string Type;			// events, bosses, announcements, custom
	std::string Pattern;		// text contained in the log line
	std::string Message;		// {text} = the log line without the time
	std::string Server;			// only lines from this log folder label, empty = all
	int CooldownSeconds = 0;
	long long LastSent = 0;
};

struct LogFolder
{
	std::string Label;
	std::string Path;
};

struct BotConfig
{
	// [Discord]
	std::string Token;
	std::string ApplicationId;
	std::string GuildId;

	// [Server]
	std::string ServerName;
	std::string IGCDataPath;
	std::string TextsFile;

	// [Database]
	std::string DbDriver;
	std::string DbServer;
	std::string DbDatabase;
	std::string DbUser;
	std::string DbPassword;
	bool DbTrusted = false;

	// [Channels]
	std::string StatusChannelId;
	std::string RankingChannelId;
	std::string LogChannelId;
	std::string EventsPanelChannelId;	// [Channels] EventsPanel

	// message ids of the permanent panels, saved in [Panels] of DiscordBot.ini
	std::string StatusMessageId;
	std::string StatusMessageChannelId;
	std::string RankingMessageId;
	std::string RankingMessageChannelId;
	std::string EventsPanelMessageId;
	std::string EventsPanelMessageChannelId;

	// [Features]
	bool Presence = true;
	bool StatusEmbed = true;
	bool Commands = true;
	bool EventAnnouncements = true;
	bool RankingMessage = false;
	bool LogNotifications = true;
	bool AccountLink = true;
	bool NicknameSync = true;
	bool LinkedRole = false;
	bool ResetsEnabled = true;
	bool EventsPanel = false;

	// [Intervals]
	int PresenceSeconds = 60;
	int StatusSeconds = 120;
	int RankingSeconds = 600;
	int NicknameSeconds = 300;
	int EventCheckSeconds = 30;
	int LogCheckSeconds = 5;
	int LinkCheckSeconds = 5;
	int ServerCheckTimeoutMs = 1500;
	int ReconnectMinSeconds = 5;
	int ReconnectMaxSeconds = 300;

	// [Presence]
	int PresenceType = 3;		// 0 playing, 2 listening, 3 watching, 5 competing
	std::string PresenceText;	// empty = texts "presence"

	// [Status]
	std::vector<ServerCheck> Servers;

	// [Top]
	int TopCount = 10;
	std::string TopSort = "level";	// level, resets, grandresets
	bool TopAddMasterLevel = true;

	// [Events]
	int AnnounceMinutesBefore = 10;
	int UpcomingCount = 8;
	std::vector<EventSource> Events;

	// [Link]
	int CodeLength = 6;
	int CodeExpireMinutes = 10;
	std::string GameCommand = "/discord";
	std::string QueuePath = "linkqueue";
	bool AllowRelink = true;

	// [Nickname]
	std::string NicknameFormat;			// empty = from texts
	std::string NicknameFormatNoResets;
	std::string LinkedRoleId;
	bool NicknameOnlyOnline = false;

	// [Notifications] type -> channel
	std::map<std::string, NotifyChannel> Notify;

	// [Log]
	bool LogToFile = true;
	bool LogCommands = true;

	// notifications file
	std::vector<LogFolder> LogFolders;
	std::vector<LogRule> LogRules;

	std::string NotifyChannelFor(const std::string& strType) const;
};

extern BotConfig g_Config;

// Loads DiscordBot.ini (creates nothing). Returns false when the file does not exist.
bool LoadConfig(const std::string& strIniPath);
// Loads DiscordBot_notifications.ini (log folders and rules). Missing file = no log notifications.
bool LoadNotifications(const std::string& strPath);
// Writes one key of DiscordBot.ini (comments and other keys are kept).
bool SaveIniValue(const std::string& strIniPath, const char* szSection, const char* szKey, const std::string& strValue);

// Texts (DiscordBot_texts_XX.ini, UTF-8). Missing keys use the built-in Spanish defaults.
bool LoadTexts(const std::string& strPath);
std::string T(const char* szKey);
