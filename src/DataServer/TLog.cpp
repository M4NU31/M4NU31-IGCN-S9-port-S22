//////////////////////////////////////////////////////////////////////
// TLog.cpp
// S22: CAsyncLog of the dump (see TLog.h)
#include "stdafx.h"
#include "TLog.h"
#include <fstream>
#include <filesystem>

#define LOG_NAME "DataServer"

static const char * g_szLogTypeName[LOG_FILE_COUNT] = { "Main", "SQL", "GensRanking" };	// 140090320

CAsyncLog g_Log;

CAsyncLog::CAsyncLog()
{
	this->m_bWriteLog = false;
	memset(this->m_szDirectory, 0, sizeof(this->m_szDirectory));
	memset(this->m_szFileName, 0, sizeof(this->m_szFileName));
	this->m_iYear = 0;
	this->m_iMonth = 0;
	this->m_iDay = 0;
	this->m_iMaxFileSize = 0;
}

CAsyncLog::~CAsyncLog()
{
}

// 140005040 / 140005080: file log on, 256 MB per file, one directory per log type; starts the writer thread
void CAsyncLog::LogInit()
{
	this->m_bWriteLog = true;
	this->m_iMaxFileSize = LOG_MAX_FILE_SIZE;

	strncpy_s(this->m_szDirectory[LOG_MAIN], ".\\LOG", _TRUNCATE);
	strncpy_s(this->m_szDirectory[LOG_SQL], ".\\SQL_LOG", _TRUNCATE);
	strncpy_s(this->m_szDirectory[LOG_GENS], ".\\GENS_RANKING_LOG", _TRUNCATE);

	base::Logger::Instance().Start();

	if ( this->m_bWriteLog == true )
	{
		this->OpenFiles();
	}
}

// 140005B10: std::filesystem::exists of "<directory>\\<file>"
bool CAsyncLog::FileExists(const char * szDirectory, const char * szFileName)
{
	char szPath[MAX_PATH];
	sprintf_s(szPath, "%s\\%s", szDirectory, szFileName);

	try
	{
		return std::filesystem::exists(std::filesystem::path(szPath));
	}
	catch ( const std::filesystem::filesystem_error & )
	{
		return false;
	}
}

// 140005C50: size with std::ifstream (opened at the end)
LONGLONG CAsyncLog::GetFileSize(const char * szDirectory, const char * szFileName)
{
	char szPath[MAX_PATH];
	sprintf_s(szPath, "%s\\%s", szDirectory, szFileName);

	std::ifstream file(szPath, std::ios::binary | std::ios::ate);

	if ( file.is_open() == false )
	{
		return 0;
	}

	return (LONGLONG)file.tellg();
}

// dd.mm.yyyy_DataServer[_start-N|_part-N].log for LOG_MAIN, dd.mm.yyyy_<type>_DataServer[...].log for the others
void CAsyncLog::MakeFileName(char * szOut, size_t iSize, int iLogType, const char * szSuffix, int n)
{
	if ( iLogType == LOG_MAIN )
	{
		if ( szSuffix == NULL )
			sprintf_s(szOut, iSize, "%02d.%02d.%04d_%s.log", this->m_iDay, this->m_iMonth, this->m_iYear, LOG_NAME);
		else
			sprintf_s(szOut, iSize, "%02d.%02d.%04d_%s_%s-%d.log", this->m_iDay, this->m_iMonth, this->m_iYear, LOG_NAME, szSuffix, n);
	}
	else
	{
		if ( szSuffix == NULL )
			sprintf_s(szOut, iSize, "%02d.%02d.%04d_%s_%s.log", this->m_iDay, this->m_iMonth, this->m_iYear, g_szLogTypeName[iLogType], LOG_NAME);
		else
			sprintf_s(szOut, iSize, "%02d.%02d.%04d_%s_%s_%s-%d.log", this->m_iDay, this->m_iMonth, this->m_iYear, g_szLogTypeName[iLogType], LOG_NAME, szSuffix, n);
	}
}

// 1400050F0: if the file of the day already exists, _start-N (N from 2)
void CAsyncLog::OpenFiles()
{
	time_t ltime;
	tm today;

	time(&ltime);
	localtime_s(&today, &ltime);

	this->m_iYear = today.tm_year + 1900;
	this->m_iMonth = today.tm_mon + 1;
	this->m_iDay = today.tm_mday;

	for ( int i = 0; i < LOG_FILE_COUNT; i++ )
	{
		CreateDirectory(this->m_szDirectory[i], NULL);

		char szFileName[256];
		this->MakeFileName(szFileName, sizeof(szFileName), i, NULL, 0);

		for ( int n = 2; this->FileExists(this->m_szDirectory[i], szFileName) == true; n++ )
		{
			this->MakeFileName(szFileName, sizeof(szFileName), i, "start", n);
		}

		if ( base::Logger::Instance().Open(i, this->m_szDirectory[i], szFileName) == false )
		{
			this->Add(i, "[%s] Log file create error", g_szLogTypeName[i]);
		}

		strcpy_s(this->m_szFileName[i], szFileName);
	}
}

