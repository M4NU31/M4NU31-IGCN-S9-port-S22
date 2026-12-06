#include "stdafx.h"
#include "LuaNet.h"
#include "ProtocolParse.h"
#include <algorithm>
#include <new>

// Local owner/storage integration for native packet readers used by
// IGC_dump.dll sub_10D6A3A0 / sub_10D6A6C0. Retained userdata owns its bytes.
LuaPacketReader::LuaPacketReader(const BYTE* lpData, size_t iSize)
{
	this->m_iPosition = 0;

	if (iSize > 0)
	{
		this->m_Data.assign(lpData, lpData + iSize);
	}
}

// S22 IGC_dump.dll sub_10D6A9B0: enough bytes for a complete scalar read.
bool LuaPacketReader::CanRead(size_t iSize) const
{
	return iSize <= this->m_Data.size() - this->m_iPosition;
}

// S22 IGC_dump.dll sub_10D6A9D0: underflow returns0 without advancing.
BYTE LuaPacketReader::ReadByte()
{
	if (this->CanRead(1) == false)
	{
		return 0;
	}

	return this->m_Data[this->m_iPosition++];
}

// S22 IGC_dump.dll sub_10D6ACB0: little-endian WORD.
WORD LuaPacketReader::ReadWord()
{
	if (this->CanRead(2) == false)
	{
		return 0;
	}

	WORD wValue = this->m_Data[this->m_iPosition] | (this->m_Data[this->m_iPosition + 1] << 8);

	this->m_iPosition += 2;
	return wValue;
}

// S22 IGC_dump.dll sub_10D6AA40: little-endian DWORD.
DWORD LuaPacketReader::ReadDword()
{
	if (this->CanRead(4) == false)
	{
		return 0;
	}

	DWORD dwValue = 0;

	for (int i = 0; i < 4; i++)
	{
		dwValue |= static_cast<DWORD>(this->m_Data[this->m_iPosition + i]) << (i * 8);
	}

	this->m_iPosition += 4;
	return dwValue;
}

// S22 IGC_dump.dll sub_10D6AAC0: little-endian64-bit integer.
ULONGLONG LuaPacketReader::ReadQword()
{
	if (this->CanRead(8) == false)
	{
		return 0;
	}

	ULONGLONG ullValue = 0;

	for (int i = 0; i < 8; i++)
	{
		ullValue |= static_cast<ULONGLONG>(this->m_Data[this->m_iPosition + i]) << (i * 8);
	}

	this->m_iPosition += 8;
	return ullValue;
}

// S22 IGC_dump.dll sub_10D6AA90: four native IEEE754 bytes,0 on underflow.
float LuaPacketReader::ReadFloat()
{
	if (this->CanRead(4) == false)
	{
		return 0.0f;
	}

	DWORD dwBits = 0;
	memcpy(&dwBits, &this->m_Data[this->m_iPosition], sizeof(dwBits));
	if ((dwBits & 0x7F800000u) == 0x7F800000u && (dwBits & 0x007FFFFFu) != 0)
	{
		// Native FLD quiets signaling NaNs without discarding their sign/payload.
		dwBits |= 0x00400000u;
	}

	float fValue = 0.0f;

	memcpy(&fValue, &dwBits, sizeof(fValue));
	this->m_iPosition += sizeof(fValue);
	return fValue;
}

// S22 IGC_dump.dll sub_10D6AA00: eight native IEEE754 bytes.
double LuaPacketReader::ReadDouble()
{
	if (this->CanRead(8) == false)
	{
		return 0.0;
	}

	ULONGLONG ullBits = 0;
	memcpy(&ullBits, &this->m_Data[this->m_iPosition], sizeof(ullBits));
	if ((ullBits & 0x7FF0000000000000ULL) == 0x7FF0000000000000ULL && (ullBits & 0x000FFFFFFFFFFFFFULL) != 0)
	{
		// Native FLD quiets signaling NaNs without discarding their sign/payload.
		ullBits |= 0x0008000000000000ULL;
	}

	double dValue = 0.0;

	memcpy(&dValue, &ullBits, sizeof(dValue));
	this->m_iPosition += sizeof(dValue);
	return dValue;
}

