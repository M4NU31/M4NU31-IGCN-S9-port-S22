//////////////////////////////////////////////////////////////////////
// SeasonPass.h
// S22 Season Pass (dump CSeasonPassMng / SeasonPassInfo 140483300..140489C30, Events\SeasonPass.xml):
// passes by date, 20 levels of pass EXP, daily missions, rewards of the MU / Gold / Premium pass to the Gremory Case,
// buffs 411..415 by the claimed reward level, tickets (EXP or special points) and the Mastery Horn Crystal drop.
// DataServer head 0x78 (IGC_SeasonPass, IGC_SeasonPassTicket, IGC_SeasonPassMission), client 0x97 -> 0x34.
#ifndef SEASONPASS_H
#define SEASONPASS_H

#pragma once

#include <map>
#include <vector>

#define SEASONPASS_MAX_LEVEL			20
#define SEASONPASS_PASS_TYPES			3	// MU, Gold, Premium
#define SEASONPASS_REWARD_SLOTS			6
#define SEASONPASS_HORN_ITEMS			10	// the Mastery Horn Crystals of the drop table, also the size of a map row
#define SEASONPASS_HORN_MAX_MAP			200	// map rows of the horn drop table (maps 0..199)
#define SEASONPASS_HORN_ITEM_MAPS		10	// maps one MasteryHornCrystalDrop Item adds
#define SEASONPASS_SHOP_MAX_ITEMS		40
#define SEASONPASS_TICKET_EXP			300	// pass EXP of a ticket
#define SEASONPASS_SHOP_TYPE			28	// C2 31 shop list type of the special shop

enum SEASONPASS_TYPE
{
	SEASONPASS_TYPE_MU = 0,
	SEASONPASS_TYPE_GOLD = 1,
	SEASONPASS_TYPE_PREMIUM = 2,
};

enum SEASONPASS_MISSION_TYPE
{
	SEASONPASS_MISSION_MUHELPER = 0,
	SEASONPASS_MISSION_KILL_MONSTER = 1,
	SEASONPASS_MISSION_USE_MANA = 2,
	SEASONPASS_MISSION_USE_POTION = 3,
	SEASONPASS_MISSION_USE_BUFF_ITEM = 4,
	SEASONPASS_MISSION_REPAIR_TEMPEST_MUUN = 5,
	SEASONPASS_MISSION_REPAIR_GUARDIAN = 6,
	SEASONPASS_MISSION_REPAIR_ITEM = 7,
	SEASONPASS_MISSION_PSHOP_BUY = 8,
	SEASONPASS_MISSION_ADD_FRIEND = 9,
	SEASONPASS_MISSION_SEND_LETTER = 10,
	SEASONPASS_MISSION_LEVEL_UP = 11,
	SEASONPASS_MISSION_DECOMPOSE = 12,
	SEASONPASS_MISSION_SOUL_POTION = 13,
	SEASONPASS_MISSION_IMPERIAL_GUARDIAN = 14,
	SEASONPASS_MISSION_BOSS_BATTLE_DAMAGE = 15,
	SEASONPASS_MISSION_CHAOS_CASTLE = 16,
	SEASONPASS_MISSION_BLOOD_CASTLE = 17,
	SEASONPASS_MISSION_DEVIL_SQUARE = 18,
	SEASONPASS_MISSION_WHITE_MAGE = 19,
	SEASONPASS_MISSION_CRYWOLF_SUCCESS = 20,
	SEASONPASS_MISSION_CRYWOLF_JOIN = 21,
	SEASONPASS_MISSION_THREE_VACANCY_BOX = 22,
	SEASONPASS_MISSION_PANDORA_PICK = 23,
	SEASONPASS_MISSION_JEWEL_OF_BLESS = 24,
};

struct SEASONPASS_PASS	// dump pass map node value (+0x28): ID, start and end CTime
{
	int ID;
	time_t tStart;
	time_t tEnd;
};

struct SEASONPASS_MISSION
{
	int Type;
	int GainExp;
	int ReqAmount;
	int MaxStep;
};

