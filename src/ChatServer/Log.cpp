#include "Log.h"

#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <string>

static bool g_bLogToFile = false;
static std::string g_strLogFolder;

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

static void Write(const char* szText)
{
	SYSTEMTIME st;
	GetLocalTime(&st);

	char szLine[2200];
	_snprintf_s(szLine, sizeof(szLine), _TRUNCATE, "[%02d:%02d:%02d] %s\n", st.wHour, st.wMinute, st.wSecond, szText);
	fputs(szLine, stdout);
	fflush(stdout);

	if (g_bLogToFile)
	{
		char szPath[MAX_PATH];
		_snprintf_s(szPath, sizeof(szPath), _TRUNCATE, "%s\\ChatServer_%04d-%02d-%02d.log", g_strLogFolder.c_str(), st.wYear, st.wMonth, st.wDay);

		FILE* fp = NULL;
		if (fopen_s(&fp, szPath, "a") == 0 && fp != NULL)
		{
			fputs(szLine, fp);
			fclose(fp);
		}
	}
}

void Log(const char* szFormat, ...)
{
	char szText[2048];
	va_list args;
	va_start(args, szFormat);
	_vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szFormat, args);
	va_end(args);
	Write(szText);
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

	Write(strText.c_str());
}
