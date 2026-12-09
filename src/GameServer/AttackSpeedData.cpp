//////////////////////////////////////////////////////////////////////
// AttackSpeedData.cpp
#include "stdafx.h"
#include "AttackSpeedData.h"
#include "user.h"
#include "configread.h"
#include "TLog.h"
#include "GameMain.h"
#include "MagicDamage.h"
#include "AbilityCard.h"
#include "SkillTree4th.h"

#include "AttackSpeedDataTable.h"

CAttackSpeedData g_AttackSpeedData;

struct ATTACK_SPEED_TABLE_INFO	// dump 140B1FCC0
{
	int iMinSpeed;
	int iMaxSpeed;
	int iDelay;	// ms
};

static const ATTACK_SPEED_TABLE_INFO g_AttackSpeedTable[] =
{
	{ 0, 8, 1016 },
	{ 9, 11, 969 },
	{ 12, 14, 937 },
	{ 15, 17, 922 },
	{ 18, 20, 875 },
	{ 21, 25, 828 },
	{ 26, 29, 781 },
	{ 30, 34, 703 },
	{ 35, 40, 672 },
	{ 41, 46, 640 },
	{ 47, 54, 593 },
	{ 55, 62, 547 },
	{ 63, 72, 515 },
	{ 73, 96, 437 },
	{ 97, 112, 390 },
	{ 113, 131, 359 },
	{ 132, 156, 312 },
	{ 157, 187, 282 },
	{ 188, 229, 235 },
	{ 230, 287, 187 },
	{ 288, 374, 156 },
	{ 375, 520, 93 },
	{ 521, 812, 16 },
	{ 813, 10000, 10 },
};

void ATTACK_SPEED_STATE::Clear()
{
	this->i64TableTick = GetTickCount64();
	this->iTableSpeedIndex = 0;
	this->i64NextTick = 0;
	this->i64LastTick = 0;
	this->i64GlobalDelayTick = 0;
	this->iCredit = 0;
	this->iChainSkill = -1;
	this->iChainIndex = 0;
	this->iChainAction = -1;
	this->i64ChainStartTick = 0;
	this->iPendingSkill = -1;
	this->iPendingCount = 0;
	this->i64PendingStartTick = 0;
	this->i64PendingEndTick = 0;
	this->bChainActionRange = false;
	this->iCacheVersion = -1;
	this->iCacheSkill = -1;
	this->iCacheClass = -1;
	this->iCacheWeapon = -1;
	this->iCacheAttackSpeed = -1;
	this->iCacheMagicSpeed = -1;
	this->iCacheRawAttackSpeed = -1;
	this->iCacheBaseSkill = -1;
	this->lpCacheSkill = NULL;
	this->iCacheTime = -1;
	this->iCacheAction = -1;
}

CAttackSpeedData::CAttackSpeedData()
{
	this->m_bLoaded = false;
	this->m_iVersion = 0;
	memset(this->m_Action, 0, sizeof(this->m_Action));
	memset(this->m_iBaseSkill, -1, sizeof(this->m_iBaseSkill));
}

CAttackSpeedData::~CAttackSpeedData()
{
}

void CAttackSpeedData::LoadEmbedded()
{
	this->m_iVersion++;
	this->m_bLoaded = false;
	this->m_mapSkill.clear();
	memset(this->m_Action, 0, sizeof(this->m_Action));
	memset(this->m_iBaseSkill, -1, sizeof(this->m_iBaseSkill));

	for (int i = 0; i < _countof(g_AttackSpeedActionData); i++)
	{
		const ATTACK_SPEED_ACTION_DATA & Data = g_AttackSpeedActionData[i];
		ATTACK_SPEED_ACTION_INFO & Action = this->m_Action[Data.iAction];

		Action.bUse = true;
		Action.iLength = Data.iLength;
		Action.iType = Data.iType;
		Action.fBase = Data.fBase;
		Action.fSpeedMul = Data.fSpeedMul;
		Action.iCapSpeed = Data.iCapSpeed;
		Action.fCapValue = Data.fCapValue;
	}

	for (int i = 0; i < _countof(g_AttackSpeedSkillData); i++)
	{
		const ATTACK_SPEED_SKILL_DATA & Data = g_AttackSpeedSkillData[i];
		ATTACK_SPEED_SKILL_INFO & Info = this->m_mapSkill[Data.iSkill];

		Info.btGlobalDelay = Data.btGlobalDelay;
		Info.btKeepChain = Data.btKeepChain;
		Info.iHits = Data.iHits;
		Info.fHitAdd = Data.fHitAdd;
		Info.fHitSpeedMul = Data.fHitSpeedMul;

		for (int n = 0; n < MAX_ATTACK_SPEED_HIT_TIME && Data.iHitTime[n] != 0; n++)
		{
			Info.vtHitTime.push_back(Data.iHitTime[n]);
		}
	}

	for (int i = 0; i < _countof(g_AttackSpeedSkillActionData); i++)
	{
		const ATTACK_SPEED_SKILL_ACTION_DATA & Data = g_AttackSpeedSkillActionData[i];

		for (int n = 0; n < MAX_ATTACK_SPEED_SKILL_ACTION && Data.iAction[n] != 0; n++)
		{
			this->AddSkillAction(this->m_mapSkill[Data.iSkill], Data.iClass, Data.iWeapon, Data.iAction[n]);
		}
	}

	this->MakeBaseSkill();
	this->m_bLoaded = true;

	g_Log.Add("[AttackSpeedData] embedded: %d actions, %d skills", _countof(g_AttackSpeedActionData), this->m_mapSkill.size());
}

