#include "Log.h"
#include "ChatWindow.h"

#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <string>

static bool g_bLogToFile = false;
static std::string g_strLogFolder;

// WhiteSmoke, the default line color of the DataServer log view
static const COLORREF DEFAULT_COLOR = RGB(0xF5, 0xF5, 0xF5);

void LogInit(bool bToFile)
{
	g_bLogToFile = bToFile;

	if (bToFile)
	{
		char szExe[MAX_PATH] = {};
		GetModuleFileNameA(NULL, szExe, MAX_PATH);
		std::string strFolder(szExe);
		strFolder = strFolder.substr(0, strFolder.find_last_of("\\/") + 1) + "LOG";
		CreateDirectoryA(strFolder.c_str(), NULL);
		g_strLogFolder = strFolder;
	}
}

static void Write(COLORREF Color, const char* szText)
{
	SYSTEMTIME st;
	GetLocalTime(&st);

	char szLine[2200];
	_snprintf_s(szLine, sizeof(szLine), _TRUNCATE, "[%02d:%02d:%02d] %s", st.wHour, st.wMinute, st.wSecond, szText);
	ChatWindowAddLine(Color, szLine);

	if (g_bLogToFile)
	{
		char szPath[MAX_PATH];
		_snprintf_s(szPath, sizeof(szPath), _TRUNCATE, "%s\\ChatServer_%04d-%02d-%02d.log", g_strLogFolder.c_str(), st.wYear, st.wMonth, st.wDay);

		FILE* fp = NULL;
		if (fopen_s(&fp, szPath, "a") == 0 && fp != NULL)
		{
			fputs(szLine, fp);
			fputs("\n", fp);
			fclose(fp);
		}
	}
}

static void VWrite(COLORREF Color, const char* szFormat, va_list args)
{
	char szText[2048];
	_vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szFormat, args);
	Write(Color, szText);
}

void Log(const char* szFormat, ...)
{
	va_list args;
	va_start(args, szFormat);
	VWrite(DEFAULT_COLOR, szFormat, args);
	va_end(args);
}

void LogC(COLORREF Color, const char* szFormat, ...)
{
	va_list args;
	va_start(args, szFormat);
	VWrite(Color, szFormat, args);
	va_end(args);
}

void LogHex(const char* szLabel, const unsigned char* lpData, int iSize)
{
	std::string strText(szLabel);
	char szByte[4];

	for (int i = 0; i < iSize && i < 256; i++)
	{
		_snprintf_s(szByte, sizeof(szByte), _TRUNCATE, " %02X", lpData[i]);
		strText += szByte;
	}

	if (iSize > 256)
	{
		strText += " ...";
	}

	Write(DEFAULT_COLOR, strText.c_str());
}
