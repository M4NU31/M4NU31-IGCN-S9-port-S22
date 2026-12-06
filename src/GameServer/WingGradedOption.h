//////////////////////////////////////////////////////////////////////
// WingGradedOption.h
// S22 graded options of the 4th and 5th wings (dump CWingGradedOption 1404BC270..1404BD830, Data\Items\ItemGradeOption.xml).
// 4th wings (ItemKindB 76): up to 4 options in CItem::m_SocketOption[0..3], (option << 4) | grade, 0xFF = empty.
// 5th wings (ItemKindB 106): up to 2 options of grade 0 in CItem::m_ExtOption[0..1] (socket 0 is the wing core slot).
// The values are added by CalcCharacter: options 7..10 are stats, 0..6 combat options.
#ifndef WINGGRADEDOPTION_H
#define WINGGRADEDOPTION_H

#pragma once

#define MAX_WING_GRADED_OPTION		22
#define MAX_WING_GRADED_GRADE		10
#define WING_GRADED_KINDB_4TH		76
#define WING_GRADED_KINDB_5TH		106

enum WING_GRADED_OPTION_TYPE
{
	WING_GRADED_OPT_RECOVER_MANA = 0,	// Mana full recovery probability
	WING_GRADED_OPT_RECOVER_LIFE = 1,	// Life full recovery probability
	WING_GRADED_OPT_RETURN_DAMAGE = 2,	// Return enemy damage probability
	WING_GRADED_OPT_IGNORE_DEFENSE = 3,	// Ignore enemy defense probability
	WING_GRADED_OPT_ATTACK_SPEED = 4,
	WING_GRADED_OPT_EXCELLENT_DAMAGE = 5,
	WING_GRADED_OPT_DOUBLE_DAMAGE = 6,
	WING_GRADED_OPT_STRENGTH = 7,
	WING_GRADED_OPT_VITALITY = 8,
	WING_GRADED_OPT_ENERGY = 9,
	WING_GRADED_OPT_DEXTERITY = 10,
};

struct WING_GRADED_OPTION
{
	BYTE btIndex;	// 0xFF = unused
	int iKindB;
	int iTextID;
	int iGradeValue[MAX_WING_GRADED_GRADE];
	int iGradeRate[MAX_WING_GRADED_GRADE];	// out of 1000000
	int iRate;	// out of 10000
};

struct WING_GRADED_OPTION_COUNT
{
	int iRate[4];	// 1..4 options, out of 10000
};

struct OBJECTSTRUCT;

class CWingGradedOption
{
public:
	CWingGradedOption();
	virtual ~CWingGradedOption();

	void Load(LPSTR szFile);	// dump 1404BC3E0

	bool IsGradedWing(int iItemCode);
	int GetMaxOptionCount(int iKindB);
	int GetMixOptionCount(int iKindB);	// dump 1404BD250
	int GetOptionCount(LPBYTE lpSocketOption, LPBYTE lpExtOption, int iKindB);	// dump 1404BD1D0
	bool HasOption(LPBYTE lpSocketOption, LPBYTE lpExtOption, int iKindB, BYTE btOption);	// dump 1404BD320
	void AddRandomOption(LPBYTE lpSocketOption, LPBYTE lpExtOption, int iKindB);	// dump 1404BCAC0
	bool MakeRandomOptions(int iItemCode, LPBYTE lpSocketOption, LPBYTE lpExtOption, int iCount);	// dump 1404BD830, 0 = 1..max
	void MakeMixOptions(int iItemCode, LPBYTE lpSocketOption, LPBYTE lpExtOption);	// FeatherFourthWingMix, dump 1404A7B80
	void ApplyScriptOptions(int iItemCode, LPBYTE lpSpec, LPBYTE lpSocketOption, LPBYTE lpExtOption);	// dump 1404BD740
	int GetOptionValue(BYTE btOption, BYTE btGrade, int iKindB);	// dump 1404BD6F0

	void CalcStatOption(OBJECTSTRUCT * lpObj);	// dump 1404BD370, options 7..10
	void CalcOption(OBJECTSTRUCT * lpObj);	// dump 1404BD490, options 0..6

private:
	void ApplyOption(OBJECTSTRUCT * lpObj, BYTE btOption, int iValue);	// dump 1404BD5E0
	void CalcWingOption(OBJECTSTRUCT * lpObj, bool bStat);

	WING_GRADED_OPTION m_Option[MAX_WING_GRADED_OPTION];
	std::map<int, WING_GRADED_OPTION_COUNT> m_mapOptionCount;
};

extern CWingGradedOption g_WingGradedOption;

#endif