void CAttackSpeedData::AddSkillAction(ATTACK_SPEED_SKILL_INFO & Info, int iClass, int iWeapon, int iAction)
{
	if (iClass < 0 || iClass >= MAX_ATTACK_SPEED_CLASS)
	{
		return;
	}

	if (iAction < 0 || iAction >= MAX_ATTACK_SPEED_ACTION || this->m_Action[iAction].bUse == false)
	{
		return;
	}

	Info.vtClassAction[iClass].push_back(iAction);

	if (iWeapon != -1)
	{
		Info.vtClassWeaponAction[iClass][iWeapon].push_back(iAction);
	}
}

// the base skill of each skill: the first of its brand chain (up to 8 steps) with data
void CAttackSpeedData::MakeBaseSkill()
{
	for (int i = 0; i < MAX_SKILL; i++)
	{
		int iSkill = i;

		for (int n = 0; n < 8; n++)
		{
			if (iSkill < 1 || iSkill >= MAX_SKILL || iSkill == 75)
			{
				break;
			}

			if (this->m_mapSkill.find(iSkill) != this->m_mapSkill.end())
			{
				this->m_iBaseSkill[i] = iSkill;
				break;
			}

			iSkill = MagicDamageC.GetBrandOfSkill(iSkill);
		}
	}

	this->m_iBaseSkill[0] = this->m_mapSkill.find(0) != this->m_mapSkill.end() ? 0 : -1;
}

int CAttackSpeedData::GetBaseSkill(int aIndex, int iSkill)
{
	if (iSkill < 0 || iSkill >= MAX_SKILL)
	{
		return -1;
	}

	if (this->m_iBaseSkill[iSkill] != -1)
	{
		return this->m_iBaseSkill[iSkill];
	}

	int iReqSkill = g_AbilityCard.GetCardReqSkill(&gObj[aIndex], iSkill);	// a 5th skill uses the data of its 4th skill

	if (iReqSkill < 1 || iReqSkill >= MAX_SKILL)
	{
		return -1;
	}

	return this->m_iBaseSkill[iReqSkill];
}

ATTACK_SPEED_SKILL_INFO * CAttackSpeedData::GetSkill(int iSkill)
{
	std::map<int, ATTACK_SPEED_SKILL_INFO>::iterator It = this->m_mapSkill.find(iSkill);

	if (It == this->m_mapSkill.end())
	{
		return NULL;
	}

	return &It->second;
}

float CAttackSpeedData::GetActionSpeed(int iAction, int iAttackSpeed, int iMagicSpeed)
{
	if (iAction < 0 || iAction >= MAX_ATTACK_SPEED_ACTION || this->m_Action[iAction].bUse == false)
	{
		return 0.0f;
	}

	ATTACK_SPEED_ACTION_INFO & Action = this->m_Action[iAction];
	int iSpeed = Action.iType == 2 ? iMagicSpeed : iAttackSpeed;

	if (Action.iType == 0)
	{
		return Action.fBase;
	}

	if (Action.iCapSpeed > 0 && iSpeed >= Action.iCapSpeed)
	{
		return Action.fCapValue + Action.fBase;
	}

	return (float)iSpeed * Action.fSpeedMul + Action.fBase;
}

int CAttackSpeedData::GetActionTime(int iAction, int iLength, int iAttackSpeed, int iMagicSpeed)
{
	float fSpeed = this->GetActionSpeed(iAction, iAttackSpeed, iMagicSpeed);

	if (fSpeed <= 0.0f)
	{
		return -1;
	}

	int iFrames = (int)ceilf((float)iLength / fSpeed - 0.01f);

	if (iFrames < 1)
	{
		iFrames = 1;
	}

	return iFrames * ATTACK_SPEED_FRAME_TIME;
}

