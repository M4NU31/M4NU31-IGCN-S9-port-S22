//////////////////////////////////////////////////////////////////////
// VipSys.cpp
// S22 VIPSystem.xml (Data\VIPSystem.xml)
#include "stdafx.h"
#include "VipSys.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "ChaosBox.h"
#include "MasterLevelSkillTreeSystem.h"
#include "configread.h"
#include "BuffEffectSlot.h"
#include "Lang.h"

CVipSystem g_VipSystem;

static const char * s_szCharExtNames[12] =
{
	"HPBonus", "MPBonus", "SDBonus", "AGBonus", "PvPAttackDamageBonus", "PvMAttackDamageBonus",
	"AttackRateBonus", "MagicDamageBonus", "DefenseBonus", "DefenseRateBonus", "DamageDecBonus", "AbsorptionBonus"
};

CVipSystem::CVipSystem()
{
	this->m_bFileLoad = false;
	this->m_IsServerVIP = VIP_ACCESS_OPEN;
	this->m_iServerAccessType = VIP_ACCESS_OPEN;
	this->m_bIsSendRateChangeMessage = false;
	this->m_mapVipInfo.clear();
	InitializeCriticalSection(&this->m_criti);
}

CVipSystem::~CVipSystem()
{
	DeleteCriticalSection(&this->m_criti);
}

static void ReadRuleIDs(const char * szValue, int & iDay, int & iNight)
{
	iDay = 0;
	iNight = 0;

	if (sscanf(szValue, "%d;%d", &iDay, &iNight) < 2)
	{
		iNight = iDay;
	}
}

static void ReadMainRule(pugi::xml_node rule, VIP_MAIN_RULE & Main)
{
	Main.fExpBonus = rule.attribute("ExpBonus").as_float();
	Main.iDropBonus = rule.attribute("DropBonus").as_int();
	Main.fMLExpBonus = rule.attribute("MasterExpBonus").as_float();
	Main.iMLDropBonus = rule.attribute("MasterDropBonus").as_int();
	Main.fMJExpBonus = rule.attribute("MajesticExpBonus").as_float();
	Main.iMJDropBonus = rule.attribute("MajesticDropBonus").as_int();
	Main.fOffLevelExp = rule.attribute("OffLevelExp").as_float(1.0f);
}

static void ReadMiscRule(pugi::xml_node rule, VIP_MISC_RULE & Misc)
{
	Misc.wMLMonsterMinLevel = rule.attribute("ML_MonsterMinLevel").as_int();
	Misc.wMJMonsterMinLevel = rule.attribute("MJ_MonsterMinLevel").as_int();
	Misc.dwPointPerReset = rule.attribute("PointPerResetBonus").as_int();
	Misc.bResetStayOnPosition = rule.attribute("ResetStayOnPosition").as_bool();
	Misc.bResetMoveToCharSelectWindow = rule.attribute("ResetMoveToCharSelectWindow").as_bool();
}

static void ReadEventRule(pugi::xml_node rule, VIP_EVENT_RULE & Event)
{
	for (int i = 0; i < MAX_VIP_EVENT_ENTRY; i++) Event.iEntryDailyLimit[i] = -1;
	for (int i = 0; i < MAX_VIP_GIANT_TYPE; i++) Event.iGiantTypeAwardRate[i] = 0;

	for (pugi::xml_node ev = rule.child("EntryDailyLimit").child("Event"); ev; ev = ev.next_sibling("Event"))
	{
		int iType = ev.attribute("Type").as_int(-1);

		if (iType >= 0 && iType < MAX_VIP_EVENT_ENTRY)
		{
			Event.iEntryDailyLimit[iType] = ev.attribute("Count").as_int();
		}
	}

	for (pugi::xml_node giant = rule.child("GiantTypeAwardRate").child("Giant"); giant; giant = giant.next_sibling("Giant"))
	{
		int iType = giant.attribute("Type").as_int() - 1;

		if (iType >= 0 && iType < MAX_VIP_GIANT_TYPE)
		{
			Event.iGiantTypeAwardRate[iType] = giant.attribute("Rate").as_int();
		}
	}
}

