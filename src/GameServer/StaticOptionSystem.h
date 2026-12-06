//////////////////////////////////////////////////////////////////////
// StaticOptionSystem.h
// S22 Plugins\ItemOptionSystem_Exc.xml (dump CStaticOptionSystem, object 1412D7980, loader 14033DB90, functions
// 14033D850..1403409B0): fixed options of the equipped items that meet the conditions of an <Items> row (level, excellent
// options, sockets, ancient, Fenrir type, legendary weapon options), of the equipped muuns (<Muun>, single or grouped) and of
// the socket items with enough seed spheres per element (<Socket>). The options use the same ids and the same effect table
// (PlayerData+73360, CExtendedOptionSystem::AddEffect 14009F1A0) as Plugins\ExtendedOptionSystem.xml.
#ifndef STATICOPTIONSYSTEM_H
#define STATICOPTIONSYSTEM_H

#pragma once

#include <vector>
#include <map>
#include <set>
#include <string>

#define MAX_STATIC_OPTION_TEXT	100	// dump +72, 100 x 40 bytes (eh vector constructor in 14033D9C0)
#define MAX_STATIC_OPTION_MUUN_SLOT	3	// dump 14033FA20: pMuunInventory 0..2

struct STATIC_OPTION_ITEM	// dump 56 bytes, <Items><Item>
{
	int iOptionIndex;	// +0
	double dOptionValue;	// +8
	double dOptionProbability;	// +16: n/10000
	short sAncient;	// +24: -1 any, 0 not ancient, > 0 ancient
	BYTE btExcellent;	// +26: minimum excellent option count
	BYTE btMinLevel;	// +27
	BYTE btSocketCount;	// +28
	WORD wBuffIndex;	// +30
	int iBuffValue;	// +32
	BYTE btBuffEffectType;	// +36
	int iBuffProbability;	// +40: n/10000, 10000 = permanent while worn (140340450)
	int iBuffDuration;	// +44
	BYTE btSpecialOpt;	// +48: Fenrir bits of CItem::m_NewOption (1 blue, 2 black, 4 gold)
	BYTE btLegendaryWeapon;	// +49: legendary weapon options needed (replaces every other condition)
};

struct STATIC_OPTION_MUUN	// dump 28 bytes, <Muun><Item>
{
	BYTE btMinLevel1;	// +0
	BYTE btMaxLevel1;	// +1
	int iOptionIndex;	// +4
	float fOptionValue;	// +8
	float fOptionProbability;	// +12
	bool bIsGrouped;	// +16: the muun of slot 0 needs the other two muuns
	WORD wType2;	// +18
	BYTE btMinLevel2;	// +20
	BYTE btMaxLevel2;	// +21
	WORD wType3;	// +22
	BYTE btMinLevel3;	// +24
	BYTE btMaxLevel3;	// +25
};

struct STATIC_OPTION_SOCKET	// dump 28 bytes, <Socket><Item>
{
	BYTE btMinLevel;	// +0: item level
	BYTE btMaxLevel;	// +1
	int iOptionIndex;	// +4
	float fOptionValue;	// +8
	float fOptionProbability;	// +12
	BYTE btSeedMinLevel;	// +16: sphere level of a counted seed
	BYTE btSeedMaxLevel;	// +17
	BYTE btSeedCount[8];	// +18: by seed type (1 fire, 2 water, 3 ice, 4 wind, 5 lightning, 6 earth), 0 = not required
};

struct STATIC_OPTION_TEXT	// dump 40 bytes, <OptionText><Text> (client tooltip, not read by the GameServer)
{
	std::string szTitle;	// +0
	BYTE btColorID;	// +32
};

struct OBJECTSTRUCT;
class CItem;

class CStaticOptionSystem
{
public:
	CStaticOptionSystem();
	virtual ~CStaticOptionSystem();

	bool Load(LPSTR szFile);	// dump 14033DB90
	bool IsEnable() { return this->m_bEnable; }	// byte_1412D7988
	int GetReduceEffectDuration() { return this->m_iReduceEffectDuration; }	// dword_1412D798C
	int GetReduceEffectMaxRate() { return this->m_iReduceEffectMaxRate; }	// dword_1412D7990

	void CalcStatOption(OBJECTSTRUCT * lpObj);	// dump 140340220 (CalcCharacter): option 33
	void CalcCharacter(OBJECTSTRUCT * lpObj);	// dump 14033FA20 (CalcCharacter): options of the items, muuns and socket items
	void ApplyItemBuffs(OBJECTSTRUCT * lpObj);	// dump 140340450: permanent buffs of the item options with BuffProbability 10000
	bool IsOneShotImmune(int iMonsterClass);	// dump 140340640: <OptionSettings><OneShotPVE ImmuneMonsters>

private:
	void Clear();
	bool CheckItem(OBJECTSTRUCT * lpObj, int iPos, STATIC_OPTION_ITEM * lpOption);	// dump 14033F8E0
	bool CheckSocket(CItem * lpItem, STATIC_OPTION_SOCKET * lpOption);	// dump 14033FA20 (socket part)
	bool CheckMuun(OBJECTSTRUCT * lpObj, int iSlot, STATIC_OPTION_MUUN * lpOption);	// dump 14033FA20 (muun part)
	void ReadImmuneMonsters(const char * szValue);

	bool m_bEnable;	// +8
	int m_iReduceEffectDuration;	// +12
	int m_iReduceEffectMaxRate;	// +16
	std::map<WORD, std::vector<STATIC_OPTION_ITEM> > m_mapItem;	// +24
	std::map<WORD, std::vector<STATIC_OPTION_MUUN> > m_mapMuun;	// +40
	std::map<WORD, std::vector<STATIC_OPTION_SOCKET> > m_mapSocket;	// +56
	STATIC_OPTION_TEXT m_OptionText[MAX_STATIC_OPTION_TEXT];	// +72
	bool m_bPrintRequirementNotice;	// +4072 (client side)
	BYTE m_btNoticeColorID;	// +4073
	std::vector<std::string> m_vtRequirementText;	// +4080
	std::vector<std::string> m_vtNoticeString;	// +4104
	std::set<int> m_setImmuneMonster;	// +4128 (unordered_set in the dump)
};

extern CStaticOptionSystem g_StaticOptionSystem;

// dump 1406BD840: excellent options of an item (m_NewOption bits 0..5 and the extra excellent options in the socket bytes 0..2)
int GetItemExcellentOptionCount(CItem * lpItem);
// dump 1406BD7B0: socket slots of an item (open or with a seed sphere)
int GetItemSocketSlotCount(CItem * lpItem);

#endif
