//////////////////////////////////////////////////////////////////////
// MuHelperPlusDS.cpp
#include "stdafx.h"
#include "MuHelperPlusDS.h"
#include "ExDBSubsystems.h"
#include "ServerEngine.h"
#include "winutil.h"

CMuHelperPlusDS g_MuHelperPlusDS;

// 140057E30
CMuHelperPlusDS::CMuHelperPlusDS()
{
	this->m_bEnable = false;
}

// 140057EC0 / 140057F60
CMuHelperPlusDS::~CMuHelperPlusDS()
{
}

// 140057FF0: MuHelper.xml HelperPlus (the areas are only added: a reload does not change an existing ID, as the dump)
void CMuHelperPlusDS::LoadFile(const char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node HelperPlus = file.child("MuHelper").child("HelperPlus");

	this->m_bEnable = HelperPlus.attribute("Enable").as_bool(false);

	pugi::xml_node HuntAreaInfo = HelperPlus.child("HuntAreaInfo");

	for ( pugi::xml_node Area = HuntAreaInfo.child("Area"); Area; Area = Area.next_sibling() )
	{
		MUHELPERPLUS_HUNT_AREA_INFO Info;

		Info.iID = Area.attribute("ID").as_int(0);
		Info.iIndex = Area.attribute("Index").as_int(0);
		Info.wMapNumber = Area.attribute("MapNumber").as_int(0);
		Info.btType = Area.attribute("Type").as_int(0);
		Info.btElement = Area.attribute("Element").as_int(0);
		Info.btStartX = Area.attribute("StartX").as_int(0);
		Info.btStartY = Area.attribute("StartY").as_int(0);
		Info.btEndX = Area.attribute("EndX").as_int(0);
		Info.btEndY = Area.attribute("EndY").as_int(0);
		Info.btBuffX = Area.attribute("BuffX").as_int(0);
		Info.btBuffY = Area.attribute("BuffY").as_int(0);
		Info.btHuntEntranceX = Area.attribute("HuntEntranceX").as_int(0);
		Info.btHuntEntranceY = Area.attribute("HuntEntranceY").as_int(0);
		Info.btHuntStartX = Area.attribute("HuntStartX").as_int(0);
		Info.btHuntStartY = Area.attribute("HuntStartY").as_int(0);
		Info.btChannelChangeX = Area.attribute("ChannelChangeX").as_int(0);
		Info.btChannelChangeY = Area.attribute("ChannelChangeY").as_int(0);
		Info.wHuntZoneGate = Area.attribute("HuntZoneGate").as_int(0);
		Info.wSafeZoneGate = Area.attribute("SafeZoneGate").as_int(0);

		this->m_mapHuntArea.insert(std::pair<int, MUHELPERPLUS_HUNT_AREA_INFO>(Info.iID, Info));
	}
}

// 140058560: login of a GameServer (ExDataServer head 00)
void CMuHelperPlusDS::AddChannelInfo(int iServerCode, BYTE btServerParam46, WORD wVIP)
{
	if ( this->m_mapChannel.find(iServerCode) != this->m_mapChannel.end() )
	{
		g_Log.Add(LOG_MAIN, "[MuHelperPlus][AddChannelInfo] Channel [%d] already exists", iServerCode);
		return;
	}

	MUHELPERPLUS_CHANNEL_INFO Info;

	Info.iServerCode = iServerCode;
	Info.btServerParam46 = btServerParam46;
	Info.wVIP = wVIP;

	this->m_mapChannel.insert(std::pair<int, MUHELPERPLUS_CHANNEL_INFO>(iServerCode, Info));

	g_Log.Add(LOG_MAIN, "[MuHelperPlus] Add Channel [%d] count: %d", iServerCode, (int)this->m_mapChannel.size());
}

// 140058920: CServerMng::DelServer of an ExDataServer client
void CMuHelperPlusDS::DelChannelInfo(int iServerCode)
{
	std::map<int, MUHELPERPLUS_CHANNEL_INFO>::iterator it = this->m_mapChannel.find(iServerCode);

	if ( it == this->m_mapChannel.end() )
	{
		g_Log.Add(LOG_MAIN, "[MuHelperPlus][DelChannelInfo] Channel [%d] not exists", iServerCode);
		return;
	}

	it->second.m_mapAreaUse.clear();
	this->m_mapChannel.erase(it);

	g_Log.Add(LOG_MAIN, "[MuHelperPlus] Del Channel [%d] count: %d", iServerCode, (int)this->m_mapChannel.size());
}

