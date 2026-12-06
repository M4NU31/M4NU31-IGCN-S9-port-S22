//////////////////////////////////////////////////////////////////////
// MonsterRegenSpanTime.cpp
#include "stdafx.h"
#include "MonsterRegenSpanTime.h"
#include "user.h"
#include "TLog.h"
#include "LargeRand.h"

CMonsterRegenSpanTime g_MonsterRegenSpanTime;

CMonsterRegenSpanTime::CMonsterRegenSpanTime()
{
}

CMonsterRegenSpanTime::~CMonsterRegenSpanTime()
{
}

// S22 IGC.GameServer_R_dump.exe sub_1400BFCE0..1400C0012: clear before parse,
// read every following sibling and keep the first occurrence of each class.
void CMonsterRegenSpanTime::Load(LPSTR szFile)
{
	#if(GAMESERVER_UPDATE>=2201)
	this->m_mapSpanTime.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file [%s]", szFile, res.description());
		return;
	}

	for (pugi::xml_node monster = file.child("MonsterRegenSpanTime").child("Monster"); monster; monster = monster.next_sibling())
	{
		int iClass = monster.attribute("Index").as_int(0);
		MONSTER_REGEN_SPAN_TIME SpanTime{};

		SpanTime.iMinHour = monster.attribute("RegenMinHour").as_int(0);
		SpanTime.iMinMinute = monster.attribute("RegenMinMinute").as_int(0);
		SpanTime.iMinSecond = monster.attribute("RegenMinSecond").as_int(0);
		SpanTime.iMaxHour = monster.attribute("RegenMaxHour").as_int(0);
		SpanTime.iMaxMinute = monster.attribute("RegenMaxMinute").as_int(0);
		SpanTime.iMaxSecond = monster.attribute("RegenMaxSecond").as_int(0);

		if (this->m_mapSpanTime.find(iClass) == this->m_mapSpanTime.end())
		{
			this->m_mapSpanTime[iClass] = SpanTime;
		}
	}

	g_Log.Add("[MonsterRegenSpanTime] %s file load OK", szFile);
	#endif
}

// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_1400C0020 and
// sub_1400C0060..1400C0171, called on death at 140672159..140672186.
// Keep the existing SDK RNG provider; express native 32-bit wrap without signed
// C++ overflow in range differences, component additions or millisecond conversion.
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14042B660/sub_140662A70/sub_140670B20/sub_140683D70: shared QWORD object-clock producer; native DWORD duration arithmetic is sign-extended only at its QWORD store.
void CMonsterRegenSpanTime::SetRegenTime(LPOBJ lpObj)
{
#if (GAMESERVER_UPDATE >= 2201)
	if (lpObj->Type != OBJ_MONSTER || lpObj->m_PosNum < 0)
	{
		return;
	}

	std::map<int, MONSTER_REGEN_SPAN_TIME>::iterator it = this->m_mapSpanTime.find(lpObj->Class);

	if (it == this->m_mapSpanTime.end())
	{
		return;
	}

	MONSTER_REGEN_SPAN_TIME* lpSpan = &it->second;
	DWORD dwHour = lpSpan->iMinHour;
	DWORD dwMinute = lpSpan->iMinMinute;
	DWORD dwSecond = lpSpan->iMinSecond;
	DWORD dwHourRange = (DWORD)lpSpan->iMaxHour - dwHour;
	DWORD dwMinuteRange = (DWORD)lpSpan->iMaxMinute - dwMinute;
	DWORD dwSecondRange = (DWORD)lpSpan->iMaxSecond - dwSecond;

	if (lpSpan->iMaxHour > lpSpan->iMinHour && dwHourRange <= INT_MAX)
	{
		dwHour += GetLargeRand() % (dwHourRange + 1);
	}

	if (lpSpan->iMaxMinute > lpSpan->iMinMinute && dwMinuteRange <= INT_MAX)
	{
		dwMinute += GetLargeRand() % (dwMinuteRange + 1);
	}

	if (lpSpan->iMaxSecond > lpSpan->iMinSecond && dwSecondRange <= INT_MAX)
	{
		dwSecond += GetLargeRand() % (dwSecondRange + 1);
	}

	lpObj->MaxRegenTime = (INT64)(int)(((dwHour * 60 + dwMinute) * 60 + dwSecond) * 1000);
#endif
}
