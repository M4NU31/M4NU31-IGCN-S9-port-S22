// Util.cpp: small helpers of the IGC.DiscordBot project.
#include "Util.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <ctime>

std::string ExeFolder()
{
	char szExe[MAX_PATH] = {};
	GetModuleFileNameA(NULL, szExe, MAX_PATH);
	std::string strFolder(szExe);
	size_t iSlash = strFolder.find_last_of("\\/");
	return iSlash == std::string::npos ? std::string() : strFolder.substr(0, iSlash + 1);
}

std::string ResolvePath(const std::string& strPath)
{
	if (strPath.empty())
	{
		return strPath;
	}

	bool bAbsolute = (strPath.size() > 1 && strPath[1] == ':') || strPath[0] == '\\' || strPath[0] == '/';

	if (bAbsolute)
	{
		return strPath;
	}

	std::string strFull = ExeFolder() + strPath;
	char szFull[MAX_PATH] = {};

	if (GetFullPathNameA(strFull.c_str(), MAX_PATH, szFull, NULL) > 0)
	{
		return szFull;
	}

	return strFull;
}

bool FileExists(const std::string& strPath)
{
	DWORD dwAttr = GetFileAttributesA(strPath.c_str());
	return dwAttr != INVALID_FILE_ATTRIBUTES && (dwAttr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool ReadWholeFile(const std::string& strPath, std::string& out)
{
	out.clear();
	HANDLE hFile = CreateFileA(strPath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	char buffer[65536];
	DWORD dwRead = 0;

	while (ReadFile(hFile, buffer, sizeof(buffer), &dwRead, NULL) && dwRead > 0)
	{
		out.append(buffer, dwRead);

		if (out.size() > 64 * 1024 * 1024)
		{
			break;
		}
	}

	CloseHandle(hFile);
	return true;
}

bool WriteWholeFile(const std::string& strPath, const std::string& strData)
{
	HANDLE hFile = CreateFileA(strPath.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	DWORD dwWritten = 0;
	BOOL bOk = WriteFile(hFile, strData.data(), (DWORD)strData.size(), &dwWritten, NULL);
	CloseHandle(hFile);
	return bOk && dwWritten == strData.size();
}

bool AppendToFile(const std::string& strPath, const std::string& strData)
{
	HANDLE hFile = CreateFileA(strPath.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	DWORD dwWritten = 0;
	BOOL bOk = WriteFile(hFile, strData.data(), (DWORD)strData.size(), &dwWritten, NULL);
	CloseHandle(hFile);
	return bOk != FALSE;
}

std::string ToUtf8(const std::string& strBytes)
{
	if (strBytes.size() >= 3 && (unsigned char)strBytes[0] == 0xEF && (unsigned char)strBytes[1] == 0xBB && (unsigned char)strBytes[2] == 0xBF)
	{
		return strBytes.substr(3);
	}

	if (strBytes.empty() || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, strBytes.data(), (int)strBytes.size(), NULL, 0) > 0)
	{
		return strBytes;
	}

	int iWide = MultiByteToWideChar(CP_ACP, 0, strBytes.data(), (int)strBytes.size(), NULL, 0);
	std::wstring wide(iWide, L'\0');
	MultiByteToWideChar(CP_ACP, 0, strBytes.data(), (int)strBytes.size(), &wide[0], iWide);

	int iUtf8 = WideCharToMultiByte(CP_UTF8, 0, wide.data(), iWide, NULL, 0, NULL, NULL);
	std::string utf8(iUtf8, '\0');
	WideCharToMultiByte(CP_UTF8, 0, wide.data(), iWide, &utf8[0], iUtf8, NULL, NULL);
	return utf8;
}

std::string Utf8ToAnsi(const std::string& strUtf8)
{
	if (strUtf8.empty())
	{
		return strUtf8;
	}

	int iWide = MultiByteToWideChar(CP_UTF8, 0, strUtf8.data(), (int)strUtf8.size(), NULL, 0);

	if (iWide <= 0)
	{
		return strUtf8;
	}

	std::wstring wide(iWide, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, strUtf8.data(), (int)strUtf8.size(), &wide[0], iWide);

	int iAnsi = WideCharToMultiByte(CP_ACP, 0, wide.data(), iWide, NULL, 0, "?", NULL);
	std::string ansi(iAnsi, '\0');
	WideCharToMultiByte(CP_ACP, 0, wide.data(), iWide, &ansi[0], iAnsi, "?", NULL);
	return ansi;
}

std::string Trim(const std::string& strText)
{
	size_t iBegin = 0;
	size_t iEnd = strText.size();

	while (iBegin < iEnd && (strText[iBegin] == ' ' || strText[iBegin] == '\t' || strText[iBegin] == '\r' || strText[iBegin] == '\n'))
	{
		iBegin++;
	}

	while (iEnd > iBegin && (strText[iEnd - 1] == ' ' || strText[iEnd - 1] == '\t' || strText[iEnd - 1] == '\r' || strText[iEnd - 1] == '\n'))
	{
		iEnd--;
	}

	return strText.substr(iBegin, iEnd - iBegin);
}

std::string ToLower(const std::string& strText)
{
	std::string out = strText;

	for (size_t i = 0; i < out.size(); i++)
	{
		if (out[i] >= 'A' && out[i] <= 'Z')
		{
			out[i] = (char)(out[i] - 'A' + 'a');
		}
	}

	return out;
}

std::vector<std::string> Split(const std::string& strText, char cSeparator)
{
	std::vector<std::string> out;
	size_t iStart = 0;

	for (;;)
	{
		size_t iPos = strText.find(cSeparator, iStart);

		if (iPos == std::string::npos)
		{
			out.push_back(strText.substr(iStart));
			break;
		}

		out.push_back(strText.substr(iStart, iPos - iStart));
		iStart = iPos + 1;
	}

	return out;
}

std::string ReplaceAll(std::string strText, const std::string& strFrom, const std::string& strTo)
{
	if (strFrom.empty())
	{
		return strText;
	}

	size_t iPos = 0;

	while ((iPos = strText.find(strFrom, iPos)) != std::string::npos)
	{
		strText.replace(iPos, strFrom.size(), strTo);
		iPos += strTo.size();
	}

	return strText;
}

std::string Format1(const std::string& strTemplate, const char* szKey, const std::string& strValue)
{
	return ReplaceAll(strTemplate, std::string("{") + szKey + "}", strValue);
}

std::string Fmt(const char* szFormat, ...)
{
	char szText[4096];
	va_list args;
	va_start(args, szFormat);
	_vsnprintf_s(szText, sizeof(szText), _TRUNCATE, szFormat, args);
	va_end(args);
	return szText;
}

long long UnixNow()
{
	return (long long)time(NULL);
}

std::string LocalTimeText()
{
	SYSTEMTIME st;
	GetLocalTime(&st);
	return Fmt("%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
}

std::string DurationText(long long iSeconds)
{
	if (iSeconds < 0)
	{
		iSeconds = 0;
	}

	long long d = iSeconds / 86400;
	long long h = (iSeconds % 86400) / 3600;
	long long m = (iSeconds % 3600) / 60;
	long long s = iSeconds % 60;

	if (d > 0)
	{
		return Fmt("%lldd %02lld:%02lld:%02lld", d, h, m, s);
	}

	return Fmt("%02lld:%02lld:%02lld", h, m, s);
}

bool IsSnowflake(const std::string& strText)
{
	if (strText.empty() || strText.size() > 20)
	{
		return false;
	}

	for (size_t i = 0; i < strText.size(); i++)
	{
		if (strText[i] < '0' || strText[i] > '9')
		{
			return false;
		}
	}

	return strText != "0";
}

std::string EscapeMarkdown(const std::string& strText)
{
	std::string out;

	for (size_t i = 0; i < strText.size(); i++)
	{
		char c = strText[i];

		if (c == '\\' || c == '*' || c == '_' || c == '~' || c == '`' || c == '|' || c == '>')
		{
			out += '\\';
		}

		out += c;
	}

	return out;
}

std::string Utf8Limit(const std::string& strText, size_t iMaxChars)
{
	size_t iChars = 0;

	for (size_t i = 0; i < strText.size(); i++)
	{
		if (((unsigned char)strText[i] & 0xC0) != 0x80)
		{
			if (iChars == iMaxChars)
			{
				return strText.substr(0, i);
			}

			iChars++;
		}
	}

	return strText;
}
