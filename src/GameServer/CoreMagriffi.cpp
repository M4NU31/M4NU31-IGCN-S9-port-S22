#include "stdafx.h"
#include "CoreMagriffi.h"
#include "user.h"
#include "TMonsterSkillManager.h"
#include "Gamemain.h"
#include "protocol.h"
#include "gObjMonster.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "MasterLevelSkillTreeSystem.h"
#include "MagicDamage.h"
#include "TMonsterSkillManager.h"
#include "TLog.h"
#include "configread.h"

CCoreMagriffi g_CoreMagriffi;
CContinuousEffectAttackManager g_CCEffectAttackManager;

CCoreMagriffi::CCoreMagriffi()
{
	m_nBossDisappearDelay = 3000;
	m_nBossDisappearBuffDelay = 1500;
	m_nIllusionDisappearDelay = 3000;
	m_nIllusionDisappearBuffDelay = 1000;
	m_nBossComeAlongDelay = 4000;
	m_nIllusionComeAlongDelay = 4000;
	m_nBossBerserkDelay = 6000;
}


CCoreMagriffi::~CCoreMagriffi()
{
}

int CCoreMagriffi::CheckCoreMagriffiLifeStatus(LPOBJ lpObj)
{
	return (lpObj->Life / lpObj->MaxLife * 100.0);
}

int CCoreMagriffi::GetAvailableAttackSkillCount(LPOBJ lpObj)
{
	int nLifePercentageValue = CheckCoreMagriffiLifeStatus(lpObj);

	if (nLifePercentageValue <= 20) return 3;
	else if (nLifePercentageValue <= 50) return 3;
	else if (nLifePercentageValue > 80) return 1;
	else return 2;
}

// S22 IGC.GameServer_R_dump.exe sub_1403852A0,14038531D..140385338.
// Regen clocks and delays are QWORD; preserve the original signed-DWORD delay conversion and existing state order.
void CCoreMagriffi::CoreMagriffiAttack(LPOBJ lpObj)
{
	if (lpObj->m_enCoreMagriffiStatus == 1)
	{
		return;
	}

	int nLifePercentageValue = this->CheckCoreMagriffiLifeStatus(lpObj);

	if (lpObj->m_bCoreMagriffiFirstBelowLife20Per == true || nLifePercentageValue > 20)
	{
		if (lpObj->m_bCoreMagriffiFirstBelowLife20Per != true || nLifePercentageValue > 20 ||
			rand() % 10000 >= 4000 || GetTickCount64() - lpObj->RegenTime <= 40000)
		{
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, -1, 0);
			return;
		}

		int nResultCode = this->SummonCoreMagriffiIllusion(lpObj);

		if (nResultCode)
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] Core Magriffi's summoning failed. (Result: %d) %d", nResultCode, __LINE__);
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, -1, 0);
			return;
		}
	}

	else
	{
		lpObj->m_bCoreMagriffiFirstBelowLife20Per = true;
		int nResultCode = this->SummonCoreMagriffiIllusion(lpObj);

		if (nResultCode)
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] Core Magriffi's summoning failed. (Result: %d) %d", nResultCode, __LINE__);
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, lpObj->TargetNumber, 0, -1, 0);
			return;
		}
	}
}

