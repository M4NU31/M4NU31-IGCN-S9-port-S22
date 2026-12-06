#ifndef __NIXIESLAKE_H__
#define __NIXIESLAKE_H__
#pragma once

#include "prodef.h"
#include "user.h"

// Nix (Nixies Lake boss zone), Webzen S12 NixiesLake.cpp = dump CNixiesLakeBossZone / CNixiesLakeBoss 140460570..140463E60,
// Events\NixiesBossZone.xml. Client 76:01/02/03/10, server 76:01..09.
#define NIXIES_BOSS_CLASS			746
#define NIXIES_RESTRICT_STONE_CLASS	747

#define MAX_NIX_BOSS_ZONE_USER 5
#define MAX_NIX_BOSS_SUMMON_MONSTER 20
#define MAX_NIX_BOSS_ICE_BOOM_SQUARE_POS 5
#define MAX_NIX_BOSS_DEVIL_ICE_SQUARE_POS 3

enum _NIX_BOSS_ZONE_STATUS
{
	NIX_BOSS_ZONE_STATUS_OPEN = 0x0,
	NIX_BOSS_ZONE_STATUS_PREOCCUPY = 0x1,
	NIX_BOSS_ZONE_STATUS_NO_REGEN = 0x2,
};

enum _NIX_BOSS_ZONE_CHK_ENTER_STATUS
{
	NIX_BOSS_ZONE_CHK_ENTER_SUCCESS = 0x0,
	NIX_BOSS_ZONE_CHK_ENTER_FAIL_PREOCCUPY = 0x1,
	NIX_BOSS_ZONE_CHK_ENTER_FAIL_NO_REGEN = 0x2,
	NIX_BOSS_ZONE_CHK_ENTER_FAIL_HAVE_NOT_ITEM = 0x3,
	NIX_BOSS_ZONE_CHK_ENTER_FAIL_PARTYMEMBER_HAVE_NOT_ITEM = 0x4,
	NIX_BOSS_ZONE_CHK_ENTER_FAIL_NOT_PARTY_LEADER = 0x5,
	NIX_BOSS_ZONE_CHK_ENTER_FAIL_NO_PARTY_MEMBER = 0x6,
	NIX_BOSS_ZONE_CHK_ENTER_FAIL_ETC = 0xFF,
};

enum _NIX_BOSS_ZONE_ENTER_STATUS
{
	NIX_BOSS_ZONE_ENTER_SUCCESS = 0x0,
	NIX_BOSS_ZONE_ENTER_WAIT_PARTY_MEMBER = 0x1,
	NIX_BOSS_ZONE_ENTER_FAIL_ETC = 0xFF,
};

enum _NIX_BOSS_ZONE_INVITE_PARTY_STATUS
{
	NIX_BOSS_ZONE_INVITE_REJECT = 0x0,
	NIX_BOSS_ZONE_INVITE_ACCEPT = 0x1,
	NIX_BOSS_ZONE_INVITE_TIMEOVER = 0x2,
	NIX_BOSS_ZONE_INVITE_FAIL_ETC = 0xFF,
};

enum _NIX_SKILL_UNIT
{
	NIX_SKILL_UNIT1_NORMAL_ATTACK = 0x0,
	NIX_SKILL_UNIT2_ENERGY_SHPERE = 0x1,
	NIX_SKILL_UNIT3_ICE_RAIN = 0x2,
	NIX_SKILL_UNIT4_ICE_BREATH = 0x3,
	NIX_SKILL_UNIT5_ICE_BOOM = 0x4,
	NIX_SKILL_UNIT6_DEVIL_ICE = 0x5,
};

enum _ICE_BOOM_STATUS
{
	ICE_BOOM_MAGIC_SQUARE_CREATE = 0x0,
	ICE_BOOM_ICE_ATTACK = 0x1,
};

enum _DEVIL_ICE_STATUS
{
	DEVIL_ICE_MAGIC_SQUARE_CREATE = 0x0,
	DEVIL_ICE_BLACK_ICE_ATTACK = 0x1,
};

enum _KNOWLEDGEABSORB_STATUS
{
	KNOWLEDGEABSORB_DESTROY = 0x0,
	KNOWLEDGEABSORB_CREATE = 0x1,
};

enum _ICE_BREATH_STATUS
{
	ICE_BREATH_END = 0x0,
	ICE_BREATH_BEGIN = 0x1,
	ICE_BREATH_CHANGE_TARGET = 0x2,
};

struct _stBossZonePartyPlayers
{
	_stBossZonePartyPlayers()
	{
		Clear();
	}

