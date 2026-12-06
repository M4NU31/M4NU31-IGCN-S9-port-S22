//////////////////////////////////////////////////////////////////////
// AntiLag.cpp
#include "stdafx.h"
#include "AntiLag.h"
#include "NoticeSystem.h"
#include "TLog.h"

CAntiLag g_AntiLag;

CAntiLag::CAntiLag()
{
	this->m_bEnable = false;

	for (int i = 0; i < MAX_ANTILAG_LINE; i++)
	{
		memset(this->m_Line[i].btRGB, 0xFF, sizeof(this->m_Line[i].btRGB));
	}
}

CAntiLag::~CAntiLag()
{
}

void CAntiLag::Load(LPSTR szFile)
{
	this->m_bEnable = false;

	for (int i = 0; i < MAX_ANTILAG_LINE; i++)
	{
		memset(this->m_Line[i].btRGB, 0xFF, sizeof(this->m_Line[i].btRGB));
		this->m_Line[i].strText.clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[AntiLag] File load error %s (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("HelperCMD");

	this->m_bEnable = main.attribute("Enable").as_bool(true);

	int iLine = 0;

	for (pugi::xml_node line = main.child("Line"); line && iLine < MAX_ANTILAG_LINE; line = line.next_sibling("Line"), iLine++)
	{
		int iRGB[3] = { 255, 255, 255 };

		sscanf_s(line.attribute("RGB").as_string(""), "%d;%d;%d", &iRGB[0], &iRGB[1], &iRGB[2]);

		for (int i = 0; i < 3; i++)
		{
			this->m_Line[iLine].btRGB[i] = (BYTE)iRGB[i];
		}

		this->m_Line[iLine].strText = line.attribute("Text").as_string("");

		if (this->m_Line[iLine].strText.size() > 99)
		{
			this->m_Line[iLine].strText.resize(99);
		}
	}
}

void CAntiLag::SendHelp(int aIndex)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	for (int i = 0; i < MAX_ANTILAG_LINE; i++)
	{
		if (this->m_Line[i].strText.empty() == true)
		{
			continue;
		}

		char szMsg[256];

		memset(szMsg, 0, sizeof(szMsg));
		strncpy_s(szMsg, this->m_Line[i].strText.c_str(), _TRUNCATE);
		g_NoticeSystem.SendColorNotice(aIndex, szMsg, this->m_Line[i].btRGB);
	}
}
