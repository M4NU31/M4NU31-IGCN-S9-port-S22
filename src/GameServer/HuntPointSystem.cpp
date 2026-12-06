//////////////////////////////////////////////////////////////////////
// HuntPointSystem.cpp
#include "stdafx.h"
#include "HuntPointSystem.h"
#include "ExtendedOptionSystem.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "EDSProtocol.h"
#include "SProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "giocp.h"
#include "BuffEffectSlot.h"
#include "ObjCalCharacter.h"
#include "NoticeSystem.h"
#include "MapClass.h"
#include "zzzitem.h"
#include <math.h>
#include <random>
#include <algorithm>

CHuntPointSystem g_HuntPointSystem;

static BYTE s_btNoticeRed[3] = { 255, 0, 0 };	// dump 140B1F9F0
static BYTE s_btNoticeWhite[3] = { 255, 255, 255 };	// dump 140B1F9F4
static BYTE s_btNoticeBattle[3] = { 255, 82, 59 };	// dump 1402CCDB0

#define HUNTPOINT_FORMULA_BASE		200000.0	// dump 140A747B0
#define HUNTPOINT_FORMULA_EXPONENT	0.6	// dump 140A74618

static void HuntPointReadList(const char * szText, std::vector<int> & vtOut, int iMax)
{
	std::string strText = szText;
	size_t iStart = 0;

	while (iStart <= strText.size() && (int)vtOut.size() < iMax)
	{
		size_t iEnd = strText.find(',', iStart);
		std::string strValue = strText.substr(iStart, iEnd == std::string::npos ? std::string::npos : iEnd - iStart);

		if (strValue.empty() == false)
		{
			vtOut.push_back(atoi(strValue.c_str()));
		}

		if (iEnd == std::string::npos)
		{
			break;
		}

		iStart = iEnd + 1;
	}
}

CHuntPointSystem::CHuntPointSystem()
{
	this->m_bFileLoad = false;
	this->m_bEnable = false;
	this->m_bBattleEnable = false;
	this->m_bBattleCommandSwitch = false;
	this->m_bItemQuestEnable = false;

	for (int i = 0; i < MAX_HUNTPOINT_MAP; i++)
	{
		this->m_sHuntMap[i] = -1;
		this->m_sMapBuff[i] = -1;
	}

	for (int i = 0; i < MAX_HUNTPOINT_GSCODE; i++)
	{
		this->m_sGSCodeActive[i] = -1;
	}

	this->m_ui64NextMapRotate = 0;
	this->m_iWeeklyResetDay = 0;
}

CHuntPointSystem::~CHuntPointSystem()
{
}

// S22 IGC.GameServer_R_dump.exe sub_1402C7BB0 (XML loading) and sub_1402C7A60 (reset/weekday).
// Wrap only the invalid Saturday result; preserve the original next-day scheduling cadence.
void CHuntPointSystem::Load(LPSTR szFile)
{
	this->m_bFileLoad = false;
	this->m_bEnable = false;
	this->m_bBattleEnable = false;
	this->m_bBattleCommandSwitch = false;
	this->m_bItemQuestEnable = false;
	this->m_vtArea.clear();
	this->m_vtCancelBuff.clear();
	this->m_vtBuff.clear();
	this->m_vtQuest.clear();
	this->m_mapText.clear();
	this->m_vtMaxDayMonster.clear();

	for (int i = 0; i < MAX_HUNTPOINT_GSCODE; i++)
	{
		this->m_sGSCodeActive[i] = -1;
	}

	for (int i = 0; i < MAX_HUNTPOINT_MAP; i++)
	{
		this->m_sHuntMap[i] = -1;
		this->m_sMapBuff[i] = -1;
	}

	// S22 sub_1402C7A60 stores wDayOfWeek + 1; wrap the Saturday result into the valid weekday range without changing its cadence.
	SYSTEMTIME st;
	GetLocalTime(&st);
	this->m_iWeeklyResetDay = (st.wDayOfWeek + 1) % 7;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	this->m_bFileLoad = true;

	pugi::xml_node main = file.child("HuntPointSystem");
	this->m_bEnable = main.attribute("Enabled").as_bool(false);

	pugi::xml_node general = main.child("General");

	std::vector<int> vtList;
	HuntPointReadList(general.attribute("GSCodeActive").as_string(""), vtList, MAX_HUNTPOINT_GSCODE);

	for (int i = 0; i < (int)vtList.size(); i++)
	{
		this->m_sGSCodeActive[i] = vtList[i];
	}

	this->m_iMonsterDivInactive = general.attribute("MonsterDivInactive").as_int(0);
	this->m_iMonsterDivActive = general.attribute("MonsterDivActive").as_int(0);
	this->m_iBuffRaffleDiv = general.attribute("BuffRaffleDiv").as_int(0);
	this->m_fBuffPercentSubAdd = general.attribute("BuffPercentSubAdd").as_float(0.0f);
	this->m_iBuffRaffleAfterMaxMonster = general.attribute("BuffRaffleAfterMaxMonster").as_int(0);
	this->m_iStarterHuntPoint = general.attribute("StarterhuntPoint").as_int(0);
	this->m_bResetWeekly = general.attribute("ResetWeekly").as_bool(true);

	HuntPointReadList(general.attribute("MaxDayMonsterPerVip").as_string(""), this->m_vtMaxDayMonster, 300);

	this->m_iWeekMonsterCount = general.attribute("WeekMonsterCount").as_int(0);
	this->m_iWeekTransformPercent = general.attribute("WeekTransformPercent").as_int(0);

	vtList.clear();
	HuntPointReadList(general.attribute("HuntPointMaps").as_string(""), vtList, MAX_HUNTPOINT_MAP);

	for (int i = 0; i < (int)vtList.size(); i++)
	{
		if (vtList[i] >= 0 && vtList[i] < MAX_HUNTPOINT_MAP && MapNumberCheck(vtList[i]) == TRUE)
		{
			this->m_sHuntMap[vtList[i]] = 1;
		}
	}

	this->m_iAttMapTime = general.attribute("AttMapTime").as_int(0);

	for (pugi::xml_node buff = main.child("BuffSettings").child("Buff"); buff; buff = buff.next_sibling())
	{
		HUNTPOINT_BUFF_INFO Buff;

		Buff.wId = buff.attribute("Id").as_int(0);
		Buff.bEnable = buff.attribute("Enabled").as_bool(false);
		Buff.bAllowUp = buff.attribute("AllowUp").as_bool(false);
		Buff.strName = buff.attribute("Name").as_string("");
		Buff.iHuntDiv = buff.attribute("HuntDiv").as_int(0);
		Buff.iMax = buff.attribute("Max").as_int(0);
		Buff.bIsPercent = buff.attribute("IsPercent").as_bool(false);
		Buff.iMinWorkPercent = buff.attribute("MinWorkPercent").as_int(0); // the dump reads it with as_bool (any value -> 1)
		Buff.iMinLevel = buff.attribute("MinLevel").as_int(0);
		Buff.iMinMasterLevel = buff.attribute("MinMasterLevel").as_int(0);
		Buff.iMinReset = buff.attribute("MinReset").as_int(0);
		Buff.iMinMasterReset = buff.attribute("MinMasterReset").as_int(0);

		this->m_vtBuff.push_back(Buff);
	}

	pugi::xml_node battle = main.child("Battle");
	this->m_bBattleEnable = battle.attribute("Enabled").as_bool(false);

	pugi::xml_node battle_general = battle.child("General");
	this->m_bBattleCommandSwitch = battle_general.attribute("CommandSwitch").as_bool(false);
	this->m_iBattleMinLevel = battle_general.attribute("MinLevel").as_int(0);
	this->m_iBattleMinMasterLevel = battle_general.attribute("MinMasterLevel").as_int(0);
	this->m_iBattleMinReset = battle_general.attribute("MinReset").as_int(0);
	this->m_iBattleMinMasterReset = battle_general.attribute("MinMasterReset").as_int(0);
	this->m_iBattleMinHunts = battle_general.attribute("MinHunts").as_int(0);
	this->m_iBattleRenew = battle_general.attribute("RenewBattle").as_int(0);
	this->m_iBattleInvisibleTime = battle_general.attribute("InvisibleTime").as_int(0);
	this->m_iBattleRemovePkTime = battle_general.attribute("RemovePkTime").as_int(0);
	this->m_iBattleRemoveTime = battle_general.attribute("RemoveTime").as_int(0);
	this->m_iBattleDeathHuntPercent = battle_general.attribute("DeathHuntPercent").as_int(0);
	this->m_iBattleExitHuntPercent = battle_general.attribute("ExitHuntPercent").as_int(0);
	this->m_iBattleReceiveInactivePercent = battle_general.attribute("ReceiveInactivePercent").as_int(0);
	this->m_iBattleBuffPercent = battle_general.attribute("BuffPercent").as_int(0);
	this->m_bBattleAllowSameGuild = battle_general.attribute("AllowSameGuildBattle").as_bool(false);

	vtList.clear();
	HuntPointReadList(battle_general.attribute("CancelBuffList").as_string(""), vtList, 1000);

	for (int i = 0; i < (int)vtList.size(); i++)
	{
		this->m_vtCancelBuff.push_back(vtList[i]);
	}

	for (pugi::xml_node area = battle.child("AreasSettings").child("Area"); area; area = area.next_sibling())
	{
		HUNTPOINT_AREA Area;

		Area.btId = area.attribute("Id").as_int(0);
		Area.btMap = area.attribute("Map").as_int(0);
		Area.btX1 = area.attribute("X1").as_int(0);
		Area.btX2 = area.attribute("X2").as_int(0);
		Area.btY1 = area.attribute("Y1").as_int(0);
		Area.btY2 = area.attribute("Y2").as_int(0);

		this->m_vtArea.push_back(Area);
	}

	pugi::xml_node item_quest = main.child("ItemQuest");
	this->m_bItemQuestEnable = item_quest.attribute("Enabled").as_bool(false);
	this->m_iItemQuestMaxBuffs = item_quest.attribute("MaxBuffs").as_int(0);

	for (pugi::xml_node item = item_quest.child("List").child("Item"); item; item = item.next_sibling())
	{
		HUNTPOINT_QUEST_INFO Quest;

		Quest.iId = item.attribute("Id").as_int(0);
		Quest.iMinReset = item.attribute("MinReset").as_int(0);
		strncpy(Quest.szName, item.attribute("Name").as_string(""), sizeof(Quest.szName) - 1);

		vtList.clear();
		HuntPointReadList(item.attribute("Items").as_string(""), vtList, MAX_HUNTPOINT_QUEST_ITEM);

		for (int i = 0; i < (int)vtList.size(); i++)
		{
			Quest.wItems[i] = vtList[i];

			if (vtList[i] != 0)
			{
				Quest.iItemCount++;
			}
		}

		for (pugi::xml_node point = item.child("Points").child("Point"); point; point = point.next_sibling())
		{
			HUNTPOINT_QUEST_POINT Point;

			Point.wBuffId = point.attribute("Id").as_int(0);
			Point.iReward = point.attribute("Reward").as_int(0);

			Quest.vtPoints.push_back(Point);
		}

		if (Quest.iId < 0 || Quest.iId >= MAX_HUNTPOINT_QUEST)
		{
			g_Log.MsgBox("[HuntPointSystem] Wrong ItemQuest Id %d (0..%d)", Quest.iId, MAX_HUNTPOINT_QUEST - 1);
			continue;
		}

		this->m_vtQuest.push_back(Quest);
	}

	for (pugi::xml_node text = main.child("Language").child("Text"); text; text = text.next_sibling())
	{
		this->m_mapText[text.attribute("Id").as_int(0)] = text.attribute("Text").as_string("");
	}

	this->AssignMapBuffs();
}

