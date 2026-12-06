//////////////////////////////////////////////////////////////////////
// zzzitem.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
#ifndef ZZZITEM_H
#define ZZZITEM_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_TYPE_PLAYER 16 // S22: OpenItemScript class loop (DW..Crusader) 
#define MAX_ITEM_LEVEL	15
// ItemAttribute Begin:9439368 END 9446B68 Array[512]

// **************************
// Item Limits
// **************************
#define MAX_TYPE_ITEMS 23 // S22: OpenItemScript limit ITEMGET(23,0) = 0x2E00 (sections 0-16, 19-21 used)
#define MAX_SUBTYPE_ITEMS 512
#define MAX_DBITEM_TYPE 16 // DB item encoding (DBI_GET_TYPE) still uses 4 bits for the section

#define MAX_EXOPTION_SIZE 20	// S22 ItemIsBufExOption buffer (dump 140661C20): options 0..5 bits, 6..12 sockets

#include "ExtendedOptionSystem.h"
#include "DynamicOptionSystem.h"

// ********************
// MACRO for get Item
// ********************
#define ITEMGET(x,y) ( (x)*MAX_SUBTYPE_ITEMS + (y))

// **************
// Pet Level
// **************
#define MAX_PET_LEVEL 70

#define MAX_ITEM_DURABILITY	255

#define MAX_ITEMS (MAX_TYPE_ITEMS*MAX_SUBTYPE_ITEMS)

#define MAX_ITEM_SPECIAL_ATTRIBUTE 7
#define MAX_ITEM_SPECIAL 16	// S22 CItem m_Special (dump +58..+89)

#define DBI_GET_TYPE(x) ( ((x)&((MAX_DBITEM_TYPE-1)<<8))>>4 )
#define DBI_GET_INDEX(x) ( (x) & 0xFF )
#define DBI_GET_LEVEL(x)  ( ((x)>>3)& 0xF )
#define DBI_GET_SKILL(x)  ( ((x) >> 7) & 0x01)
#define DBI_GET_LUCK(x)  ( ((x) >> 2) & 0x01)
#define DBI_GET_OPTION(x)  ( ( (x) ) & 0x03 )
#define DBI_GET_OPTION16(x) ( (x) & 0x40  )
#define DBI_GET_DINO_OPTION(x)  ( DBI_GET_OPTION16((x)) >> 4 )
#define DBI_GET_NOPTION(x)  ( (x) & 0x3F  )
#define DBI_GET_380OPTION(x) ( ((x) & 0x08) << 4  )
#define ITEM_GET_TYPE(x)  ( (x)/MAX_SUBTYPE_ITEMS  )
#define ITEM_GET_INDEX(x) ( (x)%MAX_SUBTYPE_ITEMS  )

#define DBI_TYPE			0
#define DBI_OPTION_DATA		1
#define DBI_DUR				2
#define DBI_SERIAL1			3
#define DBI_SERIAL2			4
#define DBI_SERIAL3			5
#define DBI_SERIAL4			6
#define DBI_NOPTION_DATA	7
#define DBI_SOPTION_DATA	8
#define DBI_OPTION380_DATA	9
#define DBI_JOH_DATA		10
#define DBI_SOCKET_1		11
#define DBI_SOCKET_2		12
#define DBI_SOCKET_3		13
#define DBI_SOCKET_4		14
#define DBI_SOCKET_5		15
#define DBI_SERIAL5			16
#define DBI_SERIAL6			17
#define DBI_SERIAL7			18
#define DBI_SERIAL8			19
#define DBI_EXTOPTION_1		20 // S22: CItem::m_ExtOption (DGGetWarehouseList 1403B6990)
#define DBI_EXTOPTION_2		21
#define DBI_EXTOPTION_3		22
#define MAX_ITEM_EXTOPTION	3
#define DBI_GET_TYPE_BIT13(x) ( ((x) & 0x01) << 13 ) // S22: bit 0 of DBI_OPTION380_DATA is the 14th bit of the item number

#define MAX_ITEM_INFO		15 // S22: ItemByteConvert 1406BB4B0 (12 bytes in 9.5 + CItem::m_ExtOption[3])
#define MAX_DBITEM_INFO		32

#define I_TYPE		0
#define I_OPTION	1
#define I_DUR		2
#define I_NOPTION	3
#define I_SOPTION	4
#define I_380OPTION	5
#define I_JOHOPTION	6
#define I_SOCKET1	7
#define I_SOCKET2	8
#define I_SOCKET3	9
#define I_SOCKET4	10
#define I_SOCKET5	11

#define MAX_SOCKET_OPTION 5

