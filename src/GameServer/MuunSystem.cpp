//////////////////////////////////////////////////////////////////////
// MuunSystem.cpp
#include "StdAfx.h"
#include "PersonalStore.h"
#include "GremoryCase.h"
#include "StarterInventory.h"
#include "SeasonPass.h"
#include "protocol.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "winutil.h"
#include "NewPVP.h"
#include "ObjCalCharacter.h"
#include "MuunSystem.h"
#include "configread.h"
#include "gObjMonster.h"
#include "ItemOptionTypeMng.h"
#include "GensSystem.h"
#include "LargeRand.h"
#include "BuffEffectSlot.h"
#include "ImperialGuardian.h"
#include "BattleSoccerManager.h"
#include "AcheronGuardianEvent.h"
#include "ObjAttack.h"
#include "ChaosCastle.h"
#include "ArcaBattle.h"
#include "OfflineLevelling.h"
#include "LastManStanding.h"
#include "VipSys.h"
#include "HarmonyOptionRenewal.h"
#include "LuaPlugin.h"
#include "ObjUseSkill.h"
#include "MapPenalty.h"
#include "DevilSquareNormal.h"

#define MUUN_PERIOD_DATA_SLOTS	(g_ConfigRead.server.GetObjectMaxUser() + 100)	// dump 140553BE4 / 140553F7F: user slots + 100

// dump 140665CD0: a playing user that is not leaving the game (CloseCount -1, obj+0xB), gObjIsConnectedEx on the object
static bool MuunIsPlayingUser(LPOBJ lpObj)
{
	return lpObj->Type == OBJ_USER && lpObj->Connected == PLAYER_PLAYING && lpObj->CloseCount < 0;
}

// dump 14069FA10: the muun of lpObj may hit the player lpTargetObj only when the target's self defense list (obj+0x95C) has lpObj or a
// member of lpObj's party
static bool MuunCanAttackUser(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (ObjectMaxRange(lpObj->m_Index) == false || ObjectMaxRange(lpTargetObj->m_Index) == false)
	{
		return false;
	}

	for (int i = 0; i < MAX_SELF_DEFENSE; i++)
	{
		int iIndex = lpTargetObj->SelfDefense[i];

		if (iIndex < 0)
		{
			continue;
		}

		if (iIndex == lpObj->m_Index || (lpObj->PartyNumber >= 0 && gObj[iIndex].PartyNumber == lpObj->PartyNumber))
		{
			return true;
		}
	}

	return false;
}

CMuunAttack::CMuunAttack()
{

}

CMuunAttack::~CMuunAttack()
{

}

// dump 14054E990: the Non-PvP skills 53 / 54 / 55 stop on a player target; the attack and stun skills (50 / 52 / 53 / 55) need
// a living target at distance 4 or less; the damage absorption skills (51 / 54) go to the owner without the 4E:12 command
void CMuunAttack::SendAttackMsg(int aIndex, int aTargetIndex, int SubCode, int SubCode2)
{
	if (SubCode >= MUUN_ATTACK_SKILL_NONPVP && SubCode <= MUUN_ATTACK_SKILL_2_NONPVP &&
		ObjectMaxRange(aTargetIndex) == true && gObj[aTargetIndex].Type == OBJ_USER)	// 14054E9B8 (the dump reads gObj[-1] for no target)
	{
		g_CMuunSystem.ReSetTarget(&gObj[aIndex], aTargetIndex);
		return;
	}

	if (SubCode == MUUN_ATTACK_SKILL || SubCode == MUUN_ATTACK_SKILL_2 || SubCode == MUUN_ATTACK_SKILL_NONPVP || SubCode == MUUN_ATTACK_SKILL_2_NONPVP)	// 14054E9FF
	{
		if (gObjCalDistance(&gObj[aIndex], &gObj[aTargetIndex]) > 4 || gObj[aTargetIndex].Life <= 0.0)
		{
			g_CMuunSystem.ReSetTarget(&gObj[aIndex], aTargetIndex);
			return;
		}
	}

	if (SubCode == MUUN_DEC_ENEMY_ATTACK_SKILL || SubCode == MUUN_DEC_ENEMY_ATTACK_SKILL_NONPVP)	// 14054EA4D
	{
		aTargetIndex = aIndex;
	}
	else
	{
		PMSG_MUUN_ATTACK_COMMAND pMsg;

		pMsg.Slot = SubCode2;
		pMsg.SkillType = SubCode;
		pMsg.NumberH = HIBYTE(aIndex);
		pMsg.NumberL = LOBYTE(aIndex);
		pMsg.TargetNumberH = HIBYTE(aTargetIndex);
		pMsg.TargetNumberL = LOBYTE(aTargetIndex);

		pMsg.h.set((LPBYTE)&pMsg, 0x4E, 0x12, sizeof(pMsg));

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		GSProtocol.MsgSendV2(&gObj[aIndex], (LPBYTE)&pMsg, pMsg.h.size);
	}

	gObjAddAttackProcMsgSendDelay(&gObj[aIndex], 63, aTargetIndex, 600, SubCode, SubCode2);
}

// dump 14054EB20 (gObjSecondProc 1405543B0 -> 140557220): the skill options 50..55 of the equipped Muuns; the ones with a
// target (50 / 52 / 53 / 55) need one, the damage absorption ones (51 / 54) run without
void CMuunAttack::SkillProc(LPOBJ lpObj)
{
	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		int nOptType = lpObj->m_MuunEffectList[i].nOptType;

		if (lpObj->pMuunInventory[i].m_Durability > 0.0 &&
			lpObj->m_MuunEffectList[i].bOptEnable == true &&
			nOptType >= MUUN_ATTACK_SKILL && nOptType <= MUUN_ATTACK_SKILL_2_NONPVP)
		{
			DWORD dwSkillDelayTime = lpObj->m_MuunEffectList[i].nSkillDelayTime;
			int nTargetIndex = lpObj->m_MuunEffectList[i].nTargetIndex;

			if (nTargetIndex >= 0 || (nOptType != MUUN_ATTACK_SKILL && nOptType != MUUN_ATTACK_SKILL_2 && nOptType != MUUN_ATTACK_SKILL_NONPVP && nOptType != MUUN_ATTACK_SKILL_2_NONPVP))
			{
				if (g_GensSystem.IsPkEnable(lpObj, &gObj[nTargetIndex]) == FALSE)
				{
					return;
				}

				if ((MapC[gObj[nTargetIndex].MapNumber].GetAttr(gObj[nTargetIndex].X, gObj[nTargetIndex].Y) & 1) == 1)
				{
					g_CMuunSystem.ReSetTarget(lpObj, nTargetIndex);
					return;
				}

				if ((MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) == 1)
				{
					g_CMuunSystem.ReSetTarget(lpObj, nTargetIndex);
					return;
				}

				if (lpObj->pMuunInventory[i].IsMuunItemPeriodExpire() == FALSE && lpObj->m_MuunEffectList[i].nAddOptType == 3)
				{
					dwSkillDelayTime /= lpObj->m_MuunEffectList[i].nAddOptValue;
				}

				if (GetTickCount() - lpObj->m_MuunEffectList[i].nTickTime > dwSkillDelayTime)
				{
					lpObj->m_MuunEffectList[i].nTickTime = GetTickCount();
					this->SendAttackMsg(lpObj->m_Index, nTargetIndex, lpObj->m_MuunEffectList[i].nOptType, i);
				}
			}
		}
	}
}

bool CMuunAttack::DamageAbsorb(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf *lpMagic, int SubCode2)
{
	lpObj->m_MuunEffectList[SubCode2].bSkillUsed = false;
	return true;
}

// dump 14054EE90: only for a playing owner; a player target outside the self defense of the owner (or the owner's party) drops the muun target
bool CMuunAttack::Stun(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf *lpMagic, int SubCode2)
{
	if (MuunIsPlayingUser(lpObj) == false)	// 14054EEAA
	{
		return false;
	}

	if (lpTargetObj->Type == OBJ_USER && MuunCanAttackUser(lpObj, lpTargetObj) == false)	// 14054EEBE
	{
		g_CMuunSystem.ReSetTarget(lpObj, lpTargetObj->m_Index);
		return false;
	}

	int iValue = lpObj->m_MuunEffectList[SubCode2].nOptValue;
	int iStunRate = iValue;

	if (lpTargetObj->Type == OBJ_USER)
	{
		iStunRate -= lpTargetObj->m_PlayerData->m_Resistance_Stun;
	}

	if (GetLargeRand() % 1000000 <= iStunRate)
	{
		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2, lpObj->m_Index);	// the owner as the caster (dump 14054EF60)
		gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
	}

	return true;
}

