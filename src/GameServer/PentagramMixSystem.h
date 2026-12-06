//////////////////////////////////////////////////////////////////////
// PentagramMixSystem.h
#ifndef PENTAGRAM_MIX_SYSTEM_H
#define PENTAGRAM_MIX_SYSTEM_H

#include "user.h"
#include "zzzitem.h"
#include "PentagramSystem.h"

struct PMSG_REQ_PENTAGRAM_MASTERY_MIX;
struct PMSG_REQ_PENTAGRAM_WING_ADD_OPTION;
struct PMSG_REQ_PENTAGRAM_WING_OPTION_LEVELUP;

// S22 mixes are made in the inventory (Adniel NPC), results of PentagramRefineInventory / PentagramJewel_UpgradeInInventory
#define PENTAGRAM_MIX_FAIL							0
#define PENTAGRAM_MIX_SUCCESS						1
#define PENTAGRAM_MIX_LOCKED						0xFE	// -2
#define PENTAGRAM_MIX_PSHOP_OPEN					0xFD	// -3
#define PENTAGRAM_MIX_NOTFOUND						0xFC	// -4
#define PENTAGRAM_MIX_SOURCE_MISMATCH				0xFB	// -5
#define PENTAGRAM_MIX_MATERIAL_MISMATCH				0xFA	// -6
#define PENTAGRAM_MIX_NOT_ENOUGH_ZEN				0xF9	// -7
#define PENTAGRAM_MIX_RESULT_NOTFOUND				0xF8	// -8

#define PENTAGRAM_MIX_MATERIAL_COUNT				5
#define PENTAGRAM_MIX_GROUP_SIZE					9
#define EARRING_MIX_MATERIAL_SLOTS					28
#define PENTAGRAM_MIX_LEVEL_COUNT					16

// special mode of the errtel level upgrade (LevelUpgradeSpecialMode), sent back as the result and used by the next upgrade
#define PENTAGRAM_SPECIAL_ADD_RATE_5				17
#define PENTAGRAM_SPECIAL_ADD_RATE_10				18
#define PENTAGRAM_SPECIAL_SKIP_2_LEVELS				19
#define PENTAGRAM_SPECIAL_SKIP_3_LEVELS				20

// elemental options of the 4th wings (ItemKindB 76, PentagramWingAttribute.xml): main option level in m_BonusSocketOption
// (0xFF = none), additional option in m_SocketOption[4] as (index << 4) | level
enum PENTAGRAM_WING_OPTION
{
	PENTAGRAM_WING_OPT_DAMAGE = 0,
	PENTAGRAM_WING_OPT_ATTACK_RATE = 1,
	PENTAGRAM_WING_OPT_DEFENSE_RATE = 2,
	PENTAGRAM_WING_OPT_DAMAGE_2 = 3,
	PENTAGRAM_WING_OPT_DEFENSE_2 = 4,
	PENTAGRAM_WING_OPT_ATTACK_RATE_2 = 5,
	PENTAGRAM_WING_OPT_DEFENSE_RATE_2 = 6,
	PENTAGRAM_WING_OPT_MAIN = 16,	// elemental defense
};

#define PENTAGRAM_WING_OPTION_LEVELS				16
#define PENTAGRAM_WING_ADD_OPTION_COUNT				16

struct PENTAGRAM_WING_ADD_OPTION
{
	int Index;
	int Rate;
	int Value[PENTAGRAM_WING_OPTION_LEVELS];
};

struct PENTAGRAM_MIX_MATERIAL
{
	int Type;
	int Index;
	int Count;
};

struct REFINE_OPTION	// CombinationMaterials
{
	int RefineIndex;
	int RefineSuccessRate;
	PENTAGRAM_MIX_MATERIAL Material[PENTAGRAM_MIX_MATERIAL_COUNT];
	int NeedMoney;
};

struct REFINE_SUCCESS_OPTION	// CombinationResult
{
	int SuccessRefineIndex;
	int Success_AcquisitionRate[5];
	int Success_AcquisitionItem_Type[5];
	int Success_AcquisitionItem_Index[5];
	int Success_AcquisitionItem_Num[5];
};

struct JEWEL_LEVEL_UPGRADE_NEED_ITEM	// RegularErrtelLevelUp, MasterErrtelLevelUp
{
	int TargetItemLevel;
	int MainSourceItemLevel;
	int MainSourceItemNum;
	PENTAGRAM_MIX_MATERIAL Material[PENTAGRAM_MIX_MATERIAL_COUNT];
	int NeedMoney;
};

struct JEWEL_RANK_UPGRADE_NEED_ITEM	// ErrtelsRankUpgrade
{
	int TargetItemRank;
	int MainSourceItemRank;
	int MainSourceItemNum;
	PENTAGRAM_MIX_MATERIAL Material[PENTAGRAM_MIX_MATERIAL_COUNT];
	int NeedMoney;
};