void CCoreMagriffi::RefillCoreMagriffiLife(LPOBJ lpObj)
{
	if (lpObj->Life < lpObj->MaxLife)
	{
		if (lpObj->MaxLife > 1000000 + lpObj->Life) lpObj->Life = 1000000 + lpObj->Life;
		else lpObj->Life = lpObj->MaxLife;
	}

	// dump 1403853C4..1403853D2: above 20% with the flag clear, the flag is SET (cmp byte [obj+0x111C], 0 / mov 1), so the next
	// fall under 20% takes the random summon path of CoreMagriffiAttack instead of the first-time summon
	if (CheckCoreMagriffiLifeStatus(lpObj) > 20 && lpObj->m_bCoreMagriffiFirstBelowLife20Per == false)
	{
		lpObj->m_bCoreMagriffiFirstBelowLife20Per = true;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403853E0,14038569F/1403856D6.
// Regen clocks and delays are QWORD; preserve the original signed-DWORD delay conversion and existing state order.
int CCoreMagriffi::SummonCoreMagriffiIllusion(LPOBJ lpObj)
{
	if (lpObj->m_nCoreMagriffiRealIllusion != -1 || lpObj->m_nCoreMagriffiFakeIllusion != -1)
	{
		if ((lpObj->m_nCoreMagriffiRealIllusion >= 0 && lpObj->m_nCoreMagriffiRealIllusion <= g_ConfigRead.server.GetObjectMax() - 1) &&
			(lpObj->m_nCoreMagriffiFakeIllusion >= 0 && lpObj->m_nCoreMagriffiFakeIllusion <= g_ConfigRead.server.GetObjectMax() - 1))
		{
			LPOBJ lpRealIllusion = &gObj[lpObj->m_nCoreMagriffiRealIllusion];
			LPOBJ lpFakeIllusion = &gObj[lpObj->m_nCoreMagriffiFakeIllusion];

			g_Log.Add("[COREMAGRIFFI][ERROR] Exist previous illusion monster. [real: %d, live(%d) / fake: %d live(%d)]",
					  lpObj->m_nCoreMagriffiRealIllusion, lpRealIllusion->Live,
					  lpObj->m_nCoreMagriffiFakeIllusion, lpFakeIllusion->Live);
			return EN_CORE_MAGRIFFI_SUMMON_EXIST_ILLUSION_VALUE;
		}

		else
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] illusion monster, Abnormal value (real: %d)(fake: %d).",
					  lpObj->m_nCoreMagriffiRealIllusion, lpObj->m_nCoreMagriffiFakeIllusion);
			return EN_CORE_MAGRIFFI_SUMMON_ABNORMAL_ILLUSION_VALUE;
		}
	}

	int nRealIllusion = gObjAddMonster(lpObj->MapNumber);
	int nFakeIllusion = gObjAddMonster(lpObj->MapNumber);

	if ((nRealIllusion >= 0 && nRealIllusion <= g_ConfigRead.server.GetObjectMax() - 1) &&
		(nFakeIllusion >= 0 && nFakeIllusion <= g_ConfigRead.server.GetObjectMax() - 1))
	{
		LPOBJ lpRealIllusion = &gObj[nRealIllusion];
		LPOBJ lpFakeIllusion = &gObj[nFakeIllusion];

		gObjSetMonster(nRealIllusion, CORE_MAGRIFFI_REAL_ILLUSION);
		gObjSetMonster(nFakeIllusion, CORE_MAGRIFFI_FAKE_ILLUSION);

		lpObj->m_enCoreMagriffiStatus = 1;

		BYTE cX1, cX2;
		BYTE cY1, cY2;
		BOOL bGetPosition = 0;
		int nCount = 100;

		while (nCount-- != 0)
		{
			cX1 = (rand() % 2) * (((rand() % 2 == 0) ? -1 : 1)) + lpObj->X;
			cY1 = (rand() % 2) * (((rand() % 2 == 0) ? -1 : 1)) + lpObj->Y;

			BYTE btMapAttr = MapC[lpObj->MapNumber].GetAttr(cX1, cY1);

			if (btMapAttr == 0)
			{
				bGetPosition = TRUE;
				break;
			}
		}

		if (bGetPosition == FALSE)
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] Not found illusion monster pos. would be set boss pos.(Real)");
			cX1 = lpObj->X;
			cY1 = lpObj->Y;
		}

		nCount = 100;
		bGetPosition = FALSE;

		while (nCount-- != 0)
		{
			cX2 = (rand() % 2) * (((rand() % 2 == 0) ? -1 : 1)) + lpObj->X;
			cY2 = (rand() % 2) * (((rand() % 2 == 0) ? -1 : 1)) + lpObj->Y;

			BYTE btMapAttr = MapC[lpObj->MapNumber].GetAttr(cX2, cY2);

			if (btMapAttr == 0)
			{
				bGetPosition = TRUE;
				break;
			}
		}

		if (bGetPosition == FALSE)
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] Not found illusion monster pos. would be set boss pos.(Fake)");
			cX2 = lpObj->X;
			cY2 = lpObj->Y;
		}

		this->InitSetSubObjectInfo(nRealIllusion, lpObj->MapNumber, cX1, cY1);
		this->InitSetSubObjectInfo(nFakeIllusion, lpObj->MapNumber, cX2, cY2);

		lpRealIllusion->Live = FALSE;
		lpRealIllusion->m_State = 0;
		lpRealIllusion->RegenTime = GetTickCount64();
		lpRealIllusion->m_Attribute = 60;

		lpFakeIllusion->Live = FALSE;
		lpFakeIllusion->m_State = 0;
		lpFakeIllusion->RegenTime = GetTickCount64();
		lpFakeIllusion->m_Attribute = 60;

		lpRealIllusion->m_nCoreMagriffiBossMatching = lpObj->m_Index;
		lpFakeIllusion->m_nCoreMagriffiBossMatching = lpObj->m_Index;

		lpObj->m_nCoreMagriffiRealIllusion = nRealIllusion;
		lpObj->m_nCoreMagriffiFakeIllusion = nFakeIllusion;

		lpObj->PathCount = 0;
		lpObj->PathStartEnd = 0;
		lpObj->PathCur = 0;

		GSProtocol.GCUseMonsterSkillSend(lpObj, lpObj, 109);

		gObjAddMsgSendDelay(lpRealIllusion, 67, lpObj->m_Index, this->m_nIllusionComeAlongDelay, 0);
		gObjAddMsgSendDelay(lpFakeIllusion, 67, lpObj->m_Index, this->m_nIllusionComeAlongDelay, 0);

		gObjAddMsgSendDelay(lpObj, 69, lpObj->m_Index, this->m_nBossDisappearBuffDelay, 111);
		gObjAddMsgSendDelay(lpObj, 68, lpObj->m_Index, this->m_nBossDisappearDelay, 0);

		return EN_CORE_MAGRIFFI_SUMMON_SUCCESS;
	}

	else
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] fail allocated. monster index. (Real: %d)(Fake: %d)", nRealIllusion, nFakeIllusion);
		return EN_CORE_MAGRIFFI_SUMMON_FAIL_ALLOCATE_MONSTER_NUM;
	}
}

