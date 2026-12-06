//////////////////////////////////////////////////////////////////////
// ProtocolParse.cpp
#include "stdafx.h"
#include "ProtocolParse.h"
#include "HookManager.h"
#include "EncDec.h"
#include "SessionCryptor.h"
#include "ServerInfo.h"
#include "GameProtocol.h"
#include "AntiHack.h"
#include "ReconnectSystem.h"
#include "CharacterInfo.h"
#include "CameraNew.h"
#include <wincrypt.h>
#pragma comment(lib, "advapi32.lib")

CProtocolParse gProtocolParse;

// dump .data 10EDFC90..10EDFC9C: return addresses of the jmp stubs
static DWORD g_dwConnectReturn = MAIN_CONNECT_RETURN;
static DWORD g_dwSocketOpenReturn = MAIN_SOCKET_OPEN_RETURN;
static DWORD g_dwSocketClose1Return = MAIN_SOCKET_CLOSE1_RETURN;
static DWORD g_dwSocketClose2Return = MAIN_SOCKET_CLOSE2_RETURN;

// dump .rdata 10E8B4C8 / 10E8B4E8: the handshake key is A ^ B (= GS PC key, GS port protocol.cpp g_PlatformHandshakeKey[0])
static const BYTE g_btHandshakeKeyA[PROTOCOL_HANDSHAKE_SIZE] =
{
	0x29, 0x68, 0x01, 0x52, 0x39, 0xF4, 0xA9, 0x1E, 0xC9, 0x86, 0x51, 0x8C, 0x05, 0xB4, 0x65, 0x2E,
	0xE1, 0x4E, 0x13, 0xC2, 0xBD, 0x72, 0x3F, 0xEA, 0x49, 0x96, 0x3B, 0xA0, 0x75, 0xCA, 0x1F, 0x84,
};

static const BYTE g_btHandshakeKeyB[PROTOCOL_HANDSHAKE_SIZE] =
{
	0x55, 0x55, 0xAF, 0x4D, 0x59, 0x45, 0x4B, 0x4D, 0x5D, 0x43, 0x57, 0x5B, 0x4D, 0x4D, 0x4F, 0x45,
	0x5D, 0x43, 0x4D, 0x4D, 0x5D, 0x43, 0x4D, 0x49, 0x5D, 0x43, 0x5D, 0x57, 0x5D, 0x43, 0x55, 0x4F,
};

static void ProtocolParseOnConnect()
{
	CProtocolParse::OnConnect();
}

static void __stdcall ProtocolParseOnSocketOpen(int iSocket)
{
	CProtocolParse::OnSocketOpen(iSocket);
}

static void __stdcall ProtocolParseOnSocketClose(int iSocket)
{
	CProtocolParse::OnSocketClose(iSocket);
}

// dump 10D7D840: from 0xFC72B1 (connect), replays its first 5 bytes
static void __declspec(naked) ConnectStub()
{
	__asm
	{
		PUSHAD;
		PUSHFD;
		CALL ProtocolParseOnConnect;
		POPFD;
		POPAD;
		PUSH EBP;
		MOV EBP, ESP;
		PUSH ECX;
		PUSH EBX;
		JMP DWORD PTR DS:[g_dwConnectReturn];
	}
}

// dump 10D7DAC0: from 0x1048554, the CWsctlc of the main is at [ebp-0x18], its SOCKET at +0x0C
static void __declspec(naked) SocketOpenStub()
{
	__asm
	{
		PUSHAD;
		PUSHFD;
		MOV EAX, DWORD PTR SS:[EBP - 0x18];
		MOV EDX, DWORD PTR DS:[EAX + 0x0C];
		PUSH EDX;
		CALL ProtocolParseOnSocketOpen;
		POPFD;
		POPAD;
		JMP DWORD PTR DS:[g_dwSocketOpenReturn];
	}
}

// dump 10D7D820: from 0x10483AC, the CWsctlc of the main is at [ebp-4]
static void __declspec(naked) SocketClose1Stub()
{
	__asm
	{
		PUSHAD;
		PUSHFD;
		MOV EAX, DWORD PTR SS:[EBP - 4];
		MOV EDX, DWORD PTR DS:[EAX + 0x0C];
		PUSH EDX;
		CALL ProtocolParseOnSocketClose;
		POPFD;
		POPAD;
		JMP DWORD PTR DS:[g_dwSocketClose1Return];
	}
}

