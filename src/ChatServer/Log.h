// Log view of the window and daily log file (LOG\ChatServer_YYYY-MM-DD.log next to the exe).
#pragma once

#include <windows.h>

void LogInit(bool bToFile);
void Log(const char* szFormat, ...);
void LogC(COLORREF Color, const char* szFormat, ...);
void LogHex(const char* szLabel, const unsigned char* lpData, int iSize);
