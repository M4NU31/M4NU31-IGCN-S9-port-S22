//////////////////////////////////////////////////////////////////////
// AttackSpeedData.h
// S22 attack speed check (dump CAttackSpeedData 1402AB780..1402AD620, AntiHack.ini EnableSpeedHackTable,
// SpeedHackTableMode, SpeedHackData*, DisableTableonHighAttackSpeed, SpeedHackTableDebugLog): an attack or skill
// sent before the game client could have finished the previous one is refused (ignored, not disconnected).
// - table (mode 0): fixed delay by attack speed (dump 140B1FCC0), scaled by class / weapon and skill;
// - model (modes 1 and 2): time of the client action of each skill at the player's attack and magic speed, from the
//   tables embedded in the exe (AttackSpeedDataTable.h); mode 1 only logs what the model would refuse and the table
//   decides, mode 2 decides with the model and falls back to the table for skills it does not know.
#ifndef ATTACKSPEEDDATA_H
#define ATTACKSPEEDDATA_H

#pragma once

#define MAX_ATTACK_SPEED_ACTION		512
#define MAX_ATTACK_SPEED_CLASS		16
#define MAX_ATTACK_SPEED_WEAPON		5
#define MAX_ATTACK_SPEED_HIT_TIME	4
#define MAX_ATTACK_SPEED_SKILL_ACTION	12
#define ATTACK_SPEED_FRAME_TIME		40	// dump 1410F39A8, ms of a client frame
#define ATTACK_SPEED_GLOBAL_DELAY	200	// dump 1410F39AC, ms between two skills with btGlobalDelay
#define ATTACK_SPEED_PENDING_TIME	200	// ms a skill chain of the rage attack (0x4A) stays valid after its end
#define ATTACK_SPEED_TABLE_HIGH_SPEED	1687	// DisableTableonHighAttackSpeed

struct ATTACK_SPEED_ACTION_DATA	// embedded, dump 1409CA4D0
{
	int iAction;
	int iLength;	// frames of the client animation
	int iType;	// 0 fixed, 1 attack speed, 2 magic speed
	float fBase;	// frames per tick
	float fSpeedMul;	// frames per tick added by each speed point
	int iCapSpeed;	// speed from which fCapValue is used, 0 none
	float fCapValue;
};

struct ATTACK_SPEED_SKILL_DATA	// embedded, dump 1409C0B10
{
	int iSkill;
	BYTE btGlobalDelay;	// ATTACK_SPEED_GLOBAL_DELAY between two of these skills
	BYTE btKeepChain;	// the skill does not start a new action
	int iHitTime[MAX_ATTACK_SPEED_HIT_TIME];	// frames of each hit of a multi hit skill, 0 end
	int iHits;	// frames of the hits part of the action, 0 none
	float fHitAdd;
	float fHitSpeedMul;
};

struct ATTACK_SPEED_SKILL_ACTION_DATA	// embedded, dump 1409C2B20
{
	int iSkill;
	int iClass;
	int iWeapon;	// -1 any
	int iAction[MAX_ATTACK_SPEED_SKILL_ACTION];	// 0 end
};

struct ATTACK_SPEED_ACTION_INFO	// dump 28 bytes at 1410F39B0
{
	bool bUse;
	int iLength;
	int iType;
	float fBase;
	float fSpeedMul;
	int iCapSpeed;
	float fCapValue;
};

struct ATTACK_SPEED_SKILL_INFO	// dump 0x930 bytes, node of 1410F71B0
{
	BYTE btGlobalDelay;
	BYTE btKeepChain;
	std::vector<int> vtHitTime;	// +8
	std::vector<int> vtClassAction[MAX_ATTACK_SPEED_CLASS];	// +32
	std::vector<int> vtClassWeaponAction[MAX_ATTACK_SPEED_CLASS][MAX_ATTACK_SPEED_WEAPON];	// +416
	int iHits;	// +0x920
	float fHitAdd;	// +0x924
	float fHitSpeedMul;	// +0x928
};

