//////////////////////////////////////////////////////////////////////
// EvoMon.h
// S22 evolution monster event (dump CEvolutionMonsterRenewal 1403EDB60..1403F5890, EvolutionMonsterRenewal.cpp; design of
// the Webzen S12 source): Data\Events\EvolutionMonsterEvent.xml. The EvoMon (681) of MonsterSpawn or of the summoning
// book (14,244) gets the authority of the first user hitting it; when that user (or his party) kills it, it may awaken
// one level up (memorized per character in the DataServer 3E:01/02) or into the golden EvoMon (690). The killers get a
// reward box (14,248..253 by level): EventType 0 by card selection (55:05, client B1:21 select / B1:30 close, box to
// the event inventory and 55:3B), EventType 1/2 straight to the Gremory Case. Score banner 49:01 with the max level,
// kills or damage.
#ifndef EVOMON_H
#define EVOMON_H

#pragma once

#include <vector>

#define MAX_EVOMON_LEVEL				255
#define MAX_EVOMON_REWARD_PROBABILITY	26
#define MAX_EVOMON_MEMORIZE				5
#define EVOMON_DISAPPEAR_SKILL			0x69

// S22 MonsterList classes704/705; shared by awakening producers and sub_140655430 movement exclusions.
#define EVOMON_EFFECT_SUCCESS		704
#define EVOMON_EFFECT_FAIL			705

enum EVOMON_EVENT_TYPE
{
	EVOMON_EVENT_TYPE_CARD = 0,	// reward chosen with the card UI
	EVOMON_EVENT_TYPE_GREMORY1 = 1,	// reward to the Gremory Case
	EVOMON_EVENT_TYPE_GREMORY2 = 2,
	EVOMON_EVENT_TYPE_COUNT = 3,
};

enum EVOMON_AUTHORITY
{
	EVOMON_AUTHORITY_ISSUE = 0,
	EVOMON_AUTHORITY_ALREADY_HAVE = 1,
	EVOMON_AUTHORITY_ALREADY_HAVE_PARTY = 2,
	EVOMON_AUTHORITY_ISSUED_TO_ME = 3,
	EVOMON_AUTHORITY_ISSUED_TO_PARTY = 4,
	EVOMON_AUTHORITY_ISSUE_ANOTHER_USER = 5,
	EVOMON_AUTHORITY_ISSUE_REFLECT_DAMAGE = 6,
	EVOMON_AUTHORITY_ERROR_MISSMATCH_AUTH = 7,
	EVOMON_AUTHORITY_ERROR_NULL_OBJ = 8,
	EVOMON_AUTHORITY_RE_AUTH_NOT_FOUND = 9,
};

enum EVOMON_MEMORIZE_MODE
{
	EVOMON_MEMORIZE_MODE_NONE = 0,
	EVOMON_MEMORIZE_MODE_ENTIRE = 1,
	EVOMON_MEMORIZE_MODE_PARTIAL = 2,
	EVOMON_MEMORIZE_MODE_ARBITRARY = 3,
	EVOMON_MEMORIZE_MODE_COUNT = 4,
};

enum EVOMON_STATE	// monster
{
	EVOMON_STATE_NONE = 0,
	EVOMON_STATE_INFIELD = 1,
	EVOMON_STATE_KILLED = 2,
	EVOMON_STATE_LEVELUP = 3,
	EVOMON_STATE_REWARD = 4,
	EVOMON_STATE_REWARDING = 5,
	EVOMON_STATE_REGEN_WAIT = 6,
	EVOMON_STATE_SPECIAL_MONSTER = 7,
};

enum EVOMON_USER_STATE	// user reward state
{
	EVOMON_USER_STATE_NONE = 0,
	EVOMON_USER_STATE_1LV = 1,
	EVOMON_USER_STATE_REWARD = 2,
	EVOMON_USER_STATE_REWARDING = 3,
	EVOMON_USER_STATE_COMPLETE_REWARD = 4,
	EVOMON_USER_STATE_GREMORY_REWARD = 5,
	EVOMON_USER_STATE_EVOLING = 6,
};

enum EVOMON_STIGMA
{
	EVOMON_STIGMA_NONE = 0,
	EVOMON_STIGMA_ARBITRARY_TYPE_LEVEL_INFO = 1,
};

enum EVOMON_SCORE_TYPE	// ScoreBanner.xml SubType
{
	EVOMON_SCORE_TYPE_MAX_LEVEL = 0,
	EVOMON_SCORE_TYPE_KILL_COUNT = 1,
	EVOMON_SCORE_TYPE_DAMAGE = 2,
};

enum EVOMON_ATTRIBUTE	// OBJECTSTRUCT::m_Attribute
{
	EVOMON_ATTRIBUTE_EFFECT = 60,	// awakening effect monster (704 success / 705 fail)
	EVOMON_ATTRIBUTE_FIELD = 63,	// MonsterSpawn
	EVOMON_ATTRIBUTE_SUMMON = 64,	// summoning book
};