// shortest action time of the skill for the class / weapon type
int CAttackSpeedData::GetSkillTime(ATTACK_SPEED_SKILL_INFO * lpInfo, int iClass, int iWeapon, int iAttackSpeed, int iMagicSpeed, int iRawAttackSpeed, int * lpAction)
{
	if (lpInfo == NULL || iClass < 0 || iClass >= MAX_ATTACK_SPEED_CLASS)
	{
		return -1;
	}

	std::vector<int> * lpList = &lpInfo->vtClassAction[iClass];

	if (iWeapon >= 0 && iWeapon < MAX_ATTACK_SPEED_WEAPON && lpInfo->vtClassWeaponAction[iClass][iWeapon].empty() == false)
	{
		lpList = &lpInfo->vtClassWeaponAction[iClass][iWeapon];
	}

	int iBestTime = -1;

	for (std::vector<int>::iterator It = lpList->begin(); It != lpList->end(); It++)
	{
		int iAction = *It;
		int iLength = this->m_Action[iAction].iLength;
		int iTime = this->GetActionTime(iAction, iLength, iAttackSpeed, iMagicSpeed);

		if (iTime == -1)
		{
			continue;
		}

		if (lpInfo->iHits > 0)
		{
			float fSpeed = this->GetActionSpeed(iAction, iAttackSpeed, iMagicSpeed);
			float fHitSpeed = (float)iRawAttackSpeed * lpInfo->fHitSpeedMul + lpInfo->fHitAdd;
			int iHitFrames = (int)ceilf((float)lpInfo->iHits / fSpeed - 0.01f);
			float fHitEnd = (float)iHitFrames * fSpeed;

			if (fHitSpeed > 0.0f && (float)iLength > fHitEnd)
			{
				iTime = ((int)ceilf(((float)iLength - fHitEnd) / fHitSpeed - 0.01f) + iHitFrames) * ATTACK_SPEED_FRAME_TIME;
			}
		}

		if (iBestTime == -1 || iTime < iBestTime)
		{
			iBestTime = iTime;
			*lpAction = iAction;
		}
	}

	return iBestTime;
}

// 4th skill tree enhancement 1008 (attack speed) of the skill or of the 4th skill of a 5th skill card
int CAttackSpeedData::GetTreeAttackSpeed(OBJECTSTRUCT * lpObj, int iSkill)
{
	if (iSkill < 1 || iSkill >= MAX_SKILL)
	{
		return 0;
	}

	if (g_SkillTree4th.IsTreeSkill(iSkill) == false)
	{
		if (g_AbilityCard.IsTreeSkill(iSkill) == false)
		{
			return 0;
		}

		iSkill = g_AbilityCard.GetCardReqSkill(lpObj, iSkill);

		if (g_SkillTree4th.IsTreeSkill(iSkill) == false)
		{
			return 0;
		}
	}

	float fValue = g_SkillTree4th.GetSkillEnhanceValue(lpObj, iSkill, 1008);

	if (fValue <= 0.0f)
	{
		return 0;
	}

	return (int)fValue;
}

// speeds the check uses: the player's own + skill bonuses + SpeedHackDataSpeedMargin, at most the class maximum
void CAttackSpeedData::GetCheckSpeed(int aIndex, int iSkill, int & iAttackSpeed, int & iMagicSpeed)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iMaxSpeed = g_ConfigRead.calc.MaxAttackSpeed[lpObj->Class];
	int iCard = (iSkill >= 1 && iSkill < MAX_SKILL) ? g_AbilityCard.GetCardStaticOption(lpObj, iSkill, 1) : 0;
	int iAdd = this->GetTreeAttackSpeed(lpObj, iSkill) + g_ConfigRead.antihack.SpeedHackDataSpeedMargin + iCard;

	iAttackSpeed = min(iMaxSpeed, lpObj->m_AttackSpeed + iAdd);
	iMagicSpeed = min(iMaxSpeed, lpObj->m_MagicSpeed + iAdd);
}

bool CAttackSpeedData::IsAttackWeapon(CItem * lpItem)
{
	if (lpItem->IsItem() == FALSE)
	{
		return false;
	}

	switch (GetItemKindB(lpItem->m_Type))
	{
		case 10:
		case 11:
		case 14:
		case 15:
		case 75:
		case 89:
		case 90:
		case 91:
		case 114:
			return false;
	}

	return true;
}