bool CHuntPointSystem::IsActiveServer()	// dump 1402CE3C0
{
	for (int i = 0; i < MAX_HUNTPOINT_GSCODE; i++)
	{
		if (this->m_sGSCodeActive[i] == g_ConfigRead.server.GetGameServerCode())
		{
			return true;
		}
	}

	return false;
}

const char * CHuntPointSystem::GetText(int iId)	// dump 1402CA190
{
	std::map<int, std::string>::iterator It = this->m_mapText.find(iId);

	if (It == this->m_mapText.end())
	{
		return "NULL";
	}

	return It->second.c_str();
}

HUNTPOINT_BUFF_INFO * CHuntPointSystem::GetBuffInfo(int iBuffId)	// dump 1402CB860 (copies the entry)
{
	for (std::vector<HUNTPOINT_BUFF_INFO>::iterator It = this->m_vtBuff.begin(); It != this->m_vtBuff.end(); It++)
	{
		if (It->wId == iBuffId)
		{
			return &(*It);
		}
	}

	return NULL;
}

HUNTPOINT_QUEST_INFO * CHuntPointSystem::GetQuestInfo(char * szName)	// dump 1402CCA10
{
	for (std::vector<HUNTPOINT_QUEST_INFO>::iterator It = this->m_vtQuest.begin(); It != this->m_vtQuest.end(); It++)
	{
		if (_stricmp(It->szName, szName) == 0)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 1402CA9F0 / 1402D4420 / 1402CBE20: effect = (HuntPoints * percent / 100 / 200000) ^ 0.6 * 200000 * 0.5 / HuntDiv, up to Max
int CHuntPointSystem::GetBuffValue(int iHuntPoint, double dPercent, HUNTPOINT_BUFF_INFO * lpBuff)
{
	if (lpBuff->iHuntDiv == 0)
	{
		return 0;
	}

	double dBase = pow((double)iHuntPoint * dPercent / 100.0 / HUNTPOINT_FORMULA_BASE, HUNTPOINT_FORMULA_EXPONENT);
	int iValue = (int)floor(dBase * HUNTPOINT_FORMULA_BASE * 0.5 / (double)lpBuff->iHuntDiv);

	if (iValue > lpBuff->iMax)
	{
		iValue = lpBuff->iMax;
	}

	return iValue;
}

double CHuntPointSystem::GetQuestBonus(OBJECTSTRUCT * lpObj, int iBuffId)	// dump 1402CBDD0
{
	std::vector<HUNTPOINT_BUFF_PERCENT> & vtQuest = lpObj->m_PlayerData->m_HuntPoint.vtQuestBonus;

	for (int i = 0; i < (int)vtQuest.size(); i++)
	{
		if (vtQuest[i].iId == iBuffId)
		{
			return vtQuest[i].dValue;
		}
	}

	return 0.0;
}

// the dump indexes MaxDayMonsterPerVip with VipType + 1 (-1 = no VIP); the port VipType 0 = no VIP, the last value
// is used for the types after the list (the dump reads after the array)
int CHuntPointSystem::GetMaxDayMonster(OBJECTSTRUCT * lpObj)
{
	if (this->m_vtMaxDayMonster.empty() == true)
	{
		return 0;
	}

	int iVipType = lpObj->m_PlayerData->VipType;

	if (iVipType >= (int)this->m_vtMaxDayMonster.size())
	{
		iVipType = this->m_vtMaxDayMonster.size() - 1;
	}

	return this->m_vtMaxDayMonster[iVipType];
}

int CHuntPointSystem::FindInventoryItem(int aIndex, WORD wItem)	// dump 1402CA1D0: the item +15 in the inventory, 0 = none
{
	LPOBJ lpObj = &gObj[aIndex];

	for (int i = INVENTORY_BAG_START; i < INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_Type == wItem && lpObj->pInventory[i].m_Level == 15)
		{
			return i;
		}
	}

	return 0;
}

void CHuntPointSystem::SendNotice(int aIndex, const char * szMsg, BYTE * btRGB)	// dump 14040A010, FA:10 type 2
{
	g_NoticeSystem.SendColorNotice(aIndex, (LPSTR)szMsg, btRGB);
}

// dump 1402CA250: "|<id>=<value>|<id>=<value>|..." (IGC_HuntPoint.Buffs / Quest)
void CHuntPointSystem::ParseBuffString(const char * szText, std::vector<HUNTPOINT_BUFF_PERCENT> & vtOut)
{
	vtOut.clear();

	const char * p = szText;

	while (p != NULL && *p != 0)
	{
		const char * pStart = strchr(p, '|');

		if (pStart == NULL)
		{
			break;
		}

		const char * pEnd = strchr(pStart + 1, '|');

		if (pEnd == NULL)
		{
			break;
		}

		std::string strEntry(pStart + 1, pEnd - pStart - 1);
		size_t iPos = strEntry.find('=');

		HUNTPOINT_BUFF_PERCENT Entry;
		Entry.iId = atoi(strEntry.substr(0, iPos).c_str());
		Entry.dValue = iPos == std::string::npos ? 0.0 : atof(strEntry.substr(iPos + 1).c_str());
		vtOut.push_back(Entry);

		p = pEnd + 1;
	}
}

void CHuntPointSystem::MakeBuffString(std::vector<HUNTPOINT_BUFF_PERCENT> & vtIn, char * szOut, int iSize)	// dump 1402CA900
{
	std::string strText;
	char szEntry[64];

	for (int i = 0; i < (int)vtIn.size(); i++)
	{
		sprintf_s(szEntry, "|%d=%0.1f|", vtIn[i].iId, vtIn[i].dValue);
		strText += szEntry;
	}

	strncpy_s(szOut, iSize, strText.c_str(), _TRUNCATE);
}

// dump 1402CAF90: every hunt map gets one of the enabled buffs (shuffled, repeated when there are more maps than buffs)
void CHuntPointSystem::AssignMapBuffs()
{
	for (int i = 0; i < MAX_HUNTPOINT_MAP; i++)
	{
		this->m_sMapBuff[i] = -1;
	}

	// the dump does not set the next rotation when a list is empty (reassigned every second)
	this->m_ui64NextMapRotate = GetTickCount64() + 3600000ULL * this->m_iAttMapTime;

	std::vector<int> vtMap;

	for (int i = 0; i < MAX_HUNTPOINT_MAP; i++)
	{
		if (this->m_sHuntMap[i] >= 0)
		{
			vtMap.push_back(i);
		}
	}

	if (vtMap.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[HuntPointSystem] Enabled map size is zero!");
		return;
	}

	std::vector<short> vtBuff;

	for (int i = 0; i < (int)this->m_vtBuff.size(); i++)
	{
		if (this->m_vtBuff[i].bEnable == true)
		{
			vtBuff.push_back(this->m_vtBuff[i].wId);
		}
	}

	if (vtBuff.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[HuntPointSystem] Enabled Buff size is zero!");
		return;
	}

	std::random_device rd;
	std::mt19937 gen(rd());
	std::shuffle(vtBuff.begin(), vtBuff.end(), gen);

	int iBuffCount = vtBuff.size();

	if (iBuffCount < (int)vtMap.size())
	{
		for (int i = 0; i < (int)vtMap.size() - iBuffCount; i++)
		{
			vtBuff.push_back(vtBuff[i % iBuffCount]);
		}

		std::shuffle(vtBuff.begin(), vtBuff.end(), gen);
	}

	for (int i = 0; i < (int)vtMap.size(); i++)
	{
		this->m_sMapBuff[vtMap[i]] = vtBuff[i];
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402CA9F0: existing owner; local proven-defect correction.
// Rebuild the derived16-value cache from zero so loss of percent/level/reset/config prerequisites does not preserve an obsolete bonus. Existing distribution, formula, quest bonus, max cap and send/recalc order remain.
void CHuntPointSystem::CalcBuffs(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	HUNTPOINT_USER& Hunt = lpObj->m_PlayerData->m_HuntPoint;

	memset(Hunt.iBuffValue, 0, sizeof(Hunt.iBuffValue));

	int iEnabledCount = 0;

	for (int i = 0; i < (int)this->m_vtBuff.size(); i++)
	{
		if (this->m_vtBuff[i].bEnable == true)
		{
			iEnabledCount++;
		}
	}

	if ((int)Hunt.vtBuffPercent.size() < iEnabledCount)
	{
		Hunt.vtBuffPercent.clear();
		Hunt.vtQuestBonus.clear();

		for (int i = 0; i < (int)this->m_vtBuff.size(); i++)
		{
			if (this->m_vtBuff[i].bEnable == true)
			{
				HUNTPOINT_BUFF_PERCENT Entry;
				Entry.iId = this->m_vtBuff[i].wId;
				Entry.dValue = 0.0;

				Hunt.vtBuffPercent.push_back(Entry);
				Hunt.vtQuestBonus.push_back(Entry);
			}
		}

		int iCount = Hunt.vtBuffPercent.size();

		if (iCount > 0)
		{
			double dShare = floor(100.0 / iCount * 10.0) / 10.0;
			double dRest = floor((100.0 - iCount * dShare) * 10.0 + 0.5) / 10.0;

			for (int i = 0; i < iCount; i++)
			{
				Hunt.vtBuffPercent[i].dValue = dShare;

				if (dRest > 0.05)
				{
					dRest += -0.1;
					Hunt.vtBuffPercent[i].dValue += 0.1;
				}
			}
		}
	}

	if (Hunt.iHuntPoint == 0)
	{
		Hunt.iHuntPoint = this->m_iStarterHuntPoint;
	}

	for (int i = 0; i < (int)this->m_vtBuff.size(); i++)
	{
		HUNTPOINT_BUFF_INFO* lpBuff = &this->m_vtBuff[i];

		if (lpBuff->bEnable == false || lpBuff->wId >= MAX_HUNTPOINT_BUFF)
		{
			continue;
		}

		int iEntry = -1;

		for (int n = 0; n < (int)Hunt.vtBuffPercent.size(); n++)
		{
			if (Hunt.vtBuffPercent[n].iId == lpBuff->wId)
			{
				iEntry = n;
				break;
			}
		}

		if (iEntry == -1)
		{
			continue;
		}

		double dPercent = Hunt.vtBuffPercent[iEntry].dValue;

		// dump 1402CAE14..1402CAF0A: the value is only written when every condition holds, else it keeps the previous one
		if (dPercent > 0.0 &&
			lpObj->Level >= lpBuff->iMinLevel &&
			lpObj->m_PlayerData->MasterLevel >= lpBuff->iMinMasterLevel &&
			lpObj->m_PlayerData->m_iResets >= lpBuff->iMinReset &&
			lpObj->m_PlayerData->m_iGrandResets >= lpBuff->iMinMasterReset &&
			dPercent >= (double)lpBuff->iMinWorkPercent)
		{
			int iValue = 0;

			if (lpBuff->iHuntDiv != 0)
			{
				iValue = (int)floor(pow((double)Hunt.iHuntPoint * dPercent / 100.0 / HUNTPOINT_FORMULA_BASE, HUNTPOINT_FORMULA_EXPONENT) * HUNTPOINT_FORMULA_BASE * 0.5 / (double)lpBuff->iHuntDiv);
			}

			for (int n = 0; n < (int)Hunt.vtQuestBonus.size(); n++)
			{
				if (Hunt.vtQuestBonus[n].iId == lpBuff->wId)
				{
					iValue = (int)((double)iValue + Hunt.vtQuestBonus[n].dValue);
					break;
				}
			}

			if (iValue > lpBuff->iMax)
			{
				iValue = lpBuff->iMax;
			}

			Hunt.iBuffValue[lpBuff->wId] = iValue;
		}
	}

	this->GCSendInfo(aIndex);
	gObjCalCharacter.CalcCharacter(aIndex);
}

// dump 1402CB5B0: a kill on the map of iBuffId moves BuffPercentSubAdd percent from a random other buff to it
void CHuntPointSystem::RaffleBuff(int aIndex, int iBuffId)
{
	LPOBJ lpObj = &gObj[aIndex];
	std::vector<HUNTPOINT_BUFF_PERCENT> & vtPercent = lpObj->m_PlayerData->m_HuntPoint.vtBuffPercent;

	int iTarget = -1;

	for (int i = 0; i < (int)vtPercent.size(); i++)
	{
		if (vtPercent[i].iId == iBuffId && vtPercent[i].dValue < 100.0)
		{
			iTarget = i;
			break;
		}
	}

	if (iTarget == -1)
	{
		return;
	}

	std::vector<int> vtDonor;

	for (int i = 0; i < (int)vtPercent.size(); i++)
	{
		if (vtPercent[i].iId != iBuffId && vtPercent[i].dValue > (double)this->m_fBuffPercentSubAdd)
		{
			vtDonor.push_back(vtPercent[i].iId);
		}
	}

	if (vtDonor.empty() == true)
	{
		return;
	}

	int iDonor = vtDonor[rand() % vtDonor.size()];
	char szName[64] = { 0 };

	for (int i = 0; i < (int)vtPercent.size(); i++)
	{
		if (vtPercent[i].iId == iDonor)
		{
			vtPercent[i].dValue -= (double)this->m_fBuffPercentSubAdd;
		}

		// the dump reads the name from the BuffSettings entry with the same position
		if (i < (int)this->m_vtBuff.size() && this->m_vtBuff[i].wId == iBuffId)
		{
			strncpy_s(szName, this->m_vtBuff[i].strName.c_str(), _TRUNCATE);
		}
	}

	vtPercent[iTarget].dValue += (double)this->m_fBuffPercentSubAdd;

	char szMsg[256];
	sprintf_s(szMsg, this->GetText(0), szName, vtPercent[iTarget].dValue);
	this->SendNotice(aIndex, szMsg, s_btNoticeRed);
}

// dump 1402D4420: C2 FA:B7 tooltip of the hunt point buff
void CHuntPointSystem::GCSendInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

	PMSG_HUNTPOINT_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xFA, 0xB7, sizeof(pMsg));

	int iLine = 0;

	for (int i = 0; i < (int)Hunt.vtBuffPercent.size() && iLine < MAX_HUNTPOINT_BUFF; i++)
	{
		HUNTPOINT_BUFF_INFO * lpBuff = this->GetBuffInfo(Hunt.vtBuffPercent[i].iId);

		if (lpBuff == NULL)
		{
			continue;
		}

		int iValue = this->GetBuffValue(Hunt.iHuntPoint, Hunt.vtBuffPercent[i].dValue, lpBuff);
		int iQuest = (int)this->GetQuestBonus(lpObj, Hunt.vtBuffPercent[i].iId);

		char szQuest[64] = { 0 };

		if (iQuest > 0)
		{
			sprintf_s(szQuest, this->GetText(7), iQuest);
		}

		char szValue[128];
		sprintf_s(szValue, lpBuff->bIsPercent == true ? "%d%% %s" : "+%d %s", iValue, szQuest);

		char szUp[64] = { 0 };

		if (lpObj->MapNumber < MAX_HUNTPOINT_MAP && this->m_sMapBuff[lpObj->MapNumber] == Hunt.vtBuffPercent[i].iId)
		{
			sprintf_s(szUp, "%s", this->GetText(8));
		}

		pMsg.Buff[iLine].btEnable = lpBuff->bEnable;
		_snprintf(pMsg.Buff[iLine].szText, HUNTPOINT_BUFF_TEXT_LEN - 1, "%s %s (%0.1f%%) %s", lpBuff->strName.c_str(), szValue, Hunt.vtBuffPercent[i].dValue, szUp);
		iLine++;
	}

	strncpy(pMsg.szTitle, this->GetText(43), HUNTPOINT_BUFF_TEXT_LEN - 1);
	strncpy(pMsg.szHuntPointName, this->GetText(45), HUNTPOINT_BUFF_TEXT_LEN - 1);
	strncpy(pMsg.szInactiveName, this->GetText(44), HUNTPOINT_BUFF_TEXT_LEN - 1);
	pMsg.iHuntPoint = Hunt.iHuntPoint;
	pMsg.iInactive = Hunt.iInactive;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1402CB950 (gObjMonsterStateProc): a kill on a hunt map spends HuntPoints (MonsterDivActive) or Inactive points
// (MonsterDivInactive) and raffles the buff of the map every BuffRaffleDiv kills
void CHuntPointSystem::MonsterKill(int aIndex)
{
	if (this->m_bEnable == false || this->IsActiveServer() == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->MapNumber >= MAX_HUNTPOINT_MAP)
	{
		return;
	}

	int iBuffId = this->m_sMapBuff[lpObj->MapNumber];

	if (iBuffId < 0)
	{
		return;
	}

	HUNTPOINT_BUFF_INFO * lpBuff = this->GetBuffInfo(iBuffId);

	if (lpBuff == NULL || lpBuff->bAllowUp == false)
	{
		return;
	}

	if (lpObj->Level < lpBuff->iMinLevel ||
		lpObj->m_PlayerData->MasterLevel < lpBuff->iMinMasterLevel ||
		lpObj->m_PlayerData->m_iResets < lpBuff->iMinReset ||
		lpObj->m_PlayerData->m_iGrandResets < lpBuff->iMinMasterReset)
	{
		return;
	}

	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

	if (Hunt.iWeekMonsters < this->m_iWeekMonsterCount)
	{
		Hunt.iWeekMonsters++;
	}

	int iMaxDayMonster = this->GetMaxDayMonster(lpObj);

	char szMsg[256];

	if (Hunt.iMonsters >= iMaxDayMonster)
	{
		if (this->m_iBuffRaffleAfterMaxMonster != 0)
		{
			if (this->m_iBuffRaffleDiv != 0 && Hunt.iRaffleCount % this->m_iBuffRaffleDiv != 0)
			{
				this->RaffleBuff(aIndex, iBuffId);
				this->CalcBuffs(aIndex);
			}

			Hunt.iRaffleCount++;
		}

		return;
	}

	Hunt.iMonsters++;

	if (this->m_iMonsterDivActive != 0 && Hunt.iMonsters % this->m_iMonsterDivActive == 0)
	{
		Hunt.iHuntPoint++;

		if (Hunt.iHuntPoint % 250 == 0)
		{
			sprintf_s(szMsg, this->GetText(1), Hunt.iHuntPoint);
			this->SendNotice(aIndex, szMsg, s_btNoticeRed);
		}
	}

	if (this->m_iMonsterDivInactive != 0 && Hunt.iMonsters % this->m_iMonsterDivInactive == 0 && Hunt.iInactive > 0)
	{
		Hunt.iHuntPoint++;
		Hunt.iInactive--;

		if (this->m_iBuffRaffleDiv != 0 && Hunt.iHuntPoint % this->m_iBuffRaffleDiv == 0)
		{
			sprintf_s(szMsg, this->GetText(1), Hunt.iHuntPoint);
			this->SendNotice(aIndex, szMsg, s_btNoticeRed);
			sprintf_s(szMsg, this->GetText(2), Hunt.iInactive);
			MsgOutput(aIndex, szMsg);
		}
	}

	if (this->m_iBuffRaffleDiv != 0 && Hunt.iMonsters % this->m_iBuffRaffleDiv == 0)
	{
		this->RaffleBuff(aIndex, iBuffId);
		this->CalcBuffs(aIndex);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402CE3F0: existing owner; local proven-defect correction.
// Disabled configured buffs cannot apply a stale cached value. Keep all non-SD bonus ordering, move only SD12 to the existing post-base call site through one local owner helper.
void CHuntPointSystem::CalcCharacter(OBJECTSTRUCT* lpObj)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	USER_DATA* lpData = lpObj->m_PlayerData;

	for (int i = 0; i < (int)this->m_vtBuff.size(); i++)
	{
		HUNTPOINT_BUFF_INFO* lpBuff = &this->m_vtBuff[i];

		if (lpBuff->bEnable == false || lpBuff->wId >= MAX_HUNTPOINT_BUFF)
		{
			continue;
		}

		double dValue = (double)lpData->m_HuntPoint.iBuffValue[lpBuff->wId];
		bool bPercent = lpBuff->bIsPercent;

		switch (lpBuff->wId)
		{
			case HUNTPOINT_BUFF_DEFENSE: // obj+2648
				lpObj->m_Defense += bPercent ? (int)(lpObj->m_Defense * dValue / 100.0) : (int)dValue;
				break;
			case HUNTPOINT_BUFF_MANA: // obj+168
				lpObj->MaxMana += bPercent ? lpObj->MaxMana * dValue / 100.0 : dValue;
				break;
			case HUNTPOINT_BUFF_HP: // obj+128
				lpObj->MaxLife += bPercent ? lpObj->MaxLife * dValue / 100.0 : dValue;
				break;
			case HUNTPOINT_BUFF_DAMAGE: // PlayerData+73272
				lpData->m_dAddDamagePercent += bPercent ? lpData->m_dAddDamagePercent * dValue / 100.0 : dValue;
				break;
			case HUNTPOINT_BUFF_WIZARDRY: // obj+2596 / 2592
				lpObj->m_MagicDamageMax += bPercent ? (int)(lpObj->m_MagicDamageMax * dValue / 100.0) : (int)dValue;
				lpObj->m_MagicDamageMin += bPercent ? (int)(lpObj->m_MagicDamageMin * dValue / 100.0) : (int)dValue;
				break;
			case HUNTPOINT_BUFF_CRITICAL_DAMAGE: // obj+2684
				lpObj->m_CriticalDamage += bPercent ? (int)(lpObj->m_CriticalDamage * dValue / 100.0) : (int)dValue;
				break;
			case HUNTPOINT_BUFF_EXCELLENT_DAMAGE: // obj+2688
				lpObj->m_ExcelentDamage += bPercent ? (int)(lpObj->m_ExcelentDamage * dValue / 100.0) : (int)dValue;
				break;
			case HUNTPOINT_BUFF_ELEMENTAL_DAMAGE: // PlayerData+73264
				lpData->m_iElementalDamagePercent += bPercent ? (int)(lpData->m_iElementalDamagePercent * dValue / 100.0) : (int)dValue;
				break;
			case HUNTPOINT_BUFF_ELEMENTAL_DEFENSE: // PlayerData+43006
				lpData->m_wSetOpAddElementalDefense += bPercent ? (short)(lpData->m_wSetOpAddElementalDefense * dValue / 100.0) : (short)dValue;
				break;
			case HUNTPOINT_BUFF_DAMAGE_REDUCTION: // PlayerData+73280
				lpData->m_iDecreaseDamagePercent += bPercent ? (int)(lpData->m_iDecreaseDamagePercent * dValue / 100.0) : (int)dValue;
				break;
			case HUNTPOINT_BUFF_DAMAGE_REFLECT: // obj+272
				lpObj->DamageReflect += bPercent ? (BYTE)(lpObj->DamageReflect * dValue / 100.0) : (BYTE)dValue;
				break;
			case HUNTPOINT_BUFF_MAX_SD: // obj+236, recalculated later by CalcShieldPoint (also in the dump)
				// The SD branch is applied by this owner after CObjCalCharacter rebuilds its base.
				break;
			case HUNTPOINT_BUFF_IGNORE_DEFENSE: // dump PlayerData+42992 (0xA7F0)
				lpData->SetOpIgnoreDefense += bPercent ? (BYTE)(lpData->SetOpIgnoreDefense * dValue / 100.0) : (BYTE)dValue;
				break;
			case HUNTPOINT_BUFF_TRIPLE_DAMAGE: // dump PlayerData+42994 (0xA7F2)
				lpData->m_btSetOpTripleDamage += bPercent ? (BYTE)(lpData->m_btSetOpTripleDamage * dValue / 100.0) : (BYTE)dValue;
				break;
			case HUNTPOINT_BUFF_DOUBLE_DAMAGE: // dump PlayerData+42993 (0xA7F1)
				lpData->SetOpDoubleDamage += bPercent ? (BYTE)(lpData->SetOpDoubleDamage * dValue / 100.0) : (BYTE)dValue;
				break;
			default: // HUNTPOINT_BUFF_HP_RECOVERY: no effect in the dump
				break;
		}
	}
}

// Local S22 HuntPoint SD integration for IGC.GameServer_R_dump.exe sub_1402CE3F0 -> sub_140588580.
// Apply the original SD formula after its rebuilt base; this helper is not a recovered native function.
void CHuntPointSystem::CalcShieldPoint(OBJECTSTRUCT* lpObj)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	HUNTPOINT_BUFF_INFO* lpBuff = this->GetBuffInfo(HUNTPOINT_BUFF_MAX_SD);

	if (lpBuff == NULL || lpBuff->bEnable == false)
	{
		return;
	}

	double dValue = (double)lpObj->m_PlayerData->m_HuntPoint.iBuffValue[HUNTPOINT_BUFF_MAX_SD];

	lpObj->iMaxShield += lpBuff->bIsPercent ? (int)(lpObj->iMaxShield * dValue / 100.0) : (int)dValue;
}

// dump 1403CE4E0 (JGGetCharacterInfo)
void CHuntPointSystem::GDReqLoad(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || this->m_bFileLoad == false)
	{
		return;
	}

	SDHP_REQ_HUNTPOINT_LOAD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x70, sizeof(pMsg));
	memcpy(pMsg.Name, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = aIndex;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1403CE7C0: existing owner; local proven-defect correction.
// Validate physical740-byte C2:C3:70 and bounded current character identity before writing points/quest/buff state; repeated valid same-player reload remains accepted. Slot reuse is the existing async load/close path, not a hypothetical new flag.
void CHuntPointSystem::DGAnsLoad(SDHP_ANS_HUNTPOINT_LOAD* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(SDHP_ANS_HUNTPOINT_LOAD))
	{
		return;
	}

	if (lpMsg->h.c != 0xC2 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) != iSize || lpMsg->h.headcode != 0xC3 || lpMsg->h.subcode != 0x70)
	{
		return;
	}

	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || strncmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN + 1) != 0)
	{
		return;
	}

	HUNTPOINT_USER& Hunt = lpObj->m_PlayerData->m_HuntPoint;

	char szText[301];

	memcpy(szText, lpMsg->szQuest, 300);
	szText[300] = 0;
	this->ParseBuffString(szText, Hunt.vtQuestBonus);

	memcpy(szText, lpMsg->szBuffs, 300);
	szText[300] = 0;
	this->ParseBuffString(szText, Hunt.vtBuffPercent);

	Hunt.iHuntPoint = lpMsg->iHuntPoint;
	Hunt.iInactive = lpMsg->iInactive;
	memcpy(Hunt.btQuestState, lpMsg->btQuestState, sizeof(Hunt.btQuestState));
	Hunt.iMonsters = lpMsg->iMonsters;
	Hunt.iWeekMonsters = lpMsg->iWeekMonsters;

	if (lpMsg->iWeekMonsters < 0 || lpMsg->iWeekMonsters > this->m_iWeekMonsterCount)
	{
		Hunt.iWeekMonsters = lpMsg->iWeekMonsters < 0 ? 0 : this->m_iWeekMonsterCount;

		g_Log.AddC(TColor::Red, "[HuntPoint][%s][%s] WeekMonsters %d out of range, set to %d",
				   lpObj->AccountID, lpObj->Name, lpMsg->iWeekMonsters, Hunt.iWeekMonsters);
	}

	g_Log.Add("[HuntPoint][%s][%s] Huntpoint Info Set: HP: [%d] Inactive:[%d] Monsters: [%d] WeekMonsters:[%d]",
			  lpObj->AccountID, lpObj->Name, lpMsg->iHuntPoint, lpMsg->iInactive, lpMsg->iMonsters, lpMsg->iWeekMonsters);

	this->CalcBuffs(aIndex);
	Hunt.bLoad = true;
}