bool CMuunAttack::Attack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf *lpMagic, int SubCode2)
{
	int skillSuccess = 0;
	LPOBJ lpCallObj;
	LPOBJ lpCallTargetObj;
	int MsgDamage = 0;
	int ManaChange = 0;
	int iTempShieldDamage = 0;
	int iTotalShieldDamage = 0;

	if ((lpObj->Authority & 2) == 2 || (lpTargetObj->Authority & 2) == 2) //s4 add-on
	{
		return FALSE;
	}

	if ((lpObj->Authority & 32) == 32 || (lpTargetObj->Authority & 32) == 32) //s4 add-on
	{
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == TRUE)
		{
			return FALSE;
		}

		if (gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INVISABLE) == TRUE)
		{
			return FALSE;
		}
	}

	if ( lpObj->MapNumber != lpTargetObj->MapNumber )
	{
		return FALSE;
	}

	if ( lpTargetObj->m_btIsTrap == 1 )	// IsTrap (dump CMuunAttack::Attack 14054EF90)
	{
		return FALSE;
	}

	if( lpTargetObj->m_bOffLevel == true && g_OffLevel.m_General.ImmortalToPlayers == true)	// the muun of a player
	{
		return FALSE;
	}

	if ( g_ExtendedOptionSystem.IsTotalInvincible(lpTargetObj) == true )	// extended option 48 (dump 14054F0A8)
	{
		return FALSE;
	}

	if ( IMPERIAL_MAP_RANGE(lpObj->MapNumber) == TRUE && g_ImperialGuardian.IsAttackAbleMonster(lpTargetObj->m_Index) == false )
	{
		return FALSE;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		if (g_Crywolf.GetCrywolfState() == 3 || g_Crywolf.GetCrywolfState() == 5)
		{
			if (CRYWOLF_MAP_RANGE(lpTargetObj->MapNumber))
			{
				if (lpTargetObj->Type == OBJ_MONSTER)
				{
					return FALSE;
				}
			}
		}
	}

	int skill = 0;
	
	if ( lpMagic )
		skill = lpMagic->m_Skill;

	skillSuccess = TRUE;

	if ( lpObj->m_PlayerData->GuildNumber > 0 )
	{
		if ( lpObj->m_PlayerData->lpGuild )
		{
			if ( lpObj->m_PlayerData->lpGuild->WarState )
			{
				if ( lpObj->m_PlayerData->lpGuild->WarType == 1 )
				{
					if ( !GetBattleSoccerGoalMove(0) )
					{
						return TRUE;
					}
				}
			}
		}
	}

	if ( lpTargetObj->Type == OBJ_MONSTER )
	{
		if ( lpTargetObj->Class == 200 )
		{
			gObjMonsterStateProc(lpTargetObj, 6, lpObj->m_Index, 0);	// dump 14054F109: the muun hit always moves the ball as a normal attack (6)
			return TRUE;
		}

		// dump 14054F11D: Common.ini [MiscEvents] MinCharLevelToAttackPowerChicken, total level of the owner of a summon
		if ( lpTargetObj->Class == 808 )
		{
			LPOBJ lpLevelObj = lpObj;

			if ( lpObj->Type == OBJ_MONSTER && lpObj->m_RecallMon >= 0 && gObjIsConnected(lpObj->m_RecallMon) == TRUE )
			{
				lpLevelObj = &gObj[lpObj->m_RecallMon];
			}

			if ( gObjGetTotalLevel(lpLevelObj) < g_ConfigRead.data.common.MinCharLevelToAttackPowerChicken )
			{
				GSProtocol.GCDamageSend(lpLevelObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
				return TRUE;
			}
		}
	}

	// dump 14054F19C / 14054F1B6: playing users (140665CD0); a player target outside the self defense of the owner (or the owner's
	// party) drops the muun target (14054F326, 14069FA10)
	if ( (lpObj->Type == OBJ_USER && MuunIsPlayingUser(lpObj) == false) || (lpTargetObj->Type == OBJ_USER && MuunIsPlayingUser(lpTargetObj) == false) )
	{
		return FALSE;
	}

	if ( lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER )	// PLAYER VS MONSTER
	{
		if ( lpObj->m_RecallMon >= 0 )
		{
			if ( lpObj->m_RecallMon == lpTargetObj->m_Index )
			{
				return FALSE;
			}
		}
	}

	else if ( lpTargetObj->Type == OBJ_USER && MuunCanAttackUser(lpObj, lpTargetObj) == false )
	{
		g_CMuunSystem.ReSetTarget(lpObj, lpTargetObj->m_Index);
		return FALSE;
	}

	if (g_ConfigRead.antihack.EnableAttackBlockInSafeZone == TRUE)
	{
		BYTE btAttr = MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y);

		if ((btAttr & 1) == 1)
		{
			return FALSE;
		}
	}

	if ( !gObjAttackQ(lpTargetObj))
	{
		return FALSE;
	}

	if (g_ArcaBattle.IsArcaBattleServer() == TRUE && g_AcheronGuardianEvent.IsPlayStart() == false && g_ArcaBattle.IsEnableAttackObelisk(lpObj, lpTargetObj->Class) == false)
	{
		return FALSE;
	}

	if (lpTargetObj->Type == OBJ_USER && g_NewPVP.IsDuel(*lpTargetObj) && g_NewPVP.IsSafeState(*lpTargetObj))
	{
		return FALSE;
	}

	if (lpObj->Type == OBJ_USER && g_NewPVP.IsDuel(*lpObj) && g_NewPVP.IsSafeState(*lpObj))
	{
		return FALSE;
	}

	if (lpTargetObj->Type == OBJ_USER && g_NewPVP.IsObserver(*lpTargetObj))
	{
		return FALSE;
	}

	if (lpObj->Type == OBJ_USER && g_NewPVP.IsObserver(*lpObj))
	{
		return FALSE;
	}

	// dump 14054F2E6..14054F352: a user or monster target with the immunity buff 133 takes no muun hit (handled, no damage)
	if ((lpTargetObj->Type == OBJ_USER || lpTargetObj->Type == OBJ_MONSTER) && gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_INVISIBLE2) == TRUE)
	{
		return TRUE;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		if (g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
		{
			if (lpObj->m_btCsJoinSide > 0)
			{
				if (lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)
				{
					return FALSE;
				}
			}
		}
	}

	if (gObjUseSkill.IsFriendlyTarget(lpObj, lpTargetObj) == true)	// dump 14054F387: party / guild / alliance friends
	{
		return FALSE;
	}

	lpObj->m_TotalAttackCount++;

	if ( this->CheckAttackArea(lpObj, lpTargetObj) == FALSE )
	{
		return FALSE;
	}

	lpCallObj = lpObj;
	lpCallTargetObj = lpTargetObj;

	if ( lpTargetObj->Type == OBJ_MONSTER )
	{
		if ( lpTargetObj->m_RecallMon >= 0 )
		{
			lpCallTargetObj = &gObj[lpTargetObj->m_RecallMon];
		}
	}

	if ( this->PkCheck(lpCallObj, lpTargetObj) == FALSE )
	{
		return FALSE;
	}

	BOOL bIsOnDuel = gObjDuelCheck(lpObj, lpTargetObj);

	if ( bIsOnDuel )
	{
		lpObj->m_iDuelTickCount = GetTickCount();
		lpTargetObj->m_iDuelTickCount = GetTickCount();
	}

	int iOriginTargetDefense = 0;
	int targetdefense = this->GetTargetDefense(lpObj, lpTargetObj, MsgDamage, iOriginTargetDefense);

	if (iOriginTargetDefense > 0)
	{
		targetdefense = iOriginTargetDefense;
	}

	int AttackDamage = this->GetAttackDamage(lpObj, targetdefense, SubCode2, lpTargetObj);

	if ( lpTargetObj->DamageMinus )
	{
		// dump 14054F463: CalcCharacter.ini [OptionLimit] MaxDamageDecreaseRate caps the rate first (g_ConfigRead+0x2DD4)
		if ( lpTargetObj->DamageMinus > g_ConfigRead.calc.MaxDamageDecreaseRate )
		{
			lpTargetObj->DamageMinus = (BYTE)g_ConfigRead.calc.MaxDamageDecreaseRate;
		}

		AttackDamage -= ( ( AttackDamage * (int)lpTargetObj->DamageMinus) / 100 );
	}

	if ( lpTargetObj->m_iDamageDecrease != 0 )	// dump 14054F497: S22 flat decrease of the target
	{
		AttackDamage -= lpTargetObj->m_iDamageDecrease;
	}

	int tlevel = lpObj->Level / 10;

	if ( AttackDamage < tlevel )
	{
		if ( tlevel < 1 )
		{
			tlevel = 1;
		}

		AttackDamage = tlevel;
	}

	if ( lpTargetObj->m_SkillNumber == 18 )
	{
		if ( AttackDamage > 1 )
		{
			AttackDamage >>= 1;
		}
	}

	if ( gObjAngelSprite(lpTargetObj) == TRUE )
	{
		if ( AttackDamage > 1 )
		{
			float  damage = (AttackDamage * 8) / 10.0f;
			AttackDamage = damage;
		}
	}

	if ( gObjWingSprite(lpTargetObj) == TRUE )
	{
		CItem * Wing = &lpTargetObj->pInventory[7];

		if ( AttackDamage > 1 && Wing->m_Type != ITEMGET(13, 30) )
		{
			gclassObjAttack.WingAbsorbDamage(lpTargetObj, Wing, AttackDamage);
		}
	}

	g_VipSystem.AbsorbDamageExt(lpTargetObj, AttackDamage);	// VIPSystem.xml CharExtRules AbsorptionBonus (dump 14054F5E2)

	if ( gObjDenorantSprite(lpTargetObj ) )
	{
		CItem * Dinorant = &lpTargetObj->pInventory[8];
		int dinorantdecdamage = 100 - g_ConfigRead.pet.DinorantDamageAbsorb - Dinorant->IsDinorantReduceAttackDamaege();	// S22 PetSettings.ini (was 90 - 5)

		if ( dinorantdecdamage < 0 )	// dump 14054F68F: kept in 0..100
		{
			dinorantdecdamage = 0;
		}
		else if ( dinorantdecdamage > 100 )
		{
			dinorantdecdamage = 100;
		}

		lpObj->Life -= 1.0f;

		if ( lpObj->Life < 0.0f )
		{
			lpObj->Life = 0.0f;
		}
		else
		{
			AttackDamage = AttackDamage * dinorantdecdamage / 100;
		}

		GSProtocol.GCReFillSend(lpObj->m_Index, lpObj->Life, 0xFF, 0, lpObj->iShield);
	}

	if ( gObjDarkHorse(lpTargetObj ) )
	{
		CItem * Darkhorse = &lpTargetObj->pInventory[8];
		int decdamage = 100 - ((Darkhorse->m_PetItem_Level + 30) / 2 );

		lpTargetObj->Life -= 1.0f;

		if ( lpTargetObj->Life < 0.0f )
		{
			lpTargetObj->Life = 0.0f;
		}
		else
		{
			AttackDamage = AttackDamage * decdamage / 100;
		}

		GSProtocol.GCReFillSend(lpTargetObj->m_Index, lpTargetObj->Life, 0xFF, 0, lpTargetObj->iShield);
	}

	if (AttackDamage > 1)
	{
		int nMuunItemEffectValue = 0;

		if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_DEC_ENEMY_ATTACK_SKILL, &nMuunItemEffectValue, 0) == TRUE)
		{
			AttackDamage = AttackDamage * (100 - nMuunItemEffectValue) / 100;
		}

		nMuunItemEffectValue = 0;

		if (g_CMuunSystem.GetMuunItemValueOfOptType(lpTargetObj, MUUN_DEC_ENEMY_ATTACK_SKILL_NONPVP, &nMuunItemEffectValue, 0) == TRUE)	// dump 14054F7E3
		{
			AttackDamage = AttackDamage * (100 - nMuunItemEffectValue) / 100;
		}
	}

	if (lpObj->Type == OBJ_USER && lpTargetObj->Type != OBJ_USER)	// MapPenalty.xml (dump 14054F82C)
	{
		AttackDamage = g_MapPenalty.CalcDamageFromUser(lpObj, lpTargetObj, AttackDamage);
	}
	else if (lpObj->Type != OBJ_USER && lpTargetObj->Type == OBJ_USER)	// dump 14054F84B
	{
		AttackDamage = g_MapPenalty.CalcDamageFromMonster(lpObj, lpTargetObj, AttackDamage);
	}

	if ( lpTargetObj->Live )
	{
		if ( lpTargetObj->m_SkillInfo.SoulBarrierDefence && AttackDamage > 0)
		{
			int replacemana = (WORD)lpTargetObj->Mana * 2 / 100;

			if ( replacemana < lpTargetObj->Mana )
			{
				lpTargetObj->Mana -= replacemana;
				int decattackdamage = AttackDamage * lpTargetObj->m_SkillInfo.SoulBarrierDefence / 100;
				AttackDamage -= decattackdamage;
				ManaChange = TRUE;

			}
		}

		if ( g_ShieldSystemOn == FALSE )
		{
			if ( lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER )
			{
				if ( CC_MAP_RANGE(lpObj->MapNumber ) && CC_MAP_RANGE(lpTargetObj->MapNumber) )
				{
					AttackDamage = AttackDamage * 50 / 100;
				}
			}

			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if (lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL && lpTargetObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
				{
					AttackDamage = AttackDamage * 50 / 100;
				}
			}
		}

		if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
		{
			if (g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
			{
				if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
				{
					if (lpObj->MapNumber == MAP_INDEX_CASTLESIEGE && lpTargetObj->MapNumber == MAP_INDEX_CASTLESIEGE)
					{
						if (lpObj->m_btCsJoinSide == lpTargetObj->m_btCsJoinSide)	// dump 14054EF90: none without the CastleSiege.xml FriendlyFire
						{
							AttackDamage = (g_CastleSiege.m_bCastleSiegeFriendlyFire == false) ? 0 : AttackDamage * g_CastleSiege.CastleSiegeSelfDmgReductionPercent / 100;
						}
						else if (g_ShieldSystemOn == FALSE)
						{
							AttackDamage = AttackDamage * g_CastleSiege.CastleSiegeDmgReductionPercent / 100;
						}
					}
				}
			}
		}

		AttackDamage = g_ArcaBattle.GetPvPDamage(lpObj, lpTargetObj, AttackDamage);	// dump 14054EF90 (after the Castle Siege cut)
		AttackDamage = gclassObjAttack.GetRateDamage(lpObj, lpTargetObj, AttackDamage, true);	// dump 14054EF90 LABEL_177 / 182 / 187

		if ( lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER )
		{
			if ( lpTargetObj->Class == 283 )
			{
				if ( gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESS_POTION) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOUL_POTION) == TRUE )
				{
					AttackDamage += (AttackDamage * 20) / 100;
				}
				else 
				{
					if ( lpObj->m_iAccumulatedDamage > 100 )
					{
						gObjWeaponDurDownInCastle(lpObj, lpTargetObj, 1);
						lpObj->m_iAccumulatedDamage = 0;
					}
					else
					{
						lpObj->m_iAccumulatedDamage += AttackDamage;
					}

					AttackDamage = AttackDamage * 20 / 100;
				}
			}

			if ( lpTargetObj->Class == 277 )
			{
				if ( gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_BLESS_POTION) == TRUE || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_SOUL_POTION) == TRUE )
				{
					AttackDamage += (AttackDamage * 20) / 100;
				}
				else 
				{
					if ( lpObj->m_iAccumulatedDamage > 100 )
					{
						gObjWeaponDurDownInCastle(lpObj, lpTargetObj, 1);
						lpObj->m_iAccumulatedDamage = 0;
					}
					else
					{
						lpObj->m_iAccumulatedDamage += AttackDamage;
					}

					AttackDamage = AttackDamage * 20 / 100;
				}
			}
		}

		if (bIsOnDuel == TRUE)
		{
			AttackDamage = AttackDamage * g_NewPVP.m_iDuelDamageReduction / 100;
		}

		if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) && g_GensSystem.IsMapBattleZone(lpTargetObj->MapNumber))
		{
			if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
			{
				if (g_GensSystem.IsPkEnable(lpObj, lpTargetObj) == true)
				{
					AttackDamage = AttackDamage * g_GensSystem.GetDamageReduction() / 100;
				}
			}
		}

		if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER)
		{
			AttackDamage = AttackDamage * g_ConfigRead.calc.PvPDamageRate[lpObj->Class][lpTargetObj->Class] / 100;
		}

		else if (lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_MONSTER)
		{
			AttackDamage = AttackDamage * g_ConfigRead.calc.PvMDamageRate[lpObj->Class] / 100;
		}

		if ( lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER )
		{
			iTempShieldDamage = this->GetShieldDamage(lpObj, lpTargetObj, AttackDamage);
			lpTargetObj->iShield -= iTempShieldDamage;
			lpTargetObj->Life -= AttackDamage - iTempShieldDamage;
			iTotalShieldDamage += iTempShieldDamage;

			if ( lpTargetObj->Life < 0.0f )
			{
				lpTargetObj->Life = 0.0f;
			}
		}
		else
		{
			if ( g_DevilSquareNormal.IsGoblinMonster(lpTargetObj->Class) == TRUE )	// dump 14054FDBB: the Chaos Goblin takes 1
			{
				AttackDamage = 1;
			}

			lpTargetObj->Life -= AttackDamage;

			if ( lpTargetObj->Life < 0.0f )
			{
				lpTargetObj->Life = 0.0f;
			}
		}
	}

	if ( lpTargetObj->Type == OBJ_MONSTER )
	{
		gObjAddMsgSendDelay(lpTargetObj, 0, lpObj->m_Index, 100, 0);
		lpTargetObj->LastAttackerID = lpObj->m_Index;

		if ( lpTargetObj->m_iCurrentAI )
		{
			lpTargetObj->m_Agro->IncAgro(lpObj->m_Index, AttackDamage / 100);
		}
	}

	BOOL selfdefense = 0;
	lpCallObj = lpTargetObj;
	
	if ( lpTargetObj->Type == OBJ_MONSTER )
	{
		if ( lpTargetObj->m_RecallMon >= 0 )
		{
			lpCallObj = &gObj[lpTargetObj->m_RecallMon];
		}
	}

	if ( AttackDamage >= 1 )
	{
		if ( lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER )
		{
			if ( gObjDuelCheck(lpObj, lpTargetObj) )
			{
				selfdefense = 0;
			}

			else if (lpObj->m_PlayerData->RegisterdLMS == 1 && lpTargetObj->m_PlayerData->RegisterdLMS == 1)
			{
				if (g_LastManStanding.IsOnEventMap(lpObj->m_Index) == true && g_LastManStanding.GetUserState(lpObj->m_Index) == LMS_STATE_BATTLE)
				{
					selfdefense = 0;
				}
			}

			else if ( CC_MAP_RANGE(lpObj->MapNumber) || CC_MAP_RANGE(lpTargetObj->MapNumber) )
			{
				selfdefense = 0;
			}

			else if (lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL || lpTargetObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
			{
				selfdefense = 0;
			}

			else if ( IT_MAP_RANGE(lpObj->MapNumber) || IT_MAP_RANGE(lpTargetObj->MapNumber) )
			{
				selfdefense = 0;
			}

			else if ( ITL_MAP_RANGE(lpObj->MapNumber) || ITL_MAP_RANGE(lpTargetObj->MapNumber) )	// dump 14054FF5F: maps 98 / 99
			{
				selfdefense = 0;
			}

			else if (g_GensSystem.IsMapBattleZone(lpObj->MapNumber) && g_GensSystem.IsMapBattleZone(lpTargetObj->MapNumber))
			{
				selfdefense = 0;
			}

			else if (g_ArcaBattle.IsArcaBattleServer() == TRUE)
			{
				selfdefense = 0;
			}

			else
			{
				selfdefense = 1;
			}

			if ( gObjGetRelationShip(lpObj, lpTargetObj) == 2 )
			{
				selfdefense = FALSE;
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				if (g_CastleSiege.GetCastleState() == CASTLESIEGE_STATE_STARTSIEGE)
				{
					if (lpObj->m_btCsJoinSide > 0)
					{
						selfdefense = FALSE;
					}
				}
			}
		}
		else if ( lpTargetObj->Type == OBJ_MONSTER && lpObj->Type == OBJ_USER )
		{
			// dump 14054FFF5..140550040: a summon outside the IT / ITL maps, never the monsters 678..680 / 707
			if ( lpTargetObj->m_RecallMon >= 0 && IT_MAP_RANGE(lpObj->MapNumber) == FALSE && ITL_MAP_RANGE(lpObj->MapNumber) == FALSE )
			{
				selfdefense = TRUE;
			}

			if ( (lpTargetObj->Class >= 678 && lpTargetObj->Class <= 680) || lpTargetObj->Class == 707 )
			{
				selfdefense = FALSE;
			}
		}

		if ( lpTargetObj->Type == OBJ_USER )
		{
			gObjArmorRandomDurDown(lpTargetObj, lpObj);
		}
	}

	if ( selfdefense == TRUE )
	{
		if ( !gObjTargetGuildWarCheck(lpObj, lpCallObj) )
		{
			if(lpCallObj->PartyNumber >= 0)
			{
				int number = 0;
				int partynum = lpCallObj->PartyNumber;
				
				if( (gParty.GetPKPartyPenalty(partynum)) < 5)
				{
					gObjCheckSelfDefense(lpObj, lpCallObj->m_Index);
				}	
			}
			else
			{
				gObjCheckSelfDefense(lpObj, lpCallObj->m_Index);
			}
		}
	}

	if ( lpObj->Type == OBJ_USER )
	{
		if ( lpObj->m_Change == 9 )
		{
			GSProtocol.GCMagicAttackNumberSend(lpObj, 3, lpTargetObj->m_Index, 1);
		}
	}

	lpObj->m_Rest = 0;

	if ( AttackDamage > 0 )
	{
		if(lpTargetObj->DamageReflect > g_ConfigRead.calc.ReflectDamage)	// dump 1405500CD: [OptionLimit] MaxDamageReflectRate caps the rate before the reflected part
		{
			lpTargetObj->DamageReflect = g_ConfigRead.calc.ReflectDamage;
		}

		int atd_reflect = (int)((float)AttackDamage * lpTargetObj->DamageReflect / 100.0f);

		if ( atd_reflect )
		{
			gObjAddMsgSendDelay(lpTargetObj, 10, lpObj->m_Index, 10, atd_reflect);
		}

		if ( lpObj->Type == OBJ_USER && (rand()%100) < lpObj->m_PlayerData->SetOpReflectionDamage )
		{
			gObjAddMsgSendDelay(lpTargetObj, 10, lpObj->m_Index, 10, AttackDamage);
		}

		if ( g_ShieldSystemOn == TRUE )	// dump 140550184: CalcCharacter.ini [ShieldGage] ShieldSystem, the life part only
		{
			AttackDamage -= iTotalShieldDamage;
		}

		gObjLifeCheck(lpTargetObj, lpObj, AttackDamage, 0, 0, MsgDamage, 0, iTotalShieldDamage, 0);	// dump 1405501BC: no skill
	}
	else
	{
		GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, MsgDamage, 0);
	}

	if ( lpObj->Life <= 0.0f && lpObj->Type == OBJ_USER )
	{
		if ( lpObj->m_CheckLifeTime <= 0 )
		{
			lpObj->lpAttackObj = lpTargetObj;

			if ( lpTargetObj->Type == OBJ_USER )
			{
				lpObj->m_bAttackerKilled = true;
			}
			else
			{
				lpObj->m_bAttackerKilled = false;
			}

			lpObj->m_CheckLifeTime = 3;
		}
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_140550240: (Level + MasterLevel) * option value + 10, half against a user, minus the
// defense; 0 when the attacker is not a user (140550245)
int CMuunAttack::GetAttackDamage(LPOBJ lpObj, int targetDefense, int SubCode2, LPOBJ lpTargetObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	int ad = 0;
	int AttackDamage = lpObj->m_MuunEffectList[SubCode2].nOptValue * (lpObj->m_PlayerData->MasterLevel + lpObj->Level) + 10;

	if (lpTargetObj->Type == OBJ_USER)
	{
		ad = AttackDamage / 2 - targetDefense;
	}

	else
	{
		ad = AttackDamage - targetDefense;
	}

	return ad;
}

// dump 140397DF0: the Muun attack 14054EF90 uses the Dark Spirit one
int CMuunAttack::GetShieldDamage(LPOBJ lpObj, LPOBJ lpTargetObj, int iAttackDamage)
{
	// CalcCharacter.ini [ShieldGage] ShieldSystem (dump 140397E0F), players only
	if (g_ShieldSystemOn == FALSE || iAttackDamage <= 0 || lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
		return 0;

	// SD part of the damage: [ShieldGage] DamageDevideToSD of the attacker class, the SD decrease of the attacker and the SD rate
	// of the target, both from the Jewel of Harmony and from HarmonyOptionRenewal.xml (S22 has no ignore SD roll here)
	int iDecreaseSD = lpObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SD_DECREASE];
	int iIncreaseSD = lpTargetObj->m_PlayerData->m_wHarmonyRenewalEffect[HARMONY_EFFECT_SD_RATIO];
	int iDamageDevideToSDRate = iIncreaseSD + g_ConfigRead.calc.GetDamageDevideToSD(lpObj->Class) -
		lpObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpDecreaseSDRate + lpTargetObj->m_PlayerData->m_JewelOfHarmonyEffect.HJOpAddSDRate - iDecreaseSD;

	if ( iDamageDevideToSDRate < 0 )
		iDamageDevideToSDRate = 0;

	if ( iDamageDevideToSDRate > 100 )
		iDamageDevideToSDRate = 100;

	if ( iDecreaseSD != 0 || iIncreaseSD != 0 )
	{
		g_Log.Add("[JewelOfHarmony][PvP System] Attacker:[%s][%s]-SD Decrease[%d] Defender:[%s][%s] SD Increase Option[%d] - SD Rate[%d]",
			lpObj->AccountID, lpObj->Name, iDecreaseSD, lpTargetObj->AccountID, lpTargetObj->Name, iIncreaseSD, iDamageDevideToSDRate);
	}

	int iReduceShield = (int)((INT64)iAttackDamage * iDamageDevideToSDRate / 100);
	int iReduceLife = iAttackDamage - iReduceShield;
	bool bReduceShieldGage = false;

	if ( (lpTargetObj->iShield-iReduceShield) <0 )
	{
		iReduceLife += iReduceShield  - lpTargetObj->iShield;
		iReduceShield = lpTargetObj->iShield;

		if ( lpTargetObj->iShield > 0 )
		{
			bReduceShieldGage = true;
		}
	}

	int iReduceLifeForEffect = ( lpTargetObj->MaxLife + lpTargetObj->AddLife ) * 20.0f / 100.0f;

	// Plugins\LuaAPI onShieldEffectSend (dump 140398210): 1 = send the effect without the threshold
	bool bLuaEffect = LuaPlugin_OnShieldEffectSend(lpObj->m_Index, lpTargetObj->m_Index, iAttackDamage, iReduceLife, iReduceShield, bReduceShieldGage) == 1;

	if ( bLuaEffect == true || (bReduceShieldGage == true && iReduceLife > iReduceLifeForEffect) )
	{
		if ( !CC_MAP_RANGE(lpTargetObj->MapNumber) && lpTargetObj->MapNumber != MAP_INDEX_CHAOSCASTLE_SURVIVAL )
		{
			GSProtocol.GCSendEffectInfo(lpTargetObj->m_Index, 17);
		}
	}

	return iReduceShield;
}

CMuunSystem g_CMuunSystem;

CMuunSystem::CMuunSystem()
{

}

CMuunSystem::~CMuunSystem()
{
	if (this->m_MuunItemPeriodData != NULL)
	{
		delete[] this->m_MuunItemPeriodData;
	}
}

void CMuunSystem::Initialize()
{
	if (this->m_MuunItemPeriodData != NULL)
	{
		delete[] this->m_MuunItemPeriodData;
	}

	this->m_MuunItemPeriodData = new MUUN_ITEM_PERIOD_DATA[MUUN_PERIOD_DATA_SLOTS];

	for (int i = 0; i<MUUN_PERIOD_DATA_SLOTS; i++)
	{
		this->m_MuunItemPeriodData[i].Clear();
	}
}

bool CMuunSystem::LoadScriptMuunSystemInfo(char *lpszFileName)
{
	return this->m_MuunInfoMng.LoadScriptMuunSystemInfo(lpszFileName);
}

bool CMuunSystem::LoadScriptMuunSystemOption(char *lpszFileName)
{
	return this->m_MuunInfoMng.LoadScriptMuunSystemOption(lpszFileName);
}

bool CMuunSystem::LoadScriptMuunAddOption(char *lpszFileName)
{
	return this->m_MuunInfoMng.LoadScriptMuunAddOption(lpszFileName);
}

// S22 IGC.GameServer_R_dump.exe sub_140550540: signed64 incoming damage, native float/double durability arithmetic.
void CMuunSystem::MuunItemDamage(LPOBJ lpObj, INT64 damage)
{
	if (g_ConfigRead.pet.DamageDisableForPet[DAMAGE_OFF_MUUN] == true)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (damage <= 0)
	{
		return;
	}

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		CItem* lpMuun = &lpObj->pMuunInventory[i];
		float fDamage = (float)damage;

		if (lpMuun->IsItem() == TRUE && lpMuun->m_Durability > 0.0)
		{
			fDamage = fDamage + fDamage;
			fDamage = fDamage / 400.0;
			fDamage = fDamage / 400.0;

			lpMuun->m_Durability -= fDamage;

			if (lpMuun->m_Durability != 0.0)
			{
				GSProtocol.GCMuunItemDurSend(lpObj->m_Index, i, lpMuun->m_Durability);
			}

			if (lpMuun->m_Durability < 1.0)
			{
				lpMuun->m_Durability = 0.0;
				this->CalCharacterStat(lpObj->m_Index, lpObj->m_MuunEffectList[i].nOptType);
			}
		}
	}
}

BOOL CMuunSystem::MuunItemEquipment(int aIndex, int iPos, int iSource)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObj[aIndex].Type != OBJ_USER)
	{
		return FALSE;
	}

	if (iPos >= MAX_MUUN_EFFECT_LIST)
	{
		if (iSource < MAX_MUUN_EFFECT_LIST && iSource != -1 && lpObj->pMuunInventory[iSource].IsItem() == FALSE)
		{
			if (!iSource)
			{
				lpObj->m_wMuunItem = -1;
			}

			else if (iSource == 1)
			{
				lpObj->m_wMuunSubItem = -1;
			}

			this->RemoveUserMuunEffect(lpObj, iSource);
			this->GCSendConditionStatus(aIndex, iSource, 0);
			GSProtocol.GCMuunEquipmentChange(lpObj->m_Index, iSource);
		}
	}
	else
	{
		if (lpObj->pMuunInventory[iPos].IsItem() == TRUE)
		{
			WORD nItemNum = lpObj->pMuunInventory[iPos].m_Type;

			if (iPos == 0)
			{
				lpObj->m_wMuunItem = ITEM_GET_INDEX(lpObj->pMuunInventory[iPos].m_Type) + (((ITEM_GET_TYPE(lpObj->pMuunInventory[iPos].m_Type)) | (0x10 * lpObj->pMuunInventory[iPos].m_Level)) << 9);
			}

			else if (iPos == 1)
			{
				lpObj->m_wMuunSubItem = ITEM_GET_INDEX(lpObj->pMuunInventory[iPos].m_Type) + (((ITEM_GET_TYPE(lpObj->pMuunInventory[iPos].m_Type)) | (0x10 * lpObj->pMuunInventory[iPos].m_Level)) << 9);
			}

			if (iPos >= 0 && iPos < MAX_MUUN_EFFECT_LIST)
			{
				lpObj->m_btMuunConditionStatus[iPos] = -1;	// dump 140550897: the new Muun of the slot gets its status sent again
			}

			this->SetUserMuunEffect(lpObj, nItemNum, lpObj->pMuunInventory[iPos].m_Level, iPos);
			this->CheckEquipMuunItemCondition(lpObj);

			// dump 1405507B0: moved between equipped slots, the saved condition progress follows the Muun
			if (iSource >= 0 && iSource < MAX_MUUN_EFFECT_LIST && lpObj->pMuunInventory[iSource].IsItem() == FALSE)
			{
				if (iSource == 0)
				{
					lpObj->m_wMuunItem = -1;
				}

				else if (iSource == 1)
				{
					lpObj->m_wMuunSubItem = -1;
				}

				_tagMUUN_EFFECT_LIST & Effect = lpObj->m_MuunEffectList[iPos];
				Effect.nConVal = lpObj->m_MuunEffectList[iSource].nConVal;

				if (Effect.nConditionType == MUUN_CONDITION_PLAY_TIME)
				{
					this->GCSendMuunConditionValue(lpObj, iPos, Effect.nConditionType, Effect.nConVal / 60);
				}

				else
				{
					this->GCSendMuunConditionValue(lpObj, iPos, Effect.nConditionType, Effect.nConVal);
				}

				if (this->ChkMuunOptCondition(&Effect) == true)
				{
					Effect.bOptEnable = true;
					this->GCSendConditionStatus(aIndex, iPos, 1);
				}

				this->RemoveUserMuunEffect(lpObj, iSource);
				this->GCSendConditionStatus(aIndex, iSource, 0);
			}
		}
	}

	return FALSE;
}

void CMuunSystem::SetMuunItemAddPeriodData(OBJECTSTRUCT *lpObj, int iMuunItemNum, UINT64 dwSerial)
{
	CMuunInfo *pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(iMuunItemNum);

	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] pCMuunInfo is NULL [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	this->AddMuunItmePeriodData(lpObj, iMuunItemNum, dwSerial, pCMuunInfo);
}

// dump 140550A90: SetPeriod 2/3 Muun, lMuunExpireDate 0 starts the MuunInfo.xml Duration now
void CMuunSystem::SetMuunItemAddSetPeriodData(OBJECTSTRUCT *lpObj, int iMuunItemNum, UINT64 dwSerial, time_t lMuunExpireDate)
{
	CMuunInfo *pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(iMuunItemNum);

	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] pCMuunInfo is NULL [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	time_t lExpireDate = this->GetExpireDate(this->GetMuunPeriodSetDuration(iMuunItemNum));

	if (lMuunExpireDate > 0)
	{
		lExpireDate = lMuunExpireDate;
	}

	this->AddMuunItmePeriodData(lpObj, iMuunItemNum, dwSerial, lExpireDate);
}

