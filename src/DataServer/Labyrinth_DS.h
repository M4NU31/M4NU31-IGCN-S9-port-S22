//////////////////////////////////////////////////////////////////////
// Labyrinth_DS.h
// S22: Labyrinth_DS of the dump (object g_LabyrinthDS 1402DE120, RTTI .?AVLabyrinth_DS@@, 0x7408 bytes,
// 14004F150..140051233). Labyrinth of Dimensions user info and league (IGC_Labyrinth_* / IGC_LabyrinthLeague*).
// ExDataServer head 77 (C2): 77:00 user info, 77:01 league group and top level group, 77:02 league log, 77:03 save of
// points and visited floors, 77:04 league update (new groups, prize winners -> 77:05).
#ifndef LABYRINTH_DS_H
#define LABYRINTH_DS_H

#pragma once

#define MAX_LABYRINTH_FLOOR_DATA	50	// 0x32 VisitedFloor (binary)
#define MAX_LABYRINTH_LEAGUE_MEMBER	5
#define MAX_LABYRINTH_LEAGUE_LEVEL	4

#pragma pack(push, 1)
struct LABYRINTH_LEAGUE_USER	// 0x38 bytes
{
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x00
	char szName[MAX_ACCOUNT_LEN+1];			// +0x0B
	BYTE btPad16[2];						// +0x16
	INT64 i64Point;							// +0x18 Point
	WORD wRank;								// +0x20 1..5 of the group (0 none)
	BYTE btClass;							// +0x22 Class
	BYTE btPad23[5];						// +0x23
	INT64 i64Unk28;							// +0x28 second key of the ranking (ascending), never set
	BYTE btRanked;							// +0x30 set on the entry of the same index of the rank given
	BYTE btPad31[7];						// +0x31
};
static_assert(sizeof(LABYRINTH_LEAGUE_USER) == 0x38, "LABYRINTH_LEAGUE_USER size");

struct LABYRINTH_LEAGUE_GROUP	// 0x128 bytes
{
	int iGroupNum;							// +0x00 GroupNum
	int iGroupLevel;						// +0x04 GroupLevel 0..3
	int iCount;								// +0x08
	BYTE btPad0C[4];						// +0x0C
	LABYRINTH_LEAGUE_USER m_User[MAX_LABYRINTH_LEAGUE_MEMBER];	// +0x10
};
static_assert(sizeof(LABYRINTH_LEAGUE_GROUP) == 0x128, "LABYRINTH_LEAGUE_GROUP size");

struct LABYRINTH_LEAGUE_WINNER	// 0x1C bytes (77:04 -> 77:05)
{
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x00
	char szName[MAX_ACCOUNT_LEN+1];			// +0x0B
	BYTE btPad16[2];						// +0x16
	int iLevel;								// +0x18 league level of the last month 0..3
};
static_assert(sizeof(LABYRINTH_LEAGUE_WINNER) == 0x1C, "LABYRINTH_LEAGUE_WINNER size");

struct SDHP_REQ_LABYRINTH_INFO	// C2 77:00 / 77:01 GS -> ExDataServer (14003B820 / 14003B8E0)
{
	PWMSG_HEAD2 h;							// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x05
	char szName[MAX_ACCOUNT_LEN+1];			// +0x10
	BYTE btPad1B;							// +0x1B
	int aIndex;								// +0x1C
	BYTE btParam;							// +0x20 77:01: third parameter of IGC_Labyrinth_LoadUserLeagueData
};

struct SDHP_ANS_LABYRINTH_INFO	// C2 77:00 ExDataServer -> GS, 0x4C bytes (14003B820)
{
	PWMSG_HEAD2 h;							// +0x00
	BYTE btPad05[3];						// +0x05
	int aIndex;								// +0x08
	BYTE btResult;							// +0x0C 0 ok, Result of IGC_Labyrinth_LoadUserInfo, 1 no row
	BYTE btPad0D[3];						// +0x0D
	int iPoint;								// +0x10
	int iTodayClear;						// +0x14
	BYTE btVisitedFloor[MAX_LABYRINTH_FLOOR_DATA];	// +0x18
	BYTE btPad4A[2];						// +0x4A
};
static_assert(sizeof(SDHP_ANS_LABYRINTH_INFO) == 0x4C, "SDHP_ANS_LABYRINTH_INFO size");

struct SDHP_ANS_LABYRINTH_LEAGUE_INFO	// C2 77:01 ExDataServer -> GS, 0x140 bytes (14003B8E0)
{
	PWMSG_HEAD2 h;							// +0x00
	BYTE btPad05[3];						// +0x05
	int aIndex;								// +0x08
	BYTE btResult;							// +0x0C 0 ok, 1 no data
	BYTE btPad0D[3];						// +0x0D
	int iTopLevelGroup;						// +0x10
	BYTE btPad14[4];						// +0x14
	LABYRINTH_LEAGUE_GROUP m_Group;			// +0x18
};
static_assert(sizeof(SDHP_ANS_LABYRINTH_LEAGUE_INFO) == 0x140, "SDHP_ANS_LABYRINTH_LEAGUE_INFO size");

