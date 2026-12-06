//////////////////////////////////////////////////////////////////////
// ExpManager.h
#ifndef EXPMANAGER_H
#define EXPMANAGER_H

#include "MuLua.h"

struct OBJECTSTRUCT;

struct EXP_RANGES	// dump record of 0x38 bytes (doubles Normal / Master / Majestic / OffLevel, then the ranges)
{
	float fExp;
	float fMLExp;
	float fMJExp;		// S22 MajesticExp (+0x10)
	float fOffLevelExp;	// S22 OffLevelExp (+0x18, as_double(1.0))
	int iMinLevel;
	int iMaxLevel;
	int iMinReset;
	int iMaxReset;
	int iMinGrandReset;	// S22 MinGrandReset (+0x30, as_int(-1)): -1 = any
	int iMaxGrandReset;	// S22 MaxGrandReset (+0x34): -1 = any
};

struct PREMIUM_EXP_RANGE	// <PremiumExpRangeList><Range>, dump entry of 12 bytes
{
	int iBonus;	// PremiumExpBonus
	int iMinPercent;	// MinExpPercent
	int iMaxPercent;	// MaxExpPercent, "MAX" = 0x7FFFFFFF
};

enum EXP_CALC_TYPES
{
	EXP_CALC_STATIC_ONLY = 0,
	EXP_CALC_STATIC_PLUS_DYNAMIC = 1,
	EXP_CALC_STATIC_MULTIPLE_DYNAMIC = 2,
	EXP_CALC_DYNAMIC_ONLY = 3,
	EXP_CALC_STATIC_BONUS_MULTIPLE_DYNAMIC = 4,	// S22 (Static + Event + Vip + BonusEvent + MapBonus) * Dynamic
	EXP_CALC_STATIC_DYNAMIC_MULTIPLE_VIP = 5	// S22 (Static + Dynamic + Event + BonusEvent + MapBonus) * VipExp
};

enum EXP_ML_TYPES	// MLExpType of dump 1403F6CE0
{
	EXP_ML_TYPE_NORMAL = 0,
	EXP_ML_TYPE_MASTER = 1,	// 140528280
	EXP_ML_TYPE_MAJESTIC = 2	// 1405282B0
};

class CExpManager
{
public: 
	CExpManager();
	~CExpManager();

	void LoadScript(LPSTR file);
	float GetDynamicExp(int iLevel, int iReset, int iGrandReset, bool bIsMasterLevel, bool bMajestic, bool bOffLevel);	// dump 1403F6E70
	double CalcExp(int iLevel, int iReset, int iGrandReset, int iMLExpType, double dVipExp, double dBonusEvent, double dMapBonusExp,
		double dMiscExp, bool bOffLevel, int iVipType);	// dump 1403F6CE0 (ExpCalc.lua ExpSystemCalc)
	double GetUserExpRate(OBJECTSTRUCT * lpObj);	// dump 14066F64A..14066F8D3 / 140670483..1406706F7
	float GetDoppelGangerExpRate(OBJECTSTRUCT * lpObj);	// dump 140670771
	float GetStaticExp() { return this->m_fStaticExp; }
	float GetStaticMLExp() { return this->m_fStaticMLExp; }
	float GetStaticMJExp() { return this->m_fStaticMajesticExp; }	// dump 0x141415338 (FA:1A 1400A4410)
	int GetExpCalcType() { return this->m_iExpCalcType; }	// dump 0x141415310 (FA:1A 1400A4410)
	float GetEventExp() { return this->m_fEventExp; }
	float GetQuestExp() { return this->m_fQuestExp; }
	int GetPartyExpGainRange() { return this->m_iPartyExpGainRange; }
	int GetPremiumExpBonus(int iAddExpPercent);	// dump 1403F6F10

private:
	int		m_iExpCalcType;
	bool	m_bDebugMode;
	float	m_fStaticExp;
	float	m_fStaticMLExp;
	float	m_fEventExp;
	float	m_fQuestExp;
	int		m_iPartyExpGainRange;	// S22 PartyExpGainRange, tiles (9.5: distance < 10)
	float	m_fStaticMajesticExp;	// StaticExp Majestic (dump 0x141415338)
	float	m_fStaticOffLevelExp;	// StaticExp OffLevel (dump 0x141415350)
	std::vector<EXP_RANGES> m_vtExpRanges;
	std::vector<PREMIUM_EXP_RANGE> m_vtPremiumExpRanges;	// dump 1414153C0
	MULua	m_ExpLua;	// Scripts\Misc\ExpCalc.lua (the dump calls ExpSystemCalc through its shared Lua manager 1412D8BD8)
}; 

extern CExpManager g_ExpManager;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

