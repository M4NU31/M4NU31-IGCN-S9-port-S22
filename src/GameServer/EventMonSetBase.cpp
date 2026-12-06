//////////////////////////////////////////////////////////////////////
// EventMonSetBase.cpp
#include "stdafx.h"
#include "EventMonSetBase.h"
#include "user.h"
#include "MapClass.h"
#include "GameMain.h"
#include "MapServerManager.h"

CEventMonSetBase gEventMSetBase;

CEventMonSetBase::CEventMonSetBase()
{
}

CEventMonSetBase::~CEventMonSetBase()
{
}

void CEventMonSetBase::LoadScript(char *szFile)
{
	this->DeleteAllMonsters();

	this->m_mapMonsterData.clear();
	this->m_mapEventSpotData.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load fail (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MonsterSpawnEvent");
	int iTotalCount = 0;

	for (pugi::xml_node spot = main.child("Spot"); spot; spot = spot.next_sibling())
	{
		bool bEnable = spot.attribute("Enable").as_bool();

		if (bEnable == false)
		{
			continue;
		}

		// dump 1403EC717: StartDay 1, EndDay 31, DayOfWeek -1, StartHour 0, EndMinute 59 by default. The dump gives StartMinute
		// the default 23 and EndHour 0 (swapped defaults, dump bug): fixed to StartMinute 0 / EndHour 23
		int iStartDay = spot.attribute("StartDay").as_int(1);
		int iEndDay = spot.attribute("EndDay").as_int(31);
		int iDayOfWeek = spot.attribute("DayOfWeek").as_int(-1);
		int iStartHour = spot.attribute("StartHour").as_int(0);
		int iStartMinute = spot.attribute("StartMinute").as_int(0);
		int iEndHour = spot.attribute("EndHour").as_int(23);
		int iEndMinute = spot.attribute("EndMinute").as_int(59);

		for (pugi::xml_node spawn = spot.child("Spawn"); spawn; spawn = spawn.next_sibling())
		{
			WORD wType = spawn.attribute("Index").as_int();
			BYTE btMapNumber = spawn.attribute("MapNumber").as_int();
			BYTE btDis = spawn.attribute("Distance").as_int();
			BYTE btX = spawn.attribute("StartX").as_int();
			BYTE btY = spawn.attribute("StartY").as_int();
			BYTE btW = spawn.attribute("EndX").as_int();
			BYTE btH = spawn.attribute("EndY").as_int();
			BYTE btDir = spawn.attribute("Dir").as_int();
			BYTE btDoSpawn = FALSE;

			int iSpawnCount = spawn.attribute("Count").as_int();

			for (int i = 0; i < iSpawnCount; i++)
			{
				boost::shared_ptr<EVENT_MONSTER_POSITION> lpEventPos(new EVENT_MONSTER_POSITION);

				lpEventPos->m_StartDay = iStartDay;
				lpEventPos->m_EndDay = iEndDay;
				lpEventPos->m_StartHour = iStartHour;
				lpEventPos->m_EndHour = iEndHour;
				lpEventPos->m_DayOfWeek = iDayOfWeek;
				lpEventPos->m_StartMinute = iStartMinute;
				lpEventPos->m_EndMinute = iEndMinute;
				lpEventPos->m_Type = wType;
				lpEventPos->m_MapNumber = btMapNumber;
				lpEventPos->m_Dis = btDis;	// dump 1403ECA38: Distance (the port stored the map number)
				lpEventPos->m_X = btX;
				lpEventPos->m_Y = btY;
				lpEventPos->m_W = btW;
				lpEventPos->m_H = btH;
				lpEventPos->m_Dir = btDir;
				lpEventPos->m_DoSpawn = btDoSpawn;

				this->m_mapEventSpotData.insert(std::pair<int, boost::shared_ptr<EVENT_MONSTER_POSITION>>(iTotalCount, lpEventPos));
				iTotalCount++;
			}
		}
	}

	g_Log.Add("[Event Spawn] Load %d spots", this->m_mapEventSpotData.size());
}

// dump 1403ECCB0: day of month in StartDay..EndDay, DayOfWeek (-1 any), StartHour:StartMinute <= now < EndHour:EndMinute
void CEventMonSetBase::Run()
{
	SYSTEMTIME time;
	GetLocalTime(&time);

	int iNowMinute = time.wHour * 60 + time.wMinute;

	for (std::map<int, boost::shared_ptr<EVENT_MONSTER_POSITION>>::iterator It = this->m_mapEventSpotData.begin(); It != this->m_mapEventSpotData.end(); It++)
	{
		EVENT_MONSTER_POSITION * lpSpot = It->second.get();

		if (time.wDay >= lpSpot->m_StartDay && time.wDay <= lpSpot->m_EndDay &&
			(time.wDayOfWeek == lpSpot->m_DayOfWeek || lpSpot->m_DayOfWeek == 0xFF) &&
			iNowMinute >= lpSpot->m_StartHour * 60 + lpSpot->m_StartMinute && iNowMinute < lpSpot->m_EndHour * 60 + lpSpot->m_EndMinute)
		{
			if (lpSpot->m_DoSpawn == FALSE)
			{
				lpSpot->m_DoSpawn = TRUE;
				this->SpawnMonster(It->second);
			}
		}

		else
		{
			if (lpSpot->m_DoSpawn == TRUE)
			{
				// dump 1403ECDBD: out of the time the monsters of the spots with the same time (days, day of week, hours,
				// minutes) are deleted (gObjDel "CEventMonSetBase::Run")
				for (std::map<int, boost::shared_ptr<EVENT_MONSTER_DATA>>::iterator ItMon = this->m_mapMonsterData.begin(); ItMon != this->m_mapMonsterData.end(); )
				{
					EVENT_MONSTER_POSITION * lpMonSpot = ItMon->second->lpSpotData.get();

					if (lpMonSpot != NULL && lpMonSpot->m_StartDay == lpSpot->m_StartDay && lpMonSpot->m_EndDay == lpSpot->m_EndDay &&
						lpMonSpot->m_DayOfWeek == lpSpot->m_DayOfWeek && lpMonSpot->m_StartHour == lpSpot->m_StartHour &&
						lpMonSpot->m_EndHour == lpSpot->m_EndHour && lpMonSpot->m_StartMinute == lpSpot->m_StartMinute &&
						lpMonSpot->m_EndMinute == lpSpot->m_EndMinute)
					{
						gObjDel(ItMon->first);
						ItMon = this->m_mapMonsterData.erase(ItMon);
						continue;
					}

					ItMon++;
				}

				lpSpot->m_DoSpawn = FALSE;
			}
		}
	}
}

bool CEventMonSetBase::IsEventMonster(int iIndex)
{
	std::map<int, boost::shared_ptr<EVENT_MONSTER_DATA>>::iterator Iter = this->m_mapMonsterData.find(iIndex);

	if (Iter != this->m_mapMonsterData.end())
	{
		return true;
	}

	return false;
}

int CEventMonSetBase::GetDistance(int iIndex)
{
	std::map<int, boost::shared_ptr<EVENT_MONSTER_DATA>>::iterator Iter = this->m_mapMonsterData.find(iIndex);

	if (Iter == this->m_mapMonsterData.end())
	{
		return 0;
	}

	return Iter->second->lpSpotData->m_Dis;
}

void CEventMonSetBase::SpawnMonster(boost::shared_ptr<EVENT_MONSTER_POSITION> lpSpotData)
{
	if (lpSpotData == nullptr)
	{
		return;
	}

	if (g_MapServerManager.CheckMapCanMove(lpSpotData->m_MapNumber) == FALSE)
	{
		return;
	}

	int result = gObjAddMonster(lpSpotData->m_MapNumber);

	if (result == -1)
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return;
	}

	boost::shared_ptr<EVENT_MONSTER_DATA> lpMonsterData(new EVENT_MONSTER_DATA);

	lpMonsterData->iMonsterIndex = result;
	lpMonsterData->lpSpotData = lpSpotData;

	if (this->SetPosMonster(result, lpSpotData->m_MapNumber, lpSpotData->m_X, lpSpotData->m_Y, lpSpotData->m_W, lpSpotData->m_H, lpSpotData->m_Dir) == FALSE)
	{
		gObjDel(result);
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return;
	}

	gObjSetMonster(result, lpSpotData->m_Type);
	this->m_mapMonsterData.insert(std::pair<int, boost::shared_ptr<EVENT_MONSTER_DATA>>(result, lpMonsterData));

	g_Log.Add("[Event Spawn] Set Monster (%d) (%d) (%d)(%d)(%d)", result, lpSpotData->m_Type, gObj[result].MapNumber, gObj[result].X, gObj[result].Y);
}

