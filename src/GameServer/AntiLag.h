//////////////////////////////////////////////////////////////////////
// AntiLag.h
// S22 Plugins\HelperCmd.xml (dump CAntiLag 1410C7310, loader 140292530, send 140292CC0): up to 50 colored help lines
// shown with Commands.ini [custom] CommandInfoCMD (/antilag), the client anti lag key list.
#ifndef ANTILAG_H
#define ANTILAG_H

#pragma once

#define MAX_ANTILAG_LINE	50

struct ANTILAG_LINE	// dump 40 bytes
{
	BYTE btRGB[3];	// +0
	std::string strText;	// +8, max 99 characters
};

class CAntiLag
{
public:
	CAntiLag();
	virtual ~CAntiLag();

	void Load(LPSTR szFile);	// dump 140292530
	void SendHelp(int aIndex);	// dump 140292CC0
	bool IsEnable() { return this->m_bEnable; }	// FA:AA byte 5 (dump 14061C8C0)

private:
	bool m_bEnable;	// +8
	ANTILAG_LINE m_Line[MAX_ANTILAG_LINE];	// +16
};

extern CAntiLag g_AntiLag;

#endif
