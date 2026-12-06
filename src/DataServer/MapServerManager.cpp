//////////////////////////////////////////////////////////////////////
// MapServerManager.cpp
// S22: CMapServerManager of the dump (see MapServerManager.h)
#include "StdAfx.h"
#include "MapServerManager.h"
#include "TLog.h"

CMapServerManager g_MapServerManager;

_MAPSVR_DATA::_MAPSVR_DATA()
{
	this->Clear(1);
}

_MAPSVR_DATA::~_MAPSVR_DATA()
{
}

void _MAPSVR_DATA::Clear(int iInitSetVal)
{
	this->m_bIN_USE = FALSE;
	this->m_btMAPSVR_GROUP = -1;
	this->m_sSVR_CODE = -1;
	memset(this->m_cIPADDR, 0, sizeof(this->m_cIPADDR));
	this->m_wPORT = 0;

	for ( int iMAP_COUNT = 0; iMAP_COUNT < MAX_MAPSVR_MAP_NUMBER; iMAP_COUNT++ )
	{
		switch ( iInitSetVal )
		{
			case -1:
				this->m_sMAP_MOVE[iMAP_COUNT] = -2;
				break;
			case 0:
				this->m_sMAP_MOVE[iMAP_COUNT] = -1;
				break;
			default:
				this->m_sMAP_MOVE[iMAP_COUNT] = -3;
		}
	}
}

CMapServerManager::CMapServerManager()
{
	this->m_bMapDataLoadOk = FALSE;
	this->m_lpThisMapSvrData = NULL;
	memset(this->m_iMAPSVR_GROUP_COUNT, 0, sizeof(this->m_iMAPSVR_GROUP_COUNT));
	InitializeCriticalSection(&this->m_critSVRCODE_MAP);
}

CMapServerManager::~CMapServerManager()
{
	DeleteCriticalSection(&this->m_critSVRCODE_MAP);
}