	void Clear()
	{
		for (int i = 0; i < MAX_NIX_BOSS_ZONE_USER; i++)
		{
			nPlayersIdx[i] = -1;
		}

		nPlayerCount = 0;
		nAcceptCount = 0;
		dwAnsWaitTimer = 0;
	}

	int nPlayersIdx[MAX_NIX_BOSS_ZONE_USER];
	int nPlayerCount;
	int nAcceptCount;
	ULONGLONG dwAnsWaitTimer;
};

struct _stMagicSquarePos
{
	_stMagicSquarePos()
	{
		Clear();
	}

	void Clear()
	{
		m_btIndex = 0;
		m_btPosX = 0;
		m_btPosY = 0;
		m_wTarget = 0;
	}

	BYTE m_btIndex;
	BYTE m_btPosX;
	BYTE m_btPosY;
	WORD m_wTarget;
};

struct _stIceBreathSkillInfo
{
	_stIceBreathSkillInfo()
	{
		Clear();
	}

	void Clear()
	{
		m_bAttack = false;
		m_nAttackCount = -1;
		m_nAttackStartAngle = 0;
	}

	bool m_bAttack;
	int m_nAttackCount;
	WORD m_nAttackStartAngle;
};

struct _stIceBoomSkillInfo
{
	_stIceBoomSkillInfo()
	{
		Clear();
	}

	void Clear()
	{
		m_bAttack = false;
		m_bAttacking = false;
		m_nMagicSquareCnt = 0;
		m_nAttackCount = 0;

		for (int n = 0; n < MAX_NIX_BOSS_ICE_BOOM_SQUARE_POS; n++)
		{
			m_stIceBoomMagicSquarePos[n].Clear();
		}
	}

	bool m_bAttack;
	bool m_bAttacking;
	WORD m_nMagicSquareCnt;
	int m_nAttackCount;
	_stMagicSquarePos m_stIceBoomMagicSquarePos[MAX_NIX_BOSS_ICE_BOOM_SQUARE_POS];
};

struct _stKnowledgeAbsorbSkillInfo
{
	_stKnowledgeAbsorbSkillInfo()
	{
		Clear();
	}

	void Clear()
	{
		m_nRestrictStoneCount = 0;
		m_dwKnowledgeAbsorbTimer = 0;
		m_nRestrictStoneIndex1 = -1;
		m_nRestrictStoneIndex2 = -1;
	}

	ULONGLONG m_dwKnowledgeAbsorbTimer;
	int m_nRestrictStoneCount;
	int m_nRestrictStoneIndex1;
	int m_nRestrictStoneIndex2;
};

struct _stDevilIceSkillInfo
{
	_stDevilIceSkillInfo()
	{
		Clear();
	}

	void Clear()
	{
		m_bAttacking = false;
	}

	bool m_bAttacking;
	_stMagicSquarePos m_DevilIceMagicSquare[MAX_NIX_BOSS_DEVIL_ICE_SQUARE_POS];
};

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:01 C->GS
} _tagPMSG_REQ_CHK_ENTER_ON_NIXIES_NIX_BOSS_ZONE, *LPPMSG_REQ_CHK_ENTER_ON_NIXIES_NIX_BOSS_ZONE;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:01 GS->C
	BYTE btResult;
} _tagPMSG_ANS_CHK_ENTER_ON_NIXIES_NIX_BOSS_ZONE, *LPPMSG_ANS_CHK_ENTER_ON_NIXIES_NIX_BOSS_ZONE;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:02 C->GS
} _tagPMSG_REQ_ENTER_ON_NIXIES_NIX_BOSS_ZONE, *LPPMSG_REQ_ENTER_ON_NIXIES_NIX_BOSS_ZONE;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:02 GS->C
	BYTE btResult;
} _tagPMSG_ANS_ENTER_ON_NIXIES_NIX_BOSS_ZONE, *LPPMSG_ANS_ENTER_ON_NIXIES_NIX_BOSS_ZONE;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:03 GS->C
} _tagPMSG_REQ_INVITE_ON_NIXIES_NIX_BOSS_ZONE_TO_PARTYMEMBER, *LPPMSG_REQ_INVITE_ON_NIXIES_NIX_BOSS_ZONE_TO_PARTYMEMBER;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:03 C->GS
	BYTE btResponse;
} _tagPMSG_ANS_INVITE_ON_NIXIES_NIX_BOSS_ZONE_WITH_PARTYMEMBER, *LPPMSG_ANS_INVITE_ON_NIXIES_NIX_BOSS_ZONE_WITH_PARTYMEMBER;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:04 GS->C
	BYTE btResult;
} _tagPMSG_REQ_RESULT_ON_NIXIES_NIX_BOSS_ZONE_TO_PARTYMEMBER, *LPPMSG_REQ_RESULT_ON_NIXIES_NIX_BOSS_ZONE_TO_PARTYMEMBER;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:05 GS->C
	BYTE btStatus;
	BYTE btIndex;
	BYTE btPosX;
	BYTE btPosY;
} _tagPMSG_SEND_ICE_BOOM_POS, *LPPMSG_SEND_ICE_BOOM_POS;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:06 GS->C
	BYTE btStatus;
	BYTE btPosX1;
	BYTE btPosY1;
	BYTE btPosX2;
	BYTE btPosY2;
	BYTE btPosX3;
	BYTE btPosY3;
} _tagPMSG_SEND_DEVILICE_MAGIC_SQUARE_POS, *LPPMSG_SEND_DEVILICE_MAGIC_SQUARE_POS;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:07 GS->C
	BYTE btState;
	WORD wTargetIndex;
	BYTE btTargetX;
	BYTE btTargetY;
} _tagPMSG_SEND_ICE_BREATH_DIR, *LPPMSG_SEND_ICE_BREATH_DIR;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:08 GS->C
	BYTE btStatus;
} _tagPMSG_SEND_KNOWLEDGEABSORBINFO, *LPPMSG_SEND_KNOWLEDGEABSORBINFO;


