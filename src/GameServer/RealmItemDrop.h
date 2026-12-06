//////////////////////////////////////////////////////////////////////
// RealmItemDrop.h
// S22 CRealmItemDrop (dump 140282190..1402826F0, Items\Drop\ItemDrop_Realm.xml): monsters of a DropID drop one
// limited item per kill to the top damage user (or one per party member near him), limited for the whole realm.
// The ExDataServer keeps the counts and the reset times (its own copy of the file, IGC_RealmItemDrop): 4E:00
// asks for the drop and the answer allows it.
#ifndef REALMITEMDROP_H
#define REALMITEMDROP_H

#pragma once

#include "prodef.h"
#include "user.h"
#include "ItemDropControl.h"

#pragma pack (1)
struct PMSG_REQ_REALM_ITEM_DROP	// C1 4E:00, 24 bytes (dump 140282600)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btPad;
	int iDropID;	// 20
};

struct PMSG_ANS_REALM_ITEM_DROP	// C1 4E:00, 28 bytes (ExDataServer dump 14003B790)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btPad;
	int iDropID;	// 20
	BYTE btResult;	// 24 - 1 allowed
	BYTE btPad2[3];
};
#pragma pack ()

class CRealmItemDrop
{
public:
	CRealmItemDrop();
	virtual ~CRealmItemDrop();

	void LoadFile(char * szFile);

	void MonsterDie(OBJECTSTRUCT * lpMonster);	// dump 140282190
	void DGAnsDrop(PMSG_ANS_REALM_ITEM_DROP * lpMsg);	// dump 140282670

private:
	bool IsServerActive();
	void PartyDrop(OBJECTSTRUCT * lpMonster, OBJECTSTRUCT * lpObj);	// dump 140282390
	int DrawDropID(OBJECTSTRUCT * lpMonster);
	void GDReqDrop(OBJECTSTRUCT * lpObj, int iDropID);	// dump 140282600

	_tagLimitDropSystem m_System;
};

extern CRealmItemDrop g_RealmItemDrop;

#endif