struct SEASONPASS_REWARD	// dump reward map node value (+0x20), the widths of the dump fields
{
	int ID;
	BYTE Type;	// 0 buff, 1 item
	WORD BuffNumber;
	BYTE ItemCat;
	WORD ItemIndex;
	BYTE ItemDurability;
	BYTE PassType;
};

struct SEASONPASS_BUFF	// dump buff map node value (+0x20)
{
	WORD Number;
	int Value[SEASONPASS_MAX_LEVEL];
};

struct SEASONPASS_SHOP_ITEM	// dump shop map node value (+0x1C)
{
	BYTE ID;
	WORD ItemCode;
	BYTE Durability;
	WORD Price;	// special points
};

struct SEASONPASS_USER_MISSION
{
	BYTE btIndex;
	BYTE btType;
	BYTE btStep;
	int iAmount;
};

struct SEASONPASS_USER	// USER_DATA, dump SeasonPassInfo (PD+84256) and PD+84264 / 84268
{
	// dump 140483490: the pass info itself is cleared (pass type 0xFF and level 0 in one WORD 255 at +16); the ticket count and
	// the special points (PD+84264 / 84268, outside the info) are kept
	void ClearInfo()
	{
		this->bLoaded = false;
		this->iPassID = -1;
		this->btPassType = 0xFF;
		this->btLevel = 0;
		this->iExp = 0;
		this->iCompleteMission = 0;
		this->iTodayExp = 0;
		memset(this->btRewardLevel, 0, sizeof(this->btRewardLevel));
		this->mapMission.clear();
	}

	void Clear()
	{
		this->ClearInfo();
		this->iTicketCount = 0;
		this->iSpecialPoint = 0;
	}

	bool bLoaded;
	int iPassID;
	BYTE btPassType;
	BYTE btLevel;
	int iExp;	// total pass EXP
	int iCompleteMission;	// missions done today
	int iTodayExp;
	BYTE btRewardLevel[SEASONPASS_PASS_TYPES];	// last claimed reward level of each pass
	std::map<int, SEASONPASS_USER_MISSION> mapMission;	// today's progress by mission type
	int iTicketCount;
	int iSpecialPoint;
};

struct OBJECTSTRUCT;

class CSeasonPassMng
{
public:
	CSeasonPassMng();
	virtual ~CSeasonPassMng();

	void Load(char *szFile);
	void Run();	// TimerProcQueue timer 1004, dump 140489520: pass of the day
	void DayChange();	// TimerProcQueue timer 1003, dump 1404896F0: missions of the day and horn drops

	bool IsActive() { return this->m_bEnable == true && this->m_iCurrentPassID != -1; }
	int GetCurrentPassID() { return this->m_iCurrentPassID; }	// dump 1419A445C, read by the cash shop pass items (140314EBA / 140314EE9)
	bool IsSpecialShopEnabled() { return this->m_bEnable == true && this->m_bSpecialShopEnable == true; }	// FA:A1 +0xA7

	// DataServer 0x78
	void GDReqLoad(int aIndex);	// 00, dump 140485640
	void DGAnsLoad(LPBYTE aRecv);	// 00, dump 140485790
	void GDReqSave(int aIndex);	// 01 (+ 04 missions), dump 140485B70
	void GDReqDelete(int aIndex);	// 02, dump 140485D50
	void GDReqMissionLoad(int aIndex);	// 03, dump 140485E60
	void DGAnsMissionLoad(LPBYTE aRecv);	// C2 03, dump 140485FB0
	void GDReqMissionSave(int aIndex);	// C2 04, dump 1404862F0
	void GDReqMissionReset(int aIndex);	// 05, dump 140486580

	// client 0x97
	void CGReqReward(BYTE *aRecv, int aIndex);	// 05, dump 140486B10
	void CGReqRewardInfo(int aIndex);	// 07, dump 140486690
	void CGReqSpecialShop(int aIndex);	// 08, dump 1404873C0
	void CGReqMissionInfo(int aIndex);	// 10, dump 140486830
	void CGReqUseTicket(BYTE *aRecv, int aIndex);	// 31, dump 140487070
	void CGReqSpecialShopBuy(BYTE *aRecv, int aIndex);	// 3A, dump 1404874B0

