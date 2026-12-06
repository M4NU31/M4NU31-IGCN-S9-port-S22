//////////////////////////////////////////////////////////////////////
// CustomBuffSystem.h
// S22 Plugins\CustomBuffSystem.xml (dump 1402D3F30 / 1402D4200 / 1402D4370, object 141293A10): by the level + master level
// (ApplicationType 0) or the resets (other) of the user, a range gives the damage increase against users / monsters, the
// defense and the life increase (percent), the Minimum Vitality buff (115) as its mark and the C1 FA:B6 packet
#ifndef CUSTOMBUFFSYSTEM_H
#define CUSTOMBUFFSYSTEM_H

#pragma once

#include <vector>
#include "prodef.h"

struct CUSTOM_BUFF_RANGE	// 24 bytes (dump vector entry)
{
	int iMin;	// 0
	int iMax;	// 4
	int iDmgIncPvP;	// 8: percent of the damage against users
	int iDmgIncPvE;	// C: percent of the damage against monsters
	int iDefInc;	// 10: percent of the defense
	int iHPInc;	// 14: percent of the maximum life
};

#pragma pack (1)
struct PMSG_CUSTOM_BUFF_INFO	// C1:FA:B6, GS -> client, 28 bytes (dump 1402D4370): the range of the user
{
	PBMSG_HEAD2 h;	// C1:FA:B6
	int iMin;	// 4
	int iMax;	// 8
	int iDmgIncPvP;	// C
	int iDmgIncPvE;	// 10
	int iDefInc;	// 14
	int iHPInc;	// 18
};
#pragma pack ()

class CCustomBuffSystem
{
public:

	CCustomBuffSystem();
	virtual ~CCustomBuffSystem();

	void Load(const char * szFile);
	void Apply(int aIndex);
	bool IsEnabled() { return this->m_bEnabled; }

private:

	void SendInfo(int aIndex, int iRange);

	bool m_bEnabled;	// dump +0
	int m_iApplicationType;	// dump +4: 0 level + master level, other resets
	std::vector<CUSTOM_BUFF_RANGE> m_vtRange;	// dump +8
};

extern CCustomBuffSystem g_CustomBuffSystem;

#endif
