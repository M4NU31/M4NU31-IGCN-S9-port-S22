//////////////////////////////////////////////////////////////////////
// RankingDB.h
// S22: CRankingDB of the dump (object g_RankingDB 1402FD348, RTTI .?AVCRankingDB@@, 0x7440 bytes,
// 140009E40..14000AC07). Event rankings of the RankingDB database (IGC_Save*Ranking / IGC_Get*Ranking).
// ExDataServer head BD: BD:00..07 save (DS, BC, CC, ITR, LMS, ArcaBattle kills, CastleSiege kills, CastleSiege
// time), C1 BD:10 request of the ranking window -> C2 BD:10. Nothing is done on a BattleCore server.
#ifndef RANKINGDB_H
#define RANKINGDB_H

#pragma once

#define MAX_EVENT_RANKING	100	// 0x64

enum EVENT_RANKING_TYPE	// BD:10 +0x0C
{
	EVENT_RANKING_BLOODCASTLE = 0,
	EVENT_RANKING_DEVILSQUARE = 1,
	EVENT_RANKING_CHAOSCASTLE = 2,
	EVENT_RANKING_ILLUSIONTEMPLE = 3,
	EVENT_RANKING_LASTMANSTANDING = 4,
	EVENT_RANKING_ARCABATTLE_KILL = 5,
	EVENT_RANKING_CASTLESIEGE_KILL = 6,
	EVENT_RANKING_CASTLESIEGE_TIME = 7,
};

#pragma pack(push, 1)
// ---- ranking entries (IGC_Get*Ranking), BD:10 answer ----
struct EVENT_RANKING_BC	// 32 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	BYTE btClass;					// +0x0B
	BYTE btPad0C[4];				// +0x0C
	INT64 i64Point;					// +0x10
	int iPlayCount;					// +0x18
	BYTE btPad1C[4];				// +0x1C
};
static_assert(sizeof(EVENT_RANKING_BC) == 32, "EVENT_RANKING_BC size");

struct EVENT_RANKING_DS	// 24 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	BYTE btClass;					// +0x0B
	BYTE btPad0C[4];				// +0x0C
	INT64 i64Point;					// +0x10
};
static_assert(sizeof(EVENT_RANKING_DS) == 24, "EVENT_RANKING_DS size");

struct EVENT_RANKING_CC	// 40 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	BYTE btClass;					// +0x0B
	int iPKillCount;				// +0x0C
	int iMKillCount;				// +0x10
	BYTE btPad14[4];				// +0x14
	INT64 i64Experience;			// +0x18
	int iWins;						// +0x20
	BYTE btPad24[4];				// +0x24
};
static_assert(sizeof(EVENT_RANKING_CC) == 40, "EVENT_RANKING_CC size");

struct EVENT_RANKING_IT	// 48 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	BYTE btClass;					// +0x0B
	int isWinner;					// +0x0C
	INT64 i64TotalScore;			// +0x10
	int iKillCount;					// +0x18
	int iRelicsGivenCount;			// +0x1C
	int iStorageStealCount;			// +0x20
	int iStatueDestroyCount;		// +0x24
	int iPlayCount;					// +0x28
	BYTE btPad2C[4];				// +0x2C
};
static_assert(sizeof(EVENT_RANKING_IT) == 48, "EVENT_RANKING_IT size");

struct EVENT_RANKING_LMS	// 28 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	BYTE btClass;					// +0x0B
	int iWins;						// +0x0C
	int iLoses;						// +0x10
	int iKillCount;					// +0x14
	int iDeathCount;				// +0x18
};
static_assert(sizeof(EVENT_RANKING_LMS) == 28, "EVENT_RANKING_LMS size");

struct EVENT_RANKING_KILL	// 32 bytes (ArcaBattle / CastleSiege kills)
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	char szGuildName[MAX_GUILD_LEN+1];	// +0x0B
	BYTE btClass;					// +0x14
	BYTE btPad15[3];				// +0x15
	int iKillCount;					// +0x18
	int iDeathCount;				// +0x1C
};
static_assert(sizeof(EVENT_RANKING_KILL) == 32, "EVENT_RANKING_KILL size");