#define ITEMTYPE_COMMON		0
#define ITEMTYPE_NORMAL		1
#define ITEMTYPE_SOCKET		2
#define ITEMTYPE_380		3
#define ITEMTYPE_LUCKY		4
#define ITEMTYPE_EVENT		5
#define ITEMTYPE_ANGEL		6
#define ITEMTYPE_CHAOS		7
// S22 (Data\Items\ItemList.xml "Type")
#define ITEMTYPE_BLESSED_ARCHANGEL	8
#define ITEMTYPE_ARTIFACT			9
#define ITEMTYPE_ABILITY_CARD		10
#define ITEMTYPE_LEGENDARY_1ST		11
#define ITEMTYPE_LEGENDARY_2ND		12

enum DETAIL_ITEM_TYPE
{
	ITEM_TWOHAND_SWORD = 0,
	ITEM_ONEHAND_SWORD = 1,
	ITEM_MACE = 2,
	ITEM_SPEAR = 3,
	ITEM_ONEHAND_STAFF = 4,
	ITEM_TWOHAND_STAFF = 5,
	ITEM_SHIELD = 6,
	ITEM_BOW = 7,
	ITEM_CROSSBOW = 8,
	ITEM_SUMMONER_STAFF = 9,
	ITEM_SUMMONER_BOOK = 10,
	ITEM_DARKLORD_SCEPTER = 11,
	ITEM_RAGEFIGHTER_WEAPON = 12,
	ITEM_RUNE_MACE = 13,	// S22 (dump 1406BD4B0, by ItemKindB)
	ITEM_SHORT_SWORD = 14,
	ITEM_MAGIC_GUN = 15,
	ITEM_MAGIC_BOOK = 16,
	ITEM_ORB = 17,
	ITEM_ELIXIR = 18,
	ITEM_WAND = 19,
	ITEM_HAMMER = 20,
};

enum LEGENDARY_SET_BONUS_TYPE	// CItem::m_btLegendarySetType (dump CItem::Convert 1406B6BE0..1406B6DDA, by ItemKindB; CalcCharacter 14057C120)
{
	LEGENDARY_SET_BONUS_ATTACK = 0,	// weapons, quivers: attack damage of both hands, ExcellentOption 25 (+26 from level 10)
	LEGENDARY_SET_BONUS_MAGIC = 1,	// staffs, rune maces, magic guns / books, orbs, elixirs, wands: wizardry, 27 (+28)
	LEGENDARY_SET_BONUS_CURSE = 2,	// summoner books: curse, 27 (+28)
	LEGENDARY_SET_BONUS_DEFENSE = 3,	// shields and armors: defense, 29 (+30)
	LEGENDARY_SET_BONUS_NONE = 0xFF,
};

enum POTION_DELAY_TYPE	// AntiHack.ini *PotionDelayTime, dump CGUseItemRecv
{
	POTION_DELAY_HEALING = 0,	// 14,0-3
	POTION_DELAY_MANA = 1,	// 14,4-6
	POTION_DELAY_COMPLEX = 2,	// 14,38-40
	POTION_DELAY_SD = 3,	// 14,35-37
	POTION_DELAY_CASHSHOP = 4,	// 14,70-71, 14,94, 14,133
	MAX_POTION_DELAY_TYPE = 5,
};

