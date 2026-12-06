//////////////////////////////////////////////////////////////////////
// BlessingBoxEvent.h
// Blessing Box event (dump CBlessingBoxEvent 1402C1A60..1402C3100, Events\BlessingBox.xml): a Blessing Box monster spawns on
// the configured maps (DataServer regen flag per server code); killing it gives its item bag and the Blessing of Experience
// skill (298), which casts the Blessing of Experience buff (377, EXP +EffectValue %) and, with Spread, passes the skill on.
// DataServer 7B:00..05 (IGC_BlessingBox*), client 02:2A skill use, 02:2B ranking -> C3:36, C3:12 skill result.
#ifndef BLESSINGBOXEVENT_H
#define BLESSINGBOXEVENT_H

#pragma once

#include <vector>
#include "prodef.h"
#include "MapClass.h"

#define BLESSINGBOX_SKILL		298
#define BLESSINGBOX_BUFF		377
#define BLESSINGBOX_EVENT_BANNER	22

struct BLESSINGBOX_SPAWN
{
	WORD wMapNumber;
	BYTE btStartX;
	BYTE btStartY;
	BYTE btEndX;
	BYTE btEndY;
	char btDir;	// -1 random
};

struct OBJECTSTRUCT;

class CBlessingBoxEvent
{
public:
	CBlessingBoxEvent();
	virtual ~CBlessingBoxEvent();

	void Load(LPSTR szFile);
	bool IsEnable() { return this->m_bEnable; }
	bool IsBlessingBoxMonster(int iClass) { return this->m_bEnable && iClass == this->m_iMonsterType; }
	bool IsBuffMap(int iMapNumber);	// dump 1402C30A0
	int GetEffectValue() { return this->m_iEffectValue; }

	void GDReqRegenInfo();	// TimerProcQueue timer 1002 with the DataServer connected, once (flag set here), dump 1402C3060 / 1402C2200
	bool IsRegenRequested() { return this->m_bRegenRequested; }	// dump dword_14129267C (only the constructor resets it)
	void DGAnsRegenInfo(LPBYTE aRecv);	// dump 1402C2250
	void GDReqUserInfo(int aIndex);	// at the character load, dump 1402C2340
	void DGAnsUserInfo(LPBYTE aRecv);	// dump 1402C23E0
	void DGAnsRanking(LPBYTE aRecv);	// dump 1402C25E0
	void OnCharacterLoad(int aIndex);	// banner + user info, dump 1402C26E0
	void MonsterDie(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpKiller);	// dump 1402C2DA0
	void CGReqUseSkill(BYTE * aRecv, int aIndex);	// 02:2A, dump 1402C2780
	void CGReqRanking(int aIndex);	// 02:2B, dump 1402C2AC0

private:
	int SpawnMonsters();	// dump 1402C2B10
	bool GiveSkill(int aIndex, bool bSpread, bool bLoaded);	// dump 1402C2E50
	void GDReqSaveRegen(BYTE btRegen);	// 7B:01
	void GDReqAddUser(int aIndex, bool bSpread);	// 7B:03
	void GDReqIncSpread(int aIndex);	// 7B:04
	void GCSendSkillResult(int aIndex, BYTE btResult);	// C3:12

	bool m_bLoaded;
	bool m_bEnable;
	bool m_bRegenRequested;
	int m_iMinLevel;
	int m_iMaxLevel;
	short m_sMinVipLevel;
	int m_iMinReset;
	int m_iMinGrandReset;
	bool m_bSpread;
	int m_iEffectValue;
	int m_iEffectTime;
	int m_iMapEnable[MAX_NUMBER_MAP];
	int m_iMonsterType;
	int m_iResetRegen;
	int m_iItemBagID;
	char m_cServerSpawn;	// ServerSpawnSet value of this server code, -1 none
	std::vector<BLESSINGBOX_SPAWN> m_vtSpawn;
};

extern CBlessingBoxEvent g_BlessingBoxEvent;

#endif
