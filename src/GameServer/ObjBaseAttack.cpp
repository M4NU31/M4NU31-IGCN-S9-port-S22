//////////////////////////////////////////////////////////////////////
// ObjBaseAttack.cpp
#include "stdafx.h"
#include "IceWindValley.h"
#include "ObjBaseAttack.h"
#include "AbilityCard.h"
#include "GameMain.h"
#include "TLog.h"
#include "DevilSquare.h"
#include "BloodCastle.h"
#include "ChaosCastle.h"
#include "IllusionTempleEvent_Renewal.h"
#include "IllusionTempleLeagueEvent.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "LastManStanding.h"
#include "ObjUseSkill.h"
#include "configread.h"
#include "MapAttribute.h"
#include "MasterLevelSkillTreeSystem.h"
#include "CrywolfAltar.h"
#include "CrywolfStatue.h"
#include "ChaosCastleFinal.h"
#include "MuunSystem.h"
#include "FormulaData.h"
#include "ObjCalCharacter.h"
#include "StatSpecialize.h"
#include "HarmonyOptionRenewal.h"

// GS-N 0.99.60T 0x00499B40
//	GS-N	1.00.18	JPN	0x004B5E50	-	Completed

//Review by HermeX
//#include "GameServer.h"

CObjBaseAttack::CObjBaseAttack()
{
	return;
}



CObjBaseAttack::~CObjBaseAttack()
{
	return;
}



