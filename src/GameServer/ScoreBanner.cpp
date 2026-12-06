//////////////////////////////////////////////////////////////////////
// ScoreBanner.cpp
#include "stdafx.h"
#include "ScoreBanner.h"
#include "user.h"
#include "TLog.h"
#include "winutil.h"
#include "GameMain.h"

CScoreBanner g_ScoreBanner;

#pragma pack (1)
struct PMSG_SCORE_BOARD_USE	// C1 49:00, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btEnable;	// 4
};

struct PMSG_SCORE_BOARD_VALUE	// C1 49:01, 16 bytes
{
	PBMSG_HEAD2 h;
	BYTE btReserved[4];	// 4
	INT64 i64Score;	// 8
};
#pragma pack ()

CScoreBanner::CScoreBanner()
{
	this->m_bEnable = false;
	this->m_iEventType = 0;
	this->m_iEventSubType = 0;
}

CScoreBanner::~CScoreBanner()
{
}

void CScoreBanner::Load(LPSTR szFile)
{
	this->m_bEnable = false;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[EvoMonRenewal] LoadScript, error. (%s) (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("ScoreBanner");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	if (this->m_bEnable == false)
	{
		g_Log.Add("[ScoreBoard] Score Board Off!");
		return;
	}

	pugi::xml_node event = main.child("ScoreDisplay").child("Event");

	this->m_iEventType = event.attribute("Type").as_int(0);
	this->m_iEventSubType = event.attribute("SubType").as_int(0);
}

void CScoreBanner::GCSendUsingScoreBoard(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("[ScoreBoard][Error] GCSendUsingScoreBoard, aIndex is invalid. (%d)", aIndex);
		return;
	}

	PMSG_SCORE_BOARD_USE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x49, 0x00, sizeof(pMsg));
	pMsg.btEnable = this->m_bEnable;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// C1 49:01, only for the EvoMon banner (Type 2) of the configured sub type
void CScoreBanner::GCSendScoreUpdateValue(int aIndex, INT64 i64Score, int iEventSubType)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("[ScoreBoard][Error] GCSendScoreUpdateValue, aIndex is invalid. (%d)", aIndex);
		return;
	}

	if (this->m_bEnable == false)
	{
		return;
	}

	if (this->m_iEventType != 2 || this->m_iEventSubType != iEventSubType)
	{
		g_Log.Add("[ScoreBoard] GCSendScoreUpdateValue, Not matching event type. (%d)(%d) - (%d)(%d)", this->m_iEventType, this->m_iEventSubType, 2, iEventSubType);
		return;
	}

	PMSG_SCORE_BOARD_VALUE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x49, 0x01, sizeof(pMsg));
	pMsg.i64Score = i64Score;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
