//////////////////////////////////////////////////////////////////////
// Engine.h
#ifndef ENGINE_H
#define ENGINE_H

#include "IOCP.h"

#define MAX_USER		1500	// dump: 0x5DC users, index check 0x5DB

// S22: user of the dump, 0x40 bytes from 1404CE428 (CUserMng ctor 1400910E0)
struct User
{
	int Index;				// +0x00 -1 when free
	bool Connected;			// +0x04
	char IP[20];			// +0x05
	SOCKET socket;			// +0x20 INVALID_SOCKET when free
	_PER_SOCKET_CONTEXT * PerSocketContext;	// +0x28 allocated once by the constructor (0x80A8 bytes)
	int PacketCount;		// +0x30 packets in the current second (anti-flood)
	ULONGLONG PacketTime;	// +0x38 GetTickCount64 of the start of that second
};
static_assert(sizeof(User) == 0x40, "User");

// S22: CUserMng of the dump (object 1404CE420, RTTI .?AVCUserMng@@): vtable, MAX_USER users, count (1404E5B28)
// and next index (1404E5B2C)
class CUserMng
{
public:
	CUserMng();									// dump 140091060 / 1400910E0
	virtual ~CUserMng();						// dump 1400910D0 / 140091170

	void Run();									// dump 1400911B0
	short Add(SOCKET s, int index, char * IP);	// dump 140091220
	int GetFreeIndex();							// dump 1400912E0
	void Delete(int index);						// dump 140091390
	int GetIPCount(char * IP);					// dump 1400913E0
	int GetConnectedCount();					// dump 140091450
	User * GetUser(int index);					// dump 1400914C0

	User m_Users[MAX_USER];

private:
	int m_iCount;		// 1404E5B28
	int m_iNextIndex;	// 1404E5B2C
};

extern CUserMng g_UserMng;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

