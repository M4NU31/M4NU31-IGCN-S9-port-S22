//////////////////////////////////////////////////////////////////////
// CoinStealSystem.h
// S22 Plugins\CoinStealSystem.xml (dump CCoinStealSystem 1410A1E70, 0xFB0 bytes, vtable 1409BA790; init 14009DF80,
// loader 14009DFB0, CoinSteal 14009E220 called by gObjPlayerKiller 14066968B): on a player kill in a configured map, the
// killer takes a percentage of the victim's WCoin, Goblin Points, Ruud and Zen; ServerTax percent of the stolen amount is
// lost. The suite 22.1.1.0 does not ship the file (missing file = disabled). Format read by the dump:
//   <CoinStealSystem Enable="1" ServerTax="10">
//     <Maps>
//       <Map Number="0" WCoinPercentage="0" GPPercentage="0" RuudPercentage="5" ZenPercentage="10" />
//     </Maps>
//   </CoinStealSystem>
#ifndef COINSTEALSYSTEM_H
#define COINSTEALSYSTEM_H

#pragma once

#define MAX_COINSTEAL_MAP	200	// dump: Number < 200 (MAX_NUMBER_MAP)

struct COINSTEAL_MAP	// dump 20 bytes at +0x10
{
	WORD wMapNumber;	// +0, 0xFFFF = not configured
	int iWCoinPercentage;	// +4
	int iGPPercentage;	// +8
	int iRuudPercentage;	// +12
	int iZenPercentage;	// +16
};

class CCoinStealSystem
{
public:
	CCoinStealSystem();
	virtual ~CCoinStealSystem();

	void Init();	// dump 14009DF80
	void Load(LPSTR szFile);	// dump 14009DFB0
	void CoinSteal(LPOBJ lpObj, LPOBJ lpTargetObj);	// dump 14009E220: lpObj killer, lpTargetObj victim

private:
	int CalcSteal(int iValue, int iPercentage, int & iGain);

	bool m_bEnable;	// +8
	int m_iServerTax;	// +0xC
	COINSTEAL_MAP m_Map[MAX_COINSTEAL_MAP];	// +0x10
};

extern CCoinStealSystem g_CoinStealSystem;

#endif
