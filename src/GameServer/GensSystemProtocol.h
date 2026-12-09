//////////////////////////////////////////////////////////////////////
// GensSystemProtocol.h
#ifndef GENSSYSTEMPROTOCOL_H
#define GENSSYSTEMPROTOCOL_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_INFLUENCE_TYPE		3

enum INFLUENCE_TYPE
{
	//-----
	LEAVED_INFLUENCE  = -1, 
	//-----
	NONE_INFLUENCE    =  0,
	//----- 
	DUPRIAN_INFLUENCE  =  1, 
	//-----
	VANERT_INFLUENCE =  2
	//-----
};

enum USER_BATTLE_ZONE 
{	
	//-----
	BATTLE_ZONE_BLOCK   = 0,
	//-----
	BATTLE_ZONE_UNBLOCK = 1
	//-----
};

//--------------------------------------------------

struct _tagPMSG_REQ_REG_GENS_MEMBER
{
	PBMSG_HEAD2 h; //0
	BYTE bResult;  //4
}; 

struct _tagPMSG_REQ_SEGEDE_GENS_MEMBER
{
	PBMSG_HEAD2 h; //0
	BYTE bResult; //3
};

struct _tagPMSG_GENS_REWARD_CODE
{
	PBMSG_HEAD2 h; //0
	BYTE bReward;  //4
};

struct _tagPMSG_REQ_GENS_INFO
{
};

//--------------------------------------------------

// ExDataServer packets (head F8) in the S22 layout: the ExDataServer dump (DataServer GensSystemProtocol.h) and the GS
// dump handlers / senders (EDSProtocol 1403DB070.., GensSystem 1402DCC30..); the 9.5 ones had WORD indexes and other offsets
#pragma pack (push, 1)
struct _tagPMSG_ANS_GENS_INFO_EXDB	// F8:02, dump DGAnsGensInfo 1403DB070
{
	PBMSG_HEAD2 h;
	BYTE bInfluence;	// 4
	BYTE btPad05[3];
	int iContributePoint;	// 8
	BYTE bIndexH;	// C
	BYTE bIndexL;	// D
	BYTE bResult;	// E - 1 = not registered
	BYTE btPad0F;
	int iGensRanking;	// 10
	int iGensClass;	// 14
	int iUnk18;	// 18
};
static_assert(sizeof(_tagPMSG_ANS_GENS_INFO_EXDB) == 0x1C, "_tagPMSG_ANS_GENS_INFO_EXDB");

struct GENS_ABUSING_KILL_INFO	// F8:08 / F8:0A entry (PlayerData +43176 in the dump)
{
	BYTE bUse;	// 0
	char KillName[11];	// 1
	int KillCount;	// C
};
static_assert(sizeof(GENS_ABUSING_KILL_INFO) == 0x10, "GENS_ABUSING_KILL_INFO");

struct _tagPMSG_ANS_ABUSING_INFO	// F8:0A, dump 1403DB700
{
	PBMSG_HEAD2 h;
	char Name[11];	// 4
	BYTE bIndexH;	// F
	BYTE bIndexL;	// 10
	BYTE btPad11[3];
	int iKillUserCount;	// 14 - the entries read (each with its bUse)
	GENS_ABUSING_KILL_INFO KillInfo[10];	// 18
};
static_assert(sizeof(_tagPMSG_ANS_ABUSING_INFO) == 0xB8, "_tagPMSG_ANS_ABUSING_INFO");

struct _tagPMSG_ANS_GENS_REWARD_EXDB	// F8:0D, dump DGAnsGensReward 1403DB7E0
{
	PBMSG_HEAD2 h;
	BYTE bResult;	// 4
	BYTE btPad05[3];
	int iGensClass;	// 8
	BYTE bIndexH;	// C
	BYTE bIndexL;	// D
	BYTE btPad0E[2];
};
static_assert(sizeof(_tagPMSG_ANS_GENS_REWARD_EXDB) == 0x10, "_tagPMSG_ANS_GENS_REWARD_EXDB");

struct _tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB	// F8:10, dump 1403DB8A0
{
	PBMSG_HEAD2 h;
	int iDuprianMemberCount;	// 4 - influence 1
	int iVanertMemberCount;	// 8 - influence 2
	BYTE bIndexH;	// C
	BYTE bIndexL;	// D
	BYTE btPad0E[2];
};
static_assert(sizeof(_tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB) == 0x10, "_tagPMSG_ANS_GENS_MEMBER_COUNT_EXDB");

struct _tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB	// F8:07, dump 1402DD0A0
{
	PBMSG_HEAD2 h;
	char Name[11];	// 4
	BYTE btPad0F;
	int iContributePoint;	// 10
	int iUnk14;	// 14
	int iGensClass;	// 18 (9.5: +0x14)
};
static_assert(sizeof(_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB) == 0x1C, "_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB");

struct _tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB	// F8:08, dump 1402DD150
{
	PBMSG_HEAD2 h;
	char AccountID[11];	// 4
	char Name[11];	// F
	BYTE btPad1A[2];
	int iKillUserCount;	// 1C - used entries
	GENS_ABUSING_KILL_INFO KillInfo[10];	// 20
};
static_assert(sizeof(_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB) == 0xC0, "_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB");