static void ReadMixRule(pugi::xml_node rule, VIP_CHAOSBOX_RATES & Rates)
{
	static const char * s_szGrades[4] = { "Normal", "Enhanced", "Socket", "Pentagram" };
	pugi::xml_node rates = rule.child("Rates");

	for (int i = 0; i < 4; i++)
	{
		pugi::xml_node grade = rates.child(s_szGrades[i]);
		Rates.PlusItem10Rate[i] = grade.attribute("Level10").as_int();
		Rates.PlusItem11Rate[i] = grade.attribute("Level11").as_int();
		Rates.PlusItem12Rate[i] = grade.attribute("Level12").as_int();
		Rates.PlusItem13Rate[i] = grade.attribute("Level13").as_int();
		Rates.PlusItem14Rate[i] = grade.attribute("Level14").as_int();
		Rates.PlusItem15Rate[i] = grade.attribute("Level15").as_int();
		Rates.PlusItemAddLuckRate[i] = grade.attribute("AddLuck").as_int();
	}

	Rates.SocketWeaponMaxRate = rates.child("Socket").attribute("SocketWeapon").as_int();

	pugi::xml_node wing = rates.child("Wing");
	Rates.Wing2MaxRate = wing.attribute("Second").as_int();
	Rates.Wing25MaxRate = wing.attribute("Monster").as_int();
	Rates.Wing3MaxRate = wing.attribute("Third_Relic").as_int();
	Rates.CapeLordMaxRate = wing.attribute("Second").as_int();
	Rates.FeatherCondorMaxRate = wing.attribute("Third_Feather").as_int();
	Rates.Wing4FeatherMaxRate = wing.attribute("Fourth_Feather").as_int();
	Rates.Wing4MaxRate = wing.attribute("Fourth_Relic").as_int();
	Rates.Wing5MaxRate = wing.attribute("Fifth_Relic").as_int();
}

static void ReadCharExtRule(pugi::xml_node rule, VIP_CHAREXT_RULE & CharExt)
{
	pugi::xml_node value = rule.child("Value");
	pugi::xml_node percent = rule.child("Percent");

	for (int i = 0; i < 11; i++)
	{
		CharExt.fValue[i] = value.attribute(s_szCharExtNames[i]).as_float();	// dump 1404B24D3: as_float, like Percent
	}

	for (int i = 0; i < 12; i++)
	{
		CharExt.fPercent[i] = percent.attribute(s_szCharExtNames[i]).as_float();
	}
}

static void ReadItemExtRule(pugi::xml_node rule, VIP_ITEMEXT_RULE & ItemExt)
{
	ItemExt.iWCoinBonus = rule.attribute("WCoinBonus").as_int();
	ItemExt.iGPBonus = rule.attribute("GPBonus").as_int();
	ItemExt.iRuudBonus = rule.attribute("RuudBonus").as_int();
	ItemExt.iZenBonus = rule.attribute("ZenBonus").as_int();
}

static void ReadBuffExtRule(pugi::xml_node rule, VIP_BUFFEXT_RULE & BuffExt)
{
	pugi::xml_node join = rule.child("JoinGameBuff");
	BuffExt.iBuffCount = 0;
	BuffExt.iDuration = join.attribute("Duration").as_int();

	char szTemp[128];
	strncpy(szTemp, join.attribute("ID").as_string("-1"), sizeof(szTemp) - 1);
	szTemp[sizeof(szTemp) - 1] = 0;

	for (char * tok = strtok(szTemp, ";"); tok != NULL && BuffExt.iBuffCount < MAX_VIP_JOIN_BUFFS; tok = strtok(NULL, ";"))
	{
		int iBuff = atoi(tok);

		if (iBuff > 0)
		{
			BuffExt.iBuffIndex[BuffExt.iBuffCount++] = iBuff;
		}
	}
}

// rule sections are lists of <Rule ID="...">, find by ID
static pugi::xml_node FindRule(pugi::xml_node section, int iID)
{
	for (pugi::xml_node rule = section.child("Rule"); rule; rule = rule.next_sibling("Rule"))
	{
		if (rule.attribute("ID").as_int(-1) == iID)
		{
			return rule;
		}
	}

	return pugi::xml_node();
}

