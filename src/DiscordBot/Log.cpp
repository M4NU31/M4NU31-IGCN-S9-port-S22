// Log.cpp: log view of the window and daily log file, same format as the ChatServer: [HH:MM:SS] text.
#include "Log.h"
#include "BotWindow.h"
#include "Util.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <vector>

const COLORREF LOG_WHITE = RGB(0xF5, 0xF5, 0xF5);	// WhiteSmoke, default line color of the DataServer log view
const COLORREF LOG_GREEN = RGB(0x90, 0xEE, 0x90);
const COLORREF LOG_ORANGE = RGB(0xFF, 0xA5, 0x00);
const COLORREF LOG_RED = RGB(0xFF, 0x45, 0x45);
const COLORREF LOG_BLUE = RGB(0x7E, 0xC8, 0xFF);
const COLORREF LOG_YELLOW = RGB(0xFF, 0xFF, 0x66);

static bool g_bLogToFile = false;
static std::string g_strLogFolder;
static std::mutex g_LogMutex;
static std::vector<std::string> g_Secrets;

void LogInit(bool bToFile)
{
	g_bLogToFile = bToFile;

	if (bToFile)
	{
		g_strLogFolder = ExeFolder() + "LOG";
		CreateDirectoryA(g_strLogFolder.c_str(), NULL);
	}
}

void LogMaskSecret(const std::string& strSecret)
{
	if (strSecret.size() < 3)
	{
		return;
	}

	std::lock_guard<std::mutex> lock(g_LogMutex);

	for (size_t i = 0; i < g_Secrets.size(); i++)
	{
		if (g_Secrets[i] == strSecret)
		{
			return;
		}
	}

	g_Secrets.push_back(strSecret);
}

static void Write(COLORREF Color, const char* szText)
{
	SYSTEMTIME st;
	GetLocalTime(&st);

	std::lock_guard<std::mutex> lock(g_LogMutex);

	std::string strSafe(szText);

	for (size_t i = 0; i < g_Secrets.size(); i++)
	{
		strSafe = ReplaceAll(strSafe, g_Secrets[i], "********");
	}

	std::string strLine = Fmt("[%02d:%02d:%02d] ", st.wHour, st.wMinute, st.wSecond) + strSafe;
	BotWindowAddLine(Color, Utf8ToAnsi(strLine));

	if (g_bLogToFile)
	{
		std::string strPath = g_strLogFolder + Fmt("\\DiscordBot_%04d-%02d-%02d.log", st.wYear, st.wMonth, st.wDay);
		AppendToFile(strPath, strLine + "\r\n");
	}
}

static void VWrite(COLORREF Color, const char* szFormat, va_list args)
{
	char szText[4096];
	_vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szFormat, args);
	Write(Color, szText);
}

void Log(const char* szFormat, ...)
{
	va_list args;
	va_start(args, szFormat);
	VWrite(LOG_WHITE, szFormat, args);
	va_end(args);
}

void LogC(COLORREF Color, const char* szFormat, ...)
{
	va_list args;
	va_start(args, szFormat);
	VWrite(Color, szFormat, args);
	va_end(args);
}
