#include "Config.h"
#include "Log.h"

#include <windows.h>
#include <cstdlib>
#include <cstring>
#include <vector>

ChatConfig g_Config;

static std::string ReadString(const char* szSection, const char* szKey, const std::string& strDefault, const std::string& strPath)
{
	char szValue[512] = {};
	GetPrivateProfileStringA(szSection, szKey, strDefault.c_str(), szValue, sizeof(szValue), strPath.c_str());
	return szValue;
}

static int ReadInt(const char* szSection, const char* szKey, int iDefault, const std::string& strPath)
{
	return (int)GetPrivateProfileIntA(szSection, szKey, iDefault, strPath.c_str());
}

// "AB 11 CD ..." -> bytes; keeps the default when the count does not match
static void ReadKey(const char* szSection, const char* szKey, unsigned char* lpKey, int iSize, const std::string& strPath)
{
	std::string strValue = ReadString(szSection, szKey, "", strPath);

	if (strValue.empty())
	{
		return;
	}

	std::vector<unsigned char> vBytes;
	const char* p = strValue.c_str();

	while (*p)
	{
		while (*p == ' ' || *p == ',' || *p == '\t')
		{
			p++;
		}

		if (*p == 0)
		{
			break;
		}

		char* pEnd = NULL;
		unsigned long ulByte = strtoul(p, &pEnd, 16);

		if (pEnd == p || ulByte > 0xFF)
		{
			Log("[Config] %s %s: '%s' is not a list of hex bytes, default key kept", szSection, szKey, strValue.c_str());
			return;
		}

		vBytes.push_back((unsigned char)ulByte);
		p = pEnd;
	}

	if ((int)vBytes.size() != iSize)
	{
		Log("[Config] %s %s: %d bytes expected, %d found, default key kept", szSection, szKey, iSize, (int)vBytes.size());
		return;
	}

	memcpy(lpKey, vBytes.data(), iSize);
}

static int Clamp(int iValue, int iMin, int iMax)
{
	return iValue < iMin ? iMin : (iValue > iMax ? iMax : iValue);
}

bool LoadConfig(const std::string& strPath)
{
	bool bExists = GetFileAttributesA(strPath.c_str()) != INVALID_FILE_ATTRIBUTES;
	ChatConfig& c = g_Config;

	c.ListenIP = ReadString("ChatServer", "ListenIP", c.ListenIP, strPath);
	c.ListenPort = Clamp(ReadInt("ChatServer", "ListenPort", c.ListenPort, strPath), 1, 65535);
	c.MaxConnections = Clamp(ReadInt("ChatServer", "MaxConnections", c.MaxConnections, strPath), 1, 100000);
	c.MaxRooms = Clamp(ReadInt("ChatServer", "MaxRooms", c.MaxRooms, strPath), 1, 65535);
	c.MaxRoomMembers = Clamp(ReadInt("ChatServer", "MaxRoomMembers", c.MaxRoomMembers, strPath), 2, 250);
	c.TicketTimeoutSeconds = Clamp(ReadInt("ChatServer", "TicketTimeoutSeconds", c.TicketTimeoutSeconds, strPath), 5, 3600);
	c.AuthTimeoutSeconds = Clamp(ReadInt("ChatServer", "AuthTimeoutSeconds", c.AuthTimeoutSeconds, strPath), 5, 3600);
	c.IdleTimeoutSeconds = Clamp(ReadInt("ChatServer", "IdleTimeoutSeconds", c.IdleTimeoutSeconds, strPath), 10, 86400);

	c.ExDBIP = ReadString("ExDB", "IP", c.ExDBIP, strPath);
	c.ExDBPort = Clamp(ReadInt("ExDB", "Port", c.ExDBPort, strPath), 1, 65535);
	c.ExDBReconnectSeconds = Clamp(ReadInt("ExDB", "ReconnectSeconds", c.ExDBReconnectSeconds, strPath), 1, 3600);
	c.ServerName = ReadString("ExDB", "ServerName", c.ServerName, strPath);

	c.UseXor32 = ReadInt("Encryption", "UseXor32", c.UseXor32 ? 1 : 0, strPath) != 0;
	ReadKey("Encryption", "Xor32Key", c.Xor32Key, 32, strPath);
	ReadKey("Encryption", "Xor3Key", c.Xor3Key, 3, strPath);

	c.LogToFile = ReadInt("Log", "LogToFile", c.LogToFile ? 1 : 0, strPath) != 0;
	c.LogPackets = ReadInt("Log", "LogPackets", c.LogPackets ? 1 : 0, strPath) != 0;

	return bExists;
}
