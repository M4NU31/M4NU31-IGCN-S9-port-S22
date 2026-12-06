//////////////////////////////////////////////////////////////////////
// MonsterAttr.cpp
#include "stdafx.h"
#include "IniReader.h"
#include "configread.h"
#include "MonsterAttr.h"
#include "TLog.h"
#include "user.h"

// Local SDK storage initialization. S22 IGC.GameServer_R_dump.exe
// sub_1405441B0 clears rows and marks Index -1 before filling a valid file.
// The protected native allocator is not reproduced for this SDK-owned array.
CMonsterAttr::CMonsterAttr()
{
	#if(GAMESERVER_UPDATE>=2201)
	this->Init();
	#endif
}

CMonsterAttr::~CMonsterAttr()
{
	return;
}

// Local integration of the reset in S22 IGC.GameServer_R_dump.exe
// sub_14054426C..1405442A7. Keep the SDK capacity and stable row addresses.
void CMonsterAttr::Init()
{
	#if(GAMESERVER_UPDATE>=2201)
	memset(this->m_MonsterAttr, 0, sizeof(this->m_MonsterAttr));

	for (int i = 0; i < MAX_MONSTER_TYPE; i++)
	{
		this->m_MonsterAttr[i].m_Index = -1;
	}
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_140544160: negative classes are invalid;
// return the first matching row. The SDK-owned array supplies its capacity.
LPMONSTER_ATTRIBUTE CMonsterAttr::GetAttr(int aClass)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (aClass < 0)
	{
		return NULL;
	}

	for (int i = 0; i < MAX_MONSTER_TYPE; i++)
	{
		LPMONSTER_ATTRIBUTE lpAttr = &this->m_MonsterAttr[i];

		if (lpAttr->m_Index == aClass)
		{
			return lpAttr;
		}
	}
	#endif

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_1405441B0..140544D68.
// CalcMonster.ini uses the SDK reader; its float percentages correspond to
// sub_14037F1D0. Bounds, reset, conversions and sibling order follow T4.
// Name is terminated within its SDK buffer to correct the original's possible
// unterminated 50-byte copy (14054446C); no native object layout is borrowed.
void CMonsterAttr::LoadAttr(char* filename)
{
	#if(GAMESERVER_UPDATE>=2201)
	pugi::xml_document file;
	pugi::xml_parse_result result = file.load_file(filename);

	if (result.status != pugi::status_ok)
	{
		g_Log.MsgBox("[MonsterAttr] Load error %s (%s)", filename, result.description());
		return;
	}

	CIniReader ReadCalc(g_ConfigRead.GetPath("CalcMonster.ini"));
	float fLevel = ReadCalc.ReadFloat("Calc", "LevelPercent", 100.0f);
	float fHP = ReadCalc.ReadFloat("Calc", "HPPercent", 100.0f);
	float fDamageMin = ReadCalc.ReadFloat("Calc", "DamageMinPercent", 100.0f);
	float fDamageMax = ReadCalc.ReadFloat("Calc", "DamageMaxPercent", 100.0f);
	float fDefense = ReadCalc.ReadFloat("Calc", "DefensePercent", 100.0f);
	float fAttackRate = ReadCalc.ReadFloat("Calc", "AttackRatePercent", 100.0f);
	float fDefenseRate = ReadCalc.ReadFloat("Calc", "DefenseRatePercent", 100.0f);
	float fPentagramDamageMin = ReadCalc.ReadFloat("Calc", "PentagramDamageMinPercent", 100.0f);
	float fPentagramDamageMax = ReadCalc.ReadFloat("Calc", "PentagramDamageMaxPercent", 100.0f);
	float fPentagramDefense = ReadCalc.ReadFloat("Calc", "PentagramDefensePercent", 100.0f);
	float fPentagramAttackRate = ReadCalc.ReadFloat("Calc", "PentagramAttackRatePercent", 100.0f);
	float fPentagramDefenseRate = ReadCalc.ReadFloat("Calc", "PentagramDefenseRatePercent", 100.0f);
	float fExpLevel = ReadCalc.ReadFloat("Calc", "ExpLevelPercent", 100.0f);

	this->Init();

	pugi::xml_node main = file.child("MonsterList");
	int iCount = 0;

	for (pugi::xml_node monster = main.child("Monster"); monster; monster = monster.next_sibling())
	{
		if (iCount >= MAX_MONSTER_TYPE)
		{
			g_Log.MsgBox("[MonsterAttr] Error: Monster Count Overflow [%d]", MAX_MONSTER_TYPE);
			break;
		}

		LPMONSTER_ATTRIBUTE lpAttr = &this->m_MonsterAttr[iCount];
		lpAttr->m_Index = monster.attribute("Index").as_int(-1);
		lpAttr->m_iExpLevel = monster.attribute("ExpLevel").as_int(0);
		lpAttr->m_btIsTrap = monster.attribute("IsTrap").as_bool(false) ? 1 : 0;
		lpAttr->m_btIsNpc = monster.attribute("IsNpc").as_bool(false) ? 1 : 0;

		int iNpcType = monster.attribute("NpcType").as_int(0);

		if (iNpcType == NPC_TYPES::NPC_WAREHOUSE || iNpcType == NPC_TYPES::NPC_CHAOSMIX)
		{
			lpAttr->m_btNpcType = (BYTE)iNpcType;
		}
		else if (iNpcType != 0)
		{
			g_Log.AddC(TColor::Red, "[MonsterAttr] Monster %d: NpcType %d is not supported, set to 0", lpAttr->m_Index, iNpcType);
		}

		strncpy_s(lpAttr->m_Name, sizeof(lpAttr->m_Name), monster.attribute("Name").as_string(""), _TRUNCATE);
		lpAttr->m_Level = monster.attribute("Level").as_int(0);
		lpAttr->m_Hp = monster.attribute("HP").as_double(0.0);
		lpAttr->m_Mp = monster.attribute("MP").as_int(0);
		lpAttr->m_DamageMin = monster.attribute("DamageMin").as_int(0);
		lpAttr->m_DamageMax = monster.attribute("DamageMax").as_int(0);
		lpAttr->m_Defense = monster.attribute("Defense").as_int(0);
		lpAttr->m_MagicDefense = monster.attribute("MagicDefense").as_int(0);
		lpAttr->m_AttackRating = monster.attribute("AttackRate").as_int(0);
		lpAttr->m_Successfulblocking = monster.attribute("BlockRate").as_int(0);
		lpAttr->m_MoveRange = monster.attribute("MoveRange").as_int(0);
		lpAttr->m_AttackType = monster.attribute("AttackType").as_int(0);
		lpAttr->m_AttackRange = monster.attribute("AttackRange").as_int(0);
		lpAttr->m_ViewRange = monster.attribute("ViewRange").as_int(0);
		lpAttr->m_MoveSpeed = monster.attribute("MoveSpeed").as_int(0);
		lpAttr->m_AttackSpeed = monster.attribute("AttackSpeed").as_int(0);
		lpAttr->m_RegenTime = monster.attribute("RegenTime").as_int(0);
		lpAttr->m_Attribute = monster.attribute("Attribute").as_int(0);
		lpAttr->m_Resistance[R_ICE] = (BYTE)monster.attribute("IceRes").as_int(0);
		lpAttr->m_Resistance[R_POISON] = (BYTE)monster.attribute("PoisonRes").as_int(0);
		lpAttr->m_Resistance[R_LIGHTNING] = (BYTE)monster.attribute("LightRes").as_int(0);
		lpAttr->m_Resistance[R_FIRE] = (BYTE)monster.attribute("FireRes").as_int(0);
		lpAttr->m_PentagramMainAttribute = monster.attribute("PentagramMainAttrib").as_int(0);
		lpAttr->m_PentagramAttributePattern = monster.attribute("PentagramAttribPattern").as_int(0);
		lpAttr->m_PentagramAttackMin = monster.attribute("PentagramDamageMin").as_int(0);
		lpAttr->m_PentagramAttackMax = monster.attribute("PentagramDamageMax").as_int(0);
		lpAttr->m_PentagramAttackRating = monster.attribute("PentagramAttackRate").as_int(0);
		lpAttr->m_PentagramDefenseRating = monster.attribute("PentagramDefenseRate").as_int(0);
		lpAttr->m_PentagramDefense = monster.attribute("PentagramDefense").as_int(0);
		lpAttr->m_btEliteMonster = monster.attribute("EliteMonster").as_int(0) != 0 ? 1 : 0;
		lpAttr->m_btPunishImmune = monster.attribute("PunishImmune").as_int(0) != 0 ? 1 : 0;
		lpAttr->m_btCriticalDamageRes = monster.attribute("CriticalDamageRes").as_int(0);
		lpAttr->m_btExcellentDamageRes = monster.attribute("ExcellentDamageRes").as_int(0);
		lpAttr->m_wDebuffApplyRes = monster.attribute("DebuffApplyRes").as_int(0);
		lpAttr->m_btDamageAbsorption = monster.attribute("DamageAbsorption").as_int(0);
		lpAttr->m_iExtraDamageMin = monster.attribute("ExtraDamageMin").as_int(0);
		lpAttr->m_iExtraDamageMax = monster.attribute("ExtraDamageMax").as_int(0);
		lpAttr->m_iExtraDefense = monster.attribute("ExtraDefense").as_int(0);
		lpAttr->m_iDamageCorrection = monster.attribute("DamageCorrection").as_int(0);

		lpAttr->m_iExpLevel = (int)(lpAttr->m_iExpLevel * fExpLevel / 100.0);
		lpAttr->m_Level = (int)(lpAttr->m_Level * fLevel / 100.0);
		lpAttr->m_Hp = lpAttr->m_Hp * fHP / 100.0;
		lpAttr->m_DamageMin = (int)(lpAttr->m_DamageMin * fDamageMin / 100.0);
		lpAttr->m_DamageMax = (int)(lpAttr->m_DamageMax * fDamageMax / 100.0);
		lpAttr->m_Defense = (int)(lpAttr->m_Defense * fDefense / 100.0);
		lpAttr->m_MagicDefense = (int)(lpAttr->m_MagicDefense * fDefense / 100.0);
		lpAttr->m_AttackRating = (int)(lpAttr->m_AttackRating * fAttackRate / 100.0);
		lpAttr->m_Successfulblocking = (int)(lpAttr->m_Successfulblocking * fDefenseRate / 100.0);
		lpAttr->m_PentagramAttackMin = (int)(lpAttr->m_PentagramAttackMin * fPentagramDamageMin / 100.0);
		lpAttr->m_PentagramAttackMax = (int)(lpAttr->m_PentagramAttackMax * fPentagramDamageMax / 100.0);
		lpAttr->m_PentagramDefense = (int)(lpAttr->m_PentagramDefense * fPentagramDefense / 100.0);
		lpAttr->m_PentagramAttackRating = (int)(lpAttr->m_PentagramAttackRating * fPentagramAttackRate / 100.0);
		lpAttr->m_PentagramDefenseRating = (int)(lpAttr->m_PentagramDefenseRating * fPentagramDefenseRate / 100.0);
		lpAttr->m_iScriptHP = lpAttr->m_Hp;
		iCount++;
	}
	#endif
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

