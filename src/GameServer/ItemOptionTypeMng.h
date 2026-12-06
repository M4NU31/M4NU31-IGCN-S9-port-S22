//////////////////////////////////////////////////////////////////////
// ItemOptionTypeMng.h
#ifndef ITEMOPTIONTYPEMNG_H
#define ITEMOPTIONTYPEMNG_H

#include "zzzitem.h"
#include "user.h"
#include <map>

// S22 Items\ExcellentOptions.xml (dump CItemOptionTypeMng::LoadScript_2 1404DC6D0): option Number 0..5 are the m_NewOption bits
// (0 = 0x20 .. 5 = 0x01), Number 6.. are kept in m_SocketOption[0..2] (mastery / legendary items); the effect of an option is the
// CommonOptionEffect of its ID, the value comes from Operator / Value / FormulaID (dump 1404E0AD0)
#define MAX_EXCELLENT_COMMON_OPTIONS	21
#define MAX_EXCELLENT_WING_OPTIONS		40
#define MAX_EXCELLENT_KIND				15
#define MAX_EXCELLENT_OPTION_COUNT		9
#define MAX_EXCELLENT_SOCKET_SLOT		3
#define EXC_KIND_BLESSED_ARCHANGEL		100
#define EXC_KIND_NOT_BLESSED_ARCHANGEL	101

enum EXC_OPTION_OPERATOR
{
	EXC_OPERATOR_ADD = 1,
	EXC_OPERATOR_PERCENT = 2,
	EXC_OPERATOR_LEVEL = 3,		// value * (level + master level) / 20
	EXC_OPERATOR_LIFE = 4,		// life / value
	EXC_OPERATOR_MANA = 5,		// mana / value
	EXC_OPERATOR_ITEM_LEVEL = 6,	// value + 5 * item level
	EXC_OPERATOR_FORMULA = 100,	// FormulaData.xml ExcellentOption (item drop level, level + master level)
};

struct EXC_OPTION_EFFECT	// CommonOptionEffect / WingOptionEffect
{
	BYTE btEtc;
	BYTE btRate;
	BYTE btAttack;
	BYTE btDefense;
	BYTE btLife;
	BYTE btMana;
	BYTE btSkill;
};

struct COMMON_EXT_OPTION_TYPE
{
	void Clear()
	{
		this->OptionID = -1;
		for (int i = 0; i < MAX_EXCELLENT_KIND; i++) this->ItemKindA[i] = -1;
		this->OptionNumber = -1;
		this->Operator = 0;
		this->FormulaID = -1;
		this->OptionRate = 0;
		memset(this->OptionName, 0x00, sizeof(this->OptionName));
		this->OptionValue = 0;
		memset(&this->Effect, 0, sizeof(this->Effect));
	}

	int OptionID;
	int ItemKindA[MAX_EXCELLENT_KIND];
	int OptionNumber;
	int Operator;
	int FormulaID;
	DWORD OptionRate;
	char OptionName[128];
	int OptionValue;
	EXC_OPTION_EFFECT Effect;
};

struct WING_EXT_OPTION_TYPE
{
	void Clear()
	{
		this->OptionID = -1;
		this->ItemKindA = -1;
		this->ItemKindB = -1;
		this->OptionNumber = -1;
		this->Operator = 0;
		this->FormulaID = -1;
		this->OptionRate = 0;
		memset(this->OptionName, 0, sizeof(this->OptionName));
		this->OptionValue = 0;
		memset(&this->Effect, 0, sizeof(this->Effect));
	}

	int OptionID;
	int ItemKindA;
	int ItemKindB;
	int OptionNumber;
	int Operator;
	int FormulaID;
	DWORD OptionRate;
	char OptionName[128];
	int OptionValue;
	EXC_OPTION_EFFECT Effect;
};

#define MAX_ACCESSORY_ITEM_OPTION	8	// dump 1404DDE50 walks 8 entries of 0x48; S22 AccessoryItem.xml has 8 items

struct ACCESSORY_ITEM_OPTION_VALUE
{
	void Clear()
	{
		this->ItemType = -1;
		this->ItemIndex = -1;
		for (int i = 0; i < 16; ++i)
			this->LevelValue[i] = -1;
	}
	int ItemType;
	int ItemIndex;
	int LevelValue[16];
};

