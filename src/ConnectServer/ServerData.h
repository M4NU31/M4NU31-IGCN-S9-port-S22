//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// ServerData.h
// S22: CServerMng of the dump (object 1404CBB60, RTTI .?AVCServerMng@@).
// The list comes from `ServerList.xml` (9.5: `IGC_ServerList.xml`). S22 has no news anymore (`News.dat`, FA:00/01).
#pragma once

#define MAX_SERVER	100

// Entry of the dump: 0x68 bytes from 1404CBB70 (100 entries)
struct SERVER_INFO
{
	WORD Code;				// +0x00 Code
	char Name[50];			// +0x08 Name (std::string in the dump)
	char IP[16];			// +0x28 IP (std::string in the dump)
	WORD Port;				// +0x48 Port
	bool Visible;			// +0x4A Visible
	WORD UserCount;			// +0x4C UDP 01 +8
	WORD MaxUserCount;		// +0x4E UDP 01 +C
	BYTE Percent;			// +0x50 UDP 01 +6
	ULONGLONG TickCount;	// +0x58 GetTickCount64 of the last UDP update (0 = GameServer down)
	BYTE PlayType;			// +0x60 UDP 01 +7

	SERVER_INFO()
	{
		this->Clear();
	}

	// Values of the free / not yet updated entries in the dump: Code and Port 0xFFFF, Percent 0x80, PlayType 0xFF
	void Clear()
	{
		this->Code = 0xFFFF;
		memset(this->Name, 0x00, sizeof(this->Name));
		memset(this->IP, 0x00, sizeof(this->IP));
		this->Port = 0xFFFF;
		this->Visible = false;
		this->UserCount = 0;
		this->MaxUserCount = 0;
		this->Percent = 0x80;
		this->TickCount = 0;
		this->PlayType = 0xFF;
	}
};

// Entry of the list sent to the client (F4:06), 4 bytes
#pragma pack(push, 1)
struct SERVERLIST_ENTRY
{
	WORD wServerCode;	// +0
	BYTE btPercent;		// +2
	BYTE btPlayType;	// +3
};
#pragma pack(pop)
static_assert(sizeof(SERVERLIST_ENTRY) == 4, "SERVERLIST_ENTRY");

class CServerMng
{
public:
	CServerMng(void);
	virtual ~CServerMng(void);

	void LoadServerFile(LPSTR lpszFile);
	void Run();
	void SetServerInfo(WORD ServerCode, WORD UserCount, WORD MaxUserCount, BYTE Percent, BYTE PlayType);
	int MakeServerList(SERVERLIST_ENTRY * lpList);
	bool GetServerConnectInfo(WORD ServerCode, char * szIP, WORD * lpPort);
	int GetConnectedServerCount();

	SERVER_INFO m_Servers[MAX_SERVER];
};

extern CServerMng g_ServerMng;