enum ITEM_KIND_TYPE_A
{
	ITEM_KIND_A_COMMON = 0,
	ITEM_KIND_A_WEAPON = 1,
	ITEM_KIND_A_PENDANT = 2,
	ITEM_KIND_A_ARMOR = 3,
	ITEM_KIND_A_RING = 4,
	ITEM_KIND_A_HELPER = 5,
	ITEM_KIND_A_WING = 6,
	ITEM_KIND_A_PREMIUM_BUFF = 7,
	ITEM_KIND_A_PENTAGRAM_ITEM = 8,
	ITEM_KIND_A_JEWEL = 9,
	ITEM_KIND_A_SKILL_ITEM = 10,
	ITEM_KIND_A_EVENT_INVENTORY_ITEM = 11,
	ITEM_KIND_A_MUUN_INVENTORY_ITEM = 12,
	// S22 (Data\Items\ItemList.xml "KindA")
	ITEM_KIND_A_MASTERY_WEAPON = 14,	// Bloodangel / Darkangel ... (MasteryGrade, Items\Mastery\*)
	ITEM_KIND_A_MASTERY_ARMOR = 15,
	ITEM_KIND_A_MASTERY_SHIELD = 18,
	ITEM_KIND_A_EARRING = 19,
	ITEM_KIND_A_RIDE_PET = 20,
	ITEM_KIND_A_MONSTER_SOUL_CONVERTER = 21,
	ITEM_KIND_A_FLAG = 22,
	ITEM_KIND_A_GUILD_CHARM = 23,
	ITEM_KIND_A_GUILD_CHARM_FRAGMENT = 24,
	ITEM_KIND_A_PENTAGRAM_MASTERY = 25,
	ITEM_KIND_A_ERRTEL_MASTERY = 26,
	ITEM_KIND_A_MASTERY_FAIRY_SHIELD = 27,
	ITEM_KIND_A_ARTIFACT = 28,
	ITEM_KIND_A_HORN_CRYSTAL = 29,
	ITEM_KIND_A_WING_MATERIAL = 30,
	ITEM_KIND_A_4TH_WING_TALISMAN = 31,
	ITEM_KIND_A_CHAOS_COMBINATION_AMULET = 32,
	ITEM_KIND_A_MASTERY_LANCER_SHIELD = 33,
	ITEM_KIND_A_WING_CORE = 34,
	ITEM_KIND_A_ABILITY_CRYSTAL = 35,
	ITEM_KIND_A_ABILITY_SKILL_CARD = 36,
	ITEM_KIND_A_ABILITY_CARD_BLUE = 37,
	ITEM_KIND_A_ABILITY_CARD_GREEN = 38,
	ITEM_KIND_A_ABILITY_CARD_PURPLE = 39,
	ITEM_KIND_A_ELITE_ABILITY_CARD_BLUE = 40,
	ITEM_KIND_A_ELITE_ABILITY_CARD_GREEN = 41,
	ITEM_KIND_A_ELITE_ABILITY_CARD_PURPLE = 42,
	ITEM_KIND_A_ABILITY_EXTRA_DAMAGE_CARD = 43,
	ITEM_KIND_A_LEGENDARY_WEAPON = 45,	// Temple Guard ... (LegendaryGrade, Items\Legendary\*)
	ITEM_KIND_A_LEGENDARY_ARMOR = 46,
	ITEM_KIND_A_LEGENDARY_SHIELD = 47,
	ITEM_KIND_A_LEGENDARY_FAIRY_SHIELD = 48,
	ITEM_KIND_A_LEGENDARY_LANCER_SHIELD = 49,
	ITEM_KIND_A_GROWTH_ITEM = 53,
	ITEM_KIND_A_MASTERY_UPGRADE_STONE = 54,
	ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD = 55,
	ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD = 56,
	ITEM_KIND_A_CHAOS_TALISMAN_ARMOR = 57,
	ITEM_KIND_A_CHAOS_TALISMAN_WEAPON = 58,
};