void CVipSystem::ReadFile(char *filename)
{
	EnterCriticalSection(&this->m_criti);

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error - failed to load %s file (%s)", filename, res.description());
		LeaveCriticalSection(&this->m_criti);
		return;
	}

	this->m_bFileLoad = false;
	this->m_mapVipInfo.clear();

	pugi::xml_node vipsys = file.child("VIPSystem");
	pugi::xml_node servers = vipsys.child("VIPServers");
	pugi::xml_node viptypes = vipsys.child("VIPTypes");
	pugi::xml_node ext = vipsys.child("VipExtension");
	int iServerCode = g_ConfigRead.server.GetGameServerCode();

	// server access type (non listed servers: open access)
	this->m_bIsSendRateChangeMessage = servers.attribute("RatesChangeMessage").as_bool(false);
	this->m_iServerAccessType = VIP_ACCESS_OPEN;

	for (pugi::xml_node server = servers.child("Server"); server; server = server.next_sibling("Server"))
	{
		if (server.attribute("Code").as_int(-1) == iServerCode)
		{
			this->m_iServerAccessType = server.attribute("AccessType").as_int(VIP_ACCESS_OPEN);
		}
	}

	// dump 1404B66B0: the AccessType of this server (signed), -1 when not listed; the JoinServer requires a VIP account for
	// any value >= 0 (DS dump 14006A219), so an open server must send -1
	this->m_IsServerVIP = this->m_iServerAccessType;

	// ServerCode override for this server, Defaults otherwise
	pugi::xml_node types = viptypes.child("Defaults");

	for (pugi::xml_node code = viptypes.child("ServerCode"); code; code = code.next_sibling("ServerCode"))
	{
		if (code.attribute("ID").as_int(-1) == iServerCode)
		{
			types = code;
			break;
		}
	}

	for (pugi::xml_node vip = types.child("Vip"); vip; vip = vip.next_sibling("Vip"))
	{
		VIP_INFO_DATA m_Vip;
		memset(m_Vip.m_Rules, 0, sizeof(m_Vip.m_Rules));

		m_Vip.btType = vip.attribute("Type").as_int();
		m_Vip.iNameLangID = vip.attribute("NameLangID").as_int(-1);

		char * szName = Lang.GetVipText(0, m_Vip.iNameLangID);
		char szDefault[32];
		sprintf(szDefault, "VIP %d", m_Vip.btType);
		m_Vip.szTypeName = szName != NULL ? szName : szDefault;

		int iNight[4] = { 0, 0, 0, 0 };
		sscanf(vip.attribute("NightRatesStartEndTime").as_string("0;0;0;0"), "%d;%d;%d;%d", &iNight[0], &iNight[1], &iNight[2], &iNight[3]);
		m_Vip.wNightStartHour = iNight[0];
		m_Vip.wNightStartMinute = iNight[1];
		m_Vip.wNightEndHour = iNight[2];
		m_Vip.wNightEndMinute = iNight[3];

		int iDay, iNightID;

		ReadRuleIDs(vip.attribute("MainRuleID").as_string("0;0"), iDay, iNightID);
		ReadMainRule(FindRule(vipsys.child("MainRules"), iDay), m_Vip.m_Rules[VIP_EFFECT_DAY].m_Main);
		ReadMainRule(FindRule(vipsys.child("MainRules"), iNightID), m_Vip.m_Rules[VIP_EFFECT_NIGHT].m_Main);

		ReadRuleIDs(vip.attribute("MiscRuleID").as_string("0;0"), iDay, iNightID);
		ReadMiscRule(FindRule(vipsys.child("MiscRules"), iDay), m_Vip.m_Rules[VIP_EFFECT_DAY].m_Misc);
		ReadMiscRule(FindRule(vipsys.child("MiscRules"), iNightID), m_Vip.m_Rules[VIP_EFFECT_NIGHT].m_Misc);

		ReadRuleIDs(vip.attribute("EventRuleID").as_string("0;0"), iDay, iNightID);
		ReadEventRule(FindRule(vipsys.child("EventRules"), iDay), m_Vip.m_Rules[VIP_EFFECT_DAY].m_Event);
		ReadEventRule(FindRule(vipsys.child("EventRules"), iNightID), m_Vip.m_Rules[VIP_EFFECT_NIGHT].m_Event);

		ReadRuleIDs(vip.attribute("MixRuleID").as_string("0;0"), iDay, iNightID);
		ReadMixRule(FindRule(vipsys.child("MixRules"), iDay), m_Vip.m_Rules[VIP_EFFECT_DAY].m_ChaosBoxRates);
		ReadMixRule(FindRule(vipsys.child("MixRules"), iNightID), m_Vip.m_Rules[VIP_EFFECT_NIGHT].m_ChaosBoxRates);

		ReadRuleIDs(vip.attribute("CharExtRuleID").as_string("0;0"), iDay, iNightID);
		ReadCharExtRule(FindRule(ext.child("CharExtRules"), iDay), m_Vip.m_Rules[VIP_EFFECT_DAY].m_CharExt);
		ReadCharExtRule(FindRule(ext.child("CharExtRules"), iNightID), m_Vip.m_Rules[VIP_EFFECT_NIGHT].m_CharExt);

		ReadRuleIDs(vip.attribute("ItemExtRuleID").as_string("0;0"), iDay, iNightID);
		ReadItemExtRule(FindRule(ext.child("ItemExtRules"), iDay), m_Vip.m_Rules[VIP_EFFECT_DAY].m_ItemExt);
		ReadItemExtRule(FindRule(ext.child("ItemExtRules"), iNightID), m_Vip.m_Rules[VIP_EFFECT_NIGHT].m_ItemExt);

		ReadRuleIDs(vip.attribute("BuffExtRuleID").as_string("0;0"), iDay, iNightID);
		ReadBuffExtRule(FindRule(ext.child("BuffExtRules"), iDay), m_Vip.m_Rules[VIP_EFFECT_DAY].m_BuffExt);
		ReadBuffExtRule(FindRule(ext.child("BuffExtRules"), iNightID), m_Vip.m_Rules[VIP_EFFECT_NIGHT].m_BuffExt);

		this->m_mapVipInfo[m_Vip.btType] = m_Vip;
	}

	this->m_bFileLoad = true;
	g_Log.Add("[VIP System] Loaded %d VIP types (server code %d, access type %d)", this->m_mapVipInfo.size(), iServerCode, this->m_iServerAccessType);

	LeaveCriticalSection(&this->m_criti);
}

