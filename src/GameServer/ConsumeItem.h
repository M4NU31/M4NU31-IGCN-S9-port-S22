//////////////////////////////////////////////////////////////////////
// ConsumeItem.h
// S22 Plugins\ConsumeItem.xml (dump object 1412CFA70, loader 14032F9A0, use 14032F850): right click items that give
// level up points (like fruits) up to MaxRewardPoint per character, kept in Character.CJL and given back after a
// reset that resets the stats (dump 14047ADC0).
#ifndef CONSUMEITEM_H
#define CONSUMEITEM_H

#pragma once

struct OBJECTSTRUCT;

class CConsumeItem
{
public:
	CConsumeItem();
	virtual ~CConsumeItem();

	void Load(LPSTR szFile);
	bool UseItem(OBJECTSTRUCT * lpObj, int iPos);	// dump 14032F850, true: the item is spent
	void ResetStatRefund(OBJECTSTRUCT * lpObj);	// dump 14047ADC0

private:
	bool m_bEnable;	// +24
	int m_iMaxRewardPoint;	// +28
	std::string m_strUseSuccessMsg;	// +32
	std::string m_strUseFailMessage;	// +64
	std::map<WORD, int> m_mapItem;	// +0, item -> reward points
};

extern CConsumeItem g_ConsumeItem;

#endif
