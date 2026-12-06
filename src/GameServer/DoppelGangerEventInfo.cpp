//////////////////////////////////////////////////////////////////////
// DoppelGangerEventInfo.cpp
#include "stdafx.h"
#include "DoppelGangerEventInfo.h"
#include "TLog.h"
#include "configread.h"
#include "LargeRand.h"

// monster of each MonsterAttacksFirst attribute (dump 1403B08E0)
static const int g_DoppelGangerAttackFirstClass[MAX_DOPPELGANGER_ATTACK_FIRST] =
{
	533, 534, 535, 536, 537, 538, 539, 841, 842, 843, 844, 881, 882, 883, 961, 981
};

static const char * g_DoppelGangerAttackFirstName[MAX_DOPPELGANGER_ATTACK_FIRST] =
{
	"DG", "DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL", "RW", "SLA", "LW", "LM", "GC", "AC", "CR"
};

CDoppelGangerEventInfo::CDoppelGangerEventInfo(void)
{
	this->m_bLoad = false;
	this->m_iMinUserInParty = 5;
	this->m_iMinParty = 2;
	this->m_iAttackFirstRate = 0;
	this->m_iCJLCap = 0;
	memset(this->m_btAttackFirst, 0, sizeof(this->m_btAttackFirst));
	memset(this->m_EntryLevel, 0, sizeof(this->m_EntryLevel));
	memset(this->m_Schedule, 0, sizeof(this->m_Schedule));
}

CDoppelGangerEventInfo::~CDoppelGangerEventInfo(void)
{
}

static int DoppelGangerReadLevel(pugi::xml_node node, const char * szAttr)
{
	if (strcmp(node.attribute(szAttr).as_string(""), "MAX") == 0)
	{
		return g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;
	}

	return node.attribute(szAttr).as_int(0);
}

// S22 IGC.GameServer_R_dump.exe sub_1403A4010: same XML/schema and rates.
// Clear SDK arrays on reload as well as construction. The local name table
// maps LW881/LM882/GC883 as the supplied MonsterList and XML document them.
void CDoppelGangerEventInfo::LoadDoppelgangerEventInfo(LPSTR lpFile)
{
	this->m_bLoad = false;
	this->m_mapRoomInfo.clear();
	this->m_iCJLCap = 0;
	memset(this->m_Schedule, 0, sizeof(this->m_Schedule));
	memset(this->m_EntryLevel, 0, sizeof(this->m_EntryLevel));
	memset(this->m_btAttackFirst, 0, sizeof(this->m_btAttackFirst));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpFile);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", lpFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("DoppelGanger");

	this->m_iMinUserInParty = main.attribute("MinUserInParty").as_int(5);
	this->m_iMinParty = main.attribute("MinParty").as_int(2);

	if(this->m_iMinParty < 2 || this->m_iMinParty > 4)
	{
		g_Log.MsgBox("[DoppelGangerEventInfo] MinParty must be set in range of 2 and 4.");
		ExitProcess(1);
	}

	this->m_iCJLCap = main.attribute("CJLCap").as_int(0);

	pugi::xml_node attack_first = main.child("MonsterAttacksFirst");

	for(int i = 0; i < MAX_DOPPELGANGER_ATTACK_FIRST; i++)
	{
		this->m_btAttackFirst[i] = attack_first.attribute(g_DoppelGangerAttackFirstName[i]).as_bool(false);
	}

	this->m_iAttackFirstRate = attack_first.attribute("AttackFirstRate").as_int(0);

	for(pugi::xml_node room = main.child("Room"); room; room = room.next_sibling("Room"))
	{
		DOPPELGANGER_ROOM_INFO Info;
		memset(&Info, 0, sizeof(Info));

		Info.iNumber = room.attribute("Number").as_int(0);

		if(Info.iNumber < 0 || Info.iNumber >= MAX_DOPPELGANGER_ROOM)
		{
			g_Log.MsgBox("[DoppelGangerEventInfo] Wrong Room number in EntryLevel");
			ExitProcess(0);
		}

		Info.iRewardExp = room.attribute("RewardExp").as_int(0);

		pugi::xml_node monster = room.child("Monster");

		Info.fLevel = monster.attribute("LevelMultiplier").as_float(0.0f);
		Info.fHp = monster.attribute("HPMultiplier").as_float(0.0f);
		Info.fDamage = monster.attribute("DamageMultiplier").as_float(0.0f);
		Info.fDefense = monster.attribute("DefenseMultiplier").as_float(0.0f);

		pugi::xml_node interim = room.child("InterimChest");
		int iRateSum = 0;

		Info.iInterimSuccessRate = interim.attribute("SuccessRate").as_int(0);

		for(pugi::xml_node chest = interim.child("Chest"); chest; chest = chest.next_sibling())
		{
			int iNumber = chest.attribute("Number").as_int(0);

			if(iNumber >= 1 && iNumber <= MAX_DOPPELGANGER_INTERIM_CHEST)
			{
				Info.Interim[iNumber - 1].iBagID = chest.attribute("EventBagID").as_int(0);
				Info.Interim[iNumber - 1].iUseCount = chest.attribute("BagUseCount").as_int(0);
				Info.Interim[iNumber - 1].iRate = chest.attribute("Rate").as_int(0);
				iRateSum += Info.Interim[iNumber - 1].iRate;
			}
		}

		if(iRateSum != 1000000)
		{
			g_Log.MsgBox("[DoppelGangerEventInfo][Room %d] Sum of rates for InterimChest drop must be equal to 1000000.", Info.iNumber);
			ExitProcess(1);
		}

		iRateSum = 0;

		for(pugi::xml_node chest = room.child("FinalChest").child("Chest"); chest; chest = chest.next_sibling())
		{
			int iNumber = chest.attribute("Number").as_int(0);

			if(iNumber >= 1 && iNumber <= MAX_DOPPELGANGER_FINAL_CHEST)
			{
				Info.Final[iNumber - 1].iBagID = chest.attribute("EventBagID").as_int(0);
				Info.Final[iNumber - 1].iUseCount = chest.attribute("BagUseCount").as_int(0);
				Info.Final[iNumber - 1].iRate = chest.attribute("Rate").as_int(0);
				iRateSum += Info.Final[iNumber - 1].iRate;
			}
		}

		if(iRateSum != 1000000)
		{
			g_Log.MsgBox("[DoppelGangerEventInfo][Room %d] Sum of rates for InterimChest drop must be equal to 1000000.", Info.iNumber); // the dump repeats this text
			ExitProcess(1);
		}

		this->m_mapRoomInfo.insert(std::pair<int, DOPPELGANGER_ROOM_INFO>(Info.iNumber, Info));
	}

	for(pugi::xml_node room = main.child("EntryLevel").child("Room"); room; room = room.next_sibling())
	{
		int iNumber = room.attribute("Number").as_int(0);

		if(iNumber < 0 || iNumber >= MAX_DOPPELGANGER_ROOM)
		{
			g_Log.MsgBox("[DoppelGangerEventInfo] Wrong Room number in EntryLevel");
			ExitProcess(0);
		}

		this->m_EntryLevel[iNumber].iNumber = iNumber;
		this->m_EntryLevel[iNumber].iMinLevel = DoppelGangerReadLevel(room, "MinLevel");
		this->m_EntryLevel[iNumber].iMaxLevel = DoppelGangerReadLevel(room, "MaxLevel");
	}

	int iCount = 0;

	for(pugi::xml_node time = main.child("Schedule").child("Time"); time; time = time.next_sibling())
	{
		if(iCount >= MAX_DOPPELGANGER_SCHEDULE)
		{
			g_Log.MsgBox("[DoppelGangerEventInfo] Schedule max entires is 48");
			ExitProcess(0);
		}

		DOPPELGANGER_SCHEDULE* lpTime = &this->m_Schedule[iCount++];

		lpTime->bUsed = true;
		lpTime->iNotifyHour = time.attribute("NotifyHour").as_int(0);
		lpTime->iNotifyMin = time.attribute("NotifyMin").as_int(0);
		lpTime->iReadyHour = time.attribute("ReadyHour").as_int(0);
		lpTime->iReadyMin = time.attribute("ReadyMin").as_int(0);
		lpTime->iStartHour = time.attribute("StartHour").as_int(0);
		lpTime->iStartMin = time.attribute("StartMin").as_int(0);
	}

	g_Log.Add("Load Doppelganger EventInfo : %s", lpFile);
	this->m_bLoad = true;
}