// night period may wrap midnight (e.g. 22:00 -> 07:30)
int CVipSystem::GetVipEffect(const VIP_INFO_DATA & Vip)
{
	SYSTEMTIME m_time;
	GetLocalTime(&m_time);

	int iNow = m_time.wHour * 60 + m_time.wMinute;
	int iStart = Vip.wNightStartHour * 60 + Vip.wNightStartMinute;
	int iEnd = Vip.wNightEndHour * 60 + Vip.wNightEndMinute;

	if (iStart == iEnd)
	{
		return VIP_EFFECT_DAY;
	}

	bool bNight = (iStart < iEnd) ? (iNow >= iStart && iNow < iEnd) : (iNow >= iStart || iNow < iEnd);

	return bNight ? VIP_EFFECT_NIGHT : VIP_EFFECT_DAY;
}

// S22 IGC.GameServer_R_dump.exe sub_1404B6220 (TimerProcQueue): day / night rate switch of the VIP users. The message
// (VIPSystem text 100 day / 101 night) uses the language of the user, as the dump does (m_iLangID, not language 0).
// The dump sends GCResSendExpEventInfo (C1:BF:52) only inside the message branch, so with the message disabled the client
// keeps the old VIP experience rate; we send it on every change (the rate did change) and keep the message optional
void CVipSystem::Run()
{
	for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		LPOBJ lpObj = &gObj[i];

		if (lpObj->Connected < PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->VipType == 0)
		{
			continue;
		}

		EnterCriticalSection(&this->m_criti);

		std::map<int, VIP_INFO_DATA>::iterator it = this->m_mapVipInfo.find(lpObj->m_PlayerData->VipType);

		if (it == this->m_mapVipInfo.end())
		{
			LeaveCriticalSection(&this->m_criti);
			continue;
		}

		int iVipEffect = this->GetVipEffect(it->second);

		LeaveCriticalSection(&this->m_criti);

		if (iVipEffect == lpObj->m_PlayerData->VipEffect)
		{
			continue;
		}

		lpObj->m_PlayerData->VipEffect = iVipEffect;

		if (this->m_bIsSendRateChangeMessage == true)
		{
			char * szMsg = Lang.GetVipText(lpObj->m_iLangID, iVipEffect == VIP_EFFECT_NIGHT ? 101 : 100);

			if (szMsg != NULL)
			{
				GSProtocol.GCServerMsgStringSend(szMsg, i, 1);
			}
		}

		GSProtocol.GCResSendExpEventInfo(i);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404B6430: users only; a type without VIP info (0 included) clears the VIP of the user
// (the dump writes type / effect -1 and the default info, our BYTE type keeps 0 = no VIP); the port kept the old values.
// The night window of GetVipEffect also wraps over midnight; the dump does not (start > end never gave the night rates)
void CVipSystem::SetVipForUser(LPOBJ lpObj, BYTE btVipType)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	EnterCriticalSection(&this->m_criti);

	std::map<int, VIP_INFO_DATA>::iterator it = this->m_mapVipInfo.find(btVipType);

	if (btVipType == 0 || it == this->m_mapVipInfo.end())
	{
		lpObj->m_PlayerData->VipType = 0;
		lpObj->m_PlayerData->VipEffect = VIP_EFFECT_NONE;

		LeaveCriticalSection(&this->m_criti);
		return;
	}

	lpObj->m_PlayerData->VipType = btVipType;
	lpObj->m_PlayerData->VipEffect = this->GetVipEffect(it->second);

	LeaveCriticalSection(&this->m_criti);

	// the JoinGameBuff buffs are applied when the character enters the game (ApplyJoinGameBuffs): here, at the account
	// authentication, gObjCharZeroSet of the character load cleared them
}

