// Util.h: small helpers of the IGC.DiscordBot project (paths, text encoding, files, formatting).
#pragma once

#include <string>
#include <vector>

// Folder of the exe, with trailing backslash.
std::string ExeFolder();
// Relative paths are resolved against the exe folder.
std::string ResolvePath(const std::string& strPath);
bool FileExists(const std::string& strPath);
bool ReadWholeFile(const std::string& strPath, std::string& out);
bool WriteWholeFile(const std::string& strPath, const std::string& strData);
bool AppendToFile(const std::string& strPath, const std::string& strData);

// Text files: UTF-8 (with or without BOM) is kept, anything else is read as ANSI and converted to UTF-8.
std::string ToUtf8(const std::string& strBytes);
// UTF-8 -> ANSI code page, for the window (TextOutA).
std::string Utf8ToAnsi(const std::string& strUtf8);

std::string Trim(const std::string& strText);
std::string ToLower(const std::string& strText);
std::vector<std::string> Split(const std::string& strText, char cSeparator);
std::string ReplaceAll(std::string strText, const std::string& strFrom, const std::string& strTo);
// Replaces {key} in a template.
std::string Format1(const std::string& strTemplate, const char* szKey, const std::string& strValue);

std::string Fmt(const char* szFormat, ...);
long long UnixNow();
// Local time as "YYYY-MM-DD HH:MM:SS".
std::string LocalTimeText();
// Seconds -> "1d 02:03:04".
std::string DurationText(long long iSeconds);
// Discord snowflake check: digits only, 1..20 chars.
bool IsSnowflake(const std::string& strText);
// Escapes characters that Discord renders as markdown.
std::string EscapeMarkdown(const std::string& strText);
// Cuts a UTF-8 string to at most iMaxChars characters (not bytes).
std::string Utf8Limit(const std::string& strText, size_t iMaxChars);