const DOPPELGANGER_ROOM_INFO * CDoppelGangerEventInfo::GetRoomInfo(int iRoom)
{
	std::map<int, DOPPELGANGER_ROOM_INFO>::iterator It = this->m_mapRoomInfo.find(iRoom);

	return (It == this->m_mapRoomInfo.end()) ? NULL : &It->second;
}

// dump 1403A4F60: with CJLCap the characters at or over the cap go to the last room
int CDoppelGangerEventInfo::GetRoomByLevel(int iLevel, int iCJL)
{
	if (this->m_iCJLCap > 0 && iCJL >= this->m_iCJLCap)
	{
		return this->m_EntryLevel[MAX_DOPPELGANGER_ROOM - 1].iNumber;
	}

	for (int i = 0; i < MAX_DOPPELGANGER_ROOM; i++)
	{
		if (iLevel >= this->m_EntryLevel[i].iMinLevel && iLevel <= this->m_EntryLevel[i].iMaxLevel)
		{
			return this->m_EntryLevel[i].iNumber;
		}
	}

	return -1;
}

bool CDoppelGangerEventInfo::IsAttackFirst(int iClass)
{
	for (int i = 0; i < MAX_DOPPELGANGER_ATTACK_FIRST; i++)
	{
		if (g_DoppelGangerAttackFirstClass[i] == iClass)
		{
			return this->m_btAttackFirst[i] != 0;
		}
	}

	return false;
}

int CDoppelGangerEventInfo::GetInterimChest(int iRoom)
{
	const DOPPELGANGER_ROOM_INFO * lpInfo = this->GetRoomInfo(iRoom);

	if (lpInfo == NULL)
	{
		return 0;
	}

	int iRoll = 1 + GetLargeRand() % 1000000;
	int iSum = 0;

	for (int i = 0; i < MAX_DOPPELGANGER_INTERIM_CHEST; i++)
	{
		iSum += lpInfo->Interim[i].iRate;

		if (iRoll <= iSum)
		{
			return i;
		}
	}

	return 0;
}

int CDoppelGangerEventInfo::GetFinalChest(int iRoom)
{
	const DOPPELGANGER_ROOM_INFO * lpInfo = this->GetRoomInfo(iRoom);

	if (lpInfo == NULL)
	{
		return 0;
	}

	int iRoll = 1 + GetLargeRand() % 1000000;
	int iSum = 0;

	for (int i = 0; i < MAX_DOPPELGANGER_FINAL_CHEST; i++)
	{
		iSum += lpInfo->Final[i].iRate;

		if (iRoll <= iSum)
		{
			return i;
		}
	}

	return 0;
}
