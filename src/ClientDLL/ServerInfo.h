//////////////////////////////////////////////////////////////////////
// ServerInfo.h
// S22 Data\Local\ServerInfo.bmd, dump IGC.dll 22.1.1.0 T4: RTTI CServerInfoBMD (vftable 10E8B514), global object 10FDAF68.
//
// File format (decoded with the dump key, see ServerInfo.cpp): an XML document XOR'ed with a 32 byte key
// (dump .data 10EDF86C, the same key decodes the other XML .bmd files).
//   <ServerInfo Password>                       Password: only used by the IGC ToolKit editor
//   <Connection IP Port Version Serial />       IP max 32 chars, Version "n.nn.nn", Serial max 16 chars
//   <Main GameWindowName BlockVirtualMachine ExitWindowEnable PerformanceMode LangMPRPassword />
//   <ScreenShot Path />
//   <Launcher Enabled ExeName />   <Runner Enabled ExeName />
//   <Dashboard Run ExeName Path IsNative MemoryShareName />   (LauncherProxyConnectServerID / MainProcessName of the
//                                       suite file are for the dashboard: the DLL has no such strings and does not read them)
//   <BattleCore LauncherExeName />   <Reconnect MaxTime />            MaxTime in seconds
//
// The loader (10D7F610) is virtualized: the member layout below is the one of the loaded object of the dump
// (offsets in comments). Retained 2026-10-28 (DLL6) observations (_port\tools\emu\t_launcher.py, changed fields):
// ExitWindowEnable goes to CWindowProc +0x14 (10D80200) and +0xA4, IsNative to +0xDD, BattleCore LauncherExeName to +0x39C.
// No proxy address writes were observed before three invalid-instruction stops and one quota stop. These bounded
// synthetic observations do not prove complete loader execution or the absence of other proxy address writers.
#ifndef SERVER_BMD_H
#define SERVER_BMD_H

#define SERVERINFO_FILE				".\\Data\\Local\\ServerInfo.bmd"	// dump 10E8B51C
#define SERVERINFO_XOR_KEY_SIZE		32
#define SERVERINFO_MAX_IP			32
#define SERVERINFO_MAX_VERSION		8	// stored without dots: "1.00.00" -> "10000"
#define SERVERINFO_MAX_SERIAL		17
#define SERVERINFO_MAX_LANGMPR_PASS	101
#define SERVERINFO_MAX_WINDOW_NAME	50
#define SERVERINFO_MAX_WINDOW_SUFFIX	35	// +0x1A8..+0x1EE
#define SERVERINFO_MAX_WINDOW_TITLE	85	// +0x1EE..+0x298 (ScreenShot path)
#define SERVERINFO_SCREENSHOT_PATH	".\\%s\\"									// dump 10E8B65C
#define SERVERINFO_SCREENSHOT_NAME	"Screen(%02d_%02d-%02d_%02d)-%04d.jpg"		// dump 10E8B664
#define SERVERINFO_WINDOW_FORMAT	L"%s %s"	// dump 10E8BB4C: name, suffix

class CServerInfoBMD
{
public:
	CServerInfoBMD();
	virtual ~CServerInfoBMD();

	void Load(const char* lpszFile);	// dump 10D7F610 (virtualized)
	void SetWindowTitle(int iCodePage);	// dump 10D80040 (virtualized, by emulation): called by CLangExtension::Init

	char* GetIp();						// connect server address (IP or host name, given to the main as is)
	WORD GetPort() { return this->m_wPort; }
	char* GetVersion() { return this->m_szVersion; }		// +0x26, read directly by 10D6CDB0 and 10D7DC40
	char* GetSerial() { return this->m_szSerial; }			// dump 10D7CB40
	char* GetLangMPRPassword() { return this->m_szLangMPRPassword; }
	bool GetLauncher() { return this->m_bLauncherEnabled; }
	std::string GetLauncherFile() { return this->m_strLauncherExeName; }
	bool GetRunner() { return this->m_bRunnerEnabled; }
	std::string GetRunnerFile() { return this->m_strRunnerExeName; }
	DWORD GetReconnectMaxTime() { return this->m_dwReconnectMaxTime; }
	bool GetDashboardRun() { return this->m_bDashboardRun; }
	std::string GetDashboardExeName() { return this->m_strDashboardExeName; }	// global 10FDB048 (+0xE0), read by 10DBBE20 / 10DBC0A0
	std::string GetDashboardPath() { return this->m_strDashboardPath; }			// global 10FDB060 (+0xF8), read by 10DBC0A0
	// Local accessors for ServerInfo +0xDD / +0x128 read by sub_10D366D0.
	bool GetDashboardIsNative()
	{
		return this->m_bDashboardIsNative;
	}

