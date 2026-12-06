//////////////////////////////////////////////////////////////////////
// MapPenalty.cpp
#include "stdafx.h"
#include "MapPenalty.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"

CMapPenalty g_MapPenalty;

CMapPenalty::CMapPenalty() : m_CalcLua(true), m_ExpLua(true)
{
	this->m_bEnable = false;
	memset(this->m_iPenaltyLevel, 0, sizeof(this->m_iPenaltyLevel));
}

CMapPenalty::~CMapPenalty()
{
}

void CMapPenalty::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	memset(this->m_iPenaltyLevel, 0, sizeof(this->m_iPenaltyLevel));

	this->m_CalcLua.DoFile(g_ConfigRead.GetPath("\\Scripts\\Character\\CalcCharacter.lua"));
	this->m_ExpLua.DoFile(g_ConfigRead.GetPath("\\Scripts\\Misc\\ExpCalc.lua"));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file!", szFile);
		g_Log.AddC(TColor::Red, "[ERROR] MapPenalty load failed: %s", szFile);
		return;
	}

	pugi::xml_node main = file.child("MapPenalty");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	for (pugi::xml_node map = main.child("Map"); map; map = map.next_sibling())
	{
		int iMapNumber = map.attribute("Number").as_int(-1);

		if (iMapNumber < 0 || iMapNumber >= MAX_NUMBER_MAP)
		{
			g_Log.MsgBox("[Map Penalty] Invalid MapNumber (%d)", iMapNumber);
			continue;
		}

		this->m_iPenaltyLevel[iMapNumber] = map.attribute("PenaltyLevel").as_int(0);
	}
}

int CMapPenalty::GetPenaltyLevel(int iMapNumber)
{
	if (this->m_bEnable == false || iMapNumber < 0 || iMapNumber >= MAX_NUMBER_MAP)
	{
		return 0;
	}

	return this->m_iPenaltyLevel[iMapNumber];
}

// S22 IGC.GameServer_R_dump.exe sub_14057BF00: damage input/output are signed64 for both main and companion callers.
INT64 CMapPenalty::CalcDamageFromUser(LPOBJ lpUser, LPOBJ lpMonster, INT64 iDamage)
{
	if (lpUser->Type != OBJ_USER || lpMonster->Type == OBJ_USER)
	{
		return iDamage;
	}

	int iUserLevel = lpUser->Level + lpUser->m_PlayerData->MasterLevel;
	int iPenaltyLevel = this->GetPenaltyLevel(lpUser->MapNumber);

	if (iUserLevel >= iPenaltyLevel)
	{
		return iDamage;
	}

	__int64 i64OutDamage = iDamage;

	// dump 14057BF9B: the user damage correction is obj+4980 (growth wings, CalcCharacter 1405839E8); the damage in and out is 64 bit
	this->m_CalcLua.Generic_Call("CalcPenaltyDamageFromUser", "iiiiiiil>l", iUserLevel, lpUser->MapNumber, lpUser->m_iDamageCorrection, iPenaltyLevel,
		lpMonster->Class, lpMonster->Level, lpMonster->m_iDamageCorrection, (__int64)iDamage, &i64OutDamage);

	return i64OutDamage;
}

// S22 IGC.GameServer_R_dump.exe sub_14057BFD0: damage input/output are signed64 for both main and companion callers.
INT64 CMapPenalty::CalcDamageFromMonster(LPOBJ lpMonster, LPOBJ lpUser, INT64 iDamage)
{
	if (lpUser->Type != OBJ_USER || lpMonster->Type == OBJ_USER)
	{
		return iDamage;
	}

	int iUserLevel = lpUser->Level + lpUser->m_PlayerData->MasterLevel;
	int iPenaltyLevel = this->GetPenaltyLevel(lpMonster->MapNumber);

	if (iUserLevel >= iPenaltyLevel)
	{
		return iDamage;
	}

	__int64 i64OutDamage = iDamage;

	// dump 14057C072: the user damage correction is obj+4980 (growth wings, CalcCharacter 1405839E8); the damage in and out is 64 bit
	this->m_CalcLua.Generic_Call("CalcPenaltyDamageFromMonster", "iiiiiiil>l", iUserLevel, lpUser->MapNumber, lpUser->m_iDamageCorrection, iPenaltyLevel,
		lpMonster->Class, lpMonster->Level, lpMonster->m_iDamageCorrection, (__int64)iDamage, &i64OutDamage);

	return i64OutDamage;
}

UINT64 CMapPenalty::CalcExp(LPOBJ lpUser, LPOBJ lpMonster, UINT64 iExp)
{
	int iPenaltyLevel = this->GetPenaltyLevel(lpUser->MapNumber);

	if (iPenaltyLevel <= 0)
	{
		return iExp;
	}

	int iExpRate = 100;

	this->m_ExpLua.Generic_Call("ExpPenaltyCalc", "iiiii>i", lpUser->MapNumber, lpUser->Level + lpUser->m_PlayerData->MasterLevel,
		lpMonster->Class, lpMonster->Level, iPenaltyLevel, &iExpRate);

	return iExp * iExpRate / 100;
}
