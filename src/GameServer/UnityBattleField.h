//////////////////////////////////////////////////////////////////////
// UnityBattleField.h
#ifndef UNITY_BATTLE_FIELD_H
#define UNITY_BATTLE_FIELD_H

#pragma once

#include "prodef.h"

#define MAX_UBF_REWARD_KIND	4
#define MAX_UBF_REWARD_TYPE	14

enum UBF_REWARD_KIND	// BattleCore.xml Rewards (dump CUnityBattleField +16 + 56 * (kind - 1))
{
	UBF_REWARD_KIND_CCF = 1,	// ChaosCastleSurvival
	UBF_REWARD_KIND_DSF = 2,	// TormentedSquare
	UBF_REWARD_KIND_CC = 3,	// ChaosCastleBattle
	UBF_REWARD_KIND_DSN = 4,	// TormentedSquareBattle
};

#pragma pack (1)
struct PMSG_REQ_UBF_SAVE_REWARD_INFO	// C1 F3:09 to the DataServer (dump 140650BB0, DS 1400221A0 IGC_BattleCore_Set_RewardInfo)
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	BYTE btBattleCore;	// 8 - 1 from the BattleCore server
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 9
	char szName[MAX_ACCOUNT_LEN + 1];	// 20
	BYTE btPad;	// 31
	WORD wServerCode;	// 32 - GameServerCode / 20
	BYTE btContentsType;	// 34 - UBF_REWARD_KIND
	BYTE btSubContentsType;	// 35 - Reward Type
	int iItemCode;	// 36
	BYTE btItemCount;	// 40
	BYTE btReserved;	// 41
	BYTE btPad2[2];	// 42
};

struct PMSG_ANS_UBF_SAVE_REWARD_INFO	// C1 F3:09 from the DataServer (GS dump 1403C9EB0)
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	BYTE btResult;	// 8 - Result of IGC_BattleCore_Set_RewardInfo: 0 success, 2 no user, 3 insert fail (0 also when the DS query fails)
	BYTE btContentsType;	// 9
	BYTE btSubContentsType;	// 10
	BYTE btPad;	// 11
	int iItemCode;	// 12
	BYTE btItemCount;	// 16
	BYTE btPad2[3];	// 17
};
#pragma pack ()

static_assert(sizeof(PMSG_REQ_UBF_SAVE_REWARD_INFO) == 44, "PMSG_REQ_UBF_SAVE_REWARD_INFO must be 44 bytes");
static_assert(sizeof(PMSG_ANS_UBF_SAVE_REWARD_INFO) == 20, "PMSG_ANS_UBF_SAVE_REWARD_INFO must be 20 bytes");

class CUnityBattleField
{
public:
	CUnityBattleField(void);
	virtual ~CUnityBattleField(void);

	void LoadData(char *FileName);
	void SendUBFNotice(int aIndex);

	void GDReqJoinUnityBattleField(int aIndex);
	void DGAnsJoinUnityBattleField(int aIndex, BYTE Result, WORD LeftSecond);
	void GDReqCopyCharacterInfo(int aIndex, BYTE CharacterSlot);
	void DGAnsCopyCharacterInfo(int aIndex, BYTE result, BYTE subResult);
	void GDReqCheckJoinedUnityBattleField(int aIndex, int IsUnityBattleFieldServer, BYTE ObServerMode);
	void DGAnsCheckJoinedUnityBattleField(int aIndex, BYTE btRegisterState);
	void GDObserverLogoutManager();
	void GDReqCancelUnityBattleField(int aIndex, BYTE btCancelType);
	void GDReqCancelUnityBattleField(int aIndex, BYTE btCancelType, const char *name);
	void DGAnsCancelUnityBattleField(int aIndex, BYTE aCanceledResult, BYTE deletedResult);
	void GDReqGetRealNameAndServerCode(int aIndex);
	void DGAnsGetRealNameAndServerCode(int aIndex, int nServerCodeOfHomeWorld);
	void GDReqUBFGetReward(int aIndex, BYTE btContentsType);
	void DGAnsSetReceivedWinnerItem(int aIndex, BYTE btReturn);
	void GDReqSaveRewardInfoOfUnityBattleField(BOOL bBattleCore, int aIndex, BYTE btContentsType, BYTE btSubContentsType, BYTE btItemCount);
	void DGAnsSaveRewardInfoOfUnityBattleField(PMSG_ANS_UBF_SAVE_REWARD_INFO * lpMsg);
	int GetRewardItemCode(BYTE btContentsType, BYTE btSubContentsType);
	void GiveRewardItemOfUnityBattleField(int aIndex, BYTE btContentsType, BYTE btSubContentsType, BYTE btItemCount);	// dump 140650920
	BOOL IsRewardItem(int iItemCode);	// dump 140650FE0
	BOOL CheckRewardItemInInventory(int aIndex);	// dump 140651020

	int GetUBFPopupType() { return this->m_iUBFPopupType; }

private:
	void SetDefaultRewardItemCode();	// dump 140650890

	bool m_bUBFEnable;
	int  m_iUBFPopupType;
	bool m_bUBFCharacterPromotion;
	int m_iRewardItemCode[MAX_UBF_REWARD_KIND][MAX_UBF_REWARD_TYPE];	// dump +16: item code by kind and Type 1..14
};

extern CUnityBattleField g_UnityBattleField;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