// 0 none, 1 weapon, 2 two handed staff, 3 bow / crossbow, 4 gun
int CAttackSpeedData::GetWeaponType(OBJECTSTRUCT * lpObj)
{
	CItem * lpRight = &lpObj->pInventory[0];
	CItem * lpLeft = &lpObj->pInventory[1];

	if (lpObj->Class == CLASS_ELF)
	{
		if ((lpRight->IsItem() && (GetItemKindB(lpRight->m_Type) == 8 || GetItemKindB(lpRight->m_Type) == 9)) ||
			(lpLeft->IsItem() && (GetItemKindB(lpLeft->m_Type) == 8 || GetItemKindB(lpLeft->m_Type) == 9)))
		{
			return 3;
		}
	}
	else if (lpObj->Class == 10)
	{
		if ((lpRight->IsItem() && GetItemKindB(lpRight->m_Type) == 84) || (lpLeft->IsItem() && GetItemKindB(lpLeft->m_Type) == 84))
		{
			return 4;
		}
	}
	else if (lpObj->Class == CLASS_WIZARD || lpObj->Class == CLASS_MAGUMSA || lpObj->Class == 11)
	{
		if (lpRight->IsItem() && lpRight->m_Type >= ITEMGET(5,0) && lpRight->m_Type < ITEMGET(6,0) && lpRight->m_TwoHand != 0)
		{
			return 2;
		}
	}

	return (this->IsAttackWeapon(lpRight) == true || this->IsAttackWeapon(lpLeft) == true) ? 1 : 0;
}

int CAttackSpeedData::GetTableSpeedIndex(int iAttackSpeed, int iDefault)
{
	for (int i = 0; i < _countof(g_AttackSpeedTable); i++)
	{
		if (iAttackSpeed >= g_AttackSpeedTable[i].iMinSpeed && iAttackSpeed <= g_AttackSpeedTable[i].iMaxSpeed)
		{
			return i;
		}
	}

	return iDefault;
}

float CAttackSpeedData::GetTableSkillRate(int iSkill)
{
	switch (iSkill)
	{
		case 1203:
			return 0.25f;
		case 24: case 414: case 418: case 1081:
			return 0.45f;
		case 238: case 523: case 1098:
			return 0.5f;
		case 261: case 552: case 555:
			return 0.55f;
		case 41: case 42: case 43: case 262: case 330: case 331: case 332: case 333: case 339: case 342: case 481:
		case 558: case 562: case 811: case 812: case 1069: case 1071: case 1112:
			return 0.6f;
		case 9: case 385: case 487: case 1078: case 1501:
			return 0.65f;
		case 26: case 27: case 28: case 232: case 337: case 340: case 343: case 807: case 809: case 1202:
			return 0.7f;
		case 78: case 518: case 520:
			return 0.79f;
		case 61: case 508: case 514: case 737: case 1096: case 1099:
			return 0.8f;
		case 20: case 329:
			return 0.85f;
		case 22: case 326: case 479:
			return 0.87f;
		case 274:
			return 0.93f;
		case 723: case 1072:
			return 0.96f;
		case 14: case 381: case 486:
			return 3.5f;
		case 10: case 388:
			return 4.0f;
	}

	return 1.0f;
}

bool CAttackSpeedData::CheckTable(int aIndex, int iSkill, int iMode)
{
	LPOBJ lpObj = &gObj[aIndex];
	ATTACK_SPEED_STATE & State = lpObj->m_PlayerData->m_AttackSpeedState;
	ULONGLONG i64Now = GetTickCount64();
	int iIndex = State.iTableSpeedIndex;

	if (iMode == 1)
	{
		int iAttackSpeed = 0;
		int iMagicSpeed = 0;
		this->GetCheckSpeed(aIndex, iSkill, iAttackSpeed, iMagicSpeed);
		iIndex = this->GetTableSpeedIndex(iAttackSpeed, iIndex);
	}

	LONGLONG i64Delay = g_AttackSpeedTable[iIndex].iDelay;
	CItem * lpRight = &lpObj->pInventory[0];
	CItem * lpLeft = &lpObj->pInventory[1];

	switch (lpObj->Class)
	{
		case CLASS_WIZARD:
			if (lpRight->IsItem() == FALSE)
			{
				i64Delay = (LONGLONG)((float)i64Delay * 0.55f);
			}
			else if (iSkill > 0)
			{
				i64Delay = (LONGLONG)((float)i64Delay * 0.79f);
			}
			break;
		case CLASS_ELF:
			if (lpRight->IsItem() == FALSE)
			{
				i64Delay = (LONGLONG)((float)i64Delay * 0.55f);
			}
			else
			{
				i64Delay = (LONGLONG)((float)i64Delay * (iSkill > 0 ? 0.79f : 0.93f));
			}
			break;
		case CLASS_SUMMONER:
			if (lpRight->IsItem() == FALSE && lpLeft->IsItem() == TRUE)
			{
				i64Delay = (LONGLONG)((float)i64Delay * 0.6f);
			}
			else if (lpRight->IsItem() == TRUE || lpLeft->IsItem() == TRUE)
			{
				if (iSkill > 0)
				{
					i64Delay = (LONGLONG)((float)i64Delay * 0.79f);
				}
			}
			else
			{
				i64Delay = (LONGLONG)((float)i64Delay * 0.55f);
			}
			break;
		case 8:
			if (lpRight->IsItem() == TRUE || lpLeft->IsItem() == TRUE)
			{
				if (iSkill > 0)
				{
					i64Delay = (LONGLONG)((float)i64Delay * 0.79f);
				}
			}
			else
			{
				i64Delay = (LONGLONG)((float)i64Delay * 0.55f);
			}
			break;
		default:
			if (this->IsAttackWeapon(lpRight) == false && this->IsAttackWeapon(lpLeft) == false)
			{
				i64Delay = (LONGLONG)((float)i64Delay * 0.44f);
			}
			break;
	}

	DWORD dwExpected = (DWORD)(LONGLONG)(this->GetTableSkillRate(iSkill) * (float)(DWORD)i64Delay);
	DWORD dwActual = (DWORD)(i64Now - State.i64TableTick);

	if (dwActual >= dwExpected)
	{
		State.i64TableTick = i64Now;
		return true;
	}

	if (g_ConfigRead.antihack.SpeedHackTableDebugLog == true)
	{
		float fRatio = dwExpected != 0 ? (float)dwActual * 100.0f / (float)dwExpected : 0.0f;

		g_Log.AddC(TColor::Red, "[AttackDelay][%d][%s][%s] SkillId[%d] Expected Delay: %d Actual Delay: %d Attack Speed: %d, Ratio: %f",
			aIndex, lpObj->AccountID, lpObj->Name, iSkill, dwExpected, dwActual, lpObj->m_AttackSpeed, (double)fRatio);
		AntiHackLog->Output("[AttackDelay][%d][%s][%s] SkillId[%d] Expected Delay: %d Actual Delay: %d Attack Speed: %d, Ratio: %f",
			aIndex, lpObj->AccountID, lpObj->Name, iSkill, dwExpected, dwActual, lpObj->m_AttackSpeed, (double)fRatio);
	}

	return false;
}

