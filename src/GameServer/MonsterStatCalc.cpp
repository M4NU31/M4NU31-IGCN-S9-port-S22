//////////////////////////////////////////////////////////////////////
// MonsterStatCalc.cpp
#include "stdafx.h"
#include "MonsterStatCalc.h"
#include "TLog.h"
#include "MonsterAttr.h"
#include "GameMain.h"
#include "configread.h"

CMonsterStatCalc g_MonsterStatCalc;

CMonsterStatCalc::CMonsterStatCalc(void)
{
	this->m_bLoad = false;
	this->m_bCustomLoad = false;
}

CMonsterStatCalc::~CMonsterStatCalc(void)
{
}

// dump 14054A930: Events\\ImperialGuardian\\ImperialGuardian_Monster_Info.xml
//	<ImperialGuardian><Monster EventLevel Level HealthPoint ManaPoint DamageMin DamageMax Defense MagicDefense AttackRate
//		SuccessfulBlocking PentagramDamageMin PentagramDamageMax PentagramAttackRate PentagramDefense PentagramDefenseRate />
// every value multiplies the MonsterList one; the event levels of the file are the ones the client may pick
void CMonsterStatCalc::LoadScript(LPSTR Filename)
{
	this->m_bLoad = false;
	this->m_mapMonsterStatRef.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(Filename);

	if ( res.status != pugi::status_ok )
	{
		g_Log.AddC(TColor::Red, "File load error: %s (%s)", Filename, res.description());
		return;
	}

	pugi::xml_node main = file.child("ImperialGuardian");

	for (pugi::xml_node monster = main.child("Monster"); monster; monster = monster.next_sibling())
	{
		_stMonsterStatRef monsterStatRef;

		monsterStatRef.m_nEventLevel = monster.attribute("EventLevel").as_int(0);	// dump 14054AA20
		monsterStatRef.m_nLevel = monster.attribute("Level").as_int();
		monsterStatRef.m_nHp = monster.attribute("HealthPoint").as_int();
		monsterStatRef.m_nMp = monster.attribute("ManaPoint").as_int();
		monsterStatRef.m_nDamageMin = monster.attribute("DamageMin").as_int();
		monsterStatRef.m_nDamageMax = monster.attribute("DamageMax").as_int();
		monsterStatRef.m_nDefense = monster.attribute("Defense").as_int();
		monsterStatRef.m_nMagicDefense = monster.attribute("MagicDefense").as_int();
		monsterStatRef.m_nAttackRating = monster.attribute("AttackRate").as_int();
		monsterStatRef.m_nSuccessfulblocking = monster.attribute("SuccessfulBlocking").as_int();
		monsterStatRef.m_nPentagramDamageMin = monster.attribute("PentagramDamageMin").as_int();
		monsterStatRef.m_nPentagramDamageMax = monster.attribute("PentagramDamageMax").as_int();
		monsterStatRef.m_nPentagramAttackRate = monster.attribute("PentagramAttackRate").as_int();
		monsterStatRef.m_nPentagramDefense = monster.attribute("PentagramDefense").as_int();
		monsterStatRef.m_nPentagramDefenseRate = monster.attribute("PentagramDefenseRate").as_int();

		// dump 14054AC73: map insert, the first line of an event level wins
		this->m_mapMonsterStatRef.insert(std::pair<int, _stMonsterStatRef>(monsterStatRef.m_nEventLevel, monsterStatRef));
	}

	this->m_bLoad = true;

	g_Log.Add("%s file load", Filename);
}

// dump 14054B370 (the dump sets the element of the week after it, in CImperialGuardian::SetMonster 1404D8D0E)
BOOL CMonsterStatCalc::ConvertMonsterStat(LPOBJ lpObj, int iEventLevel, int iElement)
{
	if ( this->m_bLoad == false || lpObj == NULL )
	{
		return FALSE;
	}

	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(lpObj->Class);

	if ( lpAttr == NULL || lpAttr->m_Level == 0 )
	{
		return FALSE;
	}

	std::map<int, _stMonsterStatRef>::iterator it = this->m_mapMonsterStatRef.find(iEventLevel);

	if ( it == this->m_mapMonsterStatRef.end() )
	{
		return FALSE;
	}

	_stMonsterStatRef & monsterStatRef = it->second;

	strncpy(lpObj->Name, lpAttr->m_Name, MAX_ACCOUNT_LEN);
	lpObj->Level = lpAttr->m_Level * monsterStatRef.m_nLevel;
	lpObj->Life = lpAttr->m_Hp * monsterStatRef.m_nHp;
	lpObj->MaxLife = lpAttr->m_Hp * monsterStatRef.m_nHp;
	lpObj->Mana = lpAttr->m_Mp * monsterStatRef.m_nMp;
	lpObj->MaxMana = lpAttr->m_Mp * monsterStatRef.m_nMp;
	lpObj->m_AttackDamageMin = lpAttr->m_DamageMin * monsterStatRef.m_nDamageMin;
	lpObj->m_AttackDamageMax = lpAttr->m_DamageMax * monsterStatRef.m_nDamageMax;
	lpObj->m_Defense = lpAttr->m_Defense * monsterStatRef.m_nDefense;
	lpObj->m_MagicDefense = lpAttr->m_MagicDefense * monsterStatRef.m_nMagicDefense;
	lpObj->m_AttackRating = lpAttr->m_AttackRating * monsterStatRef.m_nAttackRating;
	lpObj->m_SuccessfulBlocking = lpAttr->m_Successfulblocking * monsterStatRef.m_nSuccessfulblocking;
	this->SetMonsterAttr(lpObj, lpAttr);
	lpObj->m_iPentagramMainAttribute = (iElement >= 1 && iElement <= 5) ? iElement : lpAttr->m_PentagramMainAttribute;
	lpObj->m_iPentagramDefense = lpAttr->m_PentagramDefense * monsterStatRef.m_nPentagramDefense;
	lpObj->m_iPentagramAttackMin = lpAttr->m_PentagramAttackMin * monsterStatRef.m_nPentagramDamageMin;
	lpObj->m_iPentagramAttackMax = lpAttr->m_PentagramAttackMax * monsterStatRef.m_nPentagramDamageMax;
	lpObj->m_iPentagramAttackRating = lpAttr->m_PentagramAttackRating * monsterStatRef.m_nPentagramAttackRate;
	lpObj->m_iPentagramDefenseRating = lpAttr->m_PentagramDefenseRating * monsterStatRef.m_nPentagramDefenseRate;

	return TRUE;
}

