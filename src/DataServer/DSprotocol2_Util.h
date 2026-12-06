//////////////////////////////////////////////////////////////////////
// DSprotocol2_Util.h
// Local helpers of the DS-A2 files (DSprotocol2.cpp, DSprotocol2_C3.cpp).
#ifndef DSPROTOCOL2_UTIL_H
#define DSPROTOCOL2_UTIL_H

#pragma once

void DS2CopyName(char * szDest, const char * szSrc);
bool DS2CheckNameLength(const char * szName);
void DS2SendToMapSvrGroup(int aIndex, LPBYTE lpMsg, int iSize, WORD wGroup);
void DS2SendToSameGroup(int aIndex, LPBYTE lpMsg, int iSize, bool bSkipSender);

#endif