	// Local accessor for the mapping-name prefix read by sub_10D366D0.
	std::string GetDashboardMemoryShareName()
	{
		return this->m_strDashboardMemoryShareName;
	}

	bool GetExitWindowEnable() { return this->m_bExitWindowEnable; }
	wchar_t* GetGameWindowTitle() { return this->m_szGameWindowTitle; }	// +0x1EE, read by 10DBD110 / 10DBCDC0
	char* GetScreenShotFormat() { return this->m_szScreenShotFormat; }		// +0x298 (10FDB200), given to the main by 10D6CFE6
	char* GetMainFileName() { return this->m_szMainFileName; }				// +0x39C (10FDB304), given to the main by 10D6CFD7

	// Optional settings added to the suite (not in the dump). A missing attribute keeps the IGC behaviour.
	bool GetDiscordEnabled() { return this->m_bDiscordEnabled; }
	const std::string& GetDiscordAppID() { return this->m_strDiscordAppID; }
	const std::string& GetDiscordLargeImage() { return this->m_strDiscordLargeImage; }
	const std::string& GetDiscordLargeText() { return this->m_strDiscordLargeText; }
	const std::string& GetDiscordMenuText() { return this->m_strDiscordMenuText; }
	bool GetDiscordShowMap() { return this->m_bDiscordShowMap; }

private:
	char m_szIP[SERVERINFO_MAX_IP];						// +0x04
	WORD m_wPort;										// +0x24
	char m_szVersion[SERVERINFO_MAX_VERSION];			// +0x26
	char m_szSerial[SERVERINFO_MAX_SERIAL];				// +0x2E
	char m_szLangMPRPassword[SERVERINFO_MAX_LANGMPR_PASS];	// +0x3F
	bool m_bLauncherEnabled;							// +0xA5 (read by the F4:3D process id packet and 10DBD920)
	std::string m_strLauncherExeName;					// +0xA8
	bool m_bRunnerEnabled;								// +0xC0 (read by 10DBD942)
	std::string m_strRunnerExeName;						// +0xC4
	bool m_bDashboardRun;								// +0xDC (read by 10DBD961)
	std::string m_strDashboardExeName;					// +0xE0
	std::string m_strDashboardPath;						// +0xF8
	std::string m_strDashboardMemoryShareName;			// +0x128
	DWORD m_dwReconnectMaxTime;							// +0x140 milliseconds (MaxTime * 1000)
	wchar_t m_szGameWindowName[SERVERINFO_MAX_WINDOW_NAME];	// +0x144
	wchar_t m_szGameWindowSuffix[SERVERINFO_MAX_WINDOW_SUFFIX];	// +0x1A8
	wchar_t m_szGameWindowTitle[SERVERINFO_MAX_WINDOW_TITLE];	// +0x1EE name + " " + suffix ("MU - Powered by IGCN" in the dump)
	char m_szScreenShotFormat[MAX_PATH];				// +0x298 format of the screenshot file (CMainPatch 0x1630012)
	char m_szMainFileName[MAX_PATH];					// +0x39C BattleCore LauncherExeName (t_launcher.py; CMainPatch 0x87DED3)
	bool m_bExitWindowEnable;							// +0xA4 (t_launcher.py)
	bool m_bDashboardIsNative;							// +0xDD (t_launcher.py)
	// Original offsets remain unknown in the inspected captures; the SDK fields below are assigned by the XML loader.
	bool m_bBlockVirtualMachine;
	bool m_bPerformanceMode;
	// <Main GameWindowSuffix="...">: replaces the localized "- Powered by IGCN" suffix, empty = the name only
	bool m_bCustomWindowSuffix;
	wchar_t m_szCustomWindowSuffix[SERVERINFO_MAX_WINDOW_SUFFIX];
	// <Discord Enabled AppID LargeImage LargeText MenuText ShowMap>: Discord Rich Presence (DiscordRPC.cpp), off without the node
	bool m_bDiscordEnabled;
	std::string m_strDiscordAppID;
	std::string m_strDiscordLargeImage;
	std::string m_strDiscordLargeText;
	std::string m_strDiscordMenuText;
	bool m_bDiscordShowMap;
	std::string m_strScreenShotPath;
};

extern CServerInfoBMD g_ServerInfo;	// dump 10FDAF68

bool ServerInfoDecodeBMD(std::vector<BYTE>& vtData);	// dump 10D2E4EB (XOR with 10EDF86C)

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