// dump 14054B370 / 14054B740: the MonsterList values both conversions copy as they are
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14042B660/sub_140662A70/sub_140670B20/sub_140683D70: shared QWORD object-clock producer; native DWORD duration arithmetic is sign-extended only at its QWORD store.
void CMonsterStatCalc::SetMonsterAttr(LPOBJ lpObj, LPMONSTER_ATTRIBUTE lpAttr)
{
	lpObj->m_MoveRange = lpAttr->m_MoveRange;
	lpObj->m_AttackSpeed = lpAttr->m_AttackSpeed;
	lpObj->m_MoveSpeed = lpAttr->m_MoveSpeed;
	lpObj->MaxRegenTime = (INT64)(int)((DWORD)lpAttr->m_RegenTime * 1000);
	lpObj->m_AttackRange = lpAttr->m_AttackRange;
	lpObj->m_ViewRange = lpAttr->m_ViewRange;
	lpObj->m_Attribute = lpAttr->m_Attribute;
	lpObj->m_AttackType = lpAttr->m_AttackType;
	lpObj->m_ItemRate = lpAttr->m_ItemRate;
	lpObj->m_MoneyRate = lpAttr->m_MoneyRate;
	lpObj->m_iScriptMaxLife = lpAttr->m_iScriptHP;
	lpObj->m_iPentagramMainAttribute = lpAttr->m_PentagramMainAttribute;
	lpObj->m_iPentagramAttributePattern = lpAttr->m_PentagramAttributePattern;
	lpObj->m_iBasicAI = lpAttr->m_iAINumber;
	lpObj->m_iCurrentAI = lpAttr->m_iAINumber;
	lpObj->m_iCurrentAIState = 0;
	lpObj->m_iLastAIRunTime = 0;
	lpObj->m_iGroupNumber = 0;
	lpObj->m_iSubGroupNumber = 0;
	lpObj->m_iGroupMemberGuid = -1;
	lpObj->m_iRegenType = 0;

	lpObj->m_Agro->ResetAll();

	lpObj->m_iLastAutomataRuntime = 0;
	lpObj->m_iLastAutomataDelay = 0;

	// dump 14054B646..14054B6F1: S22 MonsterList fields, not multiplied (IsTrap / ExpType / Extra* are not set here, as the dump)
	lpObj->m_iExpLevel = lpAttr->m_iExpLevel;
	lpObj->m_btCriticalDamageRes = lpAttr->m_btCriticalDamageRes;
	lpObj->m_btExcellentDamageRes = lpAttr->m_btExcellentDamageRes;
	lpObj->m_wDebuffApplyRes = lpAttr->m_wDebuffApplyRes;
	lpObj->m_btEliteMonster = lpAttr->m_btEliteMonster;
	lpObj->m_btPunishImmune = lpAttr->m_btPunishImmune;
	lpObj->m_btDamageAbsorption = lpAttr->m_btDamageAbsorption;

	memcpy(lpObj->m_Resistance, lpAttr->m_Resistance, MAX_RESISTENCE_TYPE);
}

