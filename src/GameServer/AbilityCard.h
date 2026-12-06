//////////////////////////////////////////////////////////////////////
// AbilityCard.h
// S22 Ability Cards (dump CSkillTree5th card part, 1402846D0..14028FF80, Data\Items\AbilityTree5th): a 530 slot card inventory
// per character (0..49 board, 50..529 storage) saved by the DataServer (head EB), card moves, level up, reduction, conversion
// and pick up from the ground. The 5th skill tree: the card options on the character (CalcCharacter 140287460 / 140288120),
// the skill cards (5th skills, dump 140289800) and the extra ability (Nuke / Bolt / Wide Area, 14028F6E0).
//
// Card item fields: m_Level = card level (0..5), m_SocketOption[0] = option index, [1] = add option index,
// [3..4] (WORD) = extra card count (0 = a single card, max 1000), m_ExtOption[1..2] (WORD) = card inventory position
#ifndef ABILITYCARD_H
#define ABILITYCARD_H

#include "prodef.h"
#include "zzzitem.h"
#include <vector>

#define ABILITY_CARD_INVENTORY_SIZE	530
#define ABILITY_CARD_BOARD_SIZE		50	// 0..2 skill, 3 material, 5..34 option, 35..40 elite
#define ABILITY_CARD_MAX_COUNT		1000
#define ABILITY_CARD_MAX_LEVEL		5
#define ABILITY_CARD_MAX_BOOK		400
#define ABILITY_CARD_MAX_OPTION		300	// AbilityCardOption.xml entries (dump 140284940 / 140285347)
#define ABILITY_CARD_MAX_CLASS		16
#define ABILITY_CARD_MAX_SKILL		60	// AbilityCardSkill.xml skills (dump 140284E60)
#define ABILITY_CARD_MAX_ADD_OPTION	3	// AbilityCardAddOption.xml options (dump 1402853C0)
#define ABILITY_CARD_MAX_LEVELUP	15	// AbilityCardLevelUp.xml upgrades (dump 1402855A0)
#define ABILITY_CARD_MAX_REDUCTION	3	// AbilityCardReduction.xml cards (dump 140285880)

#define ABILITY_CARD_CRYSTAL		ITEMGET(20,239)	// level up material, reduction reward
#define ABILITY_CARD_PIECE			ITEMGET(20,238)	// mix / conversion material
#define ABILITY_CARD_PIECE_OLD		ITEMGET(20,164)	// mix / conversion material, ability enhancement stone mix

#define ITEMCREATE_ABILITY_CARD		201	// dump ItemSerialCreateRecv 0xC9: card to the card storage (conversion)
#define ITEMCREATE_ABILITY_CARD_MIX	202	// dump ItemSerialCreateRecv 0xCA: card from EnchantItemMix 3001..3009

enum ABILITY_CARD_TYPE	// dump 140289760 by ItemKindA
{
	ABILITY_CARD_SKILL = 0,	// 36
	ABILITY_CARD_OPTION = 1,	// 37..39
	ABILITY_CARD_ELITE = 2,	// 40..42
	ABILITY_CARD_MATERIAL = 3,	// 43
	ABILITY_CARD_TYPE_MAX = 3,	// AbilityCardLevelUp.xml / AbilityCardReduction.xml Type 1..3
};

