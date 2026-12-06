//////////////////////////////////////////////////////////////////////
// StatMng.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
#ifndef STATMNG_H
#define STATMNG_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "MuLua.h"

// S22 (dump 140640750): one table per class (16, DW..Crusader) of the maximum fruit points by level, 1..MaxNormalLevel,
// from Scripts\Misc\FruitCalc.lua FruitAddStatCalc / FruitMinusStatCalc (Class, Prev, Level); the 9.5 had 500 fixed levels
// for three class groups
#define STAT_CLASS_COUNT	16

class CStatMng
{

public:

	CStatMng();
	virtual ~CStatMng();

	void Init();
	int GetMaxStat(int level, int Class);
	int GetMaxMinusStat(int iLevel, int iClass);

private:

	int CalcStat(const char * szFunction, int iClass, int iPrevStat, int iLevel);

	MULua m_Lua;	// Scripts\Misc\FruitCalc.lua
	std::vector<int> m_vtAddStatTable[STAT_CLASS_COUNT];	// dump +0x08
	std::vector<int> m_vtMinusStatTable[STAT_CLASS_COUNT];	// dump +0x88

};

extern CStatMng gStatMng;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