struct EVENT_RANKING_CS_TIME	// 40 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	char szGuildName[MAX_GUILD_LEN+1];	// +0x0B
	BYTE btClass;					// +0x14
	BYTE btPad15[3];				// +0x15
	INT64 i64CrownTime;				// +0x18
	INT64 i64SwitchTime;			// +0x20
};
static_assert(sizeof(EVENT_RANKING_CS_TIME) == 40, "EVENT_RANKING_CS_TIME size");

// ---- saves (GS -> ExDataServer) ----
struct SDHP_SAVE_DS_RANKING	// C1 BD:00 (14003A670)
{
	PBMSG_HEAD2 h;					// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F
	BYTE btPad1A[2];				// +0x1A
	int iServerCode;				// +0x1C (/20 = server group)
	INT64 i64Score;					// +0x20
	int iClass;						// +0x28
	int iLevel;						// +0x2C
};

struct SDHP_SAVE_BC_RANKING	// C1 BD:01 (14003A6D0)
{
	PBMSG_HEAD2 h;					// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F
	BYTE btPad1A[2];				// +0x1A
	int iServerCode;				// +0x1C
	INT64 i64Score;					// +0x20
	int iClass;						// +0x28
	int iLevel;						// +0x2C
	int iValue30;					// +0x30 7th parameter of IGC_SaveBloodCastleRanking
	int iValue34;					// +0x34 8th parameter
};

struct SDHP_SAVE_CC_RANKING	// C1 BD:02 (14003A740)
{
	PBMSG_HEAD2 h;					// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F
	BYTE btPad1A[2];				// +0x1A
	int iServerCode;				// +0x1C
	int iClass;						// +0x20
	int iLevel;						// +0x24
	int iPKillCount;				// +0x28
	int iMKillCount;				// +0x2C
	INT64 i64Experience;			// +0x30
	int iWins;						// +0x38
};

struct SDHP_SAVE_IT_RANKING	// C1 BD:03 (14003A7B0)
{
	PBMSG_HEAD2 h;					// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F
	BYTE btPad1A[2];				// +0x1A
	int iServerCode;				// +0x1C
	INT64 i64TotalScore;			// +0x20
	int iClass;						// +0x28
	int iLevel;						// +0x2C
	int iValue[5];					// +0x30 parameters 7..11 of IGC_SaveIllusionTempleRanking
};

struct SDHP_SAVE_LMS_RANKING	// C1 BD:04 (14003A830)
{
	PBMSG_HEAD2 h;					// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F
	BYTE btPad1A[2];				// +0x1A
	int iServerCode;				// +0x1C
	int iValue[4];					// +0x20 parameters 4..7 of IGC_SaveLastManStandingRanking
};

struct SDHP_SAVE_KILL_RANKING	// C1 BD:05 ArcaBattle (14003A890) / BD:06 CastleSiege (14003A8F0)
{
	PBMSG_HEAD2 h;					// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F
	char szGuildName[MAX_GUILD_LEN+1];	// +0x1A
	BYTE btPad23;					// +0x23
	int iServerCode;				// +0x24
	int iValue[3];					// +0x28 parameters 5..7 of IGC_Save*KillRanking
};

struct SDHP_SAVE_CS_TIME_RANKING	// C1 BD:07 (14003A950)
{
	PBMSG_HEAD2 h;					// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F
	char szGuildName[MAX_GUILD_LEN+1];	// +0x1A
	BYTE btPad23;					// +0x23
	int iServerCode;				// +0x24
	int iValue28;					// +0x28 5th parameter of IGC_SaveCastleSiegeTimeRanking
	BYTE btPad2C[4];				// +0x2C
	INT64 i64Time1;					// +0x30
	INT64 i64Time2;					// +0x38
};

// ---- ranking window ----
struct SDHP_REQ_EVENT_RANKING	// C1 BD:10 GS -> ExDataServer (14003A9B0)
{
	PBMSG_HEAD2 h;					// +0x00
	int aIndex;						// +0x04
	int iServerCode;				// +0x08
	BYTE btType;					// +0x0C EVENT_RANKING_TYPE
	BYTE btLevel;					// +0x0D bridge / square / ... (types 0..3)
};

struct SDHP_ANS_EVENT_RANKING	// C2 BD:10 ExDataServer -> GS, 0x14 + 100 entries of the type (14003A9B0)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int aIndex;						// +0x08
	BYTE btType;					// +0x0C
	BYTE btLevel;					// +0x0D
	BYTE btPad0E[2];				// +0x0E
	int iCount;						// +0x10
	BYTE btData[MAX_EVENT_RANKING * sizeof(EVENT_RANKING_IT)];	// +0x14 (100 entries, whatever iCount)
};
#pragma pack(pop)

