//////////////////////////////////////////////////////////////////////
// PentagramSystem.h
#ifndef PENTAGRAMSYSTEM_H
#define PENTAGRAMSYSTEM_H

#include "zzzitem.h"
#include "user.h"

#define EL_NONE			0
#define EL_FIRE			1
#define EL_WATER		2
#define EL_EARTH		3
#define EL_WIND			4
#define EL_DARKNESS		5

#define MAX_PENTAGRAM_SERVER_ATTRIBUTE	14	// PentagramItemDropRate.xml ServerElementRate
#define MAX_PENTAGRAM_SOCKET_RATE		15	// PentagramItemDropRate.xml SocketRate (S22: 15 Socket rows, 9.5: 13)
#define MAX_PENTAGRAM_MONSTER_DROP		30	// PentagramItemDropRate.xml ItemDropRate

#define IN_INVENTORY	0
#define IN_WAREHOUSE	1
#define IN_TRADE		2
#define IN_PSHOP		3

#define EL_SETOPTION_NONE	0
#define EL_SETOPTION_ADD_DAMAGE 1
#define EL_SETOPTION_ADD_DEFENSE 2
#define EL_SETOPTION_ADD_CRITICALDMG 3
#define EL_SETOPTION_ADD_FROM_NORMAL_DEFENSE 4
#define EL_SETOPTION_ADD_FROM_NORMAL_DAMAGE 5
#define EL_SETOPTION_ADD_RESIST_AGAINST_ELEMENT 6
#define EL_SETOPTION_ADD_RESIST_AGAINST_ATTACK 7

struct SERVER_ATTRIBUTE_DEFINE
{
	void Clear()
	{
		this->ListIndex = 0;
		this->ServerIndex = 0;
		this->FireRate = 0;
		this->WaterRate = 0;
		this->WindRate = 0;
		this->EarthRate = 0;
		this->DarkRate = 0;
	}

	int ListIndex;
	int ServerIndex;
	int FireRate;
	int WaterRate;
	int WindRate;
	int EarthRate;
	int DarkRate;
};

struct PENTAGRAM_ITEM_OPEN_SOCKET_RATE
{
	void Clear()
	{
		this->SocketCount = 0;
		this->SocketOpenRate = 0;
		this->SocketOpenSet = 0;
		this->Slot_1 = 0;
		this->Slot_2 = 0;
		this->Slot_3 = 0;
		this->Slot_4 = 0;
		this->Slot_5 = 0;
	}

	int SocketCount;
	int SocketOpenRate;
	int SocketOpenSet;
	int Slot_1;
	int Slot_2;
	int Slot_3;
	int Slot_4;
	int Slot_5;
};

struct MONSTER_DROP_ITEM_RATE
{
	void Clear()
	{
		this->MonsterClass = 0;

		for (int i = 0; i<5; i++)
		{
			this->DropItemType[i] = 0;
			this->DropItemIndex[i] = 0;
			this->DropItemRate[i] = 0;
		}
	}

	int MonsterClass;
	int DropItemType[6];
	int DropItemIndex[6];
	int DropItemRate[6];
};

struct JEWEL_OUT_RATE
{
	void Clear()
	{
		this->JewelOutIndex = 0;
		this->JewelRank = 0;
		this->JewelLevel = 0;
		this->OutRate = 0;
	}

	int JewelOutIndex;
	int JewelRank;
	int JewelLevel;
	int OutRate;
};

struct PENTAGRAM_SET_EFFECT
{
	void Clear()
	{
		this->SetIndex = 0;

		for (int i = 0; i < 6; i++)
		{
			this->RON[i] = 0;
		}

		this->Value1 = 0;
		this->Value2 = 0;
		this->Value3 = 0;
		this->Value4 = 0;
	}

	int SetIndex;
	int RON[6];
	int Value1;
	int Value2;
	int Value3;
	int Value4;
};

struct PENTAGRAM_HAVE_SET_OPTION
{
	int BundleIndex;
	int ItemType;
	int ItemIndex;
	int SetOptionIndex[26];
};

struct PENTAGRAM_ITEM_OPTION
{
	void Clear()
	{
		this->ItemType = 0;
		this->ItemIndex = 0;
		memset(this->ItemName, 0, sizeof(this->ItemName));
		this->Grade = 0;
		
		for (int i = 0; i < 7; i++)
		{
			this->OptionNum[i] = -1;
		}
	}

	int ItemType;
	int ItemIndex;
	char ItemName[64];
	int Grade;
	int OptionNum[7];
};

#define MAX_PENTAGRAM_ITEM_OPTION			50	// PentagramOption.xml OptionList (dump 141EB7B28, 104 bytes each)
#define MAX_PENTAGRAM_OPTION_ENABLE_NEED	60	// OptionSetting (dump 141EB8F78, 128 bytes each)
#define MAX_PENTAGRAM_OPTION_NEED			5	// Type1..5 / Rank1..5 / Level1..5

