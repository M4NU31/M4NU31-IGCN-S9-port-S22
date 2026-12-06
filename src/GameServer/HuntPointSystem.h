//////////////////////////////////////////////////////////////////////
// HuntPointSystem.h
// S22 Plugins\HuntPointSystem.xml (dump CHuntPointSystem, object 141293400, code 1402C79D0..1402D0940).
// Every character has HuntPoints (StarterhuntPoint) that are spent killing monsters on the HuntPointMaps; each hunt map
// rotates (AttMapTime) to one of the 16 buffs and the kills raffle percent between the buffs, whose effect grows with the
// HuntPoints and the percent. /huntbattle sends the character to a PvP area to steal points, the item quests add fixed
// bonus to the buffs and the DataServer transforms part of the points into Inactive points every week.
// DataServer C3:70 load, C3:71 save, C3:72 weekly reset, C3:73 daily reset (IGC_HuntPoint); client FA:B7 buff tooltip.
#ifndef HUNTPOINTSYSTEM_H
#define HUNTPOINTSYSTEM_H

#pragma once

#include "prodef.h"
#include <vector>
#include <string>
#include <map>

#define MAX_HUNTPOINT_BUFF			16	// buff ids 0..15 (dump CObjCalCharacter switch 1402CE3F0)
#define MAX_HUNTPOINT_GSCODE		20	// GSCodeActive
#define MAX_HUNTPOINT_MAP			200	// HuntPointMaps 0..199 (MAX_NUMBER_MAP)
#define MAX_HUNTPOINT_QUEST			100	// IGC_HuntPoint.QuestState, one byte per quest id
#define MAX_HUNTPOINT_QUEST_ITEM	5
#define MAX_HUNTPOINT_AREA_ITEM		3	// area 0 = battle (/huntbattle), area 1 = renew / hunt map duel, area 2 = exit
#define HUNTPOINT_BUFF_TEXT_LEN		100

enum HUNTPOINT_BUFF_TYPE	// BuffSettings Id (dump 1402CE3F0)
{
	HUNTPOINT_BUFF_DEFENSE = 0,
	HUNTPOINT_BUFF_MANA = 1,
	HUNTPOINT_BUFF_HP = 2,
	HUNTPOINT_BUFF_HP_RECOVERY = 3,	// no effect in the dump
	HUNTPOINT_BUFF_DAMAGE = 4,
	HUNTPOINT_BUFF_WIZARDRY = 5,
	HUNTPOINT_BUFF_CRITICAL_DAMAGE = 6,
	HUNTPOINT_BUFF_EXCELLENT_DAMAGE = 7,
	HUNTPOINT_BUFF_ELEMENTAL_DAMAGE = 8,
	HUNTPOINT_BUFF_ELEMENTAL_DEFENSE = 9,
	HUNTPOINT_BUFF_DAMAGE_REDUCTION = 10,
	HUNTPOINT_BUFF_DAMAGE_REFLECT = 11,
	HUNTPOINT_BUFF_MAX_SD = 12,
	HUNTPOINT_BUFF_IGNORE_DEFENSE = 13,
	HUNTPOINT_BUFF_TRIPLE_DAMAGE = 14,
	HUNTPOINT_BUFF_DOUBLE_DAMAGE = 15,
};

enum HUNTPOINT_LEAVE_TYPE	// second argument of CHuntPointSystem::LeaveBattle (dump 1402CCFC0)
{
	HUNTPOINT_LEAVE_RENEW = 0,	// dead with RenewBattle, joins again
	HUNTPOINT_LEAVE_CLOSE = 1,	// game close / dead: the position is set inside the exit area
	HUNTPOINT_LEAVE_TIMEOUT = 2,	// time over / weekly reset: teleported to the exit area
	HUNTPOINT_LEAVE_FLEE = 3,	// left the battle area / server move
};

struct HUNTPOINT_BUFF_INFO	// dump 80 bytes, vector at object+896
{
	HUNTPOINT_BUFF_INFO()
	{
		this->wId = 0;
		this->bEnable = false;
		this->bAllowUp = false;
		this->iHuntDiv = 0;
		this->iMax = 0;
		this->bIsPercent = false;
		this->iMinWorkPercent = 0;
		this->iMinLevel = 0;
		this->iMinMasterLevel = 0;
		this->iMinReset = 0;
		this->iMinMasterReset = 0;
	}

