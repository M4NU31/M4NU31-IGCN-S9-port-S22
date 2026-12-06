//////////////////////////////////////////////////////////////////////
// gObjMonster.h
#ifndef GOBJMONSTER_H
#define GOBJMONSTER_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "TLog.h"
#include "user.h"

#define MAX_QUEST_TELEPORT 4
#define RING_OF_TRANSFORM_BASE_RATE 10000
#define FIRE_CRACKER_BASE_RATE 10000

// S22 monster class IDs used by AI/action and state-message processing.
// Includes the transient AI exclusions (1404292C0) and Kundun death exceptions (140428170).
// Names follow existing owners/producers and MonsterList; direct IDs are verified in T4. No native enum identity was recovered.
enum MONSTER_ACTION_CLASS
{
	MONSTER_BOSS_KUNDUN = 275,	// Slint owner name; T4 1404281AF and MonsterList class275.
	MONSTER_ILLUSION_OF_GOLDEN_KUNDUN = 657,	// T4 1404281A5 and MonsterList class657.
	MONSTER_ILLUSION_OF_DARK_WIZARD = 707,
	MONSTER_PARALYZE_BARRIER = 708,
	MONSTER_FEREA_CRYSTAL_ORB = 735,
	MONSTER_WEAKNESS_FIELD = 821,
	MONSTER_INNOVATION_FIELD = 822,
	MONSTER_ELITE_ZONE_FLAG = 838,
	MONSTER_POISON_MAGIC_CIRCLE = 851,
	MONSTER_BLEEDING_MAGIC_CIRCLE = 852,
	MONSTER_CHILLING_MAGIC_CIRCLE = 853,
	MONSTER_ANGEL_HOMUNCULUS = 890,
	MONSTER_ILLUSION_AVATAR = 918, // Native creator14048F7D4; terminal recall cleanup14068479A and MonsterList class918.
	MONSTER_LUGARD_PROTECTION_FIELD = 982,
};

struct QuestNPCTeleportPos 
{
	int mapnum;	// 0
	int x;	// 4
	int y;	// 8
	int dir;	// C
};


class CQeustNpcTeleport	// size == 0x68
{

public:

	CQeustNpcTeleport(std::string strNPCName)	// line : 97
	{
		this->LastMapNumber = -1;
		this->RefCount = 0;
		InitializeCriticalSection(&this->CsRef);
		this->TimeCount = 0;
		this->m_iTeleportTime = 900;
		// S22: the positions come from Data\Quests\QuestNPCTeleport.xml (Load, dump 14046FA10); none until loaded
		this->m_strNPCName = strNPCName;
	};	// line : 114

	~CQeustNpcTeleport()	// line : 115
	{
		DeleteCriticalSection(&this->CsRef);
	};	// line : 115

	void TalkRefAdd()	// line : 118
	{
		EnterCriticalSection(&this->CsRef);
		this->RefCount++;
		g_Log.Add("%s RefCount Inc = %d", this->m_strNPCName.c_str(), this->RefCount);
		LeaveCriticalSection(&this->CsRef);
		
	};	// line : 123

	void TalkRefDel()	// line : 126
	{
		EnterCriticalSection(&this->CsRef);
		this->RefCount--;

		if ( this->RefCount < 0 )
		{
			this->RefCount = 0;
		}
		
		g_Log.Add("%s RefCount Dec= %d", this->m_strNPCName.c_str(), this->RefCount);
		LeaveCriticalSection(&this->CsRef);
	};	// line : 135

	//int __thiscall GetRefCount();

	void Run(int aIndex);	// dump 14046FD90
	void Load(const char * szNPCName, int iNPCType, LPSTR szFile);	// dump 14046FA10
	bool GetCurrentPos(QuestNPCTeleportPos & Pos);	// dump 14046FFC0: position of the map where the NPC is now

	int RefCount;	// 0 (dump +0x0C)
	CRITICAL_SECTION CsRef;	// 4
	int TimeCount; // 1C (dump +0x38)
	int LastMapNumber;	// 20 (dump +0x3C: map number of the last position, -1 = none)
	int m_iTeleportTime;	// dump +0x08, <QuestNPCTeleport TeleportTime> seconds (default 900)
	std::vector<QuestNPCTeleportPos> m_vtQuestNPCTeleportPos;	// dump +0x40, <NPC Type><Position MapNumber X Y Dir>
	std::string m_strNPCName;	// dump +0x60

};