// dump 1404B6920 (JGGetCharacterInfo): BuffExtRules::JoinGameBuff, up to 10 buffs with their duration
void CVipSystem::ApplyJoinGameBuffs(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || this->m_iServerAccessType == VIP_ACCESS_EQUALITY || lpObj->m_PlayerData->VipType <= 0)
	{
		return;
	}

	if (lpObj->m_PlayerData->VipEffect < 0 || lpObj->m_PlayerData->VipEffect >= MAX_VIP_EFFECTS)
	{
		return;
	}

	EnterCriticalSection(&this->m_criti);

	std::map<int, VIP_INFO_DATA>::iterator it = this->m_mapVipInfo.find(lpObj->m_PlayerData->VipType);

	if (it == this->m_mapVipInfo.end())
	{
		LeaveCriticalSection(&this->m_criti);
		return;
	}

	VIP_BUFFEXT_RULE BuffExt = it->second.m_Rules[lpObj->m_PlayerData->VipEffect].m_BuffExt;

	LeaveCriticalSection(&this->m_criti);

	for (int i = 0; i < BuffExt.iBuffCount; i++)
	{
		if (BuffExt.iBuffIndex[i] <= 0 || BuffExt.iBuffIndex[i] == 0xFFFF)
		{
			continue;
		}

		gObjAddBuffEffect(lpObj, BuffExt.iBuffIndex[i], BuffExt.iDuration);
	}
}

// caller holds no lock; the returned pointer stays valid until the next ReadFile
const VIP_RULE_SET * CVipSystem::GetRuleSet(LPOBJ lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || this->m_iServerAccessType == VIP_ACCESS_EQUALITY)
	{
		return NULL;
	}

	if (lpObj->m_PlayerData->VipEffect < 0 || lpObj->m_PlayerData->VipEffect >= MAX_VIP_EFFECTS)
	{
		return NULL;
	}

	EnterCriticalSection(&this->m_criti);

	std::map<int, VIP_INFO_DATA>::iterator it = this->m_mapVipInfo.find(lpObj->m_PlayerData->VipType);
	const VIP_RULE_SET * lpRules = (it != this->m_mapVipInfo.end()) ? &it->second.m_Rules[lpObj->m_PlayerData->VipEffect] : NULL;

	LeaveCriticalSection(&this->m_criti);

	return lpRules;
}

float CVipSystem::GetExpBonus(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL)
	{
		return 0;
	}

	// dump 14066F682 (1404B6790 type 0): MajesticExpBonus (field 4) for majestic characters (1405282B0), MasterExpBonus (2),
	// ExpBonus (0); in Offline Levelling mode (obj+0xE0D == 2) times OffLevelExp (6) when it is above 0
	float fBonus = lpRules->m_Main.fExpBonus;

	if (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj))
	{
		fBonus = lpRules->m_Main.fMJExpBonus;
	}
	else if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj))
	{
		fBonus = lpRules->m_Main.fMLExpBonus;
	}

	if (lpObj->m_bOffLevel == true && lpRules->m_Main.fOffLevelExp > 0.0f)
	{
		fBonus *= lpRules->m_Main.fOffLevelExp;
	}

	return fBonus;
}

// S22 IGC.GameServer_R_dump.exe sub_1404B6790 (types 5 / 3 / 1, chosen at 14042F6D1): MajesticDropBonus for majestic
// characters (1405282B0), MasterDropBonus (140528280), DropBonus
int CVipSystem::GetDropBonus(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL)
	{
		return 0;
	}

	if (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj))
	{
		return lpRules->m_Main.iMJDropBonus;
	}

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj))
	{
		return lpRules->m_Main.iMLDropBonus;
	}

	return lpRules->m_Main.iDropBonus;
}

// dump 1404B6790 type 1: MJ_MonsterMinLevel for the majestic characters, ML_MonsterMinLevel otherwise
WORD CVipSystem::GetMLMonsterMinLevel(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL)
	{
		return 0;
	}

	return (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj) == true) ? lpRules->m_Misc.wMJMonsterMinLevel : lpRules->m_Misc.wMLMonsterMinLevel;
}

DWORD CVipSystem::GetPointPerReset(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_Misc.dwPointPerReset : 0;
}

