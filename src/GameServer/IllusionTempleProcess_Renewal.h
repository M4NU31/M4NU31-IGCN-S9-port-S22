//////////////////////////////////////////////////////////////////////
// IllusionTempleProcess_Renewal.h
#ifndef ITR_PROCESS_H
#define ITR_PROCESS_H

#include "user.h"

// S22 IGC.GameServer_R_dump.exe sub_1404D5030 ranking slice1404D5230.
// One existing result row per user; counters are counts, total score is the
// team's occupied-stone points. No character/inventory persistence is added.
#pragma pack(push, 1)
struct PMSG_REQ_SAVE_ITR_RANKING	// C1:BD:03 GS -> ExDataServer, 72 bytes; SDHP_SAVE_IT_RANKING receiver.
{
	PBMSG_HEAD2 h;
	char AccountID[11];	// 4
	char GameID[11];	// F
	BYTE btReserved1A[2];	// zero; native account/name alignment bytes
	int ServerCode;	// 1C
	INT64 i64TotalScore;	// 20 - points of the team of the user
	int Class;	// 28 - class << 4
	int iTempleNumber;	// 2C - temple + 1
	int iUserKillCount;	// 30
	int iOccupiedCount;	// 34
	int iCursedStoneCount;	// 38
	int iInvalidationCount;	// 3C
	int bWin;	// 40
	BYTE btReserved44[4];	// zero; native trailing alignment bytes
};
#pragma pack(pop)

struct __ITR_USER_DATA
{
	__ITR_USER_DATA()
	{
		this->m_nIndex = -1;
	}

	int m_nIndex;
	BYTE m_btTeam;
	DWORD m_dwSkillProdectionTime;
	DWORD m_dwSkillRestraintTime;
	BYTE m_btUserKillCount;	// dump entry +0x10
	BYTE m_byOccupiedCount;	// +0x11
	BYTE m_byCursedStoneCount;	// +0x12 S22: relics taken from the cursed stone (658)
	BYTE m_byInvalidationCount;	// +0x13
	int m_bReward;
	bool m_bEnterOk;
	int m_nPartyIdx;
	int m_nRelicsInvenPos;
};

struct __ITR_PARTYTEAM
{
	int nPartyIndex;
	int nTeamIndex;
};

struct __ITR_OBJECT_DATA
{
	int m_nIndex;
	WORD m_wType;
	short m_wPosNum;
	BYTE m_byStatus;
	BYTE byMapTagIndex;
};

struct ITR_NPC_POSITIONINFO
{
	WORD wNpcType;
	BYTE byMapNumber;
	BYTE byDistance;
	BYTE byX;
	BYTE byY;
	BYTE byDir;
	BYTE byMapTagIndex;
};

// SDK runtime spawn entry corresponding to S22 sub_1404D3190:
// world-object index, original monster class and local regen slot0..31.
// No wire/persisted ABI; retain identity when a saved index has been recycled.
struct ITR_MONSTER_DATA
{
	int m_nIndex;
	WORD m_wType;
	short m_wPosNum;
};

#pragma once
class CIllusionTempleProcess_Renewal
{
public:
	CIllusionTempleProcess_Renewal();
	virtual ~CIllusionTempleProcess_Renewal();

	void ITR_ProcessInit(int nTempleNum);
	void ClearUserData(int nIndex);
	void CheckSync();

	void Proc_ITR(INT64 nCurTime);
	void Proc_ITRState_RoundBreak(INT64 nCurTime);
	void Proc_ITRState_None(INT64 nCurTime);
	void Proc_ITRState_Ready(INT64 nCurTime);
	void Proc_ITRState_Playing(INT64 nCurTime);
	void Proc_ITRState_End(INT64 nCurTime);

	void Set_ITRState(BYTE btState);
	BYTE GetIllusionTempleState();

	void Set_ITRState_None();
	void Set_ITRState_Ready();
	void Set_ITRState_RoundBreak();
	void Set_ITRState_Playing();
	void Set_ITRState_End();

	BOOL EnterUserIllusionTemple(int aIndex, BYTE btTempleIndex, int nPartyIdx);
	void StartAlternativeMode();
	BOOL LeaveUserIllusionTemple(int aIndex);

	bool CanStartITRBattle(BYTE & ALLIED, BYTE & ILLUSION);
	void CheckUsersOnConnect();

	int GetEnterRemainTimeMin();

	int SearchRelicsItem(int iIndex);
	void DeleteAllRelicsItem();
	int FindITRUser(int index);
	void DropRelicsItem(int iIndex, BYTE byAct);
	void SetRelicsInventoryPos(int aIndex, BYTE btPos);

	void SendRelicsUserInfo(OBJECTSTRUCT *lpObj, BYTE byGet);


	void AddITRNpcInfo(WORD wNpcType, BYTE byMapNumber, BYTE byDistance, BYTE byX, BYTE byY, BYTE byDir);
	void ResetITRNpcInfo();

	void ResetITRPosNum();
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
	void AddITROccupiedStonePos(WORD wNpcType, int index, int Count, BYTE byMapTagIndex);
	void AddITRCursedStonePos(WORD wNpcType, int index, BYTE byMapTagIndex);
	void SetNpc();
	void SetMonster();	// SpawnMonster (IllusionTemple_Renewal_Monster.xml)
	void RegenMonster();	// revives the dead temple monsters when a relic is taken
	void RegenOccupiedStoneStatus();