// 140058A50
void CMuHelperPlusDS::SetAreaUseStatus(int iServerCode, int iAreaID, BYTE btOccupy, int iUserNumber, std::string & strName, BYTE btHelperPlus)
{
	std::map<int, MUHELPERPLUS_CHANNEL_INFO>::iterator itChannel = this->m_mapChannel.find(iServerCode);

	if ( itChannel == this->m_mapChannel.end() )
	{
		g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Channel [%d] not exists", iServerCode);
		return;
	}

	if ( this->m_mapHuntArea.find(iAreaID) == this->m_mapHuntArea.end() )
	{
		g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Area [%d] not exists", iAreaID);
		return;
	}

	std::map<int, MUHELPERPLUS_AREA_USE> & mapAreaUse = itChannel->second.m_mapAreaUse;
	std::map<int, MUHELPERPLUS_AREA_USE>::iterator it = mapAreaUse.find(iAreaID);

	if ( btOccupy == 1 )
	{
		if ( btHelperPlus == 1 )
		{
			if ( it == mapAreaUse.end() )
			{
				MUHELPERPLUS_AREA_USE Use;

				Use.iAreaID = iAreaID;
				Use.iStatus = MUHELPERPLUS_AREA_HELPERPLUS;
				Use.iUserNumber = iUserNumber;
				Use.strName = strName;
				Use.ui64Tick = 0;

				mapAreaUse.insert(std::pair<int, MUHELPERPLUS_AREA_USE>(iAreaID, Use));

				g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Area [%d] on Channel [%d] Create. User [%d/%s] HelperPlus[%d]",
					iAreaID, iServerCode, iUserNumber, strName.c_str(), 1);
			}
			else if ( it->second.iStatus == MUHELPERPLUS_AREA_EMPTY ||
				((it->second.iStatus & ~2) == 0 && it->second.iUserNumber == iUserNumber) )	// player or reserved, same user
			{
				it->second.iStatus = MUHELPERPLUS_AREA_HELPERPLUS;
				it->second.iUserNumber = iUserNumber;
				it->second.strName = strName;

				g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Area [%d] on Channel [%d] Set Occupied. User [%d/%s] HelperPlus[%d]",
					iAreaID, iServerCode, iUserNumber, strName.c_str(), 1);
			}
			else
			{
				g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Area [%d] on Channel [%d] not available. Status[%d] UserID[%d]",
					iAreaID, iServerCode, it->second.iStatus, it->second.iUserNumber);
			}
		}
		else
		{
			if ( it == mapAreaUse.end() )
			{
				MUHELPERPLUS_AREA_USE Use;

				Use.iAreaID = iAreaID;
				Use.iStatus = MUHELPERPLUS_AREA_PLAYER;
				Use.iUserNumber = iUserNumber;
				Use.strName = strName;
				Use.ui64Tick = 0;

				mapAreaUse.insert(std::pair<int, MUHELPERPLUS_AREA_USE>(iAreaID, Use));

				g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Area [%d] on Channel [%d] Create. User [%d/%s] HelperPlus[%d]",
					iAreaID, iServerCode, iUserNumber, strName.c_str(), btHelperPlus);
			}
			else if ( it->second.iStatus == MUHELPERPLUS_AREA_EMPTY )
			{
				it->second.iStatus = MUHELPERPLUS_AREA_PLAYER;
				it->second.iUserNumber = iUserNumber;
				it->second.strName = strName;

				g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Area [%d] on Channel [%d] Set Occupied. User [%d/%s] HelperPlus[%d]",
					iAreaID, iServerCode, iUserNumber, strName.c_str(), btHelperPlus);
			}
		}
	}
	else
	{
		if ( it == mapAreaUse.end() )
		{
			return;
		}

		bool bEmpty;

		if ( btHelperPlus == 1 )
		{
			bEmpty = (it->second.iStatus == MUHELPERPLUS_AREA_HELPERPLUS || it->second.iStatus == MUHELPERPLUS_AREA_RESERVED);
		}
		else
		{
			bEmpty = (it->second.iStatus == MUHELPERPLUS_AREA_PLAYER);
		}

		if ( bEmpty == true )
		{
			g_Log.Add(LOG_MAIN, "[MuHelperPlus][SetAreaUseStatus] Area [%d] on Channel [%d] Set to Empty", iAreaID, iServerCode);
			mapAreaUse.erase(it);
		}
	}
}

