//////////////////////////////////////////////////////////////////////
// ConfusionStone.h
// S22 Alchemist skill 2090 Confusion Stone (dump CObjUseSkill::SkillAlchemistConfusionStone 1405A57B0, master skills 905 / 906
// MLS_SkillAlchemistConfusionStone 140525970 / MLS_SkillAlchemistConfusionStoneMastery 140525ED0,
// Skills\ConfusionStone.xml): the caster places the stone (monster 962) next to him for DisappearTime seconds; the stone
// keeps one monster of the map (MonsterIndex of the map) that respawns MonsterRegenTime seconds after it dies; the
// stone is only seen by the caster and his party (dump 140682AC0) and the EXP of its monsters follows GiveExpMode.
#ifndef CONFUSIONSTONE_H
#define CONFUSIONSTONE_H

#pragma once

#define CONFUSION_STONE_CLASS	962

enum CONFUSION_STONE_EXP_MODE
{
	CONFUSION_STONE_EXP_ANY = 0,
	CONFUSION_STONE_EXP_CASTER = 1,
	CONFUSION_STONE_EXP_PARTY = 2,
};

struct CONFUSION_STONE_INFO
{
	int iStone;	// object of the stone
	int iOwner;
	int iMonster;	// object of the monster kept by the stone, -1 none
	int iMonsterClass;
	int iRate;	// % of a respawn (caster formula 8/57, max 100)
	int iElement;	// pentagram element of the caster
	int iRegenTime;	// seconds, half of MonsterRegenTime for 905 / 906
	ULONGLONG i64EndTick;
	ULONGLONG i64NextSpawnTick;
	ULONGLONG i64DeadTick;	// the monster died, removed 2 seconds later
};

class CMagicInf;
struct OBJECTSTRUCT;

class CConfusionStone
{
public:
	CONFUSION_STONE_INFO * FindByMonster(int aIndex);
	CConfusionStone();
	virtual ~CConfusionStone();

	void Load(LPSTR szFile);

	bool UseSkill(int aIndex, CMagicInf * lpMagic);	// dump 1405A57B0, 140525970, 140525ED0
	void Run();	// every second: timeout (dump gObjSecondProc_2) and the monster of the stone
	void MonsterDie(OBJECTSTRUCT * lpMonster);	// dump gObjLifeCheck: next respawn of the stone
	bool IsVisible(OBJECTSTRUCT * lpViewer, OBJECTSTRUCT * lpObj);	// dump 140682AC0
	bool CanGetExp(OBJECTSTRUCT * lpMonster, OBJECTSTRUCT * lpObj);	// GiveExpMode
	int GetMapMonster(int iMapNumber);	// dump 14009E8D0, -1 the skill can't be used
	bool HasStone(int aIndex);	// dump obj+4996 valid (Off-Level 14053DEE0)

private:
	CONFUSION_STONE_INFO * FindByOwner(int aIndex);
	void Remove(CONFUSION_STONE_INFO & Info);
	void SpawnMonster(CONFUSION_STONE_INFO & Info);
	bool IsOwnerParty(int iOwner, int aIndex);

	int m_iDisappearTime;
	int m_iMonsterRegenTime;
	int m_iGiveExpMode;
	std::map<int, int> m_mapMonster;	// map -> monster
	std::vector<CONFUSION_STONE_INFO> m_vtStone;
};

extern CConfusionStone g_ConfusionStone;

#endif
