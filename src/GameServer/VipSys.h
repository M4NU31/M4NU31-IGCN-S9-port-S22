//////////////////////////////////////////////////////////////////////
// VipSys.h
// S22 VIPSystem.xml: VIP types (Defaults / ServerCode override) pointing to rule sets by ID, day;night pairs
#ifndef VIPSYS_H
#define VIPSYS_H

#include "user.h"

#define VIP_EFFECT_NONE -1
#define VIP_EFFECT_DAY 0
#define VIP_EFFECT_NIGHT 1

#define MAX_VIP_EFFECTS 2
#define MAX_VIP_JOIN_BUFFS 10
#define MAX_VIP_EVENT_ENTRY 8	// EventRules EntryDailyLimit Type 0..7
#define MAX_VIP_GIANT_TYPE 3

// VIPServers::Server AccessType
#define VIP_ACCESS_EQUALITY	-2	// anyone, no VIP benefits
#define VIP_ACCESS_OPEN		-1	// anyone, VIP benefits applied

// MainRules::Rule
struct VIP_MAIN_RULE
{
	float fExpBonus;
	int iDropBonus;
	float fMLExpBonus;
	int iMLDropBonus;
	float fMJExpBonus;
	int iMJDropBonus;
	float fOffLevelExp;
};

// MiscRules::Rule
struct VIP_MISC_RULE
{
	WORD wMLMonsterMinLevel;
	WORD wMJMonsterMinLevel;
	DWORD dwPointPerReset;
	bool bResetStayOnPosition;
	bool bResetMoveToCharSelectWindow;
};

// EventRules::Rule
struct VIP_EVENT_RULE
{
	int iEntryDailyLimit[MAX_VIP_EVENT_ENTRY];	// -1 = not limited by VIP (EventMapPoint.xml)
	int iGiantTypeAwardRate[MAX_VIP_GIANT_TYPE];
};

// MixRules::Rule::Rates
struct VIP_CHAOSBOX_RATES
{
	BYTE PlusItem10Rate[4];	// Normal, Enhanced, Socket, Pentagram
	BYTE PlusItem11Rate[4];
	BYTE PlusItem12Rate[4];
	BYTE PlusItem13Rate[4];
	BYTE PlusItem14Rate[4];
	BYTE PlusItem15Rate[4];
	BYTE PlusItemAddLuckRate[4];

	BYTE SocketWeaponMaxRate;

	BYTE Wing2MaxRate;			// Wing Second
	BYTE Wing25MaxRate;			// Wing Monster
	BYTE Wing3MaxRate;			// Wing Third_Relic
	BYTE CapeLordMaxRate;		// S22 has no separate cape rate, uses Second
	BYTE FeatherCondorMaxRate;	// Wing Third_Feather
	BYTE Wing4FeatherMaxRate;	// Wing Fourth_Feather
	BYTE Wing4MaxRate;			// Wing Fourth_Relic
	BYTE Wing5MaxRate;			// Wing Fifth_Relic
};

// VipExtension::CharExtRules::Rule (dump: rule +4 Percent[12], +0x34 Value[11], all read with as_float)
struct VIP_CHAREXT_RULE
{
	float fValue[11];	// HP MP SD AG PvPAttackDamage PvMAttackDamage AttackRate MagicDamage Defense DefenseRate DamageDec
	float fPercent[12];	// same + Absorption
};

// field index of the dump getter 1404B6790 (type 4) -> 1404B6E80: 0..10 Value, 11..22 Percent
enum VIP_CHAREXT_FIELD
{
	VIP_CHAREXT_VAL_HP = 0,
	VIP_CHAREXT_VAL_MP = 1,
	VIP_CHAREXT_VAL_SD = 2,
	VIP_CHAREXT_VAL_AG = 3,
	VIP_CHAREXT_VAL_PVP_DAMAGE = 4,
	VIP_CHAREXT_VAL_PVM_DAMAGE = 5,
	VIP_CHAREXT_VAL_ATTACK_RATE = 6,
	VIP_CHAREXT_VAL_MAGIC_DAMAGE = 7,
	VIP_CHAREXT_VAL_DEFENSE = 8,
	VIP_CHAREXT_VAL_DEFENSE_RATE = 9,
	VIP_CHAREXT_VAL_DAMAGE_DEC = 10,
	VIP_CHAREXT_PCT_HP = 11,
	VIP_CHAREXT_PCT_MP = 12,
	VIP_CHAREXT_PCT_SD = 13,
	VIP_CHAREXT_PCT_AG = 14,
	VIP_CHAREXT_PCT_PVP_DAMAGE = 15,
	VIP_CHAREXT_PCT_PVM_DAMAGE = 16,
	VIP_CHAREXT_PCT_ATTACK_RATE = 17,
	VIP_CHAREXT_PCT_MAGIC_DAMAGE = 18,
	VIP_CHAREXT_PCT_DEFENSE = 19,
	VIP_CHAREXT_PCT_DEFENSE_RATE = 20,
	VIP_CHAREXT_PCT_DAMAGE_DEC = 21,
	VIP_CHAREXT_PCT_ABSORPTION = 22,
	VIP_CHAREXT_FIELD_COUNT = 23
};

// VipExtension::ItemExtRules::Rule
struct VIP_ITEMEXT_RULE
{
	int iWCoinBonus;
	int iGPBonus;
	int iRuudBonus;
	int iZenBonus;
};