	WORD wId;	// +0
	std::string strName;	// +8
	bool bEnable;	// +40
	bool bAllowUp;	// +41, the buff can be raffled on its hunt maps
	int iHuntDiv;	// +44
	int iMax;	// +48
	bool bIsPercent;	// +52
	int iMinWorkPercent;	// +56
	int iMinLevel;	// +60
	int iMinMasterLevel;	// +64
	int iMinReset;	// +68
	int iMinMasterReset;	// +72
};

struct HUNTPOINT_AREA	// dump 6 bytes, vector at object+1008
{
	BYTE btId;
	BYTE btMap;
	BYTE btX1;
	BYTE btX2;
	BYTE btY1;
	BYTE btY2;
};

struct HUNTPOINT_QUEST_POINT
{
	WORD wBuffId;
	int iReward;
};

struct HUNTPOINT_QUEST_INFO	// dump 72 bytes, vector at object+1040
{
	HUNTPOINT_QUEST_INFO()
	{
		this->iId = 0;
		this->iMinReset = 0;
		memset(this->szName, 0, sizeof(this->szName));
		memset(this->wItems, 0, sizeof(this->wItems));
		this->iItemCount = 0;
	}

	int iId;	// +0, index in IGC_HuntPoint.QuestState
	int iMinReset;	// +4
	char szName[20];	// +8
	WORD wItems[MAX_HUNTPOINT_QUEST_ITEM];	// +28, ItemCategory * 512 + Index, +15 items
	int iItemCount;	// +40, items that are not 0
	std::vector<HUNTPOINT_QUEST_POINT> vtPoints;	// +48
};

struct HUNTPOINT_BUFF_PERCENT	// dump 16 bytes, std::pair<int, double>
{
	int iId;
	double dValue;
};

struct HUNTPOINT_USER	// dump PlayerData+74976..75255
{
	void Clear()
	{
		this->bLoad = false;
		this->iHuntPoint = 0;
		this->iInactive = 0;
		this->iMonsters = 0;
		this->iRaffleCount = 0;
		this->iWeekMonsters = 0;
		this->vtQuestBonus.clear();
		this->vtBuffPercent.clear();
		memset(this->btQuestState, 0, sizeof(this->btQuestState));
		this->bBattleWait = false;
		this->iBattleWaitCount = 0;
		memset(this->iBuffValue, 0, sizeof(this->iBuffValue));
		this->bInBattle = false;
		this->iBattleTime = 0;
		this->iSavedHuntPoint = 0;
		this->iSavedInactive = 0;
		this->iConqueredInactive = 0;
		this->iBattleKills = 0;
		this->iSavedPkLevel = 0;
		this->iSavedPkCount = 0;
		this->btSavedMap = 0;
		this->btSavedX = 0;
		this->btSavedY = 0;
	}

	bool bLoad;	// +74976, DataServer answer received
	int iHuntPoint;	// +74980
	int iInactive;	// +74984
	int iMonsters;	// +74988, kills of the day (MaxDayMonsterPerVip)
	int iRaffleCount;	// +74992, kills after the daily maximum (BuffRaffleAfterMaxMonster)
	int iWeekMonsters;	// +74996
	std::vector<HUNTPOINT_BUFF_PERCENT> vtQuestBonus;	// +75000, item quest bonus per buff (IGC_HuntPoint.Quest)
	std::vector<HUNTPOINT_BUFF_PERCENT> vtBuffPercent;	// +75024, hunt percent per buff (IGC_HuntPoint.Buffs)
	BYTE btQuestState[MAX_HUNTPOINT_QUEST];	// +75048, 1 = item quest completed
	bool bBattleWait;	// +75148, /huntbattle countdown
	int iBattleWaitCount;	// +75152
	int iBuffValue[MAX_HUNTPOINT_BUFF];	// +75156, effect of every buff (CHuntPointSystem::CalcBuffs)
	bool bInBattle;	// +75220, from here to +75255 the server move session block (MAPSVR_SESSION_DATA, dump 1402CD450)
	int iBattleTime;	// +75224, InvisibleTime + RemoveTime seconds, -1 = removed after death
	int iSavedHuntPoint;	// +75228, HuntPoints when the battle started (the battle losses go here)
	int iSavedInactive;	// +75232
	int iConqueredInactive;	// +75236
	int iBattleKills;	// +75240
	int iSavedPkLevel;	// +75244
	int iSavedPkCount;	// +75248
	BYTE btSavedMap;	// +75252, position where the battle started
	BYTE btSavedX;	// +75253
	BYTE btSavedY;	// +75254
};