// dump 10D7D800: from 0x10483F5, the CWsctlc of the main is at [ebp-4]
static void __declspec(naked) SocketClose2Stub()
{
	__asm
	{
		PUSHAD;
		PUSHFD;
		MOV EAX, DWORD PTR SS:[EBP - 4];
		MOV EDX, DWORD PTR DS:[EAX + 0x0C];
		PUSH EDX;
		CALL ProtocolParseOnSocketClose;
		POPFD;
		POPAD;
		JMP DWORD PTR DS:[g_dwSocketClose2Return];
	}
}

CProtocolParse::CProtocolParse()
{
	this->m_bAuthorized = false;
	this->m_bHandshake = false;
	memset(this->m_btHandshakeNonce, 0, sizeof(this->m_btHandshakeNonce));
	this->m_iPlatform = 0;
	this->m_lpSendRaw = NULL;
	this->m_dwConnect = 0;
	this->m_lpCloseSocket = NULL;
	this->m_lpExtractPacket = NULL;
	this->m_lpProtocolCore = NULL;
	this->m_lpProtocolCore2 = NULL;
}

// dump 10D7D260
CProtocolParse::~CProtocolParse()
{
}

// dump 10D7D720
void CProtocolParse::Init()
{
	this->m_lpSendRaw = (tMainSendRaw)MAIN_SEND_RAW;
	this->m_dwConnect = MAIN_CONNECT;
	this->m_lpCloseSocket = (tMainCloseSocket)MAIN_CLOSE_SOCKET;
	this->m_lpExtractPacket = (tMainExtractPacket)MAIN_EXTRACT_PACKET;
	this->m_lpProtocolCore = (tMainProtocolCore)MAIN_PROTOCOL_CORE;
	this->m_lpProtocolCore2 = (tMainProtocolCore2)MAIN_PROTOCOL_CORE2;

	SetOp(MAIN_CONNECT, ASM_JMP, (DWORD)&ConnectStub);
	SetOp(MAIN_PARSE_PACKET, ASM_JMP, (DWORD)&CProtocolParse::RecvParse);
	SetOp(MAIN_SEND_PACKET, ASM_JMP, (DWORD)&CProtocolParse::SendPacket);
	SetOp(MAIN_SOCKET_OPEN, ASM_JMP, (DWORD)&SocketOpenStub);
	SetOp(MAIN_SOCKET_CLOSE1, ASM_JMP, (DWORD)&SocketClose1Stub);
	SetOp(MAIN_SOCKET_CLOSE2, ASM_JMP, (DWORD)&SocketClose2Stub);
}

// dump 10D7D660
int CProtocolParse::GetSocket()
{
	return *(int*)(*(DWORD*)(MAIN_SOCKET_OBJECT) + 0x0C);
}

// dump 10D7DCE0
void CProtocolParse::SetSocket(int iSocket)
{
	*(int*)(*(DWORD*)(MAIN_SOCKET_OBJECT) + 0x0C) = iSocket;
}

// dump 10D7DC20
void CProtocolParse::OpenSessions(int iSocket)
{
	g_SendSessionCryptor.Open(iSocket);
	g_RecvSessionCryptor.Open(iSocket);
}

// dump 10D7D2B0
void CProtocolParse::CloseSessions(int iSocket)
{
	g_SendSessionCryptor.Close(iSocket);
	g_RecvSessionCryptor.Close(iSocket);
}

// dump 10D7D290
void CProtocolParse::CloseSessions()
{
	int iSocket = GetSocket();

	g_RecvSessionCryptor.Close(iSocket);
	g_SendSessionCryptor.Close(iSocket);
}

// dump 10D7D840
void CProtocolParse::OnConnect()
{
	*(BYTE*)(MAIN_PACKET_SERIAL_RECV) = 0;
	*(BYTE*)(MAIN_PACKET_SERIAL_SEND) = 0;
	gProtocolParse.m_bHandshake = false;
	gProtocolParse.m_bAuthorized = false;
}

