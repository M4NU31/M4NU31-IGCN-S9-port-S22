//////////////////////////////////////////////////////////////////////
// DSprotocolExt.h
// S22: heads of the DataServer protocol that are new in S22 (no 9.5 implementation):
// 13 14 16 3E 4D 6D 6E 78 79 7A 7B 7D 7F BC C0 C1 C4 C5 C6 C7 C8 DD EE F0 FF (all subheads).
// In the dump they are handlers of CDataServerProtocol; here they live in their own module
// (DSprotocolExt*.cpp, helper object without virtual functions) and are reached from
// CDataServerProtocol::ProtocolCore through DSProtocolCoreExt.
#ifndef DSPROTOCOLEXT_H
#define DSPROTOCOLEXT_H

#pragma once

void DSProtocolExtInit();	// database connections of the module (called by CDataServerProtocol::Init)
bool DSProtocolCoreExt(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);	// false: head not handled here
int DSProtocolExtGetConnectionCount();	// CQuery objects of the module connected by DSProtocolExtInit (for the
										// "[SUCCESS] - DATA SERVER CONNECT MSSQL SUCCESS (COUNT: %d)" of Init)

// 140027950: EG quest system load (answer C1:FF:00). In the dump it is called by the character info
// load (head 06, 140016030 -> 140016E8C) with the user index of the request (short at +0x1A) and the
// character id; it does nothing when g_Config.IsEGQuestSystem is false.
void EGQuestSystemLoad(int aIndex, int iUserIndex, int iCharacterID);

#endif
