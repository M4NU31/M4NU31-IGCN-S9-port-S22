//////////////////////////////////////////////////////////////////////
// DevilSquareGround.h
#ifndef DEVILSQUAREGROUND_H
#define DEVILSQUAREGROUND_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "user.h"

#define MAX_DEVILSQUARE_GROUND	7
#define MAX_ST_DEVILSQUARE_MONSTER	15

#define DEVIL_SQUARE_GROUND_1	0
#define DEVIL_SQUARE_GROUND_2	1
#define DEVIL_SQUARE_GROUND_3	2
#define DEVIL_SQUARE_GROUND_4	3
#define DEVIL_SQUARE_GROUND_5	4
#define DEVIL_SQUARE_GROUND_6	5
#define DEVIL_SQUARE_GROUND_7	6



// C1:BD:00 GameServer -> ExDataServer, Ranking (IGC_SaveDevilSquareRanking)
#pragma pack (1)
struct PMSG_ANS_EVENTUSERSCORE
{
	PBMSG_HEAD2 h;	// C1:BD:00
	char AccountID[11];	// 4
	char GameID[11];	// F
	BYTE unk1A[2];
	int ServerCode;	// 1C
	INT64 Score;	// 20
	int Class;	// 28 - class << 4
	int SquareNum;	// 2C - square + 1
};
#pragma pack ()


struct DevilSquareMonsterInfo
{
	WORD m_Type;	// 0
	int m_RegenStartTime;	// 4
	int m_RegenEndTime;	// 8
	int m_iDevilSquareNumber;	// C
};

struct DevilSquareBossMonsterInfo
{
	WORD m_Type;	// 0
	int m_RegenStartTime;	// 4
	int m_RegenEndTime;	// 8
	int X;	// C
	int Y;	// 10
	int TX;	// 14
	int TY;	// 18
	int m_iDevilSquareNumber;	// 1C
};


struct DevilSquareScoreInfo
{
	char Name[10];	// 0
	int TotalScore;	// C
	int BonusExp;	// 10
	int BonusZen;	// 14
};

#pragma pack(1)

struct PMSG_DEVILSQUARERESULT
{
	PBMSG_HEAD h;	// C1:93
	BYTE MyRank;	// 3
	BYTE Count;	// 4
	DevilSquareScoreInfo Score[11];	// 5
};

#pragma pack()

// state of a user of the square list (dump ground +0x2D8)
enum DEVILSQUARE_RESERVE_STATE
{
	DS_RESERVE_TAKEN = 0,	// the user arrived (m_iIndex)
	DS_RESERVE_WAITING = 1,	// reserved for m_szAccountID / m_szName since m_i64ReserveTick
};

// user of the square, 48 bytes in the dump (sub_1403A2A60): reserved with the account and the name of the user (local entry of
// the market server or FD:03 of another server, 30 seconds to arrive), then taken by the user index (sub_1403A2920)
struct DEVILSQUARE_USER
{
	int m_iReserveState;	// 0 - DEVILSQUARE_RESERVE_STATE
	char m_szAccountID[MAX_ACCOUNT_LEN+1];	// 4
	char m_szName[MAX_ACCOUNT_LEN+1];	// F
	ULONGLONG m_i64ReserveTick;	// 20 - GetTickCount64 of the reservation
	int m_iIndex;	// 28 - -1 until the user arrives
};


class CDevilSquareGround	// size 0x494
{

public:

	CDevilSquareGround();
	virtual ~CDevilSquareGround();

	void Init(int Index);
	void Clear();
	void SetBonus(int index, int zen, int exp);
	void ApplyBonusRate(float fRewardExpRate);
	void Set(WORD type, int starttime, int endtime);
	void SetBoss(WORD type, int starttime, int x,  int y,  int tx, int ty);
	long GetObjCount();	// dump 1403A2C70: users of the square list
	void CheckUsersOnConnect();	// dump 1403A2810: removes left users and expired reservations
	BOOL EnterReservedUser(int aIndex);	// dump 1403A2920
	BOOL ReserveEnter(char * szAccountID, char * szName);	// dump 1403A2A60
	void RegenBossMonster(int currtime);
	WORD GetMonsterType(int currtime);
	void SendRankingInfo(LPOBJ lpObj);
	void ClearScore();
	void SortScore();
	void InsertObj(LPOBJ lpObj);
	void SendScore();
	BOOL AddUser(int aIndex);
	BOOL DelUser(int aIndex);

private:

	DevilSquareMonsterInfo m_DevilSquareMonsterInfo[MAX_ST_DEVILSQUARE_MONSTER];	// 4
	DevilSquareBossMonsterInfo m_DevilSquareBossMonsterInfo[MAX_ST_DEVILSQUARE_MONSTER];	// F4
	std::vector<OBJECTSTRUCT *> m_DevilSquareRankList;	// 2D4
	PMSG_DEVILSQUARERESULT m_DevilSquareScoreInfoTOP10;	// 2E4
	int m_iIndex;	// 3F4
	int m_Bonus[4][2];	// 3F8
	long m_dwObjCount;	// 418
	int m_BonusScoreTable[MAX_TYPE_PLAYER][MAX_DEVILSQUARE_GROUND];	// 41C
	CRITICAL_SECTION m_criti;	// dump +0x600, also of m_vtUser
	int m_iUserIndex[10];
	std::vector<DEVILSQUARE_USER> m_vtUser;	// dump +0x2D8: reserved and entered users
};


#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

