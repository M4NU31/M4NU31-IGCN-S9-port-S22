//////////////////////////////////////////////////////////////////////
// SetItemOption.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
#ifndef SETITEMOPTION_H
#define SETITEMOPTION_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "zzzitem.h"

#define MAX_SETITEM_OPTION			600	// S22 (dump: 0x257 check, 552 byte entries)
#define OPTION_TABLE_SIZE			6
#define SPECIAL_OPTION_TABLE_SIZE	2
#define FULL_OPTION_TABLE_SIZE		10
#define LEGENDARY_OPTION_TABLE_SIZE	10	// LegendaryOptIdx1..10: full set with the legendary weapons of LegendaryItemSetType.xml
#define MAX_SETITEM_OPTION_INDEX	4 // Max Tiers

enum eOptionType
{
	AT_IMPROVE_DAMAGE = 0x50,
	AT_IMPROVE_MAGIC = 0x51,
	AT_IMPROVE_BLOCKING = 0x52,
	AT_IMPROVE_DEFENSE = 0x53,
	AT_LUCK = 0x54,
	AT_LIFE_REGENERATION = 0x55,
	AT_IMPROVE_LIFE = 0x56,
	AT_IMPROVE_MANA = 0x57,
	AT_DECREASE_DAMAGE = 0x58,
	AT_REFLECTION_DAMAGE = 0x59,
	AT_IMPROVE_BLOCKING_PERCENT = 0x5a,
	AT_IMPROVE_GAIN_GOLD = 0x5b,
	AT_EXCELLENT_DAMAGE = 0x5c,
	AT_IMPROVE_DAMAGE_LEVEL = 0x5d,
	AT_IMPROVE_DAMAGE_PERCENT = 0x5e,
	AT_IMPROVE_MAGIC_LEVEL = 0x5f,
	AT_IMPROVE_MAGIC_PERCENT = 0x60,
	AT_IMPROVE_ATTACK_SPEED = 0x61,
	AT_IMPROVE_GAIN_LIFE = 0x62,
	AT_IMPROVE_GAIN_MANA = 0x63,
	AT_PLUS_WING_MAXLIFE = 0x64,
	AT_PLUS_WING_MAXMANA = 0x65,
	AT_PLUS_ONE_PERCENT_DAMAGE = 0x66,
	AT_IMPROVE_AG_MAX = 0x67,
	AT_DAMAGE_ABSORB = 0x68,
	AT_PLUS_WING_ADD_LEADERSHIP = 0x69,
	AT_PLUS_FENRIR_INCREASE_LAST_DAMAGE = 0x6a,
	AT_PLUS_FENRIR_DECREASE_LAST_DAMAGE = 0x6b,
	AT_ATTACK1 = 0x78,
	AT_ATTACK2 = 0x79,
	AT_STAND1 = 0x7a,
	AT_STAND2 = 0x7b,
	AT_MOVE1 = 0x7c,
	AT_MOVE2 = 0x7d,
	AT_DAMAGE1 = 0x7e,
	AT_DIE1 = 0x7f,
	AT_SIT1 = 0x80,
	AT_POSE1 = 0x81,
	AT_HEALING1 = 0x82,
	AT_GREETING1 = 0x83,
	AT_GOODBYE1 = 0x84,
	AT_CLAP1 = 0x85,
	AT_GESTURE1 = 0x86,
	AT_DIRECTION1 = 0x87,
	AT_UNKNOWN1 = 0x88,
	AT_CRY1 = 0x89,
	AT_CHEER1 = 0x8a,
	AT_AWKWARD1 = 0x8b,
	AT_SEE1 = 0x8c,
	AT_WIN1 = 0x8d,
	AT_SMILE1 = 0x8e,
	AT_SLEEP1 = 0x8f,
	AT_COLD1 = 0x90,
	AT_AGAIN1 = 0x91,
	AT_RESPECT1 = 0x92,
	AT_SALUTE1 = 0x93,
	AT_RUSH1 = 0x94,
	AT_SET_RING_OPTION_ADD_SKILLDAMAGE = 0x95,
	// S22 set options (ItemSetOption.xml index + 160, dump 140586030 / CObjCalCharacter::SetItemPlusSpecial 1405861E0)
	AT_SET_OPTION_STRENGTH = 160,	// 287
	AT_SET_OPTION_DEXTERITY = 161,	// 288
	AT_SET_OPTION_ENERGY = 162,	// 289
	AT_SET_OPTION_VITALITY = 163,
	AT_SET_OPTION_LEADERSHIP = 164,
	AT_SET_OPTION_MIN_ATTACK = 165,
	AT_SET_OPTION_MAX_ATTACK = 166,
	AT_SET_OPTION_MAGIC_RATE = 167,	// wizardry %
	AT_SET_OPTION_DAMAGE = 168,	// 280
	AT_SET_OPTION_ATTACK_RATE = 169,
	AT_SET_OPTION_DEFENSE = 170,
	AT_SET_OPTION_MAX_LIFE = 171,	// 285
	AT_SET_OPTION_MAX_MANA = 172,
	AT_SET_OPTION_MAX_AG = 173,
	AT_SET_OPTION_AG_VALUE = 174,
	AT_SET_OPTION_CRITICAL_RATE = 175,
	AT_SET_OPTION_CRITICAL_DAMAGE = 176,	// 284
	AT_SET_OPTION_EXCELLENT_RATE = 177,
	AT_SET_OPTION_EXCELLENT_DAMAGE = 178,	// 283
	AT_SET_OPTION_SKILL_DAMAGE = 179,	// 286
	AT_SET_OPTION_DOUBLE_DAMAGE = 180,
	AT_SET_OPTION_IGNORE_DEFENSE = 181,
	AT_SET_OPTION_SHIELD_DEFENSE = 182,
	AT_SET_OPTION_TWO_HAND_SWORD_DAMAGE = 183,
	AT_SET_OPTION_ALL_STATS = 184,	// 290
	AT_SET_OPTION_DEFENSE_2 = 185,	// 282
	AT_SET_OPTION_ATTACK = 186,
	AT_SET_OPTION_MAGIC = 187,	// 281
	AT_SET_OPTION_SKILL_ATTACK_BUFF = 188,	// Greater Damage %
	AT_SET_OPTION_SKILL_DEFENSE_BUFF = 189,	// Greater Defense %
	AT_SET_OPTION_SKILL_BLESS_BUFF = 190,
	AT_SET_OPTION_TRIPLE_DAMAGE = 191,
	AT_SET_OPTION_MAGIC_CURSE = 193,	// 291
	AT_SET_OPTION_SOLID_PROTECTION_ATTACK = 194,	// 302
	AT_SET_OPTION_SOLID_PROTECTION_LIFE = 195,
	AT_SET_OPTION_SOLID_PROTECTION_DEFENSE = 196,
	AT_SET_OPTION_DAMAGE_DECREASE = 292,	// flat (obj+268)
	AT_SET_OPTION_EXTRA_CRITICAL_RATE = 297,	// / 100
	AT_SET_OPTION_EXTRA_EXCELLENT_RATE = 298,
	AT_SET_OPTION_EXTRA_DOUBLE_RATE = 299,
	AT_SET_OPTION_EXTRA_ADDITIONAL_RATE = 300,
	AT_SET_OPTION_4TH_SKILL_DAMAGE = 294,	// minimum damage of the 4th tree skills
	AT_SET_OPTION_5TH_SKILL_DAMAGE = 301,	// minimum damage of the 5th tree skills
	AT_SET_OPTION_ELEMENTAL_BUFF = 303,	// value of the elf elemental attack / defense buffs (Improve / Enhancement)
	AT_SET_OPTION_HEAL = 305,
	AT_SET_OPTION_PARTY_HEAL = 306,
	AT_SET_OPTION_EXTRA_ATTACK = 307,
	AT_SET_OPTION_EXTRA_DEFENSE = 308,
};

