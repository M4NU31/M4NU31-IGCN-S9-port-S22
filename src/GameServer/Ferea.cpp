#include "stdafx.h"
#include "winutil.h"
#include "Ferea.h"
#include "TNotice.h"
#include "user.h"
#include "GameMain.h"
#include "LargeRand.h"
#include "TMonsterSkillManager.h"
#include "BuffEffectSlot.h"
#include "protocol.h"
#include "BloodCastle.h"
#include "TLog.h"
#include "configread.h"
#include "Lang.h"
#include "MapClass.h"
#include "ArcaBattle.h"
#include "gObjMonster.h"
#include "MagicDamage.h"
#include "MagicInf.h"
#include "pugixml.hpp"

FereaBoss g_FereaBoss;
FereaBossZone g_FereaBossZone;

const BYTE g_btFereaBossZoneBlockMapXY[5][4] =
{
	0x31, 0x79, 0x34, 0x7C,
	0x35, 0x78, 0x39, 0x7D,
	0x3A, 0x78, 0x3C, 0x7C,
	0x3D, 0x77, 0x40, 0x7E,
	0x3C, 0x7D, 0x3C, 0x7D,	// dump file offset 0x9CB208 (the 9.5 table had x2 = 0x4C)
};

const BYTE g_btFereaBossZoneMapXY[4] =
{
	0x14, 0x6A, 0x30, 0x8C,
};

const BYTE g_btFereaBossZoneMobSummonMapXY[4] =
{
	0x17, 0x6A, 0x30, 0x89,
};

const BYTE g_btFereaBossZoneDoorFrontMapXY[4] =
{
	0x31, 0x77, 0x40, 0x7E,
};

int g_iFereaBossRefillLifeValue;
int g_iFereaBossWhirlwindDamageVal;
int g_iFereaBossWhirlwindDis;
int g_iFereaBossLandMineVal;
int g_iFereaBossRoarofLordDis;
int g_iFereaBossSummonMonMax;

FereaBossZone::FereaBossZone()
{
	for (int i = 0; i < MAX_FEREA_BOSS_ZONE_PHASE; i++)
	{
		m_bCBSummon[i] = FALSE;
	}

	m_iSumMonCnt = 0;
	m_iBossZoneStatus = 0;
	m_bChkRegenCB = FALSE;
	m_lRegenCBTime = 0;
	m_bEnable = false;
	m_iSuccessStartBaseHour = 12;
	m_iSuccessStartAddHour = 12;
	m_iFailureStartMin = 5;

	for (int i = 0; i < MAX_FEREA_BOSS_ZONE_PHASE; i++)
	{
		m_iCBHpPhase[i] = 0;
	}

	memset(stSumMonInfo, 0, sizeof(stSumMonInfo));
	memset(&m_stSumMonPos, 0, sizeof(m_stSumMonPos));
}

FereaBossZone::~FereaBossZone()
{
}

// dump 1403F7080: Lang 667 crystal orbs created, 668 boss not killed, 669 boss killed by %s
void FereaBossZone::NotifyBossZoneStatus(int iNotifyNum, int aIndex)
{
	NOTICE_LANG Notice;

	memset(&Notice, 0, sizeof(Notice));

	for (int n = 0; n < MAX_NOTICE_LANG; n++)
	{
		if (iNotifyNum == MSG_FEREA_BOSS_ZONE_START)
		{
			TNotice::MakeNoticeLang(&Notice, 0, n, "%s", Lang.GetText(n, 667));
		}
		else if (iNotifyNum == MSG_FEREA_BOSS_ZONE_FAIL)
		{
			TNotice::MakeNoticeLang(&Notice, 0, n, "%s", Lang.GetText(n, 668));
		}
		else if (iNotifyNum == MSG_FEREA_BOSS_ZONE_SUCCESS)
		{
			TNotice::MakeNoticeLang(&Notice, 0, n, Lang.GetText(n, 669), gObj[aIndex].Name);
		}
		else
		{
			return;
		}
	}

	// dump 1403F7080: the type 0 notice of the user language to every playing user (14064CF80), no color / count / speed of
	// its own
	TNotice::SendNoticeLangToAllUser(&Notice);
}

void FereaBossZone::SendBossZoneStatus(int aIndex)
{
	BYTE btStatus = m_iBossZoneStatus;

	_tagPMSG_SEND_FEREA_BOSS_ZONE_STATUS pMsg;
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF9;
	pMsg.h.subcode = 0x11;
	pMsg.btStatus = btStatus;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void FereaBossZone::SetBossZoneStatus(int iStatus)
{
	m_iBossZoneStatus = iStatus;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObj[n].MapNumber == MAP_INDEX_FEREA)
		{
			SendBossZoneStatus(n);
		}
	}
}

// dump 1403F7290
void FereaBossZone::Load(const char *lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load error! %s", lpszFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("FereaBossZone");

	this->m_bEnable = main.attribute("Enable").as_int(1) != 0;

	pugi::xml_node regen = main.child("RegenTime");
	this->m_iSuccessStartBaseHour = regen.attribute("SuccessStartBaseHour").as_int(12);
	this->m_iSuccessStartAddHour = regen.attribute("SuccessStartAddHour").as_int(12);
	this->m_iFailureStartMin = regen.attribute("FailureStartMin").as_int(5);

	if (this->m_iSuccessStartAddHour < 1)
	{
		this->m_iSuccessStartAddHour = 1;
	}

	g_iFereaBossRefillLifeValue = main.child("HPRecovery").attribute("Value").as_int(70000);

	pugi::xml_node skills = main.child("Skills");
	g_iFereaBossWhirlwindDamageVal = skills.attribute("WhirlWindDamagePercent").as_int(80);
	g_iFereaBossWhirlwindDis = skills.attribute("WhirlWindDistance").as_int(3);
	g_iFereaBossLandMineVal = skills.attribute("LandMineDamagePercent").as_int(95);
	g_iFereaBossRoarofLordDis = skills.attribute("RoarDistance").as_int(6);

	for (pugi::xml_node phase = main.child("CrystalBall").child("Phase"); phase; phase = phase.next_sibling("Phase"))
	{
		int iNumber = phase.attribute("Number").as_int();

		if (iNumber < 0 || iNumber >= MAX_FEREA_BOSS_ZONE_PHASE)
		{
			this->m_bEnable = false;
			return;
		}

		this->m_iCBHpPhase[iNumber] = phase.attribute("Life").as_int();
	}

	pugi::xml_node pos = main.child("SummonMonsterPos");
	this->m_stSumMonPos.iBeginX = pos.attribute("StartX").as_int();
	this->m_stSumMonPos.iBeginY = pos.attribute("StartY").as_int();
	this->m_stSumMonPos.iEndX = pos.attribute("EndX").as_int();
	this->m_stSumMonPos.iEndY = pos.attribute("EndY").as_int();

	pugi::xml_node info = main.child("SummonMonsterInfo");
	g_iFereaBossSummonMonMax = info.attribute("MaxMonster").as_int(25);

	memset(stSumMonInfo, 0, sizeof(stSumMonInfo));

	for (int i = 0; i < MAX_FEREA_SUMMON_MONSTER; i++)
	{
		stSumMonInfo[i].iGroup = -1;
	}

	int nArrayIndex = 0;

	for (pugi::xml_node group = info.child("Group"); group && nArrayIndex < MAX_FEREA_SUMMON_MONSTER; group = group.next_sibling("Group"))
	{
		int iGroup = group.attribute("Number").as_int();

		if (iGroup < 0 || iGroup > MAX_FEREA_BOSS_ZONE_PHASE - 2)
		{
			this->m_bEnable = false;
			return;
		}

		stSumMonInfo[nArrayIndex].iGroup = iGroup;
		stSumMonInfo[nArrayIndex].iMonIndex = group.attribute("Index").as_int();
		stSumMonInfo[nArrayIndex].iMonCnt = group.attribute("Count").as_int();
		stSumMonInfo[nArrayIndex].iMonAtt = group.attribute("Element").as_int();
		nArrayIndex++;
	}
}

