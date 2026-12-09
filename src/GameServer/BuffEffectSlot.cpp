// BuffEffectSlot.cpp: implementation of the CBuffEffectSlot class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "BlessingBoxEvent.h"
#include "AnniversaryEvent.h"
#include "user.h"
#include "MasterLevelSkillTreeSystem.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "ItemAddOption.h"
#include "ObjCalCharacter.h"
#include "Winutil.h"
#include "zzzitem.h"
#include "ProDef.h"
#include "Protocol.h"
#include "GameMain.h"
#include "NewPVP.h"
#include "GensSystem.h"
#include "ChaosCastle.h"
#include "OfflineLevelling.h"
#include "CharacterStatInfo.h"
#include "configread.h"
#include "MuunSystem.h"
#include "ArcaBattle.h"
#include "ExpManager.h"
#include "BonusEvent.h"
#include "VipSys.h"
#include "MapAttribute.h"
#include "ExtendedOptionSystem.h"
#include "EGSetBonus.h"
#include "SeasonPass.h"
#include "BuffOverride.h"

static bool gObjCanReceiveBuff(LPOBJECTSTRUCT lpObj, int iBuffIndex);	// dump 14030B7A0

CBuffEffectSlot	g_BuffEffectSlot;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CBuffEffectSlot::CBuffEffectSlot()
{

}

CBuffEffectSlot::~CBuffEffectSlot()
{

}

int CBuffEffectSlot::SetEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex, BYTE btEffectType1, BYTE btEffectType2, int iEffectValue1, int iEffectValue2, int iDuration)
{
	LPBUFF_EFFECT_DATE lpBuffData = NULL;
	LPBUFF_EFFECT_DATE lpPrevBuffData = NULL;

	int BuffCount = 0;
	int DebuffCount = 0;
	int iRemovedBuffIndex = 0;

	if(lpObj == NULL)	return -1;

	if(lpObj->Connected < PLAYER_PLAYING)	return -1;

	if(g_BuffScript.CheckVaildBuffEffect(iBuffIndex) == false)	return -1;

	lpBuffData = g_BuffScript.GetBuffData(iBuffIndex);

	if(lpBuffData == NULL)	return -1;

	int i;
	for( i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if( lpObj->m_BuffEffectList[i].BuffIndex != BUFFTYPE_NONE )
		{
			lpPrevBuffData = g_BuffScript.GetBuffData(lpObj->m_BuffEffectList[i].BuffIndex);

			if(lpPrevBuffData == NULL) continue;

			if(lpPrevBuffData->BuffEffectType == lpBuffData->BuffEffectType)
			{
				RemoveEffect(lpObj, lpObj->m_BuffEffectList[i].BuffIndex);
				iRemovedBuffIndex = lpPrevBuffData->BuffIndex;
			}

			if(lpPrevBuffData->BuffType == BUFFEFFECT_TYPE_POSITIVE)
			{
				BuffCount++;
			}
			else if(lpPrevBuffData->BuffType == BUFFEFFECT_TYPE_NEGATIVE)
			{
				DebuffCount++;
			}

			if(i > lpObj->m_BuffEffectCount) break;
		}
	}

	for( i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE)
		{
			lpObj->m_BuffEffectList[i].BuffIndex = iBuffIndex;
			lpObj->m_BuffEffectList[i].EffectCategory = lpBuffData->BuffEffectType;
			lpObj->m_BuffEffectList[i].EffectType1 = btEffectType1;
			lpObj->m_BuffEffectList[i].EffectType2 = btEffectType2;
			lpObj->m_BuffEffectList[i].EffectValue1 = iEffectValue1;
			lpObj->m_BuffEffectList[i].EffectValue2 = iEffectValue2;
			lpObj->m_BuffEffectList[i].EffectDuration = iDuration;
			lpObj->m_BuffEffectList[i].EffectSetTime = GetTickCount64();

			g_BuffEffect.SetBuffEffect(lpObj,btEffectType1,iEffectValue1); //first
			g_BuffEffect.SetBuffEffect(lpObj,btEffectType2,iEffectValue2); //second
			break;
		}
	}

	return iRemovedBuffIndex;
}

bool CBuffEffectSlot::RemoveEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex)
{
	bool bIsRemoveEffect = false;

	if(lpObj == NULL)	return false;
	
	if(lpObj->Connected < PLAYER_PLAYING)	return false;

	if(g_BuffScript.CheckVaildBuffEffect(iBuffIndex) == false)	return false;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(bIsRemoveEffect == true)
		{
			if( (lpObj->m_BuffEffectList[i].BuffIndex != BUFFTYPE_NONE) && (i > 0) )
			{
				memcpy(&lpObj->m_BuffEffectList[i-1],&lpObj->m_BuffEffectList[i],sizeof(lpObj->m_BuffEffectList[i])); //Change the Buff Slot to the removed one...
				memset(&lpObj->m_BuffEffectList[i],0,sizeof(lpObj->m_BuffEffectList[i]));
			}
		}
		
		if(lpObj->m_BuffEffectList[i].BuffIndex == iBuffIndex ) //Will Clear the Effect
		{
			g_BuffEffect.ClearBuffEffect(lpObj,lpObj->m_BuffEffectList[i].EffectType1,lpObj->m_BuffEffectList[i].EffectValue1);
			g_BuffEffect.ClearBuffEffect(lpObj,lpObj->m_BuffEffectList[i].EffectType2,lpObj->m_BuffEffectList[i].EffectValue2);
			memset(&lpObj->m_BuffEffectList[i],0,sizeof(lpObj->m_BuffEffectList[i]));
			bIsRemoveEffect = true;
		}
	}

	return bIsRemoveEffect;
}

bool CBuffEffectSlot::CheckUsedEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex)
{
	if( g_BuffScript.CheckVaildBuffEffect(iBuffIndex) == false )	return false;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == iBuffIndex)	return true;
	}

	return false;
}

void CBuffEffectSlot::RemoveBuffVariable(LPOBJECTSTRUCT lpObj, int iBuffIndex)
{
	switch(iBuffIndex)
	{
	case BUFFTYPE_FREEZE: //56	28	255	255	Ice	1	1	1	Diminui velocidade de mobilidade
		{
			lpObj->DelayActionTime = 0;
			lpObj->DelayLevel = 0;
			lpObj->m_SkillInfo.IceType = 0;
		}
		break;
	}
}

int CBuffEffectSlot::ClearEffect(LPOBJECTSTRUCT lpObj, enum eBuffClearType ClearType)
{
	LPBUFF_EFFECT_DATE lpBuffData = NULL;

	int iRemoveEffectCount = 0;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if( CheckUsedEffect(lpObj,lpObj->m_BuffEffectList[i].BuffIndex) == true )
		{
			lpBuffData = g_BuffScript.GetBuffData(lpObj->m_BuffEffectList[i].BuffIndex); //Get Buff Info

			if(lpBuffData == NULL)	continue;

			if(lpBuffData->ClearType == ClearType)
			{
				if( RemoveEffect(lpObj,lpObj->m_BuffEffectList[i].BuffIndex) == true)
				{
					iRemoveEffectCount++;
					i--;
				}
			}

			if(ClearType == CLEAR_TYPE_LOGOUT)
			{
				if( RemoveEffect(lpObj,lpObj->m_BuffEffectList[i].BuffIndex) == true)
				{
					iRemoveEffectCount++;
					i--;
				}
			}

			if(ClearType == CLEAR_TYPE_DIEREGEN)
			{
				if( RemoveEffect(lpObj,lpObj->m_BuffEffectList[i].BuffIndex) == true)
				{
					iRemoveEffectCount++;
					i--;
				}
			}
		}
	}

	return iRemoveEffectCount;
}

LPBUFF_EFFECT_DATE CBuffEffectSlot::GetEffectData(int iBuffIndex)
{
	LPBUFF_EFFECT_DATE lpBuffData = NULL;

	if(g_BuffScript.CheckVaildBuffEffect(iBuffIndex) == false)	return NULL;
	
	lpBuffData = g_BuffScript.GetBuffData(iBuffIndex);

	return lpBuffData;
}

LPBUFF_EFFECT_DATE CBuffEffectSlot::GetEffectDataFromItemCode(WORD wItemCode)
{
	return g_BuffScript.GetBuffDataFromItemCode(wItemCode);
}