// dump 1403CE5A0
void CHuntPointSystem::GDReqSave(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || this->m_bFileLoad == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->m_PlayerData->m_HuntPoint.bLoad == false)
	{
		return;
	}

	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

	SDHP_REQ_HUNTPOINT_SAVE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xC3, 0x71, sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	this->MakeBuffString(Hunt.vtBuffPercent, pMsg.szBuffs, sizeof(pMsg.szBuffs));
	this->MakeBuffString(Hunt.vtQuestBonus, pMsg.szQuest, sizeof(pMsg.szQuest));
	pMsg.iWeekMonsters = Hunt.iWeekMonsters;
	pMsg.iMonsters = Hunt.iMonsters;
	pMsg.iHuntPoint = Hunt.iHuntPoint;
	pMsg.iInactive = Hunt.iInactive;
	memcpy(pMsg.btQuestState, Hunt.btQuestState, sizeof(pMsg.btQuestState));

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1403CEA90: HuntPoint -= HuntPoint * WeekTransformPercent / 100 into Inactive for WeekMonsters < WeekMonsterCount
void CHuntPointSystem::GDReqWeeklyReset()
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	SDHP_REQ_HUNTPOINT_WEEKLY_RESET pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x72, sizeof(pMsg));
	pMsg.iTransformPercent = this->m_iWeekTransformPercent;
	pMsg.iWeekMonsterCount = this->m_iWeekMonsterCount;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 1403CEB10: Monsters = 0
