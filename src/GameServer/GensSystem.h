//////////////////////////////////////////////////////////////////////
// GensSystem.h
#ifndef GENSSYSTEM_H
#define GENSSYSTEM_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "GensSystemProtocol.h"
#include "MoveCommand.h"

#define MAX_GENS_CLASS 14

// dump GensSystem +0x54: a 0x34 record by map (Enable, FamilyAccessType, the EXP and the drop bonuses of each family); no
// excellent drop bonuses in S22
struct BATTLEZONE_MAP_DATA
{
	WORD m_wMapNumber;
	BYTE m_btEntryAllowType;
	float m_fExpBonus[MAX_INFLUENCE_TYPE - 1];
	float m_fMLExpBonus[MAX_INFLUENCE_TYPE - 1];
	int m_iDropBonus[MAX_INFLUENCE_TYPE - 1];
	int m_iMLDropBonus[MAX_INFLUENCE_TYPE - 1];
	float m_fMJExpBonus[MAX_INFLUENCE_TYPE - 1];	// S22 MJExpBonus (dump 1402DF6DD, +0x14 of the 0x34 map record)
	int m_iMJDropBonus[MAX_INFLUENCE_TYPE - 1];		// S22 MJItemDropBonus (dump 1402DF751, +0x2C)
};

#define MAX_BATTLEZONE_WARP	120	// S22: GensSystem::LoadData 1402DF921 accepts warp indexes 0..119 (int[120] at +0x28F4)

class GensSystem
{
public:
	GensSystem();
	virtual ~GensSystem();

	int GDReqAbusingInfo(LPOBJ lpObj); 
	int ReqExDBGensInfo(LPOBJ lpObj);
	void ReqRegGensMember(LPOBJ lpObj, BYTE btInfluence);
	int ReqSecedeGensMember(LPOBJ lpObj);

	bool IsInfluenceNPC(LPOBJ lpObj);

	int SendGensInfo(LPOBJ lpObj);
	int GDReqSaveContributePoint(LPOBJ lpObj);
	int DBSaveAbusingKillUserName(LPOBJ lpObj);
	void BattleZoneChatMsgSend(LPOBJ lpObj, LPBYTE Msg, int size);
	int IsMoveMapBattleZone(int iMapIndex);
	void GensViewportListProtocol(LPOBJ lpObj);
	int IsMapBattleZone(int iMapIndex);
	void SetGensInfluence(LPOBJ lpObj, int iInfluence);
	int IsPkEnable(LPOBJ lpObj, LPOBJ lpTargetObj);
	int GetGensInfluence(LPOBJ lpObj);
	char *GetGensInfluenceName(LPOBJ lpObj);
	bool IsRegGensInfluence(LPOBJ lpObj);
	int SetUserBattleZoneEnable(LPOBJ lpObj, int bBattleZoneEnable);
	int IsUserBattleZoneEnable(LPOBJ lpObj);
	int SetContributePoint(LPOBJ lpObj, int iContributePoint);
	int AddContributePoint(LPOBJ lpObj, int iContributePoint);
	int SubContributePoint(LPOBJ lpObj, int iContributePoint);
	int GetContributePoint(LPOBJ lpObj);
	int PkPenaltyAddNeedZenMapMove(LPOBJ lpObj);
	void PkPenaltyDropInvenItem(LPOBJ lpObj);
	void PkPenaltyDropZen(LPOBJ lpObj);
	void SendPKPenaltyDebuff(LPOBJ lpObj);
	void CalcContributePoint(LPOBJ lpObj, LPOBJ lpTargetObj);
	int ChkKillUserName(LPOBJ lpObj, char *szCharName);
	int AbusingPenalty(LPOBJ lpObj, int iKillUserIndex);
	int InsertKillUserName(LPOBJ lpObj, char *szCharName);
	void MoveInBattleZonePartySplit(LPOBJ lpObj);
	void AbusingInfoReset(LPOBJ lpObj);
	int SetGensRanking(LPOBJ lpObj, int iGensRanking);
	int SetGensClass(LPOBJ lpObj, int iGensClass);
	int GetGensClass(LPOBJ lpObj);
	int GetNextContributePoint(LPOBJ lpObj);
	int SetGensMemberCount(int iInfluence, int iMemberCount);
	int ReqExDBGensRewardCheck(LPOBJ lpObj, int iInfluence);
	int ReqExDBGensRewardComplete(LPOBJ lpObj);
	int SendGensReward(LPOBJ lpObj, BYTE btResult);
	int SendGensRewardItem(LPOBJ lpObj, int iGensClass);
	bool HasGensReward(int iGensClass);	// the class has a ranking reward item (RewardItemCount > 0 in GensSystem.xml)
	bool GensRewardInventoryCheck(LPOBJ lpObj, int iItemCount);
	int LoadData(char *lpszFileName);
	int ReqGensRewardDay(LPOBJ lpObj);