class CRankingDB
{
public:
	CRankingDB();						// 140009DB0
	virtual ~CRankingDB();				// 140009DE0

	BOOL Connect();						// 140009E40 (checks IGC_Config db_version = "2.5.0")

	void SaveDevilSquareRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, INT64 i64Score);	// 140009FD0
	void SaveBloodCastleRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, INT64 i64Score, int iValue1, int iValue2);	// 14000A020
	void SaveChaosCastleRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, int iPKillCount, int iMKillCount, INT64 i64Experience, int iWins);	// 14000A080
	void SaveIllusionTempleRanking(int iServerGroup, int iLevel, char * szAccountID, char * szName, int iClass, INT64 i64TotalScore, int iValue1, int iValue2, int iValue3, int iValue4, int iValue5);	// 14000A0F0
	void SaveLastManStandingRanking(int iServerGroup, char * szAccountID, char * szName, int iValue1, int iValue2, int iValue3, int iValue4);	// 14000A170
	void SaveArcaBattleKillRanking(int iServerGroup, char * szAccountID, char * szName, char * szGuildName, int iValue1, int iValue2, int iValue3);	// 14000A1C0
	void SaveCastleSiegeKillRanking(int iServerGroup, char * szAccountID, char * szName, char * szGuildName, int iValue1, int iValue2, int iValue3);	// 14000A220
	void SaveCastleSiegeTimeRanking(int iServerGroup, char * szAccountID, char * szName, char * szGuildName, int iValue1, INT64 i64Time1, INT64 i64Time2);	// 14000A280

	void GetBloodCastleRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_BC * lpInfo, int * lpCount);	// 14000A2E0
	void GetDevilSquareRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_DS * lpInfo, int * lpCount);	// 14000A3E0
	void GetChaosCastleRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_CC * lpInfo, int * lpCount);	// 14000A4C0
	void GetIllusionTempleRanking(int iServerGroup, BYTE btLevel, EVENT_RANKING_IT * lpInfo, int * lpCount);	// 14000A5F0
	void GetLastManStandingRanking(int iServerGroup, EVENT_RANKING_LMS * lpInfo, int * lpCount);	// 14000A780
	void GetArcaBattleKillRanking(int iServerGroup, EVENT_RANKING_KILL * lpInfo, int * lpCount);	// 14000A8B0
	void GetCastleSiegeKillRanking(int iServerGroup, EVENT_RANKING_KILL * lpInfo, int * lpCount);	// 14000A9D0
	void GetCastleSiegeTimeRanking(int iServerGroup, EVENT_RANKING_CS_TIME * lpInfo, int * lpCount);	// 14000AAF0

	CQuery m_DBQuery;					// +0x0008
	char m_szDBVersion[50];				// +0x7408 IGC_Config db_version
};

extern CRankingDB g_RankingDB;

void GDReqSaveDevilSquareRanking(int aIndex, SDHP_SAVE_DS_RANKING * lpMsg);			// BD:00 14003A670
void GDReqSaveBloodCastleRanking(int aIndex, SDHP_SAVE_BC_RANKING * lpMsg);			// BD:01 14003A6D0
void GDReqSaveChaosCastleRanking(int aIndex, SDHP_SAVE_CC_RANKING * lpMsg);			// BD:02 14003A740
void GDReqSaveIllusionTempleRanking(int aIndex, SDHP_SAVE_IT_RANKING * lpMsg);		// BD:03 14003A7B0
void GDReqSaveLastManStandingRanking(int aIndex, SDHP_SAVE_LMS_RANKING * lpMsg);	// BD:04 14003A830
void GDReqSaveArcaBattleKillRanking(int aIndex, SDHP_SAVE_KILL_RANKING * lpMsg);	// BD:05 14003A890
void GDReqSaveCastleSiegeKillRanking(int aIndex, SDHP_SAVE_KILL_RANKING * lpMsg);	// BD:06 14003A8F0
void GDReqSaveCastleSiegeTimeRanking(int aIndex, SDHP_SAVE_CS_TIME_RANKING * lpMsg);	// BD:07 14003A950
void GDReqEventRanking(int aIndex, SDHP_REQ_EVENT_RANKING * lpMsg);					// BD:10 14003A9B0

#endif
