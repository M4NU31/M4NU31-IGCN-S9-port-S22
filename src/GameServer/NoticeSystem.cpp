//////////////////////////////////////////////////////////////////////
// NoticeSystem.cpp
#include "stdafx.h"
#include "NoticeSystem.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "TNotice.h"
#include "Lang.h"
#include "GameMain.h"
#include "MonsterAttr.h"
#include "BuffEffectSlot.h"
#include "configread.h"
#include "winutil.h"

CNoticeSystem g_NoticeSystem;

CNoticeSystem::CNoticeSystem()
{
	this->m_btPvPRGB[0] = 140;
	this->m_btPvPRGB[1] = 190;
	this->m_btPvPRGB[2] = 195;
	this->m_bEnable = false;
	this->m_bItemGetNotice = false;
	this->m_btItemGetNoticeType = 0;
	this->m_bMonsterKillNotice = false;
	this->m_bMonsterSpawnNotice = false;
	this->m_bPvPNotice = false;
}

CNoticeSystem::~CNoticeSystem()
{
}

void CNoticeSystem::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_vtItem.clear();
	this->m_vtSpawn.clear();
	this->m_vtKillMonster.clear();

	for (int i = 0; i < MAX_NOTICE_SYSTEM_MSG; i++)
	{
		this->m_Message[i].strText.clear();
		memset(this->m_Message[i].btRGB, 0, sizeof(this->m_Message[i].btRGB));
	}

	for (int i = 0; i < MAX_NOTICE_SYSTEM_TAG; i++)
	{
		this->m_strTag[i].clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("NoticeSystem");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);

	pugi::xml_node pvp = main.child("PvPNotice");

	this->m_bPvPNotice = pvp.attribute("Enable").as_bool(true);
	this->m_btPvPRGB[0] = pvp.attribute("R").as_int(140);
	this->m_btPvPRGB[1] = pvp.attribute("G").as_int(190);
	this->m_btPvPRGB[2] = pvp.attribute("B").as_int(195);

	for (pugi::xml_node tag = main.child("Tags").child("Tag"); tag; tag = tag.next_sibling())
	{
		int iId = tag.attribute("Id").as_int(0);

		if (iId >= 0 && iId < MAX_NOTICE_SYSTEM_TAG)
		{
			this->m_strTag[iId] = tag.attribute("Text").as_string("");
		}
	}

	for (pugi::xml_node msg = main.child("Messages").child("Msg"); msg; msg = msg.next_sibling())
	{
		int iId = msg.attribute("ID").as_int(0);

		if (iId < 0 || iId >= MAX_NOTICE_SYSTEM_MSG)
		{
			continue;
		}

		this->m_Message[iId].strText = msg.attribute("Text").as_string("");

		// RGB="R,G,B"
		char szRGB[64];
		strncpy(szRGB, msg.attribute("RGB").as_string(""), sizeof(szRGB) - 1);
		szRGB[sizeof(szRGB) - 1] = 0;

		int iColor = 0;

		for (char * lpToken = strtok(szRGB, ","); lpToken != NULL && iColor < 3; lpToken = strtok(NULL, ","))
		{
			this->m_Message[iId].btRGB[iColor++] = atoi(lpToken);
		}
	}

	pugi::xml_node item_get = main.child("ItemGetNotice");

	this->m_bItemGetNotice = item_get.attribute("Enabled").as_bool(false);
	this->m_btItemGetNoticeType = item_get.attribute("Type").as_int(0);

	for (pugi::xml_node item = item_get.child("Item"); item; item = item.next_sibling())
	{
		NOTICE_SYSTEM_ITEM Item;

		Item.iCat = (char)item.attribute("Cat").as_int(0);
		Item.iIndex = item.attribute("Index").as_int(0);
		Item.iLevel = item.attribute("Level").as_int(0);
		Item.bExc = item.attribute("IsExc").as_bool(false);
		Item.bSet = item.attribute("IsSet").as_bool(false);

		this->m_vtItem.push_back(Item);
	}

	pugi::xml_node kill = main.child("MonsterKillNotice");

	this->m_bMonsterKillNotice = kill.attribute("Enabled").as_bool(false);

	for (pugi::xml_node monster = kill.child("Monster"); monster; monster = monster.next_sibling())
	{
		this->m_vtKillMonster.push_back(monster.attribute("ID").as_int(0));
	}

	pugi::xml_node spawn = main.child("MonsterSpawnNotice");

	this->m_bMonsterSpawnNotice = spawn.attribute("Enabled").as_bool(false);

	for (pugi::xml_node monster = spawn.child("Monster"); monster; monster = monster.next_sibling())
	{
		NOTICE_SYSTEM_SPAWN Spawn;

		Spawn.wMonster = monster.attribute("ID").as_int(0);
		Spawn.wMap = monster.attribute("MapNum").as_int(0);
		Spawn.wInvincibleTime = monster.attribute("InvincibleBuffDuration").as_int(0);

		this->m_vtSpawn.push_back(Spawn);
	}

	g_Log.Add("NoticeSystem::LoadFile -> DONE");
}