enum ITEM_KIND_TYPE_B
{
	ITEM_KIND_B_COMMON = 0,
	ITEM_KIND_B_SWORD_KNIGHT = 1,
	ITEM_KIND_B_SWORD_MAGUMSA = 2,
	ITEM_KIND_B_SWORD_RAGEFIGHTER = 3,
	ITEM_KIND_B_AXE = 4,
	ITEM_KIND_B_MACE = 5,
	ITEM_KIND_B_SCEPTER = 6,
	ITEM_KIND_B_SPEAR = 7,
	ITEM_KIND_B_BOW = 8,
	ITEM_KIND_B_CROSSBOW = 9,
	ITEM_KIND_B_ARROW = 10,
	ITEM_KIND_B_BOLT = 11,
	ITEM_KIND_B_STAFF_WIZARD = 12,
	ITEM_KIND_B_STAFF_SUMMONER = 13,
	ITEM_KIND_B_BOOK_SUMMONER = 14,
	ITEM_KIND_B_SHIELD = 15,
	ITEM_KIND_B_HELMET = 16,
	ITEM_KIND_B_ARMOR = 17,
	ITEM_KIND_B_PANTS = 18,
	ITEM_KIND_B_GLOVES = 19,
	ITEM_KIND_B_BOOTS = 20,
	ITEM_KIND_B_WING_TALISMAN = 21,
	ITEM_KIND_B_SMALL_WING = 22,
	ITEM_KIND_B_WING_1ST = 23,
	ITEM_KIND_B_WING_2ND = 24,
	ITEM_KIND_B_WING_3RD = 25,
	ITEM_KIND_B_LORD_CAPE = 26,
	ITEM_KIND_B_RAGEFIGHTER_CAPE = 27,
	ITEM_KIND_B_MONSTER_WING = 28,
	ITEM_KIND_B_PENDANT_PHYSICAL_ATTACK = 29,
	ITEM_KIND_B_PENDANT_MAGIC_ATTACK = 30,
	ITEM_KIND_B_RING = 31,
	ITEM_KIND_B_EVENT_CHANGE_RING = 32,
	ITEM_KIND_B_COMMON_CHANGE_RING = 33,
	ITEM_KIND_B_PREMIUM_PENDANT = 34,
	ITEM_KIND_B_PREMIUM_RING = 35,
	ITEM_KIND_B_SKILL_WIZARD_MAGUMSA = 36,
	ITEM_KIND_B_SKILL_SUMMONER = 37,
	ITEM_KIND_B_SKILL_KNIGHT_ELF_MAGUMSA = 38,
	ITEM_KIND_B_DARKLORD = 39,
	ITEM_KIND_B_SOCKET_SEED = 40,
	ITEM_KIND_B_SOCKET_SPHERE = 41,
	ITEM_KIND_B_SOCKET_SEED_SPHERE = 42,
	ITEM_KIND_B_PENTAGRAM_ITEM = 43,
	ITEM_KIND_B_PENTAGRAM_JEWEL = 44,
	ITEM_KIND_B_HELPER = 45,
	ITEM_KIND_B_EQUIPMENT_ITEM = 47,
	ITEM_KIND_B_PREMIUM_SCROLL = 48,
	ITEM_KIND_B_PREMIUM_ELIXIR = 49,
	ITEM_KIND_B_PREMIUM_POTION = 50,
	ITEM_KIND_B_POTION = 51,
	ITEM_KIND_B_RIBBON_BOX = 52,
	ITEM_KIND_B_EVENT_INVITATION = 53,
	ITEM_KIND_B_TICKET = 54,
	ITEM_KIND_B_QUEST_ITEM = 55,
	ITEM_KIND_B_COMMON_JEWEL = 56,
	ITEM_KIND_B_PACKAGE_JEWEL = 57,
	ITEM_KIND_B_JEWELOFHARMONY_GEMSTONE = 58,
	ITEM_KIND_B_JEWELOFHARMONY_REFINE_STONE = 59,
	ITEM_KIND_B_CCF_WING = 60,
	ITEM_KIND_B_GOLDCOLOSSUS_WING = 62,
	ITEM_KIND_B_MUUN_ITEM = 63,
	ITEM_KIND_B_MUUN_EXCHANGE = 67,
	// S22 (Data\Items\ItemList.xml "KindB")
	ITEM_KIND_B_RIDE_HELPER = 46,
	ITEM_KIND_B_DECORATION_RING = 61,
	ITEM_KIND_B_MUUN_ITEM_2 = 64,
	ITEM_KIND_B_SIEGE_POTION = 68,
	ITEM_KIND_B_EXPANSION_SCROLL = 70,
	ITEM_KIND_B_LUCKY_BOX = 71,
	ITEM_KIND_B_GIFT_BOX = 72,
	ITEM_KIND_B_TALISMAN = 73,
	ITEM_KIND_B_JACK_OLANTERN = 74,
	ITEM_KIND_B_QUIVER = 75,
	ITEM_KIND_B_WING_2_5 = 76,
	ITEM_KIND_B_EARRING = 77,
	ITEM_KIND_B_RUNE_MACE = 78,
	ITEM_KIND_B_RIDE_PET = 79,
	ITEM_KIND_B_WING_POWER = 80,
	ITEM_KIND_B_SHORT_SWORD = 81,
	ITEM_KIND_B_FLAG_CLASS = 82,
	ITEM_KIND_B_FLAG_COUNTRY = 83,
	ITEM_KIND_B_MAGIC_GUN = 84,
	ITEM_KIND_B_ERRTEL_ANGER = 85,
	ITEM_KIND_B_ERRTEL_BLESSING = 86,
	ITEM_KIND_B_ERRTEL_INTEGRITY = 87,
	ITEM_KIND_B_ERRTEL_DIVINITY = 88,
	ITEM_KIND_B_MAGIC_BOOK = 89,
	ITEM_KIND_B_ORB = 90,
	ITEM_KIND_B_SKILL_ORB = 91,
	ITEM_KIND_B_ARTIFACT_FRAGMENT = 92,
	ITEM_KIND_B_ARTIFACT_TYPE1 = 93,
	ITEM_KIND_B_ARTIFACT_TYPE2 = 94,
	ITEM_KIND_B_ARTIFACT_TYPE3 = 95,
	ITEM_KIND_B_ARTIFACT_TYPE4 = 96,
	ITEM_KIND_B_ARTIFACT_TYPE5 = 97,
	ITEM_KIND_B_ARTIFACT_TYPE6 = 98,
	ITEM_KIND_B_ARTIFACT_TYPE7 = 99,
	ITEM_KIND_B_WING_VOUCHER = 100,
	ITEM_KIND_B_HORN_CRYSTAL = 101,
	ITEM_KIND_B_WING_RELIC = 102,
	ITEM_KIND_B_WING_CHAOS_AMULET = 104,
	ITEM_KIND_B_WING_CHAOS_AMULET_2 = 105,
	ITEM_KIND_B_WING_4TH = 106,
	ITEM_KIND_B_WING_CORE = 107,
	ITEM_KIND_B_ABILITY_CARD_TYPE1 = 109,
	ITEM_KIND_B_ABILITY_CARD_TYPE2 = 110,
	ITEM_KIND_B_ABILITY_CARD_TYPE3 = 111,
	ITEM_KIND_B_ABILITY_CARD_TYPE4 = 112,
	ITEM_KIND_B_ABILITY_CARD_TYPE5 = 113,
	ITEM_KIND_B_ELIXIR_WEAPON = 114,
	ITEM_KIND_B_WAND = 115,
	ITEM_KIND_B_GROWTH_PENDANT = 119,
	ITEM_KIND_B_GROWTH_WING = 120,
	ITEM_KIND_B_GROWTH_ARMOR = 121,
	ITEM_KIND_B_4TH_WING_TALISMAN = 122,
	ITEM_KIND_B_HAMMER = 123,
	ITEM_KIND_B_MAGIC_STAFF = 124,
};