// S22 IGC_dump.dll sub_10D6AB70: fixed-width field, bounded C string;
// consume the whole field even when the text ends at an earlier NUL.
std::string LuaPacketReader::ReadString(int iLength)
{
	if (iLength <= 0 || this->CanRead(static_cast<size_t>(iLength)) == false)
	{
		return std::string();
	}

	const char* lpData = reinterpret_cast<const char*>(&this->m_Data[this->m_iPosition]);
	size_t iTextLength = strnlen_s(lpData, iLength);

	this->m_iPosition += iLength;
	return std::string(lpData, iTextLength);
}

// S22 IGC_dump.dll sub_10D6ABF0: WORD length then that many bytes.
// A truncated payload keeps the already-consumed length prefix.
std::string LuaPacketReader::ReadText()
{
	WORD wLength = this->ReadWord();

	if (wLength == 0 || this->CanRead(wLength) == false)
	{
		return std::string();
	}

	const char* lpData = reinterpret_cast<const char*>(&this->m_Data[this->m_iPosition]);

	this->m_iPosition += wLength;
	return std::string(lpData, wLength);
}

// S22 IGC_dump.dll sub_10D6C190: bytes after the current cursor.
size_t LuaPacketReader::Remaining() const
{
	return this->m_Data.size() - this->m_iPosition;
}

// S22 IGC_dump.dll sub_10D6B730: absolute cursor, invalid offsets ignored.
void LuaPacketReader::Seek(int iPosition)
{
	if (iPosition >= 0 && static_cast<size_t>(iPosition) <= this->m_Data.size())
	{
		this->m_iPosition = iPosition;
	}
}

// S22 IGC_dump.dll sub_10D6A040 / sub_10D6A0B0: an unsent channel or
// window writer, with an empty payload. Local member names replace offsets.
LuaPacketWriter::LuaPacketWriter(WORD wOpcode, DWORD dwParam, bool bWindowUse)
{
	this->m_bSent = false;
	this->m_bWindowUse = bWindowUse;
	this->m_wOpcode = wOpcode;
	this->m_dwParam = dwParam;
}

// S22 IGC_dump.dll sub_10D6B2D0.
void LuaPacketWriter::WriteByte(BYTE btValue)
{
	this->m_Data.push_back(btValue);
}

// S22 IGC_dump.dll sub_10D6B590: low byte first.
void LuaPacketWriter::WriteWord(WORD wValue)
{
	this->m_Data.push_back(static_cast<BYTE>(wValue));
	this->m_Data.push_back(static_cast<BYTE>(wValue >> 8));
}

// S22 IGC_dump.dll sub_10D6B350: low byte first.
void LuaPacketWriter::WriteDword(DWORD dwValue)
{
	for (int i = 0; i < 4; i++)
	{
		this->m_Data.push_back(static_cast<BYTE>(dwValue >> (i * 8)));
	}
}

// S22 IGC_dump.dll sub_10D6B430: eight little-endian bytes.
void LuaPacketWriter::WriteQword(ULONGLONG ullValue)
{
	for (int i = 0; i < 8; i++)
	{
		this->m_Data.push_back(static_cast<BYTE>(ullValue >> (i * 8)));
	}
}

// S22 IGC_dump.dll sub_10D6B400: raw four-byte float representation.
void LuaPacketWriter::WriteFloat(float fValue)
{
	const BYTE* lpData = reinterpret_cast<const BYTE*>(&fValue);

	this->m_Data.insert(this->m_Data.end(), lpData, lpData + sizeof(fValue));
}

// S22 IGC_dump.dll sub_10D6B300: raw eight-byte double representation.
void LuaPacketWriter::WriteDouble(double dValue)
{
	const BYTE* lpData = reinterpret_cast<const BYTE*>(&dValue);

	this->m_Data.insert(this->m_Data.end(), lpData, lpData + sizeof(dValue));
}

// S22 IGC_dump.dll sub_10D6B480: exactly iLength bytes, zero padded.
void LuaPacketWriter::WriteString(const char* lpData, size_t iSize, int iLength)
{
	if (iLength <= 0)
	{
		return;
	}

	size_t iOffset = this->m_Data.size();
	size_t iCopy = (std::min)(iSize, static_cast<size_t>(iLength));

	this->m_Data.resize(iOffset + iLength, 0);

	if (iCopy > 0)
	{
		memcpy(&this->m_Data[iOffset], lpData, iCopy);
	}
}