void gObjCheckBuffEffectList(LPOBJECTSTRUCT lpObj)
{
	if(lpObj == NULL)	return;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax())	return;

	if( (lpObj->Type == OBJ_USER && lpObj->Connected >= PLAYER_PLAYING) || lpObj->Type == OBJ_MONSTER) //Connected Users or Monsters General
	{
		for(int i = 0; i < MAX_BUFFEFFECT; i++)
		{
			if(lpObj->m_BuffEffectList[i].EffectDuration == -10)	continue;
			if(lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE)	continue;

			switch(lpObj->m_BuffEffectList[i].BuffIndex)
			{
			case BUFFTYPE_POISON: //55	27	255	255	Poison	1	1	1	Poisoned status of condition
				{
					if((lpObj->m_BuffEffectList[i].EffectDuration % 3) == 0) //Rand type??
					{
						g_BuffEffect.SetActiveBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType1, lpObj->m_BuffEffectList[i].EffectValue1);
						g_BuffEffect.SetActiveBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType2, lpObj->m_BuffEffectList[i].EffectValue2);
					}
				}
				break;
			default:
				{
					g_BuffEffect.SetActiveBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType1, lpObj->m_BuffEffectList[i].EffectValue1);
					g_BuffEffect.SetActiveBuffEffect(lpObj, lpObj->m_BuffEffectList[i].EffectType2, lpObj->m_BuffEffectList[i].EffectValue2);
				}
				break;
			}
			
			lpObj->m_BuffEffectList[i].EffectDuration--;

			if(lpObj->m_BuffEffectList[i].EffectDuration <= 0)
			{
				int iExpiredBuffIndex = lpObj->m_BuffEffectList[i].BuffIndex;

				gObjRemoveBuffEffect(lpObj, iExpiredBuffIndex);

				// dump 140308A18: a buff that changes the character stats recalculates the character when it expires.
				// Defect of the original, fixed: the dump calls CalcCharacter (140308A2B) before gObjRemoveBuffEffect (140308A37),
				// so the recalculation still counted the expiring buff; here it runs after the removal
				if(gObjIsCalcCharacterBuff(iExpiredBuffIndex) == true)
				{
					gObjCalCharacter.CalcCharacter(lpObj->m_Index);
				}
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140308A60 (MonsterAndMsgProc 140654687) + sub_1403072D0: on every 500 ms tick the
// EffectType1 / EffectType2 90 (Bleeding of Blood Howling) of the 48 buff slots give their value as damage, without
// touching the duration (gObjCheckBuffEffectList counts it every second). The Chaos Goblin takes 1 (sub_1403072D0 passes
// 1.0, GiveDamageEffect does the same check)
void gObjCheckBuffEffectTickDamage(LPOBJECTSTRUCT lpObj)
{
	if (lpObj == NULL)
	{
		return;
	}

	if (lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax())
	{
		return;
	}

	if ((lpObj->Type == OBJ_USER && lpObj->Connected >= PLAYER_PLAYING) || lpObj->Type == OBJ_MONSTER)
	{
		for (int i = 0; i < MAX_BUFFEFFECT; i++)
		{
			if (lpObj->m_BuffEffectList[i].EffectType1 == EFFECTTYPE_BLEEDING_DMG_TICK)
			{
				g_BuffEffect.GiveDamageEffect(lpObj, lpObj->m_BuffEffectList[i].EffectValue1);
			}

			if (lpObj->m_BuffEffectList[i].EffectType2 == EFFECTTYPE_BLEEDING_DMG_TICK)
			{
				g_BuffEffect.GiveDamageEffect(lpObj, lpObj->m_BuffEffectList[i].EffectValue2);
			}
		}
	}
}

bool gObjAddBuffEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex)
{
	if(lpObj == NULL)	return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax()) return false;

	int iItemCode = 0;
	LPITEMEFFECT lpItemEffectInfo = NULL;
	LPBUFF_EFFECT_DATE lpBuffData = NULL;

	lpBuffData = g_BuffEffectSlot.GetEffectData(iBuffIndex);

	if(lpBuffData == NULL)	return false;

	if(lpBuffData->BuffType == 1 && lpObj->m_bOffLevel == true && g_OffLevel.m_General.ImmortalToPlayers == true) return false;	// dump 140308B10

	if(lpBuffData->BuffType == 1 && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IMMUNE_II) == TRUE)	// 140308B7A: Immune II leaves only these debuffs
	{
		switch(iBuffIndex)
		{
			case 62: case 63: case 64: case 83: case 84: case 85: case 106: case 107: case 108: case 120: case 187:
				break;
			default:
				return false;
		}
	}

	iItemCode = (lpBuffData->ItemType << 9) + lpBuffData->ItemIndex;

	if(g_ItemAddOption.IsValidEffect(iItemCode) == false)	return false;

	lpItemEffectInfo = g_ItemAddOption.GetItemEffectData(iItemCode);

	int iRemoveBuffIndex = 0;

	iRemoveBuffIndex = g_BuffEffectSlot.SetEffect(lpObj, iBuffIndex, lpItemEffectInfo->wEffectType1, lpItemEffectInfo->wEffectType2, lpItemEffectInfo->iEffectValue1, lpItemEffectInfo->iEffectValue2, lpItemEffectInfo->iEffectValidTime);

	if(iRemoveBuffIndex != -1)
	{
		if(iRemoveBuffIndex > 0)
		{
			GCUseBuffEffect(lpObj, iRemoveBuffIndex, BUFFSTATE_BUFF_NEW, lpItemEffectInfo->wOptionType, 0, 0, 0);
		}
		else lpObj->m_BuffEffectCount++;

		if(gObjIsCalcCharacterBuff(iBuffIndex) == true || gObjIsCalcCharacterBuff(iRemoveBuffIndex) == true)	// 140308C4E
		{
			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
		}

		GCUseBuffEffect(lpObj, iBuffIndex, BUFFSTATE_BUFF_DELETE, lpItemEffectInfo->wOptionType, lpItemEffectInfo->wEffectType1, lpItemEffectInfo->iEffectValidTime, 0);	// value shown 0 (140308C81)

		if(lpObj->Type == OBJ_USER)
		{
			g_SeasonPassMng.MissionProgress(lpObj->m_Index, SEASONPASS_MISSION_USE_BUFF_ITEM, 1);	// 140308CD6: the only count of this mission in S22
		}

		return true;
	}

	return false;
}

// dump 14030B7A0: the bosses below take none of the listed control / stat debuffs, and 55 / 159 / 160 only while their life is
// at least 65% of the maximum (with AddLife)
static bool gObjCanReceiveBuff(LPOBJECTSTRUCT lpObj, int iBuffIndex)
{
	if(lpObj->Type != OBJ_MONSTER)
	{
		return true;
	}

	switch(lpObj->Class)
	{
		case 275: case 295: case 459: case 561: case 673: case 716: case 717: case 733: case 734: case 735: case 746: case 747: case 748:
		case 793: case 794: case 919: case 921: case 922: case 923: case 924:
			break;
		default:
			return true;
	}

	switch(iBuffIndex)
	{
		case 56: case 57: case 61: case 65: case 72: case 86: case 146: case 147: case 178: case 209: case 210: case 239: case 240: case 241:
		case 242:
			return false;
		case 55: case 159: case 160:
			return ((double)lpObj->AddLife + lpObj->MaxLife) * 0.65 <= lpObj->Life;	// 14030B88C
	}

	return true;
}

// dump 14030BA00: buffs of a character stat, CalcCharacter after one is added or replaces another; with Plugins\EGSetBonus.ini
// [LvlBonus] enabled (141296368) the marks 93 / 97 of the EGSetBonus bonuses are not
bool gObjIsCalcCharacterBuff(int iBuffIndex)
{
	if (g_EGSetBonus.IsLvlBonusEnabled() == true && (iBuffIndex == BUFFTYPE_SANTA_PROTECT || iBuffIndex == BUFFTYPE_SANTA_LUCKY))
	{
		return false;
	}

	switch(iBuffIndex)
	{
		case 4: case 5: case 11: case 71: case 81: case 87: case 88: case 97: case 113: case 114:
		case 121: case 129: case 130: case 136: case 139: case 140: case 142: case 143: case 148: case 150: case 152: case 155:
		case 174: case 175: case 176: case 177: case 178: case 179: case 181: case 217: case 219: case 220: case 226: case 246:
		case 294: case 298: case 299: case 301: case 302: case 303: case 324: case 325: case 326: case 327: case 328: case 329:
		case 330: case 331: case 332: case 333: case 334: case 335: case 336:
		case 365: case 366: case 367: case 368: case 369: case 370: case 371: case 372: case 373: case 380: case 381: case 382:
		case 395: case 396: case 397: case 398: case 399: case 402: case 424: case 425: case 427: case 436: case 437:
		case 450: case 451: case 452: case 453: case 454: case 455: case 456: case 457: case 458:	// ours S22IT-001: Contracts / Contract Stones (HP, MP, AG, speed)
			return true;
	}

	return false;
}

// dump 140308D10: no buff the boss refuses (14030B7A0); a debuff neither on an offline-levelling character of ImmortalToPlayers
// nor on Iron Defense (134 / 165); CalcCharacter for the stat buffs (14030BA00); the caster (aCasterIndex, the dump 9th argument)
// gets C1 for some debuffs (GCDebuffEffectSend 140308F25). wViewValue, the dump 8th argument, is the value GCUseBuffEffect shows:
// 0 for almost every caller, the effect value for Obsidian / Demolish / Season Pass and the AG loss for Circle Shield
bool gObjAddBuffEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex, BYTE EffectType1, int EffectValue1, BYTE EffectType2, int EffectValue2, int Duration, int aCasterIndex, WORD wViewValue)
{
	if(lpObj == NULL)	return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax()) return false;

	if(gObjCanReceiveBuff(lpObj, iBuffIndex) == false)	return false;	// 140308D53

	LPBUFF_EFFECT_DATE lpBuffData = NULL;

	lpBuffData = g_BuffEffectSlot.GetEffectData(iBuffIndex);

	if(lpBuffData == NULL)	return false;

	if(lpBuffData->BuffType == 1)	// debuff (140308D71)
	{
		if(lpObj->m_bOffLevel == true && g_OffLevel.m_General.ImmortalToPlayers == true) return false;

		if(gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IRON_DEFENSE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IRON_DEFENSE_STR) == TRUE) return false;
	}

	int iRemoveBuffIndex = 0;

	iRemoveBuffIndex = g_BuffEffectSlot.SetEffect(lpObj, iBuffIndex, EffectType1, EffectType2, EffectValue1, EffectValue2, Duration);

	if(iRemoveBuffIndex != -1)
	{
		if(iRemoveBuffIndex > 0)
		{
			GCUseBuffEffect(lpObj, iRemoveBuffIndex, BUFFSTATE_BUFF_NEW, lpBuffData->BuffEffectType, 0, 0, 0);
		}
		else lpObj->m_BuffEffectCount++;

		if(gObjIsCalcCharacterBuff(iBuffIndex) == true || gObjIsCalcCharacterBuff(iRemoveBuffIndex) == true)	// 140308E35
		{
			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
		}

		GCUseBuffEffect(lpObj, iBuffIndex, BUFFSTATE_BUFF_DELETE, lpBuffData->BuffEffectType, EffectType1, Duration, wViewValue);	// 140308E5B

		if(ObjectMaxRange(aCasterIndex) == true)	// 140308EB5
		{
			switch(iBuffIndex)
			{
				case 55: case 56: case 57: case 61: case 65: case 86: case 146: case 147: case 157: case 158: case 159: case 160: case 178:
				case 184: case 209: case 210: case 227: case 231: case 232: case 233: case 321:
					GSProtocol.GCDebuffEffectSend(&gObj[aCasterIndex], lpObj->m_Index, iBuffIndex);
					break;
			}
		}

		return true;
	}

	return false;
}

bool gObjAddBuffEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex, int Duration)
{
	if(lpObj == NULL)	return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax()) return false;

	if(lpObj->m_bOffLevel == true && g_OffLevel.m_General.ImmortalToPlayers == true) return false;	// dump 1403090F0

	int iItemCode = 0;
	LPITEMEFFECT lpItemEffectInfo = NULL;
	LPBUFF_EFFECT_DATE lpBuffData = NULL;

	lpBuffData = g_BuffEffectSlot.GetEffectData(iBuffIndex);

	if(lpBuffData == NULL)	return false;

	if(lpBuffData->BuffType == 1 && (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IRON_DEFENSE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IRON_DEFENSE_STR) == TRUE))
	{
		return false;	// 140309150: no debuff under Iron Defense
	}

	iItemCode = (lpBuffData->ItemType << 9) + lpBuffData->ItemIndex;

	if(g_ItemAddOption.IsValidEffect(iItemCode) == false)	return false;

	lpItemEffectInfo = g_ItemAddOption.GetItemEffectData(iItemCode);

	int iRemoveBuffIndex = 0;

	iRemoveBuffIndex = g_BuffEffectSlot.SetEffect(lpObj, iBuffIndex, lpItemEffectInfo->wEffectType1, lpItemEffectInfo->wEffectType2, lpItemEffectInfo->iEffectValue1, lpItemEffectInfo->iEffectValue2, Duration);

	if(iRemoveBuffIndex != -1)
	{
		if(iRemoveBuffIndex > 0)
		{
			GCUseBuffEffect(lpObj, iRemoveBuffIndex, BUFFSTATE_BUFF_NEW, lpItemEffectInfo->wOptionType, 0, 0, 0);
		}

		else lpObj->m_BuffEffectCount++;

		if(gObjIsCalcCharacterBuff(iBuffIndex) == true || gObjIsCalcCharacterBuff(iRemoveBuffIndex) == true)	// 14030920E
		{
			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
		}

		GCUseBuffEffect(lpObj, iBuffIndex, BUFFSTATE_BUFF_DELETE, lpItemEffectInfo->wOptionType, lpItemEffectInfo->wEffectType1, Duration, 0);	// value shown 0 (14030923F)

		return true;
	}

	return false;
}