// AntiHack.ini SpeedHackDataTrace / SpeedHackDataTraceCharacter (compared with the character name)
bool CAttackSpeedData::IsTraceUser(LPOBJ lpObj)
{
	if (g_ConfigRead.antihack.SpeedHackDataTrace == false)
	{
		return false;
	}

	return g_ConfigRead.antihack.SpeedHackDataTraceCharacter.empty() == true ||
		strcmp(g_ConfigRead.antihack.SpeedHackDataTraceCharacter.c_str(), lpObj->Name) == 0;
}

// the heads that get 16 bytes in the trace: sent 24 4C 52 86 A2 C8 E2 E5 F7, received 10 1B 1E 33 3D 40 50 55 C1 C3 C4
bool CAttackSpeedData::IsTracePacket(bool bSend, BYTE btHead)
{
	if (bSend == true)
	{
		switch (btHead)
		{
			case 0x24: case 0x4C: case 0x52: case 0x86: case 0xA2: case 0xC8: case 0xE2: case 0xE5: case 0xF7:
				return true;
		}

		return false;
	}

	switch (btHead)
	{
		case 0x10: case 0x1B: case 0x1E: case 0x33: case 0x3D: case 0x40: case 0x50: case 0x55: case 0xC1: case 0xC3: case 0xC4:
			return true;
	}

	return false;
}

void CAttackSpeedData::TracePacket(int aIndex, bool bSend, LPBYTE lpPacket, int iSize)
{
	if (g_ConfigRead.antihack.SpeedHackDataTrace == false || g_ConfigRead.antihack.SpeedHackDataTraceCharacter.empty() == true ||
		gObj[aIndex].Type != OBJ_USER || this->IsTraceUser(&gObj[aIndex]) == false)
	{
		return;
	}

	bool bC2 = lpPacket[0] == 0xC2 || lpPacket[0] == 0xC4;
	int iBytes = this->IsTracePacket(bSend, lpPacket[bC2 ? 3 : 2]) == true ? 16 : (bC2 ? 5 : 4);	// else only the header
	char szHex[16 * 3 + 1] = { 0 };

	iBytes = min(iBytes, iSize);

	for (int i = 0; i < iBytes; i++)
	{
		sprintf(&szHex[i * 3], "%02X ", lpPacket[i]);
	}

	g_Log.Add("[AttackSpeedTrace][%d][%s][%s] Tick[%I64u] %s[%d] %s", aIndex, gObj[aIndex].AccountID, gObj[aIndex].Name,
		GetTickCount64(), bSend == true ? "Send" : "Recv", iSize, szHex);
}