void CHuntPointSystem::GDReqDailyReset()
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	SDHP_REQ_HUNTPOINT_DAILY_RESET pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x73, sizeof(pMsg));

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER)
		{
			gObj[n].m_PlayerData->m_HuntPoint.iMonsters = 0;
		}
	}
}

// dump 1402CBE20: /hunt [name]
void CHuntPointSystem::CommandInfo(int aIndex, char * szName)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (szName != NULL && szName[0] != 0)
	{
		LPOBJ lpTarget = gObjFind(szName);

		if (lpTarget != NULL && lpTarget->Type == OBJ_USER)
		{
			MsgOutput(aIndex, ">>> %s <<<", szName);
			MsgOutput(aIndex, (char *)this->GetText(5), lpTarget->m_PlayerData->m_HuntPoint.iHuntPoint, lpTarget->m_PlayerData->m_HuntPoint.iInactive);
			return;
		}

		MsgOutput(aIndex, (char *)this->GetText(4));
	}

	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

	int iMaxDayMonster = this->GetMaxDayMonster(lpObj);

	MsgOutput(aIndex, " >>> %s <<<", lpObj->Name);
	MsgOutput(aIndex, (char *)this->GetText(6), Hunt.iHuntPoint, Hunt.iInactive, Hunt.iMonsters, iMaxDayMonster);

	for (int i = 0; i < (int)Hunt.vtBuffPercent.size(); i++)
	{
		HUNTPOINT_BUFF_INFO * lpBuff = this->GetBuffInfo(Hunt.vtBuffPercent[i].iId);

		if (lpBuff == NULL || lpBuff->bEnable == false)
		{
			continue;
		}

		int iValue = this->GetBuffValue(Hunt.iHuntPoint, Hunt.vtBuffPercent[i].dValue, lpBuff);
		int iQuest = (int)this->GetQuestBonus(lpObj, Hunt.vtBuffPercent[i].iId);

		char szQuest[64] = { 0 };

		if (iQuest > 0)
		{
			sprintf_s(szQuest, this->GetText(7), iQuest);
		}

		char szValue[128];
		sprintf_s(szValue, lpBuff->bIsPercent == true ? "(%d%% %s)" : "(+%d %s)", iValue, szQuest);

		char szUp[64] = { 0 };

		if (lpObj->MapNumber < MAX_HUNTPOINT_MAP && this->m_sMapBuff[lpObj->MapNumber] == Hunt.vtBuffPercent[i].iId)
		{
			sprintf_s(szUp, "%s", this->GetText(8));
		}

		char szMsg[256];
		sprintf_s(szMsg, "  > %0.1f%% %s %s %s", Hunt.vtBuffPercent[i].dValue, lpBuff->strName.c_str(), szValue, szUp);
		this->SendNotice(aIndex, szMsg, s_btNoticeRed);
	}

	// the dump divides before multiplying (whole weeks only)
	int iWeekPercent = this->m_iWeekMonsterCount != 0 ? 100 * (Hunt.iWeekMonsters / this->m_iWeekMonsterCount) : 0;
	MsgOutput(aIndex, (char *)this->GetText(9), Hunt.iWeekMonsters, iWeekPercent);
}