void FereaBossZone::ChkCrystalBallRegen()
{
	if (this->m_bEnable == false)
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() != SERVER_NORMAL)	// dump 1403F77DC (no Arca Battle server check)
	{
		return;
	}

	if (m_bChkRegenCB == false)
	{
		return;
	}

	time_t tCurrent = time(NULL);

	if (tCurrent > m_lRegenCBTime)
	{
		char szTime[64];
		strftime(szTime, sizeof(szTime), "%Y-%m-%d %p%I:%M", localtime(&tCurrent));

		m_lRegenCBTime = 0;
		FereaBossZoneInit();
		g_Log.Add("[FereaBossZone][ChkCrystallBallRegen] %s", szTime);	// dump 1403F7945
	}
}

// success: SuccessStartBaseHour + rand(SuccessStartAddHour) hours, failure: FailureStartMin minutes
void FereaBossZone::SetCrystalBallRegenTime(bool bSuccessResult)
{
	int nHour = 0;
	int nMin = 0;

	if (bSuccessResult == true)
	{
		nHour = this->m_iSuccessStartBaseHour + (rand() % this->m_iSuccessStartAddHour);
	}
	else
	{
		nMin = this->m_iFailureStartMin;
	}

	time_t tExpireTime = time(NULL) + nHour * 3600 + nMin * 60;

	m_lRegenCBTime = tExpireTime;
	m_bChkRegenCB = true;

	char szTime[64];
	strftime(szTime, sizeof(szTime), "%Y-%m-%d %p%I:%M", localtime(&tExpireTime));
	g_Log.Add("[FereaBossZone][CrystalBallRegenTime] %s", szTime);
}

void FereaBossZone::FereaBossZoneInit()
{
	if (this->m_bEnable == false)
	{
		return;
	}

	if (g_ArcaBattle.IsArcaBattleServer() == TRUE || g_ConfigRead.server.GetServerType() != SERVER_NORMAL)
	{
		return;
	}

	if (AddMonster(735, 24, 123, 25, 124, 0) < 0)
	{
		g_Log.Add("[FereaBossZone][CrystalBallRegen] FAIL!!!");
		return;
	}

	NotifyBossZoneStatus(MSG_FEREA_BOSS_ZONE_START, 0);
	g_Log.Add("[FereaBossZone][CrystalBallRegen] Create");
	m_bChkRegenCB = false;
}

// S22 IGC.GameServer_R_dump.exe sub_1403F7CC0 (+ FereaBoss clear 1403F9340); the dump leaves the status to SetBossZoneStatus
// of its callers (FailBossBattles / DieBoss), which set it open right after
void FereaBossZone::Clear()
{
	ClearMonster();

	for (int i = 0; i < MAX_FEREA_BOSS_ZONE_PHASE; i++)
	{
		m_bCBSummon[i] = false;
	}

	m_iSumMonCnt = 0;
	m_iBossZoneStatus = BOSS_ZONE_STATUS_OPEN;
	m_bChkRegenCB = false;

	g_FereaBoss.Clear();
}

