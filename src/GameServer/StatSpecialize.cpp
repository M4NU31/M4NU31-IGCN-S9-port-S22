//////////////////////////////////////////////////////////////////////
// StatSpecialize.cpp
#include "stdafx.h"
#include "StatSpecialize.h"
#include "TLog.h"
#include "configread.h"
#include "winutil.h"
#include "GameMain.h"
#include "ObjCalCharacter.h"
#include "BuffEffectSlot.h"
#include "FormulaData.h"
#include "DSProtocol.h"

CStatSpecialize g_StatSpec;

// the CalcCharacter.lua names of the classes (dump 14049C0C0 / 14049CED0 class switches, class 0..15)
static const char * s_szStatSpecClassName[MAX_TYPE_PLAYER] =
{
	"Wizard", "Knight", "Elf", "Gladiator", "Lord", "Summoner", "RageFighter", "GrowLancer",
	"RuneWizard", "Slayer", "GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader"
};

CStatSpecialize::CStatSpecialize(void)
{
	this->ResetTable();
}

CStatSpecialize::~CStatSpecialize(void)
{
}

// dump 14049D610 (record constructor): every option not set, its steps at -1
void CStatSpecialize::ResetTable()
{
	this->m_fMaxStatValue = 0.0f;

	for (int i = 0; i < MAX_TYPE_PLAYER; i++)
	{
		for (int n = 0; n < MAX_STAT_OPTION_INDEX; n++)
		{
			this->m_StatOptions[i][n].StatType = STAT_SPEC_TYPE_NONE;

			for (int k = 0; k < MAX_STAT_SPEC_STEPS; k++)
			{
				this->m_StatOptions[i][n].StatLimit[k] = -1;
				this->m_StatOptions[i][n].StatVal[k] = -1.0f;
			}
		}
	}
}

// dump 14049B2E0: <StatSpecialize MaxStatValue> <Class ID="1..16"> up to 5 <Option StatType="1..5" Index="1..20" StatLimit_1..5
// StatVal_1..5 />; StatVal and MaxStatValue are read as percents (/ 100), StatVal as an integer. A wrong class, stat type or index
// stops the load with a message, as the dump. Local integration: the table is reset first so a reload does not keep old options
bool CStatSpecialize::LoadFile(char *szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[StatOptionSystem] file load error %s (%s)", szFile, res.description());
		return false;
	}

	this->ResetTable();

	pugi::xml_node main = file.child("StatSpecialize");
	this->m_fMaxStatValue = (float)(main.attribute("MaxStatValue").as_float(45.0f) / 100.0);

	for (pugi::xml_node class_node = main.child("Class"); class_node; class_node = class_node.next_sibling("Class"))
	{
		int iClass = class_node.attribute("ID").as_int() - 1;

		if (iClass < 0 || iClass >= MAX_TYPE_PLAYER)
		{
			g_Log.MsgBox("[StatOptionSystem] Invalid Class Index : %d , file : %s", iClass, szFile);
			return false;
		}

		int iCount = 0;

		for (pugi::xml_node option = class_node.child("Option"); option && iCount < 5; option = option.next_sibling("Option"))
		{
			int iStatType = option.attribute("StatType").as_int() - 1;

			if (iStatType < 0 || iStatType >= MAX_STAT_SPEC_TYPES)
			{
				g_Log.MsgBox("[StatOptionSystem] Invalid Stat Type : %d , file : %s", iStatType, szFile);
				return false;
			}

			int iIndex = option.attribute("Index").as_int();

			if (iIndex < 1 || iIndex >= MAX_STAT_OPTION_INDEX)
			{
				g_Log.MsgBox("[StatOptionSystem] Invalid Stat Option Index : %d , file : %s", iIndex, szFile);
				return false;
			}

			STAT_OPTION* lpOption = &this->m_StatOptions[iClass][iIndex];
			lpOption->StatType = iStatType;

			for (int i = 0; i < MAX_STAT_SPEC_STEPS; i++)
			{
				char szLimit[32];
				char szVal[32];

				sprintf(szLimit, "StatLimit_%d", i + 1);
				sprintf(szVal, "StatVal_%d", i + 1);

				if (strcmp(option.attribute(szLimit).as_string(""), "MAX") == 0)
				{
					lpOption->StatLimit[i] = this->GetMaxStatValue(iStatType);
				}
				else
				{
					lpOption->StatLimit[i] = option.attribute(szLimit).as_int();
				}

				lpOption->StatVal[i] = (float)((double)option.attribute(szVal).as_int() / 100.0);
			}

			iCount++;
		}
	}

	return true;
}