typedef struct SETITEM_TYPEINFO
{
	BOOL IsLoad;	// 0
	int OptionIndex[MAX_SETITEM_OPTION_INDEX];	// 4
	int ChaosMixLevel[2];	// C

} SETITEM_TYPEINFO, * LPSETITEM_TYPEINFO;


typedef struct SETITEM_OPTIONINFO	// 50
{
	BOOL IsLoad;	// 0
	char Name[255];	// 4
	int SetOptionCount; // 104
	int SetOptionTable[OPTION_TABLE_SIZE][2];	// 108
	int SetOptionTableValue[OPTION_TABLE_SIZE][2];	// 138
	int SetExPOptionTable[2];	// 168
	int SetExPOptionTableValue[2];	// 170
	int SetFullOtionTable[FULL_OPTION_TABLE_SIZE];	// 178
	int SetFullOtionTableValue[FULL_OPTION_TABLE_SIZE];	// 18C
	int SetLegendaryOptionTable[LEGENDARY_OPTION_TABLE_SIZE];
	int SetLegendaryOptionTableValue[LEGENDARY_OPTION_TABLE_SIZE];
	BYTE RequireClass[MAX_TYPE_PLAYER];	// 1A0

} SETITEM_OPTIONINFO, * LPSETITEM_OPTIONINFO;

