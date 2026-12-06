// ClassQuestZone.h: quest areas of the 4th / 5th class quests on the instance server (ServerType 5), dump C4thClassQuest
// 140082470..140085260 (4thClassQuest.cpp) and C5thClassQuest 1400973F0..14009A880, Data\4thQuestArea.xml / 5thQuestArea.xml.
// The normal servers send the user to the lobby gate (537 / 691); there the party asks for an area (client B1:34 / B1:36), gets
// an instance map of InstanceSystem.xml type 2 / 7 and starts the accepted ClassQuest.xml quest at the quest NPC (B1:33 / B1:3A).
// The kills of the quest jobs are counted by CQuestInfo; the area only ends the mission (kill condition or time).
#ifndef CLASSQUESTZONE_H
#define CLASSQUESTZONE_H

#pragma once

#include <map>
#include <vector>

class OBJECTSTRUCT;
typedef OBJECTSTRUCT * LPOBJ;

namespace pugi
{
	class xml_node;
}

#define CLASSQUEST_MAX_AREA_USER	5
#define CLASSQUEST_AREA_GATE_MAP	121	// map of the area gates

enum EN_CLASSQUEST_AREA_STATE
{
	CLASSQUEST_AREA_STANDBY = 0,	// the quest NPC waits
	CLASSQUEST_AREA_PLAYING = 1,
};

enum EN_CLASSQUEST_CONDITION
{
	CLASSQUEST_CONDITION_KILL = 1,	// SubType monster, Value kills
	CLASSQUEST_CONDITION_TIME = 2,	// Value seconds
};

enum EN_CLASSQUEST_RESULT	// client 55:33
{
	CLASSQUEST_RESULT_LEVEL = 1,
	CLASSQUEST_RESULT_INSTANCE = 2,
};

struct CLASSQUEST_SPAWN	// QuestData::Quest::MonsterSpawn::Spawn
{
	WORD wClass;
	BYTE btX;
	BYTE btY;
};

struct CLASSQUEST_DATA	// QuestData::Quest
{
	int iQuestIndex;
	int iConditionType;
	int iConditionSubType;
	int iConditionValue;
	int iConditionSubValue;
	std::vector<CLASSQUEST_SPAWN> vecSpawn;
};

struct CLASSQUEST_BALANCE	// MonsterBalance::Quest::Monster
{
	float fDamageMin;
	float fDamageMax;
	float fDefense;
};

struct CLASSQUEST_AREA	// 72 bytes in the dump
{
	int iInstanceIndex;	// -1 = free
	int iState;
	int iNpcTalkCount;	// users talking to the quest NPC (one at a time)
	int iQuestIndex;
	int iMapNumber;
	int iUser[CLASSQUEST_MAX_AREA_USER];	// [0] is the owner
	int iUserCount;
	ULONGLONG ui64TimeTick;	// 0 = no time limit
	INT64 i64RemainTime;	// ms
	int iKillCount;	// kills of the area condition
	bool bSkillFlag;	// monster skill element 0x2A: the boss uses its skill 6 next

	void Clear();
};

class CClassQuestZone
{
public:
	CClassQuestZone(int iContentsType, const char * szRootName, const char * szLogTag, int iNpcClass, BYTE btNpcX, BYTE btNpcY, int iMoveGate,
		int iAreaGate);
	virtual ~CClassQuestZone();

