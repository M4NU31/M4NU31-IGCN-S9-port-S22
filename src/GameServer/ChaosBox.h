//////////////////////////////////////////////////////////////////////
// ChaosBox.h
#ifndef CHAOSBOX_H
#define CHAOSBOX_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "protocol.h"
#include "zzzitem.h"
#include "EnchantItemMix.h"

#define CHAOS_BOX_SIZE 32
#define MIN_CHAOS_ITEM_LEVEL 4

#define CHAOS_BOX_RANGE(x) (((x)<0)?FALSE:((x)>CHAOS_BOX_SIZE-1)?FALSE:TRUE )

enum CHAOS_TYPE	// S22 chaos mix IDs (mix.bmd HeadCode): native switch of GameProtocol::CGChaosBoxItemMixButtonClick (dump 1405F1987)
{
	CHAOS_TYPE_DEVILSQUARE = 2,	// DevilsInvitationMix
	CHAOS_TYPE_DINORANT = 5,	// PegasiaChaosMix
	CHAOS_TYPE_FRUIT = 6,	// CircleChaosMix
	CHAOS_TYPE_BLOODCASTLE = 8,	// InvisibilityCloakMix
	CHAOS_TYPE_SETITEM = 12,
	CHAOS_TYPE_DARKHORSE = 13,
	CHAOS_TYPE_DARKSPIRIT = 14,
	CHAOS_TYPE_BLESS_POTION = 15,
	CHAOS_TYPE_SOUL_POTION = 16,
	CHAOS_TYPE_LIFE_STONE = 17,
	CHAOS_TYPE_CASTLE_SPECIAL_ITEM_MIX = 18,
	CHAOS_TYPE_HT_BOX = 20,
	CHAOS_TYPE_FENRIR_01 = 25,
	CHAOS_TYPE_FENRIR_02 = 26,
	CHAOS_TYPE_FENRIR_03 = 27,
	CHAOS_TYPE_FENRIR_04 = 28,
	CHAOS_TYPE_SHIELD_POTION_LV1 = 30,
	CHAOS_TYPE_SHIELD_POTION_LV2 = 31,
	CHAOS_TYPE_SHIELD_POTION_LV3 = 32,
	CHAOS_TYPE_JEWELOFHARMONY_PURITY = 33,
	CHAOS_TYPE_JEWELOFHARMONY_MIX_SMELTINGITEM = 34,
	CHAOS_TYPE_JEWELOFHARMONY_RESTORE_ITEM = 35,
	CHAOS_TYPE_380_OPTIONITEM = 36,
	CHAOS_TYPE_SCROLL_OF_BLOOD = 37,	// ScrollOfBloodMix (Illusion Temple)
	CHAOS_TYPE_LOTTERY_MIX = 40,
	CHAOS_TYPE_BLOSSOM_MIX = 41,
	CHAOS_TYPE_SECROMICON = 46,
	CHAOS_TYPE_PREMIUM_BOX = 47,
	CHAOS_TYPE_SUMMONS_MIX = 48,
	CHAOS_TYPE_LUCKY_ITEM_EXCHANGE = 51,
	CHAOS_TYPE_LUCKY_ITEM_SMELTING = 52,
	CHAOS_TYPE_ARCABATTLE_BOOTYMIX = 54,
	CHAOS_TYPE_ARCABATTLE_SIGNOFLORD = 55,
	CHAOS_TYPE_SOCKETWEAPON = 57,	// ItemRefineMix
	CHAOS_TYPE_MAPLE_LEAF = 60,
	CHAOS_TYPE_DSF_REWARD = 76,
	CHAOS_TYPE_MASTERY_SET_INGREDIENT = 77,	// MasterySetItemMix_Ingredient
	CHAOS_TYPE_MASTERY_ITEM = 78,	// Mix_MasteryItem: the IDs of MasteryItemMix.xml become 78
	CHAOS_TYPE_ARCHANGEL_HAMMER = 134,
	CHAOS_TYPE_ARCHANGEL_WEAPON = 135,
	CHAOS_TYPE_SPELL_STONE = 502,
	CHAOS_TYPE_EARRING = 508,
	CHAOS_TYPE_ARTIFACT = 607,
	CHAOS_TYPE_GOLD_GLORY_BOX = 4006,
	CHAOS_TYPE_SILVER_GLORY_BOX = 4007,
};

struct PMSG_CHAOSMIXRESULT
{
	PBMSG_HEAD h;	// C1:86
	BYTE Result;	// 3
	BYTE ItemInfo[MAX_ITEM_INFO];	// 4
	BYTE Pos; // Season X addon, for Massive Combination
};

