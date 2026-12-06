//////////////////////////////////////////////////////////////////////
// OfflineLevelling.h
// S22 Offline Levelling 1.5 (dump COffLevel 14053A2A0..14053EDB0, Plugins\OffLevelling.xml): the character keeps hunting with
// the settings of the in-game helper (basic skill, buffs, potions, heal / drain, item pick); without a basic skill it only buffs its
// party
#ifndef OFFLINELEVELLING_H
#define OFFLINELEVELLING_H

#include <string>
#include "user.h"
#include "MapItem.h"

#define MAX_OFFLEVEL_IGNORE_ITEM	50
#define MAX_OFFLEVEL_SEARCH_TAG		5
#define MAX_OFFLEVEL_MAP			200
#define MAX_OFFLEVEL_BUFF_ITEM		3

enum OFFLEVEL_MODE
{
	OFFLEVEL_MODE_NONE = 0,
	OFFLEVEL_MODE_ATTACK = 1,	// basic skill configured
	OFFLEVEL_MODE_PARTY_BUFF = 2,	// no basic skill, in a party with a buff configured
};

enum OFFLEVEL_SEARCH_TAG	// PickItem SearchTag ID: text added to the item name for the helper extra item list
{
	OFFLEVEL_TAG_LEVEL = 0,
	OFFLEVEL_TAG_SKILL = 1,
	OFFLEVEL_TAG_LUCK = 2,
	OFFLEVEL_TAG_OPTION = 3,
	OFFLEVEL_TAG_SOCKET = 4,
};

#pragma pack (1)
struct MUHELPER_DATA	// MuHelper settings of the client (save AE, DataServer load), the start of the 512 bytes
{
	BYTE btPickFlags;	// 0: 0x08 jewels, 0x10 excellent, 0x20 ancient, 0x40 zen, 0x80 extra items
	BYTE btRange;	// 1: low nibble hunting range, high nibble obtain range
	WORD wReturnTime;	// 2: seconds
	WORD wBasicSkill;	// 4
	WORD wActivationSkill1;	// 6
	BYTE btReserved[2];	// 8
	WORD wActivationSkill2;	// 10
	BYTE btReserved2[2];	// 12
	WORD wPartyBuffInterval;	// 14: seconds
	WORD wBuffSkill1[3];	// 16
	WORD wRates;	// 22: nibbles * 10 %: potion, heal, drain life, party heal
	WORD wFlags1;	// 24: 0x01 potion, 0x02 heal, 0x04 drain life, 0x40 party, 0x80 party heal, 0x100 party buff interval, 0x400 buffs
	WORD wFlags2;	// 26: 0x20 repair, 0x40 pick near, 0x80 pick selected, 0x1000 elite mana potion, 0x8000 muun
	char szExtraItem[MAX_HELPER_EXTRA_ITEM][16];	// 28
	WORD wBuffItem[MAX_OFFLEVEL_BUFF_ITEM];	// 428: item codes, 0xFFFF none
	WORD wFlags3;	// 434: 0x01 buff items, 0x40 muun energy, 0x100 mount bless, 0x200 party distance, bits 10..13 the distance
	BYTE btReserved3[4];	// 436
	WORD wBuffSkill2[3];	// 440
	BYTE btAlternatePartyHeal;	// 446
	BYTE btReserved4[3];	// 447
	WORD wPartyHealSkill[2];	// 450
};
#pragma pack ()

struct OFF_LEVEL_GENERAL_SETTINGS
{
	int VipType;
	int CoinType;	// 0 zen, 1 WCoin, 2 Goblin point
	int CoinValue;
	int Immortal;	// ImmortalToMonsters
	bool ImmortalToPlayers;
	bool DisconnectAfterDeath;
	bool StayInSafeZoneAfterDeath;
	bool DisableMovement;
	bool DisableInfoAbovePlayer;
	bool AllowPersonalStore;
	bool AllowGainGoblinPoint;
	DWORD HitInterval;
	DWORD ChargeInterval;
	DWORD SelfBuffInterval;	// read, but the dump never uses it (COffLevel+40): the helper buffs are cast while they are missing
	DWORD MaxDuration;
	DWORD MaxVipDuration;
};

struct OFF_LEVEL_TIMING
{
	WORD wStartHour;
	WORD wStartMinute;
	WORD wEndHour;
	WORD wEndMinute;
};

struct OFF_LEVEL_PER_MAP_ATTRIBUTE
{
	bool Disable;
	int CoinType;	// -1 = General
	int CoinValue;
};

