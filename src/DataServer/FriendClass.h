//////////////////////////////////////////////////////////////////////
// FriendClass.h
// S22: CFriendClass of the dump (g_FriendClass 14028CCF8, 0x28 bytes): list of the connected users with their
// friend list (nodes of 0x3C0 bytes, HeapAlloc). Replaces the 9.5 FRIEND_MASTER map of Fprotocol.
#ifndef FRIENDCLASS_H
#define FRIENDCLASS_H

#pragma once

#define MAX_FRIEND				50
#define FRIEND_NUMBER_DELETED	30000	// T_FriendList.Del = 1

struct FRIEND_MASTER
{
	int m_iGUID;									// +0x000 T_FriendMain.GUID
	WORD m_wNumber;									// +0x004 user index on the GameServer
	short m_sServer;								// +0x006 ExDataServer index of the GameServer (set by the login, head 60)
	char m_szName[11];								// +0x008
	char m_szFriendName[MAX_FRIEND][11];			// +0x013 ([0] = own name)
	BYTE m_btPad239;								// +0x239
	short m_sFriendNumber[MAX_FRIEND];				// +0x23A user index of the friend, -1 = free slot, 30000 = deleted
	BYTE m_btFriendCount;							// +0x29E
	BYTE m_btPad29F;								// +0x29F
	short m_sFriendUnk[MAX_FRIEND];					// +0x2A0
	short m_sFriendServer[MAX_FRIEND];				// +0x304 ExDataServer index of the GameServer of the friend
	BYTE m_btFriendState[MAX_FRIEND];				// +0x368 server code of the friend (0xFF offline), [0] = own server code
	BYTE m_btPad39A[2];								// +0x39A
	int m_iOption;									// +0x39C
	char m_cChatVeto;								// +0x3A0
	BYTE m_btPad3A1[3];								// +0x3A1
	int m_iMemoTotal;								// +0x3A4
	int m_iUnk3A8;									// +0x3A8
	FRIEND_MASTER * m_pPrev;						// +0x3B0
	FRIEND_MASTER * m_pNext;						// +0x3B8
};
static_assert(sizeof(FRIEND_MASTER) == 0x3C0, "FRIEND_MASTER size");

class CFriendClass
{
public:
	CFriendClass();
	virtual ~CFriendClass();						// 140044380

	void Init();									// 140044390
	FRIEND_MASTER * AddFriendMaster(WORD wNumber, char * szName, BYTE btServerCode, WORD wServer);	// 1400443A0
	void AllDelete();								// 140044700
	BOOL DelFriendMaster(char * szName);			// 140044750
	FRIEND_MASTER * SearchUser(char * szName);		// 140044810
	void ServerDown(int aIndex);					// 140044870 (ExDBServerDown)
	int GetFriendNumber(FRIEND_MASTER * lpMaster, char * szFriendName, int * lpSlot, short * lpState, int * lpUnk);	// 140044900
	BOOL IsFriend(char * szName, char * szFriendName);						// 1400449C0
	BOOL IsFriend(FRIEND_MASTER * lpMaster, char * szFriendName);			// 140044A60
	FRIEND_MASTER * AddFriend(FRIEND_MASTER * lpMaster, char * szFriendName, BYTE btState, WORD wNumber, WORD wServer);	// 140044B00
	FRIEND_MASTER * AddFriend(char * szName, char * szFriendName, BYTE btState, WORD wNumber, WORD wServer);	// 140044CC0
	FRIEND_MASTER * DelFriend(char * szName, char * szFriendName);			// 140044E90
	BOOL SetFriendState(FRIEND_MASTER * lpMaster, char * szFriendName, WORD wNumber, BYTE btState, WORD wServer);	// 140044F50
	void SetChatVetoDefault(FRIEND_MASTER * lpMaster);						// 140045030
	int GetChatVeto(FRIEND_MASTER * lpMaster);								// 140045040
	void SetOption(FRIEND_MASTER * lpMaster, int iOption);					// 140045050
	int GetOption(FRIEND_MASTER * lpMaster);								// 140045060

	FRIEND_MASTER * GetHead()
	{
		return this->m_pHead;
	}

private:
	void AddTail(FRIEND_MASTER * lpMaster);			// 1400446C0

	FRIEND_MASTER * m_pHead;						// +0x08
	FRIEND_MASTER * m_pTail;						// +0x10
	int m_iUnk18;									// +0x18
	int m_iCount;									// +0x20
};

extern CFriendClass g_FriendClass;	// 14028CCF8

#endif