enum ABILITY_CARD_OPTION_INDEX	// AbilityCardOption.xml OptionList, a float each in USER_DATA +84928 (dump 1402877B0)
{
	ABILITY_CARD_OPT_DEFENSE = 0,
	ABILITY_CARD_OPT_SHIELD_DEFENSE = 1,
	ABILITY_CARD_OPT_5TH_WING_DEFENSE = 2,
	ABILITY_CARD_OPT_EXTRA_DEFENSE = 3,
	ABILITY_CARD_OPT_ELEMENTAL_DEFENSE = 4,
	ABILITY_CARD_OPT_FIRE_DEFENSE = 5,
	ABILITY_CARD_OPT_WATER_DEFENSE = 6,
	ABILITY_CARD_OPT_EARTH_DEFENSE = 7,
	ABILITY_CARD_OPT_WIND_DEFENSE = 8,
	ABILITY_CARD_OPT_DARK_DEFENSE = 9,
	ABILITY_CARD_OPT_PENTAGRAM_DEFENSE = 10,
	ABILITY_CARD_OPT_ATTACK_RATE = 11,
	ABILITY_CARD_OPT_DEFENSE_RATE = 12,
	ABILITY_CARD_OPT_ELEMENTAL_ATTACK_RATE = 13,
	ABILITY_CARD_OPT_ELEMENTAL_DEFENSE_RATE = 14,
	ABILITY_CARD_OPT_STRENGTH = 15,
	ABILITY_CARD_OPT_AGILITY = 16,
	ABILITY_CARD_OPT_VITALITY = 17,
	ABILITY_CARD_OPT_ENERGY = 18,
	ABILITY_CARD_OPT_MIN_ATTACK = 19,
	ABILITY_CARD_OPT_MIN_MAGIC = 20,
	ABILITY_CARD_OPT_MIN_CURSE = 21,
	ABILITY_CARD_OPT_MAX_ATTACK = 22,
	ABILITY_CARD_OPT_MAX_MAGIC = 23,
	ABILITY_CARD_OPT_MAX_CURSE = 24,
	ABILITY_CARD_OPT_MASTERY_ATTACK = 25,
	ABILITY_CARD_OPT_MASTERY_MAGIC = 26,
	ABILITY_CARD_OPT_MASTERY_CURSE = 27,
	ABILITY_CARD_OPT_ATTACK_PER_20LV = 28,
	ABILITY_CARD_OPT_NUKE_POWER = 29,
	ABILITY_CARD_OPT_BOLT_POWER = 30,
	ABILITY_CARD_OPT_WIDE_AREA_POWER = 31,
	ABILITY_CARD_OPT_EXTRA_ATTACK = 32,
	ABILITY_CARD_OPT_CRITICAL_DAMAGE = 33,
	ABILITY_CARD_OPT_EXCELLENT_DAMAGE = 34,
	ABILITY_CARD_OPT_DOUBLE_DAMAGE = 35,
	ABILITY_CARD_OPT_5TH_WING_ATTACK = 36,
	ABILITY_CARD_OPT_BLEEDING_DAMAGE = 37,
	ABILITY_CARD_OPT_EXCESSIVE_BLEEDING_DAMAGE = 38,
	ABILITY_CARD_OPT_DEADLY_POISON_DAMAGE = 39,
	ABILITY_CARD_OPT_POISON_DAMAGE = 40,
	ABILITY_CARD_OPT_SKILL_ATTACK = 41,
	ABILITY_CARD_OPT_FIRE_ATTACK = 42,
	ABILITY_CARD_OPT_WATER_ATTACK = 43,
	ABILITY_CARD_OPT_EARTH_ATTACK = 44,
	ABILITY_CARD_OPT_WIND_ATTACK = 45,
	ABILITY_CARD_OPT_DARK_ATTACK = 46,
	ABILITY_CARD_OPT_PENTAGRAM_ATTACK = 47,
	ABILITY_CARD_OPT_ELEMENTAL_ATTACK = 48,
	ABILITY_CARD_OPT_EXTRA_CRITICAL_RATE = 49,
	ABILITY_CARD_OPT_CRITICAL_RATE = 50,
	ABILITY_CARD_OPT_SLOT1_SKILL_ATTACK = 51,
	ABILITY_CARD_OPT_FULL_LIFE_RECOVERY_RATE = 52,
	ABILITY_CARD_OPT_DOUBLE_DAMAGE_RATE = 53,
	ABILITY_CARD_OPT_EXTRA_EXCELLENT_RATE = 54,
	ABILITY_CARD_OPT_EXCELLENT_RATE = 55,
	ABILITY_CARD_OPT_SLOT2_SKILL_ATTACK = 56,
	ABILITY_CARD_OPT_FULL_MANA_RECOVERY_RATE = 57,
	ABILITY_CARD_OPT_IGNORE_DEFENSE_RATE = 58,
	ABILITY_CARD_OPT_EXTRA_DOUBLE_DAMAGE_RATE = 59,
	ABILITY_CARD_OPT_TRIPLE_DAMAGE_RATE = 60,
	ABILITY_CARD_OPT_SLOT3_SKILL_ATTACK = 61,
	ABILITY_CARD_OPT_AG_RECOVERY = 62,
	ABILITY_CARD_OPT_ADDITIONAL_DAMAGE_RATE = 63,
	ABILITY_CARD_OPT_SHOCK_DEFENSE_RATE = 64,
	ABILITY_CARD_OPT_HP = 65,
	ABILITY_CARD_OPT_MP = 66,
	ABILITY_CARD_OPT_AG = 67,
	ABILITY_CARD_OPT_NUKE_CRITICAL_RATE = 68,
	ABILITY_CARD_OPT_BOLT_CRITICAL_RATE = 69,
	ABILITY_CARD_OPT_WIDE_AREA_CRITICAL_RATE = 70,
	ABILITY_CARD_OPT_NUKE_EXCELLENT_RATE = 71,
	ABILITY_CARD_OPT_BOLT_EXCELLENT_RATE = 72,
	ABILITY_CARD_OPT_WIDE_AREA_EXCELLENT_RATE = 73,
	ABILITY_CARD_OPT_NUKE_DOUBLE_RATE = 74,
	ABILITY_CARD_OPT_BOLT_DOUBLE_RATE = 75,
	ABILITY_CARD_OPT_WIDE_AREA_DOUBLE_RATE = 76,
	ABILITY_CARD_OPT_NUKE_TRIPLE_RATE = 77,
	ABILITY_CARD_OPT_BOLT_TRIPLE_RATE = 78,
	ABILITY_CARD_OPT_WIDE_AREA_TRIPLE_RATE = 79,
	ABILITY_CARD_OPT_NUKE_ATTACK = 80,
	ABILITY_CARD_OPT_BOLT_ATTACK = 81,
	ABILITY_CARD_OPT_AREA_ATTACK = 82,
	ABILITY_CARD_OPT_5TH_WING_MAGIC = 83,
	ABILITY_CARD_OPT_5TH_WING_CURSE = 84,
	ABILITY_CARD_OPT_MAGIC_PER_20LV = 85,
	ABILITY_CARD_OPT_CURSE_PER_20LV = 86,
	ABILITY_CARD_OPTION_COUNT = 87,
};