	void SendNoticeMessage(char *lpMsg);
	void Send_ITR_StoneInfo(int userindex, WORD wNpcType, BYTE byState, int NpcIndex, BYTE byMapTagIndex);
	void Send_ITR_PlayState(BYTE btTeam);
	void SendIllusionTempleState(BYTE btTempleState, int nIndex);

	BYTE GetUserTeam(int nIndex);
	void IncUserKillCount(int nIndex);

	void ITR_UseSkill(int nIndex, WORD wSkillNumber, int nTargetIndex, BYTE btDis);
	void ITRSkillProc(OBJECTSTRUCT *lpObj);
	void Send_ITR_SkillEnd(OBJECTSTRUCT *lpObj, WORD wSkillNumber);
	int UseSkillProdection(OBJECTSTRUCT *lpObj);
	int UseSkillRestraint(OBJECTSTRUCT *lpObj, OBJECTSTRUCT* lpTargetObj);
	int UseSkillTeleport(OBJECTSTRUCT *lpObj);
	int UseSkillShieldBurn(OBJECTSTRUCT *lpObj, OBJECTSTRUCT* lpTargetObj);
	void SendUseSkillResult(int nIndex, int nTargetIndex, WORD wSkillNumber, BYTE btResult);

	void ITRUserDie(OBJECTSTRUCT* lpObj);
	void GetOccupiedStoneCount(BYTE &byAllied, BYTE &byIllusion);

	void CalCursetTempleResult();
	void DropITR_RewardBox(int nIndex);

	void SendAllUserAnyMsg(char *lpMsg);

	int GetRealRemainTimeMin();

	BOOL CheckSkillProdection(int iIllusionTempleIndex);
	BOOL CheckSkillRestraint(int iIllusionTempleIndex);

	void SendITRResult();
	void MoveToStartPoint_WhenRoundBreak();
	void CalcKillCountByTeam(BYTE &byAlliedKillSum, BYTE &byIllusionKillSum);

	void ResetUserFlag_DoingRelicsThing(OBJECTSTRUCT *lpObj);
	void CancleStoneStateProcess(WORD wNpcType, BYTE byState);
	int GetRelicsUserIndex(OBJECTSTRUCT *lpObj);

	BYTE FindEmptyPartySlot(int partyindex, BYTE &byEmptySlot);
	BYTE SetPartyTeam(BYTE bySlotOrder, int nPartyIdx, int nUserIndex);
	BYTE DeletePartyInfo(int partyindex);
	BYTE Find_SameParty(int partyindex, int &nUserIndex);
	BYTE Find_PartySlot(int partyindex, BYTE &bySlotNum);

	bool GetEntrance() { return this->m_bEntrance; }
	void SetAllCheckSync() { this->m_bAllCheckSync = true; }
	bool GetAllCheckSync() { return this->m_bAllCheckSync; }

private:
	// SDK ownership checks around the native ten-user roster.
	LPOBJ GetUser(int iSlot);
	void CloseUsers();
	LPOBJ GetStone(__ITR_OBJECT_DATA* lpInfo);
	bool IsStone(LPOBJ lpNpc);
	LPOBJ GetMonster(ITR_MONSTER_DATA* lpInfo);

	CRITICAL_SECTION m_critUserData;

	__ITR_USER_DATA m_UserData[10];
	__ITR_PARTYTEAM m_PartyTeam[2];

	int m_nUserCount;
	char m_nTempleNumber;
	BYTE m_btIllusionTempleState;

	__ITR_OBJECT_DATA m_Cursed_StoneStatus;
	__ITR_OBJECT_DATA m_Occupied_StoneStatus[10];

	int m_bEntrance;
	BYTE m_byITRRound;
	bool m_bITRRoundStartFail;
	bool m_bNobodyWinLose;

	INT64 m_StatusRegenTime;	// QWORD monotonic deadline in ms; -1 when no cursed-stone respawn is pending.
	INT64 m_nRemainTimeMin;	// Signed QWORD minutes until start; scheduler1404CE170 stores next seconds/60+1.
	INT64 m_nRemainTimeMsec;	// Signed QWORD remaining ms; -1 before the announcement countdown is initialized.
	INT64 m_nTickCount;	// QWORD monotonic ms of the last state update.
	INT64 m_nNextTimeMin;	// QWORD monotonic deadline in ms for the next minute decrement.
	int m_nRoundBreakCount;
	bool m_bRoundBreak;

	int m_nEventEndRemainTime;
	bool m_bGameEndPosMove;
	bool m_bSendMsgBeforeReady;
	bool m_bSendMsgBeforePlay;

	int m_nAlliedUserCount;
	int m_nIllusionUserCount;

	BYTE m_btWinTeam;
	BYTE m_btLoseTeam;

	int m_bAllCheckSync;

	BYTE m_byIllusionTeamPoint;
	BYTE m_byAlliedTeamPoint;
	bool m_bPartyPointCalc;	// dump +1052: event map integration points of the winner party (energy elf)
	int m_iPartyPointSum;	// +1048
	int m_iPartyPointCount;	// +1044

	ITR_NPC_POSITIONINFO m_ITRNpcInfo[11];
	std::vector<ITR_MONSTER_DATA> m_vtMonsterInfo;	// temple monsters by slot (dump table +0x234, 32 entries: index / type / slot)
	BYTE m_byNpcCount;
	bool m_bIsSetNpc;
	bool m_bFirstRegen_CursedStone;
	bool m_bFirstRegen_OccStone;
	bool m_bIsSetMonster;	// dump +0x57B: SetMonster done this game (reset with the other flags at the end)

	int m_bSendResult;
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

