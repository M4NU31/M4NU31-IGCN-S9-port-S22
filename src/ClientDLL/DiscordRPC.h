//////////////////////////////////////////////////////////////////////
// DiscordRPC.h
// Discord Rich Presence (added to the suite, not in the IGC dump).
// Talks to the local Discord app through its IPC pipe (\.\pipe\discord-ipc-0..9), no SDK DLL needed.
// Settings: ServerInfo.xml <Discord Enabled="1" AppID="..." LargeImage="..." LargeText="..." MenuText="..." ShowMap="1" />
// (an application and its art assets from discord.com/developers/applications). Off without the node.
#pragma once

#define DISCORD_RETRY_SECONDS		10

class CDiscordRPC
{
public:
	CDiscordRPC();

	void Init();
	void SetMenu();
	void SetCharacter(const wchar_t* lpszName, int iLevel, int iMasterLevel, int iReset);

private:
	static DWORD WINAPI WorkerThread(LPVOID lpParam);
	void Run();
	bool Connect();
	void Disconnect();
	bool WriteFrame(int iOpcode, const std::string& strJson);
	void DrainPipe();
	std::string BuildActivity();

	CRITICAL_SECTION m_cs;
	HANDLE m_hPipe;
	bool m_bPlaying;
	std::string m_strName;			// UTF-8
	int m_iLevel;
	int m_iMasterLevel;
	int m_iReset;
	int m_iMap;
	volatile LONG m_lDirty;
	long long m_llStart;
	int m_iNonce;
};

extern CDiscordRPC gDiscordRPC;