// dump 10D7DAC0 -> 10D7DC20
void CProtocolParse::OnSocketOpen(int iSocket)
{
	OpenSessions(iSocket);
}

// dump 10D7D820 / 10D7D800 -> 10D7D2B0
void CProtocolParse::OnSocketClose(int iSocket)
{
	CloseSessions(iSocket);
}

// dump 10D7D7D0: packets the client may send before C1 90:02
bool CProtocolParse::IsPreAuthPacket(BYTE btHead, BYTE btSub)
{
	if (btHead == 0xF4)
	{
		return true;
	}

	if (btHead == 0xFA)
	{
		return btSub == 0xE3;
	}

	return btHead == 0xFB;
}

// Local frame-boundary validation. The main provides a complete extracted packet;
// the physical size supplied by SDK callers must still agree with its header.
static bool IsCompletePlainPacket(const BYTE* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < 3 || iSize > 0xFFFF)
	{
		return false;
	}

	if (lpMsg[0] == 0xC1)
	{
		return lpMsg[1] == iSize;
	}

	return lpMsg[0] == 0xC2 && iSize >= 4 && MAKEWORD(lpMsg[2], lpMsg[1]) == iSize;
}

// dump 10D7D480
void CProtocolParse::DataSend(BYTE* lpMsg, int iSize, int iEnc, int iC4)
{
	if (IsCompletePlainPacket(lpMsg, iSize) == false)
	{
		return;
	}

	BYTE btHead = 0xFF;
	BYTE btSub = 0xFF;

	if (lpMsg[0] == 0xC1)
	{
		btHead = lpMsg[2];
		btSub = (iSize > 3) ? lpMsg[3] : 0xFF;
	}
	else if (lpMsg[0] == 0xC2)
	{
		btHead = lpMsg[3];
		btSub = (iSize > 4) ? lpMsg[4] : 0xFF;
	}

	if (this->m_bHandshake == false && btHead != 0xF4 && btHead != 0xFB)
	{
		return;
	}

	if (this->m_bAuthorized == false && IsPreAuthPacket(btHead, btSub) == false)
	{
		return;
	}

	if (lpMsg[0] == 0xC1)
	{
		if (lpMsg[2] != 0xF4)
		{
			g_EncDec.EncXor32(&lpMsg[3], 3, iSize - 3);
		}
	}
	else if (lpMsg[0] == 0xC2 && lpMsg[3] != 0xF4)
	{
		g_EncDec.EncXor32(&lpMsg[4], 4, iSize - 4);
	}

	if (iEnc != 1)
	{
		this->m_lpSendRaw(*(DWORD*)(MAIN_SOCKET_OBJECT), lpMsg, iSize);
		return;
	}

	if (iC4 != 0)
	{
		lpMsg[0] = 0xC2;
	}

	// the serial replaces the size byte (C1 +1 / C2 +2), the encrypted text is [serial][head][body]
	int iHeader = (lpMsg[0] != 0xC1) ? 2 : 1;

	lpMsg[iHeader] = *(BYTE*)(MAIN_PACKET_SERIAL_SEND);
	(*(BYTE*)(MAIN_PACKET_SERIAL_SEND))++;

	BYTE* lpPlain = &lpMsg[iHeader];
	int iPlain = iSize - iHeader;

	int iEncSize = g_SendSessionCryptor.Encrypt(GetSocket(), NULL, lpPlain, iPlain);

	if (iEncSize <= 0 || iEncSize > PROTOCOL_MAX_PACKET_SIZE - 3)
	{
		return;
	}

	BYTE btSend[PROTOCOL_MAX_PACKET_SIZE];
	int iSend;

	if (iEncSize > 0xFF - 2 || iC4 != 0)
	{
		btSend[0] = 0xC4;
		btSend[1] = HIBYTE(iEncSize + 3);
		btSend[2] = LOBYTE(iEncSize + 3);

		if (g_SendSessionCryptor.Encrypt(GetSocket(), &btSend[3], lpPlain, iPlain) != iEncSize)
		{
			return;
		}

		iSend = iEncSize + 3;
	}
	else
	{
		btSend[0] = 0xC3;
		btSend[1] = iEncSize + 2;

		if (g_SendSessionCryptor.Encrypt(GetSocket(), &btSend[2], lpPlain, iPlain) != iEncSize)
		{
			return;
		}

		iSend = iEncSize + 2;
	}

	this->m_lpSendRaw(*(DWORD*)(MAIN_SOCKET_OBJECT), btSend, iSend);
}