void CCoreMagriffi::InitSetSubObjectInfo(int aIndex, WORD btMapNubmer, BYTE sX, BYTE sY)
{
	gObj[aIndex].MapNumber = btMapNubmer;
	gObj[aIndex].X = sX;
	gObj[aIndex].Y = sY;
	gObj[aIndex].MTX = sX;
	gObj[aIndex].MTY = sY;
	gObj[aIndex].TX = sX;
	gObj[aIndex].TY = sY;
	gObj[aIndex].StartX = sX;
	gObj[aIndex].StartY = sY;

	gObjMonsterHitDamageInit(&gObj[aIndex]);
	CreateFrustrum(gObj[aIndex].X, gObj[aIndex].Y, aIndex);
	gObj[aIndex].m_Agro->ResetAll();
	gObjViewportListCreate(gObj[aIndex].m_Index);
}

// dump 140385940 (this, lpObj, bRestoreBossLife): bRestoreBossLife is 1 from the monster proc when the real illusion found no enemy
// for 30 s (dump 14042B660), 0 from the illusion death (dump 140670B20); with it the Core Magriffi gets its full life back
// S22 IGC.GameServer_R_dump.exe sub_140385940,140385971 and140385CB6..140385EB7.
// Regen clocks and delays are QWORD; preserve the original signed-DWORD delay conversion and existing state order.
void CCoreMagriffi::DieCoreMagriffiIllusionMonster(LPOBJ lpObj, bool bRestoreBossLife)
{
	lpObj->m_bGMSummon = true;
	lpObj->RegenTime = this->m_nIllusionDisappearDelay; // dump 140385971: obj+0x900 (RegenTime) gets the disappear delay

	bool bFindRealIllusion = 0;
	bool bFindFakeIllusion = 0;
	int nCoreMagriffi = lpObj->m_nCoreMagriffiBossMatching;

	if (ObjectMaxRange(nCoreMagriffi) == false)
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Core Magriffi boss index is invalid. (%d)", nCoreMagriffi);
		g_Log.Add("[COREMAGRIFFI][ERROR] Name: %s, Class: %d, Pos(%d:%d/%d)", lpObj->Name, lpObj->Class, lpObj->MapNumber, lpObj->X, lpObj->Y);
		return;
	}

	LPOBJ lpBoss = &gObj[nCoreMagriffi];

	if (lpBoss->Class != 716)
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Related monster is not core magriffi. (%d)", lpBoss->Class);
		return;
	}

	g_Log.Add("[COREMAGRIFFI] Die core magriffi illusion monster. (%d) matching boss index (%d)", lpObj->Class, nCoreMagriffi);

	int nRealIllusion = lpBoss->m_nCoreMagriffiRealIllusion;
	int nFakeIllusion = lpBoss->m_nCoreMagriffiFakeIllusion;

	LPOBJ lpRealIllusion = NULL;
	LPOBJ lpFakeIllusion = NULL;

	// dump 140385A96..140385B8B: the illusion must be one of the pair of its boss, and each index / class is checked with its log
	if (nRealIllusion != lpObj->m_Index && nFakeIllusion != lpObj->m_Index)
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Wrong-relate core magriffi and illusion (lpObj:%d)(RealIllusion:%d)(FakeIllusion:%d)", lpObj->m_Index, nRealIllusion, nFakeIllusion);
	}

	if (ObjectMaxRange(nRealIllusion) == true)
	{
		lpRealIllusion = &gObj[nRealIllusion];

		if (lpRealIllusion->Class == 717)
		{
			bFindRealIllusion = TRUE;
		}
		else
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] Wrong monster class, not core magriffi's real illusion monster. (%d)", lpRealIllusion->Class);
		}
	}
	else
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Real Illusion index is invalid. (%d)", nRealIllusion);
	}

	if (ObjectMaxRange(nFakeIllusion) == true)
	{
		lpFakeIllusion = &gObj[nFakeIllusion];

		if (lpFakeIllusion->Class == 718)
		{
			bFindFakeIllusion = TRUE;
		}
		else
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] Wrong monster class, not core magriffi's fake illusion monster. (%d)", lpFakeIllusion->Class);
		}
	}
	else
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Fake Illusion index is invalid. (%d)", nFakeIllusion);
	}

	if (bFindRealIllusion == FALSE || bFindFakeIllusion == FALSE)
	{
		// dump 140385DB6..140385E9B: no full pair: the boss leaves the summoning status (its come back message) and the illusion
		// found is removed
		if (bRestoreBossLife == true)
		{
			lpBoss->Life = lpBoss->MaxLife;
		}

		if (lpBoss->m_enCoreMagriffiStatus == EN_CORE_MAGRIFFI_STATUS_SUMMONING)
		{
			lpBoss->m_nCoreMagriffiRealIllusion = -1;
			lpBoss->m_nCoreMagriffiFakeIllusion = -1;
			lpBoss->RegenTime = GetTickCount64();
			lpBoss->m_enCoreMagriffiStatus = EN_CORE_MAGRIFFI_STATUS_NONE;
			gObjAddMsgSendDelay(lpBoss, 67, lpObj->m_Index, this->m_nBossComeAlongDelay, 0);
		}

		if (bFindRealIllusion == TRUE)
		{
			lpRealIllusion->Live = FALSE;
			lpRealIllusion->m_State = 4;
			lpRealIllusion->DieRegen = TRUE;
			lpRealIllusion->RegenTime = GetTickCount64();
			lpRealIllusion->MaxRegenTime = this->m_nIllusionDisappearDelay;
			lpRealIllusion->m_nCoreMagriffiBossMatching = -1;
		}

		if (bFindFakeIllusion == TRUE)
		{
			lpFakeIllusion->Live = FALSE;
			lpFakeIllusion->m_State = 4;
			lpFakeIllusion->DieRegen = TRUE;
			lpFakeIllusion->RegenTime = GetTickCount64();
			lpFakeIllusion->MaxRegenTime = this->m_nIllusionDisappearDelay;
			lpFakeIllusion->m_nCoreMagriffiBossMatching = -1;
		}

		return;
	}

	{
		if (lpObj->Class == 717)
		{
			gObjAddMsgSendDelay(lpFakeIllusion, 69, lpFakeIllusion->m_Index, this->m_nIllusionDisappearBuffDelay, 111);
		}
		else
		{
			gObjAddMsgSendDelay(lpRealIllusion, 69, lpRealIllusion->m_Index, this->m_nIllusionDisappearBuffDelay, 111);
			gObjAddMsgSendDelay(lpBoss, 70, nCoreMagriffi, this->m_nBossBerserkDelay, 0);
		}

		BYTE csX = lpObj->X;
		BYTE csY = lpObj->Y;

		lpBoss->X = csX;
		lpBoss->Y = csY;
		lpBoss->TX = csX;
		lpBoss->TY = csY;
		lpBoss->m_OldX = csX;
		lpBoss->m_OldY = csY;
		lpBoss->StartX = csX;
		lpBoss->StartY = csY;

		lpRealIllusion->Live = FALSE;
		lpRealIllusion->m_State = 4;
		lpRealIllusion->DieRegen = TRUE;
		lpRealIllusion->RegenTime = GetTickCount64();
		lpRealIllusion->MaxRegenTime = this->m_nIllusionDisappearDelay;
		lpRealIllusion->m_nCoreMagriffiBossMatching = -1;

		lpFakeIllusion->Live = FALSE;
		lpFakeIllusion->m_State = 4;
		lpFakeIllusion->DieRegen = TRUE;
		lpFakeIllusion->RegenTime = GetTickCount64();
		lpFakeIllusion->MaxRegenTime = this->m_nIllusionDisappearDelay;
		lpFakeIllusion->m_nCoreMagriffiBossMatching = -1;

		lpBoss->m_nCoreMagriffiRealIllusion = -1;
		lpBoss->m_nCoreMagriffiFakeIllusion = -1;

		if (bRestoreBossLife == true) // dump 140385CF8
		{
			lpBoss->Life = lpBoss->MaxLife;
		}

		if (lpBoss->m_enCoreMagriffiStatus == EN_CORE_MAGRIFFI_STATUS_SUMMONING)
		{
			lpBoss->RegenTime = GetTickCount64();
			lpBoss->m_enCoreMagriffiStatus = EN_CORE_MAGRIFFI_STATUS_NONE;
			gObjAddMsgSendDelay(lpBoss, 67, lpObj->m_Index, this->m_nBossComeAlongDelay, 0);
		}
		else
		{
			g_Log.Add("[COREMAGRIFFI][ERROR] Die core magriffi's illusion, magriffi's status is not summoning.(%d)/LpObj:(%d)(%d)",
					  lpBoss->m_enCoreMagriffiStatus, lpObj->m_Index, lpObj->Class);
		}
	}
}