bool gObjAddPeriodBuffEffect(OBJECTSTRUCT *lpObj, _tagPeriodBuffEffectInfo *lpPeriBuff, unsigned int dwDuration)
{
	if(lpObj == NULL)	return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax()) return false;

	LPBUFF_EFFECT_DATE lpBuffData = NULL;

	lpBuffData = g_BuffEffectSlot.GetEffectData(lpPeriBuff->wBuffIndex);

	if(lpBuffData == NULL)	return false;

	int iRemoveBuffIndex = 0;

	iRemoveBuffIndex = g_BuffEffectSlot.SetEffect(lpObj, lpPeriBuff->wBuffIndex, lpPeriBuff->btEffectType1, lpPeriBuff->btEffectType2, lpPeriBuff->wEffectValue1, lpPeriBuff->wEffectValue2, dwDuration);
       
	if(iRemoveBuffIndex != -1)
	{
		if(iRemoveBuffIndex > 0)
		{
			GCUseBuffEffect(lpObj, iRemoveBuffIndex, BUFFSTATE_BUFF_NEW, lpBuffData->BuffEffectType, 0, 0, 0);
		}

		else lpObj->m_BuffEffectCount++;

		gObjCalCharacter.CalcCharacter(lpObj->m_Index);
		GCUseBuffEffect(lpObj, lpPeriBuff->wBuffIndex, BUFFSTATE_BUFF_DELETE, lpBuffData->BuffEffectType, lpPeriBuff->btEffectType1, dwDuration, lpPeriBuff->wEffectValue1);
		return true;
	}

	return false;
}

bool gObjAddBuffEffectForInGameShop(LPOBJECTSTRUCT lpObj, WORD wItemCode, int Duration)
{
	if(lpObj == NULL) return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax()) return false;

	if(Duration <= 0) return false;

	LPBUFF_EFFECT_DATE lpBuffData = NULL;
	LPITEMEFFECT lpItemEffectInfo = NULL;

	lpBuffData = g_BuffEffectSlot.GetEffectDataFromItemCode(wItemCode);

	if (lpBuffData == NULL) return false;

	if (lpBuffData->BuffType == 1 && (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IRON_DEFENSE) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_IRON_DEFENSE_STR) == TRUE))
	{
		return false;	// dump 140309309: no debuff under Iron Defense
	}

	if (g_ItemAddOption.IsValidEffect(wItemCode) == false) return false;

	lpItemEffectInfo = g_ItemAddOption.GetItemEffectData(wItemCode);

	int iRemoveBuffIndex = g_BuffEffectSlot.SetEffect(lpObj, lpBuffData->BuffIndex, lpItemEffectInfo->wEffectType1, lpItemEffectInfo->wEffectType2, lpItemEffectInfo->iEffectValue1, lpItemEffectInfo->iEffectValue2, Duration);

	if(iRemoveBuffIndex == -1)
	{
		return false;
	}

	else if(iRemoveBuffIndex > 0)
	{
		GCUseBuffEffect(lpObj, iRemoveBuffIndex, BUFFSTATE_BUFF_NEW, lpItemEffectInfo->wOptionType, 0, 0, 0);
	}

	else
	{
		lpObj->m_BuffEffectCount++;
	}

	// dump 1403093BB..140309434: debug log of buffs 119, 29..31 and 40..49, then the character is recalculated for every buff and the
	// buff is shown with value 0 (the FA:1A / stat sends of the dump after it are in GCUseBuffEffect here)
	if (lpBuffData->BuffIndex == 119 || (lpBuffData->BuffIndex >= 29 && lpBuffData->BuffIndex <= 31) || (lpBuffData->BuffIndex >= 40 && lpBuffData->BuffIndex <= 49))
	{
		g_Log.Add("[DEBUG][gObjAddBuffEffectForInGameShop][%s][%s] BuffIndex : %d, Duration : %d, RemoveBufIndex: %d", lpObj->AccountID, lpObj->Name,
			lpBuffData->BuffIndex, Duration, iRemoveBuffIndex);
	}

	gObjCalCharacter.CalcCharacter(lpObj->m_Index);
	GCUseBuffEffect(lpObj, lpBuffData->BuffIndex, BUFFSTATE_BUFF_DELETE, lpItemEffectInfo->wOptionType, lpItemEffectInfo->wEffectType1, Duration, 0);
	return true;
}

bool gObjRemoveBuffEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex)
{
	if(lpObj == NULL)	return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax())	return false;

	LPBUFF_EFFECT_DATE lpBuffData = NULL;

	lpBuffData = g_BuffEffectSlot.GetEffectData(iBuffIndex);

	if(lpBuffData == NULL)	return false;

	g_BuffOverride.OnRemoveBuff(lpObj, iBuffIndex);	// dump 1403094D9

	if(g_BuffEffectSlot.RemoveEffect(lpObj, iBuffIndex) == true)
	{
		g_BuffEffectSlot.RemoveBuffVariable(lpObj, iBuffIndex);
		lpObj->m_BuffEffectCount--;
		GCUseBuffEffect(lpObj, iBuffIndex, BUFFSTATE_BUFF_ADD, 0, lpBuffData->BuffEffectType, 0, 0);
		
		if ( iBuffIndex == BUFFTYPE_MONK_INCREASE_HEALTH || iBuffIndex == BUFFTYPE_MONK_INCREASE_HEALTH_STR || iBuffIndex == BUFFTYPE_BLESS ||
			iBuffIndex == BUFFTYPE_ACHERON_FIRE || iBuffIndex == BUFFTYPE_ACHERON_FROST || iBuffIndex == BUFFTYPE_ACHERON_TORNADO ||
			iBuffIndex == BUFFTYPE_ACHERON_BIND || iBuffIndex == BUFFTYPE_ACHERON_DARKNESS )
		{
			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
		}

		return true;
	}

	return false;
}

bool gObjClearBuffEffect(LPOBJECTSTRUCT lpObj, enum eBuffClearType ClearType)
{
	if(lpObj == NULL)	return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax())	return false;

	int iRemoveBuffEffectCount = 0;
	int iBuffIndex = 0;
	
	switch(ClearType)
	{
	case CLEAR_TYPE_CASTLESIEGE:
		{
			for(iBuffIndex = 0; iBuffIndex < MAX_BUFFEFFECT; iBuffIndex++)
			{
				switch(lpObj->m_BuffEffectList[iBuffIndex].BuffIndex)
				{
				case BUFFTYPE_CASTLE_DEFENSE_MARK:
				case BUFFTYPE_CASTLE_ATTACK_MARK:
				case BUFFTYPE_CASTLE_ATTACK_MARK_2:
				case BUFFTYPE_CASTLE_ATTACK_MARK_3:
					{
						if(gObjRemoveBuffEffect(lpObj, lpObj->m_BuffEffectList[iBuffIndex].BuffIndex) == true)
						{
							iRemoveBuffEffectCount++;
							iBuffIndex--;
						}
					}
					break;
				default:
					{
						break;
					}
					break;
				}
			}
		}
		break;
	case CLEAR_TYPE_PCBANG_SEAL_FINISH:
		{
			for(iBuffIndex = 0; iBuffIndex < MAX_BUFFEFFECT; iBuffIndex++)
			{
				switch(lpObj->m_BuffEffectList[iBuffIndex].BuffIndex)
				{
				case BUFFTYPE_PCBANG_POINT_MARK1:
				case BUFFTYPE_PCBANG_POINT_MARK2:
				case BUFFTYPE_PCBANG_POINT_MARK3:
				case BUFFTYPE_PCBANG_POINT_MARK4:
					{
						if(gObjRemoveBuffEffect(lpObj, lpObj->m_BuffEffectList[iBuffIndex].BuffIndex) == true)
						{
							iRemoveBuffEffectCount++;
							iBuffIndex--;
						}
					}
					break;
				default:
					{
						break;
					}
					break;
				}
			}
		}
		break;
	case CLEAR_TYPE_NON_PCS_ITEM_EFFECT:
		{
			for(iBuffIndex = 0; iBuffIndex < MAX_BUFFEFFECT; iBuffIndex++)
			{
				// dump gObjClearBuffEffect 140309766: Common.ini BlessOfLightBuffMode 1 keeps the Bless of Light buffs (period items)
				if(g_ConfigRead.data.common.BlessOfLightBuffMode != 0)
				{
					int iBuff = lpObj->m_BuffEffectList[iBuffIndex].BuffIndex;

					if(iBuff == BUFFTYPE_LIGHT_BLESSING || iBuff == BUFFTYPE_LIGHT_BLESSING_LOW || iBuff == BUFFTYPE_LIGHT_BLESSING_MIDDLE ||
						iBuff == BUFFTYPE_BLESS_OF_LIGHT_GREATER || iBuff == BUFFTYPE_BLESS_OF_LIGHT_MIDDLE_GRADE ||
						iBuff == BUFFTYPE_BLESS_OF_LIGHT_LOW_GRADE || iBuff == BUFFTYPE_PC_ROOM_BLESSING_OF_LIGHT_ADVANCED)
					{
						continue;
					}
				}

				switch(lpObj->m_BuffEffectList[iBuffIndex].BuffIndex)
				{
				case BUFFTYPE_PCBANG_POINT_MARK1:
				case BUFFTYPE_PCBANG_POINT_MARK2:
				case BUFFTYPE_PCBANG_POINT_MARK3:

				case BUFFTYPE_PCS_MARK1:
				case BUFFTYPE_PCS_MARK2:
				case BUFFTYPE_PCS_MARK3:
				case BUFFTYPE_PCS_MARK4:

				case BUFFTYPE_PCS_SCROLL_HASTE:
				case BUFFTYPE_PCS_SCROLL_DEFENSE:
				case BUFFTYPE_PCS_SCROLL_ANGER:
				case BUFFTYPE_PCS_SCROLL_MAGIC:
				case BUFFTYPE_PCS_SCROLL_HEALTH:
				case BUFFTYPE_PCS_SCROLL_MANA:

				case BUFFTYPE_PCS_MEDICINE_STRENGTH:
				case BUFFTYPE_PCS_MEDICINE_DEXTERITY:
				case BUFFTYPE_PCS_MEDICINE_VITALITY:
				case BUFFTYPE_PCS_MEDICINE_ENERGY:
				case BUFFTYPE_PCS_MEDICINE_LEADERSHIP:

				case BUFFTYPE_PCS_MARK5:
				case BUFFTYPE_PCS_MARK6:

				case BUFFTYPE_PCS_SCROLL_CRITICAL:
				case BUFFTYPE_PCS_SCROLL_EXCELLENT:

				case BUFFTYPE_CHARM_GUARDIAN:
				case BUFFTYPE_CHARM_PROTECTITEM:
				case BUFFTYPE_PCS_MARK1_FOR_MASTER:
				case BUFFTYPE_PCS_MARK2_FOR_MASTER:
				case BUFFTYPE_PCBANG_POINT_MARK4:

				case BUFFTYPE_PARTYITEM_EXP:
				case BUFFTYPE_PCS_AG:
				case BUFFTYPE_PCS_SD:
				case BUFFTYPE_PCS_MARK7:
				case BUFFTYPE_HACKTOOL_PENALTY:
				case BUFFTYPE_PCS_MARK8:
				case BUFFTYPE_HAWK_FIGURINE:
				case BUFFTYPE_GOAT_FIGURINE:
				case BUFFTYPE_OAK_CHARM:
				case BUFFTYPE_MAPLE_CHARM:
				case BUFFTYPE_GOLDEN_OAK_CHARM:
				case BUFFTYPE_GOLDEN_MAPLE_CHARM:
				case BUFFTYPE_WORN_HORSESHOE:

				case BUFFTYPE_ARCA_FIRETOWER:
				case BUFFTYPE_ARCA_WATERTOWER:
				case BUFFTYPE_ARCA_EARTHTOWER:
				case BUFFTYPE_ARCA_WINDTOWER:
				case BUFFTYPE_ARCA_DARKNESSTOWER:
				case BUFFTYPE_ARCA_DEATHPENALTY:

				case BUFFTYPE_ASCENSION_MARK1:
				case BUFFTYPE_ASCENSION_MARK2:
				case BUFFTYPE_ASCENSION_MARK3:
				case BUFFTYPE_ASCENSION_SEAL1:
				case BUFFTYPE_ASCENSION_SEAL2:

				case BUFFTYPE_PCS_SCROLL_DEFENSE_MASTER:
				case BUFFTYPE_PCS_SCROLL_WIZARD_MASTER:
				case BUFFTYPE_PCS_SCROLL_HEALTH_MASTER:
				case BUFFTYPE_PCS_SCROLL_MANA_MASTER:
				case BUFFTYPE_PCS_SCROLL_WRATH_MASTER:
				case BUFFTYPE_PCS_SCROLL_RECOVERY_MASTER:
				case BUFFTYPE_PCS_SCROLL_BATTLE_MASTER:
				case BUFFTYPE_PCS_SCROLL_STRENGTH_MASTER:
				case BUFFTYPE_PCS_SCROLL_QUICKNESS_MASTER:

				case BUFFTYPE_USE_MOUNT_UNIRIA:
				case BUFFTYPE_USE_MOUNT_DINORANT:
				case BUFFTYPE_USE_MOUNT_DLHORSE:
				case BUFFTYPE_USE_MOUNT_FENRIR:
					break;
				default:
					{
						if(gObjRemoveBuffEffect(lpObj, lpObj->m_BuffEffectList[iBuffIndex].BuffIndex) == true)
						{
							iRemoveBuffEffectCount++;
							iBuffIndex--;
						}
					}
					break;
				}
			}
		}
		break;
	case CLEAR_TYPE_LOGOUT:
		{
			for(iBuffIndex = 0; iBuffIndex < MAX_BUFFEFFECT; iBuffIndex++)
			{
				if(gObjRemoveBuffEffect(lpObj, lpObj->m_BuffEffectList[iBuffIndex].BuffIndex) == true)
				{
					iRemoveBuffEffectCount++;
					iBuffIndex--;
				}
			}
			lpObj->m_BuffEffectCount = 0;
		}
		break;
	default:
		iRemoveBuffEffectCount = g_BuffEffectSlot.ClearEffect(lpObj, ClearType);
		break;
	}

	if(lpObj->m_BuffEffectCount < 0 || lpObj->m_BuffEffectCount > MAX_BUFFEFFECT)	lpObj->m_BuffEffectCount = 0;
	gObjSendBuffList(lpObj);
	return true;
}

bool gObjCheckUsedBuffEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex)
{
	if(lpObj == NULL)	return false;

	if(lpObj->m_Index < 0 || lpObj->m_Index > g_ConfigRead.server.GetObjectMax())	return false;

	return g_BuffEffectSlot.CheckUsedEffect(lpObj, iBuffIndex);
}

// dump 14030B910 (CItemShop::GCCashInventoryItemUse, CGUseItemRecv): seconds left of the buff that the item gives, -1 when
// the user has none. The vitality seals 13,117..120 are one family: the active one of the four is looked up
int gObjGetItemBuffRemainTime(LPOBJECTSTRUCT lpObj, int iItemCode)
{
	if (lpObj == NULL || lpObj->Connected < PLAYER_PLAYING)
	{
		return -1;
	}

	if (iItemCode >= ITEMGET(13,117) && iItemCode <= ITEMGET(13,120))
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MUBLUE_MINIMUMVITALITY) == true)
		{
			iItemCode = ITEMGET(13,117);
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MUBLUE_LOWVITALITY) == true)
		{
			iItemCode = ITEMGET(13,118);
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MUBLUE_MEDIUMVITALITY) == true)
		{
			iItemCode = ITEMGET(13,119);
		}
		else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MUBLUE_HIGHVITALITY) == true)
		{
			iItemCode = ITEMGET(13,120);
		}
	}

	LPBUFF_EFFECT_DATE lpBuffData = g_BuffEffectSlot.GetEffectDataFromItemCode(iItemCode);	// 140308930

	if (lpBuffData == NULL)
	{
		return -1;
	}

	for (int i = 0; i < MAX_BUFFEFFECT && i <= lpObj->m_BuffEffectCount; i++)
	{
		if (lpObj->m_BuffEffectList[i].BuffIndex == lpBuffData->BuffIndex)
		{
			return lpObj->m_BuffEffectList[i].EffectDuration;
		}
	}

	return -1;
}

// dump 140309A60: removes the oldest debuff, except 108 (exhausted)
void gObjRemoveOneDebuffEffect(LPOBJECTSTRUCT lpObj)
{
	ULONGLONG iTime = 0;
	int iIndex = -1;

	for (int i = 0; i < MAX_BUFFEFFECT && i <= lpObj->m_BuffEffectCount; i++)
	{
		LPBUFF_EFFECT_DATE lpBuffData = g_BuffScript.GetBuffData(lpObj->m_BuffEffectList[i].BuffIndex);

		if (lpBuffData == NULL || lpBuffData->BuffType != BUFFEFFECT_TYPE_NEGATIVE || lpBuffData->BuffIndex == BUFFTYPE_MUBLUE_EXHAUST)
		{
			continue;
		}

		if (iTime == 0 || iTime > lpObj->m_BuffEffectList[i].EffectSetTime)
		{
			iTime = lpObj->m_BuffEffectList[i].EffectSetTime;
			iIndex = i;
		}
	}

	if (iTime != 0)
	{
		gObjRemoveBuffEffect(lpObj, lpObj->m_BuffEffectList[iIndex].BuffIndex);
	}
}

bool gObjChangeBuffValidTime(LPOBJECTSTRUCT lpObj, int iBuffIndex, int iTime)
{
	if(lpObj == NULL)	return false;

	if(lpObj->Connected < PLAYER_PLAYING)	return false;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(i > lpObj->m_BuffEffectCount)	return false;

		if(lpObj->m_BuffEffectList[i].BuffIndex == iBuffIndex)
		{
			lpObj->m_BuffEffectList[i].EffectDuration += iTime;

			if(lpObj->m_BuffEffectList[i].EffectDuration < 0)	gObjRemoveBuffEffect(lpObj, iBuffIndex);
			return true;
		}
	}

	return false;
}

// dump 140309B80 - S22: WORD index + DWORD duration per buff
int gObjMakeViewportState(LPOBJECTSTRUCT lpObj, PMSG_VIEWPORT_BUFF *lpBuffer)
{
	if(lpObj == NULL)	return 0;

	if(lpObj->Connected < PLAYER_PLAYING)	return 0;

	int iBuffCount = 0;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if( iBuffCount >= MAX_BUFFEFFECT || iBuffCount >= lpObj->m_BuffEffectCount)
		{
			break;
		}

		if(lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE)	continue;

		switch(lpObj->m_BuffEffectList[i].BuffIndex)
		{
		case BUFFTYPE_NONE:
			break;
		default:
			lpBuffer[iBuffCount].wBuffIndex = lpObj->m_BuffEffectList[i].BuffIndex;
			lpBuffer[iBuffCount].Pad = 0;
			lpBuffer[iBuffCount].iDuration = lpObj->m_BuffEffectList[i].EffectDuration;
			iBuffCount++;
			break;
		}
	}

	return iBuffCount;
}

bool gObjCheckPowerfulEffect(LPOBJECTSTRUCT lpObj, int iBuffIndex, int EffectValue1, int EffectValue2)
{
	if(lpObj == NULL)	return false;

	if(lpObj->Connected < PLAYER_PLAYING)	return false;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == iBuffIndex)
		{
			if(lpObj->m_BuffEffectList[i].EffectValue1 > EffectValue1)	return true;
			if(lpObj->m_BuffEffectList[i].EffectValue2 > EffectValue2)	return true;
		}
	}

	return false;
}

int gObjGetTotalValueOfEffect(LPOBJECTSTRUCT lpObj, int EffectType)
{
	if(lpObj == NULL)	return 0;

	if(lpObj->Connected < PLAYER_PLAYING)	return 0;

	int iTotalValue = 0;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == BUFFTYPE_NONE)	continue;

		if(lpObj->m_BuffEffectList[i].EffectType1 == EffectType)
		{
			iTotalValue += lpObj->m_BuffEffectList[i].EffectValue1;
		}

		if(lpObj->m_BuffEffectList[i].EffectType2 == EffectType)
		{
			iTotalValue += lpObj->m_BuffEffectList[i].EffectValue2;
		}
	}

	return iTotalValue;
}

bool gObjGetValueOfBuffIndex(LPOBJECTSTRUCT lpObj, int iBuffIndex, int *EffectValue1, int *EffectValue2)
{
	if(lpObj == NULL)	return false;

	if(lpObj->Connected < PLAYER_PLAYING)	return false;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex == iBuffIndex)
		{
			*EffectValue1 = lpObj->m_BuffEffectList[i].EffectValue1;

			if(EffectValue2 != 0)
			{
				*EffectValue2 = lpObj->m_BuffEffectList[i].EffectValue2;
			}

			return true;
		}
	}

	return false;
}