struct EVOMON_MEMORIZE
{
	int nMonsterClass;
	WORD wMonsterLevel;
	int nKillCount;
};

struct EVOMON_BASE_INFO
{
	int nMonsterClass;
	int nSpecialMonsterClass;
	int nHp_P;
	float fHp_V;
	int nDmg_V;
	int nDef_P;
	float fDef_V;
	int nAttackRating_V;
	float fBR_V;
	WORD wAppearModeLv1;
	WORD wAppearModeLv2;
	WORD wAppearModeLv3;
	int nLevelUpProb;
	float fProbability;
	int nSpecialProb;	// ChangeSpecPro, n/10000
	DWORD dwDisappearTime;
	WORD wDisappearTime_V;
	WORD wStartTime;
	WORD wEndTime;
};

struct EVOMON_FIELD_INFO
{
	int nMonsterClass;
	WORD wMapNumber;
	WORD wBaseLevel;
};

struct EVOMON_REWARD_INFO
{
	int nIndex;
	int iItemNum;
	int nRewardProb[MAX_EVOMON_REWARD_PROBABILITY];
};

class OBJECTSTRUCT;
class CItem;

class CEvolutionMonsterRenewal
{
public:
	CEvolutionMonsterRenewal();
	virtual ~CEvolutionMonsterRenewal();

	void Load(LPSTR szFile);	// Init, dump 1403EFDA0

	bool IsEnable() { return this->m_bEnable; }
	bool IsEvolutionMonster(int nMonsterClass);
	bool IsSpecialEvolutionMonster(int nMonsterClass);
	bool IsAnyEvolutionMonster(int nMonsterClass) { return this->IsEvolutionMonster(nMonsterClass) || this->IsSpecialEvolutionMonster(nMonsterClass); }
	int GetSpecialEvolutionMonsterClass(int nMonsterClass);
	bool CheckAvailableRegenTime(int nMonsterClass);
	int GetScoreType() { return this->m_nEvoMonScoreType; }
	bool IsCallMonViewport(OBJECTSTRUCT * lpObj);	// awakened EvoMon with an owner: summoned monster viewport