void FereaBossZone::ClearMonster()
{
	for (int i = 0; i < g_ConfigRead.server.GetObjectMaxMonster(); i++)
	{
		LPOBJ lpTargetObj = &gObj[i];

		if (lpTargetObj->MapNumber == MAP_INDEX_FEREA && lpTargetObj->Connected == PLAYER_PLAYING && lpTargetObj->Type == OBJ_MONSTER)
		{
			if (IsFereaBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
			{
				gObjDel(lpTargetObj->m_Index);
			}
		}
	}
}

bool FereaBossZone::IsFereaBossZone(int X, int Y)
{
	return X >= g_btFereaBossZoneMapXY[0] && X <= g_btFereaBossZoneMapXY[2] && Y >= g_btFereaBossZoneMapXY[1] && Y <= g_btFereaBossZoneMapXY[3];
}

bool FereaBossZone::IsFereaBossZoneMobSummonArea(int X, int Y)
{
	return X >= g_btFereaBossZoneMobSummonMapXY[0] && X <= g_btFereaBossZoneMobSummonMapXY[2] && Y >= g_btFereaBossZoneMobSummonMapXY[1] && Y <= g_btFereaBossZoneMobSummonMapXY[3];
}

bool FereaBossZone::IsUserFereaBossBattles(int X, int Y)
{
	return X >= g_btFereaBossZoneMapXY[0] && X <= g_btFereaBossZoneMapXY[2] && Y >= g_btFereaBossZoneMapXY[1] && Y <= g_btFereaBossZoneMapXY[3] && m_iBossZoneStatus == BOSS_ZONE_STATUS_CLOSE;
}

bool FereaBossZone::IsUserFereaBossBattles(LPOBJ lpObj)
{
	int X = lpObj->X;
	int Y = lpObj->Y;

	if (gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return false;
	}

	if (lpObj->MapNumber != MAP_INDEX_FEREA)
	{
		return false;
	}

	return IsUserFereaBossBattles(X, Y);
}

bool FereaBossZone::IsUserFereaBossBattlesNearTheDoor(int X, int Y)
{
	return X >= g_btFereaBossZoneDoorFrontMapXY[0] && X <= g_btFereaBossZoneDoorFrontMapXY[2] && Y >= g_btFereaBossZoneDoorFrontMapXY[1] && Y <= g_btFereaBossZoneDoorFrontMapXY[3] && m_iBossZoneStatus == BOSS_ZONE_STATUS_CLOSE;
}

void FereaBossZone::BlockBossZoneDoor()
{
	if (MapC[MAP_INDEX_FEREA].m_attrbuf == NULL)	// terrain .att not loaded
	{
		return;
	}

	for (int n = 0; n < 5; n++)
	{
		for (int i = g_btFereaBossZoneBlockMapXY[n][0]; i <= g_btFereaBossZoneBlockMapXY[n][2]; i++)
		{
			for (int j = g_btFereaBossZoneBlockMapXY[n][1]; j <= g_btFereaBossZoneBlockMapXY[n][3]; j++)
			{
				MapC[MAP_INDEX_FEREA].m_attrbuf[j * 256 + i] |= 0x04;
			}
		}
	}

	SendBossZoneDoorBlockInfo(true);
	BossZoneDoorFrontUserSendToSafeZone();
}

void FereaBossZone::ReleaseBossZoneDoor()
{
	if (MapC[MAP_INDEX_FEREA].m_attrbuf == NULL)	// terrain .att not loaded
	{
		return;
	}

	for (int n = 0; n < 5; n++)
	{
		for (int i = g_btFereaBossZoneBlockMapXY[n][0]; i <= g_btFereaBossZoneBlockMapXY[n][2]; i++)
		{
			for (int j = g_btFereaBossZoneBlockMapXY[n][1]; j <= g_btFereaBossZoneBlockMapXY[n][3]; j++)
			{
				MapC[MAP_INDEX_FEREA].m_attrbuf[j * 256 + i] &= ~0x04;
			}
		}
	}

	SendBossZoneDoorBlockInfo(false);
}

void FereaBossZone::SendBossZoneDoorBlockInfo(bool bLive)
{
	char cTEMP_BUF[256];
	PMSG_SETMAPATTR_COUNT * lpMsg = (PMSG_SETMAPATTR_COUNT *)cTEMP_BUF;

	PHeadSetB((LPBYTE)lpMsg, 0x46, sizeof(PMSG_SETMAPATTR_COUNT) + sizeof(PMSG_SETMAPATTR) * 10);
	PMSG_SETMAPATTR * lpMsgBody = (PMSG_SETMAPATTR *)&cTEMP_BUF[7];

	lpMsg->btType = 0;
	lpMsg->btCount = 5;
	lpMsg->btMapAttr = 4;
	(bLive) ? (lpMsg->btMapSetType = 0) : (lpMsg->btMapSetType = 1);

	int nIndex = 0;

	for (int n = 0; n < 5; n++)
	{
		lpMsgBody[nIndex].btX = g_btFereaBossZoneBlockMapXY[n][0];
		lpMsgBody[nIndex].btY = g_btFereaBossZoneBlockMapXY[n][1];
		nIndex += 1;

		lpMsgBody[nIndex].btX = g_btFereaBossZoneBlockMapXY[n][2];
		lpMsgBody[nIndex].btY = g_btFereaBossZoneBlockMapXY[n][3];
		nIndex += 1;
	}

	for (int aIndex = g_ConfigRead.server.GetObjectStartUserIndex(); aIndex < g_ConfigRead.server.GetObjectMax(); aIndex++)
	{
		if (gObj[aIndex].MapNumber == MAP_INDEX_FEREA)
		{
			if (gObj[aIndex].Connected > PLAYER_LOGGED)
			{
				IOCP.DataSend(aIndex, (LPBYTE)cTEMP_BUF, cTEMP_BUF[1]);
			}
		}
	}
}

void FereaBossZone::SendToUserBossZoneDoorBlockInfo(int nUserIndex)
{
	if (m_iBossZoneStatus == BOSS_ZONE_STATUS_OPEN)
	{
		return;
	}

	bool bLive = false;

	char cTEMP_BUF[256];
	PMSG_SETMAPATTR_COUNT * lpMsg = (PMSG_SETMAPATTR_COUNT *)cTEMP_BUF;

	PHeadSetB((LPBYTE)lpMsg, 0x46, sizeof(PMSG_SETMAPATTR_COUNT) + sizeof(PMSG_SETMAPATTR) * 10);
	PMSG_SETMAPATTR * lpMsgBody = (PMSG_SETMAPATTR *)&cTEMP_BUF[7];

	lpMsg->btType = 0;
	lpMsg->btCount = 5;
	lpMsg->btMapAttr = 4;

	if (m_iBossZoneStatus == BOSS_ZONE_STATUS_CLOSE)
	{
		bLive = true;
	}

	(bLive) ? (lpMsg->btMapSetType = 0) : (lpMsg->btMapSetType = 1);

	int nIndex = 0;

	for (int n = 0; n < 5; n++)
	{
		lpMsgBody[nIndex].btX = g_btFereaBossZoneBlockMapXY[n][0];
		lpMsgBody[nIndex].btY = g_btFereaBossZoneBlockMapXY[n][1];
		nIndex += 1;

		lpMsgBody[nIndex].btX = g_btFereaBossZoneBlockMapXY[n][2];
		lpMsgBody[nIndex].btY = g_btFereaBossZoneBlockMapXY[n][3];
		nIndex += 1;
	}

	if (gObj[nUserIndex].Connected > PLAYER_LOGGED)
	{
		IOCP.DataSend(nUserIndex, (LPBYTE)cTEMP_BUF, cTEMP_BUF[1]);
	}
}

void FereaBossZone::BossZoneDoorFrontUserSendToSafeZone()
{
	for (int nIndex = g_ConfigRead.server.GetObjectStartUserIndex(); nIndex < g_ConfigRead.server.GetObjectMax(); nIndex++)
	{
		if (gObj[nIndex].MapNumber == MAP_INDEX_FEREA && gObj[nIndex].Connected > PLAYER_LOGGED)
		{
			int X = gObj[nIndex].X;
			int Y = gObj[nIndex].Y;

			if (X >= g_btFereaBossZoneDoorFrontMapXY[0] && X <= g_btFereaBossZoneDoorFrontMapXY[2] &&
				Y >= g_btFereaBossZoneDoorFrontMapXY[1] && Y <= g_btFereaBossZoneDoorFrontMapXY[3])
			{
				gObjMoveGate(nIndex, 509);
			}
		}
	}
}

bool FereaBossZone::ChkBossZonePlayer()
{
	for (int nIndex = g_ConfigRead.server.GetObjectStartUserIndex(); nIndex < g_ConfigRead.server.GetObjectMax(); nIndex++)
	{
		if (gObj[nIndex].MapNumber == MAP_INDEX_FEREA && gObjIsConnected(nIndex) == TRUE)
		{
			if (IsFereaBossZone(gObj[nIndex].X, gObj[nIndex].Y) == true)
			{
				return true;
			}
		}
	}

	return false;
}

void FereaBossZone::FailBossBattles()
{
	Clear();
	SetBossZoneStatus(BOSS_ZONE_STATUS_OPEN);
	ReleaseBossZoneDoor();
	SetCrystalBallRegenTime(false);
	NotifyBossZoneStatus(MSG_FEREA_BOSS_ZONE_FAIL, 0);
}

void FereaBossZone::FereaBossTeleport(LPOBJ lpObj)
{
	int iMapNum = MAP_INDEX_FEREA;
	int nUserCnt = 0;
	int ArrIndex[10] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
	int nUserIndex = 0;

	if (lpObj->m_State != 2)
	{
		return;
	}

	if (lpObj->Teleport != 0)
	{
		return;
	}

	for (int nIndex = g_ConfigRead.server.GetObjectStartUserIndex(); nIndex < g_ConfigRead.server.GetObjectMax(); nIndex++)
	{
		if (gObj[nIndex].MapNumber == iMapNum && gObjIsConnected(nIndex) == TRUE)
		{
			if (IsFereaBossZone(gObj[nIndex].X, gObj[nIndex].Y) == true)
			{
				if (nUserCnt >= 10)
				{
					break;
				}

				ArrIndex[nUserCnt] = nIndex;
				nUserCnt++;
			}
		}
	}

	if (nUserCnt > 0)
	{
		int nRand = GetLargeRand() % nUserCnt;

		if (nRand >= 10)
		{
			nRand = 9;
		}

		nUserIndex = ArrIndex[nRand];

		short nMapX = 0;
		short nMapY = 0;

		if (gObj[nUserIndex].MapNumber == iMapNum && gObjIsConnected(nUserIndex) == TRUE)
		{
			if (GetBoxPosition(iMapNum, gObj[nUserIndex].X - 4, gObj[nUserIndex].Y - 4, gObj[nUserIndex].X + 4, gObj[nUserIndex].Y + 4, nMapX, nMapY) != FALSE)
			{
				g_FereaBoss.Teleport(lpObj->m_Index, nMapX, nMapY);
				SummonMonsterTeleport(&gObj[nUserIndex]);
			}
		}
	}
}

void FereaBossZone::SummonMonsterTeleport(LPOBJ lpObj)
{
	int nMapNumber = MAP_INDEX_FEREA;
	int nMonCnt = 0;
	int nDis = 5;
	int nBeginX = lpObj->X - 5;
	int nBeginY = lpObj->Y - 5;
	int nEndX = lpObj->X + 5;
	int nEndY = lpObj->Y + 5;

	for (int nMonIdx = 0; nMonIdx < g_ConfigRead.server.GetObjectMaxMonster(); nMonIdx++)
	{
		if (gObj[nMonIdx].MapNumber == nMapNumber && gObj[nMonIdx].Connected == PLAYER_PLAYING && gObj[nMonIdx].Type == OBJ_MONSTER)
		{
			if (IsFereaBossZone(gObj[nMonIdx].X, gObj[nMonIdx].Y) == true)
			{
				if (gObj[nMonIdx].Class >= 736 && gObj[nMonIdx].Class <= 738)
				{
					if (gObj[nMonIdx].Live == TRUE)
					{
						short nMapX = 0;
						short nMapY = 0;

						if (GetBoxPosition(nMapNumber, nBeginX, nBeginY, nEndX, nEndY, nMapX, nMapY) != FALSE)
						{
							g_FereaBoss.Teleport(nMonIdx, nMapX, nMapY);
						}

						nMonCnt++;
					}
				}
			}
		}
	}

	if (nMonCnt > g_iFereaBossSummonMonMax)
	{
		g_Log.Add("[FereaBoss][Error][MonsterRegen] over max - nMonCnt %d ", nMonCnt);
		g_Log.Add("[FereaBoss][Error][MonsterRegen] error : %s %d", __FILE__, __LINE__);
		return;
	}

	for (int i = nMonCnt; i < g_iFereaBossSummonMonMax; i++)
	{
		int nRegenMonIndex = rand() % 3 + 736;
		int nIndex = AddMonster(nRegenMonIndex, nBeginX, nBeginY, nEndX, nEndY, 0);

		if (nIndex < 0)
		{
			g_Log.Add("[FereaBossZone][SummonMon] AddMonster fail!! [nIndex]:%d / %s %d", nIndex, __FILE__, __LINE__);
			return;
		}
	}
}

bool FereaBossZone::ChkTeleportSkillToUse(LPOBJ lpObj, BYTE MapX, BYTE MapY)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return false;
	}

	if (m_iBossZoneStatus == BOSS_ZONE_STATUS_OPEN)
	{
		return true;
	}

	if (IsUserFereaBossBattles(lpObj->X, lpObj->Y) == true)
	{
		if (IsUserFereaBossBattles(MapX, MapY) == true)
		{
			return true;
		}
	}

	else
	{
		if (IsUserFereaBossBattles(MapX, MapY) == false)
		{
			return true;
		}
	}

	return false;
}

