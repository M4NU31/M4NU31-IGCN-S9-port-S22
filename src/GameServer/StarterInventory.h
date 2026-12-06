//////////////////////////////////////////////////////////////////////
// StarterInventory.h
// S22 Plugins\StarterInventory.xml (dump object 141A3F3A0, 140498880..14049A3B0): a new character gets its start
// evolution and level at creation, the DataServer marks it with Character.SIC; when it enters the game the
// configured stats, money, location, equipment, inventories, skills and buffs are given and SIC goes back to 0.
#ifndef STARTERINVENTORY_H
#define STARTERINVENTORY_H

#pragma once

#include <deque>
#include "zzzitem.h"

#define MAX_STARTERINV_CLASS		16
#define MAX_STARTERINV_EQUIPMENT	15	// wear slots 0..11, pentagram 236, earrings 237 / 238
#define MAX_STARTERINV_SKILL		40
#define MAX_STARTERINV_INVENTORY	64
#define MAX_STARTERINV_EVENT		32
#define MAX_STARTERINV_MUUN			32
#define MAX_STARTERINV_BUFF			16
#define MAX_STARTERINV_EXC			9

#define STARTERINV_POS_INVENTORY	0xFF	// ItemSerialCreateSend x: first free slot of the inventory
#define STARTERINV_POS_EVENT		0xFE	// event inventory
#define STARTERINV_POS_MUUN			0xFD	// Muun inventory

#define STARTERINV_PENDING_EVENT	0x01	// m_btStarterInventoryPending: event inventory items wait for its load
#define STARTERINV_PENDING_MUUN		0x02	// Muun inventory items wait for its load

struct STARTERINV_ITEM	// dump ItemList node (+32 ID, +36 Cat, +38 Index, +40 Level, +41 Durability, +42 Skill ...)
{
	int iType;
	BYTE btLevel;
	BYTE btDurability;	// 0 = item default
	int iSkill;	// -1 random
	int iLuck;	// -1 random
	int iOption;	// -1 random
	int iExc[MAX_STARTERINV_EXC];	// tokens of Exc (ItemDropControl bag format)
	int iSetItem;	// -1 random tier, 0 none
	int iSocketCount;	// -2 random
	int iElement;	// -1 random, 0 none
	int iDuration;	// seconds, 0 = not a period item
};

struct STARTERINV_BUFF	// dump BuffList node
{
	WORD wItemCode;
	int iDuration;	// seconds
};

struct STARTERINV_CLASS	// dump 852 bytes per class
{
	STARTERINV_CLASS();

	bool bEnable;	// +0
	BYTE btEvo;	// +2, 1..5
	WORD wLevel;	// +4
	WORD wMasterLevel;
	int iResets;
	bool bMarlonFirstQuest;
	bool bMarlonSecondQuest;
	bool bGiantQuest;
	BYTE btGiantMountType;
	int iZen;
	int iRuud;
	BYTE btInventoryExpansion;
	WORD wStrength;
	WORD wDexterity;
	WORD wVitality;
	WORD wEnergy;
	WORD wCommand;
	int iFreeStatPts;
	int iFreeMasterPts3rd;
	int iFreeMasterPts4th;
	int iMapNumber;	// -1 = keep the default
	BYTE btStartX;
	BYTE btEndX;
	BYTE btStartY;
	BYTE btEndY;
	int iEquipment[MAX_STARTERINV_EQUIPMENT];	// +56, ItemList IDs
	int iSkill[MAX_STARTERINV_SKILL];	// +116
	int iInventory[MAX_STARTERINV_INVENTORY];	// +276
	int iEventInventory[MAX_STARTERINV_EVENT];	// +532
	int iMuunInventory[MAX_STARTERINV_MUUN];	// +660
	int iBuff[MAX_STARTERINV_BUFF];	// +788, BuffList IDs
};

struct STARTERINV_SERVER
{
	STARTERINV_CLASS Class[MAX_STARTERINV_CLASS];
};

struct STARTERINV_PENDING	// item waiting for its serial from the DataServer
{
	CItem Item;
	BYTE btPos;
	bool bLast;
	int iDuration;	// seconds of the ItemList Duration, 0 = not a period item
	time_t lMuunExpireDate;	// Muun with Duration: expiry date of the request (dump 140499DAD), else 0
};

struct SDHP_DBCHAR_INFORESULT;
struct SDHP_ITEMCREATERECV;
struct OBJECTSTRUCT;

class CStarterInventory
{
public:
	CStarterInventory();
	virtual ~CStarterInventory();

	void Load(LPSTR szFile);
	bool IsEnable() { return this->m_bEnable; }

	bool IsStarterInventory(BYTE btClass);	// dump 140498880
	WORD GetLevel(BYTE btClassSkin);	// dump 140498B20
	BYTE GetClassSkin(BYTE btClassSkin);	// dump 140498BC0, evolution bits of the start Evo
	void MakePreview(BYTE btClass, BYTE * lpDbInventory);	// dump 14049A3B0, character list equipment

	void SetCharacterData(SDHP_DBCHAR_INFORESULT * lpMsg);	// before gObjSetCharacter: stats, money, experience, master level, location
	void SetQuest(OBJECTSTRUCT * lpObj);	// dump gObjSetCharacter 14065F70E..14065FA5D: evolution, Marlon and giant mount quests
	void SetCharacter(int aIndex);	// after the character is set: items, skills, buffs
	void SetEventInventory(int aIndex);	// dump 140499E50
	void SetMuunInventory(int aIndex);	// dump 14049A050
	void ItemCreateResult(SDHP_ITEMCREATERECV * lpMsg);
	void ClearPending(int aIndex);

private:
	STARTERINV_CLASS * GetClassInfo(BYTE btClass);
	STARTERINV_ITEM * GetItem(int iID);
	void MakeItem(STARTERINV_ITEM * lpData, CItem * lpItem);
	void ItemCreateRequest(OBJECTSTRUCT * lpObj, int iID, BYTE btPos, bool bLast);
	void SetEquipment(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass);	// dump 140498D20
	void SetInventory(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass);	// dump 1404996C0
	void SetSkill(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass);	// dump 1404995A0
	void SetBuff(OBJECTSTRUCT * lpObj, STARTERINV_CLASS * lpClass);	// dump 14049A250

	bool m_bEnable;	// +8
	std::map<int, STARTERINV_SERVER> m_mapServer;	// +16, by server code (-1 for every server)
	std::map<int, STARTERINV_ITEM> m_mapItem;	// 141A42908
	std::map<int, STARTERINV_BUFF> m_mapBuff;	// 141A42918
	std::map<int, std::deque<STARTERINV_PENDING> > m_mapPending;	// by user index
};

extern CStarterInventory g_StarterInventory;

#endif