// 140005510 (timer 0x102, every 300 ms): new files when the date moves forward
bool CAsyncLog::LogDateChange()
{
	time_t ltime;
	tm today;

	time(&ltime);
	localtime_s(&today, &ltime);

	int iYear = today.tm_year + 1900;
	int iMonth = today.tm_mon + 1;
	int iDay = today.tm_mday;

	if ( iYear <= this->m_iYear && iMonth <= this->m_iMonth && iDay <= this->m_iDay )
	{
		return false;
	}

	this->m_iYear = iYear;
	this->m_iMonth = iMonth;
	this->m_iDay = iDay;

	for ( int i = 0; i < LOG_FILE_COUNT; i++ )
	{
		char szFileName[256];
		this->MakeFileName(szFileName, sizeof(szFileName), i, NULL, 0);

		if ( base::Logger::Instance().Switch(i, szFileName) == false )
		{
			this->Add(i, "[%s] Log file create error", g_szLogTypeName[i]);
		}

		strcpy_s(this->m_szFileName[i], szFileName);
	}

	return true;
}

// 140005810: from m_iMaxFileSize the log goes on in ..._part-N.log (N from 1)
void CAsyncLog::CheckFileSize(int iLogType)
{
	if ( this->GetFileSize(this->m_szDirectory[iLogType], this->m_szFileName[iLogType]) < this->m_iMaxFileSize )
	{
		return;
	}

	char szFileName[256];

	for ( int n = 1; ; n++ )
	{
		this->MakeFileName(szFileName, sizeof(szFileName), iLogType, "part", n);

		if ( this->FileExists(this->m_szDirectory[iLogType], szFileName) == false )
		{
			break;
		}
	}

	if ( base::Logger::Instance().Switch(iLogType, szFileName) == false )
	{
		this->Add(iLogType, "[%s] Log file switch error", g_szLogTypeName[iLogType]);
	}

	strcpy_s(this->m_szFileName[iLogType], szFileName);
}

void CAsyncLog::ViewAdd(COLORREF Color, const char * szText)
{
	base::CLogView::Instance().Add(Color, szText);
}

void CAsyncLog::FileAdd(int iLogType, const char * szText)
{
	if ( iLogType < 0 || iLogType >= LOG_FILE_COUNT )
	{
		iLogType = LOG_MAIN;
	}

	base::Logger::Instance().Write(iLogType, szText);
	this->CheckFileSize(iLogType);
}

// "[hh:mm:ss] " + text; on a format error the error line goes to the log in red
#define LOG_FORMAT(szLine, szLog, iLogType) \
	char szText[4096]; \
	char szLine[8192]; \
	{ \
		time_t ltime; \
		tm today; \
		char szTime[32]; \
		time(&ltime); \
		localtime_s(&today, &ltime); \
		asctime_s(szTime, &today); \
		sprintf_s(szLine, "[%.8s] ", szTime + 11); \
		va_list pArguments; \
		va_start(pArguments, szLog); \
		int iResult = _vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szLog, pArguments); \
		va_end(pArguments); \
		if ( iResult < 0 && szText[0] == 0 ) \
		{ \
			this->AddC(iLogType, RGB(255, 0, 0), "[FATAL ERROR] vsprintf wrong syntax or argument count"); \
		} \
		strcat_s(szLine, szText); \
	}

void CAsyncLog::Add(int iLogType, char * szLog, ...)
{
	LOG_FORMAT(szLine, szLog, iLogType);

	this->ViewAdd(TColor::WhiteSmoke, szLine);

	if ( this->m_bWriteLog == true )
	{
		this->FileAdd(iLogType, szLine);
	}
}

void CAsyncLog::AddC(int iLogType, COLORREF Color, char * szLog, ...)
{
	LOG_FORMAT(szLine, szLog, iLogType);

	this->ViewAdd(Color, szLine);

	if ( this->m_bWriteLog == true )
	{
		this->FileAdd(iLogType, szLine);
	}
}

void CAsyncLog::AddFile(int iLogType, char * szLog, ...)
{
	if ( this->m_bWriteLog == false )
	{
		return;
	}

	LOG_FORMAT(szLine, szLog, iLogType);

	this->FileAdd(iLogType, szLine);
}

void CAsyncLog::AddView(COLORREF Color, char * szLog, ...)
{
	LOG_FORMAT(szLine, szLog, LOG_MAIN);

	this->ViewAdd(Color, szLine);
}

void CAsyncLog::MsgBox(char * szLog, ...)
{
	char szText[4096];

	va_list pArguments;
	va_start(pArguments, szLog);
	int iResult = _vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szLog, pArguments);
	va_end(pArguments);

	if ( iResult < 0 && szText[0] == 0 )
	{
		this->AddC(LOG_MAIN, RGB(255, 0, 0), "[FATAL ERROR] vsprintf wrong syntax or argument count");
	}

	MessageBox(NULL, szText, "error", MB_OK);
}

void CAsyncLog::LogTextPaint(HWND hWnd)
{
	base::CLogView::Instance().Paint(hWnd);
}
