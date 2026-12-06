//////////////////////////////////////////////////////////////////////
// NoticeSystem.h
// S22 Plugins\NoticeSystem.xml (dump object 141994B30, loader 140464090): colored notices (FA:10 type 2) of item pick up
// (CGItemGetRequest / CGMuunItemGetRequest), player kills (gObjPlayerKiller), monster spawns (Eledorado event, with an
// invincibility buff) and a notice to everybody when a listed monster dies (gObjLifeCheck).
#ifndef NOTICESYSTEM_H
#define NOTICESYSTEM_H

#pragma once

enum NOTICE_SYSTEM_MSG
{
	NOTICE_SYSTEM_MSG_ITEM_GET = 0,	// PlayerName, MapName, Tag, ItemName
	NOTICE_SYSTEM_MSG_KILL = 1,	// KillerName, VictimName, MapName, X, Y
	NOTICE_SYSTEM_MSG_SPAWN = 2,	// MonsterName, MapName, X, Y
	MAX_NOTICE_SYSTEM_MSG = 3,
};

enum NOTICE_SYSTEM_TAG
{
	NOTICE_SYSTEM_TAG_NORMAL = 0,
	NOTICE_SYSTEM_TAG_EXC = 1,
	NOTICE_SYSTEM_TAG_SET = 2,
	MAX_NOTICE_SYSTEM_TAG = 3,
};

struct NOTICE_SYSTEM_ITEM	// dump 8 bytes
{
	int iCat;	// -1 any armor part (7..11)
	int iIndex;
	int iLevel;
	bool bExc;
	bool bSet;
};

struct NOTICE_SYSTEM_SPAWN	// dump 6 bytes
{
	WORD wMonster;
	WORD wMap;	// 0xFFFF any
	WORD wInvincibleTime;	// seconds
};

struct NOTICE_SYSTEM_MESSAGE	// dump 48 bytes
{
	std::string strText;
	BYTE btRGB[3];
};

class CItem;
struct OBJECTSTRUCT;

class CNoticeSystem
{
public:
	CNoticeSystem();
	virtual ~CNoticeSystem();

	void Load(LPSTR szFile);	// dump 140464090

	bool IsItemNotice(CItem * lpItem);	// dump 140464D80
	void SendItemNotice(OBJECTSTRUCT * lpObj, CItem * lpItem);	// dump 140464EA0
	bool IsMonsterKillNotice(WORD wClass);	// dump 140465160
	void SendMonsterKillNotice(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpMonster);	// dump 1404651A0
	bool IsMonsterSpawnNotice(OBJECTSTRUCT * lpMonster);	// dump 1404654F0
	void SendMonsterSpawnNotice(OBJECTSTRUCT * lpMonster);	// dump 140465560
	void SendPlayerKillNotice(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj);	// dump gObjPlayerKiller
	void SendColorNotice(int aIndex, LPSTR szMsg, BYTE * btRGB);	// dump 14040A010, FA:10 type 2 (also LimitedUseCommand)

private:
	std::string GetItemTag(CItem * lpItem);	// dump 140465750

	BYTE m_btPvPRGB[3];	// +0
	bool m_bEnable;	// +3
	bool m_bItemGetNotice;	// +4
	BYTE m_btItemGetNoticeType;	// +5: 0 colored notice to everybody, 1 notice
	bool m_bMonsterKillNotice;	// +6
	bool m_bMonsterSpawnNotice;	// +7
	bool m_bPvPNotice;	// +8
	std::vector<NOTICE_SYSTEM_ITEM> m_vtItem;
	std::vector<NOTICE_SYSTEM_SPAWN> m_vtSpawn;
	std::vector<WORD> m_vtKillMonster;
	NOTICE_SYSTEM_MESSAGE m_Message[MAX_NOTICE_SYSTEM_MSG];
	std::string m_strTag[MAX_NOTICE_SYSTEM_TAG];
};

extern CNoticeSystem g_NoticeSystem;

#endif
