// LinkQueue.cpp: file queue between the DiscordBot and the GameServer for the account linking.
#include "LinkQueue.h"
#include "Config.h"
#include "Util.h"

#include <windows.h>
#include <bcrypt.h>

#pragma comment(lib, "bcrypt.lib")

LinkQueue g_LinkQueue;

static void EnsureDir(const std::string& strPath)
{
	CreateDirectoryA(strPath.c_str(), NULL);
}

bool LinkQueue::EnsureFolders()
{
	const std::string& q = g_Config.QueuePath;
	EnsureDir(q);
	EnsureDir(q + "\\redeem");
	EnsureDir(q + "\\result");
	DWORD dwAttr = GetFileAttributesA((q + "\\redeem").c_str());
	return dwAttr != INVALID_FILE_ATTRIBUTES && (dwAttr & FILE_ATTRIBUTE_DIRECTORY);
}

static std::string ReadIniValue(const std::string& strFile, const char* szKey)
{
	char szValue[128] = {};
	GetPrivateProfileStringA("Redeem", szKey, "", szValue, sizeof(szValue), strFile.c_str());
	return Trim(szValue);
}

void LinkQueue::ReadRequests(std::vector<RedeemRequest>& out)
{
	out.clear();
	std::string strFolder = g_Config.QueuePath + "\\redeem";
	WIN32_FIND_DATAA fd;
	HANDLE hFind = FindFirstFileA((strFolder + "\\*.txt").c_str(), &fd);

	if (hFind == INVALID_HANDLE_VALUE)
	{
		return;
	}

	do
	{
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			continue;
		}

		// skip files written less than 300 ms ago (the GameServer may still be writing)
		FILETIME ftNow;
		GetSystemTimeAsFileTime(&ftNow);
		ULARGE_INTEGER a, b;
		a.LowPart = fd.ftLastWriteTime.dwLowDateTime; a.HighPart = fd.ftLastWriteTime.dwHighDateTime;
		b.LowPart = ftNow.dwLowDateTime; b.HighPart = ftNow.dwHighDateTime;
		if (b.QuadPart > a.QuadPart && (b.QuadPart - a.QuadPart) < 3000000ULL)
		{
			continue;
		}

		RedeemRequest r;
		r.File = strFolder + "\\" + fd.cFileName;
		r.Code = NormalizeCode(ReadIniValue(r.File, "Code"));
		r.Account = ReadIniValue(r.File, "Account");
		r.Character = ReadIniValue(r.File, "Character");
		out.push_back(r);
	}
	while (FindNextFileA(hFind, &fd) && out.size() < 100);

	FindClose(hFind);
}

void LinkQueue::WriteResult(const std::string& strCode, const char* szResult)
{
	std::string strFile = g_Config.QueuePath + "\\result\\" + NormalizeCode(strCode) + ".txt";
	WriteWholeFile(strFile, std::string("[Result]\r\nResult=") + szResult + "\r\nTime=" + LocalTimeText() + "\r\n");
}

void LinkQueue::DeleteRequest(const RedeemRequest& req)
{
	DeleteFileA(req.File.c_str());
}

static void CleanFolder(const std::string& strFolder, ULONGLONG ullMaxAgeSeconds)
{
	WIN32_FIND_DATAA fd;
	HANDLE hFind = FindFirstFileA((strFolder + "\\*.txt").c_str(), &fd);

	if (hFind == INVALID_HANDLE_VALUE)
	{
		return;
	}

	FILETIME ftNow;
	GetSystemTimeAsFileTime(&ftNow);
	ULARGE_INTEGER now;
	now.LowPart = ftNow.dwLowDateTime; now.HighPart = ftNow.dwHighDateTime;

	do
	{
		ULARGE_INTEGER t;
		t.LowPart = fd.ftLastWriteTime.dwLowDateTime; t.HighPart = fd.ftLastWriteTime.dwHighDateTime;

		if (now.QuadPart > t.QuadPart && (now.QuadPart - t.QuadPart) / 10000000ULL > ullMaxAgeSeconds)
		{
			DeleteFileA((strFolder + "\\" + fd.cFileName).c_str());
		}
	}
	while (FindNextFileA(hFind, &fd));

	FindClose(hFind);
}

void LinkQueue::CleanResults()
{
	CleanFolder(g_Config.QueuePath + "\\result", 600);
	CleanFolder(g_Config.QueuePath + "\\redeem", 3600);	// requests nobody processed (bot stopped)
}

std::string GenerateCode(int iLength)
{
	static const char* ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
	unsigned char bytes[16] = {};
	BCryptGenRandom(NULL, bytes, (ULONG)iLength, BCRYPT_USE_SYSTEM_PREFERRED_RNG);

	std::string out;
	for (int i = 0; i < iLength; i++)
	{
		out += ALPHABET[bytes[i] % 32];
	}

	return out;
}

std::string NormalizeCode(const std::string& strCode)
{
	std::string out;

	for (size_t i = 0; i < strCode.size() && out.size() < 16; i++)
	{
		char c = strCode[i];
		if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
		if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) out += c;
	}

	return out;
}