	int GetPKPartyLevel(LPOBJ lpObj);

	void SendBattleZoneData(LPOBJ lpObj);	// FA:F8, 888 bytes (dump 1402DFA40)

	bool CanGensSeeOppositeChat() { return this->m_bGensCanSeeOppositeGensChat; }
	bool CanGensJoinPartyWhileOppositeGens() { return this->m_bGensCanJoinPartyWhileOppositeGens; }
	bool CanGensJoinGuildWhileOppositeGens() { return this->m_bGensCanJoinGuildWhileOppositeGens; }
	bool CanGensJoinUnionWhileOppositeGens() { return this->m_bGensCanJoinUnionWhileOppositeGens; }
	bool CanGensCreatePartyOnBattleZone() { return this->m_bGensCanCreatePartyOnBattleZone; }

	// dump ExDataServerLoginResult 1403D56B5 / 1403D56C1 / 1403D56CD: +0x29 / +0x2A / +0x2B come from the DataServer config.ini
	// (CanJoinPartyWhileOppositeGens / CanJoinGuildWhileOppositeGens / CanJoinUnionWhileOppositeGens) in the ExDB login answer
	void SetJoinWhileOppositeGens(bool bParty, bool bGuild, bool bUnion)
	{
		this->m_bGensCanJoinPartyWhileOppositeGens = bParty;
		this->m_bGensCanJoinGuildWhileOppositeGens = bGuild;
		this->m_bGensCanJoinUnionWhileOppositeGens = bUnion;
	}

	bool IsGensMuBlueMode() { return this->m_bGensMapFromMuBlue; }

	int GetInitialContributePoint() { return this->m_iGensInitialContributePoint; }

	int GetAbusingResetTime() { return this->m_iGensAbusingResetTime; }
	int GetGensAttackWarpDelay() { return this->m_iGensAttackWarpDelay; }
	bool IsFriendlyFire() { return this->m_iGensFriendlyFire != 0; }

	int GetDamageReduction() { return this->m_iGensDamageReduction; }

	float GetBattleZoneExpBonus(LPOBJ lpObj);
	int GetBattleZoneDropBonus(LPOBJ lpObj);

	bool GetEntryAllowType(LPOBJ lpObj, BYTE btMapNumber);

private:
	BOOL								m_bPkPenaltyDropZen;
	BOOL								m_bPkPenaltyDropInvenItem;									
	
	int									m_iGensAbusingPenaltyWarning;
	int									m_iGensAbusingPenaltyLimit;
	int									m_iGensAbusingResetTime;
	int									m_iGensInitialContributePoint;
	int									m_iGensPkPenaltyAddNeedZenMapMove;

	int									m_iGensDamageReduction;
										
	bool								m_bGensCanSeeOppositeGensChat;
	bool								m_bGensCanJoinPartyWhileOppositeGens;
	bool								m_bGensCanJoinGuildWhileOppositeGens;
	bool								m_bGensCanJoinUnionWhileOppositeGens;
	bool								m_bGensCanCreatePartyOnBattleZone;
	bool								m_bGensMapFromMuBlue;		
										
	int									m_iVanertMemberCount;
										
	int									m_iDuprianMemberCount;
										
	bool								m_bFileLoad;

	DWORD								m_iGensAttackWarpDelay; // custom for joinmu
	int									m_iGensContributionDailyLimit;	// <General> ContributionDailyLimit (dump GensSystem +0x44), 0 = no limit
	int									m_iGensFriendlyFire;	// <General> GensFriendlyFire (dump GensSystem +0x38): members of the same family fight in the battle zone
	int									m_iCustomContribGain;	// <General> CustomContribGain (dump GensSystem +0x3C): > 0 fixes the points of a kill
	int									m_iCustomContribLoss;	// <General> CustomContribLoss (dump GensSystem +0x40): the points the victim loses then
	int									m_iGensLeaveGPCost;	// <General> GensLeaveGPCost (dump GensSystem +0x48): read, not used by the native code of the dump

	std::map<int, BATTLEZONE_MAP_DATA>	m_mapBattleZoneData;
	int									m_wBattleZoneWarp[MAX_BATTLEZONE_WARP];

	CRITICAL_SECTION					criti;
	GENS_RANKING_DATA					m_GensRanking[MAX_GENS_CLASS];
};

extern GensSystem g_GensSystem;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