// S22 IGC.GameServer_R_dump.exe sub_140550B70: rejects non-user objects before touching m_PlayerData (dump 140550B78)
bool CMuunSystem::SetUserMuunEffect(OBJECTSTRUCT *lpObj, int iMuunItemNum, int iMuunLv, int iEquipPos)
{
	if (lpObj->Type != OBJ_USER)
	{
		return FALSE;
	}

	CMuunInfo *pCMuunInfo = m_MuunInfoMng.GetMuunItemNumToMuunInfo(iMuunItemNum);

	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] pCMuunInfo is NULL [%s][%s]", lpObj->AccountID, lpObj->Name);
		return FALSE;
	}

	int iPlayerLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
	CMuunOpt *pCMuunOpt = m_MuunInfoMng.GetMuunOpt(pCMuunInfo->GetOptIndex(), iPlayerLevel);

	if (!pCMuunOpt)
	{
		g_Log.Add("[MuunSystem][Error] pCMuunOpt is NULL [%s][%s]", lpObj->AccountID, lpObj->Name);
		return FALSE;
	}

	CMuunAddOpt *pCMuunAddOpt = m_MuunInfoMng.GetMuunAddOpt(pCMuunInfo->GetAddOptIndex(), iPlayerLevel);

	if (!pCMuunAddOpt)
	{
		g_Log.Add("[MuunSystem][Error] pCMuunAddOpt is NULL [%s][%s]", lpObj->AccountID, lpObj->Name);
		return FALSE;
	}

	if (iEquipPos < 0 || iEquipPos >= MAX_MUUN_EFFECT_LIST)
	{
		return TRUE;
	}

	_tagMUUN_EFFECT_LIST & Effect = lpObj->m_MuunEffectList[iEquipPos];

	Effect.nOptType = pCMuunOpt->GetOptType();
	Effect.nOptValue = pCMuunOpt->GetMuunLvVal(iMuunLv);
	Effect.nAddOptType = pCMuunAddOpt->GetAddOptType();
	Effect.nAddOptValue = pCMuunAddOpt->GetMuunLvVal(iMuunLv);
	Effect.nIndex = pCMuunInfo->GetIndex();
	Effect.nMuunItemNum = iMuunItemNum;
	Effect.pCMuunInfo = pCMuunInfo;
	Effect.pCMuunOpt = pCMuunOpt;
	Effect.pCMuunAddOpt = pCMuunAddOpt;
	Effect.bSkillUsed = false;
	Effect.nSkillDelayTime = pCMuunInfo->GetDelayTime();
	Effect.nTickTime = pCMuunInfo->GetDelayTime() + GetTickCount();
	Effect.bTempestCondition = pCMuunInfo->GetGrade() == MUUN_GRADE_TEMPEST && pCMuunInfo->GetEvolutionMuunNum() == -1;	// dump 140550B70
	Effect.nConditionType = pCMuunOpt->GetConditionType(Effect.bTempestCondition);
	Effect.nConditionVal1 = pCMuunOpt->GetConditionVal1(Effect.bTempestCondition);
	Effect.nConditionVal2 = pCMuunOpt->GetConditionVal2(Effect.bTempestCondition);

	this->SetAddOptTypeValue(lpObj, &Effect);
	return TRUE;
}

// dump 140550E40: Season Pass buff 413 raises the AddOption value of the Tempest Muuns
void CMuunSystem::SetAddOptTypeValue(OBJECTSTRUCT *lpObj, _tagMUUN_EFFECT_LIST *pUserMuunEffect)
{
	int iTempestBonus = 0;

	if (pUserMuunEffect->pCMuunInfo != NULL && pUserMuunEffect->pCMuunInfo->GetGrade() == MUUN_GRADE_TEMPEST)
	{
		int iValue2 = 0;

		if (gObjGetValueOfBuffIndex(lpObj, BUFFTYPE_SEASON_PASS_TEMPEST_MUUN_MULTIPLIER_INCREASE, &iTempestBonus, &iValue2) == false)
		{
			iTempestBonus = 0;
		}
	}

	if (pUserMuunEffect->nAddOptType == 1)
	{
		pUserMuunEffect->nTotalVal = pUserMuunEffect->nOptValue * (pUserMuunEffect->nAddOptValue + iTempestBonus);
	}

	else if (pUserMuunEffect->nAddOptType == 2)
	{
		pUserMuunEffect->nTotalVal = pUserMuunEffect->nOptValue + pUserMuunEffect->nAddOptValue + iTempestBonus;
	}

	else if (pUserMuunEffect->nAddOptType == 3)
	{
		pUserMuunEffect->nTotalVal = pUserMuunEffect->nOptValue;
	}
}
bool CMuunSystem::RemoveUserMuunEffect(OBJECTSTRUCT *lpObj, int iEquipPos)
{
	if (iEquipPos >= MAX_MUUN_EFFECT_LIST)
	{
		return TRUE;
	}

	CMuunInfo *pCMuunInfo = lpObj->m_MuunEffectList[iEquipPos].pCMuunInfo;

	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] pCMuunInfo is NULL [%s][%s]", lpObj->AccountID, lpObj->Name);
		return FALSE;
	}

	int nOptType = lpObj->m_MuunEffectList[iEquipPos].nOptType;

	lpObj->m_MuunEffectList[iEquipPos].Clear();
	this->CalCharacterStat(lpObj->m_Index, nOptType);
	return TRUE;
}

// dump 1405512C0: sum of the option of the equipped Muuns (slots 0..2); the damage absorption options (51 / 54) are spent
// once per skill proc (bSkillUsed, cleared by the delayed skill message, 140557280 -> DamageAbsorb) and show the 4E:12 command around the owner.
// lpTargetObj (the dump 6th argument) is the attacked object: the Non-PvP options 8..14 / 20 / 21 give nothing against a player and the
// PvP option 22 gives 40 % of the value against a player only (taken on the running sum, at each matching slot)
bool CMuunSystem::GetMuunItemValueOfOptType(OBJECTSTRUCT *lpObj, int iMuunOptIndex, int *EffectValue1, int *EffectValue2, OBJECTSTRUCT *lpTargetObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	*EffectValue1 = 0;

	if (lpTargetObj != NULL && lpTargetObj->Type == OBJ_USER)	// 14055130E
	{
		switch (iMuunOptIndex)
		{
			case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 20: case 21:
				return false;
		}
	}

	if (lpObj->bMuunInventoryLoad == false || lpObj->pMuunInventory == NULL)	// 140551337
	{
		return false;
	}

	bool bRet = false;

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		if (lpObj->pMuunInventory[i].IsItem() == FALSE)
		{
			continue;
		}

		if (iMuunOptIndex != lpObj->m_MuunEffectList[i].nOptType)
		{
			continue;
		}

		if (lpObj->m_MuunEffectList[i].bOptEnable == FALSE)
		{
			continue;
		}

		if (lpObj->pMuunInventory[i].m_Durability <= 0.0)
		{
			continue;
		}

		if (lpObj->pMuunInventory[i].IsMuunItemPeriodExpire())
		{
			*EffectValue1 += lpObj->m_MuunEffectList[i].nOptValue;
		}

		else
		{
			*EffectValue1 += lpObj->m_MuunEffectList[i].nTotalVal;
		}

		if (iMuunOptIndex == MUUN_INC_ATTACK_POWER_PVP)	// 1405513E1
		{
			if (lpTargetObj != NULL && lpTargetObj->Type == OBJ_USER && *EffectValue1 != 0)
			{
				*EffectValue1 = *EffectValue1 * 40 / 100;
			}
		}

		else if (iMuunOptIndex == MUUN_DEC_ENEMY_ATTACK_SKILL || iMuunOptIndex == MUUN_DEC_ENEMY_ATTACK_SKILL_NONPVP)	// 140551418
		{
			if (lpObj->m_MuunEffectList[i].bSkillUsed == true)
			{
				return false;
			}

			lpObj->m_MuunEffectList[i].bSkillUsed = true;

			PMSG_MUUN_ATTACK_COMMAND pMsg;

			pMsg.Slot = i;
			pMsg.SkillType = iMuunOptIndex;
			pMsg.NumberH = HIBYTE(lpObj->m_Index);
			pMsg.NumberL = LOBYTE(lpObj->m_Index);
			pMsg.TargetNumberH = HIBYTE(lpObj->m_Index);
			pMsg.TargetNumberL = LOBYTE(lpObj->m_Index);

			PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x12, sizeof(pMsg));

			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
		}

		bRet = true;
	}

	return bRet;
}

// dump 140572E90 / 140574B90 / 1405760D0: skill damage options of the attacker (5, and 12 against a non player)
void CMuunSystem::AddMuunSkillDamage(OBJECTSTRUCT *lpObj, OBJECTSTRUCT *lpTargetObj, int & iDamageMin, int & iDamageMax)
{
	int iValue = 0;

	if (this->GetMuunItemValueOfOptType(lpObj, MUUN_INC_SKILL_POWER, &iValue, NULL) == true)
	{
		iDamageMin += iValue;
		iDamageMax += iValue;
	}

	if (this->GetMuunItemValueOfOptType(lpObj, MUUN_INC_SKILL_POWER_NONPVP, &iValue, NULL, lpTargetObj) == true)
	{
		iDamageMin += iValue;
		iDamageMax += iValue;
	}
}

// dump 140573BFA..140573DB0 (GetAttackDamage, 65 % of each value with two weapons), 140574B90 and 1405760D0: attack power (1), PvP attack
// power (22) and their Non-PvP / maximum forms (8, 7, 14 only the maximum)
void CMuunSystem::AddMuunAttackDamage(OBJECTSTRUCT *lpObj, OBJECTSTRUCT *lpTargetObj, int & iDamageMin, int & iDamageMax, bool bDualWield)
{
	static const int s_iOption[5] = { MUUN_INC_ATTACK_POWER, MUUN_INC_ATTACK_POWER_PVP, MUUN_INC_MAX_ATTACK_POWER, MUUN_INC_ATTACK_POWER_NONPVP, MUUN_INC_MAX_ATTACK_POWER_NONPVP };
	int iValue = 0;

	for (int i = 0; i < 5; i++)
	{
		if (this->GetMuunItemValueOfOptType(lpObj, s_iOption[i], &iValue, NULL, lpTargetObj) == false)
		{
			continue;
		}

		if (bDualWield == true)
		{
			iValue = 65 * iValue / 100;
		}

		if (s_iOption[i] != MUUN_INC_MAX_ATTACK_POWER && s_iOption[i] != MUUN_INC_MAX_ATTACK_POWER_NONPVP)
		{
			iDamageMin += iValue;
		}

		iDamageMax += iValue;
	}
}

void CMuunSystem::GDReqLoadMuunInvenItem(OBJECTSTRUCT *obj)
{
	SDHP_REQ_DBMUUN_INVEN_LOAD pMsg;

	if (!ObjectMaxRange(obj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(obj->m_Index))
	{
		return;
	}
			
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF1, 0x00, sizeof(pMsg));
	memcpy(pMsg.Name, obj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = obj->m_Index;
	
	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

void CMuunSystem::DGLoadMuunInvenItem(_tagSDHP_ANS_DBMUUN_INVEN_LOAD *lpMsg)
{
	int aIndex = lpMsg->aIndex;
	char szId[11];
	szId[MAX_ACCOUNT_LEN] = 0;
	memcpy(szId, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN);

	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.AddC(TColor::Yellow, "[DEBUG MUUN] Wrong aIndex (RECV)");
		return;
	}

	if (gObj[aIndex].m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[DGLoadMuunInvenItem] MapServerMove User.Can't Open Event Inven. return!! [%s], IP [%s] ", gObj[aIndex].AccountID, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if (gObj[aIndex].m_State == 32)
	{
		g_Log.Add("[DGLoadMuunInvenItem] MapServerMove User.Can't Open Event Inven. return!! [%s], IP [%s] ", gObj[aIndex].AccountID, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if (gObj[aIndex].m_bMapSvrMoveQuit == 1)
	{
		g_Log.Add("[DGLoadMuunInvenItem] MapServerMove User.Can't Open Event Inven. return!! [%s], IP [%s] ", gObj[aIndex].AccountID, gObj[aIndex].m_PlayerData->Ip_addr);
		return;
	}

	if (!gObjIsAccontConnect(aIndex, szId))
	{
		g_Log.Add("error-L1 : Request to receive Warehouse information doesn't match the user. [%s][%d]", szId, aIndex);
		return;
	}

	gObj[aIndex].bMuunInventoryLoad = true;
	LPOBJ lpObj = &gObj[aIndex];

	int itype;
	int _type;
	BYTE OptionData;
	CItem item;
	int nMuunInvenItemCount = 0;

	for (int n = 0; n < MUUN_INVENTORY_SIZE; n++)
	{
		itype = lpMsg->dbItems[MAX_DBITEM_INFO * n];
		itype |= (lpMsg->dbItems[MAX_DBITEM_INFO * n + 9] & 0xF0) << 5;
		itype |= DBI_GET_TYPE_BIT13(lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_OPTION380_DATA]);
		itype |= (lpMsg->dbItems[MAX_DBITEM_INFO * n + 7] & 0x80) << 1;
		_type = itype;

		lpObj->pMuunInventory[n].Clear();

		if (lpMsg->dbItems[MAX_DBITEM_INFO * n] == (BYTE)-1 && (lpMsg->dbItems[MAX_DBITEM_INFO * n + 9] & 0xF0) == 0xF0 && lpMsg->dbItems[MAX_DBITEM_INFO * n + 7] & 0x80)
		{
			itype = -1;
		}

		if (IsItem(_type) == FALSE)
		{
			itype = -1;
		}

		if (itype != -1)
		{
			item.m_Level = DBI_GET_LEVEL(lpMsg->dbItems[MAX_DBITEM_INFO * n + 1]);
			OptionData = lpMsg->dbItems[n*MAX_DBITEM_INFO + 1];
			item.m_Option1 = DBI_GET_SKILL(OptionData);
			item.m_Option2 = DBI_GET_LUCK(OptionData);
			item.m_Option3 = DBI_GET_OPTION(OptionData);

			if (_type == ITEMGET(13, 3))
			{
				item.m_Option3 |= (lpMsg->dbItems[MAX_DBITEM_INFO * n + DBI_NOPTION_DATA] & 0x40) >> 4;
			}

			item.m_Durability = lpMsg->dbItems[MAX_DBITEM_INFO * n + DBI_DUR];
			item.m_JewelOfHarmonyOption = lpMsg->dbItems[MAX_DBITEM_INFO * n + DBI_JOH_DATA];
			item.m_ItemOptionEx = DBI_GET_380OPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_OPTION380_DATA]);

			if (item.m_ItemOptionEx != 0)
			{
				item.m_Type = itype;
				if (!g_kItemSystemFor380.Is380Item(&item))
				{
					item.m_ItemOptionEx = 0;
					g_Log.Add("[380Item][%s][%s] Invalid 380 Item Option in Muun Inventory pos[%d]", lpObj->AccountID, lpObj->Name, n);
				}
			}

			BYTE SocketOption[5];
			BYTE SocketOptionIndex = 0xFF;
			memset(&SocketOption, 0xFF, 5);

			if (g_SocketOptionSystem.IsEnableSocketItem(itype) == 1)
			{
				SocketOptionIndex = lpMsg->dbItems[MAX_DBITEM_INFO * n + DBI_JOH_DATA];

				for (int iSocketSlotIndex = 0; iSocketSlotIndex < 5; iSocketSlotIndex++)
				{
					SocketOption[iSocketSlotIndex] = lpMsg->dbItems[((n*MAX_DBITEM_INFO) + DBI_SOCKET_1) + iSocketSlotIndex];
				}
			}

			else if (g_PentagramSystem.IsKindPentagram(itype) == TRUE ||
				g_PentagramSystem.IsPentagramJewel(itype) == TRUE)
			{
				SocketOptionIndex = lpMsg->dbItems[MAX_DBITEM_INFO * n + DBI_JOH_DATA];

				for (int iSocketSlotIndex = 0; iSocketSlotIndex < 5; iSocketSlotIndex++)
				{
					SocketOption[iSocketSlotIndex] = lpMsg->dbItems[((n*MAX_DBITEM_INFO) + DBI_SOCKET_1) + iSocketSlotIndex];
				}
			}

			else if (this->IsMuunItem(itype) == TRUE)
			{
				SocketOptionIndex = lpMsg->dbItems[MAX_DBITEM_INFO * n + DBI_JOH_DATA];

				for (int iSocketSlotIndex = 0; iSocketSlotIndex < 5; iSocketSlotIndex++)
				{
					SocketOption[iSocketSlotIndex] = lpMsg->dbItems[((n*MAX_DBITEM_INFO) + DBI_SOCKET_1) + iSocketSlotIndex];
				}
			}

			else if (this->IsStoneofEvolution(itype) == TRUE)
			{
				SocketOptionIndex = 0;

				for (int iSocketSlotIndex = 0; iSocketSlotIndex < 5; iSocketSlotIndex++)
				{
					SocketOption[iSocketSlotIndex] = lpMsg->dbItems[((n*MAX_DBITEM_INFO) + DBI_SOCKET_1) + iSocketSlotIndex];
				}
			}

			else
			{
				SocketOptionIndex = 0;

				for (int iSocketSlotIndex = 0; iSocketSlotIndex < 5; ++iSocketSlotIndex)
				{
					SocketOption[iSocketSlotIndex] = lpMsg->dbItems[((n*MAX_DBITEM_INFO) + DBI_SOCKET_1) + iSocketSlotIndex];

					if (SocketOption[iSocketSlotIndex] == 0)
					{
						SocketOption[iSocketSlotIndex] = 0xFF;
					}
				}
			}

			item.m_PeriodItemOption = (lpMsg->dbItems[MAX_DBITEM_INFO * n + 9] & 6) >> 1;
			item.Convert(itype, item.m_Option1, item.m_Option2, item.m_Option3, DBI_GET_NOPTION(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_NOPTION_DATA]), lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SOPTION_DATA], item.m_ItemOptionEx, SocketOption, SocketOptionIndex, item.m_PeriodItemOption, 3);
			for (int iExt = 0; iExt < MAX_ITEM_EXTOPTION; iExt++)
			{
				item.m_ExtOption[iExt] = lpMsg->dbItems[n*MAX_DBITEM_INFO+DBI_EXTOPTION_1+iExt];
			}

			lpObj->pMuunInventory[n].m_Option1 = item.m_Option1;
			lpObj->pMuunInventory[n].m_Option2 = item.m_Option2;
			lpObj->pMuunInventory[n].m_Option3 = item.m_Option3;
			lpObj->pMuunInventory[n].m_JewelOfHarmonyOption = item.m_JewelOfHarmonyOption;
			lpObj->pMuunInventory[n].m_ItemOptionEx = item.m_ItemOptionEx;

			DWORD hidword = MAKE_NUMBERDW(MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL1], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL2]), MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL3], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL4]));
			DWORD lodword = MAKE_NUMBERDW(MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL5], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL6]), MAKE_NUMBERW(lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL7], lpMsg->dbItems[n*MAX_DBITEM_INFO + DBI_SERIAL8]));
			item.m_Number = MAKEQWORD(hidword, lodword);

			// SetPeriod 2/3 Muuns get their period from DataServer F1/02 (DGAnsMuunPeriodItemInfo), dump 1405517F0
			if (this->IsMuunItem(&item) == TRUE)
			{
				if (item.IsMuunItemPeriodExpire() == FALSE)
				{
					CMuunInfo *	pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(itype);

					if (pCMuunInfo == NULL)
					{
						g_Log.Add("[MuunSystem][Error] [%s][%s] DGLoadMuunInvenItem() pCMuunInfo is NULL %d", lpObj->AccountID, lpObj->Name, __LINE__);
					}

					else if (pCMuunInfo->GetSetPeriod() != MUUN_PERIOD_DAYS && pCMuunInfo->GetSetPeriod() != MUUN_PERIOD_SECONDS)
					{
						if (this->IsAddOptionExpired(pCMuunInfo) == TRUE)
						{
							item.SetMuunItemPeriodExpire();
						}

						else
						{
							this->SetMuunItemAddPeriodData(lpObj, itype, item.m_Number);
						}
					}
				}

				else
				{
					CMuunInfo *	pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(itype);

					if (pCMuunInfo == NULL)
					{
						g_Log.Add("[MuunSystem][Error] [%s][%s] DGLoadMuunInvenItem() pCMuunInfo is NULL %d", lpObj->AccountID, lpObj->Name, __LINE__);
					}

					else if (pCMuunInfo->GetSetPeriod() != MUUN_PERIOD_DAYS && pCMuunInfo->GetSetPeriod() != MUUN_PERIOD_SECONDS)
					{
						if (this->IsAddOptionExpired(pCMuunInfo) == FALSE)
						{
							item.SetMuunItemPeriodReset();
							this->SetMuunItemAddPeriodData(lpObj, itype, item.m_Number);

							g_Log.Add("[MuunSystem][MuunItemPeriodReset] [%s][%s] MuunItemPeriodReset() Type:[%d] serial:[%I64d]",
								lpObj->AccountID, lpObj->Name, itype, item.m_Number);
						}
					}
				}
			}

			gObjMuunInventoryInsertItemPos(lpObj->m_Index, item, n);

			if (n < MAX_MUUN_EFFECT_LIST)
			{
				this->MuunItemEquipment(lpObj->m_Index, n, -1);

				if (!n)
				{
					GSProtocol.GCMuunEquipmentChange(lpObj->m_Index, 0);
				}
			}

			nMuunInvenItemCount++;
		}
	}

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pMuunInventory[i].IsItem() == TRUE)
		{
			if (this->IsStoneofEvolution(lpObj->pMuunInventory[i].m_Type) == TRUE)
			{
				WORD wPetItemNumber = (lpObj->pMuunInventory[i].m_SocketOption[0] << 8) | lpObj->pMuunInventory[i].m_SocketOption[1];
				LPITEM_ATTRIBUTE lpItemAttribute = GetItemAttr(wPetItemNumber);

				if (lpItemAttribute != NULL)
				{
					BYTE NewOption[MAX_EXOPTION_SIZE];
					ItemIsBufExOption(NewOption, &lpObj->pMuunInventory[i]);

					g_Log.Add("[%s][%s]MI[%d,%s(%s),%d,%d,%d,%d] Rank:[%d] Expire:[%d] serial:[%I64d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d]",
						lpObj->AccountID, lpObj->Name, i, lpObj->pMuunInventory[i].GetName(), lpItemAttribute->Name, lpObj->pMuunInventory[i].m_Level, lpObj->pMuunInventory[i].m_Option1,
						lpObj->pMuunInventory[i].m_Option2, lpObj->pMuunInventory[i].m_Option3, lpObj->pMuunInventory[i].GetMuunItemRank(), lpObj->pMuunInventory[i].IsMuunItemPeriodExpire(),
						lpObj->pMuunInventory[i].m_Number, (int)lpObj->pMuunInventory[i].m_Durability, NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4],
						NewOption[5], NewOption[6], lpObj->pMuunInventory[i].m_SetOption);
				}

				else
				{
					g_Log.Add("[MuunSystem][Error] [%s][%s] DGLoadMuunInvenItem() pCMuunInfo is NULL %d", lpObj->AccountID, lpObj->Name, __LINE__);
				}
			}

			else
			{
				BYTE NewOption[MAX_EXOPTION_SIZE];
				ItemIsBufExOption(NewOption, &lpObj->pMuunInventory[i]);
				g_Log.Add("[%s][%s]MI[%d,%s,%d,%d,%d,%d] Rank:[%d] Expire:[%d] serial:[%I64d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d]",
					lpObj->AccountID, lpObj->Name, i, lpObj->pMuunInventory[i].GetName(), lpObj->pMuunInventory[i].m_Level, lpObj->pMuunInventory[i].m_Option1,
					lpObj->pMuunInventory[i].m_Option2, lpObj->pMuunInventory[i].m_Option3, lpObj->pMuunInventory[i].GetMuunItemRank(), lpObj->pMuunInventory[i].IsMuunItemPeriodExpire(),
					lpObj->pMuunInventory[i].m_Number, (int)lpObj->pMuunInventory[i].m_Durability, NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4],
					NewOption[5], NewOption[6], lpObj->pMuunInventory[i].m_SetOption);

			}
		}
	}

	g_Log.Add("[MuunInvenItem] [%s][%s] ItemCount[%d] Muun Item Load Complete.", lpObj->AccountID, lpObj->Name, nMuunInvenItemCount);
	GCMuunInventoryItemListSend(aIndex);
	g_StarterInventory.SetMuunInventory(aIndex);	// dump 14049A050

	lpObj->dwCheckMuunItemTime = GetTickCount();
}

