// CrywolfUtil.cpp: implementation of the CCrywolfUtil class.
//	GS-N	1.00.18	JPN	0x0056F8E0	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "MuunSystem.h"
#include "CrywolfUtil.h"
#include "DSProtocol.h"
#include "MapServerManager.h"
#include "TNotice.h"
#include "classdef.h"
#include "TLog.h"
#include "Gamemain.h"
#include "MasterLevelSkillTreeSystem.h"
#include "configread.h"
#include "ResetCommand.h"
#include "MuQuest.h"
#include "AnniversaryEvent.h"
#include "LevelUpCompensation.h"

CCrywolfUtil UTIL;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCrywolfUtil::CCrywolfUtil()
{
	return;
}

CCrywolfUtil::~CCrywolfUtil()
{
	return;
}

void CCrywolfUtil::SendMapServerGroupMsgLang(int iTextID, ...)
{
	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, 0, iTextID, pArguments);
	va_end(pArguments);

	GS_GDReqMapSvrMsgMultiCastNotice(g_MapServerManager.GetMapSvrGroup(), &Notice);
}

void CCrywolfUtil::SendMapServerGroupMsg(LPSTR lpszMsg, ...)
{
	if ( !lpszMsg )
		return;

	char szBuffer[512] = "";
	va_list	pArguments;

	va_start(pArguments, lpszMsg);
	vsprintf(szBuffer, lpszMsg, pArguments);
	va_end(pArguments);

	GS_GDReqMapSvrMsgMultiCast(g_MapServerManager.GetMapSvrGroup(), szBuffer);
}


void CCrywolfUtil::SendAllUserAnyMsg(int iType, LPSTR lpszMsg, ...)
{
	if ( !lpszMsg )
		return;

	char szBuffer[512] = "";
	va_list	pArguments;

	va_start(pArguments, lpszMsg);
	vsprintf(szBuffer, lpszMsg, pArguments);
	va_end(pArguments);

	PMSG_NOTICE pNotice;

	switch ( iType )
	{
		case 1:
			TNotice::MakeNoticeMsg(&pNotice, 0, szBuffer);
			TNotice::SetNoticeProperty(&pNotice, 10, _ARGB(255, 255, 200, 80), 1, 0, 20);
			TNotice::SendNoticeToAllUser(&pNotice);
			break;

		case 2:
			TNotice::MakeNoticeMsg(&pNotice, 0, szBuffer);
			TNotice::SendNoticeToAllUser(&pNotice);
			break;
	}
}


void CCrywolfUtil::SendCrywolfUserAnyData(LPBYTE lpMsg, int iSize)
{
	for ( int i=g_ConfigRead.server.GetObjectStartUserIndex();i<g_ConfigRead.server.GetObjectMax();i++)
	{
		if ( gObj[i].Connected == PLAYER_PLAYING )
		{
			if ( gObj[i].Type == OBJ_USER )
			{
				if ( gObj[i].MapNumber == MAP_INDEX_CRYWOLF_FIRSTZONE )
				{
					IOCP.DataSend(i, lpMsg, iSize);
				}
			}
		}
	}
}


void CCrywolfUtil::SendCrywolfUserAnyMsgLang(int iType, int iTextID, ...)
{
	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, 0, iTextID, pArguments);
	va_end(pArguments);

	for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		if (gObj[i].Connected != PLAYER_PLAYING || gObj[i].Type != OBJ_USER || gObj[i].MapNumber != MAP_INDEX_CRYWOLF_FIRSTZONE)
		{
			continue;
		}

		PMSG_NOTICE pNotice;
		TNotice::MakeNoticeLangMsg(&pNotice, &Notice, i);

		if (iType == 1)
		{
			TNotice::SetNoticeProperty(&pNotice, 10, _ARGB(255, 255, 200, 80), 1, 0, 20);
		}

		IOCP.DataSend(i, (LPBYTE)&pNotice, pNotice.h.size);
	}
}

#pragma warning ( disable : 4101 )
void CCrywolfUtil::SendCrywolfChattingMsg(int iObjIndex, LPSTR lpszMsg, ...)
{
	return;

	LPOBJ lpObj;
	char szBuffer[512];
	va_list pArguments;
	char szChat[60];

	for (int i;i<MaxViewportMonster;i++)
	{
		if ( lpObj->VpPlayer2[i].state != FALSE )
		{
			int iTargetNumber = lpObj->VpPlayer2[i].number;

			if ( ObjectMaxRange(iTargetNumber) != FALSE )
			{
				GSProtocol.ChatTargetSend(lpObj, szChat, iTargetNumber);
			}
		}
	}
}
#pragma warning ( default : 4101 )


