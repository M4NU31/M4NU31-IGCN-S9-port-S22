// Json.h: small JSON reader/writer for the Discord API (UTF-8). Part of the IGC.DiscordBot project.
#pragma once

#include <map>
#include <string>
#include <vector>

class Json
{
public:
	enum Type { Null, Bool, Number, String, Array, Object };

	Json() : m_Type(Null), m_Bool(false), m_Number(0) {}

	Type GetType() const { return m_Type; }
	bool IsNull() const { return m_Type == Null; }
	bool IsObject() const { return m_Type == Object; }
	bool IsArray() const { return m_Type == Array; }

	bool AsBool(bool bDefault = false) const { return m_Type == Bool ? m_Bool : bDefault; }
	double AsNumber(double dDefault = 0) const { return m_Type == Number ? m_Number : dDefault; }
	long long AsInt64(long long iDefault = 0) const;
	// strings; numbers are returned as text (snowflake ids are strings in Discord JSON)
	std::string AsString(const std::string& strDefault = std::string()) const;

	const Json& operator[](const char* szKey) const;	// object member, Null when missing
	const Json& operator[](size_t iIndex) const;		// array element, Null when out of range
	size_t Size() const;
	bool Has(const char* szKey) const;

	static bool Parse(const std::string& strText, Json& out);

private:
	Type m_Type;
	bool m_Bool;
	double m_Number;
	std::string m_String;
	std::vector<Json> m_Array;
	std::vector<std::pair<std::string, Json>> m_Object;

	friend class JsonParser;
};

// Escapes a UTF-8 string for a JSON string literal (without the quotes).
std::string JsonEscape(const std::string& strText);
// "quoted and escaped"
std::string JsonQuote(const std::string& strText);
