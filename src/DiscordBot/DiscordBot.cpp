// DiscordBot.cpp: entry point of IGC.DiscordBot.
//
// A Discord bot for the Season 22 server suite, with the same window as the other servers. It connects to Discord
// (gateway WebSocket + REST, WinHTTP), reads the game database (players online, rankings, characters, account links)
// and the event schedules in IGCData, and posts status, rankings, events and notifications to configured channels.
// Configuration: DiscordBot.ini, DiscordBot_texts_XX.ini, DiscordBot_notifications.ini next to the exe.

#include "Bot.h"
#include "BotWindow.h"
#include "Config.h"
#include "Log.h"
#include "Util.h"

#include <windows.h>

static void OnClose()
{
	g_Bot.Stop();
}

static void OnReload()
{
	g_Bot.RequestReload();
}

static void OnReconnect()
{
	Log("[Discord] reconnect requested from the menu");
	g_Bot.RequestReconnect();
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
	HANDLE hMutex = CreateMutexA(NULL, TRUE, "IGC_DISCORDBOT_SINGLE_INSTANCE");
	if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS)
	{
		MessageBoxA(NULL, "IGC.DiscordBot is already running.", "DiscordBot", MB_OK | MB_ICONWARNING);
		return 1;
	}

	bool bConfigFound = LoadConfig(IniPath());
	LogInit(g_Config.LogToFile);

	std::string strTitle = Fmt("[%s] IGC.DiscordBot [%s] [DB: %s / %s]", DISCORDBOT_VERSION,
		g_Config.ServerName.c_str(), g_Config.DbServer.c_str(), g_Config.DbDatabase.c_str());

	if (!BotWindowCreate(hInstance, Utf8ToAnsi(strTitle)))
	{
		MessageBoxA(NULL, "The DiscordBot window cannot be created.", "DiscordBot", MB_OK | MB_ICONERROR);
		return 1;
	}

	BotWindowSetCloseHandler(OnClose);
	BotWindowSetReloadHandler(OnReload);
	BotWindowSetReconnectHandler(OnReconnect);

	LogC(LOG_GREEN, "[DiscordBot] starting");
	LogC(LOG_ORANGE, "DiscordBot version: %s Compiled at: %s %s", DISCORDBOT_VERSION, __DATE__, __TIME__);
	if (!bConfigFound)
	{
		LogC(LOG_RED, "[DiscordBot] DiscordBot.ini not found next to the exe");
	}

	g_Bot.Start();
	int iResult = BotWindowRun();

	if (hMutex)
	{
		CloseHandle(hMutex);
	}

	return iResult;
}
