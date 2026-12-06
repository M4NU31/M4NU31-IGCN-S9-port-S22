//////////////////////////////////////////////////////////////////////
// wsUdp.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// GS-N 0.99.60T 0x00477D6B Status : Completed
// GS-N	1.00.18	JPN	0x0048E8D0 - Completed - Error on WzUdpRecvThread 

#include "stdafx.h"
#include "wsUdp.h"


#define WZ_UPD_WINSOCK_VERSION 0x202

DWORD __stdcall WzUdpRecvThread(wsUdp* lpWzUdp);


// S22: dump 1400926B0 (constructor of g_UDPPort 1404CB2C0) / 140092730
wsUdp::wsUdp()
{
	this->Init();
}

// S22: dump 1400926E0 / 140092720
wsUdp::~wsUdp()
{
	this->Close();
}

// S22: dump 140092730: WinSock 2.2, receive length 0x1000, no thread, no protocol core
int wsUdp::Init()
{
	WSADATA wsd;

	if ( WSAStartup(WZ_UPD_WINSOCK_VERSION, &wsd) )
	{
		return 0;
	}

	this->m_dwLength = 4096;
	this->m_dwRecvOfs = 0;
	this->m_ThreadHandle = NULL;
	this->ProtocolCore = 0;
	return 1;
}

// S22: dump 1400927B0
int wsUdp::Close()
{
	::TerminateThread(this->m_ThreadHandle, 0);

	if (this->m_ThreadHandle != 0)
	{
		WaitForSingleObject(this->m_ThreadHandle , INFINITE);
		CloseHandle(this->m_ThreadHandle );
		this->m_ThreadHandle =0;
	}

	HeapFree(GetProcessHeap(), 0, this->m_Recvbuf);
	return 1;
}

// S22: dump 140092810 (WinMain 14008D268): the result is not checked by the dump
int wsUdp::CreateSocket()
{
	this->m_Socket=WSASocket(AF_INET, SOCK_DGRAM, IPPROTO_IP, NULL, 0,0);

	if ( this->m_Socket== INVALID_SOCKET)
	{
		return 0;
	}

	return 1;
}

// S22: dump 140092860
int wsUdp::SetProtocolCore(UdpProtocolCore pc)
{
	this->ProtocolCore=pc;
	return 1;
}

// S22: dump 140092870 (WinMain 14008D27E): bind to INADDR_ANY and [Common] GameServerPort, receive buffer
int wsUdp::RecvSet(int port)
{

	this->m_Port=port;

	this->m_SockAddr.sin_port=htons(port);
	this->m_SockAddr.sin_family=AF_INET;

	this->m_SockAddr.sin_addr.S_un.S_addr=htonl(0);
	
	if( bind(this->m_Socket, (sockaddr*)&this->m_SockAddr, 16) == -1 )
	{
		return 0;
	}
	this->m_Recvbuf=(unsigned char*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, this->m_dwLength);

	if ( this->m_Recvbuf == 0)
	{
		return 0;
	}
	return 1;
}

// S22: dump 140092910: C1 / C2 datagrams to the protocol core (UDPProtocolCore 14008D090)
int wsUdp::MuProtocolParse(LPBYTE RecvData, int& nRecvDataLen)
{
	int lOfs=0;
	int size=0;
	BYTE headcode;

	if (this->ProtocolCore == 0)
	{
		return 0;
	}

	while ( true )	
	{
		if ( RecvData[lOfs]==0xC1 ) // Packet Type Manager
		{
			size=RecvData[lOfs+1];	// Set Size
			headcode=RecvData[lOfs+2];
		}
		else if ( RecvData[lOfs]== 0xC2 )
		{
			size=RecvData[lOfs+1];
			size =size<<8;
			size |= RecvData[lOfs+2];
			headcode = RecvData[lOfs+3];
		}
		else
		{
			this->m_dwRecvOfs = 0;
			return 0;
		}

		if ( size <= 0 )
		{
			return 0;
		}

		if ( size <= nRecvDataLen )
		{
			this->ProtocolCore(headcode, &RecvData[lOfs], size );
			lOfs += size;
			this->m_dwRecvOfs -= size;

			if (this->m_dwRecvOfs <= 0 )
			{
				break;
			}
		}
		else if ( lOfs > 0 )
		{
			if (this->m_dwRecvOfs < 1 )
			{
				return 0;
			}

			memcpy(RecvData, &RecvData[lOfs], this->m_dwRecvOfs);
			return 1;
		}
		else
		{
			break;
		}
	}
	return 1;
}


// S22: dump 1400929E0. The dump calls it only from the license path, like the IOCP start (see WinMain); UDPInit
// starts it.
BOOL wsUdp::Run()
{
	this->m_ThreadHandle=CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)WzUdpRecvThread, this, 0, &this->m_ThreadID);

	if (this->m_ThreadHandle == 0 )
	{
		return 0;
	}
	 return 1;
}

// S22: dump 140092A30: recvfrom of up to 0x1000 bytes, errors and empty datagrams are ignored
void wsUdp::RecvThread()
{
	BOOL ret;
	DWORD dwSenderSize;
	sockaddr_in sender;
	dwSenderSize=16;
	while ( true )
	{
		ret=recvfrom(this->m_Socket , (char*)&this->m_Recvbuf[this->m_dwRecvOfs], ( 4096 - this->m_dwRecvOfs ), 0, (sockaddr*)&sender, (int*)&dwSenderSize);

		if ( ret == -1 )
		{
			//continue;
		}
		else if ( ret == 0 )
		{
			//continue;
		}
		else
		{
			this->m_dwLength=ret;
			this->m_dwRecvOfs += ret;
			this->MuProtocolParse(this->m_Recvbuf, this->m_dwLength);
		}
	}
}

// S22: dump 140092AC0
DWORD __stdcall WzUdpRecvThread(wsUdp* lpWzUdp)
{
	lpWzUdp->RecvThread();
	//__asm MOV EAX, 1
		return 1;
}






//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