struct _tagPMSG_REQ_GENS_REWARD_CHECK_EXDB	// F8:0C, dump 1402DECD0
{
	PBMSG_HEAD2 h;
	char Name[11];	// 4
	BYTE btPad0F;
	int iInfluence;	// 10
	BYTE bIndexH;	// 14
	BYTE bIndexL;	// 15
	BYTE btPad16[2];
};
static_assert(sizeof(_tagPMSG_REQ_GENS_REWARD_CHECK_EXDB) == 0x18, "_tagPMSG_REQ_GENS_REWARD_CHECK_EXDB");

struct _tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB	// F8:0E, dump 1402DED80
{
	PBMSG_HEAD2 h;
	char Name[11];	// 4
	BYTE bIndexH;	// F
	BYTE bIndexL;	// 10
};
static_assert(sizeof(_tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB) == 0x11, "_tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB");
#pragma pack (pop)

struct _tagPMSG_ANS_REG_GENS_MEBMER 
{
	PBMSG_HEAD2 h;   //0
	BYTE bResult;    //4  
	BYTE iInfluence; //5
};

struct _tagPMSG_ANS_SECEDE_GENS_MEMBER_EXDB 
{
	PBMSG_HEAD2 h; //0
	BYTE bResult;  //4
	BYTE bIndexH;  //5
	BYTE bIndexL;  //6
};

struct _tagPMSG_ANS_GENS_REWARD_DAY_CHECK_EXDB
{
	PBMSG_HEAD2 h;
	BYTE bIndexH;
	BYTE bIndexL;
	int iRewardDay;
};

//--------------------------------------------------

struct _tagPMSG_REQ_REG_GENS_MEMBER_EXDB //0x22 (34)
{
	PBMSG_HEAD2 h; 
	char AccountID[11];
	char Name[11];
	BYTE bInfluence;
	WORD wNumberH;
	WORD wNumberL;
	BYTE bIndexH;
	BYTE bIndexL;

	_tagPMSG_REQ_REG_GENS_MEMBER_EXDB()
	{
		memset(this->AccountID, 0x00, sizeof(this->AccountID));
		memset(this->Name, 0x00, sizeof(this->Name));
		this->bInfluence = 0;
		this->wNumberH = 0;
		this->wNumberL = 0;
		this->bIndexH = 0;
		this->bIndexL = 0;
	}
};

struct _tagPMSG_ANS_REG_GENS_MEMBER_EXDB
{
	PBMSG_HEAD2 h;   //0 
	BYTE bResult;    //4
	BYTE bInfluence; //5
	BYTE bIndexH;    //6
	BYTE bIndexL;    //7
};

struct _tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB //0x16 (22)
{
	PBMSG_HEAD2 h;
	char Name[11];
	WORD wNumberH;
	WORD wNumberL;
	BYTE bIndexH;
	BYTE bIndexL;

	_tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB()
	{
		memset(this->Name, 0x00, sizeof(this->Name));
		this->wNumberH = 0;
		this->wNumberL = 0;
		this->bIndexH = 0;
		this->bIndexL = 0;
	}
};

struct _tagPMSG_REQ_ABUSING_INFO //0x10 (16)
{
	PBMSG_HEAD2 h;
	char Name[11];
	BYTE bIndexH;
	BYTE bIndexL;
};

struct GENS_RANKING_DATA
{
	int GensClass;
	int ContributePoint;
	int RankingPosition;
	BYTE RewardItemGroup;
	WORD RewardItemNumber;
	int RewardItemCount;
};

struct _tagPMSG_GENS_MEMBER_VIEWPORT_INFO // 0x10
{
	BYTE btInfluence;     // +0x0(0x1)
	BYTE NumberH;         // +0x1(0x1)
	BYTE NumberL;         // +0x2(0x1)
	int iGensRanking;     // +0x4(0x4)
	int iGensClass;       // +0x8(0x4)
 int iContributePoint; // +0xc(0x4)
};
extern _tagPMSG_GENS_MEMBER_VIEWPORT_INFO pGensMsg;

struct _tagPMSG_SEND_GENS_MEMBER_VIEWPORT // 0x6
{
	struct PWMSG_HEAD2 h; // +0x0(0x5)
	BYTE Count;           // +0x5(0x1)
};
extern _tagPMSG_SEND_GENS_MEMBER_VIEWPORT pGensCount;

//--------------------------------------------------

struct _tagPMSG_SEND_GENS_INFO //0x16 (20)
{
	PBMSG_HEAD2 h; 
	BYTE bInfluence;
	int iGensRanking;
	int iGensClass;
	int iContributePoint;
	int iNextContributePoint;
};

struct _tagPMSG_SEND_GENS_REWARD //0x8 (8)
{
	PBMSG_HEAD2 h;
	BYTE bItemType; 
};

struct _tagPMSG_REQ_GENS_REWARD_DAY
{
	PBMSG_HEAD2 h;
	BYTE bIndexH, bIndexL;
	char Name[11];	// the character, to check its reward (Webzen: the notice only when a reward can be claimed)
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