BOOL CObjBaseAttack::DecreaseArrow(LPOBJ lpObj)
{
	if ( lpObj->Class == CLASS_ELF && lpObj->Type == OBJ_USER && g_ConfigRead.data.common.joinmuIsDecreaseAllow == true )
	{
		CItem * Right = &lpObj->pInventory[0];
		CItem * Left  = &lpObj->pInventory[1];

		// dump 14057A210: S22 bows and crossbows go in the right hand (ItemKindB 8 / 9, 1406BD760) and the bolts (4,7) or arrows
		// (4,15) in the left one; a quiver (ItemKindB 75, 1406BD790) shoots without ammunition
		if ( GetItemKindB(Right->m_Type) == ITEM_KIND_B_BOW || GetItemKindB(Right->m_Type) == ITEM_KIND_B_CROSSBOW )
		{
			if ( Left->m_Type == ITEMGET(4,7) || Left->m_Type == ITEMGET(4,15) )
			{
				if ( Left->m_Durability < 1.0f )
				{
					return FALSE;
				}

				Left->m_Durability -= 1.0f;
				GSProtocol.GCItemDurSend(lpObj->m_Index, 1, Left->m_Durability, 0);

				if ( Left->m_Durability < 1.0f )
				{
					lpObj->pInventory[1].Clear();
					GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, 1, 0);
				}
			}
			else if ( GetItemKindB(Left->m_Type) != ITEM_KIND_B_QUIVER )
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}



BOOL CObjBaseAttack::CheckAttackArea(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (g_LastManStanding.IsInRoomArea(lpTargetObj->m_Index) == true && g_LastManStanding.GetUserState(lpTargetObj->m_Index) >= LMS_STATE_START_NOTICE)	// dump 14054C720
	{
		return TRUE;
	}

	if ( lpTargetObj->Type == OBJ_USER || lpTargetObj->m_RecallMon >= 0 )
	{
		BYTE attr = MapC[lpTargetObj->MapNumber].GetAttr(lpTargetObj->X, lpTargetObj->Y);

		if ( (attr&1) == 1 )
		{
			return FALSE;
		}
	}

	if ( lpObj->Type == OBJ_USER )
	{
		int iRet = gObjCheckAttackArea(lpObj->m_Index, lpTargetObj->m_Index);

		if ( iRet != 0 )
		{
			g_Log.Add("[%s][%s] Try Attack In Not Attack Area (%s,%d,%d) errortype = %d",
				lpObj->AccountID, lpObj->Name, Lang.GetMap(0,0+lpObj->MapNumber),
				lpObj->X, lpObj->Y, iRet);

			if ( bIsIgnorePacketSpeedHackDetect != FALSE )
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}



BOOL CObjBaseAttack::PkCheck(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
	{
		// S22 PlayerKillSystem.xml MinLevelForPK (9.5: level 6)
		if (lpTargetObj->Level < g_ConfigRead.pk.iMinLevelForPK || lpObj->Level < g_ConfigRead.pk.iMinLevelForPK)
		{
			return FALSE;
		}

		if (gObjGetRelationShip(lpObj, lpTargetObj) == 2) // Rivals
		{
			if (g_ConfigRead.server.IsNonPvP() == FALSE)
			{
				return TRUE;
			}
		}

		if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
		{
			if (lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
			{
				return TRUE;
			}
		}

		if (g_ArcaBattle.IsArcaBattleServer() == TRUE)
		{
			return TRUE;
		}

		if (g_ConfigRead.antihack.EnableAttackBlockInSafeZone == TRUE)
		{
			BYTE btAttr1 = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);
			BYTE btAttr2 = MapC[lpObj->MapNumber].GetAttr(lpTargetObj->X, lpTargetObj->Y);

			if ((btAttr1 & 1) == 1 || (btAttr2 & 1) == 1)
			{
				return FALSE;
			}
		}

		if ( lpObj->m_PlayerData->lpGuild != NULL && lpTargetObj->m_PlayerData->lpGuild != NULL )
		{
			if ( lpObj->m_PlayerData->lpGuild->WarState == 1 && lpTargetObj->m_PlayerData->lpGuild->WarState == 1 )
			{
				if ( lpObj->m_PlayerData->lpGuild->Number == lpTargetObj->m_PlayerData->lpGuild->Number )
				{
					return FALSE;
				}
			}
		}

		if(DG_MAP_RANGE(lpObj->MapNumber) || IMPERIAL_MAP_RANGE(lpObj->MapNumber))
		{
			return false;
		}

		if(IT_MAP_RANGE(lpObj->MapNumber) && IT_MAP_RANGE(lpTargetObj->MapNumber))
		{
			return true;
		}

		if(lpObj->MapNumber == MAP_INDEX_DEVILSQUARE_FINAL)
		{
			return false;
		}

		if (g_LastManStanding.IsOnEventMap(lpObj->m_Index) == true &&
			(g_LastManStanding.IsRegistered(lpObj->m_Index) == true || g_LastManStanding.IsRegistered(lpTargetObj->m_Index) == true) &&
			g_LastManStanding.GetUserState(lpObj->m_Index) != LMS_STATE_BATTLE)	// dump 14057A450
		{
			return false;
		}

		if (g_IceWindValley.IsBattleAlly(lpObj, lpTargetObj) == true)	// dump 14057A450
		{
			return FALSE;
		}
		if ( gObjTargetGuildWarCheck(lpObj, lpTargetObj) == FALSE && lpTargetObj->m_PlayerData->lpGuild != NULL && lpTargetObj->m_PlayerData->lpGuild->WarState != 0)
		{
			if ( lpTargetObj->m_PlayerData->lpGuild->WarType == 1 )
			{
				if ( lpTargetObj->MapNumber != 6 )
				{
					if (!g_ConfigRead.server.IsNonPvP())
					{
						return TRUE;
					}
				}
			}

			if ( CC_MAP_RANGE(lpTargetObj->MapNumber) == FALSE )
			{
				return FALSE;
			}

			if (lpTargetObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
			{
				return FALSE;
			}
		}

		else if ( CC_MAP_RANGE(lpObj->MapNumber) != FALSE )
		{
			if ( g_ChaosCastle.GetCurrentState(g_ChaosCastle.GetChaosCastleIndex(lpObj->MapNumber)) != 2 )
			{
				return FALSE;
			}
		}

		else if (lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
		{
			if (g_ChaosCastleFinal.GetCurrentState() != 2)
			{
				return FALSE;
			}
		}

		else if (g_ConfigRead.server.IsNonPvP() != FALSE)
		{
			return FALSE;
		}

		if( g_MapAttr.GetPvPState(lpObj->MapNumber) == 1 )
		{
			return FALSE;
		}

		if ( DS_MAP_RANGE(lpObj->MapNumber) ) // DEvil
		{
			return FALSE;
		}

		if ( BC_MAP_RANGE(lpObj->MapNumber) )
		{
			return FALSE;
		}

		if ( gObjDuelCheck(lpObj, lpTargetObj) == FALSE )
		{
			if ( gObjDuelCheck(lpTargetObj) )
			{
				return FALSE;
			}
		}
	}
	return true;
}



// S22 IGC.GameServer_R_dump.exe sub_14057A7C0: reviewed instruction by instruction 26/10/2026 (castle guards / Crywolf altars and
// statue, immune master 323, push back 62 / 512, knock back, poison 3 / 379 / 480, 1, 38 / 387, freeze, Ice Arrow)
BOOL CObjBaseAttack::ResistanceCheck(LPOBJ lpObj, LPOBJ lpTargetObj, int skill)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		if (lpTargetObj->Type != OBJ_USER)
		{
			if (lpTargetObj->Class == 277 || lpTargetObj->Class == 283 || lpTargetObj->Class == 288 || lpTargetObj->Class == 278 || lpTargetObj->Class == 215 || lpTargetObj->Class == 216 || lpTargetObj->Class == 217 || lpTargetObj->Class == 218 || lpTargetObj->Class == 219)
			{
				return FALSE;
			}
		}

		if (lpTargetObj->Type != OBJ_USER)
		{
			if (CRYWOLF_ALTAR_CLASS_RANGE(lpTargetObj->Class) != FALSE || CRYWOLF_STATUE_CHECK(lpTargetObj->Class) != FALSE) //HermeX Fix @28/01/2010
			{
				return FALSE;
			}
		}
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		if (lpTargetObj->Class == CLASS_RAGEFIGHTER)
		{
			if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsImmuneRate_Monk > 0.0 && lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsImmuneRate_Monk >= (rand() % 100) && !gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INVISIBLE2))
			{
				GSProtocol.GCMagicAttackNumberSend(lpTargetObj, 323, lpTargetObj->m_Index, 1);
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_INVISIBLE2, 0, 0, 0, 0, 5);
			}
		}

		else
		{
			if (lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsImmuneRate > 0.0 && lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsImmuneRate >= (rand() % 100) && !gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INVISIBLE2))
			{
				GSProtocol.GCMagicAttackNumberSend(lpTargetObj, 323, lpTargetObj->m_Index, 1);
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_INVISIBLE2, 0, 0, 0, 0, 5);
			}
		}
	}

	if ( skill == 62 )
	{
		gObjBackSpring2(lpTargetObj, lpObj, 3);
	}

	if (skill == 512) //Earth Quake Master
	{
		gObjBackSpring2(lpTargetObj, lpObj, 3);
	}

	// dump 14057A92C..14057AA03: only 62 and 512 push back; 516 (9.5) has no branch in S22

	float fValue = 0;

	if (skill == 512)
	{
		for (int i = 0; i < lpObj->m_iMagicSize; i++)
		{
			if (lpObj->Magic[i].IsMagic() == TRUE && lpObj->Magic[i].m_Skill == skill)
			{
				fValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(skill), lpObj->Magic[i].m_Level);
				break;
			}
		}

		if (rand() % 100 < fValue)
		{
			gObjBackSpring(lpTargetObj, lpObj);
		}
	}

	if (skill == 19 
		||skill == 20 
		|| skill == 21 
		|| skill == 22 
		|| skill == 23
		|| skill == 270
		|| skill == 326
		|| skill == 327
		|| skill == 328
		|| skill == 329
		|| skill == 479
		|| skill == 744
		|| skill == 745
		)	// dump 14057AA03: also 744 / 745
	{
		if (gObjUseSkill.m_SkillData.DisableKnightSkillKnockBack == false)	// SkillSettings.ini [SkillInfo] (dump 14057AD43)
		{
			gObjAddMsgSendDelay(lpTargetObj, 2, lpObj->m_Index, 150, 0);
		}
	}
	else if ( skill == 3 || skill == 379 || skill == 480 )	// Poison
	{
		if ( retResistance(lpTargetObj, 2) == 0 )
		{
			gObjAddMsgSendDelay(lpTargetObj, 2, lpObj->m_Index, 150, 0);
			return TRUE;
		}

		return FALSE;
	}

	else if (skill == 1)	// dump 14057AA65: only the skill 1 (the 9.5 384 has no branch in S22)
	{
		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_POISON) == FALSE)
		{
			if (g_ConfigRead.data.common.IsJoinMu == 1)
			{
				if (rand() % 100 < gObjUseSkill.m_SkillData.PoisonSkillSuccessRate)
				{
					lpTargetObj->lpAttackObj = lpObj;
					lpTargetObj->m_SkillNumber = skill;
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, gObjUseSkill.m_SkillData.PoisonPercent, 0, 0, gObjUseSkill.m_SkillData.PoisonSkillTime);

				}
				else
				{
					return FALSE;
				}
			}
			else
			{
				if (retResistance(lpTargetObj, 1) == 0)
				{
					lpTargetObj->lpAttackObj = lpObj;
					lpTargetObj->m_SkillNumber = skill;
					gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, gObjUseSkill.m_SkillData.PoisonPercent, 0, 0, 20);
				}
				else
				{
					return FALSE;
				}
			}
		}
		else
		{
			return FALSE;
		}
	}
	else if (skill == 38 || skill == 387) // Death Poison
	{
		if (g_ConfigRead.data.common.IsJoinMu == 1)
		{
			if (rand() % 100 < gObjUseSkill.m_SkillData.PoisonSkillSuccessRate)
			{
				lpTargetObj->lpAttackObj = lpObj;
				lpTargetObj->m_SkillNumber = skill;
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, gObjUseSkill.m_SkillData.DeathPoisonPercent, 0, 0, gObjUseSkill.m_SkillData.PoisonSkillTime);
			}
			else
			{
				return FALSE;
			}
		}
		else
		{
			if (retResistance(lpTargetObj, 1) == 0)
			{
				lpTargetObj->lpAttackObj = lpObj;
				lpTargetObj->m_SkillNumber = skill;
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_POISON, EFFECTTYPE_POISON_DMG_TICK, gObjUseSkill.m_SkillData.DeathPoisonPercent, 0, 0, 20);
			}
			else
			{
				return FALSE;
			}
		}

		return TRUE;
	}

	else if (skill == 7 || skill == 39 || skill == 389 || skill == 489 || skill == 391)	// dump 14057AB4A..14057AB7A: no 393 / 491 (9.5)
	{
		if ( gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_FREEZE) == FALSE )
		{
			if ( retResistance(lpTargetObj, 0) == 0 )
			{
				lpTargetObj->DelayActionTime = 800;
				lpTargetObj->DelayLevel = 1;
				lpTargetObj->lpAttackObj = lpObj;
				lpTargetObj->m_SkillNumber = skill;
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_FREEZE, EFFECTTYPE_REDUCE_MOVE_SPEED, 0, 0, 0, 10);
			}

			else
			{
				return FALSE;
			}
		}
		else
		{
			return FALSE;
		}
	}

	else if ( skill == 51 || skill == 424 ) // Ice Arrow
	{
		if ( gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_STONE) == FALSE)
		{
			if ( retResistance(lpTargetObj, 0) == 0 )
			{
				lpTargetObj->lpAttackObj = lpObj;
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STONE, 0, 0, 0, 0, gObjUseSkill.m_SkillData.IceArrowTime);
				lpTargetObj->PathCount = 0;
				lpTargetObj->PathStartEnd = 0;
				gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
				return true;
			}
			else
			{
				return FALSE;
			}
		}
		else
		{
			return FALSE;
		}
	}

	return TRUE;
}