struct OFF_LEVEL_PICK_SETTINGS
{
	bool bPickUpItems;
	bool bIgnoreList;
	int iIgnoreCount;
	WORD wIgnoreItem[MAX_OFFLEVEL_IGNORE_ITEM];
	std::string strTag[MAX_OFFLEVEL_SEARCH_TAG];
};

struct OFF_LEVEL_PLAYERS	// dump PlayerData+84272
{
	int aIndex;
	int iMode;	// +4
	WORD wSkillNumber;	// +8
	DWORD dwChargeTime;	// +16
	DWORD dwActionTime;	// +24: last attack / walk, the character walks back to the start after the helper return time
	DWORD dwPartyBuffTime;	// PlayerData+72456
	DWORD dwPartyHealTime;	// PlayerData+72464
	BYTE btStartX;	// PlayerData+72014
	BYTE btStartY;	// PlayerData+72015
};

class COfflineLevelling
{
public:
	COfflineLevelling();
	~COfflineLevelling();

	void Initiate();
	void Run();
	BOOL LoadFile(LPCSTR szFile);
	void SetHelperSettings(int aIndex, BYTE * lpBuf);
	bool StartOffLevel(int aIndex);
	BOOL AddUser(int aIndex, int iMode, WORD wSkillId);
	BOOL DeleteUser(int aIndex, const char * szReason = NULL, bool bDisconnect = false);	// dump 14053AC10 (aIndex, reason, disconnect)
	int FindUser(int aIndex);
	void Process(LPOBJ lpObj);
	void PlayerDie(LPOBJ lpObj);
	bool ChargePlayer(int aIndex);
	int GetOffLevelerCount();
	bool CheckUseTime(int aIndex);
	bool CheckTiming();
	void CheckAndPickUpItem(int aIndex, CMapItem* cMapItem, short tObjNum);
	void StartThread();	// local: OffLevelThread owner
	void StopThread();	// local: GS shutdown, before gObj is freed

	std::map<int, OFF_LEVEL_PLAYERS> m_OffPlayerData;
	CRITICAL_SECTION m_OfflevelCriti;
	OFF_LEVEL_GENERAL_SETTINGS m_General;
	OFF_LEVEL_TIMING m_Timing;
	OFF_LEVEL_PER_MAP_ATTRIBUTE m_PerMapAttr[MAX_OFFLEVEL_MAP];
	OFF_LEVEL_PICK_SETTINGS m_PickItemSettings;
	bool b_Enabled;
	HANDLE m_hThread;	// OffLevelThread, NULL while it is not running
	volatile bool m_bThreadStop;	// set by StopThread, read by OffLevelThread every HitInterval
	bool InRange(int x, int y, int tx, int ty, int iRange);	// also NpcShadowPhantom (dump 1405614BB)

private:
	int GetSkillAttackType(WORD wSkill);
	bool IsSingleTargetSkill(WORD wSkill);
	bool IsPartyBuffClass(int iClass);
	bool IsPartyBuffSkill(WORD wSkill);
	BOOL SkillDistanceCheck(int aIndex, int aTargetIndex, int iSkillNum);
	bool IsTarget(LPOBJ lpTarget);
	int GetLifeRate(LPOBJ lpObj);
	int FindInventoryItem(LPOBJ lpObj, int iStartPos, int iMinType, int iMaxType);
	CMagicInf * FindFirstMagic(LPOBJ lpObj, const WORD * lpSkill, int iCount);
	bool MoveTo(LPOBJ lpObj, int x, int y);
	void UseSkillAtTarget(LPOBJ lpObj, CMagicInf * lpMagic, int iTarget, bool bAction);
	void Hunt(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer);
	int FindTarget(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer);
	bool Attack(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer, int iTarget);
	void AttackAround(LPOBJ lpObj, WORD wSkill);
	void DrainLife(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer, WORD wSkill);
	void UseBuffs(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer);
	void UseHealing(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer);
	void UseLifePotion(LPOBJ lpObj);
	void UseManaPotion(LPOBJ lpObj);
	void ReturnToStart(LPOBJ lpObj, OFF_LEVEL_PLAYERS * lpPlayer);
	void CheckItems(LPOBJ lpObj);
	bool IsExtraItem(LPOBJ lpObj, CMapItem * lpItem);
};

extern COfflineLevelling g_OffLevel;

void OffLevelThread();

#endif
