// InstanceSystem.h: instance maps of the instance server (ServerType 5), Webzen S12 InstanceSystem.cpp = dump InstanceObject /
// InstanceCounter / InstanceSystemMgr 14043CE50..14043F5xx, Data\InstanceSystem.xml.
// S22 numbers the instance maps 5000 + 1000 * (Type - 1) + index; the port keeps BYTE map numbers and uses the map slots
// INSTANCE_MAP_BASE..MAX_MAP_SLOT-1 of MapC, one per instance object. The client always gets the base map of the instance.
#ifndef INSTANCESYSTEM_H
#define INSTANCESYSTEM_H

#pragma once

#include <map>
#include <vector>
#include <string>
#include "MapClass.h"

enum
{
	EN_INSTANCE_CONTENTS_TYPE_NONE = 0,
	EN_INSTANCE_CONTENTS_TYPE_LABYRINTH = 1,
	EN_INSTANCE_CONTENTS_TYPE_4TH_QUEST = 2,
	EN_INSTANCE_CONTENTS_TYPE_GAION_1 = 3,
	EN_INSTANCE_CONTENTS_TYPE_GAION_2 = 4,
	EN_INSTANCE_CONTENTS_TYPE_GAION_3 = 5,
	EN_INSTANCE_CONTENTS_TYPE_GAION_4 = 6,
	EN_INSTANCE_CONTENTS_TYPE_5TH_QUEST = 7,
	EN_INSTANCE_CONTENTS_TYPE_END = 8,
};

enum
{
	EN_INSTANCE_STATE_NOT_USING = 0,
	EN_INSTANCE_STATE_RESERVED = 1,
	EN_INSTANCE_STATE_WAIT_OWNER_USER = 2,
	EN_INSTANCE_STATE_WAIT_USERS = 3,
	EN_INSTANCE_STATE_PLAYING = 4,
	EN_INSTANCE_STATE_END = 5,
	EN_INSTANCE_STATE_FREE_RESOURCE = 6,
};

enum
{
	EN_INSTANCE_ERROR_NONE = 0,
	EN_INSTANCE_ERROR_OUT_OF_RANGE_USER_INDEX = 1,
	EN_INSTANCE_ERROR_USER_NAME_IS_NULL = 2,
	EN_INSTANCE_ERROR_ALREADY_IN_MAP_USER = 3,
	EN_INSTANCE_ERROR_OUT_OF_RANGE_MONSTER_INDEX = 4,
	EN_INSTANCE_ERROR_ALREADY_IN_MAP_MONSTER_INDEX = 5,
	EN_INSTANCE_ERROR_INSTANCE_MAP_DATA_IS_NULL = 6,
	EN_INSTANCE_ERROR_INVALID_ATTR_SET_COORD_POINT = 7,
	EN_INSTANCE_ERROR_EXCEED_INSTANCE_OBJECT = 8,
	EN_INSTANCE_ERROR_EXCEED_INSTANCE_USER_COUNT = 9,
	EN_INSTANCE_ERROR_EXCEED_INSTANCE_MONSTER_COUNT = 10,
	EN_INSTANCE_ERROR_NOT_FOUND_INSTANCE_SYSTEM_INFO = 11,
	EN_INSTANCE_ERROR_LACK_OF_INSTANCE_OBJECT = 12,
};

enum
{
	EN_INSTANCE_REGIST_USER_FIND = 0,
	EN_INSTANCE_REGIST_USER_NOT_FIND = 1,
};

struct _INSTANCE_SYSTEM_INFO
{
	_INSTANCE_SYSTEM_INFO()
	{
		nContentsType = -1;
		nMapNumber = -1;
		nAvailableUser = 0;
		nAvailableMonster = 0;
	}

	int nContentsType;
	int nMapNumber;	// base map, also the map the client gets
	int nAvailableUser;
	int nAvailableMonster;
};

struct _INSTANCE_REG_LIST
{
	_INSTANCE_REG_LIST()
	{
		nInstanceIndex = -1;
		nContentsType = 0;
	}

	int nInstanceIndex;
	int nContentsType;
};

BOOL IsInstanceSystemServer();
int GetInstanceIndexFromMapNumber(int iMapNumber, int &nInstanceIdx);
int GetInstanceMapNumber(int nInstanceIdx);
BYTE GetClientMapNumber(int iMapNumber);	// instance map -> base map
// the S22 map number ranges of the instance contents (the port numbers the instances INSTANCE_MAP_BASE + slot)
bool IsLabyrinthInstanceMap(int iMapNumber);	// dump 140443010: 5000..5999
bool Is4thQuestInstanceMap(int iMapNumber);	// dump 140085260: 6000..6999
bool IsGaionInstanceMap(int iMapNumber);	// dump 1404DB140: 7000..10999 (Imperial Guardian)
bool Is5thQuestInstanceMap(int iMapNumber);	// dump 14009A260: 11000..11999
int GetInstanceContentsType(int iMapNumber);	// S22 map 5000 + 1000 * (Type - 1): EN_INSTANCE_CONTENTS_TYPE_NONE out of an instance

