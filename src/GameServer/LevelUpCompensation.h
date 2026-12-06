//////////////////////////////////////////////////////////////////////
// LevelUpCompensation.h
// S22 level up compensation (dump CLevelUpCompensation 140347810..1403481D0): Data\Events\LevelUpCompensation.xml,
// items sent to the character Gremory Case when the total level (level + master level) reaches a Compensation
// Level inside its StartDate..EndDate window, for the enabled classes.
#ifndef LEVELUPCOMPENSATION_H
#define LEVELUPCOMPENSATION_H

#pragma once

#include <vector>

struct LEVELUP_COMPENSATION_ITEM
{
	BYTE btCat;
	WORD wIndex;
	BYTE btLevel;
	BYTE btDurability;
};

struct LEVELUP_COMPENSATION
{
	int iLevel;
	time_t tStart;
	time_t tEnd;
	BYTE btClass[16];
	std::vector<LEVELUP_COMPENSATION_ITEM> vtItem;
};

class CLevelUpCompensation
{
public:
	CLevelUpCompensation();
	virtual ~CLevelUpCompensation();

	void Load(LPSTR szFile);	// dump 1403478B0
	void LevelUp(int aIndex);	// dump 140347D10

private:
	bool m_bEnable;
	bool m_bIgnoreResets;	// 1: also after resets, 0: only at reset 0
	std::vector<LEVELUP_COMPENSATION> m_vtCompensation;
};

extern CLevelUpCompensation g_LevelUpCompensation;

#endif