void CMuunSystem::GDReqSaveMuunInvenItem(LPOBJ lpObj)
{
	if (lpObj->bMuunInventoryLoad == false)
	{
		return;
	}

	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	for (int n = 0; n < MUUN_INVENTORY_SIZE; n++)
	{
		if (lpObj->pMuunInventory[n].IsItem() == FALSE)
		{
			continue;
		}

		if (this->IsStoneofEvolution(lpObj->pMuunInventory[n].m_Type) == TRUE)
		{
			WORD wPetItemNumber = (lpObj->pMuunInventory[n].m_SocketOption[0] << 8) | lpObj->pMuunInventory[n].m_SocketOption[1];

			LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(wPetItemNumber);

			if (!pItemAttribute)
			{
				g_Log.Add("[MuunSystem][Error][%s][%s] GDReqSaveMuunInvenItem() pItemAttribute is NULL", lpObj->AccountID, lpObj->Name);
			}

			else
			{
				BYTE NewOption[MAX_EXOPTION_SIZE];
				ItemIsBufExOption(NewOption, &lpObj->pMuunInventory[n]);

				g_Log.Add("[%s][%s]MI[%d,%s(%s),%d,%d,%d,%d] Rank:[%d] Expire:[%d] serial:[%I64d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
					lpObj->AccountID, lpObj->Name, n, lpObj->pMuunInventory[n].GetName(), pItemAttribute->Name,
					lpObj->pMuunInventory[n].m_Level, lpObj->pMuunInventory[n].m_Option1, lpObj->pMuunInventory[n].m_Option2, lpObj->pMuunInventory[n].m_Option3,
					lpObj->pMuunInventory[n].GetMuunItemRank(), lpObj->pMuunInventory[n].IsMuunItemPeriodExpire(), lpObj->pMuunInventory[n].m_Number,
					(int)lpObj->pMuunInventory[n].m_Durability, NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6],
					lpObj->pMuunInventory[n].m_SetOption, lpObj->pMuunInventory[n].m_ItemOptionEx >> 7,
					g_kJewelOfHarmonySystem.GetItemStrengthenOption(&lpObj->pMuunInventory[n]), g_kJewelOfHarmonySystem.GetItemOptionLevel(&lpObj->pMuunInventory[n]),
					lpObj->pMuunInventory[n].m_SocketOption[0], lpObj->pMuunInventory[n].m_SocketOption[1], lpObj->pMuunInventory[n].m_SocketOption[2], lpObj->pMuunInventory[n].m_SocketOption[3], lpObj->pMuunInventory[n].m_SocketOption[4],
					lpObj->pMuunInventory[n].m_BonusSocketOption);
			}
		}

		else
		{
			BYTE NewOption[MAX_EXOPTION_SIZE];
			ItemIsBufExOption(NewOption, &lpObj->pMuunInventory[n]);

			g_Log.Add("[%s][%s]MI[%d,%s,%d,%d,%d,%d] Rank:[%d] Expire:[%d] serial:[%I64d] dur:[%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
				lpObj->AccountID, lpObj->Name, n, lpObj->pMuunInventory[n].GetName(),
				lpObj->pMuunInventory[n].m_Level, lpObj->pMuunInventory[n].m_Option1, lpObj->pMuunInventory[n].m_Option2, lpObj->pMuunInventory[n].m_Option3,
				lpObj->pMuunInventory[n].GetMuunItemRank(), lpObj->pMuunInventory[n].IsMuunItemPeriodExpire(), lpObj->pMuunInventory[n].m_Number,
				(int)lpObj->pMuunInventory[n].m_Durability, NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6],
				lpObj->pMuunInventory[n].m_SetOption, lpObj->pMuunInventory[n].m_ItemOptionEx >> 7,
				g_kJewelOfHarmonySystem.GetItemStrengthenOption(&lpObj->pMuunInventory[n]), g_kJewelOfHarmonySystem.GetItemOptionLevel(&lpObj->pMuunInventory[n]),
				lpObj->pMuunInventory[n].m_SocketOption[0], lpObj->pMuunInventory[n].m_SocketOption[1], lpObj->pMuunInventory[n].m_SocketOption[2], lpObj->pMuunInventory[n].m_SocketOption[3], lpObj->pMuunInventory[n].m_SocketOption[4],
				lpObj->pMuunInventory[n].m_BonusSocketOption);
		}
	}

	g_Log.Add("[MuunInvenItem] [%s][%s] Muun Item Save Complete.", lpObj->AccountID, lpObj->Name);

	_tagSDHP_REQ_DBMUUN_INVEN_SAVE pMsg;
	memset(pMsg.Name, 0, sizeof(pMsg.Name));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);

	PHeadSubSetW((LPBYTE)&pMsg, 0xF1, 0x01, sizeof(pMsg));
	ItemByteConvert32((LPBYTE)pMsg.dbInventory, lpObj->pMuunInventory, MUUN_INVENTORY_SIZE);
	
	wsDataCli.DataSend((char*)&pMsg, sizeof(pMsg));
}

void CMuunSystem::GCSendConditionStatus(int aIndex, int iPos, int iStatus)
{
	PMSG_MUUNITEM_CONDITION_STATUS pMsg;

	pMsg.btStatus = iStatus;
	pMsg.btIPos = iPos;
	PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x07, sizeof(pMsg));

	this->MsgIsMuunItemActive(&gObj[aIndex], iPos);
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

bool CMuunSystem::IsMuunItem(CItem *pCitem)
{
	if (!pCitem)
	{
		return false;
	}

	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(pCitem->m_Type);

	if (!pItemAttribute)
	{
		return false;
	}
	
	return pItemAttribute->ItemKindA == 12 && (pItemAttribute->ItemKindB >= 63 && pItemAttribute->ItemKindB <= 66);
}

bool CMuunSystem::IsMuunItem(int iItemNum)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(iItemNum);

	if (!pItemAttribute)
	{
		return false;
	}

	return pItemAttribute->ItemKindA == 12 && (pItemAttribute->ItemKindB >= 63 && pItemAttribute->ItemKindB <= 66);
}

bool CMuunSystem::IsStoneofEvolution(CItem *pCitem)
{
	if (!pCitem)
	{
		return false;
	}

	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(pCitem->m_Type);

	if (!pItemAttribute)
	{
		return false;
	}

	return pItemAttribute->ItemKindA == 12 && pItemAttribute->ItemKindB == 0;
}

bool CMuunSystem::IsStoneofEvolution(int iItemNum)
{
	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(iItemNum);

	if (!pItemAttribute)
	{
		return false;
	}

	return pItemAttribute->ItemKindA == 12 && pItemAttribute->ItemKindB == 0;
}

int CMuunSystem::GetEvolutionMuunItemIndex(int iItemNum)
{
	CMuunInfo *pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(iItemNum);

	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error]GetEvolutionMuunItemIndex() pItemAttribute is NULL %d", __LINE__);
		return 0;
	}

	return pCMuunInfo->GetEvolutionMuunNum();
}

int CMuunSystem::GetBeforeEvolutionMuunItemIndex(int iItemNum)
{
	return this->m_MuunInfoMng.GetBeforeEvolutionMuunItemIndex(iItemNum);
}

int CMuunSystem::GetMuunRankOfMuunInfo(int iItemNum)
{
	CMuunInfo *pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(iItemNum);

	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] GetMuunRankOfMuunInfo() pCMuunInfo is NULL %d", __LINE__);
		return 0;
	}

	return pCMuunInfo->GetMuunRank();
}

void CMuunSystem::CGMuunInventoryUseItemRecv(PMSG_USEITEM_MUUN_INVEN *lpMsg, int aIndex)
{
	int iItemUseType = lpMsg->btItemUseType;

	if (gObj[aIndex].m_IfState.use == 1)
	{
		g_Log.Add("[%s][%s]_If return  %d", gObj[aIndex].AccountID, gObj[aIndex].Name, __LINE__);
		this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

		return;
	}

	if (gObj[aIndex].CloseType != -1)
	{
		g_Log.Add("[%s][%s] CGMuunInventoryUseItemRecv()_CloseType return %d", gObj[aIndex].AccountID, gObj[aIndex].Name, __LINE__);
		this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

		return;
	}

	if (g_PersonalStore.IsTransaction(&gObj[aIndex]) == true)	// dump 140552C62
	{
		this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);
		return;
	}

	if (!::gObjFixMuunInventoryPointer(aIndex))
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %d", __LINE__);
	}

	if (gObj[aIndex].pTransaction == 1)
	{
		g_Log.Add("[%s][%s] CGUseItemRecv() Failed : Transaction == 1, IF_TYPE : %d", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].m_IfState.type);
		this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

		return;
	}

	if (g_NewPVP.IsObserver(gObj[aIndex]))
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,562), aIndex, 1);
		this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

		return;
	}

	if (lpMsg->inventoryPos == lpMsg->invenrotyTarget)
	{
		g_Log.Add("error-L1 : [%s][%s] CGMuunInventoryUseItemRecv()_Pos return %d", gObj[aIndex].AccountID, gObj[aIndex].Name, __LINE__);
		this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

		return;
	}

	switch (iItemUseType)
	{
		case 1:
			if (this->MuunItemLevelUp(&gObj[aIndex], lpMsg->inventoryPos, lpMsg->invenrotyTarget) == FALSE)
			{
				g_Log.Add("[MuunSystem][LevelUp] [%s][%s] [Fail]", gObj[aIndex].AccountID, gObj[aIndex].Name);
				this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

				return;
			}

			this->ClearPeriodMuunItemData(&gObj[aIndex], gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Type, gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Number);

			if (this->IsSetPeriodMuun(gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Type) == true)	// dump 140552BD0
			{
				this->GDReqMuunPeriodItemInfoExpire(&gObj[aIndex], gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Type, gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Number);
			}

			gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].Clear();
			GSProtocol.GCMuunInventoryItemDeleteSend(aIndex, lpMsg->inventoryPos, 1);
			GSProtocol.GCMuunInventoryItemOneSend(aIndex, lpMsg->invenrotyTarget);
			break;

		case 2:
			if (this->MuunItemEvolution(&gObj[aIndex], lpMsg->inventoryPos, lpMsg->invenrotyTarget) == FALSE)
			{
				g_Log.Add("[MuunSystem] [%s][%s]Item Use Muun Item Evolution Fail", gObj[aIndex].AccountID, gObj[aIndex].Name);
				this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

				return;
			}

			gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].Clear();
			GSProtocol.GCMuunInventoryItemDeleteSend(aIndex, lpMsg->inventoryPos, 1);
			break;

		case 3:
			if (this->MuunItemLifeGem(&gObj[aIndex], lpMsg->inventoryPos, lpMsg->invenrotyTarget) == FALSE)
			{
				g_Log.Add("[MuunSystem] [%s][%s]Item Use Muun Item LifeGem Fail", gObj[aIndex].AccountID, gObj[aIndex].Name);
				this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

				return;
			}

			gObjInventoryItemSet(aIndex, lpMsg->inventoryPos, -1);
			gObj[aIndex].pInventory[lpMsg->inventoryPos].Clear();
			GSProtocol.GCInventoryItemDeleteSend(aIndex, lpMsg->inventoryPos, 1);
			GSProtocol.GCMuunItemDurSend(aIndex, lpMsg->invenrotyTarget, -1);
			g_SeasonPassMng.MissionProgress(aIndex, SEASONPASS_MISSION_REPAIR_TEMPEST_MUUN, 1);	// dump MuunItemLifeGem
			break;

		case 4:
			if (this->MuunItemEnergyGenerator(&gObj[aIndex], lpMsg->inventoryPos, lpMsg->invenrotyTarget) == FALSE)
			{
				g_Log.Add("[MuunSystem] [%s][%s]Item Use Muun Item Energy Generator Fail", gObj[aIndex].AccountID, gObj[aIndex].Name);
				this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 1);

				return;
			}

			this->ClearPeriodMuunItemData(&gObj[aIndex], gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Type, gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Number);

			if (this->IsSetPeriodMuun(gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Type) == true)	// dump 140552BD0
			{
				this->GDReqMuunPeriodItemInfoExpire(&gObj[aIndex], gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Type, gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].m_Number);
			}

			gObj[aIndex].pMuunInventory[lpMsg->inventoryPos].Clear();
			GSProtocol.GCMuunInventoryItemDeleteSend(aIndex, lpMsg->inventoryPos, 1);
			GSProtocol.GCMuunInventoryItemOneSend(aIndex, lpMsg->invenrotyTarget);
			break;
	}

	this->GCMuunInventoryUseItemResult(aIndex, iItemUseType, 0);
}
			

bool CMuunSystem::MuunItemEvolution(OBJECTSTRUCT *lpObj, int source, int target)
{
	if (source < MAX_MUUN_EFFECT_LIST || source > MUUN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (target < MAX_MUUN_EFFECT_LIST || target > MUUN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (lpObj->pMuunInventory[source].IsItem() == FALSE)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].IsItem() == FALSE)
	{
		return false;
	}

	if (this->IsStoneofEvolution(lpObj->pMuunInventory[source].m_Type) == FALSE)
	{
		return false;
	}

	if (this->IsMuunItem(lpObj->pMuunInventory[target].m_Type) == FALSE)
	{
		return false;
	}

	if (this->IsSetPeriodMuun(lpObj->pMuunInventory[target].m_Type) == true && lpObj->bMuunInfoLoad == false)	// dump 140553020
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].m_Level == 0)
	{
		return false;
	}

	WORD nEvoMuunItemNum = (lpObj->pMuunInventory[source].m_SocketOption[0] << 8) | lpObj->pMuunInventory[source].m_SocketOption[1];

	if (nEvoMuunItemNum != lpObj->pMuunInventory[target].m_Type)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].GetMuunItemRank() + 1 != lpObj->pMuunInventory[target].m_Level)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].GetMuunItemRank() + 1 < lpObj->pMuunInventory[target].m_Level)
	{
		g_Log.Add("[MuunSystem][Error][%s][%s] Over Level(%d) %d", lpObj->AccountID, lpObj->Name, lpObj->pMuunInventory[target].m_Level, __LINE__);
		return false;
	}

	WORD nEvolutionMuunNum = this->GetEvolutionMuunItemIndex(lpObj->pMuunInventory[target].m_Type);

	if (nEvolutionMuunNum == 0)
	{
		g_Log.Add("[MuunSystem][Error][%s][%s] Not Evolution MuunItem Index - target Item Index(%d) %d", lpObj->AccountID, lpObj->Name, lpObj->pMuunInventory[target].m_Type, __LINE__);
		return false;
	}

	LPITEM_ATTRIBUTE pSItemAttribute = GetItemAttr(lpObj->pMuunInventory[source].m_Type);
	LPITEM_ATTRIBUTE pTItemAttribute = GetItemAttr(lpObj->pMuunInventory[target].m_Type);

	if (pTItemAttribute && pSItemAttribute)
	{
		UINT64 serial = lpObj->pMuunInventory[target].m_Number;
		WORD Level = lpObj->pMuunInventory[target].m_Level;
		int iMuunRank = lpObj->pMuunInventory[target].GetMuunItemRank();

		g_Log.Add("[MuunSystem][Evolution] [%s][%s] [Success] Source: [%s] Pos[%d] Serial[%I64d] - Target: [%s] Pos[%d] Rank[%d] Level[%d] Serial[%I64d]",
			lpObj->AccountID, lpObj->Name, pSItemAttribute->Name, source, lpObj->pMuunInventory[source].m_Number, pTItemAttribute->Name, target, iMuunRank, Level, serial);
	}

	float fDur = lpObj->pMuunInventory[target].m_Durability;
	time_t lExpireDate = 0;	// the evolved Muun keeps the period (ItemSerialCreateRecv -> gObjMuunInventoryInsertItem)

	if (this->IsSetPeriodMuun(lpObj->pMuunInventory[target].m_Type) == true)
	{
		lExpireDate = this->GetMuunPeriodExpireDate(lpObj, lpObj->pMuunInventory[target].m_Type, lpObj->pMuunInventory[target].m_Number);
		this->GDReqMuunPeriodItemInfoExpire(lpObj, lpObj->pMuunInventory[target].m_Type, lpObj->pMuunInventory[target].m_Number);
	}

	this->ClearPeriodMuunItemData(lpObj, lpObj->pMuunInventory[target].m_Type, lpObj->pMuunInventory[target].m_Number);
	GSProtocol.GCMuunInventoryItemDeleteSend(lpObj->m_Index, target, 1);

	lpObj->pMuunInventory[target].Clear();

	BYTE SocketOption[5];
	memset(SocketOption, -1, sizeof(SocketOption));

	ItemSerialCreateSend(lpObj->m_Index, 0xE0, 0, 0, nEvolutionMuunNum, 0, fDur, 0, 0, 0, lpObj->m_Index, 0, 0, lExpireDate, SocketOption, 0);

	return true;
}

bool CMuunSystem::MuunItemLevelUp(OBJECTSTRUCT *lpObj, int source, int target)
{
	if (source < MAX_MUUN_EFFECT_LIST || source > MUUN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (target < MAX_MUUN_EFFECT_LIST || target > MUUN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (lpObj->pMuunInventory[source].IsItem() == FALSE)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].IsItem() == FALSE)
	{
		return false;
	}

	if (this->IsMuunItem(lpObj->pMuunInventory[target].m_Type) == FALSE)
	{
		return false;
	}
	
	if (this->IsMuunItem(lpObj->pMuunInventory[source].m_Type) == FALSE)
	{
		return false;
	}

	if (lpObj->pMuunInventory[source].m_Level == 0 || lpObj->pMuunInventory[target].m_Level == 0)
	{
		return false;
	}
							
	if (lpObj->pMuunInventory[source].m_Type != lpObj->pMuunInventory[target].m_Type)
	{
		return false;
	}
	
	if (lpObj->pMuunInventory[source].m_Level != 1)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].GetMuunItemRank() + 1 == lpObj->pMuunInventory[target].m_Level)
	{
		return false;
	}
										
	if (lpObj->pMuunInventory[target].m_Level >= 5)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].GetMuunItemRank() + 1 < lpObj->pMuunInventory[target].m_Level)
	{
		g_Log.Add("[MuunSystem][Error][%s][%s] Over Level(%d) %d", lpObj->AccountID, lpObj->Name, lpObj->pMuunInventory[target].m_Level, __LINE__);
		return false;
	}

	int nBeforeLv = lpObj->pMuunInventory[target].m_Level;
	lpObj->pMuunInventory[target].m_Level++;

	LPITEM_ATTRIBUTE pSItemAttribute = GetItemAttr(lpObj->pMuunInventory[source].m_Type);
	LPITEM_ATTRIBUTE pTItemAttribute = GetItemAttr(lpObj->pMuunInventory[target].m_Type);
												
	if (pTItemAttribute && pSItemAttribute)
	{
		g_Log.Add("[MuunSystem][LevelUp] [%s][%s] [Success] Source: [%s] Pos[%d] Rank[%d] Level[%d] Serial[%I64d] - Target: [%s] Pos[%d] Rank[%d] Level[%d]/[%d] Serial[%I64d]",
			lpObj->AccountID, lpObj->Name, pSItemAttribute->Name, source, lpObj->pMuunInventory[source].GetMuunItemRank(), lpObj->pMuunInventory[source].m_Level, lpObj->pMuunInventory[source].m_Number,
			pTItemAttribute->Name, target, lpObj->pMuunInventory[target].GetMuunItemRank(), nBeforeLv, lpObj->pMuunInventory[target].m_Level, lpObj->pMuunInventory[target].m_Number);
	}

	return true;
}

bool CMuunSystem::MuunItemLifeGem(OBJECTSTRUCT *lpObj, int source, int target)
{
	if (source < INVETORY_WEAR_SIZE || source > MAIN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (target < MAX_MUUN_EFFECT_LIST || target > MUUN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (lpObj->pInventory[source].IsItem() == FALSE)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].IsItem() == FALSE)
	{
		return false;
	}

	if (this->IsMuunItem(lpObj->pMuunInventory[target].m_Type) == FALSE)
	{
		return false;
	}
	
	if (lpObj->pInventory[source].m_Type != ITEMGET(14, 16))
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].m_Durability >= 255.0)
	{
		return false;
	}

	int nBeforeDur = lpObj->pMuunInventory[target].m_Durability;
	lpObj->pMuunInventory[target].m_Durability = 255.0;

	LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(lpObj->pInventory[source].m_Type);
							
	if (pItemAttribute)
	{
		g_Log.Add("[MuunSystem] [%s][%s] Item Use Muun Item LifeGem Success target[%d] [%s] Dur:[%d]/[%d] Serial:%I64d",
			lpObj->AccountID, lpObj->Name, target, pItemAttribute->Name, nBeforeDur, (int)lpObj->pMuunInventory[target].m_Durability, lpObj->pMuunInventory[target].m_Number);
	}

	return true;
}

