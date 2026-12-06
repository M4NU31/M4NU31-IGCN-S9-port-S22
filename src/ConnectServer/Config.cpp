//////////////////////////////////////////////////////////////////////
// Config.cpp
// S22: CConfig of the dump. The dump reads `.\Config.ini` with CSimpleIniA
// (GetLongValue / GetValue / GetBoolValue); here with GetPrivateProfile*,
// same defaults and same boolean parsing.
#include "stdafx.h"
#include "Config.h"
#include "TLog.h"

#define CONFIG_FILE ".\\Config.ini"

CConfig g_Config;

// CSimpleIniA::GetBoolValue (dump 14008BA30): '1' 't' 'y' 'on' -> true, '0' 'f' 'n' 'of' -> false, else default
static bool ConfigReadBool(const char * szSection, const char * szKey, bool bDefault)
{
	char szValue[16] = { 0 };

	GetPrivateProfileString(szSection, szKey, "", szValue, sizeof(szValue), CONFIG_FILE);

	switch ( szValue[0] )
	{
		case '1': case 't': case 'T': case 'y': case 'Y':
			return true;

		case '0': case 'f': case 'F': case 'n': case 'N':
			return false;

		case 'o': case 'O':
			if ( szValue[1] == 'n' || szValue[1] == 'N' ) return true;
			if ( szValue[1] == 'f' || szValue[1] == 'F' ) return false;
			break;
	}

	return bDefault;
}

static void ConfigReadString(const char * szSection, const char * szKey, const char * szDefault, char * szOut, DWORD dwSize)
{
	GetPrivateProfileString(szSection, szKey, szDefault, szOut, dwSize, CONFIG_FILE);
}

CConfig::CConfig()
{
	this->ConnectServerPort = 44405;
	this->GameServerPort = 55667;
	this->MaxConnectionsPerIP = 5;
	this->MaxPacketsPerSecond = 50;
	strcpy_s(this->LauncherProxyWhiteListIP, "127.0.0.1");
	this->UseAutoUpdate = false;
	strcpy_s(this->VersionFile, "version.dat");
	strcpy_s(this->Version, "1.05.91");
	strcpy_s(this->HostURL, "192.168.1.2");
	strcpy_s(this->FTPLogin, "muonline");
	strcpy_s(this->FTPPassword, "muonline");
	this->FTPPort = 21;
	strcpy_s(this->MemoryShareName, "IGCDashBoard");
	this->DiscordAppID[0] = 0;
}

CConfig::~CConfig()
{
}

// dump 14008B590: the four sections at start
void CConfig::ReadAll()
{
	this->ReadCommon();
	this->ReadAntiFlood();
	this->ReadAutoUpdate();
	this->ReadDashboard();
}

void CConfig::ReadCommon()
{
	this->ConnectServerPort = GetPrivateProfileInt("Common", "ConnectServerPort", 44405, CONFIG_FILE);
	this->GameServerPort = GetPrivateProfileInt("Common", "GameServerPort", 55667, CONFIG_FILE);
}

void CConfig::ReadAntiFlood()
{
	this->MaxConnectionsPerIP = GetPrivateProfileInt("AntiFlood", "MaxConnectionsPerIP", 5, CONFIG_FILE);
	this->MaxPacketsPerSecond = GetPrivateProfileInt("AntiFlood", "MaxPacketsPerSecond", 50, CONFIG_FILE);
	ConfigReadString("AntiFlood", "LauncherProxyWhiteListIP", "127.0.0.1", this->LauncherProxyWhiteListIP, sizeof(this->LauncherProxyWhiteListIP));

	g_Log.Add("Max Connections Per IP: %d", this->MaxConnectionsPerIP);
	g_Log.Add("Max Packet Per Second: %d", this->MaxPacketsPerSecond);
}

void CConfig::ReadAutoUpdate()
{
	this->UseAutoUpdate = ConfigReadBool("AutoUpdate", "UseAutoUpdate", false);
	ConfigReadString("AutoUpdate", "Version", "1.05.91", this->Version, sizeof(this->Version));
	ConfigReadString("AutoUpdate", "VersionFile", "version.dat", this->VersionFile, sizeof(this->VersionFile));
	ConfigReadString("AutoUpdate", "HostURL", "192.168.1.2", this->HostURL, sizeof(this->HostURL));
	ConfigReadString("AutoUpdate", "FTPLogin", "muonline", this->FTPLogin, sizeof(this->FTPLogin));
	ConfigReadString("AutoUpdate", "FTPPassword", "muonline", this->FTPPassword, sizeof(this->FTPPassword));
	this->FTPPort = GetPrivateProfileInt("AutoUpdate", "FTPPort", 21, CONFIG_FILE);
}

void CConfig::ReadDashboard()
{
	// Only read: the IGC dashboard (shared memory / Discord) works with the license of the IGC auth server.
	ConfigReadString("Dashboard", "MemoryShareName", "IGCDashBoard", this->MemoryShareName, sizeof(this->MemoryShareName));
	ConfigReadString("Dashboard", "DiscordAppID", "", this->DiscordAppID, sizeof(this->DiscordAppID));
}