typedef struct
{
	PBMSG_HEAD2 h; // C1:76:09 GS->C
} _tagPMSG_SEND_KICK_OUT_USER_IN_BOSSZONE, *LPPMSG_SEND_KICK_OUT_USER_IN_BOSSZONE;

typedef struct
{
	PBMSG_HEAD2 h; // C1:76:10 C->GS
	WORD wAttackerIndex;
	WORD wTargetIndex;
} _tagPMSG_ICE_BREATH_ATTACK, *LPPMSG_ICE_BREATH_ATTACK;


class CNixiesLakeBossZone
{
public:
	CNixiesLakeBossZone();
	virtual ~CNixiesLakeBossZone();

	void Clear();

	void InitNixiesBossZone(int nAttribute);


	void ChkBossNixRegenTimer();
	void SetBossNixRegenTimer();

	void SetBossZoneState(BYTE state);
	int GetBossRegenRemainTime() { return (this->m_dwBossRegenTimer > GetTickCount64()) ? (int)((this->m_dwBossRegenTimer - GetTickCount64()) / 1000) : 0; }	// seconds (dump 140463F00)
	BYTE GetBossZoneState();

	int AddMonster(int iMonIndex, int iBeginX, int iBeginY, int iEndX, int iEndY, int iMonAttr);
	void ClearMonster();
	bool SetPosMonster(int aIndex, int nMapNumber, int nBeginX, int nBeginY, int nEndX, int nEndY);

	bool IsBossZone(int X, int Y);

	bool GetBoxPosition(int mapnumber, int bx, int by, int ex, int ey, short &mx, short &my);

	bool ChkBossZonePlayer();
	int GetBossZonePlayerCnt();
	BYTE ChkEnterBossZone(int aIndex);

	void EnterBossZone(int aIndex);
	void PartyEnterBossZone();

	int HavePieceOfNixi(int aIndex);
	void UsePieceOfNixi(int aIndex, int nPos);

	BYTE ChkEnterPartyMemberToBossZone(int aIndex);
	bool ChkEnterInviteMemberToBossZone(int aIndex);

	void InvitePartyMemberToBossZone(int aIndex);

	void ChkPartyWaitTime();

	void SetBossDieTimer();
	void ChkBossDieTime();

	void LeaveBossZone();

	bool IsAbleNixiesBossViewPort(LPOBJ lpObj);

	void RecvReqChkEnterBossZone(LPPMSG_REQ_CHK_ENTER_ON_NIXIES_NIX_BOSS_ZONE lpMsg, int aIndex);
	void SendAnsChkEnterBossZone(int aIndex, BYTE btResult);

	void RecvReqEnterBossZone(LPPMSG_REQ_ENTER_ON_NIXIES_NIX_BOSS_ZONE lpMsg, int aIndex);
	void SendAnsEnterBossZone(int aIndex, BYTE btResult);

	void SendInvitePartyMemberToBossZone(int aIndex);
	void RecvReqEnterBossZoneByInvite(LPPMSG_ANS_INVITE_ON_NIXIES_NIX_BOSS_ZONE_WITH_PARTYMEMBER lpMsg, int aIndex);
	void NotifyInviteResultPartyMemberToBossZone(BYTE btResult);
	void SendInviteResultPartyMemberToBossZone(int aIndex, BYTE btResult);