// S22 IGC_dump.dll sub_10D6B530: WORD length, then at most65535 bytes.
void LuaPacketWriter::WriteText(const char* lpData, size_t iSize)
{
	size_t iLength = (std::min)(iSize, static_cast<size_t>(0xFFFF));

	this->WriteWord(static_cast<WORD>(iLength));

	if (iLength > 0)
	{
		const BYTE* lpBytes = reinterpret_cast<const BYTE*>(lpData);

		this->m_Data.insert(this->m_Data.end(), lpBytes, lpBytes + iLength);
	}
}

// S22 IGC_dump.dll sub_10D6B750: one send only; C1/C2 FA32 or the
// canonical15byte C2 FA31 window header. The transport owns XOR/auth checks.
bool LuaPacketWriter::Send()
{
	if (this->m_bSent)
	{
		return false;
	}

	this->m_bSent = true;

	size_t iHeader = this->m_bWindowUse ? sizeof(PMSG_LUA_WINDOW_USE_SEND) : sizeof(PMSG_LUA_PACKET_SEND);

	if (this->m_bWindowUse == false && iHeader + this->m_Data.size() > 0xFF)
	{
		iHeader = sizeof(PMSG_LUA_PACKET_WIDE_SEND);
	}

	if (this->m_Data.size() > 0xFFFF - iHeader)
	{
		return false;
	}

	std::vector<BYTE> Buffer(iHeader + this->m_Data.size(), 0);

	if (this->m_bWindowUse)
	{
		PMSG_LUA_WINDOW_USE_SEND pMsg{};

		pMsg.header.set(reinterpret_cast<BYTE*>(&pMsg), 0xFA, 0x31, static_cast<int>(Buffer.size()));
		pMsg.wWindowId = this->m_wOpcode;
		pMsg.dwParam = this->m_dwParam;
		pMsg.dwDataLen = static_cast<DWORD>(this->m_Data.size());

		memcpy(Buffer.data(), &pMsg, sizeof(pMsg));
	}
	else if (iHeader == sizeof(PMSG_LUA_PACKET_SEND))
	{
		PMSG_LUA_PACKET_SEND pMsg{};

		pMsg.header.set(reinterpret_cast<BYTE*>(&pMsg), 0xFA, 0x32, static_cast<BYTE>(Buffer.size()));
		pMsg.wOpcode = this->m_wOpcode;

		memcpy(Buffer.data(), &pMsg, sizeof(pMsg));
	}
	else
	{
		PMSG_LUA_PACKET_WIDE_SEND pMsg{};

		pMsg.header.set(reinterpret_cast<BYTE*>(&pMsg), 0xFA, 0x32, static_cast<int>(Buffer.size()));
		pMsg.wOpcode = this->m_wOpcode;

		memcpy(Buffer.data(), &pMsg, sizeof(pMsg));
	}

	if (this->m_Data.empty() == false)
	{
		memcpy(Buffer.data() + iHeader, this->m_Data.data(), this->m_Data.size());
	}

	gProtocolParse.DataSend(Buffer.data(), static_cast<int>(Buffer.size()), 0, 0);
	return true;
}

// Local lifecycle for the native10FB0F08 collection, owned by LuaManager.
CLuaNet::CLuaNet()
{
	this->m_lpLua = NULL;
	this->m_iWindowUseRef = LUA_NOREF;
	this->m_bEnabled = false;

	InitializeCriticalSection(&this->m_QueueLock);
}

// Local lifecycle: refs are released while the containing state is alive.
CLuaNet::~CLuaNet()
{
	this->Reset();

	DeleteCriticalSection(&this->m_QueueLock);
}