// VipExtension::BuffExtRules::Rule
struct VIP_BUFFEXT_RULE
{
	int iBuffIndex[MAX_VIP_JOIN_BUFFS];
	int iBuffCount;
	int iDuration;
};

struct VIP_RULE_SET
{
	VIP_MAIN_RULE m_Main;
	VIP_MISC_RULE m_Misc;
	VIP_EVENT_RULE m_Event;
	VIP_CHAOSBOX_RATES m_ChaosBoxRates;
	VIP_CHAREXT_RULE m_CharExt;
	VIP_ITEMEXT_RULE m_ItemExt;
	VIP_BUFFEXT_RULE m_BuffExt;
};

struct VIP_INFO_DATA
{
	BYTE btType;
	int iNameLangID;
	std::string szTypeName;
	WORD wNightStartHour;
	WORD wNightStartMinute;
	WORD wNightEndHour;
	WORD wNightEndMinute;
	VIP_RULE_SET m_Rules[MAX_VIP_EFFECTS];	// day, night
};

class CVipSystem
{
public:

	CVipSystem();
	~CVipSystem();

	void ReadFile(char *filename);

	void Run();
	void SetVipForUser(OBJECTSTRUCT * lpObj, BYTE btVipType);
	void ApplyJoinGameBuffs(OBJECTSTRUCT * lpObj);	// dump 1404B6920

	float GetExpBonus(OBJECTSTRUCT * lpObj);
	int GetDropBonus(OBJECTSTRUCT * lpObj);
	WORD GetMLMonsterMinLevel(OBJECTSTRUCT * lpObj);
	DWORD GetPointPerReset(OBJECTSTRUCT * lpObj);
	bool GetResetStayOnPosition(OBJECTSTRUCT * lpObj);
	bool GetResetMoveToCharSelectWindow(OBJECTSTRUCT * lpObj);
	int GetGiantTypeAwardRate(OBJECTSTRUCT * lpObj, int iGiantType);
	int GetEntryDailyLimit(OBJECTSTRUCT * lpObj, int iEventType);	// dump 1404B6790 type 2 -> 1404B6B20 fields 0..7, -1 = none
	int GetPlusItemMixRate(OBJECTSTRUCT * lpObj, int iMixType, int iItemGrade);
	int GetPlusItemAddLuckRate(OBJECTSTRUCT * lpObj, int iItemGrade);
	int GetWing2ndRate(OBJECTSTRUCT * lpObj);
	int GetWing25Rate(OBJECTSTRUCT * lpObj);	// MixRules Wing Monster (1404B6790 type 3, 5)
	int GetWing3rdRate(OBJECTSTRUCT * lpObj);
	int GetFeatherOfCondorRate(OBJECTSTRUCT * lpObj);
	int GetWing4FeatherRate(OBJECTSTRUCT * lpObj);
	int GetWing4Rate(OBJECTSTRUCT * lpObj);
	int GetWing5Rate(OBJECTSTRUCT * lpObj);
	int GetZenBonus(OBJECTSTRUCT * lpObj);
	int GetWCoinBonus(OBJECTSTRUCT * lpObj);
	int GetGPBonus(OBJECTSTRUCT * lpObj);
	int GetRuudBonus(OBJECTSTRUCT * lpObj);
	const VIP_CHAREXT_RULE * GetCharExtRule(OBJECTSTRUCT * lpObj);
	bool IsVipUser(OBJECTSTRUCT * lpObj);	// dump 1404B65B0
	float GetCharExtValue(OBJECTSTRUCT * lpObj, int iField);	// dump 1404B6790 type 4 -> 1404B6E80
	void CalcCharacterExt(OBJECTSTRUCT * lpObj);	// dump 14057C120 (1405846BE..140584A15)
	void CalcCharacterExtGauge(OBJECTSTRUCT * lpObj);	// dump 14057C120 (140584CA1..140584EF8)
	void AttackDamageExt(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, INT64 & AttackDamage);	// dump 140561A80 (140564906..140564A0C)
	void AbsorbDamageExt(OBJECTSTRUCT * lpTargetObj, int & AttackDamage);	// dump 140561A80 (1405650FD) / 140395E40 / 14054EF90 / 1406AC0D0
	void AbsorbDamageExt(OBJECTSTRUCT * lpTargetObj, INT64 & AttackDamage);	// sub_140561A80: signed64 core, preserves the native32 overload above.

	int IsServerVIP() { return this->m_IsServerVIP; }
	int GetServerAccessType() { return this->m_iServerAccessType; }
	char * GetVipName(int iLangID, int iVipType);	// dump 1404B6740: the Lang VIP text (section 5) of the type in the language, "None" if no type
	short GetVipLevel(int iVipType);	// dump 1404B6630
	bool IsVipServer();	// dump 1404B6660: the AccessType of this server is a VIP type of the file (not -1 open / -2 equality)

private:
	const VIP_RULE_SET * GetRuleSet(OBJECTSTRUCT * lpObj);
	int GetVipEffect(const VIP_INFO_DATA & Vip);

	bool m_bFileLoad;
	int m_IsServerVIP;	// AccessType sent to the JoinServer: -1 = open, >= 0 = minimum VIP type to join
	int m_iServerAccessType;

	bool m_bIsSendRateChangeMessage;

	std::map<int, VIP_INFO_DATA> m_mapVipInfo;
	CRITICAL_SECTION m_criti;

};

extern CVipSystem g_VipSystem;

#endif