int CAttackSpeedData::CheckModel(int aIndex, int iSkill, bool bMagic)
{
	LPOBJ lpObj = &gObj[aIndex];
	ATTACK_SPEED_STATE & State = lpObj->m_PlayerData->m_AttackSpeedState;
	LONGLONG i64Now = (LONGLONG)GetTickCount64();
	int iRecvSkill = iSkill;
	bool bPending = false;

	if (bMagic == true && State.iPendingSkill != -1 && i64Now <= (LONGLONG)State.i64PendingEndTick + ATTACK_SPEED_PENDING_TIME)
	{
		bPending = true;
		iSkill = State.iPendingSkill;
	}

	int iAttackSpeed = 0;
	int iMagicSpeed = 0;
	this->GetCheckSpeed(aIndex, iSkill, iAttackSpeed, iMagicSpeed);

	int iWeapon = iSkill == 0 ? this->GetWeaponType(lpObj) : -1;

	if (State.iCacheVersion != this->m_iVersion || State.iCacheSkill != iSkill || State.iCacheClass != lpObj->Class ||
		State.iCacheWeapon != iWeapon || State.iCacheAttackSpeed != iAttackSpeed || State.iCacheMagicSpeed != iMagicSpeed ||
		State.iCacheRawAttackSpeed != lpObj->m_AttackSpeed)
	{
		State.iCacheVersion = this->m_iVersion;
		State.iCacheSkill = iSkill;
		State.iCacheClass = lpObj->Class;
		State.iCacheWeapon = iWeapon;
		State.iCacheAttackSpeed = iAttackSpeed;
		State.iCacheMagicSpeed = iMagicSpeed;
		State.iCacheRawAttackSpeed = lpObj->m_AttackSpeed;
		State.iCacheBaseSkill = this->GetBaseSkill(aIndex, iSkill);
		State.lpCacheSkill = this->GetSkill(State.iCacheBaseSkill);
		State.iCacheAction = -1;
		State.iCacheTime = this->GetSkillTime(State.lpCacheSkill, lpObj->Class, iWeapon, iAttackSpeed, iMagicSpeed, lpObj->m_AttackSpeed, &State.iCacheAction);
	}

	bool bTrace = this->IsTraceUser(lpObj);

	if (State.iCacheTime == -1)
	{
		if (bTrace == true)	// dump 1402AC59B
		{
			g_Log.Add("[AttackSpeedTrace][%d][%s][%s] Tick[%I64u] Skill[%d/%d] Result[NoData, the table decides]",
				aIndex, lpObj->AccountID, lpObj->Name, i64Now, iRecvSkill, State.iCacheBaseSkill);
		}

		return -1;
	}

	// dump 1402ACAB0: the values before the check, for the trace
	LONGLONG i64TraceAnnounce = bPending == true ? i64Now - (LONGLONG)State.i64PendingStartTick : -1;
	LONGLONG i64TraceGap = State.i64LastTick != 0 ? i64Now - (LONGLONG)State.i64LastTick : -1;
	LONGLONG i64TraceSendGap = State.i64GlobalDelayTick != 0 ? i64Now - (LONGLONG)State.i64GlobalDelayTick : -1;
	LONGLONG i64TraceNext = (LONGLONG)State.i64NextTick - i64Now;
	int iTraceCast = State.iChainSkill;
	int iTraceCredit = State.iCredit;

	ATTACK_SPEED_SKILL_INFO * lpInfo = State.lpCacheSkill;
	int iTolerance = g_ConfigRead.antihack.SpeedHackDataTolerance;
	int iTime = State.iCacheTime;
	int iChainIndex = State.iChainIndex;
	bool bChain = false;
	LONGLONG i64Start = i64Now;
	LONGLONG i64Expected = (LONGLONG)State.i64NextTick;

	if (lpInfo->vtHitTime.empty() == false && State.iCacheBaseSkill == State.iChainSkill && iChainIndex + 1 < (int)lpInfo->vtHitTime.size())
	{
		// next hit of a multi hit action
		bChain = true;

		if (State.i64ChainStartTick != 0)
		{
			int iHit = this->GetActionTime(State.iChainAction, lpInfo->vtHitTime[iChainIndex + 1], iAttackSpeed, iMagicSpeed);
			i64Expected = (LONGLONG)State.i64ChainStartTick + iHit * iTolerance / 100;
		}
		else
		{
			int iHit = this->GetActionTime(State.iChainAction, lpInfo->vtHitTime[iChainIndex + 1] - lpInfo->vtHitTime[iChainIndex], iAttackSpeed, iMagicSpeed);
			i64Expected = (LONGLONG)State.i64LastTick + iHit * iTolerance / 100;

			if (iChainIndex == 0)
			{
				int iFirstHit = this->GetActionTime(State.iChainAction, lpInfo->vtHitTime[0], iAttackSpeed, iMagicSpeed);
				State.i64NextTick = (ULONGLONG)((LONGLONG)State.i64LastTick + iTime * iTolerance / 100 - iFirstHit);
			}
		}
	}
	else
	{
		if (lpInfo->vtHitTime.empty() == false)
		{
			// the action started at its first hit
			i64Start = i64Now - this->GetActionTime(State.iCacheAction, lpInfo->vtHitTime.back(), iAttackSpeed, iMagicSpeed);

			if (bPending == true && (ULONGLONG)i64Start < State.i64PendingStartTick)
			{
				i64Start = (LONGLONG)State.i64PendingStartTick;
			}
		}

		if (bPending == true)
		{
			i64Expected = (LONGLONG)State.i64NextTick - i64Start + i64Now;
		}
		else if (State.iCacheBaseSkill == 0 && State.bChainActionRange == true)
		{
			i64Expected = i64Now;
		}
	}

	if (lpInfo->btGlobalDelay == 1 && State.i64GlobalDelayTick != 0)
	{
		LONGLONG i64Global = (LONGLONG)State.i64GlobalDelayTick + iTolerance * ATTACK_SPEED_GLOBAL_DELAY / 100;

		if ((ULONGLONG)i64Expected < (ULONGLONG)i64Global)
		{
			i64Expected = i64Global;
		}
	}

	LONGLONG i64Early = i64Expected - i64Now;

	if (i64Early > State.iCredit)
	{
		if (g_ConfigRead.antihack.SpeedHackTableDebugLog == true || g_ConfigRead.antihack.SpeedHackTableMode == 1)
		{
			AntiHackLog->Output("[AttackSpeedData][%d][%s][%s] Skill[%d/%d] Class[%d] Speed[%d/%d] Action[%d] ActionTime[%d] Early[%I64d] Credit[%d]",
				aIndex, lpObj->AccountID, lpObj->Name, iRecvSkill, State.iCacheBaseSkill, lpObj->Class, lpObj->m_AttackSpeed, lpObj->m_MagicSpeed,
				State.iCacheAction, iTime, i64Early, State.iCredit);
			AntiHackEvent(lpObj, "ATTACK_SPEED_TABLE", "Skill=%d/%d Class=%d Speed=%d/%d Action=%d ActionTime=%d Early=%I64d Credit=%d", iRecvSkill, State.iCacheBaseSkill, lpObj->Class, lpObj->m_AttackSpeed, lpObj->m_MagicSpeed, State.iCacheAction, iTime, i64Early, State.iCredit);

			if (g_ConfigRead.antihack.SpeedHackTableDebugLog == true)
			{
				g_Log.AddC(TColor::Red, "[AttackSpeedData][%d][%s][%s] Skill[%d/%d] Class[%d] Speed[%d/%d] Action[%d] ActionTime[%d] Early[%I64d] Credit[%d]",
					aIndex, lpObj->AccountID, lpObj->Name, iRecvSkill, State.iCacheBaseSkill, lpObj->Class, lpObj->m_AttackSpeed, lpObj->m_MagicSpeed,
					State.iCacheAction, iTime, i64Early, State.iCredit);
			}
		}

		if (bTrace == true)
		{
			g_Log.Add("[AttackSpeedTrace][%d][%s][%s] Tick[%I64u] Skill[%d/%d] Speed[%d/%d] Action[%d] ActionTime[%d] Cast[%d] Hit[%d/%d%s] Announce[%I64d] Gap[%I64d] SendGap[%I64d] Next[%I64d>%I64d] Early[%I64d] Credit[%d>%d] Result[%s]",
				aIndex, lpObj->AccountID, lpObj->Name, i64Now, iRecvSkill, State.iCacheBaseSkill, iAttackSpeed, iMagicSpeed, State.iCacheAction, iTime,
				iTraceCast, iChainIndex, (int)lpInfo->vtHitTime.size(), bChain == true ? " next" : "", i64TraceAnnounce, i64TraceGap, i64TraceSendGap,
				i64TraceNext, (LONGLONG)State.i64NextTick - i64Now, i64Early, iTraceCredit, State.iCredit, "EARLY");
		}

		return 0;
	}

	if (i64Early > 0)
	{
		State.iCredit = State.iCredit - (int)i64Early;
	}
	else
	{
		LONGLONG i64Credit = (LONGLONG)State.iCredit - i64Early;
		State.iCredit = (LONGLONG)g_ConfigRead.antihack.SpeedHackDataBurstCredit < i64Credit ? g_ConfigRead.antihack.SpeedHackDataBurstCredit : (int)i64Credit;
	}

	if (bChain == true)
	{
		State.iChainIndex = iChainIndex + 1;
	}
	else if (lpInfo->btKeepChain == 0)
	{
		State.iChainIndex = 0;
		State.i64NextTick = (ULONGLONG)(i64Start + iTime * iTolerance / 100);
		State.i64ChainStartTick = bPending == true ? (ULONGLONG)i64Start : 0;
		State.iChainSkill = State.iCacheBaseSkill;
		State.iChainAction = State.iCacheAction;
		State.bChainActionRange = (unsigned int)(State.iCacheAction - 204) <= 8;
	}

	if (lpInfo->btGlobalDelay == 1)
	{
		State.i64GlobalDelayTick = (ULONGLONG)i64Now;
	}

	State.i64LastTick = (ULONGLONG)i64Now;

	if (bTrace == true)
	{
		g_Log.Add("[AttackSpeedTrace][%d][%s][%s] Tick[%I64u] Skill[%d/%d] Speed[%d/%d] Action[%d] ActionTime[%d] Cast[%d] Hit[%d/%d%s] Announce[%I64d] Gap[%I64d] SendGap[%I64d] Next[%I64d>%I64d] Early[%I64d] Credit[%d>%d] Result[%s]",
			aIndex, lpObj->AccountID, lpObj->Name, i64Now, iRecvSkill, State.iCacheBaseSkill, iAttackSpeed, iMagicSpeed, State.iCacheAction, iTime,
			iTraceCast, iChainIndex, (int)lpInfo->vtHitTime.size(), bChain == true ? " next" : "", i64TraceAnnounce, i64TraceGap, i64TraceSendGap,
			i64TraceNext, (LONGLONG)State.i64NextTick - i64Now, i64Early, iTraceCredit, State.iCredit, "OK");
	}

	return 1;
}

