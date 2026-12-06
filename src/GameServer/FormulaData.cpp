//////////////////////////////////////////////////////////////////////
// FormulaData.cpp
#include "stdafx.h"
#include "FormulaData.h"
#include "TLog.h"

CFormulaData g_FormulaData;

CFormulaData::CFormulaData()
{
	this->m_bLoaded = false;
}

CFormulaData::~CFormulaData()
{
}

void CFormulaData::Load(const char * lpszFileName)
{
	this->m_bLoaded = false;

	for (int i = 0; i <= FORMULA_TYPE_LEVEL_EXP; i++)
	{
		this->m_mapFormula[i].clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", lpszFileName, res.description());
		return;
	}

	// dump 1403FAB71..1403FACE9: every section by its name, the type is its index here (11 has no section)
	static const char * s_szSection[FORMULA_TYPE_LEVEL_EXP + 1] =
	{
		"Exp", "ExpSystem", "ExcellentOption", "SetAddStatOption", "SkillTree", "SetOption", "Wing4thDamage", "Wing4th5thDefense",
		"Character", "GuardianItem", "Earrings", NULL, "ArtifactOption", "CombatPower", "Wing5thDamage", "WingCore", "AbilityTree",
		"PetItem", "LevelExp",
	};

	pugi::xml_node main = file.child("FormulaData");
	int iCount = 0;
	int iSections = 0;

	for (int iType = 0; iType <= FORMULA_TYPE_LEVEL_EXP; iType++)
	{
		if (s_szSection[iType] == NULL)
		{
			continue;
		}

		pugi::xml_node section = main.child(s_szSection[iType]);

		if (section.empty() == true)
		{
			continue;
		}

		iSections++;

		for (pugi::xml_node formula = section.child("Formula"); formula; formula = formula.next_sibling("Formula"))
		{
			FORMULA_DATA Formula;
			int iID = formula.attribute("ID").as_int(-1);
			const char * szData = formula.attribute("Data").as_string("");

			if (iID < 0 || szData[0] == 0)
			{
				continue;
			}

			if (this->Compile(szData, Formula) == false)
			{
				g_Log.AddC(TColor::Red, "[FormulaData] %s ID %d: wrong formula %s", section.name(), iID, szData);
				continue;
			}

			this->m_mapFormula[iType][iID] = Formula;
			iCount++;
		}
	}

	this->m_bLoaded = true;
	g_Log.Add("[FormulaData] %d formulas (%d sections) loaded", iCount, iSections);
}

bool CFormulaData::Compile(const char * szData, FORMULA_DATA & Formula)
{
	Formula.strData = szData;
	Formula.vtTokens.clear();
	Formula.iArgCount = 0;

	const char * p = szData;
	int iDepth = 0;

	while (*p != 0)
	{
		FORMULA_TOKEN Token;
		Token.dValue = 0.0;
		Token.iArg = -1;
		Token.cOp = 0;

		if (*p == ' ' || *p == '\t')
		{
			p++;
			continue;
		}

		if (*p == '%')
		{
			// %d, %f, %1f, %I64d
			p++;

			while (*p != 0 && (isdigit((BYTE)*p) || *p == '.' || *p == 'I'))
			{
				p++;
			}

			if (*p != 'd' && *p != 'f')
			{
				return false;
			}

			p++;
			Token.Type = FORMULA_TOKEN::ARG;
			Token.iArg = Formula.iArgCount++;
		}
		else if (isdigit((BYTE)*p) || *p == '.')
		{
			char * pEnd = NULL;
			Token.Type = FORMULA_TOKEN::NUMBER;
			Token.dValue = strtod(p, &pEnd);

			if (pEnd == p)
			{
				return false;
			}

			p = pEnd;
		}
		else if (*p == '(')
		{
			Token.Type = FORMULA_TOKEN::OPEN;
			iDepth++;
			p++;
		}
		else if (*p == ')')
		{
			Token.Type = FORMULA_TOKEN::CLOSE;
			iDepth--;
			p++;
		}
		else if (strchr("+-*/^", *p) != NULL)
		{
			Token.Type = FORMULA_TOKEN::OP;
			Token.cOp = *p;
			p++;
		}
		else
		{
			return false;
		}

		Formula.vtTokens.push_back(Token);
	}

	return iDepth == 0 && Formula.vtTokens.empty() == false;
}