#define ITEM_DUR_RANGE(x) (((x)<0)?FALSE:((x)>MAX_ITEM_DURABILITY-1)?FALSE:TRUE )

// S22 layout (dump OpenItemScript 1406BBED0, element size 228 / 0xE4)
typedef struct
{
	char Name[96]; // dump +0
	BYTE HaveItemInfo; // dump +96
	BYTE TwoHand;	// dump +97
	WORD Level; // dump +98 (DropLevel)
	BYTE Width;	// dump +100
	BYTE Height;	// dump +101
	char Serial; // dump +102
	BYTE OptionFlag; // dump +103
	BYTE AttackSpeed; // dump +104
	BYTE WalkSpeed; // dump +105
	WORD DamageMin; // dump +106
	WORD DamageMax; // dump +108
	int AttackRate; // dump +112 (legendary weapons)
	WORD SuccessfulBlocking; // dump +116
	WORD Defense; // dump +118
	BYTE Durability; // dump +120
	BYTE MagicDurability; // dump +121
	BYTE MondownFlag; // not read by S22 ("Drop" is only used by the Map Drop Generator tool)
	BYTE MagicDefense; // not read by S22 (removed from ItemList.xml)
	BYTE AttackDur; // not in S22 layout, never loaded (ItemGetAttackDurability)
	BYTE DefenceDur; // not in S22 layout, never loaded (ItemGetDefenseDurability)
	WORD RequireStrength; // dump +124
	WORD RequireDexterity; // dump +126
	WORD RequireEnergy; // dump +128
	WORD RequireLevel; // dump +130
	WORD Value; // dump +132
	BYTE RequireClass[MAX_TYPE_PLAYER]; // dump +134
	BYTE Resistance[MAX_ITEM_SPECIAL_ATTRIBUTE]; // dump +150 - Ice poisonous lightning fire earth wind water
	WORD RequireVitality;	// dump +158
	int BuyMoney; // dump +160
	int CombatPower; // dump +164
	int MagicPW; // dump +168
	float RepaireMoneyRate;	// dump +172
	float AllRepaireMoneyRate; // dump +176
	bool QuestItem;	// dump +180
	BYTE SetAttr; // dump +181
	BYTE ResistanceType;	// dump +182
	int ItemSlot; // dump +184
	int SkillType; // dump +188
	int RequireLeadership;	// dump +192
	int ItemCategory; // dump +196 ("Type", ITEMTYPE_*)
	BYTE Dump; // dump +200
	BYTE Transaction; // dump +201
	BYTE PersonalStore; // dump +202
	BYTE StoreWarehouse; // dump +203
	BYTE SellToNPC; // dump +204
	BYTE ExpensiveItem; // dump +205
	BYTE Repair; // dump +206
	BYTE ItemKindA; // dump +207
	BYTE ItemKindB; // dump +208
	BYTE ItemOverlap; // dump +209
	BYTE NonValue; // dump +210
	BYTE MasteryGrade; // dump +211
	bool MasteryPentagram; // dump +212
	BYTE PentagramType; // dump +213
	int ElementalDamage; // dump +216
	int ElementalDefense; // dump +220
	BYTE LegendaryGrade; // dump +224

}  ITEM_ATTRIBUTE, * LPITEM_ATTRIBUTE;

