//////////////////////////////////////////////////////////////////////
// MuHelperPlusDS.h
// S22: CMuHelperPlusDS of the dump (object g_MuHelperPlusDS 1402B1400, RTTI .?AVCMuHelperPlusDS@@, 0x30 bytes,
// 140057E30..140059B0B). Hunting grounds of the MuHelper Plus shared by the channels of the server group:
// MuHelper.xml HelperPlus/HuntAreaInfo (g_Config.MuHelperPath), one entry per logged GameServer (channel) with the
// use of its grounds. ExDataServer head BF: BF:00 ground occupied / released, BF:01 free ground of another channel.
#ifndef MUHELPERPLUSDS_H
#define MUHELPERPLUSDS_H

#pragma once

#define MUHELPERPLUS_RESERVE_TIME	30000	// 0x7530 ms (status 2 of a ground found by BF:01)

enum MUHELPERPLUS_AREA_STATUS
{
	MUHELPERPLUS_AREA_EMPTY = -1,
	MUHELPERPLUS_AREA_PLAYER = 0,		// player standing in the ground
	MUHELPERPLUS_AREA_HELPERPLUS = 1,	// MuHelper Plus running
	MUHELPERPLUS_AREA_RESERVED = 2,		// reserved by BF:01 for a user of another channel
};

#pragma pack(push, 1)
struct MUHELPERPLUS_HUNT_AREA_INFO	// 28 bytes (MuHelper.xml HelperPlus/HuntAreaInfo/Area)
{
	int iID;				// +0x00 ID
	int iIndex;				// +0x04 Index
	WORD wMapNumber;		// +0x08 MapNumber
	BYTE btType;			// +0x0A Type
	BYTE btElement;			// +0x0B Element
	BYTE btStartX;			// +0x0C StartX
	BYTE btStartY;			// +0x0D StartY
	BYTE btEndX;			// +0x0E EndX
	BYTE btEndY;			// +0x0F EndY
	BYTE btBuffX;			// +0x10 BuffX
	BYTE btBuffY;			// +0x11 BuffY
	BYTE btHuntEntranceX;	// +0x12 HuntEntranceX
	BYTE btHuntEntranceY;	// +0x13 HuntEntranceY
	BYTE btHuntStartX;		// +0x14 HuntStartX
	BYTE btHuntStartY;		// +0x15 HuntStartY
	BYTE btChannelChangeX;	// +0x16 ChannelChangeX
	BYTE btChannelChangeY;	// +0x17 ChannelChangeY
	WORD wHuntZoneGate;		// +0x18 HuntZoneGate
	WORD wSafeZoneGate;		// +0x1A SafeZoneGate
};
static_assert(sizeof(MUHELPERPLUS_HUNT_AREA_INFO) == 28, "MUHELPERPLUS_HUNT_AREA_INFO size");

struct SDHP_MUHELPERPLUS_AREA_STATUS	// C1 BF:00 GS -> ExDataServer, 36 bytes (14003AC40)
{
	PBMSG_HEAD2 h;						// +0x00
	int iServerCode;					// +0x04 channel
	int iAreaID;						// +0x08 ground
	int aIndex;							// +0x0C
	int iUserNumber;					// +0x10 character number
	char szName[MAX_ACCOUNT_LEN+1];		// +0x14
	BYTE btHelperPlus;					// +0x1F
	BYTE btOccupy;						// +0x20 1 occupied, 0 released
	BYTE btPad21[3];					// +0x21
};
static_assert(sizeof(SDHP_MUHELPERPLUS_AREA_STATUS) == 36, "SDHP_MUHELPERPLUS_AREA_STATUS size");

struct SDHP_REQ_MUHELPERPLUS_FIND_GROUND	// C1 BF:01 GS -> ExDataServer, 28 bytes (14003ACC0)
{
	PBMSG_HEAD2 h;						// +0x00
	int aIndex;							// +0x04
	int iUserNumber;					// +0x08
	int iServerCode;					// +0x0C channel of the user (skipped)
	WORD wVIP;							// +0x10
	BYTE btPad12[2];					// +0x12
	int iAreaIndex;						// +0x14 HuntAreaInfo Index
	BYTE btType;						// +0x18
	BYTE btElement;						// +0x19 0 = any
	BYTE btPad1A[2];					// +0x1A
};
static_assert(sizeof(SDHP_REQ_MUHELPERPLUS_FIND_GROUND) == 28, "SDHP_REQ_MUHELPERPLUS_FIND_GROUND size");

struct SDHP_ANS_MUHELPERPLUS_FIND_GROUND	// C1 BF:01 ExDataServer -> GS, 24 bytes (14003ACC0)
{
	PBMSG_HEAD2 h;						// +0x00
	BYTE btResult;						// +0x04 1 = ground found
	BYTE btPad05[3];					// +0x05
	int aIndex;							// +0x08
	int iUnk0C;							// +0x0C (not set by the dump)
	int iServerCode;					// +0x10 channel of the ground (-1 none)
	int iAreaID;						// +0x14 ground
};
static_assert(sizeof(SDHP_ANS_MUHELPERPLUS_FIND_GROUND) == 24, "SDHP_ANS_MUHELPERPLUS_FIND_GROUND size");
#pragma pack(pop)

struct MUHELPERPLUS_AREA_USE	// value of the use map of a channel (node 0x60 of the dump)
{
	int iAreaID;					// +0x00
	int iStatus;					// +0x04 MUHELPERPLUS_AREA_STATUS
	int iUserNumber;				// +0x08
	std::string strName;			// +0x10
	ULONGLONG ui64Tick;				// +0x30 GetTickCount64 of the reservation
};

struct MUHELPERPLUS_CHANNEL_INFO	// value of the channel map (node 0x40 of the dump)
{
	int iServerCode;				// +0x00
	BYTE btServerParam46;			// +0x04 login +0x46 of the GameServer
	WORD wVIP;						// +0x06 login +0x3A of the GameServer (0xFFFF = any)
	std::map<int, MUHELPERPLUS_AREA_USE> m_mapAreaUse;	// +0x08 area ID -> use
};

class CMuHelperPlusDS
{
public:
	CMuHelperPlusDS();					// 140057E30
	virtual ~CMuHelperPlusDS();			// 140057EC0 / 140057F60

	void LoadFile(const char * szFile);	// 140057FF0
	void AddChannelInfo(int iServerCode, BYTE btServerParam46, WORD wVIP);	// 140058560
	void DelChannelInfo(int iServerCode);	// 140058920
	void SetAreaUseStatus(int iServerCode, int iAreaID, BYTE btOccupy, int iUserNumber, std::string & strName, BYTE btHelperPlus);	// 140058A50
	int FindGround(int iUserNumber, int iServerCode, WORD wVIP, int iAreaIndex, BYTE btType, BYTE btElement, int * lpAreaID);	// 1400590E0
	void SecondProc();					// 140059550 (timer 0x3E8)

	bool m_bEnable;						// +0x08 HelperPlus Enable
	std::map<int, MUHELPERPLUS_HUNT_AREA_INFO> m_mapHuntArea;	// +0x10
	std::map<int, MUHELPERPLUS_CHANNEL_INFO> m_mapChannel;		// +0x20
};

extern CMuHelperPlusDS g_MuHelperPlusDS;

void GDMuHelperPlusAreaStatus(int aIndex, SDHP_MUHELPERPLUS_AREA_STATUS * lpMsg);			// BF:00 14003AC40
void GDReqMuHelperPlusFindGround(int aIndex, SDHP_REQ_MUHELPERPLUS_FIND_GROUND * lpMsg);	// BF:01 14003ACC0

#endif