typedef struct SETITEM_DROPINFO
{
	BYTE  IsItemFound[MAX_TYPE_ITEMS];
	DWORD dwSectionDropRate[MAX_TYPE_ITEMS];
	DWORD TotalDropRate;

} SETITEM_DROPINFO, * LPSETITEM_DROPINFO;

class CSetItemOption
{

public:

	CSetItemOption();
	virtual ~CSetItemOption();

	BOOL LoadTypeInfo(LPSTR filename);
	BOOL LoadOptionInfo(LPSTR filename);
	BOOL IsSetItem(int itemnum);
	int GetOptionTableIndex(int itemnum, int setoption);
	LPSTR GetSetOptionName(int itemnum, int settype);
	LPSTR GetSetOptionName(int optionindex);
	int GetSetOption(int aIndex, int optionindex, int optablenum, int& op1, int& op2, int& opvalue1,int& opvalue2, int Class, int ChangeUp);
	int GetMaxSetOptionCount(int optionindex);
	int GetFullSetOption(int aIndex, int optionindex, int * op, int * opvalue, int Class, int ChangeUp);	// FULL_OPTION_TABLE_SIZE entries
	int GetLegendarySetOption(int aIndex, int optionindex, int * op, int * opvalue, int Class, int ChangeUp);	// LEGENDARY_OPTION_TABLE_SIZE entries
	int IsRequireClass(int optionindex, int Class, int ChangeUp);
	int CheckMixContition(int itemnum, int mixitemlevel);
	int MakeSetOption(int itemnum, int mixitemlevel);
	int GenRandomItemNum(int aIndex = -1, bool bMasteryInclude = false);	// dump 140637DD0
	int GenSetOption(int itemnum);
	int	LuckyItemGenSetOption(int itemnum, int * piAddSetOptRate);
	int GenSetOptionByTier(int itemnum, int iTier);	// dump 1406381F0

private:

	void MakeOption(int aIndex, int optionindex, BOOL bRequireClass, int iRawOption, int iRawValue, int & op, int & opvalue, bool bLegendary);
	int GetFormulaOptionValue(int aIndex, int iFormulaID, int optionindex);
	int GetLegendaryFormulaOptionValue(int aIndex, int iFormulaID);

	SETITEM_TYPEINFO m_SetItemTypeInfo[MAX_ITEMS];	// 4
	SETITEM_OPTIONINFO m_SetItemOptionInfo[MAX_SETITEM_OPTION];	// 28004
	SETITEM_DROPINFO m_SetItemDropInfo;
 
};

extern CSetItemOption gSetItemOption;

bool IsSetDropExcluded(int iType);	// dump 1406BE0A0 || 1406BE0C0: also the bound items of Common.ini AllowToGetBoundItemFromGround

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