bool CMuunSystem::MuunItemEnergyGenerator(LPOBJ lpObj, int source, int target)
{
	if (source < MAX_MUUN_EFFECT_LIST || source > MUUN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (target < MAX_MUUN_EFFECT_LIST || target > MUUN_INVENTORY_SIZE - 1)
	{
		return false;
	}

	if (lpObj->pMuunInventory[source].IsItem() == FALSE)
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].IsItem() == FALSE)
	{
		return false;
	}

	int nEnergy = 0;
	int nRankEnergy = 0;
	int nLvEnergy = 0;

	if (this->IsStoneofEvolution(lpObj->pMuunInventory[source].m_Type) == FALSE &&
		this->IsMuunItem(lpObj->pMuunInventory[source].m_Type) == FALSE &&
		lpObj->pMuunInventory[source].m_Type != ITEMGET(13,239))
	{
		return false;
	}

	if (lpObj->pMuunInventory[target].m_Type != ITEMGET(13,239))
	{
		return false;
	}

	int nMuunRank = lpObj->pMuunInventory[source].GetMuunItemRank();
	int nMuunLv = lpObj->pMuunInventory[source].m_Level;

	if (this->IsMuunItem(lpObj->pMuunInventory[source].m_Type) == TRUE)
	{
		for (int i = 0; i < 8; i++)
		{
			if ( nMuunRank == this->m_stEnergyGeneratorPoint[i].iRank )
			{
				nRankEnergy = this->m_stEnergyGeneratorPoint[i].iRankPt;
			}

			if ( nMuunLv == this->m_stEnergyGeneratorPoint[i].iMuunLv )
			{
				nLvEnergy = this->m_stEnergyGeneratorPoint[i].iMuunLvPt;
			}
		}

		if (nMuunLv != 0)
		{
			nEnergy = nLvEnergy * nRankEnergy;
		}

		else
		{
			nEnergy = nLvEnergy * (nRankEnergy + nRankEnergy * nRankEnergy);
		}
	}

	else if (this->IsStoneofEvolution(lpObj->pMuunInventory[source].m_Type) == TRUE)
	{
		nEnergy = this->m_iStoneOfEvolutionPt;
	}

	else if (lpObj->pMuunInventory[source].m_Type == ITEMGET(13,239))
	{
		nEnergy = lpObj->pMuunInventory[source].m_Durability;
	}

	int nMuunDurability = nEnergy + lpObj->pMuunInventory[target].m_Durability;

	if (nMuunDurability < 120)
	{
		LPITEM_ATTRIBUTE pSItemAttribute = GetItemAttr(lpObj->pMuunInventory[source].m_Type);
		LPITEM_ATTRIBUTE pTItemAttribute = GetItemAttr(lpObj->pMuunInventory[target].m_Type);
												
		if (pTItemAttribute && pSItemAttribute)
		{
			g_Log.Add("[MuunSystem][EnergyGenerator] [%s][%s] [Mix Success] Source: [%s] Pos[%d] Rank[%d] Level[%d] Serial[%I64d] - Target: [%s] Pos[%d] Serial[%I64d] Dur[%d/%d/%d]",
				lpObj->AccountID, lpObj->Name, pSItemAttribute->Name, source, lpObj->pMuunInventory[source].m_Durability, lpObj->pMuunInventory[source].m_Level, lpObj->pMuunInventory[source].m_Number,
				pTItemAttribute->Name, target, lpObj->pInventory[target].m_Number, lpObj->pMuunInventory[target].m_Durability, nEnergy, nMuunDurability);
		}

		lpObj->pMuunInventory[target].m_Durability = nMuunDurability;
		GSProtocol.GCMuunItemDurSend(lpObj->m_Index, target, nMuunDurability);
	}

	else
	{
		LPITEM_ATTRIBUTE pSItemAttribute = GetItemAttr(lpObj->pMuunInventory[source].m_Type);
		LPITEM_ATTRIBUTE pTItemAttribute = GetItemAttr(lpObj->pMuunInventory[target].m_Type);
												
		if (pTItemAttribute && pSItemAttribute)
		{
			g_Log.Add("[MuunSystem][EnergyGenerator] [%s][%s] [Create Success] Source: [%s] Pos[%d] Rank[%d] Level[%d] Serial[%I64d] - Target: [%s] Pos[%d] Serial[%I64d] Dur[%d/%d/%d]",
				lpObj->AccountID, lpObj->Name, pSItemAttribute->Name, source, lpObj->pMuunInventory[source].m_Durability, lpObj->pMuunInventory[source].m_Level, lpObj->pMuunInventory[source].m_Number,
				pTItemAttribute->Name, target, lpObj->pInventory[target].m_Number, lpObj->pMuunInventory[target].m_Durability, nEnergy, nMuunDurability);
		}

		int iType = ITEMGET(13,240);
		int iLevel = 0;
		float fDur = 255.0;

		BYTE SocketOption[5];
		memset(SocketOption, -1, sizeof(SocketOption));

		ItemSerialCreateSend(lpObj->m_Index, 0xE0, 0, 0, iType, iLevel, fDur, 0, 0, 0, lpObj->m_Index, 0, 0, 0, SocketOption, 0);

		lpObj->pMuunInventory[target].Clear();
		GSProtocol.GCMuunInventoryItemDeleteSend(lpObj->m_Index, target, 1);
	}

	return true;
}

void CMuunSystem::GCMuunInventoryUseItemResult(int aIndex, int iUseType, int iResult)
{
	PMSG_USEITEM_MUUN_INVEN_RESULT pResult; 

	pResult.btItemUseType = iUseType;
	pResult.btResult = iResult;
	PHeadSubSetB((LPBYTE)&pResult, 0x4E, 0x08, sizeof(pResult));
	IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

// dump 140553BC0 (CMuunSystem::AddUser)
int CMuunSystem::AddMuunItemPeriodInfo(OBJECTSTRUCT *lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return -1;
	}

	for (int i = 0; i < MUUN_PERIOD_DATA_SLOTS; i++)
	{
		if (this->m_MuunItemPeriodData[i].bIsUsed == false)
		{
			this->m_MuunItemPeriodData[i].Clear();
			this->m_MuunItemPeriodData[i].bIsUsed = true;
			this->m_MuunItemPeriodData[i].lpUserObj = lpObj;
			this->m_MuunItemPeriodData[i].dwUserGUID = lpObj->DBNumber;
			this->m_MuunItemPeriodData[i].wUserIndex = lpObj->m_Index;
			this->m_MuunItemPeriodData[i].btUsedDataCount = 0;
			memcpy(this->m_MuunItemPeriodData[i].chAccountID, lpObj->Name, MAX_ACCOUNT_LEN + 1);
			memcpy(this->m_MuunItemPeriodData[i].chCharacterName, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);

			lpObj->m_iMuunItmePeriodDataIndex = i;

			g_Log.Add("[MuunSystem] Add User [%s][%s] [PeriodDataIndex %d] [wUserIndex %d] [DBNumber %d]",
				lpObj->AccountID, lpObj->Name, i, this->m_MuunItemPeriodData[i].wUserIndex, this->m_MuunItemPeriodData[i].dwUserGUID);
			return i;
		}
	}

	g_Log.Add("[MuunSystem] Add User Error - no empty space [%s][%s]", lpObj->AccountID, lpObj->Name);
	return -1;
}

// dump 140553DC0 (CMuunSystem::DeleteUser)
bool CMuunSystem::RemoveMuunItemPeriodInfo(OBJECTSTRUCT *lpObj)
{
	if (lpObj->Type != OBJ_USER || this->IsCorrectUser(lpObj) == false)
	{
		return false;
	}

	int iPeriodItemSlotIndex = lpObj->m_iMuunItmePeriodDataIndex;

	if (iPeriodItemSlotIndex < 0 || iPeriodItemSlotIndex >= MUUN_PERIOD_DATA_SLOTS)
	{
		g_Log.Add("[MuunSystem] DeleteUser Error iPeriodItemSlotIndex %d %s %s %d", iPeriodItemSlotIndex, lpObj->AccountID, "MuunSystem.cpp", __LINE__);
		return false;
	}

	if (this->m_MuunItemPeriodData[iPeriodItemSlotIndex].bIsUsed == false)
	{
		g_Log.Add("[MuunSystem] DeleteUser Error bIsUsed == FALSE %d %s %s %d", iPeriodItemSlotIndex, lpObj->AccountID, "MuunSystem.cpp", __LINE__);
		return false;
	}

	g_Log.Add("[MuunSystem] Delete User [%s][%s] [PeriodDataIndex %d]", lpObj->AccountID, lpObj->Name, iPeriodItemSlotIndex);
	this->m_MuunItemPeriodData[iPeriodItemSlotIndex].Clear();

	return true;
}

// dump 140553F50: the slot belongs to this object index (wUserIndex), each failure logged
bool CMuunSystem::IsCorrectUser(OBJECTSTRUCT *lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	int iPeriodItemSlotIndex = lpObj->m_iMuunItmePeriodDataIndex;

	if (iPeriodItemSlotIndex < 0 || iPeriodItemSlotIndex >= MUUN_PERIOD_DATA_SLOTS)
	{
		g_Log.Add("[MuunSystem] IsCorrectUser Error iPeriodItemSlotIndex %d %s %s %d", iPeriodItemSlotIndex, lpObj->AccountID, "MuunSystem.cpp", __LINE__);
		return false;
	}

	if (this->m_MuunItemPeriodData[iPeriodItemSlotIndex].bIsUsed == FALSE)
	{
		g_Log.Add("[MuunSystem] IsCorrectUser Error bIsUsed == FALSE %d %s %s %d", iPeriodItemSlotIndex, lpObj->AccountID, "MuunSystem.cpp", __LINE__);
		return false;
	}

	if (this->m_MuunItemPeriodData[iPeriodItemSlotIndex].wUserIndex != lpObj->m_Index)
	{
		g_Log.Add("[MuunSystem] IsCorrectUser Error wUserIndex != lpObj->m_Index [%d/%d] %d %s %s %d",
			this->m_MuunItemPeriodData[iPeriodItemSlotIndex].wUserIndex, lpObj->m_Index, iPeriodItemSlotIndex, lpObj->AccountID, "MuunSystem.cpp", __LINE__);
		return false;
	}

	return true;
}

// dump 140554250: MuunInfo.xml SetPeriod 1 (dates) Muun
int CMuunSystem::AddMuunItmePeriodData(OBJECTSTRUCT *lpObj, WORD wItemCode, UINT64 dwSerial, CMuunInfo *pCMuunInfo)
{
	int iMuunItemPeriodDataIndex = lpObj->m_iMuunItmePeriodDataIndex;

	if (this->IsCorrectUser(lpObj) == false)
	{
		return -1;
	}

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		MUUNITEMDATA & ItemData = this->m_MuunItemPeriodData[iMuunItemPeriodDataIndex].ItemData[i];

		if (ItemData.bIsUsed == false)
		{
			ItemData.bIsUsed = true;
			ItemData.wItemCode = wItemCode;
			ItemData.dwSerial = dwSerial;
			ItemData.pCMuunInfo = pCMuunInfo;

			g_Log.Add("[MuunSystem][AddPeriodData] [%s][%s] Item:[%d(%s)] Sn:[%I64d]", lpObj->AccountID, lpObj->Name, wItemCode, ItemAttribute[wItemCode].Name, dwSerial);
			return i;
		}
	}

	return -1;
}

// dump 140554050: SetPeriod 2/3 Muun, expire date kept in IGC_Muun_Period
int CMuunSystem::AddMuunItmePeriodData(OBJECTSTRUCT *lpObj, WORD wItemCode, UINT64 dwSerial, time_t lExpireDate)
{
	int iMuunItemPeriodDataIndex = lpObj->m_iMuunItmePeriodDataIndex;

	if (this->IsCorrectUser(lpObj) == false)
	{
		return -1;
	}

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		MUUNITEMDATA & ItemData = this->m_MuunItemPeriodData[iMuunItemPeriodDataIndex].ItemData[i];

		if (ItemData.bIsUsed == false)
		{
			ItemData.bIsUsed = true;
			ItemData.bIsSetPeriod = true;
			ItemData.wItemCode = wItemCode;
			ItemData.dwSerial = dwSerial;
			ItemData.pCMuunInfo = NULL;
			ItemData.lItemExpireDate = lExpireDate;

			tm * lpExpire = localtime(&lExpireDate);

			g_Log.Add("[MuunSystem][AddPeriodData] [%s][%s] Item:[%d(%s)] Sn:[%I64d] ExpireDate:[%I64d(%04d-%02d-%02d %02d:%02d)]",
				lpObj->AccountID, lpObj->Name, wItemCode, ItemAttribute[wItemCode].Name, dwSerial, (INT64)lExpireDate,
				lpExpire ? lpExpire->tm_year + 1900 : 0, lpExpire ? lpExpire->tm_mon + 1 : 0, lpExpire ? lpExpire->tm_mday : 0,
				lpExpire ? lpExpire->tm_hour : 0, lpExpire ? lpExpire->tm_min : 0);
			return i;
		}
	}

	return -1;
}

// dump 1405543B0 (gObjSecondProc): play time conditions and period expiry once a minute
void CMuunSystem::CheckMuunItemPeriodData(OBJECTSTRUCT *lpObj)
{
	if (lpObj == NULL)
	{
		g_Log.Add("[MuunSystem][Error] lpObj is NULL [%d]", __LINE__);
		return;
	}

	if (lpObj->Type != OBJ_USER || lpObj->bMuunInventoryLoad == false)
	{
		return;
	}

	this->SkillProc(lpObj);

	if (GetTickCount() - lpObj->dwCheckMuunItemTime < 60000)
	{
		return;
	}

	this->ChkMuunOptConditionPlayTime(lpObj);
	lpObj->dwCheckMuunItemTime = GetTickCount();

	int i = lpObj->m_iMuunItmePeriodDataIndex;

	if (i < 0 || i >= MUUN_PERIOD_DATA_SLOTS)
	{
		return;
	}

	if (this->m_MuunItemPeriodData[i].bIsUsed == false)
	{
		return;
	}

	LPOBJ lpUserObj = this->m_MuunItemPeriodData[i].lpUserObj;

	if (lpUserObj == NULL || lpUserObj->Type != OBJ_USER || lpUserObj->Connected != PLAYER_PLAYING)
	{
		return;
	}

	this->CheckEquipMuunItemConditionProc(lpUserObj);

	bool bChanged = false;

	for (int iItemSlotIndex = 0; iItemSlotIndex < MUUN_INVENTORY_SIZE; iItemSlotIndex++)
	{
		MUUNITEMDATA & ItemData = this->m_MuunItemPeriodData[i].ItemData[iItemSlotIndex];

		if (ItemData.bIsUsed == false)
		{
			continue;
		}

		if (ItemData.bIsSetPeriod == true)
		{
			if (this->CheckMuunPeriodExpireDate(ItemData.lItemExpireDate) == false)
			{
				continue;
			}

			char szExpireDate[32] = "";
			tm * lpExpire = localtime(&ItemData.lItemExpireDate);

			if (lpExpire != NULL)
			{
				strftime(szExpireDate, sizeof(szExpireDate), "%Y:%m:%d %H:%M", lpExpire);
			}

			g_Log.Add("[MuunSystem][Expired] [%s][%s] Item:[%d(%s)] serial:[%I64d] ExpireDate:[%I64d(%s)]",
				lpUserObj->AccountID, lpUserObj->Name, ItemData.wItemCode, ItemAttribute[ItemData.wItemCode].Name, ItemData.dwSerial, (INT64)ItemData.lItemExpireDate, szExpireDate);

			this->RemovePeriodMunnItemData(lpUserObj, ItemData.wItemCode, ItemData.dwSerial);
			this->GDReqMuunPeriodItemInfoExpire(lpUserObj, ItemData.wItemCode, ItemData.dwSerial);
			ItemData.Clear();
			bChanged = true;
		}

		else
		{
			if (ItemData.pCMuunInfo == NULL)
			{
				g_Log.Add("[MuunSystem][Error] pCMuunInfo is NULL [%s][%s] [%d]", lpUserObj->AccountID, lpUserObj->Name, __LINE__);
				continue;
			}

			if (this->IsAddOptionExpired(ItemData.pCMuunInfo) == true)
			{
				this->RemovePeriodMunnItemData(lpUserObj, ItemData.wItemCode, ItemData.dwSerial);
				ItemData.Clear();
				bChanged = true;
			}
		}
	}

	if (bChanged == true)
	{
		GCMuunInventoryItemListSend(lpUserObj->m_Index);
		this->GCSendMuunPeriodSetItemList(lpUserObj);
	}
}

bool CMuunSystem::ClearPeriodMuunItemData(OBJECTSTRUCT *lpObj, WORD wItemCode, UINT64 dwSerial)
{
	bool result;
	signed int iItemSlotIndex; 

	if (lpObj)
	{
		if (lpObj->Type == OBJ_USER && lpObj->Connected >= PLAYER_LOGGED)
		{
			if (this->IsMuunItem(wItemCode))
			{
				int i = lpObj->m_iMuunItmePeriodDataIndex;
				if (this->m_MuunItemPeriodData[i].bIsUsed == TRUE)
				{
					for (iItemSlotIndex = 0; iItemSlotIndex < MUUN_INVENTORY_SIZE; ++iItemSlotIndex)
					{
						if (this->m_MuunItemPeriodData[i].ItemData[iItemSlotIndex].bIsUsed == 1
							&& this->m_MuunItemPeriodData[i].ItemData[iItemSlotIndex].wItemCode == wItemCode
							&& this->m_MuunItemPeriodData[i].ItemData[iItemSlotIndex].dwSerial == dwSerial)
						{
							this->m_MuunItemPeriodData[i].ItemData[iItemSlotIndex].Clear();
							return 1;
						}
					}
				}
				result = 0;
			}
			else
			{
				result = 0;
			}
		}
		else
		{
			result = 0;
		}
	}
	else
	{
		result = 0;
	}
	return result;
}

bool CMuunSystem::RemovePeriodMunnItemData(OBJECTSTRUCT *lpObj, WORD wItemCode, UINT64 dwSerial)
{
	bool result; 
	int iInventoryPosition; 

	if (lpObj)
	{
		if (lpObj->Type == 1 && lpObj->Connected >= 2)
		{
			iInventoryPosition = this->GetItemFromMuunInventory(lpObj, wItemCode, dwSerial);
			if (iInventoryPosition == -1)
			{
				result = 0;
			}
			else
			{
				this->SetDisableMuunItemToExpire(lpObj, iInventoryPosition);
				result = 1;
			}
		}
		else
		{
			result = 0;
		}
	}
	else
	{
		result = 0;
	}
	return result;
}

bool CMuunSystem::SetDisableMuunItemToExpire(OBJECTSTRUCT *lpObj, int iInventoryPosition)
{
	bool result; 

	if (lpObj)
	{
		if (lpObj->Connected >= 2 || lpObj->Type == 1)
		{
			if (iInventoryPosition == -1)
			{
				result = 0;
			}
			else
			{
				lpObj->pMuunInventory[iInventoryPosition].SetMuunItemPeriodExpire();
				if (iInventoryPosition < MAX_MUUN_EFFECT_LIST)
				{
					if (lpObj->pMuunInventory[iInventoryPosition].IsItem() == 1)
						this->CalCharacterStat(lpObj->m_Index,lpObj->m_MuunEffectList[iInventoryPosition].nOptType);
				}
				GCMuunInventoryItemListSend(lpObj->m_Index);
				result = 1;
			}
		}
		else
		{
			result = 0;
		}
	}
	else
	{
		result = 0;
	}
	return result;
}

void CMuunSystem::CheckMuunItemConditionLevelUp(OBJECTSTRUCT *lpObj)
{
	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; ++i)	// the option rows depend on the player level
	{
		if (lpObj->pMuunInventory[i].IsItem() == TRUE)
		{
			this->SetUserMuunEffect(lpObj, lpObj->pMuunInventory[i].m_Type, lpObj->pMuunInventory[i].m_Level, i);
		}
	}

	int nMaxLv; 
	CMuunOpt *pCMuunInfo; 
	int iRet = -1;
	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; ++i)
	{
		if (lpObj->pMuunInventory[i].IsItem())
		{
			pCMuunInfo = lpObj->m_MuunEffectList[i].pCMuunOpt;
			if (!pCMuunInfo)
				return;
			if (pCMuunInfo->GetConditionType(lpObj->m_MuunEffectList[i].bTempestCondition) == 2)
			{
				int nMinLv = pCMuunInfo->GetConditionVal1(lpObj->m_MuunEffectList[i].bTempestCondition);
				nMaxLv = pCMuunInfo->GetConditionVal2(lpObj->m_MuunEffectList[i].bTempestCondition);
				if (nMinLv > lpObj->Level || nMaxLv < lpObj->Level)
				{
					if (lpObj->m_MuunEffectList[i].bOptEnable == 1)
					{
						lpObj->m_MuunEffectList[i].bOptEnable = 0;
						iRet = 0;
					}
				}
				else
				{
					if (!lpObj->m_MuunEffectList[i].bOptEnable)
					{
						lpObj->m_MuunEffectList[i].bOptEnable = 1;
						iRet = 1;
					}
				}
				if (iRet > -1)
				{
					this->GCSendConditionStatus(lpObj->m_Index, i, iRet);
					this->CalCharacterStat(lpObj->m_Index,lpObj->m_MuunEffectList[i].pCMuunOpt);
				}
			}
		}
	}
}