bool CCoreMagriffi::CheckNotFoundEnemy(LPOBJ lpObj)
{
	int nCoreMagriffi = lpObj->m_nCoreMagriffiBossMatching;

	if (nCoreMagriffi < 0 || nCoreMagriffi > g_ConfigRead.server.GetObjectMax() - 1)
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Check not found, Core Magriffi boss index is invalid. (%d)", nCoreMagriffi);
		g_Log.Add("[COREMAGRIFFI][ERROR] Name: %s, Class: %d, Pos(%d:%d/%d)", lpObj->Name, lpObj->Class, lpObj->MapNumber, lpObj->X, lpObj->Y);
		return FALSE;
	}

	if (gObj[nCoreMagriffi].Class != 716)
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Check not found, Related monster is not core magriffi. (%d)", gObj[nCoreMagriffi].Class);
		return FALSE;
	}

	int nRealIllusion = gObj[nCoreMagriffi].m_nCoreMagriffiRealIllusion;
	int nFakeIllusion = gObj[nCoreMagriffi].m_nCoreMagriffiFakeIllusion;

	if (nRealIllusion >= 0 && nRealIllusion <= g_ConfigRead.server.GetObjectMax() - 1)
	{
		if (gObj[nRealIllusion].Class == 717)
		{
			if (nFakeIllusion >= 0 && nFakeIllusion <= g_ConfigRead.server.GetObjectMax() - 1)
			{
				if (gObj[nFakeIllusion].Class == 718)
				{
					return gObj[nRealIllusion].VPCount2 < 1 && gObj[nFakeIllusion].VPCount2 < 1;
				}

				else
				{
					return FALSE;
				}
			}

			else
			{
				g_Log.Add("[COREMAGRIFFI][ERROR] Check not found, Fake Illusion index is invalid. (%d)", nFakeIllusion);
				return FALSE;
			}
		}

		else
		{
			return FALSE;
		}
	}

	else
	{
		g_Log.Add("[COREMAGRIFFI][ERROR] Check not found, Real Illusion index is invalid. (%d)", nRealIllusion);
		return FALSE;
	}

	return FALSE;
}