struct PENTAGRAM_ITEM_OPTION_ENABLE_NEED
{
	void Clear()
	{
		this->OptionNum = 0;
		memset(this->OptionName, 0, sizeof(this->OptionName));

		for (int i = 0; i < MAX_PENTAGRAM_OPTION_NEED; i++)
		{
			this->Need_ErrtelKind[i] = -1;
			this->Need_ErrtelRank[i] = -1;
			this->Need_ErrtelLevel[i] = -1;
		}
	}

	int OptionNum;
	char OptionName[64];
	int Need_ErrtelKind[MAX_PENTAGRAM_OPTION_NEED];
	int Need_ErrtelRank[MAX_PENTAGRAM_OPTION_NEED];
	int Need_ErrtelLevel[MAX_PENTAGRAM_OPTION_NEED];
};

struct PENTAGRAM_SOCKET_RATE_BY_GRADE
{
	void Clear()
	{
		this->Grade = 0;

		for (int i = 0; i < 5; i++)
		{
			this->SocketRate[i] = 0;
		}
	}

	int Grade;
	int SocketRate[5];
};

#pragma pack (1)
struct PMSG_ANS_PENTAGRAMJEWEL
{
	PWMSG_HEAD h;
	BYTE btJewelCnt;
	BYTE btPad05[3];
	int iUserIndex;
	int iAnsType;
};
static_assert(sizeof(PMSG_ANS_PENTAGRAMJEWEL) == 16, "PMSG_ANS_PENTAGRAMJEWEL must be 16 bytes");
#pragma pack ()

#define MAX_ERRTEL_SET_OPTION			30
#define MAX_ERRTEL_SET_OPTION_INDEX		10

// ErrtelSetOptionList indexes (PD m_wErrtelSetOption)
enum ERRTEL_SET_OPTION_INDEX
{
	ERRTEL_SET_ELEMENTAL_ATTACK = 0,
	ERRTEL_SET_ELEMENTAL_DEFENSE = 1,
	ERRTEL_SET_MAX_ATTACK = 2,	// dump PD+42976: added at hit time to the max damage (CObjAttack::GetAttackDamage 140573DDF)
	ERRTEL_SET_DEFENSE = 3,	// dump PD+42978: added to the defense before its * 10 / 20 (CalcCharacter 140580439)
	ERRTEL_SET_ELEMENTAL_BASE_DEFENSE = 4,
	ERRTEL_SET_ELEMENTAL_DAMAGE = 5,
	ERRTEL_SET_ATTACK = 6,	// dump PD+42984: added at hit time with the set skill damage (SetOpAddSkillAttack)
	ERRTEL_SET_WIZARDRY = 7,
	ERRTEL_SET_ATTACK_WIZARDRY = 8,
	ERRTEL_SET_WIZARDRY_CURSE = 9,
};

struct ERRTEL_SET_OPTION	// ErrtelSetOption.xml ErrtelSetOption::Set
{
	int ID;
	int OptionIndex[3][2];	// Set2 / Set3 / Set4, two options each
	int OptionValue[3][2];
};

struct ERRTEL_SET_OPTION_TYPE	// ErrtelSetOption.xml ErrtelSetOptionType::Errtel
{
	int ItemCode;
	int SetID[3];
	int Rate[3];	// pool weight of SetID[n] (dump 1405BE120)
};

class CPentagramSystem
{
public:
	CPentagramSystem(void);
	virtual ~CPentagramSystem(void);

	void Initialize_Drop();
	bool LoadDropScript(char* pchFileName);
	void Initialize_JewelOutRate();
	bool LoadJewelOutRate(char* pchFileName);
	void Initialize_PentagramItemOption();
	bool LoadPentagramOptionScript(char* pchFileName);

	bool IsPentagramItem(CItem *lpItemData);

	bool IsPentagramJewel(CItem *lpItemData);
	bool IsPentagramJewel(int ItemCode);

	void ClearPentagramItem(int aIndex);
	void CalcPentagramItem(int aIndex, CItem *lpItemData);	// dump 1405BC890
	bool IsOptionActive(OBJECTSTRUCT *lpObj, int iOptionNum);	// dump 1405C3260
	int GetItemElementalDefense(CItem *lpItem);	// dump CItem+306 (CItem::Convert 1406B3270)
	void AddRadianceSkill(OBJECTSTRUCT *lpObj, int iSkill);	// dump 1405C2F00
	void DelRadianceSkills(OBJECTSTRUCT *lpObj);	// dump 140675AC0

	int AttributeMonsterItemDrop(OBJECTSTRUCT *lpObj);
	int GetServerDropElement();	// PentagramItemDropRate.xml ServerElementRate for this server code, 1..5

	BYTE GetMakePentagramSlotCountNKind(BYTE *btEnableSlot, int iType);
	bool MakePentagramSocketSlot(CItem *lpItemData, BYTE btSocketSlot1, BYTE btSocketSlot2, BYTE btSocketSlot3, BYTE btSocketSlot4, BYTE btSocketSlot5);

