//////////////////////////////////////////////////////////////////////
// wsJoinServerCli.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------

// GS-N 0.99.60T Status : Completed
//	GS-N	1.00.18	JPN	0x0048D170	-	Completed

#include "stdafx.h"
#include "wsJoinServerCli.h"
#include "TLog.h"
#include "prodef.h"

// S22 IGC.GameServer_R_dump.exe sub_1406B0E50: the server type (+0x190038) starts at 0. The dump client has no RSA / auth
// protocol mode (the IGC auth server link is its own TLS class, wsAuthServerCli)
wsJoinServerCli::wsJoinServerCli()
{
	this->m_iServerType = 0;
}

wsJoinServerCli::~wsJoinServerCli()
{
	return;
}

// S22 IGC.GameServer_R_dump.exe sub_1406B0ED0: protocol core (+0x190040) and server type (+0x190038), the type only shows in the
// DataRecv logs and makes a zero size packet close the ExDataServer link (3, ExDataServerConnect 1403FE864..1403FE878)
BOOL wsJoinServerCli::SetProtocolCore(WsProtocolCore pc, int iServerType)
{
	this->m_iServerType = iServerType;
	this->wsProtocolCore = pc;
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406B0EF0: existing backend TCP connect.
// Local correction: a successful new connection starts with an empty receive buffer, so a partial frame retained by Close from the previous peer cannot prefix its first reply.
BOOL wsJoinServerCli::Connect(LPSTR ip_addr, WORD port, DWORD WinMsgNum)
{
	hostent* host;
	sockaddr_in addr;
	int nResult;

	host = 0;

	if ( this->m_hWnd  == 0 )
	{
		g_Log.Add("Connect Error %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	addr.sin_family = AF_INET;
	addr.sin_port =  htons(port);

	addr.sin_addr.S_un.S_addr = inet_addr(ip_addr);

	if ( addr.sin_addr.S_un.S_addr == -1 )
	{
		host = gethostbyname(ip_addr);
		if ( host == 0 )
		{
			g_Log.Add("server name not found [%s]", ip_addr);
			return FALSE;
		}

		memcpy(&addr.sin_addr.S_un.S_addr, *host->h_addr_list  , host->h_length  );
	}

	// dump 1406B0FB0..1406B0FD4: 80 KB socket send buffer before connecting
	int iSendBufSize = 81920;
	setsockopt(this->m_socket, SOL_SOCKET, SO_SNDBUF, (const char *)&iSendBufSize, sizeof(iSendBufSize));

	nResult=connect(this->m_socket, (sockaddr*)&addr, 16);

	if (nResult== -1)
	{
		int iError = WSAGetLastError();

		if (iError != WSAEWOULDBLOCK)
		{
			this->Close(this->m_socket );
			return FALSE;
		}
	}

	nResult=WSAAsyncSelect(this->m_socket, this->m_hWnd , WinMsgNum, FD_READ|FD_WRITE|FD_CLOSE);

	if ( nResult == -1 )
	{
		closesocket(this->m_socket );
		g_Log.Add("Client WSAAsyncSelect error %d", WSAGetLastError());
		return FALSE;
	}
	this->m_SendBufLen=0;
	this->m_RecvBufLen = 0;
	this->SetConnect(TRUE);

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406B1090: while data waits for FD_WRITE the packet is queued behind it; otherwise it is sent
// and whatever send() does not take (WSAEWOULDBLOCK or 0) is kept at the start of the buffer for FD_WRITE
BOOL wsJoinServerCli::DataSend(PCHAR buf, int len)
{
	if ( len <= 0 )
	{
		return FALSE;
	}

	if ( this->m_socket == INVALID_SOCKET )
	{
		return FALSE;
	}

	if ( this->m_SendBufLen > 0 )
	{
		if ( (this->m_SendBufLen + len) < MAX_WS_BUF_LEN )
		{
			memcpy(&this->m_SendBuf[this->m_SendBufLen], buf, len);
			this->m_SendBufLen += len;
			return TRUE;
		}

		g_Log.Add("Error wsJoinServerCli DataSend m_SendBufLen+len > MAX_JOINSENDBUFSIZE");
		this->Close();
		return FALSE;
	}

	int nDx = 0;
	int nLeft = len;

	while ( true )
	{
		int nResult = send(this->m_socket, &buf[nDx], nLeft, 0);

		if ( nResult == SOCKET_ERROR )
		{
			if ( WSAGetLastError() != WSAEWOULDBLOCK )
			{
				g_Log.Add("error-L3 : %d (%s %d)", WSAGetLastError(), __FILE__, __LINE__);
				this->Close(this->m_socket);
				return FALSE;
			}

			break;
		}

		if ( nResult <= 0 )
		{
			break;
		}

		nDx += nResult;
		nLeft -= nResult;

		if ( nLeft <= 0 )
		{
			return TRUE;
		}
	}

	// local guard: the dump copies the rest without checking it fits the send buffer
	if ( nLeft > MAX_WS_BUF_LEN )
	{
		g_Log.Add("Error wsJoinServerCli DataSend m_SendBufLen+len > MAX_JOINSENDBUFSIZE");
		this->Close();
		return FALSE;
	}

	memcpy(this->m_SendBuf, &buf[nDx], nLeft);
	this->m_SendBufLen = nLeft;

	g_Log.Add("error-L3 : Copy1 : nLeft:%d len:%d nDx:%d", nLeft, nLeft, nDx);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406B1220: sends the queued data from the start of the buffer; what went out is removed and
// the rest moved down (WSAEWOULDBLOCK / 0 wait for the next FD_WRITE); a send error empties the buffer and closes the socket
BOOL wsJoinServerCli::FDWRITE_MsgDataSend()
{
	int nDx = 0;

	if ( this->m_SendBufLen <= 0 )
	{
		return TRUE;
	}

	while ( true )
	{
		int nResult = send(this->m_socket, (PCHAR)&this->m_SendBuf[nDx], this->m_SendBufLen - nDx, 0);

		if ( nResult == SOCKET_ERROR )
		{
			if ( WSAGetLastError() != WSAEWOULDBLOCK )
			{
				int iLeft = this->m_SendBufLen - nDx;

				g_Log.Add("FD_WRITE send() Error %d %d", WSAGetLastError(), iLeft);
				this->m_SendBufLen = 0;
				this->Close();
				return FALSE;
			}

			g_Log.Add("FD_WRITE send() WSAEWOULDBLOCK : %d", WSAGetLastError());
			break;
		}

		if ( nResult == 0 )
		{
			g_Log.Add("send() result is zero %d", WSAGetLastError());
			break;
		}

		nDx += nResult;
		g_Log.Add("error-L3 : nDx %d m_SendBufLen %d", nDx, this->m_SendBufLen);

		if ( nDx >= this->m_SendBufLen )
		{
			break;
		}
	}

	if ( nDx > 0 )
	{
		memmove(this->m_SendBuf, &this->m_SendBuf[nDx], this->m_SendBufLen - nDx);
		this->m_SendBufLen -= nDx;
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406B1360: existing C1/C2 receive loop.
// Local close-during-callback integration discards remaining bytes from the closed peer, preventing a buffered success after a rejected login from setting bootstrap flags.
// Local framing correction waits for all four C2 header bytes and rejects positive sizes below the physical header; size0 retains its existing ExDataServer-only close behavior.
int wsJoinServerCli::DataRecv()
{
	BYTE * recvbuf = this->m_RecvBuf;
	BYTE headcode = 0;

	int nResult = recv(this->m_socket, (PCHAR)&recvbuf[this->m_RecvBufLen], MAX_WS_BUF_LEN - this->m_RecvBufLen, 0);

	// dump 1406B13AF..1406B141B: closed by the server, logged with the server type, buffer emptied and socket closed. The free
	// size printed is MAX_WS_BUF_LEN minus the first byte of the receive buffer, as the dump does (1406B13AF)
	if ( nResult == 0 )
	{
		g_Log.Add("error-L3 : closed %d - buff:%d(%d), ServerType: %d ", WSAGetLastError(), this->m_RecvBufLen,
			MAX_WS_BUF_LEN - recvbuf[0], this->m_iServerType);
		g_Log.Add("error-L3 : (%d) DataRecv Error - Close", this->m_iServerType);

		this->m_RecvBufLen = 0;
		this->Close();
		return 1;
	}

	if ( nResult == SOCKET_ERROR )
	{
		if ( WSAGetLastError() == WSAEWOULDBLOCK )
		{
			return 1;
		}

		g_Log.Add("error-L3 : recv error %d", WSAGetLastError() );
		return 1;
	}

	this->m_RecvBufLen += nResult;

	if ( this->m_RecvBufLen < 3 )
	{
		return 3;
	}

	int lOfs = 0;
	int size = 0;

	while ( true )
	{
		BYTE * lpPacket = &recvbuf[lOfs];

		if ( lpPacket[0] == 0xC1 )
		{
			size = lpPacket[1];
			headcode = lpPacket[2];
		}
		else if ( lpPacket[0] == 0xC2 )
		{
			if (this->m_RecvBufLen < sizeof(PWMSG_HEAD))
			{
				if (lOfs > 0)
				{
					memmove(recvbuf, lpPacket, this->m_RecvBufLen);
				}

				return 0;
			}

			headcode = lpPacket[3];
			size = (lpPacket[1] << 8) | lpPacket[2];
		}
		else
		{
			// the head code printed is the one of the last packet
			g_Log.Add("error-L2 : header error (%s %d)lOfs:%d, size:%d, OldHeadcod:%d", __FILE__, __LINE__, lOfs, this->m_RecvBufLen, headcode);
			this->m_RecvBufLen = 0;
			return 0;
		}

		if ( size == 0 )
		{
			g_Log.Add("error-L2 : header %d, size %d, ServerType: %d, recvBufLen: %d", headcode, 0, this->m_iServerType, this->m_RecvBufLen);

			if ( this->m_iServerType == 3 )
			{
				g_Log.Add("error-L2 : m_RecvBufLen = 0 ***Close()");
				this->m_RecvBufLen = 0;
				this->Close();
			}

			return 0;
		}

		if (size < ((lpPacket[0] == 0xC1) ? sizeof(PBMSG_HEAD) : sizeof(PWMSG_HEAD)))
		{
			g_Log.Add("error-L2 : header error (%s %d)lOfs:%d, size:%d, OldHeadcod:%d", __FILE__, __LINE__, lOfs, this->m_RecvBufLen, headcode);
			this->m_RecvBufLen = 0;
			return 0;
		}

		if ( size > this->m_RecvBufLen )
		{
			if ( lOfs > 0 )
			{
				memmove(recvbuf, lpPacket, this->m_RecvBufLen);
			}

			return 0;
		}

		this->wsProtocolCore(headcode, lpPacket, size);

		if (this->GetConnect() == FALSE)
		{
			this->m_RecvBufLen = 0;
			return 0;
		}
		lOfs += size;
		this->m_RecvBufLen -= size;

		if ( this->m_RecvBufLen <= 0 )
		{
			return 0;
		}

		// less than a header left: moved down to wait for the rest
		if ( this->m_RecvBufLen < 3 )
		{
			memmove(recvbuf, &recvbuf[lOfs], this->m_RecvBufLen);
			return 0;
		}
	}
}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

