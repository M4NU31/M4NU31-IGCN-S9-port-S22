//////////////////////////////////////////////////////////////////////
// ProtocolParse.h
// S22 network layer of the client, dump IGC.dll 22.1.1.0 T4: RTTI CProtocolParse (vftable 10E8B4C4), global object 10FDAE98.
// Replaces the 9.5 giocp.cpp (SendPacket / ParsePacket hooks), PacketEncrypt.cpp and DataSendProtocolCore.cpp.
//
// - The main SendPacket (0xAC9E55) and the receive parser (0xFCDAA8) jump into the DLL.
// - C3/C4: CSessionCryptor per socket (SessionCryptor.h) instead of the main 0x7341784 / 0x73417A4 engines; the socket
//   open / close hooks of the main open and close the DLL sessions instead of the main ones.
// - Platform handshake: the first packet of a GS is C1 FB (32 byte nonce); the client answers HMAC-SHA256(key, nonce).
//   Until then only F4 / FB packets can be sent, until C1 90:02 is received only F4 / FA:E3 / FB.
// - Every packet but F4 carries the client XOR filter (CEncDec, EncDec.h).
//////////////////////////////////////////////////////////////////////

#ifndef PROTOCOLPARSE_H
#define PROTOCOLPARSE_H

// main.exe (main_dump_SCY.exe, timestamp 6AA8BAF3)
#define MAIN_SOCKET_OBJECT			0x0205DFE8	// CWsctlc* of the main, SOCKET at +0x0C
#define MAIN_PACKET_SERIAL_SEND		0x0733D5A3	// BYTE g_byPacketSerialSend
#define MAIN_PACKET_SERIAL_RECV		0x0733D5C3	// BYTE g_byPacketSerialRecv
#define MAIN_SEND_PACKET			0x00AC9E55	// SendPacket(buf, len, enc, c4) -> CProtocolParse::SendPacket
#define MAIN_SEND_RAW				0x00ACA1A0	// CWsctlc::sSend(buf, len) (__thiscall)
#define MAIN_CONNECT				0x00FC72B1	// connect to a server (host, port...)
#define MAIN_CONNECT_RETURN			0x00FC72B6	// after the 5 replayed bytes (push ebp / mov ebp, esp / push ecx / push ebx)
#define MAIN_CLOSE_SOCKET			0x010482E7	// CWsctlc::Close
#define MAIN_SOCKET_OPEN			0x01048554	// CWsctlc: the main opens its C3/C4 engines for the new socket here
#define MAIN_SOCKET_OPEN_RETURN		0x0104856E
#define MAIN_SOCKET_CLOSE1			0x010483AC	// CWsctlc: the main closes its C3/C4 engines here (two paths)
#define MAIN_SOCKET_CLOSE1_RETURN	0x010483C6
#define MAIN_SOCKET_CLOSE2			0x010483F5
#define MAIN_SOCKET_CLOSE2_RETURN	0x0104840F
#define MAIN_PARSE_PACKET			0x00FCDAA8	// receive parser (stream, mode, arg) -> CProtocolParse::RecvParse
#define MAIN_EXTRACT_PACKET			0x010489A6	// CStreamPacketEngine::ExtractPacket (__thiscall), next packet or NULL
#define MAIN_PROTOCOL_CORE			0x0103F737	// ProtocolCore(head, buf, len, enc)
#define MAIN_PROTOCOL_CORE2			0x0103F6C2	// ProtocolCore of the second mode (arg, head, buf, len, enc)

#define PROTOCOL_MAX_PACKET_SIZE	7024	// dump 10D7D480 (encrypted size + 3 accepted up to 7024)
#define PROTOCOL_HANDSHAKE_SIZE		32		// nonce / HMAC-SHA256 length

typedef int (__thiscall * tMainSendRaw)(DWORD dwSocketObject, BYTE* lpMsg, int iSize);
typedef void (__thiscall * tMainCloseSocket)(DWORD dwSocketObject);
typedef BYTE* (__thiscall * tMainExtractPacket)(void* lpStream);
typedef int (__cdecl * tMainProtocolCore)(BYTE btHead, BYTE* lpMsg, int iSize, int iEnc);
typedef int (__cdecl * tMainProtocolCore2)(int iArg, BYTE btHead, BYTE* lpMsg, int iSize, int iEnc);

class CProtocolParse
{
public:
	CProtocolParse();
	virtual ~CProtocolParse();	// dump 10D7D260

	void Init();	// dump 10D7D720

	void DataSend(BYTE* lpMsg, int iSize, int iEnc, int iC4);	// dump 10D7D480
	void CloseSessions();		// dump 10D7D290: the C3/C4 sessions of the current socket

	static int GetSocket();		// dump 10D7D660
	static void SetSocket(int iSocket);	// dump 10D7DCE0

	static void OpenSessions(int iSocket);	// dump 10D7DC20
	static void CloseSessions(int iSocket);	// dump 10D7D2B0

	bool IsHandshake() { return this->m_bHandshake; }
	bool IsAuthorized() { return this->m_bAuthorized; }
	int GetPlatform() { return this->m_iPlatform; }

	// main hooks
	static void __stdcall SendPacket(BYTE* lpMsg, int iSize, int iEnc, int iC4);	// dump 10D7DAE0
	static void __cdecl RecvParse(void* lpStream, int iMode, int iArg);			// dump 10D7D870
	static void OnConnect();	// dump 10D7D840 (+ jmp stub)
	static void OnSocketOpen(int iSocket);	// dump 10D7DAC0 (pushad stub) -> 10D7DC20
	static void OnSocketClose(int iSocket);	// dump 10D7D820 / 10D7D800 (pushad stubs) -> 10D7D2B0

private:
	static bool IsPreAuthPacket(BYTE btHead, BYTE btSub);	// dump 10D7D7D0
	bool CheckHandshake(BYTE* lpMsg, int iSize);			// dump 10D7D6E0
	bool SendHandshake();									// dump 10D7DC40
	static void GetHandshakeKey(BYTE* lpKey);				// dump 10D7D670
	static bool CalcHandshakeHmac(const BYTE* lpKey, int iKeyLen, const BYTE* lpData, int iDataLen, BYTE* lpOut, int iOutLen);	// dump 10D7D2D0

public:
	bool m_bAuthorized;									// +0x04 C1 90:02 received (10FDAE9C)
	bool m_bHandshake;									// +0x05 FB handshake done (10FDAE9D)
	BYTE m_btHandshakeNonce[PROTOCOL_HANDSHAKE_SIZE];	// +0x06 nonce of the S2C FB
	int m_iPlatform;									// +0x28 0 = PC after the FB handshake, -1 on reconnect (F7:01 +0x4C)
	tMainSendRaw m_lpSendRaw;							// +0x2C 0xACA1A0
	DWORD m_dwConnect;									// +0x30 0xFC72B1
	tMainCloseSocket m_lpCloseSocket;					// +0x34 0x10482E7
	tMainExtractPacket m_lpExtractPacket;				// +0x38 0x10489A6
	tMainProtocolCore m_lpProtocolCore;					// +0x3C 0x103F737
	tMainProtocolCore2 m_lpProtocolCore2;				// +0x40 0x103F6C2
};

extern CProtocolParse gProtocolParse;	// dump 10FDAE98

#endif