struct SDHP_REQ_LABYRINTH_LEAGUE_LOG	// C2 77:02 GS -> ExDataServer (14003B980)
{
	PWMSG_HEAD2 h;							// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x05
	char szName[MAX_ACCOUNT_LEN+1];			// +0x10
	BYTE btPad1B;							// +0x1B
	int aIndex;								// +0x1C
	int iValue1;							// +0x20 IGC_LabyrinthLeagueLogSetSave parameter 3
	int iValue2;							// +0x24 parameter 4
};

struct SDHP_REQ_LABYRINTH_SAVE_POINT	// C2 77:03 GS -> ExDataServer (14003B9B0)
{
	PWMSG_HEAD2 h;							// +0x00
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x05
	char szName[MAX_ACCOUNT_LEN+1];			// +0x10
	BYTE btPad1B;							// +0x1B
	int aIndex;								// +0x1C
	int iValue;								// +0x20 IGC_LabyrinthLeagueSavePoint parameter 3
	BYTE btVisitedFloor[MAX_LABYRINTH_FLOOR_DATA];	// +0x24
	BYTE btPad56[2];						// +0x56
	INT64 i64Point;							// +0x58 parameter 4
};

struct SDHP_REQ_LABYRINTH_LEAGUE_UPDATE	// C2 77:04 GS -> ExDataServer (14003B9F0)
{
	PWMSG_HEAD2 h;							// +0x00
	BYTE btPad05[3];						// +0x05
	int iMonth;								// +0x08 current month
	int iCheckMonth;						// +0x0C 1: prize of the month when CurMonth changes
};

struct SDHP_LABYRINTH_LEAGUE_WINNER	// C2 77:05 ExDataServer -> GS of the winner (or of the request when offline), 0x28 bytes (14003B9F0)
{
	PWMSG_HEAD2 h;							// +0x00
	BYTE btPad05[3];						// +0x05
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x08
	char szName[MAX_ACCOUNT_LEN+1];			// +0x13
	BYTE btPad1E[2];						// +0x1E
	int iLevel;								// +0x20
	int iOffline;							// +0x24 1: the winner is not connected
};
static_assert(sizeof(SDHP_LABYRINTH_LEAGUE_WINNER) == 0x28, "SDHP_LABYRINTH_LEAGUE_WINNER size");
#pragma pack(pop)

class Labyrinth_DS
{
public:
	Labyrinth_DS();							// 14004F150
	virtual ~Labyrinth_DS();				// 14004F180

	BOOL Connect();							// 14004F1E0
	BYTE GetUserInfo(char * szAccountID, char * szName, int * lpPoint, int * lpTodayClear, BYTE * lpVisitedFloor);	// 14004F280
	BYTE GetUserLeagueData(char * szAccountID, char * szName, BYTE btParam, LABYRINTH_LEAGUE_GROUP * lpGroup, int * lpTopLevelGroup);	// 14004F3C0
	void LeagueLogSetSave(char * szAccountID, char * szName, int iValue1, int iValue2);	// 14004F8A0
	void LeagueSavePoint(char * szAccountID, char * szName, int iValue, INT64 i64Point, BYTE * lpVisitedFloor);	// 14004F8E0
	void LeagueUpdate(int iCheckMonth, int iMonth, std::vector<LABYRINTH_LEAGUE_WINNER> * lpWinner);	// 14004F990

	static void RankGroup(LABYRINTH_LEAGUE_GROUP * lpGroup);	// inlined twice in the dump (14004F50D / 14004FACE)

	CQuery m_DBQuery;						// +0x08
};

extern Labyrinth_DS g_LabyrinthDS;

void GDReqLabyrinthInfo(int aIndex, SDHP_REQ_LABYRINTH_INFO * lpMsg);				// 77:00 14003B820
void GDReqLabyrinthLeagueInfo(int aIndex, SDHP_REQ_LABYRINTH_INFO * lpMsg);			// 77:01 14003B8E0
void GDReqLabyrinthLeagueLog(int aIndex, SDHP_REQ_LABYRINTH_LEAGUE_LOG * lpMsg);		// 77:02 14003B980
void GDReqLabyrinthSavePoint(int aIndex, SDHP_REQ_LABYRINTH_SAVE_POINT * lpMsg);		// 77:03 14003B9B0
void GDReqLabyrinthLeagueUpdate(int aIndex, SDHP_REQ_LABYRINTH_LEAGUE_UPDATE * lpMsg);	// 77:04 14003B9F0

#endif