#pragma pack (1)
struct SDHP_REQ_HUNTPOINT_LOAD	// C1 C3:70 to the DataServer, 20 bytes (dump 1403CE4E0, DS 140028260)
{
	PBMSG_HEAD2 h;
	char Name[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad;	// 15
	int aIndex;	// 16
};

struct SDHP_ANS_HUNTPOINT_LOAD	// C2 C3:70 from the DataServer, 740 bytes (dump 1403CE7C0)
{
	PWMSG_HEAD2 h;
	BYTE btPad[3];	// 5
	int aIndex;	// 8
	char Name[12];	// 12
	int iHuntPoint;	// 24
	int iMonsters;	// 28
	char szBuffs[300];	// 32
	int iInactive;	// 332
	char szQuest[300];	// 336
	BYTE btQuestState[MAX_HUNTPOINT_QUEST];	// 636
	int iWeekMonsters;	// 736
};

struct SDHP_REQ_HUNTPOINT_SAVE	// C2 C3:71 to the DataServer, 732 bytes (dump 1403CE5A0, DS 1400284E0)
{
	PWMSG_HEAD2 h;
	char Name[MAX_ACCOUNT_LEN + 1];	// 5
	int iHuntPoint;	// 16
	int iMonsters;	// 20
	char szBuffs[300];	// 24
	int iInactive;	// 324
	char szQuest[300];	// 328
	BYTE btQuestState[MAX_HUNTPOINT_QUEST];	// 628
	int iWeekMonsters;	// 728
};

struct SDHP_REQ_HUNTPOINT_WEEKLY_RESET	// C1 C3:72 to the DataServer, 12 bytes (dump 1403CEA90, DS 1400286E0)
{
	PBMSG_HEAD2 h;
	int iTransformPercent;	// 4 - WeekTransformPercent
	int iWeekMonsterCount;	// 8 - only for WeekMonsters < WeekMonsterCount
};

struct SDHP_REQ_HUNTPOINT_DAILY_RESET	// C1 C3:73 to the DataServer, 4 bytes (dump 1403CEB10, DS 140028720)
{
	PBMSG_HEAD2 h;
};

struct PMSG_HUNTPOINT_BUFF_LINE	// 101 bytes
{
	BYTE btEnable;	// 0
	char szText[HUNTPOINT_BUFF_TEXT_LEN];	// 1 - "<name> <value> (<percent>%) <up>"
};

struct PMSG_HUNTPOINT_INFO	// C2 FA:B7, 1932 bytes (dump 1402D4420): tooltip of the hunt point buff
{
	PWMSG_HEAD2 h;
	BYTE btPad[3];	// 5
	int iHuntPoint;	// 8
	int iInactive;	// 12
	PMSG_HUNTPOINT_BUFF_LINE Buff[MAX_HUNTPOINT_BUFF];	// 16
	char szTitle[HUNTPOINT_BUFF_TEXT_LEN];	// 1632 - Language 43
	char szHuntPointName[HUNTPOINT_BUFF_TEXT_LEN];	// 1732 - Language 45
	char szInactiveName[HUNTPOINT_BUFF_TEXT_LEN];	// 1832 - Language 44
};
#pragma pack ()

static_assert(sizeof(SDHP_REQ_HUNTPOINT_LOAD) == 20, "SDHP_REQ_HUNTPOINT_LOAD must be 20 bytes");
static_assert(sizeof(SDHP_ANS_HUNTPOINT_LOAD) == 740, "SDHP_ANS_HUNTPOINT_LOAD must be 740 bytes");
static_assert(sizeof(SDHP_REQ_HUNTPOINT_SAVE) == 732, "SDHP_REQ_HUNTPOINT_SAVE must be 732 bytes");
static_assert(sizeof(SDHP_REQ_HUNTPOINT_WEEKLY_RESET) == 12, "SDHP_REQ_HUNTPOINT_WEEKLY_RESET must be 12 bytes");
static_assert(sizeof(SDHP_REQ_HUNTPOINT_DAILY_RESET) == 4, "SDHP_REQ_HUNTPOINT_DAILY_RESET must be 4 bytes");
static_assert(sizeof(PMSG_HUNTPOINT_BUFF_LINE) == 101, "PMSG_HUNTPOINT_BUFF_LINE must be 101 bytes");
static_assert(sizeof(PMSG_HUNTPOINT_INFO) == 1932, "PMSG_HUNTPOINT_INFO must be 1932 bytes");

struct OBJECTSTRUCT;
struct MAPSVR_SESSION_DATA;

class CHuntPointSystem
{
public:
	CHuntPointSystem();	// dump 1402C79D0
	virtual ~CHuntPointSystem();

