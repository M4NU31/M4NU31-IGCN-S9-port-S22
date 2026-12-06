//////////////////////////////////////////////////////////////////////
// Hooks.h
// Entry points of the protocol modules used by the main window (DataServer.cpp), the configuration
// (Config.cpp) and the server manager (ServerEngine.cpp). Each one is implemented by the module that
// owns the code in the dump (address of the dump call site in the comment).
#ifndef HOOKS_H
#define HOOKS_H

#pragma once

// ---- JoinServer (Sprotocol.cpp) ----
void JSInit();								// connections and data of CLoginServerProtocol (14002E350 init)
void JSSecondProc();						// timer 0x3E8: m_JSProtocol 14006C520
void JSServerDown(WORD wServerCode);		// CServerMng::DelServer of a logged JoinServer client: 14006C490
int JSDisconnectAccount(char * szAccountID);	// dialog "JoinServer Disconnect": 14006C350, 1 = disconnected
int JSSendNoticeAll(char * szMessage);		// dialog "Send Message to All Servers": 14006C3C0, 1 = sent
int JSGetConnectedUserCount();				// status bar "Connected Users": CLoginUserData 14006CE40

// ---- DataServer (DSprotocol.cpp) ----
void DSInit();								// CDataServerProtocol::Init + ItemSerial (14002E350 init)
void DSSecondProc();						// timer 0x3E8: 140026DD0
void DSFixQuestMonsterKill();				// menu "Fix Quest Monster Kill": 140024940
void DSFixGiantQuest();						// menu "Fix Giant Quest": 140024E50

// ---- ExDataServer core (EDSprotocol.cpp) ----
void ExDBInit();							// CExDBProtocol::Init (14002E350 init)
void ExDBClose();							// eDataServerClose 14002E590: m_EXDSProtocol 14002F900
void ExDBGensLoadFile(const char * szFile);	// CConfig::ReadExternalFiles: 1400467E0
void ExDBGensRankingTimer();				// timer 0x3E8: 140046D00
void ExDBGensRefreshRankingManual();		// menu "Gens / Refresh Ranking": 140048A80
void ExDBPartyMatchingProc();				// timer 0x3E9 (5 min): CPartyMatching 140059BF0
void ExDBServerConnect(int aIndex);			// CServerMng::AddServer of an ExDataServer client: CGuildClass 14004B380
void ExDBServerDown(int aIndex);			// CServerMng::DelServer of an ExDataServer client: CFriendClass 140044870

// ---- ExDataServer modules new in S22 (ExDBSubsystems.cpp) ----
void ExDBSubsystemsLoadFiles();				// CConfig::ReadExternalFiles: MuHelperPlus 140057FF0, MonsterSoul 140056D00, RealmItemDrop 1400536B0
void ExDBSubsystemsSecondProc();			// timer 0x3E8: MonsterSoul 1400577F0, Gens 140046D00, RealmItemDrop 140053B70, MuHelperPlus 140059550, PlayerTop100 140052960
void ExDBSubsystemsDailyProc();				// timer 0x102 on date change: CharacterItemDrop 140009430
void ExDBSubsystemsServerDown(int aIndex, WORD wServerCode);	// CServerMng::DelServer: MuHelperPlus 140058920, PersonalStore 14005F010
void ExDBEventMapEnterLimitReset();			// menu "EventMapEnterLimit Reset": 1400098B0
void ExDBRealmItemDropReset();				// menu "ItemDrop_Realm Reset": 140053C80

#endif