bool FereaBossZone::ChkTalismanofResurrectionUse(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return false;
	}

	if (m_iBossZoneStatus == BOSS_ZONE_STATUS_OPEN)
	{
		return true;
	}

	if (lpObj->DieMapNumber != MAP_INDEX_FEREA)
	{
		return true;
	}

	if (IsUserFereaBossBattles(lpObj->DieX, lpObj->DieY) == true)
	{
		return false;
	}

	if (IsUserFereaBossBattlesNearTheDoor(lpObj->DieX, lpObj->DieY) == true)
	{
		return false;
	}

	return true;
}

bool FereaBossZone::ChkTalismanofMobilityUse(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return false;
	}

	if (m_iBossZoneStatus == BOSS_ZONE_STATUS_OPEN)
	{
		return true;
	}

	if (lpObj->MapNumber == MAP_INDEX_FEREA && IsUserFereaBossBattles(lpObj->X, lpObj->Y) == true)
	{
		return false;
	}

	if (lpObj->SaveMapNumber != MAP_INDEX_FEREA)
	{
		return true;
	}

	if (IsUserFereaBossBattles(lpObj->SaveX, lpObj->SaveY) == true)
	{
		return false;
	}

	if (IsUserFereaBossBattlesNearTheDoor(lpObj->SaveX, lpObj->SaveY) == true)
	{
		return false;
	}

	return true;
}

int FereaBossZone::CheckLifeStatus(LPOBJ lpObj)
{
	return (int)(lpObj->Life / lpObj->MaxLife * 100);
}

void FereaBossZone::CheckCrystalBallLife(LPOBJ lpObj)
{
	int nLifePercentageValue = CheckLifeStatus(lpObj);

	for (int i = 0; i < MAX_FEREA_BOSS_ZONE_PHASE - 1; i++)
	{
		if (m_iCBHpPhase[i] <= nLifePercentageValue)
		{
			continue;
		}

		if (m_iCBHpPhase[i + 1] >= nLifePercentageValue)
		{
			continue;
		}

		if (m_bCBSummon[i] == TRUE)
		{
			return;
		}

		if (m_bCBSummon[i] == FALSE)
		{
			SummonMonster(i, 0);
			m_bCBSummon[i] = TRUE;
			return;
		}
	}
}