struct ABILITY_CARD_BOOK	// AbilityCardBook.xml, 24 bytes in the dump (CSkillTree5th +8)
{
	int iItemCode;
	BYTE btOption;	// OptionIndex, 0xFF = skill card
	BYTE btAddOption;	// AddOptionIndex, 0xFF = option / elite card
	bool bClass[ABILITY_CARD_MAX_CLASS];
	int iOptionID;
};

struct ABILITY_CARD_SKILL_INFO	// AbilityCardSkill.xml, 14 bytes in the dump (CSkillTree5th +9608)
{
	int iID;
	int iType;	// 0 <-> 1 conversion
	int iClass;
	int iItemCode;
	int iSkillIndex;
	int iReqSkill;
	int iStaticOptionIndex;
	int iStaticOptionValue;
	int iFormulaID;
};

struct ABILITY_CARD_OPTION_INFO	// AbilityCardOption.xml CardOption, 8 bytes in the dump (byte_1410C4E30)
{
	int iID;	// -1 = static option of the card
	int iItemCode;
	int iIndex;	// ABILITY_CARD_OPTION_INDEX
	int iFormulaID;	// FormulaData AbilityTree
};

struct ABILITY_CARD_ADD_OPTION	// AbilityCardAddOption.xml CardAddOption, 8 bytes in the dump
{
	int iIndex;
	int iFormulaID;
	int iRate;	// n / 1000000
};

struct ABILITY_CARD_LEVELUP	// AbilityCardLevelUp.xml, 20 bytes in the dump (byte_1410C57A8)
{
	int iReqCardCount;
	int iReqMoney;
	int iReqItemCode;
	int iReqItemCount;
};

struct ABILITY_CARD_REDUCTION	// AbilityCardReduction.xml, 16 bytes in the dump (dword_1410C58D4)
{
	bool bLoaded;
	int iRewardItemCode;
	int iRate;	// n / 1000000
	int iRewardItemCount;
	int iReqMoney;
};

// ChaosBox.ini [AbilityCard]
struct ABILITY_CARD_MIX_CONFIG
{
	int iCrystalCount;
	int iBlessCount;
	int iReqMoney;
};

#pragma pack (1)
struct SDHP_REQ_ABILITY_CARD_LOAD	// C1 EB:00, 18 bytes (dump 140285AC0)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad;
	WORD wIndex;	// 16
};

