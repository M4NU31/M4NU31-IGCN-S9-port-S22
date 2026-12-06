//////////////////////////////////////////////////////////////////////
// ItemDecomposition.h
// S22 item decomposition (dump CItemDecomposition 14033CAA0..14033D850, client 0x81 handler 14061CCC0):
// Data\Items\ItemDecomposition.xml. An excellent, set, errtel, pentagram, guardian mount, artifact or expired period
// item of the inventory is destroyed for zen (manual or auto) and gives Count items of one of 3 rewards picked by
// Normal/Rare/Epic rate. Client C1 0x81 (+3 position, +4 1 manual / 2 auto), server C1 0x87 (+3 result, +4 item, +8 count).
#ifndef ITEMDECOMPOSITION_H
#define ITEMDECOMPOSITION_H

#pragma once

#define MAX_DECOMPOSITION_TYPE	7

enum DECOMPOSITION_TYPE
{
	DECOMPOSITION_TYPE_EXCELLENT = 1,
	DECOMPOSITION_TYPE_SET = 2,
	DECOMPOSITION_TYPE_ERRTEL = 3,
	DECOMPOSITION_TYPE_PENTAGRAM = 4,
	DECOMPOSITION_TYPE_GUARDIAN_MOUNT = 5,
	DECOMPOSITION_TYPE_ARTIFACT = 6,
	DECOMPOSITION_TYPE_EXPIRED = 7,
};

struct DECOMPOSITION_RATE
{
	bool bEnable;
	int iRate[3];	// Normal, Rare, Epic
	int iReqMoneyManual;
	int iReqMoneyAuto;
};

struct DECOMPOSITION_REWARD
{
	bool bEnable;
	int iItem[3];
	int iCount[3];
};

class CItem;
struct OBJECTSTRUCT;

class CItemDecomposition
{
public:
	CItemDecomposition();
	virtual ~CItemDecomposition();

	bool Load(LPSTR szFile);	// dump 14033CAA0
	void CGReqDecomposition(LPBYTE aRecv, int aIndex);	// 0x81, dump 14061CCC0

private:
	int GetDecompositionType(CItem * lpItem);	// dump 14033D030
	bool Decompose(int aIndex, BYTE btPos, BYTE btMode, int & iItemType, int & iItemCount);	// dump 14033D1B0

	DECOMPOSITION_RATE m_Rate[MAX_DECOMPOSITION_TYPE + 1];
	DECOMPOSITION_REWARD m_Reward[MAX_DECOMPOSITION_TYPE + 1];
};

extern CItemDecomposition g_ItemDecomposition;

#endif