// dump 140309FA0
void GCUseBuffEffect(LPOBJECTSTRUCT lpObj, WORD BuffEffectIndex, BYTE EffectUseOption, WORD OptionType, WORD EffectType, int LeftTime, DWORD EffectValue)
{
	PMSG_USEEFFECTITEM pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, S2C_USE_BUFF_EFFECT, sizeof(PMSG_USEEFFECTITEM));
	pMsg.wBuffIndex = BuffEffectIndex;
	pMsg.byEffectOption = EffectUseOption;
	pMsg.wOptionType = OptionType;
	pMsg.wEffectType = EffectType;
	pMsg.iLeftTime = LeftTime;
	pMsg.wEffectValue = EffectValue;

	int iPetPos = -1;

	if ( IsBuffInvenPet(BuffEffectIndex) != false )
	{
		iPetPos = lpObj->m_btInvenPetPos;
	}

	if ( IsBuffDarkSpirit(BuffEffectIndex) != false )
	{
		iPetPos = lpObj->m_btDarkSpiritPos != 0 ? lpObj->m_btDarkSpiritPos : 1; // 9.5: Dark Raven on the left hand
	}

	if ( IsBuffDarkHorse(BuffEffectIndex) != false )
	{
		iPetPos = lpObj->m_btDarkHorsePos != 0 ? lpObj->m_btDarkHorsePos : lpObj->m_btInvenPetPos;
	}

	if ( IsBuffGuardianPet(BuffEffectIndex) != false )
	{
		iPetPos = lpObj->m_btGuardianPetPos;
	}

	if ( lpObj->Type == OBJ_USER && iPetPos >= 0 && iPetPos < INVENTORY_SIZE )
	{
		ItemByteConvert(pMsg.ItemInfo, lpObj->pInventory[iPetPos]);
	}

	if ( lpObj->Type == OBJ_USER )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}

	if(EffectUseOption == 0) {
		GSProtocol.GCStateInfoSend(lpObj, 1, BuffEffectIndex);
	}
	else GSProtocol.GCStateInfoSend(lpObj, 0, BuffEffectIndex);

	GSProtocol.GCSendAttackSpeed(lpObj->m_Index);

	if ( lpObj->Type == OBJ_USER )
	{
		g_CharacterStatInfo.GCStatInfoSend(lpObj->m_Index);
		g_CharacterStatInfo.GCElementalStatInfoSend(lpObj->m_Index);
		g_CharacterStatInfo.GCCombatPowerSend(lpObj->m_Index);	// dump 14060B3E0
		GCSendExpBonusInfo(lpObj->m_Index);	// dump 140308CE4 / 1403090C5 / 1403095BA: FA:1A after every user buff add / remove
	}

	GSProtocol.GCDisplayBuffeffectPartyMember(lpObj->m_Index);
}

void gObjSendBuffList(LPOBJECTSTRUCT lpObj)
{
	if(lpObj == NULL)	return;

	if(lpObj->Type != OBJ_USER)	return;

	if(lpObj->m_BuffEffectCount <= 0)	return;

	for(int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		if(lpObj->m_BuffEffectList[i].BuffIndex != BUFFTYPE_NONE)
		{
			GSProtocol.GCStateInfoSend(lpObj, 1, lpObj->m_BuffEffectList[i].BuffIndex);
		}
	}
}

BOOL gObjAddBuffEffectWideArea(LPOBJECTSTRUCT lpTargetObj, int nDistance, int& nAffectedCount, int iBuffIndex, BYTE EffectType1, int EffectValue1, BYTE EffectType2, int EffectValue2, int Duration)
{
	if(lpTargetObj == NULL)	return FALSE;

	for(int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		LPOBJECTSTRUCT lpObj = (LPOBJECTSTRUCT)&gObj[i];

		if(lpObj->Type == OBJ_USER && gObjIsConnected(i) != FALSE)
		{
			if(lpObj->MapNumber == lpTargetObj->MapNumber)
			{
				if(gObjCalDistance(lpTargetObj, lpObj) < nDistance)
				{
					gObjAddBuffEffect(lpObj, iBuffIndex, EffectType1, EffectValue1, EffectType2, EffectValue2, Duration);
					nAffectedCount++;
				}
			}
		}
	}
	return TRUE;
}

static bool IsExpSealBlocked(LPOBJ lpObj)
{
	return gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK3) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCBANG_POINT_MARK3) == TRUE;
}

static bool IsEquippedRing(LPOBJ lpObj, int iItemType)
{
	return (lpObj->pInventory[11].m_Type == iItemType && lpObj->pInventory[11].m_Durability > 0.0f) ||
		(lpObj->pInventory[10].m_Type == iItemType && lpObj->pInventory[10].m_Durability > 0.0f);
}

static bool IsEquippedPet(LPOBJ lpObj, int iItemType)
{
	return lpObj->pInventory[8].IsItem() == TRUE && lpObj->pInventory[8].m_Type == iItemType && lpObj->pInventory[8].m_Durability > 0.0f;
}

static bool HasAnyBuff(LPOBJ lpObj, const int * lpBuff, int iCount)
{
	for (int i = 0; i < iCount; i++)
	{
		if (gObjCheckUsedBuffEffect(lpObj, lpBuff[i]) == TRUE)
		{
			return true;
		}
	}

	return false;
}

// dump 14030B1E4 / 14030B3CE: iValue for every party member (not lpObj) in the same map inside ExpSystem.xml PartyExpGainRange
static int GetPartyMemberBuffValue(LPOBJ lpObj, int iValue)
{
	int iTotal = 0;

	if (lpObj->PartyNumber < 0)
	{
		return 0;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iPartyIndex = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

		if (ObjectMaxRange(iPartyIndex) == FALSE)
		{
			continue;
		}

		LPOBJ lpPartyObj = &gObj[iPartyIndex];

		if (lpObj->m_Index == lpPartyObj->m_Index || lpObj->MapNumber != lpPartyObj->MapNumber)
		{
			continue;
		}

		if (gObjCalDistance(lpObj, lpPartyObj) <= g_ExpManager.GetPartyExpGainRange())
		{
			iTotal += iValue;
		}
	}

	return iTotal;
}