extern  ITEM_ATTRIBUTE ItemAttribute[MAX_ITEMS];


class CItem
{

public:

	CItem();

	void Convert(int type, BYTE Option1, BYTE Option2, BYTE Option3, BYTE Attribute2, BYTE SetOption, BYTE ItemEffectEx, BYTE *SocketOption, BYTE SocketBonusOption, BYTE PeriodItemOption, BYTE DbVersion);
	void Value();
	int GetSize(int& w, int& h);
	void Clear();
	int IsItem();
	bool HasCustomOptions() const;	// S22 sub_1406BDBA0: any of CItem+275..279 differs from 0xFF.
	int IsSetItem();
	int GetAddStatType();
	int GetDetailItemType();
	void SetPetItemInfo(int petlevel, UINT64 petexp);
	int AddPetItemExp(UINT64 petexp);
	int DecPetItemExp(int percent);
	void PetValue();
	int PetItemLevelDown(UINT64 exp);
	int ItemDefense();
	int IsClass(char aClass, BYTE btDbClass);	// dump 1406B97B0: btDbClass = PlayerData DbClass (its evolution bits 0..3)
	LPSTR GetName();
	int GetLevel();
	void PlusSpecial(int* Value, int Special);
	void PlusSpecialPercentEx(int* Value, int SourceValue, int Special);
	void PlusSpecialPercentEx(float* Value, float SourceValue, float Special);
	void SetItemPlusSpecialStat(int* Value, int Special);
	int GetWeaponType();
	void PlusSpecialSetRing(unsigned char* Value);
	UINT64 GetNumber();
	int IsExtItem();
	void ConvertAdditionalOption(LPITEM_ATTRIBUTE p, BYTE btOption);	// dump 1406B5260 (Convert): Option3 m_Special / requirement
	void AddSpecial(WORD wSpecial) { if ( this->m_SpecialNum < MAX_ITEM_SPECIAL ) this->m_Special[this->m_SpecialNum++] = wSpecial; }
	int IsDinorantReduceAttackDamaege();	// dump 1406BA5F0: additional option bit 0x01
	int IsDinorantAddMaxAG();	// dump 1406BA650: additional option bit 0x02, PetSettings.ini DinorantMaxAGIncreaseValue
	int IsDinorantAddAttackSpeed();	// dump 1406BA620: additional option bit 0x04, PetSettings.ini DinorantAttackSpeedIncreaseValue
	int GetLifeRecoveryOption();	// dump 1406BDBF0: Common.ini [HPRecovery] OptionLevel of the additional option level 1..7
	int GetLegendarySetValue(int iType);	// dump 1406BA5C0: m_wLegendarySetValue of a valid item when m_btLegendarySetType == iType
	int IsFenrirIncLastAttackDamage();
	int IsFenrirDecLastAttackDamage();
	int IsFenrirIllusionDecDmg();
	int IsFenrirIllusion();				//Golden Fenrir
	bool IsGoldFenrir();	// dump 1406BA790
	int IsFenrirAddExp();
	int GetFenrirType();
	int GetFenrirDurabilityRate();
	int GetFenrirRepairRate();
	int SimpleDurabilityDown(int iDur);
	int DurabilityDown(int dur, int aIndex);
	int NormalWeaponDurabilityDown(int defence, int aIndex);
	int BowWeaponDurabilityDown(int defence, int aIndex);
	int StaffWeaponDurabilityDown(int defence, int aIndex);
	int LuckyItemArmorDurabilityDown(int damagemin, int aIndex);
	int ArmorDurabilityDown(int damagemin, int aIndex);
	int CheckDurabilityState();
	int IsCurseSpell();
	bool IsMuunItemPeriodExpire();
	void SetMuunItemPeriodExpire();
	void SetMuunItemPeriodReset();
	int GetMuunItemRank();
	//Season 4 EP1
	void MakeSocketSlot(BYTE SlotCount);

	// Cash Shop
	void SetPeriodItem();
	void SetPeriodItemExpire();
	BOOL IsPeriodItem();
	BOOL IsPeriodItemExpire();


	