// dump 140559070 (master level up 140527F85, and the normal level up of Blood Castle 1402F5F1A, Chaos Castle 140367B7B,
// Crywolf MVP 140394AA6, Doppelganger 1403AFB7B and the multiple level EXP potions 1406A428E / 1406A4941): every equipped
// Muun whose option row (MuunOption.xml PlayerMinLevel / PlayerMaxLevel, -1 = no limit) no longer covers Level +
// MasterLevel gets its effect again for the new level (SetUserMuunEffect 140550B70) and its condition checked
void CMuunSystem::CheckMuunItemPlayerLevelRange(OBJECTSTRUCT *lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->bMuunInventoryLoad == false || lpObj->pMuunInventory == NULL || lpObj->bMuunInfoLoad == false)
	{
		return;
	}

	int iPlayerLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		if (lpObj->pMuunInventory[i].IsItem() == FALSE)
		{
			continue;
		}

		CMuunOpt * pCMuunOpt = lpObj->m_MuunEffectList[i].pCMuunOpt;

		if (pCMuunOpt == NULL || pCMuunOpt->IsPlayerLevel(iPlayerLevel) == true)
		{
			continue;
		}

		this->SetUserMuunEffect(lpObj, lpObj->pMuunInventory[i].m_Type, lpObj->pMuunInventory[i].m_Level, i);
		this->CheckEquipMuunItemConditionPos(lpObj, i);
	}
}

// dump 140554CD0: condition of one equipped Muun; the last status sent per slot (PlayerData+0x11AA8, here
// m_btMuunConditionStatus) is kept and 4E:07 goes only when it changes, the stats are recalculated every time
void CMuunSystem::CheckEquipMuunItemConditionPos(OBJECTSTRUCT *lpObj, int iEquipPos)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (iEquipPos < 0 || iEquipPos >= MAX_MUUN_EFFECT_LIST)
	{
		g_Log.Add("[MuunSystem][Error] Muun Equip Pos [%s][%s] [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (lpObj->pMuunInventory[iEquipPos].IsItem() == FALSE)
	{
		return;
	}

	int iRet = this->CheckMuunItemCondition(lpObj, &lpObj->m_MuunEffectList[iEquipPos], lpObj->m_MuunEffectList[iEquipPos].pCMuunOpt);

	if (iRet > -1)
	{
		if (lpObj->m_btMuunConditionStatus[iEquipPos] != iRet)
		{
			lpObj->m_btMuunConditionStatus[iEquipPos] = iRet;
			this->GCSendConditionStatus(lpObj->m_Index, iEquipPos, iRet);	// dump 1405529E0
		}

		this->CalCharacterStat(lpObj->m_Index, lpObj->m_MuunEffectList[iEquipPos].pCMuunOpt);
	}
}

void CMuunSystem::CheckEquipMuunItemCondition(OBJECTSTRUCT *lpObj)
{
	 int iRet; 

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; ++i)
	{
		if (lpObj->pMuunInventory[i].IsItem() == 1)
		{
			iRet = this->CheckMuunItemCondition(lpObj,&lpObj->m_MuunEffectList[i],lpObj->m_MuunEffectList[i].pCMuunOpt);
			if (iRet > -1)
				this->CalCharacterStat(lpObj->m_Index,lpObj->m_MuunEffectList[i].pCMuunOpt);
			if (iRet < 0)
				iRet = 0;
			lpObj->m_btMuunConditionStatus[i] = iRet;	// keeps the 4E:07 cache of CheckEquipMuunItemConditionPos / Proc in step with what was sent
			this->GCSendConditionStatus(lpObj->m_Index, i, iRet);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140554DD0 (from CheckMuunItemPeriodData 1405543B0): play time condition of the three
// equipped Muuns; 4E:07 only when the status differs from the last one sent (PlayerData+0x11AA8), stats recalculated always
void CMuunSystem::CheckEquipMuunItemConditionProc(OBJECTSTRUCT *lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; ++i)
	{
		if (lpObj->pMuunInventory[i].IsItem() == 1)
		{
			int iRet = this->CheckMuunItemConditionProc(&lpObj->m_MuunEffectList[i], lpObj->m_MuunEffectList[i].pCMuunOpt);

			if (iRet > -1)
			{
				if (lpObj->m_btMuunConditionStatus[i] != iRet)
				{
					lpObj->m_btMuunConditionStatus[i] = iRet;
					this->GCSendConditionStatus(lpObj->m_Index, i, iRet);
				}

				this->CalCharacterStat(lpObj->m_Index, lpObj->m_MuunEffectList[i].pCMuunOpt);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140554B20 (gObjMoveGate 14068E249): on a gate move each of the three equipped Muuns with a
// map condition (type 1) is switched on when the destination map is its condition map and off when it is not; 4E:07 and the
// stats recalculation only when its state changes
void CMuunSystem::CheckMuunItemMoveMapConditionMap(OBJECTSTRUCT *lpObj, int iMapNumber)
{
	if (lpObj->Type != OBJ_USER || lpObj->bMuunInventoryLoad == false || lpObj->pMuunInventory == NULL)
	{
		return;
	}

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		if (lpObj->pMuunInventory[i].IsItem() == FALSE || lpObj->m_MuunEffectList[i].nConditionType != 1)
		{
			continue;
		}

		_tagMUUN_EFFECT_LIST * lpEffect = &lpObj->m_MuunEffectList[i];

		if (lpEffect->nConditionVal1 == iMapNumber)
		{
			if (lpEffect->bOptEnable == true)
			{
				continue;
			}

			lpEffect->bOptEnable = true;
		}
		else
		{
			if (lpEffect->bOptEnable == false)
			{
				continue;
			}

			lpEffect->bOptEnable = false;
		}

		// port: the 4E:07 cache (m_btMuunConditionStatus) is kept in step with what was sent; the dump leaves its +0x11AA8 cache
		// stale here, so a later CheckEquipMuunItemConditionPos could skip a needed 4E:07
		lpObj->m_btMuunConditionStatus[i] = lpEffect->bOptEnable == true ? 1 : 0;
		this->GCSendConditionStatus(lpObj->m_Index, i, lpObj->m_btMuunConditionStatus[i]);
		this->CalCharacterStat(lpObj->m_Index, lpEffect->pCMuunOpt);
	}
}

void CMuunSystem::CalCharacterStat(int aIndex, CMuunOpt *pCMuunInfo)
{
	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] CalCharacterStat() pCMuunInfo is NULL [%d]", __LINE__);
		return;
	}

	if (pCMuunInfo->GetOptType() == 7 || pCMuunInfo->GetOptType() == 1)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}
}

void CMuunSystem::CalCharacterStat( int aIndex, int iOptType)
{
	if (iOptType == 7 || iOptType == 1)
	{
		gObjCalCharacter.CalcCharacter(aIndex);
	}
}

int CMuunSystem::CheckMuunItemCondition(OBJECTSTRUCT * lpObj, _tagMUUN_EFFECT_LIST *pUserMuunEffect, CMuunOpt *pCMuunInfo)
{
	if (pCMuunInfo == NULL)
	{
		g_Log.Add("[MuunSystem][Error] CheckMuunItemCondition() pCMuunInfo is NULL [%s][%s] [%d]", lpObj->AccountID, lpObj->Name, __LINE__);
		return -1;
	}

	switch (pCMuunInfo->GetConditionType(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition))
	{
		case 3:
			return this->ChkMuunOptConditionTime(pUserMuunEffect, pCMuunInfo);
		case 4:
			return this->ChkMuunOptConditionDay(pUserMuunEffect, pCMuunInfo);
		case 2:
			return this->ChkMuunOptConditionLevel(lpObj, pUserMuunEffect, pCMuunInfo);
		case 1:
			return this->ChkMuunOptConditionMap(lpObj, pUserMuunEffect, pCMuunInfo);
		default:
			return -1;
	}
}

int CMuunSystem::CheckMuunItemConditionProc( _tagMUUN_EFFECT_LIST *pUserMuunEffect, CMuunOpt *pCMuunInfo)
{
	int result; 
	int iRet; 

	if (pCMuunInfo)
	{
		iRet = -1;
		int iConditionType = pCMuunInfo->GetConditionType(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition);
		if (iConditionType == 3)
		{
			iRet = this->ChkMuunOptConditionTime(pUserMuunEffect, pCMuunInfo);
		}
		else
		{
			if (iConditionType == 4)
				iRet = this->ChkMuunOptConditionDay(pUserMuunEffect, pCMuunInfo);
		}
		result = iRet;
	}
	else
	{
		g_Log.Add(
			"[MuunSystem][Error] CheckMuunItemConditionProc() pCMuunInfo is NULL [%d]",
			__LINE__);
		result = -1;
	}
	return result;
}

int CMuunSystem::ChkMuunOptConditionTime(_tagMUUN_EFFECT_LIST *pUserMuunEffect, CMuunOpt *pCMuunInfo)
{
	if (pCMuunInfo == NULL)
	{
		g_Log.Add("[MuunSystem][Error] ChkMuunOptConditionTime() pCMuunInfo is NULL [%d]",__LINE__);
		return -1;
	}

	SYSTEMTIME tmToDay;
	int nStartTime = pCMuunInfo->GetConditionVal1(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition);
	int nEndTime = pCMuunInfo->GetConditionVal2(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition);
	GetLocalTime(&tmToDay);

	if (tmToDay.wHour < nStartTime || tmToDay.wHour >= nEndTime)
	{
		if (pUserMuunEffect->bOptEnable == TRUE)
		{
			pUserMuunEffect->bOptEnable = FALSE;
			return FALSE;
		}
	}

	else
	{
		if (pUserMuunEffect->bOptEnable == FALSE)
		{
			pUserMuunEffect->bOptEnable = TRUE;
			return TRUE;
		}
	}

	return -1;
}

int CMuunSystem::ChkMuunOptConditionDay( _tagMUUN_EFFECT_LIST *pUserMuunEffect, CMuunOpt *pCMuunInfo)
{
	SYSTEMTIME tmToDay; 
	char DayOfWeek[7] = { 64, 32, 16, 8, 4, 2, 1 };

	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] ChkMuunOptConditionDay() pCMuunInfo is NULL [%d]", __LINE__);
		return -1;
	}

	GetLocalTime(&tmToDay);

	if ((pCMuunInfo->GetConditionVal1(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition) & DayOfWeek[tmToDay.wDayOfWeek]) != DayOfWeek[tmToDay.wDayOfWeek])
	{
		if (pUserMuunEffect->bOptEnable == TRUE)
		{
			pUserMuunEffect->bOptEnable = FALSE;
			return FALSE;
		}
	}

	else
	{
		if (pUserMuunEffect->bOptEnable == FALSE)
		{
			pUserMuunEffect->bOptEnable = TRUE;
			return TRUE;
		}
	}

	return -1;
}

int CMuunSystem::ChkMuunOptConditionLevel(OBJECTSTRUCT *lpObj, _tagMUUN_EFFECT_LIST *pUserMuunEffect, CMuunOpt *pCMuunInfo)
{
	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] ChkMuunOptConditionLevel() pCMuunInfo is NULL [%d]", __LINE__);
		return -1;
	}

	if (lpObj->Type != OBJ_USER)
	{
		g_Log.Add("[MuunSystem][Error] ChkMuunOptConditionLevel() lpObj->Type != OBJ_USER", __LINE__);
		return -1;
	}

	int nMinLv = pCMuunInfo->GetConditionVal1(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition);
	int nMaxLv = pCMuunInfo->GetConditionVal2(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition);

	if (nMinLv > (lpObj->Level+lpObj->m_PlayerData->MasterLevel) || nMaxLv < (lpObj->Level+lpObj->m_PlayerData->MasterLevel))
	{
		pUserMuunEffect->bOptEnable = FALSE;
		return FALSE;
	}

	else
	{
		pUserMuunEffect->bOptEnable = TRUE;
		return TRUE;
	}
}

int CMuunSystem::ChkMuunOptConditionMap(OBJECTSTRUCT *lpObj, _tagMUUN_EFFECT_LIST *pUserMuunEffect, CMuunOpt *pCMuunInfo)
{
	if (!pCMuunInfo)
	{
		g_Log.Add("[MuunSystem][Error] ChkMuunOptConditionMap() pCMuunInfo is NULL [%d]", __LINE__);
		return -1;
	}
		
	if (pCMuunInfo->GetConditionVal1(pUserMuunEffect != NULL && pUserMuunEffect->bTempestCondition) == lpObj->MapNumber)
	{
		pUserMuunEffect->bOptEnable = TRUE;
		return TRUE;
	}

	else
	{
		pUserMuunEffect->bOptEnable = FALSE;
		return FALSE;
	}
}

int CMuunSystem::GetItemFromMuunInventory(OBJECTSTRUCT *lpObj, WORD wItemCode, UINT64 dwSerial)
{
	if(!lpObj)
	{
		return -1;
	}

	if(lpObj->Type != OBJ_USER)
	{
		return -1;
	}

	if(lpObj->Connected < PLAYER_LOGGED)
	{
		return -1;
	}

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pMuunInventory[i].IsItem() == TRUE && lpObj->pMuunInventory[i].m_Type == wItemCode && lpObj->pMuunInventory[i].GetNumber() == dwSerial)
		{
			return i;
		}
	}

	return -1;
}

time_t CMuunSystem::GetCurrentDate()
{
	return time(NULL);
}

time_t CMuunSystem::GetExpireDate(int iDuration)
{
	time_t expiretime = time(NULL);

	expiretime += iDuration;

	return expiretime;
}

time_t CMuunSystem::GetLeftDate(time_t ExpireDate)
{
	time_t currtime = time(NULL);
	time_t difftime = ExpireDate - currtime;

	return difftime;
}

// SetPeriod 1 between OptionStartDate and OptionEndDate; 2/3 count from the drop date (IGC_Muun_Period, IsSetPeriodMuun)
bool CMuunSystem::IsAddOptionExpired(CMuunInfo *pCMuunInfo)
{
	if (pCMuunInfo->GetSetPeriod() != MUUN_PERIOD_DATE)
	{
		return false;
	}

	return this->CheckAddOptionExpireDate(pCMuunInfo->GetAddOptStart(), pCMuunInfo->GetAddOptEnd());
}

bool CMuunSystem::CheckAddOptionExpireDate(time_t dwStartDate, time_t dwEndDate)
{
	bool result; 
	int dwCurrentDate; 

	dwCurrentDate = this->GetCurrentDate();
	if (dwCurrentDate >= dwStartDate)
		result = dwCurrentDate < dwStartDate || dwCurrentDate >dwEndDate;
	else
		result = 0;
	return result;
}

void CMuunSystem::MsgIsMuunItemActive(OBJECTSTRUCT *lpObj, int iPos)
{
	//trash

}

bool CMuunSystem::LoadScriptMuunExchange(char *lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[MuunSystem] Cannot load %s file! (%s)", lpszFileName, res.description());
		return false;
	}

	pugi::xml_node main = file.child("MuunSystem");
	pugi::xml_node energy_converter = main.child("EnergyConvertSettings");

	this->m_iStoneOfEvolutionPt = energy_converter.attribute("StoneOfEvolutionPoint").as_int();

	int iCount = 0;

	for (pugi::xml_node muun = energy_converter.child("Muun"); muun; muun = muun.next_sibling())
	{
		if (iCount >= 8)
		{
			g_Log.MsgBox("Exceed max entries (StoneOfEvolutionPoint)");
			break;
		}

		this->m_stEnergyGeneratorPoint[iCount].iRank = muun.attribute("Rank").as_int();
		this->m_stEnergyGeneratorPoint[iCount].iRankPt = muun.attribute("RankPoint").as_int();
		this->m_stEnergyGeneratorPoint[iCount].iMuunLv = muun.attribute("Level").as_int();
		this->m_stEnergyGeneratorPoint[iCount].iMuunLvPt = muun.attribute("LevelPoint").as_int();
		iCount++;
	}

	pugi::xml_node required_items = main.child("RequiredItemsExchange");
	iCount = 0;

	for (pugi::xml_node item = required_items.child("Item"); item; item = item.next_sibling())
	{
		if (iCount >= 10)
		{
			g_Log.MsgBox("Exceed max entries (RequiredItemsExchange)");
			break;
		}

		this->m_stMuunExchangeInfo[iCount].iItemType = item.attribute("Cat").as_int();
		this->m_stMuunExchangeInfo[iCount].iItemIndex = item.attribute("Index").as_int();
		this->m_stMuunExchangeInfo[iCount].iInvenChk = item.attribute("InventoryCheck").as_int();
		this->m_stMuunExchangeInfo[iCount].iItemCnt = item.attribute("ItemCount").as_int();
		this->m_stMuunExchangeInfo[iCount].iItemBagIndex = item.attribute("ItemBagIndex").as_int();
		iCount++;
	}

	pugi::xml_node bag_list = main.child("BagListSettings");
	iCount = 0;

	for (pugi::xml_node bag = bag_list.child("Bag"); bag; bag = bag.next_sibling())
	{
		if (iCount >= 20)
		{
			g_Log.MsgBox("Exceed max entries (BagListSettings)");
			break;
		}

		this->m_stMuunExchangeItembag[iCount].iIndex = bag.attribute("Index").as_int();
		this->m_stMuunExchangeItembag[iCount].iItemType = bag.attribute("ItemCat").as_int();
		this->m_stMuunExchangeItembag[iCount].iItemIndex = bag.attribute("ItemIndex").as_int();
		this->m_stMuunExchangeItembag[iCount].iMinLv = bag.attribute("ItemMinLevel").as_int();
		this->m_stMuunExchangeItembag[iCount].iMaxLv = bag.attribute("ItemMaxLevel").as_int();
		this->m_stMuunExchangeItembag[iCount].iSkill = bag.attribute("Skill").as_int();
		this->m_stMuunExchangeItembag[iCount].iLuck = bag.attribute("Luck").as_int();
		this->m_stMuunExchangeItembag[iCount].iAddOpt = bag.attribute("Option").as_int();
		this->m_stMuunExchangeItembag[iCount].iExItem = bag.attribute("Exc").as_int();
		this->m_stMuunExchangeItembag[iCount].iStoneMuunItemType = bag.attribute("MuunEvoItemCat").as_int();
		this->m_stMuunExchangeItembag[iCount].iStoneMuunItemIndex = bag.attribute("MuunEvoItemIndex").as_int();
		this->m_stMuunExchangeItembag[iCount].iInvenChk = bag.attribute("InventoryCheck").as_int();
		iCount++;
	}

	return true;
}

void CMuunSystem::CGMuunExchangeItem(PMSG_REQ_MUUN_EXCHANGE *lpMsg, int aIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}
    
	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	BYTE nSelect = lpMsg->btSelect;

	if (nSelect >= 10)
	{
		g_Log.Add("[MuunSystem][MuunExchange][Error][%s][%s] Select Over %d [%s, %d]", gObj[aIndex].AccountID, gObj[aIndex].Name, nSelect, __FILE__, __LINE__);
		return;
	}

	if (g_PersonalStore.IsTransaction(&gObj[aIndex]) == true)	// dump 140555E16
	{
		this->SendMsgMuunExchange(aIndex, 1);
		return;
	}

	if (this->ChkMuunExchangeInvenNeedItem(&gObj[aIndex], nSelect, 0) == FALSE)
	{
		g_Log.Add("[MuunSystem][MuunExchange][FAIL][%s][%s] Lack of Materials", gObj[aIndex].AccountID, gObj[aIndex].Name);

		this->SendMsgMuunExchange(aIndex, 1);
		return;
	}
          
	if (this->ChkMuunExchangeInvenEmpty(&gObj[aIndex], nSelect) == FALSE)
	{
		g_Log.Add("[MuunSystem][MuunExchange][FAIL][%s][%s] Not Empty Space", gObj[aIndex].AccountID, gObj[aIndex].Name);

		this->SendMsgMuunExchange(aIndex, 2);
		return;
	}
            
	this->GDMuunExchangeInsertInven(&gObj[aIndex], nSelect);
}

bool CMuunSystem::GDMuunExchangeInsertInven(LPOBJ lpObj, int iSelect)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return false;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return false;
	}
	
	float fDur = 0.0;
	int iType = 0;
	int iLevel = 0;
	BYTE Y = 0;
	int iOption1 = 0;
	int iOption2 = 0;
	int iOption3 = 0;
	int iExOption = 0;
	int nSelect = iSelect;

	int nItemBagIndex = this->m_stMuunExchangeInfo[iSelect].iItemBagIndex;
	int level = 0;

	if (this->m_stMuunExchangeItembag[nItemBagIndex].iMinLv == this->m_stMuunExchangeItembag[nItemBagIndex].iMaxLv)
	{
		level = this->m_stMuunExchangeItembag[nItemBagIndex].iMinLv;
	}

	else
	{
		int sub = this->m_stMuunExchangeItembag[nItemBagIndex].iMaxLv- this->m_stMuunExchangeItembag[nItemBagIndex].iMinLv + 1;
		level = this->m_stMuunExchangeItembag[nItemBagIndex].iMinLv + rand() % sub;
	}

	iLevel = level;
	iType = ItemGetNumberMake(this->m_stMuunExchangeItembag[nItemBagIndex].iItemType,this->m_stMuunExchangeItembag[nItemBagIndex].iItemIndex);

	if ( iType == -1 )
	{
		return false;
	}

	BYTE SocketOption[5];
	memset(SocketOption, -1, sizeof(SocketOption));

	if (this->IsStoneofEvolution(iType) == true)
	{
		int nItemIndex = this->m_stMuunExchangeItembag[nItemBagIndex].iStoneMuunItemIndex;
		SocketOption[0] = (nItemIndex + (this->m_stMuunExchangeItembag[nItemBagIndex].iStoneMuunItemType << 9)) >> 8;
		SocketOption[1] = nItemIndex;
	}
		
	if (this->m_stMuunExchangeItembag[nItemBagIndex].iSkill)
	{
		iOption1 = TRUE;
	}

	if (this->m_stMuunExchangeItembag[nItemBagIndex].iLuck)
	{
		iOption2 = FALSE;
		
		if ((rand() % 2) == 0)
		{
			iOption2 = TRUE;
		}
	}
		
	LPITEM_ATTRIBUTE ItemAttribute = GetItemAttr(iType);

	if (ItemAttribute == NULL)
	{
		return false;
	}
			
	if (this->m_stMuunExchangeItembag[nItemBagIndex].iExItem)
	{
		iExOption = g_ItemOptionTypeMng.CommonExcOptionRand(ItemAttribute->ItemKindA);
		iOption2 = FALSE;
		iOption1 = TRUE;
		iLevel = 0;
	}

	if (this->m_stMuunExchangeItembag[nItemBagIndex].iAddOpt)
	{
		if ((rand() % 5) == 0)
		{
			iOption3 = 3;
		}
		
		else
		{
			iOption3 = rand() % 3;
		}
	}

	if ( iType == ITEMGET(12,15) || iType == ITEMGET(14,13) || iType == ITEMGET(14,14) )
	{
		iOption1 = FALSE;
		iOption2 = FALSE;
		iOption3 = FALSE;
		iLevel = 0;
	}

	if ( iType == ITEMGET(14, 70) || iType == ITEMGET(14,71) )
		fDur = 50.0;

	if ( iType == ITEMGET(14,85) || iType == ITEMGET(14,86) || iType == ITEMGET(14,87) )
		fDur = 10.0;

	if ( iType == ITEMGET(14,53) )
		fDur = 10.0;

	ItemSerialCreateSend(lpObj->m_Index, 218, nSelect, Y, iType, iLevel, fDur, iOption1, iOption2, iOption3, lpObj->m_Index, iExOption, 0, 0, SocketOption, 0);

	g_Log.Add("[MuunSystem][MuunExchange][ItemSerialCreateSend] [%s][%s] : Item:(%s)%d Level:%d op1:%d op2:%d op3:%d ExOp:%d",
		lpObj->AccountID, lpObj->Name, ItemAttribute->Name, iType, iLevel, iOption1, iOption2, iOption3, iExOption);
	return true;
}

