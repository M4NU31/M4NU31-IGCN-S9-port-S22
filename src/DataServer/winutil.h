// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
//------------------------------------------
// WinUtil.h	: Status Exactly as GameServer
//------------------------------------------
#ifndef __WINUTIL_H
#define __WINUTIL_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

//------------------------------------------
// WinUtil.cpp Functions
//------------------------------------------

// S22: helpers of the dump at 1400718A0..140071D90 (StrHangulCheck, FileSaveString, IsFile, GetTodayString,
// PHeadSetBE / PHeadSubSetBE, ParseHardwareID, CalcFileSize, char_ID and the SYSTEMTIME operators of 9.5 are not in the dump)
void BuxConvert(char* buf, int size);					// 1400718A0
BOOL QuoteSpaceSyntexCheck(char* string);				// 1400718F0
BOOL QuoteSyntexCheck(char* string);					// 140071920: no quote
BOOL SQLSyntexCheck(char* SQLString);					// 1400719C0: no quote and no space
BOOL SQLSyntexCheckConvert(char* SQLString);			// 140071A00
BOOL SpaceSyntexCheck(char* string);					// 140071B50
BOOL PercentSyntaxCheck(char* string);					// 140071940: no '.', ';', '~', '%' or quote
void PHeadSetB(LPBYTE lpBuf, BYTE head, int size);		// 140071BD0
void PHeadSubSetB(LPBYTE lpBuf, BYTE head, BYTE sub, int size);	// 140071BE0
void PHeadSetW( LPBYTE lpBuf, BYTE head, int size) ;	// 140071BF0
void PHeadSubSetW(LPBYTE lpBuf, BYTE head, BYTE sub, int size);	// 140071C10
char* ValidateAndResolveIP(char* input);				// 140071C30
const char * GetServerKindName(int iKind);				// 140071D90 (a std::string in the dump)

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