// dump 1402CC1E0: /huntquest -> list, /huntquest <name> -> complete, /huntquest remove <name> -> cancel
void CHuntPointSystem::CommandItemQuest(int aIndex, char * szArg1, char * szArg2)
{
	if (this->m_bItemQuestEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;
	char szMsg[256];

	int iCompleted = 0;

	for (int i = 0; i < MAX_HUNTPOINT_QUEST; i++)
	{
		iCompleted += Hunt.btQuestState[i];
	}

	if (szArg1 == NULL || szArg1[0] == 0)
	{
		MsgOutput(aIndex, (char *)this->GetText(10));
		sprintf_s(szMsg, this->GetText(11), iCompleted, this->m_iItemQuestMaxBuffs);
		this->SendNotice(aIndex, szMsg, s_btNoticeRed);
		MsgOutput(aIndex, (char *)this->GetText(12));

		for (std::vector<HUNTPOINT_QUEST_INFO>::iterator It = this->m_vtQuest.begin(); It != this->m_vtQuest.end(); It++)
		{
			bool bDone = Hunt.btQuestState[It->iId] != 0;

			if (bDone == false && iCompleted >= this->m_iItemQuestMaxBuffs)
			{
				continue;
			}

			if (bDone == false)
			{
				char szReset[64] = { 0 };

				if (It->iMinReset > lpObj->m_PlayerData->m_iResets)
				{
					sprintf_s(szReset, this->GetText(13), It->iMinReset);
				}

				sprintf_s(szMsg, " > %s %s", It->szName, szReset);
			}
			else
			{
				sprintf_s(szMsg, this->GetText(14), It->szName);
			}

			this->SendNotice(aIndex, szMsg, s_btNoticeRed);

			for (int n = 0; n < (int)It->vtPoints.size(); n++)
			{
				if (It->vtPoints[n].iReward <= 0)
				{
					continue;
				}

				HUNTPOINT_BUFF_INFO * lpBuff = this->GetBuffInfo(It->vtPoints[n].wBuffId);

				if (lpBuff == NULL)
				{
					continue;
				}

				char szReward[64];
				sprintf_s(szReward, lpBuff->bIsPercent == true ? "(%d%%)" : "(%d)", It->vtPoints[n].iReward);
				sprintf_s(szMsg, "   > %s - %s", lpBuff->strName.c_str(), szReward);
				MsgOutput(aIndex, szMsg);
			}
		}

		return;
	}

	if (_stricmp(szArg1, this->GetText(15)) == 0)	// remove
	{
		if (szArg2 == NULL || szArg2[0] == 0)
		{
			this->SendNotice(aIndex, this->GetText(16), s_btNoticeRed);
			return;
		}

		HUNTPOINT_QUEST_INFO * lpQuest = this->GetQuestInfo(szArg2);

		if (lpQuest == NULL || Hunt.btQuestState[lpQuest->iId] == 0)
		{
			this->SendNotice(aIndex, this->GetText(17), s_btNoticeRed);
			return;
		}

		Hunt.btQuestState[lpQuest->iId] = 0;

		for (int n = 0; n < (int)lpQuest->vtPoints.size(); n++)
		{
			for (int i = 0; i < (int)Hunt.vtQuestBonus.size(); i++)
			{
				if (Hunt.vtQuestBonus[i].iId == lpQuest->vtPoints[n].wBuffId)
				{
					Hunt.vtQuestBonus[i].dValue -= (double)lpQuest->vtPoints[n].iReward;

					if (Hunt.vtQuestBonus[i].dValue < 0.0)
					{
						Hunt.vtQuestBonus[i].dValue = 0.0;
					}
				}
			}
		}

		sprintf_s(szMsg, this->GetText(18), szArg2);
		this->SendNotice(aIndex, szMsg, s_btNoticeRed);
		this->CalcBuffs(aIndex);
		return;
	}

	if (iCompleted >= this->m_iItemQuestMaxBuffs)
	{
		this->SendNotice(aIndex, this->GetText(19), s_btNoticeRed);
		return;
	}

	HUNTPOINT_QUEST_INFO * lpQuest = this->GetQuestInfo(szArg1);

	if (lpQuest == NULL)
	{
		this->SendNotice(aIndex, this->GetText(20), s_btNoticeRed);
		return;
	}

	if (Hunt.btQuestState[lpQuest->iId] != 0)
	{
		this->SendNotice(aIndex, this->GetText(21), s_btNoticeRed);
		return;
	}

	if (lpObj->m_PlayerData->m_iResets < lpQuest->iMinReset)
	{
		sprintf_s(szMsg, this->GetText(22), lpQuest->iMinReset);
		this->SendNotice(aIndex, szMsg, s_btNoticeRed);
		return;
	}

	int iItemPos[MAX_HUNTPOINT_QUEST_ITEM] = { 0 };

	for (int i = 0; i < lpQuest->iItemCount && i < MAX_HUNTPOINT_QUEST_ITEM; i++)
	{
		iItemPos[i] = this->FindInventoryItem(aIndex, lpQuest->wItems[i]);

		if (iItemPos[i] == 0)
		{
			this->SendNotice(aIndex, this->GetText(23), s_btNoticeRed);

			for (int n = 0; n < lpQuest->iItemCount && n < MAX_HUNTPOINT_QUEST_ITEM; n++)
			{
				sprintf_s(szMsg, "%s +15 %s", ItemAttribute[lpQuest->wItems[n]].Name,
					this->FindInventoryItem(aIndex, lpQuest->wItems[n]) != 0 ? "" : this->GetText(24));
				MsgOutput(aIndex, szMsg);
			}

			return;
		}
	}

	for (int i = 0; i < lpQuest->iItemCount && i < MAX_HUNTPOINT_QUEST_ITEM; i++)
	{
		gObjInventoryDeleteItem(aIndex, iItemPos[i]);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, iItemPos[i], 1);
	}

	for (int n = 0; n < (int)lpQuest->vtPoints.size(); n++)
	{
		for (int i = 0; i < (int)Hunt.vtQuestBonus.size(); i++)
		{
			if (Hunt.vtQuestBonus[i].iId == lpQuest->vtPoints[n].wBuffId)
			{
				Hunt.vtQuestBonus[i].dValue += (double)lpQuest->vtPoints[n].iReward;
			}
		}
	}

	Hunt.btQuestState[lpQuest->iId] = 1;
	MsgOutput(aIndex, (char *)this->GetText(25));
	GSProtocol.GCMasterLevelUpMsgSend(aIndex);	// dump 140605E80
	this->CalcBuffs(aIndex);
}

// dump 1402CCB70: /huntbattle, joins the battle area 0 after a 4 seconds countdown
void CHuntPointSystem::CommandBattle(int aIndex)
{
	if (this->m_bBattleEnable == false || this->IsActiveServer() == false || this->m_vtArea.empty() == true)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iText;

	if (this->IsBattleMap(lpObj->MapNumber) == true)
	{
		iText = 26;
	}
	else if (this->IsInBattle(aIndex) == true)
	{
		iText = 27;
	}
	else if (lpObj->m_PlayerData->m_HuntPoint.iHuntPoint >= this->m_iBattleMinHunts &&
		lpObj->Level >= this->m_iBattleMinLevel &&
		lpObj->m_PlayerData->MasterLevel >= this->m_iBattleMinMasterLevel &&
		lpObj->m_PlayerData->m_iResets >= this->m_iBattleMinReset &&
		lpObj->m_PlayerData->m_iGrandResets >= this->m_iBattleMinMasterReset)
	{
		lpObj->m_PlayerData->m_HuntPoint.bBattleWait = true;
		lpObj->m_PlayerData->m_HuntPoint.iBattleWaitCount = 4;
		return;
	}
	else
	{
		iText = 28;
	}

	this->SendNotice(aIndex, this->GetText(iText), s_btNoticeRed);
}

