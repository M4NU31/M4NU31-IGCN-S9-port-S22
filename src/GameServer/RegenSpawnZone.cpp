//////////////////////////////////////////////////////////////////////
// RegenSpawnZone.cpp
#include "stdafx.h"
#include "RegenSpawnZone.h"
#include "user.h"
#include "TLog.h"
#include "Lang.h"
#include "GameMain.h"

CRegenSpawnZone g_RegenSpawnZone;

CRegenSpawnZone::CRegenSpawnZone()
{
	memset(this->m_Map, 0, sizeof(this->m_Map));
}

CRegenSpawnZone::~CRegenSpawnZone()
{
}

void CRegenSpawnZone::Load(LPSTR szFile)
{
	memset(this->m_Map, 0, sizeof(this->m_Map));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[RegenDieZone] Script file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	for (pugi::xml_node map = file.child("RegenSpawnZone").child("Map"); map; map = map.next_sibling())
	{
		int iMapNumber = map.attribute("Number").as_int(-1);

		if (iMapNumber < 0 || iMapNumber >= MAX_NUMBER_MAP)
		{
			continue;
		}

		REGEN_SPAWN_MAP & Map = this->m_Map[iMapNumber];

		Map.bUsed = true;
		Map.iDieLocationRate = map.attribute("DieLocationRate").as_int(-1);
		Map.bDieLocationMsg = map.attribute("DieLocationMsg").as_bool(false);
		Map.iZoneCount = 0;

		for (pugi::xml_node zone = map.child("Zone"); zone && Map.iZoneCount < MAX_REGEN_SPAWN_ZONE; zone = zone.next_sibling())
		{
			REGEN_SPAWN_ZONE & Zone = Map.Zone[Map.iZoneCount++];

			Zone.iTargetMap = zone.attribute("TargetMapNumber").as_int(-1);

			if (Zone.iTargetMap >= MAX_NUMBER_MAP)
			{
				Zone.iTargetMap = -1;
			}

			Zone.btStartX = zone.attribute("StartX").as_int(-1);
			Zone.btEndX = zone.attribute("EndX").as_int(-1);
			Zone.btStartY = zone.attribute("StartY").as_int(-1);
			Zone.btEndY = zone.attribute("EndY").as_int(-1);
			Zone.bAllowSafeZone = zone.attribute("AllowSafeZone").as_bool(true);
			Zone.iRate = zone.attribute("Rate").as_int(-1);
		}
	}

	g_Log.Add("[RegenDieZone] %s loaded", szFile);
}

// S22 IGC.GameServer_R_dump.exe sub_140477F90: town of the class (Elf Noria, Summoner / Gun Crusher Elbeland, others Lorencia)
void CRegenSpawnZone::SetTownPosition(LPOBJ lpObj)
{
	int iMapNumber = MAP_INDEX_RORENCIA;

	if (lpObj->Class == CLASS_ELF)
	{
		iMapNumber = MAP_INDEX_NORIA;
	}
	else if (lpObj->Class == CLASS_SUMMONER || lpObj->Class == CLASS_GUNCRUSHER)
	{
		iMapNumber = MAP_INDEX_ELBELAND;
	}

	lpObj->MapNumber = iMapNumber;
	MapC[iMapNumber].GetMapPos(iMapNumber, lpObj->X, lpObj->Y);
}

void CRegenSpawnZone::SetRegenPosition(LPOBJ lpObj)
{
	int iMapNumber = lpObj->MapNumber;

	if (this->IsRegenMap(iMapNumber) == false)
	{
		return;
	}

	REGEN_SPAWN_MAP & Map = this->m_Map[iMapNumber];

	if (Map.iDieLocationRate > 0 && (rand() % 10000) + 1 <= Map.iDieLocationRate)	// stays where he died
	{
		if (Map.bDieLocationMsg == true)
		{
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,777));
		}

		return;
	}

	int iTotalRate = 0;

	for (int i = 0; i < Map.iZoneCount; i++)
	{
		if (Map.Zone[i].iRate > 0)
		{
			iTotalRate += Map.Zone[i].iRate;
		}
	}

	if (iTotalRate <= 0)
	{
		this->SetTownPosition(lpObj);
		return;
	}

	int iRoll = rand() % iTotalRate;
	REGEN_SPAWN_ZONE * lpZone = NULL;

	for (int i = 0; i < Map.iZoneCount; i++)
	{
		if (Map.Zone[i].iRate <= 0)
		{
			continue;
		}

		if (iRoll < Map.Zone[i].iRate)
		{
			lpZone = &Map.Zone[i];
			break;
		}

		iRoll -= Map.Zone[i].iRate;
	}

	if (lpZone == NULL)
	{
		this->SetTownPosition(lpObj);
		return;
	}

	int iTargetMap = lpZone->iTargetMap >= 0 ? lpZone->iTargetMap : iMapNumber;
	int iRangeX = lpZone->btEndX - lpZone->btStartX;
	int iRangeY = lpZone->btEndY - lpZone->btStartY;
	int x = 0;
	int y = 0;

	for (int i = 0; i < 20; i++)
	{
		x = iRangeX > 0 ? lpZone->btStartX + rand() % iRangeX : lpZone->btStartX;
		y = iRangeY > 0 ? lpZone->btStartY + rand() % iRangeY : lpZone->btStartY;

		BYTE btAttr = MapC[iTargetMap].GetAttr(x, y);

		if ((lpZone->bAllowSafeZone == true || (btAttr & 1) == 0) && (btAttr & 0x0E) == 0)
		{
			break;
		}
	}

	if (x <= 0 || y <= 0)
	{
		this->SetTownPosition(lpObj);
		return;
	}

	lpObj->MapNumber = iTargetMap;
	lpObj->X = x;
	lpObj->Y = y;
}