bool CVipSystem::GetResetStayOnPosition(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_Misc.bResetStayOnPosition : false;
}

bool CVipSystem::GetResetMoveToCharSelectWindow(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_Misc.bResetMoveToCharSelectWindow : false;
}

int CVipSystem::GetGiantTypeAwardRate(LPOBJ lpObj, int iGiantType)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL || iGiantType < 1 || iGiantType > MAX_VIP_GIANT_TYPE)
	{
		return 0;
	}

	return lpRules->m_Event.iGiantTypeAwardRate[iGiantType - 1];
}

// S22 IGC.GameServer_R_dump.exe sub_1404B6790 (rule type 2, default -1) -> sub_1404B6B20 fields 0..7: the EntryDailyLimit Count of
// the VIP Event Type of the current (day / night) EventRules rule; -1 without a VIP rule or an entry of that type
int CVipSystem::GetEntryDailyLimit(LPOBJ lpObj, int iEventType)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL || iEventType < 0 || iEventType >= MAX_VIP_EVENT_ENTRY)
	{
		return -1;
	}

	return lpRules->m_Event.iEntryDailyLimit[iEventType];
}

int CVipSystem::GetPlusItemMixRate(LPOBJ lpObj, int iMixType, int iItemGrade)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL || iItemGrade < 0 || iItemGrade >= 4)
	{
		return 0;
	}

	const VIP_CHAOSBOX_RATES & Rates = lpRules->m_ChaosBoxRates;

	switch (iMixType)
	{
		case ENCHANT_MIX_PLUS_ITEM_10: return Rates.PlusItem10Rate[iItemGrade];
		case ENCHANT_MIX_PLUS_ITEM_11: return Rates.PlusItem11Rate[iItemGrade];
		case ENCHANT_MIX_PLUS_ITEM_12: return Rates.PlusItem12Rate[iItemGrade];
		case ENCHANT_MIX_PLUS_ITEM_13: return Rates.PlusItem13Rate[iItemGrade];
		case ENCHANT_MIX_PLUS_ITEM_14: return Rates.PlusItem14Rate[iItemGrade];
		case ENCHANT_MIX_PLUS_ITEM_15: return Rates.PlusItem15Rate[iItemGrade];
	}

	return 0;
}

int CVipSystem::GetPlusItemAddLuckRate(LPOBJ lpObj, int iItemGrade)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL || iItemGrade < 0 || iItemGrade >= 4)
	{
		return 0;
	}

	return lpRules->m_ChaosBoxRates.PlusItemAddLuckRate[iItemGrade];
}

int CVipSystem::GetWing2ndRate(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ChaosBoxRates.Wing2MaxRate : 0;
}

int CVipSystem::GetWing25Rate(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ChaosBoxRates.Wing25MaxRate : 0;
}

int CVipSystem::GetWing3rdRate(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ChaosBoxRates.Wing3MaxRate : 0;
}

int CVipSystem::GetFeatherOfCondorRate(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ChaosBoxRates.FeatherCondorMaxRate : 0;
}

int CVipSystem::GetWing4FeatherRate(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ChaosBoxRates.Wing4FeatherMaxRate : 0;
}

int CVipSystem::GetWing4Rate(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ChaosBoxRates.Wing4MaxRate : 0;
}

int CVipSystem::GetWing5Rate(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ChaosBoxRates.Wing5MaxRate : 0;
}

int CVipSystem::GetZenBonus(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ItemExt.iZenBonus : 0;
}

int CVipSystem::GetWCoinBonus(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ItemExt.iWCoinBonus : 0;
}

int CVipSystem::GetGPBonus(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ItemExt.iGPBonus : 0;
}

int CVipSystem::GetRuudBonus(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? lpRules->m_ItemExt.iRuudBonus : 0;
}

const VIP_CHAREXT_RULE * CVipSystem::GetCharExtRule(LPOBJ lpObj)
{
	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);
	return lpRules != NULL ? &lpRules->m_CharExt : NULL;
}

// dump 1404B65B0: a player whose VIP type is in the file, the server access type not -2 (equality)
bool CVipSystem::IsVipUser(LPOBJ lpObj)
{
	return this->GetRuleSet(lpObj) != NULL;
}

