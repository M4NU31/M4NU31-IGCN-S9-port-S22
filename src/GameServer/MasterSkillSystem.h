//////////////////////////////////////////////////////////////////////
// MasterSkillSystem.h
#ifndef MASTER_SKILL_SYSTEM
#define MASTER_SKILL_SYSTEM

#pragma pack (1)

#pragma pack (1)
// S22 layout - dump 140528E30 (C1 41:23, 48 bytes; was C1:F3:50)
struct PMSG_MASTER_INFO_SEND
{
    PBMSG_HEAD2 h; //C1:41:23
	short MasterLevel;
	BYTE MLExpHHH;
	BYTE MLExpHHL;
	BYTE MLExpHLH;
	BYTE MLExpHLL;
	BYTE MLExpLHH;
	BYTE MLExpLHL;
	BYTE MLExpLLH;
	BYTE MLExpLLL;
	BYTE MLNextExpHHH;
	BYTE MLNextExpHHL;
	BYTE MLNextExpHLH;
	BYTE MLNextExpHLL;
	BYTE MLNextExpLHH;
	BYTE MLNextExpLHL;
	BYTE MLNextExpLLH; 
	BYTE MLNextExpLLL;
	WORD MasterPoint;
	WORD MaxLife;
	WORD MaxMana;
	WORD MaxShield;
	WORD MaxBP;
	int IGCLife;	// 20
	int IGCMana;	// 24
	int IGCShield;	// 28
	int IGCBP;	// 2C
};
static_assert(sizeof(PMSG_MASTER_INFO_SEND) == 48, "PMSG_MASTER_INFO_SEND must be 48 bytes");
#pragma pack ()

#pragma pack (1)
// S22 layout - dump GCMasterLevelUpMsgSend 140605E80 (C1 41:24, 52 bytes)
struct PMSG_MASTER_LEVEL_UP_SEND
{
    PBMSG_HEAD2 h;	// C1:41:24
	WORD MasterLevel;	// 4
	WORD GainPoint;	// 6
	WORD MLPoint;	// 8
	WORD MaxPoint;	// A
	WORD MaxLife;	// C
	WORD MaxMana;	// E
	WORD MaxShield;	// 10
    WORD MaxBP;	// 12
	int IGCMaxLife;	// 14
	int IGCMaxMana;	// 18
	int IGCMaxShield;	// 1C
	int IGCMaxBP;	// 20
	UINT64 MasterExp;	// 24 (big endian)
	UINT64 MasterNextExp;	// 2C (big endian)
};
static_assert(sizeof(PMSG_MASTER_LEVEL_UP_SEND) == 52, "PMSG_MASTER_LEVEL_UP_SEND must be 52 bytes");
#pragma pack ()

#pragma pack ()
class CMasterLevelSystem
{
public:
	CMasterLevelSystem(void);
	virtual ~CMasterLevelSystem(void);
	bool MasterLevelUp(LPOBJ lpObj, UINT64 addexp, int iMonsterType, const char* szEventType);
	UINT64 gObjNextMLExpCal(LPOBJ lpObj);	// dump 140528250: per level (table[ML + 1] - table[ML])
	void SetLoadedExp(LPOBJ lpObj, UINT64 ui64Exp, UINT64 ui64NextExp);	// DataServer row, legacy cumulative rows converted
	bool IsMasterLevelUser(LPOBJ lpObj);
	bool Is4thClassReady(LPOBJ lpObj);
	bool CheckMLGetExp(LPOBJ lpObj, LPOBJ lpTargetObj);
	void SetExpTable();

	void SendMLData(LPOBJ lpObj);
	void InitData(LPOBJ lpObj, bool bKeepData = false);	// dump 140528F80 (bKeepData: forced class quest clear, ClassUP)
	void Set4thClassData(LPOBJ lpObj, bool bKeepData = false);	// dump 140529000

	UINT64 * gMasterExperience;
};
//extern CMasterSkillSystem g_MasterLevelSystem;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

