//////////////////////////////////////////////////////////////////////
// WingCoreSystem.h
// Cores of the 4th wings (dump CWingCoreSystem 1404B7C80..1404BC1D0): every wing keeps the index of its core in the
// first socket byte, the cores themselves live in a per player list (inventory / warehouse, 40 each) kept by the
// DataServer (IGC_WingCoreInfo*, C5..C8) and shown to the client with C5:96
#ifndef WINGCORESYSTEM_H
#define WINGCORESYSTEM_H

#include "prodef.h"

#define MAX_WINGCORE_INFO	40
#define MAX_WINGCORE_OPTION	24	// option index 11..23 (WingCoreOption.xml)
#define MAX_WINGCORE_LEVEL	15

enum WINGCORE_OPTION_INDEX	// dump 1404BBCD0 (PlayerData +84872..84920)
{
	WINGCORE_OPT_ELEMENTAL_ATTACK = 11,
	WINGCORE_OPT_ELEMENTAL_DEFENSE = 12,
	WINGCORE_OPT_ELEMENTAL_ATTACK_RATE = 13,
	WINGCORE_OPT_ELEMENTAL_DEFENSE_RATE = 14,
	WINGCORE_OPT_ELEMENTAL_ATTACK_2 = 15,
	WINGCORE_OPT_ELEMENTAL_DEFENSE_2 = 16,
	WINGCORE_OPT_ELEMENTAL_ATTACK_RATE_2 = 17,
	WINGCORE_OPT_ELEMENTAL_DEFENSE_RATE_2 = 18,
	WINGCORE_OPT_NUKE_DAMAGE = 19,
	WINGCORE_OPT_BOLT_DAMAGE = 20,
	WINGCORE_OPT_AOE_DAMAGE = 21,
	WINGCORE_OPT_DAMAGE_REDUCE = 22,
	WINGCORE_OPT_WING_DAMAGE = 23,	// wing attack / magic / curse power
};

enum WINGCORE_POS
{
	WINGCORE_POS_INVENTORY = 0,
	WINGCORE_POS_WAREHOUSE = 1,
	WINGCORE_POS_PERSONAL_STORE = 3,	// client view of a store item
};

#pragma pack (1)
struct WINGCORE_INFO	// 7 bytes (PlayerData +84312 inventory / +84592 warehouse)
{
	BYTE btPos;	// 0
	BYTE btCoreIndex;	// 1
	WORD wItemCode;	// 2
	BYTE btLevel;	// 4
	BYTE btOption1;	// 5
	BYTE btOption2;	// 6

	void Clear()
	{
		this->btPos = 0;
		this->btCoreIndex = 0xFF;
		this->wItemCode = 0xFFFF;
		this->btLevel = 0;
		this->btOption1 = 0xFF;
		this->btOption2 = 0xFF;
	}
};

struct SDHP_REQ_WINGCORE_INFO	// C1 C5, 36 bytes (dump 1404B86F0, character join)
{
	PBMSG_HEAD h;
	BYTE unk3;
	int aIndex;	// 4
	int iUserGuid;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// C
	char szName[MAX_ACCOUNT_LEN+1];	// 17
	BYTE unk22[2];
};

struct SDHP_ANS_WINGCORE_INFO	// C2 C5, 12 + count * 7 (DataServer dump 140028A80)
{
	PWMSG_HEAD h;	// C2:C5 DataServer -> GameServer
	BYTE btCount;	// 4: 0..80 rows (40 per storage), each WINGCORE_INFO is 7 bytes
	BYTE unk5[3];
	int aIndex;	// 8: no character identity is echoed; DS serializes this family with the main load on Q4
};

struct SDHP_REQ_WINGCORE_SAVE	// C2 C6, 36 + count * 7 (dump 1404B8A10, warehouse close)
{
	PWMSG_HEAD h;
	BYTE btCount;	// 4
	BYTE unk5[3];
	int iUserGuid;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// C
	char szName[MAX_ACCOUNT_LEN+1];	// 17
	BYTE unk22[2];
};

struct SDHP_REQ_WINGCORE_DEL	// C1 C7, 32 bytes (dump 1404B9240)
{
	PBMSG_HEAD h;
	BYTE unk3;
	int iUserGuid;	// 4
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// 13
	BYTE btPos;	// 1E
	BYTE btCoreIndex;	// 1F
};

struct SDHP_REQ_WINGCORE_ADD	// C1 C8, 40 bytes (dump 1404B92F0)
{
	PBMSG_HEAD h;
	BYTE unk3;
	int iUserGuid;	// 4
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// 13
	BYTE btPos;	// 1E
	BYTE btCoreIndex;	// 1F
	WORD wItemCode;	// 20
	BYTE btLevel;	// 22
	BYTE btOption1;	// 23
	BYTE btOption2;	// 24
	BYTE unk25[3];
};

struct PMSG_REQ_WINGCORE_INSERT	// C1 61:05 (dump 1406215F0)
{
	PBMSG_HEAD2 h;
	int iWingPos;	// 4
	int iCorePos;	// 8
};

struct PMSG_ANS_WINGCORE_INSERT	// C1 C5:70, 12 bytes (dump 140621670)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btPos;	// 5
	BYTE btCoreIndex;	// 6
	WORD wItemCode;	// 7
	BYTE btLevel;	// 9
	BYTE btOption1;	// A
	BYTE btOption2;	// B
};