bool CCoreMagriffi::IsIllusionDebuffSkill(int iSkill)
{
	switch (iSkill)
	{
		case 219:	// Sleep
		case 454:	// Sleep (master)
		case 394:	// Meteor Strike mastery
		case 431:	// Multi-Shot mastery
		case 463:	// Blind strengthener
		case 514:	// Fire Burst mastery
		case 516:	// Earthshake mastery
		case 566:	// Dragon Slasher mastery
			return true;
	}

	return false;
}

// the fake illusion (718) only takes the crowd control of these skills (S12 ObjAttack -> ApplyDebuffIllusionBossMonster)
void CCoreMagriffi::ApplyDebuffIllusionBossMonster(LPOBJ lpObj, LPOBJ lpTargetObj, CMagicInf * lpMagic)
{
	if (lpObj == NULL || lpTargetObj == NULL || lpMagic == NULL) return;

	if (lpMagic->m_Skill < 0 || lpMagic->m_Skill > MAX_SKILL - 1 ||
		gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE) ||
		gObjCheckUsedBuffEffect(lpTargetObj, BUFFTYPE_IRON_DEFENSE_STR))
	{
		return;
	}

	float fSkillValue = 0.0;

	if (g_MasterLevelSkillTreeSystem.CheckMasterLevelSkill(lpMagic->m_Skill) == TRUE)
	{
		fSkillValue = g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(lpMagic->m_Skill), lpMagic->m_Level);
	}

	if (lpMagic->m_Skill == 219 || lpMagic->m_Skill == 454)
	{
		if (lpObj->Type != OBJ_USER)
		{
			return;
		}

		int skillSuccessRate = lpObj->m_PlayerData->Energy / 30 + lpObj->m_CurseSpell / 6 + 20;

		if (lpMagic->m_Skill == 454) skillSuccessRate += fSkillValue;

		if (skillSuccessRate < rand() % 100)
		{
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
			return;
		}

		int nEffectTime = lpObj->m_PlayerData->Energy / 100 + 5 - lpTargetObj->Level / 20;

		if (nEffectTime < 1)
		{
			GSProtocol.GCDamageSend(lpObj->m_Index, lpTargetObj->m_Index, 0, 0, 0, 0);
			return;
		}

		if (gObjCheckPowerfulEffect(lpTargetObj, BUFFTYPE_SLEEP, nEffectTime, 0) == TRUE)
			GSProtocol.GCMagicAttackNumberSend(lpObj, 219, lpTargetObj->m_Index, FALSE);
		else
			gObjAddBuffEffect(lpTargetObj, BUFFTYPE_SLEEP, EFFECTTYPE_SLEEP, nEffectTime, 0, 0, nEffectTime);

		return;
	}

	// mastery stun skills: the master value is the stun rate
	if (fSkillValue > 0.0 && fSkillValue * 100.0 > (rand() % 10000))
	{
		gObjAddBuffEffect(lpTargetObj, BUFFTYPE_STUN, 0, 0, 0, 0, 2);
		gObjSetPosition(lpTargetObj->m_Index, lpTargetObj->X, lpTargetObj->Y);
	}
}

CEffectAttackInfo::CEffectAttackInfo()
{
	m_bIsUsing = FALSE;

	m_nMonIndex = -1;
	m_nDir = 8;
	m_nCheckCount = 0;
	m_nSlope = 0;
	m_nDuration = 0;

	m_btStartX = -1;
	m_btStartY = -1;
	m_btMapNumber = 0xFF;

	for (int i = 0; i < MAX_EFFECT_ATTACK_VIEWPORT; i++)
	{
		stVpPlayer[i].state = 0;
		stVpPlayer[i].number = -1;
		stVpPlayer2[i].state = 0;
		stVpPlayer2[i].number = -1;
	}

	for (int i = 0; i < MAX_EFFECT_ATTACK_VIEWPORT; i++)
	{
		attackedIndex[i] = -1;
		attackedCount[i] = 0;
	}

	m_nVpCount = 0;
	m_nVpCount2 = 0;
}