	UINT64 m_Number; // 0
	char m_serial;	// 4
	short m_Type; // 6
	short m_Level; // 8
	BYTE m_Part;	// A
	BYTE m_Class;	// B
	BYTE m_TwoHand;	// C
	BYTE m_AttackSpeed;	// D
	BYTE m_WalkSpeed;	// E
	WORD m_DamageMin;	// 10
	WORD m_DamageMax;	// 12
	WORD m_AttackRate;	// S22 CItem+24: ItemList AttackRate (legendary weapons), added to the attack rating of the character
	WORD m_SuccessfulBlocking;	// 14 - S22 CItem+26 is a WORD (legendary shields)
	WORD m_Defense;	// 16
	WORD m_MagicDefense;	// 18
	BYTE m_Speed;	// 1A
	WORD m_DamageMinOrigin;	// 1C
	WORD m_DefenseOrigin;	// 1E
	WORD m_Magic;	// 20
	WORD m_CurseSpell;
	WORD m_CombatPower;	// dump +40: ItemList CombatPower converted with FormulaData CombatPower (CItem::Convert, 1406B3270)
	float m_Durability; // 24
	WORD m_DurabilitySmall; // 28
	float m_BaseDurability;	// 2C
	BYTE m_SpecialNum;	// 30
	WORD m_Special[MAX_ITEM_SPECIAL];	// 31 - S22 CItem+58, 16 entries
	BYTE m_SpecialValue[8];	// 39
	WORD m_RequireStrength;	// 42
	WORD m_RequireDexterity;	// 44
	WORD m_RequireEnergy;	// 46
	WORD m_RequireLevel;	// 48
	WORD m_RequireVitality;	// 4A
	WORD m_RequireLeaderShip;	// 4C
	WORD m_Leadership;	// 4E
	BYTE m_RequireClass[MAX_TYPE_PLAYER];	// 50
	BYTE m_Resistance[MAX_ITEM_SPECIAL_ATTRIBUTE];	// 55
	int m_Value;	// 5C
	UINT64 m_SellMoney;	// 60
	UINT64 m_BuyMoney;	// 64
	int m_iPShopValue;	// 68
	bool m_bItemExist;	// 6C
	int m_OldSellMoney;	// 70
	int m_OldBuyMoney;	// 74
	BYTE m_Option1;	// 78  Skill
	BYTE m_Option2;	// 79  Luck
	BYTE m_Option3;	// 7A  Option
	BYTE m_NewOption;	// 7B ExcellentOption
	float m_DurabilityState[4];	// 7C
	float m_CurrentDurabilityState;	// 8C
	bool m_SkillChange;	// 90
	bool m_QuestItem;	// 91
	BYTE m_SetOption;	// 92
	BYTE m_SetAddStat;	// 93
	bool m_IsValidItem;	// 94
	BYTE m_SkillResistance[MAX_ITEM_SPECIAL_ATTRIBUTE];	// 95
	BOOL m_IsLoadPetItemInfo;	// 9C
	int  m_PetItem_Level;	// A0
	UINT64 m_PetItem_Exp; // A4
	BYTE m_JewelOfHarmonyOption;	// A8
	WORD m_HJOpStrength;	// AA
	WORD m_HJOpDexterity;	// AC
	BYTE m_ItemOptionEx;	// AE
	BYTE m_BonusSocketOption;
	BYTE m_SocketOption[MAX_SOCKET_OPTION];
	BYTE m_ImproveDurabilityRate;
	BYTE m_PeriodItemOption; // bit0 : period item flag, bit1 : expired item
	BYTE m_CustomOptionData[DYNAMIC_OPTION_DATA_SIZE];	// S22 CItem+270..279, opaque FA:C0 payload; all 0xFF = empty. Not in the standard DB item blob.
	BYTE m_ExtOption[MAX_ITEM_EXTOPTION]; // S22 CItem+280 (mastery / 4th wings / wing core / earring options), 0xFF = none
	BYTE m_btHarmonyOption[3];	// S22 CItem+288/292/296: HarmonyOptionRenewal options, 0xFF = none (m_ExtOption[0]: count << 4 | bonus level)
	WORD m_wHarmonyValue[3];	// +290/294/298
	bool m_bHarmonyData;	// +284: kept by the DataServer (IGC_HarmonyItemData)
	int m_iVoucherState;	// S22 CItem+300: wing voucher window used (WingVoucherMng.h), kept by the DataServer
	BYTE m_btVoucherReward;	// +304 picked reward wing, 0xFF = none
	BYTE m_btVoucherOptionSet;	// +305 drawn option set, 0xFF = none
	BYTE m_btDropFlag;	// S22 CItem+314: set with m_bRestricted by the DataServer list (dump 1403CFD90) and on PK drops (dump 14066A200), kept by the map item when dropped (dump CGItemDropRequest 1405D5600), which then can not be picked up (CGItemGetRequest)
	bool m_bRestricted;	// S22 CItem+315: ItemRestriction.ini restricted item (ItemRestriction.h), not saved in the item, reloaded from the DataServer (C3:A0)
	WORD m_wExtendedOptionBuff;	// S22 CItem+312: last permanent buff of the extended options (ExtendedOptionSystem 1400A7380)
	EXTENDED_ITEM_OPTION m_ExtendedOption[MAX_EXTENDED_OPTION_SLOT];	// S22 CItem+320: Plugins\ExtendedOptionSystem.xml options, DataServer ExtendedItemOption per serial
	BYTE m_btExtendedOptionCount;	// S22 CItem+680
	BYTE m_btLegendarySetType;	// S22 CItem+308: LEGENDARY_SET_BONUS_TYPE of a legendary set item, 0xFF = none (dump Clear 1406B3080, Convert 1406B6BCE)
	WORD m_wLegendarySetValue;	// S22 CItem+310: its value, ExcellentOption formulas 25..30 of the item level and additional option
};

