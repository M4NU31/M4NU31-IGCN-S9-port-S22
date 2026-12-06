//////////////////////////////////////////////////////////////////////
// MapMoveNpc.h
// S22 Plugins\MapMoveNPC.xml (dump CMapMoveNpc 140351B70..140353150): NPCs that move the player through a gate; the first
// talk shows the requirements and the cost, a second talk inside DecisionTime pays (coin, items) and moves. The NPCs stay
// in place, have no target and shout their Text every 10 seconds.
#ifndef MAPMOVENPC_H
#define MAPMOVENPC_H

#pragma once

#define MAX_MAP_MOVE_NPC		300
#define MAP_MOVE_NPC_SHOUT_TIME	10000
#define NPC_MAP_MOVE			6	// OBJECTSTRUCT::m_btNpcType of these NPCs

enum MAP_MOVE_NPC_COIN
{
	MAP_MOVE_NPC_COIN_WCOIN = 0,
	MAP_MOVE_NPC_COIN_GOBLINPOINT = 1,
	MAP_MOVE_NPC_COIN_ZEN = 2,
	MAP_MOVE_NPC_COIN_RUUD = 3,
	MAP_MOVE_NPC_COIN_GENS = 4,
};

// SDK-internal configured NPC record, not a wire/native-layout structure. Class/map and BYTE X/Y
// identify the NPC at its current coordinates; shout tick uses GetTickCount64 milliseconds.
// iNpcIndex tracks the spawned object for SetNpc; it is not the lookup identity.
struct MAP_MOVE_NPC_INFO
{
	int iNumber;
	int iClass;
	int iMapNumber;
	BYTE btX;
	BYTE btY;
	BYTE btDir;	// 255 selects a random direction
	int iGate;
	int iMoveCost;
	int iCoinType;
	int iMinReset;
	int iMaxReset;
	int iMaxUsePKLevel;
	int iMinVipLevel;
	int iReqItem;
	int iReqItemLevel;	// -1 accepts any item level
	int iReqItemCount;
	std::string strText;
	ULONGLONG i64ShoutTick;
	int iBuffIndex;
	bool bEliteMark;
	int iNpcIndex;	// object of the spawned NPC
};

struct OBJECTSTRUCT;

class CMapMoveNpc
{
public:
	CMapMoveNpc();
	virtual ~CMapMoveNpc();

	void Load(LPSTR szFile);	// dump 140351CB0
	void SetNpc();	// spawns the NPCs of the file

	bool IsMapMoveNpc(OBJECTSTRUCT * lpNpc, bool bShout);	// dump 140352850
	int UseMoveNPC(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpNpc);	// dump 140352920, 0 not one, 1 handled, 2 refused

private:
	MAP_MOVE_NPC_INFO * GetNpc(OBJECTSTRUCT * lpNpc);	// dump 1403527E0
	bool CheckDecision(OBJECTSTRUCT * lpObj, MAP_MOVE_NPC_INFO * lpInfo);	// dump 140353000

	bool m_bEnable;
	int m_iDecisionTime;
	int m_iCount;
	MAP_MOVE_NPC_INFO m_Npc[MAX_MAP_MOVE_NPC];
};

extern CMapMoveNpc g_MapMoveNpc;

#endif