// dump 1404B6790 (type 4) -> 1404B6E80: CharExtRules field of the current (day / night) rule, 0 without one.
// The dump also needs the 'Custom Ranks & Extended VIP System' plugin flag (g_VipSystem+9, set outside the loader by the
// plugin licence); the port reads VipExtension unconditionally, as it does for ItemExtRules / BuffExtRules
float CVipSystem::GetCharExtValue(LPOBJ lpObj, int iField)
{
	if (iField < 0 || iField >= VIP_CHAREXT_FIELD_COUNT)
	{
		return 0.0f;
	}

	const VIP_RULE_SET * lpRules = this->GetRuleSet(lpObj);

	if (lpRules == NULL)
	{
		return 0.0f;
	}

	return (iField <= VIP_CHAREXT_VAL_DAMAGE_DEC) ? lpRules->m_CharExt.fValue[iField] : lpRules->m_CharExt.fPercent[iField - VIP_CHAREXT_PCT_HP];
}

// dump 14057C120 (1405846BE..140584A15, after the guild buffs, before CalcMLSkillItemOption): defense, defense rate,
// attack rate (percent then value), magic damage max / min (value then percent), damage decrease value / percent
void CVipSystem::CalcCharacterExt(LPOBJ lpObj)
{
	if (this->IsVipUser(lpObj) == false)
	{
		return;
	}

	float fValue = (float)lpObj->m_Defense;	// obj+0xA58
	lpObj->m_Defense = (int)(this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_DEFENSE) * fValue / 100.0f + fValue);
	lpObj->m_Defense = (int)((float)lpObj->m_Defense + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_DEFENSE));

	fValue = (float)lpObj->m_SuccessfulBlocking;	// obj+0xA60
	lpObj->m_SuccessfulBlocking = (int)(this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_DEFENSE_RATE) * fValue / 100.0f + fValue);
	lpObj->m_SuccessfulBlocking = (int)((float)lpObj->m_SuccessfulBlocking + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_DEFENSE_RATE));

	fValue = (float)lpObj->m_AttackRating;	// obj+0xA48
	lpObj->m_AttackRating = (int)(this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_ATTACK_RATE) * fValue / 100.0f + fValue);
	lpObj->m_AttackRating = (int)((float)lpObj->m_AttackRating + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_ATTACK_RATE));

	int iValue = (int)((float)lpObj->m_MagicDamageMax + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_MAGIC_DAMAGE));	// obj+0xA24
	lpObj->m_MagicDamageMax = iValue;
	lpObj->m_MagicDamageMax = (int)((float)lpObj->m_MagicDamageMax + this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_MAGIC_DAMAGE) * (float)iValue / 100.0f);

	iValue = (int)((float)lpObj->m_MagicDamageMin + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_MAGIC_DAMAGE));	// obj+0xA20
	lpObj->m_MagicDamageMin = iValue;
	lpObj->m_MagicDamageMin = (int)((float)lpObj->m_MagicDamageMin + this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_MAGIC_DAMAGE) * (float)iValue / 100.0f);

	lpObj->m_iDamageDecrease = (int)((float)lpObj->m_iDamageDecrease + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_DAMAGE_DEC));	// obj+0x10C
	lpObj->DamageMinus = (BYTE)(int)((float)lpObj->DamageMinus + this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_DAMAGE_DEC));	// obj+0x108 (BYTE), the percent is added as is
}

// dump 14057C120 (140584CA1..140584EF8, after gObjSetBP, before the max life / mana / SD / AG are sent): life, mana, SD, AG
// (percent of the max, then value)
void CVipSystem::CalcCharacterExtGauge(LPOBJ lpObj)
{
	if (this->IsVipUser(lpObj) == false)
	{
		return;
	}

	lpObj->AddLife = (int)((double)this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_HP) * lpObj->MaxLife / 100.0 + (double)lpObj->AddLife);
	lpObj->AddLife = (int)((float)lpObj->AddLife + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_HP));

	lpObj->AddMana = (int)((double)this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_MP) * lpObj->MaxMana / 100.0 + (double)lpObj->AddMana);
	lpObj->AddMana = (int)((float)lpObj->AddMana + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_MP));

	lpObj->iAddShield = (int)((float)lpObj->iAddShield + this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_SD) * (float)lpObj->iMaxShield / 100.0f);
	lpObj->iAddShield = (int)((float)lpObj->iAddShield + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_SD));

	lpObj->AddBP = (int)((float)lpObj->AddBP + this->GetCharExtValue(lpObj, VIP_CHAREXT_PCT_AG) * (float)lpObj->MaxBP / 100.0f);
	lpObj->AddBP = (int)((float)lpObj->AddBP + this->GetCharExtValue(lpObj, VIP_CHAREXT_VAL_AG));
}