struct EXC_OPTION_DROP_RATE	// OptionDropRate Common / Wing Kind: Zero..Nine (n / 10000)
{
	int iRate[MAX_EXCELLENT_OPTION_COUNT + 1];
};

// S22 guardian mounts (ItemKindB 79), Items\GuardianItemOption.xml (dump CItemOptionTypeMng 1404DECC0..1404E2C20): up to 4
// option numbers in CItem::m_SocketOption[0..3] and the elite option set in m_SocketOption[4]; the values are FormulaData
// GuardianItem formulas at the guardian level (options 2 / 3: per 20 character levels between LowerBound and UpperBound)
#define MAX_GUARDIAN_OPTION_DATA	40
#define MAX_GUARDIAN_OPTION			4

enum GUARDIAN_OPTION_TYPE
{
	GUARDIAN_OPT_ELEMENTAL_DAMAGE = 0,
	GUARDIAN_OPT_ELEMENTAL_DEFENSE = 1,
	GUARDIAN_OPT_DEFENSE_PER_LEVEL = 2,
	GUARDIAN_OPT_DAMAGE_PER_LEVEL = 3,
	GUARDIAN_OPT_HP_RECOVERY = 4,
};

// elite option numbers: the elite monster skill (dump 1405A12F0, SkillEliteMonster) subtracts them from the bleeding (buff 309) /
// poison (310) damage and the attack (311) / attack speed (312) / defense (313) reduction it puts on a guardian rider
enum GUARDIAN_ELITE_OPTION_TYPE
{
	GUARDIAN_ELITE_BLEEDING_RESISTANCE = 0,
	GUARDIAN_ELITE_POISON_RESISTANCE = 1,
	GUARDIAN_ELITE_ATTACK_REDUCTION_RESISTANCE = 2,
	GUARDIAN_ELITE_ATTACK_SPEED_REDUCTION_RESISTANCE = 3,
	GUARDIAN_ELITE_DEFENSE_REDUCTION_RESISTANCE = 4,
};

enum GUARDIAN_VALUE_TYPE	// dump 1404E2640
{
	GUARDIAN_VALUE_OPTION = 0,
	GUARDIAN_VALUE_ELITE = 1,
	GUARDIAN_VALUE_BASE = 2,	// option 0: +7 attack speed of every guardian
};

struct GUARDIAN_OPTION_DATA	// OptionSettings::Guardian
{
	int iNumber;
	int iOptionNumber;
	int iFormulaID;
	int iLowerBound;
	int iUpperBound;
};

struct GUARDIAN_ELITE_OPTION_DATA	// EliteOptionSettings::Guardian
{
	int iNumber;
	int iOptionSet;
	int iOptionNumber[2];
	int iFormulaID[2];
	int iValueType[2];
};

class CItemOptionTypeMng
{
public:

	void Initialize();
	bool LoadScript(char *pchFileName);

	void Initialize_AccessoryItemOption();
	bool LoadAccessoryItemOptionScript(char *pchFileName);
	
