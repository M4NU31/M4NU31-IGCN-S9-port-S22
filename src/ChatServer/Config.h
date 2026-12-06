// ChatServer.ini (next to the exe). Every value has a default; see ChatServer.ini for the meaning of each key.
#pragma once

#include <string>

struct ChatConfig
{
	// [ChatServer]
	std::string ListenIP = "0.0.0.0";
	int ListenPort = 55980;
	int MaxConnections = 1000;
	int MaxRooms = 1000;
	int MaxRoomMembers = 10;
	int TicketTimeoutSeconds = 60;
	int AuthTimeoutSeconds = 30;
	int IdleTimeoutSeconds = 120;

	// [ExDB]
	std::string ExDBIP = "127.0.0.1";
	int ExDBPort = 55906;
	int ExDBReconnectSeconds = 10;
	std::string ServerName = "ChatServer";

	// [Encryption]
	bool UseXor32 = true;
	unsigned char Xor32Key[32] = {
		0xAB, 0x11, 0xCD, 0xFE, 0x18, 0x23, 0xC5, 0xA3, 0xCA, 0x33, 0xC1, 0xCC, 0x66, 0x67, 0x21, 0xF3,
		0x32, 0x12, 0x15, 0x35, 0x29, 0xFF, 0xFE, 0x1D, 0x44, 0xEF, 0xCD, 0x41, 0x26, 0x3C, 0x4E, 0x4D,
	};
	unsigned char Xor3Key[3] = { 0xFC, 0xCF, 0xAB };

	// [Log]
	bool LogToFile = true;
	bool LogPackets = false;
};

extern ChatConfig g_Config;

// Reads the file; missing keys keep their defaults. Returns false when the file does not exist.
bool LoadConfig(const std::string& strPath);