struct PMSG_REQ_WINGCORE_OUT	// C1 61:95 (dump 140621700)
{
	PBMSG_HEAD2 h;
	int iWingPos;	// 4
	BYTE btFlag;	// 8
};

struct PMSG_ANS_WINGCORE_OUT	// C1 C5:80, 7 bytes (dump 140621790) - 1 ok, 2 no room
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btPos;	// 5
	BYTE btCoreIndex;	// 6
};

struct PMSG_WINGCORE_INFO	// C2 C5:96, 6 + count * 7 (dump 1404BA600)
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
};
#pragma pack ()

struct WINGCORE_LIST_DATA	// WingCoreOption.xml WingCoreList
{
	int iIndex;
	int iType;
	int iItemCode;
	int iOptionIndex;
	int iFormulaGroup;
	int iFormulaID;
};

struct WINGCORE_OPTION_DATA	// WingCoreOption.xml WingCoreOption
{
	int iCoreType;
	int iIndex;
	int iValue;
	int iRate;
};

struct WINGCORE_LEVELUP_DATA	// WingCoreOption.xml WingCoreLevelUp (WingCoreLevelUpMix)
{
	int iReqMoney;
	int iReqItemCode;
	int iReqItemCount;
	int iSuccessRate;
};

class CItem;

class CWingCoreSystem
{
public:
	CWingCoreSystem();
	virtual ~CWingCoreSystem();

	void Load(LPSTR szFile);
	void CalcWingCore(struct OBJECTSTRUCT * lpObj);
	int GetOption(struct OBJECTSTRUCT * lpObj, int iOptionIndex);
	bool IsCoreCompatible(int iWingCode, int iCoreCode);
	WINGCORE_LIST_DATA * GetCoreData(int iItemCode);
	WINGCORE_OPTION_DATA * GetOptionData(int iCoreType, int iIndex);

	int GetMixRate() { return this->m_iMixRate; }
	int GetMixMoney() { return this->m_iMixMoney; }
	int GetRandomCoreItem();
	void RollCoreOptions(BYTE * lpOption);
	bool RollCoreOptionCount(int iItemCode, BYTE * lpOption, int iCount);	// dump 1404BBBA0
	void MakeScriptCoreOptions(int iItemCode, const int * lpExcTokens, int iTokenCount, BYTE * lpOption);	// dump 1404BBA10
	WINGCORE_LEVELUP_DATA * GetLevelUpData(int iLevel);

	void CGReqInsertCore(PMSG_REQ_WINGCORE_INSERT * lpMsg, int aIndex);
	void CGReqCoreOut(PMSG_REQ_WINGCORE_OUT * lpMsg, int aIndex);

	bool IsWingCoreItem(int iItemCode);
	bool IsCoreWing(int iItemCode);
	bool IsCoreWing(CItem * lpItem);

	void GDReqWingCoreInfo(struct OBJECTSTRUCT * lpObj);
	void DGAnsWingCoreInfo(LPBYTE lpRecv);
	void GDReqSaveWingCoreInfo(int aIndex);

	bool AddWingCoreInfo(int aIndex, int iPos, int iCoreIndex, int iItemCode, int iLevel, int iOption1, int iOption2);	// dump 1404B8240
	bool DelWingCoreInfo(int aIndex, int iPos, int iCoreIndex);	// dump 1404B8470
	bool InsertWingCoreInfo(struct OBJECTSTRUCT * lpObj, int iPos, int iCoreIndex, int iItemCode, int iLevel, int iOption1, int iOption2);
	void GDReqAddWingCoreInfo(struct OBJECTSTRUCT * lpObj, int iPos, int iCoreIndex, int iItemCode, int iLevel, int iOption1, int iOption2);	// dump 1404B92F0
	void GDReqDelWingCoreInfo(struct OBJECTSTRUCT * lpObj, int iPos, int iCoreIndex);	// dump 1404B9240
	WINGCORE_INFO * GetWingCoreInfo(int aIndex, int iPos, int iCoreIndex);
	int GetFreeCoreIndex(int aIndex, int iPos, BYTE * lpReserved, int iReservedCount);
	bool SwitchWingCore(int aIndex, CItem * lpItem, int iTargetPos);
	bool IsEnableTransWingCoreInfo(int aIndex, int targetIndex);	// dump 1404BAD30
	void CheckItemCores(int aIndex, int iPos);

	void GCWingCoreInfo(int aIndex);

private:
	bool CheckCoreState(struct OBJECTSTRUCT * lpObj, const char * szAction);

	std::vector<WINGCORE_LIST_DATA> m_vtCoreList;
	std::vector<WINGCORE_OPTION_DATA> m_vtOption;
	WINGCORE_LEVELUP_DATA m_LevelUp[MAX_WINGCORE_LEVEL];
	int m_iOptionCountRate[3];	// OptionRandCount (WingCoreMix)
	int m_iMixRate;	// ChaosBox.ini [Wings] WingCoreRate
	int m_iMixMoney;	// ChaosBox.ini [Wings] WingCoreRequireMoney
};

extern CWingCoreSystem g_WingCoreSystem;

#endif