	void Load(LPSTR szFile);	// dump 1402C7BB0
	bool IsEnable() { return this->m_bEnable; }
	bool IsBattleEnable() { return this->m_bBattleEnable; }	// dump 1402C7940
	bool IsBattleCommandEnable() { return this->m_bBattleCommandSwitch; }
	bool IsActiveServer();	// dump 1402CE3C0, GSCodeActive

	// DataServer
	void GDReqLoad(int aIndex);	// dump 1403CE4E0, JGGetCharacterInfo
	void DGAnsLoad(SDHP_ANS_HUNTPOINT_LOAD* lpMsg, int iSize);	// dump 1403CE7C0
	void GDReqSave(int aIndex);	// dump 1403CE5A0
	void GDReqWeeklyReset();	// dump 1403CEA90
	void GDReqDailyReset();	// dump 1403CEB10

	// hooks
	void Run();	// dump 1402CDBA0, TimerProcQueue every second
	void MonsterKill(int aIndex);	// dump 1402CB950, gObjMonsterStateProc
	void UserRegen(int aIndex);	// dump 1402CBC50, gObjSetState (respawn)
	void UserClose(int aIndex);	// dump gObjGameClose: LeaveBattle(1)
	void MapServerMove(int aIndex);	// dump GJSetCharacterInfo: LeaveBattle(3)
	bool GetSessionData(int aIndex, MAPSVR_SESSION_DATA * lpData);	// dump 1402CD450, GJReqMapSvrMove / GJReqMapSvrAuth
	void MapServerAuth(int aIndex);	// dump 1402CCD80, JGAnsMapSvrAuth
	void BattleKill(int aIndex, int aKillerIndex);	// dump 1402CD4A0, gObjPlayerKiller
	bool CanAttack(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj);	// dump 1402CD8A0
	bool IsBattleSameGuild(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj);	// dump CGBeattackRecv 140579xxx / 1405724B0
	void CalcCharacter(OBJECTSTRUCT * lpObj);	// dump 1402CE3F0, CObjCalCharacter::CalcCharacter
	// Local SD integration: apply native HuntPoint SD12 after the rebuilt base (sub_1402CE3F0 -> sub_140588580).
	void CalcShieldPoint(OBJECTSTRUCT* lpObj);
	void GCSendInfo(int aIndex);	// dump 1402D4420, also after every GCTeleportSend (1405F6FAD)

	// commands
	void CommandInfo(int aIndex, char * szName);	// dump 1402CBE20
	void CommandItemQuest(int aIndex, char * szArg1, char * szArg2);	// dump 1402CC1E0
	void CommandBattle(int aIndex);	// dump 1402CCB70
	bool IsBattleMap(int iMapNumber);	// dump 1402CE8D0

private:
	const char * GetText(int iId);	// dump 1402CA190
	HUNTPOINT_BUFF_INFO * GetBuffInfo(int iBuffId);	// dump 1402CB860
	HUNTPOINT_QUEST_INFO * GetQuestInfo(char * szName);	// dump 1402CCA10
	int GetBuffValue(int iHuntPoint, double dPercent, HUNTPOINT_BUFF_INFO * lpBuff);
	double GetQuestBonus(OBJECTSTRUCT * lpObj, int iBuffId);	// dump 1402CBDD0
	int FindInventoryItem(int aIndex, WORD wItem);	// dump 1402CA1D0
	int GetMaxDayMonster(OBJECTSTRUCT * lpObj);
	void AssignMapBuffs();	// dump 1402CAF90
	void CalcBuffs(int aIndex);	// dump 1402CA9F0
	void RaffleBuff(int aIndex, int iBuffId);	// dump 1402CB5B0
	void SendNotice(int aIndex, const char * szMsg, BYTE * btRGB);	// dump 14040A010
	void ParseBuffString(const char * szText, std::vector<HUNTPOINT_BUFF_PERCENT> & vtOut);	// dump 1402CA250
	void MakeBuffString(std::vector<HUNTPOINT_BUFF_PERCENT> & vtIn, char * szOut, int iSize);	// dump 1402CA900

