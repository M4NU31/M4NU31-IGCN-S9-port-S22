// ChatServer: friend chat rooms (the messenger windows opened from the friend list).
//
// Two sides, one network thread (WSAPoll):
//  - ExDB link: connects to the DataServer's ExDB port and registers as a ChatServer (C1 00, Type 2). The DataServer
//    then asks for rooms (A0) and invitations (A1); each player gets a ticket, sent back with A0 (create) or A2
//    (invitation). The DataServer passes room number, ticket and its own ChatServerIP/ChatServerPort to the client.
//  - Game clients: connect to ListenPort, authenticate with room number + ticket, then exchange chat messages.
//
// Client protocol (packets from the client are XOR32-encrypted like the ones to the GameServer, replies are plain):
//   C1 10 00 00 room(2) ticket(10, decimal text, XOR3)   authenticate
//   C1 03 01                                             leave the room
//   C1 xx 04 index len message(len, XOR3)                chat message (relayed to the whole room, sender included)
//   C1 03 05                                             keep-alive
//   S->C C1 0F 01 00|01 index name(10)                   member joined | left
//   S->C C2 hi lo 02 00 00 count 00 {index name(10)}...  member list
// Protocol reference: OpenMU ChatServer (MIT License, github.com/MUnique/OpenMU).