// 140054930: errors are shown with a message box and the load stops (the server group mismatch closes the program)
BOOL CMapServerManager::LoadMapData(char * lpszFileName)
{
	if ( lpszFileName == NULL || lpszFileName[0] == 0 )
	{
		g_Log.MsgBox("File not found %s", lpszFileName);
		ExitProcess(1);
	}

	EnterCriticalSection(&this->m_critSVRCODE_MAP);

	this->m_bMapDataLoadOk = FALSE;

	for ( int iGROUP_COUNT = 0; iGROUP_COUNT < MAX_MAP_GROUPS; iGROUP_COUNT++ )
	{
		this->m_iMAPSVR_GROUP_COUNT[iGROUP_COUNT] = 0;

		for ( int iSUB_GROUP_COUNT = 0; iSUB_GROUP_COUNT < MAX_MAP_SUBGROUPS; iSUB_GROUP_COUNT++ )
		{
			this->m_MAPSVR_DATA[iGROUP_COUNT][iSUB_GROUP_COUNT].Clear(1);
		}
	}

	this->m_mapSVRCODE_MAP.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("File not found %s", lpszFileName);
		ExitProcess(1);
	}

	pugi::xml_node main = file.child("MapServer");
	pugi::xml_node server_list = main.child("ServerList");
	pugi::xml_node server_mapping = main.child("ServerMapping");

	for ( pugi::xml_node server = server_list.child("Server"); server; server = server.next_sibling() )
	{
		short sSVR_CODE = server.attribute("Code").as_int(0);
		short sMAPSVR_GROUP = sSVR_CODE / 20;
		int iInitSetting = server.attribute("Initiation").as_int(0);
		char szIpAddress[16];
		strncpy(szIpAddress, server.attribute("IP").as_string(""), 16);
		szIpAddress[15] = 0;
		WORD wPortNumber = server.attribute("Port").as_int(0);

		const char * szError = NULL;

		if ( sSVR_CODE < 0 )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - sSVR_CODE < 0 (SVR: %d) - 1", sSVR_CODE);
		}
		else if ( iInitSetting + 1 > 2 || iInitSetting + 1 < 0 )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - iInitSetting Value:%d (SVR: %d) - 1", iInitSetting, sSVR_CODE);
		}
		else if ( szIpAddress[0] == 0 )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - No IpAddress (SVR: %d)", sSVR_CODE);
		}
		else if ( sMAPSVR_GROUP < 0 || sMAPSVR_GROUP >= MAX_MAP_GROUPS )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - Map Server Group Index (IDX: %d)", sMAPSVR_GROUP);
		}
		else if ( this->m_iMAPSVR_GROUP_COUNT[sMAPSVR_GROUP] >= MAX_MAP_SUBGROUPS )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - No Space to Save SvrInfo (SVR: %d)", sSVR_CODE);
		}
		else
		{
			_MAPSVR_DATA * lpMapSvrData = &this->m_MAPSVR_DATA[sMAPSVR_GROUP][this->m_iMAPSVR_GROUP_COUNT[sMAPSVR_GROUP]];

			lpMapSvrData->Clear(iInitSetting);
			lpMapSvrData->m_bIN_USE = TRUE;
			lpMapSvrData->m_sSVR_CODE = sSVR_CODE;
			lpMapSvrData->m_btMAPSVR_GROUP = (BYTE)sMAPSVR_GROUP;
			lpMapSvrData->m_wPORT = wPortNumber;
			memcpy(lpMapSvrData->m_cIPADDR, szIpAddress, 16);
			lpMapSvrData->m_cIPADDR[15] = 0;

			this->m_mapSVRCODE_MAP.insert(std::pair<int, _MAPSVR_DATA *>(sSVR_CODE, lpMapSvrData));
			this->m_iMAPSVR_GROUP_COUNT[sMAPSVR_GROUP]++;
			continue;
		}

		LeaveCriticalSection(&this->m_critSVRCODE_MAP);
		return FALSE;
	}

	for ( pugi::xml_node server = server_mapping.child("Server"); server; server = server.next_sibling() )
	{
		short sSVR_CODE = server.attribute("Code").as_int(0);
		BYTE btNotMoveOption = server.attribute("MoveAble").as_int(0);
		WORD wMapNum = server.attribute("MapNumber").as_int(0);
		short sDEST_SVR_CODE = server.attribute("DestServerCode").as_int(0);

		if ( sSVR_CODE < 0 )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - sSVR_CODE < 0 (SVR: %d) - 2", sSVR_CODE);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		if ( sDEST_SVR_CODE < -2 )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - sDEST_SVR_CODE < -1 (SVR:%d, DEST_SVR: %d) - 2", sSVR_CODE, sDEST_SVR_CODE);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		std::map<int, _MAPSVR_DATA *>::iterator it = this->m_mapSVRCODE_MAP.find(sSVR_CODE);

		if ( it == this->m_mapSVRCODE_MAP.end() )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - sSVR_CODE wasn't registered (SVR: %d)", sSVR_CODE);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		_MAPSVR_DATA * lpMapSvrData = it->second;

		if ( lpMapSvrData == NULL )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - lpMapSvrData == NULL (SVR: %d)", sSVR_CODE);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		if ( lpMapSvrData->m_bIN_USE == FALSE )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - lpMapSvrData->m_bIN_USE == FALSE (SVR: %d)", sSVR_CODE);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		if ( lpMapSvrData->m_sSVR_CODE != sSVR_CODE )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - lpMapSvrData->m_sSVR_CODE != sSVR_CODE (SVR: %d)", sSVR_CODE);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		if ( btNotMoveOption > 1 )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml file load error - lpMapSvrData->m_sSVR_CODE != sSVR_CODE (SVR: %d, OPT: %d)", sSVR_CODE, btNotMoveOption);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		if ( wMapNum >= MAX_MAPSVR_MAP_NUMBER )
		{
			g_Log.MsgBox("[MapServerMng] file load error - Map Number is out of bound (SVR: %d, MAP: %d)", sSVR_CODE, wMapNum);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			return FALSE;
		}

		if ( sDEST_SVR_CODE >= 0 && (sSVR_CODE / 20) != (sDEST_SVR_CODE / 20) )
		{
			g_Log.MsgBox("[MapServerMng] MapServerInfo.xml - file load error : Server Code and DestServerCode do not belong to the same group (realm) (Code: %d, DestServerCode: %d)", sSVR_CODE, sDEST_SVR_CODE);
			LeaveCriticalSection(&this->m_critSVRCODE_MAP);
			ExitProcess(0);
		}

		if ( btNotMoveOption == 0 )
		{
			lpMapSvrData->m_sMAP_MOVE[wMapNum] = sDEST_SVR_CODE;
		}
		else
		{
			lpMapSvrData->m_sMAP_MOVE[wMapNum] = -3;
		}

		continue;
	}

	this->m_bMapDataLoadOk = TRUE;
	LeaveCriticalSection(&this->m_critSVRCODE_MAP);
	return TRUE;
}

_MAPSVR_DATA * CMapServerManager::GetMapSvrData(WORD wServerCode)
{
	_MAPSVR_DATA * lpData = NULL;

	EnterCriticalSection(&this->m_critSVRCODE_MAP);

	std::map<int, _MAPSVR_DATA *>::iterator it = this->m_mapSVRCODE_MAP.find(wServerCode);

	if ( it != this->m_mapSVRCODE_MAP.end() )
	{
		lpData = it->second;
	}

	LeaveCriticalSection(&this->m_critSVRCODE_MAP);
	return lpData;
}

// 1400550C0
int CMapServerManager::GetMapSvrGroup(WORD wServerCode)
{
	_MAPSVR_DATA * lpData = this->GetMapSvrData(wServerCode);

	if ( lpData == NULL )
	{
		return -1;
	}

	return lpData->m_btMAPSVR_GROUP;
}
