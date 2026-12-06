//////////////////////////////////////////////////////////////////////
// AllowedIPList.cpp
// S22: CAllowedIPList of the dump (see AllowedIPList.h)
#include "stdafx.h"
#include "AllowedIPList.h"
#include "TLog.h"

#define ALLOWED_IP_LIST_FILE ".\\AllowedIPList.xml"

CAllowedIPList g_AllowedIPList;

CAllowedIPList::CAllowedIPList()
{
	this->Clear();
}

CAllowedIPList::~CAllowedIPList()
{
}

void CAllowedIPList::Clear()
{
	this->m_vtIPList.clear();
}

// <AllowedIPList><IP Address="127.0.0.1" /> ... </AllowedIPList>
void CAllowedIPList::Load()
{
	this->Clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(ALLOWED_IP_LIST_FILE);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("[Allowed IP List] Error - file load error (%s)", res.description());
		return;
	}

	pugi::xml_node main = file.child("AllowedIPList");

	for ( pugi::xml_node ip = main.child("IP"); ip; ip = ip.next_sibling() )
	{
		ALLOWED_IP_DATA data;
		memset(&data, 0, sizeof(data));
		strncpy(data.IP, ip.attribute("Address").as_string(""), sizeof(data.IP));

		this->m_vtIPList.push_back(data);
	}

	g_Log.Add(LOG_MAIN, "[Allowed IP List] %s file loaded successfuly (IP count: %d)", ALLOWED_IP_LIST_FILE, (int)this->m_vtIPList.size());
}

bool CAllowedIPList::IsAllowed(const char * szIP)
{
	for ( std::vector<ALLOWED_IP_DATA>::iterator it = this->m_vtIPList.begin(); it != this->m_vtIPList.end(); ++it )
	{
		if ( strcmp(it->IP, szIP) == 0 )
		{
			return true;
		}
	}

	return false;
}
