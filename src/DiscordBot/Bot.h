// Bot.h: worker thread of the DiscordBot: periodic tasks, slash commands, account linking, notifications.
#pragma once

#include <atomic>
#include <string>

class Bot
{
public:
	void Start();
	void Stop();
	void RequestReload();
	void RequestReconnect();

private:
	void ThreadMain();
	std::atomic<bool> m_bStop{ false };
	std::atomic<bool> m_bReload{ false };
};

extern Bot g_Bot;

// Paths of the configuration files (next to the exe).
std::string IniPath();
std::string NotificationsPath();