// Local state/queue cleanup for native10D6B9C0/10D6BAF0 refs and the
// two queues consumed by10D6A3A0/10D6A6C0. Caller holds the Lua owner lock.
void CLuaNet::Reset()
{
	EnterCriticalSection(&this->m_QueueLock);

	this->m_bEnabled = false;
	this->m_PacketQueue.clear();
	this->m_WindowUseQueue.clear();

	LeaveCriticalSection(&this->m_QueueLock);

	if (this->m_lpLua != NULL)
	{
		for (std::map<WORD, int>::iterator it = this->m_PacketRefs.begin(); it != this->m_PacketRefs.end(); it++)
		{
			luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, it->second);
		}

		luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, this->m_iWindowUseRef);
	}

	this->m_PacketRefs.clear();
	this->m_iWindowUseRef = LUA_NOREF;
	this->m_lpLua = NULL;
}

// S22 IGC_dump.dll sub_10D6B6B0: metatable -> method table and collector.
void CLuaNet::RegisterType(lua_State* lpLua, const char* lpszName, const luaL_Reg* lpMethods, lua_CFunction lpGarbageCollect)
{
	luaL_newmetatable(lpLua, lpszName);
	lua_newtable(lpLua);
	luaL_setfuncs(lpLua, lpMethods, 0);
	lua_setfield(lpLua, -2, "__index");
	lua_pushcfunction(lpLua, lpGarbageCollect);
	lua_setfield(lpLua, -2, "__gc");
	lua_pop(lpLua, 1);
}

// S22 IGC_dump.dll sub_10D6B5F0, method tables10E89C50/10E89CA0.
// Local component closures replace implicit access to the original global.
void CLuaNet::Initialize(lua_State* lpLua)
{
	this->Reset();
	this->m_lpLua = lpLua;

	const luaL_Reg WriterMethods[] =
	{
		{ "byte", CLuaNet::WriteByte },
		{ "word", CLuaNet::WriteWord },
		{ "dword", CLuaNet::WriteDword },
		{ "qword", CLuaNet::WriteQword },
		{ "float", CLuaNet::WriteFloat },
		{ "double", CLuaNet::WriteDouble },
		{ "str", CLuaNet::WriteString },
		{ "text", CLuaNet::WriteText },
		{ "send", CLuaNet::Send },
		{ NULL, NULL },
	};
	const luaL_Reg ReaderMethods[] =
	{
		{ "byte", CLuaNet::ReadByte },
		{ "word", CLuaNet::ReadWord },
		{ "dword", CLuaNet::ReadDword },
		{ "qword", CLuaNet::ReadQword },
		{ "float", CLuaNet::ReadFloat },
		{ "double", CLuaNet::ReadDouble },
		{ "str", CLuaNet::ReadString },
		{ "text", CLuaNet::ReadText },
		{ "remaining", CLuaNet::Remaining },
		{ "seek", CLuaNet::Seek },
		{ NULL, NULL },
	};
	const luaL_Reg NetMethods[] =
	{
		{ "CreatePacket", CLuaNet::CreatePacket },
		{ "OnPacket", CLuaNet::OnPacket },
		{ "WindowUse", CLuaNet::WindowUse },
		{ "OnWindowUse", CLuaNet::OnWindowUse },
		{ NULL, NULL },
	};

	CLuaNet::RegisterType(lpLua, "LuaPacketWriter", WriterMethods, CLuaNet::CollectWriter);
	CLuaNet::RegisterType(lpLua, "LuaPacketReader", ReaderMethods, CLuaNet::CollectReader);
	lua_newtable(lpLua);
	lua_pushlightuserdata(lpLua, this);
	luaL_setfuncs(lpLua, NetMethods, 1);
	lua_setglobal(lpLua, "Net");

	EnterCriticalSection(&this->m_QueueLock);

	this->m_bEnabled = true;

	LeaveCriticalSection(&this->m_QueueLock);
}