#include "Config.h"
#include "Log.h"
#include "ChatWindow.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace
{
	const size_t MAX_INPUT_BUFFER = 64 * 1024;
	const size_t MAX_OUTPUT_BUFFER = 256 * 1024;
	const int NAME_SIZE = 10;

	std::atomic<bool> g_bRunning{ true };
	std::mt19937 g_Random(std::random_device{}());

	// ---------------------------------------------------------------------------------------------------
	// helpers

	uint16_t ReadU16(const uint8_t* p) { uint16_t v; memcpy(&v, p, 2); return v; }
	void WriteU16(uint8_t* p, uint16_t v) { memcpy(p, &v, 2); }
	void WriteU32(uint8_t* p, uint32_t v) { memcpy(p, &v, 4); }

	std::string ReadName(const uint8_t* p)
	{
		char szName[NAME_SIZE + 1] = {};
		memcpy(szName, p, NAME_SIZE);
		return szName;
	}

	void WriteName(uint8_t* p, const std::string& strName)
	{
		memset(p, 0, NAME_SIZE);
		memcpy(p, strName.data(), strName.size() < (size_t)NAME_SIZE ? strName.size() : NAME_SIZE);
	}

	// Length of the first packet in the buffer: 0 = incomplete, -1 = not a MU packet.
	int FrameLength(const uint8_t* lpBuffer, size_t iSize)
	{
		if (iSize < 2)
		{
			return 0;
		}

		int iLength = -1;

		switch (lpBuffer[0])
		{
			case 0xC1:
			case 0xC3:
				iLength = lpBuffer[1];
				if (iLength < 3) return -1;
				break;
			case 0xC2:
			case 0xC4:
				if (iSize < 3) return 0;
				iLength = (lpBuffer[1] << 8) | lpBuffer[2];
				if (iLength < 4) return -1;
				break;
			default:
				return -1;
		}

		return (size_t)iLength <= iSize ? iLength : 0;
	}

	// Client -> server packets, same filter as the GameServer (bytes after the head code, last to first).
	void DecryptXor32(uint8_t* lpPacket, int iSize)
	{
		int iHeaderSize = (lpPacket[0] == 0xC1 || lpPacket[0] == 0xC3) ? 2 : 3;

		for (int i = iSize - 1; i > iHeaderSize; i--)
		{
			lpPacket[i] ^= lpPacket[i - 1] ^ g_Config.Xor32Key[i % 32];
		}
	}

	// ---------------------------------------------------------------------------------------------------
	// connections

	struct Connection
	{
		SOCKET Socket = INVALID_SOCKET;
		std::vector<uint8_t> Input;
		std::vector<uint8_t> Output;
		bool Closing = false;

		bool Send(const uint8_t* lpData, size_t iSize)
		{
			if (this->Socket == INVALID_SOCKET || this->Closing)
			{
				return false;
			}

			if (this->Output.size() + iSize > MAX_OUTPUT_BUFFER)
			{
				this->Closing = true;
				return false;
			}

			this->Output.insert(this->Output.end(), lpData, lpData + iSize);
			this->Flush();
			return true;
		}

		void Flush()
		{
			while (!this->Output.empty() && this->Socket != INVALID_SOCKET)
			{
				int iSent = send(this->Socket, (const char*)this->Output.data(), (int)this->Output.size(), 0);

				if (iSent == SOCKET_ERROR)
				{
					if (WSAGetLastError() != WSAEWOULDBLOCK)
					{
						this->Closing = true;
					}
					return;
				}

				this->Output.erase(this->Output.begin(), this->Output.begin() + iSent);
			}
		}

		void Close()
		{
			if (this->Socket != INVALID_SOCKET)
			{
				closesocket(this->Socket);
				this->Socket = INVALID_SOCKET;
			}

			this->Input.clear();
			this->Output.clear();
			this->Closing = false;
		}
	};

	struct ChatClient : Connection
	{
		int Id = 0;
		std::string IP;
		ULONGLONG ConnectedAt = 0;
		ULONGLONG LastActivity = 0;
		bool Joined = false;
		uint16_t RoomId = 0;
		uint8_t Index = 0;
		std::string Name;
	};

	struct Ticket
	{
		std::string Name;
		uint32_t Value = 0;
		uint8_t Index = 0;
		ULONGLONG ExpiresAt = 0;
	};

	struct ChatRoom
	{
		uint16_t Id = 0;
		std::vector<Ticket> Tickets;
		std::vector<int> Members;	// client ids
		int NextIndex = 0;
	};

	std::map<int, std::unique_ptr<ChatClient>> g_Clients;
	std::map<uint16_t, ChatRoom> g_Rooms;
	int g_iNextClientId = 1;
	uint16_t g_wNextRoomId = 1;

	SOCKET g_ListenSocket = INVALID_SOCKET;

	enum class ExDBState { Disconnected, Connecting, Connected };
	Connection g_ExDB;
	ExDBState g_ExDBState = ExDBState::Disconnected;
	ULONGLONG g_ExDBNextAttempt = 0;

	// ---------------------------------------------------------------------------------------------------
	// rooms

	ChatRoom* FindRoom(uint16_t wRoomId)
	{
		auto it = g_Rooms.find(wRoomId);
		return it != g_Rooms.end() ? &it->second : NULL;
	}

	ChatRoom* CreateRoom()
	{
		if ((int)g_Rooms.size() >= g_Config.MaxRooms)
		{
			return NULL;
		}

		for (int i = 0; i < 65535; i++)
		{
			uint16_t wId = g_wNextRoomId++;

			if (g_wNextRoomId == 0)
			{
				g_wNextRoomId = 1;
			}

			if (wId != 0 && g_Rooms.find(wId) == g_Rooms.end())
			{
				ChatRoom& room = g_Rooms[wId];
				room.Id = wId;
				return &room;
			}
		}

		return NULL;
	}

	// Registers a player in the room and returns the ticket the client must present (0 = room full).
	uint32_t AddTicket(ChatRoom& room, const std::string& strName)
	{
		if (room.NextIndex > 0xFF || (int)(room.Members.size() + room.Tickets.size()) >= g_Config.MaxRoomMembers)
		{
			return 0;
		}

		Ticket ticket;
		ticket.Name = strName;
		ticket.Index = (uint8_t)room.NextIndex++;
		// member index in the high byte, random low bits (as OpenMU); never 0
		ticket.Value = ((uint32_t)ticket.Index << 24) | ((g_Random() & 0xFFFFFF) | 1);
		ticket.ExpiresAt = GetTickCount64() + (ULONGLONG)g_Config.TicketTimeoutSeconds * 1000;
		room.Tickets.push_back(ticket);
		return ticket.Value;
	}

	void SendMemberUpdate(ChatRoom& room, const ChatClient& member, uint8_t btType)
	{
		uint8_t packet[15] = { 0xC1, 15, 0x01, btType, member.Index };
		WriteName(&packet[5], member.Name);

		for (int iId : room.Members)
		{
			auto it = g_Clients.find(iId);
			if (it != g_Clients.end())
			{
				it->second->Send(packet, sizeof(packet));
			}
		}
	}

	void SendMemberList(ChatRoom& room, ChatClient& client)
	{
		std::vector<uint8_t> packet(8 + room.Members.size() * 11, 0);
		packet[0] = 0xC2;
		packet[1] = (uint8_t)(packet.size() >> 8);
		packet[2] = (uint8_t)(packet.size() & 0xFF);
		packet[3] = 0x02;
		packet[6] = (uint8_t)room.Members.size();

		size_t iOffset = 8;
		for (int iId : room.Members)
		{
			auto it = g_Clients.find(iId);
			const ChatClient* lpMember = it != g_Clients.end() ? it->second.get() : NULL;
			packet[iOffset] = lpMember ? lpMember->Index : 0;
			WriteName(&packet[iOffset + 1], lpMember ? lpMember->Name : std::string());
			iOffset += 11;
		}

		client.Send(packet.data(), packet.size());
	}

	void CloseRoomIfUnused(uint16_t wRoomId)
	{
		ChatRoom* lpRoom = FindRoom(wRoomId);

		if (lpRoom != NULL && lpRoom->Members.empty() && lpRoom->Tickets.empty())
		{
			g_Rooms.erase(wRoomId);
			Log("[Room %u] closed", wRoomId);
		}
	}

	void LeaveRoom(ChatClient& client)
	{
		if (!client.Joined)
		{
			return;
		}

		client.Joined = false;
		ChatRoom* lpRoom = FindRoom(client.RoomId);

		if (lpRoom == NULL)
		{
			return;
		}

		for (auto it = lpRoom->Members.begin(); it != lpRoom->Members.end(); ++it)
		{
			if (*it == client.Id)
			{
				lpRoom->Members.erase(it);
				break;
			}
		}

		Log("[Room %u] %s left (%d left in the room)", lpRoom->Id, client.Name.c_str(), (int)lpRoom->Members.size());
		SendMemberUpdate(*lpRoom, client, 0x01);
		CloseRoomIfUnused(client.RoomId);
	}

	// ---------------------------------------------------------------------------------------------------
	// ExDB link

	void ExDBSend(const uint8_t* lpData, size_t iSize)
	{
		if (g_ExDBState != ExDBState::Connected)
		{
			LogC(RGB(0xFF, 0xA5, 0x00), "[ExDB] not connected, answer dropped");
			return;
		}

		if (g_Config.LogPackets)
		{
			LogHex("[ExDB] send", lpData, (int)iSize);
		}

		g_ExDB.Send(lpData, iSize);
	}

	void ExDBRegister()
	{
		// SDHP_EXDB_SERVERINFO of the DataServer (0x50 bytes): +3 Type (2 = ChatServer), +4 client port, +6 name
		uint8_t packet[0x50] = {};
		packet[0] = 0xC1;
		packet[1] = sizeof(packet);
		packet[2] = 0x00;
		packet[3] = 0x02;
		WriteU16(&packet[4], (uint16_t)g_Config.ListenPort);
		strncpy_s((char*)&packet[6], 50, g_Config.ServerName.c_str(), _TRUNCATE);
		ExDBSend(packet, sizeof(packet));
	}

	// A0 answer, one per player: Result, room, name, friend, player number + server id to route it, ticket, friend ticket, type
	void ExDBSendCreateResult(uint8_t btResult, uint16_t wRoomId, const std::string& strName, const std::string& strFriend,
		uint16_t wNumber, uint16_t wServerId, uint32_t dwTicket, uint32_t dwFriendTicket, uint8_t btType)
	{
		uint8_t packet[0x2C] = {};
		packet[0] = 0xC1;
		packet[1] = sizeof(packet);
		packet[2] = 0xA0;
		packet[3] = btResult;
		WriteU16(&packet[0x04], wRoomId);
		WriteName(&packet[0x06], strName);
		WriteName(&packet[0x10], strFriend);
		WriteU16(&packet[0x1A], wNumber);
		WriteU16(&packet[0x1C], wServerId);
		WriteU32(&packet[0x20], dwTicket);
		WriteU32(&packet[0x24], dwFriendTicket);
		packet[0x28] = btType;
		ExDBSend(packet, sizeof(packet));
	}

	// A0 from the ExDB: create a room for two friends
	void ExDBRoomCreateRequest(const uint8_t* p, int iSize)
	{
		if (iSize < 0x20)
		{
			return;
		}

		std::string strName = ReadName(&p[0x03]);
		std::string strFriend = ReadName(&p[0x0D]);
		uint16_t wNumber = ReadU16(&p[0x18]);
		uint16_t wServerId = ReadU16(&p[0x1A]);
		uint16_t wFriendNumber = ReadU16(&p[0x1C]);
		uint16_t wFriendServerId = ReadU16(&p[0x1E]);

		ChatRoom* lpRoom = CreateRoom();

		if (lpRoom == NULL)
		{
			Log("[ExDB] room for %s and %s refused: MaxRooms (%d) reached", strName.c_str(), strFriend.c_str(), g_Config.MaxRooms);
			ExDBSendCreateResult(0, 0, strName, strFriend, wNumber, wServerId, 0, 0, 0);
			return;
		}

		uint32_t dwTicket = AddTicket(*lpRoom, strName);
		uint32_t dwFriendTicket = AddTicket(*lpRoom, strFriend);

		Log("[Room %u] created for %s and %s", lpRoom->Id, strName.c_str(), strFriend.c_str());
		ExDBSendCreateResult(1, lpRoom->Id, strName, strFriend, wNumber, wServerId, dwTicket, dwFriendTicket, 0);
		ExDBSendCreateResult(1, lpRoom->Id, strFriend, strName, wFriendNumber, wFriendServerId, dwFriendTicket, dwTicket, 1);
	}

	// A1 from the ExDB: invite one more player into an existing room
	void ExDBInvitationRequest(const uint8_t* p, int iSize)
	{
		if (iSize < 0x15)
		{
			return;
		}

		uint16_t wRoomId = ReadU16(&p[0x04]);
		std::string strName = ReadName(&p[0x06]);
		ChatRoom* lpRoom = FindRoom(wRoomId);

		if (lpRoom == NULL)
		{
			Log("[ExDB] invitation of %s refused: room %u does not exist", strName.c_str(), wRoomId);
			return;
		}

		uint32_t dwTicket = AddTicket(*lpRoom, strName);

		if (dwTicket == 0)
		{
			Log("[Room %u] invitation of %s refused: room full (MaxRoomMembers %d)", wRoomId, strName.c_str(), g_Config.MaxRoomMembers);
			return;
		}

		// A2 answer: +4 room, +6 name, +0x10 ticket
		uint8_t packet[0x14] = {};
		packet[0] = 0xC1;
		packet[1] = sizeof(packet);
		packet[2] = 0xA2;
		WriteU16(&packet[0x04], wRoomId);
		WriteName(&packet[0x06], strName);
		WriteU32(&packet[0x10], dwTicket);

		Log("[Room %u] %s invited", wRoomId, strName.c_str());
		ExDBSend(packet, sizeof(packet));
	}

	void ExDBPacket(const uint8_t* p, int iSize)
	{
		if (g_Config.LogPackets)
		{
			LogHex("[ExDB] recv", p, iSize);
		}

		if (p[0] != 0xC1)
		{
			return;
		}

		switch (p[2])
		{
			case 0x00:
				if (iSize > 3)
				{
					Log(p[3] == 1 ? "[ExDB] registered as ChatServer" : "[ExDB] registration refused (result %d)", p[3]);
				}
				break;
			case 0xA0:
				ExDBRoomCreateRequest(p, iSize);
				break;
			case 0xA1:
				ExDBInvitationRequest(p, iSize);
				break;
			default:
				break;	// broadcasts meant for GameServers
		}
	}

	void ExDBDisconnected()
	{
		if (g_ExDBState == ExDBState::Connected)
		{
			LogC(RGB(0xFF, 0xA5, 0x00), "[ExDB] connection lost, retrying in %d s", g_Config.ExDBReconnectSeconds);
		}

		g_ExDB.Close();
		g_ExDBState = ExDBState::Disconnected;
		g_ExDBNextAttempt = GetTickCount64() + (ULONGLONG)g_Config.ExDBReconnectSeconds * 1000;
	}

	void ExDBConnect()
	{
		SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
		u_long ulNonBlocking = 1;
		ioctlsocket(s, FIONBIO, &ulNonBlocking);

		sockaddr_in addr = {};
		addr.sin_family = AF_INET;
		addr.sin_port = htons((u_short)g_Config.ExDBPort);
		inet_pton(AF_INET, g_Config.ExDBIP.c_str(), &addr.sin_addr);

		g_ExDB.Socket = s;

		if (connect(s, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK)
		{
			ExDBDisconnected();
			return;
		}

		g_ExDBState = ExDBState::Connecting;
	}

	void ExDBConnected()
	{
		int iError = 0;
		int iLength = sizeof(iError);
		getsockopt(g_ExDB.Socket, SOL_SOCKET, SO_ERROR, (char*)&iError, &iLength);

		if (iError != 0)
		{
			ExDBDisconnected();
			return;
		}

		g_ExDBState = ExDBState::Connected;
		LogC(RGB(0x90, 0xEE, 0x90), "[ExDB] connected to %s:%d", g_Config.ExDBIP.c_str(), g_Config.ExDBPort);
		ExDBRegister();
	}

	// ---------------------------------------------------------------------------------------------------
	// game clients

	void ClientAuthenticate(ChatClient& client, const uint8_t* p, int iSize)
	{
		if (client.Joined || iSize < 16)
		{
			return;
		}

		uint16_t wRoomId = ReadU16(&p[4]);
		char szTicket[11] = {};

		for (int i = 0; i < 10; i++)
		{
			szTicket[i] = (char)(p[6 + i] ^ g_Config.Xor3Key[i % 3]);
		}

		uint32_t dwTicket = strtoul(szTicket, NULL, 10);
		ChatRoom* lpRoom = FindRoom(wRoomId);

		if (lpRoom == NULL)
		{
			Log("[Client %s] room %u does not exist (ticket %u)", client.IP.c_str(), wRoomId, dwTicket);
			client.Closing = true;
			return;
		}

		ULONGLONG ullNow = GetTickCount64();

		for (auto it = lpRoom->Tickets.begin(); it != lpRoom->Tickets.end(); ++it)
		{
			if (it->Value != dwTicket || it->ExpiresAt < ullNow)
			{
				continue;
			}

			client.Name = it->Name;
			client.Index = it->Index;
			client.RoomId = wRoomId;
			lpRoom->Tickets.erase(it);

			SendMemberUpdate(*lpRoom, client, 0x00);
			lpRoom->Members.push_back(client.Id);
			client.Joined = true;
			SendMemberList(*lpRoom, client);

			Log("[Room %u] %s joined from %s (%d in the room)", wRoomId, client.Name.c_str(), client.IP.c_str(), (int)lpRoom->Members.size());
			return;
		}

		Log("[Client %s] wrong or expired ticket for room %u (ticket text '%s'); check [Encryption] if every client fails",
			client.IP.c_str(), wRoomId, szTicket);
		client.Closing = true;
	}

	void ClientMessage(ChatClient& client, const uint8_t* p, int iSize)
	{
		if (!client.Joined || iSize < 5 || 5 + p[4] > iSize)
		{
			return;
		}

		ChatRoom* lpRoom = FindRoom(client.RoomId);

		if (lpRoom == NULL)
		{
			return;
		}

		// the message stays XOR3-encoded: the receivers decode it with the same key
		int iLength = 5 + p[4];
		std::vector<uint8_t> packet(p, p + iLength);
		packet[0] = 0xC1;
		packet[1] = (uint8_t)iLength;
		packet[3] = client.Index;

		for (int iId : lpRoom->Members)
		{
			auto it = g_Clients.find(iId);
			if (it != g_Clients.end())
			{
				it->second->Send(packet.data(), packet.size());
			}
		}
	}

	void ClientPacket(ChatClient& client, uint8_t* p, int iSize)
	{
		if (p[0] != 0xC1)
		{
			if (g_Config.LogPackets)
			{
				LogHex("[Client] ignored", p, iSize);
			}
			return;
		}

		if (g_Config.UseXor32)
		{
			DecryptXor32(p, iSize);
		}

		if (g_Config.LogPackets)
		{
			LogHex("[Client] recv", p, iSize);
		}

		client.LastActivity = GetTickCount64();

		switch (p[2])
		{
			case 0x00:
				ClientAuthenticate(client, p, iSize);
				break;
			case 0x01:
				client.Closing = true;	// leave the room
				break;
			case 0x04:
				ClientMessage(client, p, iSize);
				break;
			case 0x05:
				break;	// keep-alive
			default:
				break;
		}
	}

	void DropClient(int iId)
	{
		auto it = g_Clients.find(iId);

		if (it == g_Clients.end())
		{
			return;
		}

		ChatClient& client = *it->second;
		client.Flush();
		LeaveRoom(client);
		client.Close();
		g_Clients.erase(it);
	}

	void AcceptClients()
	{
		for (;;)
		{
			sockaddr_in addr = {};
			int iLength = sizeof(addr);
			SOCKET s = accept(g_ListenSocket, (sockaddr*)&addr, &iLength);

			if (s == INVALID_SOCKET)
			{
				return;
			}

			char szIP[INET_ADDRSTRLEN] = {};
			inet_ntop(AF_INET, &addr.sin_addr, szIP, sizeof(szIP));

			if ((int)g_Clients.size() >= g_Config.MaxConnections)
			{
				Log("[Client %s] refused: MaxConnections (%d) reached", szIP, g_Config.MaxConnections);
				closesocket(s);
				continue;
			}

			u_long ulNonBlocking = 1;
			ioctlsocket(s, FIONBIO, &ulNonBlocking);
			BOOL bNoDelay = TRUE;
			setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&bNoDelay, sizeof(bNoDelay));

			auto lpClient = std::make_unique<ChatClient>();
			lpClient->Socket = s;
			lpClient->Id = g_iNextClientId++;
			lpClient->IP = szIP;
			lpClient->ConnectedAt = lpClient->LastActivity = GetTickCount64();
			g_Clients[lpClient->Id] = std::move(lpClient);
		}
	}

	// Reads what is available and hands complete packets to the handler; false = connection closed or broken.
	template <typename Handler>
	bool ReadPackets(Connection& conn, Handler handler)
	{
		uint8_t buffer[8192];

		for (;;)
		{
			int iRead = recv(conn.Socket, (char*)buffer, sizeof(buffer), 0);

			if (iRead == 0)
			{
				return false;
			}

			if (iRead == SOCKET_ERROR)
			{
				if (WSAGetLastError() == WSAEWOULDBLOCK)
				{
					break;
				}
				return false;
			}

			if (conn.Input.size() + iRead > MAX_INPUT_BUFFER)
			{
				return false;
			}

			conn.Input.insert(conn.Input.end(), buffer, buffer + iRead);
		}

		size_t iOffset = 0;

		while (iOffset < conn.Input.size())
		{
			int iLength = FrameLength(&conn.Input[iOffset], conn.Input.size() - iOffset);

			if (iLength < 0)
			{
				return false;
			}

			if (iLength == 0)
			{
				break;
			}

			handler(&conn.Input[iOffset], iLength);
			iOffset += iLength;

			if (conn.Socket == INVALID_SOCKET)
			{
				return false;
			}
		}

		conn.Input.erase(conn.Input.begin(), conn.Input.begin() + iOffset);
		return true;
	}

	// ---------------------------------------------------------------------------------------------------
	// timers

	void CheckTimeouts()
	{
		ULONGLONG ullNow = GetTickCount64();

		for (auto it = g_Rooms.begin(); it != g_Rooms.end();)
		{
			ChatRoom& room = it->second;

			for (auto t = room.Tickets.begin(); t != room.Tickets.end();)
			{
				if (t->ExpiresAt < ullNow)
				{
					Log("[Room %u] ticket of %s expired (never connected)", room.Id, t->Name.c_str());
					t = room.Tickets.erase(t);
				}
				else
				{
					++t;
				}
			}

			if (room.Members.empty() && room.Tickets.empty())
			{
				Log("[Room %u] closed", room.Id);
				it = g_Rooms.erase(it);
			}
			else
			{
				++it;
			}
		}

		std::vector<int> vDrop;

		for (auto& entry : g_Clients)
		{
			ChatClient& client = *entry.second;

			if (!client.Joined && ullNow - client.ConnectedAt > (ULONGLONG)g_Config.AuthTimeoutSeconds * 1000)
			{
				Log("[Client %s] no authentication within %d s", client.IP.c_str(), g_Config.AuthTimeoutSeconds);
				vDrop.push_back(entry.first);
			}
			else if (client.Joined && ullNow - client.LastActivity > (ULONGLONG)g_Config.IdleTimeoutSeconds * 1000)
			{
				Log("[Room %u] %s idle for %d s", client.RoomId, client.Name.c_str(), g_Config.IdleTimeoutSeconds);
				vDrop.push_back(entry.first);
			}
		}

		for (int iId : vDrop)
		{
			DropClient(iId);
		}
	}

	// ---------------------------------------------------------------------------------------------------
	// main loop

	// status bar and state band of the window
	void PublishStatus()
	{
		int iMembers = 0;
		for (auto& entry : g_Rooms)
		{
			iMembers += (int)entry.second.Members.size();
		}

		const char* szExDB = g_ExDBState == ExDBState::Connected ? "Connected"
			: g_ExDBState == ExDBState::Connecting ? "Connecting" : "Disconnected";
		ChatWindowSetStatus((int)g_Clients.size(), (int)g_Rooms.size(), iMembers, szExDB, g_ExDBState == ExDBState::Connected);
	}

	bool StartListening()
	{
		g_ListenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

		sockaddr_in addr = {};
		addr.sin_family = AF_INET;
		addr.sin_port = htons((u_short)g_Config.ListenPort);

		if (inet_pton(AF_INET, g_Config.ListenIP.c_str(), &addr.sin_addr) != 1)
		{
			Log("[ChatServer] ListenIP '%s' is not a valid IPv4 address", g_Config.ListenIP.c_str());
			return false;
		}

		if (bind(g_ListenSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR || listen(g_ListenSocket, SOMAXCONN) == SOCKET_ERROR)
		{
			LogC(RGB(0xFF, 0x00, 0x00), "[ChatServer] cannot listen on %s:%d (error %d): port in use, or another ChatServer is running",
				g_Config.ListenIP.c_str(), g_Config.ListenPort, WSAGetLastError());
			return false;
		}

		u_long ulNonBlocking = 1;
		ioctlsocket(g_ListenSocket, FIONBIO, &ulNonBlocking);
		LogC(RGB(0x90, 0xEE, 0x90), "[ChatServer] listening on %s:%d", g_Config.ListenIP.c_str(), g_Config.ListenPort);
		return true;
	}

	void RunLoop()
	{
		ULONGLONG ullLastTimers = 0;
		std::vector<WSAPOLLFD> vPoll;
		std::vector<int> vPollIds;

		while (g_bRunning)
		{
			ULONGLONG ullNow = GetTickCount64();

			if (g_ExDBState == ExDBState::Disconnected && ullNow >= g_ExDBNextAttempt)
			{
				ExDBConnect();
			}

			vPoll.clear();
			vPollIds.clear();

			vPoll.push_back({ g_ListenSocket, POLLRDNORM, 0 });
			vPollIds.push_back(0);

			if (g_ExDBState != ExDBState::Disconnected)
			{
				SHORT sEvents = g_ExDBState == ExDBState::Connecting ? POLLWRNORM : POLLRDNORM;
				if (!g_ExDB.Output.empty()) sEvents |= POLLWRNORM;
				vPoll.push_back({ g_ExDB.Socket, sEvents, 0 });
				vPollIds.push_back(-1);
			}

			for (auto& entry : g_Clients)
			{
				SHORT sEvents = POLLRDNORM;
				if (!entry.second->Output.empty()) sEvents |= POLLWRNORM;
				vPoll.push_back({ entry.second->Socket, sEvents, 0 });
				vPollIds.push_back(entry.first);
			}

			int iReady = WSAPoll(vPoll.data(), (ULONG)vPoll.size(), 500);

			if (iReady == SOCKET_ERROR)
			{
				LogC(RGB(0xFF, 0x00, 0x00), "[ChatServer] WSAPoll error %d", WSAGetLastError());
				Sleep(100);
				continue;
			}

			for (size_t i = 0; i < vPoll.size() && iReady > 0; i++)
			{
				SHORT sRevents = vPoll[i].revents;

				if (sRevents == 0)
				{
					continue;
				}

				int iId = vPollIds[i];

				if (iId == 0)
				{
					AcceptClients();
				}
				else if (iId == -1)
				{
					if (g_ExDBState == ExDBState::Connecting)
					{
						if (sRevents & (POLLERR | POLLHUP))
						{
							ExDBDisconnected();
						}
						else if (sRevents & POLLWRNORM)
						{
							ExDBConnected();
						}
						continue;
					}

					if (sRevents & POLLWRNORM)
					{
						g_ExDB.Flush();
					}

					if ((sRevents & (POLLRDNORM | POLLERR | POLLHUP)) && !ReadPackets(g_ExDB, ExDBPacket))
					{
						ExDBDisconnected();
					}
					else if (g_ExDB.Closing)
					{
						ExDBDisconnected();
					}
				}
				else
				{
					auto it = g_Clients.find(iId);

					if (it == g_Clients.end())
					{
						continue;
					}

					ChatClient& client = *it->second;

					if (sRevents & POLLWRNORM)
					{
						client.Flush();
					}

					bool bAlive = true;

					if (sRevents & (POLLRDNORM | POLLERR | POLLHUP))
					{
						bAlive = ReadPackets(client, [&client](uint8_t* p, int iSize) { ClientPacket(client, p, iSize); });
					}

					if (!bAlive || client.Closing)
					{
						DropClient(iId);
					}
				}
			}

			// clients marked Closing while handling another connection's packets
			std::vector<int> vClosing;
			for (auto& entry : g_Clients)
			{
				if (entry.second->Closing)
				{
					vClosing.push_back(entry.first);
				}
			}
			for (int iId : vClosing)
			{
				DropClient(iId);
			}

			if (ullNow - ullLastTimers >= 1000)
			{
				ullLastTimers = ullNow;
				CheckTimeouts();
				PublishStatus();
			}
		}
	}
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int)
{
	char szExe[MAX_PATH] = {};
	GetModuleFileNameA(NULL, szExe, MAX_PATH);
	std::string strIni(szExe);
	strIni = strIni.substr(0, strIni.find_last_of("\\/") + 1) + "ChatServer.ini";

	bool bConfigFound = LoadConfig(strIni);
	LogInit(g_Config.LogToFile);

	char szTitle[256];
	_snprintf_s(szTitle, sizeof(szTitle), _TRUNCATE, "[%s] IGC.ChatServer [Listen: %d] [ExDB: %s:%d]",
		CHATSERVER_VERSION, g_Config.ListenPort, g_Config.ExDBIP.c_str(), g_Config.ExDBPort);

	if (!ChatWindowCreate(hInstance, szTitle))
	{
		MessageBoxA(NULL, "The ChatServer window cannot be created.", "ChatServer", MB_OK | MB_ICONERROR);
		return 1;
	}

	LogC(RGB(0x90, 0xEE, 0x90), "[ChatServer] starting");
	if (!bConfigFound)
	{
		Log("[ChatServer] %s not found, using the defaults", strIni.c_str());
	}
	Log("[ChatServer] ExDB %s:%d, XOR32 %s, max %d rooms of %d members",
		g_Config.ExDBIP.c_str(), g_Config.ExDBPort, g_Config.UseXor32 ? "on" : "off", g_Config.MaxRooms, g_Config.MaxRoomMembers);

	WSADATA wsa;
	if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
	{
		LogC(RGB(0xFF, 0x00, 0x00), "[ChatServer] WSAStartup failed");
		MessageBoxA(NULL, "ChatServer: WSAStartup failed.", "ChatServer", MB_OK | MB_ICONERROR);
		return 1;
	}

	if (!StartListening())
	{
		MessageBoxA(NULL, "ChatServer cannot listen on ListenPort. The port is in use, or another ChatServer is running. See the log.",
			"ChatServer", MB_OK | MB_ICONERROR);
		WSACleanup();
		return 1;
	}

	// the network runs on its own thread; the window and its messages stay on this one
	std::thread network(RunLoop);
	int iResult = ChatWindowRun();

	g_bRunning = false;
	network.join();

	Log("[ChatServer] shutting down");
	std::vector<int> vIds;
	for (auto& entry : g_Clients) vIds.push_back(entry.first);
	for (int iId : vIds) DropClient(iId);
	g_ExDB.Close();
	closesocket(g_ListenSocket);
	WSACleanup();
	return iResult;
}