// 1400590E0: first ground (map order of the channels and of the areas) of another normal channel (server kind 0,
// VIP of the channel <= wVIP) with the area Index / Type / Element that is empty, or player / reserved by the same
// user; it is reserved for 30 s (status 2). Returns the ServerCode of the channel, -1 none.
int CMuHelperPlusDS::FindGround(int iUserNumber, int iServerCode, WORD wVIP, int iAreaIndex, BYTE btType, BYTE btElement, int * lpAreaID)
{
	for ( std::map<int, MUHELPERPLUS_CHANNEL_INFO>::iterator itChannel = this->m_mapChannel.begin(); itChannel != this->m_mapChannel.end(); itChannel++ )
	{
		MUHELPERPLUS_CHANNEL_INFO & Channel = itChannel->second;

		if ( Channel.iServerCode == iServerCode )
		{
			continue;
		}

		int iServerIndex = -1;

		for ( int i = 0; i < MAX_SERVER; i++ )
		{
			if ( ExDBIsLoggedGameServer(i) == true && g_ServerMng.GetServer(i)->m_ServerCode == Channel.iServerCode )
			{
				iServerIndex = i;
				break;
			}
		}

		if ( iServerIndex == -1 )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(iServerIndex)->m_ServerKind != 0 )
		{
			continue;
		}

		if ( Channel.wVIP != 0xFFFF && (short)Channel.wVIP > (short)wVIP )
		{
			continue;
		}

		for ( std::map<int, MUHELPERPLUS_HUNT_AREA_INFO>::iterator itArea = this->m_mapHuntArea.begin(); itArea != this->m_mapHuntArea.end(); itArea++ )
		{
			MUHELPERPLUS_HUNT_AREA_INFO & Area = itArea->second;

			if ( Area.iIndex != iAreaIndex || Area.btType != btType )
			{
				continue;
			}

			if ( btElement != 0 && Area.btElement != btElement )
			{
				continue;
			}

			std::map<int, MUHELPERPLUS_AREA_USE>::iterator itUse = Channel.m_mapAreaUse.find(Area.iID);

			if ( itUse == Channel.m_mapAreaUse.end() )
			{
				MUHELPERPLUS_AREA_USE Use;

				Use.iAreaID = Area.iID;
				Use.iStatus = MUHELPERPLUS_AREA_RESERVED;
				Use.iUserNumber = iUserNumber;
				Use.ui64Tick = GetTickCount64();

				Channel.m_mapAreaUse.insert(std::pair<int, MUHELPERPLUS_AREA_USE>(Area.iID, Use));
			}
			else if ( itUse->second.iStatus == MUHELPERPLUS_AREA_EMPTY ||
				(itUse->second.iStatus == MUHELPERPLUS_AREA_PLAYER && itUse->second.iUserNumber == iUserNumber) )
			{
				itUse->second.iStatus = MUHELPERPLUS_AREA_RESERVED;
				itUse->second.iUserNumber = iUserNumber;
				itUse->second.ui64Tick = GetTickCount64();
			}
			else
			{
				continue;
			}

			*lpAreaID = Area.iID;
			return g_ServerMng.GetServer(iServerIndex)->m_ServerCode;
		}
	}

	return -1;
}

// 140059550: grounds reserved by BF:01 are released after 30 s
void CMuHelperPlusDS::SecondProc()
{
	for ( std::map<int, MUHELPERPLUS_CHANNEL_INFO>::iterator itChannel = this->m_mapChannel.begin(); itChannel != this->m_mapChannel.end(); itChannel++ )
	{
		std::map<int, MUHELPERPLUS_AREA_USE> & mapAreaUse = itChannel->second.m_mapAreaUse;

		for ( std::map<int, MUHELPERPLUS_AREA_USE>::iterator it = mapAreaUse.begin(); it != mapAreaUse.end(); )
		{
			if ( it->second.iStatus == MUHELPERPLUS_AREA_RESERVED && (GetTickCount64() - it->second.ui64Tick) >= MUHELPERPLUS_RESERVE_TIME )
			{
				it = mapAreaUse.erase(it);
			}
			else
			{
				it++;
			}
		}
	}
}

// 14003AC40: C1 BF:00
void GDMuHelperPlusAreaStatus(int aIndex, SDHP_MUHELPERPLUS_AREA_STATUS * lpMsg)
{
	std::string strName(lpMsg->szName, strnlen(lpMsg->szName, MAX_ACCOUNT_LEN+1));

	g_MuHelperPlusDS.SetAreaUseStatus(lpMsg->iServerCode, lpMsg->iAreaID, lpMsg->btOccupy, lpMsg->iUserNumber, strName, lpMsg->btHelperPlus);
}

// 14003ACC0: C1 BF:01 -> C1 BF:01
void GDReqMuHelperPlusFindGround(int aIndex, SDHP_REQ_MUHELPERPLUS_FIND_GROUND * lpMsg)
{
	SDHP_ANS_MUHELPERPLUS_FIND_GROUND pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x01, sizeof(pMsg));

	pMsg.iServerCode = g_MuHelperPlusDS.FindGround(lpMsg->iUserNumber, lpMsg->iServerCode, lpMsg->wVIP, lpMsg->iAreaIndex, lpMsg->btType, lpMsg->btElement, &pMsg.iAreaID);
	pMsg.aIndex = lpMsg->aIndex;
	pMsg.btResult = (pMsg.iServerCode != -1);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