	void JoinBattle(int aIndex, int iArea);	// dump 1402CCC70
	void SetBattleState(int aIndex);	// dump 1402CCDB0
	void LeaveBattle(int aIndex, int iType);	// dump 1402CCFC0
	int GetBattleUserCount();	// dump 1402CE8E0
	bool IsInBattle(int aIndex);	// dump 1402CE890
	void KickBattleAll();	// dump 1402CDBD0
	void ReloadAll();	// dump 1402CDC60
	void ProcBattleWaitAndReset();	// dump 1402CDCC0
	void ProcBattleTime();	// dump 1402CE1E0
	void ProcBattleInvisible();	// dump 1402CE030
	void GetBattleFilePath(char * szPath, int iSize);
	void RandomAreaPos(int iArea, BYTE & btMap, BYTE & btX, BYTE & btY);

	bool m_bFileLoad;	// +1512
	bool m_bEnable;	// +1488
	short m_sGSCodeActive[MAX_HUNTPOINT_GSCODE];	// +8, -1 = unused
	int m_iMonsterDivInactive;	// +48
	int m_iMonsterDivActive;	// +52
	int m_iBuffRaffleDiv;	// +56
	float m_fBuffPercentSubAdd;	// +60
	int m_iBuffRaffleAfterMaxMonster;	// +64
	int m_iStarterHuntPoint;	// +68
	std::vector<int> m_vtMaxDayMonster;	// +72, per VipType
	int m_iWeekMonsterCount;	// +476
	int m_iWeekTransformPercent;	// +480
	short m_sHuntMap[MAX_HUNTPOINT_MAP];	// +484, >= 0 = HuntPointMaps
	int m_iAttMapTime;	// +884, hours of a map buff rotation
	bool m_bResetWeekly;	// +888
	std::vector<HUNTPOINT_BUFF_INFO> m_vtBuff;	// +896
	bool m_bBattleEnable;	// +920
	bool m_bBattleCommandSwitch;	// +921
	int m_iBattleMinLevel;	// +924
	int m_iBattleMinMasterLevel;	// +928
	int m_iBattleMinReset;	// +932
	int m_iBattleMinMasterReset;	// +936
	int m_iBattleMinHunts;	// +940
	int m_iBattleRenew;	// +944
	int m_iBattleInvisibleTime;	// +948
	int m_iBattleRemovePkTime;	// +952
	int m_iBattleRemoveTime;	// +956
	int m_iBattleDeathHuntPercent;	// +960
	int m_iBattleExitHuntPercent;	// +964
	int m_iBattleReceiveInactivePercent;	// +968
	int m_iBattleBuffPercent;	// +972
	bool m_bBattleAllowSameGuild;	// +976
	std::vector<WORD> m_vtCancelBuff;	// +984
	std::vector<HUNTPOINT_AREA> m_vtArea;	// +1008
	bool m_bItemQuestEnable;	// +1032
	int m_iItemQuestMaxBuffs;	// +1036
	std::vector<HUNTPOINT_QUEST_INFO> m_vtQuest;	// +1040
	std::map<int, std::string> m_mapText;	// +1064, Language
	short m_sMapBuff[MAX_HUNTPOINT_MAP];	// +1088, buff of every hunt map, -1 = none
	ULONGLONG m_ui64NextMapRotate;	// +1496
	int m_iWeeklyResetDay;	// +1504, day of the week of the next weekly reset
};

extern CHuntPointSystem g_HuntPointSystem;

#endif
