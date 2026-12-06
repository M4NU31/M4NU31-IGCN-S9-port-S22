//////////////////////////////////////////////////////////////////////
// DllConsole.h
// S22 console window of the DLL, dump IGC.dll 22.1.1.0 T4: RTTI Console (vftable 10E841DC, 0x28 bytes) and CDllConsole
// (vftable 10E85EF0), object 10F95F20.
//
// Setup starts with CDllConsole::Init("Main") (10D71BD0 -> 10D2EE60): a Console with AllocConsole, a screen buffer of
// 100 x 500 (window 0, 0, 100, 500), a Ctrl handler that takes every event, the title, the buffer made active and the
// UTF-8 output code page. The dumped object has it created (console handle 0x380). Nothing outside the VM reads
// [Lua] DisableDebugConsole.
// Log (10D2ECE0) writes "hh:mm:ss <text>" and a new line in white (FontWatch); SetTitle (10D2EEF0) puts "hh:mm:ss <text>"
// in the title of the console (the S22 windows write the mouse there on each mouse event).
#ifndef DLLCONSOLE_H
#define DLLCONSOLE_H

#define DLLCONSOLE_TITLE			"Main"		// dump 10E8B04C
#define DLLCONSOLE_WIDTH			100			// dump 10D2EE7D: buffer columns and window right
#define DLLCONSOLE_HEIGHT			500			// dump 10D2EE78: buffer rows and window bottom
#define DLLCONSOLE_TIME_FORMAT		"%.8s "		// dump 10E85EB4 / 10E85EE4: hh:mm:ss of asctime + 11
#define DLLCONSOLE_TEXT_SIZE		0x400		// dump 10D2ED05: buffer of the text
#define DLLCONSOLE_COLOR_TEXT		15			// dump 10D2EDAB: white
#define DLLCONSOLE_COLOR_BACK		0			// dump 10D2EDA9: black
#define DLLCONSOLE_MOUSE_TEXT		"[MouseX: %d MouseY: %d]"	// dump 10E8DA6C / 10E8DD70 / 10E8E0DC / 10E8E738 (the same text)

class Console
{
public:
	Console(const char* lpszTitle, short sLeft, short sTop, short sWidth, short sHeight);	// dump 10D1CDC0
	virtual ~Console();					// dump 10D1CE90 (scalar deleting 10D1CEB0)

	static bool Alloc();				// dump 10D1CED0
	static bool Free();					// dump 10D1CF10
	static BOOL WINAPI CtrlHandler(DWORD dwCtrlType);	// dump 10D1CEE0: takes every event

	void GetInfo(CONSOLE_SCREEN_BUFFER_INFO* lpInfo);	// dump 10D1CF20
	bool SetTitle(const char* lpszTitle);				// dump 10D1CF70
	bool Refresh();										// dump 10D1CEF0: active buffer again and input flushed
	void SetColor(int iText, int iBack);				// dump 10D1CF50

	bool m_bEnabled;						// +0x04 set by the constructor, Log writes only with it
	CONSOLE_SCREEN_BUFFER_INFO m_Info;		// +0x06 buffer info after the constructor
	BYTE m_btUnused1C;						// +0x1C cleared by the constructor, no other access found

	static HANDLE m_hOutput;				// 10EFB6EC screen buffer of the console
};

class CDllConsole
{
public:
	CDllConsole();			// dump 10D2ECA0
	virtual ~CDllConsole();	// dump 10D2ECB0 (-> 10D2EE40, scalar deleting 10D2ECC0)

	void Init(const char* lpszTitle);				// dump 10D2EE60
	void Log(const char* lpszFormat, ...);			// dump 10D2ECE0
	bool SetTitle(const char* lpszFormat, ...);		// dump 10D2EEF0

private:
	static void FormatLine(char* lpszLine, int iSize, const char* lpszFormat, va_list lpArgs);	// part of 10D2ECE0 / 10D2EEF0

public:
	Console* m_lpConsole;	// +0x04
};

extern CDllConsole gDllConsole;	// dump 10F95F20
#endif