	void AddFieldEvolutionMonster(int aIndex, int nMonsterClass);
	bool AddSummonEvolutionMonster(OBJECTSTRUCT * lpObj, int nMonsterClass, WORD wEvoMonLevel, bool bGMMng);
	void ClearEvolutionMonsterAuthInfo(OBJECTSTRUCT * lpObj);
	void ClearEvolutionMonsterStateInfo(OBJECTSTRUCT * lpObj);
	void ClearUserInfo(OBJECTSTRUCT * lpObj);
	WORD GetEvolutionMonsterBaseLevel(OBJECTSTRUCT * lpObj, WORD wMapNumber);
	BYTE GetEvolutionMonsterAppearMode(OBJECTSTRUCT * lpObj, WORD wEvoMonLevel);
	OBJECTSTRUCT * GetAuthUserObject(OBJECTSTRUCT * lpObj);
	bool SetEvolutionMonsterAuthInfo(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpEvoMonObj, const char * lpszCallFunc, int nCallLine);
	EVOMON_AUTHORITY CheckAvailableSetAuthorityCondition(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, BYTE btReflect);
	void GCSendEvolutionMonsterDisappear(int nEvoMonIndex);	// 55:3D, dump 1403F23B0
	void DeleteEvolutionMonster(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpEvoMonObj);
	void EvolutionMonsterSecondProc(OBJECTSTRUCT * lpObj);
	void UserSecondProc(OBJECTSTRUCT * lpObj);
	void MakeMsgEvolutionMonster(int iMessageCode, OBJECTSTRUCT * lpObj, CItem * lpItem, OBJECTSTRUCT * lpMonsterObj);	// dump 1403F2900
	void SetEvolutionMonsterReAuthorize(OBJECTSTRUCT * lpObj);	// dump 1403F2F30
	int SetEvolutionMonsterKillByUser(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpMonObj, bool bUseOnlyGMMng);	// dump 1403F3E30
	void LogEvolutionMonsterKill(OBJECTSTRUCT * lpAuthUser, OBJECTSTRUCT * lpMonObj);	// dump 1403F3170
	void AddDamageScore(OBJECTSTRUCT * lpObj, INT64 i64Damage);
	int GetRewardBoxItemNumber(OBJECTSTRUCT * lpObj);	// dump 1403F4750
	int GetRewardBoxItemIndexData(int iItemNum);	// dump 1403F2880
	void SelectRewardBoxItem(OBJECTSTRUCT * lpObj, BYTE btSelectIndex);	// dump 1403F4860
	void RewardBoxCreated(int aIndex, CItem & Item);	// event inventory insert of the box (ItemSerialCreateRecv 212)
	bool UseEvoMonSummonBook(OBJECTSTRUCT * lpObj, int nMonsterClass);	// 14,244, dump 1403F4FB0
	void CGReqSelectRewardBox(LPBYTE aRecv, int aIndex);	// B1:21, dump 1403F4E30
	void CGReqCloseRewardBox(int aIndex);	// B1:30, dump 1403F4E90
	void GDReqEvolutionMonsterInfo(int aIndex);	// 3E:01, dump 1403F51E0
	void DGAnsEvolutionMonsterInfo(LPBYTE aRecv);	// dump 1403F52E0
	void GDReqEvolutionMonsterInfoSave(int aIndex);	// 3E:02, dump 1403F5580

private:
	void LoadScript(LPSTR szFile);	// dump 1403EFE00
	void SetEvolutionMonsterMemorizeMode(OBJECTSTRUCT * lpObj);
	int AddSpecialEvolutionMonster(OBJECTSTRUCT * lpEvoMonObj, WORD wEvoMonLevelUpValue);	// dump 1403F1210
	bool AddEvolutionMonsterImaginaryMonster(WORD wMapNumber, BYTE btX, BYTE btY, int nAuthUserIndex, BYTE btEvoMonState);
	void SetEvolutionMonsterInfoToLevel(OBJECTSTRUCT * lpObj, WORD wMonsterLevel);
	EVOMON_BASE_INFO * GetEvolutionMonsterBaseInfo(int nEvoMonClass);
	bool CheckAuthorityValidation(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpEvoMonObj, const char * lpszCallFunc, int nCallLine);
	EVOMON_AUTHORITY CheckAvailableSetAuthorityConditionUser(OBJECTSTRUCT * lpObj);
	EVOMON_AUTHORITY CheckAvailableSetReAuthorityCondition(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpEvoMonObj);
	int RenewalEvolutionMonsterMemorizeInfo(OBJECTSTRUCT * lpEvoMonObj, bool & bIsRenewalLevelInfo);
	bool CheckDistanceValidation(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpEvoMonObj);
	int CheckIsLevelUpCondition(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpEvoMonObj);
	int GetEvolutionMonsterLevelUpValue(OBJECTSTRUCT * lpEvoMonObj, int nMemorizedEvoMonLevel);
	bool CheckAvailableUsingSummonBookRegion(OBJECTSTRUCT * lpObj);	// dump 1403F4A90
	bool GetEvoMonScoreValue(OBJECTSTRUCT * lpObj, INT64 & i64ScoreValue);
	void SendScore(OBJECTSTRUCT * lpObj);

	// event type implementations (dump CEvoMon*Evt0Type / Evt1Type / Evt2Type)
	void SetEvoMonStat(OBJECTSTRUCT * lpMonsterObj, WORD wEvoMonLevel);
	bool IsEvoMonLevelUp(OBJECTSTRUCT * lpMonsterObj, bool bFailLevelUp, WORD wEvoMonLevel, bool bUseOnlyGMMng);
	bool IsSpecialEvoMonLevelUp(OBJECTSTRUCT * lpMonsterObj, bool bUseOnlyGMMng);
	void SetRewardUserState(OBJECTSTRUCT * lpUser, OBJECTSTRUCT * lpMonsterObj, int nRewardValue, int nRewardEvoMonLevel);
	void SetEvoMonRewardUser(OBJECTSTRUCT * lpAuthUser, OBJECTSTRUCT * lpMonsterObj, bool bIsSpecialEvoMon, int nRewardEvoMonLevel, bool bSuccessEvoMonLevelUp);
	void ProcessEvoMonReward(OBJECTSTRUCT * lpAuthUser);
	void ProcessUserReward(OBJECTSTRUCT * lpUser, BYTE btEventInvenInfo);
	void ProcessGremoryReward(OBJECTSTRUCT * lpObj);

	bool m_bEnable;
	int m_nEvoMonEventType;
	int m_nEvoMonScoreClass;
	int m_nEvoMonScoreType;
	BYTE m_btFieldEvoMonMemorizeMode;
	BYTE m_btSummonEvoMonMemorizeMode;
	WORD m_wEvoMonLevelSectorValue;
	int m_nRewardLimitTime;
	int m_nIsEvolutionNotifyTime;
	int m_nLevelUpEvoMonRegenTime;
	std::vector<EVOMON_BASE_INFO> m_vecEvoMonBaseInfo;
	std::vector<EVOMON_FIELD_INFO> m_vecEvoMonFieldInfo;
	std::vector<EVOMON_REWARD_INFO> m_vecEvoMonRewardInfo;
};

extern CEvolutionMonsterRenewal g_EvoMonRenewal;

#endif