// dump 14030A620: S22 exp bonus of the items, buffs and systems. iExp = iExp * nAddExp / 100 * (100 + premium bonus) / 100, with
// the premium bonus of ExpSystem.xml PremiumExpRangeList; the PC bang seals 3 (buffs 42 / 31) cancel the exp of every bonus source
void CheckItemOptForGetExpExRenewal(LPOBJ lpObj, LPOBJ lpTargetObj, UINT64 &iExp, UINT64 iDefaultExp, BOOL bRewardExp)
{
	UINT64 iRetExp = iExp;
	int nAddExp = 100;
	int iValue = 0;
	int iValue2 = 0;

	// panda pet (13,80), brown panda ring (13,77 / 13,166), pink panda ring (13,78): PetSettings.ini
	if (IsEquippedPet(lpObj, ITEMGET(13, 80)) == true)
	{
		if (IsExpSealBlocked(lpObj) == true)
		{
			iRetExp = 0;
		}

		else if (!bRewardExp)
		{
			nAddExp += g_ConfigRead.pet.PandaPetAddExp;
		}
	}

	if (IsEquippedRing(lpObj, ITEMGET(13, 77)) == true || IsEquippedRing(lpObj, ITEMGET(13, 166)) == true)
	{
		if (IsExpSealBlocked(lpObj) == true)
		{
			iRetExp = 0;
		}

		else if (!bRewardExp)
		{
			nAddExp += g_ConfigRead.pet.BrownPandaRingAddExp;
		}
	}

	if (IsEquippedRing(lpObj, ITEMGET(13, 78)) == true)
	{
		if (IsExpSealBlocked(lpObj) == true)
		{
			iRetExp = 0;
		}

		else if (!bRewardExp)
		{
			nAddExp += g_ConfigRead.pet.PinkPandaRingAddExp;
		}
	}

	// elemental monster: +15 only in the maps 91, 92, 95, 96, 100, 101, 110 and 111 (dump 14030A7E3)
	if (lpTargetObj != NULL && lpTargetObj->m_iPentagramMainAttribute > 0)
	{
		switch (lpObj->MapNumber)
		{
			case 91: case 92: case 95: case 96: case 100: case 101: case 110: case 111:
				nAddExp += 15;
				break;
		}
	}

	if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) == TRUE)
	{
		nAddExp = (int)(g_GensSystem.GetBattleZoneExpBonus(lpObj) + (float)nAddExp);
	}

	// exp % of the guild buff, PlayerData+85300 (dump 14030A845; CObjCalCharacter::CalcGuildBuff 14058AAC5)
	if (lpObj->m_PlayerData->m_btGuildBuffExp != 0)
	{
		nAddExp += lpObj->m_PlayerData->m_btGuildBuffExp;
	}

	// seals (dump 14030A859)
	if (IsExpSealBlocked(lpObj) == true)
	{
		iRetExp = 0;
	}

	else
	{
		static const int s_iSeal[] = { BUFFTYPE_PCS_MARK1, BUFFTYPE_PCS_MARK2, BUFFTYPE_PCBANG_POINT_MARK1, BUFFTYPE_PCBANG_POINT_MARK2,
			BUFFTYPE_PCS_MARK5, BUFFTYPE_PCS_MARK1_FOR_MASTER, BUFFTYPE_PCS_MARK2_FOR_MASTER, BUFFTYPE_ASCENSION_SEAL1, BUFFTYPE_ASCENSION_SEAL2 };

		if (HasAnyBuff(lpObj, s_iSeal, _countof(s_iSeal)) == true)
		{
			int iEffectExp = gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_EXPERIENCE);
			bool bMasterSeal = gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK1_FOR_MASTER) == TRUE ||
				gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK2_FOR_MASTER) == TRUE ||
				gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ASCENSION_SEAL2) == TRUE;

			// master seals only for master characters and normal seals only for the others; none for the reward exp
			if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) != bMasterSeal || bRewardExp)
			{
				iEffectExp = 0;
			}

			nAddExp += iEffectExp;
		}
	}

	// blessings of light (dump 14030A987)
	static const int s_iLightBless[] = { BUFFTYPE_LIGHT_BLESSING, BUFFTYPE_LIGHT_BLESSING_LOW, BUFFTYPE_LIGHT_BLESSING_MIDDLE,
		BUFFTYPE_BLESS_OF_LIGHT_GREATER, BUFFTYPE_BLESS_OF_LIGHT_LOW_GRADE, BUFFTYPE_BLESS_OF_LIGHT_MIDDLE_GRADE, BUFFTYPE_WHOLE_PIZZA,
		BUFFTYPE_PC_ROOM_BLESSING_OF_LIGHT_ADVANCED };

	if (HasAnyBuff(lpObj, s_iLightBless, _countof(s_iLightBless)) == true)
	{
		nAddExp += bRewardExp ? 0 : gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_LIGHT_BLESS_EXP);
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WHOLE_PIZZA) == TRUE)
	{
		nAddExp += bRewardExp ? 0 : gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_WHOLE_PIZZA_EXPERIENCE);
	}

	// Blessing of Eunice: majestic characters (1405282B0) of the 5th class (PlayerData+152) only
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESSING_OF_EUNICE) == TRUE)
	{
		bool bMajestic = g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj);	// 1405282B0

		if (bMajestic == true && lpObj->m_PlayerData->ChangeUP >= 4 && !bRewardExp)
		{
			nAddExp += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_EUNICE_EXPERIENCE);
		}
	}

	static const int s_iLunedil[] = { BUFFTYPE_LUNEDIL_S_BLESSING_248, BUFFTYPE_LUNEDIL_S_BLESSING_249, BUFFTYPE_LUNEDIL_S_BLESSING_250,
		BUFFTYPE_LUNEDIL_S_BLESSING_251, BUFFTYPE_LUNEDIL_S_BLESSING_252 };

	if (HasAnyBuff(lpObj, s_iLunedil, _countof(s_iLunedil)) == true)
	{
		nAddExp += bRewardExp ? 0 : gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_LUNEDIL_EXPERIENCE);
	}

	// arca battle tower buffs: ArcaBattle.xml TowerBuffRewardExp (also for the reward exp, as the dump)
	static const int s_iArcaTower[] = { BUFFTYPE_ARCA_FIRETOWER, BUFFTYPE_ARCA_WATERTOWER, BUFFTYPE_ARCA_EARTHTOWER, BUFFTYPE_ARCA_WINDTOWER,
		BUFFTYPE_ARCA_DARKNESSTOWER };

	if (HasAnyBuff(lpObj, s_iArcaTower, _countof(s_iArcaTower)) == true)
	{
		nAddExp += g_ArcaBattle.GetTowerBuffRewardExp();
	}

	// 20th anniversary level buffs 349..364 / 385..394 (dump 14030AB32)
	bool bAnniversary = false;

	for (int i = BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_0; i <= BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_15 && bAnniversary == false; i++)
	{
		bAnniversary = gObjCheckUsedBuffEffect(lpObj, i) == TRUE;
	}

	for (int i = BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_16; i <= BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_25 && bAnniversary == false; i++)
	{
		bAnniversary = gObjCheckUsedBuffEffect(lpObj, i) == TRUE;
	}

	if (bAnniversary == true)
	{
		nAddExp += bRewardExp ? 0 : gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ANNIVERSARY_EXPERIENCE);
	}

	// season pass buff 412: value / 1000
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SEASON_PASS_INCREASE_BASE_EXPERIENCE) == TRUE)
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_SEASON_PASS_INCREASE_BASE_EXPERIENCE, &iValue, NULL);

		if (iValue != 0 && !bRewardExp)
		{
			nAddExp += iValue / 1000;
		}
	}

	// blessing box buff 377 in its maps
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESSING_OF_EXPERIENCE) == TRUE && g_BlessingBoxEvent.IsBuffMap(lpObj->MapNumber) == true)
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_BLESSING_OF_EXPERIENCE, &iValue, NULL);

		if (iValue != 0 && !bRewardExp)
		{
			nAddExp += iValue;
		}
	}

	// ascension marks and the PC room Talisman of Ascension I (buff 237)
	static const int s_iAscension[] = { BUFFTYPE_ASCENSION_MARK1, BUFFTYPE_ASCENSION_MARK2, BUFFTYPE_ASCENSION_MARK3, 237 };

	if (HasAnyBuff(lpObj, s_iAscension, _countof(s_iAscension)) == true)
	{
		nAddExp += bRewardExp ? 0 : gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ASCENSION_MARK_EXP);
	}

	// glory of the gladiator: non master characters in Vulcanus (effect 60)
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_GLORYOFGLADIATOR) == TRUE)
	{
		if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == false && lpObj->MapNumber == MAP_INDEX_VULCAN)
		{
			nAddExp += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_VULCANUS_EXPERIENCE);
		}
	}

	// elite skeleton pet (13,123)
	if (IsEquippedPet(lpObj, ITEMGET(13, 123)) == true)
	{
		if (IsExpSealBlocked(lpObj) == true)
		{
			iRetExp = 0;
		}

		else if (!bRewardExp)
		{
			nAddExp += g_ConfigRead.pet.EliteSkeletonPetAddExp;
		}
	}

	// elite skeleton / panda pet with a transformation ring (13,76 / 13,122 / 13,163..166 / 13,77 / 13,78 / 13,268)
	if (IsEquippedPet(lpObj, ITEMGET(13, 123)) == true || IsEquippedPet(lpObj, ITEMGET(13, 80)) == true)
	{
		static const int s_iRing[] = { ITEMGET(13, 122), ITEMGET(13, 76), ITEMGET(13, 163), ITEMGET(13, 164), ITEMGET(13, 165),
			ITEMGET(13, 77), ITEMGET(13, 78), ITEMGET(13, 166), ITEMGET(13, 268) };
		bool bRing = false;

		for (int i = 0; i < _countof(s_iRing) && bRing == false; i++)
		{
			bRing = IsEquippedRing(lpObj, s_iRing[i]);
		}

		if (bRing == true)
		{
			if (IsExpSealBlocked(lpObj) == true)
			{
				iRetExp = 0;
			}

			else if (!bRewardExp)
			{
				if (IsEquippedRing(lpObj, ITEMGET(13, 77)) == true || IsEquippedRing(lpObj, ITEMGET(13, 78)) == true ||
					IsEquippedRing(lpObj, ITEMGET(13, 166)) == true)
				{
					nAddExp += g_ConfigRead.pet.PetWithPinkPandaRingAddExp;
				}

				else
				{
					nAddExp += g_ConfigRead.pet.PetWithTransformRingAddExp;
				}
			}
		}
	}

	// party exp scroll buff 112: Common.ini PartyExpScrollBaseAddExp + its value for each near party member (no reward check)
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PARTYITEM_EXP) == TRUE)
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_PARTYITEM_EXP, &iValue, NULL);

		nAddExp += g_ConfigRead.data.common.PartyExpScrollBaseAddExp + GetPartyMemberBuffValue(lpObj, iValue);
	}

	// Ferea party buff 247: first value + second value for each near party member
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FEREA_PARTY_EXP_BUFF) == TRUE)
	{
		iValue = 0;
		iValue2 = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_FEREA_PARTY_EXP_BUFF, &iValue, &iValue2);

		nAddExp += iValue + GetPartyMemberBuffValue(lpObj, iValue2);
	}

	// fenrir: [Pet] <Colour>FenrirAddExpPercent
	if (lpObj->m_btInvenPetPos != 0 && lpObj->pInventory[lpObj->m_btInvenPetPos].IsItem() == TRUE &&
		lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13, 37) && lpObj->pInventory[lpObj->m_btInvenPetPos].m_Durability > 0.0f)
	{
		if (IsExpSealBlocked(lpObj) == true)
		{
			iRetExp = 0;
		}

		else if (!bRewardExp && lpObj->pInventory[lpObj->m_btInvenPetPos].IsFenrirAddExp() > 0)
		{
			nAddExp += lpObj->pInventory[lpObj->m_btInvenPetPos].IsFenrirAddExp();
		}
	}

	// muun option 16
	iValue = 0;

	if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, MUUN_INC_EXP, &iValue, NULL) == true)
	{
		nAddExp += bRewardExp ? 0 : iValue;
	}

	// equipped flag (KindA 22): Plugins\FlagItemOption.xml ExpBonus
	short sFlagPos = lpObj->m_PlayerData->m_sEquipFlagPos;

	if (sFlagPos > 0 && sFlagPos < INVENTORY_SIZE && lpObj->pInventory[sFlagPos].IsItem() == TRUE &&
		GetItemKindA(lpObj->pInventory[sFlagPos].m_Type) == 22 && lpObj->pInventory[sFlagPos].IsPeriodItemExpire() == FALSE)
	{
		float fExpBonus = 0.0f;

		if (g_ConfigRead.GetFlagItemExpBonus(lpObj->pInventory[sFlagPos].m_Type, fExpBonus) == true)
		{
			nAddExp = (int)((float)nAddExp + fExpBonus);
		}
	}

	// dump 14030B727: PlayerData+73288 (int, added when > 0) is not ported, it has no writer in the dump (only the reset of CalcCharacter 14057C743)

	// fix: the dump passes nAddExp - 100 to 1403F6F10, which takes 100 again, so the premium range was shifted by 100 (the
	// ExpSystem.xml example, panda pet 150 % -> MinExpPercent 0..50 -> +10 %, never matched)
	int iPremiumExp = 100 + g_ExpManager.GetPremiumExpBonus(nAddExp);

	iExp = (UINT64)((double)((INT64)nAddExp * (INT64)iRetExp) / 100.0 * (double)iPremiumExp / 100.0);
}

// S22 - C2 FA:1A exp breakdown for the client exp tooltip (dump 1400A4410, a method of the empty singleton 0x1410A4A68).
// Sent at the game entry (JGGetCharacterInfo 1403B507E), after every SendPortalCoordinate (gObjMoveGate 14068E1FD, gObjSetState
// 140686E6C, GM moves 14040B9F0 / 1404118FB / 140415C3C), on level up (140668D9E) and master level up (1405280D8), on every
// user buff add / remove (gObjAddBuffEffect / gObjAddPeriodBuffEffect / gObjRemoveBuffEffect 140308CE4..1403095BA), after the
// inventory moves of CGInventoryItemMove (1405D95B6..1405DA812) and to every user when a BonusEvent starts / ends (1404C0929 /
// 1404C09FB).
#pragma pack (1)
struct PMSG_EXP_BONUS_ENTRY	// 24 bytes, 1400A4850 (empty entry: type -1, sub -1, values 0)
{
	BYTE btType;	// +0 bonus source (EXP_BONUS_* below)
	BYTE btPad[3];
	int iSubType;	// +4 Lunedil's Blessing: buff - 248, else -1
	double dValue;	// +8
	double dValue2;	// +16 party scroll / Ferea party buff: the value added for each party member
};
static_assert(sizeof(PMSG_EXP_BONUS_ENTRY) == 24, "PMSG_EXP_BONUS_ENTRY must be 24 bytes");

