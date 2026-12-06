//////////////////////////////////////////////////////////////////////
// TLog.cpp
// S22: CAsyncLog of the dump (see TLog.h)
#include "stdafx.h"
#include "TLog.h"

#define LOG_NAME "ConnectServer"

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

// 14007DC30 / 14007DC70: file log on, ".\Log", 256 MB per file; starts the writer thread
void CAsyncLog::LogInit()
{
	this->m_bWriteLog = true;
	this->m_iMaxFileSize = LOG_MAX_FILE_SIZE;

	for ( int i = 0; i < LOG_FILE_COUNT; i++ )
	{
		strncpy_s(this->m_szDirectory[i], ".\\Log", _TRUNCATE);
	}

	base::Logger::Instance().Start();

	if ( this->m_bWriteLog == true )
	{
		this->OpenFiles();
	}
}

bool CAsyncLog::FileExists(const char * szDirectory, const char * szFileName)
{
	char szPath[MAX_PATH];
	sprintf_s(szPath, "%s\\%s", szDirectory, szFileName);

	return GetFileAttributes(szPath) != INVALID_FILE_ATTRIBUTES;
}

LONGLONG CAsyncLog::GetFileSize(const char * szDirectory, const char * szFileName)
{
	char szPath[MAX_PATH];
	sprintf_s(szPath, "%s\\%s", szDirectory, szFileName);

	WIN32_FILE_ATTRIBUTE_DATA data;

	if ( GetFileAttributesEx(szPath, GetFileExInfoStandard, &data) == FALSE )
	{
		return 0;
	}

	return ((LONGLONG)data.nFileSizeHigh << 32) | data.nFileSizeLow;
}

// 14007DCA0: dd.mm.yyyy_ConnectServer.log, if it already exists dd.mm.yyyy_ConnectServer_start-N.log (N from 2)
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
		sprintf_s(szFileName, "%02d.%02d.%04d_%s.log", this->m_iDay, this->m_iMonth, this->m_iYear, LOG_NAME);

		for ( int n = 2; this->FileExists(this->m_szDirectory[i], szFileName) == true; n++ )
		{
			sprintf_s(szFileName, "%02d.%02d.%04d_%s_start-%d.log", this->m_iDay, this->m_iMonth, this->m_iYear, LOG_NAME, n);
		}

		if ( base::Logger::Instance().Open(i, this->m_szDirectory[i], szFileName) == false )
		{
			this->Add("[%s] Log file create error", LOG_NAME);
		}

		strcpy_s(this->m_szFileName[i], szFileName);
	}
}

// 14007DFF0 (timer 0x102, every 300 ms): new file when the date moves forward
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
		sprintf_s(szFileName, "%02d.%02d.%04d_%s.log", this->m_iDay, this->m_iMonth, this->m_iYear, LOG_NAME);

		if ( base::Logger::Instance().Switch(i, szFileName) == false )
		{
			this->Add("[%s] Log file create error", LOG_NAME);
		}

		strcpy_s(this->m_szFileName[i], szFileName);
	}

	return true;
}

// 14007E230: from m_iMaxFileSize the log goes on in dd.mm.yyyy_ConnectServer_part-N.log (N from 1)
void CAsyncLog::CheckFileSize(int iIndex)
{
	if ( this->GetFileSize(this->m_szDirectory[iIndex], this->m_szFileName[iIndex]) < this->m_iMaxFileSize )
	{
		return;
	}

	char szFileName[256];

	for ( int n = 1; ; n++ )
	{
		sprintf_s(szFileName, "%02d.%02d.%04d_%s_part-%d.log", this->m_iDay, this->m_iMonth, this->m_iYear, LOG_NAME, n);

		if ( this->FileExists(this->m_szDirectory[iIndex], szFileName) == false )
		{
			break;
		}
	}

	if ( base::Logger::Instance().Switch(iIndex, szFileName) == false )
	{
		this->Add("[%s] Log file switch error", LOG_NAME);
	}

	strcpy_s(this->m_szFileName[iIndex], szFileName);
}

// 14007EA00 + 14007EA90
void CAsyncLog::Output(int iIndex, COLORREF Color, const char * szText)
{
	base::CLogView::Instance().Add(Color, szText);

	if ( this->m_bWriteLog == true )
	{
		base::Logger::Instance().Write(iIndex, szText);
		this->CheckFileSize(iIndex);
	}
}

void CAsyncLog::Add(char * szLog, ...)
{
	char szText[4096];
	char szLine[4096];
	time_t ltime;
	tm today;
	char szTime[32];

	time(&ltime);
	localtime_s(&today, &ltime);
	asctime_s(szTime, &today);
	sprintf_s(szLine, "[%.8s] ", szTime + 11);

	va_list pArguments;
	va_start(pArguments, szLog);
	int iResult = _vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szLog, pArguments);
	va_end(pArguments);

	if ( iResult < 0 && szText[0] == 0 )
	{
		this->AddC(TColor::Red, "[FATAL ERROR] vsprintf wrong syntax or argument count");
	}

	strcat_s(szLine, szText);
	this->Output(0, TColor::WhiteSmoke, szLine);
}

void CAsyncLog::AddC(TColor::T tColor, char * szLog, ...)
{
	char szText[4096];
	char szLine[4096];
	time_t ltime;
	tm today;
	char szTime[32];

	time(&ltime);
	localtime_s(&today, &ltime);
	asctime_s(szTime, &today);
	sprintf_s(szLine, "[%.8s] ", szTime + 11);

	va_list pArguments;
	va_start(pArguments, szLog);
	int iResult = _vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szLog, pArguments);
	va_end(pArguments);

	if ( iResult < 0 && szText[0] == 0 )
	{
		this->AddC(TColor::Red, "[FATAL ERROR] vsprintf wrong syntax or argument count");
	}

	strcat_s(szLine, szText);
	this->Output(0, tColor, szLine);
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
		this->AddC(TColor::Red, "[FATAL ERROR] vsprintf wrong syntax or argument count");
	}

	MessageBox(NULL, szText, "error", MB_OK);
}

void CAsyncLog::LogTextPaint(HWND hWnd)
{
	base::CLogView::Instance().Paint(hWnd);
}