	bool Load(const char * szFileName);
	void CGReqMoveZone(int aIndex);	// B1:08 / B1:22
	void CGReqEnterArea(int aIndex);	// B1:34 / B1:36
	void CGReqStartQuest(int aIndex);	// B1:33 / B1:3A
	void CGSetQuestState(int aIndex, BYTE btQuestIndex);
	void Run();
	void MonsterDie(int aIndex, int iMonsterClass);
	void LeaveUser(int aIndex);
	bool IsQuestMap(int iMapNumber);
	bool NpcTalkBegin(LPOBJ lpNpc, LPOBJ lpObj);
	void NpcTalkEnd(int iNpcIndex);
	int GetMoveGate() { return this->m_iMoveGate; }
	int GetMinEnterLevel() { return this->m_iMinEnterLevel; }
	CLASSQUEST_AREA * GetMonsterArea(int iMonsterIndex);	// also gObjMonsterProcess (dump 140099C00)

protected:
	virtual bool LoadExtra(pugi::xml_node & Root) { return true; }
	virtual void OnStandby(CLASSQUEST_AREA * lpArea) {}
	virtual void OnPlaying(CLASSQUEST_AREA * lpArea) {}
	virtual bool IsKillTarget(CLASSQUEST_DATA * lpData, int iMonsterClass) = 0;	// the kills of this monster end the mission
	virtual int GetKillGoal(CLASSQUEST_DATA * lpData) = 0;

	CLASSQUEST_AREA * GetFreeArea();
	CLASSQUEST_AREA * GetUserArea(int aIndex);
	CLASSQUEST_DATA * GetQuestData(int iQuestIndex);
	void SetAreaState(CLASSQUEST_AREA * lpArea, int iState);
	void RegenNpc(CLASSQUEST_AREA * lpArea);
	void RegenQuestMonsters(CLASSQUEST_AREA * lpArea);
	void DeleteAllQuestMonsters(CLASSQUEST_AREA * lpArea);
	void RebalanceMonster(int iQuestIndex, int iMonsterIndex);
	void SendQuestTimeInfo(CLASSQUEST_AREA * lpArea, BYTE btStop);
	void SendResult(int aIndex, BYTE btResult);
	int GetUserLevel(LPOBJ lpObj);

	int m_iContentsType;
	char m_szRootName[16];	// Zone4thQuest / Zone5thQuest
	char m_szLogTag[16];
	int m_iNpcClass;
	BYTE m_btNpcX;
	BYTE m_btNpcY;
	int m_iMoveGate;	// lobby on the normal servers
	int m_iAreaGate;	// start position inside the area
	int m_iMinEnterLevel;
	std::map<int, CLASSQUEST_DATA> m_mapQuestData;
	std::map<int, std::map<int, CLASSQUEST_BALANCE> > m_mapBalance;
	std::vector<CLASSQUEST_AREA> m_vecArea;
};

class C4thClassQuest : public CClassQuestZone
{
public:
	C4thClassQuest();
	virtual ~C4thClassQuest();

	int GetCentSkillCount(LPOBJ lpMonster);	// dump 140084980
	void CentAttack(LPOBJ lpMonster);	// dump 140084A00
	void CentJump(LPOBJ lpMonster, int iTargetIndex);	// dump 140084A80
	void SetSkillFlag(int iMonsterIndex);	// dump 140084DB0

protected:
	virtual bool IsKillTarget(CLASSQUEST_DATA * lpData, int iMonsterClass);
	virtual int GetKillGoal(CLASSQUEST_DATA * lpData);
	bool GetBoxPosition(int iMapNumber, int iX1, int iY1, int iX2, int iY2, short & sX, short & sY);
};

class C5thClassQuest : public CClassQuestZone
{
public:
	C5thClassQuest();
	virtual ~C5thClassQuest();

	BYTE GetGiantType(LPOBJ lpObj);	// giant mount of the quest reward 208

protected:
	virtual bool LoadExtra(pugi::xml_node & Root);
	virtual void OnStandby(CLASSQUEST_AREA * lpArea);
	virtual void OnPlaying(CLASSQUEST_AREA * lpArea);
	virtual bool IsKillTarget(CLASSQUEST_DATA * lpData, int iMonsterClass);
	virtual int GetKillGoal(CLASSQUEST_DATA * lpData);

	int GetQuestBuff(int iQuestIndex);
	void SetUserBuff(CLASSQUEST_AREA * lpArea);
	void DelUserBuff(CLASSQUEST_AREA * lpArea);

	std::map<int, int> m_mapGiantRate;	// GiantTypeAwardRate: type, weight
};

extern C4thClassQuest g_4thClassQuest;
extern C5thClassQuest g_5thClassQuest;

#endif