struct PMSG_EXP_BONUS_INFO	// C2 FA:1A, 0x50 + 24 * count bytes
{
	PWMSG_HEAD2 h;	// +0
	BYTE btCalcType;	// +5 ExpSystem.xml CalcType (dump 0x141415310)
	short sVipType;	// +6 VIP level (1404B65F0), -1 without VIP
	double dStaticExp;	// +8 StaticExp Normal / Master / Majestic by MLExpType
	double dDynamicExp;	// +16 dynamic exp range (1403F6E70)
	double dEventExp;	// +24 ExpSystem.xml EventExp (dump 0x141415340)
	double dVipExp;	// +32 VIP ExpBonus / MasterExpBonus / MajesticExpBonus
	double dBonusEvent;	// +40 BonusEvent ExpMultiplier / MLExpMultiplier / MajesticExpMultiplier
	double dMapBonus;	// +48 MapAttribute ExpBonus / MasterExpBonus / MajesticExpBonus
	double dMiscExp;	// +56 extended option exp (PlayerData+0x12408)
	double dPremiumExp;	// +64 PremiumExpRangeList bonus of the item / buff total
	int iCount;	// +72 entries that follow
	BYTE btPad[4];	// +76 (not written by the dump)
};
static_assert(sizeof(PMSG_EXP_BONUS_INFO) == 0x50, "PMSG_EXP_BONUS_INFO must be 80 bytes");
#pragma pack ()

enum EXP_BONUS_TYPE	// btType of PMSG_EXP_BONUS_ENTRY (1400A4850)
{
	EXP_BONUS_GLADIATOR = 1,	// buff 103, effect 60
	EXP_BONUS_PARTY_SCROLL = 2,	// buff 112: Common.ini PartyExpScrollBaseAddExp, value2 = buff value per party member
	EXP_BONUS_PCS_MARK5 = 3,	// buff 87
	EXP_BONUS_ARCA_TOWER = 4,	// buffs 179..183: ArcaBattle TowerBuffRewardExp
	EXP_BONUS_LUNEDIL = 5,	// buffs 248..252 (sub = buff - 248), effect 103
	EXP_BONUS_GENS_BATTLEZONE = 6,
	EXP_BONUS_ELEMENTAL_MAP = 7,	// maps 91, 92, 95, 96, 100, 101, 110, 111: 15
	EXP_BONUS_FEREA_PARTY = 8,	// buff 247: value, value2 per party member
	EXP_BONUS_SEAL1 = 9,	// buffs 29 / 40
	EXP_BONUS_SEAL1_MASTER = 10,	// buff 101
	EXP_BONUS_ASCENSION_SEAL1 = 11,	// buff 193
	EXP_BONUS_ASCENSION_SEAL2 = 12,	// buff 194
	EXP_BONUS_SEAL2 = 13,	// buffs 30 / 41
	EXP_BONUS_SEAL2_MASTER = 14,	// buff 102
	EXP_BONUS_ANNIVERSARY = 15,	// buffs 349..364 and 385..394 (one entry each), effect 127
	EXP_BONUS_BLESSING_OF_EXP = 16,	// buff 377
	EXP_BONUS_LIGHT_BLESSING = 17,	// effect 88
	EXP_BONUS_ASCENSION_MARK = 18,	// effect 87
	EXP_BONUS_WHOLE_PIZZA = 19,	// effect 128
	EXP_BONUS_PET = 20,	// panda / elite skeleton pet
	EXP_BONUS_RING = 21,	// panda rings
	EXP_BONUS_PET_AND_RING = 22,
	EXP_BONUS_MUUN = 23,	// muun option 16
	EXP_BONUS_FENRIR = 24,
	EXP_BONUS_FLAG = 25,	// FlagItemOption.xml ExpBonus
	EXP_BONUS_SEASON_PASS = 26,	// buff 412: value / 1000
	EXP_BONUS_EUNICE = 27,	// buff 447, effect 155
};

#define MAX_EXP_BONUS_ENTRY	28	// 1400A4410 stack buffer

// dump 1400A4850: the item / buff / system exp bonuses shown in the tooltip (the sources of CheckItemOptForGetExpExRenewal
// 14030A620, without its class / map / reward checks) and their total; lpPremiumExp gets the premium bonus of the total
static int gObjGetExpBonusList(LPOBJ lpObj, PMSG_EXP_BONUS_ENTRY * lpEntry, double * lpPremiumExp)
{
	int iCount = 0;
	double dTotal = 0.0;
	int iValue = 0;
	int iValue2 = 0;

	for (int i = 0; i < MAX_EXP_BONUS_ENTRY; i++)
	{
		lpEntry[i].btType = 0xFF;
		memset(lpEntry[i].btPad, 0, sizeof(lpEntry[i].btPad));
		lpEntry[i].iSubType = -1;
		lpEntry[i].dValue = 0.0;
		lpEntry[i].dValue2 = 0.0;
	}

#define EXP_BONUS_ADD(type, value) { lpEntry[iCount].btType = (type); lpEntry[iCount].dValue = (value); dTotal += lpEntry[iCount].dValue; iCount++; }

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_GLORYOFGLADIATOR) == TRUE)	// 1400A4B86
	{
		EXP_BONUS_ADD(EXP_BONUS_GLADIATOR, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_VULCANUS_EXPERIENCE));
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PARTYITEM_EXP) == TRUE)	// 1400A4BC3: base + value * party member count
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_PARTYITEM_EXP, &iValue, NULL);
		lpEntry[iCount].btType = EXP_BONUS_PARTY_SCROLL;
		lpEntry[iCount].dValue = (double)g_ConfigRead.data.common.PartyExpScrollBaseAddExp;
		lpEntry[iCount].dValue2 = (double)iValue;
		dTotal += lpEntry[iCount].dValue + (double)gParty.GetCount(lpObj->PartyNumber) * lpEntry[iCount].dValue2;
		iCount++;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK5) == TRUE)	// 1400A4C3F
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_PCS_MARK5, &iValue, NULL);
		EXP_BONUS_ADD(EXP_BONUS_PCS_MARK5, (double)iValue);
	}

	static const int s_iArcaTower[] = { BUFFTYPE_ARCA_FIRETOWER, BUFFTYPE_ARCA_WATERTOWER, BUFFTYPE_ARCA_EARTHTOWER, BUFFTYPE_ARCA_WINDTOWER,
		BUFFTYPE_ARCA_DARKNESSTOWER };

	if (HasAnyBuff(lpObj, s_iArcaTower, _countof(s_iArcaTower)) == true)	// 1400A4C7E
	{
		EXP_BONUS_ADD(EXP_BONUS_ARCA_TOWER, (double)g_ArcaBattle.GetTowerBuffRewardExp());
	}

	for (int i = BUFFTYPE_LUNEDIL_S_BLESSING_248; i <= BUFFTYPE_LUNEDIL_S_BLESSING_252; i++)	// 1400A4CEB: the first one found
	{
		if (gObjCheckUsedBuffEffect(lpObj, i) == TRUE)
		{
			lpEntry[iCount].iSubType = i - BUFFTYPE_LUNEDIL_S_BLESSING_248;
			EXP_BONUS_ADD(EXP_BONUS_LUNEDIL, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_LUNEDIL_EXPERIENCE));
			break;
		}
	}

	if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) == TRUE)	// 1400A4D54
	{
		EXP_BONUS_ADD(EXP_BONUS_GENS_BATTLEZONE, (double)g_GensSystem.GetBattleZoneExpBonus(lpObj));
	}

	switch (lpObj->MapNumber)	// 1400A4D86 (no elemental monster here)
	{
		case 91: case 92: case 95: case 96: case 100: case 101: case 110: case 111:
			EXP_BONUS_ADD(EXP_BONUS_ELEMENTAL_MAP, 15.0);
			break;
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_FEREA_PARTY_EXP_BUFF) == TRUE)	// 1400A4DCC: value + value2 * party member count
	{
		iValue = 0;
		iValue2 = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_FEREA_PARTY_EXP_BUFF, &iValue, &iValue2);
		lpEntry[iCount].btType = EXP_BONUS_FEREA_PARTY;
		lpEntry[iCount].dValue = (double)iValue;
		lpEntry[iCount].dValue2 = (double)iValue2;
		dTotal += lpEntry[iCount].dValue + (double)gParty.GetCount(lpObj->PartyNumber) * lpEntry[iCount].dValue2;
		iCount++;
	}

	// seals: buff value of the first one of each group (1400A4E4A / 1400A4F3F)
	int iSealBuff = -1;
	BYTE btSealType = 0;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCBANG_POINT_MARK1) == TRUE) { iSealBuff = BUFFTYPE_PCBANG_POINT_MARK1; btSealType = EXP_BONUS_SEAL1; }
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK1) == TRUE) { iSealBuff = BUFFTYPE_PCS_MARK1; btSealType = EXP_BONUS_SEAL1; }
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK1_FOR_MASTER) == TRUE) { iSealBuff = BUFFTYPE_PCS_MARK1_FOR_MASTER; btSealType = EXP_BONUS_SEAL1_MASTER; }
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ASCENSION_SEAL1) == TRUE) { iSealBuff = BUFFTYPE_ASCENSION_SEAL1; btSealType = EXP_BONUS_ASCENSION_SEAL1; }
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_ASCENSION_SEAL2) == TRUE) { iSealBuff = BUFFTYPE_ASCENSION_SEAL2; btSealType = EXP_BONUS_ASCENSION_SEAL2; }

	if (iSealBuff != -1)
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, iSealBuff, &iValue, NULL);
		EXP_BONUS_ADD(btSealType, (double)iValue);
	}

	iSealBuff = -1;

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCBANG_POINT_MARK2) == TRUE) { iSealBuff = BUFFTYPE_PCBANG_POINT_MARK2; btSealType = EXP_BONUS_SEAL2; }
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK2) == TRUE) { iSealBuff = BUFFTYPE_PCS_MARK2; btSealType = EXP_BONUS_SEAL2; }
	else if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK2_FOR_MASTER) == TRUE) { iSealBuff = BUFFTYPE_PCS_MARK2_FOR_MASTER; btSealType = EXP_BONUS_SEAL2_MASTER; }

	if (iSealBuff != -1)
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, iSealBuff, &iValue, NULL);
		EXP_BONUS_ADD(btSealType, (double)iValue);
	}

	// 20th anniversary level buffs: one entry for each range (1400A4FCB / 1400A501A)
	for (int i = BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_0; i <= BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_15; i++)
	{
		if (gObjCheckUsedBuffEffect(lpObj, i) == TRUE)
		{
			EXP_BONUS_ADD(EXP_BONUS_ANNIVERSARY, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ANNIVERSARY_EXPERIENCE));
			break;
		}
	}

	for (int i = BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_16; i <= BUFFTYPE_20TH_ANNIVERSARY_EVENT_LEVEL_25; i++)
	{
		if (gObjCheckUsedBuffEffect(lpObj, i) == TRUE)
		{
			EXP_BONUS_ADD(EXP_BONUS_ANNIVERSARY, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ANNIVERSARY_EXPERIENCE));
			break;
		}
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SEASON_PASS_INCREASE_BASE_EXPERIENCE) == TRUE)	// 1400A5069: value / 1000 when not 0
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_SEASON_PASS_INCREASE_BASE_EXPERIENCE, &iValue, NULL);

		if (iValue != 0)
		{
			EXP_BONUS_ADD(EXP_BONUS_SEASON_PASS, (double)(iValue / 1000));
		}
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESSING_OF_EXPERIENCE) == TRUE)	// 1400A50C7 (no map check here)
	{
		iValue = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_BLESSING_OF_EXPERIENCE, &iValue, NULL);
		EXP_BONUS_ADD(EXP_BONUS_BLESSING_OF_EXP, (double)iValue);
	}

	static const int s_iLightBless[] = { BUFFTYPE_LIGHT_BLESSING, BUFFTYPE_LIGHT_BLESSING_LOW, BUFFTYPE_LIGHT_BLESSING_MIDDLE,
		BUFFTYPE_BLESS_OF_LIGHT_GREATER, BUFFTYPE_BLESS_OF_LIGHT_LOW_GRADE, BUFFTYPE_BLESS_OF_LIGHT_MIDDLE_GRADE,
		BUFFTYPE_PC_ROOM_BLESSING_OF_LIGHT_ADVANCED };

	if (HasAnyBuff(lpObj, s_iLightBless, _countof(s_iLightBless)) == true)	// 1400A510E
	{
		EXP_BONUS_ADD(EXP_BONUS_LIGHT_BLESSING, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_LIGHT_BLESS_EXP));
	}

	static const int s_iAscension[] = { BUFFTYPE_ASCENSION_MARK1, BUFFTYPE_ASCENSION_MARK2, BUFFTYPE_ASCENSION_MARK3, 237 };

	if (HasAnyBuff(lpObj, s_iAscension, _countof(s_iAscension)) == true)	// 1400A51A2
	{
		EXP_BONUS_ADD(EXP_BONUS_ASCENSION_MARK, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ASCENSION_MARK_EXP));
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_WHOLE_PIZZA) == TRUE)	// 1400A520C
	{
		EXP_BONUS_ADD(EXP_BONUS_WHOLE_PIZZA, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_WHOLE_PIZZA_EXPERIENCE));
	}

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESSING_OF_EUNICE) == TRUE)	// 1400A5249 (no class check here)
	{
		EXP_BONUS_ADD(EXP_BONUS_EUNICE, (double)gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_EUNICE_EXPERIENCE));
	}

	// pet (1400A5286): 0 panda (13,80), 1 elite skeleton (13,123); rings (1400A52E6, slot 11 then 10): 0 transformation rings,
	// 1 brown panda (13,77 / 13,166), 2 pink panda (13,78)
	int iPet = -1;
	int iRing = -1;

	if (IsEquippedPet(lpObj, ITEMGET(13, 80)) == true)
	{
		iPet = 0;
	}
	else if (IsEquippedPet(lpObj, ITEMGET(13, 123)) == true)
	{
		iPet = 1;
	}

	if (lpObj->pInventory[10].IsItem() == TRUE || lpObj->pInventory[11].IsItem() == TRUE)
	{
		static const int s_iTransRing[] = { ITEMGET(13, 122), ITEMGET(13, 76), ITEMGET(13, 163), ITEMGET(13, 164), ITEMGET(13, 165),
			ITEMGET(13, 268) };

		for (int i = 0; i < _countof(s_iTransRing) && iRing == -1; i++)
		{
			if (IsEquippedRing(lpObj, s_iTransRing[i]) == true)
			{
				iRing = 0;
			}
		}

		if (iRing == -1 && (IsEquippedRing(lpObj, ITEMGET(13, 77)) == true || IsEquippedRing(lpObj, ITEMGET(13, 166)) == true))
		{
			iRing = 1;
		}
		else if (iRing == -1 && IsEquippedRing(lpObj, ITEMGET(13, 78)) == true)
		{
			iRing = 2;
		}
	}

	if (iPet != -1 || iRing != -1)	// 1400A5539
	{
		double dValue = 0.0;

		if (iPet != -1)
		{
			dValue = (iPet == 0) ? g_ConfigRead.pet.PandaPetAddExp : g_ConfigRead.pet.EliteSkeletonPetAddExp;

			if (iRing == 0)
			{
				dValue += g_ConfigRead.pet.PetWithTransformRingAddExp;
			}
			else if (iRing == 1 || iRing == 2)
			{
				dValue += (iRing == 1) ? g_ConfigRead.pet.BrownPandaRingAddExp : g_ConfigRead.pet.PinkPandaRingAddExp;
				dValue += g_ConfigRead.pet.PetWithPinkPandaRingAddExp;
			}
		}
		else if (iRing == 1 || iRing == 2)	// a transformation ring alone adds 0
		{
			dValue = (iRing == 1) ? g_ConfigRead.pet.BrownPandaRingAddExp : g_ConfigRead.pet.PinkPandaRingAddExp;
		}

		EXP_BONUS_ADD((iPet != -1) ? ((iRing != -1) ? EXP_BONUS_PET_AND_RING : EXP_BONUS_PET) : EXP_BONUS_RING, dValue);
	}

	iValue = 0;

	if (g_CMuunSystem.GetMuunItemValueOfOptType(lpObj, MUUN_INC_EXP, &iValue, NULL) == true)	// 1400A5688
	{
		EXP_BONUS_ADD(EXP_BONUS_MUUN, (double)iValue);
	}

	if (lpObj->m_btInvenPetPos != 0 && lpObj->pInventory[lpObj->m_btInvenPetPos].IsItem() == TRUE &&	// 1400A56BC
		lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13, 37) && lpObj->pInventory[lpObj->m_btInvenPetPos].m_Durability > 0.0f &&
		lpObj->pInventory[lpObj->m_btInvenPetPos].IsFenrirAddExp() > 0)
	{
		EXP_BONUS_ADD(EXP_BONUS_FENRIR, (double)lpObj->pInventory[lpObj->m_btInvenPetPos].IsFenrirAddExp());
	}

	short sFlagPos = lpObj->m_PlayerData->m_sEquipFlagPos;	// 1400A573A

	if (sFlagPos > 0 && sFlagPos < INVENTORY_SIZE && lpObj->pInventory[sFlagPos].IsItem() == TRUE &&
		GetItemKindA(lpObj->pInventory[sFlagPos].m_Type) == 22 && lpObj->pInventory[sFlagPos].IsPeriodItemExpire() == FALSE)
	{
		float fExpBonus = 0.0f;

		if (g_ConfigRead.GetFlagItemExpBonus(lpObj->pInventory[sFlagPos].m_Type, fExpBonus) == true && fExpBonus > 0.0f)
		{
			EXP_BONUS_ADD(EXP_BONUS_FLAG, (double)fExpBonus);
		}
	}

