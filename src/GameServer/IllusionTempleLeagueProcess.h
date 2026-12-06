//////////////////////////////////////////////////////////////////////
// IllusionTempleLeagueProcess.h
#ifndef ITL_PROCESS_H
#define ITL_PROCESS_H

#include "user.h"
#include <list>

struct __ITL_OBJECT_DATA
{
	int m_nIndex;
	WORD m_wType;
	WORD m_wPosNum;
	BYTE m_byStatus;
	BYTE byMapTagIndex;
};

struct __ITL_GUILD_DATA
{
	__ITL_GUILD_DATA()
	{
		this->nGuild = 0;
		this->bRequest = false;
		this->bEntered = false;
		this->byITLType = 0;
		this->nPartyNo = -1;
		this->bDBSave = false;
		this->byWin = -1;
		this->byLose = -1;
		this->byTeamIndex = -1;
		this->byOccupiedCount = 0;
		this->byEnterCount = 0;
		this->nRequestUserIndex = -1;
		memset(this->szGName, 0, MAX_GUILD_LEN+1);
	}

	int nGuild;
	int nRequestUserIndex;
	bool bRequest;
	bool bEntered;
	BYTE byITLType;
	int nPartyNo;
	char szGName[MAX_GUILD_LEN + 1];
	bool bDBSave;
	BYTE byWin;
	BYTE byLose;
	BYTE byTeamIndex;
	BYTE byOccupiedCount;
	BYTE byEnterCount;
};

struct __ITL_ENTER_PLAYER_NAME
{
	__ITL_ENTER_PLAYER_NAME()
	{
		this->EnteredIndex = -1;
		memset(this->PlayerName, 0, MAX_ACCOUNT_LEN + 1);
	}

	int EnteredIndex;
	char PlayerName[MAX_ACCOUNT_LEN + 1];
};

struct __ITL_TIME_TABLE
{
	BYTE nHour;
	BYTE nMin;
	BYTE nType;
};

struct __ITL_USER_DATA
{
	__ITL_USER_DATA()
	{
		this->m_nIndex = -1;
	}

	int m_nIndex;
	BYTE m_btTeam;
	int m_dwSkillProdectionTime;
	int m_dwSkillRestraintTime;
	BYTE m_btUserKillCount;
	BYTE m_byOccupiedCount;
	BYTE m_byInvalidationCount;
	bool m_bReward;
	bool m_bEnterOk;
	int m_nPartyIdx;
	int m_nGuildIdx;
	int m_nRelicsInvenPos;
};

// Local SDK runtime counterpart of S22 sub_1404CAFB0: retained world
// index, original monster class and regen slot0..31. No packet/DB ABI.
struct ITL_MONSTER_DATA
{
	int m_nIndex;
	WORD m_wType;
	short m_wPosNum;
};

struct ITL_NPC_POSITIONINFO
{
	WORD wNpcType;
	BYTE byMapNumber;
	BYTE byDistance;
	BYTE byX;
	BYTE byY;
	BYTE byDir;
	BYTE byMapTagIndex;
};

enum ITL_DAY_TYPE	// WhatIsTodayTypeOfITL
{
	ITL_TYPE_NONE = 0,
	ITL_TYPE_LEAGUE = 1,
	ITL_TYPE_SEMIFINAL = 2,
	ITL_TYPE_FINAL = 3,
	ITL_TYPE_REWARD = 4,
};

enum ITL_STATE
{
	ITL_STATE_NONE = 0,
	ITL_STATE_READY = 1,
	ITL_STATE_PLAYING = 2,
	ITL_STATE_END = 3,
	ITL_STATE_ROUNDBREAK = 4,
};