	// game
	void MissionProgress(int aIndex, int iType, int iAmount);	// dump 140489100
	bool AddPassExp(int aIndex, int iExp, bool bTicket);	// dump 140488FC0
	void AddTickets(int aIndex, int iCount);	// dump 140488730 (cash shop ticket)
	void SetPassType(int aIndex, BYTE btType);	// dump 140488890 (cash shop Gold / Premium pass)
	void MonsterDie(OBJECTSTRUCT *lpMonster);	// dump 1404889E0, Mastery Horn Crystals for the top hitter
	void ApplyBuffs(int aIndex);	// dump 140488C80

private:
	SEASONPASS_USER * GetUser(int aIndex, bool bLoaded);
	BYTE GetStartPassType(int aIndex);	// dump 140488610
	int GetLevelExp(int iLevel);	// total EXP of a level, dump 140488670
	int GetTicketsToLevel(int iExp, int iLevel);	// dump 1404886C0
	int GetMissionsInProgress(SEASONPASS_USER *lpUser);	// dump 140489390
	void ResetHornDropCount();	// dump 1404896CD / 140489868
	void FindCurrentPass();	// dump 140489880
	bool IsCurrentPassOutOfDate();	// dump 140489930

	void GCSendPassState(int aIndex);	// 3B, dump 140487B20
	void GCSendPassInfo(int aIndex);	// 13, dump 140487D80
	void GCSendTicketInfo(int aIndex);	// 33, dump 140487F40
	void GCSendRewardLevel(int aIndex);	// 11, dump 140488090
	void GCSendTicketAdded(int aIndex);	// 01, dump 140488180
	void GCSendLevelInfo(int aIndex);	// 30, dump 140488200
	void GCSendMissionProgress(int aIndex, SEASONPASS_USER_MISSION *lpMission);	// 12, dump 140488360
	void GCSendPassType(int aIndex, BYTE btFlag);	// 0E, dump 140488400
	void GCSendSpecialPointInfo(int aIndex);	// 0F, dump 140488470
	void GCSendDailyReset(int aIndex);	// 09, dump 1404885B0
	void GCSendSpecialPoint(int aIndex);	// 10, dump 140487AA0
	void GCSendSpecialShop(int aIndex);	// C2 31 + 0C, dump 140487860

	bool m_bEnable;	// +0x08
	int m_iCurrentPassID;	// +0x0C
	int m_iMasteryHornMaxDropPerDay;	// +0x10
	int m_iHornDenominator;	// +0x14
	BYTE m_btFreeUserPass;	// +0x18 (a DWORD read as a BYTE)
	BYTE m_btVipUserPass;	// +0x1C (a DWORD read as a BYTE)
	int m_iHornItemCode[SEASONPASS_HORN_ITEMS];	// +0x20, fixed by the constructor
	int m_iHornDropCount[SEASONPASS_HORN_ITEMS];	// +0x48, today, not saved
	int m_iHornMapItem[SEASONPASS_HORN_MAX_MAP][SEASONPASS_HORN_ITEMS];	// +0x70: the horns (index of +0x20) of each map, -1 free
	bool m_bSpecialShopEnable;	// +0x2010
	int m_iSpecialPointPerTicket;	// +0x2014

	std::map<int, SEASONPASS_PASS> m_mapPass;	// +0x1FB0: by ID
	std::map<int, int> m_mapLevelExp;	// +0x1FC0: total EXP by level (a BYTE key)
	std::map<int, SEASONPASS_MISSION> m_mapMission;	// +0x1FD0
	std::map<int, SEASONPASS_REWARD> m_mapReward;	// +0x1FE0: by ID
	std::map<int, std::map<int, std::vector<int> > > m_mapRewardList;	// dump +0x1FF0: pass type -> pass level -> the 6 reward IDs
	std::map<int, SEASONPASS_BUFF> m_mapBuff;	// +0x2000: by Number (a WORD key)
	std::map<int, SEASONPASS_SHOP_ITEM> m_mapShopItem;	// +0x2018: by ID (a BYTE key)
};

extern CSeasonPassMng g_SeasonPassMng;

#endif

