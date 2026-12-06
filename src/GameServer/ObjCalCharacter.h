//////////////////////////////////////////////////////////////////////
// ObjCalCharacter.h
#ifndef OBJCALCHARACTER_H
#define OBJCALCHARACTER_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "user.h"
#include "zzzitem.h"

class CObjCalCharacter
{
public:

	CObjCalCharacter();
	virtual ~CObjCalCharacter();
	
	void Init();

	void CalcCharacter(int aIndex);
	void CalcSetItemStat(LPOBJ lpObj);
	void GetSetItemOption(LPOBJ lpObj, LPWORD pSetOptionTable, LPWORD pSetOptionCountTable, int * pSetOptionCount, bool * pbLegendary);
	void ApplySetItemOption(LPOBJ lpObj, int iPass, int option, int ivalue);
	void CalcSetItemOption(LPOBJ lpObj);
	void SetItemStatPlusSpecial(LPOBJ lpObj, int option, int ivalue);
	void SetItemPlusSpecial(LPOBJ lpObj, int option, int ivalue);
	void SetItemApply(LPOBJ lpObj);
	void CalcMLSkillItemOption(LPOBJ lpObj);
	float GetDoubleDamageRate(LPOBJ lpObj);	// dump 14058B2C0
	float GetPerfectDefense(LPOBJ lpObj, bool bSolidProtection = true);	// dump 14058B220
	void CalcElemental(LPOBJ lpObj);	// dump 1405891D0
	void CalcChargeBuff(LPOBJ lpObj, int iPhase);	// dump 14057C120 (buffs 365..373)
	void CalcCombatPower(LPOBJ lpObj, int Strength, int Dexterity, int Vitality, int Leadership);	// dump 14057C120 (obj+2664 / +2668)
	bool IsCombatPowerClass(int iClass);	// dump 1406A61C0
	BOOL ValidItem(LPOBJ lpObj, CItem * lpItem, int pos);
	void CalcShieldPoint(LPOBJ lpObj);
	void PremiumItemApply(LPOBJ lpObj);
	int IsSpecialBuff(LPOBJ lpObj, bool bDefense);	// IsSpecialBuff argument of the CalcCharacter.lua functions
	bool CalcAbilityGauge(LPOBJ lpObj, int Strength, int Dexterity, int Vitality, int Energy, int Leadership);	// dump 14065AFC0 (gObjSetBP)
	void CalcGuildBuff(LPOBJ lpObj);	// dump 14058A750

private:
	// HP/MP points rebuilt from total stats and class growth; called after validating class/object.
	// Includes CustomBuffSystem HP rate once; equipment/other modifiers follow in CalcCharacter.
	void CalcLifeAndMana(LPOBJ lpObj, int Vitality, int Energy);

	void CalcBerserkerDarkness(LPOBJ lpObj, int Dexterity, int Energy);	// dump 14057C120 (Berserker 81/150/152, Darkness 301..303)


	MULua m_Lua;

	friend class CStatSpecialize;	// the stat options evaluate the CalcCharacter.lua formulas (dump 14049BDB0)
};

extern CObjCalCharacter gObjCalCharacter;
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