	bool SwitchPentagramJewel(int aIndex, CItem *lpSourceItem, int iSwitchType);
	bool AddPentagramJewelInfo(int aIndex, int iJewelPos, int iJewelIndex, int iItemType, int iItemIndex, int iMainAttribute, int iJewelLevel, BYTE btRank1OptionNum, BYTE btRank1Level, BYTE btRank2OptionNum, BYTE btRank2Level, BYTE btRank3OptionNum, BYTE btRank3Level, BYTE btRank4OptionNum, BYTE btRank4Level, BYTE btRank5OptionNum, BYTE btRank5Level, BYTE btSetOption = 0xFF);
	bool DelPentagramJewelInfo(int aIndex, CItem *lpItemData);
	bool DelPentagramJewelInfo(int aIndex, int iJewelPos, int iJewelIndex);

	void DBREQ_GetPentagramJewel(OBJECTSTRUCT *lpObj, char *szAccountId, int iJewelPos);
	void DBANS_GetPentagramJewel(LPBYTE lpRecv);
	void GCPentagramJewelInfo(int aIndex, int iJewelPos);
	void DBREQ_SetPentagramJewel(int aIndex, int iJewelPos);
	void DBREQ_DelPentagramJewel(int aIndex, int iJewelPos, int iJewelIndex);
	void DBREQ_InsertPentagramJewel(int aIndex, int iJewelPos, int iJewelIndex, int iItemType, int iItemIndex, int iMainAttribute, int iJewelLevel, BYTE btRank1, BYTE btRank1Level, BYTE btRank2, BYTE btRank2Level, BYTE btRank3, BYTE btRank3Level, BYTE btRank4, BYTE btRank4Level, BYTE btRank5, BYTE btRank5Level, BYTE btSetOption = 0xFF);

	int PentagramJewel_IN(int aIndex, int iPentagramItemPos, int iJewelItemPos);
	int PentagramJewel_OUT(int aIndex, int iPentagramItemPos, BYTE btSocketIndex, BYTE *btJewelPos, BYTE *btJewelDBIndex, int iBlessItemPos = -1);	// dump 1405C1D90

	bool GCTransPentagramJewelViewInfo(int aIndex, CItem *lpItemData);

	int IsEnableToTradePentagramItem(OBJECTSTRUCT *lpObj);
	int IsEnableTransPentagramJewelInfo(int aIndex, int targetIndex);

	int CheckOverlapMythrilPiece(int iIndex, int iItemType, int iMainAttribute);

	int AddTradeCount(OBJECTSTRUCT *lpObj, int source, int target);

	bool IsMasteryPentagram(int ItemCode);	// 12,500..503
	BYTE OpenPentagramSlot(int aIndex, int iPentagramPos, int iSlotItemPos);	// dump 1405C2D60
	bool IsMasteryErrtel(int ItemCode);	// 12,505..508
	bool IsKindPentagram(int ItemCode);	// dump 1405BC520: ItemKindA 25 / ItemKindB 43
	bool IsErrtel(int ItemCode);	// dump 1405BC610: mastery errtels or the errtels of the jewel option table
	bool IsMithril(int ItemCode);	// dump 1405BC740: 12,144 / 12,145 / 12,148
	bool LoadErrtelSetOptionScript(char *pchFileName);	// dump 1405BB1D0
	BYTE GetRandomErrtelSetOption(int iItemCode);	// dump 1405BE120
	int GetUpgradeSetOptionRate() { return this->m_iUpgradeSetOptionRate; }
	void CalcErrtelSetOption(OBJECTSTRUCT *lpObj, CItem *lpPentagram);	// dump 1405BDDC0
	void ApplyErrtelSetOption(OBJECTSTRUCT *lpObj);
	int GetEnhancedOptionValue(OBJECTSTRUCT *lpObj, int iElement, bool bDefense);	// dump 140577C30

private:
	ERRTEL_SET_OPTION m_ErrtelSetOption[MAX_ERRTEL_SET_OPTION];
	int m_iErrtelSetOptionCount;
	std::vector<ERRTEL_SET_OPTION_TYPE> m_vtErrtelSetOptionType;
	int m_iUpgradeSetOptionRate;

	SERVER_ATTRIBUTE_DEFINE m_ServerAttributeDefine[MAX_PENTAGRAM_SERVER_ATTRIBUTE];
	PENTAGRAM_ITEM_OPEN_SOCKET_RATE m_PentagramItemOpenSocketRate[MAX_PENTAGRAM_SOCKET_RATE];
	MONSTER_DROP_ITEM_RATE m_MonsterDropItemRate[MAX_PENTAGRAM_MONSTER_DROP];
	JEWEL_OUT_RATE m_JewelOutRate[55];
	PENTAGRAM_SET_EFFECT m_AttackSetEffect[6];
	PENTAGRAM_SET_EFFECT m_RelationShipSetEffect[20];
	PENTAGRAM_HAVE_SET_OPTION m_PentagramHaveSetOption[20];
	PENTAGRAM_ITEM_OPTION m_PentagramItemOption[MAX_PENTAGRAM_ITEM_OPTION];
	PENTAGRAM_ITEM_OPTION_ENABLE_NEED m_PentagramItemOptionEnableNeed[MAX_PENTAGRAM_OPTION_ENABLE_NEED];
	PENTAGRAM_SOCKET_RATE_BY_GRADE m_PentagramSocketRateByGrade[3];
};

extern CPentagramSystem g_PentagramSystem;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

