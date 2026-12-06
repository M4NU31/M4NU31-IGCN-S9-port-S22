//////////////////////////////////////////////////////////////////////
// MapServerManager.h
// S22: CMapServerManager of the dump (object g_MapServerManager 140328EE0, RTTI .?AVCMapServerManager@@,
// 0x6B7D8 bytes, 140054790..14005514E) and _MAPSVR_DATA (RTTI .?AU_MAPSVR_DATA@@, 0x1B8 bytes).
// MapServerInfo.xml of S22: <MapServer><ServerList><Server Code Initiation IP Port .../></ServerList>
// <ServerMapping><Server Code MoveAble MapNumber DestServerCode .../></ServerMapping></MapServer>
// (9.5: MapServerInfo with ServerInfo/Group). 50 groups (realms) of 20 servers, 200 maps per server.
#ifndef MAPSERVERMANAGER_H
#define MAPSERVERMANAGER_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <map>

#define MAX_MAP_GROUPS			50
#define MAX_MAP_SUBGROUPS		20
#define MAX_MAPSVR_MAP_NUMBER	200

struct _MAPSVR_DATA
{
public:
	_MAPSVR_DATA();					// 1400546B0
	virtual ~_MAPSVR_DATA();		// 140054720

	void Clear(int iInitSetVal);	// 140054730: map moves -2 (-1), -1 (0) or -3 (other)

public:
	BOOL m_bIN_USE;					// +0x08
	BYTE m_btMAPSVR_GROUP;			// +0x0C
	short m_sSVR_CODE;				// +0x0E
	char m_cIPADDR[16];				// +0x10
	WORD m_wPORT;					// +0x20
	short m_sMAP_MOVE[MAX_MAPSVR_MAP_NUMBER];	// +0x22
};

class CMapServerManager
{
public:
	CMapServerManager();			// 140054790
	virtual ~CMapServerManager();	// 140054880

	BOOL LoadMapData(char * lpszFileName);	// 140054930
	int GetMapSvrGroup(WORD wServerCode);	// 1400550C0: group of the server code, -1 if unknown
	_MAPSVR_DATA * GetMapSvrData(WORD wServerCode);

public:
	BOOL m_bMapDataLoadOk;										// +0x00008
	_MAPSVR_DATA m_MAPSVR_DATA[MAX_MAP_GROUPS][MAX_MAP_SUBGROUPS];	// +0x00010
	int m_iMAPSVR_GROUP_COUNT[MAX_MAP_GROUPS];					// +0x6B6D0
	std::map<int, _MAPSVR_DATA *> m_mapSVRCODE_MAP;				// +0x6B798
	CRITICAL_SECTION m_critSVRCODE_MAP;							// +0x6B7A8
	_MAPSVR_DATA * m_lpThisMapSvrData;							// +0x6B7D0
};

extern CMapServerManager g_MapServerManager;

#endif