// dump 10D7DAE0 (jmp from the main SendPacket 0xAC9E55). Technical adaptation: the dump returns with a plain ret
// (or the ret 10h of the tail-called 10D7D480) and relies on the ebp frame of its only caller (0xAC9D1D); the port
// is __stdcall like the original SendPacket of the main (ret 10h) on every path.
void __stdcall CProtocolParse::SendPacket(BYTE* lpMsg, int iSize, int iEnc, int iC4)
{
	if (IsCompletePlainPacket(lpMsg, iSize) == false)
	{
		return;
	}

	// the main XORs the packet before SendPacket: undo it to read the packet, DataSend applies it again
	if (lpMsg[0] == 0xC1)
	{
		if (lpMsg[2] != 0xF4)
		{
			g_EncDec.DecXor32(&lpMsg[3], 3, iSize - 3);
		}
	}
	else if (lpMsg[0] == 0xC2 && lpMsg[3] != 0xF4)
	{
		g_EncDec.DecXor32(&lpMsg[4], 4, iSize - 4);
	}

	if (lpMsg[0] == 0xC1)
	{
		if (iSize > 3 && lpMsg[2] == 0xF4 && lpMsg[3] != 0x3D && g_ServerInfo.GetLauncher() == true)
		{
			gGameProtocol.CGSendProcessId();
		}

		if (iSize < 4)
		{
			gProtocolParse.DataSend(lpMsg, iSize, iEnc, iC4);
			return;
		}

		switch (lpMsg[2])
		{
			case 0xF3:
				if (lpMsg[3] == 0x03)
				{
					if (iSize < (int)sizeof(PMSG_IDPASS_MAIN))
					{
						return;
					}

					gGameProtocol.CGJoinIdPassRequest((PMSG_IDPASS_MAIN*)lpMsg);
					return;
				}
				break;

			case 0xF7:
				if (lpMsg[3] == 0x01)
				{
					if (iSize < (int)sizeof(PMSG_REQ_MAPSERVERAUTH_MAIN))
					{
						return;
					}

					gGameProtocol.CGReqMapSvrAuth((PMSG_REQ_MAPSERVERAUTH_MAIN*)lpMsg);
					return;
				}
				break;

			case 0xB0:
				if (iSize < (int)sizeof(PMSG_CLIENTTIME_MAIN))
				{
					return;
				}

				gGameProtocol.CGLiveClient((PMSG_CLIENTTIME_MAIN*)lpMsg);
				return;

			case 0x10:
				if (iSize < 7)
				{
					return;
				}

				gGameProtocol.CGAttack((PMSG_ATTACK*)lpMsg);
				return;

			case 0x50:
				if (iSize < 7)
				{
					return;
				}

				gCharacterInfo.SetPacket50Value(lpMsg);	// dump 10D77980, then the packet is sent
				break;

			case 0xB7:
				if (lpMsg[3] == 0x15)
				{
					if (iSize < (int)sizeof(PMSG_REQ_CHARACTER_JOIN))
					{
						return;
					}

					gReconnectSystem.SaveCharacterJoin(lpMsg);	// dump 10D77800, then the packet is sent
				}
				else if (lpMsg[3] == 0x31)
				{
					if (gCameraNew.IsKeepPosition() == false)	// dump 10D7DBF1
					{
						gCameraNew.ResetView();	// dump 10D7DBFF, then the packet is sent
					}
				}
				break;

			case 0xBF:
				if (lpMsg[3] == 0x0D)
				{
					gGameProtocol.CGSendBF0D();
					return;
				}
				break;
		}
	}

	gProtocolParse.DataSend(lpMsg, iSize, iEnc, iC4);
}