#undef EXP_BONUS_ADD

	// 1400A57FF: fix as in CheckItemOptForGetExpExRenewal, 1403F6F10 takes the percent with the base 100 (the dump passed the
	// bare total, shifting the premium range by 100)
	*lpPremiumExp = (double)g_ExpManager.GetPremiumExpBonus(100 + (int)dTotal);

	return iCount;
}

// dump 1400A4410
void GCSendExpBonusInfo(int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)	// 1400A4460: Type only
	{
		return;
	}

	BYTE SendBuff[sizeof(PMSG_EXP_BONUS_INFO) + sizeof(PMSG_EXP_BONUS_ENTRY) * MAX_EXP_BONUS_ENTRY];
	PMSG_EXP_BONUS_INFO * lpMsg = (PMSG_EXP_BONUS_INFO *)SendBuff;
	PMSG_EXP_BONUS_ENTRY * lpEntry = (PMSG_EXP_BONUS_ENTRY *)(SendBuff + sizeof(PMSG_EXP_BONUS_INFO));

	memset(SendBuff, 0, sizeof(PMSG_EXP_BONUS_INFO));

	int iMLExpType = EXP_ML_TYPE_NORMAL;

	if (g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj) == true)	// 1400A44B6: majestic
	{
		iMLExpType = EXP_ML_TYPE_MAJESTIC;
		lpMsg->dStaticExp = g_ExpManager.GetStaticMJExp();	// 0x141415338
		lpMsg->dBonusEvent = g_BonusEvent.GetAddMJExp();	// 1404C0B00
		lpMsg->dMapBonus = g_MapAttr.GetMajesticExpBonus(lpObj->MapNumber);	// 1405080D0
	}
	else if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)	// 1400A4590: master
	{
		iMLExpType = EXP_ML_TYPE_MASTER;
		lpMsg->dStaticExp = g_ExpManager.GetStaticMLExp();	// 0x141415330
		lpMsg->dBonusEvent = g_BonusEvent.GetAddMLExp();	// 1404C0AA0
		lpMsg->dMapBonus = g_MapAttr.GetMasterExpBonus(lpObj->MapNumber);	// 140508080
	}
	else
	{
		lpMsg->dStaticExp = g_ExpManager.GetStaticExp();	// 0x141415328
		lpMsg->dBonusEvent = g_BonusEvent.GetAddExp();	// 1404C0A40
		lpMsg->dMapBonus = g_MapAttr.GetExpBonus(lpObj->MapNumber);	// 140508030
	}

	// 1403F6E70 with level + master level, resets, grand resets, MLExpType and the Offline Levelling mode (obj+0xE0D == 2)
	lpMsg->dDynamicExp = g_ExpManager.GetDynamicExp(lpObj->Level + lpObj->m_PlayerData->MasterLevel, lpObj->m_PlayerData->m_iResets,
		lpObj->m_PlayerData->m_iGrandResets, iMLExpType >= EXP_ML_TYPE_MASTER, iMLExpType == EXP_ML_TYPE_MAJESTIC, lpObj->m_bOffLevel);

	// 1404B6790 types 4 / 2 / 0. Fix: the dump multiplies by OffLevelExp (6) only for majestic characters (the master / normal
	// branches drop the product), the monster exp (14066F755 / 14066F824) applies it to all: GetExpBonus shows the applied rate
	lpMsg->dVipExp = g_VipSystem.GetExpBonus(lpObj);
	lpMsg->sVipType = g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType);	// 1404B65F0
	lpMsg->btCalcType = (BYTE)g_ExpManager.GetExpCalcType();	// 0x141415310
	lpMsg->dEventExp = g_ExpManager.GetEventExp();	// 0x141415340
	lpMsg->dMiscExp = (g_ExtendedOptionSystem.IsAnyEnable() == true) ? g_ExtendedOptionSystem.GetValue(lpObj, EXTOPT_EXP) : 0.0f;	// PlayerData+0x12408

	int iCount = gObjGetExpBonusList(lpObj, lpEntry, &lpMsg->dPremiumExp);	// 1400A4794
	lpMsg->iCount = iCount;

	int iSize = sizeof(PMSG_EXP_BONUS_INFO) + sizeof(PMSG_EXP_BONUS_ENTRY) * iCount;
	lpMsg->h.set(SendBuff, 0xFA, 0x1A, iSize);	// 1400A47CD

	IOCP.DataSend(aIndex, SendBuff, iSize);
}

LPPERIOD_BUFF_EFFECT_INFO  CBuffEffectSlot::GetPeriodBuffInfo(WORD wBuffIndex)
{
	return g_BuffScript.GetPeriodBuffInfo( wBuffIndex);
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