enum ITL_ENTER_RESULT	// BF:5A / BF:5B
{
	ITL_ENTER_OK = 0x00,
	ITL_ENTER_ERROR_NOPARTY = 0x01,
	ITL_ENTER_ERROR_NOGUILD = 0x02,
	ITL_ENTER_ERROR_ONLYPARTYLEADER = 0x03,
	ITL_ENTER_ERROR_NEEDFIVE = 0x04,
	ITL_ENTER_ERROR_LEVEL = 0x05,
	ITL_ENTER_ERROR_NOPARTYGUILD = 0x06,
	ITL_ENTER_ERROR_NOCHANGERING = 0x07,
	ITL_ENTER_ERROR_NOTTIMING = 0x08,
	ITL_ENTER_ERROR_NOTMARKETMAP = 0x0A,
	ITL_ENTER_ERROR_USINGINTERFACE = 0x0B,
	ITL_ENTER_ERROR_PKMAN = 0x0C,
	ITL_ENTER_ERROR_PARTYERROR = 0x0D,
	ITL_ENTER_ERROR_FULLSLOT = 0x0E,
	ITL_ENTER_ERROR_DUELLING = 0x0F,
	ITL_ENTER_ERROR_GUILDWAR = 0x10,
	ITL_ENTER_ERROR_NORIDING = 0x11,
	ITL_ENTER_ERROR_NOSEMIFINAL = 0x12,
	ITL_ENTER_ERROR_NOFINAL = 0x13,
	ITL_ENTER_ERROR_ALREADYREQ = 0x14,
	ITL_ENTER_ERROR_USERCOUNTOVER = 0x15,	// MaxPlayerEnter
	ITL_ENTER_ERROR_REENTER_NOTIMING = 0xF8,
	ITL_ENTER_ERROR_REENTER_PARTYERROR = 0xF9,
	ITL_ENTER_ERROR_REENTER_CANNOTFIND = 0xFA,
	ITL_ENTER_ERROR_GUILDCOUNTOVER = 0xFD,	// MaxGuildEnter
	ITL_ENTER_ERROR_SAMEGUILD = 0xFE,
	ITL_ENTER_ERROR_INTERNAL = 0xFF,
};

enum ITL_RELAY_TYPE	// F0:FD -> 7E:0A, sent back by the DataServer to every GameServer of the group
{
	ITL_RELAY_PACKET = 0,	// the packet after the header goes to every user
	ITL_RELAY_BEFORE_READY = 1,	// 0x92 type 14 to the users of Loren Market
};

// DS (requests F0:A1..AD, answers 7E; DataServer dump sub_140027260..1400278A0, IGC_ITL_* procedures)

#pragma pack (1)
struct _tagPMSG_REQ_SAVE_ITL_GUILDPOINT	// C1 F0:A1, 24 bytes (IGC_ITL_UpdateGuildPoint)
{
	PBMSG_HEAD2 h;
	char GuildName[MAX_GUILD_LEN + 1];	// 4
	BYTE btUnk13[3];
	int nType;	// 16
	BYTE byWin;	// 20
	BYTE byLose;	// 21
	BYTE byOccCnt;	// 22
	BYTE byEnterCnt;	// 23
};

struct _tagPMSG_REQ_SAVE_ITL_USERPOINT	// C1 F0:A2, 48 bytes (IGC_ITL_UpdateUserPoint)
{
	PBMSG_HEAD2 h;
	char UserName[MAX_ACCOUNT_LEN + 1];	// 4
	char GName[MAX_GUILD_LEN + 1];	// 15
	int nOccupiedCount;	// 24
	int nKillPoint;	// 28
	int nInvalidationCount;	// 32
	int nType;	// 36
	int nEnterCount;	// 40
	int nWin;	// 44
};

struct _tagPMSG_REQ_ITL_GUILDCOUNT_REQ	// C1 F0:AB, 24 bytes (IGC_ITL_GetGuildCnt) -> 7E:04
{
	PBMSG_HEAD2 h;
	char GuildName[MAX_GUILD_LEN + 1];	// 4
	BYTE btUnk13[3];
	int nUserIndex;	// 16
	WORD wMapSvrNum;	// 20
	BYTE btUnk22[2];
};

struct _tagPMSG_REQ_ITL_USERCOUNT_REQ	// C1 F0:AC, 20 bytes (IGC_ITL_GetUserEnterCnt) -> 7E:05
{
	PBMSG_HEAD2 h;
	char CharName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btUnk15;
	int nUserIndex;	// 16
};

struct _tagPMSG_REQ_ITL_GUILDRANKRENEW	// C1 F0:A5, 5 bytes (IGC_ITL_RenewGuildRank)
{
	PBMSG_HEAD2 h;
	BYTE byITLType;	// 4
};

struct _tagPMSG_REQ_ITL_GUILDRANK	// C1 F0:A6, 4 bytes (IGC_ITL_GetGuildRank) -> 7E:01
{
	PBMSG_HEAD2 h;
};

struct _tagPMSG_REQ_ITL_GUILD_TOURNAMENTRANK	// C1 F0:A7, 5 bytes (IGC_ITL_GetTournament) -> 7E:02
{
	PBMSG_HEAD2 h;
	BYTE byITLType;	// 4
};