CEffectAttackInfo::~CEffectAttackInfo()
{
}

void CEffectAttackInfo::Clear()
{
	m_bIsUsing = FALSE;

	m_nMonIndex = -1;
	m_nDir = 8;
	m_nCheckCount = 0;
	m_nSlope = 0;
	m_nDuration = 0;

	m_btStartX = -1;
	m_btStartY = -1;
	m_btMapNumber = 0xFF;

	for (int i = 0; i < MAX_EFFECT_ATTACK_VIEWPORT; i++)
	{
		stVpPlayer[i].state = 0;
		stVpPlayer[i].number = -1;
		stVpPlayer2[i].state = 0;
		stVpPlayer2[i].number = -1;
		attackedIndex[i] = -1;
		attackedCount[i] = 0;
	}

	m_nVpCount = 0;
	m_nVpCount2 = 0;
}

void CEffectAttackInfo::CreateEffectFrustrum(LPOBJ lpObj)
{
	for (int i = 0; i < 4; i++)
	{
		nFrustrumX[i] = lpObj->FrustrumX[i];
		nFrustrumY[i] = lpObj->FrustrumY[i];
	}
}

void CEffectAttackInfo::ClearEffectViewport()
{
	for (int i = 0; i < MAX_EFFECT_ATTACK_VIEWPORT; i++)
	{
		stVpPlayer[i].state = 0;
		stVpPlayer[i].number = -1;
		stVpPlayer2[i].state = 0;
		stVpPlayer2[i].number = -1;
		attackedIndex[i] = -1;
		attackedCount[i] = 0;
	}

	m_nVpCount = 0;
	m_nVpCount2 = 0;
}

