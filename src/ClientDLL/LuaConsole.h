#ifndef LUACONSOLE_H
#define LUACONSOLE_H

#include <string>
#include <vector>

// Original free console owner10F98B50, sub_10D2FDA0/30680/307C0/309C0.
// No RTTI/S5 name was recovered: this SDK class groups that separate Lua
// console, not CDllConsole's process console. Colors are Win32 COLORREF.
enum eLuaConsoleLimit
{
	LUA_CONSOLE_PENDING_LINES = 200,
	LUA_CONSOLE_VISIBLE_LINES = 1000,
	LUA_CONSOLE_TEXT_BYTES = 1024,
	LUA_CONSOLE_COLOR_TEXT = 0xD2D2D2,
	LUA_CONSOLE_COLOR_ERROR = 0x6464EB,
	LUA_CONSOLE_COLOR_SUCCESS = 0x96C896,
	LUA_CONSOLE_APPEND_MESSAGE = WM_APP + 1,
};

// Native28-byte queued entry: color plus owned timestamped narrow text.
struct LUA_CONSOLE_LINE
{
	COLORREF Color;
	std::string Text;
};

class CLuaConsole
{
public:
	CLuaConsole();
	~CLuaConsole();
	void Start();
	void Shutdown();
	void Add(COLORREF Color, const char* lpszFormat, ...);

private:
	void Write(COLORREF Color, const char* lpszText);
	void AppendLine(COLORREF Color, const char* lpszText);
	void CopySelection();
	static DWORD WINAPI ThreadProc(LPVOID lpParameter);
	static LRESULT CALLBACK WindowProc(HWND hWnd, UINT uMessage, WPARAM wParam, LPARAM lParam);

	CRITICAL_SECTION m_Lock;
	std::vector<LUA_CONSOLE_LINE> m_Pending;
	HANDLE m_hThread;
	HANDLE m_hReady;
	DWORD m_dwThread;
	HWND m_hWindow;
	HWND m_hList;
	HFONT m_hFont;
};

extern CLuaConsole gLuaConsole;

#endif