// S22 sub_10D7D870; local corrections preserve complete C1/C2 lengths and reject failed/short frames before dispatch.
void __cdecl CProtocolParse::RecvParse(void* lpStream, int iMode, int iArg)
{
	BYTE btDec[PROTOCOL_MAX_PACKET_SIZE];
	BYTE* lpMsg;

	while ((lpMsg = gProtocolParse.m_lpExtractPacket(lpStream)) != NULL)
	{
		BYTE btHead = 0;
		int iSize = 0;
		int iEnc = 0;

		if (lpMsg[0] == 0xC1)
		{
			iSize = lpMsg[1];

			if (iSize < 3)
			{
				continue;
			}

			btHead = lpMsg[2];
		}
		else if (lpMsg[0] == 0xC2)
		{
			iSize = MAKEWORD(lpMsg[2], lpMsg[1]);

			if (iSize < 4)
			{
				continue;
			}

			btHead = lpMsg[3];
		}
		else if (lpMsg[0] == 0xC3 || lpMsg[0] == 0xC4)
		{
			bool bLongHeader = lpMsg[0] == 0xC4;
			int iWireHeader = bLongHeader ? 3 : 2;
			int iPlainHeader = bLongHeader ? 2 : 1;
			iSize = bLongHeader ? MAKEWORD(lpMsg[2], lpMsg[1]) : lpMsg[1];

			if (iSize <= iWireHeader || iSize > PROTOCOL_MAX_PACKET_SIZE)
			{
				continue;
			}

			int iDec = g_RecvSessionCryptor.Decrypt(GetSocket(), &btDec[iPlainHeader], &lpMsg[iWireHeader], iSize - iWireHeader);

			// Decrypt returns [serial, head, body] bytes, not the rebuilt C1/C2
			// frame length. Failure must never reuse a preceding packet's head.
			if (iDec < 2 || iDec > PROTOCOL_MAX_PACKET_SIZE - iPlainHeader || (bLongHeader == false && iDec > 0xFF - 1))
			{
				continue;
			}

			BYTE btSerial = btDec[iPlainHeader];

			if (*(BYTE*)(MAIN_PACKET_SERIAL_RECV) != btSerial)
			{
				gAntiHack.SendReport(50000);
				continue;
			}

			(*(BYTE*)(MAIN_PACKET_SERIAL_RECV))++;
			iSize = iDec + iPlainHeader;
			btHead = btDec[iPlainHeader + 1];

			if (bLongHeader)
			{
				btDec[0] = 0xC2;
				btDec[1] = HIBYTE(iSize);
				btDec[2] = LOBYTE(iSize);
			}
			else
			{
				btDec[0] = 0xC1;
				btDec[1] = (BYTE)iSize;
			}

			lpMsg = btDec;
			iEnc = 1;
		}
		else
		{
			continue;
		}

		if (gProtocolParse.m_bHandshake == false && btHead != 0xF4)
		{
			if (gProtocolParse.CheckHandshake(lpMsg, iSize) == true)
			{
				gProtocolParse.m_bHandshake = true;
				gReconnectSystem.OnHandshake();
				continue;
			}

			gProtocolParse.CloseSessions();
			continue;
		}

		if (iMode == 1)
		{
			gProtocolParse.m_lpProtocolCore2(iArg, btHead, lpMsg, iSize, iEnc);
			continue;
		}

		if (btHead == 0x90 && lpMsg[0] == 0xC1 && iSize >= 4 && lpMsg[3] == 0x02)
		{
			gProtocolParse.m_bAuthorized = true;
		}

		if (gGameProtocol.ProtocolCorePre(lpMsg, btHead, iSize, iEnc) == true)
		{
			gProtocolParse.m_lpProtocolCore(btHead, lpMsg, iSize, iEnc);
			gGameProtocol.ProtocolCorePost(lpMsg, btHead, iSize, iEnc);
		}
	}
}