int CCrywolfUtil::CrywolfMVPLevelUp(int iUserIndex, int iAddExp)
{
	if ( !ObjectMaxRange(iUserIndex ) )
		return 0;

	if(gObj[iUserIndex].Type != OBJ_USER)
	{
		return 0;
	}

	int iLEFT_EXP = 0;

	g_Log.Add("[ Crywolf ][MVP Exp.] : [%s][%s](%d) %u %d",
		gObj[iUserIndex].AccountID, gObj[iUserIndex].Name,
		gObj[iUserIndex].Level, gObj[iUserIndex].m_PlayerData->Experience,
		iAddExp);

	if ( g_MasterLevelSkillTreeSystem.IsMasterLevelUser(&gObj[iUserIndex]) == true )
	{
		return g_MasterLevelSkillTreeSystem.MasterLevelUp(&gObj[iUserIndex], iAddExp, 0, "Crywolf");
	}

	g_Log.Add("[Crywolf] Experience : [%s][%s](%d) Experience: %d + %d",
		gObj[iUserIndex].AccountID, gObj[iUserIndex].Name,
		gObj[iUserIndex].Level, gObj[iUserIndex].m_PlayerData->Experience, iAddExp);

	gObjSetExpPetItem(iUserIndex, iAddExp);

	if ( gObj[iUserIndex].Level >= g_ConfigRead.data.common.UserMaxLevel)
	{
		if (g_ConfigRead.data.common.MaxLevelReachedText == true)	// Common.ini MaxLevelReachedText (dump CCrywolfUtil::CrywolfMVPLevelUp 140394947)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[iUserIndex].m_iLangID,45), gObj[iUserIndex].m_Index, 1);
		}

		return 0;
	}

	if ( (gObj[iUserIndex].m_PlayerData->Experience + iAddExp) < gObj[iUserIndex].m_PlayerData->NextExp )
	{
		gObj[iUserIndex].m_PlayerData->Experience += iAddExp;
	}
	else
	{
		iLEFT_EXP = gObj[iUserIndex].m_PlayerData->Experience + iAddExp - gObj[iUserIndex].m_PlayerData->NextExp;
		gObj[iUserIndex].m_PlayerData->Experience = gObj[iUserIndex].m_PlayerData->NextExp;
		gObj[iUserIndex].Level++;

		// dump 1403949AF..140394A0B: the level up hooks of gObjLevelUp
		g_MuQuest.StartLevelQuests(&gObj[iUserIndex]);
		g_AnniversaryEvent.AddProgress(iUserIndex, -1, ANNIVERSARY_OBJ_NONE, -1);
		g_AnniversaryEvent.AddProgress(iUserIndex, -1, ANNIVERSARY_OBJ_LEVEL, -1);
		g_LevelUpCompensation.LevelUp(iUserIndex);
		g_SeasonPassMng.MissionProgress(iUserIndex, SEASONPASS_MISSION_LEVEL_UP, 1);

		if ( g_ResetCommand.IsLevelUpPointBlocked(gObj[iUserIndex].m_PlayerData->m_iResets) == false )	// dump 140394A10: Common.ini [ResetCMD] BlockLevelUpPointAfterResetCount
		{
			gObj[iUserIndex].m_PlayerData->LevelUpPoint += g_ConfigRead.calc.LevelUpPoint[gObj[iUserIndex].Class];	// CalcCharacter.ini <class>LevelUpPoint

			if ( gObj[iUserIndex].m_PlayerData->PlusStatQuestClear != false )
			{
				gObj[iUserIndex].m_PlayerData->LevelUpPoint++;

				g_Log.Add("[ Crywolf ][MVP Exp.] [%s][%s] LevelUp PlusStatQuest Clear AddStat %d",
					gObj[iUserIndex].AccountID, gObj[iUserIndex].Name,
					gObj[iUserIndex].m_PlayerData->LevelUpPoint);
			}
		}

		g_CMuunSystem.CheckMuunItemPlayerLevelRange(&gObj[iUserIndex]);	// dump 140394AA6 (140559070)
		g_CMuunSystem.CheckMuunItemConditionLevelUp(&gObj[iUserIndex]);	// dump 140394AB5 (140554940)
		g_MuQuest.Event(iUserIndex, -1, MUQUEST_KIND_LEVEL, 0);	// dump 140394AD0 (14045C9C0)

		gObj[iUserIndex].MaxLife += DCInfo.DefClass[gObj[iUserIndex].Class].LevelLife;
		gObj[iUserIndex].MaxMana += DCInfo.DefClass[gObj[iUserIndex].Class].LevelMana;
		gObj[iUserIndex].Life = gObj[iUserIndex].MaxLife;
		gObj[iUserIndex].Mana = gObj[iUserIndex].MaxMana;
		gObjNextExpCal(&gObj[iUserIndex]);
		gObjSetBP(iUserIndex);
		GSProtocol.GCLevelUpMsgSend(gObj[iUserIndex].m_Index, 1);
		gObjCalcMaxLifePower(gObj[iUserIndex].m_Index);

		if (gObj[iUserIndex].m_PlayerData->ChangeUP >= 2)	// dump 140394B6C: C1 41:23 for a 3rd class character
		{
			g_MasterLevelSkillTreeSystem.SendMLData(&gObj[iUserIndex]);
		}

		g_Log.Add("Level Up [%s][%s][%d]", gObj[iUserIndex].AccountID,
			gObj[iUserIndex].Name, gObj[iUserIndex].Level);
	}

	return iLEFT_EXP;
}
	





//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

