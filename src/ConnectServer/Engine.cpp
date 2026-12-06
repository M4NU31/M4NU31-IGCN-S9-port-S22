//////////////////////////////////////////////////////////////////////
// Engine.cpp
#include "stdafx.h"
#include "Engine.h"
#include "TLog.h"

CUserMng g_UserMng;

// dump 140091060 / 1400910E0: every user free (Index -1, socket INVALID_SOCKET) with its socket context allocated once.
// The context is zeroed here (the dump leaves it as operator new returns it): its dwIOCount is read by the index reuse
// guard of GetFreeIndex before the first accept sets it (CIOCP::UpdateCompletionPort).
CUserMng::CUserMng()
{
	for (int n = 0; n < MAX_USER; n++)
	{
		this->m_Users[n].Index = -1;
		this->m_Users[n].Connected = false;
		memset(this->m_Users[n].IP, 0, sizeof(this->m_Users[n].IP));
		this->m_Users[n].socket = INVALID_SOCKET;
		this->m_Users[n].PerSocketContext = new _PER_SOCKET_CONTEXT();
		this->m_Users[n].PacketCount = 0;
		this->m_Users[n].PacketTime = 0;
	}

	this->m_iCount = 0;
	this->m_iNextIndex = 0;
}

// dump 1400910D0 / 140091170
CUserMng::~CUserMng()
{
	for (int n = 0; n < MAX_USER; n++)
	{
		delete this->m_Users[n].PerSocketContext;
	}
}

// dump 1400911B0 (timer 0x104): the packet count of a user restarts when its second is over
void CUserMng::Run()
{
	for (int i = 0; i < MAX_USER; i++)
	{
		if (this->m_Users[i].Connected == true)
		{
			if (GetTickCount64() - this->m_Users[i].PacketTime >= 1000)
			{
				this->m_Users[i].PacketCount = 0;
				this->m_Users[i].PacketTime = GetTickCount64();
			}
		}
	}
}

// dump 140091220: the user of a free index (the accept thread got it from GetFreeIndex). The IP is copied as 20 bytes.
short CUserMng::Add(SOCKET s, int index, char * IP)
{
	if (index < 0 || index > MAX_USER - 1 || this->m_Users[index].Connected == true)
	{
		return -1;
	}

	this->m_Users[index].Index = index;
	this->m_Users[index].socket = s;
	memcpy(this->m_Users[index].IP, IP, sizeof(this->m_Users[index].IP));
	this->m_Users[index].PacketCount = 0;
	this->m_Users[index].PacketTime = GetTickCount64();
	this->m_Users[index].Connected = true;

	this->m_iCount++;
	this->m_iNextIndex++;

	if (this->m_iNextIndex >= MAX_USER)
	{
		this->m_iNextIndex = 0;
	}

	return index;
}

// dump 1400912E0: the first index without a connected user, all MAX_USER indexes once.
// Not portable: the start of the search is set in the virtualized prologue (1400912E9..140091321, emulation leaves
// the VM before it); it starts at the next index of Add (1404E5B2C), the only rotating index the dump keeps.
// original defect, guarded: the dump takes an index as soon as Connected is 0, but CloseClient (14008CF70 / 14008CFF0)
// frees the user at once while a WSARecv / WSASend of its socket context can still be in the completion port; the new
// client would then post its operations on an OVERLAPPED the kernel still owns and the stale completion would be
// applied to the new client (14008C3D0 only skips it while the socket is INVALID_SOCKET). Here an index is reused only
// when every operation of its context came back (dwIOCount 0).
int CUserMng::GetFreeIndex()
{
	int index = this->m_iNextIndex;
	int count = 0;

	while (true)
	{
		if (this->m_Users[index].Connected == false && this->m_Users[index].PerSocketContext->dwIOCount == 0)
		{
			return index;
		}

		index++;

		if (index >= MAX_USER)
		{
			index = 0;
		}

		count++;

		if (count >= MAX_USER)
		{
			break;
		}
	}

	return -1;
}

// dump 140091390: no check of Connected, the count always goes down
void CUserMng::Delete(int index)
{
	if (index < 0 || index > MAX_USER - 1)
	{
		return;
	}

	this->m_Users[index].Index = -1;
	this->m_Users[index].socket = INVALID_SOCKET;
	this->m_Users[index].Connected = false;
	memset(this->m_Users[index].IP, 0, sizeof(this->m_Users[index].IP));
	this->m_Users[index].PacketCount = 0;
	this->m_Users[index].PacketTime = 0;

	this->m_iCount--;
}

// dump 1400913E0: connected users with this IP
int CUserMng::GetIPCount(char * IP)
{
	int count = 0;

	for (int i = 0; i < MAX_USER; i++)
	{
		if (this->m_Users[i].Connected == true && strcmp(this->m_Users[i].IP, IP) == 0)
		{
			count++;
		}
	}

	return count;
}

// dump 140091450 (status bar)
int CUserMng::GetConnectedCount()
{
	int count = 0;

	for (int i = 0; i < MAX_USER; i++)
	{
		if (this->m_Users[i].Connected == true)
		{
			count++;
		}
	}

	return count;
}

// dump 1400914C0: a wrong index is logged and the first user is returned
User * CUserMng::GetUser(int index)
{
	if (index < 0 || index > MAX_USER - 1)
	{
		g_Log.AddC(TColor::Red, "[UserMng] Error - Wrong aIndex (%d) In referencing User Data", index);
		return &this->m_Users[0];
	}

	return &this->m_Users[index];
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

