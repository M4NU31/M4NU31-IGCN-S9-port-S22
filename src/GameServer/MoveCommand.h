//////////////////////////////////////////////////////////////////////
// MoveCommand.h
#ifndef MOVECOMMAND_H
#define MOVECOMMAND_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "user.h"

#define MAX_MOVE_COMMAND 120	// S22 dump CMoveCommand::Load 14054C38B (0x78); the shipped MoveReq.xml has 76 warps

typedef struct
{
	int Index;	// 0
	char Name[255];	// 3
	char EngName[255];	// 103
	int NeedZen;	// 204
	int NeedLevel;	// 208
	int MaxLevel;
	int GateNumber;	// 20C
	// S22 MoveReq.xml (dump record of 0x224 bytes, CMoveCommand::Load 14054C070)
	int ReqVipLevel;	// dump +0x210: VIP level of ReqVipLevel (as_int(-1) through 1404B6630), checked by Move (14054CCC9); Lua NeedVipLevel
	int DifficultyOrder;	// dump +0x218: no native reader (client list order), Lua WarpData DifficultyOrder only
	int AlphabetOrder;	// dump +0x21C: no native reader (client list order), Lua WarpData AlphabetOrder only
	int MonsterClassification;	// dump +0x220: boss monster class shown in the warp window (C2 59:06), -1 none
} MOVE_COMMAND_DATA, *LPMOVE_COMMAND_DATA;

#define MAX_MOVE_LEVEL 200	// S22 dump CMoveCommand::LoadMoveLevel 14054C5FF (0xC8)

// S22 MoveLevel.xml <Move> (dump record of 0x1C bytes, 14054C410): level range of a map rectangle for the summons and the
// marry teleport (14054C680 / 14054C6D0)
typedef struct
{
	int MoveLevel;	// 0 - Level, minimum level (-1 no entry)
	int MaxLevel;	// 4 - MaxLevel, 0 not limited
	int MapNumber;	// 8
	int X;	// C
	int Y;	// 10
	int TX;	// 14
	int TY;	// 18
} MOVE_MOVE_LEVEL, *LPMOVE_MOVE_LEVEL;

#define MAX_FAVORITE_WARP	5

#pragma pack (1)
struct FAVORITE_WARP	// 4 bytes
{
	short sWarpIndex;	// 0 - MoveCommand index, -1 empty
	short sMapNumber;	// 2
};

struct SDHP_REQ_FAVORITE_WARP_LOAD	// C1 6D:00, 20 bytes (dump 1403CBDA0, JGGetCharacterInfo)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN+1];	// 8
	BYTE btUnk19;
};

struct SDHP_ANS_FAVORITE_WARP_LOAD	// C1 6D:00, 40 bytes (DataServer dump 140025400, IGC_FavouriteWarpData)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN+1];	// 8
	BYTE btCount;	// 19
	FAVORITE_WARP Warp[MAX_FAVORITE_WARP];	// 20
};

struct SDHP_REQ_FAVORITE_WARP_SAVE	// C1 6D:01, 36 bytes (dump 1403CBF50 -> DataServer 140025680)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN+1];	// 4
	BYTE btCount;	// 15
	FAVORITE_WARP Warp[MAX_FAVORITE_WARP];	// 16
};

struct PMSG_REQ_FAVORITE_WARP_SAVE	// C1 59:xx (any sub but 01), 28 bytes (dump 14061EE10)
{
	PBMSG_HEAD2 h;
	int iCount;	// 4
	FAVORITE_WARP Warp[MAX_FAVORITE_WARP];	// 8
};

struct PMSG_FAVORITE_WARP_LIST	// C1 59:04, 28 bytes (dump 1403CBE50)
{
	PBMSG_HEAD2 h;
	int iCount;	// 4
	FAVORITE_WARP Warp[MAX_FAVORITE_WARP];	// 8
};
#pragma pack ()

class CMoveCommand
{

private:

	int FindIndex(char* mapname);
	int FindIndex(int iMapIndex);

public:

	CMoveCommand();
	virtual ~CMoveCommand();

	void Init();
	int Load(char* Buffer, int iSize);
	int Load(char* filename);
	int LoadMoveLevel(char* filename);
	int GetMoveLevel(int mapnumber, int x, int y);	// dump 14054C680
	int GetMoveMaxLevel(int mapnumber, int x, int y);	// dump 14054C6D0
	int CheckMainToMove(LPOBJ lpObj);
	int CheckEquipmentToMove(LPOBJ lpObj, int iTargetMapNumber, bool bSendMessage = true);	// dump 14054C890; false when the caller sends its own text
	int CheckInterfaceToMove(LPOBJ lpObj);
	int Move(LPOBJ lpObj, int iMapIndex);
	LPMOVE_COMMAND_DATA GetMoveCommandData(int nMapIndex);

	// favorite warps of the warp window (IGC_FavouriteWarpData)
	void GDReqFavoriteWarpLoad(int aIndex);
	void DGAnsFavoriteWarpLoad(SDHP_ANS_FAVORITE_WARP_LOAD * lpMsg);
	void CGReqFavoriteWarpSave(PMSG_REQ_FAVORITE_WARP_SAVE * lpMsg, int aIndex);

	void GCSendWarpMonsterInfo(LPOBJ lpObj);	// dump 14054D1F0: C2 59:06
	int GetEventNotifyMoveCost() { return this->m_iEventNotifyMoveCost; }
	bool GetLorenWarpRestriction() { return this->m_bLorenWarpRestriction; }
	// S22 warp to the event square of an event (C2S 8E:02 btEventType, dump 14054CF90)
	BOOL MoveEventSquare(LPOBJ lpObj, int iEventType);
private:
	int m_iEventNotifyMoveCost;	// S22 <WarpSettings EventNotifyMoveCost> (dump +0x116C8, as_int(20000))
	bool m_bLorenWarpRestriction;	// S22 <WarpSettings LorenWarpRestriction> (dump +0x116CC, as_bool(true))


	MOVE_COMMAND_DATA m_MoveCommandData[MAX_MOVE_COMMAND];
	MOVE_MOVE_LEVEL m_MoveLevel[MAX_MOVE_LEVEL];
	
};

extern CMoveCommand gMoveCommand;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