struct _tagPMSG_REQ_ITL_RENEW_REWARD	// C1 F0:A8, 6 bytes
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};

struct _tagPMSG_REQ_ITL_GET_REWARDLIST	// C1 F0:A9, 6 bytes (IGC_ITL_GetUserRewardList) -> 7E:09
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};

struct _tagPMSG_REQ_ITL_REWARD_GOTRECEIVED	// C1 F0:AA, 15 bytes (IGC_ITL_GiveReward)
{
	PBMSG_HEAD2 h;
	char CharName[MAX_ACCOUNT_LEN + 1];	// 4
};

struct SDHP_ITL_RELAY	// C1 F0:FD (dump sends F0:AD, the DataServer handles FD) -> C1 7E:0A to every GameServer of the group, 8 + packet
{
	PBMSG_HEAD2 h;
	BYTE btType;	// 4 - ITL_RELAY_TYPE
	BYTE btUnk5[3];
	// 8: client packet (ITL_RELAY_PACKET)
};

struct _tagPMSG_ANS_ITL_GUILDCOUNTANS	// C1 7E:04, 12 bytes
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4
	BYTE byCount;	// 8
	BYTE btUnk9[3];
};

struct _tagPMSG_ANS_ITL_USERCOUNTANS	// C1 7E:05, 12 bytes
{
	PBMSG_HEAD2 h;
	int nUserIndex;	// 4
	BYTE byCount;	// 8
	BYTE btUnk9[3];
};

struct _tagPMSG_ANS_ITL_GUILDRANK	// C2 7E:01 league rank (up to 56) / 7E:02 tournament (up to 6), 6 + count * 13
{
	PWMSG_HEAD2 h;
	BYTE byGuildCount;	// 5
	// 6: __ITL_GUILD_RANK
};

struct _stITLRewardList	// 24 bytes
{
	BYTE byRank;	// 0
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 1
	char szGuildName[MAX_GUILD_LEN + 1];	// 12
	BYTE byEnterCount;	// 21
	BYTE byPoint;	// 22
	BYTE byGotReward;	// 23
};

struct _tagPMSG_ANS_ITL_REWARDLIST	// C2 7E:09, 6 + count * 24
{
	PWMSG_HEAD2 h;
	BYTE byCount;	// 5
	// 6: _stITLRewardList
};

// client <-> GameServer (BF)

struct PMSG_REQ_ACCEPTENTER_ITL	// C1 BF:5B, 5 bytes - 0 agree, other refuse
{
	PBMSG_HEAD2 h;
	BYTE byEnterOK;	// 4
};

struct PMSG_ANS_ITL_RESULT	// C1 BF:5B re-enter (BF:5F) / BF:69 reward, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE byResult;	// 4
};

struct PMSG_REQ_ITL_USE_MAGIC	// C1 BF:67, 9 bytes
{
	PBMSG_HEAD2 h;
	BYTE MagicNumberH;	// 4
	BYTE MagicNumberL;	// 5
	BYTE TargetIndexH;	// 6
	BYTE TargetIndexL;	// 7
	BYTE btDis;	// 8
};
#pragma pack ()

#pragma once
class CIllusionTempleLeagueProcess
{
public:
	CIllusionTempleLeagueProcess();
	virtual ~CIllusionTempleLeagueProcess();
	friend class CIllusionTempleLeagueEvent;

	void ITL_ProcessInit(int nTempleNum);
	void ClearUserData(int nIndex);
	void CheckSync();

	void Proc_ITL(INT64 nCurTime);
	void Proc_ITLState_RoundBreak(INT64 nCurTime);
	void Proc_ITLState_None(INT64 nCurTime);
	void Proc_ITLState_Ready(INT64 nCurTime);
	void Proc_ITLState_Playing(INT64 nCurTime);
	void Proc_ITLState_End(INT64 nCurTime);

	void Set_ITLState(BYTE btState);
	BYTE GetIllusionTempleLeagueState();

	void Set_ITLState_None();
	void Set_ITLState_Ready();
	void Set_ITLState_RoundBreak();
	void Set_ITLState_Playing();
	void Set_ITLState_End();

	BOOL EnterUserIllusionTempleLeague(int aIndex, BYTE btTempleIndex, int nGuildIdx, int nPartyIdx);
	BOOL LeaveUserIllusionTempleLeague(int aIndex);