double CFormulaData::ParseExpr(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount)
{
	double dValue = this->ParseTerm(Formula, iPos, lpArgs, iArgCount);

	while (iPos < Formula.vtTokens.size() && Formula.vtTokens[iPos].Type == FORMULA_TOKEN::OP &&
		(Formula.vtTokens[iPos].cOp == '+' || Formula.vtTokens[iPos].cOp == '-'))
	{
		char cOp = Formula.vtTokens[iPos++].cOp;
		double dRight = this->ParseTerm(Formula, iPos, lpArgs, iArgCount);
		dValue = cOp == '+' ? dValue + dRight : dValue - dRight;
	}

	return dValue;
}

double CFormulaData::ParseTerm(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount)
{
	double dValue = this->ParsePower(Formula, iPos, lpArgs, iArgCount);

	while (iPos < Formula.vtTokens.size() && Formula.vtTokens[iPos].Type == FORMULA_TOKEN::OP &&
		(Formula.vtTokens[iPos].cOp == '*' || Formula.vtTokens[iPos].cOp == '/'))
	{
		char cOp = Formula.vtTokens[iPos++].cOp;
		double dRight = this->ParsePower(Formula, iPos, lpArgs, iArgCount);

		if (cOp == '*')
		{
			dValue *= dRight;
		}
		else
		{
			dValue = dRight != 0.0 ? dValue / dRight : 0.0;
		}
	}

	return dValue;
}

double CFormulaData::ParsePower(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount)
{
	double dBase = this->ParseUnary(Formula, iPos, lpArgs, iArgCount);

	if (iPos < Formula.vtTokens.size() && Formula.vtTokens[iPos].Type == FORMULA_TOKEN::OP && Formula.vtTokens[iPos].cOp == '^')
	{
		iPos++;
		double dExp = this->ParsePower(Formula, iPos, lpArgs, iArgCount);	// right associative
		return pow(dBase, dExp);
	}

	return dBase;
}

double CFormulaData::ParseUnary(const FORMULA_DATA & Formula, size_t & iPos, const double * lpArgs, int iArgCount)
{
	if (iPos >= Formula.vtTokens.size())
	{
		return 0.0;
	}

	const FORMULA_TOKEN & Token = Formula.vtTokens[iPos++];

	switch (Token.Type)
	{
		case FORMULA_TOKEN::OP:
			if (Token.cOp == '-')
			{
				return -this->ParseUnary(Formula, iPos, lpArgs, iArgCount);
			}

			if (Token.cOp == '+')
			{
				return this->ParseUnary(Formula, iPos, lpArgs, iArgCount);
			}

			return 0.0;

		case FORMULA_TOKEN::NUMBER:
			return Token.dValue;

		case FORMULA_TOKEN::ARG:
			return Token.iArg < iArgCount ? lpArgs[Token.iArg] : 0.0;

		case FORMULA_TOKEN::OPEN:
		{
			double dValue = this->ParseExpr(Formula, iPos, lpArgs, iArgCount);

			if (iPos < Formula.vtTokens.size() && Formula.vtTokens[iPos].Type == FORMULA_TOKEN::CLOSE)
			{
				iPos++;
			}

			return dValue;
		}
	}

	return 0.0;
}

bool CFormulaData::GetValue(int iType, int iID, const double * lpArgs, int iArgCount, double & dResult)
{
	dResult = 0.0;

	if (iType < FORMULA_TYPE_EXP || iType > FORMULA_TYPE_LEVEL_EXP)
	{
		return false;
	}

	std::map<int, FORMULA_DATA>::iterator It = this->m_mapFormula[iType].find(iID);

	if (It == this->m_mapFormula[iType].end())
	{
		return false;
	}

	size_t iPos = 0;
	dResult = this->ParseExpr(It->second, iPos, lpArgs, iArgCount);
	return true;
}

int CFormulaData::GetArgCount(int iType, int iID)
{
	if (iType < FORMULA_TYPE_EXP || iType > FORMULA_TYPE_LEVEL_EXP)
	{
		return -1;
	}

	std::map<int, FORMULA_DATA>::iterator It = this->m_mapFormula[iType].find(iID);
	return It != this->m_mapFormula[iType].end() ? It->second.iArgCount : -1;
}
