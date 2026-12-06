//////////////////////////////////////////////////////////////////////
// ServerInfo.cpp
#include "stdafx.h"
#include <memory>
#include "ServerInfo.h"
#include "WindowProc.h"
#include "..\Library\Pugixml\src\pugixml.hpp"

CServerInfoBMD g_ServerInfo;

// dump .data 10EDF86C: XOR key of the XML .bmd files (index = file offset & 0x1F)
static const BYTE g_btBMDKey[SERVERINFO_XOR_KEY_SIZE] =
{
	0x3E, 0xE2, 0x99, 0x90, 0xB7, 0x2D, 0xD7, 0xB5, 0xE8, 0x85, 0xE0, 0x07, 0x91, 0x93, 0x4E, 0x02,
	0x37, 0x9D, 0xB3, 0x39, 0x8F, 0x4A, 0xE1, 0x09, 0x2D, 0x32, 0xA1, 0xB8, 0xCB, 0x9F, 0x12, 0xE1,
};

// dump 10D2E4DE..10D2E4F5 (same loop in every native XML .bmd loader)
bool ServerInfoDecodeBMD(std::vector<BYTE>& vtData)
{
	for (size_t i = 0; i < vtData.size(); i++)
	{
		vtData[i] ^= g_btBMDKey[i & 0x1F];
	}

	return true;
}

CServerInfoBMD::CServerInfoBMD()
{
	memset(this->m_szIP, 0, sizeof(this->m_szIP));
	this->m_wPort = 0;
	memset(this->m_szVersion, 0, sizeof(this->m_szVersion));
	memset(this->m_szSerial, 0, sizeof(this->m_szSerial));
	memset(this->m_szLangMPRPassword, 0, sizeof(this->m_szLangMPRPassword));
	this->m_bLauncherEnabled = false;
	this->m_bRunnerEnabled = false;
	this->m_bDashboardRun = false;
	this->m_dwReconnectMaxTime = 0;
	memset(this->m_szGameWindowName, 0, sizeof(this->m_szGameWindowName));
	memset(this->m_szGameWindowSuffix, 0, sizeof(this->m_szGameWindowSuffix));
	this->m_bCustomWindowSuffix = false;
	memset(this->m_szCustomWindowSuffix, 0, sizeof(this->m_szCustomWindowSuffix));
	this->m_bDiscordEnabled = false;
	this->m_bDiscordShowMap = true;
	memset(this->m_szGameWindowTitle, 0, sizeof(this->m_szGameWindowTitle));
	memset(this->m_szScreenShotFormat, 0, sizeof(this->m_szScreenShotFormat));
	memset(this->m_szMainFileName, 0, sizeof(this->m_szMainFileName));
	this->m_bBlockVirtualMachine = false;
	this->m_bExitWindowEnable = false;
	this->m_bPerformanceMode = false;
	this->m_bDashboardIsNative = false;
}

CServerInfoBMD::~CServerInfoBMD()
{
}