// dump 140464D80; the level check returns true below the configured level, like the dump
bool CNoticeSystem::IsItemNotice(CItem * lpItem)
{
	if (this->m_bEnable == false || this->m_bItemGetNotice == false)
	{
		return false;
	}

	int iCat = lpItem->m_Type / 512;
	int iIndex = lpItem->m_Type % 512;

	for (std::vector<NOTICE_SYSTEM_ITEM>::iterator It = this->m_vtItem.begin(); It != this->m_vtItem.end(); It++)
	{
		if (It->iCat == -1)
		{
			if (iCat < 7 || iCat > 11 || iIndex != It->iIndex)
			{
				continue;
			}
		}
		else if (ITEMGET(It->iCat, It->iIndex) != lpItem->m_Type)
		{
			continue;
		}

		if (lpItem->m_Level < It->iLevel)
		{
			return true;
		}

		if (It->bSet == true)
		{
			if (lpItem->IsSetItem() != FALSE)
			{
				return true;
			}

			continue;
		}

		if (It->bExc == false || lpItem->IsExtItem() != FALSE)
		{
			return true;
		}
	}

	return false;
}

std::string CNoticeSystem::GetItemTag(CItem * lpItem)
{
	std::string strTag;

	if (lpItem->IsSetItem() != FALSE)
	{
		strTag.append(this->m_strTag[NOTICE_SYSTEM_TAG_SET]);
	}

	if (lpItem->IsExtItem() != FALSE)
	{
		if (strTag.empty() == false)
		{
			strTag.append(" ");
		}

		strTag.append(this->m_strTag[NOTICE_SYSTEM_TAG_EXC]);
	}

	return strTag;
}

void CNoticeSystem::SendColorNotice(int aIndex, LPSTR szMsg, BYTE * btRGB)
{
	if (gObj[aIndex].Connected != PLAYER_PLAYING || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	PMSG_POST_DATA pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x10, sizeof(pMsg));
	pMsg.btType = 2;
	pMsg.btColorRGB[0] = btRGB[0];
	pMsg.btColorRGB[1] = btRGB[1];
	pMsg.btColorRGB[2] = btRGB[2];
	memcpy(pMsg.szMessage, szMsg, sizeof(pMsg.szMessage));

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CNoticeSystem::SendItemNotice(OBJECTSTRUCT * lpObj, CItem * lpItem)
{
	char szMsg[256];
	memset(szMsg, 0, sizeof(szMsg));

	if (this->m_btItemGetNoticeType == 0)
	{
		std::string strTag = this->GetItemTag(lpItem);

		for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			_snprintf(szMsg, sizeof(szMsg) - 1, this->m_Message[NOTICE_SYSTEM_MSG_ITEM_GET].strText.c_str(), lpObj->Name,
				Lang.GetMap(gObj[n].m_iLangID, lpObj->MapNumber), strTag.c_str(), ItemAttribute[lpItem->m_Type].Name);	// dump 140464EA0: the map in the language of each user
			this->SendColorNotice(n, szMsg, this->m_Message[NOTICE_SYSTEM_MSG_ITEM_GET].btRGB);
		}
	}
	else if (this->m_btItemGetNoticeType == 1)
	{
		// the dump sends the buffer before writing anything into it (an empty notice)
		PMSG_NOTICE pNotice;
		TNotice::MakeNoticeMsg(&pNotice, 0, szMsg);
		TNotice::SendNoticeToAllUser(&pNotice);
	}
}