// dump 10D7D6E0: the first packet of a server must be C1 FB with the 32 byte nonce
bool CProtocolParse::CheckHandshake(BYTE* lpMsg, int iSize)
{
	if (IsCompletePlainPacket(lpMsg, iSize) == false || iSize < (int)sizeof(PMSG_PLATFORM_HANDSHAKE) || lpMsg[0] != 0xC1 || lpMsg[2] != 0xFB)
	{
		return false;
	}

	memcpy(this->m_btHandshakeNonce, ((PMSG_PLATFORM_HANDSHAKE*)lpMsg)->Nonce, sizeof(this->m_btHandshakeNonce));

	return this->SendHandshake();
}

// dump 10D7D670
void CProtocolParse::GetHandshakeKey(BYTE* lpKey)
{
	for (int i = 0; i < PROTOCOL_HANDSHAKE_SIZE; i++)
	{
		lpKey[i] = g_btHandshakeKeyB[i] ^ g_btHandshakeKeyA[i];
	}
}

// dump 10D7D2D0: HMAC-SHA256 with the CryptoAPI (PROV_RSA_AES, plain text key blob imported as CRYPT_IPSEC_HMAC_KEY)
bool CProtocolParse::CalcHandshakeHmac(const BYTE* lpKey, int iKeyLen, const BYTE* lpData, int iDataLen, BYTE* lpOut, int iOutLen)
{
	struct
	{
		BLOBHEADER hdr;
		DWORD dwKeySize;
		BYTE btKey[0x40];
	} KeyBlob;

	memset(&KeyBlob, 0, sizeof(KeyBlob));

	KeyBlob.hdr.bType = PLAINTEXTKEYBLOB;
	KeyBlob.hdr.bVersion = CUR_BLOB_VERSION;
	KeyBlob.hdr.aiKeyAlg = CALG_RC2;
	KeyBlob.dwKeySize = iKeyLen;
	memcpy(KeyBlob.btKey, lpKey, iKeyLen);

	HCRYPTPROV hProv = NULL;
	HCRYPTKEY hKey = NULL;
	HCRYPTHASH hHash = NULL;
	bool bResult = false;

	if (CryptAcquireContextA(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT) != FALSE)
	{
		if (CryptImportKey(hProv, (BYTE*)&KeyBlob, sizeof(BLOBHEADER) + sizeof(DWORD) + iKeyLen, NULL, CRYPT_IPSEC_HMAC_KEY, &hKey) != FALSE)
		{
			if (CryptCreateHash(hProv, CALG_HMAC, hKey, 0, &hHash) != FALSE)
			{
				HMAC_INFO HmacInfo;

				memset(&HmacInfo, 0, sizeof(HmacInfo));
				HmacInfo.HashAlgid = CALG_SHA_256;

				if (CryptSetHashParam(hHash, HP_HMAC_INFO, (BYTE*)&HmacInfo, 0) != FALSE)
				{
					if (CryptHashData(hHash, lpData, iDataLen, 0) != FALSE)
					{
						DWORD dwOutLen = iOutLen;

						bResult = CryptGetHashParam(hHash, HP_HASHVAL, lpOut, &dwOutLen, 0) != FALSE;
					}
				}
			}
		}
	}

	if (hHash != NULL)
	{
		CryptDestroyHash(hHash);
	}

	if (hKey != NULL)
	{
		CryptDestroyKey(hKey);
	}

	if (hProv != NULL)
	{
		CryptReleaseContext(hProv, 0);
	}

	return bResult;
}

// dump 10D7DC40
bool CProtocolParse::SendHandshake()
{
	BYTE btKey[PROTOCOL_HANDSHAKE_SIZE];
	BYTE btHmac[PROTOCOL_HANDSHAKE_SIZE];

	memset(btHmac, 0, sizeof(btHmac));

	GetHandshakeKey(btKey);
	if (CalcHandshakeHmac(btKey, sizeof(btKey), this->m_btHandshakeNonce, sizeof(this->m_btHandshakeNonce), btHmac, sizeof(btHmac)) == false)
	{
		return false;
	}

	this->m_iPlatform = 0;

	PMSG_REQ_PLATFORM_HANDSHAKE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFB, sizeof(pMsg));

	pMsg.Platform = 0;
	memcpy(pMsg.Hmac, btHmac, sizeof(pMsg.Hmac));
	memcpy(pMsg.Version, g_ServerInfo.GetVersion(), sizeof(pMsg.Version));

	this->DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
	return true;
}