// dump 10D80040 (virtualized, recovered by emulation: _port\tools\emu\t_langext.py with the code page of CConfig +0x08 set
// to each code page of 10D76E30 and others; the language ID does not change it): the suffix of the window title in the
// language of the code page (wcscpy_s 10E54260, 34 characters), then the title "<GameWindowName> <suffix>" (10D803A0)
void CServerInfoBMD::SetWindowTitle(int iCodePage)
{
	const wchar_t* lpszSuffix;

	switch (iCodePage)
	{
		case 874:	lpszSuffix = L"- \u0e43\u0e2b\u0e49\u0e1a\u0e23\u0e34\u0e01\u0e32\u0e23\u0e42\u0e14\u0e22 IGCN"; break;
		case 932:	lpszSuffix = L"- IGCN\u306b\u3088\u308b\u63d0\u4f9b"; break;
		case 936:	lpszSuffix = L"- \u7531IGCN\u63d0\u4f9b"; break;
		case 949:	lpszSuffix = L"- IGCN \uc81c\uacf5"; break;
		case 950:	lpszSuffix = L"- \u7531IGCN\u63d0\u4f9b"; break;
		case 1251:	lpszSuffix = L"- \u0420\u0430\u0431\u043e\u0442\u0430\u0435\u0442 \u043d\u0430 IGCN"; break;
		case 1253:	lpszSuffix = L"- \u039c\u03b5 \u03c4\u03b7\u03bd \u03c5\u03c0\u03bf\u03c3\u03c4\u03ae\u03c1\u03b9\u03be\u03b7 \u03c4\u03bf\u03c5 IGCN"; break;
		case 1254:	lpszSuffix = L"- IGCN destekli"; break;
		case 1255:	lpszSuffix = L"- \u05de\u05d5\u05e4\u05e2\u05dc \u05e2\u05dc \u05d9\u05d3\u05d9 IGCN"; break;
		case 1256:	lpszSuffix = L"- \u0645\u062f\u0639\u0648\u0645 \u0645\u0646 IGCN"; break;
		case 1258:	lpszSuffix = L"- Cung c\u1ea5p b\u1edfi IGCN"; break;
		default:	lpszSuffix = L"- Powered by IGCN"; break;	// 1250, 1252, 1257, UTF-8 and the others
	}

	// optional <Main GameWindowSuffix>: its text instead of the localized one; empty gives the window name alone
	if (this->m_bCustomWindowSuffix != false)
	{
		lpszSuffix = this->m_szCustomWindowSuffix;
	}

	wcscpy_s(this->m_szGameWindowSuffix, 34, lpszSuffix);

	if (this->m_szGameWindowSuffix[0] == 0)
	{
		wcscpy_s(this->m_szGameWindowTitle, SERVERINFO_MAX_WINDOW_TITLE, this->m_szGameWindowName);
	}
	else
	{
		swprintf_s(this->m_szGameWindowTitle, SERVERINFO_MAX_WINDOW_TITLE, SERVERINFO_WINDOW_FORMAT, this->m_szGameWindowName, this->m_szGameWindowSuffix);
	}
}