BYTE CMuunSystem::DGMuunExchangeInsertInven(LPOBJ lpObj, CItem CreateItem, int iSelect)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return false;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return false;
	}

	BYTE btRet = -1;
	int nItemBagIndex = this->m_stMuunExchangeInfo[iSelect].iItemBagIndex;
	int nChkInven = this->m_stMuunExchangeItembag[nItemBagIndex].iInvenChk;

	if (this->ChkAndDelItemMuunExchange(lpObj, iSelect) == false)
	{
		g_Log.Add("[MuunSystem][MuunExchange][ItemSerialCreateRecv][ItemDelFail][%s][%s][%d]",
			lpObj->AccountID, lpObj->Name, iSelect);
		return btRet;
	}

	if (nChkInven == 22)
	{
		btRet = gObjMuunInventoryInsertItem(lpObj->m_Index, CreateItem);

		if (btRet != 0xFF)
		{
			GSProtocol.GCMuunInventoryItemOneSend(lpObj->m_Index, btRet);
			this->SendMsgMuunExchange(lpObj->m_Index, 0);
			return btRet;
		}
	}

	else if (nChkInven == 0)
	{
		btRet = gObjInventoryInsertItem(lpObj->m_Index, CreateItem);

		if (btRet != 0xFF)
		{
			GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btRet);
			this->SendMsgMuunExchange(lpObj->m_Index, 0);
			return btRet;
		}
	}

	else
	{
		g_Log.Add("[MuunSystem][MuunExchange][Error][%s][%s] DGMuunExchangeInsertInven() ChkInven %d [%s, %d]",
			lpObj->AccountID, lpObj->Name, nChkInven, __FILE__, __LINE__);

		return btRet;
	}

	this->SendMsgMuunExchange(lpObj->m_Index, 2);
	g_Log.Add("[MuunSystem][MuunExchange][FAIL][%s][%s] Not Empty Space", lpObj->AccountID, lpObj->Name);
	return btRet;
}

bool CMuunSystem::ChkAndDelItemMuunExchange(LPOBJ lpObj, int iSelect)
{
	int ItemPos[10];
	memset(ItemPos, -1, sizeof(ItemPos));

	int nNeedItemCnt = this->m_stMuunExchangeInfo[iSelect].iItemCnt;
	int nNeedItemNum = ITEMGET(this->m_stMuunExchangeInfo[iSelect].iItemType, this->m_stMuunExchangeInfo[iSelect].iItemIndex);
	int nChkInven = this->m_stMuunExchangeInfo[iSelect].iInvenChk;

	if (this->ChkMuunExchangeInvenNeedItem(lpObj, iSelect, ItemPos) == false)
	{
		return false;
	}

	if (nChkInven == 22)
	{
		for (int nMuunInven = 0; nMuunInven < nNeedItemCnt; nMuunInven++)
		{
			int nItemPos =  ItemPos[nMuunInven];

			if (nItemPos == -1)
			{
				break;
			}

			if (lpObj->pMuunInventory[nItemPos].IsItem() == TRUE &&
				lpObj->pMuunInventory[nItemPos].m_Type == nNeedItemNum)
			{
				BYTE NewOption[MAX_EXOPTION_SIZE];
				ItemIsBufExOption(NewOption, &lpObj->pMuunInventory[nItemPos]);

				g_Log.Add("[MuunSystem][MuunExchange] Delete MuunInven Item [%s][%s] Delete Item Info - Item:[%s,%d,%d,%d,%d] serial:[%I64d][%d] Ex:[%d,%d,%d,%d,%d,%d,%d] Set[%d] 380:[%d] HO:[%d,%d] SC[%d,%d,%d,%d,%d] BonusOption[%d]",
					lpObj->AccountID, lpObj->Name, lpObj->pMuunInventory[nItemPos].GetName(), lpObj->pMuunInventory[nItemPos].m_Level, lpObj->pMuunInventory[nItemPos].m_Option1, lpObj->pMuunInventory[nItemPos].m_Option2, lpObj->pMuunInventory[nItemPos].m_Option3,
					lpObj->pMuunInventory[nItemPos].m_Number, (int)lpObj->pMuunInventory[nItemPos].m_Durability, NewOption[0], NewOption[1], NewOption[2], NewOption[3], NewOption[4], NewOption[5], NewOption[6], lpObj->pMuunInventory[nItemPos].m_SetOption,
					lpObj->pMuunInventory[nItemPos].m_ItemOptionEx >> 7, g_kJewelOfHarmonySystem.GetItemStrengthenOption(&lpObj->pMuunInventory[nItemPos]), g_kJewelOfHarmonySystem.GetItemOptionLevel(&lpObj->pMuunInventory[nItemPos]),
					lpObj->pMuunInventory[nItemPos].m_SocketOption[0], lpObj->pMuunInventory[nItemPos].m_SocketOption[1], lpObj->pMuunInventory[nItemPos].m_SocketOption[2], lpObj->pMuunInventory[nItemPos].m_SocketOption[3], lpObj->pMuunInventory[nItemPos].m_SocketOption[4],
					lpObj->pMuunInventory[nItemPos].m_BonusSocketOption);

				this->ClearPeriodMuunItemData(lpObj, lpObj->pMuunInventory[nItemPos].m_Type, lpObj->pMuunInventory[nItemPos].m_Number);
				lpObj->pMuunInventory[nItemPos].Clear();
				GSProtocol.GCMuunInventoryItemDeleteSend(lpObj->m_Index, nItemPos, 1);
			}
		}
	}

	else if (nChkInven == 0)	// dump 1405568F1: gObjDeleteItemCount of the needed count, stacks lose their durability
	{
		// the dump deletes from slot 0 (equipment included) what was counted in the bags 12..203: only the bags are used here
		gObjDeleteItemOverlapCount(lpObj, nNeedItemNum, nNeedItemCnt, "MuunExchange");
	}

	else
	{
		g_Log.Add("[MuunSystem][MuunExchange][Error][%s][%s] ChkAndDelItemMuunExchange() ChkInven %d [%s, %d]",
			lpObj->AccountID, lpObj->Name, nChkInven, __FILE__, __LINE__);

		return false;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1405569A0: a stacked item (IsOverlapItem) counts its durability, any other item 1
bool CMuunSystem::ChkMuunExchangeInvenNeedItem(int & iItemCnt, int iInvenPos, int iNeedItemCnt, int iInvenItemNum, int iNeedItemNum, int * ItemPos, BYTE btDurability)
{
	if (iInvenItemNum != iNeedItemNum)
	{
		return false;
	}

	if (ItemPos != 0)
	{
		if (iItemCnt < 10)
		{
			ItemPos[iItemCnt] = iInvenPos;
		}
	}

	iItemCnt += (IsOverlapItem(iInvenItemNum) != 0) ? btDurability : 1;

	if (iItemCnt < iNeedItemCnt)
	{
		return false;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140556A00: Muun bag slots 3..102 (0..2 are the equipped Muuns) or inventory bags 12..203.
// For the Muun bag the dump passes the durability of pInventory[slot] instead of pMuunInventory[slot]: the Muun item is used
bool CMuunSystem::ChkMuunExchangeInvenNeedItem(LPOBJ lpObj, int iSelect, int *ItemPos)
{
	int nItemCnt = 0;
	int nNeedItemCnt = this->m_stMuunExchangeInfo[iSelect].iItemCnt;
	int nNeedItemNum = ITEMGET(this->m_stMuunExchangeInfo[iSelect].iItemType, this->m_stMuunExchangeInfo[iSelect].iItemIndex);
	int nChkInven = this->m_stMuunExchangeInfo[iSelect].iInvenChk;

	if ( nChkInven == 22 )
	{
		for (int nMuunInven = MAX_MUUN_EFFECT_LIST; nMuunInven < MUUN_INVENTORY_SIZE; nMuunInven++ )
		{
			CItem * lpItem = &lpObj->pMuunInventory[nMuunInven];

			if (lpItem->IsItem() == TRUE && this->ChkMuunExchangeInvenNeedItem(nItemCnt, nMuunInven, nNeedItemCnt, lpItem->m_Type, nNeedItemNum, ItemPos, (BYTE)lpItem->m_Durability) == TRUE)
			{
				return TRUE;
			}
		}
	}

	else if (nChkInven == 0)
	{
		for (int nInven = INVETORY_WEAR_SIZE; nInven < MAIN_INVENTORY_SIZE; nInven++ )
		{
			CItem * lpItem = &lpObj->pInventory[nInven];

			if (lpItem->IsItem() == TRUE && this->ChkMuunExchangeInvenNeedItem(nItemCnt, nInven, nNeedItemCnt, lpItem->m_Type, nNeedItemNum, ItemPos, (BYTE)lpItem->m_Durability) == TRUE)
			{
				return TRUE;
			}
		}
    }

	else
	{
		g_Log.Add("[MuunSystem][MuunExchange][Error][%s][%s] ChkMuunExchangeInvenNeedItem() ChkInven %d [%s, %d]",lpObj->AccountID,lpObj->Name, nChkInven, __FILE__, __LINE__);
		return FALSE;
	}

	g_Log.Add("[MuunSystem][MuunExchange][FAIL][%s][%s] Lack of Materials", lpObj->AccountID, lpObj->Name);
	
	this->SendMsgMuunExchange(lpObj->m_Index, 1);
	return false;
}

bool CMuunSystem::ChkMuunExchangeInvenEmpty(LPOBJ lpObj, int iSelect)
{
	int nChkInven = this->m_stMuunExchangeItembag[this->m_stMuunExchangeInfo[iSelect].iItemBagIndex].iInvenChk;

	if (nChkInven == 22)
	{
		if ( gObjChkMuunInventoryEmpty(lpObj) == 0xFF )
		{
			this->SendMsgMuunExchange(lpObj->m_Index, 2);
			return false;
		}
	}

	else if (nChkInven == 0)
	{
		if (CheckInventoryEmptySpace(lpObj, 4, 4) == FALSE)
		{
			this->SendMsgMuunExchange(lpObj->m_Index, 2);
			return false;
		}
	}

	else
	{
		g_Log.Add("[MuunSystem][MuunExchange][Error][%s][%s] ChkMuunExchangeInvenEmpty() ChkInven %d [%s, %d]",  lpObj->AccountID, lpObj->Name, nChkInven, __FILE__,__LINE__);
		return false;
	}

	return true;
}

void CMuunSystem::SendMsgMuunExchange(int aIndex, int iResult)
{
	PMSG_ANS_MUUN_EXCHANGE pMsg; 

	pMsg.btResult = iResult;
	PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x13, sizeof(pMsg));
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 140556CD0: the skills with a target (50 / 52 / 53 / 55) follow the owner's target; a player target of the Non-PvP ones
// is dropped by SendAttackMsg (14054E990)
void CMuunSystem::SetTarget(LPOBJ lpObj, int aTargetIndex)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		int nOptType = lpObj->m_MuunEffectList[i].nOptType;

		if (nOptType == MUUN_ATTACK_SKILL || nOptType == MUUN_ATTACK_SKILL_2 || nOptType == MUUN_ATTACK_SKILL_NONPVP || nOptType == MUUN_ATTACK_SKILL_2_NONPVP)
		{
			lpObj->m_MuunEffectList[i].nTargetIndex = aTargetIndex;
		}
	}
}

// dump 140556DB0
void CMuunSystem::ReSetTarget(LPOBJ lpObj, int aTargetIndex)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		int nOptType = lpObj->m_MuunEffectList[i].nOptType;

		if (nOptType == MUUN_ATTACK_SKILL || nOptType == MUUN_ATTACK_SKILL_2 || nOptType == MUUN_ATTACK_SKILL_NONPVP || nOptType == MUUN_ATTACK_SKILL_2_NONPVP)
		{
			lpObj->m_MuunEffectList[i].nTargetIndex = -1;
		}
	}
}

// S22 (dump 140556EA0): the muun or inventory pet shown over the character and the giant mount ride
void CMuunSystem::CGReqRideSelect(PMSG_MUUN_RIDE_SELECT *lpMsg, int aIndex)
{
	if(!ObjectMaxRange(aIndex))
		return;

	if(!gObjIsConnected(aIndex))
		return;

	LPOBJ lpObj = &gObj[aIndex];

	lpObj->m_wDisplayPetItem = -1;

	if ( (lpObj->MapNumber >= MAP_INDEX_CHAOSCASTLE1 && lpObj->MapNumber <= MAP_INDEX_CHAOSCASTLE6) ||
		lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE7 || lpObj->MapNumber == 97 )
	{
		return;
	}

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		if ( lpObj->pMuunInventory[i].m_Type == lpMsg->wItemNum )
		{
			lpObj->m_wDisplayPetItem = lpObj->pMuunInventory[i].m_Type;
			break;
		}
	}

	if ( lpObj->m_wDisplayPetItem == (WORD)-1 && lpMsg->wItemNum != (WORD)-1 )
	{
		for (int i = INVETORY_WEAR_SIZE; i < MAIN_INVENTORY_SIZE; i++)
		{
			if ( lpObj->pInventory[i].m_Type == lpMsg->wItemNum )
			{
				lpObj->m_wDisplayPetItem = lpObj->pInventory[i].m_Type;
				break;
			}
		}
	}

	WORD wDisplayPet = lpObj->m_wDisplayPetItem;

	lpObj->m_PlayerData->m_bGiantMountRide = lpMsg->btRide != 0;

	if ( g_ConfigRead.pet.PetRideDelay > 0 )
	{
		if ( wDisplayPet == (WORD)-1 && lpMsg->wItemNum == (WORD)-1 )
		{
			lpObj->m_i64PetRideTick = GetTickCount64();
		}

		ULONGLONG i64Elapsed = GetTickCount64() - lpObj->m_i64PetRideTick;

		if ( i64Elapsed != 0 && i64Elapsed < (ULONGLONG)(g_ConfigRead.pet.PetRideDelay * 1000) )
		{
			wDisplayPet = -1;

			int iRemain = (int)(((ULONGLONG)(g_ConfigRead.pet.PetRideDelay * 1000) - i64Elapsed) / 1000);

			if ( iRemain != 0 )
			{
				MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,778), iRemain);
			}
		}
	}

	BYTE btPetOption = 0;

	if ( wDisplayPet == ITEMGET(13,37) )
	{
		CItem * lpFenrir = &lpObj->pInventory[lpObj->m_btInvenPetPos];

		if ( lpFenrir->IsFenrirIncLastAttackDamage() != 0 )
		{
			btPetOption = 1;
		}
		else if ( lpFenrir->IsFenrirDecLastAttackDamage() != 0 )
		{
			btPetOption = 2;
		}
		else if ( lpFenrir->IsGoldFenrir() == true )	// dump 1405570F7 -> 1406BA790
		{
			btPetOption = 4;
		}
	}
	else if ( GetItemKindB(wDisplayPet) == 79 && lpObj->pInventory[lpObj->m_btGuardianPetPos].m_Level >= 10 )
	{
		btPetOption = 10;
	}

	BYTE btSendBuf[sizeof(PMSG_SEND_MUUN_RIDE_VIEWPORT_INFO) + sizeof(_tagMuunRideViewPortInfo)];
	PMSG_SEND_MUUN_RIDE_VIEWPORT_INFO * lpHead = (PMSG_SEND_MUUN_RIDE_VIEWPORT_INFO *)btSendBuf;
	_tagMuunRideViewPortInfo * lpInfo = (_tagMuunRideViewPortInfo *)&btSendBuf[sizeof(PMSG_SEND_MUUN_RIDE_VIEWPORT_INFO)];

	lpHead->h.set((LPBYTE)lpHead, 0x4E, 0x14, sizeof(btSendBuf));
	lpHead->Count = 1;
	lpInfo->NumberH = SET_NUMBERH(lpObj->m_Index);
	lpInfo->NumberL = SET_NUMBERL(lpObj->m_Index);
	lpInfo->MuunRideItemH = SET_NUMBERH(wDisplayPet);
	lpInfo->MuunRideItemL = SET_NUMBERL(wDisplayPet);
	lpInfo->btPetOption = btPetOption;
	lpInfo->btGiantMountGrade = lpObj->m_PlayerData->m_bGiantMountRide == true ? lpObj->m_PlayerData->m_btGiantMountGrade : 0;

	IOCP.DataSend(lpObj->m_Index, btSendBuf, sizeof(btSendBuf));

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		if (lpObj->VpPlayer2[n].state != 0)
		{
			int tObjNum = lpObj->VpPlayer2[n].number;

			if (tObjNum >= 0 && lpObj->VpPlayer2[n].type == OBJ_USER)
			{
				IOCP.DataSend(tObjNum, btSendBuf, sizeof(btSendBuf));
			}
		}
	}
}

void CMuunSystem::SkillProc(LPOBJ lpObj)
{
	this->m_MuunAttack.SkillProc(lpObj);
}

bool CMuunSystem::IsMuunExpireDate(int iType)
{
	if (this->IsMuunItem(iType) == false)
	{
		return false;
	}

	CMuunInfo *pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(iType);

	if (!pCMuunInfo)
	{
		return false;
	}

	if (this->IsAddOptionExpired(pCMuunInfo) == true)
	{
		return true;
	}

	return false;
}

void CMuunSystem::Attack(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf *lpMagic, int SubCode, int SubCode2)
{
	switch (SubCode)
	{
		case MUUN_ATTACK_SKILL:	// dump 140557280
		case MUUN_ATTACK_SKILL_NONPVP:
			this->m_MuunAttack.Attack(lpObj, lpTargetObj, lpMagic, SubCode2);
			break;
		case MUUN_DEC_ENEMY_ATTACK_SKILL:
		case MUUN_DEC_ENEMY_ATTACK_SKILL_NONPVP:
			this->m_MuunAttack.DamageAbsorb(lpObj, lpTargetObj, lpMagic, SubCode2);
			break;
		case MUUN_ATTACK_SKILL_2:
		case MUUN_ATTACK_SKILL_2_NONPVP:
			this->m_MuunAttack.Stun(lpObj, lpTargetObj, lpMagic, SubCode2);
			break;
	}
}

// ---------------------------------------------------------------------------
// Muun periods (IGC_Muun_Period, DataServer F1/02 F1/06 F1/07) and conditions 5..7 (IGC_Muun_ConditionInfo, F1/03 F1/04).
// SetPeriod 2/3 Muuns (MuunInfo.xml) keep their expire date in the DataServer, requested after the Muun inventory at the
// character load; the saved conditions are requested once the periods are in.
// ---------------------------------------------------------------------------