// S22 IGC_dump.dll sub_10D6B060 / sub_10D6B1B0: retain received bytes,
// never call Lua from the protocol receiver. FA32 retains opcode+payload.
void CLuaNet::QueuePacket(const BYTE* lpMsg, int iSize)
{
	if (iSize < 4)
	{
		return;
	}

	int iHeader = 0;
	bool bWindowUse = false;

	if (lpMsg[0] == 0xC1 && lpMsg[2] == 0xFA && lpMsg[3] == 0x32 && iSize >= 6)
	{
		iHeader = 4;
	}
	else if (lpMsg[0] == 0xC2 && iSize >= 7 && lpMsg[3] == 0xFA && lpMsg[4] == 0x32)
	{
		iHeader = 5;
	}
	else if (lpMsg[0] == 0xC2 && iSize >= static_cast<int>(sizeof(PMSG_LUA_WINDOW_USE_RECV)) && lpMsg[3] == 0xFA && lpMsg[4] == 0x31)
	{
		bWindowUse = true;
	}
	else
	{
		return;
	}

	EnterCriticalSection(&this->m_QueueLock);

	if (this->m_bEnabled)
	{
		if (bWindowUse)
		{
			this->m_WindowUseQueue.push_back(std::vector<BYTE>(lpMsg, lpMsg + iSize));
		}
		else
		{
			this->m_PacketQueue.push_back(std::vector<BYTE>(lpMsg + iHeader, lpMsg + iSize));
		}
	}

	LeaveCriticalSection(&this->m_QueueLock);
}

// S22 IGC_dump.dll sub_10D4A9B0 ->10D6A3A0 then10D6A6C0: drain
// channel messages first, then window-use messages, with a separate swap
// for each queue. Channel callbacks may enqueue window replies for this same
// tick; requeued channel messages wait. Caller owns the Lua state lock.
void CLuaNet::Process()
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	std::vector<std::vector<BYTE>> Packets;
	std::vector<std::vector<BYTE>> WindowUses;

	EnterCriticalSection(&this->m_QueueLock);

	Packets.swap(this->m_PacketQueue);

	LeaveCriticalSection(&this->m_QueueLock);

	for (size_t i = 0; i < Packets.size(); i++)
	{
		this->DispatchPacket(Packets[i]);
	}

	EnterCriticalSection(&this->m_QueueLock);

	WindowUses.swap(this->m_WindowUseQueue);

	LeaveCriticalSection(&this->m_QueueLock);

	for (size_t i = 0; i < WindowUses.size(); i++)
	{
		this->DispatchWindowUse(WindowUses[i]);
	}
}

// S22 IGC_dump.dll sub_10D6A3A0: opcode selects one handler; its only
// argument is a retained reader over the bytes AFTER the WORD opcode.
void CLuaNet::DispatchPacket(const std::vector<BYTE>& Data)
{
	WORD wOpcode = Data[0] | (Data[1] << 8);
	std::map<WORD, int>::iterator it = this->m_PacketRefs.find(wOpcode);

	if (it == this->m_PacketRefs.end())
	{
		return;
	}

	int iTop = lua_gettop(this->m_lpLua);

	lua_rawgeti(this->m_lpLua, LUA_REGISTRYINDEX, it->second);
	CLuaNet::PushReader(this->m_lpLua, std::make_shared<LuaPacketReader>(Data.data() + 2, Data.size() - 2));
	lua_pcall(this->m_lpLua, 1, 0, 0);
	lua_settop(this->m_lpLua, iTop);
}

// S22 IGC_dump.dll sub_10D6A6C0: clamp signed length to bytes present,
// then callback(id,param,result,reader). Invalid/missing refs consume no Lua.
void CLuaNet::DispatchWindowUse(const std::vector<BYTE>& Data)
{
	if (this->m_iWindowUseRef == LUA_NOREF || this->m_iWindowUseRef == LUA_REFNIL)
	{
		return;
	}

	const PMSG_LUA_WINDOW_USE_RECV* lpMsg = reinterpret_cast<const PMSG_LUA_WINDOW_USE_RECV*>(Data.data());
	int iAvailable = static_cast<int>(Data.size() - sizeof(PMSG_LUA_WINDOW_USE_RECV));
	int iLength = static_cast<int>(lpMsg->dwDataLen);

	if (iLength < 0 || iLength > iAvailable)
	{
		iLength = iAvailable;
	}

	int iTop = lua_gettop(this->m_lpLua);

	lua_rawgeti(this->m_lpLua, LUA_REGISTRYINDEX, this->m_iWindowUseRef);
	lua_pushinteger(this->m_lpLua, lpMsg->wWindowId);
	lua_pushinteger(this->m_lpLua, static_cast<lua_Integer>(lpMsg->dwParam));
	lua_pushinteger(this->m_lpLua, lpMsg->btResult);
	CLuaNet::PushReader(this->m_lpLua, std::make_shared<LuaPacketReader>(Data.data() + sizeof(PMSG_LUA_WINDOW_USE_RECV), iLength));
	lua_pcall(this->m_lpLua, 4, 0, 0);
	lua_settop(this->m_lpLua, iTop);
}

