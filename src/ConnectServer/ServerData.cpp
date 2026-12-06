//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// ServerData.cpp
#include "StdAfx.h"
#include "ServerData.h"
#include "TLog.h"

CServerMng g_ServerMng;

// S22: dump 14008F020: the entries (14008EF50) and their clear (14008F120, virtualized: SERVER_INFO::Clear)
CServerMng::CServerMng(void)
{
}

// S22: dump 14008F090 / 14008F0F0
CServerMng::~CServerMng(void)
{
}

// S22: dump 14008F180. Not portable: the loader is virtualized and its emulation with the dump's own pugixml fails
// inside the VM (14008F180 and its clear 14008F120 write through a null pointer at 14086BD41, also when entered by the
// constructor 14008F020), so it reads as in 9.5 the nodes and attributes of the dump (strings 140308940..140308958):
// <ServerList><Server Code Name IP Port Visible/>, up to MAX_SERVER, with the logs of the dump (140308960).
void CServerMng::LoadServerFile(LPSTR lpszFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFile);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail [%s]", lpszFile, res.description());
		return;
	}

	for(int i=0;i<MAX_SERVER;i++)
	{
		this->m_Servers[i].Clear();
	}

	pugi::xml_node main = file.child("ServerList");
	int count = 0;

	for(pugi::xml_node server = main.child("Server"); server; server = server.next_sibling("Server"))
	{
		if(count >= MAX_SERVER)
		{
			break;
		}

		this->m_Servers[count].Code = server.attribute("Code").as_int();
		strncpy_s(this->m_Servers[count].Name, server.attribute("Name").as_string(), _TRUNCATE);
		strncpy_s(this->m_Servers[count].IP, server.attribute("IP").as_string(), _TRUNCATE);
		this->m_Servers[count].Port = server.attribute("Port").as_int();
		this->m_Servers[count].Visible = (server.attribute("Visible").as_int() != 0);

		count++;
	}

	g_Log.Add("[Server Manager] %s load success [ServerCount: %d]", lpszFile, count);
}

// dump 14008F510 (timer 0x103, every 1 s): 5 s without UDP = GameServer down
void CServerMng::Run()
{
	for(int i=0;i<MAX_SERVER;i++)
	{
		if(this->m_Servers[i].TickCount == 0)
		{
			continue;
		}

		if(GetTickCount64() - this->m_Servers[i].TickCount >= 5000)
		{
			g_Log.Add("[Server Mng] [%d] GameServer Timeout", this->m_Servers[i].Code);

			this->m_Servers[i].TickCount = 0;
			this->m_Servers[i].UserCount = 0;
			this->m_Servers[i].MaxUserCount = 0;
			this->m_Servers[i].Percent = 0;
			this->m_Servers[i].PlayType = 0;
		}
	}
}

// dump 14008F470: UDP packet 01 of the GameServer
void CServerMng::SetServerInfo(WORD ServerCode, WORD UserCount, WORD MaxUserCount, BYTE Percent, BYTE PlayType)
{
	for(int i=0;i<MAX_SERVER;i++)
	{
		if(this->m_Servers[i].Code != ServerCode)
		{
			continue;
		}

		this->m_Servers[i].Percent = Percent;
		this->m_Servers[i].PlayType = PlayType;
		this->m_Servers[i].UserCount = UserCount;
		this->m_Servers[i].MaxUserCount = MaxUserCount;

		if(this->m_Servers[i].TickCount == 0)
		{
			g_Log.Add("[Server Mng] [%d] GameServer Update", this->m_Servers[i].Code);
		}

		this->m_Servers[i].TickCount = GetTickCount64();
		return;
	}
}

// dump 14008F5A0: visible servers with a port and an active UDP
int CServerMng::MakeServerList(SERVERLIST_ENTRY * lpList)
{
	if(lpList == NULL)
	{
		return -1;
	}

	int count = 0;

	for(int i=0;i<MAX_SERVER;i++)
	{
		if(this->m_Servers[i].Visible == false || this->m_Servers[i].Port == 0 || this->m_Servers[i].TickCount == 0)
		{
			continue;
		}

		lpList[count].wServerCode = this->m_Servers[i].Code;
		lpList[count].btPercent = this->m_Servers[i].Percent;
		lpList[count].btPlayType = this->m_Servers[i].PlayType;
		count++;
	}

	return count;
}

// dump 14008F860
bool CServerMng::GetServerConnectInfo(WORD ServerCode, char * szIP, WORD * lpPort)
{
	for(int i=0;i<MAX_SERVER;i++)
	{
		if(this->m_Servers[i].Code != ServerCode)
		{
			continue;
		}

		memcpy(szIP, this->m_Servers[i].IP, sizeof(this->m_Servers[i].IP));
		*lpPort = this->m_Servers[i].Port;
		return true;
	}

	return false;
}

// dump 14008F8F0: status bar "Connected Servers"
int CServerMng::GetConnectedServerCount()
{
	int count = 0;

	for(int i=0;i<MAX_SERVER;i++)
	{
		if(this->m_Servers[i].TickCount != 0)
		{
			count++;
		}
	}

	return count;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
