// Json.cpp: small JSON reader/writer for the Discord API (UTF-8). Part of the IGC.DiscordBot project.
#include "Json.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static const Json g_NullJson;

long long Json::AsInt64(long long iDefault) const
{
	if (m_Type == Number)
	{
		return (long long)m_Number;
	}

	if (m_Type == String)
	{
		return _strtoi64(m_String.c_str(), NULL, 10);
	}

	return iDefault;
}

std::string Json::AsString(const std::string& strDefault) const
{
	if (m_Type == String)
	{
		return m_String;
	}

	if (m_Type == Number)
	{
		char szText[40];

		if (m_Number == (double)(long long)m_Number)
		{
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "%lld", (long long)m_Number);
		}
		else
		{
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "%g", m_Number);
		}

		return szText;
	}

	if (m_Type == Bool)
	{
		return m_Bool ? "true" : "false";
	}

	return strDefault;
}

const Json& Json::operator[](const char* szKey) const
{
	if (m_Type == Object)
	{
		for (size_t i = 0; i < m_Object.size(); i++)
		{
			if (m_Object[i].first == szKey)
			{
				return m_Object[i].second;
			}
		}
	}

	return g_NullJson;
}

const Json& Json::operator[](size_t iIndex) const
{
	if (m_Type == Array && iIndex < m_Array.size())
	{
		return m_Array[iIndex];
	}

	return g_NullJson;
}

size_t Json::Size() const
{
	if (m_Type == Array) return m_Array.size();
	if (m_Type == Object) return m_Object.size();
	return 0;
}

bool Json::Has(const char* szKey) const
{
	return !(*this)[szKey].IsNull();
}

class JsonParser
{
public:
	explicit JsonParser(const std::string& strText) : m_p(strText.c_str()), m_iDepth(0) {}

	bool ParseValue(Json& out)
	{
		if (++m_iDepth > 64)
		{
			return false;
		}

		SkipSpace();
		bool bOk = false;

		switch (*m_p)
		{
			case '{': bOk = ParseObject(out); break;
			case '[': bOk = ParseArray(out); break;
			case '"':
				out.m_Type = Json::String;
				bOk = ParseString(out.m_String);
				break;
			case 't':
				if (strncmp(m_p, "true", 4) == 0) { m_p += 4; out.m_Type = Json::Bool; out.m_Bool = true; bOk = true; }
				break;
			case 'f':
				if (strncmp(m_p, "false", 5) == 0) { m_p += 5; out.m_Type = Json::Bool; out.m_Bool = false; bOk = true; }
				break;
			case 'n':
				if (strncmp(m_p, "null", 4) == 0) { m_p += 4; out.m_Type = Json::Null; bOk = true; }
				break;
			default:
				if (*m_p == '-' || (*m_p >= '0' && *m_p <= '9'))
				{
					char* pEnd = NULL;
					out.m_Number = strtod(m_p, &pEnd);
					if (pEnd != m_p)
					{
						m_p = pEnd;
						out.m_Type = Json::Number;
						bOk = true;
					}
				}
				break;
		}

		m_iDepth--;
		return bOk;
	}

	void SkipSpace()
	{
		while (*m_p == ' ' || *m_p == '\t' || *m_p == '\r' || *m_p == '\n')
		{
			m_p++;
		}
	}

	bool AtEnd()
	{
		SkipSpace();
		return *m_p == 0;
	}

private:
	const char* m_p;
	int m_iDepth;

	static void AppendUtf8(std::string& out, unsigned int uCode)
	{
		if (uCode < 0x80)
		{
			out += (char)uCode;
		}
		else if (uCode < 0x800)
		{
			out += (char)(0xC0 | (uCode >> 6));
			out += (char)(0x80 | (uCode & 0x3F));
		}
		else if (uCode < 0x10000)
		{
			out += (char)(0xE0 | (uCode >> 12));
			out += (char)(0x80 | ((uCode >> 6) & 0x3F));
			out += (char)(0x80 | (uCode & 0x3F));
		}
		else
		{
			out += (char)(0xF0 | (uCode >> 18));
			out += (char)(0x80 | ((uCode >> 12) & 0x3F));
			out += (char)(0x80 | ((uCode >> 6) & 0x3F));
			out += (char)(0x80 | (uCode & 0x3F));
		}
	}