// Local closure accessor for native10D6BD80/10D6BDE0 component bindings.
CLuaNet* CLuaNet::GetOwner(lua_State* lpLua)
{
	return static_cast<CLuaNet*>(lua_touserdata(lpLua, lua_upvalueindex(1)));
}

// Local SDK equivalent of native shared-userdata access sub_10D58C90.
// A manually collected userdata must not retain a dangling shared owner.
LuaPacketReader* CLuaNet::GetReader(lua_State* lpLua)
{
	LUA_PACKET_READER_USERDATA* lpValue = static_cast<LUA_PACKET_READER_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaPacketReader"));

	if (lpValue->Packet.get() == NULL)
	{
		luaL_argerror(lpLua, 1, "packet reader is closed");
		return NULL;
	}

	return lpValue->Packet.get();
}

// Local SDK equivalent of native shared-userdata access sub_10D58C90.
LuaPacketWriter* CLuaNet::GetWriter(lua_State* lpLua)
{
	LUA_PACKET_WRITER_USERDATA* lpValue = static_cast<LUA_PACKET_WRITER_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaPacketWriter"));

	if (lpValue->Packet.get() == NULL)
	{
		luaL_argerror(lpLua, 1, "packet writer is closed");
		return NULL;
	}

	return lpValue->Packet.get();
}

// Local SDK userdata ownership for native sub_10D58D40.
void CLuaNet::PushReader(lua_State* lpLua, std::shared_ptr<LuaPacketReader> Packet)
{
	void* lpStorage = lua_newuserdata(lpLua, sizeof(LUA_PACKET_READER_USERDATA));
	LUA_PACKET_READER_USERDATA* lpValue = new (lpStorage) LUA_PACKET_READER_USERDATA;

	lpValue->Packet = Packet;
	luaL_getmetatable(lpLua, "LuaPacketReader");
	lua_setmetatable(lpLua, -2);
}

// Local SDK userdata ownership for native sub_10D58D40.
void CLuaNet::PushWriter(lua_State* lpLua, std::shared_ptr<LuaPacketWriter> Packet)
{
	void* lpStorage = lua_newuserdata(lpLua, sizeof(LUA_PACKET_WRITER_USERDATA));
	LUA_PACKET_WRITER_USERDATA* lpValue = new (lpStorage) LUA_PACKET_WRITER_USERDATA;

	lpValue->Packet = Packet;
	luaL_getmetatable(lpLua, "LuaPacketWriter");
	lua_setmetatable(lpLua, -2);
}

// S22 IGC_dump.dll sub_10D58DC0: release the shared reader. Local cleanup
// correction: reset also clears the handle, making repeated explicit __gc safe.
int CLuaNet::CollectReader(lua_State* lpLua)
{
	LUA_PACKET_READER_USERDATA* lpValue = static_cast<LUA_PACKET_READER_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaPacketReader"));

	lpValue->Packet.reset();

	return 0;
}

// S22 IGC_dump.dll sub_10D58DC0: release the shared writer; clear its handle.
int CLuaNet::CollectWriter(lua_State* lpLua)
{
	LUA_PACKET_WRITER_USERDATA* lpValue = static_cast<LUA_PACKET_WRITER_USERDATA*>(luaL_checkudata(lpLua, 1, "LuaPacketWriter"));

	lpValue->Packet.reset();

	return 0;
}

// S22 IGC_dump.dll sub_10D6BCC0: Net.CreatePacket(opcode).
int CLuaNet::CreatePacket(lua_State* lpLua)
{
	WORD wOpcode = static_cast<WORD>(luaL_checkinteger(lpLua, 1));

	CLuaNet::PushWriter(lpLua, std::make_shared<LuaPacketWriter>(wOpcode));
	return 1;
}