// dump 140561A80 (140564906..140564A0C, player attacker, not a reflect, after the extended options): PvP or PvM damage,
// percent (when > 0) then value
// Local extraction of S22 IGC.GameServer_R_dump.exe sub_140561A80, 140564906..140564A0C; signed64 damage.
void CVipSystem::AttackDamageExt(LPOBJ lpObj, LPOBJ lpTargetObj, INT64 & AttackDamage)
{
	if (this->IsVipUser(lpObj) == false)
	{
		return;
	}

	bool bPvP = (lpTargetObj->Type == OBJ_USER);
	int iPercent = (int)this->GetCharExtValue(lpObj, bPvP ? VIP_CHAREXT_PCT_PVP_DAMAGE : VIP_CHAREXT_PCT_PVM_DAMAGE);

	if (iPercent > 0)
	{
		AttackDamage += AttackDamage * iPercent / 100;
	}

	AttackDamage = (INT64)((float)AttackDamage + this->GetCharExtValue(lpObj, bPvP ? VIP_CHAREXT_VAL_PVP_DAMAGE : VIP_CHAREXT_VAL_PVM_DAMAGE));
}

// dump 140561A80 (1405650FD, player target) / CDarkSpirit::Attack 1403967AB / CMuunAttack::Attack 14054F5E2 /
// CWeapon 1406AC33C: the hit taken by a VIP player keeps (100 - AbsorptionBonus) %
void CVipSystem::AbsorbDamageExt(LPOBJ lpTargetObj, int & AttackDamage)
{
	if (lpTargetObj->Type != OBJ_USER || this->IsVipUser(lpTargetObj) == false)
	{
		return;
	}

	float fRate = (float)(100.0 - (double)this->GetCharExtValue(lpTargetObj, VIP_CHAREXT_PCT_ABSORPTION));

	if (fRate > 0.0f)
	{
		AttackDamage = (int)((float)AttackDamage * fRate / 100.0f);
	}
}

// Local extraction of S22 IGC.GameServer_R_dump.exe sub_140561A80, 1405650FD..140565176.
// The original main core converts signed64 to float and back; the existing int overload serves the native32 companion/weapon paths.
void CVipSystem::AbsorbDamageExt(LPOBJ lpTargetObj, INT64 & AttackDamage)
{
	if (lpTargetObj->Type != OBJ_USER || this->IsVipUser(lpTargetObj) == false)
	{
		return;
	}

	float fRate = (float)(100.0 - (double)this->GetCharExtValue(lpTargetObj, VIP_CHAREXT_PCT_ABSORPTION));

	if (fRate > 0.0f)
	{
		AttackDamage = (INT64)((float)AttackDamage * fRate / 100.0f);
	}
}

// dump 1404B6630 (1404B65F0 for a player's VipType): the level of a VIP type, its type when VipSystem.xml has it, -1 otherwise
short CVipSystem::GetVipLevel(int iVipType)
{
	if (iVipType < 0 || iVipType > 99)
	{
		return -1;
	}

	EnterCriticalSection(&this->m_criti);

	short sLevel = (this->m_mapVipInfo.find(iVipType) != this->m_mapVipInfo.end()) ? (short)iVipType : -1;

	LeaveCriticalSection(&this->m_criti);

	return sLevel;
}

// S22 IGC.GameServer_R_dump.exe sub_1404B6660: AccessType + 2 > 1 (neither -1 open nor -2 equality) and the type is a VIP type
// of the file (1404B7010: 0..99 with its entry); GameServerInfoSend (140400949) sends the gold play types for such a server
bool CVipSystem::IsVipServer()
{
	if (this->m_iServerAccessType == VIP_ACCESS_OPEN || this->m_iServerAccessType == VIP_ACCESS_EQUALITY)
	{
		return false;
	}

	return this->GetVipLevel(this->m_iServerAccessType) != -1;
}

// dump 1404B6740: types 0..99, the name is the Lang VIP text NameLangID in the language of the receiver (the port keeps the
// default language name read at load when the language has no such text)
char * CVipSystem::GetVipName(int iLangID, int iVipType)
{
	if (iVipType < 0 || iVipType > 99)
	{
		return "None";
	}

	EnterCriticalSection(&this->m_criti);

	std::map<int, VIP_INFO_DATA>::iterator it = this->m_mapVipInfo.find(iVipType);

	if (it == this->m_mapVipInfo.end())
	{
		LeaveCriticalSection(&this->m_criti);
		return "None";
	}

	char * szVipName = Lang.GetVipText(iLangID, it->second.iNameLangID);

	if (szVipName == NULL)
	{
		szVipName = (char *)it->second.szTypeName.c_str();
	}

	LeaveCriticalSection(&this->m_criti);

	return szVipName;
}
