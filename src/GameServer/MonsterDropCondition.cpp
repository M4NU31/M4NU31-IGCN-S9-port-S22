//////////////////////////////////////////////////////////////////////
// MonsterDropCondition.cpp
#include "stdafx.h"
#include "MonsterDropCondition.h"
#include "user.h"
#include "zzzitem.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "GameMain.h"
#include "PartyClass.h"
#include "gObjMonster.h"
#include "ObjUseSkill.h"
#include "LargeRand.h"

CMonsterDropCondition g_MonsterDropCondition;

CMonsterDropCondition::CMonsterDropCondition()
{
	this->m_bAllowPartyDrop = true;
}

CMonsterDropCondition::~CMonsterDropCondition()
{
}

void CMonsterDropCondition::Load(LPSTR szFile)
{
	this->m_vtCondition.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemOptionTypeMng] MonsterItemDropByCondition Script file Load failed. (%s) (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MonsterDropCondition");

	this->m_bAllowPartyDrop = main.attribute("AllowPartyDrop").as_bool(true);

	for (pugi::xml_node table = main.child("ConditionTable"); table; table = table.next_sibling())
	{
		// dump 1404DE140: every attribute defaults to 0; the required item code is ItemGetNumberMake (1404DE301), -1 (any) for a
		// cat / index of -1 or an item that is not in ItemList
		MONSTER_DROP_CONDITION Condition;

		Condition.iTableIndex = table.attribute("Index").as_int(0);
		Condition.iReqKindA = table.attribute("ItemKindA").as_int(0);
		Condition.iReqKindB = table.attribute("ItemKindB").as_int(0);
		Condition.iReqItemType = table.attribute("ItemType").as_int(0);
		Condition.iReqItemCode = ItemGetNumberMake(table.attribute("ItemCat").as_int(0), table.attribute("ItemIndex").as_int(0));
		Condition.iReqItemLevel = table.attribute("ItemLevel").as_int(0);

		for (pugi::xml_node cond = table.child("Condition"); cond && this->m_vtCondition.size() < 200; cond = cond.next_sibling())
		{
			Condition.iMonsterClass = cond.attribute("MonsterIndex").as_int(0);
			Condition.iDropItemCode = ITEMGET(cond.attribute("ItemCat").as_int(0), cond.attribute("ItemIndex").as_int(0));
			Condition.iDropItemLevel = cond.attribute("ItemLevel").as_int(0);
			Condition.iDropRate = cond.attribute("DropRate").as_int(0);

			this->m_vtCondition.push_back(Condition);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404E1C40 / sub_1404E1FA0 (item loop): an equipped item (wear slots 0..11) that meets every
// set requirement (-1 = any: KindA, KindB, ItemList Type, item code, minimum level) with durability >= 1, valid and not an
// expired period item. A table without any requirement accepts any equipped item, as in the dump.
bool CMonsterDropCondition::HasRequiredItem(LPOBJ lpUser, MONSTER_DROP_CONDITION & Condition)
{
	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		CItem * lpItem = &lpUser->pInventory[i];
		LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpItem->m_Type);

		if (lpItem->IsItem() == FALSE || lpAttr == NULL)
		{
			continue;
		}

		if (Condition.iReqKindA != -1 && lpAttr->ItemKindA != Condition.iReqKindA)
		{
			continue;
		}

		if (Condition.iReqKindB != -1 && lpAttr->ItemKindB != Condition.iReqKindB)
		{
			continue;
		}

		if (Condition.iReqItemType != -1 && lpAttr->ItemCategory != Condition.iReqItemType)
		{
			continue;
		}

		if (Condition.iReqItemCode != -1 && lpItem->m_Type != Condition.iReqItemCode)
		{
			continue;
		}

		if (Condition.iReqItemLevel != -1 && Condition.iReqItemLevel > lpItem->m_Level)
		{
			continue;
		}

		if (lpItem->m_Durability < 1.0f || lpItem->m_IsValidItem == false)
		{
			continue;
		}

		if (lpItem->IsPeriodItem() == TRUE && lpItem->IsPeriodItemExpire() == TRUE)
		{
			continue;
		}

		return true;
	}

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_1404E1C40 (gObjMonsterStateProc 140428B85): the top hitter of the monster gets at most one
// extra drop, at his own position: alone (monster on his map, rand / 32767 * 999999 % 1000000 < DropRate) or, with AllowPartyDrop and
// a party, through sub_1404E1FA0 (a member on his map within PartySkillRange of him wearing the required item, 1..1000000 <= DropRate).
// The regular drop of the monster is kept.
void CMonsterDropCondition::MonsterDie(LPOBJ lpMonster)
{
	if (this->m_vtCondition.empty() == true || lpMonster->Type != OBJ_MONSTER)
	{
		return;
	}

	int iKiller = gObjMonsterTopHitDamageUser(lpMonster);

	if (ObjectMaxRange(iKiller) == false || gObj[iKiller].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpKiller = &gObj[iKiller];

	if (this->m_bAllowPartyDrop == true && lpKiller->PartyNumber >= 0 && gParty.GetPartyCount(lpKiller->PartyNumber) > 0)
	{
		this->PartyDrop(lpMonster, lpKiller);
		return;
	}

	if (lpMonster->MapNumber != lpKiller->MapNumber)
	{
		return;
	}

	for (std::vector<MONSTER_DROP_CONDITION>::iterator it = this->m_vtCondition.begin(); it != this->m_vtCondition.end(); it++)
	{
		// dump 1404E1C40: a table Index of -1 marks an unused entry (1404DE0F0) and is skipped
		if (it->iTableIndex == -1 || it->iMonsterClass != lpMonster->Class || this->HasRequiredItem(lpKiller, *it) == false)
		{
			continue;
		}

		if ((int)(rand() / 32767.0 * 999999.0) % 1000000 >= it->iDropRate)
		{
			continue;
		}

		this->CreateDropItem(lpKiller, *it);

		g_Log.Add("[MonsterItemDrop] Monster Item Drop BY Condition (Solo) [%s]: [%s][%s] ItemType:%d, ItemIndex:%d ItemLevel:%d", lpMonster->Name,
			lpKiller->AccountID, lpKiller->Name, it->iDropItemCode >> 9, it->iDropItemCode & 0x1FF, it->iDropItemLevel);
		return;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404E1FA0: every party member (the top hitter included) on his map within PartySkillRange
void CMonsterDropCondition::PartyDrop(LPOBJ lpMonster, LPOBJ lpKiller)
{
	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = gParty.m_PartyS[lpKiller->PartyNumber].Number[i];

		if (ObjectMaxRange(iMember) == false)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (lpMember->MapNumber != lpKiller->MapNumber || gObjCalDistance(lpKiller, lpMember) > gObjUseSkill.m_SkillData.PartySkillRange)
		{
			continue;
		}

		for (std::vector<MONSTER_DROP_CONDITION>::iterator it = this->m_vtCondition.begin(); it != this->m_vtCondition.end(); it++)
		{
			if (it->iTableIndex == -1 || it->iMonsterClass != lpMonster->Class || this->HasRequiredItem(lpMember, *it) == false)	// dump 1404E1FA0
			{
				continue;
			}

			if ((int)(GetLargeRand() % 1000000) + 1 > it->iDropRate)
			{
				continue;
			}

			this->CreateDropItem(lpKiller, *it);

			g_Log.Add("[MonsterItemDrop] Monster Item Drop by Condition (Party) [%s]: [%s][%s] ItemType:%d, ItemIndex:%d ItemLevel:%d", lpMonster->Name,
				lpKiller->AccountID, lpKiller->Name, it->iDropItemCode >> 9, it->iDropItemCode & 0x1FF, it->iDropItemLevel);
			return;
		}
	}
}

// local integration of sub_1404E1C40 / sub_1404E1FA0: ItemCreateInit + item create on the map and position of the top hitter, his item
void CMonsterDropCondition::CreateDropItem(LPOBJ lpKiller, MONSTER_DROP_CONDITION & Condition)
{
	ItemSerialCreateSend(lpKiller->m_Index, GetItemCreateMapNumber(lpKiller->MapNumber), lpKiller->X, lpKiller->Y, Condition.iDropItemCode, Condition.iDropItemLevel, 0, 0, 0, 0,
		lpKiller->m_Index, 0, 0, 0, 0, 0);
}