// dump 14049BA50
void CStatSpecialize::ClearUserOption(OBJECTSTRUCT *lpObj)
{
	for (int i = 0; i < MAX_USER_STAT_OPTIONS; i++)
	{
		lpObj->m_PlayerData->m_StatSpecOption[i].Clear();
	}
}

// dump 14049BA80 (CalcCharacter 14058108F): the options of the class (Index 1..19, at most 5) with the multiplier of the step
// of their stat (Strength / Agility / Vitality / Energy / Command with the added stats)
void CStatSpecialize::CalcStatOption(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->Class >= MAX_TYPE_PLAYER)
	{
		return;
	}

	this->ClearUserOption(lpObj);

	WORD wStat[MAX_STAT_SPEC_TYPES];

	for (int i = 0; i < MAX_STAT_SPEC_TYPES; i++)
	{
		wStat[i] = this->GetStatValue(lpObj, i);
	}

	g_Log.Add("[StatOption][CharStatInfo][%s][%s] Str:[%d], Dex:[%d], Vital:[%d], Energy:[%d], LeaderShip:[%d]", lpObj->AccountID, lpObj->Name,
		wStat[0], wStat[1], wStat[2], wStat[3], wStat[4]);

	int iCount = 0;

	for (int i = 1; i < MAX_STAT_OPTION_INDEX - 1 && iCount < MAX_USER_STAT_OPTIONS; i++)
	{
		const STAT_OPTION* lpOption = &this->m_StatOptions[lpObj->Class][i];

		if (lpOption->StatType >= MAX_STAT_SPEC_TYPES)
		{
			continue;
		}

		STAT_USER_OPTION* lpUserOption = &lpObj->m_PlayerData->m_StatSpecOption[iCount];

		lpUserOption->StatOptionID = i;
		lpUserOption->StatOptionPercent = this->GetOptionPercent(lpOption, wStat[lpOption->StatType]);

		g_Log.Add("[StatOption][ApplyStatOpt][%s][%s] StatOptIdx:[%d], PlusPercent:[%.2f]", lpObj->AccountID, lpObj->Name,
			lpUserOption->StatOptionID, (double)lpUserOption->StatOptionPercent);

		iCount++;
	}
}