#define CB_ERROR					0
#define CB_SUCCESS					1
#define CB_NOT_ENOUGH_ZEN			2
#define CB_TOO_MANY_ITEMS			3
#define CB_LOW_LEVEL_USER			4
#define CB_LACKING_MIX_ITEMS		6
#define CB_INCORRECT_MIX_ITEMS		7
#define CB_INVALID_ITEM_LEVEL		8
#define CB_USER_CLASS_LOW_LEVEL		9
#define CB_NO_BC_CORRECT_ITEMS		10
#define CB_BC_NOT_ENOUGH_ZEN		11
#define CB_MULTIMIX_RESULT			16
#define CB_ARCA_MARK_REG_SUCCESS	0xC1
#define CB_ARCA_MARK_REG_ERROR		0xC2
#define CB_EL_UPGRADEFAIL			0xE1
#define CB_EL_REFINEFAIL			0xE2
#define CB_EL_FAIL_CHAOSASSEMBLY	0xE3
#define CB_NOT_ENOUGH_EMPTY_SPACE	0xF1
#define CB_EL_COMBINATIONFAIL		0xF7
#define CB_EL_SCRIPTERROR			0xF8
#define CB_EL_NOT_ENOUGH_ZEN		0xF9
#define CB_EL_LACKING_MIX_ITEMS		0xFA
#define CB_EL_INCORRECT_MIX_ITEMS	0xFB
#define CB_EL_SCRIPTERROR_2			0xFC
#define CB_EL_PERSONALSTORE			0xFD
#define CB_EL_ALREADY_OPEN			0xFE

#define MAX_MASTERY_BOX_MIX_MATERIAL	8

struct MASTERY_BOX_MIX_DATA	// MasteryItemMix.xml CombinationResult, 100 bytes in the dump (CMixSystem +112096, up to 3500)
{
	int iID;	// mix.bmd HeadCode
	int iRandomID;
	int iItemCode;
	int iLevel;
	int iOptKeepType;	// MASTERY_MIX_KEEP (EnchantItemMix.h)
	int iUpgradeOptMaxCnt;	// earring results only
	int iSuccessRate;
	int iMaterialID[MAX_MASTERY_BOX_MIX_MATERIAL];
	int iMaterialCnt[MAX_MASTERY_BOX_MIX_MATERIAL];
	int iMoney;
};

struct MASTERY_BOX_MIX_STATE	// what the materials of the box give to the result (dump 140360A70 locals)
{
	bool bAncient;	// an ancient material
	bool bExcellent;	// an excellent material
	bool bEarring;	// an earring material
	bool bAncientHeroSoul;	// Ancient Hero's Soul (13,407)
	bool bKeepLuck;	// OptKeepType 2 found the main material
	BYTE btExcOption;
	BYTE btLuck;
	BYTE btSetOption;
	BYTE btSocket[5];
	CItem * lpMainItem;	// OptKeepType 128
};

#define MAX_MASS_MIX_COUNT	32	// C1 88 / C1 71: 2..32 mixes

#pragma pack (1)
struct CHERRYBLOSSOM_MIX	// CherryBlossomMix.xml Mix, the value of the map by ID (dump CMixSystem +80)
{
	int iItemCode;	// ItemCat * 512 + ItemIndex
	int iItemCount;	// the durability total of the box
	int iEventBagID;	// -1 no reward
};

struct MASS_MIX_RESULT_ITEM// one item a mass mix creates, 16 bytes (dump 140360570 reads it)
{
	int iType;	// 0
	BYTE btLevel;	// 4
	BYTE btDur;	// 5
	BYTE btUnk6;	// 6 - not sent
	BYTE btOption1;	// 7
	BYTE btOption2;	// 8
	BYTE btOption3;	// 9
	BYTE btSocketOption[5];	// A - 0xFF
	BYTE btMainAttribute;	// F
};

struct MASS_MIX_RESULT	// the items of a mass mix (a local of every LQ mix of the dump, the count at +0 and the items at +4)
{
	MASS_MIX_RESULT();
	MASS_MIX_RESULT_ITEM * Add(int iType, BYTE btLevel, BYTE btDur);

	BYTE btCount;	// 0
	BYTE btPad[3];
	MASS_MIX_RESULT_ITEM Item[MAX_MASS_MIX_COUNT];	// 4
};
#pragma pack ()

class CMixSystem
{
public:
	CMixSystem();
	virtual ~CMixSystem();