struct ATTACK_SPEED_STATE	// PlayerData+72896 (dump init 1402ADC90)
{
	ULONGLONG i64TableTick;	// +0x00 last attack accepted by the table
	int iTableSpeedIndex;	// +0x08 row of the table (GCSendAttackSpeed)
	ULONGLONG i64NextTick;	// +0x10 end of the last action
	ULONGLONG i64LastTick;	// +0x18 last attack accepted by the model
	ULONGLONG i64GlobalDelayTick;	// +0x20
	int iCredit;	// +0x28 ms a late attack lends to the next ones (SpeedHackDataBurstCredit)
	int iChainSkill;	// +0x2C base skill of the current action
	int iChainIndex;	// +0x30 hit of the current action
	int iChainAction;	// +0x34
	ULONGLONG i64ChainStartTick;	// +0x38
	int iPendingSkill;	// +0x40 skill of the rage attack (0x4A) its magic attacks (0x19) belong to, -1 none
	int iPendingCount;	// +0x44
	ULONGLONG i64PendingStartTick;	// +0x48
	ULONGLONG i64PendingEndTick;	// +0x50
	bool bChainActionRange;	// +0x58 action 204..212
	int iCacheVersion;	// +0x60 last computed action time
	int iCacheSkill;
	int iCacheClass;
	int iCacheWeapon;
	int iCacheAttackSpeed;
	int iCacheMagicSpeed;
	int iCacheRawAttackSpeed;
	int iCacheBaseSkill;	// +0x7C
	ATTACK_SPEED_SKILL_INFO * lpCacheSkill;	// +0x80
	int iCacheTime;	// +0x88
	int iCacheAction;	// +0x8C

	void Clear();
};

struct OBJECTSTRUCT;
class CItem;

class CAttackSpeedData
{
public:
	void GetCheckSpeed(int aIndex, int iSkill, int & iAttackSpeed, int & iMagicSpeed);	// dump 1402AC0F0
	CAttackSpeedData();
	virtual ~CAttackSpeedData();

	void LoadEmbedded();	// dump 1402ABB10
	bool CheckAttack(int aIndex, int iSkill, bool bMagic);	// dump 1402AC200
	int GetPendingSkill(int aIndex);	// dump 1402ACE40
	void StartSkillChain(int aIndex, int iSkill);	// dump 1402ACCD0, rage attack (0x4A)
	void SetAttackSpeed(int aIndex, int iAttackSpeed);	// dump 1402AD600, GCSendAttackSpeed
	void TracePacket(int aIndex, bool bSend, LPBYTE lpPacket, int iSize);	// dump 1402AD080, from RecvDataParse / DataSend

private:
	bool Check(int aIndex, int iSkill, bool bMagic);	// dump 1402AC270
	int CheckModel(int aIndex, int iSkill, bool bMagic);	// dump 1402AC330, -1 unknown skill
	bool CheckTable(int aIndex, int iSkill, int iMode);	// dump 1402AD290

	void AddSkillAction(ATTACK_SPEED_SKILL_INFO & Info, int iClass, int iWeapon, int iAction);	// dump 1402AB8F0
	void MakeBaseSkill();	// dump 1402AB970
	int GetBaseSkill(int aIndex, int iSkill);	// dump 1402ABD30
	ATTACK_SPEED_SKILL_INFO * GetSkill(int iSkill);	// dump 1402ABDB0
	int GetSkillTime(ATTACK_SPEED_SKILL_INFO * lpInfo, int iClass, int iWeapon, int iAttackSpeed, int iMagicSpeed, int iRawAttackSpeed, int * lpAction);	// dump 1402ABE00
	float GetActionSpeed(int iAction, int iAttackSpeed, int iMagicSpeed);	// dump 1402AC010
	int GetActionTime(int iAction, int iLength, int iAttackSpeed, int iMagicSpeed);	// dump 1402AC080
	int GetTreeAttackSpeed(OBJECTSTRUCT * lpObj, int iSkill);	// dump 140087A40
	int GetWeaponType(OBJECTSTRUCT * lpObj);	// dump 1402AB670
	bool IsAttackWeapon(CItem * lpItem);	// dump 1402AB580
	int GetTableSpeedIndex(int iAttackSpeed, int iDefault);	// dump 1402AD260
	float GetTableSkillRate(int iSkill);	// dump 1402AD620
	bool IsTraceUser(OBJECTSTRUCT * lpObj);	// dump 1402AC1B0
	bool IsTracePacket(bool bSend, BYTE btHead);	// dump 1402ACE80

	bool m_bLoaded;
	int m_iVersion;
	ATTACK_SPEED_ACTION_INFO m_Action[MAX_ATTACK_SPEED_ACTION];
	std::map<int, ATTACK_SPEED_SKILL_INFO> m_mapSkill;
	int m_iBaseSkill[2200];	// MAX_SKILL
};

extern CAttackSpeedData g_AttackSpeedData;

#endif
