//////////////////////////////////////////////////////////////////////
// Config.h
// S22: CConfig of the dump (object 14032F740, RTTI .?AVCConfig@@).
// Everything comes from `.\Config.ini` (9.5: `.\IGCCS.ini`).
#ifndef CONFIG_H
#define CONFIG_H

#pragma once

class CConfig
{
public:
	CConfig();
	virtual ~CConfig();

	void ReadAll();			// dump 14008B590
	void ReadCommon();		// dump 14008B5C0: [Common]
	void ReadAntiFlood();	// dump 14008B660: [AntiFlood]
	void ReadAutoUpdate();	// dump 14008B770: [AutoUpdate]
	void ReadDashboard();	// dump 14008B950: [Dashboard]

	WORD ConnectServerPort;			// +0x08 [Common] ConnectServerPort (44405)
	WORD GameServerPort;			// +0x0A [Common] GameServerPort (55667), UDP port of the GameServers
	DWORD MaxConnectionsPerIP;		// +0x10 [AntiFlood] MaxConnectionsPerIP (5)
	DWORD MaxPacketsPerSecond;		// +0x14 [AntiFlood] MaxPacketsPerSecond (50)
	char LauncherProxyWhiteListIP[16];	// +0x18 [AntiFlood] LauncherProxyWhiteListIP ("127.0.0.1")
	bool UseAutoUpdate;				// +0x38 [AutoUpdate] UseAutoUpdate (false)
	char VersionFile[20];			// +0x40 [AutoUpdate] VersionFile ("version.dat")
	char Version[9];				// +0x60 [AutoUpdate] Version ("1.05.91")
	char HostURL[100];				// +0x80 [AutoUpdate] HostURL ("192.168.1.2")
	char FTPLogin[20];				// +0xA0 [AutoUpdate] FTPLogin ("muonline")
	char FTPPassword[20];			// +0xC0 [AutoUpdate] FTPPassword ("muonline"; the 9.5 key was FTPPasswd)
	WORD FTPPort;					// +0xE0 [AutoUpdate] FTPPort (21)
	char MemoryShareName[64];		// +0xE8 [Dashboard] MemoryShareName ("IGCDashBoard")
	char DiscordAppID[64];			// +0x108 [Dashboard] DiscordAppID ("")
};

extern CConfig g_Config;

#endif