bool CNoticeSystem::IsMonsterKillNotice(WORD wClass)
{
	if (this->m_bEnable == false || this->m_bMonsterKillNotice == false)
	{
		return false;
	}

	for (std::vector<WORD>::iterator It = this->m_vtKillMonster.begin(); It != this->m_vtKillMonster.end(); It++)
	{
		if (*It == wClass)
		{
			return true;
		}
	}

	return false;
}

void CNoticeSystem::SendMonsterKillNotice(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpMonster)
{
	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(lpMonster->Class);

	if (lpAttr == NULL)
	{
		return;
	}

	// dump 1404651A0: one text per language (14064CE80, languages 0..5 with their map name) sent to every playing user in its
	// language (14064CF80)
	NOTICE_LANG Notice;
	memset(&Notice, 0, sizeof(Notice));

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		TNotice::MakeNoticeLang(&Notice, 0, i, (LPSTR)this->m_Message[NOTICE_SYSTEM_MSG_KILL].strText.c_str(), lpObj->Name, lpAttr->m_Name,
			Lang.GetMap(i, lpObj->MapNumber), lpMonster->X, lpMonster->Y);
	}

	TNotice::SendNoticeLangToAllUser(&Notice);
}

bool CNoticeSystem::IsMonsterSpawnNotice(OBJECTSTRUCT * lpMonster)
{
	if (this->m_bEnable == false || this->m_bMonsterSpawnNotice == false || lpMonster == NULL || lpMonster->Connected != PLAYER_PLAYING)
	{
		return false;
	}

	for (std::vector<NOTICE_SYSTEM_SPAWN>::iterator It = this->m_vtSpawn.begin(); It != this->m_vtSpawn.end(); It++)
	{
		if (It->wMonster == lpMonster->Class && (It->wMap == lpMonster->MapNumber || It->wMap == 0xFFFF))
		{
			return true;
		}
	}

	return false;
}

void CNoticeSystem::SendMonsterSpawnNotice(OBJECTSTRUCT * lpMonster)
{
	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(lpMonster->Class);

	if (lpAttr == NULL)
	{
		return;
	}

	char szMsg[256];

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		_snprintf(szMsg, sizeof(szMsg) - 1, this->m_Message[NOTICE_SYSTEM_MSG_SPAWN].strText.c_str(), lpAttr->m_Name,
			Lang.GetMap(gObj[n].m_iLangID, lpMonster->MapNumber), lpMonster->X, lpMonster->Y);	// dump 140465560: the map in the language of each user
		szMsg[sizeof(szMsg) - 1] = 0;
		this->SendColorNotice(n, szMsg, this->m_Message[NOTICE_SYSTEM_MSG_SPAWN].btRGB);
	}

	int iInvincibleTime = 0;

	for (std::vector<NOTICE_SYSTEM_SPAWN>::iterator It = this->m_vtSpawn.begin(); It != this->m_vtSpawn.end(); It++)
	{
		if (It->wMonster == lpMonster->Class && (It->wMap == lpMonster->MapNumber || It->wMap == 0xFFFF))
		{
			iInvincibleTime = It->wInvincibleTime;
		}
	}

	gObjAddBuffEffect(lpMonster, BUFFTYPE_INVISIBLE2, 0, 0, 0, 0, iInvincibleTime);	// buff 133
}

void CNoticeSystem::SendPlayerKillNotice(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj)
{
	if (this->m_bPvPNotice == false)
	{
		return;
	}

	char szText[256];
	char szMsg[256];

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnected(n) == FALSE)
		{
			continue;
		}

		_snprintf(szText, sizeof(szText) - 1, this->m_Message[NOTICE_SYSTEM_MSG_KILL].strText.c_str(), lpObj->Name, lpTargetObj->Name,
			Lang.GetMap(0, lpObj->MapNumber), lpTargetObj->X, lpTargetObj->Y);
		szText[sizeof(szText) - 1] = 0;
		_snprintf(szMsg, sizeof(szMsg) - 1, " %s", szText);
		szMsg[sizeof(szMsg) - 1] = 0;
		this->SendColorNotice(n, szMsg, this->m_btPvPRGB);
	}

	g_Log.Add("[PVP Kill Notice] %s Killed %s in %s", lpObj->Name, lpTargetObj->Name, Lang.GetMap(0, lpObj->MapNumber));
}