void CHuntPointSystem::RandomAreaPos(int iArea, BYTE & btMap, BYTE & btX, BYTE & btY)
{
	HUNTPOINT_AREA & Area = this->m_vtArea[iArea];

	btMap = Area.btMap;
	btX = Area.btX1 + rand() % (Area.btX2 - Area.btX1 + 1);
	btY = Area.btY1 + rand() % (Area.btY2 - Area.btY1 + 1);
}

// dump 1402CCC70: teleport to a free position of the area and join
void CHuntPointSystem::JoinBattle(int aIndex, int iArea)
{
	if (iArea >= (int)this->m_vtArea.size())
	{
		return;
	}

	HUNTPOINT_AREA & Area = this->m_vtArea[iArea];

	int iRangeX = Area.btX2 - Area.btX1;
	int iRangeY = Area.btY2 - Area.btY1;

	for (int i = 0; i < 100; i++)
	{
		BYTE btX = Area.btX1 + (iRangeX > 0 ? rand() % iRangeX : 0);
		BYTE btY = Area.btY1 + (iRangeY > 0 ? rand() % iRangeY : 0);

		if ((MapC[Area.btMap].GetAttr(btX, btY) & 0x1D) == 0)
		{
			gObjTeleport(aIndex, Area.btMap, btX, btY);
			this->SetBattleState(aIndex);
			return;
		}
	}
}

// dump 1402CCDB0
void CHuntPointSystem::SetBattleState(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

	Hunt.iBattleTime = this->m_iBattleInvisibleTime + this->m_iBattleRemoveTime;
	Hunt.iSavedHuntPoint = Hunt.iHuntPoint;
	Hunt.iSavedInactive = Hunt.iInactive;
	Hunt.iConqueredInactive = 0;
	Hunt.iBattleKills = 0;
	Hunt.iSavedPkLevel = lpObj->m_PK_Level;
	Hunt.iSavedPkCount = lpObj->m_PK_Count;
	Hunt.btSavedMap = lpObj->MapNumber;
	Hunt.btSavedX = lpObj->X;
	Hunt.btSavedY = lpObj->Y;
	Hunt.bInBattle = true;

	for (int i = 0; i < (int)this->m_vtCancelBuff.size(); i++)
	{
		gObjRemoveBuffEffect(lpObj, this->m_vtCancelBuff[i]);
	}

	gObjAddBuffEffect(lpObj, BUFFTYPE_INVISABLE, 0, 0, 0, 0, this->m_iBattleInvisibleTime);

	char szMsg[256];

	if (lpObj->m_PlayerData->GuildNumber > 0)
	{
		sprintf_s(szMsg, this->GetText(29), lpObj->Name, lpObj->m_PlayerData->GuildName);
	}
	else
	{
		sprintf_s(szMsg, this->GetText(30), lpObj->Name);
	}

	GDReqSystemMessageMultiCast(aIndex, szMsg, s_btNoticeBattle);	// dump 1403E0D70, ExDataServer C3:01
}

// S22 IGC.GameServer_R_dump.exe sub_1402CCFC0: existing owner; local proven-defect correction.
// Timeout/flee restore and may penalize the saved HuntPoints but leave the calculated bonus cache boosted until a later kill/reload. Recalculate after those live exits only; regen already recalculates and logout discards the cache. Preserve point/PK/exit order and bind each recipient role once.
void CHuntPointSystem::LeaveBattle(int aIndex, int iType)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	int iBattleCount = this->GetBattleUserCount();
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	HUNTPOINT_USER& Hunt = lpObj->m_PlayerData->m_HuntPoint;
	char szMsg[256];

	if (Hunt.bInBattle == false)
	{
		return;
	}

	lpObj->m_PK_Level = Hunt.iSavedPkLevel;
	lpObj->m_PK_Count = Hunt.iSavedPkCount;
	GSProtocol.GCPkLevelSend(aIndex, lpObj->m_PK_Level);
	gObjRemoveBuffEffect(lpObj, BUFFTYPE_INVISABLE);

	Hunt.iHuntPoint = Hunt.iSavedHuntPoint;
	Hunt.iInactive = Hunt.iConqueredInactive + Hunt.iSavedInactive;
	MsgOutput(aIndex, (char*)this->GetText(31), Hunt.iConqueredInactive);

	int iTime = Hunt.iBattleTime;

	if (iTime <= -1 || iTime <= this->m_iBattleRemoveTime - this->m_iBattleRemovePkTime || iType <= HUNTPOINT_LEAVE_RENEW)
	{
		Hunt.bInBattle = false;
	}
	else // left before the PK time: ExitHuntPercent of the points goes to the others in the battle
	{
		int iLost = this->m_iBattleExitHuntPercent * (Hunt.iInactive + Hunt.iHuntPoint) / 100;

		Hunt.iInactive -= iLost;

		if (Hunt.iInactive < 0)
		{
			Hunt.iHuntPoint += Hunt.iInactive;
			Hunt.iInactive = 0;
		}

		sprintf_s(szMsg, this->GetText(32), iLost);
		this->SendNotice(aIndex, szMsg, s_btNoticeRed);

		int iOthers = iBattleCount - 1;
		Hunt.bInBattle = false;

		if (iOthers <= 0)
		{
			sprintf_s(szMsg, this->GetText(34), iLost);
			this->SendNotice(aIndex, szMsg, s_btNoticeRed);
		}
		else
		{
			int iShare = (int)ceil((double)(this->m_iBattleReceiveInactivePercent * (iLost / 100))) / iOthers;

			for (int iRecipientIndex = g_ConfigRead.server.GetObjectStartUserIndex(); iRecipientIndex < g_ConfigRead.server.GetObjectMax(); iRecipientIndex++)
			{
				if (ObjectMaxRange(iRecipientIndex) == FALSE)
				{
					continue;
				}

				LPOBJ lpRecipient = &gObj[iRecipientIndex];

				if (lpRecipient->Type == OBJ_USER && lpRecipient->m_PlayerData != NULL && lpRecipient->m_PlayerData->m_HuntPoint.bInBattle == true)
				{
					lpRecipient->m_PlayerData->m_HuntPoint.iConqueredInactive += iShare;
					MsgOutput(iRecipientIndex, (char*)this->GetText(33), iShare);
				}
			}
		}
	}

	switch (iType)
	{
		case HUNTPOINT_LEAVE_CLOSE: // position inside the exit area, saved with the character
			if (this->m_vtArea.size() > 2)
			{
				BYTE btMap, btX, btY;
				this->RandomAreaPos(2, btMap, btX, btY);
				lpObj->X = btX;
				lpObj->MapNumber = btMap;
				lpObj->Y = btY;
			}

			GSProtocol.GCEventTimerSend(aIndex, 1, 0, 0, 0);
			break;
		case HUNTPOINT_LEAVE_TIMEOUT:
			GSProtocol.GCEventTimerSend(aIndex, 1, 0, 1, 0);

			if (this->m_vtArea.size() > 2)
			{
				// the dump adds X1 instead of Y1 to the random Y
				BYTE btMap, btX, btY;
				this->RandomAreaPos(2, btMap, btX, btY);
				gObjTeleport(aIndex, btMap, btX, btY);
			}
			break;
		case HUNTPOINT_LEAVE_FLEE:
			GSProtocol.GCEventTimerSend(aIndex, 1, 0, 0, 0);

			// the dump sends one notice per player still in the battle to the one that leaves
			for (int iBattleIndex = g_ConfigRead.server.GetObjectStartUserIndex(); iBattleIndex < g_ConfigRead.server.GetObjectMax(); iBattleIndex++)
			{
				if (ObjectMaxRange(iBattleIndex) == FALSE)
				{
					continue;
				}

				LPOBJ lpBattleUser = &gObj[iBattleIndex];

				if (lpBattleUser->Type == OBJ_USER && lpBattleUser->m_PlayerData != NULL && iBattleIndex != aIndex &&
					lpBattleUser->m_PlayerData->m_HuntPoint.iBattleTime > -1 &&
					lpBattleUser->m_PlayerData->m_HuntPoint.iBattleTime > this->m_iBattleRemoveTime - this->m_iBattleRemovePkTime)
				{
					sprintf_s(szMsg, this->GetText(35), lpObj->Name);
					this->SendNotice(aIndex, szMsg, s_btNoticeRed);
				}
			}
			break;
	}

	if (iType == HUNTPOINT_LEAVE_TIMEOUT || iType == HUNTPOINT_LEAVE_FLEE)
	{
		this->CalcBuffs(aIndex);
	}
}

int CHuntPointSystem::GetBattleUserCount()	// dump 1402CE8E0
{
	int iCount = 0;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnectedGP(n) != FALSE && gObj[n].m_PlayerData->m_HuntPoint.bInBattle == true)
		{
			iCount++;
		}
	}

	return iCount;
}

bool CHuntPointSystem::IsInBattle(int aIndex)	// dump 1402CE890
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].m_PlayerData == NULL)
	{
		return false;
	}

	return gObj[aIndex].m_PlayerData->m_HuntPoint.bInBattle;
}

bool CHuntPointSystem::IsBattleMap(int iMapNumber)	// dump 1402CE8D0: map of the area 0
{
	if (this->m_vtArea.empty() == true)
	{
		return false;
	}

	return this->m_vtArea[0].btMap == iMapNumber;
}

// dump 1402CBC50 (gObjSetState): a dead player rejoins the battle (RenewBattle) or leaves to the exit area
void CHuntPointSystem::UserRegen(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

	if (this->m_bBattleEnable == true && Hunt.bInBattle == true)
	{
		if (this->m_iBattleRenew == 1 &&
			Hunt.iHuntPoint >= this->m_iBattleMinHunts &&
			lpObj->Level >= this->m_iBattleMinLevel &&
			lpObj->m_PlayerData->MasterLevel >= this->m_iBattleMinMasterLevel &&
			lpObj->m_PlayerData->m_iResets >= this->m_iBattleMinReset &&
			lpObj->m_PlayerData->m_iGrandResets >= this->m_iBattleMinMasterReset)
		{
			this->LeaveBattle(aIndex, HUNTPOINT_LEAVE_RENEW);
			this->JoinBattle(aIndex, 1);
		}
		else
		{
			Hunt.iBattleTime = -1;
			this->LeaveBattle(aIndex, HUNTPOINT_LEAVE_CLOSE);

			if (this->m_iBattleRenew == 1 && Hunt.iHuntPoint < this->m_iBattleMinHunts)
			{
				this->SendNotice(aIndex, this->GetText(3), s_btNoticeRed);
			}
		}
	}

	if (this->m_bEnable == true && Hunt.bLoad == true)
	{
		this->CalcBuffs(aIndex);
	}
}

