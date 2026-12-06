//////////////////////////////////////////////////////////////////////
// FormulaData.h
// S22 FormulaData.xml: <FormulaData><Section><Formula ID Data="(%d/3.5)+%f" /></Section>...
// The section name gives the formula type (dump loader 1403FAA90: Exp 0, ExpSystem 1, ... Earrings 10, ArtifactOption 12 ...
// LevelExp 18; the type 11 is not loaded, the Group11 section of the file is ignored).
// Arguments replace %d / %f / %I64d in order; operators + - * / ^ and parentheses, a minus after '(' or an operator
// belongs to the next number or group.
#ifndef FORMULADATA_H
#define FORMULADATA_H

#pragma once

#include <map>
#include <vector>
#include <string>

enum FORMULA_TYPE
{
	FORMULA_TYPE_EXP = 0,	// <Exp>
	FORMULA_TYPE_EXP_SYSTEM = 1,	// <ExpSystem> (not in the shipped file)
	FORMULA_TYPE_EXCELLENT_OPTION = 2,
	FORMULA_TYPE_SET_ADD_STAT_OPTION = 3,
	FORMULA_TYPE_SKILL_TREE = 4,
	FORMULA_TYPE_SET_OPTION = 5,
	FORMULA_TYPE_WING4TH_DAMAGE = 6,
	FORMULA_TYPE_WING4TH5TH_DEFENSE = 7,
	FORMULA_TYPE_CHARACTER = 8,
	FORMULA_TYPE_GUARDIAN_ITEM = 9,
	FORMULA_TYPE_EARRINGS = 10,
	FORMULA_TYPE_GROUP11 = 11,
	FORMULA_TYPE_ARTIFACT_OPTION = 12,
	FORMULA_TYPE_COMBATPOWER = 13,
	FORMULA_TYPE_WING5TH_DAMAGE = 14,
	FORMULA_TYPE_WINGCORE = 15,
	FORMULA_TYPE_ABILITY_TREE = 16,
	FORMULA_TYPE_PET_ITEM = 17,
	FORMULA_TYPE_LEVEL_EXP = 18,
};

#define FORMULA_MAX_ARGS	16

struct FORMULA_TOKEN
{
	enum { NUMBER, ARG, OP, OPEN, CLOSE } Type;
	double dValue;
	int iArg;
	char cOp;
};

struct FORMULA_DATA
{
	std::string strData;
	std::vector<FORMULA_TOKEN> vtTokens;
	int iArgCount;
};

class CFormulaData
{
public:
	CFormulaData();
	virtual ~CFormulaData();

	void Load(const char * lpszFileName);
	bool IsLoaded() { return this->m_bLoaded; }

	// false when the formula is missing (Lua Formula.GetValue returns nil)
	bool GetValue(int iType, int iID, const double * lpArgs, int iArgCount, double & dResult);
	int GetArgCount(int iType, int iID);

private:
	bool Compile(const char * szData, FORMULA_DATA & Formula);
	double ParseExpr(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount);
	double ParseTerm(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount);
	double ParsePower(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount);
	double ParseUnary(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount);

	bool m_bLoaded;
	std::map<int, FORMULA_DATA> m_mapFormula[FORMULA_TYPE_LEVEL_EXP + 1];
};

extern CFormulaData g_FormulaData;

#endif
