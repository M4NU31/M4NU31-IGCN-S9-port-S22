// LogWatcher.cpp: tails the GameServer log folders and reports lines that match the rules of DiscordBot_notifications.ini.
#include "LogWatcher.h"
#include "Config.h"
#include "Log.h"
#include "Util.h"

#include <windows.h>

LogWatcher g_LogWatcher;

// newest *.log in the folder
static bool NewestLog(const std::string& strFolder, std::string& strFile, unsigned long long& ullSize)
{
	WIN32_FIND_DATAA fd;
	HANDLE hFind = FindFirstFileA((strFolder + "\\*.log").c_str(), &fd);

	if (hFind == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	FILETIME ftBest = {};
	bool bFound = false;

	do
	{
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			continue;
		}

		if (!bFound || CompareFileTime(&fd.ftLastWriteTime, &ftBest) > 0)
		{
			bFound = true;
			ftBest = fd.ftLastWriteTime;
			strFile = strFolder + "\\" + fd.cFileName;
			ullSize = ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
		}
	}
	while (FindNextFileA(hFind, &fd));

	FindClose(hFind);
	return bFound;
}

static bool FileSize(const std::string& strFile, unsigned long long& ullSize)
{
	WIN32_FILE_ATTRIBUTE_DATA fad;

	if (!GetFileAttributesExA(strFile.c_str(), GetFileExInfoStandard, &fad))
	{
		return false;
	}

	ullSize = ((unsigned long long)fad.nFileSizeHigh << 32) | fad.nFileSizeLow;
	return true;
}

static bool ReadFrom(const std::string& strFile, unsigned long long ullOffset, std::string& out)
{
	out.clear();
	HANDLE hFile = CreateFileA(strFile.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	LARGE_INTEGER li;
	li.QuadPart = (LONGLONG)ullOffset;
	SetFilePointerEx(hFile, li, NULL, FILE_BEGIN);

	char buffer[65536];
	DWORD dwRead = 0;

	while (ReadFile(hFile, buffer, sizeof(buffer), &dwRead, NULL) && dwRead > 0)
	{
		out.append(buffer, dwRead);

		if (out.size() > 8 * 1024 * 1024)
		{
			break;
		}
	}

	CloseHandle(hFile);
	return true;
}

void LogWatcher::Start()
{
	m_Cursors.clear();

	for (size_t i = 0; i < g_Config.LogFolders.size(); i++)
	{
		const LogFolder& lf = g_Config.LogFolders[i];
		Cursor c;
		unsigned long long ullSize = 0;

		if (NewestLog(lf.Path, c.File, ullSize))
		{
			c.Offset = ullSize;
		}

		m_Cursors[lf.Label] = c;
	}

	m_bStarted = true;
}

static void MatchLine(const std::string& strLabel, std::string strLine, std::vector<LogMatch>& out)
{
	strLine = Trim(ToUtf8(strLine));

	if (strLine.empty())
	{
		return;
	}

	std::string strText = strLine;
	if (strText.size() > 10 && strText[0] == '[' && strText[3] == ':' && strText[6] == ':' && strText[9] == ']')
	{
		strText = Trim(strText.substr(10));
	}

	for (size_t i = 0; i < g_Config.LogRules.size(); i++)
	{
		LogRule& r = g_Config.LogRules[i];

		if (!r.Server.empty() && r.Server != strLabel)
		{
			continue;
		}

		if (strLine.find(r.Pattern) == std::string::npos)
		{
			continue;
		}

		long long tNow = UnixNow();
		if (r.CooldownSeconds > 0 && r.LastSent != 0 && tNow - r.LastSent < r.CooldownSeconds)
		{
			continue;
		}
		r.LastSent = tNow;

		LogMatch m;
		m.Type = r.Type;
		m.Server = strLabel;
		m.Text = strText;
		std::string strMsg = r.Message.empty() ? T("notify_log") : r.Message;
		strMsg = Format1(strMsg, "server", strLabel);
		strMsg = Format1(strMsg, "text", strText);
		m.Message = strMsg;
		out.push_back(m);
	}
}

void LogWatcher::Poll(std::vector<LogMatch>& out)
{
	out.clear();

	if (!m_bStarted)
	{
		Start();
		return;
	}

	for (size_t i = 0; i < g_Config.LogFolders.size(); i++)
	{
		const LogFolder& lf = g_Config.LogFolders[i];
		Cursor& c = m_Cursors[lf.Label];

		std::string strNewest;
		unsigned long long ullNewestSize = 0;
		bool bHasNewest = NewestLog(lf.Path, strNewest, ullNewestSize);

		// read the rest of the current file first (it may have been rotated)
		if (!c.File.empty())
		{
			unsigned long long ullSize = 0;

			if (FileSize(c.File, ullSize))
			{
				if (ullSize < c.Offset)
				{
					c.Offset = 0;	// truncated
				}

				if (ullSize > c.Offset)
				{
					std::string strData;
					if (ReadFrom(c.File, c.Offset, strData))
					{
						c.Offset += strData.size();
						std::string strAll = c.Partial + strData;
						size_t iStart = 0;

						for (;;)
						{
							size_t iNl = strAll.find('\n', iStart);
							if (iNl == std::string::npos) break;
							MatchLine(lf.Label, strAll.substr(iStart, iNl - iStart), out);
							iStart = iNl + 1;
						}

						c.Partial = strAll.substr(iStart);
					}
				}
			}
		}

		if (bHasNewest && strNewest != c.File)
		{
			// new log file (restart or new day): read it from the beginning
			c.File = strNewest;
			c.Offset = 0;
			c.Partial.clear();

			std::string strData;
			if (ReadFrom(c.File, 0, strData))
			{
				c.Offset = strData.size();
				size_t iStart = 0;

				for (;;)
				{
					size_t iNl = strData.find('\n', iStart);
					if (iNl == std::string::npos) break;
					MatchLine(lf.Label, strData.substr(iStart, iNl - iStart), out);
					iStart = iNl + 1;
				}

				c.Partial = strData.substr(iStart);
			}
		}
	}
}
