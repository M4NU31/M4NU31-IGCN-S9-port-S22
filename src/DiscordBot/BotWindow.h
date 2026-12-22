// BotWindow.h: main window of the DiscordBot. Same layout as the DataServer / ChatServer window: title,
// menu, state band, colored log view and status bar. The log and status functions can be called from any thread.
#pragma once

#include <windows.h>

#include <string>

#define DISCORDBOT_VERSION "1.0.0"

// Creates and shows the window. Returns false when it cannot be created.
bool BotWindowCreate(HINSTANCE hInstance, const std::string& strTitle);

// Message loop of the window. Returns when the window is closed.
int BotWindowRun();

// Called on the window thread when the window is closing (stop the worker threads here).
void BotWindowSetCloseHandler(void (*pfnClose)());
// Called on the window thread for Options -> Reload configuration.
void BotWindowSetReloadHandler(void (*pfnReload)());
// Called on the window thread for Options -> Reconnect to Discord.
void BotWindowSetReconnectHandler(void (*pfnReconnect)());

// One line for the log view (the newest 90 lines are kept). ANSI text.
void BotWindowAddLine(COLORREF Color, const std::string& strText);

// Values of the status bar and the state band.
void BotWindowSetStatus(const std::string& strDiscord, int iOnline, const std::string& strDatabase, int iLinked, bool bActive);