struct SDHP_ABILITY_CARD_ITEM	// 24 bytes (IGC_AbilityCardInfo)
{
	WORD wItemCode;	// 0
	BYTE btPad[6];
	INT64 i64Serial;	// 8
	BYTE btLevel;	// 16
	BYTE btOption;	// 17
	BYTE btAddOption;	// 18
	BYTE btPad2;
	WORD wCount;	// 20
	WORD wPos;	// 22
};

struct SDHP_ANS_ABILITY_CARD_LOAD	// C2 EB:00 (DataServer DSprotocol2.h), dump DGAnsLoadAbilityCardInventory 140285B50
{
	PWMSG_HEAD2 h;	// C2:EB:00 DataServer -> GameServer
	char szName[MAX_ACCOUNT_LEN + 1];	// 5: character identity echoed from the request
	WORD wIndex;	// 16: current GameServer object index
	WORD wCount;	// 18: transmitted size is 20 + 24 * wCount
	SDHP_ABILITY_CARD_ITEM Item[1];	// 20: first variable row
};

struct SDHP_REQ_ABILITY_CARD_SAVE	// C1 EB:01, 40 bytes (dump 140286050)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btMode;	// 15 - 0 delete by serial, 1 insert / update
	WORD wItemCode;	// 16
	BYTE btPad[6];
	INT64 i64Serial;	// 24
	BYTE btLevel;	// 32
	BYTE btOption;	// 33
	BYTE btAddOption;	// 34
	BYTE btPad2;
	WORD wCount;	// 36
	WORD wPos;	// 38
};

struct PMSG_ABILITY_CARD_LIST_COUNT	// C4 71:15 (dump GCAbilityCardInventoryItemListSend 1403D0440), 15 byte items follow
{
	PWMSG_HEAD2 h;
	BYTE btPad;
	WORD wCount;	// 6
};

struct PMSG_ABILITY_CARD_ITEM_ONE	// C1 71:18, 28 bytes (dump GCAbilityCardInventoryItemOneSend 140622040)
{
	PBMSG_HEAD2 h;
	BYTE btPad[2];
	WORD wPos;	// 6
	BYTE btPad2;
	BYTE ItemInfo[MAX_ITEM_INFO];	// 9
	BYTE btPad3[4];
};

struct PMSG_ABILITY_CARD_ITEM_DELETE	// C1 71:21, 6 bytes (dump GCAbilityCardInventoryItemDeleteSend 140622190)
{
	PBMSG_HEAD2 h;
	WORD wPos;	// 4
};

struct PMSG_ABILITY_CARD_MONEY	// C1 71:A2, 12 bytes (level up / reduction)
{
	PBMSG_HEAD2 h;
	int iResult;	// 4
	int iMoney;	// 8
};

struct PMSG_ABILITY_CARD_CONVERSION	// C1 71:06, 5 bytes (dump GCAnsAbilityCardConversion)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
};

struct PMSG_ABILITY_CARD_MIX_RESULT	// C1 71:02, 10 bytes (dump GCAnsAbilityCardMixResult)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	WORD wItemCode;	// 5
	BYTE btOption;	// 7
	BYTE btAddOption;	// 8
	BYTE btCount;	// 9
};

struct PMSG_ABILITY_CARD_GET_RESULT	// C3 71:11, 26 bytes (dump CGAbilityCardItemGetRequest 1406217F0)
{
	PBMSG_HEAD2 h;
	BYTE btPad;
	BYTE btResult;	// 5 - position (low byte), 0xFF fail, 0xFD added to a card of the storage
	BYTE btPad2;
	BYTE ItemInfo[MAX_ITEM_INFO];	// 7
	BYTE btPad3[4];
};

struct PMSG_REQ_ABILITY_CARD_CONVERSION	// C1 83:01 (dump CGReqAbilityCardConversion 140286BE0)
{
	PBMSG_HEAD2 h;
	WORD wPos;	// 4
	BYTE btSkillID;	// 6 - AbilityCardSkill.xml Skill ID
};

struct PMSG_REQ_ABILITY_CARD_LEVELUP	// C1 83:03 (dump CGReqAbilityCardLevelUp 1402861E0)
{
	PBMSG_HEAD2 h;
	BYTE btLevel;	// 4 - target level
	WORD wPos;	// 5
};

struct PMSG_REQ_ABILITY_CARD_GET	// C1 83:07 (dump CGAbilityCardItemGetRequest 1406217F0)
{
	PBMSG_HEAD2 h;
	BYTE NumberH;	// 4
	BYTE NumberL;	// 5
};