// S22 IGC_dump.dll sub_10D6BE30: Net.WindowUse(windowId,param=0).
int CLuaNet::WindowUse(lua_State* lpLua)
{
	WORD wWindowId = static_cast<WORD>(luaL_checkinteger(lpLua, 1));
	DWORD dwParam = static_cast<DWORD>(luaL_optinteger(lpLua, 2, 0));

	CLuaNet::PushWriter(lpLua, std::make_shared<LuaPacketWriter>(wWindowId, dwParam, true));
	return 1;
}

// S22 IGC_dump.dll sub_10D6BD80 ->sub_10D6B9C0: one callback per WORD
// opcode. Replacing a callback releases its previous registry reference.
int CLuaNet::OnPacket(lua_State* lpLua)
{
	CLuaNet* lpNet = CLuaNet::GetOwner(lpLua);

	if (lpNet == NULL || lpNet->m_lpLua == NULL)
	{
		return luaL_error(lpLua, "Net is not available in this state");
	}

	WORD wOpcode = static_cast<WORD>(luaL_checkinteger(lpLua, 1));

	if (lua_isfunction(lpLua, 2) == false)
	{
		return luaL_error(lpLua, "Net.OnPacket: second argument must be a function");
	}

	lua_pushvalue(lpLua, 2);

	int iRef = luaL_ref(lpLua, LUA_REGISTRYINDEX);
	std::map<WORD, int>::iterator it = lpNet->m_PacketRefs.find(wOpcode);

	if (it != lpNet->m_PacketRefs.end())
	{
		luaL_unref(lpLua, LUA_REGISTRYINDEX, it->second);
	}

	lpNet->m_PacketRefs[wOpcode] = iRef;
	return 0;
}

// S22 IGC_dump.dll sub_10D6BDE0 ->sub_10D6BAF0: replace one window callback.
int CLuaNet::OnWindowUse(lua_State* lpLua)
{
	CLuaNet* lpNet = CLuaNet::GetOwner(lpLua);

	if (lpNet == NULL || lpNet->m_lpLua == NULL)
	{
		return luaL_error(lpLua, "Net is not available in this state");
	}

	if (lua_isfunction(lpLua, 1) == false)
	{
		return luaL_error(lpLua, "Net.OnWindowUse: argument must be a function");
	}

	lua_pushvalue(lpLua, 1);

	int iRef = luaL_ref(lpLua, LUA_REGISTRYINDEX);

	luaL_unref(lpLua, LUA_REGISTRYINDEX, lpNet->m_iWindowUseRef);
	lpNet->m_iWindowUseRef = iRef;
	return 0;
}

// S22 IGC_dump.dll sub_10D6BF10: LuaPacketReader:byte().
int CLuaNet::ReadByte(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);

	lua_pushinteger(lpLua, lpReader->ReadByte());
	return 1;
}

// S22 IGC_dump.dll sub_10D6C460: LuaPacketReader:word().
int CLuaNet::ReadWord(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);

	lua_pushinteger(lpLua, lpReader->ReadWord());
	return 1;
}

// S22 IGC_dump.dll sub_10D6C000: LuaPacketReader:dword().
int CLuaNet::ReadDword(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);

	lua_pushnumber(lpLua, static_cast<lua_Number>(lpReader->ReadDword()));
	return 1;
}

// S22 IGC_dump.dll sub_10D6C110: LuaPacketReader:qword().
int CLuaNet::ReadQword(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);

	lua_pushnumber(lpLua, static_cast<lua_Number>(lpReader->ReadQword()));
	return 1;
}

// S22 IGC_dump.dll sub_10D6C090: LuaPacketReader:float().
int CLuaNet::ReadFloat(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);

	lua_pushnumber(lpLua, lpReader->ReadFloat());
	return 1;
}

// S22 IGC_dump.dll sub_10D6BF80: LuaPacketReader:double().
int CLuaNet::ReadDouble(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);

	lua_pushnumber(lpLua, lpReader->ReadDouble());
	return 1;
}