// dump 14057BE40: the damage view flag of one hit (RFAttack, from 0) of a skill of HitCount hits: 2 hits 0x20 / 0x10 alternate, 3
// hits 0x10 on every 3rd from the first and 0x20 else, 4 / 5 / 6 hits 0x20 on every 4th / 5th / 6th from the first and 0x10 else;
// none for other counts (the 9.5 picked it by Rage Fighter / Grow Lancer skill)
int CObjBaseAttack::GetHitDamageFlag(BYTE HitIndex, BYTE HitCount)
{
	switch (HitCount)
	{
		case 2:
			return ((HitIndex & 1) == 0) ? 0x20 : 0x10;
		case 3:
			return ((HitIndex % 3) == 0) ? 0x10 : 0x20;
		case 4:
			return ((HitIndex & 3) == 0) ? 0x20 : 0x10;
		case 5:
			return ((HitIndex % 5) == 0) ? 0x20 : 0x10;
		case 6:
			return ((HitIndex % 6) == 0) ? 0x20 : 0x10;
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_14057AD90: reviewed instruction by instruction 26/10/2026. Not reproduced: in an Illusion
// Temple (45..49 / 98..99) in state 2 the dump compares the party numbers also with a non player target (14057ADFA / 14057AE91
// jump to the party check), so two objects without party (-1 == -1) always miss; ours keeps both checks for player targets
BOOL CObjBaseAttack::MissCheck(LPOBJ lpObj, LPOBJ lpTargetObj, int skill, int skillSuccess, int magicsend, BOOL& bAllMiss, BYTE RFAttack, BYTE HitCount)
{
	int iAttackRate = 0;

	__try
	{
		iAttackRate = 0;
		int iDefenseRate = lpTargetObj->m_SuccessfulBlocking;

		BYTE MSBDamage = 0;	// MonsterSetBasse Damage

		if (ITL_MAP_RANGE(lpTargetObj->MapNumber) && lpTargetObj->Type == OBJ_USER)
		{
			if (g_IllusionTempleLeagueEvent.GetIllusionTempleLeagueState(lpTargetObj->MapNumber) == 2)
			{
				if (g_IllusionTempleLeagueEvent.CheckSkillProdection(lpTargetObj->m_nITLIndex, lpTargetObj->MapNumber) == TRUE)
				{
					GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
					return 0;
				}

				if (lpTargetObj->PartyNumber == lpObj->PartyNumber)
				{
					GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
					return 0;
				}
			}
		}

		if (IT_MAP_RANGE(lpTargetObj->MapNumber) && lpTargetObj->Type == OBJ_USER)
		{
			if (g_IT_Event.GetIllusionTempleState(lpTargetObj->MapNumber) == 2)
			{
				if (g_IT_Event.CheckSkillProdection(lpTargetObj->m_nITR_Index, lpTargetObj->MapNumber) == TRUE)
				{
					GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
					return 0;
				}

				if (lpTargetObj->PartyNumber == lpObj->PartyNumber)
				{
					GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
					return 0;
				}
			}
		}

		if ( lpObj->Type == OBJ_USER )	// Miss for Uses
		{
			iAttackRate = lpObj->m_PlayerData->m_AttackRatePvM;
			iAttackRate += iAttackRate * lpObj->m_PlayerData->SetOpImproveSuccessAttackRate / 100;
		}
		else	// Miss for Monsters
		{
			iAttackRate = lpObj->m_AttackRating;
		}

		int iStatValue = 0;

		if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_ATTACK_RATE, &iStatValue, NULL) == true)	// dump 14057AF6D
		{
			iAttackRate += iStatValue;
		}

		if (lpObj->Type == OBJ_USER)
		{
			if (lpObj->Class == CLASS_RAGEFIGHTER)
				iAttackRate += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAttackSuccessRate_Monk;
			else
				iAttackRate += lpObj->m_PlayerData->m_MPSkillOpt.iMpsAttackSuccessRate;

			// dump 14057AFB1..14057AFC5: the harmony renewal attack rate (PlayerData+0x148, m_wHarmonyRenewalEffect[4]); MissCheck
			// is its only reader in the dump
			iAttackRate += lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_ATTACK_RATE];

			iAttackRate = (int)((float)iAttackRate + g_ExtendedOptionSystem.GetValue(lpObj, EXTOPT_ATTACK_SUCCESS_RATE));	// extended option 37 (dump 14057AFCC)

			// dump 14057AFEC..14057B00B: the card attack rate (PlayerData+0x14BEC, m_fAbilityCardOption[11]) is already in
			// m_AttackRatePvM (CAbilityCard::CalcOption), as the card defense rate (+0x14BF0 of the target, dump 14057B00F) is in
			// m_SuccessfulBlocking
		}

		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEX_BOOSTER) == TRUE)	// Dex Booster 395 (dump 14057B035): + FormulaData Character 41
		{
			double dArg = 0.0;
			double dValue = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 41, &dArg, 0, dValue);
			iAttackRate = (int)(dValue + (double)iAttackRate);
		}

		// Blind 144 / Blindness 242 (dump 14057B075 / 14057B0E2): - their % of the attack rate
		static const int s_BlindBuff[2] = { BUFFTYPE_BLIND_2, BUFFTYPE_BLINDNES };

		for (int i = 0; i < 2; i++)
		{
			if (gObjCheckUsedBuffEffect(lpObj, s_BlindBuff[i]) == true)
			{
				int nDecRate = 0;
				gObjGetValueOfBuffIndex(lpObj, s_BlindBuff[i], &nDecRate, 0);

				if (nDecRate > 0)
				{
					iAttackRate -= iAttackRate * nDecRate / 100.0;
				}
			}
		}

		// Evasion 652 (dump 14057AD90): + effect 122 % of the defense rate; the dump checks the buff 214 on the target but reads
		// the value of the attacker (a dump bug, a monster never has it), the value of the target is used
		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_EVASION) == true)
		{
			iDefenseRate += iDefenseRate * gObjGetTotalValueOfEffect(lpTargetObj, EFFECTTYPE_EVASION) / 100;
		}

		if ( iAttackRate < iDefenseRate )
		{
			bAllMiss = TRUE;
		}

		if ( bAllMiss != FALSE )	// When All Miss
		{
			if ( (rand()%100) >= 5 )
			{
				MSBDamage |= this->GetHitDamageFlag(RFAttack, HitCount);	// dump 14057BE40: by the hit and the hit count of the skill

				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MSBDamage, 0);

				if (magicsend != 0 )
				{
					GSProtocol.GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, skillSuccess);
				}

				return FALSE;
			}
		}
		else	// if the is a chance  ot hit the target
		{
			if ( (rand()%iAttackRate) < iDefenseRate)
			{
				MSBDamage |= this->GetHitDamageFlag(RFAttack, HitCount);	// dump 14057BE40: by the hit and the hit count of the skill

				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MSBDamage, 0);

				if (magicsend != 0 )
				{
					GSProtocol.GCMagicAttackNumberSend(lpObj, skill, lpTargetObj->m_Index, skillSuccess);
				}

				return FALSE;
			}
		}
	}
	__except (iAttackRate = 1, 1)
	{
		g_Log.Add("error2: %s's level is 0", lpObj->Name);
		return FALSE;
	}

	return TRUE;
}