void CHuntPointSystem::UserClose(int aIndex)	// dump gObjGameClose
{
	if (this->m_bBattleEnable == true)
	{
		this->LeaveBattle(aIndex, HUNTPOINT_LEAVE_CLOSE);
	}
}

void CHuntPointSystem::MapServerMove(int aIndex)	// dump GJSetCharacterInfo, map server move save
{
	if (this->m_bBattleEnable == true)
	{
		this->LeaveBattle(aIndex, HUNTPOINT_LEAVE_FLEE);
	}
}

// dump 1402CD450: the battle state (PlayerData+75220..75255) goes in the session block of the JoinServer server move
// requests (GJ 0x7A at +84, GJ 0x7B at +48) while the character is in the battle; the block stays zero otherwise. The
// JoinServer only echoes its first 32 bytes back to the same server (DS dump 14006B790 / 14006BD10), the GS reads nothing
bool CHuntPointSystem::GetSessionData(int aIndex, MAPSVR_SESSION_DATA * lpData)
{
	if (this->m_bEnable == false || gObj[aIndex].m_PlayerData == NULL)
	{
		return false;
	}

	HUNTPOINT_USER & Hunt = gObj[aIndex].m_PlayerData->m_HuntPoint;

	if (Hunt.bInBattle == false)
	{
		return false;
	}

	lpData->btInBattle = Hunt.bInBattle;
	lpData->iBattleTime = Hunt.iBattleTime;
	lpData->iSavedHuntPoint = Hunt.iSavedHuntPoint;
	lpData->iSavedInactive = Hunt.iSavedInactive;
	lpData->iConqueredInactive = Hunt.iConqueredInactive;
	lpData->iBattleKills = Hunt.iBattleKills;
	lpData->iSavedPkLevel = Hunt.iSavedPkLevel;
	lpData->iSavedPkCount = Hunt.iSavedPkCount;
	lpData->btSavedMap = Hunt.btSavedMap;
	lpData->btSavedX = Hunt.btSavedX;
	lpData->btSavedY = Hunt.btSavedY;
	return true;
}

// dump 1402CCD80 (JGAnsMapSvrAuth): the character that arrives from a server move is marked in the battle (PlayerData+75220,
// the same flag SetBattleState / LeaveBattle use), nothing is read from the session block. gObjSetCharacter clears it again
// with the rest of the hunt point data (dump 14065B772 gObjCharZeroSet -> 140652A00, memset PlayerData+74976, 280)
void CHuntPointSystem::MapServerAuth(int aIndex)
{
	if (this->m_bEnable == true && gObj[aIndex].m_PlayerData != NULL)
	{
		gObj[aIndex].m_PlayerData->m_HuntPoint.bInBattle = true;
	}
}

// dump 1402CD4A0 (gObjPlayerKiller): DeathHuntPercent of the victim goes to the killer as Inactive points, plus the extended
// option 52 of the killer
void CHuntPointSystem::BattleKill(int aIndex, int aKillerIndex)
{
	if (this->m_bBattleEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpKiller = &gObj[aKillerIndex];

	if (lpObj->Type != OBJ_USER || lpKiller->Type != OBJ_USER)
	{
		return;
	}

	HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;
	HUNTPOINT_USER & KillerHunt = lpKiller->m_PlayerData->m_HuntPoint;

	if (Hunt.bInBattle == false || KillerHunt.bInBattle == false)
	{
		return;
	}

	int iHuntLoss = (int)ceil((double)(Hunt.iSavedHuntPoint * this->m_iBattleDeathHuntPercent) / 100.0);
	int iInactiveLoss = (int)ceil((double)(Hunt.iSavedInactive * this->m_iBattleDeathHuntPercent) / 100.0);

	if (Hunt.iSavedHuntPoint <= iHuntLoss)
	{
		iHuntLoss = Hunt.iSavedHuntPoint;
	}

	if (Hunt.iSavedInactive <= iInactiveLoss)
	{
		iInactiveLoss = Hunt.iSavedInactive;
	}

	Hunt.iSavedHuntPoint -= iHuntLoss;
	Hunt.iSavedInactive -= iInactiveLoss;

	int iLoss = iHuntLoss + iInactiveLoss;

	char szGuild[16] = { 0 };
	char szKillerGuild[16] = { 0 };

	if (lpObj->m_PlayerData->GuildNumber > 0)
	{
		sprintf_s(szGuild, "[%s]", lpObj->m_PlayerData->GuildName);
	}

	if (lpKiller->m_PlayerData->GuildNumber > 0)
	{
		sprintf_s(szKillerGuild, "[%s]", lpKiller->m_PlayerData->GuildName);
	}

	char szMsg[256];
	sprintf_s(szMsg, this->GetText(36), lpKiller->Name, szKillerGuild, lpObj->Name, szGuild);
	GDReqSystemMessageMultiCast(aIndex, szMsg, s_btNoticeRed);

	sprintf_s(szMsg, this->GetText(37), iLoss);
	this->SendNotice(aIndex, szMsg, s_btNoticeRed);

	int iGain = (int)ceil((double)(iLoss * this->m_iBattleReceiveInactivePercent) / 100.0);
	float fHuntBonus = g_ExtendedOptionSystem.GetValue(lpKiller, EXTOPT_HUNT_POINT);	// PlayerData+74816 (ExtendedOptionSystem / ItemOptionSystem_Exc)

	if (fHuntBonus > 0.0f)
	{
		iGain = (int)ceil((double)((float)iGain * fHuntBonus) / 100.0 + (double)iGain);
	}

	MsgOutput(aKillerIndex, (char *)this->GetText(38), iGain);

	KillerHunt.iBattleKills++;
	KillerHunt.iConqueredInactive += iGain;

	int iBuffPercent = this->m_iBattleBuffPercent * KillerHunt.iBattleKills;
	sprintf_s(szMsg, this->GetText(39), lpKiller->Name, iBuffPercent);
	this->SendNotice(aKillerIndex, szMsg, s_btNoticeWhite);

	// the battle buff: HuntPoints + BuffPercent * kills % (restored from the saved points when the battle ends)
	KillerHunt.iHuntPoint -= (int)((double)KillerHunt.iHuntPoint / -100.0 * (double)iBuffPercent);
	this->CalcBuffs(aKillerIndex);

	g_Log.Add("[HuntPoint][%s][%s][HuntPoint:%d] Gain %d Inactive Points from [%s][%s][HuntPoint: %d]",
		lpKiller->AccountID, lpKiller->Name, KillerHunt.iSavedHuntPoint, iGain, lpObj->AccountID, lpObj->Name, Hunt.iSavedHuntPoint);
}

// dump 1402CD8A0 (CGBeattackRecv): false blocks the attack. Two players of a hunt map that meet the requirements are
// sent to the battle area 1 instead; inside the battle nobody attacks while invisible and the first hit sets PK 6
bool CHuntPointSystem::CanAttack(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj)
{
	if (this->m_bEnable == false)
	{
		return true;
	}

	if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return true;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;
	USER_DATA * lpTargetData = lpTargetObj->m_PlayerData;

	if (this->m_bBattleCommandSwitch == true && lpObj->MapNumber < MAX_HUNTPOINT_MAP && this->m_sMapBuff[lpObj->MapNumber] > 0 &&
		this->IsActiveServer() == true)
	{
		bool bGuildCheck = true;

		if (lpData->GuildNumber < 0)
		{
			bGuildCheck = false;
		}
		else if (lpData->GuildNumber > 0 && lpData->GuildNumber == lpTargetData->GuildNumber && this->m_bBattleAllowSameGuild == false)
		{
			bGuildCheck = false;
		}

		if (bGuildCheck == true &&
			lpData->m_HuntPoint.iHuntPoint >= this->m_iBattleMinHunts && lpTargetData->m_HuntPoint.iHuntPoint >= this->m_iBattleMinHunts &&
			lpObj->Level >= this->m_iBattleMinLevel && lpTargetObj->Level >= this->m_iBattleMinLevel &&
			lpData->MasterLevel >= this->m_iBattleMinMasterLevel && lpTargetData->MasterLevel >= this->m_iBattleMinMasterLevel &&
			lpData->m_iResets >= this->m_iBattleMinReset && lpTargetData->m_iResets >= this->m_iBattleMinReset &&
			lpData->m_iGrandResets >= this->m_iBattleMinMasterReset && lpTargetData->m_iGrandResets >= this->m_iBattleMinMasterReset)
		{
			this->JoinBattle(lpObj->m_Index, 1);
			this->JoinBattle(lpTargetObj->m_Index, 1);
			return false;
		}
	}

	if (this->m_bBattleEnable == false || this->IsBattleMap(lpObj->MapNumber) == false || this->IsBattleMap(lpTargetObj->MapNumber) == false)
	{
		return true;
	}

	if (lpData->GuildNumber > 0 && lpData->GuildNumber == lpTargetData->GuildNumber && this->m_bBattleAllowSameGuild == false)
	{
		return false;
	}

	if (lpData->m_HuntPoint.bInBattle == false || lpTargetData->m_HuntPoint.bInBattle == false)
	{
		return true;
	}

	if (lpData->m_HuntPoint.iBattleTime <= this->m_iBattleRemoveTime)
	{
		if (lpObj->m_PK_Level != 6 && lpObj->m_PK_Count != 6)
		{
			lpObj->m_PK_Level = 6;
			lpObj->m_PK_Count = 6;
			GSProtocol.GCPkLevelSend(lpObj->m_Index, lpObj->m_PK_Level);
		}

		lpData->m_HuntPoint.iBattleTime = this->m_iBattleRemoveTime;
	}

	if (lpTargetData->m_HuntPoint.iBattleTime <= this->m_iBattleRemoveTime)
	{
		// the dump checks the PK of the attacker here
		if (lpTargetObj->m_PK_Level != 6 && lpTargetObj->m_PK_Count != 6)
		{
			lpTargetObj->m_PK_Level = 6;
			lpTargetObj->m_PK_Count = 6;
			GSProtocol.GCPkLevelSend(lpTargetObj->m_Index, lpTargetObj->m_PK_Level);
		}

		lpTargetData->m_HuntPoint.iBattleTime = this->m_iBattleRemoveTime;
	}

	return lpData->m_HuntPoint.iBattleTime <= this->m_iBattleRemoveTime && lpTargetData->m_HuntPoint.iBattleTime <= this->m_iBattleRemoveTime;
}

// dump CGBeattackRecv 14057xxxx / 1405724B0: no attacks between members of the same guild or alliance in the battle
bool CHuntPointSystem::IsBattleSameGuild(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj)
{
	if (this->m_bEnable == false || this->m_bBattleEnable == false || this->m_bBattleAllowSameGuild == true)
	{
		return false;
	}

	if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return false;
	}

	if (this->IsInBattle(lpObj->m_Index) == false || this->IsInBattle(lpTargetObj->m_Index) == false ||
		this->IsBattleMap(lpObj->MapNumber) == false || this->IsBattleMap(lpTargetObj->MapNumber) == false)
	{
		return false;
	}

	int iGuild = lpObj->m_PlayerData->GuildNumber;
	int iTargetGuild = lpTargetObj->m_PlayerData->GuildNumber;

	if (iGuild > 0 && iTargetGuild > 0 && (iGuild == iTargetGuild || gObjGetRelationShip(lpObj, lpTargetObj) == 1))
	{
		return true;
	}

	return false;
}

