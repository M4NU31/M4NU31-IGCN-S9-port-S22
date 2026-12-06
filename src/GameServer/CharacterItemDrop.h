//////////////////////////////////////////////////////////////////////
// CharacterItemDrop.h
// S22 CCharacterItemDrop (dump 14009BD50..14009CF60, Items\Drop\ItemDrop_Character.xml): monsters of a DropID drop
// one limited item per kill to the top damage user (or one per party member near him), counted per character.
// The counts live in the ExDataServer (IGC_CharacterItemDropLoad / Save / Reset): 4E:10 load, 4E:11 save of the
// changed counts, 4E:12 daily reset of every online character. CheckType 0/2 count the drop, 1/3 the pick up
// (CGItemGetRequest / CGMuunItemGetRequest / CGEventItemGetRequest, map item DropID); 2/3 also block looting.
#ifndef CHARACTERITEMDROP_H
#define CHARACTERITEMDROP_H

#pragma once

#include "prodef.h"
#include "user.h"
#include "ItemDropControl.h"

#define MAX_CHARACTER_ITEM_DROP_COUNT	500

#pragma pack (1)
struct CHARACTER_ITEM_DROP_DS
{
	int iDropID;
	int iCount;
};

struct PMSG_REQ_CHARACTER_ITEM_DROP_LOAD	// C1 4E:10, 12 bytes (dump 14009C250)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterId;	// 8 - Character.id
};

struct PMSG_ANS_CHARACTER_ITEM_DROP_LOAD	// C2 4E:10 (ExDataServer dump 14003BD50), followed by iCount entries
{
	PWMSG_HEAD2 h;
	BYTE btPad[3];
	int aIndex;	// 8
	int iCharacterId;	// 12
	int iCount;	// 16
	CHARACTER_ITEM_DROP_DS Data[1];	// 20
};

struct PMSG_REQ_CHARACTER_ITEM_DROP_SAVE	// C2 4E:11 (dump 14009C450, ExDataServer 14003BE50), followed by iCount entries
{
	PWMSG_HEAD2 h;
	BYTE btPad[3];
	int iCharacterId;	// 8
	int iCount;	// 12
};
#pragma pack ()

class CCharacterItemDrop
{
public:
	CCharacterItemDrop();
	virtual ~CCharacterItemDrop();

	void LoadFile(char * szFile);

	void MonsterDie(OBJECTSTRUCT * lpMonster);	// dump 14009BD50
	bool CanLoot(OBJECTSTRUCT * lpObj, int iDropID);	// dump 14009CD20
	void PickUp(OBJECTSTRUCT * lpObj, int iDropID);	// CheckType 1/3: dump 14009CE10 on pick up
	void CancelPickUp(OBJECTSTRUCT * lpObj, int iDropID);	// CheckType 1/3: dump 14009CF60 when the pick up fails

	void GDReqLoad(OBJECTSTRUCT * lpObj);	// dump 14009C250
	void DGAnsLoad(PMSG_ANS_CHARACTER_ITEM_DROP_LOAD * lpMsg);	// dump 14009C2E0
	void GDReqSave(OBJECTSTRUCT * lpObj);	// dump 14009C450
	void DGResetAll();	// dump 14009C5D0

private:
	bool IsServerActive();
	bool IsCountOnPickUp() { return this->m_System.nCheckType == CHARDROP_CHECK_OBTAIN || this->m_System.nCheckType == CHARDROP_CHECK_OBTAIN_STRICT; }
	void PartyDrop(OBJECTSTRUCT * lpMonster, OBJECTSTRUCT * lpObj);	// dump 14009BF90
	int DrawDropID(OBJECTSTRUCT * lpMonster, OBJECTSTRUCT * lpObj);
	bool CanDrop(OBJECTSTRUCT * lpObj, int iDropID);	// dump 14009CC60
	void AddCount(OBJECTSTRUCT * lpObj, int iDropID);	// dump 14009CE10
	void SubCount(OBJECTSTRUCT * lpObj, int iDropID);	// dump 14009CF60

	_tagLimitDropSystem m_System;
};

extern CCharacterItemDrop g_CharacterItemDrop;

#endif