// S22 IGC.GameServer_R_dump.exe sub_14057B310: reviewed instruction by instruction 26/10/2026 (PvP rates with the 380 / harmony
// options, extended option 37, stat options 3 / 7, the PvP masters, Evasion, the success formula, Blind, Rage Fighter skills)
BOOL CObjBaseAttack::MissCheckPvP(LPOBJ lpObj , LPOBJ lpTargetObj, int skill, int skillSuccess, int magicsend, BOOL & bAllMiss, BYTE RFAttack, BYTE HitCount)
{
	if (lpObj == NULL)
	{
		return FALSE;
	}

	if (lpTargetObj == NULL)
	{
		return FALSE;
	}

	if (lpTargetObj->Type != OBJ_USER || lpObj->Type != OBJ_USER)
	{
		return FALSE;
	}

	double iAttackRate = 0;
	double iDefenseRate = 0;
	int AttackLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
	int DefenseLevel = lpTargetObj->Level + lpTargetObj->m_PlayerData->MasterLevel;
	int iAttackSuccessRate = 0;

	if (ITL_MAP_RANGE(lpTargetObj->MapNumber) && lpTargetObj->Type == OBJ_USER)
	{
		if (g_IllusionTempleLeagueEvent.GetIllusionTempleLeagueState(lpTargetObj->MapNumber) == 2)
		{
			if (g_IllusionTempleLeagueEvent.CheckSkillProdection(lpTargetObj->m_nITLIndex, lpTargetObj->MapNumber) == TRUE)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return 0;
			}

			if (lpTargetObj->PartyNumber == lpObj->PartyNumber)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return 0;
			}
		}
	}

	if (IT_MAP_RANGE(lpTargetObj->MapNumber) && lpTargetObj->Type == OBJ_USER)
	{
		if (g_IT_Event.GetIllusionTempleState(lpTargetObj->MapNumber) == 2)
		{
			if (g_IT_Event.CheckSkillProdection(lpTargetObj->m_nITR_Index, lpTargetObj->MapNumber) == TRUE)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return 0;
			}

			if (lpTargetObj->PartyNumber == lpObj->PartyNumber)
			{
				GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return 0;
			}
		}
	}

	iAttackRate = lpObj->m_PlayerData->m_AttackRatePvP;
	iDefenseRate = lpTargetObj->m_PlayerData->m_DefenseRatePvP;

	if ( iAttackRate <= 0.0f || iDefenseRate <= 0.0f || AttackLevel <= 0 || lpTargetObj == 0 ) return FALSE;

	iAttackRate += lpObj->m_PlayerData->m_ItemOptionExFor380.OpAddAttackSuccessRatePVP;
	iDefenseRate += lpTargetObj->m_PlayerData->m_ItemOptionExFor380.OpAddDefenseSuccessRatePvP;

	iAttackRate += lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddAttackSuccessRatePVP;
	iDefenseRate += lpTargetObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddDefenseSuccessRatePvP;

	iAttackRate += g_ExtendedOptionSystem.GetValue(lpObj, EXTOPT_ATTACK_SUCCESS_RATE);	// extended option 37 (dump MissCheckPvP 14057B4AF)

	int iStatValue = 0;

	if (g_StatSpec.GetOptionValue(lpObj, STAT_OPTION_INC_ATTACK_RATE_PVP, &iStatValue, NULL) == true)	// dump 14057B4EC
	{
		iAttackRate += iStatValue;
	}

	if (g_StatSpec.GetOptionValue(lpTargetObj, STAT_OPTION_INC_DEFENSE_RATE_PVP, &iStatValue, NULL) == true)	// dump 14057B51D
	{
		iDefenseRate += iStatValue;
	}

	// dump 14057B538..14057B56A: the PvP masters, after the stat options: one field each in S22 (PlayerData+0xAA3C of the attacker,
	// +0xAA40 of the target); ours keeps the Rage Fighter ones apart (_Monk), so each object adds both of its own fields. Defect of
	// the 9.5 code fixed: it picked the _Monk fields of the target by the class of the attacker
	iAttackRate += lpObj->m_PlayerData->m_MPSkillOpt.iMpsPVPAttackDmgRate + lpObj->m_PlayerData->m_MPSkillOpt.iMpsPVPAttackDmgRate_Monk;
	iDefenseRate += lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsPVPBlockingRate + lpTargetObj->m_PlayerData->m_MPSkillOpt.iMpsPVPBlockingRate_Monk;

	// Evasion 652 (dump 14057B56E): + effect 122 % of the defense rate; the dump checks the buff 214 and reads the value on the
	// attacker (a dump bug: the attacker's Evasion would protect its target), the target's ones are used
	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_EVASION) == true)
	{
		iDefenseRate += iDefenseRate * gObjGetTotalValueOfEffect(lpTargetObj, EFFECTTYPE_EVASION) / 100.0;
	}

	float iExpressionA = ( iAttackRate * 10000.0f ) / ( iAttackRate + iDefenseRate );	// #formula
	float iExpressionB = ( AttackLevel * 10000 ) / ( AttackLevel + DefenseLevel );	// #formula

	iExpressionA /= 10000.0f;
	iExpressionB /= 10000.0f;
			
	// dump 14057B59D..14057B607: 100 x A x (SuccessAttackRateOption / 10000) x B (CalcCharacter.ini [ShieldGage] <class>
	// SuccessAttackRateOption = 20000); the option was used without the / 10000, so every PvP hit succeeded
	iAttackSuccessRate = (int)(iExpressionA * 100.0f * (g_ConfigRead.calc.GetSuccessAttackRateOption(lpObj->Class) / 10000.0f) * iExpressionB);
	
	if ( (DefenseLevel - AttackLevel) >= 100 )
	{
		iAttackSuccessRate -= 5;
	}

	else if ( (DefenseLevel - AttackLevel) >= 200 )
	{
		iAttackSuccessRate -= 10;
	}

	else if ( (DefenseLevel - AttackLevel) >= 300 )
	{
		iAttackSuccessRate -= 15;
	}

	// Blind 144 / Blindness 242 (dump 14057B5F6 / 14057B677): - their % of the success rate
	static const int s_BlindBuff[2] = { BUFFTYPE_BLIND_2, BUFFTYPE_BLINDNES };

	for (int i = 0; i < 2; i++)
	{
		if (gObjCheckUsedBuffEffect(lpObj, s_BlindBuff[i]) == true)
		{
			int nDecRate = 0;
			gObjGetValueOfBuffIndex(lpObj, s_BlindBuff[i], &nDecRate, 0);

			if (nDecRate > 0)
			{
				iAttackSuccessRate -= iAttackSuccessRate * nDecRate / 100.0;
			}
		}
	}

	// dump 14057B6D6: Rage Fighter skills 262 / 558 / 562 lose 10 % of the success rate
	if (lpObj->Class == CLASS_RAGEFIGHTER && (skill == 262 || skill == 558 || skill == 562))
	{
		iAttackSuccessRate += iAttackSuccessRate * -10 / 100;
	}

	DWORD dwRate = rand() % 100;

	if ( dwRate > iAttackSuccessRate )
	{
		BYTE MsgDamage = 0;

		MsgDamage |= this->GetHitDamageFlag(RFAttack, HitCount);	// dump 14057BE40: by the hit and the hit count of the skill

		GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MsgDamage, 0);

		if ( g_bShieldComboMissOptionOn == TRUE )
		{
			if ( lpObj->m_PlayerData->comboSkill.ProgressIndex >= 0 )
			{
				g_Log.Add("[Shield] ComboSkill Cancel! [%s][%s]",
					lpObj->AccountID, lpObj->Name);

				lpObj->m_PlayerData->comboSkill.Init();
			}
		}

		return FALSE;
	}

	return TRUE;
}