// dump 10D7F610 (virtualized). The file handling follows the native .bmd loaders (CustomRank 10D2E430): message box
// "<file> file not found" / "<file> file corrupted" (dump strings 10E8B540 / 10E8B568) and exit.
void CServerInfoBMD::Load(const char* lpszFile)
{
	FILE* hFile = fopen(lpszFile, "rb");

	if (hFile == NULL)
	{
		MessageBoxA(NULL, "ServerInfo.bmd file not found", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	// Close the ordinary file if the existing vector allocation unwinds.
	std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(hFile, &fclose);

	fseek(hFile, 0, SEEK_END);
	long lSize = ftell(hFile);
	fseek(hFile, 0, SEEK_SET);

	std::vector<BYTE> vtData((lSize > 0) ? lSize : 0);

	if (lSize > 0)
	{
		fread(&vtData[0], 1, lSize, hFile);
	}

	FileOwner.reset();

	ServerInfoDecodeBMD(vtData);

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(vtData.empty() ? "" : (const char*)&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (res.status != pugi::status_ok)
	{
		MessageBoxA(NULL, "ServerInfo.bmd file corrupted", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	pugi::xml_node ServerInfo = file.child("ServerInfo");

	pugi::xml_node Connection = ServerInfo.child("Connection");

	strncpy(this->m_szIP, Connection.attribute("IP").as_string(), sizeof(this->m_szIP) - 1);
	this->m_wPort = (WORD)Connection.attribute("Port").as_int();

	// "1.00.00" -> "10000" (the dump object keeps the 5 digits, 10D6CDB0 writes them +1..+5 into the main)
	const char* lpszVersion = Connection.attribute("Version").as_string();
	int iVersion = 0;

	for (int i = 0; lpszVersion[i] != 0 && iVersion < (SERVERINFO_MAX_VERSION - 1); i++)
	{
		if (lpszVersion[i] != '.')
		{
			this->m_szVersion[iVersion++] = lpszVersion[i];
		}
	}

	strncpy(this->m_szSerial, Connection.attribute("Serial").as_string(), sizeof(this->m_szSerial) - 1);

	pugi::xml_node Main = ServerInfo.child("Main");

	MultiByteToWideChar(CP_UTF8, 0, Main.attribute("GameWindowName").as_string(), -1, this->m_szGameWindowName, SERVERINFO_MAX_WINDOW_NAME - 1);	// Editor name-filter parity (alphanumerical, space and "_-|") is unproven in the client; do not add an inferred filter

	// optional, not in the IGC file: GameWindowSuffix="" shows the window name alone
	if (Main.attribute("GameWindowSuffix") != NULL)
	{
		this->m_bCustomWindowSuffix = true;
		MultiByteToWideChar(CP_UTF8, 0, Main.attribute("GameWindowSuffix").as_string(), -1, this->m_szCustomWindowSuffix, 34);
	}

	this->m_bBlockVirtualMachine = Main.attribute("BlockVirtualMachine").as_int() != 0;
	this->m_bExitWindowEnable = Main.attribute("ExitWindowEnable").as_int() != 0;

	gWindowProc.SetExitConfirm(this->m_bExitWindowEnable);	// dump 10D80200 (CWindowProc +0x14), called by the VM loader here (t_launcher.py)
	this->m_bPerformanceMode = Main.attribute("PerformanceMode").as_int() != 0;
	strncpy(this->m_szLangMPRPassword, Main.attribute("LangMPRPassword").as_string(), sizeof(this->m_szLangMPRPassword) - 1);

	this->m_strScreenShotPath = ServerInfo.child("ScreenShot").attribute("Path").as_string();

	// +0x298: ".\<Path>\" (10E8B65C) + the screenshot file name (10E8B664), the strings that follow ScreenShot / Path in
	// the loader; the dumped object holds ".\ScreensShots\Screen(%02d_%02d-%02d_%02d)-%04d.jpg" with Path="ScreensShots"
	_snprintf_s(this->m_szScreenShotFormat, sizeof(this->m_szScreenShotFormat), _TRUNCATE, SERVERINFO_SCREENSHOT_PATH, this->m_strScreenShotPath.c_str());
	strncat_s(this->m_szScreenShotFormat, sizeof(this->m_szScreenShotFormat), SERVERINFO_SCREENSHOT_NAME, _TRUNCATE);

	pugi::xml_node Launcher = ServerInfo.child("Launcher");

	this->m_bLauncherEnabled = Launcher.attribute("Enabled").as_int() != 0;
	this->m_strLauncherExeName = Launcher.attribute("ExeName").as_string();

	pugi::xml_node Runner = ServerInfo.child("Runner");

	this->m_bRunnerEnabled = Runner.attribute("Enabled").as_int() != 0;
	this->m_strRunnerExeName = Runner.attribute("ExeName").as_string();

	// t_launcher.py run 4: with both enabled the loader shows this message (10E8B6C8 / 10E8B6C0, MB_ICONERROR) and ends the
	// process with 0 through the import the protector resolved (769DB6E0 in the dumped process), loading nothing more
	if (this->m_bLauncherEnabled != false && this->m_bRunnerEnabled != false)
	{
		MessageBoxA(NULL, "Launcher Premium and Runner cannot be enabled at the same time", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	pugi::xml_node Dashboard = ServerInfo.child("Dashboard");

	this->m_bDashboardRun = Dashboard.attribute("Run").as_int() != 0;
	this->m_strDashboardExeName = Dashboard.attribute("ExeName").as_string();
	this->m_strDashboardPath = Dashboard.attribute("Path").as_string();
	this->m_bDashboardIsNative = Dashboard.attribute("IsNative").as_int() != 0;
	this->m_strDashboardMemoryShareName = Dashboard.attribute("MemoryShareName").as_string();

	// +0x39C: BattleCore LauncherExeName ("main.exe" in the suite file and in the dumped object; t_launcher.py with another
	// name gives that name)
	strncpy(this->m_szMainFileName, ServerInfo.child("BattleCore").attribute("LauncherExeName").as_string(), sizeof(this->m_szMainFileName) - 1);

	this->m_dwReconnectMaxTime = ServerInfo.child("Reconnect").attribute("MaxTime").as_uint() * 1000;

	// optional, not in the IGC file: Discord Rich Presence. Without the node, Enabled="0" or an empty AppID it stays off
	pugi::xml_node Discord = ServerInfo.child("Discord");

	this->m_strDiscordAppID = Discord.attribute("AppID").as_string();
	this->m_bDiscordEnabled = Discord.attribute("Enabled").as_int() != 0 && this->m_strDiscordAppID.empty() == false;
	this->m_strDiscordLargeImage = Discord.attribute("LargeImage").as_string();
	this->m_strDiscordLargeText = Discord.attribute("LargeText").as_string();
	this->m_strDiscordMenuText = Discord.attribute("MenuText").as_string("In the menus");
	this->m_bDiscordShowMap = Discord.attribute("ShowMap").as_int(1) != 0;
}

// +0x04: the main receives this buffer as is (10D6CDB0 writes its address into 0x205E664); the host name resolution of the
// dump (10DBA730) is only used by the reconnect system for the GS address of F4:03
char* CServerInfoBMD::GetIp()
{
	return this->m_szIP;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
