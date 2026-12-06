//////////////////////////////////////////////////////////////////////
// StatMng.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
#include "stdafx.h"
#include "StatMng.h"
#include "user.h"
#include "configread.h"

// GS-N 0.99.60T 0x004A4121
//	GS-N	1.00.18	JPN	0x004C1DD0	-	Completed

CStatMng gStatMng;

CStatMng::CStatMng() : m_Lua(true)
{
}

CStatMng::~CStatMng()
{
	return;
}

// one step of the table: the Lua function, or the 9.5 formula without FruitCalc.lua (same values: Gladiator / 700,
// Dark Lord / 500, the others / 400 every 10 levels)
int CStatMng::CalcStat(const char * szFunction, int iClass, int iPrevStat, int iLevel)
{
	int iStat = 0;

	if (this->m_Lua.Generic_Call(szFunction, "iii>i", iClass, iPrevStat, iLevel, &iStat) == true)
	{
		return iStat;
	}

	iStat = (iLevel == 0) ? 2 : iPrevStat;

	if (((iLevel + 1) % 10) == 0)
	{
		int iDiv = (iClass == CLASS_MAGUMSA) ? 700 : ((iClass == CLASS_DARKLORD) ? 500 : 400);

		iStat += 3 * (iLevel + 11) / iDiv + 2;
	}

	return iStat;
}

// dump 140640750: MaxNormalLevel + 1 values per class; the previous value goes on from class to class (the script restarts at
// level 0)
void CStatMng::Init()
{
	this->m_Lua.DoFile(g_ConfigRead.GetPath("\\Scripts\\Misc\\FruitCalc.lua"));

	int iLevelCount = g_ConfigRead.data.common.UserMaxLevel + 1;
	int iStat = 2;

	for (int iClass = 0; iClass < STAT_CLASS_COUNT; iClass++)
	{
		this->m_vtAddStatTable[iClass].assign(iLevelCount, 0);

		for (int iLevel = 0; iLevel < g_ConfigRead.data.common.UserMaxLevel; iLevel++)
		{
			iStat = this->CalcStat("FruitAddStatCalc", iClass, iStat, iLevel);
			this->m_vtAddStatTable[iClass][iLevel] = iStat;
		}
	}

	iStat = 2;

	for (int iClass = 0; iClass < STAT_CLASS_COUNT; iClass++)
	{
		this->m_vtMinusStatTable[iClass].assign(iLevelCount, 0);

		for (int iLevel = 0; iLevel < g_ConfigRead.data.common.UserMaxLevel; iLevel++)
		{
			iStat = this->CalcStat("FruitMinusStatCalc", iClass, iStat, iLevel);
			this->m_vtMinusStatTable[iClass][iLevel] = iStat;
		}
	}
}

// dump 140640920: level 1..MaxNormalLevel
int CStatMng::GetMaxStat(int level, int Class)
{
	if (level < 1 || level > g_ConfigRead.data.common.UserMaxLevel || Class < 0 || Class >= STAT_CLASS_COUNT ||
		level > (int)this->m_vtAddStatTable[Class].size())
	{
		return 0;
	}

	return this->m_vtAddStatTable[Class][level - 1];
}

// dump 140640950
int CStatMng::GetMaxMinusStat(int iLevel, int iClass)
{
	if (iLevel < 1 || iLevel > g_ConfigRead.data.common.UserMaxLevel || iClass < 0 || iClass >= STAT_CLASS_COUNT ||
		iLevel > (int)this->m_vtMinusStatTable[iClass].size())
	{
		return 0;
	}

	return this->m_vtMinusStatTable[iClass][iLevel - 1];
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