// dump 1405572F0: C1:F1:02, after GDReqLoadMuunInvenItem (JGGetCharacterInfo)
void CMuunSystem::GDReqMuunPeriodItemInfo(OBJECTSTRUCT *lpObj)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	SDHP_REQ_MUUN_INFO_LOAD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF1, 0x02, sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// dump 140557380: C2:F1:02
void CMuunSystem::DGAnsMuunPeriodItemInfo(SDHP_ANS_MUUN_PERIOD_INFO_SELECT *lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	char szId[MAX_ACCOUNT_LEN + 1];
	szId[MAX_ACCOUNT_LEN] = 0;
	memcpy(szId, lpObj->AccountID, MAX_ACCOUNT_LEN);

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[MuunSystem][DGAnsMuunPeriodItemInfo] #1 MapServerMove User. Can't Open Muun Inven. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[MuunSystem][DGAnsMuunPeriodItemInfo] #2 MapServerMove User. Can't Open Muun Inven. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[MuunSystem][DGAnsMuunPeriodItemInfo] #3 MapServerMove User. Can't Open Muun Inven. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (!gObjIsAccontConnect(aIndex, szId))
	{
		g_Log.Add("error-L1 : Request to receive MuunPeriodItemInfo information doesn't match the user. [%s][%d]", szId, aIndex);
		return;
	}

	if (lpMsg->btResult == 0)
	{
		g_Log.Add("[MuunSystem][Error][DGAnsMuunPeriodItemInfo] Muun Period Info Load Fail!! [%s][%s] %s %d", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	int iCount = lpMsg->btCount;

	if (iCount > MUUN_INVENTORY_SIZE)
	{
		g_Log.Add("[MuunSystem][Error][DGAnsMuunPeriodItemInfo] higher than MUUN_INVENTORY_SIZE [%s][%s][%d] %s %d", lpObj->AccountID, lpObj->Name, iCount, __FILE__, __LINE__);
		return;
	}

	SDHP_MUUN_PERIOD_INFO PeriodInfo[MUUN_INVENTORY_SIZE];
	memcpy(PeriodInfo, (LPBYTE)lpMsg + sizeof(SDHP_ANS_MUUN_PERIOD_INFO_SELECT), sizeof(SDHP_MUUN_PERIOD_INFO) * iCount);

	bool bError = false;

	for (int i = 0; i < iCount; i++)
	{
		if (ITEM_GET_TYPE(PeriodInfo[i].wItemType) == 13)	// Muuns were category 13 before
		{
			PeriodInfo[i].wItemType = ITEMGET(16, ITEM_GET_INDEX(PeriodInfo[i].wItemType));
		}

		bool bIncorrectPeriodInfo = true;

		for (int iMuunSlot = 0; iMuunSlot < MUUN_INVENTORY_SIZE; iMuunSlot++)
		{
			CItem & Item = lpObj->pMuunInventory[iMuunSlot];

			if (Item.m_Type != ITEMGET(16, 239) && this->IsStoneofEvolution(Item.m_Type) == FALSE && Item.m_Type != ITEMGET(16, 240) &&
				Item.IsItem() == TRUE && this->IsSetPeriodMuun(Item.m_Type) == true &&
				Item.m_Type == PeriodInfo[i].wItemType && Item.m_Number == PeriodInfo[i].Serial)
			{
				if (Item.IsMuunItemPeriodExpire() == TRUE)
				{
					Item.SetMuunItemPeriodReset();
					g_Log.Add("[MuunSystem][MuunItemPeriodReset] [%s][%s] DGAnsMuunPeriodItemInfo() Item:[%d(%s)] Sn:[%I64d]", lpObj->AccountID, lpObj->Name, Item.m_Type, ItemAttribute[Item.m_Type].Name, Item.m_Number);
				}

				bIncorrectPeriodInfo = false;
				break;
			}
		}

		if (bIncorrectPeriodInfo == true)
		{
			LPITEM_ATTRIBUTE pItemAttribute = GetItemAttr(PeriodInfo[i].wItemType);

			if (pItemAttribute == NULL)
			{
				g_Log.Add("[MuunSystem][Error][ChkExpireMuunHasPeriodFlag] [%s][%s] pItemAttribute is NULL [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
			}

			else
			{
				g_Log.Add("[MuunSystem][IncorrectPeriodInfo] [%s][%s] Item:[%d(%s)] Sn:[%I64d]", lpObj->AccountID, lpObj->Name, PeriodInfo[i].wItemType, pItemAttribute->Name, PeriodInfo[i].Serial);
			}

			this->GDReqMuunPeriodItemInfoExpire(lpObj, PeriodInfo[i].wItemType, PeriodInfo[i].Serial);
			bError = true;
		}
	}

	if (bError == true)
	{
		this->GDReqMuunPeriodItemInfo(lpObj);
		g_Log.Add("[MuunSystem][IncorrectPeriodInfo] ReqMuunPeriodItemInfo [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	for (int i = 0; i < iCount; i++)
	{
		this->AddMuunItmePeriodData(lpObj, PeriodInfo[i].wItemType, PeriodInfo[i].Serial, (time_t)PeriodInfo[i].lExpireDate);
	}

	g_Log.Add("[MuunSystem] [%s][%s] Count:[%d] Muun Period Data Load Complete.", lpObj->AccountID, lpObj->Name, iCount);

	this->GCSendMuunPeriodSetItemList(lpObj);
	this->GDReqMuunConditionInfoLoad(lpObj);
	this->ChkExpireMuunHasPeriodFlag(lpObj);
}

// dump 140557E50: C1:F1:06, a SetPeriod 2/3 Muun enters the Muun inventory
void CMuunSystem::GDReqMuunPeriodItemInfoInsert(OBJECTSTRUCT *lpObj, WORD wItemType, UINT64 dwSerial, DWORD dwItemDuration, time_t lItemExpireDate)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	SDHP_REQ_MUUN_PERIOD_INFO_INSERT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF1, 0x06, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.wItemType = wItemType;
	pMsg.Serial = dwSerial;
	pMsg.dwItemDuration = dwItemDuration;
	pMsg.lExpireDate = lItemExpireDate;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// dump 140557F10: C1:F1:07, the period ended or the Muun left the inventory
void CMuunSystem::GDReqMuunPeriodItemInfoExpire(OBJECTSTRUCT *lpObj, WORD wItemType, UINT64 dwSerial)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	SDHP_REQ_MUUN_PERIOD_INFO_UPDATE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF1, 0x07, sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;
	pMsg.wItemType = wItemType;
	pMsg.Serial = dwSerial;
	pMsg.btUsedInfo = 1;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// dump 1405578E0: C1:F1:03, after the periods (DGAnsMuunPeriodItemInfo)
void CMuunSystem::GDReqMuunConditionInfoLoad(OBJECTSTRUCT *lpObj)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	SDHP_REQ_MUUN_INFO_LOAD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xF1, 0x03, sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// dump 140557AC0: C1:F1:03, progress of the equipped Muuns with conditions 5..7
void CMuunSystem::DGAnsMuunConditionInfoLoad(SDHP_ANS_MUUN_CONDITION_INFO_LOAD *lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	char szId[MAX_ACCOUNT_LEN + 1];
	szId[MAX_ACCOUNT_LEN] = 0;
	memcpy(szId, lpObj->AccountID, MAX_ACCOUNT_LEN);

	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[MuunSystem][DGAnsMuunConditionInfoLoad] #1 MapServerMove User. Can't Open Muun Inven. return!! [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[MuunSystem][DGAnsMuunConditionInfoLoad] #2 MapServerMove User. Can't Open Muun Inven. return!! [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[MuunSystem][DGAnsMuunConditionInfoLoad] #3 MapServerMove User. Can't Open Muun Inven. return!! [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (!gObjIsAccontConnect(aIndex, szId))
	{
		g_Log.Add("error-L1 : Request to receive MuunConditionInfo information doesn't match the user. [%s][%d]", szId, aIndex);
		return;
	}

	lpObj->bMuunInfoLoad = true;

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		int iSlotIndex = lpMsg->Info[i].btSlotIndex;

		if (iSlotIndex >= MAX_MUUN_EFFECT_LIST || lpObj->pMuunInventory[iSlotIndex].IsItem() == FALSE)
		{
			continue;
		}

		_tagMUUN_EFFECT_LIST & Effect = lpObj->m_MuunEffectList[iSlotIndex];

		if (Effect.nConditionType != lpMsg->Info[i].btConditionType)
		{
			continue;
		}

		Effect.nConVal = lpMsg->Info[i].wValue;

		if (Effect.nConditionType == MUUN_CONDITION_PLAY_TIME)
		{
			this->GCSendMuunConditionValue(lpObj, iSlotIndex, lpMsg->Info[i].btConditionType, lpMsg->Info[i].wValue / 60);
		}

		else
		{
			this->GCSendMuunConditionValue(lpObj, iSlotIndex, lpMsg->Info[i].btConditionType, lpMsg->Info[i].wValue);
		}

		if (this->ChkMuunOptCondition(&Effect) == true)
		{
			Effect.bOptEnable = true;
			this->GCSendConditionStatus(lpObj->m_Index, iSlotIndex, 1);
		}
	}
}

// dump 140557970: C1:F1:04 with the character save, one row per equip slot (ConditionType 0xFF none)
void CMuunSystem::GDReqMuunConditionInfoSave(OBJECTSTRUCT *lpObj)
{
	if (lpObj->bMuunInfoLoad == false)
	{
		return;
	}

	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	SDHP_REQ_MUUN_CONDITION_INFO_SAVE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		pMsg.Info[i].btConditionType = 0xFF;
		pMsg.Info[i].btSlotIndex = i;
		pMsg.Info[i].wValue = 0;

		if (lpObj->pMuunInventory[i].IsItem() == TRUE)
		{
			int iConditionType = lpObj->m_MuunEffectList[i].nConditionType;

			if (iConditionType >= MUUN_CONDITION_MONSTER_KILL && iConditionType <= MUUN_CONDITION_PLAY_TIME)
			{
				pMsg.Info[i].btConditionType = iConditionType;
				pMsg.Info[i].wValue = lpObj->m_MuunEffectList[i].nConVal;
			}
		}
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xF1, 0x04, sizeof(pMsg));
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// dump 140558190: C2:4E:20, every SetPeriod Muun with its expire date
void CMuunSystem::GCSendMuunPeriodSetItemList(OBJECTSTRUCT *lpObj)
{
	if (this->IsCorrectUser(lpObj) == false)
	{
		return;
	}

	int iMuunItemPeriodDataIndex = lpObj->m_iMuunItmePeriodDataIndex;
	BYTE SendBuff[sizeof(PMSG_MUUN_PERIOD_SET_INFO_LIST) + sizeof(PMSG_MUUN_PERIOD_SET_INFO) * MUUN_INVENTORY_SIZE];
	PMSG_MUUN_PERIOD_SET_INFO_LIST * lpMsg = (PMSG_MUUN_PERIOD_SET_INFO_LIST *)SendBuff;
	PMSG_MUUN_PERIOD_SET_INFO * lpInfo = (PMSG_MUUN_PERIOD_SET_INFO *)(SendBuff + sizeof(PMSG_MUUN_PERIOD_SET_INFO_LIST));
	int iCount = 0;

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		MUUNITEMDATA & ItemData = this->m_MuunItemPeriodData[iMuunItemPeriodDataIndex].ItemData[i];

		if (ItemData.bIsUsed == true && ItemData.bIsSetPeriod == true)
		{
			lpInfo[iCount].dwItemType = ItemData.wItemCode;
			lpInfo[iCount].dwExpireDate = (DWORD)ItemData.lItemExpireDate;
			lpInfo[iCount].iItemSlotIndex = this->GetItemFromMuunInventory(lpObj, ItemData.wItemCode, ItemData.dwSerial);
			iCount++;
		}
	}

	int iSize = sizeof(PMSG_MUUN_PERIOD_SET_INFO_LIST) + sizeof(PMSG_MUUN_PERIOD_SET_INFO) * iCount;

	PHeadSubSetW((LPBYTE)lpMsg, 0x4E, 0x20, iSize);
	lpMsg->btPad = 0;
	lpMsg->wCount = iCount;

	IOCP.DataSend(lpObj->m_Index, SendBuff, iSize);
}

// dump 140558300: C1:4E:21, one SetPeriod Muun (inventory item send, move, pick up)
void CMuunSystem::GCSendMuunPeriodSetItemOnce(OBJECTSTRUCT *lpObj, WORD wItemType, UINT64 dwSerial)
{
	if (this->IsCorrectUser(lpObj) == false)
	{
		return;
	}

	int iMuunItemPeriodDataIndex = lpObj->m_iMuunItmePeriodDataIndex;

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		MUUNITEMDATA & ItemData = this->m_MuunItemPeriodData[iMuunItemPeriodDataIndex].ItemData[i];

		if (ItemData.bIsUsed == true && ItemData.bIsSetPeriod == true && ItemData.wItemCode == wItemType && ItemData.dwSerial == dwSerial)
		{
			PMSG_MUUN_PERIOD_SET_INFO_ONCE pMsg;

			PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x21, sizeof(pMsg));
			pMsg.wItemCode = wItemType;
			pMsg.wItemSlotIndex = this->GetItemFromMuunInventory(lpObj, wItemType, dwSerial);
			pMsg.dwExpireDate = (DWORD)ItemData.lItemExpireDate;

			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
			return;
		}
	}
}

// dump 140558C50: C1:4E:22, progress of conditions 5..7 (play time in minutes)
void CMuunSystem::GCSendMuunConditionValue(OBJECTSTRUCT *lpObj, BYTE btPos, WORD wConditionType, WORD wValue)
{
	if (!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if (!gObjIsConnected(lpObj->m_Index))
	{
		return;
	}

	if (wConditionType < MUUN_CONDITION_MONSTER_KILL || wConditionType > MUUN_CONDITION_PLAY_TIME)
	{
		return;
	}

	PMSG_MUUN_CONDITION_VALUE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x22, sizeof(pMsg));
	pMsg.btPos = btPos;
	pMsg.btPad = 0;
	pMsg.wConditionType = wConditionType;
	pMsg.wValue = wValue;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 140557FE0: MuunInfo.xml SetPeriod 2 (days) or 3
bool CMuunSystem::IsSetPeriodMuun(int iItemNum)
{
	CMuunInfo *pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(iItemNum);

	if (pCMuunInfo == NULL)
	{
		if (iItemNum != ITEMGET(16, 211) && iItemNum != ITEMGET(16, 239) && iItemNum != ITEMGET(16, 240) && iItemNum != ITEMGET(16, 510))
		{
			g_Log.Add("[MuunSystem][Error] IsSetPeriodMuun pCMuunInfo is NULL %s %d", __FILE__, __LINE__);
		}

		return false;
	}

	return pCMuunInfo->GetSetPeriod() == MUUN_PERIOD_DAYS || pCMuunInfo->GetSetPeriod() == MUUN_PERIOD_SECONDS;
}

// dump 140558060: seconds of the period
DWORD CMuunSystem::GetMuunPeriodSetDuration(int iItemNum)
{
	CMuunInfo *pCMuunInfo = this->m_MuunInfoMng.GetMuunItemNumToMuunInfo(iItemNum);

	if (pCMuunInfo == NULL)
	{
		g_Log.Add("[MuunSystem][Error] IsSetPeriodMuun pCMuunInfo is NULL %s %d", __FILE__, __LINE__);
		return 0;
	}

	if (pCMuunInfo->GetSetPeriod() == MUUN_PERIOD_DAYS)
	{
		return 86400 * pCMuunInfo->GetDuration();
	}

	if (pCMuunInfo->GetSetPeriod() == MUUN_PERIOD_SECONDS)
	{
		return 60 * pCMuunInfo->GetDuration();	// the dump counts this Duration in minutes
	}

	return 0;
}

// dump 1405580E0
time_t CMuunSystem::GetMuunPeriodExpireDate(OBJECTSTRUCT *lpObj, WORD wItemCode, UINT64 dwSerial)
{
	if (this->IsCorrectUser(lpObj) == false)
	{
		return -1;
	}

	int iMuunItemPeriodDataIndex = lpObj->m_iMuunItmePeriodDataIndex;

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		MUUNITEMDATA & ItemData = this->m_MuunItemPeriodData[iMuunItemPeriodDataIndex].ItemData[i];

		if (ItemData.bIsUsed == true && ItemData.wItemCode == wItemCode && ItemData.dwSerial == dwSerial)
		{
			return ItemData.lItemExpireDate;
		}
	}

	return -1;
}

// dump 140557FC0
bool CMuunSystem::CheckMuunPeriodExpireDate(time_t lEndDate)
{
	return this->GetCurrentDate() >= lEndDate;
}

// dump 140558E20
bool CMuunSystem::HaveMuunPeriodData(int iMuunPeriodDataIndex, WORD wItemCode, UINT64 dwSerial)
{
	if (iMuunPeriodDataIndex < 0 || iMuunPeriodDataIndex >= MUUN_PERIOD_DATA_SLOTS)
	{
		return false;
	}

	for (int i = 0; i < MUUN_INVENTORY_SIZE; i++)
	{
		MUUNITEMDATA & ItemData = this->m_MuunItemPeriodData[iMuunPeriodDataIndex].ItemData[i];

		if (ItemData.bIsUsed == true && ItemData.wItemCode == wItemCode && ItemData.dwSerial == dwSerial)
		{
			return true;
		}
	}

	return false;
}

// dump 140558CD0: a SetPeriod Muun without a row in IGC_Muun_Period is expired
void CMuunSystem::ChkExpireMuunHasPeriodFlag(OBJECTSTRUCT *lpObj)
{
	if (lpObj == NULL)
	{
		return;
	}

	bool bChangeStatus = false;

	for (int iMuunSlot = 0; iMuunSlot < MUUN_INVENTORY_SIZE; iMuunSlot++)
	{
		CItem & Item = lpObj->pMuunInventory[iMuunSlot];

		if (Item.IsItem() == TRUE && this->IsSetPeriodMuun(Item.m_Type) == true && Item.IsMuunItemPeriodExpire() == FALSE &&
			this->HaveMuunPeriodData(lpObj->m_iMuunItmePeriodDataIndex, Item.m_Type, Item.m_Number) == false)
		{
			g_Log.Add("[MuunSystem][ChkExpireMuunHasPeriodFlag] [%s][%s] Item:[%d(%s)] Sn:[%I64d]", lpObj->AccountID, lpObj->Name, Item.m_Type, ItemAttribute[Item.m_Type].Name, Item.m_Number);

			Item.SetMuunItemPeriodExpire();
			bChangeStatus = true;
		}
	}

	if (bChangeStatus == true)
	{
		GCMuunInventoryItemListSend(lpObj->m_Index);
	}
}

// dump 140558620
bool CMuunSystem::ChkMuunOptCondition(_tagMUUN_EFFECT_LIST *pUserMuunEffect)
{
	switch (pUserMuunEffect->nConditionType)
	{
		case MUUN_CONDITION_MONSTER_KILL:
			return pUserMuunEffect->nConditionVal1 <= pUserMuunEffect->nConVal;
		case MUUN_CONDITION_TARGET_MONSTER_KILL:
			return pUserMuunEffect->nConditionVal2 <= pUserMuunEffect->nConVal;
		case MUUN_CONDITION_PLAY_TIME:
			return pUserMuunEffect->nConditionVal1 <= pUserMuunEffect->nConVal / 60;
		default:
			return false;
	}
}

// dump 140558890: from CheckMuunItemPeriodData, one step per minute
void CMuunSystem::ChkMuunOptConditionPlayTime(OBJECTSTRUCT *lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->bMuunInventoryLoad == false || lpObj->pMuunInventory == NULL || lpObj->bMuunInfoLoad == false)
	{
		return;
	}

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		if (lpObj->pMuunInventory[i].IsItem() == FALSE)
		{
			continue;
		}

		_tagMUUN_EFFECT_LIST & Effect = lpObj->m_MuunEffectList[i];

		if (Effect.nConditionType != MUUN_CONDITION_PLAY_TIME || Effect.bOptEnable == true)
		{
			continue;
		}

		if (Effect.nConditionVal1 > Effect.nConVal / 60)
		{
			Effect.nConVal++;
		}

		if (Effect.nConditionVal1 <= Effect.nConVal / 60)
		{
			Effect.bOptEnable = true;
			this->GCSendMuunConditionValue(lpObj, i, MUUN_CONDITION_PLAY_TIME, Effect.nConVal / 60);
			this->GCSendConditionStatus(lpObj->m_Index, i, 1);
		}

		if ((Effect.nConVal % 60) == 0 && Effect.bOptEnable == false)
		{
			this->GCSendMuunConditionValue(lpObj, i, MUUN_CONDITION_PLAY_TIME, Effect.nConVal / 60);
		}
	}
}

// dump 140558400 (gObjLifeCheck): monster killed by lpObj
void CMuunSystem::CheckMuunItemConditionMonsterKill(OBJECTSTRUCT *lpObj, int iMonsterClass)
{
	if (lpObj->Type != OBJ_USER || lpObj->bMuunInventoryLoad == false || lpObj->pMuunInventory == NULL || lpObj->bMuunInfoLoad == false)
	{
		return;
	}

	for (int i = 0; i < MAX_MUUN_EFFECT_LIST; i++)
	{
		if (lpObj->pMuunInventory[i].IsItem() == FALSE)
		{
			continue;
		}

		_tagMUUN_EFFECT_LIST & Effect = lpObj->m_MuunEffectList[i];

		if (Effect.bOptEnable == true)
		{
			continue;
		}

		bool bRet = false;

		if (Effect.nConditionType == MUUN_CONDITION_MONSTER_KILL)
		{
			bRet = this->ChkMuunOptConditionMonsterKillCnt(lpObj, &Effect, Effect.nConditionVal1);	// dump 140558670
		}

		else if (Effect.nConditionType == MUUN_CONDITION_TARGET_MONSTER_KILL)
		{
			if (Effect.nConditionVal1 == iMonsterClass)	// dump 140558780
			{
				bRet = this->ChkMuunOptConditionMonsterKillCnt(lpObj, &Effect, Effect.nConditionVal2);
			}
		}

		else
		{
			continue;
		}

		this->GCSendMuunConditionValue(lpObj, i, Effect.nConditionType, Effect.nConVal);

		if (bRet == true)
		{
			this->GCSendConditionStatus(lpObj->m_Index, i, 1);
		}
	}
}

// dump 140558670 / 140558780: one step per party member in range (distance 9, same map), alone one step
bool CMuunSystem::ChkMuunOptConditionMonsterKillCnt(OBJECTSTRUCT *lpObj, _tagMUUN_EFFECT_LIST *pUserMuunEffect, int iConditionCount)
{
	if (pUserMuunEffect->bOptEnable == true)
	{
		return false;
	}

	int iPartyNumber = lpObj->PartyNumber;

	if (iPartyNumber == -1)
	{
		if (iConditionCount > pUserMuunEffect->nConVal)
		{
			pUserMuunEffect->nConVal++;
		}

		if (iConditionCount <= pUserMuunEffect->nConVal)
		{
			pUserMuunEffect->bOptEnable = true;
			return true;
		}

		return false;
	}

	for (int n = 0; n < MAX_USER_IN_PARTY; n++)
	{
		int iPartyUserIndex = gParty.m_PartyS[iPartyNumber].Number[n];

		if (!ObjectMaxRange(iPartyUserIndex))
		{
			continue;
		}

		LPOBJ lpPartyObj = &gObj[iPartyUserIndex];

		if ((lpPartyObj->Connected >= PLAYER_PLAYING || lpPartyObj->Live == FALSE) && lpObj->MapNumber == lpPartyObj->MapNumber && gObjCalDistance(lpObj, lpPartyObj) <= 9)
		{
			if (iConditionCount > pUserMuunEffect->nConVal)
			{
				pUserMuunEffect->nConVal++;
			}

			if (iConditionCount <= pUserMuunEffect->nConVal)
			{
				pUserMuunEffect->bOptEnable = true;
				return true;
			}
		}
	}

	return false;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

