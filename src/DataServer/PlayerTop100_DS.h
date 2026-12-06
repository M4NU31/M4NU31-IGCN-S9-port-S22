//////////////////////////////////////////////////////////////////////
// PlayerTop100_DS.h
// S22: CPlayerTop100_DS of the dump (object g_PlayerTop100DS 1402E5528, RTTI .?AVCPlayerTop100_DS@@, 0x17E20 bytes,
// 140052730..140053392). Top 100 players (IGC_PlayerTop100_GetRanking) and top 100 per class (16 classes,
// IGC_PlayerTop100_GetClassRanking class*16), reloaded every 5 minutes and sent to every GameServer.
// ExDataServer head FB: FB:00 general list, FB:01 lists per class (requests of the GameServer and broadcast).
#ifndef PLAYERTOP100_DS_H
#define PLAYERTOP100_DS_H

#pragma once

#define MAX_PLAYER_TOP100			100
#define MAX_PLAYER_TOP100_CLASS		16
#define PLAYER_TOP100_UPDATE_TIME	300000	// 0x493E0 ms

#pragma pack(push, 1)
struct PLAYER_TOP100_INFO	// 40 bytes
{
	BYTE btRank;						// +0x00 1.. (0xFF empty)
	char szName[MAX_ACCOUNT_LEN+1];		// +0x01
	char szGuildName[MAX_GUILD_LEN+1];	// +0x0C
	BYTE btClass;						// +0x15 (0xFF empty)
	BYTE btPad16[2];					// +0x16
	int iTotalLevel;					// +0x18
	int iResets;						// +0x1C
	int iGrandResets;					// +0x20
	WORD wMapNumber;					// +0x24
	BYTE btPad26[2];					// +0x26
};
static_assert(sizeof(PLAYER_TOP100_INFO) == 40, "PLAYER_TOP100_INFO size");

struct PMSG_ANS_PLAYER_TOP100	// C2 FB:00 general / FB:01 per class, ExDataServer -> GS, 0xFAC bytes (140053190 / 140053280)
{
	PWMSG_HEAD2 h;						// +0x00
	BYTE btClass;						// +0x05 FB:01: class index 0..15
	BYTE btPad06[2];					// +0x06
	int iCount;							// +0x08
	PLAYER_TOP100_INFO m_Info[MAX_PLAYER_TOP100];	// +0x0C
};
static_assert(sizeof(PMSG_ANS_PLAYER_TOP100) == 0xFAC, "PMSG_ANS_PLAYER_TOP100 size");
#pragma pack(pop)

class CPlayerTop100_DS
{
public:
	CPlayerTop100_DS();					// 140052730
	virtual ~CPlayerTop100_DS();		// 1400527F0

	void Init();						// 140052870
	BOOL Connect();						// 1400528B0
	void SecondProc();					// 140052960 (timer 0x3E8)
	void LoadRanking();					// 1400529C0
	void SendRankingToAll();			// 140053120
	void SendRanking(int aIndex);		// 140053190 (FB:00)
	void SendClassRanking(int aIndex);	// 140053280 (FB:01)

	static void InitInfo(PLAYER_TOP100_INFO * lpInfo);

	bool m_bLoaded;						// +0x00008
	int m_iCount;						// +0x0000C
	PLAYER_TOP100_INFO m_Info[MAX_PLAYER_TOP100];	// +0x00010
	int m_iClassCount[MAX_PLAYER_TOP100_CLASS];		// +0x00FB0
	PLAYER_TOP100_INFO m_ClassInfo[MAX_PLAYER_TOP100_CLASS][MAX_PLAYER_TOP100];	// +0x00FF0
	ULONGLONG m_ui64LastUpdateTime;		// +0x109F0 GetTickCount64
	CQuery m_DBQuery;					// +0x109F8
	CRITICAL_SECTION m_cs;				// +0x17DF8
};

extern CPlayerTop100_DS g_PlayerTop100DS;

#endif
