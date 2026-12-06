//////////////////////////////////////////////////////////////////////
// TLog.h
// S22: CAsyncLog of the dump (object g_Log 1400BBFA0, RTTI .?AVCAsyncLog@@, 0x620 bytes, 140004FB0..1400062BB).
// Same design as the ConnectServer S22: the lines go to the log view of the window (base::CLogView) and,
// through the base::Logger thread, to three files (one per log type):
//   LOG_MAIN  .\LOG\dd.mm.yyyy_DataServer.log
//   LOG_SQL   .\SQL_LOG\dd.mm.yyyy_SQL_DataServer.log
//   LOG_GENS  .\GENS_RANKING_LOG\dd.mm.yyyy_GensRanking_DataServer.log
// (_start-N if the file exists at start, _part-N from 256 MB, new file every day).
#ifndef LOGPROC_H
#define LOGPROC_H

#include "TColor.h"
#include "Base.h"

enum eLOG_TYPE
{
	LOG_MAIN = 0,
	LOG_SQL = 1,
	LOG_GENS = 2,
	LOG_FILE_COUNT = 3,
};

#define LOG_MAX_FILE_SIZE	0x10000000

class CAsyncLog
{
public:
	CAsyncLog();
	virtual ~CAsyncLog();

	void LogInit();									// 140005040 (+ 140005080 directories, 1400050F0 files)
	bool LogDateChange();							// 140005510 (timer 0x102)
	void LogTextPaint(HWND hWnd);					// 140006560 (timer 0x101)

	void Add(int iLogType, char * szLog, ...);					// 140005D20: view (WhiteSmoke) + file
	void AddC(int iLogType, COLORREF Color, char * szLog, ...);	// 140005E90: view + file
	void AddFile(int iLogType, char * szLog, ...);				// 140006020: file only
	void AddView(COLORREF Color, char * szLog, ...);			// 140006180: view only
	void MsgBox(char * szLog, ...);								// 1400062C0: MessageBox "error"

private:
	void ViewAdd(COLORREF Color, const char * szText);	// 1400063A0
	void FileAdd(int iLogType, const char * szText);	// 140006470
	void OpenFiles();									// 1400050F0
	void CheckFileSize(int iLogType);					// 140005810
	void MakeFileName(char * szOut, size_t iSize, int iLogType, const char * szSuffix, int n);
	bool FileExists(const char * szDirectory, const char * szFileName);	// 140005B10
	LONGLONG GetFileSize(const char * szDirectory, const char * szFileName);	// 140005C50

	bool m_bWriteLog;									// +0x008
	char m_szDirectory[LOG_FILE_COUNT][256];			// +0x009 ".\LOG" ".\SQL_LOG" ".\GENS_RANKING_LOG"
	char m_szFileName[LOG_FILE_COUNT][256];				// +0x309
	int m_iYear;										// +0x60C
	int m_iMonth;										// +0x610
	int m_iDay;											// +0x614
	int m_iMaxFileSize;									// +0x618
};

extern CAsyncLog g_Log;

#endif
