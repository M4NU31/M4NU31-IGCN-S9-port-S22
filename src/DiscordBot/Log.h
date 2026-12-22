// Log.h: log view of the window and daily log file (LOG\DiscordBot_YYYY-MM-DD.log next to the exe), same as the ChatServer.
#pragma once

#include <windows.h>

#include <string>

void LogInit(bool bToFile);
// Text is UTF-8. Secrets registered with LogMaskSecret are replaced by ******** before anything is shown or written.
void Log(const char* szFormat, ...);
void LogC(COLORREF Color, const char* szFormat, ...);
void LogMaskSecret(const std::string& strSecret);

extern const COLORREF LOG_WHITE;
extern const COLORREF LOG_GREEN;
extern const COLORREF LOG_ORANGE;
extern const COLORREF LOG_RED;
extern const COLORREF LOG_BLUE;
extern const COLORREF LOG_YELLOW;
