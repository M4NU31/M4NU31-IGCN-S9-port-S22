//////////////////////////////////////////////////////////////////////
// DoppelGangerPosInfo.h
// S22 Events\DoppelGanger\DoppelGanger_PositionInfo.xml (dump CDoppelGangerPosInfo 1403A5C10): the lane of each of the 4
// parties of a room (23 rectangles from the start to the magic circle) and its waiting zone
#ifndef DOPPELGANGER_POS_INFO_H
#define DOPPELGANGER_POS_INFO_H

#define MAX_DOPPELGANGER_PARTY			4
#define MAX_DOPPELGANGER_POS_INFO		23
#define MAX_DOPPELGANGER_COORDINATES	4

#pragma once

class CDoppelGangerPosInfo
{
public:
	CDoppelGangerPosInfo();
	virtual ~CDoppelGangerPosInfo();

	void	LoadDoppelgangerPosInfo(LPSTR lpFile);
	// Local SDK exposure of the load flag written by S22 sub_1403A5C10.
	bool IsLoaded() const
	{
		return this->m_bLoad != FALSE;
	}
	void	GetCenterPosition(int nParty, int nPosIndex, BYTE *btX, BYTE *btY);	// dump 1403A5FE0
	int		GetPosIndex(int nParty, BYTE btX, BYTE btY);	// dump 1403AA9B0, 0 outside the lane
	void	GetWaitingZone(int nParty, BYTE *btX1, BYTE *btY1, BYTE *btX2, BYTE *btY2);	// dump 1403A6080

private:
	BOOL	m_bLoad;
	BYTE	m_arPosInfo[MAX_DOPPELGANGER_PARTY][MAX_DOPPELGANGER_POS_INFO][MAX_DOPPELGANGER_COORDINATES];
	BYTE	m_arWaitingZone[MAX_DOPPELGANGER_PARTY][MAX_DOPPELGANGER_COORDINATES];
};

#endif