// S22 IGC_dump.dll sub_10D6C270: str requires a fixed byte width.
int CLuaNet::ReadString(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);
	int iLength = static_cast<int>(luaL_checkinteger(lpLua, 2));
	std::string strText = lpReader->ReadString(iLength);

	lua_pushlstring(lpLua, strText.data(), strText.size());
	return 1;
}

// S22 IGC_dump.dll sub_10D6C370: text reads a WORD-prefixed byte string.
int CLuaNet::ReadText(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);
	std::string strText = lpReader->ReadText();

	lua_pushlstring(lpLua, strText.data(), strText.size());
	return 1;
}

// S22 IGC_dump.dll sub_10D6C190: remaining byte count.
int CLuaNet::Remaining(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);

	lua_pushinteger(lpLua, static_cast<lua_Integer>(lpReader->Remaining()));
	return 1;
}

// S22 IGC_dump.dll sub_10D6C200: seek has no return value.
int CLuaNet::Seek(lua_State* lpLua)
{
	LuaPacketReader* lpReader = CLuaNet::GetReader(lpLua);
	int iPosition = static_cast<int>(luaL_checkinteger(lpLua, 2));

	lpReader->Seek(iPosition);
	return 0;
}

// S22 IGC_dump.dll sub_10D6C4D0: append scalar and return the writer.
int CLuaNet::WriteByte(lua_State* lpLua)
{
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	lpWriter->WriteByte(static_cast<BYTE>(lua_tointeger(lpLua, 2)));
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6CCD0: append scalar and return the writer.
int CLuaNet::WriteWord(lua_State* lpLua)
{
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	lpWriter->WriteWord(static_cast<WORD>(lua_tointeger(lpLua, 2)));
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6C630: append scalar and return the writer.
int CLuaNet::WriteDword(lua_State* lpLua)
{
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	double dValue = lua_tonumber(lpLua, 2);
	DWORD dwValue = 0xFFFFFFFFu;

	if (dValue > -1.0 && dValue < 4294967296.0)
	{
		dwValue = (dValue < 0.0) ? 0 : static_cast<DWORD>(dValue);
	}

	lpWriter->WriteDword(dwValue);
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6C790: append scalar and return the writer.
int CLuaNet::WriteQword(lua_State* lpLua)
{
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	double dValue = lua_tonumber(lpLua, 2);
	ULONGLONG qwValue = 0x8000000000000000ULL;

	if (dValue >= 0.0 && dValue < 18446744073709551616.0)
	{
		qwValue = static_cast<ULONGLONG>(dValue);
	}
	else if (dValue >= -9223372036854775808.0 && dValue < 0.0)
	{
		LONGLONG iValue = static_cast<LONGLONG>(dValue);
		memcpy(&qwValue, &iValue, sizeof(qwValue));
	}

	lpWriter->WriteQword(qwValue);
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6C6E0: append scalar and return the writer.
int CLuaNet::WriteFloat(lua_State* lpLua)
{
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	lpWriter->WriteFloat(static_cast<float>(lua_tonumber(lpLua, 2)));
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6C580: append scalar and return the writer.
int CLuaNet::WriteDouble(lua_State* lpLua)
{
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	lpWriter->WriteDouble(static_cast<double>(lua_tonumber(lpLua, 2)));
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6C920: str(value,width), retaining binary bytes.
int CLuaNet::WriteString(lua_State* lpLua)
{
	size_t iSize = 0;
	const char* lpData = luaL_checklstring(lpLua, 2, &iSize);
	int iLength = static_cast<int>(luaL_checkinteger(lpLua, 3));
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	lpWriter->WriteString(lpData, iSize, iLength);
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6CAF0: text(value), WORD-prefixed raw bytes.
int CLuaNet::WriteText(lua_State* lpLua)
{
	size_t iSize = 0;
	const char* lpData = luaL_checklstring(lpLua, 2, &iSize);
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	lpWriter->WriteText(lpData, iSize);
	lua_pushvalue(lpLua, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D6C880: send returns a Lua boolean, not the writer.
int CLuaNet::Send(lua_State* lpLua)
{
	LuaPacketWriter* lpWriter = CLuaNet::GetWriter(lpLua);

	lua_pushboolean(lpLua, lpWriter->Send());
	return 1;
}