// dump 14049BDB0: the values of the option StatOptionID when the character has it with a positive multiplier: the part of the
// base value of its CalcCharacter.lua formula from the stats (single valued options leave lpValue2 untouched, it may be NULL)
bool CStatSpecialize::GetOptionValue(LPOBJ lpObj, int StatOptionID, int *lpValue1, int *lpValue2)
{
	*lpValue1 = 0;

	if (lpValue2 != NULL)
	{
		*lpValue2 = 0;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	int iSlot = -1;

	for (int i = 0; i < MAX_USER_STAT_OPTIONS; i++)
	{
		if (lpObj->m_PlayerData->m_StatSpecOption[i].StatOptionID == StatOptionID)
		{
			iSlot = i;
			break;
		}
	}

	if (iSlot == -1)
	{
		return false;
	}

	float fPercent = lpObj->m_PlayerData->m_StatSpecOption[iSlot].StatOptionPercent;

	if (fPercent < 0.0f)
	{
		return false;
	}

	WORD wStat[MAX_STAT_SPEC_TYPES];

	for (int i = 0; i < MAX_STAT_SPEC_TYPES; i++)
	{
		wStat[i] = this->GetStatValue(lpObj, i);
	}

	int iValue2 = 0;

	switch (StatOptionID)
	{
		case STAT_OPTION_INC_ATTACK_POWER:
			this->CalcAttackPower(lpObj, wStat, fPercent, lpValue1, &iValue2);
			break;
		case STAT_OPTION_INC_ATTACK_RATE:
			this->CalcSuccessRate(lpObj, wStat, fPercent, lpValue1, "CalcAttackSuccessRate_PvM", true);
			break;
		case STAT_OPTION_INC_ATTACK_RATE_PVP:
			this->CalcSuccessRate(lpObj, wStat, fPercent, lpValue1, "CalcAttackSuccessRate_PvP", true);
			break;
		case STAT_OPTION_INC_DEFENSE:
			this->CalcDefense(lpObj, wStat, fPercent, lpValue1);
			break;
		case STAT_OPTION_INC_ATTACK_SPEED:
			this->CalcAttackSpeed(lpObj, wStat, fPercent, lpValue1, &iValue2);
			break;
		case STAT_OPTION_INC_DEFENSE_RATE:
			this->CalcSuccessRate(lpObj, wStat, fPercent, lpValue1, "CalcDefenseSuccessRate_PvM", false);
			break;
		case STAT_OPTION_INC_DEFENSE_RATE_PVP:
			this->CalcSuccessRate(lpObj, wStat, fPercent, lpValue1, "CalcDefenseSuccessRate_PvP", false);
			break;
		case STAT_OPTION_INC_LIFE:
			this->CalcLife(lpObj, wStat, fPercent, lpValue1);
			break;
		case STAT_OPTION_INC_MAGIC_DAMAGE:
			this->CalcMagicDamage(lpObj, wStat, fPercent, lpValue1, &iValue2, false);
			break;
		case STAT_OPTION_INC_CURSE_DAMAGE:
			this->CalcMagicDamage(lpObj, wStat, fPercent, lpValue1, &iValue2, true);
			break;
		case STAT_OPTION_INC_MANA:
			this->CalcMana(lpObj, wStat, fPercent, lpValue1);
			break;
		case STAT_OPTION_INC_PET_DAMAGE:
			this->CalcPetDamage(lpObj, wStat, fPercent, lpValue1, &iValue2);
			break;
		default:
			return false;
	}

	if (lpValue2 != NULL)
	{
		*lpValue2 = iValue2;
	}

	return true;
}

// dump 14049D440 (JGGetCharacterInfo, CalcCharacter 140584F53): C1:59:00 with the values of the active options (Index 0..19,
// at most 5)
void CStatSpecialize::SendOptionList(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_STAT_SPEC_OPTION pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x59, 0x00, sizeof(pMsg));

	int iCount = 0;

	for (int i = 0; i < MAX_STAT_OPTION_INDEX - 1; i++)
	{
		int iValue1 = 0;
		int iValue2 = 0;

		if (this->GetOptionValue(lpObj, i, &iValue1, &iValue2) == false)
		{
			continue;
		}

		g_Log.Add("[StatOption][ActOptPlusValue][%s][%s] OptIndx:[%d], Value1:[%d], Value2:[%d]", lpObj->AccountID, lpObj->Name, i, iValue1, iValue2);

		pMsg.m_StatOption[iCount].StatOptionID = i;
		pMsg.m_StatOption[iCount].StatOptionValue1 = iValue1;
		pMsg.m_StatOption[iCount].StatOptionValue2 = iValue2;

		if (++iCount >= MAX_USER_STAT_OPTIONS)
		{
			break;
		}
	}

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 14049BA80 (14049BBDC..14049BD1D): StatVal_1 / StatLimit_1 * stat below the first limit, then linear between the steps
// (from the value of the previous step); MaxStatValue above every limit. A limit of 0 or -1 skips its step
float CStatSpecialize::GetOptionPercent(const STAT_OPTION* lpOption, int iStat)
{
	if (lpOption->StatLimit[0] > 0 && iStat < lpOption->StatLimit[0])
	{
		return lpOption->StatVal[0] / (float)lpOption->StatLimit[0] * (float)iStat;
	}

	for (int i = 1; i < MAX_STAT_SPEC_STEPS; i++)
	{
		if (lpOption->StatLimit[i] > 0 && iStat < lpOption->StatLimit[i])
		{
			return (lpOption->StatVal[i] - lpOption->StatVal[i - 1]) / (float)(lpOption->StatLimit[i] - lpOption->StatLimit[i - 1]) *
				(float)(iStat - lpOption->StatLimit[i - 1]) + lpOption->StatVal[i - 1];
		}
	}

	return this->m_fMaxStatValue;
}

// dump 14049D580: StatType 0..4 with the added stats
int CStatSpecialize::GetStatValue(OBJECTSTRUCT *lpObj, int StatType)
{
	switch (StatType)
	{
		case 0: return lpObj->m_PlayerData->Strength + lpObj->AddStrength;
		case 1: return lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity;
		case 2: return lpObj->m_PlayerData->Vitality + lpObj->AddVitality;
		case 3: return lpObj->m_PlayerData->Energy + lpObj->AddEnergy;
		case 4: return lpObj->Leadership + lpObj->AddLeadership;
	}

	return 0;
}

int CStatSpecialize::GetMaxStatValue(int StatType)
{
	switch (StatType)
	{
		case 0: return g_MaxStrength;
		case 1: return g_MaxAgility;
		case 2: return g_MaxVitality;
		case 3: return g_MaxEnergy;
		case 4: return g_MaxCommand;
	}

	return 0;
}

// dump 14049C0C0 (option 1): <Class>DamageCalc of the class (Lord with the command, the Elf with / without a valid bow), the
// first (min) and third (max) values; the Knight gets no IsSpecialBuff argument here
void CStatSpecialize::CalcAttackPower(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2)
{
	if (lpObj->Class >= MAX_TYPE_PLAYER)
	{
		return;
	}

	int iMin = 0;
	int iMax = 0;
	int iUnused1 = 0;
	int iUnused2 = 0;

	if (lpObj->Class == CLASS_DARKLORD)
	{
		gObjCalCharacter.m_Lua.Generic_Call("LordDamageCalc", "iiiii>iiii", lpStat[0], lpStat[1], lpStat[2], lpStat[3], lpStat[4],
			&iMin, &iUnused1, &iMax, &iUnused2);
	}
	else
	{
		char szFunction[64];

		if (lpObj->Class == CLASS_ELF)
		{
			CItem * Right = &lpObj->pInventory[0];
			CItem * Left = &lpObj->pInventory[1];
			bool bBow = GetItemKindB(Right->m_Type) == ITEM_KIND_B_BOW || GetItemKindB(Right->m_Type) == ITEM_KIND_B_CROSSBOW ||
				GetItemKindB(Left->m_Type) == ITEM_KIND_B_BOW || GetItemKindB(Left->m_Type) == ITEM_KIND_B_CROSSBOW;

			if ((Right->IsItem() == TRUE && Right->m_IsValidItem == false) || (Left->IsItem() == TRUE && Left->m_IsValidItem == false))
			{
				bBow = false;
			}

			strcpy(szFunction, (bBow == true) ? "ElfWithBowDamageCalc" : "ElfWithoutBowDamageCalc");
		}
		else
		{
			sprintf(szFunction, "%sDamageCalc", s_szStatSpecClassName[lpObj->Class]);
		}

		gObjCalCharacter.m_Lua.Generic_Call(szFunction, "iiii>iiii", lpStat[0], lpStat[1], lpStat[2], lpStat[3], &iMin, &iUnused1, &iMax, &iUnused2);
	}

	*lpValue1 = (int)((float)iMin * fPercent);
	*lpValue2 = (int)((float)iMax * fPercent);
}

// dump 14049C6D0 / 14049C790 (options 2 / 3) and 14049C940 / 14049C9F0 (6 / 7): the success rate of CalcCharacter.lua (Class,
// stats, [Command,] NormalLevel, MasterLevel)
void CStatSpecialize::CalcSuccessRate(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1, const char *szFunction, bool bCommand)
{
	int iValue = 0;

	if (bCommand == true)
	{
		gObjCalCharacter.m_Lua.Generic_Call(szFunction, "iiiiiiii>i", lpObj->Class, lpStat[0], lpStat[1], lpStat[2], lpStat[3], lpStat[4],
			lpObj->Level, lpObj->m_PlayerData->MasterLevel, &iValue);
	}
	else
	{
		gObjCalCharacter.m_Lua.Generic_Call(szFunction, "iiiiiii>i", lpObj->Class, lpStat[0], lpStat[1], lpStat[2], lpStat[3],
			lpObj->Level, lpObj->m_PlayerData->MasterLevel, &iValue);
	}

	*lpValue1 = (int)((float)iValue * fPercent);
}

// dump 14049C850 (option 4): CalcDefense (Class, Strength, Dexterity, IsSpecialBuff of the Dark Knight / Gun Crusher)
void CStatSpecialize::CalcDefense(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1)
{
	int iValue = 0;

	gObjCalCharacter.m_Lua.Generic_Call("CalcDefense", "iiii>i", lpObj->Class, lpStat[0], lpStat[1], gObjCalCharacter.IsSpecialBuff(lpObj, true), &iValue);

	*lpValue1 = (int)((float)iValue * fPercent);
}

// dump 14049CAA0 (option 5): CalcAttackSpeed (Class, Dexterity), the attack and the magic speed
void CStatSpecialize::CalcAttackSpeed(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2)
{
	int iAttackSpeed = 0;
	int iMagicSpeed = 0;

	gObjCalCharacter.m_Lua.Generic_Call("CalcAttackSpeed", "ii>ii", lpObj->Class, lpStat[1], &iAttackSpeed, &iMagicSpeed);

	*lpValue1 = (int)((float)iAttackSpeed * fPercent);
	*lpValue2 = (int)((float)iMagicSpeed * fPercent);
}

// dump 14049CB30 (option 8): the base life of the class from the vitality and the level + master level
void CStatSpecialize::CalcLife(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1)
{
	int iLevel = lpObj->m_PlayerData->MasterLevel + lpObj->Level;
	int iVitality = lpStat[2];

	switch (lpObj->Class)
	{
		case CLASS_KNIGHT:
		case CLASS_SLAYER:
		case CLASS_ILLUSIONKNIGHT:
			*lpValue1 = (int)((float)((iVitality + 11) * 3 + iLevel * 2) * fPercent);
			break;
		case CLASS_ELF:
			*lpValue1 = (int)((float)(iVitality * 2 + 39 + iLevel) * fPercent);
			break;
		case CLASS_MAGUMSA:
			*lpValue1 = (int)((float)(iVitality * 2 + 57 + iLevel) * fPercent);
			break;
		case CLASS_DARKLORD:
			*lpValue1 = (int)(((double)(iVitality * 2 - 40) + ((double)(iLevel - 1) * 1.5 + 90.0)) * (double)fPercent);
			break;
		case CLASS_SUMMONER:
		case CLASS_GUNCRUSHER:
			*lpValue1 = (int)((float)(iVitality * 2 + 33 + iLevel) * fPercent);
			break;
		case CLASS_RAGEFIGHTER:
			*lpValue1 = (int)(((double)(iVitality * 2 - 50) + ((double)(iLevel - 1) * 1.3 + 100.0)) * (double)fPercent);
			break;
		case CLASS_GROWLANCER:
			*lpValue1 = (int)((float)(iVitality * 2 + 49 + iLevel) * fPercent);
			break;
		default:
			if (lpObj->Class < MAX_TYPE_PLAYER)
			{
				*lpValue1 = (int)((float)(iVitality * 2 + 29 + iLevel) * fPercent);
			}
			break;
	}
}

// dump 14049CED0 (options 9 / 10): <Class>MagicDamageCalc (Energy); the Summoner gives magic + curse damage (the curse option
// takes the last two values) and the Summoner / Gun Crusher get IsSpecialBuff. The other classes give their magic damage to the
// curse option too
void CStatSpecialize::CalcMagicDamage(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2, bool bCurse)
{
	if (lpObj->Class >= MAX_TYPE_PLAYER)
	{
		return;
	}

	int iValue1 = 0;
	int iValue2 = 0;

	if (lpObj->Class == CLASS_SUMMONER)
	{
		int iUnused1 = 0;
		int iUnused2 = 0;

		if (bCurse == true)
		{
			gObjCalCharacter.m_Lua.Generic_Call("SummonerMagicDamageCalc", "ii>iiii", lpStat[3], gObjCalCharacter.IsSpecialBuff(lpObj, false),
				&iUnused1, &iUnused2, &iValue1, &iValue2);
		}
		else
		{
			gObjCalCharacter.m_Lua.Generic_Call("SummonerMagicDamageCalc", "ii>iiii", lpStat[3], gObjCalCharacter.IsSpecialBuff(lpObj, false),
				&iValue1, &iValue2, &iUnused1, &iUnused2);
		}
	}
	else if (lpObj->Class == CLASS_GUNCRUSHER)
	{
		gObjCalCharacter.m_Lua.Generic_Call("GunCrusherMagicDamageCalc", "ii>ii", lpStat[3], gObjCalCharacter.IsSpecialBuff(lpObj, false), &iValue1, &iValue2);
	}
	else
	{
		char szFunction[64];

		sprintf(szFunction, "%sMagicDamageCalc", s_szStatSpecClassName[lpObj->Class]);
		gObjCalCharacter.m_Lua.Generic_Call(szFunction, "i>ii", lpStat[3], &iValue1, &iValue2);
	}

	*lpValue1 = (int)((float)iValue1 * fPercent);
	*lpValue2 = (int)((float)iValue2 * fPercent);
}

// dump 14049CCA0 (option 11): the base mana of the class from the energy and the level + master level
void CStatSpecialize::CalcMana(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1)
{
	int iLevel = lpObj->m_PlayerData->MasterLevel + lpObj->Level;
	int iEnergy = lpStat[3];

	switch (lpObj->Class)
	{
		case CLASS_KNIGHT:
		case CLASS_SLAYER:
		case CLASS_ILLUSIONKNIGHT:
			*lpValue1 = (int)(((double)(iLevel - 1) * 0.5 + 20.0 + (double)(iEnergy - 10)) * (double)fPercent);
			break;
		case CLASS_ELF:
			*lpValue1 = (int)(((double)(iEnergy - 15) * 1.5 + ((double)(iLevel - 1) * 1.5 + 30.0)) * (double)fPercent);
			break;
		case CLASS_MAGUMSA:
			*lpValue1 = (int)((float)(iEnergy * 2 + 7 + iLevel) * fPercent);
			break;
		case CLASS_DARKLORD:
			*lpValue1 = (int)(((double)(iEnergy - 15) * 1.5 + (double)(iLevel + 39)) * (double)fPercent);
			break;
		case CLASS_SUMMONER:
		case CLASS_GUNCRUSHER:
			*lpValue1 = (int)(((double)(iEnergy - 23) * 1.5 + ((double)(iLevel - 1) * 1.5 + 40.0)) * (double)fPercent);
			break;
		case CLASS_RAGEFIGHTER:
			*lpValue1 = (int)(((double)(iEnergy - 20) * 1.3 + (double)(iLevel + 39)) * (double)fPercent);
			break;
		case CLASS_GROWLANCER:
			*lpValue1 = (int)((float)(iEnergy + 11 + iLevel) * fPercent);
			break;
		default:
			if (lpObj->Class < MAX_TYPE_PLAYER)
			{
				*lpValue1 = (int)((float)((iEnergy + iLevel) * 2 - 2) * fPercent);
			}
			break;
	}
}

// dump 14049D170 (option 12): the Dark Lord spirit (m_btDarkSpiritPos), min and max damage. Dark Raven by DarkSpirit_CalcValues
// (Command, pet level), the divine spirits (20,248..250 / 20,256) as CDarkSpirit::Set: PetItem formulas 26 / 27 capped by 22 and
// DivineSpirit_CalcValues. Local integration: ItemCalc.lua is in g_ConfigRead.m_ItemCalcLua (the dump has one Lua state)
void CStatSpecialize::CalcPetDamage(LPOBJ lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2)
{
	if (lpObj->Class != CLASS_DARKLORD || (BYTE)(lpObj->m_btDarkSpiritPos - 12) > 191)
	{
		return;
	}

	CItem * lpPet = &lpObj->pInventory[lpObj->m_btDarkSpiritPos];

	if (ChaosMixGetPetItemType(lpPet->m_Type) != 0)	// 1406BE960: not a riding pet
	{
		return;
	}

	int iMin = 0;
	int iMax = 0;

	if (gObjGetSpiritPetType(lpPet->m_Type) != SPIRIT_PET_DARK_RAVEN)	// 1406BE9A0
	{
		int iTotalLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
		double dDamageArgs[4] = { (double)lpPet->m_PetItem_Level, (double)iTotalLevel, (double)lpStat[3], (double)lpStat[4] };
		double dValue = 0.0;

		g_FormulaData.GetValue(FORMULA_TYPE_PET_ITEM, 26, dDamageArgs, 4, dValue);	// minimum attack power
		iMin = (int)dValue;
		dValue = 0.0;
		g_FormulaData.GetValue(FORMULA_TYPE_PET_ITEM, 27, dDamageArgs, 4, dValue);	// maximum attack power
		iMax = (int)dValue;
		dValue = 0.0;
		g_FormulaData.GetValue(FORMULA_TYPE_PET_ITEM, 22, NULL, 0, dValue);	// attack power limit

		if (iMin > (int)dValue)
		{
			iMin = (int)dValue;
		}

		if (iMax > (int)dValue)
		{
			iMax = (int)dValue;
		}

		g_ConfigRead.m_ItemCalcLua.Generic_Call("DivineSpirit_CalcValues", "iiiiii>ii", lpStat[4], lpStat[3], lpPet->m_PetItem_Level, iTotalLevel,
			iMin, iMax, &iMin, &iMax);
	}
	else
	{
		g_ConfigRead.m_ItemCalcLua.Generic_Call("DarkSpirit_CalcValues", "ii>ii", lpStat[4], lpPet->m_PetItem_Level, &iMin, &iMax);
	}

	*lpValue1 = (int)((float)iMin * fPercent);
	*lpValue2 = (int)((float)iMax * fPercent);
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