// dump 14054ADF0: Monsters\MonsterStatCalcCustom.xml, read only with Common.ini [Custom] IsGlory
//	<MonsterStatCalc><Monster Class HealthPoint ManaPoint DamageMin DamageMax Defense MagicDefense AttackRate SuccessfulBlocking
//		PentagramDamageMin PentagramDamageMax PentagramAttackRate PentagramDefense PentagramDefenseRate />
// float multipliers of the MonsterList values, the first line of a class wins (the dump does not clear the map on a reload)
void CMonsterStatCalc::LoadCustomScript(LPSTR Filename)
{
	this->m_bCustomLoad = false;
	this->m_mapMonsterStatCustom.clear();

	if ( g_ConfigRead.data.common.IsGlory == false )
	{
		return;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(Filename);

	if ( res.status != pugi::status_ok )
	{
		g_Log.AddC(TColor::Red, "File load error: %s (%s)", Filename, res.description());
		return;
	}

	pugi::xml_node main = file.child("MonsterStatCalc");

	for (pugi::xml_node monster = main.child("Monster"); monster; monster = monster.next_sibling())
	{
		_stMonsterStatCustom monsterStat;

		monsterStat.m_nClass = monster.attribute("Class").as_int(0);
		monsterStat.m_fHp = monster.attribute("HealthPoint").as_float(0.0f);
		monsterStat.m_fMp = monster.attribute("ManaPoint").as_float(0.0f);
		monsterStat.m_fDamageMin = monster.attribute("DamageMin").as_float(0.0f);
		monsterStat.m_fDamageMax = monster.attribute("DamageMax").as_float(0.0f);
		monsterStat.m_fDefense = monster.attribute("Defense").as_float(0.0f);
		monsterStat.m_fMagicDefense = monster.attribute("MagicDefense").as_float(0.0f);
		monsterStat.m_fAttackRating = monster.attribute("AttackRate").as_float(0.0f);
		monsterStat.m_fSuccessfulblocking = monster.attribute("SuccessfulBlocking").as_float(0.0f);
		monsterStat.m_fPentagramDamageMin = monster.attribute("PentagramDamageMin").as_float(0.0f);
		monsterStat.m_fPentagramDamageMax = monster.attribute("PentagramDamageMax").as_float(0.0f);
		monsterStat.m_fPentagramAttackRate = monster.attribute("PentagramAttackRate").as_float(0.0f);
		monsterStat.m_fPentagramDefense = monster.attribute("PentagramDefense").as_float(0.0f);
		monsterStat.m_fPentagramDefenseRate = monster.attribute("PentagramDefenseRate").as_float(0.0f);

		this->m_mapMonsterStatCustom.insert(std::pair<int, _stMonsterStatCustom>(monsterStat.m_nClass, monsterStat));
	}

	this->m_bCustomLoad = true;

	g_Log.Add("%s file load", Filename);
}

// dump 14054B740 (gObjSetMonster 140662A70 with IsGlory): the level and the element are not touched
BOOL CMonsterStatCalc::ConvertMonsterStatCustom(LPOBJ lpObj)
{
	if ( this->m_bCustomLoad == false || lpObj == NULL )
	{
		return FALSE;
	}

	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(lpObj->Class);

	if ( lpAttr == NULL || lpAttr->m_Level == 0 )
	{
		return FALSE;
	}

	std::map<int, _stMonsterStatCustom>::iterator it = this->m_mapMonsterStatCustom.find(lpObj->Class);

	if ( it == this->m_mapMonsterStatCustom.end() )
	{
		return FALSE;
	}

	_stMonsterStatCustom & monsterStat = it->second;

	strncpy(lpObj->Name, lpAttr->m_Name, MAX_ACCOUNT_LEN);
	lpObj->Life = monsterStat.m_fHp * lpAttr->m_Hp;
	lpObj->MaxLife = monsterStat.m_fHp * lpAttr->m_Hp;
	lpObj->Mana = (float)lpAttr->m_Mp * monsterStat.m_fMp;
	lpObj->MaxMana = (float)lpAttr->m_Mp * monsterStat.m_fMp;
	lpObj->m_AttackDamageMin = (int)((float)lpAttr->m_DamageMin * monsterStat.m_fDamageMin);
	lpObj->m_AttackDamageMax = (int)((float)lpAttr->m_DamageMax * monsterStat.m_fDamageMax);
	lpObj->m_Defense = (int)((float)lpAttr->m_Defense * monsterStat.m_fDefense);
	lpObj->m_MagicDefense = (int)((float)lpAttr->m_MagicDefense * monsterStat.m_fMagicDefense);
	lpObj->m_AttackRating = (int)((float)lpAttr->m_AttackRating * monsterStat.m_fAttackRating);
	lpObj->m_SuccessfulBlocking = (int)((float)lpAttr->m_Successfulblocking * monsterStat.m_fSuccessfulblocking);
	this->SetMonsterAttr(lpObj, lpAttr);
	lpObj->m_iPentagramDefense = (int)((float)lpAttr->m_PentagramDefense * monsterStat.m_fPentagramDefense);
	lpObj->m_iPentagramAttackMin = (int)((float)lpAttr->m_PentagramAttackMin * monsterStat.m_fPentagramDamageMin);
	lpObj->m_iPentagramAttackMax = (int)((float)lpAttr->m_PentagramAttackMax * monsterStat.m_fPentagramDamageMax);
	lpObj->m_iPentagramAttackRating = (int)((float)lpAttr->m_PentagramAttackRating * monsterStat.m_fPentagramAttackRate);
	lpObj->m_iPentagramDefenseRating = (int)((float)lpAttr->m_PentagramDefenseRating * monsterStat.m_fPentagramDefenseRate);

	return TRUE;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