	bool CanStartITLBattle(BYTE & ALLIED, BYTE & ILLUSION);
	void CheckUsersOnConnect();

	int GetEnterRemainTimeMin();

	int SearchRelicsItem(int iIndex);
	void DeleteAllRelicsItem();
	int FindITLUser(int index);
	void DropRelicsItem(int iIndex, BYTE byAct);
	void SetRelicsInventoryPos(int aIndex, BYTE btPos);

	void SendRelicsUserInfo(OBJECTSTRUCT *lpObj, BYTE byGet);


	void AddITLNpcInfo(WORD wNpcType, BYTE byMapNumber, BYTE byDistance, BYTE byX, BYTE byY, BYTE byDir);
	void ResetITLPosNum();
	void ResetITLNpcInfo();	// dump 1404C8D70
	void RemoveAllObj();

	void SendRelicsError(OBJECTSTRUCT *lpObj, int index, BYTE byError, BYTE byAct);
	void Check_GetRelics(OBJECTSTRUCT *lpNpc, OBJECTSTRUCT *lpObj, WORD wNpcType);
	void GetRelics(OBJECTSTRUCT *lpNpc, OBJECTSTRUCT *lpObj, WORD wNpcType);
	void Check_RegisterRelics(OBJECTSTRUCT *lpNpc, OBJECTSTRUCT *lpObj);
	void RegisterRelics(OBJECTSTRUCT *lpNpc, OBJECTSTRUCT *lpObj);

	void FirstRegen_OccupiedStone();
	void FirstRegen_CursedStone();
	void RegenCursedStoneStatus(BYTE byRound);

	void SetStatusRegenTime();
	void AddITLOccupiedStonePos(WORD wNpcType, int index, int Count, BYTE byMapTagIndex);
	void AddITLCursedStonePos(WORD wNpcType, int index, BYTE byMapTagIndex);
	void SetNpc();
	void SetMonster();	// stage SpawnMonster (IllusionTemple_League_Monster.xml)
	void RegenMonster();	// revives the dead temple monsters when a relic is taken
	void RegenOccupiedStoneStatus();

	void SendNoticeMessage(char *lpMsg);
	void Send_ITL_StoneInfo(int userindex, WORD wNpcType, BYTE byState, int NpcIndex, BYTE byMapTagIndex);
	void Send_ITL_PlayState(BYTE btTeam);
	void SendIllusionTempleLeagueState(BYTE btTempleState, int nIndex);

	BYTE GetUserTeam(int nIndex);
	void IncUserKillCount(int nIndex);

	void ITL_UseSkill(int nIndex, WORD wSkillNumber, int nTargetIndex, BYTE btDis);
	void ITLSkillProc(OBJECTSTRUCT *lpObj);
	void Send_ITL_SkillEnd(OBJECTSTRUCT *lpObj, WORD wSkillNumber);
	int UseSkillProdection(OBJECTSTRUCT *lpObj);
	int UseSkillRestraint(OBJECTSTRUCT *lpObj, OBJECTSTRUCT* lpTargetObj);
	int UseSkillTeleport(OBJECTSTRUCT *lpObj);
	int UseSkillShieldBurn(OBJECTSTRUCT *lpObj, OBJECTSTRUCT* lpTargetObj);
	void SendUseSkillResult(int nIndex, int nTargetIndex, WORD wSkillNumber, BYTE btResult);

	void ITLUserDie(OBJECTSTRUCT* lpObj);
	void GetOccupiedStoneCount(BYTE &byAllied, BYTE &byIllusion);

	void CalCursetTempleResult();
	void DropChaosGem(int nIndex);

	void SendAllUserAnyMsg(char *lpMsg);

	int GetRealRemainTimeMin();

	BOOL CheckSkillProdection(int iIllusionTempleIndex);
	BOOL CheckSkillRestraint(int iIllusionTempleIndex);

	void SendITLResult();

	BYTE Find_SameGuild(int nGuildIdx, int &nUserIndex);
	BYTE Find_GuildSlot(int nGuildIdx, BYTE &bySlotNum);
	BYTE IsEmptySlot(BYTE bySlotNum);
	BYTE Find_EmptyGuildSlot(int nGuildNum, BYTE &byEmptySlot);
	
	BYTE DeleteGuild(int nGuildIdx);

	BYTE SetGuild(int nGuildIndex, BYTE bySlotOrder, BYTE byITLType, int nPartyIdx, int nUserIndex);