	BOOL ChaosBoxInit(LPOBJ lpObj);
	bool RollMixSuccess(LPOBJ lpObj, int & iSuccessRate);	// dump 140361B90
	void LogChaosItem(LPOBJ lpObj, LPSTR sLogType);
	BOOL PegasiaChaosMix(LPOBJ lpObj);
	BOOL CircleChaosMix(LPOBJ lpObj);
	void IllusionTempleItemChaosMix(LPOBJ lpObj);	// dump ScrollOfBloodMix 1403571B0
	void DevilSquareItemChaosMix(LPOBJ lpObj);
	void BloodCastleItemChaosMix(LPOBJ lpObj);
	void SetItemChaosMix(LPOBJ lpObj);
	void DarkHorseChaosMix(LPOBJ lpObj);
	void DarkSpiritChaosMix(LPOBJ lpObj);
	void BlessPotionChaosMix(LPOBJ lpObj);
	void SoulPotionChaosMix(LPOBJ lpObj);
	void LifeStoneChaosMix(LPOBJ lpObj);
	void CastleSpecialItemMix(LPOBJ lpObj);
	void HiddenTreasureBoxItemMix(LPOBJ lpObj);
	void Fenrir_01Level_Mix(LPOBJ lpObj);
	void Fenrir_02Level_Mix(LPOBJ lpObj);
	void Fenrir_03Level_Mix(LPOBJ lpObj);
	void Fenrir_04Upgrade_Mix(LPOBJ lpObj);
	void ShieldPotionLv1_Mix(LPOBJ lpObj);
	void ShieldPotionLv2_Mix(LPOBJ lpObj);
	void ShieldPotionLv3_Mix(LPOBJ lpObj);
	void LotteryItemMix(LPOBJ lpObj);
	void SecromiconMix(LPOBJ lpObj);
	void PremiumBoxMix(LPOBJ lpObj);
	void CherryBlossomMix(LPOBJ lpObj);
	void MapleLeafMix(LPOBJ lpObj);	// dump 14035BA40
	void ItemRefineMix(LPOBJ lpObj);
	void SummonsMix(LPOBJ lpObj);
	void DSFRewardMix(LPOBJ lpObj);
	void EarringItemMix(LPOBJ lpObj);	// dump 14035CB70
	void EarringItemMix_Multi(LPOBJ lpObj, int iMixCount);	// dump 14035F840
	void SpellStoneMix(LPOBJ lpObj);	// dump 14035C7A0
	void SpellStoneMix_Multi(LPOBJ lpObj, int iMixCount);	// dump 14035F380
	void GloryBoxMix(LPOBJ lpObj, int iMixCount, bool bGold);	// dump 14035D400 / 14035D580 / 140360010 / 1403602C0
	void ArtifactItemMix(LPOBJ lpObj, int iMixCount);	// dump 14035CFB0 / 14035FC00
	void MasterySetIngredientMix(LPOBJ lpObj);	// dump 140360730
	void LoadMasteryItemMix(LPSTR szFile);	// dump 140354FB0
	void LoadCherryBlossomMix(LPSTR szFile);	// dump 140354C50
	MASTERY_BOX_MIX_DATA * FindMasteryItemMix(int iMixID);	// dump 140360A10
	bool IsMasteryItemMixMaterial(int iItemType);	// dump 140360A40
	void MasteryItemMix(LPOBJ lpObj, int iMixID);	// dump 140360A70

	void CheckEmptySpace_MultiMix(PMSG_REQ_CHAOS_MULTIMIX_CHECK * aRecv, int aIndex);	// dump 1405F24C0
	void MassMixItemCreate(LPOBJ lpObj, MASS_MIX_RESULT & Result);	// dump 140360570
	void MassMixResultSend(LPOBJ lpObj, BYTE btMixCount, const BYTE * lpSuccess);	// dump 1403606B0

	void BlessPotionChaosMix_Multi(LPOBJ lpObj, int iMixCount);
	void SoulPotionChaosMix_Multi(LPOBJ lpObj, int iMixCount);
	void CircleChaosMix_Multi(LPOBJ lpObj, int iMixCount);
	void PegasiaChaosMix_Multi(LPOBJ lpObj, int iMixCount);
	void BloodCastleItemChaosMix_Multi(LPOBJ lpObj, int iMixCount);
	void DevilSquareItemChaosMix_Multi(LPOBJ lpObj, int iMixCount);
	void ShieldPotion_Mix_Multi(LPOBJ lpObj, int iMixCount, int iMixType);	// dump 14035E480
	void PremiumBoxMix_Multi(LPOBJ lpObj, int iMixCount);

private:
	bool CheckMasteryItemMix(LPOBJ lpObj, MASTERY_BOX_MIX_DATA * lpMix, MASTERY_BOX_MIX_STATE & State);

	std::map<int, CHERRYBLOSSOM_MIX> m_mapCherryBlossomMix;	// CherryBlossomMix.xml by ID (dump CMixSystem +80)

	// MasteryItemMix.xml
	std::map<int, MASTERY_MIX_MATERIAL> m_mapMasteryMaterial;// dump CMixSystem +96, 32 bytes each
	std::vector<MASTERY_BOX_MIX_DATA> m_vtMasteryMix;
	std::map<int, std::vector<MASTERY_MIX_RANDOM_ITEM> > m_mapMasteryRandom;	// +462104
	int			m_iAncientHeroSoulLuckRate;	// +462096
	int			m_iNoAncientHeroSoulLuckRate;	// +462100
};

extern CMixSystem g_MixSystem;
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

