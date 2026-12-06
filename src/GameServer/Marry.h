//////////////////////////////////////////////////////////////////////
// Marry.h
#ifndef _CMARRY_H_
#define _CMARRY_H_

#include "user.h"

struct MARRY_ITEM
{
	int m_iSide;
	WORD m_wItemID;
	int m_iItemCount;
};

class CMarry
{
public:
	CMarry();
	virtual ~CMarry();

	void LoadFile(char *filename);

	void Propose(int aIndex, int uIndex);
	bool Accept(int aIndex);
	void Divorce(int aIndex);

private:
	bool CheckPosition(int aIndex, int uIndex);
	bool CheckRequiredItem(int aIndex, int iSide);
	void GiveGiftItem(int aIndex, int iSide);
	void DeleteRequiredItem(int aIndex, int iSide);

	bool m_bFileLoad;
	bool m_bMarryEnable;
	int m_iMarryMinUserLevel;
	int m_iMarryNeedMoney;

	WORD m_wMarryMapNumber;
	BYTE m_btMarryStartX;
	BYTE m_btMarryStartY;
	BYTE m_btMarryEndX;
	BYTE m_btMarryEndY;

	bool m_bHomoSexualAllow;
	bool m_bNeedSpecialItemForMarry;

	bool m_bGiftEnable;

	bool m_bDivorceAllow;	// <MarrySystem AllowDivorce> (dump CMarry +29)

	std::vector<MARRY_ITEM> m_vtMarryItem;
	std::vector<MARRY_ITEM> m_vtGiftItem;

	CRITICAL_SECTION m_criti;
};

// S22 dump CMarry::Propose 14050D1EE: female class mask 0x13A4 (Elf, SU, GL, RW, SLA, LM), male mask 0x2C5B (DW, DK, MG, DL, RF, GC,
// LW, IK); Alchemist and Crusader are in neither
inline bool isFemale(int aIndex)
{
	int iClass = gObj[aIndex].Class;
	return (iClass >= 0 && iClass <= CLASS_LEMURIAMAGE && ((0x13A4 >> iClass) & 1) != 0) ? true : false;
}

inline bool isMale(int aIndex)
{
	int iClass = gObj[aIndex].Class;
	return (iClass >= 0 && iClass <= CLASS_ILLUSIONKNIGHT && ((0x2C5B >> iClass) & 1) != 0) ? true : false;
}
extern CMarry Marry;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

