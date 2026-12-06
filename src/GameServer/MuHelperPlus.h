//////////////////////////////////////////////////////////////////////
// MuHelperPlus.h
// MuHelper Plus hunting grounds (Data\MuHelper.xml <HelperPlus>, dump 140456CD0..140458B90, loader 140456380 virtualized).
// The party leader picks an area (BF:85), the server reserves a free hunting ground of that area / zone type / element
// and moves the party there (BF:81 -> HuntZoneGate), BF:88 starts the walk to the hunt start; after the configured
// number of deaths the player goes back to the SafeZoneGate. A player standing inside a free ground holds it too.
// BF:83 / BF:84 invite and recruit through the Party Matching of the ExDataServer; party summon (BF:54) and move to a
// member (BF:56) go to the gate nearest to the target (dump 1406A1630) and the client walks the rest.
// Grounds of the other channels: the occupation of each ground is sent to the ExDataServer (BF:00); without a free ground
// here BF:01 asks the ExDataServer for one of another channel, BF:81 then changes channel with the ground and the run
// starts there after the MuHelper data load (RunAfterChannelMove).
#ifndef MUHELPERPLUS_H
#define MUHELPERPLUS_H

#pragma once

#include <map>
#include <string>
#include "prodef.h"

enum MUHELPERPLUS_STATE
{
	MUHELPERPLUS_STATE_NONE = 0,
	MUHELPERPLUS_STATE_RECRUIT = 1,
	MUHELPERPLUS_STATE_RECRUITED = 2,
	MUHELPERPLUS_STATE_MOVEMAP = 3,	// ground reserved, waiting for BF:81
	MUHELPERPLUS_STATE_RUNNING = 4,
};

enum MUHELPERPLUS_RESULT	// BF:80 result
{
	MUHELPERPLUS_RESULT_OK = 0,
	MUHELPERPLUS_RESULT_NO_AREA = 1,
	MUHELPERPLUS_RESULT_DEATH_LIMIT = 4,
	MUHELPERPLUS_RESULT_DISABLED = 10,
	MUHELPERPLUS_RESULT_VIP = 100,
};

struct MUHELPERPLUS_AREA_INFO
{
	int iID;
	int iIndex;	// <HuntAreas> area
	WORD wMapNumber;
	BYTE btType;	// 0 main zone, 1 sub-zone
	BYTE btElement;
	BYTE btStartX;
	BYTE btStartY;
	BYTE btEndX;
	BYTE btEndY;
	BYTE btBuffX;
	BYTE btBuffY;
	BYTE btHuntEntranceX;
	BYTE btHuntEntranceY;
	BYTE btHuntStartX;
	BYTE btHuntStartY;
	BYTE btChannelChangeX;
	BYTE btChannelChangeY;
	WORD wHuntZoneGate;
	WORD wSafeZoneGate;
};

struct MUHELPERPLUS_GROUND	// occupation of one hunting ground (dump node +44 state, +48 user, +56 name)
{
	int iState;	// -1 free, 0 user standing there, 1 MuHelper Plus
	int iIndex;
	std::string szName;
};

struct OBJECTSTRUCT;

class CMuHelperPlus
{
public:
	CMuHelperPlus();
	virtual ~CMuHelperPlus();

	void Load(LPSTR szFile);
	void CGReqInviteMember(BYTE * aRecv, int aIndex);	// BF:83, dump 140456CD0
	void CGReqRecruitParty(BYTE * aRecv, int aIndex);	// BF:84, dump 140456F40
	void CGReqRun(BYTE * aRecv, int aIndex);	// BF:85, dump 1404571B0
	void CGReqMoveHuntingMap(BYTE * aRecv, int aIndex);	// BF:81, dump 1404575E0
	void CGReqMoveArea(int aIndex);	// BF:88, dump 1404578F0
	void RunAfterChannelMove(int aIndex, int iAreaID, BYTE btMaxDeaths);	// dump 1404586C0, after the MuHelper data load
	void DGAnsFindGround(LPBYTE aRecv);	// EDS BF:01, dump 140457EF0
	void UserPositionSet(int aIndex, int iMapNumber, int x, int y);	// walk / teleport, dump 140457B30
	bool UserRegen(OBJECTSTRUCT * lpObj);	// respawn after death, true when moved to the SafeZoneGate (dump gObjSetState)
	void Run();	// TimerProcQueue timer 1000 (1 s), dump 140458060: recruit done / party gathered
	void CheckGround();	// TimerProcQueue timer 1011 (10 s), dump 140458B90: frees the grounds whose user left
	bool CanPartyMove(OBJECTSTRUCT * lpObj);	// outlaw / self defense checks of the party moves
	void PartyMemberMove(int aIndex, char * szTargetName);	// BF:56 result, dump 1406A5660
	void PartySummonMove(int aIndex, char * szLeaderName, BYTE btX, BYTE btY);	// BF:54 result, dump 1406A5C00
	static int GetPartyMoveGate(int iMapNumber, int x, int y);	// gate nearest to a position, dump 1406A1630
	bool IsEnabled() const { return this->m_bEnable; }	// sent in the ExDataServer login (+0x46, dump 1403D5550)

private:
	bool IsAllowedMap(int iMapNumber, int x, int y);	// dump 1404585B0
	bool IsPartyLeader(OBJECTSTRUCT * lpObj);
	MUHELPERPLUS_AREA_INFO * GetAreaInfo(int iID);
	int FindFreeGround(int aIndex, int iArea, BYTE btType, BYTE btElement);	// dump 140458820
	bool SetGround(int iID, int aIndex, bool bHelper);	// dump 140458970
	void ClearGround(int iID, bool bHelper);	// dump 140458AE0
	void GDSetGroundState(int aIndex, int iID, bool bSet, bool bHelper);	// EDS BF:00, dump 140457D40
	void GDReqFindGround(int aIndex, int iArea, BYTE btType, BYTE btElement);	// EDS BF:01, dump 140457E20
	void Stop(int aIndex, int iResult);	// dump 140457C80
	void ResetUser(OBJECTSTRUCT * lpObj);
	void GCRunResult(int aIndex, int iResult, int iAreaID, BYTE btDeaths, int iServerCode);	// BF:80, dump 140457A50
	void GCMoveResult(int aIndex, BYTE btResult);	// BF:81
	void GCStartHunt(int aIndex, BYTE btWaitParty, int iAreaID);	// BF:82, dump 140457AC0
	void GCResult(int aIndex, BYTE btSubCode, BYTE btResult);	// BF:83 / BF:84
	void RecruitParty(OBJECTSTRUCT * lpObj);	// party matching registration with the saved settings, dump 140458390
	bool MoveToGate(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTarget, int iGate, BYTE btFail, BYTE btNoZen, int iNoZenText, BYTE & btResult, int & iText);
	void SendMoveText(int aIndex, int iText, int iMapNumber);
	void ClearChannelMove(OBJECTSTRUCT * lpObj);

	bool m_bEnable;
	int m_iReqMoney;
	int m_iMinVipLevel;
	bool m_bUseSafeZoneGate;
	std::map<int, MUHELPERPLUS_AREA_INFO> m_mapAreaInfo;	// by ID
	std::map<int, MUHELPERPLUS_GROUND> m_mapGround;	// by ID
};

extern CMuHelperPlus g_MuHelperPlus;

#endif