BOOL CEffectAttackInfo::CheckEffectViewport(int nX, int nY)
{
	if (nX < m_btStartX - 15
		|| nX > m_btStartX + 15
		|| nY < m_btStartY - 15
		|| nY > m_btStartY + 15)
	{
		return FALSE;
	}

	int j = 3;

	for (int i = 0; i < 4; j = i, i++)
	{
		if ((nFrustrumY[j] - nY) * (nFrustrumX[i] - nX) - (nFrustrumY[i] - nY) * (nFrustrumX[j] - nX) < 0)
		{
			return FALSE;
		}
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1403869A0: first free slot of the 20 entry list, -1 if the target is already listed or
// the list is full; marks state 1 / type 1 and increments m_nVpCount
int CEffectAttackInfo::AddEffectViewport(int aTargetIndex)
{
	int blank = -1;

	for (int n = 0; n < MAX_EFFECT_ATTACK_VIEWPORT; n++)
	{
		if (stVpPlayer[n].state != 0)
		{
			if (stVpPlayer[n].number == aTargetIndex)
			{
				return -1;
			}
		}

		else if (blank < 0)
		{
			blank = n;
		}
	}

	if (blank < 0)
	{
		return -1;
	}

	stVpPlayer[blank].state = 1;
	stVpPlayer[blank].number = aTargetIndex;
	stVpPlayer[blank].type = 1;
	m_nVpCount++;

	return blank;
}

CContinuousEffectAttackManager::CContinuousEffectAttackManager()
{
}

CContinuousEffectAttackManager::~CContinuousEffectAttackManager()
{
}

int CContinuousEffectAttackManager::IsUseEffectSkill()
{
	for (int i = 0; i < MAX_CONTINUOUS_EFFECT_ATTACK; i++)
	{
		if (m_stEffectAttack[i].m_bIsUsing == FALSE)
		{
			return i;
		}
	}

	return -1;
}

void CContinuousEffectAttackManager::EffectViewportListDestroy(int nEffectListIndex)
{
	if (nEffectListIndex < 0 || nEffectListIndex >= MAX_CONTINUOUS_EFFECT_ATTACK)
	{
		return;
	}

	if (m_stEffectAttack[nEffectListIndex].m_bIsUsing == false)
	{
		return;
	}

	for (int i = 0; i < MAX_EFFECT_ATTACK_VIEWPORT; i++)
	{
		int tObjNum = m_stEffectAttack[nEffectListIndex].stVpPlayer[i].number;

		if (tObjNum < 0 || tObjNum > g_ConfigRead.server.GetObjectMax() - 1)
		{
			continue;
		}

		if (gObj[tObjNum].m_State == 1 && gObj[tObjNum].Live == FALSE)
		{
			m_stEffectAttack[nEffectListIndex].stVpPlayer[i].state = 0;
		}

		if (gObj[tObjNum].Connected && gObj[tObjNum].m_State != 8 && gObj[tObjNum].Teleport == FALSE && gObj[tObjNum].m_State != 32)
		{
			if (m_stEffectAttack[nEffectListIndex].CheckEffectViewport(gObj[tObjNum].X, gObj[tObjNum].Y) == FALSE)
			{
				m_stEffectAttack[nEffectListIndex].stVpPlayer[i].state = 0;
			}
		}

		else
		{
			m_stEffectAttack[nEffectListIndex].stVpPlayer[i].state = 0;
		}
	}
}

void CContinuousEffectAttackManager::EffectViewportListCreate(int nEffectListIndex)
{
	if (nEffectListIndex < 0 || nEffectListIndex >= MAX_CONTINUOUS_EFFECT_ATTACK)
	{
		return;
	}

	if (m_stEffectAttack[nEffectListIndex].m_bIsUsing == false)
	{
		return;
	}

	for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		LPOBJ lpObj = &gObj[i];

		if (lpObj->Connected == PLAYER_PLAYING && 
			lpObj->Type == OBJ_USER && 
			(lpObj->m_State == 1 || lpObj->m_State == 2) && 
			lpObj->Live == TRUE &&
			m_stEffectAttack[nEffectListIndex].CheckEffectViewport(lpObj->X, lpObj->Y) == TRUE)
		{
			m_stEffectAttack[nEffectListIndex].AddEffectViewport(i);
		}
	}
}

void CContinuousEffectAttackManager::RegistEffectSkill(LPOBJ lpObj)
{
	int nIndex = IsUseEffectSkill();

	if (nIndex == -1)
	{
		return;
	}

	m_stEffectAttack[nIndex].m_bIsUsing = TRUE;
	m_stEffectAttack[nIndex].m_nMonIndex = lpObj->m_Index;
	m_stEffectAttack[nIndex].m_nDir = lpObj->Dir;
	m_stEffectAttack[nIndex].m_nCheckCount = 0;

	if (lpObj->Dir % 2) m_stEffectAttack[nIndex].m_nSlope = 0;
	else m_stEffectAttack[nIndex].m_nSlope = 1;

	m_stEffectAttack[nIndex].m_nDuration = 2500;
	m_stEffectAttack[nIndex].m_btStartX = lpObj->X;
	m_stEffectAttack[nIndex].m_btStartY = lpObj->Y;
	m_stEffectAttack[nIndex].m_btMapNumber = lpObj->MapNumber;

	m_stEffectAttack[nIndex].CreateEffectFrustrum(lpObj);
	m_stEffectAttack[nIndex].ClearEffectViewport();
	EffectViewportListCreate(nIndex);
}

void CContinuousEffectAttackManager::AttackCollisionEffect(int n)
{
	if (m_stEffectAttack[n].m_bIsUsing == false)
	{
		return;
	}

	BYTE btDeltaX1;
	BYTE btDeltaX2;
	BYTE btDeltaY1;
	BYTE btDeltaY2;

	if (m_stEffectAttack[n].m_nDir % 2 == 0)
	{
		btDeltaX1 = 1;
		btDeltaY1 = 1;
		btDeltaX2 = -1;
		btDeltaY2 = 1;
	}

	else if (m_stEffectAttack[n].m_nDir % 2 == 1)
	{
		btDeltaX1 = 1;
		btDeltaY1 = 0;
		btDeltaX2 = 0;
		btDeltaY2 = 1;
	}

	BYTE btX = m_stEffectAttack[n].m_btStartX;
	BYTE btY = m_stEffectAttack[n].m_btStartY;

	int nCheckCount = m_stEffectAttack[n].m_nCheckCount;
	m_stEffectAttack[n].m_nCheckCount++;

	int cnt = 0;

	for (int i = 0; i < MAX_EFFECT_ATTACK_VIEWPORT; i++)
	{
		if (m_stEffectAttack[n].attackedIndex[i] != -1 &&
			m_stEffectAttack[n].attackedCount[i] >= 1)
		{
			m_stEffectAttack[n].attackedCount[i]--;
		}
	}

	while (true)
	{
		if (m_stEffectAttack[n].stVpPlayer[cnt].state)
		{
			LPOBJ lpTargetObj = &gObj[m_stEffectAttack[n].stVpPlayer[cnt].number];

			if (CheckDistance(nCheckCount * btDeltaX1 + btX, nCheckCount * btDeltaY1 + btY, lpTargetObj->X, lpTargetObj->Y) <= 1)
			{
				bool bAttackedFlag = false;

				for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
				{
					if (m_stEffectAttack[n].attackedIndex[k] == lpTargetObj->m_Index)
					{
						if (m_stEffectAttack[n].attackedCount[k] < 2)
						{
							gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
							gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
							m_stEffectAttack[n].attackedCount[k]++;
						}

						bAttackedFlag = true;
					}
				}

				if (bAttackedFlag == false)
				{
					int findNotUseIndex = -1;

					for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
					{
						if (m_stEffectAttack[n].attackedIndex[k] == -1)
						{
							findNotUseIndex = k;
							break;
						}
					}

					if (findNotUseIndex != -1)
					{
						m_stEffectAttack[n].attackedIndex[findNotUseIndex] = lpTargetObj->m_Index;
						gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
						m_stEffectAttack[n].attackedCount[findNotUseIndex] = 1;
					}
				}
			}

			if (CheckDistance(btX - nCheckCount * btDeltaX1, btY - nCheckCount * btDeltaY1, lpTargetObj->X, lpTargetObj->Y) <= 1 &&
				m_stEffectAttack[n].attackedIndex[0] == -1)
			{
				bool bAttackedFlag = false;

				for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
				{
					if (m_stEffectAttack[n].attackedIndex[k] == lpTargetObj->m_Index)
					{
						if (m_stEffectAttack[n].attackedCount[k] < 2)
						{
							gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
							gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
							m_stEffectAttack[n].attackedCount[k]++;
						}

						bAttackedFlag = true;
					}
				}

				if (bAttackedFlag == false)
				{
					int findNotUseIndex = -1;

					for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
					{
						if (m_stEffectAttack[n].attackedIndex[k] == -1)
						{
							findNotUseIndex = k;
							break;
						}
					}

					if (findNotUseIndex != -1)
					{
						m_stEffectAttack[n].attackedIndex[findNotUseIndex] = lpTargetObj->m_Index;
						gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
						m_stEffectAttack[n].attackedCount[findNotUseIndex] = 1;
					}
				}
			}

			if (CheckDistance(nCheckCount * btDeltaX2 + btX, nCheckCount * btDeltaY2 + btY, lpTargetObj->X, lpTargetObj->Y) <= 1 &&
				m_stEffectAttack[n].attackedIndex[0] == -1)
			{
				bool bAttackedFlag = false;

				for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
				{
					if (m_stEffectAttack[n].attackedIndex[k] == lpTargetObj->m_Index)
					{
						if (m_stEffectAttack[n].attackedCount[k] < 2)
						{
							gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
							gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
							m_stEffectAttack[n].attackedCount[k]++;
						}

						bAttackedFlag = true;
					}
				}

				if (bAttackedFlag == false)
				{
					int findNotUseIndex = -1;

					for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
					{
						if (m_stEffectAttack[n].attackedIndex[k] == -1)
						{
							findNotUseIndex = k;
							break;
						}
					}

					if (findNotUseIndex != -1)
					{
						m_stEffectAttack[n].attackedIndex[findNotUseIndex] = lpTargetObj->m_Index;
						gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
						m_stEffectAttack[n].attackedCount[findNotUseIndex] = 1;
					}
				}
			}

			if (CheckDistance(btX - nCheckCount * btDeltaX2, btY - nCheckCount * btDeltaY2, lpTargetObj->X, lpTargetObj->Y) <= 1 &&
				m_stEffectAttack[n].attackedIndex[0] == -1)
			{
				bool bAttackedFlag = false;

				for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
				{
					if (m_stEffectAttack[n].attackedIndex[k] == lpTargetObj->m_Index)
					{
						if (m_stEffectAttack[n].attackedCount[k] < 2)
						{
							gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
							gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
							m_stEffectAttack[n].attackedCount[k]++;
						}

						bAttackedFlag = true;
					}
				}

				if (bAttackedFlag == false)
				{
					int findNotUseIndex = -1;

					for (int k = 0; k < MAX_EFFECT_ATTACK_VIEWPORT; k++)
					{
						if (m_stEffectAttack[n].attackedIndex[k] == -1)
						{
							findNotUseIndex = k;
							break;
						}
					}

					if (findNotUseIndex != -1)
					{
						m_stEffectAttack[n].attackedIndex[findNotUseIndex] = lpTargetObj->m_Index;
						gObjAttack(&gObj[m_stEffectAttack[n].m_nMonIndex], lpTargetObj, 0, 0, 0, (lpTargetObj->Life * 30 / 100), 0, 0, 0, 0);
						gObjAddBuffEffect(lpTargetObj, BUFFTYPE_NARS_SPIN, 0, 0, 0, 0, 2);
						m_stEffectAttack[n].attackedCount[findNotUseIndex] = 1;
					}
				}
			}

			if (nCheckCount >= 8)
			{
				m_stEffectAttack[n].m_bIsUsing = false;
				m_stEffectAttack[n].ClearEffectViewport();
				return;
			}
		}

		cnt++;

		if (cnt >= MAX_EFFECT_ATTACK_VIEWPORT)
			break;
	}

	for (int i = 0; i < MAX_EFFECT_ATTACK_VIEWPORT; i++)
	{
		m_stEffectAttack[n].attackedIndex[i] = -1;
		m_stEffectAttack[n].attackedCount[i] = 0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140387D70: integer distance (sqrt) between two BYTE positions, 0 for the same tile
int CContinuousEffectAttackManager::CheckDistance(BYTE x1, BYTE y1, BYTE x2, BYTE y2)
{
	if (x1 == x2 && y1 == y2)
	{
		return 0;
	}

	float tx = x1 - x2;
	float ty = y1 - y2;

	return (int)sqrt((tx*tx) + (ty*ty));
}
