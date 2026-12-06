#ifndef LUANET_H
#define LUANET_H

#include "MuLua.h"
#include "protocol.h"
#include <map>
#include <memory>

// Client -> GS FA32. The native writer (10D6B750) chooses C1 when the
// whole message fits in255bytes, otherwise C2, at most65535bytes total.
#pragma pack(push, 1)
struct PMSG_LUA_PACKET_SEND
{
	PBMSG_HEAD2 header;	// C1:FA:32
	WORD wOpcode;
};

struct PMSG_LUA_PACKET_WIDE_SEND
{
	PWMSG_HEAD2 header;	// C2:FA:32
	WORD wOpcode;
};

// Client -> GS: sub_10D6B750 (branch10D6B7F0) writes15bytes, including a DWORD length.
// The GS port's11byte base consumes this length before the script payload.
struct PMSG_LUA_WINDOW_USE_SEND
{
	PWMSG_HEAD2 header;	// C2:FA:31
	WORD wWindowId;
	DWORD dwParam;
	DWORD dwDataLen;
};

// GS -> client: result0 is success; native10D6A6C0 dispatches arguments
// (windowId, signed32param, result, LuaPacketReader) in that exact order.
struct PMSG_LUA_WINDOW_USE_RECV
{
	PWMSG_HEAD2 header;	// C2:FA:31
	WORD wWindowId;
	DWORD dwParam;
	BYTE btResult;
	DWORD dwDataLen;
};
#pragma pack(pop)

// Metatable names in IGC_dump.dll at10E89C2C/10E89C3C. These local C++
// owners retain packet storage for userdata kept after a receive callback;
// their in-memory C++ layouts are never transmitted or shared with main.
class LuaPacketReader
{
public:
	LuaPacketReader(const BYTE* lpData, size_t iSize);

	BYTE ReadByte();
	WORD ReadWord();
	DWORD ReadDword();
	ULONGLONG ReadQword();
	float ReadFloat();
	double ReadDouble();
	std::string ReadString(int iLength);
	std::string ReadText();
	size_t Remaining() const;
	void Seek(int iPosition);

private:
	bool CanRead(size_t iSize) const;
	std::vector<BYTE> m_Data;
	size_t m_iPosition;
};

class LuaPacketWriter
{
public:
	LuaPacketWriter(WORD wOpcode, DWORD dwParam = 0, bool bWindowUse = false);

	void WriteByte(BYTE btValue);
	void WriteWord(WORD wValue);
	void WriteDword(DWORD dwValue);
	void WriteQword(ULONGLONG ullValue);
	void WriteFloat(float fValue);
	void WriteDouble(double dValue);
	void WriteString(const char* lpData, size_t iSize, int iLength);
	void WriteText(const char* lpData, size_t iSize);
	bool Send();

private:
	bool m_bSent;
	bool m_bWindowUse;
	WORD m_wOpcode;
	DWORD m_dwParam;
	std::vector<BYTE> m_Data;
};

struct LUA_PACKET_READER_USERDATA
{
	std::shared_ptr<LuaPacketReader> Packet;
};

struct LUA_PACKET_WRITER_USERDATA
{
	std::shared_ptr<LuaPacketWriter> Packet;
};

// Local component of the existing LuaManager owner. It replaces the native
// Lua queue/refs at10FB0F08 with explicit state ownership. Receive handlers
// only copy bytes; callbacks run later on the existing interface tick.
class CLuaNet
{
public:
	CLuaNet();
	~CLuaNet();

	void Initialize(lua_State* lpLua);
	void Reset();
	void QueuePacket(const BYTE* lpMsg, int iSize);
	void Process();

private:
	CLuaNet(const CLuaNet&) = delete;
	CLuaNet& operator=(const CLuaNet&) = delete;

	static CLuaNet* GetOwner(lua_State* lpLua);
	static LuaPacketReader* GetReader(lua_State* lpLua);
	static LuaPacketWriter* GetWriter(lua_State* lpLua);
	static void PushReader(lua_State* lpLua, std::shared_ptr<LuaPacketReader> Packet);
	static void PushWriter(lua_State* lpLua, std::shared_ptr<LuaPacketWriter> Packet);
	static void RegisterType(lua_State* lpLua, const char* lpszName, const luaL_Reg* lpMethods, lua_CFunction lpGarbageCollect);
	void DispatchPacket(const std::vector<BYTE>& Data);
	void DispatchWindowUse(const std::vector<BYTE>& Data);

	static int CreatePacket(lua_State* lpLua);
	static int WindowUse(lua_State* lpLua);
	static int OnPacket(lua_State* lpLua);
	static int OnWindowUse(lua_State* lpLua);
	static int CollectReader(lua_State* lpLua);
	static int CollectWriter(lua_State* lpLua);

	static int ReadByte(lua_State* lpLua);
	static int ReadWord(lua_State* lpLua);
	static int ReadDword(lua_State* lpLua);
	static int ReadQword(lua_State* lpLua);
	static int ReadFloat(lua_State* lpLua);
	static int ReadDouble(lua_State* lpLua);
	static int ReadString(lua_State* lpLua);
	static int ReadText(lua_State* lpLua);
	static int Remaining(lua_State* lpLua);
	static int Seek(lua_State* lpLua);

	static int WriteByte(lua_State* lpLua);
	static int WriteWord(lua_State* lpLua);
	static int WriteDword(lua_State* lpLua);
	static int WriteQword(lua_State* lpLua);
	static int WriteFloat(lua_State* lpLua);
	static int WriteDouble(lua_State* lpLua);
	static int WriteString(lua_State* lpLua);
	static int WriteText(lua_State* lpLua);
	static int Send(lua_State* lpLua);

	lua_State* m_lpLua;
	int m_iWindowUseRef;
	std::map<WORD, int> m_PacketRefs;
	CRITICAL_SECTION m_QueueLock;
	bool m_bEnabled;
	std::vector<std::vector<BYTE>> m_PacketQueue;
	std::vector<std::vector<BYTE>> m_WindowUseQueue;
};

#endif