	void SendKickOutUserPopupInBossZone(int aIndex);

	void Load(const char *lpszFileName);
	bool IsEnable() { return this->m_bEnable; }
	int GetRewardMode() { return this->m_iRewardMode; }
	void ChkMaxBossZoneEnterTime();
	bool ChkTalismanofMobilityUse(LPOBJ lpObj);
	bool ChkTalismanofResurrectionUse(LPOBJ lpObj);	// dump 140463EB0
	void NixTeleport(LPOBJ lpObj);

private:
	bool m_bEnable;
	int m_iMaxBossZoneEnterTime;
	int m_iRewardMode;
	int m_iBossZoneKickAwayTime;
	int m_iStartBaseHour;
	int m_iStartAddHour;

	BYTE m_btBossZoneState;
	bool m_bIsBossLive;
	ULONGLONG m_dwBossRegenTimer;
	ULONGLONG m_dwBossDieTimer;
	_stBossZonePartyPlayers m_stPartyPlayers;
	CRITICAL_SECTION m_criNixiesBossZone;
};

class CNixiesLakeBoss
{
public:
	CNixiesLakeBoss();
	virtual ~CNixiesLakeBoss();

	void InitNixStatus();

	bool NixiesBossSkillRun(LPOBJ lpObj);
	void NixAttack(LPOBJ lpObj);

	int CheckNixLifeStatus(LPOBJ lpObj);

	bool SummonRestrictStone(LPOBJ lpObj);
	bool SetDevilIceMagicSquare();

	int GetAvailableAttackSkillCount(LPOBJ lpObj);

	void InitIceBreathAttack(LPOBJ lpObj, LPOBJ lpTargetObj);
	void IceBreathAttack(LPOBJ lpObj);

	void InitIceBoom();
	void IceBoomAttackReady(LPOBJ lpObj);
	void SetIceBoomMagicSquare(LPOBJ lpObj);
	void IceBoomAttackDamage(LPOBJ lpObj);

	bool SetKnowledgeAbsorb(LPOBJ lpObj);

	void FailRemoveRestrictStone(LPOBJ lpObj);
	void SuccessRemoveRestrictStone(LPOBJ lpObj);
	void RemoveRestrictStone(LPOBJ lpObj);
	void ClearRestrictStone();

	void SummonMonster();

	void StartImmune(LPOBJ lpObj);
	void EndImmune(LPOBJ lpObj);

	void DevilIceAttackDamage(LPOBJ lpObj);

	void NotifyIceBoomMagicSquarePos();
	void NotifyDevilIceMagicSquarePos();
	void NotifyIceBreathDir(BYTE status, LPOBJ lpTargetObj);

	void RefillLife(LPOBJ lpObj);

	void FailBossBattles(LPOBJ lpObj);
	void DieNixiesBoss();

	void NotifyKnowledgeAbsorbInfo(BYTE status);

	void DisableCountSkill();

	int SearchTarget(LPOBJ lpObj, int Distance);

	void SetRefillLifeDelay();
	BOOL ChkRefillLifeDelay();

	void SendIceBoomMagicSquarePos(int aIndex, BYTE status, BYTE index, BYTE x, BYTE y);
	void SendDevilIceMagicSquarePos(int aIndex, BYTE status, _stMagicSquarePos *squarePos);
	void SendIceBreathDir(int aIndex, BYTE status, WORD TargetIndex, BYTE x, BYTE y);
	void SendKnowledgeAbsorb(int aIndex, BYTE status);

	void RecvSendIceBreathAttack(LPPMSG_ICE_BREATH_ATTACK lpMsg, int nTargetIndex);

private:
	ULONGLONG m_dwNixAttackDelay;
	bool m_bNixFirstBelowLife90Per;
	bool m_bNixFirstBelowLife30Per;
	bool m_bNixFirstBelowLife10Per;
	bool m_bUsedDevilIceLife80Per;
	bool m_bUsedDevilIceLife50Per;
	bool m_bUsedDevilIceLife5Per;
	bool m_bNixImmune;
	ULONGLONG m_dwIceRainDelay;
	ULONGLONG m_dwRefillLifeDelay;
	_stIceBreathSkillInfo m_stIceBreathInfo;
	_stIceBoomSkillInfo m_stIceBoomInfo;
	_stKnowledgeAbsorbSkillInfo m_stKnowAbsorbInfo;
	_stDevilIceSkillInfo m_stDevilIceInfo;
};

extern CNixiesLakeBossZone g_NixiesLakeBossZone;
extern CNixiesLakeBoss g_NixiesLakeBoss;
#endif