int  CObjBaseAttack::GetTargetDefense(LPOBJ lpObj, LPOBJ lpTargetObj, int& MsgDamage, int& iOriginTargetDefense)
{
	int targetdefense = lpTargetObj->m_Defense;

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
	{
		targetdefense += lpTargetObj->m_PlayerData->m_ItemOptionExFor380.OpAddDefense / 2;
	}

	int decdef = gObjGetTotalValueOfEffect(lpTargetObj, EFFECTTYPE_DECREASE_DEFENSE);
	targetdefense -= decdef * targetdefense / 100;
	targetdefense -= gObjGetTotalValueOfEffect(lpTargetObj, EFFECTTYPE_CHILLING_DEFENSE_DOWN);	// dump 14057B8B0: Chilling (274) flat value

	// dump 14057B8B7..14057B8F6: an attacker under Demolish (317 / 319 / 320) takes its effect 117 value off the defense
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEMOLISH) == true || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEMOLISH_STRENGTHENER) == true ||
		gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEMOLISH_MASTERY) == true)
	{
		targetdefense -= gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_IGNORE_DEFENSE_RATE);
	}

	if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_ARCA_WATERTOWER) == true)
	{
		int nEffectValue = 0;
		gObjGetValueOfBuffIndex(lpTargetObj, BUFFTYPE_ARCA_WATERTOWER, &nEffectValue, 0);
		targetdefense += nEffectValue;
	}

	int nMuunItemEffectValue = 0;

	if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_INC_DEFENSE, &nMuunItemEffectValue, 0) == TRUE)
	{
		targetdefense += 10 * nMuunItemEffectValue / 20;
	}

	// dump 14057B98C: the Non-PvP defense of the attacked object's Muuns, the attacker as the Muun target
	if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_INC_DEFENSE_NONPVP, &nMuunItemEffectValue, 0, lpObj) == TRUE)
	{
		targetdefense += 10 * nMuunItemEffectValue / 20;
	}
	
	if ( lpTargetObj->m_MonsterSkillElementInfo.m_iSkillElementDefenseTime > 0 )
	{
		targetdefense += lpTargetObj->m_MonsterSkillElementInfo.m_iSkillElementDefense;

		if ( targetdefense <0 )
			targetdefense = 0;

	}

	float percentdamage = 0;

	if ( lpObj->pInventory[7].IsItem() != FALSE )
	{
		percentdamage += lpObj->m_PlayerData->m_WingExcOption.iWingOpIgnoreEnemyDefense;
	}

	if ( gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_MONK_IGNORE_ENEMY_DEFENSE))
	{
		int nEffectValue1 = 0;
		int nEffectValue2 = 0;
		gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_MONK_IGNORE_ENEMY_DEFENSE, &nEffectValue1, &nEffectValue2);

		percentdamage += nEffectValue1;

		if (nEffectValue2 > 0)
		{
			if (rand() % 100 <= 10)
			{
				float nEffectValue = nEffectValue2 * lpTargetObj->m_SuccessfulBlocking / 100.0;
				gObjAddBuffEffect(lpTargetObj, BUFFTYPE_PENETRATE_ARMOR, EFFECTTYPE_DECREASE_DEFENSE, nEffectValue2, EFFECTTYPE_DECREASE_DEFENSE_RATE, nEffectValue, 10);
			}
		}
	}

	if(lpObj->Type == OBJ_USER)
	{
		// dump 14057BAE8..14057BB49 (same fields as the stat window 14058AEC0): set option, then each positive value of the master
		// +0xAA80, masters 371 / 615 (+0xABE0), master 354 (+0xAA88, the mace option the port names iMpsAddSturn) and ability card 58
		percentdamage += lpObj->m_PlayerData->SetOpIgnoreDefense;

		float fMaster[4] = { lpObj->m_PlayerData->m_MPSkillOpt.iMpsIgnoreEnemyDefence,
			lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncIgnoreEnemyBlock + lpObj->m_PlayerData->m_MPSkillOpt.iMpsIncIgnoreEnemyBlock_Monk,
			lpObj->m_PlayerData->m_MPSkillOpt.iMpsAddSturn, g_AbilityCard.GetOptionValue(lpObj, ABILITY_CARD_OPT_IGNORE_DEFENSE_RATE) };

		for (int i = 0; i < 4; i++)
		{
			if (fMaster[i] > 0.0f)
			{
				percentdamage += fMaster[i];
			}
		}
	}

	// Armor Breaker 700 / 701 (dump 14057B820): effect 95 in 1/100 % (stat window 14058AEC0: CCharacterStatInfo::GetIgnoreDefenseRate)
	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BURST) == true || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BURST_STR) == true)
	{
		percentdamage += gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ARMOR_BREAKER) / 100.0;
	}

	if (lpTargetObj->Type == OBJ_USER)
	{
		percentdamage -= lpTargetObj->m_PlayerData->m_Resistance_Perfect;
	}

	// dump 14057BBB6..14057BC07: the defense before the ignore is returned only when the defense is ignored (the caller keeps 0
	// otherwise, so the Muun attack keeps the perfect defense of a non ignored hit)
	if ( percentdamage != 0.0)
	{
		if ( (rand()%100) <= percentdamage)
		{
			iOriginTargetDefense = targetdefense;
			targetdefense = 0;
			MsgDamage = 1;
		}
	}

	// dump 14057BC0A: perfect defense of a player target (Steel Armor 626.., set options 185 / 282, side option 1139, Solid
	// Protection), also when the defense is ignored; CalcCharacter.ini SteelArmorLimitByDefense keeps it under the object defense
	if (lpTargetObj->Type == OBJ_USER)
	{
		float fPerfectDefense = gObjCalCharacter.GetPerfectDefense(lpTargetObj);

		if (fPerfectDefense > 0.0f)
		{
			if (g_ConfigRead.calc.SteelArmorLimitByDefense == true && (float)lpTargetObj->m_Defense < fPerfectDefense)
			{
				fPerfectDefense = (float)lpTargetObj->m_Defense;
			}

			targetdefense = (int)((float)targetdefense + fPerfectDefense);
		}
	}

	return targetdefense;
}





int  CObjBaseAttack::GetPartyMemberCount(LPOBJ lpObj)
{
	LPOBJ lpPartyObj;
	int partynum = lpObj->PartyNumber;

	if ( ObjectMaxRange(partynum) == FALSE )
	{
		return 0;
	}

	int partycount = gParty.m_PartyS[partynum].Count;
	int retcount = 0;

	for ( int n=0;n<MAX_USER_IN_PARTY;n++)
	{
		int memberindex = gParty.m_PartyS[partynum].Number[n];

		if ( memberindex >= 0 )
		{
			lpPartyObj = &gObj[memberindex];

			if ( lpObj->MapNumber == lpPartyObj->MapNumber )
			{
				int dis = gObjCalDistance(lpObj, &gObj[memberindex]);
				
				if ( dis < MAX_PARTY_DISTANCE_EFFECT )
				{
					retcount++;
				}
			}
		}
	}

	return retcount;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

