//////////////////////////////////////////////////////////////////////
// WingVoucherMng.h
// S22 wing vouchers (dump CWingVoucherMng 1406ACD80..1406AE620, Data\Items\VoucherItemExchange.xml).
// Using a voucher item opens its window (C1 34:3C); the player picks a reward wing (97:33), draws one of the option sets
// by Rate (97:04, costs 1 durability = 1 use, answer 34:32) and exchanges the voucher for the wing with those graded
// options (97:20, answer 34:07). The picked wing and option set of every voucher (CItem+300/304/305 in the dump) are kept
// by the DataServer per item serial (IGC_WingVoucherInfo: 7F:00 load, 7F:01 save, 7F:02 delete).
#ifndef WINGVOUCHERMNG_H
#define WINGVOUCHERMNG_H

#pragma once

#include "prodef.h"

#define WINGVOUCHER_INTERFACE_TYPE	24

struct WINGVOUCHER_REWARD	// RewardItemList::Reward
{
	int iID;
	int iItemCode;
	BYTE btLevel;
	BYTE btLuck;
	BYTE btOption;
	int iDuration;
};

struct WINGVOUCHER_OPTION_SET	// RewardItemOptions::OptionSet
{
	int iID;
	int iOptionID[4];
	int iOptionVal[4];
	int iShuffleEffect;
	int iRate;
};

struct WINGVOUCHER_INFO	// VoucherSettings::Voucher
{
	int iID;
	int iItemCode;
	int iMaxUseCount;
	std::map<int, WINGVOUCHER_REWARD> mapReward;
	std::map<int, WINGVOUCHER_OPTION_SET> mapOptionSet;
};

#pragma pack (1)
struct PMSG_REQ_WINGVOUCHER_SELECT	// C1 97:33
{
	PBMSG_HEAD2 h;
	BYTE btVoucherID;	// 4
	BYTE btRewardID;	// 5
};
#pragma pack ()

class CItem;
struct OBJECTSTRUCT;

class CWingVoucherMng
{
public:
	CWingVoucherMng();
	virtual ~CWingVoucherMng();

	void Load(LPSTR szFile);	// dump 1406ACEB0
	bool IsVoucherItem(int iItemCode);	// dump 1406ADCF0

	void GCSendWindowOpen(int aIndex, int iPos);	// dump 1406ADD80, from CGUseItemRecv
	void CGReqWindowClose(int aIndex);	// 97:09, dump 1406ADFF0
	void CGReqSelectReward(PMSG_REQ_WINGVOUCHER_SELECT * lpMsg, int aIndex);	// 97:33, dump 1406AE0A0
	void CGReqShuffleOptions(int aIndex);	// 97:04, dump 1406AE220
	void CGReqExchange(int aIndex);	// 97:20, dump 1406AE620

	void GDReqLoad(OBJECTSTRUCT * lpObj);	// 7F:00, dump 1406AD7B0 (end of DbItemSetInByte)
	void DGAnsLoad(LPBYTE aRecv);	// 7F:00, dump 1406AD990
	void GDReqSave(OBJECTSTRUCT * lpObj);	// 7F:01, dump 1406ADAC0
	void GDReqDelete(OBJECTSTRUCT * lpObj, UINT64 Serial);	// 7F:02, dump 1406ADC70

private:
	WINGVOUCHER_INFO * GetVoucherByItem(int iItemCode);
	WINGVOUCHER_INFO * GetVoucherByID(int iID);
	bool CheckWindow(OBJECTSTRUCT * lpObj, CItem *& lpItem, WINGVOUCHER_INFO *& lpVoucher);

	bool m_bEnable;
	std::map<int, WINGVOUCHER_INFO> m_mapVoucher;
};

extern CWingVoucherMng g_WingVoucherMng;

#endif
