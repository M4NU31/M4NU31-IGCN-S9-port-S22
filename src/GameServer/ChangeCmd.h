//////////////////////////////////////////////////////////////////////
// ChangeCmd.h
// dump CChangeCmd (off_1412CFA30): JoinMu_ChangeCommand.xml (ChangeItemCMD, CChangeCmd::DoChange) and ZiZi_ChangeCommand.xml
// (ZiziChangeCMD, CChangeCmd::DoChangeZiZi): inventory items exchanged for zen or a coin. Both loaders set the same Enable flag
#ifndef CHANGECMD_H
#define CHANGECMD_H

#include <map>
#include <vector>

struct CHANGE_ITEM_DATA	// JoinMu_ChangeCommand.xml Change (std::map node value in the dump)
{
	WORD ItemID;
	BYTE CoinType;	// 0 Zen, 1 WCoin, 2 Goblin Point
	DWORD CoinValue;
};

struct ZIZI_CHANGE_DATA	// ZiZi_ChangeCommand.xml Change, 16 bytes (dump 14032DF60)
{
	WORD wItemID;	// +0
	BYTE btCoinType;	// +2: 0 Zen, 1.. the coin CoinType - 1 of the CoinMng (Strings.xml TransferCMD names)
	int iCoinValue;	// +4
	BYTE btMinLevel;	// +8
	BYTE btMaxLevel;	// +9
	BYTE btItemExc;	// +10: m_NewOption of the item, 0xFF = any excellent
	bool bSetItem;	// +11
	BYTE btSocketCount;	// +12
};

class CChangeCmd
{
public:
	CChangeCmd();
	virtual ~CChangeCmd();

	void LoadFile(char *szFile);	// dump CChangeCmd::LoadFile 14032DBE0
	void LoadZiZiFile(char *szFile);	// dump 14032DF60
	int DoChange(int aIndex);	// dump CChangeCmd::DoChange 14032E3A0
	int DoChangeZiZi(int aIndex);	// dump CChangeCmd::DoChangeZiZi 14032E520

private:
	bool m_bSystemEnable;	// +8
	float m_fVipLevelMultiply;	// +12
	std::map<int, CHANGE_ITEM_DATA> m_mapChangeData;	// +16
	std::vector<ZIZI_CHANGE_DATA> m_vtZiZiData;	// +32
};

extern CChangeCmd g_ChangeCmd;

#endif