void FereaBossZone::SummonMonster(int nGroupNumber, int iGenMonCnt)
{
	for (int i = 0; i < MAX_FEREA_SUMMON_MONSTER; i++)
	{
		if (stSumMonInfo[i].iGroup == nGroupNumber)
		{
			for (int n = 0; n < stSumMonInfo[i].iMonCnt; n++)
			{
				if (m_iSumMonCnt >= (MAX_FEREA_SUMMON_MONSTER * 2))
				{
					g_Log.Add("[FereaBossZone][SummonMon] AddMonster fail!! [GROUP]:%d", nGroupNumber);
					return;
				}

				int nIndex = AddMonster(stSumMonInfo[i].iMonIndex, m_stSumMonPos.iBeginX, m_stSumMonPos.iBeginY, m_stSumMonPos.iEndX, m_stSumMonPos.iEndY, stSumMonInfo[i].iMonAtt);
				
				if (nIndex < 0)
				{
					g_Log.Add("[FereaBossZone][SummonMon] AddMonster fail!! [nIndex]:%d", nIndex);
					return;			
				}

				m_iSumMonCnt++;
			}
		}
	}
}

BOOL FereaBossZone::SetPosMonster(int aIndex, int nMapNumber, int nBeginX, int nBeginY, int nEndX, int nEndY)
{
	if (!ObjectMaxRange(aIndex))
	{
		g_Log.Add("[FereaBossZone][Error] error : %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	lpObj->m_PosNum = -1;
	lpObj->MapNumber = nMapNumber;
	GetBoxPosition(nMapNumber, nBeginX, nBeginY, nEndX, nEndY, lpObj->X, lpObj->Y);
	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpObj->Dir = rand() % 8;
	lpObj->StartX = lpObj->X;
	lpObj->StartY = lpObj->Y;
	lpObj->DieRegen = FALSE;
	lpObj->MaxRegenTime = 0;

	return TRUE;
}

// dump FereaBossZone::GetBoxPosition 1403F8CE0: 100 tries, the point must be inside the summon area (sub_1403F7DB0 inline:
// X 0x17..0x30, Y 0x6A..0x89 = IsFereaBossZoneMobSummonArea). Original defects not reproduced: the dump divides by aw-ax / ah-ay
// without the minimum of 1 (division by zero on an empty box) and does not reject safe-zone tiles (attr 1)
BOOL FereaBossZone::GetBoxPosition(int mapnumber, int ax, int ay, int aw, int ah, short & mx, short & my)
{
	int count = 100;
	int w;
	int h;
	int tx;
	int ty;
	BYTE attr;

	while (count-- != 0)
	{
		w = aw - ax;
		h = ah - ay;

		if (w <= 0) w = 1;
		if (h <= 0) h = 1;

		tx = ax + (GetLargeRand() % w);
		ty = ay + (GetLargeRand() % h);

		attr = MapC[mapnumber].GetAttr(tx, ty);

		if (IsFereaBossZoneMobSummonArea(tx, ty) == true)
		{
			if ((attr & 0x01) != 0x01)
			{
				mx = tx;
				my = ty;
				return TRUE;
			}
		}
	}

	return FALSE;
}

int FereaBossZone::AddMonster(int iMonIndex, int iBeginX, int iBeginY, int iEndX, int iEndY, int iMonAttr)
{
	int nResult = gObjAddMonster(MAP_INDEX_FEREA);

	if (nResult < 0)
	{
		g_Log.Add("[FereaBossZone][SummonMon] AddMonster fail!! [INDEX]:%d", iMonIndex);
		return -1;
	}

	if (SetPosMonster(nResult, MAP_INDEX_FEREA, iBeginX, iBeginY, iEndX, iEndY) == FALSE)
	{
		gObjDel(nResult);
		g_Log.Add("[FereaBossZone][Error] error : %s %d", __FILE__, __LINE__);
		return -1;
	}

	if (gObjSetMonster(nResult, iMonIndex) == FALSE)
	{
		gObjDel(nResult);
		g_Log.Add("[FereaBossZone][Error] error : %s %d", __FILE__, __LINE__);
		return -1;
	}

	if (iMonAttr > 0)
	{
		gObj[nResult].m_iPentagramMainAttribute = iMonAttr;
	}

	gObj[nResult].m_Attribute = 60;
	g_Log.Add("[FereaBossZone][SummonMonster] MonsterIndex: %d/%s, MapNumber: %d, X: %d, Y: %d ", gObj[nResult].Class, gObj[nResult].Name, MAP_INDEX_FEREA, gObj[nResult].X, gObj[nResult].Y);

	return nResult;
}

void FereaBossZone::SummonBoss()
{
	g_FereaBoss.Clear();
	int nBossMonIndex = AddMonster(734, 27, 122, 28, 123, 0);

	if (nBossMonIndex < 0)
	{
		g_Log.Add("[FereaBossZone][SummonBossMon] SummonBoss fail!! [INDEX]:%d", nBossMonIndex);
		return;
	}

	gObj[nBossMonIndex].Dir = 3;

	FereaBossZone::SetBossZoneStatus(BOSS_ZONE_STATUS_CLOSE);
	FereaBossZone::BlockBossZoneDoor();
	g_Log.Add("[FereaBossZone] SummonBoss");

	_tagPMSG_PMSG_SEND_SUMMON_FEREA_BOSS pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF9;
	pMsg.h.subcode = 0x12;

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnectedGP(n) == FALSE)
		{
			continue;
		}

		if (lpTargetObj->MapNumber != MAP_INDEX_FEREA)
		{
			continue;
		}

		if (gObjCheckViewport(n, gObj[nBossMonIndex].X, gObj[nBossMonIndex].Y) == TRUE)
		{
			IOCP.DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
		}

		if (IsFereaBossZone(lpTargetObj->X, lpTargetObj->Y) == true)
		{
			g_Log.Add("[FereaBossZone] FEREA BOSS ZONE:Start User Info %s:%s:Map[%d:%d:%d]:Class[%d]", lpTargetObj->AccountID, lpTargetObj->Name,
				lpTargetObj->MapNumber, lpTargetObj->X, lpTargetObj->Y, lpTargetObj->Class);
		}
	}
}

void FereaBossZone::DieBoss(LPOBJ lpTargetObj)
{
	Clear();
	ReleaseBossZoneDoor();
	SetBossZoneStatus(BOSS_ZONE_STATUS_OPEN);
	NotifyBossZoneStatus(MSG_FEREA_BOSS_ZONE_SUCCESS, lpTargetObj->m_Index);
	SetCrystalBallRegenTime(true);
}

FereaBoss::FereaBoss()
{
	Clear();
}

FereaBoss::~FereaBoss()
{
}