bool CAttackSpeedData::Check(int aIndex, int iSkill, bool bMagic)
{
	if (g_ConfigRead.antihack.EnableSpeedHackTable == false)
	{
		return true;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iMode = this->m_bLoaded == true ? g_ConfigRead.antihack.SpeedHackTableMode : 0;

	if (iMode != 0)
	{
		int iResult = this->CheckModel(aIndex, iSkill, bMagic);

		if (iMode == 2 && iResult != -1)
		{
			return iResult == 1;
		}
	}

	if (g_ConfigRead.antihack.DisableTableonHighAttackSpeed == true &&
		min(g_ConfigRead.calc.MaxAttackSpeed[lpObj->Class], lpObj->m_AttackSpeed) > ATTACK_SPEED_TABLE_HIGH_SPEED)
	{
		return true;
	}

	return this->CheckTable(aIndex, iSkill, iMode);
}

bool CAttackSpeedData::CheckAttack(int aIndex, int iSkill, bool bMagic)
{
	ATTACK_SPEED_STATE & State = gObj[aIndex].m_PlayerData->m_AttackSpeedState;
	bool bResult = this->Check(aIndex, iSkill, bMagic);

	if (bResult == true && State.iPendingSkill != -1)
	{
		if (bMagic == false || GetTickCount64() > State.i64PendingEndTick + ATTACK_SPEED_PENDING_TIME || --State.iPendingCount <= 0)
		{
			State.iPendingSkill = -1;
		}
	}

	return bResult;
}

int CAttackSpeedData::GetPendingSkill(int aIndex)
{
	ATTACK_SPEED_STATE & State = gObj[aIndex].m_PlayerData->m_AttackSpeedState;

	if (State.iPendingSkill == -1 || GetTickCount64() > State.i64PendingEndTick)
	{
		return -1;
	}

	return State.iPendingSkill;
}

void CAttackSpeedData::StartSkillChain(int aIndex, int iSkill)
{
	if (this->m_bLoaded == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	ATTACK_SPEED_STATE & State = lpObj->m_PlayerData->m_AttackSpeedState;
	ATTACK_SPEED_SKILL_INFO * lpInfo = this->GetSkill(this->GetBaseSkill(aIndex, iSkill));

	if (lpInfo == NULL || lpInfo->vtHitTime.empty() == true)
	{
		return;
	}

	int iAttackSpeed = 0;
	int iMagicSpeed = 0;
	int iAction = 0;
	this->GetCheckSpeed(aIndex, iSkill, iAttackSpeed, iMagicSpeed);

	int iTime = this->GetSkillTime(lpInfo, lpObj->Class, -1, iAttackSpeed, iMagicSpeed, lpObj->m_AttackSpeed, &iAction);

	if (iTime == -1)
	{
		return;
	}

	State.iPendingSkill = iSkill;
	State.iPendingCount = lpInfo->vtHitTime.size();
	State.i64PendingStartTick = GetTickCount64();
	State.iChainSkill = -1;
	State.i64PendingEndTick = State.i64PendingStartTick + iTime;

	if (this->IsTraceUser(lpObj) == true)	// dump 1402ACDE0
	{
		g_Log.Add("[AttackSpeedTrace][%d][%s][%s] Tick[%I64u] Announce[%d] ActionTime[%d]", aIndex, lpObj->AccountID, lpObj->Name,
			State.i64PendingStartTick, iSkill, iTime);
	}
}

void CAttackSpeedData::SetAttackSpeed(int aIndex, int iAttackSpeed)
{
	ATTACK_SPEED_STATE & State = gObj[aIndex].m_PlayerData->m_AttackSpeedState;

	State.iTableSpeedIndex = this->GetTableSpeedIndex(iAttackSpeed, State.iTableSpeedIndex);
}