	int CommonExcOptionRand(int ItemKindA);	// m_NewOption bits only
	bool IsExcOptionKind(COMMON_EXT_OPTION_TYPE * lpOption, int iItemType);	// dump 1404E1AE0
	bool HasExcOption(BYTE btNewOption, const BYTE * lpSocketOption, int iNumber);	// dump 1404E1A90
	bool AddExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption, int iNumber);
	int MakeRandomExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption);	// dump 1404DF1F0
	int MakeExcOptionCount(int iItemType, int iCount, BYTE & btNewOption, BYTE * lpSocketOption);	// dump 1404DF550
	bool MakeFullExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption);	// dump 1404DF8F0
	int GetExcOptionMaxCount(int iItemType);	// dump 1404DFE40

	// Wings options by the KindA / KindB of the item (lpSocketOption: 5 bytes)
	bool IsWingExcOptionItem(int iItemType);
	int GetWingExcOptionMaxCount(int iItemType);	// dump 1404DFEF0
	BYTE MakeRandomWingExcOption(int iItemType, BYTE * lpSocketOption);	// dump 1404DFF40 (OptionDropRate Wing)
	bool MakeWingExcOptionCount(int iItemType, int iCount, BYTE & btNewOption, BYTE * lpSocketOption);	// dump 1404E0300
	BYTE MakeWingExcOptionRange(int iItemType, int iMin, int iMax, BYTE * lpSocketOption);	// dump 1404E0520
	bool MakeFullWingExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption);	// dump 1404DFC90
	int GetMonsterDieRecoveryValue(bool bMana);

	void CalcExcOptionEffect(OBJECTSTRUCT *lpObj);	// dump 1404E0760
	void CalcWingOptionEffect(OBJECTSTRUCT *lpObj);	// dump 1404E0960

	COMMON_EXT_OPTION_TYPE * GetCommonExcOption(int ExcOptionID);
	COMMON_EXT_OPTION_TYPE * GetCommonExcOptionByIndex(int iIndex) { return (iIndex >= 0 && iIndex < MAX_EXCELLENT_COMMON_OPTIONS) ? &this->m_CommonExtOptionType[iIndex] : NULL; }
	WING_EXT_OPTION_TYPE * GetWingOption(int ExcOptionID);

	bool LoadGuardianItemOption(char * pchFileName);	// dump 1404DED30
	int GetGuardianNumber(int iItemCode);	// dump 1404E2500
	GUARDIAN_OPTION_DATA * GetGuardianOption(int iNumber, int iOptionNumber);	// dump 1404E25C0
	GUARDIAN_ELITE_OPTION_DATA * GetGuardianEliteOption(int iNumber, int iOptionSet);	// dump 1404E2600
	int GetGuardianOptionCount(int iNumber, LPBYTE lpSocketOption);	// dump 1404E2870
	bool MakeGuardianOption(int iItemCode, LPBYTE lpSocketOption, int iCount, int iMode);	// dump 1404E2C20
	int GetGuardianOptionValue(OBJECTSTRUCT * lpObj, int iType, int iOption);	// dump 1404E2640
	void CalcGuardianOption(OBJECTSTRUCT * lpObj);	// CalcCharacter, dump 14057C120
	static void ConvertOldExcOption(BYTE & btExcOption, BYTE * btSocket);	// dump 1404E1BB0
	void GuardianHPRecovery(OBJECTSTRUCT * lpObj);	// dump 140688C60

	GUARDIAN_OPTION_DATA m_GuardianOption[MAX_GUARDIAN_OPTION_DATA];
	GUARDIAN_ELITE_OPTION_DATA m_GuardianEliteOption[MAX_GUARDIAN_OPTION_DATA];
	int m_iGuardianOptionRate[MAX_GUARDIAN_OPTION];	// One..Four, out of 10000
	int m_iGuardianHPRecoveryOptRate;

	COMMON_EXT_OPTION_TYPE m_CommonExtOptionType[MAX_EXCELLENT_COMMON_OPTIONS];
	WING_EXT_OPTION_TYPE m_WingExtOptionType[MAX_EXCELLENT_WING_OPTIONS];
	ACCESSORY_ITEM_OPTION_VALUE m_AccessoryItemOptionValue[MAX_ACCESSORY_ITEM_OPTION];
	std::map<int, EXC_OPTION_DROP_RATE> m_mapCommonOptionRate;	// by KindA
	std::map<int, EXC_OPTION_DROP_RATE> m_mapWingOptionRate;	// by KindA << 16 | KindB

private:
	int GetExcOptionCandidates(int iItemType, BYTE btNewOption, const BYTE * lpSocketOption, int * lpNumbers, int * lpRates);
	int GetWingExcOptionCandidates(int iItemType, bool bSkipOwned, BYTE btNewOption, const BYTE * lpSocketOption, int * lpNumbers, int * lpRates);
	int DrawExcOptions(int iItemType, int iCount, int * lpNumbers, int * lpRates, int iCandidates, BYTE & btNewOption, BYTE * lpSocketOption);
	int GetExcOptionValue(OBJECTSTRUCT * lpObj, int iBase, int iOperator, int iValue, int iFormulaID, CItem * lpItem);	// dump 1404E0AD0
	void ApplyExcOptionEffect(OBJECTSTRUCT * lpObj, const EXC_OPTION_EFFECT & Effect, int iValue, int iOperator, int iFormulaID, int iPos);	// dump 1404E0CB0
}; 

extern CItemOptionTypeMng g_ItemOptionTypeMng;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