void CEventMonSetBase::RegenMonster(int iIndex)
{
	if (this->IsEventMonster(iIndex) == false)
	{
		return;
	}

	std::map<int, boost::shared_ptr<EVENT_MONSTER_DATA>>::iterator Iter = this->m_mapMonsterData.find(iIndex);
	LPOBJ lpObj = &gObj[iIndex];

	if (Iter->second->lpSpotData->m_DoSpawn == FALSE)
	{
		g_Log.Add("[Event Spawn] End of Regen Time -> Delete Monster (%d)(%d) (%d)(%d)(%d)",
			iIndex, lpObj->Class, lpObj->MapNumber, lpObj->X, lpObj->Y);

		gObjDel(iIndex);
		this->m_mapMonsterData.erase(Iter);
		return;
	}

	if (this->GetBoxPosition(Iter->second->lpSpotData->m_MapNumber, Iter->second->lpSpotData->m_X,
		Iter->second->lpSpotData->m_Y, Iter->second->lpSpotData->m_W, Iter->second->lpSpotData->m_H,
		lpObj->X, lpObj->Y) == FALSE)
	{
		g_Log.Add("[Event Spawn] Failed to find empty space on map -> Delete Monster (%d)(%d) (%d)(%d)(%d)",
			iIndex, lpObj->Class, lpObj->MapNumber, lpObj->X, lpObj->Y);

		gObjDel(iIndex);
		this->m_mapMonsterData.erase(Iter);
		return;
	}

	lpObj->MTX = lpObj->X;
	lpObj->MTY = lpObj->Y;
	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->StartX = lpObj->X;
	lpObj->StartY = lpObj->Y;

	g_Log.Add("[Event Spawn] Regen Monster (%d)(%d) (%d)(%d)(%d)",
		iIndex, lpObj->Class, lpObj->MapNumber, lpObj->X, lpObj->Y);
}

