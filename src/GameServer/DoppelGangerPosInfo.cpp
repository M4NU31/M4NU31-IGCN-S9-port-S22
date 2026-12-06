//////////////////////////////////////////////////////////////////////
// DoppelGangerPosInfo.cpp
#include "stdafx.h"
#include "DoppelGangerPosInfo.h"
#include "TLog.h"
#include "user.h"

CDoppelGangerPosInfo::CDoppelGangerPosInfo(void)
{
	this->m_bLoad = FALSE;
	memset(this->m_arPosInfo, 0, sizeof(this->m_arPosInfo));
	memset(this->m_arWaitingZone, 0, sizeof(this->m_arWaitingZone));
}

CDoppelGangerPosInfo::~CDoppelGangerPosInfo(void)
{
}

// S22 IGC.GameServer_R_dump.exe sub_1403A5C10: original lane rectangles
// and waiting zones. Reload cannot retain coordinates from the previous file.
void CDoppelGangerPosInfo::LoadDoppelgangerPosInfo(LPSTR lpFile)
{
	this->m_bLoad = FALSE;
	memset(this->m_arPosInfo, 0, sizeof(this->m_arPosInfo));
	memset(this->m_arWaitingZone, 0, sizeof(this->m_arWaitingZone));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpFile);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", lpFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("DoppelGanger");

	for(pugi::xml_node party = main.child("PositionInfo").child("Party"); party; party = party.next_sibling())
	{
		int iParty = party.attribute("Number").as_int(0);

		if(iParty < 0 || iParty >= MAX_DOPPELGANGER_PARTY)
		{
			g_Log.MsgBox("Error: Wrong Party Number (%d) (%s)", iParty, lpFile);
			return;
		}

		int iPos = 0;

		for(pugi::xml_node pos = party.child("Pos"); pos && iPos < MAX_DOPPELGANGER_POS_INFO; pos = pos.next_sibling(), iPos++)
		{
			this->m_arPosInfo[iParty][iPos][0] = pos.attribute("StartX").as_int(0);
			this->m_arPosInfo[iParty][iPos][1] = pos.attribute("StartY").as_int(0);
			this->m_arPosInfo[iParty][iPos][2] = pos.attribute("EndX").as_int(0);
			this->m_arPosInfo[iParty][iPos][3] = pos.attribute("EndY").as_int(0);
		}
	}

	for(pugi::xml_node party = main.child("WaitingZones").child("Party"); party; party = party.next_sibling())
	{
		int iParty = party.attribute("Number").as_int(0);

		if(iParty < 0 || iParty >= MAX_DOPPELGANGER_PARTY)
		{
			g_Log.MsgBox("Error: Wrong Map Number (%d) (%s)", iParty, lpFile);
			return;
		}

		this->m_arWaitingZone[iParty][0] = party.attribute("StartX").as_int(0);
		this->m_arWaitingZone[iParty][1] = party.attribute("StartY").as_int(0);
		this->m_arWaitingZone[iParty][2] = party.attribute("EndX").as_int(0);
		this->m_arWaitingZone[iParty][3] = party.attribute("EndY").as_int(0);
	}

	this->m_bLoad = TRUE;
}

void CDoppelGangerPosInfo::GetCenterPosition(int nParty, int nPosIndex, BYTE *btX, BYTE *btY)
{
	if (nParty < 0 || nParty >= MAX_DOPPELGANGER_PARTY || nPosIndex < 0 || nPosIndex >= MAX_DOPPELGANGER_POS_INFO)
	{
		return;
	}

	BYTE * lpPos = this->m_arPosInfo[nParty][nPosIndex];

	*btX = lpPos[0] + ((BYTE)(lpPos[2] - lpPos[0]) >> 1);
	*btY = lpPos[1] + ((BYTE)(lpPos[3] - lpPos[1]) >> 1);
}

int CDoppelGangerPosInfo::GetPosIndex(int nParty, BYTE btX, BYTE btY)
{
	if (nParty < 0 || nParty >= MAX_DOPPELGANGER_PARTY)
	{
		return -1;
	}

	for (int i = 0; i < MAX_DOPPELGANGER_POS_INFO; i++)
	{
		BYTE * lpPos = this->m_arPosInfo[nParty][i];

		if (btX > lpPos[0] && btX <= lpPos[2] && btY > lpPos[1] && btY <= lpPos[3])
		{
			return i;
		}
	}

	return 0;
}

void CDoppelGangerPosInfo::GetWaitingZone(int nParty, BYTE *btX1, BYTE *btY1, BYTE *btX2, BYTE *btY2)
{
	if (nParty < 0 || nParty >= MAX_DOPPELGANGER_PARTY)
	{
		return;
	}

	*btX1 = this->m_arWaitingZone[nParty][0];
	*btY1 = this->m_arWaitingZone[nParty][1];
	*btX2 = this->m_arWaitingZone[nParty][2];
	*btY2 = this->m_arWaitingZone[nParty][3];
}