void FereaBoss::Clear()
{
	m_iCurrentPhase = 0;
	m_bSkillUsed = false;
	m_iCurrentSummonPhase = 0;

	for (int i = 0; i < (MAX_FEREA_BOSS_ZONE_PHASE * 2); i++)
	{
		m_iSummonIndex[i] = -1;
	}

	m_bBuriedLandMine = false;
	m_iPosCnt = 0;
	m_iMineCnt = 0;
	m_iExplosionCnt = 0;
	m_dwMineChkTick = 0;
	m_bRoarofLord = false;
	m_iRecoverLifeInc = 0;
	m_iBossIndex = 0;

	for (int i = 0; i < MAX_FEREA_MINE; i++)
	{
		m_stMinePos[i].Clear();
	}
}

void FereaBoss::CheckFereaBossLife(LPOBJ lpObj)
{
	int nLifePercentageValue = CheckLifeStatus(lpObj);

	if (nLifePercentageValue <= 0)
	{
		return;
	}

	int nSummonPhase = nLifePercentageValue / 10;

	if (nSummonPhase >= 9)
	{
		return;
	}

	if (m_iCurrentSummonPhase == nSummonPhase)
	{
		return;
	}

	m_iCurrentSummonPhase = nSummonPhase;
	MonsterRegen(lpObj);
}

void FereaBoss::MonsterRegen(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		return;
	}

	int nBeginX = lpObj->X - 5;
	int nBeginY = lpObj->Y - 5;
	int nEndX = lpObj->X + 5;
	int nEndY = lpObj->Y + 5;
	int nMonCnt = 0;

	for (int nMonIdx = 0; nMonIdx < g_ConfigRead.server.GetObjectMaxMonster(); nMonIdx++)
	{
		if (gObj[nMonIdx].MapNumber == MAP_INDEX_FEREA && gObj[nMonIdx].Connected == PLAYER_PLAYING && gObj[nMonIdx].Type == OBJ_MONSTER && 
			g_FereaBossZone.IsFereaBossZone(gObj[nMonIdx].X, gObj[nMonIdx].Y) == true &&
			gObj[nMonIdx].Class >= 736 &&  gObj[nMonIdx].Class <= 738 && gObj[nMonIdx].Live == TRUE)
		{
			nMonCnt++;
		}
	}

	if (nMonCnt > g_iFereaBossSummonMonMax)
	{
		g_Log.Add("[FereaBoss][Error][MonsterRegen] over max - nMonCnt %d ", nMonCnt);
		g_Log.Add("[FereaBoss][Error][MonsterRegen] error : %s %d", __FILE__, __LINE__);
		return;
	}

	for (int i = nMonCnt; i < g_iFereaBossSummonMonMax; i++)
	{
		int nRegenMonIndex = rand() % 3 + 736;
		int nIndex = g_FereaBossZone.AddMonster(nRegenMonIndex, nBeginX, nBeginY, nEndX, nEndY, 0);

		if (nIndex < 0)
		{
			g_Log.Add("[FereaBossZone][SummonMon] AddMonster fail!! [nIndex]:%d", nIndex);
			return;
		}
	}
}

bool FereaBoss::FereaBossSkillRun(LPOBJ lpObj)
{
	if (SkillMineRun(lpObj) == true)
	{
		return true;
	}
	
	if (IsRoarofLord() == true)
	{
		return true;
	}

	return false;
}

int FereaBoss::GetAttackSkillCount(LPOBJ lpObj)
{
	int nLifePercentageValue = CheckLifeStatus(lpObj);
	int nAttackPhase = 0;
	int nSkillCnt = 2;
	int nMineCnt = 0;

	if (nLifePercentageValue > 60 && nLifePercentageValue <= 100)
	{
		nAttackPhase = 1;
		nMineCnt = 1;
	}

	else if (nLifePercentageValue > 30 && nLifePercentageValue <= 60)
	{
		nAttackPhase = 2;
		nMineCnt = 2;
	}

	else if (nLifePercentageValue > 20 && nLifePercentageValue <= 30)
	{
		nAttackPhase = 3;
		nMineCnt = 3;

		if (m_bSkillUsed == true)
		{
			nSkillCnt = 3;
		}
	}

	else if (nLifePercentageValue > 10 && nLifePercentageValue <= 20)
	{
		nAttackPhase = 4;
		nMineCnt = 4;

		if (m_bSkillUsed == true)
		{
			nSkillCnt = 3;
		}
	}

	else if (nLifePercentageValue <= 10)
	{
		nAttackPhase = 5;
		nMineCnt = 5;

		if (m_bSkillUsed == true)
		{
			nSkillCnt = 3;
		}
	}

	if (nAttackPhase != m_iCurrentPhase)
	{
		m_iCurrentPhase = nAttackPhase;
		m_bSkillUsed = true;
	}

	m_iMineCnt = nMineCnt;
	return nSkillCnt;
}

void FereaBoss::Attack(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->TargetNumber) == FALSE)
	{
		return;
	}

	if (lpObj->TargetNumber < 0)
	{
		return;
	}

	if (g_FereaBossZone.IsFereaBossZone(gObj[lpObj->TargetNumber].X, gObj[lpObj->TargetNumber].Y) == false)
	{
		g_Log.Add("[FereaBoss][Attack] Outside FereaBossZone %s/%d", gObj[lpObj->TargetNumber].Name, gObj[lpObj->TargetNumber].m_Index);
		return;
	}

	if (gObjCalDistance(lpObj, &gObj[lpObj->TargetNumber]) <= 3 && rand() % 100 < 40)
	{
		CMagicInf Magic;
		Magic.Set(AT_SKILL_DEFENSEDOWN, 1);

		GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_DEFENSEDOWN, lpObj->TargetNumber, TRUE);
		gObjAttack(lpObj, &gObj[lpObj->TargetNumber], &Magic, TRUE, TRUE, 0, 0, 0, 0);
		GSProtocol.GCUseMonsterSkillSend(lpObj, &gObj[lpObj->TargetNumber], 112);
	}

	else
	{
		TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, -1, 0);
	}
}

int FereaBoss::CheckLifeStatus(LPOBJ lpObj)
{
	return (int)(lpObj->Life / lpObj->MaxLife * 100);
}

// S22 IGC.GameServer_R_dump.exe sub_1403F97E0: every second the mines explode, new ones are buried and their positions sent.
// Original defect not reproduced: InitBuriedLandMines (sub_1403F9900) stores the tick 5000 ms ahead, but the dump compares
// (now - tick) unsigned (jb 1403F981A), so the difference wraps and the first run happens at once; the signed difference
// keeps the delay the init intends.
bool FereaBoss::SkillMineRun(LPOBJ lpObj)
{
	if (m_bBuriedLandMine == false)
	{
		return false;
	}

	if ((int)(GetTickCount() - m_dwMineChkTick) >= 1000)
	{
		ChkTimeExplosion();
		BuriedLandMines(lpObj);
		NotifyMinePos();
		m_dwMineChkTick = GetTickCount();
	}

	return true;
}

