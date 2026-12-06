// Console + daily log file (LOG\ChatServer_YYYY-MM-DD.log next to the exe).
#pragma once

void LogInit(bool bToFile);
void Log(const char* szFormat, ...);
void LogHex(const char* szLabel, const unsigned char* lpData, int iSize);
