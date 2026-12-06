//////////////////////////////////////////////////////////////////////
// DoppelGangerEventInfo.h
// S22 Events\DoppelGanger\DoppelGanger_EventInfo.xml (dump CDoppelGangerEventInfo 1403A4010..1403A4FC0): parties per room,
// monsters that attack first, schedule, entry level and monster multipliers / chests of the 7 rooms
#pragma once

#define MAX_DOPPELGANGER_ROOM			7
#define MAX_DOPPELGANGER_INTERIM_CHEST	3
#define MAX_DOPPELGANGER_FINAL_CHEST	6
#define MAX_DOPPELGANGER_SCHEDULE		48
#define MAX_DOPPELGANGER_ATTACK_FIRST	16

struct DOPPELGANGER_CHEST
{
	int iBagID;	// ItemBagScript.lua BAG_EVENT bag
	int iUseCount;
	int iRate;	// n/1000000, the rates of a chest list sum 1000000
};

struct DOPPELGANGER_ROOM_INFO
{
	int iNumber;
	float fLevel;
	float fHp;
	float fDamage;
	float fDefense;
	int iInterimSuccessRate;	// n/10000, else larvas
	DOPPELGANGER_CHEST Interim[MAX_DOPPELGANGER_INTERIM_CHEST];
	DOPPELGANGER_CHEST Final[MAX_DOPPELGANGER_FINAL_CHEST];
	int iRewardExp;
};

struct DOPPELGANGER_ENTRY_LEVEL
{
	int iNumber;
	int iMinLevel;
	int iMaxLevel;
};

struct DOPPELGANGER_SCHEDULE
{
	bool bUsed;
	int iNotifyHour;
	int iNotifyMin;
	int iReadyHour;
	int iReadyMin;
	int iStartHour;
	int iStartMin;
};

class CDoppelGangerEventInfo
{
public:
	CDoppelGangerEventInfo(void);
	virtual ~CDoppelGangerEventInfo(void);

	void LoadDoppelgangerEventInfo(LPSTR lpFile);

	const DOPPELGANGER_ROOM_INFO * GetRoomInfo(int iRoom);	// dump 1403A4C10
	int GetRoomByLevel(int iLevel, int iCJL);	// dump 1403A4F20 / 1403A4F60
	bool IsAttackFirst(int iClass);	// dump 1403A4FC0
	int GetInterimChest(int iRoom);	// dump 1403A4D80, the chest of a 1..1000000 roll
	int GetFinalChest(int iRoom);	// dump 1403A4E50

	int GetMinUserInParty() { return this->m_iMinUserInParty; }
	int GetMinParty() { return this->m_iMinParty; }
	int GetAttackFirstRate() { return this->m_iAttackFirstRate; }
	bool IsLoaded() { return this->m_bLoad; }

	DOPPELGANGER_SCHEDULE m_Schedule[MAX_DOPPELGANGER_SCHEDULE];

private:
	bool m_bLoad;
	int m_iMinUserInParty;
	int m_iMinParty;
	BYTE m_btAttackFirst[MAX_DOPPELGANGER_ATTACK_FIRST];
	int m_iAttackFirstRate;
	std::map<int, DOPPELGANGER_ROOM_INFO> m_mapRoomInfo;
	DOPPELGANGER_ENTRY_LEVEL m_EntryLevel[MAX_DOPPELGANGER_ROOM];
	int m_iCJLCap;
};