	void GDSaveITLGuildPoint(char* GuildName, int Type, BYTE btWin, BYTE btLos, BYTE byOccCnt, BYTE byEnterCnt);
	void GDSaveITLUserPoint(int index, char* UserName, char* GuildName, int nOccupiedCount, int KillPoint, int nInvalidationCount, int nType, int nEnterCount, int nWin);

	BYTE FindSameNameIndex(char *Name);
	void DeleteAllName();

	void MoveToStartPoint_WhenRoundBreak();

	BYTE FindGuildInfo(int nGuildIdx, BYTE &byTeam, int &nPartyIndex);

	int ReEnterUserIllusionTempleLeague(int aIndex, BYTE btTempleIndex, int nGuildIdx, int nPartyIdx, int nUserArrayNo, BYTE TeamIdx);

	void CalcKillCountByTeam(BYTE &byAlliedKillSum, BYTE &byIllusionKillSum);
	void ResetUserFlag_DoingRelicsThing(OBJECTSTRUCT *lpObj);
	void CancleStoneStateProcess(WORD wNpcType, BYTE byState);
	int GetRelicsUserIndex(OBJECTSTRUCT *lpObj);

	void ResetTimeVariables();
	bool GetEntrance() { return this->m_bEntrance; }
	void SetAllCheckSync() { this->m_bAllCheckSync = true; }
	bool GetAllCheckSync() { return this->m_bAllCheckSync; }

private:
	// Local current-object checks around the native ten-user/two-guild room.
	LPOBJ GetUser(int iSlot, bool bWaiting = false);
	LPOBJ GetStone(__ITL_OBJECT_DATA* lpInfo);
	LPOBJ GetMonster(ITL_MONSTER_DATA* lpInfo);
	bool IsStone(LPOBJ lpNpc);
	void CloseUsers();

	CRITICAL_SECTION			m_critUserData;
	__ITL_USER_DATA				m_UserData[10];
	__ITL_ENTER_PLAYER_NAME		m_EnteredPlayerName[10];
	DWORD						m_dwViewSkillState[10];
	CRITICAL_SECTION			m_criGuildData;
	__ITL_GUILD_DATA			m_GuildDataSave[2];
	int							m_nUserCount;
	int							m_nTempleNumber;
	BYTE						m_btIllusionTempleLeagueState;
	__ITL_OBJECT_DATA			m_Cursed_StoneStatus;
	__ITL_OBJECT_DATA			m_Occupied_StoneStatus[10];
	bool						m_bEntrance;
	BYTE						m_byITLRound;
	bool						m_bITLRoundStartFail;
	bool						m_bNobodyWinLose;
	INT64 m_StatusRegenTime;	// QWORD monotonic ms deadline; -1 disables pending cursed-stone regen.
	INT64 m_nRemainTimeMin;	// Signed QWORD minutes until the selected stage schedule.
	INT64 m_nRemainTimeMsec;	// Signed QWORD remaining ms; -1 before announcement setup.
	INT64 m_nTickCount;	// QWORD monotonic ms of the last state update.
	INT64 m_nNextTimeMin;	// QWORD monotonic ms deadline for the next minute update.
	int							m_nRoundBreakCount;
	bool						m_bRoundBreak;
	int							m_nEventEndRemainTime;
	bool						m_bGameEndPosMove;
	bool						m_bSendMsgBeforeReady;
	bool						m_bSendMsgBeforePlay;
	int							m_nAlliedUserCount;
	int							m_nIllusionUserCount;
	BYTE						m_btWinTeam;
	BYTE						m_btLoseTeam;
	bool						m_bAllCheckSync;
	BYTE						m_byIllusionTeamPoint;
	BYTE						m_byAlliedTeamPoint;
	std::list<__ITL_TIME_TABLE> m_lst_ITL_Today_StartTime;
	ITL_NPC_POSITIONINFO		m_ITLNpcInfo[11];
	std::vector<ITL_MONSTER_DATA> m_vtMonsterInfo;	// index/class/slot of this temple's original32 monster entries.
	BYTE						m_byNpcCount;
	bool						m_bIsSetNpc;
	bool						m_bFirstRegen_CursedStone;
	bool						m_bFirstRegen_OccStone;
	bool						m_bIsSetMonster;	// dump +0x69F: SetMonster done this game (reset with the other flags at the end)
	bool						m_bSendResult;
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