struct JEWEL_RANK_UPGRADE_DETERMINE_RATE	// ErrtelsRankUpgradeSocketRate
{
	int RankStep;
	int RankRate[4];	// Socket2Rate..Socket5Rate
	int LevelSuccessRate[4];	// SuccessRateLv7..SuccessRateLv10
};

struct PENTAGRAM_SPECIAL_MODE	// LevelUpgradeSpecialMode
{
	int OpenRate;
	int OneOpAddRateLv5;
	int TwoOpAddRateLv10;
	int ThreeOpSkip2Levels;
	int FourOpSkip3Levels;
};

struct PENTAGRAM_LEVEL_MIX	// WingAddOption, WingOptionLevelUp, EarringLevelUp, EnhancedElementalOptionLevelUp
{
	int ReqLevel;
	int SuccessRate;	// n/1000000
	PENTAGRAM_MIX_MATERIAL Material[PENTAGRAM_MIX_MATERIAL_COUNT];
	int NeedMoney;
};

struct MASTERY_UPGRADE_RATE	// ElementalUpgrade.xml MasteryPentagramUpgrade / MasteryErrtelUpgrade Rate
{
	int Mastery;	// ItemList MasteryPentagram of the source, 0 = regular
	int Rank;	// errtel rows: rank of the source, -1 = any
	int SuccessRate[16];	// n/100 by the level of the source
};

struct MASTERY_UPGRADE_ITEM	// ElementalUpgrade.xml Pentagram / Errtel
{
	int ItemCode;
	PENTAGRAM_MIX_MATERIAL Material[4];	// 1 = emblem, 2..4 = the three material slots
	int ResultCode;
};

struct PENTAGRAM_JEWEL_ITEM_OPTION
{
	void Clear()
	{
		this->JewelIndex = 0;
		this->PentagramJewel_Type = 0;
		this->PentagramJewel_Index = 0;
		this->ItemRank = 0;
		this->RankOptionNum = 0;
		this->RankOptionNumRate = 0;
		this->RON = 0;

		for (int i = 0; i < 11; i++)
		{
			this->LevelValue[i] = 0;
			this->LevelUpgradeValue[i] = 0;
		}
	}

	int JewelIndex;
	int PentagramJewel_Type;
	int PentagramJewel_Index;
	int ItemRank;
	int RankOptionNum;
	int RankOptionNumRate;
	int RON;

	int LevelValue[11];
	int LevelUpgradeValue[11];
};

class CPentagramMixSystem
{
public:
	CPentagramMixSystem(void);
	virtual ~CPentagramMixSystem(void);
	friend CPentagramSystem;

	void Initialize_MixNeedSource();
	void Initialize_JewelOption();

	bool LoadMixNeedSourceScript(char *pchFileName);	// dump 584927
	bool LoadJewelOptionScript(char *pchFileName);

	BYTE PentagramRefineInventory(int aIndex, int iRefineType, BYTE btSourcePos, BYTE *lpGroup1, BYTE *lpGroup2, BYTE *lpGroup3, BYTE btElement);	// dump 1405AFA00
	BYTE PentagramJewel_UpgradeInInventory(int aIndex, int iUpgradeType, int iTargetLevel, int iRankSlot, BYTE btSpecialMode, BYTE btLuckyCharmPos,
		BYTE btChaosCharmPos, BYTE btJewelPos, BYTE *lpGroup1, BYTE *lpGroup2, BYTE *lpGroup3, BYTE *lpGroup4);	// dump 1405B1520

	BYTE EarringItem_UpgradeInInventory(int aIndex, BYTE btEarringPos, BYTE *lpMaterials);	// dump 1405B9520

	bool LoadElementalUpgradeScript(char *pchFileName);	// dump 1405AEDD0
	BYTE MasteryPentagramRefine(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);	// 61:08, dump 1405B43F0
	BYTE MasteryErrtelRefine(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);	// 61:57, dump 1405B4A50
	BYTE MasteryErrtelLevelUpgrade(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);	// 61:54, dump MasteryErrtelLevelUpgrade_Inventory
	BYTE MasteryPentagramOptionAdd(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);	// 61:02, dump MasteryPentagramOptionAdd_Inventory
	BYTE MasteryPentagramOptionLevelUpgrade(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);	// 61:01, dump MasteryPentagramOptionLevelUpgrade_Inventory
	BYTE MasteryPentagramOptionRemove(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);	// 61:27, dump MasteryPentagramOptionRemove_Inventory

	bool LoadWingAttributeScript(char *pchFileName);	// dump 1405AEAA0
	BYTE PentagramWingAddOption(int aIndex, PMSG_REQ_PENTAGRAM_WING_ADD_OPTION *lpMsg);	// dump 1405B7EE0
	BYTE PentagramWingOptionLevelUp(int aIndex, PMSG_REQ_PENTAGRAM_WING_OPTION_LEVELUP *lpMsg);	// dump 1405B8640
	int GetWingOptionValue(LPOBJ lpObj, int iOptionType);	// dump 1405C32F0

