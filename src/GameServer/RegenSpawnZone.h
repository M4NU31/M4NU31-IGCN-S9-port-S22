//////////////////////////////////////////////////////////////////////
// RegenSpawnZone.h
// Custom respawn locations after death, Data\RegenSpawnZone.xml (dump 140477960..140477F90)
#ifndef REGENSPAWNZONE_H
#define REGENSPAWNZONE_H

#pragma once

#include "MapClass.h"

#define MAX_REGEN_SPAWN_ZONE 15

struct REGEN_SPAWN_ZONE
{
	int iTargetMap;	// -1 same map
	BYTE btStartX;
	BYTE btEndX;
	BYTE btStartY;
	BYTE btEndY;
	bool bAllowSafeZone;
	int iRate;	// weight
};

struct REGEN_SPAWN_MAP
{
	bool bUsed;
	int iDieLocationRate;	// n/10000
	bool bDieLocationMsg;
	int iZoneCount;
	REGEN_SPAWN_ZONE Zone[MAX_REGEN_SPAWN_ZONE];
};

struct OBJECTSTRUCT;

class CRegenSpawnZone
{
public:
	CRegenSpawnZone();
	virtual ~CRegenSpawnZone();

	void Load(LPSTR szFile);
	bool IsRegenMap(int iMapNumber) { return iMapNumber >= 0 && iMapNumber < MAX_NUMBER_MAP && this->m_Map[iMapNumber].bUsed == true; }
	void SetRegenPosition(OBJECTSTRUCT * lpObj);	// dump gObjSetState

private:
	void SetTownPosition(OBJECTSTRUCT * lpObj);	// dump 140477F90

	REGEN_SPAWN_MAP m_Map[MAX_NUMBER_MAP];
};

extern CRegenSpawnZone g_RegenSpawnZone;

#endif
