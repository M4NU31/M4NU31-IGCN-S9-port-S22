//////////////////////////////////////////////////////////////////////
// ExDBSubsystems.h
// S22: ExDataServer modules that are new in S22 (Labyrinth, PlayerTop100, MonsterSoul, MuHelperPlus,
// PersonalStore, RealmItemDrop, CharacterItemDrop, EventMapPointIntegration, ItemBank, Ranking).
// In the dump their packets are handled by CExDBProtocol (ProtocolCore 14002F950); here they are reached
// from CExDBProtocol::ProtocolCore through ExDBSubsystemsProtocolCore.
// Heads: 4D 4E 77 7C BD BF FB FC FD.
#ifndef EXDBSUBSYSTEMS_H
#define EXDBSUBSYSTEMS_H

#pragma once

void ExDBSubsystemsInit();	// database connections / data of the modules (called by CExDBProtocol::Init 14002F700)
bool ExDBSubsystemsProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);	// false: head not handled here

// ---- Called by other ExDataServer code (ExDB-1) ----
// CExDBProtocol head 00 (login of a GameServer, 140030980): g_MuHelperPlusDS.AddChannelInfo(
// login +0x38 ServerCode, BYTE login +0x46, WORD login +0x3A) (140058560)
void ExDBSubsystemsServerLogin(WORD wServerCode, BYTE btServerParam46, WORD wServerParam3A);

// Castle siege guild list check (dump: CQuery + CRITICAL_SECTION at m_EXDSProtocol+0x1D228, connected by
// CExDBProtocol::Init with 1400091A0, used by the guild handlers 31 / E5 / E6 / EB:01 of ExDB-1).
BOOL ExDBCastleSiegeDBConnect();						// 1400091A0
int ExDBCheckSiegeGuildList(char * szGuildName);		// 140009240: 1 = guild registered for the siege

// ---- Needed from ExDB-1 (CFriendClass user list) ----
// 140044810 + movsx WORD [node+6]: ExDataServer server index of the GameServer of the connected user
// szName, -1 if the user is not connected (used by the Labyrinth league prize, head 77:04).
int ExDBGetUserServerIndex(char * szName);

// ---- Helpers of the module (ExDataServer clients of the dump: m_Index != -1, m_Type 3, m_State 3) ----
bool ExDBIsLoggedGameServer(int aIndex);
void ExDBSendToAllGameServers(LPBYTE lpMsg, int iSize);	// every logged GameServer

#endif