	bool ParseHex4(unsigned int& uValue)
	{
		uValue = 0;

		for (int i = 0; i < 4; i++)
		{
			char c = m_p[i];
			uValue <<= 4;

			if (c >= '0' && c <= '9') uValue |= (unsigned int)(c - '0');
			else if (c >= 'a' && c <= 'f') uValue |= (unsigned int)(c - 'a' + 10);
			else if (c >= 'A' && c <= 'F') uValue |= (unsigned int)(c - 'A' + 10);
			else return false;
		}

		m_p += 4;
		return true;
	}

	bool ParseString(std::string& out)
	{
		if (*m_p != '"')
		{
			return false;
		}

		m_p++;
		out.clear();

		while (*m_p && *m_p != '"')
		{
			if (*m_p == '\\')
			{
				m_p++;

				switch (*m_p)
				{
					case '"': out += '"'; break;
					case '\\': out += '\\'; break;
					case '/': out += '/'; break;
					case 'b': out += '\b'; break;
					case 'f': out += '\f'; break;
					case 'n': out += '\n'; break;
					case 'r': out += '\r'; break;
					case 't': out += '\t'; break;
					case 'u':
					{
						m_p++;
						unsigned int uCode = 0;

						if (!ParseHex4(uCode))
						{
							return false;
						}

						if (uCode >= 0xD800 && uCode <= 0xDBFF && m_p[0] == '\\' && m_p[1] == 'u')
						{
							m_p += 2;
							unsigned int uLow = 0;

							if (!ParseHex4(uLow))
							{
								return false;
							}

							uCode = 0x10000 + ((uCode - 0xD800) << 10) + (uLow - 0xDC00);
						}
						else
						{
							m_p--;	// compensated below
						}

						AppendUtf8(out, uCode);
						break;
					}
					default:
						return false;
				}

				if (*m_p == 0)
				{
					return false;
				}

				m_p++;
			}
			else
			{
				out += *m_p++;
			}
		}

		if (*m_p != '"')
		{
			return false;
		}

		m_p++;
		return true;
	}

	bool ParseArray(Json& out)
	{
		m_p++;	// [
		out.m_Type = Json::Array;
		SkipSpace();

		if (*m_p == ']')
		{
			m_p++;
			return true;
		}

		for (;;)
		{
			Json item;

			if (!ParseValue(item))
			{
				return false;
			}

			out.m_Array.push_back(item);
			SkipSpace();

			if (*m_p == ',')
			{
				m_p++;
				continue;
			}

			if (*m_p == ']')
			{
				m_p++;
				return true;
			}

			return false;
		}
	}

	bool ParseObject(Json& out)
	{
		m_p++;	// {
		out.m_Type = Json::Object;
		SkipSpace();

		if (*m_p == '}')
		{
			m_p++;
			return true;
		}

		for (;;)
		{
			SkipSpace();
			std::string strKey;

			if (!ParseString(strKey))
			{
				return false;
			}

			SkipSpace();

			if (*m_p != ':')
			{
				return false;
			}

			m_p++;
			Json value;

			if (!ParseValue(value))
			{
				return false;
			}

			out.m_Object.push_back(std::make_pair(strKey, value));
			SkipSpace();

			if (*m_p == ',')
			{
				m_p++;
				continue;
			}

			if (*m_p == '}')
			{
				m_p++;
				return true;
			}

			return false;
		}
	}
};

bool Json::Parse(const std::string& strText, Json& out)
{
	out = Json();
	std::string strInput = strText;

	if (strInput.size() >= 3 && (unsigned char)strInput[0] == 0xEF && (unsigned char)strInput[1] == 0xBB && (unsigned char)strInput[2] == 0xBF)
	{
		strInput.erase(0, 3);
	}

	JsonParser parser(strInput);

	if (!parser.ParseValue(out))
	{
		out = Json();
		return false;
	}

	return parser.AtEnd();
}

std::string JsonEscape(const std::string& strText)
{
	std::string out;
	out.reserve(strText.size() + 8);

	for (size_t i = 0; i < strText.size(); i++)
	{
		unsigned char c = (unsigned char)strText[i];

		switch (c)
		{
			case '"': out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\b': out += "\\b"; break;
			case '\f': out += "\\f"; break;
			case '\n': out += "\\n"; break;
			case '\r': out += "\\r"; break;
			case '\t': out += "\\t"; break;
			default:
				if (c < 0x20)
				{
					char szHex[8];
					_snprintf_s(szHex, sizeof(szHex), _TRUNCATE, "\\u%04X", c);
					out += szHex;
				}
				else
				{
					out += (char)c;
				}
				break;
		}
	}

	return out;
}

std::string JsonQuote(const std::string& strText)
{
	return "\"" + JsonEscape(strText) + "\"";
}