class CPetItemExp
{

public:

	UINT64 m_DarkSpiritExpTable[MAX_PET_LEVEL+2];
	UINT64 m_DarkHorseExpTable[MAX_PET_LEVEL+2];

public:

	CPetItemExp()
	{
		this->m_DarkSpiritExpTable[0] = 0;
		this->m_DarkSpiritExpTable[1] = 0;

		for ( int i = 2 ; i < MAX_PET_LEVEL+2 ; i++ )
		{
			this->m_DarkSpiritExpTable[i] = 100i64 * (UINT64)(i+10) * (UINT64)i * (UINT64)i * (UINT64)i;
		}

		this->m_DarkHorseExpTable[0] = 0;
		this->m_DarkHorseExpTable[1] = 0;

		for (int i = 2 ; i < MAX_PET_LEVEL+2 ; i++ )
		{
			this->m_DarkHorseExpTable[i] = 100i64 * (UINT64)(i+10) * (UINT64)i * (UINT64)i * (UINT64)i;
		}
	};
};

struct RESETITEMLIST
{
	int itemIndex;
	int iResets;
}; extern RESETITEMLIST gObjResetItem[1000];

extern int g_MaxItemIndexOfEachItemType[MAX_TYPE_ITEMS];

void BufferItemtoConvert3(unsigned char* buf, int& type, BYTE& level, BYTE& op1, BYTE& op2, BYTE& op3, BYTE& dur);
void ItemByteConvert7(unsigned char * buf, CItem * const item , int maxitem);
void ItemByteConvert10(unsigned char * buf, CItem * const item , int maxitem);
void ItemByteConvert16(LPBYTE buf, CItem * const item , int maxitem);
void ItemByteConvert32(LPBYTE buf, CItem * const item , int maxitem);
bool DbItemByteToItem(LPBYTE lpDbItem, CItem * lpItem, struct OBJECTSTRUCT * lpObj = NULL);	// lpObj: owner of the 380 log (dump 1406597C0)
void ItemByteConvert(unsigned char* buf, CItem item);
void ItemByteConvert(unsigned char* buf, int type, BYTE Option1, BYTE Option2, BYTE Option3, BYTE level, BYTE dur, BYTE Noption, BYTE SetOption, BYTE JewelOfHarmonyOption, BYTE ItemEffectEx, BYTE *SocketOption, BYTE SocketBonusOption, BYTE PeriodItemOption);
int ItemGetNumberMake(int type, int index);
void ItemGetSize(int index, int & width, int & height);
BOOL HasItemDurability(int index);
int ItemGetDurability(int index, int itemLevel, int ExcellentItem, int SetItem);
float GetAllRepairItemRate(int index);
void CalRepairRate( int itemtype, int itemsubtype, LPITEM_ATTRIBUTE p);
const char* GetCharacterClassName(WORD wClass, bool bShortName); // dump 1406A2E50
int GetWingCharSetCode(WORD wItemNumber, BYTE btLevel); // dump 1406820C0
BOOL OpenItemScript(char* FileName);
int IsItem(int item_num);
LPITEM_ATTRIBUTE GetItemAttr(int item_num);
int GetItemGroup(int item_num);
int IsDumpItem(int item_num);
int IsTransactionItem(int item_num);
int IsPersonalStoreItem(int item_num);
int IsStoreWarehouseItem(int item_num);
int IsSellToNPCItem(int item_num);
int IsRepairItem(int item_num);
int IsOverlapItem(int item_num);
void LoadResetItemList(LPSTR szFile);
int IsJumpingEventItem(int iItemCode);
int GetItemKindA(int item_num);
int GetItemKindB(int item_num);
bool CheckCanWearResetItem(int aIndex, int itemid);

extern CPetItemExp gPetItemExp;
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