	PENTAGRAM_JEWEL_ITEM_OPTION * GetJewelOption(int iItemType, int iRank, int iOptionNum);
	BYTE GetRandomJewelOption(int iItemType, int iRank);	// dump 1405BA630
	BYTE GetDropJewelOption(int iItemType);	// dump 1405BA6F0: rank 1 option of a dropped errtel, 0 when nothing rolls
	bool MakeJewelOption(int iItemType, BYTE btMainAttribute, BYTE btLevel, LPBYTE lpSocketOption, BYTE & btBonusOption, int iRank);	// dump 1405C30B0

private:
	bool CheckMixState(LPOBJ lpObj, char *szFunc);
	CItem * GetPentagramWing(LPOBJ lpObj, BYTE btPos);
	bool CheckBusy(LPOBJ lpObj);
	CItem * GetInventoryItem(LPOBJ lpObj, BYTE btPos);
	int GetMasteryUpgradeRate(std::vector<MASTERY_UPGRADE_RATE> & vtRate, int iMastery, int iRank, int iLevel);
	MASTERY_UPGRADE_ITEM * GetMasteryUpgradeItem(std::vector<MASTERY_UPGRADE_ITEM> & vtItem, int iItemCode);
	bool CheckMasteryMaterials(LPOBJ lpObj, MASTERY_UPGRADE_ITEM * lpUpgrade, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);
	void DeleteMasteryMaterials(LPOBJ lpObj, MASTERY_UPGRADE_ITEM * lpUpgrade, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg);
	void CreateMasteryItem(LPOBJ lpObj, BYTE btMapNumber, int iItemCode, BYTE btSetOption, LPBYTE lpSocketOption, BYTE btMainAttribute, LPBYTE lpOptSlot);
	int CheckMaterialGroup(LPOBJ lpObj, BYTE *lpGroup, int iItemType, int iCount, int iSize = PENTAGRAM_MIX_GROUP_SIZE);
	void DeleteMaterialGroup(LPOBJ lpObj, BYTE *lpGroup, int iItemType, int iCount, int iSize = PENTAGRAM_MIX_GROUP_SIZE);
	bool PayMixMoney(LPOBJ lpObj, int iMoney);
	void DeleteInventoryItem(LPOBJ lpObj, int iPos);

	BYTE JewelLevelUpgrade(LPOBJ lpObj, int iTargetLevel, int iRankSlot, BYTE btSpecialMode, BYTE btLuckyCharmPos, BYTE btChaosCharmPos, BYTE btJewelPos, BYTE **lpGroup);
	BYTE JewelRankUpgrade(LPOBJ lpObj, BYTE btJewelPos, BYTE btSubJewelPos);

public:
	bool m_bAllowSameEnhancedOption;
	int m_iMaxErrtelRankUp;

	REFINE_OPTION m_RefineOptionData[18];
	REFINE_SUCCESS_OPTION m_RefineSuccessOptionData[18];
	JEWEL_LEVEL_UPGRADE_NEED_ITEM m_JewelLevelUpgradeNeedItemData[11];
	JEWEL_LEVEL_UPGRADE_NEED_ITEM m_MasterJewelLevelUpgradeNeedItemData[11];
	JEWEL_RANK_UPGRADE_NEED_ITEM m_JewelRankUpgradeNeedItemData[4];
	JEWEL_RANK_UPGRADE_DETERMINE_RATE m_JewelRankUpgradeDetermineRate[4];
	PENTAGRAM_SPECIAL_MODE m_SpecialMode;
	PENTAGRAM_LEVEL_MIX m_WingAddOption;
	PENTAGRAM_LEVEL_MIX m_WingOptionLevelUp[PENTAGRAM_MIX_LEVEL_COUNT];
	PENTAGRAM_LEVEL_MIX m_EarringLevelUp[PENTAGRAM_MIX_LEVEL_COUNT];
	PENTAGRAM_LEVEL_MIX m_EnhancedOptionLevelUp[PENTAGRAM_MIX_LEVEL_COUNT];
	PENTAGRAM_JEWEL_ITEM_OPTION m_JewelItemOptionData[250];

	int m_iMasteryPentagramUpgradeMoney;
	int m_iMasteryErrtelUpgradeMoney;
	std::vector<MASTERY_UPGRADE_RATE> m_vtMasteryPentagramRate;
	std::vector<MASTERY_UPGRADE_ITEM> m_vtMasteryPentagramItem;
	std::vector<MASTERY_UPGRADE_RATE> m_vtMasteryErrtelRate;
	std::vector<MASTERY_UPGRADE_ITEM> m_vtMasteryErrtelItem;

	int m_iWingErrtelAddRate[11];	// ErrtelAddSucessRate Level0..10, n/100
	int m_iWingMainOptionValue[PENTAGRAM_WING_OPTION_LEVELS];
	int m_iWingAddOptionApplyRate;	// n/10000
	PENTAGRAM_WING_ADD_OPTION m_WingAddOptionData[PENTAGRAM_WING_ADD_OPTION_COUNT];
};

extern CPentagramMixSystem g_PentagramMixSystem;

#endif