void FereaBoss::ClearMinePosInfo()
{
	for (int i = 0; i < MAX_FEREA_MINE; i++)
	{
		m_stMinePos[i].Clear();
	}

	m_bBuriedLandMine = false;
	m_iPosCnt = 0;
	m_iMineCnt = 0;
	m_dwMineChkTick = 0;
	m_iExplosionCnt = 0;
}

void FereaBoss::InitBuriedLandMines()
{
	for (int i = 0; i < MAX_FEREA_MINE; i++)
	{
		m_stMinePos[i].Clear();
	}

	m_dwMineChkTick = GetTickCount() + 5000;
	m_bBuriedLandMine = true;
}

bool FereaBoss::BuriedLandMines(LPOBJ lpObj)
{
	if (m_iPosCnt == m_iMineCnt)
	{
		return false;
	}

	if (m_bBuriedLandMine == false)
	{
		return false;
	}

	int tObjNum;
	int count = 0;
	int nTarIndex[MAX_VIEWPORT] = { 0 };
	int nTarUserCnt = 0;

	while (true)
	{
		if (lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if (ObjectMaxRange(tObjNum) != FALSE)
			{
				if (lpObj->VpPlayer2[count].type == OBJ_USER)
				{
					if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= 9)
					{
						nTarIndex[nTarUserCnt] = tObjNum;
						nTarUserCnt++;
					}
				}
			}
		}

		count++;

		if (count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}

	short nPosX = 0;
	short nPosY = 0;

	int nTarUserIndex = 0;
	bool bSelTar = false;

	if (nTarUserCnt > (MAX_VIEWPORT - 1))
	{
		nTarUserCnt = MAX_VIEWPORT - 1;
	}

	if (nTarUserCnt > 0)
	{
		for (int i = 0; i < nTarUserCnt; i++)
		{
			nTarUserIndex = nTarIndex[rand() % nTarUserCnt];

			if (gObjIsConnected(nTarUserIndex) == TRUE)
			{
				bSelTar = true;
				break;
			}
		}

		if (bSelTar == true)
		{
			nPosX = gObj[nTarUserIndex].X;
			nPosY = gObj[nTarUserIndex].Y;
		}

		if (bSelTar == false || g_FereaBossZone.IsFereaBossZone(nPosX, nPosY) == false || gObjIsConnected(nTarUserIndex) == FALSE)
		{
			if (g_FereaBossZone.GetBoxPosition(MAP_INDEX_FEREA, lpObj->X - 4, lpObj->Y - 4, lpObj->X + 4, lpObj->Y + 4, nPosX, nPosY) == FALSE)
			{
				nPosX = lpObj->X;
				nPosY = lpObj->Y;
				g_Log.Add("[FereaBoss][BuriedLandMines] GetBoxPosition #1 FAIL!!! %s %d", __FILE__, __LINE__);
			}

			g_Log.Add("[FereaBoss][Error][BuriedLandMines] Error!!! %s/%d Pos: %d/%d bSelTar:%d", gObj[nTarUserIndex].Name, nTarUserIndex, nPosX, nPosY, bSelTar);
		}
	}

	else
	{
		if (g_FereaBossZone.GetBoxPosition(MAP_INDEX_FEREA, lpObj->X - 4, lpObj->Y - 4, lpObj->X + 4, lpObj->Y + 4, nPosX, nPosY) == FALSE)
		{
			nPosX = lpObj->X;
			nPosY = lpObj->Y;
			g_Log.Add("[FereaBoss][BuriedLandMines] GetBoxPosition #2 FAIL!!! %s %d", __FILE__, __LINE__);
		}
	}

	m_stMinePos[m_iPosCnt].m_iIndex = lpObj->m_Index;
	m_stMinePos[m_iPosCnt].m_iPosX = nPosX;
	m_stMinePos[m_iPosCnt].m_iPosY = nPosY;
	m_stMinePos[m_iPosCnt].m_iStatus = MINE_STATUS_BURIED;
	m_stMinePos[m_iPosCnt].m_dwTickCnt = GetTickCount();
	m_iPosCnt++;

	if (m_iPosCnt > MAX_FEREA_MINE)
	{
		g_Log.Add("[FereaBoss][Error] m_iMineCnt:%d m_iPosCnt:%d", m_iMineCnt, m_iPosCnt);
		g_Log.AddC(TColor::Red, "[FereaBoss][Error][LandMines] Error!!! over mine count m_iMineCnt:%d m_iPosCnt:%d", m_iMineCnt, m_iPosCnt);
		m_iPosCnt = MAX_FEREA_MINE;
	}

	return TRUE;
}

void FereaBoss::SendMinePos(int aIndex, int x, int y, int iStatus)
{
	_tagPMSG_SEND_MINE_POS pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF9;
	pMsg.h.subcode = 0x10;
	pMsg.m_iPosX = x;
	pMsg.m_iPosY = y;
	pMsg.m_iStatus = iStatus;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void FereaBoss::ChkTimeExplosion()
{
	if (m_bBuriedLandMine == false)
	{
		return;
	}

	for (int i = 0; i < MAX_FEREA_MINE; i++)
	{
		if (m_stMinePos[i].m_iStatus == MINE_STATUS_BURIED && m_stMinePos[i].m_iSendPosCnt == 3)
		{
			MineExplosion(i);
		}
	}
}

void FereaBoss::MineExplosion(int nMineNum)
{
	if (m_bBuriedLandMine == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTargetObj->MapNumber == MAP_INDEX_FEREA)
		{
			if (gObjCheckViewport(n, m_stMinePos[nMineNum].m_iPosX, m_stMinePos[nMineNum].m_iPosY) == TRUE)
			{
				SendMinePos(n, m_stMinePos[nMineNum].m_iPosX, m_stMinePos[nMineNum].m_iPosY, MINE_STATUS_EXPLOSION);

			}

			if (gObjCheckTileArea(lpTargetObj->m_Index, m_stMinePos[nMineNum].m_iPosX, m_stMinePos[nMineNum].m_iPosY, 2) == TRUE)
			{
				gObjAttack(&gObj[m_stMinePos[nMineNum].m_iIndex], lpTargetObj, NULL, 0, 0, (int)(g_iFereaBossLandMineVal * lpTargetObj->Life / 100.0), 0, 0, 0);
			}
		}
	}

	m_iExplosionCnt++;
	m_stMinePos[nMineNum].Clear();

	if (m_iExplosionCnt >= m_iMineCnt)
	{
		ClearMinePosInfo();
	}
}