extern CQeustNpcTeleport gQeustNpcTeleport;
extern CQeustNpcTeleport gQuestExpNpcTeleport;

int gObjMonsterSelectSkillForMedusa(LPOBJ lpObj);
BOOL gObjMonsterRegen(LPOBJ lpObj);
int  gObjMonsterViewportIsCharacter(LPOBJ lpObj);
void gObjMonsterHitDamageInit(LPOBJ lpObj);
int  gObjMonsterHitDamageUserDel(LPOBJ lpObj);
void gObjMonsterSetHitDamage(LPOBJ lpObj, int hit_player, INT64 hit_damage, INT64 & i64RecordedDamage);
int  gObjMonsterTopHitDamageUser(LPOBJ lpMonObj);
int  gObjMonsterLastHitDamageUser(LPOBJ lpMonObj, int & hitindex);
BOOL gObjMonsterMoveCheck(LPOBJ lpObj, int tx, int ty);
BOOL gObjMonsterGetTargetPos(LPOBJ lpObj);
// S22 sub_140427B60: walkable position around (sx,sy). TRUE forces one-tile distance; other values use attack range.
BOOL gObjGetTargetPos(LPOBJ lpObj, int sx, int sy, int & tx, int & ty, BOOL bNearTarget);
int  gObjCallMonsterSetEnemy(LPOBJ lpObj, int Target);
int  gObjMonsterSearchEnemy(LPOBJ lpObj, BYTE objtype);
int  gObjGuardSearchEnemy(LPOBJ lpObj);
void gObjMonsterStateProc(LPOBJ lpObj, int aMsgCode, int aIndex, int aMsgSubCode);
void gObjMonsterProcess(LPOBJ lpObj);
void gObjMonsterMagicAttack(LPOBJ lpObj, int iMonsterClass);
void gObjUseMonsterSpecialAbillity(LPOBJ lpMonsterObj);
void gObjMonsterBeattackRecv(BYTE * lpRecv, int aIndex);
void gObjMonsterAttack(LPOBJ lpObj, LPOBJ lpTargetObj);
BOOL PathFindMoveMsgSend(LPOBJ lpObj);
void gObjMonsterMoveAction(LPOBJ lpObj);
void gObjMonsterBaseAct(LPOBJ lpObj);
void gObjTrapAttackEnemySearchX(LPOBJ lpObj, int count);
void gObjTrapAttackEnemySearchY(LPOBJ lpObj, int count);
void gObjTrapAttackEnemySearch(LPOBJ lpObj);
void gObjTrapAttackEnemySearchRange(LPOBJ lpObj,int iRange);
void gObjMonsterTrapAct(LPOBJ lpObj);
BYTE NewOptionRand(int level);
void gObjRefillMonsterHP(LPOBJ lpMonsterObj, int iRefillHPSec);
bool gObjMonster_NoDropControl(LPOBJ lpObj, LPOBJ lpTargetObj);	// dump 14042FBE0, from ItemDropControl::MainItemDropControl
bool gObjMonster_EventItemBagDrop(LPOBJ lpObj, LPOBJ lpTargetObj);	// dump 1404301B0, from ItemDropControl::MainItemDropControl
void gObjMonsterSummonSkillForLordSilvester(OBJECTSTRUCT *lpObj);
void KillLordSilvesterRecallMon(int nLordSilvesterIndex, int nRecallMonIndex);
// S22 Lord Silvester boss room (dump 14042CC70..14042D590)
extern bool g_bUrukBossRoomBlocked;
void GCUrukBossRoomAttrSend(bool bBlocked);
void GCUrukBossRoomAttrSendUser(int aIndex);
int gObjUrukBossRoomGetRect(int x, int y);
void gObjUrukBossRoomPushOut();
void gObjUrukBossRoomBlock();
void gObjUrukBossRoomUnblock();

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