void CEventMonSetBase::DeleteAllMonsters()
{
	for (std::map<int, boost::shared_ptr<EVENT_MONSTER_DATA>>::iterator It = this->m_mapMonsterData.begin(); It != this->m_mapMonsterData.end(); )
	{
		g_Log.Add("[Event Spawn] Delete Monster (%d)(%d) (%d)(%d)(%d)", It->first,
			gObj[It->first].Class, gObj[It->first].MapNumber, gObj[It->first].X, gObj[It->first].Y);

		gObjDel(It->first);
		It = this->m_mapMonsterData.erase(It);	// the erased iterator was incremented (port bug)
	}

	g_Log.Add("[Event Spawn] Delete All Monster");
}

int CEventMonSetBase::SetPosMonster(int aIndex, int nMapNumber, int nBeginX, int nBeginY, int nEndX, int nEndY, int nDir)
{
	if (!ObjectMaxRange(aIndex))
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	lpObj->m_PosNum = -1;
	lpObj->MapNumber = nMapNumber;
	this->GetBoxPosition(nMapNumber, nBeginX, nBeginY, nEndX, nEndY, lpObj->X, lpObj->Y);
	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;

	if (nDir == -1)
		lpObj->Dir = rand() % 8;
	else
		lpObj->Dir = nDir;

	lpObj->StartX = lpObj->X;
	lpObj->StartY = lpObj->Y;
	lpObj->DieRegen = 0;
	lpObj->MaxRegenTime = 0;

	return true;
}

BOOL CEventMonSetBase::GetBoxPosition(int mapnumber, int ax, int ay, int aw, int ah, short & mx, short & my)
{
	int count = 100;
	int w;
	int h;
	int tx;
	int ty;
	BYTE attr;

	while (count-- != 0)
	{
		w = aw - ax;
		h = ah - ay;

		__try
		{
			tx = ax + (rand() % w);
			ty = ay + (rand() % h);
		}
		__except (w = 1, h = 1, 1)
		{

		}

		attr = MapC[mapnumber].GetAttr(tx, ty);

		if (((attr & 1) != 1) && ((attr & 4) != 4) && ((attr & 8) != 8))
		{
			mx = tx;
			my = ty;
			return TRUE;
		}
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