class InstanceObject
{
public:
	InstanceObject();
	virtual ~InstanceObject();

	void ClearInfo();

	void SetState(int nState) { this->m_nState = nState; }
	int GetState() { return this->m_nState; }

	int GetContentsType() { return this->m_nContentsType; }
	int GetBaseMapNumber() { return this->m_nBaseMapNumber; }

	int GetOwnerUserIndex() { return this->m_nOwnerIndex; }
	const char * GetOwnerUserName() { return this->m_szOwnerName; }

	WORD GetMaxUserCount() { return this->m_nMaxUserCount; }
	WORD GetMaxMonsterCount() { return this->m_nMaxMonsterCount; }

	int AddUserInfo(int nUserIndex, const char *szUserName);

	int AddMonsterInfo(int nMonsterIndex);

	int DeleteAllMonster();
	int DeleteAllMapItem();


	time_t GetAllocTime() { return this->m_tAllocTime; }

	int RegisterInstanceObject(int aIndex, const char *szName, int nContentsType, int nBaseMapNumber, WORD nAvailableUserCount, WORD nAvailableMonsterCount);
	void MakeInstanceMapInfo();
	DWORD GetCurrentUserCount() { return (DWORD)this->m_mapUserInfo.size(); }

	int m_nMapSlot;	// MapC index of this instance

private:
	int m_nState;
	int m_nContentsType;
	int m_nBaseMapNumber;
	int m_nOwnerIndex;
	char m_szOwnerName[MAX_ACCOUNT_LEN + 1];

	WORD m_nMaxUserCount;
	WORD m_nMaxMonsterCount;

	std::map<std::string, int> m_mapUserInfo;
	std::vector<int> m_vecMonsterInfo;
	time_t m_tAllocTime;
};

class InstanceSystemInfo
{
public:
	InstanceSystemInfo();
	virtual ~InstanceSystemInfo();

	void Load(const char *lpszFileName);

	int GetInstanceSystemInfo(int nContentsType, _INSTANCE_SYSTEM_INFO &stInstanceSystemInfo);

private:
	std::map<int, _INSTANCE_SYSTEM_INFO> m_mapInstanceSystemInfo;
};

extern InstanceSystemInfo g_InstanceSystemInfo;

// RTTI InstanceCounter (dump 14043E4C0 / 14043E630 / 14043E780, data 140D6E678): instance objects in use and the users / monsters
// reserved by them (the nAvailableUser / nAvailableMonster of each allocated instance), checked against the gObj limits
class InstanceCounter
{
public:
	InstanceCounter();

	int CheckAvailableInstanceCounter(int nRequestUser, int nRequestMonster);	// 0 or EN_INSTANCE_ERROR_EXCEED_* (8 / 9 / 10)
	void IncInstanceCounter(int nRequestUser, int nRequestMonster);
	void DecInstanceCounter(int nRequestUser, int nRequestMonster);
	int GetUsingInstanceObj();	// dump 14043E620

private:
	int m_nUsingInstanceObj;	// 140D6E678, at most 1000
	int m_nReservedUser;		// 140D6E67C
	int m_nReservedMonster;		// 140D6E680
};

extern InstanceCounter g_InstanceCounter;

class InstanceSystemMgr
{
public:
	InstanceSystemMgr();
	virtual ~InstanceSystemMgr();

	int RequestAllocInstanceResource(int aIndex, int nContentsType);
	int RequestFreeInstanceResource(int nInstanceIdx, int aIndex, int nContentsType);

	void StateSetInstanceMap();

	int FindRegistUser(const char *szName, int &nInstanceIndex, int nContentsType);
	int SearchInstanceIndex();

	void SetInstanceState(int nInstanceIndex, int nInstanceState);

	int AddInstanceMonster(int nInstanceIdx, int nMonsterIndex);
	void DeleteAllInstanceMonster(int nInstanceIdx);
	void DeleteAllInstanceMapItem(int nInstanceIdx);

	InstanceObject * GetInstanceObject(int nInstanceIdx);


private:
	CRITICAL_SECTION m_csInstanceSystem;
	InstanceObject m_cInstanceObject[MAX_INSTANCE_MAP];
	std::map<std::string, _INSTANCE_REG_LIST> m_mapRegisterList;
};

extern InstanceSystemMgr *g_InstanceSystemMgr;

#endif