struct PMSG_REQ_ABILITY_CARD_REDUCTION	// C1 83:13 (dump CGReqAbilityCardReduction 140286710)
{
	PBMSG_HEAD2 h;
	WORD wPos;	// 4
	WORD wCount;	// 6
};
#pragma pack ()

class CItem;

class CAbilityCard
{
public:
	CAbilityCard();
	virtual ~CAbilityCard();

	void CalcOption(struct OBJECTSTRUCT * lpObj);	// dump 140287460
	void CalcCharacter(struct OBJECTSTRUCT * lpObj);	// dump 140288120
	float GetOptionValue(struct OBJECTSTRUCT * lpObj, int iIndex);
	bool IsTreeSkill(int iSkill);	// dump 1402897E0, UseType 13 / 14
	int GetCardReqSkill(struct OBJECTSTRUCT * lpObj, int iSkill);	// dump 14028F640
	float GetSkillEnhanceValue(struct OBJECTSTRUCT * lpObj, int iSkill, int iEnhance);	// dump 14028F5A0
	int GetCardStaticOption(struct OBJECTSTRUCT * lpObj, int iSkill, int iIndex);	// dump 14028F4E0
	int GetSkillCardDamage(struct OBJECTSTRUCT * lpObj, int iSkill);	// dump 14028F2D0
	bool RunningSkill(int aIndex, int aTargetIndex, class CMagicInf * lpMagic, BOOL bCombo, BYTE x, BYTE y, BYTE TargetPos, BYTE dir);	// dump 140289800
	void BeattackLightningStorm(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y);	// 2068, dump 14028D900
	void SkillShapeHits(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, int aCenterIndex, int iRange, int iShape, int iDir, int iHits, int iMax, bool bList, BYTE MSBFlag);
	void SkillSwordBlow(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 2040
	void SkillDestruction(int aIndex, class CMagicInf * lpMagic, BYTE x, BYTE y, int aTargetIndex, BOOL bCombo);	// 2043
	void SkillBloodStorm(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2049, 2051
	void SkillProjectileSend(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE x, BYTE y);	// 2049, 2068
	void SkillDeathScythe(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 2060
	void SkillSpiritHook(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BYTE btAngle);	// 2063
	void FusionMonkBarrageJustOneTarget(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2061, dump 14028C490
	void FusionSkillBarrageJustOneTarget(int aIndex, class CMagicInf * lpMagic, int aTargetIndex, BOOL bCombo);	// 2065, dump 14028CBD0
	void SkillPierceAttack(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2071
	void SkillBurstingFlare(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2073
	void SkillUltimateStorm(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2076
	void SkillSpearStorm(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2080
	void SkillWildBreath(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2089
	void SkillRunePhrase(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2103
	void SkillSacredImpact(int aIndex, class CMagicInf * lpMagic, int aTargetIndex);	// 2109
	void ApplyExtraAbility(struct OBJECTSTRUCT * lpObj, int aTargetIndex, class CMagicInf * lpMagic);	// dump 14028F6E0

	void Load(LPSTR szPath);
	void LoadConfig();

	bool IsCardItem(int iItemCode);
	WORD GetEmptySlot(struct OBJECTSTRUCT * lpObj);	// dump 1406A6430: first free storage slot, 0xFFFF when full
	int GetCardType(int iItemCode);
	WORD GetCount(CItem * lpItem);
	void SetCount(CItem * lpItem, WORD wCount);
	void SetPosition(CItem * lpItem, WORD wPos);

	// DataServer (head EB)
	void GDReqLoadInventory(struct OBJECTSTRUCT * lpObj);
	void DGAnsLoadInventory(LPBYTE lpRecv);
	void GDReqSaveItem(struct OBJECTSTRUCT * lpObj, int iPos);
	void GDReqDeleteItem(struct OBJECTSTRUCT * lpObj, INT64 i64Serial);
	void ItemCreateRecv(int aIndex, int iMapNumber, CItem & Item);

	// client
	void GCInventoryListSend(int aIndex);
	void GCInventoryItemOneSend(int aIndex, int iPos);
	void GCInventoryItemDeleteSend(int aIndex, int iPos);
	void GCMoneySend(int aIndex, int iMoney);
	void GCMixResultSend(int aIndex, BYTE btResult, int iItemCode, BYTE btOption, BYTE btAddOption, BYTE btCount);
	BYTE MoveItem(struct OBJECTSTRUCT * lpObj, int iSource, int iTarget, LPBYTE lpItemInfo);
	void CGReqConversion(PMSG_REQ_ABILITY_CARD_CONVERSION * lpMsg, int aIndex);
	void CGReqLevelUp(PMSG_REQ_ABILITY_CARD_LEVELUP * lpMsg, int aIndex);
	void CGItemGetRequest(PMSG_REQ_ABILITY_CARD_GET * lpMsg, int aIndex);
	void CGReqReduction(PMSG_REQ_ABILITY_CARD_REDUCTION * lpMsg, int aIndex);

	// EnchantItemMix 3001..3010 (dump 1404AB760 / 1404ABCF0 / 1404AC230 / 1404AC6D0)
	int RollCardByKindB(int iClass, int iKindB, LPBYTE lpSocketOption);
	int RollCardByKindA(int iClass, int iKindA, LPBYTE lpSocketOption);
	int RollSkillCard(int iClass, LPBYTE lpSocketOption);
	ABILITY_CARD_MIX_CONFIG * GetMixConfig(int iMixID);
	void CreateCard(int aIndex, int iMapNumber, int iItemCode, BYTE btOption, BYTE btAddOption, WORD wCount);
	ABILITY_CARD_MIX_CONFIG m_MaterialMix;	// 3010

	bool IsEquippedCardSkill(OBJECTSTRUCT * lpObj, int iSkill);	// dump 140289680
	bool IsBookCard(LPBYTE lpSocketOption, int iKindB, int iItemCode);	// dump 140289120
	void RollCardOption(int iItemCode, int iClass, LPBYTE lpSocketOption);
private:
	bool CanEnterRequest(struct OBJECTSTRUCT * lpObj, const char * szFunc);
	bool CanPlaceCard(struct OBJECTSTRUCT * lpObj, int iItemCode, int iPos);
	bool IsRowFull(struct OBJECTSTRUCT * lpObj, int iStart);
	bool IsCardForClass(int iItemCode, int iClass, BYTE btOption, BYTE btAddOption);
	int RollAddOption();
	int RollFromList(std::vector<ABILITY_CARD_BOOK *> & vtList, LPBYTE lpSocketOption);
	int InsertItem(struct OBJECTSTRUCT * lpObj, CItem & Item);
	int InsertItemAt(struct OBJECTSTRUCT * lpObj, CItem & Item, int iPos);
	int StackItem(struct OBJECTSTRUCT * lpObj, CItem & Item);
	void DeleteItem(struct OBJECTSTRUCT * lpObj, int iPos);
	ABILITY_CARD_SKILL_INFO * GetSkillByItem(int iItemCode, int iClass);
	ABILITY_CARD_SKILL_INFO * GetSkillByID(int iID);
	ABILITY_CARD_OPTION_INFO * GetOption(int iItemCode, int iIndex);
	ABILITY_CARD_ADD_OPTION * GetAddOption(int iIndex);
	void AddOptionValue(struct OBJECTSTRUCT * lpObj, int iIndex, int iFormulaID, int iLevel);
	void AddCardOptions(struct OBJECTSTRUCT * lpObj, CItem * lpItem);

	std::vector<ABILITY_CARD_BOOK> m_vtBook;
	std::vector<ABILITY_CARD_SKILL_INFO> m_vtSkill;
	std::vector<ABILITY_CARD_ADD_OPTION> m_vtAddOption;
	std::vector<ABILITY_CARD_OPTION_INFO> m_vtOption;
	ABILITY_CARD_LEVELUP m_LevelUp[ABILITY_CARD_TYPE_MAX][ABILITY_CARD_MAX_LEVEL];
	ABILITY_CARD_REDUCTION m_Reduction[ABILITY_CARD_TYPE_MAX];
	// ChaosBox.ini [AbilityCard]
	ABILITY_CARD_MIX_CONFIG m_OptionMix[5];	// 3001..3005, option card level 1..5
	ABILITY_CARD_MIX_CONFIG m_EliteMix[3];	// 3006..3008, blue / green / purple
	ABILITY_CARD_MIX_CONFIG m_SkillMix;	// 3009
};

extern CAbilityCard g_AbilityCard;

#endif