// dump 1402CDBA0 (TimerProcQueue, every second)
void CHuntPointSystem::Run()
{
	if (this->m_bEnable == false)
	{
		return;
	}

	this->ProcBattleWaitAndReset();
	this->ProcBattleTime();
	this->ProcBattleInvisible();
}

void CHuntPointSystem::KickBattleAll()	// dump 1402CDBD0
{
	if (this->m_bEnable == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Type == OBJ_USER && gObj[n].m_PlayerData != NULL && gObj[n].m_PlayerData->m_HuntPoint.bInBattle == true)
		{
			this->LeaveBattle(n, HUNTPOINT_LEAVE_TIMEOUT);
		}

		if (gObjIsConnectedGP(n) != FALSE)
		{
			this->GDReqLoad(n);
		}
	}
}

void CHuntPointSystem::ReloadAll()	// dump 1402CDC60
{
	if (this->m_bEnable == false)
	{
		return;
	}

	this->AssignMapBuffs();

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnectedGP(n) != FALSE)
		{
			this->GDReqLoad(n);
		}
	}
}

void CHuntPointSystem::GetBattleFilePath(char * szPath, int iSize)
{
	char szDirectory[MAX_PATH] = { 0 };
	GetCurrentDirectory(MAX_PATH, szDirectory);
	sprintf_s(szPath, iSize, "%s\\Battle.dat", szDirectory);
}

// S22 IGC.GameServer_R_dump.exe sub_1402CDCC0: local fixes for unused GS slots and weekday range.
// C3:72 has no completion ACK; the original repeated reload remains until its cross-peer ordering is resolved.
void CHuntPointSystem::ProcBattleWaitAndReset()
{
	char szFile[MAX_PATH + 32];
	this->GetBattleFilePath(szFile, sizeof(szFile));

	if (GetTickCount64() >= this->m_ui64NextMapRotate)
	{
		this->AssignMapBuffs();
	}

	SYSTEMTIME st;
	GetLocalTime(&st);

	if (st.wHour == 0 && st.wMinute == 0 && st.wSecond == 0)
	{
		this->GDReqDailyReset();
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (ObjectMaxRange(n) == FALSE)
		{
			continue;
		}

		LPOBJ lpUser = &gObj[n];

		if (lpUser->Connected != PLAYER_PLAYING || lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->m_PlayerData->m_HuntPoint.bBattleWait == false)
		{
			continue;
		}

		HUNTPOINT_USER& Hunt = lpUser->m_PlayerData->m_HuntPoint;
		char szMsg[256];

		if (--Hunt.iBattleWaitCount != 0)
		{
			sprintf_s(szMsg, this->GetText(41), Hunt.iBattleWaitCount);
		}
		else
		{
			this->JoinBattle(n, 0);
			Hunt.bBattleWait = false;
			sprintf_s(szMsg, "%s", this->GetText(40));
		}

		GSProtocol.GCServerMsgStringSend(szMsg, n, 0);
	}

	char szKey[32];

	// dump 1402CDE54..1402CDF89: the weekly reset on the reset day at 00:00 (any second of that minute) with ResetWeekly. After a
	// reset the reset day is wDayOfWeek + 1 (1402CDF87) as after the load, so the dump resets every midnight until the Saturday one
	// (7 never matches again until the file is loaded). Wrap only that out-of-range weekday; preserve the existing next-day cadence.
	if (st.wDayOfWeek == this->m_iWeeklyResetDay && st.wHour == 0 && st.wMinute == 0 && this->m_bResetWeekly == true)
	{
		if (this->m_bBattleEnable == false)
		{
			this->KickBattleAll();
			sprintf_s(szKey, "AttWeek%d", g_ConfigRead.server.GetGameServerCode());
			WritePrivateProfileString("Battle", szKey, "1", szFile);
		}
		else
		{
			// S22 sub_1402CDCC0 waits for configured peers. Skip unused negative slots; preserve code zero and the early return while waiting.
			for (int i = 0; i < MAX_HUNTPOINT_GSCODE; i++)
			{
				if (this->m_sGSCodeActive[i] < 0 || this->m_sGSCodeActive[i] == g_ConfigRead.server.GetGameServerCode())
				{
					continue;
				}

				sprintf_s(szKey, "AttWeek%d", this->m_sGSCodeActive[i]);

				if (GetPrivateProfileInt("Battle", szKey, 0, szFile) != 1)
				{
					return;
				}
			}

			this->KickBattleAll();
			this->GDReqWeeklyReset();

			for (int i = 0; i < MAX_HUNTPOINT_GSCODE; i++)
			{
				if (this->m_sGSCodeActive[i] >= 0)
				{
					sprintf_s(szKey, "AttWeek%d", this->m_sGSCodeActive[i]);
					WritePrivateProfileString("Battle", szKey, "2", szFile);
				}
			}
		}

		this->m_iWeeklyResetDay = (st.wDayOfWeek + 1) % 7;
	}

	// dump 1402CDFA1..1402CDFEF: every 5 seconds AttWeek<code> 2 reloads (1402CDC60). The dump sets the key back to 0 only in its
	// copy of the file (no save after it). Keep that retry behavior: C3:72 has no completion ACK and a peer may reload before the reset is processed.
	if (st.wSecond % 5 == 0)
	{
		sprintf_s(szKey, "AttWeek%d", g_ConfigRead.server.GetGameServerCode());

		if (GetPrivateProfileInt("Battle", szKey, 0, szFile) == 2)
		{
			this->ReloadAll();
		}
	}
}

// dump 1402CE1E0: battle timer (invisible, PK, can leave) and leave when the time ends or the area is left
void CHuntPointSystem::ProcBattleTime()
{
	if (this->m_bBattleEnable == false || this->m_vtArea.empty() == true)
	{
		return;
	}

	HUNTPOINT_AREA & Area = this->m_vtArea[0];

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		// port: only playing characters; the dump also times out the slot MapServerAuth (1402CCD80) marks before the character
		// loads (iBattleTime 0), which would teleport a character still in the login queue
		if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->m_PlayerData->m_HuntPoint.bInBattle == false)
		{
			continue;
		}

		HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

		if (Hunt.iBattleTime == 0)
		{
			this->LeaveBattle(n, HUNTPOINT_LEAVE_TIMEOUT);
			continue;
		}

		if (Hunt.iBattleTime < 0)
		{
			continue;
		}

		if (Hunt.iBattleTime == this->m_iBattleRemoveTime && lpObj->m_PK_Level != 6 && lpObj->m_PK_Count != 6)
		{
			lpObj->m_PK_Level = 6;
			lpObj->m_PK_Count = 6;
			GSProtocol.GCPkLevelSend(n, lpObj->m_PK_Level);
		}

		int iShowTime = Hunt.iBattleTime;
		bool bShow = false;

		if (iShowTime > this->m_iBattleRemoveTime)	// invisible
		{
			iShowTime -= this->m_iBattleRemoveTime;
			bShow = true;
		}
		else if (iShowTime > this->m_iBattleRemoveTime - this->m_iBattleRemovePkTime)	// PK time
		{
			iShowTime = this->m_iBattleRemovePkTime + iShowTime - this->m_iBattleRemoveTime;
			bShow = true;
		}
		else if (iShowTime < this->m_iBattleRemovePkTime)
		{
			bShow = true;
		}

		if (bShow == true)
		{
			GSProtocol.GCEventTimerSend(n, 1000 * iShowTime, 0, 1, 0);
		}

		if (Hunt.iBattleTime == this->m_iBattleRemoveTime - this->m_iBattleRemovePkTime)
		{
			MsgOutput(n, (char *)this->GetText(42));
			lpObj->m_PK_Level = 3;
			lpObj->m_PK_Count = 0;
			GSProtocol.GCPkLevelSend(n, lpObj->m_PK_Level);
		}

		Hunt.iBattleTime--;

		if (lpObj->MapNumber != Area.btMap || lpObj->X < Area.btX1 || lpObj->X > Area.btX2 || lpObj->Y < Area.btY1 || lpObj->Y > Area.btY2)
		{
			this->LeaveBattle(n, HUNTPOINT_LEAVE_FLEE);
		}
	}
}

// dump 1402CE030: moving while invisible ends the invisible time
void CHuntPointSystem::ProcBattleInvisible()
{
	if (this->m_bBattleEnable == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (gObjIsConnectedGP(n) == FALSE || lpObj->m_PlayerData->m_HuntPoint.bInBattle == false)
		{
			continue;
		}

		HUNTPOINT_USER & Hunt = lpObj->m_PlayerData->m_HuntPoint;

		if (Hunt.iBattleTime > this->m_iBattleRemoveTime &&
			(lpObj->MapNumber != Hunt.btSavedMap || lpObj->X != Hunt.btSavedX || lpObj->Y != Hunt.btSavedY))
		{
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_INVISABLE);
			Hunt.iBattleTime = this->m_iBattleRemoveTime;
		}
	}
}
