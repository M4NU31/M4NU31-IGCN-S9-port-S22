//////////////////////////////////////////////////////////////////////
// RealmItemDrop.cpp
#include "stdafx.h"
#include "RealmItemDrop.h"
#include "user.h"
#include "gObjMonster.h"
#include "GameMain.h"
#include "ExpManager.h"
#include "MapClass.h"
#include "configread.h"
#include "LargeRand.h"
#include "winutil.h"
#include "TLog.h"

CRealmItemDrop g_RealmItemDrop;

CRealmItemDrop::CRealmItemDrop()
{
}

CRealmItemDrop::~CRealmItemDrop()
{
}

void CRealmItemDrop::LoadFile(char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	this->m_System = _tagLimitDropSystem();

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[RealmItemDrop] Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("RealmItemDrop");
	g_ItemDropControl.ReadLimitDropSystem(&main, this->m_System, "RealmItemDrop");

	g_Log.Add("[RealmItemDrop] File load completed.");
}

// not on the BattleCore and instance servers
bool CRealmItemDrop::IsServerActive()
{
	int iServerType = g_ConfigRead.server.GetServerType();

	return iServerType != SERVER_BATTLECORE && iServerType != SERVER_INSTANCE;
}

void CRealmItemDrop::MonsterDie(LPOBJ lpMonster)
{
	if (this->m_System.bEnable == false || this->IsServerActive() == false)
	{
		return;
	}

	int aIndex = gObjMonsterTopHitDamageUser(lpMonster);

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gParty.GetCount(lpObj->PartyNumber) > 0)
	{
		this->PartyDrop(lpMonster, lpObj);
		return;
	}

	int iDropID = this->DrawDropID(lpMonster);

	if (iDropID == -1)
	{
		return;
	}

	this->GDReqDrop(lpObj, iDropID);
	g_Log.Add("[RealmItemDrop] Request to Drop Item (Solo) [%s]: [%s][%s] DropID:%d", lpMonster->Name, lpObj->AccountID, lpObj->Name, iDropID);
}

// each party member on the map of the top damage user within the party exp range and out of the safe zone
void CRealmItemDrop::PartyDrop(LPOBJ lpMonster, LPOBJ lpObj)
{
	if (lpObj->PartyNumber < 0)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

		if (ObjectMaxRange(iMember) == false)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (lpMember->MapNumber != lpObj->MapNumber || gObjCalDistance(lpMember, lpObj) > g_ExpManager.GetPartyExpGainRange() ||
			(MapC[lpMember->MapNumber].GetAttr(lpMember->X, lpMember->Y) & 1) != 0)
		{
			continue;
		}

		int iDropID = this->DrawDropID(lpMonster);

		if (iDropID == -1)
		{
			continue;
		}

		this->GDReqDrop(lpMember, iDropID);
		g_Log.Add("[RealmItemDrop] Request to Drop Item (Party) [%s]: [%s][%s] DropID:%d", lpMonster->Name, lpObj->AccountID, lpObj->Name, iDropID);
	}
}

// the first DropID (ascending) of the monster whose rate draw passes
int CRealmItemDrop::DrawDropID(LPOBJ lpMonster)
{
	for (std::map<int, std::map<int, int> >::iterator it = this->m_System.mapMonsters.begin(); it != this->m_System.mapMonsters.end(); it++)
	{
		std::map<int, int>::iterator itMonster = it->second.find(lpMonster->Class);

		if (itMonster != it->second.end() && (int)(GetLargeRand() % 1000000) < itMonster->second)
		{
			return it->first;
		}
	}

	return -1;
}

void CRealmItemDrop::GDReqDrop(LPOBJ lpObj, int iDropID)
{
	PMSG_REQ_REALM_ITEM_DROP pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x00, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	memcpy(pMsg.szName, lpObj->Name, sizeof(pMsg.szName));
	pMsg.iDropID = iDropID;

	wsExDbCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CRealmItemDrop::DGAnsDrop(PMSG_ANS_REALM_ITEM_DROP * lpMsg)
{
	if (ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (lpMsg->btResult == 0)
	{
		g_Log.Add("[RealmItemDrop] Drop Item Reject: [%s][%s] DropID:%d", lpObj->AccountID, lpObj->Name, lpMsg->iDropID);
		return;
	}

	g_ItemDropControl.CreateLimitDropItem(lpObj, this->m_System, lpMsg->iDropID, "RealmItemDrop", false);	// dump 1402826F0
}