void FereaBoss::NotifyMinePos()
{
	if (m_bBuriedLandMine == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpTargetObj = &gObj[n];

		if (gObjIsConnected(n) == TRUE && lpTargetObj->MapNumber == MAP_INDEX_FEREA)
		{
			for (int i = 0; i < MAX_FEREA_MINE; i++)
			{
				if (m_stMinePos[i].m_iStatus == MINE_STATUS_BURIED)
				{
					if (gObjCheckViewport(n, m_stMinePos[i].m_iPosX, m_stMinePos[i].m_iPosY) == TRUE)
					{
						SendMinePos(n, m_stMinePos[i].m_iPosX, m_stMinePos[i].m_iPosY, MINE_STATUS_BURIED);
					}
				}
			}
		}
	}

	for (int i = 0; i < MAX_FEREA_MINE; i++)
	{
		if (m_stMinePos[i].m_iStatus == MINE_STATUS_BURIED)
		{
			m_stMinePos[i].m_iSendPosCnt++;
		}
	}
}

void FereaBoss::Whirlwind(LPOBJ lpObj, int iTargetIndex)
{
	int tObjNum = 0;
	int count = 0;
	int nIndex = iTargetIndex;

	lpObj->MTX = gObj[iTargetIndex].X;
	lpObj->MTY = gObj[nIndex].Y;

	BYTE x = gObj[nIndex].X;
	BYTE y = gObj[nIndex].Y;

	lpObj->m_ActState.Move = 0;

	PMSG_POSISTION_SET pMove;

	pMove.h.c = 0xC1;
	pMove.h.headcode = S2C_POSITION_SET;
	pMove.h.size = sizeof(pMove);
	pMove.X = x;
	pMove.Y = y;

	lpObj->m_Rest = 0;

	MapC[lpObj->MapNumber].ClearStandAttr(lpObj->m_OldX, lpObj->m_OldY);
	MapC[lpObj->MapNumber].SetStandAttr(x, y);

	lpObj->Dir = gObj[nIndex].Dir;
	GSProtocol.RecvPositionSetProc(&pMove, lpObj->m_Index);

	while (true)
	{
		if (lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if (ObjectMaxRange(tObjNum))
			{
				if (lpObj->VpPlayer2[count].type == OBJ_USER)
				{
					if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= g_iFereaBossWhirlwindDis)
					{
						int nDamage = g_iFereaBossWhirlwindDamageVal * gObj[tObjNum].Life / 100;
						gObjAttack(lpObj, &gObj[tObjNum], NULL, 0, 0, nDamage, 0, 0, 0);
					}
				}
			}
		}

		count++;

		if (count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}
}

bool FereaBoss::IsRoarofLord()
{
	return m_bRoarofLord;
}

void FereaBoss::SetRoarofLord(bool bRoarofLord)
{
	m_bRoarofLord = bRoarofLord;
}

void FereaBoss::RoarofLord(LPOBJ lpObj)
{
	int tObjNum;
	int count = 0;

	m_iRecoverLifeInc = 0;

	while (true)
	{
		if (lpObj->VpPlayer2[count].state != 0)
		{
			tObjNum = lpObj->VpPlayer2[count].number;

			if (ObjectMaxRange(tObjNum))
			{
				if (lpObj->VpPlayer2[count].type == OBJ_USER)
				{
					if (gObjCalDistance(lpObj, &gObj[tObjNum]) <= g_iFereaBossRoarofLordDis)
					{
						gObj[tObjNum].Mana = 0;
						gObj[tObjNum].BP = 0;
						GSProtocol.GCManaSend(gObj[tObjNum].m_Index, (int)gObj[tObjNum].Mana, 0xFF, 0, gObj[tObjNum].BP);
						m_iRecoverLifeInc++;
					}
				}
			}
		}

		count++;

		if (count > MAX_VIEWPORT - 1)
		{
			break;
		}
	}

	if (m_iRecoverLifeInc == 0)
	{
		m_iRecoverLifeInc = 1;
	}

	gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE, 0, 0, 0, 0, -10);
	gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE, 0, 0, 0, 0, -10);

	SummonDarkKnight(lpObj->m_Index);
	Teleport(lpObj->m_Index, 27, 122);

	lpObj->Dir = 3;
	lpObj->m_ActState.Emotion = 0;
	lpObj->m_ActState.Move = 0;

	m_iBossIndex = lpObj->m_Index;
	m_bRoarofLord = true;
}

BOOL FereaBoss::Teleport(int iIndex, BYTE btMapX, BYTE btMapY)
{
	LPOBJ lpObj = &gObj[iIndex];

	GSProtocol.GCMagicAttackNumberSend(lpObj, AT_SKILL_TELEPORT, iIndex, TRUE);
	g_Log.Add("[FereaBoss] [%s] Warp [%d,%d] -> [%d,%d]", lpObj->Name, lpObj->X, lpObj->Y, btMapX, btMapY);

	gObjTeleportMagicUse(iIndex, btMapX, btMapY);
	lpObj->TargetNumber = -1;
	lpObj->m_ActState.Attack = 0;
	lpObj->m_ActState.Move = 0;
	return FALSE;
}

void FereaBoss::RefillLife(LPOBJ lpObj)
{
	if (m_bRoarofLord == false)
	{
		return;
	}

	int	nAddLife = m_iRecoverLifeInc * g_iFereaBossRefillLifeValue;

	if (lpObj->Life >= lpObj->MaxLife)
	{
		return;
	}

	if (lpObj->MaxLife < lpObj->Life + nAddLife)
	{
		lpObj->Life = lpObj->MaxLife;
	}

	else
	{
		lpObj->Life += nAddLife;
	}

	if (lpObj->Type == OBJ_MONSTER)
	{
		for (int n = 0; n < MAX_VIEWPORT; n++)
		{
			if (lpObj->VpPlayer2[n].state != 0)
			{
				if (lpObj->VpPlayer[n].type == OBJ_USER)
				{
					GSProtocol.GCObjectLifeInfo(lpObj->VpPlayer[n].number, lpObj->m_Index, (int)(lpObj->AddLife + lpObj->MaxLife), (int)lpObj->Life);
				}
			}
		}
	}
}

void FereaBoss::DieDarkKnight()
{
	FereaBoss::SetRoarofLord(false);
	gObjRemoveBuffEffect(&gObj[m_iBossIndex], BUFFTYPE_MONSTER_MAGIC_IMMUNE);
	gObjRemoveBuffEffect(&gObj[m_iBossIndex], BUFFTYPE_MONSTER_MELEE_IMMUNE);
}

void FereaBoss::SummonDarkKnight(int aIndex)
{
	if (aIndex < 0 || gObj[aIndex].Class != 734)
	{
		g_Log.Add("[FereaBoss][SummonDarkNight] AddMonster fail!! [INDEX]:%d", aIndex);
		return;
	}

	g_FereaBossZone.AddMonster(733, gObj[aIndex].X - 3, gObj[aIndex].Y - 3, gObj[aIndex].X + 3, gObj[aIndex].Y + 3, 0);
	g_Log.Add("[FereaBoss][SummonDarkNight]");
}
