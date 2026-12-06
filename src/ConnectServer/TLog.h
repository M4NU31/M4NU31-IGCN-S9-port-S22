//////////////////////////////////////////////////////////////////////
// TLog.h
// S22: CAsyncLog of the dump (object g_Log 140332C40, RTTI .?AVCAsyncLog@@, 0x220 bytes, 14007DBC0..14007EB9E).
// The lines go to the log view of the window (base::CLogView) and, through the base::Logger thread, to
// .\Log\dd.mm.yyyy_ConnectServer.log (_start-N if it exists at start, _part-N from 256 MB, new file every day).
#ifndef LOGPROC_H
#define LOGPROC_H

#include "TColor.h"
#include "Base.h"

#define LOG_FILE_COUNT		1
#define LOG_MAX_FILE_SIZE	0x10000000

class CAsyncLog
{
public:
	CAsyncLog();
	virtual ~CAsyncLog();

	void LogInit();								// 14007DC30
	bool LogDateChange();						// 14007DFF0 (timer 0x102)
	void LogTextPaint(HWND hWnd);				// 14007EB80 (timer 0x101)

	void Add(char * szLog, ...);				// 14007E620: WhiteSmoke
	void AddC(TColor::T tColor, char * szLog, ...);	// 14007E790
	void MsgBox(char * szLog, ...);				// 14007E920: MessageBox "error"

private:
	void Output(int iIndex, COLORREF Color, const char * szText);
	void OpenFiles();							// 14007DCA0
	void CheckFileSize(int iIndex);				// 14007E230
	bool FileExists(const char * szDirectory, const char * szFileName);	// 14007E4A0
	LONGLONG GetFileSize(const char * szDirectory, const char * szFileName);	// 14007E550

	bool m_bWriteLog;									// +0x008
	char m_szDirectory[LOG_FILE_COUNT][256];			// +0x009 ".\Log"
	char m_szFileName[LOG_FILE_COUNT][256];				// +0x109
	int m_iYear;										// +0x20C
	int m_iMonth;										// +0x210
	int m_iDay;											// +0x214
	int m_iMaxFileSize;									// +0x218
};

extern CAsyncLog g_Log;

#endif
