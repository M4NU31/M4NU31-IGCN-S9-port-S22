// DSprotocol.cpp: implementation of the DSprotocol class.
// S22: CDataServerProtocol of the dump (m_DSProtocol 1400BC9A0), heads of DS-A1 (see DSprotocol.h).
// The castle siege, crywolf, cash shop, MuHelper and event handlers are in DSprotocol_Misc.cpp.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "DSprotocol.h"
#include "DSprotocolExt.h"
#include "giocp.h"
#include "TLog.h"
#include "winutil.h"
#include "Query.h"
#include "ItemSerial.h"
#include "ServerEngine.h"
#include "MapServerManager.h"
#include "DataServer.h"
#include "AuthData.h"
#include "Hooks.h"

CDataServerProtocol m_DSProtocol;	// 1400BC9A0

#define DS_COLOR_RED	RGB(0xFF, 0x00, 0x00)	// 0x0000FF
#define DS_COLOR_GREEN	RGB(0x90, 0xEE, 0x90)	// 0x90EE90

// ---------------------------------------------------------------------------------------------
// Hook (Hooks.h)
// ---------------------------------------------------------------------------------------------

// 14002E350 (init of the main window): DataServer part
void DSInit()
{
	if ( g_Config.UseDataServer == false )
	{
		return;
	}

	m_DSProtocol.Init();
	g_ItemSerial.Init();
	g_GremoryCaseSerial.Init();
}

// ---------------------------------------------------------------------------------------------
// CWarehouseUserData (dump object 140261220)
// ---------------------------------------------------------------------------------------------

// 14000EAC0
CWarehouseUserData::CWarehouseUserData()
{
	InitializeCriticalSection(&this->m_WareDataCriti);
	this->m_vtWarehouseData.clear();
}

// 14000EB00
CWarehouseUserData::~CWarehouseUserData()
{
	DeleteCriticalSection(&this->m_WareDataCriti);
}

// 14000EB30
void CWarehouseUserData::Init()
{
	if ( this->m_WareDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, DS_COLOR_RED, "[ERROR] - DATA SERVER CANNOT CONNECT TO MSSQL");
	}
}

// 14000EBD0
void CWarehouseUserData::AddUserData(char * szAccountID)
{
	EnterCriticalSection(&this->m_WareDataCriti);

	for ( std::vector<USERWAREHOUSE_DATA>::iterator it = this->m_vtWarehouseData.begin(); it != this->m_vtWarehouseData.end(); it++ )
	{
		if ( strcmp(szAccountID, it->szAccountID) == 0 )
		{
			this->m_vtWarehouseData.erase(it);
			break;
		}
	}

	USERWAREHOUSE_DATA m_UserWareData;

	memcpy(m_UserWareData.szAccountID, szAccountID, MAX_ACCOUNT_LEN+1);
	m_UserWareData.WarehouseID = 0;
	m_UserWareData.LastChangeTick = GetTickCount64();
	m_UserWareData.ChangeIDEnableState = TRUE;
	m_UserWareData.WarehouseOpenState = false;

	this->m_vtWarehouseData.push_back(m_UserWareData);

	LeaveCriticalSection(&this->m_WareDataCriti);
}

// 14000ECE0
void CWarehouseUserData::SetChangeEnableState(char * szAccountID, int State)
{
	for ( std::vector<USERWAREHOUSE_DATA>::iterator it = this->m_vtWarehouseData.begin(); it != this->m_vtWarehouseData.end(); it++ )
	{
		if ( strcmp(szAccountID, it->szAccountID) == 0 )
		{
			it->ChangeIDEnableState = State;
			it->LastChangeTick = GetTickCount64();
			break;
		}
	}
}

// 14000ED50
int CWarehouseUserData::SwitchWarehouse(char * szAccountID, int WarehouseID)
{
	USERWAREHOUSE_DATA * pData = NULL;

	for ( std::vector<USERWAREHOUSE_DATA>::iterator it = this->m_vtWarehouseData.begin(); it != this->m_vtWarehouseData.end(); it++ )
	{
		if ( strcmp(szAccountID, it->szAccountID) == 0 )
		{
			pData = &*it;
			break;
		}
	}

	if ( pData == NULL )
	{
		return 1;
	}

	if ( pData->WarehouseOpenState == true )
	{
		return 5;
	}

	if ( GetTickCount64() - pData->LastChangeTick < 2000 )	// 9.5: 30000
	{
		return 2;
	}

	if ( pData->ChangeIDEnableState == FALSE )
	{
		return 3;
	}

	if ( pData->WarehouseID == WarehouseID )
	{
		return 4;
	}

	pData->WarehouseID = WarehouseID;
	pData->LastChangeTick = GetTickCount64();
	return 0;
}

// 14000EE40
int CWarehouseUserData::GetWarehouseID(char * szAccountID)
{
	for ( std::vector<USERWAREHOUSE_DATA>::iterator it = this->m_vtWarehouseData.begin(); it != this->m_vtWarehouseData.end(); it++ )
	{
		if ( strcmp(szAccountID, it->szAccountID) == 0 )
		{
			return it->WarehouseID;
		}
	}

	return 0;
}

// 14000EEB0
bool CWarehouseUserData::GetWarehouseOpenState(char * szAccountID)
{
	for ( std::vector<USERWAREHOUSE_DATA>::iterator it = this->m_vtWarehouseData.begin(); it != this->m_vtWarehouseData.end(); it++ )
	{
		if ( strcmp(szAccountID, it->szAccountID) == 0 )
		{
			return it->WarehouseOpenState;
		}
	}

	return false;
}

// 14000EF00
void CWarehouseUserData::SetWarehouseOpenState(char * szAccountID, bool bState)
{
	for ( std::vector<USERWAREHOUSE_DATA>::iterator it = this->m_vtWarehouseData.begin(); it != this->m_vtWarehouseData.end(); it++ )
	{
		if ( strcmp(szAccountID, it->szAccountID) == 0 )
		{
			it->WarehouseOpenState = bState;
		}
	}
}

// 14000EF60 head 0x03
void CWarehouseUserData::GDReqSwitchWarehouse(int aIndex, PMSG_REQ_SWITCHWARE * aRecv)
{
	EnterCriticalSection(&this->m_WareDataCriti);

	PMSG_ANS_SWITCHWARE pMsg;
	PHeadSetB((LPBYTE)&pMsg, 0x03, sizeof(pMsg));

	pMsg.iIndex = aRecv->iIndex;
	memcpy(pMsg.szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN+1);
	pMsg.WarehouseID = aRecv->WarehouseID;
	pMsg.Result = this->SwitchWarehouse(aRecv->szAccountID, aRecv->WarehouseID);

	LeaveCriticalSection(&this->m_WareDataCriti);

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
	g_Log.Add(LOG_MAIN, "[Warehouse][%s] Switch to Warehouse:%d Result:%d", pMsg.szAccountID, pMsg.WarehouseID, pMsg.Result);
}

// 14000F040 head 0x08
void CWarehouseUserData::DGGetWarehouseList(int aIndex, SDHP_GETWAREHOUSEDB * aRecv)
{
	EnterCriticalSection(&this->m_WareDataCriti);

	char szAccountID[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);

	SDHP_GETWAREHOUSEDB_SAVE pResult;
	memset(&pResult, 0, sizeof(pResult));

	PHeadSetW((LPBYTE)&pResult, 0x08, sizeof(pResult));
	memcpy(pResult.AccountID, szAccountID, 11);
	pResult.aIndex = aRecv->aIndex;

	if ( this->GetWarehouseOpenState(szAccountID) == true )
	{
		g_Log.AddC(LOG_MAIN, DS_COLOR_RED, "[Warehouse] (%s) - trying to open already opened warehouse.", szAccountID);
		LeaveCriticalSection(&this->m_WareDataCriti);
		return;
	}

	BOOL bRet = this->m_WareDB.ExecQuery("SELECT AccountID FROM warehouse WHERE AccountID='%s'", SQL_ESCAPE(szAccountID));

	if ( this->m_WareDB.Fetch() == SQL_NO_DATA || bRet == FALSE )
	{
		this->m_WareDB.Close();
		this->m_WareDB.ExecQuery("INSERT INTO warehouse (AccountID, Money, EndUseDate, WHOpen) VALUES ('%s',0, getdate(),1)", SQL_ESCAPE(szAccountID));

		this->SetChangeEnableState(szAccountID, FALSE);
		this->SetWarehouseOpenState(szAccountID, true);

		SDHP_GETWAREHOUSEDB_RESULT pMsg;
		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSetB((LPBYTE)&pMsg, 0x10, sizeof(pMsg));
		pMsg.aIndex = aRecv->aIndex;
		memcpy(pMsg.AccountID, szAccountID, 11);

		LeaveCriticalSection(&this->m_WareDataCriti);
		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
		return;
	}

	this->m_WareDB.Close();

	this->m_WareDB.ExecQuery("UPDATE warehouse set WHOpen = 1 WHERE AccountID='%s'", SQL_ESCAPE(szAccountID));
	this->m_WareDB.Close();
	this->m_WareDB.ExecQuery("SELECT Money, pw FROM warehouse WHERE AccountID='%s'", SQL_ESCAPE(szAccountID));
	this->m_WareDB.Fetch();
	pResult.Money = this->m_WareDB.GetAsInteger("Money");
	pResult.pw = this->m_WareDB.GetAsInteger("pw");
	this->m_WareDB.Close();

	this->SetChangeEnableState(szAccountID, FALSE);
	this->SetWarehouseOpenState(szAccountID, true);

	char szTemp[128];
	int WarehouseID = this->GetWarehouseID(szAccountID);

	if ( WarehouseID != 0 )
	{
		wsprintf(szTemp, "SELECT Items%d FROM warehouse WHERE AccountID='%s'", WarehouseID+1, SQL_ESCAPE(szAccountID));
	}
	else
	{
		wsprintf(szTemp, "SELECT Items FROM warehouse WHERE AccountID='%s'", SQL_ESCAPE(szAccountID));
	}

	int ret = this->m_WareDB.GetAsBinary(szTemp, pResult.dbItems, sizeof(pResult.dbItems));

	if ( ret < 0 )
	{
		this->SetChangeEnableState(szAccountID, TRUE);
		this->SetWarehouseOpenState(szAccountID, false);
		LeaveCriticalSection(&this->m_WareDataCriti);
		return;
	}

	if ( ret == 0 )
	{
		memset(pResult.dbItems, -1, sizeof(pResult.dbItems));
	}
	else if ( ret < sizeof(pResult.dbItems) )
	{
		memset(&pResult.dbItems[ret], -1, sizeof(pResult.dbItems) - ret);
	}

	LeaveCriticalSection(&this->m_WareDataCriti);
	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult), __FUNCTION__);

	// The dump sends this block only when the IGC license reports the feature 0x28 (g_AuthData 14000EA50, virtualized,
	// not ported). The save side (E9:10 / E9:11 / E9:12) is never gated, so the options are always loaded and sent:
	// otherwise the options saved by the GameServer would never come back.
	std::vector<UINT64> vSerials;
	CDataServerProtocol::GetItemSerialList(pResult.dbItems, sizeof(pResult.dbItems), vSerials);

	if ( vSerials.empty() == false )
	{
		std::vector<EXTENDED_ITEM_OPTION_DS> vOptions;
		m_DSProtocol.ExtendedItemOptionLoad(vSerials, vOptions);
		m_DSProtocol.ExtendedItemOptionSend(aIndex, aRecv->aIndex, vOptions, 2);
		g_Log.Add(LOG_MAIN, "[ExtendedOpt] %d options retrieved", (int)vOptions.size());
	}
}

// 14000F540 head 0x09
void CWarehouseUserData::GDSetWarehouseList(int aIndex, SDHP_GETWAREHOUSEDB_SAVE * aRecv)
{
	EnterCriticalSection(&this->m_WareDataCriti);

	char szAccountID[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);

	if ( this->GetWarehouseOpenState(szAccountID) == false )
	{
		g_Log.AddC(LOG_MAIN, DS_COLOR_RED, "[Warehouse] (%s) - trying to close already closed warehouse. (Item)", szAccountID);
		LeaveCriticalSection(&this->m_WareDataCriti);
		return;
	}

	this->m_WareDB.ExecQuery("UPDATE warehouse SET Money=%d, pw=%d WHERE AccountID='%s'", aRecv->Money, aRecv->pw, SQL_ESCAPE(szAccountID));
	this->m_WareDB.Close();

	char szItems[16];
	wsprintf(szItems, "Items%d", aRecv->WarehouseID+1);	// unused, as the dump

	char szTemp[128];
	int WarehouseID = this->GetWarehouseID(szAccountID);

	if ( WarehouseID != 0 )
	{
		wsprintf(szTemp, "UPDATE warehouse SET Items%d=? WHERE AccountID='%s'", WarehouseID+1, SQL_ESCAPE(szAccountID));
	}
	else
	{
		wsprintf(szTemp, "UPDATE warehouse SET Items=? WHERE AccountID='%s'", SQL_ESCAPE(szAccountID));
	}

	this->m_WareDB.SetAsBinary(szTemp, aRecv->dbItems, sizeof(aRecv->dbItems));

	if ( aRecv->CloseWindow == TRUE )
	{
		this->m_WareDB.ExecQuery("UPDATE warehouse set WHOpen = 0 WHERE AccountID='%s'", SQL_ESCAPE(szAccountID));
		this->m_WareDB.Close();

		this->SetChangeEnableState(szAccountID, TRUE);
		this->SetWarehouseOpenState(szAccountID, false);
	}

	PMSG_ANS_WARESAVE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0x09, sizeof(pMsg));
	pMsg.iIndex = aRecv->aIndex;
	pMsg.Result = TRUE;
	pMsg.CloseWindow = aRecv->CloseWindow;

	LeaveCriticalSection(&this->m_WareDataCriti);
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
}

// 14000F720 head 0x12
void CWarehouseUserData::GDSetWarehouseMoney(int aIndex, SDHP_WAREHOUSEMONEY_SAVE * aRecv)
{
	EnterCriticalSection(&this->m_WareDataCriti);

	char szAccountID[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);

	this->m_WareDB.ExecQuery("UPDATE warehouse SET Money=%d WHERE AccountID='%s'", aRecv->Money, SQL_ESCAPE(szAccountID));
	this->m_WareDB.Close();

	LeaveCriticalSection(&this->m_WareDataCriti);
}

// ---------------------------------------------------------------------------------------------
// CDataServerProtocol
// ---------------------------------------------------------------------------------------------

// 14000F7C0
CDataServerProtocol::CDataServerProtocol()
{
	this->m_iConnectionCount = 0;
	this->m_iItemCount = 0;
	memset(this->m_szDBVersion, 0, sizeof(this->m_szDBVersion));
}

CDataServerProtocol::~CDataServerProtocol()
{
}

// 140009970
void CDataServerProtocol::GetItemSerialList(LPBYTE lpItems, int iSize, std::vector<UINT64> & vSerials)
{
	int iCount = iSize / MAX_DBITEM_INFO;

	for ( int i = 0; i < iCount; i++ )
	{
		LPBYTE lpItem = &lpItems[i * MAX_DBITEM_INFO];

		if ( lpItem[0] == 0xFF )
		{
			continue;
		}

		// 140009910: serial = bytes 3..6 (high DWORD) and 16..19 (low DWORD), big endian
		UINT64 Serial = ((UINT64)lpItem[3] << 56) | ((UINT64)lpItem[4] << 48) | ((UINT64)lpItem[5] << 40) | ((UINT64)lpItem[6] << 32) |
			((UINT64)lpItem[16] << 24) | ((UINT64)lpItem[17] << 16) | ((UINT64)lpItem[18] << 8) | (UINT64)lpItem[19];

		if ( Serial == 0 || Serial == (UINT64)-1 )
		{
			continue;
		}

		vSerials.push_back(Serial);
	}
}

// Connection of one CQuery member with the configuration of the dump (Init 14000FE10)
static BOOL DSConnectQuery(CQuery & Query, const std::string & DBName, int & iConnectionCount)
{
	if ( Query.Connect((LPTSTR)DBName.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, DS_COLOR_RED, "[ERROR] - DATA SERVER CANNOT CONNECT TO MSSQL");
		return FALSE;
	}

	iConnectionCount++;
	return TRUE;
}

// 14000FE10
BOOL CDataServerProtocol::Init()
{
	if ( g_Config.UseDataServer == false )
	{
		return TRUE;
	}

	// members of DS-A1, in the order of the dump (the other members are connected by Init2 / DSProtocolExtInit)
	if ( DSConnectQuery(this->m_CharDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;		// [0]
	if ( DSConnectQuery(this->m_AccDB, g_Config.AccountDB, this->m_iConnectionCount) == FALSE ) return FALSE;		// [1]
	if ( DSConnectQuery(this->m_GSDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;		// [2]
	if ( DSConnectQuery(this->m_PetDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;		// [3]
	if ( DSConnectQuery(this->m_CastleDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [4]
	if ( DSConnectQuery(this->m_CrywolfDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [5]
	if ( DSConnectQuery(this->m_EventDB, g_Config.EventDB, this->m_iConnectionCount) == FALSE ) return FALSE;		// [7]
	if ( DSConnectQuery(this->m_ItemShopDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [8]
	if ( DSConnectQuery(this->m_PeriodItemDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [9]
	if ( DSConnectQuery(this->m_CharMiscDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [10]
	if ( DSConnectQuery(this->m_LuckyItemDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [13]
	if ( DSConnectQuery(this->m_MineDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;		// [16]
	if ( DSConnectQuery(this->m_OptionDataDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [20]
	if ( DSConnectQuery(this->m_ReBuyDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;		// [21]
	if ( DSConnectQuery(this->m_BattleCoreDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [23]
	if ( DSConnectQuery(this->m_MuHelperDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [26]
	if ( DSConnectQuery(this->m_ConfigDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [31]
	if ( DSConnectQuery(this->m_ItemShopLogDB, g_Config.CharacterDB, this->m_iConnectionCount) == FALSE ) return FALSE;	// [35]

	this->Init2();			// DS-A2 (adds its connections to m_iConnectionCount)
	DSProtocolExtInit();	// DS-B
	this->m_iConnectionCount += DSProtocolExtGetConnectionCount();

	this->m_WareUserData.Init();

	if ( this->m_GSDB.ExecQuery("SELECT ItemCount FROM GameServerInfo WHERE Number = 0") == FALSE )
	{
		this->m_GSDB.Close();
		return FALSE;
	}

	if ( this->m_GSDB.Fetch() == SQL_NO_DATA )
	{
		this->m_GSDB.Close();
		MessageBox(NULL, "No data found in GameServerInfo table, running server will cause a damage, fix it before starting server", "Error", MB_ICONERROR);
		ExitProcess(1);
	}

	this->m_GSDB.Close();

	this->m_GSDB.ExecQuery("SELECT ItemCount FROM GameServerInfo WHERE Number = 0");
	this->m_GSDB.Fetch();
	this->m_iItemCount = (int)this->m_GSDB.GetAsInteger64("ItemCount");
	this->m_GSDB.Close();

	g_Log.Add(LOG_MAIN, "[DataServer] ItemCount: %d", this->m_iItemCount);

	this->m_ConfigDB.ExecQuery("SELECT param_value FROM IGC_Config WHERE param_name = 'db_version'");
	this->m_ConfigDB.Fetch();
	this->m_ConfigDB.GetAsString("param_value", this->m_szDBVersion, sizeof(this->m_szDBVersion));
	this->m_ConfigDB.Close();

	const char * szRequiredVersion = (g_Config.IsBattleCoreServer != false) ? "2.5.0" : "2.5.1";

	if ( strcmp(szRequiredVersion, this->m_szDBVersion) != 0 )
	{
		char szMsg[1024];
		sprintf_s(szMsg, sizeof(szMsg), "%s Database or DataServer outdated. \nPlease run the update scripts from package or replace DataServer with proper version \nYour current DATABASE version = %s Required version is %s. IGC.Server Suite must be updated in full in order to work. Program will exit",
			g_Config.CharacterDB.c_str(), this->m_szDBVersion, szRequiredVersion);
		g_Log.MsgBox(szMsg);
		ExitProcess(0);
	}

	this->PentagramInfoConvert();	// 140029860 (DS-A2)

	g_Log.AddC(LOG_MAIN, DS_COLOR_GREEN, "[SUCCESS] - DATA SERVER CONNECT MSSQL SUCCESS (COUNT: %d)", this->m_iConnectionCount);
	return TRUE;
}

// 1400118E0
void CDataServerProtocol::ProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	switch ( HeadCode )
	{
		case 0x00:
			this->DataServerLogin(aIndex, (SDHP_DS_SERVERINFO *)aRecv);
			break;
		case 0x01:
			this->JGPGetCharList(aIndex, (SDHP_GETCHARLIST *)aRecv);
			break;
		case 0x02:
			this->GDReqClassDefData(aIndex);
			break;
		case 0x03:
			this->m_WareUserData.GDReqSwitchWarehouse(aIndex, (PMSG_REQ_SWITCHWARE *)aRecv);
			break;
		case 0x04:
			this->JGCharacterCreateRequest(aIndex, (SDHP_CREATECHAR *)aRecv);
			break;
		case 0x05:
			this->JGCharDelRequest(aIndex, (SDHP_CHARDELETE *)aRecv);
			break;
		case 0x06:
			this->JGGetCharacterInfo(aIndex, (SDHP_DBCHARINFOREQUEST *)aRecv);
			break;
		case 0x07:
			this->GJSetCharacterInfo(aIndex, (SDHP_DBCHAR_INFOSAVE *)aRecv);
			break;
		case 0x08:
			this->m_WareUserData.DGGetWarehouseList(aIndex, (SDHP_GETWAREHOUSEDB *)aRecv);
			break;
		case 0x09:
			this->m_WareUserData.GDSetWarehouseList(aIndex, (SDHP_GETWAREHOUSEDB_SAVE *)aRecv);
			break;
		case 0x10:
			this->GDReqCharacterSlotOrder(aIndex, (SDHP_CHARACTER_SLOT_ORDER *)aRecv);
			break;
		case 0x11:
			this->GDUserItemSave(aIndex, (SDHP_DBCHAR_ITEMSAVE *)aRecv);
			break;
		case 0x12:
			this->m_WareUserData.GDSetWarehouseMoney(aIndex, (SDHP_WAREHOUSEMONEY_SAVE *)aRecv);
			break;
		case 0x4C:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->GDReqMineModifyUPTUserInfo(aIndex, (SDHP_REQ_MINESYSTEM_UPT_USERINFO *)aRecv);
					break;
				case 0x01:
					this->GDReqMineCheckIsUPTWhenUserConnect(aIndex, (SDHP_REQ_LOAD_MINESYSTEM_UPT_USERINFO *)aRecv);
					break;
			}
			break;
		case 0x52:
			this->ItemSerialCreateRecv(aIndex, (SDHP_ITEMCREATE *)aRecv);
			break;
		case 0x56:
			this->DGRecvPetItemInfo(aIndex, (SDHP_REQUEST_PETITEM_INFO *)aRecv);
			break;
		case 0x57:
			this->GDSavePetItemInfo(aIndex, (SDHP_SAVE_PETITEM_INFO *)aRecv);
			break;
		case 0x60:
			if (iSize >= sizeof(SDHP_SKILLKEYDATA))
			{
				this->DGOptionDataRecv(aIndex, (SDHP_SKILLKEYDATA*)aRecv);
			}
			break;
		case 0x6F:	// C2 with subcode
			switch ( aRecv[4] )
			{
				case 0x00:
					this->GDReqRestoreInventoryLoad(aIndex, (SDHP_REQ_RESTORE_INVENTORY *)aRecv);
					break;
				case 0x01:
					this->GDReqRestoreInventorySave(aIndex, (SDHP_REQ_RESTORE_INVENTORY *)aRecv);
					break;
			}
			break;
		case 0x80:
			if ( aRecv[0] == 0xC1 )
			{
				switch ( aRecv[3] )
				{
					case 0x01:
						this->GS_DGAnsOwnerGuildMaster(aIndex, (CSP_REQ_OWNERGUILDMASTER *)aRecv);
						break;
					case 0x03:
						this->GS_DGAnsCastleNpcBuy(aIndex, (CSP_REQ_NPCBUY *)aRecv);
						break;
					case 0x04:
						this->GS_DGAnsCastleNpcRepair(aIndex, (CSP_REQ_NPCREPAIR *)aRecv);
						break;
					case 0x05:
						this->GS_DGAnsCastleNpcUpgrade(aIndex, (CSP_REQ_NPCUPGRADE *)aRecv);
						break;
					case 0x06:
						this->GS_DGAnsTaxInfo(aIndex, (CSP_REQ_TAXINFO *)aRecv);
						break;
					case 0x07:
						this->GS_DGAnsTaxRateChange(aIndex, (CSP_REQ_TAXRATECHANGE *)aRecv);
						break;
					case 0x08:
						this->GS_DGAnsCastleMoneyChange(aIndex, (CSP_REQ_MONEYCHANGE *)aRecv);
						break;
					case 0x09:
						this->GS_DGAnsSiegeDateChange(aIndex, (CSP_REQ_SDEDCHANGE *)aRecv);
						break;
					case 0x0A:
						this->GS_DGAnsGuildMarkRegInfo(aIndex, (CSP_REQ_GUILDREGINFO *)aRecv);
						break;
					case 0x0B:
						this->GS_DGAnsSiegeEndedChange(aIndex, (CSP_REQ_SIEGEENDCHANGE *)aRecv);
						break;
					case 0x0C:
						this->GS_DGAnsCastleOwnerChange(aIndex, (CSP_REQ_CASTLEOWNERCHANGE *)aRecv);
						break;
					case 0x0D:
						this->GS_DGAnsRegAttackGuild(aIndex, (CSP_REQ_REGATTACKGUILD *)aRecv);
						break;
					case 0x0E:
						this->GS_DGAnsRestartCastleState(aIndex, (CSP_REQ_CASTLESIEGEEND *)aRecv);
						break;
					case 0x10:
						this->GS_DGAnsRegGuildMark(aIndex, (CSP_REQ_GUILDREGMARK *)aRecv);
						break;
					case 0x11:
						this->GS_DGAnsGuildMarkReset(aIndex, (CSP_REQ_GUILDRESETMARK *)aRecv);
						break;
					case 0x12:
						this->GS_DGAnsGuildSetGiveUp(aIndex, (CSP_REQ_GUILDSETGIVEUP *)aRecv);
						break;
					case 0x16:
						this->GS_DGAnsNpcRemove(aIndex, (CSP_REQ_NPCREMOVE *)aRecv);
						break;
					case 0x17:
						this->GS_DGAnsCastleStateSync(aIndex, (CSP_REQ_CASTLESTATESYNC *)aRecv);
						break;
					case 0x18:
						this->GS_DGAnsCastleTributeMoney(aIndex, (CSP_REQ_CASTLETRIBUTEMONEY *)aRecv);
						break;
					case 0x19:
						this->GS_DGAnsResetCastleTaxInfo(aIndex, (CSP_REQ_RESETCASTLETAXINFO *)aRecv);
						break;
					case 0x1A:
						this->GS_DGAnsResetSiegeGuildInfo(aIndex, (CSP_REQ_RESETSIEGEGUILDINFO *)aRecv);
						break;
					case 0x1B:
						this->GS_DGAnsResetRegSiegeInfo(aIndex, (CSP_REQ_RESETREGSIEGEINFO *)aRecv);
						break;
				}
			}
			else if ( aRecv[0] == 0xC2 && aRecv[4] == 0x0F )
			{
				this->GS_DGAnsMapSvrMsgMultiCast(aIndex, (CSP_REQ_MAPSVRMULTICAST *)aRecv);
			}
			break;
		case 0x81:
			this->GS_DGAnsCastleInitData(aIndex, (CSP_REQ_CSINITDATA *)aRecv);
			break;
		case 0x83:
			this->GS_DGAnsAllGuildMarkRegInfo(aIndex, (CSP_REQ_ALLGUILDREGINFO *)aRecv);
			break;
		case 0x84:
			this->GS_DGAnsFirstCreateNPC(aIndex, (CSP_REQ_NPCSAVEDATA *)aRecv);
			break;
		case 0x85:
			this->GS_DGAnsCalcRegGuildList(aIndex, (CSP_REQ_CALCREGGUILDLIST *)aRecv);
			break;
		case 0x86:
			this->GS_DGAnsCsGulidUnionInfo(aIndex, (CSP_REQ_CSGUILDUNIONINFO *)aRecv);
			break;
		case 0x87:
			this->GS_DGAnsCsSaveTotalGuildInfo(aIndex, (CSP_REQ_CSSAVETOTALGUILDINFO *)aRecv);
			break;
		case 0x88:
			this->GS_DGAnsCsLoadTotalGuildInfo(aIndex, (CSP_REQ_CSLOADTOTALGUILDINFO *)aRecv);
			break;
		case 0x89:
			this->GS_DGAnsCastleNpcUpdate(aIndex, (CSP_REQ_NPCUPDATEDATA *)aRecv);
			break;
		case 0xAE:
			this->ReqMuHelperDataLoad(aIndex, (MUBOT_DATA *)aRecv);
			break;
		case 0xAF:
			this->ReqMuHelperDataSave(aIndex, (MUBOT_DATA *)aRecv);
			break;
		case 0xB0:
			this->DGAnsCrywolfSync(aIndex, (CWP_REQ_CRYWOLFSYNC *)aRecv);
			break;
		case 0xB1:
			this->DGAnsCrywolfInfoLoad(aIndex, (CWP_REQ_CRYWOLFINFOLOAD *)aRecv);
			break;
		case 0xB2:
			this->DGAnsCrywolfInfoSave(aIndex, (CWP_REQ_CRYWOLFINFOSAVE *)aRecv);
			break;
		case 0xBE:
			this->ReqMuHelperPlusDataLoad(aIndex, (MUBOT_DATA *)aRecv);
			break;
		case 0xBF:
			this->ReqMuHelperPlusDataSave(aIndex, (MUBOT_DATA *)aRecv);
			break;
		case 0xCE:
			switch ( aRecv[3] )
			{
				case 0x01:
					this->EGAnsEventChipInfo(aIndex, (PMSG_REQ_VIEW_EC_MN *)aRecv);
					break;
				case 0x02:
					this->EGAnsRegEventChipInfo(aIndex, (PMSG_REQ_REGISTER_EVENTCHIP *)aRecv);
					break;
				case 0x04:
					this->EGAnsResetEventChip(aIndex, (PMSG_REQ_RESET_EVENTCHIP *)aRecv);
					break;
				case 0x05:
					this->EGAnsEventStoneInfo(aIndex, (PMSG_REQ_VIEW_EC_MN *)aRecv);
					break;
				case 0x06:
					this->EGAnsRegEventStoneInfo(aIndex, (PMSG_REQ_REGISTER_STONES *)aRecv);
					break;
				case 0x07:
					this->EGAnsDeleteStones(aIndex, (PMSG_REQ_DELETE_STONES *)aRecv);
					break;
				case 0x08:
					this->EGAns2AnivRegSerial(aIndex, (PMSG_REQ_2ANIV_SERIAL *)aRecv);
					break;
				case 0x09:
					this->EGAnsResetStoneInfo(aIndex, (PMSG_REQ_RESET_EVENTCHIP *)aRecv);
					break;
				case 0x15:
					this->EGAnsRegCCOfflineGift(aIndex, (PMSG_REQ_REG_CC_OFFLINE_GIFT *)aRecv);
					break;
				case 0x16:
					this->EGAnsRegDLOfflineGift(aIndex, (PMSG_REQ_REG_DL_OFFLINE_GIFT *)aRecv);
					break;
				case 0x17:
					this->EGAnsRegHTOfflineGift(aIndex, (PMSG_REQ_REG_HT_OFFLINE_GIFT *)aRecv);
					break;
				case 0x18:
					this->EGAnsRegLuckyCoin(aIndex, (PMSG_REQ_REGISTER_LUCKYCOIN *)aRecv);
					break;
				case 0x19:
					this->EGAnsLuckyCoinInfo(aIndex, (PMSG_REQ_LUCKYCOIN *)aRecv);
					break;
				case 0x20:
					this->EGReqSantaCheck(aIndex, (PMSG_REQ_SANTACHECK *)aRecv);
					break;
				case 0x21:
					this->EGReqSantaGift(aIndex, (PMSG_REQ_SANTAGIFT *)aRecv);
					break;
			}
			break;
		case 0xCF:
			this->DGMoveOtherServer(aIndex, (SDHP_CHARACTER_TRANSFER *)aRecv);
			break;
		case 0xD0:
			switch ( aRecv[3] )
			{
				case 0x01:
					this->DGAnsPeriodItemExInsert(aIndex, (PMSG_REQ_PERIODITEMEX_INSERT *)aRecv);
					break;
				case 0x02:
					this->DGAnsPeriodItemExDelete(aIndex, (PMSG_REQ_PERIODITEMEX_DELETE *)aRecv);
					break;
				case 0x03:
					this->DGAnsPeriodItemExSelect(aIndex, (PMSG_REQ_PERIODITEMEX_SELECT *)aRecv);
					break;
				case 0x20:
					this->GDReqLuckyItemSelect(aIndex, (PMSG_REQ_LUCKYITEM_SELECT *)aRecv);
					break;
				case 0x22:
					this->GDReqLuckyItemInsert(aIndex, (PMSG_REQ_LUCKYITEM_INSERT *)aRecv);
					break;
				case 0x23:
					this->GDReqLuckyItemDelete(aIndex, (PMSG_REQ_LUCKYITEM_DELETE *)aRecv);
					break;
				case 0x24:
					this->GDReqLuckyItemInsert2nd(aIndex, (PMSG_REQ_LUCKYITEM_INSERT_2ND *)aRecv);
					break;
			}
			break;
		case 0xD1:
			this->ReqInGameShopPoint(aIndex, (ISHOP_REQ_POINT *)aRecv);
			break;
		case 0xD2:
			this->ReqInGameShopItemList(aIndex, (ISHOP_REQ_ITEMLIST *)aRecv);
			break;
		case 0xD4:
			this->ReqInGameShopCharacterCardBuy(aIndex, (ISHOP_CHARCARD_BUY *)aRecv);
			break;
		case 0xD5:
			this->ReqInGameShopItemBuy(aIndex, (ISHOP_ITEM_BUY *)aRecv);
			break;
		case 0xD6:
			this->ReqInGameShopItemGift(aIndex, (ISHOP_ITEM_GIFT *)aRecv);
			break;
		case 0xD7:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->ReqInGameShopAddPoint(aIndex, (ISHOP_POINT_ADD *)aRecv);
					break;
				case 0x01:
					this->ReqInGameShopDecPoint(aIndex, (ISHOP_POINT_ADD *)aRecv);
					break;
			}
			break;
		case 0xD8:	// C2 with subcode
			switch ( aRecv[4] )
			{
				case 0x01:
					this->ReqInGameShopPackageBuy(aIndex, aRecv);
					break;
				case 0x02:
					this->ReqInGameShopPackageGift(aIndex, aRecv);
					break;
			}
			break;
		case 0xD9:
			this->ReqInGameShopItemUse(aIndex, (ISHOP_ITEM_USE *)aRecv);
			break;
		case 0xDA:
			this->ReqSetExpandedWarehouse(aIndex, (SDHP_EXPANDEDWAREHOUSE_SET *)aRecv);
			break;
		case 0xDB:
			this->ReqInGameShopItemDelete(aIndex, (ISHOP_ITEM_DELETE *)aRecv);
			break;
		case 0xDC:
			this->ReqInGameShopItemRollbackUse(aIndex, (ISHOP_ITEM_ROLLBACK *)aRecv);
			break;

		// heads new in S22 (DS-B, DSprotocolExt*.cpp)
		case 0x13: case 0x14: case 0x16: case 0x3E: case 0x4D: case 0x6D: case 0x6E:
		case 0x78: case 0x79: case 0x7A: case 0x7B: case 0x7D: case 0x7F: case 0xBC:
		case 0xC0: case 0xC1: case 0xC4: case 0xC5: case 0xC6: case 0xC7: case 0xC8:
		case 0xDD: case 0xEE: case 0xF0: case 0xFF:
			DSProtocolCoreExt(aIndex, HeadCode, aRecv, iSize);
			break;

		default:
			// heads C3 and E0..FE (DS-A2, DSprotocol2.cpp): in the dump C3 E0..E9 EB F1 F3 F4 F6 F8..FE
			if ( HeadCode == 0xC3 || (HeadCode >= 0xE0 && HeadCode <= 0xFE) )
			{
				this->ProtocolCore2(aIndex, HeadCode, aRecv, iSize);
			}
			break;	// 1400133F6: unknown head, ignored
	}
}

// ---------------------------------------------------------------------------------------------
// 0x00 GameServer login
// ---------------------------------------------------------------------------------------------

// S22 IGC.DataServer_dump.exe sub_140013B90: existing DS login metadata and replies.
// Local publication lock matches the recipient selector; the accepted DS queue work lease pins this slot until dispatch returns. AuthInfo, replies, BattleCore branch and values are unchanged.
void CDataServerProtocol::DataServerLogin(int aIndex, SDHP_DS_SERVERINFO* lpMsg)
{
	SDHP_DS_SERVERINFO_RESULT pResult{};

	PHeadSetB((LPBYTE)&pResult, 0x00, sizeof(pResult));
	pResult.Result = 1;
	pResult.ItemCount = this->m_iItemCount;
	pResult.CharacterDeleteMaxLevel = g_Config.CharacterDeleteMaxLevel;

	CServerConnection* lpConnection = g_ServerMng.GetConnection(aIndex);

	if (lpConnection == NULL)
	{
		return;
	}

	int iServerGroup = g_MapServerManager.GetMapSvrGroup(lpMsg->ServerCode);

	EnterCriticalSection(&scriti);

	if (lpConnection->m_bOccupied == false)
	{
		LeaveCriticalSection(&scriti);
		return;
	}

	tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(aIndex);

	lpServer->m_ServerCode = lpMsg->ServerCode;
	lpServer->m_ServerGroup = (WORD)iServerGroup;
	lpServer->m_ServerKind = (BYTE)lpMsg->ServerType;
	lpServer->m_State = SS_LOGGED;
	lpServer->m_dwServerInfo = lpMsg->PlayMode;

	LeaveCriticalSection(&scriti);

	g_AuthData.SetServerAuthInfo((LPBYTE)lpMsg + 0x50);

	g_Log.Add(LOG_MAIN, "[DataServer] GameServer(%s)(%d)(%d) connect", GetServerKindName(lpMsg->ServerType),
		lpMsg->ServerCode, iServerGroup);

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);

	if (lpMsg->ServerType != 4)	// not Battle Core
	{
		this->DGSendSiegeMasterAccount(aIndex);
	}
}

// 140025210: account of the master of the castle owner guild (C1 C3:05)
void CDataServerProtocol::DGSendSiegeMasterAccount(int aIndex)
{
	char szGuildName[9] = { 0 };
	char szMaster[11] = { 0 };

	this->m_CastleDB.ExecQuery("SELECT OWNER_GUILD FROM MuCastle_DATA");
	this->m_CastleDB.Fetch();
	this->m_CastleDB.GetAsString("OWNER_GUILD", szGuildName, 8);
	this->m_CastleDB.Close();

	this->m_CastleDB.ExecQuery("SELECT G_Master FROM Guild WHERE G_Name = '%s'", SQL_ESCAPE(szGuildName));
	this->m_CastleDB.Fetch();
	this->m_CastleDB.GetAsString("G_Master", szMaster, 10);
	this->m_CastleDB.Close();

	this->m_CastleDB.ExecQuery("SELECT AccountID FROM Character WHERE Name = '%s'", SQL_ESCAPE(szMaster));
	this->m_CastleDB.Fetch();
	this->m_CastleDB.GetAsString("AccountID", szMaster, 10);
	this->m_CastleDB.Close();

	g_Log.Add(LOG_MAIN, "Siege Guild %s, Master %s", szGuildName, szMaster);

	SDHP_SIEGE_MASTER_ACCOUNT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x05, sizeof(pMsg));
	memcpy(pMsg.AccountID, szMaster, 10);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
}

// ---------------------------------------------------------------------------------------------
// 0x01 character list
// ---------------------------------------------------------------------------------------------

static const char * g_szCreateClassColumn[CFG_CLASS_MAX] =
{
	"MagicGladiator", "DarkLord", "Summoner", "RageFighter", "GrowLancer", "RuneWizard", "Slayer",
	"GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader",
};

// EnableCreateCheckType other than 1 (character card) and 0xFF
static bool DSIsLevelCreateCheck(BYTE btCheckType)
{
	return ((BYTE)(btCheckType + 1) & 0xFD) != 0;
}

// 140013D40
void CDataServerProtocol::JGPGetCharList(int aIndex, SDHP_GETCHARLIST * aRecv)
{
	BYTE cBUFFER[10000];
	memset(cBUFFER, 0, sizeof(cBUFFER));

	SDHP_CHARLISTCOUNT * pCount = (SDHP_CHARLISTCOUNT *)cBUFFER;
	SDHP_CHARLIST * pCL = (SDHP_CHARLIST *)(cBUFFER + sizeof(SDHP_CHARLISTCOUNT));

	char szAccountID[11] = { 0 };
	memcpy(szAccountID, aRecv->Id, 10);

	pCount->Number = aRecv->Number;
	memcpy(pCount->AccountId, aRecv->Id, 10);

	if ( this->m_CharDB.ExecQuery("SELECT Id FROM AccountCharacter WHERE Id='%s'", SQL_ESCAPE(szAccountID)) == FALSE )
	{
		this->m_CharDB.Close();
		return;
	}

	if ( this->m_CharDB.Fetch() == SQL_NO_DATA )
	{
		this->m_CharDB.Close();
		this->m_CharDB.ExecQuery("INSERT INTO AccountCharacter (Id) VALUES ('%s')", SQL_ESCAPE(szAccountID));
		g_Log.Add(LOG_MAIN, "[%s] - no charactes", szAccountID);
	}
	else
	{
		this->m_CharDB.Close();
	}

	char CharName[DS_MAX_CHARACTER_SLOT][11];
	memset(CharName, 0, sizeof(CharName));

	this->m_CharDB.ExecQuery("SELECT * FROM AccountCharacter WHERE Id='%s'", SQL_ESCAPE(szAccountID));
	this->m_CharDB.Fetch();

	pCount->MoveCnt = (BYTE)this->m_CharDB.GetAsInteger("MoveCnt");

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		char szColumn[16];
		sprintf_s(szColumn, sizeof(szColumn), "GameID%d", i+1);
		this->m_CharDB.GetAsString(szColumn, CharName[i], 10);
	}

	this->m_CharDB.Close();

	g_Log.Add(LOG_MAIN, "[%s] - characters: [%s][%s][%s][%s][%s][%s][%s][%s][%s][%s]", szAccountID,
		CharName[0], CharName[1], CharName[2], CharName[3], CharName[4], CharName[5], CharName[6], CharName[7], CharName[8], CharName[9]);

	this->m_CharDB.ExecQuery("SELECT WarehouseExpansion, MagicGladiator, DarkLord, Summoner, RageFighter, GrowLancer, RuneWizard, Slayer, GunCrusher, LightWizard, LemuriaMage, IllusionKnight, Alchemist, Crusader, SecCode, ILC, LastCreateDate, CharacterCreateCountUsed FROM AccountCharacter WHERE Id='%s'", SQL_ESCAPE(szAccountID));
	this->m_CharDB.Fetch();

	pCount->WhExpansion = (BYTE)this->m_CharDB.GetAsInteger("WarehouseExpansion");
	pCount->SecurityCode = this->m_CharDB.GetAsInteger("SecCode");
	pCount->LockCode = this->m_CharDB.GetAsInteger("ILC");

	int iClassCard[CFG_CLASS_MAX];

	for ( int i = 0; i < CFG_CLASS_MAX; i++ )
	{
		iClassCard[i] = this->m_CharDB.GetAsInteger((LPTSTR)g_szCreateClassColumn[i]);
	}

	bool bSpeedServer = (g_ServerMng.GetServer(aIndex)->m_dwServerInfo == 2);

	if ( bSpeedServer == false )
	{
		for ( int i = 0; i < CFG_CLASS_MAX; i++ )
		{
			if ( iClassCard[i] == 1 && g_Config.EnableCreateCheckType[i] == 1 )
			{
				pCount->EnableCharacterCreate |= (1 << i);
			}
		}
	}

	INT64 i64LastCreateDate = this->m_CharDB.GetAsInteger64("LastCreateDate");
	int iCreateCountUsed = this->m_CharDB.GetAsInteger("CharacterCreateCountUsed");
	this->m_CharDB.Close();

	__time64_t tLast = i64LastCreateDate;
	__time64_t tNow = _time64(NULL);
	struct tm tmLast;
	struct tm tmNow;
	bool bLast = (_localtime64_s(&tmLast, &tLast) == 0);
	bool bNow = (_localtime64_s(&tmNow, &tNow) == 0);

	int iLastYear = bLast ? tmLast.tm_year + 1900 : 0;
	int iNowYear = bNow ? tmNow.tm_year + 1900 : 0;
	int iLastMonth = bLast ? tmLast.tm_mon + 1 : 0;
	int iNowMonth = bNow ? tmNow.tm_mon + 1 : 0;
	int iLastDay = bLast ? tmLast.tm_mday : 0;
	int iNowDay = bNow ? tmNow.tm_mday : 0;

	if ( iLastYear == iNowYear && iLastMonth == iNowMonth && iLastDay == iNowDay )
	{
		pCount->CreateCountUsed = (BYTE)iCreateCountUsed;
	}
	else
	{
		pCount->CreateCountUsed = 0;
		this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET CharacterCreateCountUsed = 0, LastCreateDate = %I64d WHERE Id = '%s'", (INT64)tNow, SQL_ESCAPE(szAccountID));
	}

	pCount->CreateLimitPerDay = (BYTE)g_Config.CharacterCreateLimitPerDay;

	g_Log.Add(LOG_MAIN, "[%s] - Account Data: [MG:%d][DL:%d][SU:%d][RF:%d][GL:%d][RW:%d][SL:%d][GC:%d][LW:%d][LM:%d][IK:%d][AC:%d][Expanded WH:%d]", szAccountID,
		iClassCard[CFG_CLASS_MG], iClassCard[CFG_CLASS_DL], iClassCard[CFG_CLASS_SU], iClassCard[CFG_CLASS_RF], iClassCard[CFG_CLASS_GL],
		iClassCard[CFG_CLASS_RW], iClassCard[CFG_CLASS_SL], iClassCard[CFG_CLASS_GC], iClassCard[CFG_CLASS_LW], iClassCard[CFG_CLASS_LM],
		iClassCard[CFG_CLASS_IK], iClassCard[CFG_CLASS_AC], pCount->WhExpansion);

	int iCount = 0;
	BYTE btInventory[DS_INVENTORY_SIZE];

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		char * szName = CharName[i];
		size_t iLen = strlen(szName);

		if ( szName[0] == 0 || iLen == 0 || iLen > 10 )
		{
			continue;
		}

		if ( this->m_CharDB.ExecQuery("SELECT cLevel, mLevel, Class, CtlCode, PkLevel, SIC, WingCoreType, WingCoreLevel FROM vCharacterPreview WHERE Name = '%s'", SQL_ESCAPE(szName)) != TRUE )
		{
			this->m_CharDB.Close();
			continue;
		}

		SDHP_CHARLIST * lpCL = &pCL[iCount];

		this->m_CharDB.Fetch();
		lpCL->Level = (WORD)this->m_CharDB.GetAsInteger("cLevel");
		lpCL->Level += (WORD)this->m_CharDB.GetAsInteger("mLevel");
		lpCL->Class = (BYTE)this->m_CharDB.GetAsInteger("Class");
		lpCL->PK_Level = (BYTE)this->m_CharDB.GetAsInteger("PkLevel");
		lpCL->Resets = (WORD)this->m_CharDB.GetAsInteger("RESETS");	// not in the select list of the dump (-1)
		lpCL->SIC = (BYTE)this->m_CharDB.GetAsInteger("SIC");
		lpCL->WingCoreType = (BYTE)this->m_CharDB.GetAsInteger("WingCoreType");
		lpCL->WingCoreLevel = (BYTE)this->m_CharDB.GetAsInteger("WingCoreLevel");

		if ( g_ServerMng.GetServer(aIndex)->m_dwServerInfo != 2 )
		{
			for ( int c = 0; c < CFG_CLASS_MAX; c++ )
			{
				if ( DSIsLevelCreateCheck(g_Config.EnableCreateCheckType[c]) && lpCL->Level >= g_Config.CreateMinLevel[c] )
				{
					pCount->EnableCharacterCreate |= (1 << c);
				}
			}
		}

		lpCL->CtlCode = (BYTE)this->m_CharDB.GetAsInteger("CtlCode");
		this->m_CharDB.Close();

		char szQuery[256];
		wsprintf(szQuery, "SELECT Inventory FROM Character WHERE Name='%s'", SQL_ESCAPE(szName));
		this->m_CharDB.GetAsBinary(szQuery, btInventory, sizeof(btInventory));

		// preview of the first 12 items: {byte 0, byte 1, byte 7, byte 9}, empty item 0xFF
		memset(lpCL->dbInventory, 0xFF, sizeof(lpCL->dbInventory));

		for ( int n = 0; n < 12; n++ )
		{
			LPBYTE lpItem = &btInventory[n * MAX_DBITEM_INFO];

			if ( lpItem[0] == 0xFF && (lpItem[7] & 0x80) == 0x80 && (lpItem[10] & 0xF0) == 0xF0 )
			{
				lpCL->dbInventory[n*4+0] = 0xFF;
				lpCL->dbInventory[n*4+1] = 0xFF;
				lpCL->dbInventory[n*4+2] = 0xFF;
				lpCL->dbInventory[n*4+3] = 0xFF;
			}
			else
			{
				lpCL->dbInventory[n*4+0] = lpItem[0];
				lpCL->dbInventory[n*4+1] = lpItem[1];
				lpCL->dbInventory[n*4+2] = lpItem[7];
				lpCL->dbInventory[n*4+3] = lpItem[9];
			}
		}

		this->m_CharDB.ExecQuery("SELECT RESETS FROM Character WHERE Name='%s'", SQL_ESCAPE(szName));

		if ( this->m_CharDB.Fetch() != SQL_NO_DATA )
		{
			lpCL->Resets = (WORD)this->m_CharDB.GetAsInteger("RESETS");
		}

		this->m_CharDB.Close();

		BYTE btGuildStatus = 0xFF;

		if ( aRecv->IsUnityBattleFieldServer == 0 )
		{
			this->m_CharDB.ExecQuery("SELECT G_Status FROM GuildMember WHERE Name='%s'", SQL_ESCAPE(szName));

			if ( this->m_CharDB.Fetch() != SQL_NO_DATA )
			{
				btGuildStatus = (BYTE)this->m_CharDB.GetAsInteger("G_Status");
			}
		}

		lpCL->btGuildStatus = btGuildStatus;

		if ( aRecv->IsUnityBattleFieldServer == 1 )
		{
			this->m_BattleCoreDB.ExecQuery("EXEC IGC_BattleCore_GetRealName '%s'", SQL_ESCAPE(szName));
			this->m_BattleCoreDB.Fetch();
			this->m_BattleCoreDB.GetAsString("Name", lpCL->UnityBFRealName, 11);
			lpCL->ServerCodeOfHomeWorld = (WORD)this->m_BattleCoreDB.GetAsInteger("ServerCode");
			this->m_BattleCoreDB.Close();
		}
		else
		{
			strcpy_s(lpCL->UnityBFRealName, szName);
			lpCL->ServerCodeOfHomeWorld = 0;
		}

		lpCL->Index = (BYTE)i;
		memcpy(lpCL->Name, szName, 10);
		iCount++;

		this->m_CharDB.Close();
	}

	if ( g_ServerMng.GetServer(aIndex)->m_dwServerInfo == 2 )
	{
		for ( int c = 0; c < CFG_CLASS_MAX; c++ )
		{
			if ( g_Config.EnableCreateSpeedServer[c] == 1 )
			{
				pCount->EnableCharacterCreate |= (1 << c);
			}
		}
	}
	else
	{
		for ( int c = 0; c < CFG_CLASS_MAX; c++ )
		{
			if ( g_Config.CreateMinLevel[c] == 0 && DSIsLevelCreateCheck(g_Config.EnableCreateCheckType[c]) )
			{
				pCount->EnableCharacterCreate |= (1 << c);
			}
		}
	}

	int iSize = sizeof(SDHP_CHARLISTCOUNT) + iCount * sizeof(SDHP_CHARLIST);
	PHeadSetW(cBUFFER, 0x01, iSize);
	pCount->Count = (BYTE)iCount;

	DataSend(aIndex, cBUFFER, iSize, __FUNCTION__);
}

// ---------------------------------------------------------------------------------------------
// 0x02 DefaultClassType
// ---------------------------------------------------------------------------------------------

// 140021540
void CDataServerProtocol::GDReqClassDefData(int aIndex)
{
	PMSG_ANS_CLASSDEF pMsg;
	PHeadSetW((LPBYTE)&pMsg, 0x02, sizeof(pMsg));

	DWORD dwPlayMode = g_ServerMng.GetServer(aIndex)->m_dwServerInfo;

	if ( dwPlayMode == 1 )
	{
		this->m_GSDB.ExecQuery("SELECT * FROM DefaultClassType_ManualPlay");
	}
	else if ( dwPlayMode == 2 )
	{
		this->m_GSDB.ExecQuery("SELECT * FROM DefaultClassType_SpeedServer");
	}
	else
	{
		this->m_GSDB.ExecQuery("SELECT * FROM DefaultClassType");
	}

	memset(pMsg.m_ClassData, -1, sizeof(pMsg.m_ClassData));

	int Count = 0;
	SQLRETURN Ret = this->m_GSDB.Fetch();

	while ( Ret != SQL_NO_DATA && Ret != SQL_ERROR )
	{
		CLASSDEF_DATA * lpData = &pMsg.m_ClassData[Count];

		lpData->Class = this->m_GSDB.GetAsInteger("Class") >> 4;
		lpData->Str = this->m_GSDB.GetAsInteger("Strength");
		lpData->Dex = this->m_GSDB.GetAsInteger("Dexterity");
		lpData->Vit = this->m_GSDB.GetAsInteger("Vitality");
		lpData->Energy = this->m_GSDB.GetAsInteger("Energy");
		lpData->Life = this->m_GSDB.GetAsFloat("Life");
		lpData->Mana = this->m_GSDB.GetAsFloat("Mana");
		lpData->LevelLife = this->m_GSDB.GetAsFloat("LevelLife");
		lpData->LevelMana = this->m_GSDB.GetAsFloat("LevelMana");
		lpData->VitalityToLife = this->m_GSDB.GetAsFloat("VitalityToLife");
		lpData->EnergyToMana = this->m_GSDB.GetAsFloat("EnergyToMana");
		lpData->Leadership = this->m_GSDB.GetAsInteger("Leadership");
		lpData->GateNumber = this->m_GSDB.GetAsInteger("GateNumber");

		Count++;

		if ( Count >= DS_MAX_CLASSDEF )
		{
			break;
		}

		Ret = this->m_GSDB.Fetch();
	}

	pMsg.iCount = Count;
	this->m_GSDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
}

// ---------------------------------------------------------------------------------------------
// 0x04 create character
// ---------------------------------------------------------------------------------------------

// 140015320
void CDataServerProtocol::JGCharacterCreateRequest(int aIndex, SDHP_CREATECHAR * aRecv)
{
	SDHP_CREATECHARRESULT pResult;
	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x04, sizeof(pResult));

	char szAccountID[11] = { 0 };
	char szName[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountId, 10);
	memcpy(szName, aRecv->Name, 10);

	memcpy(pResult.AccountId, aRecv->AccountId, 10);
	pResult.ClassSkin = aRecv->ClassSkin;
	pResult.Number = aRecv->Number;

	if ( SpaceSyntexCheck(szName) == FALSE || QuoteSpaceSyntexCheck(szName) == FALSE || PercentSyntaxCheck(szName) == FALSE )
	{
		pResult.Result = 0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	char CharName[DS_MAX_CHARACTER_SLOT][11];
	memset(CharName, 0, sizeof(CharName));

	this->m_CharDB.ExecQuery("SELECT * FROM AccountCharacter WHERE Id='%s'", SQL_ESCAPE(szAccountID));
	this->m_CharDB.Fetch();

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		char szColumn[16];
		sprintf_s(szColumn, sizeof(szColumn), "GameID%d", i+1);
		this->m_CharDB.GetAsString(szColumn, CharName[i], 10);
	}

	this->m_CharDB.Close();

	this->m_CharDB.ExecQuery("SELECT CharacterCreateCountUsed FROM AccountCharacter WHERE Id='%s'", SQL_ESCAPE(szAccountID));
	this->m_CharDB.Fetch();
	int iCreateCountUsed = this->m_CharDB.GetAsInteger("CharacterCreateCountUsed");
	this->m_CharDB.Close();

	if ( iCreateCountUsed >= g_Config.CharacterCreateLimitPerDay )
	{
		pResult.Result = 0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	int iIndex;

	for ( iIndex = 0; iIndex < DS_MAX_CHARACTER_SLOT; iIndex++ )
	{
		if ( CharName[iIndex][0] == 0 )
		{
			break;
		}
	}

	if ( iIndex == DS_MAX_CHARACTER_SLOT )
	{
		pResult.Result = 2;
		g_Log.Add(LOG_MAIN, "[%s] cannot create character - no empty slot", szAccountID);
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	memcpy(pResult.Name, aRecv->Name, 10);
	pResult.Pos = (BYTE)iIndex;

	this->m_CharDB.ExecQuery("WZ_CreateCharacter '%s', '%s', '%d'", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), pResult.ClassSkin & 0xF0);
	this->m_CharDB.Fetch();
	pResult.Result = (BYTE)this->m_CharDB.GetResult(0);
	this->m_CharDB.Close();

	if ( pResult.Result == 1 )
	{
		this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET GameID%d='%s' WHERE Id='%s'", iIndex+1, SQL_ESCAPE(szName), SQL_ESCAPE(szAccountID));
		this->m_CharDB.Close();

		if ( aRecv->Level != 0 )
		{
			this->m_CharDB.ExecQuery("UPDATE Character SET cLevel = %d WHERE Name = '%s'", aRecv->Level, SQL_ESCAPE(szName));
			this->m_CharDB.Close();
		}

		if ( aRecv->StarterInventory != 0 )
		{
			this->m_CharDB.ExecQuery("UPDATE Character SET Class = %d, SIC = %d WHERE Name = '%s'", pResult.ClassSkin, aRecv->StarterInventory, SQL_ESCAPE(szName));
			this->m_CharDB.Close();
		}

		if ( this->m_CharDB.ExecQuery("SELECT cLevel FROM vCharacterPreview WHERE Name='%s'", SQL_ESCAPE(szName)) == TRUE && this->m_CharDB.Fetch() != SQL_NO_DATA )
		{
			pResult.Level = (WORD)this->m_CharDB.GetAsInteger("cLevel");
		}

		this->m_CharDB.Close();

		this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET CharacterCreateCountUsed = CharacterCreateCountUsed + 1, LastCreateDate = %I64d WHERE Id = '%s'", (INT64)_time64(NULL), SQL_ESCAPE(szAccountID));
		this->m_CharDB.Close();

		g_Log.Add(LOG_MAIN, "[%s] created character -> [%s]", szAccountID, szName);
	}

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
}

// ---------------------------------------------------------------------------------------------
// 0x05 delete character
// ---------------------------------------------------------------------------------------------

// 140015810
void CDataServerProtocol::JGCharDelRequest(int aIndex, SDHP_CHARDELETE * aRecv)
{
	SDHP_CHARDELETERESULT pResult;
	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x05, sizeof(pResult));

	pResult.Number = aRecv->Number;
	memcpy(pResult.AccountID, aRecv->AccountID, 10);
	pResult.Result = 1;

	char szAccountID[11] = { 0 };
	char szName[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);
	memcpy(szName, aRecv->Name, 10);

	if ( strlen(aRecv->AccountID) < 1 )
	{
		pResult.Result = 0;
	}

	if ( strlen(aRecv->Name) < 1 )
	{
		pResult.Result = 0;
	}

	this->m_CharDB.ExecQuery("SELECT * FROM Character WHERE Name='%s' AND AccountID='%s'", SQL_ESCAPE(szName), SQL_ESCAPE(szAccountID));

	if ( this->m_CharDB.Fetch() == SQL_NO_DATA )
	{
		g_Log.AddC(LOG_MAIN, DS_COLOR_RED, "[%s] Try to delete character that dont belong to him -> [%s]", szAccountID, szName);
		pResult.Result = 0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		this->m_CharDB.Close();
		return;
	}

	int iLevel = this->m_CharDB.GetAsInteger("cLevel");
	this->m_CharDB.Close();

	if ( iLevel >= g_Config.CharacterDeleteMaxLevel || pResult.Result != 1 )
	{
		pResult.Result = 0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_CharDB.ExecQuery("EXEC IGC_DeleteCharacter '%s'", SQL_ESCAPE(szName));
	this->m_CharDB.Fetch();
	int iQueryResult = this->m_CharDB.GetAsInteger("QueryResult");
	this->m_CharDB.Close();

	if ( iQueryResult != 1 )
	{
		pResult.Result = 0;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	char CharName[DS_MAX_CHARACTER_SLOT][11];
	char NewCharName[DS_MAX_CHARACTER_SLOT][11];
	memset(CharName, 0, sizeof(CharName));
	memset(NewCharName, 0, sizeof(NewCharName));

	this->m_CharDB.ExecQuery("SELECT * FROM AccountCharacter WHERE Id='%s'", SQL_ESCAPE(szAccountID));
	this->m_CharDB.Fetch();

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		char szColumn[16];
		sprintf_s(szColumn, sizeof(szColumn), "GameID%d", i+1);
		this->m_CharDB.GetAsString(szColumn, CharName[i], 10);
	}

	this->m_CharDB.Close();

	// the remaining characters are packed at the start of the list
	int iNewCount = 0;

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		if ( strlen(CharName[i]) != 0 && strcmp(CharName[i], szName) != 0 )
		{
			strncpy_s(NewCharName[iNewCount], sizeof(NewCharName[iNewCount]), CharName[i], 10);
			iNewCount++;
		}
	}

	char szQuery[512];
	char szTemp[64];
	sprintf_s(szQuery, sizeof(szQuery), "UPDATE AccountCharacter SET ");

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		if ( strlen(NewCharName[i]) == 0 )
		{
			sprintf_s(szTemp, sizeof(szTemp), "GameID%d = NULL", i+1);
		}
		else
		{
			sprintf_s(szTemp, sizeof(szTemp), "GameID%d = '%s'", i+1, SQL_ESCAPE(NewCharName[i]));
		}

		strcat_s(szTemp, sizeof(szTemp), (i == DS_MAX_CHARACTER_SLOT-1) ? " " : ", ");
		strcat_s(szQuery, sizeof(szQuery), szTemp);
	}

	sprintf_s(szTemp, sizeof(szTemp), "WHERE Id = '%s'", SQL_ESCAPE(szAccountID));
	strcat_s(szQuery, sizeof(szQuery), szTemp);

	this->m_CharDB.ExecQuery("%s", szQuery);
	this->m_CharDB.Close();

	g_Log.Add(LOG_MAIN, "[%s] deleted character -> [%s]", szAccountID, szName);

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
}

// ---------------------------------------------------------------------------------------------
// 0x06 character info
// ---------------------------------------------------------------------------------------------

// 140016030
void CDataServerProtocol::JGGetCharacterInfo(int aIndex, SDHP_DBCHARINFOREQUEST * aRecv)
{
	SDHP_DBCHAR_INFORESULT * lpResult = new SDHP_DBCHAR_INFORESULT;
	SDHP_DBCHAR_INFORESULT & pResult = *lpResult;
	memset(&pResult, 0, sizeof(pResult));
	PHeadSetW((LPBYTE)&pResult, 0x06, sizeof(pResult));

	char szAccountID[11] = { 0 };
	char szName[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);
	memcpy(szName, aRecv->Name, 10);

	memcpy(pResult.AccountID, aRecv->AccountID, 10);
	memcpy(pResult.Name, aRecv->Name, 10);
	pResult.Number = aRecv->Number;
	pResult.result = 0;

	char CharName[16][11];
	memset(CharName, 0, sizeof(CharName));

	this->m_CharDB.ExecQuery("SELECT * FROM AccountCharacter WHERE Id = '%s'", SQL_ESCAPE(szAccountID));

	if ( this->m_CharDB.Fetch() != SQL_NO_DATA )
	{
		for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
		{
			char szColumn[16];
			sprintf_s(szColumn, sizeof(szColumn), "GameID%d", i+1);
			this->m_CharDB.GetAsString(szColumn, CharName[i], 10);
		}
	}

	this->m_CharDB.Close();

	int iSlot;

	for ( iSlot = 0; iSlot < 16; iSlot++ )
	{
		if ( strcmp(CharName[iSlot], szName) == 0 )
		{
			break;
		}
	}

	if ( iSlot == 16 )
	{
		g_Log.AddC(LOG_MAIN, DS_COLOR_RED, "[ERROR] Char NOT EXIST (Name:%s),", szName);
		delete lpResult;
		return;
	}

	this->m_CharDB.ExecQuery("SELECT WarehouseExpansion FROM AccountCharacter WHERE Id = '%s'", SQL_ESCAPE(szAccountID));
	this->m_CharDB.Fetch();
	int iWarehouseExpansion = this->m_CharDB.GetAsInteger("WarehouseExpansion");
	this->m_CharDB.Close();

	if ( this->m_CharDB.ExecQuery("SELECT id, cLevel, mLevel, Class, LevelUpPoint, mlPoint, Experience, mlExperience, mlNextExp, Strength, Dexterity, Vitality, Energy, Money, Life, MaxLife, Mana, MaxMana, MapNumber, MapPosX, MapPosY, MapDir, PkCount, PkLevel, PkTime, CtlCode, Leadership, ChatLimitTime, RESETS, Married, MarryName, InventoryExpansion, WinDuels, LoseDuels, BlockChatTime, PenaltyMask, Ruud, OpenHuntingLog, StatCoin, StatGP, i4thSkillPoint, AddStrength, AddDexterity, AddVitality, AddEnergy, FruitAddPoint, FruitDecPoint, GrandResets, MonStat, PCR, LVLB, Age, CJL, SIC"
		", WingCoreType, WingCoreLevel, GiantMountType, GiantMountWear"
		", AddLeadership"
		", LastFreePotionUseTime"
		" FROM Character WHERE Name = '%s' AND AccountID = '%s'", SQL_ESCAPE(szName), SQL_ESCAPE(szAccountID)) == FALSE
		|| this->m_CharDB.Fetch() == SQL_NO_DATA )
	{
		this->m_CharDB.Close();
		delete lpResult;
		return;
	}

	int iCharacterID = this->m_CharDB.GetAsInteger("id");
	pResult.Level = (short)this->m_CharDB.GetAsInteger("cLevel");
	pResult.mLevel = (short)this->m_CharDB.GetAsInteger("mLevel");
	pResult.Class = (BYTE)this->m_CharDB.GetAsInteger("Class");
	pResult.LevelUpPoint = this->m_CharDB.GetAsInteger("LevelUpPoint");
	pResult.mlPoint = this->m_CharDB.GetAsInteger("mlPoint");
	pResult.Exp = this->m_CharDB.GetAsInteger64("Experience");
	pResult.mlExp = this->m_CharDB.GetAsInteger64("mlExperience");
	pResult.mlNextExp = this->m_CharDB.GetAsInteger64("mlNextExp");
	pResult.Str = (WORD)this->m_CharDB.GetAsInteger("Strength");
	pResult.Dex = (WORD)this->m_CharDB.GetAsInteger("Dexterity");
	pResult.Vit = (WORD)this->m_CharDB.GetAsInteger("Vitality");
	pResult.Energy = (WORD)this->m_CharDB.GetAsInteger("Energy");
	pResult.Money = this->m_CharDB.GetAsInteger("Money");
	pResult.Life = (DWORD)(INT64)this->m_CharDB.GetAsFloat("Life");
	pResult.MaxLife = (DWORD)(INT64)this->m_CharDB.GetAsFloat("MaxLife");
	pResult.Mana = (DWORD)(INT64)this->m_CharDB.GetAsFloat("Mana");
	pResult.MaxMana = (DWORD)(INT64)this->m_CharDB.GetAsFloat("MaxMana");
	pResult.MapNumber = (BYTE)this->m_CharDB.GetAsInteger("MapNumber");
	pResult.MapX = (BYTE)this->m_CharDB.GetAsInteger("MapPosX");
	pResult.MapY = (BYTE)this->m_CharDB.GetAsInteger("MapPosY");
	pResult.Dir = (BYTE)this->m_CharDB.GetAsInteger("MapDir");
	pResult.PkCount = this->m_CharDB.GetAsInteger("PkCount");
	pResult.PkLevel = this->m_CharDB.GetAsInteger("PkLevel");
	pResult.PkTime = this->m_CharDB.GetAsInteger("PkTime");
	pResult.CtlCode = (BYTE)this->m_CharDB.GetAsInteger("CtlCode");
	pResult.Leadership = (WORD)this->m_CharDB.GetAsInteger("Leadership");
	pResult.ChatLitmitTime = (WORD)this->m_CharDB.GetAsInteger("ChatLimitTime");
	pResult.resets = this->m_CharDB.GetAsInteger("RESETS");
	pResult.InventoryExpansion = (char)this->m_CharDB.GetAsInteger("InventoryExpansion");
	pResult.WarehouseExpansion = (char)iWarehouseExpansion;
	pResult.WinDuels = this->m_CharDB.GetAsInteger("WinDuels");
	pResult.LoseDuels = this->m_CharDB.GetAsInteger("LoseDuels");
	pResult.ChatBlockTime = this->m_CharDB.GetAsInteger64("BlockChatTime");
	pResult.PenaltyMask = this->m_CharDB.GetAsInteger("PenaltyMask");
	pResult.Married = (char)this->m_CharDB.GetAsInteger("Married");
	pResult.Ruud = this->m_CharDB.GetAsInteger("Ruud");
	pResult.OpenHuntingLog = (this->m_CharDB.GetAsInteger("OpenHuntingLog") != 0);
	pResult.StatCoin = this->m_CharDB.GetAsInteger("StatCoin");
	pResult.StatGP = this->m_CharDB.GetAsInteger("StatGP");
	pResult.i4thSkillPoint = this->m_CharDB.GetAsInteger("i4thSkillPoint");
	pResult.AddStrength = (WORD)this->m_CharDB.GetAsInteger("AddStrength");
	pResult.AddDexterity = (WORD)this->m_CharDB.GetAsInteger("AddDexterity");
	pResult.AddVitality = (WORD)this->m_CharDB.GetAsInteger("AddVitality");
	pResult.AddEnergy = (WORD)this->m_CharDB.GetAsInteger("AddEnergy");
	pResult.FruitAddPoint = this->m_CharDB.GetAsInteger("FruitAddPoint");
	pResult.FruitDecPoint = this->m_CharDB.GetAsInteger("FruitDecPoint");
	pResult.GrandResets = this->m_CharDB.GetAsInteger("GrandResets");
	pResult.DbNumber = iCharacterID;
	pResult.MonStat = this->m_CharDB.GetAsInteger("MonStat");
	pResult.PCR = this->m_CharDB.GetAsInteger("PCR");
	pResult.LVLB = this->m_CharDB.GetAsInteger("LVLB");
	pResult.Age = this->m_CharDB.GetAsInteger("Age");
	pResult.CJL = this->m_CharDB.GetAsInteger("CJL");
	pResult.StarterInventory = (this->m_CharDB.GetAsInteger("SIC") != 0);
	pResult.WingCoreType = (BYTE)this->m_CharDB.GetAsInteger("WingCoreType");
	pResult.WingCoreLevel = (BYTE)this->m_CharDB.GetAsInteger("WingCoreLevel");
	pResult.GiantMountType = (BYTE)this->m_CharDB.GetAsInteger("GiantMountType");
	pResult.GiantMountWear = (BYTE)this->m_CharDB.GetAsInteger("GiantMountWear");
	pResult.AddLeadership = (WORD)this->m_CharDB.GetAsInteger("AddLeadership");
	pResult.LastFreePotionUseTime = (INT64)(DWORD)this->m_CharDB.GetAsInteger("LastFreePotionUseTime");	// 32 bit read in the dump
	this->m_CharDB.GetAsString("MarryName", pResult.MarryName, 10);
	this->m_CharDB.Close();

	char szQuery[256];

	// inventory: missing bytes 0xFF
	wsprintf(szQuery, "SELECT Inventory from Character where Name='%s'", SQL_ESCAPE(szName));
	int ret = this->m_CharDB.GetAsBinary(szQuery, pResult.dbInventory, sizeof(pResult.dbInventory));

	if ( ret <= 0 )
	{
		memset(pResult.dbInventory, -1, sizeof(pResult.dbInventory));
	}
	else if ( ret < sizeof(pResult.dbInventory) )
	{
		memset(&pResult.dbInventory[ret], -1, sizeof(pResult.dbInventory) - ret);
	}

	// magic list: missing entries {FF FF 00 FF FF}
	wsprintf(szQuery, "SELECT MagicList from Character where Name='%s'", SQL_ESCAPE(szName));
	ret = this->m_CharDB.GetAsBinary(szQuery, pResult.dbMagicList, sizeof(pResult.dbMagicList));

	int iStart = (ret <= 0) ? 0 : (ret - (ret % 5));

	for ( int i = iStart; i < sizeof(pResult.dbMagicList); i += 5 )
	{
		pResult.dbMagicList[i+0] = 0xFF;
		pResult.dbMagicList[i+1] = 0xFF;
		pResult.dbMagicList[i+2] = 0x00;
		pResult.dbMagicList[i+3] = 0xFF;
		pResult.dbMagicList[i+4] = 0xFF;
	}

	// quest: missing bytes 0xFF
	wsprintf(szQuery, "SELECT Quest from Character where Name='%s'", SQL_ESCAPE(szName));
	ret = this->m_CharDB.GetAsBinary(szQuery, pResult.dbQuest, sizeof(pResult.dbQuest));

	if ( ret <= 0 )
	{
		memset(pResult.dbQuest, -1, sizeof(pResult.dbQuest));
	}
	else if ( ret < sizeof(pResult.dbQuest) )
	{
		memset(&pResult.dbQuest[ret], -1, sizeof(pResult.dbQuest) - ret);
	}

	// GM system: no GM -> GmCode 0, GmExpDays 0 and CtlCode 0
	this->m_CharDB.ExecQuery("SELECT AuthorityMask, DATEDIFF(DAY, GETDATE(), Expiry) AS ExpirationTime FROM T_GMSystem WHERE Name='%s'", SQL_ESCAPE(szName));

	int iExpirationTime = 0;

	if ( this->m_CharDB.Fetch() != SQL_NO_DATA && (iExpirationTime = this->m_CharDB.GetAsInteger("ExpirationTime")) > 0 )
	{
		pResult.GmCode = this->m_CharDB.GetAsInteger("AuthorityMask");
		pResult.GmExpDays = (WORD)iExpirationTime;
	}
	else
	{
		pResult.GmCode = 0;
		pResult.GmExpDays = 0;
		pResult.CtlCode = 0;
	}

	this->m_CharDB.Close();

	pResult.result = 1;

	this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET GameIDC='%s' WHERE Id='%s'", SQL_ESCAPE(szName), SQL_ESCAPE(szAccountID));
	this->m_WareUserData.AddUserData(szAccountID);

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult), __FUNCTION__);

	this->GDGrandResetRewardLoad(aIndex, iCharacterID, aRecv->Number);	// 140026620 (DS-A2)
	this->GDPkClearCooldownLoad(aIndex, iCharacterID, aRecv->Number);	// 140026A20 (DS-A2)
	this->GDValueLimitLoad(aIndex, aRecv->Number, iCharacterID);		// 140026C50 (DS-A2)
	EGQuestSystemLoad(aIndex, aRecv->Number, iCharacterID);			// 140027950 (DS-B)
	this->GDStatsSystemLoad(aIndex, szName, aRecv->Number);			// 14002B230 (DS-A2)

	// S22 IGC.DataServer_dump.exe sub_140016030, OptionData block140016EB3..1400170C1.
	// Keep the requested identity on missing rows: the SDK GS validates Name before applying defaults.
	// Query/fetch/binary failures omit only this reply; the remaining character-load sends still continue.
	// Local completion: preserve seven main-native preferences through the paired56/64-byte GS/DS contract.
	if (pResult.result == 1)
	{
		SDHP_SKILLKEYDATA_SEND pSkillKeyData{};
		// Empty skill slots are 0xFF, the magic list's empty marker. A zero buffer points every QWER slot at magic position 0,
		// so the first skill the character gets shows in all slots before it was ever chosen.
		memset(pSkillKeyData.SkillKeyBuffer, 0xFF, sizeof(pSkillKeyData.SkillKeyBuffer));
		PHeadSetB((LPBYTE)&pSkillKeyData, 0x60, sizeof(pSkillKeyData));
		pSkillKeyData.aIndex = aRecv->Number;
		memcpy(pSkillKeyData.Name, szName, 10);
		pSkillKeyData.SwitchModeTime = 10;
		pSkillKeyData.ScreenRefreshTime = 3;
		const BYTE btDefaultMenuOrder[5] = {0, 10, 11, 8, 1};
		memcpy(pSkillKeyData.MenuOrder, btDefaultMenuOrder, sizeof(pSkillKeyData.MenuOrder));

		bool bSendOptionData = false;

		if (this->m_OptionDataDB.ExecQuery("SELECT * FROM OptionData WHERE Name='%s'", SQL_ESCAPE(szName)) == FALSE)
		{
			this->m_OptionDataDB.Close();
		}
		else
		{
			SQLRETURN sqlResult = this->m_OptionDataDB.Fetch();

			if (sqlResult == SQL_SUCCESS || sqlResult == SQL_SUCCESS_WITH_INFO)
			{
				pSkillKeyData.GameOption = (BYTE)this->m_OptionDataDB.GetAsInteger("GameOption");
				pSkillKeyData.QkeyDefine = (BYTE)this->m_OptionDataDB.GetAsInteger("Qkey");
				pSkillKeyData.WkeyDefine = (BYTE)this->m_OptionDataDB.GetAsInteger("Wkey");
				pSkillKeyData.EkeyDefine = (BYTE)this->m_OptionDataDB.GetAsInteger("Ekey");
				pSkillKeyData.RkeyDefine = (BYTE)this->m_OptionDataDB.GetAsInteger("Rkey");
				pSkillKeyData.ChatWindow = (BYTE)this->m_OptionDataDB.GetAsInteger("ChatWindow");
				pSkillKeyData.QWERLevelDefine = this->m_OptionDataDB.GetAsInteger("QWERLevel");
				pSkillKeyData.EnableTransformMode = (BYTE)this->m_OptionDataDB.GetAsInteger("EnableChangeMode");
				pSkillKeyData.PlayGuideLv = (WORD)this->m_OptionDataDB.GetAsInteger("PlayGuideLv");
				pSkillKeyData.PlayGuideCK = (BYTE)this->m_OptionDataDB.GetAsInteger("PlayGuideCK");
				pSkillKeyData.SwitchModeTime = (BYTE)this->m_OptionDataDB.GetAsInteger("SwitchModeTime");
				pSkillKeyData.ScreenRefreshTime = (BYTE)this->m_OptionDataDB.GetAsInteger("ScreenRefreshTime");
				this->m_OptionDataDB.Close();

				BYTE btSkillKey[DS_SKILLKEY_SIZE];
				memset(btSkillKey, 0xFF, sizeof(btSkillKey));
				wsprintf(szQuery, "SELECT SkillKey from OptionData where Name='%s'", SQL_ESCAPE(szName));
				int iSkillKeySize = this->m_OptionDataDB.GetAsBinary(szQuery, btSkillKey, sizeof(btSkillKey));

				if (iSkillKeySize == 0 || iSkillKeySize == sizeof(btSkillKey))
				{
					memcpy(pSkillKeyData.SkillKeyBuffer, btSkillKey, sizeof(btSkillKey));

					BYTE btMenuOrder[5];
					memcpy(btMenuOrder, btDefaultMenuOrder, sizeof(btMenuOrder));
					wsprintf(szQuery, "SELECT MenuOrder from OptionData where Name='%s'", SQL_ESCAPE(szName));
					int iMenuOrderSize = this->m_OptionDataDB.GetAsBinary(szQuery, btMenuOrder, sizeof(btMenuOrder));

					if (iMenuOrderSize == 0 || iMenuOrderSize == sizeof(btMenuOrder))
					{
						memcpy(pSkillKeyData.MenuOrder, btMenuOrder, sizeof(btMenuOrder));
						bSendOptionData = true;
					}
					else
					{
						this->m_OptionDataDB.Close();
					}
				}
				else
				{
					this->m_OptionDataDB.Close();
				}
			}
			else
			{
				this->m_OptionDataDB.Close();

				if (sqlResult == SQL_NO_DATA)
				{
					// A character with no saved settings yet gets the main's own default option bits (0x1D, the value the main
					// saves the first time the option window is touched). A zero byte turns every option off, the name
					// display included, so a new character saw no names until its options were saved once.
					pSkillKeyData.GameOption = 0x1D;
					bSendOptionData = true;
				}
				else
				{
					g_Log.Add(LOG_MAIN, "[OptionData] Failed to fetch settings for %s (Result:%d)", szName, sqlResult);
				}
			}
		}

		if (bSendOptionData == true)
		{
			DataSend(aIndex, (LPBYTE)&pSkillKeyData, sizeof(pSkillKeyData), __FUNCTION__);
		}
	}

	// The dump sends this block only when the IGC license reports the feature 0x28 (g_AuthData 14000EA50, virtualized,
	// not ported). The save side (E9:10 / E9:11 / E9:12) is never gated, so the options are always loaded and sent:
	// otherwise the options saved by the GameServer would never come back.
	std::vector<UINT64> vSerials;
	CDataServerProtocol::GetItemSerialList(pResult.dbInventory, sizeof(pResult.dbInventory), vSerials);

	if ( vSerials.empty() == false )
	{
		std::vector<EXTENDED_ITEM_OPTION_DS> vOptions;
		this->ExtendedItemOptionLoad(vSerials, vOptions);
		this->ExtendedItemOptionSend(aIndex, aRecv->Number, vOptions, 0);
		g_Log.Add(LOG_MAIN, "[ExtendedOpt] %d options retrieved", (int)vOptions.size());
	}

	delete lpResult;
}

// ---------------------------------------------------------------------------------------------
// 0x07 save character / 0x11 save inventory
// ---------------------------------------------------------------------------------------------

// 140017270
void CDataServerProtocol::GJSetCharacterInfo(int aIndex, SDHP_DBCHAR_INFOSAVE * aRecv)
{
	char szName[11] = { 0 };
	memcpy(szName, aRecv->Name, 10);

	char szQuery[2048];
	char szTemp[256];

	sprintf_s(szQuery, sizeof(szQuery), "UPDATE Character SET cLevel=%d, mLevel=%d, Class=%d,LevelUpPoint=%d, mlPoint=%d, Experience=%I64d, mlExperience=%I64d, mlNextExp=%I64d, Strength=%d, Dexterity=%d, Vitality=%d, Energy=%d, Money=%d, Life=%f, MaxLife=%f, Mana=%f, MaxMana=%f, MapNumber=%d, MapPosX=%d, MapPosY=%d, MapDir=%d, PkCount=%d, PkLevel=%d, PkTime=%d, Leadership=%d, ChatLimitTime=%d, RESETS = %d, Married = %d, MarryName = '%s', WinDuels=%d, LoseDuels=%d, BlockChatTime=%I64d, PenaltyMask=%d, Ruud=%d, OpenHuntingLog=%d, StatGP=%d, StatCoin=%d, i4thSkillPoint=%d, AddStrength=%d, AddDexterity=%d, AddVitality=%d, AddEnergy=%d, FruitAddPoint=%d, FruitDecPoint=%d, GrandResets=%d, MonStat=%d, Age=%d, CJL=%d, SIC=%d",
		aRecv->Level, aRecv->mLevel, aRecv->Class, aRecv->LevelUpPoint, aRecv->mlPoint, aRecv->Exp, aRecv->mlExp, aRecv->mlNextExp,
		aRecv->Str, aRecv->Dex, aRecv->Vit, aRecv->Energy, aRecv->Money,
		(double)(float)aRecv->Life, (double)(float)aRecv->MaxLife, (double)(float)aRecv->Mana, (double)(float)aRecv->MaxMana,
		aRecv->MapNumber, aRecv->MapX, aRecv->MapY, aRecv->Dir, aRecv->PkCount, aRecv->PkLevel, aRecv->PkTime,
		aRecv->Leadership, aRecv->ChatLitmitTime, aRecv->resets, aRecv->Married, SQL_ESCAPE(aRecv->MarryName),
		aRecv->WinDuels, aRecv->LoseDuels, aRecv->ChatBlockTime, aRecv->PenaltyMask, aRecv->Ruud, aRecv->OpenHuntingLog,
		aRecv->StatGP, aRecv->StatCoin, aRecv->i4thSkillPoint, aRecv->AddStrength, aRecv->AddDexterity, aRecv->AddVitality, aRecv->AddEnergy,
		aRecv->FruitAddPoint, aRecv->FruitDecPoint, aRecv->GrandResets, aRecv->MonStat, aRecv->Age, aRecv->CJL, aRecv->StarterInventory);

	sprintf_s(szTemp, sizeof(szTemp), ", WingCoreType=%d, WingCoreLevel=%d, GiantMountType=%d, GiantMountWear=%d",
		aRecv->WingCoreType, aRecv->WingCoreLevel, aRecv->GiantMountType, aRecv->GiantMountWear);
	strcat_s(szQuery, sizeof(szQuery), szTemp);

	sprintf_s(szTemp, sizeof(szTemp), ", AddLeadership=%d", aRecv->AddLeadership);
	strcat_s(szQuery, sizeof(szQuery), szTemp);

	sprintf_s(szTemp, sizeof(szTemp), ", LastFreePotionUseTime=%I64d", aRecv->LastFreePotionUseTime);
	strcat_s(szQuery, sizeof(szQuery), szTemp);

	sprintf_s(szTemp, sizeof(szTemp), " WHERE Name = '%s'", SQL_ESCAPE(aRecv->Name));
	strcat_s(szQuery, sizeof(szQuery), szTemp);

	this->m_CharDB.ExecQuery("%s", szQuery);

	wsprintf(szTemp, "UPDATE Character SET Inventory=? WHERE Name='%s'", SQL_ESCAPE(szName));
	this->m_CharDB.SetAsBinary(szTemp, aRecv->dbInventory, sizeof(aRecv->dbInventory));

	wsprintf(szTemp, "UPDATE Character SET MagicList=? WHERE Name='%s'", SQL_ESCAPE(szName));
	this->m_CharDB.SetAsBinary(szTemp, aRecv->dbMagicList, sizeof(aRecv->dbMagicList));

	wsprintf(szTemp, "UPDATE Character SET Quest=? WHERE Name='%s'", SQL_ESCAPE(szName));
	this->m_CharDB.SetAsBinary(szTemp, aRecv->dbQuest, sizeof(aRecv->dbQuest));

	if ( aRecv->CharInfoSave == 1 )
	{
		this->m_CharDB.ExecQuery("INSERT INTO T_CurCharName (Name) VALUES('%s')", SQL_ESCAPE(szName));
		this->m_CharDB.Close();
	}
}

// 1400177C0
void CDataServerProtocol::GDUserItemSave(int aIndex, SDHP_DBCHAR_ITEMSAVE * aRecv)
{
	char szName[11] = { 0 };
	memcpy(szName, aRecv->Name, 10);

	char szQuery[128];
	wsprintf(szQuery, "UPDATE Character SET Inventory=? WHERE Name='%s'", SQL_ESCAPE(szName));
	this->m_CharDB.SetAsBinary(szQuery, aRecv->dbInventory, sizeof(aRecv->dbInventory));
}

// ---------------------------------------------------------------------------------------------
// 0x10 character slot order
// ---------------------------------------------------------------------------------------------

// 140015DD0
void CDataServerProtocol::GDReqCharacterSlotOrder(int aIndex, SDHP_CHARACTER_SLOT_ORDER * aRecv)
{
	char szAccountID[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);

	char CharName[DS_MAX_CHARACTER_SLOT][11];
	memset(CharName, 0, sizeof(CharName));

	this->m_CharDB.ExecQuery("SELECT * FROM AccountCharacter WHERE Id='%s'", SQL_ESCAPE(szAccountID));
	this->m_CharDB.Fetch();

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		char szColumn[16];
		sprintf_s(szColumn, sizeof(szColumn), "GameID%d", i+1);
		this->m_CharDB.GetAsString(szColumn, CharName[i], 10);
	}

	this->m_CharDB.Close();

	for ( int i = 0; i < DS_MAX_CHARACTER_SLOT; i++ )
	{
		BYTE btSlot = aRecv->btSlot[i];

		if ( btSlot == 0xFF || strlen(CharName[i]) == 0 || btSlot >= DS_MAX_CHARACTER_SLOT )
		{
			break;
		}

		this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET GameID%d='%s' WHERE Id='%s'", i+1, SQL_ESCAPE(CharName[btSlot]), SQL_ESCAPE(szAccountID));
	}
}

// ---------------------------------------------------------------------------------------------
// 0x4C mine system
// ---------------------------------------------------------------------------------------------

// 1400212D0
void CDataServerProtocol::GDReqMineModifyUPTUserInfo(int aIndex, SDHP_REQ_MINESYSTEM_UPT_USERINFO * aRecv)
{
	if ( aRecv->byRequestType == 0 )
	{
		this->m_MineDB.ExecQuery("EXEC IGC_MineSystem_Insert_UPTUserInfo '%s', %d, %d", SQL_ESCAPE(aRecv->szCharName), aRecv->wTwinkleType, aRecv->iCurrentStage);
		this->m_MineDB.Fetch();
		this->m_MineDB.Close();
	}
	else if ( aRecv->byRequestType == 1 )
	{
		this->m_MineDB.ExecQuery("EXEC IGC_MineSystem_Delete_UPTUserInfo '%s'", SQL_ESCAPE(aRecv->szCharName));
		this->m_MineDB.Fetch();
		this->m_MineDB.Close();
	}

	SDHP_ANS_MINESYSTEM_UPT_USERINFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4C, 0x00, sizeof(pMsg));
	pMsg.wUserIndex = aRecv->wUserIndex;
	pMsg.byRequestType = aRecv->byRequestType;
	pMsg.Result = 1;

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
}

// 140021390
void CDataServerProtocol::GDReqMineCheckIsUPTWhenUserConnect(int aIndex, SDHP_REQ_LOAD_MINESYSTEM_UPT_USERINFO * aRecv)
{
	SDHP_ANS_LOAD_MINESYSTEM_UPT_USERINFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4C, 0x01, sizeof(pMsg));

	this->m_MineDB.ExecQuery("EXEC IGC_MineSystem_Select_UPTUserInfo '%s'", SQL_ESCAPE(aRecv->szCharName));

	if ( this->m_MineDB.Fetch() == SQL_NO_DATA )
	{
		pMsg.byResult = 0;
	}
	else
	{
		pMsg.byResult = 1;
		this->m_MineDB.GetAsString("CharacterName", pMsg.szCharName, sizeof(pMsg.szCharName));
		pMsg.wTwinkleType = (WORD)this->m_MineDB.GetAsInteger("TwinkleType");
		pMsg.iCurrentStage = this->m_MineDB.GetAsInteger("CurrentStage");
	}

	this->m_MineDB.Close();

	pMsg.wUserIndex = aRecv->wUserIndex;
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
}

// ---------------------------------------------------------------------------------------------
// 0x52 item serial, 0x56 / 0x57 pet items
// ---------------------------------------------------------------------------------------------

// 140017A10
void CDataServerProtocol::ItemSerialCreateRecv(int aIndex, SDHP_ITEMCREATE * aRecv)
{
	SDHP_ITEMCREATERECV pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSetW((LPBYTE)&pMsg, 0x52, sizeof(pMsg));
	pMsg.aIndex = aRecv->aIndex;
	pMsg.MapNumber = aRecv->MapNumber;
	pMsg.x = aRecv->x;
	pMsg.y = aRecv->y;
	pMsg.Type = aRecv->Type;
	pMsg.Level = aRecv->Level;
	pMsg.Dur = aRecv->Dur;
	pMsg.Op1 = aRecv->Op1;
	pMsg.Op2 = aRecv->Op2;
	pMsg.Op3 = aRecv->Op3;
	pMsg.lootindex = aRecv->lootindex;
	pMsg.NewOption = aRecv->NewOption;
	pMsg.SetOption = aRecv->SetOption;
	pMsg.unk1E = aRecv->unk1E;
	pMsg.lDuration = aRecv->lDuration;
	memcpy(pMsg.SocketOption, aRecv->SocketOption, sizeof(pMsg.SocketOption));
	pMsg.MainAttribute = aRecv->MainAttribute;
	memcpy(pMsg.OptSlot, aRecv->OptSlot, sizeof(pMsg.OptSlot));
	pMsg.unk31 = aRecv->unk31;
	pMsg.unk32 = aRecv->unk32;
	pMsg.unk34 = aRecv->unk34;
	pMsg.unk36 = aRecv->unk36;
	pMsg.unk3A = aRecv->unk3A;
	pMsg.PetItem = aRecv->PetItem;
	pMsg.iDropID = aRecv->iDropID;
	memcpy(pMsg.ExtData, aRecv->ExtData, sizeof(pMsg.ExtData));
	pMsg.ExtFlag = aRecv->ExtFlag;
	pMsg.ExtSerial = aRecv->ExtSerial;

	pMsg.m_Number = g_ItemSerial.GenerateSerial();

	if ( aRecv->PetItem == 1 )
	{
		this->m_PetDB.ExecQuery("INSERT INTO T_PetItem_Info (ItemSerial, Pet_Level, Pet_Exp) VALUES (%I64d, %d, %I64d)", pMsg.m_Number, 1, (INT64)0);
		this->m_PetDB.Close();
	}

	if ( aRecv->ExtFlag != 0 )
	{
		this->ExtendedItemOptionChangeSerial(aRecv->ExtSerial, pMsg.m_Number);	// 14002D980 (DS-A2)
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
}

// 140017CA0
void CDataServerProtocol::DGRecvPetItemInfo(int aIndex, SDHP_REQUEST_PETITEM_INFO * aRecv)
{
	BYTE SendData[8192];
	memset(SendData, 0, sizeof(SendData));

	SDHP_RECV_PETITEM_INFO * lpMsg = (SDHP_RECV_PETITEM_INFO *)SendData;
	Recv_PetItem_Info * lpInfo = (Recv_PetItem_Info *)(SendData + sizeof(SDHP_RECV_PETITEM_INFO));
	Request_PetItem_Info * lpRequest = (Request_PetItem_Info *)((LPBYTE)aRecv + sizeof(SDHP_REQUEST_PETITEM_INFO));

	BYTE btCount = 0;

	if ( aRecv->ServerType == 0 )
	{
		for ( int i = 0; i < aRecv->nCount; i++ )
		{
			this->m_PetDB.ExecQuery("SELECT Pet_Level, Pet_Exp FROM T_PetItem_Info WHERE ItemSerial=%I64d", lpRequest[i].nSerial);

			if ( this->m_PetDB.Fetch() == SQL_NO_DATA )
			{
				this->m_PetDB.Close();
				this->m_PetDB.ExecQuery("INSERT INTO T_PetItem_Info (ItemSerial, Pet_Level, Pet_Exp) VALUES (%I64d, %d, %I64d)", lpRequest[i].nSerial, 1, (INT64)0);
				this->m_PetDB.Close();
				this->m_PetDB.ExecQuery("SELECT Pet_Level, Pet_Exp FROM T_PetItem_Info WHERE ItemSerial=%I64d", lpRequest[i].nSerial);
				this->m_PetDB.Fetch();
			}

			lpInfo[btCount].Level = (BYTE)this->m_PetDB.GetAsInteger("Pet_Level");
			lpInfo[btCount].Exp = this->m_PetDB.GetAsInteger64("Pet_Exp");
			lpInfo[btCount].nPos = lpRequest[i].nPos;
			lpInfo[btCount].nSerial = lpRequest[i].nSerial;
			this->m_PetDB.Close();

			btCount++;
		}
	}
	else
	{
		for ( int i = 0; i < aRecv->nCount; i++ )
		{
			// the dump reads the columns right after the procedure without a Fetch (stale bound data); here the row is
			// fetched first and a pet without a row is sent as level 0 / exp 0
			lpInfo[btCount].Level = 0;
			lpInfo[btCount].Exp = 0;

			if ( this->m_PetDB.ExecQuery("EXEC IGC_BattleCore_PetInfoLoad %I64d, %d", lpRequest[i].nSerial, aRecv->ServerCode) == TRUE )
			{
				SQLRETURN sqlRet = this->m_PetDB.Fetch();

				if ( sqlRet == SQL_SUCCESS || sqlRet == SQL_SUCCESS_WITH_INFO )
				{
					lpInfo[btCount].Level = (BYTE)this->m_PetDB.GetAsInteger("Pet_Level");
					lpInfo[btCount].Exp = this->m_PetDB.GetAsInteger64("Pet_Exp");
				}
			}

			lpInfo[btCount].nPos = lpRequest[i].nPos;
			lpInfo[btCount].nSerial = lpRequest[i].nSerial;
			this->m_PetDB.Close();

			btCount++;
		}
	}

	int iSize = sizeof(SDHP_RECV_PETITEM_INFO) + btCount * sizeof(Recv_PetItem_Info);
	PHeadSetW(SendData, 0x56, iSize);
	memcpy(lpMsg->AccountID, aRecv->AccountID, sizeof(lpMsg->AccountID));
	lpMsg->Number = aRecv->Number;
	lpMsg->unk0E = 0;
	lpMsg->unk10 = aRecv->unk10;
	lpMsg->InvenType = aRecv->InvenType;
	lpMsg->nCount = btCount;

	DataSend(aIndex, SendData, iSize, __FUNCTION__);
}

// 140017F40
void CDataServerProtocol::GDSavePetItemInfo(int aIndex, SDHP_SAVE_PETITEM_INFO * aRecv)
{
	Save_PetItem_Info * lpInfo = (Save_PetItem_Info *)((LPBYTE)aRecv + sizeof(SDHP_SAVE_PETITEM_INFO));

	for ( int i = 0; i < aRecv->nCount; i++ )
	{
		if ( aRecv->ServerType == 0 )
		{
			this->m_PetDB.ExecQuery("UPDATE T_PetItem_Info SET Pet_Level=%d, Pet_Exp=%I64d WHERE ItemSerial=%I64d", lpInfo[i].Level, lpInfo[i].Exp, lpInfo[i].nSerial);
		}
		else
		{
			this->m_PetDB.ExecQuery("EXEC IGC_BattleCore_PetInfoSave %d, %I64d, %I64d, %d", lpInfo[i].Level, lpInfo[i].Exp, lpInfo[i].nSerial, aRecv->ServerCode);
		}

		this->m_PetDB.Close();
	}
}

// ---------------------------------------------------------------------------------------------
// 0x60 option data
// ---------------------------------------------------------------------------------------------

// 140018030
// S22 IGC.DataServer_dump.exe sub_140018030; signed WORD SQL arguments at1400180B0/14001812E.
// Preserve SMALLINT bit patterns; reject failed lookup/scalar writes before updating the binary settings.
void CDataServerProtocol::DGOptionDataRecv(int aIndex, SDHP_SKILLKEYDATA* lpMsg)
{
	if (lpMsg->h.c != 0xC1 || lpMsg->h.headcode != 0x60 || lpMsg->h.size < sizeof(*lpMsg))
	{
		return;
	}

	char szName[11]{};
	memcpy(szName, lpMsg->Name, 10);

	if (this->m_OptionDataDB.ExecQuery("SELECT Name FROM OptionData WHERE Name='%s'", SQL_ESCAPE(szName)) == FALSE)
	{
		this->m_OptionDataDB.Close();
		return;
	}

	SQLRETURN sqlResult = this->m_OptionDataDB.Fetch();
	this->m_OptionDataDB.Close();

	if (sqlResult == SQL_NO_DATA)
	{
		if (this->m_OptionDataDB.ExecQuery("INSERT INTO OptionData (Name, GameOption, Qkey, Wkey, Ekey, ChatWindow, Rkey, QWERLevel, EnableChangeMode, PlayGuideLv, PlayGuideCK, SwitchModeTime, ScreenRefreshTime) VALUES ('%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)",
				SQL_ESCAPE(szName), lpMsg->GameOption, lpMsg->QkeyDefine, lpMsg->WkeyDefine, lpMsg->EkeyDefine, lpMsg->ChatWindow, lpMsg->RkeyDefine,
				lpMsg->QWERLevelDefine, lpMsg->EnableTransformMode, lpMsg->PlayGuideLv, lpMsg->PlayGuideCK, lpMsg->SwitchModeTime, lpMsg->ScreenRefreshTime) == FALSE)
		{
			this->m_OptionDataDB.Close();
			return;
		}
	}
	else if (sqlResult == SQL_SUCCESS || sqlResult == SQL_SUCCESS_WITH_INFO)
	{
		if (this->m_OptionDataDB.ExecQuery("UPDATE OptionData SET GameOption=%d, Qkey=%d, Wkey=%d, Ekey=%d, ChatWindow=%d, Rkey=%d, QWERLevel=%d, EnableChangeMode=%d, PlayGuideLv=%d, PlayGuideCK=%d, SwitchModeTime=%d, ScreenRefreshTime=%d WHERE Name='%s'",
				lpMsg->GameOption, lpMsg->QkeyDefine, lpMsg->WkeyDefine, lpMsg->EkeyDefine, lpMsg->ChatWindow, lpMsg->RkeyDefine,
				lpMsg->QWERLevelDefine, lpMsg->EnableTransformMode, lpMsg->PlayGuideLv, lpMsg->PlayGuideCK, lpMsg->SwitchModeTime, lpMsg->ScreenRefreshTime, SQL_ESCAPE(szName)) == FALSE)
		{
			this->m_OptionDataDB.Close();
			return;
		}
	}
	else
	{
		g_Log.Add(LOG_MAIN, "[OptionData] Failed to fetch settings before save for %s (Result:%d)", szName, sqlResult);
		return;
	}

	char szQuery[128];
	wsprintf(szQuery, "UPDATE OptionData SET SkillKey=? where Name='%s'", SQL_ESCAPE(szName));
	this->m_OptionDataDB.SetAsBinary(szQuery, lpMsg->SkillKeyBuffer, sizeof(lpMsg->SkillKeyBuffer));

	wsprintf(szQuery, "UPDATE OptionData SET MenuOrder=? where Name='%s'", SQL_ESCAPE(szName));
	this->m_OptionDataDB.SetAsBinary(szQuery, lpMsg->MenuOrder, sizeof(lpMsg->MenuOrder));
}

// ---------------------------------------------------------------------------------------------
// 0x6F restore inventory (9.5 shop rebuy)
// ---------------------------------------------------------------------------------------------

// 1400217B0
void CDataServerProtocol::GDReqRestoreInventoryLoad(int aIndex, SDHP_REQ_RESTORE_INVENTORY * aRecv)
{
	SDHP_ANS_RESTORE_INVENTORY pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0x6F, 0x00, sizeof(pMsg));
	pMsg.iIndex = aRecv->iIndex;

	char szQuery[256];
	sprintf_s(szQuery, sizeof(szQuery), "EXEC IGC_GetLoadRestoreInventory '%s', '%s'", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName));

	if ( this->m_ReBuyDB.GetAsBinary(szQuery, pMsg.btData, sizeof(pMsg.btData)) != sizeof(pMsg.btData) )
	{
		this->m_ReBuyDB.Close();
		pMsg.btResult = 1;
	}
	else
	{
		this->m_ReBuyDB.Close();
		pMsg.btResult = 0;
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
}

// 140021880
void CDataServerProtocol::GDReqRestoreInventorySave(int aIndex, SDHP_REQ_RESTORE_INVENTORY * aRecv)
{
	char szQuery[256];
	sprintf_s(szQuery, sizeof(szQuery), "EXEC IGC_SetSaveRestoreInventory '%s', '%s', ?", SQL_ESCAPE(aRecv->szAccountID), SQL_ESCAPE(aRecv->szName));

	this->m_ReBuyDB.SetAsBinary(szQuery, aRecv->btData, sizeof(aRecv->btData));
	this->m_ReBuyDB.Close();
}

// ---------------------------------------------------------------------------------------------
// 0xCF character transfer
// ---------------------------------------------------------------------------------------------

// 140018200
void CDataServerProtocol::DGMoveOtherServer(int aIndex, SDHP_CHARACTER_TRANSFER * aRecv)
{
	g_Log.AddC(LOG_MAIN, DS_COLOR_RED, "[CharacterDB] Error Character Transfer is not longer avaible");
}

// ---------------------------------------------------------------------------------------------
// 0x80..0x89 castle siege, 0xB0..0xB2 crywolf (same SQL and packets as 9.5, except 0x80:0F)
// ---------------------------------------------------------------------------------------------

// 140018220 head 0x81
void CDataServerProtocol::GS_DGAnsCastleInitData(int aIndex,CSP_REQ_CSINITDATA * aRecv)
{
	BYTE SendData[sizeof(CSP_ANS_CSINITDATA) + (sizeof(CSP_CSINITDATA) * MAX_CS_NPC)] = {0};

	CSP_ANS_CSINITDATA * lpMsg = (CSP_ANS_CSINITDATA *)SendData;
	CSP_CSINITDATA * lpMsgBody = (CSP_CSINITDATA *)&SendData[sizeof(CSP_ANS_CSINITDATA)];

	lpMsg->h.c = 0xC2;
	lpMsg->h.headcode = 0x81;
	lpMsg->wMapSvrNum = aRecv->wMapSvrNum;
	lpMsg->iCount = 0;
	lpMsg->iResult = 0;

	int iCount = 0;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetCastleTotalInfo %d, %d",aRecv->wMapSvrNum,aRecv->iCastleEventCycle) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)	{

		lpMsg->iResult = TRUE;

		lpMsg->wStartYear = (WORD)this->m_CastleDB.GetAsInteger("SYEAR");
		lpMsg->btStartMonth = (BYTE)this->m_CastleDB.GetAsInteger("SMONTH");
		lpMsg->btStartDay = (BYTE)this->m_CastleDB.GetAsInteger("SDAY");
		lpMsg->wEndYear = (WORD)this->m_CastleDB.GetAsInteger("EYEAR");
		lpMsg->btEndMonth = (BYTE)this->m_CastleDB.GetAsInteger("EMONTH");
		lpMsg->btEndDay = (BYTE)this->m_CastleDB.GetAsInteger("EDAY");
		lpMsg->btIsSiegeGuildList = (BYTE)this->m_CastleDB.GetAsInteger("SIEGE_GUILDLIST_SETTED");
		lpMsg->btIsSiegeEnded = (BYTE)this->m_CastleDB.GetAsInteger("SIEGE_ENDED");
		lpMsg->btIsCastleOccupied = (BYTE)this->m_CastleDB.GetAsInteger("CASTLE_OCCUPY");
		lpMsg->i64CastleMoney = this->m_CastleDB.GetAsInteger64("MONEY");
		lpMsg->iTaxRateChaos = this->m_CastleDB.GetAsInteger("TAX_RATE_CHAOS");
		lpMsg->iTaxRateStore = this->m_CastleDB.GetAsInteger("TAX_RATE_STORE");
		lpMsg->iTaxHuntZone = this->m_CastleDB.GetAsInteger("TAX_HUNT_ZONE");
		lpMsg->iFirstCreate = this->m_CastleDB.GetAsInteger("FIRST_CREATE");
		this->m_CastleDB.GetAsString("OWNER_GUILD",lpMsg->szCastleOwnGuild,sizeof(lpMsg->szCastleOwnGuild));

		this->m_CastleDB.Close();

		if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetCastleNpcInfo %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)	{
			do
			{
				lpMsgBody[iCount].iNpcNumber = this->m_CastleDB.GetAsInteger("NPC_NUMBER");
				lpMsgBody[iCount].iNpcIndex = this->m_CastleDB.GetAsInteger("NPC_INDEX");
				lpMsgBody[iCount].iNpcDfLevel = this->m_CastleDB.GetAsInteger("NPC_DF_LEVEL");
				lpMsgBody[iCount].iNpcRgLevel = this->m_CastleDB.GetAsInteger("NPC_RG_LEVEL");
				lpMsgBody[iCount].iNpcMaxHp = this->m_CastleDB.GetAsInteger("NPC_MAXHP");
				lpMsgBody[iCount].iNpcHp = this->m_CastleDB.GetAsInteger("NPC_HP");
				lpMsgBody[iCount].btNpcX = this->m_CastleDB.GetAsInteger("NPC_X");
				lpMsgBody[iCount].btNpcY = this->m_CastleDB.GetAsInteger("NPC_Y");
				lpMsgBody[iCount].btNpcDIR = this->m_CastleDB.GetAsInteger("NPC_DIR");
			}
			while((iCount++) < MAX_CS_NPC && this->m_CastleDB.Fetch() != SQL_NO_DATA);

			lpMsg->iCount = iCount;
		}
	}

	this->m_CastleDB.Close();

	int size = sizeof(CSP_ANS_CSINITDATA) + (sizeof(CSP_CSINITDATA)*iCount);

	lpMsg->h.sizeH = SET_NUMBERH(size);
	lpMsg->h.sizeL = SET_NUMBERL(size);

	DataSend(aIndex,(PBYTE)SendData,size, __FUNCTION__);
}

// 1400185B0 head 0x80:01
void CDataServerProtocol::GS_DGAnsOwnerGuildMaster(int aIndex,CSP_REQ_OWNERGUILDMASTER * aRecv)
{
	CSP_ANS_OWNERGUILDMASTER pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x01;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.iIndex = aRecv->iIndex;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetOwnerGuildMaster %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
		this->m_CastleDB.GetAsString("OwnerGuild",pMsg.szCastleOwnGuild,sizeof(pMsg.szCastleOwnGuild));
		this->m_CastleDB.GetAsString("OwnerGuildMaster",pMsg.szCastleOwnGuildMaster,sizeof(pMsg.szCastleOwnGuildMaster));
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 1400186A0 head 0x80:03
void CDataServerProtocol::GS_DGAnsCastleNpcBuy(int aIndex,CSP_REQ_NPCBUY * aRecv)
{
	CSP_ANS_NPCBUY pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x03;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.iBuyCost = aRecv->iBuyCost;
	pMsg.iNpcIndex = aRecv->iNpcIndex;
	pMsg.iNpcNumber = aRecv->iNpcNumber;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqNpcBuy %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
		aRecv->wMapSvrNum,aRecv->iNpcNumber,aRecv->iNpcIndex,aRecv->iNpcDfLevel,aRecv->iNpcRgLevel,aRecv->iNpcMaxHp,aRecv->iNpcHp,aRecv->btNpcX,aRecv->btNpcY,aRecv->btNpcDIR) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 1400187B0 head 0x80:04
void CDataServerProtocol::GS_DGAnsCastleNpcRepair(int aIndex,CSP_REQ_NPCREPAIR * aRecv)
{
	CSP_ANS_NPCREPAIR pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x04;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.iNpcIndex = aRecv->iNpcIndex;
	pMsg.iNpcNumber = aRecv->iNpcNumber;
	pMsg.iRepairCost = aRecv->iRepairCost;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqNpcRepair %d, %d, %d",aRecv->wMapSvrNum,aRecv->iNpcNumber,aRecv->iNpcIndex) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
		pMsg.iNpcHpl = this->m_CastleDB.GetAsInteger("NPC_HP");
		pMsg.iNpcMaxHp = this->m_CastleDB.GetAsInteger("NPC_MAXHP");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 1400188B0 head 0x80:05
void CDataServerProtocol::GS_DGAnsCastleNpcUpgrade(int aIndex,CSP_REQ_NPCUPGRADE * aRecv)
{
	CSP_ANS_NPCUPGRADE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x05;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	pMsg.iNpcIndex = aRecv->iNpcIndex;
	pMsg.iNpcNumber = aRecv->iNpcNumber;
	pMsg.iNpcUpIndex = aRecv->iNpcUpIndex;
	pMsg.iNpcUpType = aRecv->iNpcUpType;
	pMsg.iNpcUpValue = aRecv->iNpcUpValue;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqNpcUpgrade %d, %d, %d, %d, %d",
		aRecv->wMapSvrNum,aRecv->iNpcNumber,aRecv->iNpcIndex,aRecv->iNpcUpType,aRecv->iNpcUpValue) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140018990 head 0x80:06
void CDataServerProtocol::GS_DGAnsTaxInfo(int aIndex,CSP_REQ_TAXINFO * aRecv)
{
	CSP_ANS_TAXINFO pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x06;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetCastleTaxInfo %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)	{
		pMsg.iResult = 1;

		pMsg.i64CastleMoney = this->m_CastleDB.GetAsInteger64("MONEY");
		pMsg.iTaxRateChaos = this->m_CastleDB.GetAsInteger("TAX_RATE_CHAOS");
		pMsg.iTaxRateStore = this->m_CastleDB.GetAsInteger("TAX_RATE_STORE");
		pMsg.iTaxHuntZone = this->m_CastleDB.GetAsInteger("TAX_HUNT_ZONE");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140018A90 head 0x80:07
void CDataServerProtocol::GS_DGAnsTaxRateChange(int aIndex,CSP_REQ_TAXRATECHANGE * aRecv)
{
	CSP_ANS_TAXRATECHANGE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x07;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifyTaxRate %d, %d, %d",
		aRecv->wMapSvrNum,aRecv->iTaxKind,aRecv->iTaxRate) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
		pMsg.iTaxKind = this->m_CastleDB.GetAsInteger("TaxKind");
		pMsg.iTaxRate = this->m_CastleDB.GetAsInteger("TaxRate");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140018B80 head 0x80:08
void CDataServerProtocol::GS_DGAnsCastleMoneyChange(int aIndex,CSP_REQ_MONEYCHANGE * aRecv)
{
	CSP_ANS_MONEYCHANGE pMsg;
	
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x08;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.iMoneyChanged = aRecv->iMoneyChanged;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifyMoney %d, %d",aRecv->wMapSvrNum,aRecv->iMoneyChanged) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
		pMsg.i64CastleMoney = this->m_CastleDB.GetAsInteger64("MONEY");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140018C50 head 0x80:09
void CDataServerProtocol::GS_DGAnsSiegeDateChange(int aIndex,CSP_REQ_SDEDCHANGE * aRecv)
{
	CSP_ANS_SDEDCHANGE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x09;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	pMsg.wStartYear = aRecv->wStartYear;
	pMsg.btStartMonth = aRecv->btStartMonth;
	pMsg.btStartDay = aRecv->btStartDay;
	pMsg.wEndYear = aRecv->wEndYear;
	pMsg.btEndMonth = aRecv->btEndMonth;
	pMsg.btEndDay = aRecv->btEndDay;

	// S22: procedure takes 7 parameters (map group, start Y/M/D, end Y/M/D), dump query string at file offset 0x943B0
	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifyCastleSchedule %d, %d, %d, %d, %d, %d, %d",
		aRecv->wMapSvrNum,aRecv->wStartYear,aRecv->btStartMonth,aRecv->btStartDay,
		aRecv->wEndYear,aRecv->btEndMonth,aRecv->btEndDay) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140018D60 head 0x80:0A
void CDataServerProtocol::GS_DGAnsGuildMarkRegInfo(int aIndex,CSP_REQ_GUILDREGINFO * aRecv)
{
	CSP_ANS_GUILDREGINFO pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x0A;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	char szGuildName[9] = {0};
	memcpy(szGuildName,aRecv->szGuildName,8);

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetGuildMarkRegInfo %d, '%s'",aRecv->wMapSvrNum,SQL_ESCAPE(szGuildName)) == TRUE)	
	{
		if(this->m_CastleDB.Fetch() == SQL_NO_DATA)
		{
			pMsg.iRegMarkCount = 0;
			pMsg.iResult = 2;
		}
		else
		{
			pMsg.iResult = 1;
			pMsg.iRegMarkCount = this->m_CastleDB.GetAsInteger("REG_MARKS");
			g_Log.Add(LOG_MAIN, "%d regmarks",pMsg.iRegMarkCount);
			pMsg.btRegRank = this->m_CastleDB.GetAsInteger("SEQ_NUM");
			pMsg.bIsGiveUp = this->m_CastleDB.GetAsInteger("IS_GIVEUP");
		}
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140018E80 head 0x80:0B
void CDataServerProtocol::GS_DGAnsSiegeEndedChange(int aIndex,CSP_REQ_SIEGEENDCHANGE * aRecv)
{
	CSP_ANS_SIEGEENDCHANGE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x0B;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.bIsSiegeEnded = aRecv->bIsSiegeEnded;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifySiegeEnd %d, %d",aRecv->wMapSvrNum,aRecv->bIsSiegeEnded) == TRUE && this->m_CastleDB.Fetch())	
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140018F30 head 0x80:0C
void CDataServerProtocol::GS_DGAnsCastleOwnerChange(int aIndex,CSP_REQ_CASTLEOWNERCHANGE * aRecv)
{
	CSP_ANS_CASTLEOWNERCHANGE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x0C;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.bIsCastleOccupied = aRecv->bIsCastleOccupied;

	char szOwnerGuildName[9];
	szOwnerGuildName[8] = 0;
	memcpy(szOwnerGuildName,aRecv->szOwnerGuildName,0x08);
	memcpy(pMsg.szOwnerGuildName,aRecv->szOwnerGuildName,0x08);

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifyCastleOwnerInfo %d, %d, '%s'",aRecv->wMapSvrNum,aRecv->bIsCastleOccupied,SQL_ESCAPE(szOwnerGuildName)) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019000 head 0x80:0D
void CDataServerProtocol::GS_DGAnsRegAttackGuild(int aIndex,CSP_REQ_REGATTACKGUILD * aRecv)
{
	CSP_ANS_REGATTACKGUILD pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x0D;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	char szEnemyGuildName[9] = {0};
	szEnemyGuildName[8] = 0;
	memcpy(szEnemyGuildName,aRecv->szEnemyGuildName,0x08);
	memcpy(pMsg.szEnemyGuildName,aRecv->szEnemyGuildName,0x08);

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqRegAttackGuild %d, '%s'",aRecv->wMapSvrNum,SQL_ESCAPE(szEnemyGuildName)) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 1400190D0 head 0x80:0E
void CDataServerProtocol::GS_DGAnsRestartCastleState(int aIndex,CSP_REQ_CASTLESIEGEEND * aRecv)
{
	CSP_ANS_CASTLESIEGEEND pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x0E;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ResetCastleSiege %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019170 head 0x80:0F (C2)
void CDataServerProtocol::GS_DGAnsMapSvrMsgMultiCast(int aIndex,CSP_REQ_MAPSVRMULTICAST * aRecv)
{
	CSP_REQ_MAPSVRMULTICAST pMsg;

	PHeadSubSetW((LPBYTE)&pMsg, 0x80, 0x0F, sizeof(pMsg));
	pMsg.unk05 = 0;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	memcpy(pMsg.btData, aRecv->btData, sizeof(pMsg.btData));

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( g_ServerMng.GetServer(i)->m_Index != -1
			&& g_ServerMng.GetServer(i)->m_Type == g_ServerMng.GetServer(aIndex)->m_Type
			&& g_ServerMng.GetServer(i)->m_ServerGroup == aRecv->wMapSvrNum )
		{
			DataSend(i, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
		}
	}
}

// 140019240 head 0x80:10
void CDataServerProtocol::GS_DGAnsRegGuildMark(int aIndex,CSP_REQ_GUILDREGMARK * aRecv)
{
	CSP_ANS_GUILDREGMARK pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x10;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.iItemPos = aRecv->iItemPos;

	char szGuildName[9] = {0};
	szGuildName[8] = 0;

	memcpy(szGuildName,aRecv->szGuildName,0x08);
	memcpy(pMsg.szGuildName,aRecv->szGuildName,0x08);

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqRegGuildMark %d, '%s'",aRecv->wMapSvrNum,SQL_ESCAPE(szGuildName)) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
		pMsg.iRegMarkCount = this->m_CastleDB.GetAsInteger("REG_MARKS");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019320 head 0x80:11
void CDataServerProtocol::GS_DGAnsGuildMarkReset(int aIndex,CSP_REQ_GUILDRESETMARK * aRecv)
{
	CSP_ANS_GUILDRESETMARK pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x11;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	char szGuildName[9] = {0};
	szGuildName[8] = 0;

	memcpy(szGuildName,aRecv->szGuildName,0x08);
	memcpy(pMsg.szGuildName,aRecv->szGuildName,0x08);

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifyGuildMarkReset %d, '%s'",aRecv->wMapSvrNum,SQL_ESCAPE(szGuildName)) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
		pMsg.iRegMarkCount = this->m_CastleDB.GetAsInteger("DEL_MARKS");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019400 head 0x80:12
void CDataServerProtocol::GS_DGAnsGuildSetGiveUp(int aIndex,CSP_REQ_GUILDSETGIVEUP * aRecv)
{
	CSP_ANS_GUILDSETGIVEUP pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x12;
	pMsg.iResult = 0;

	pMsg.iIndex = aRecv->iIndex;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.bIsGiveUp = aRecv->bIsGiveUp;

	char szGuildName[9] = {0};
	szGuildName[8] = 0;

	memcpy(szGuildName,aRecv->szGuildName,0x08);
	memcpy(pMsg.szGuildName,aRecv->szGuildName,0x08);

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifyGuildGiveUp %d, '%s', %d",aRecv->wMapSvrNum,SQL_ESCAPE(szGuildName),aRecv->bIsGiveUp) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QeuryResult");
		pMsg.iRegMarkCount = this->m_CastleDB.GetAsInteger("DEL_MARKS");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 1400194F0 head 0x80:16
void CDataServerProtocol::GS_DGAnsNpcRemove(int aIndex,CSP_REQ_NPCREMOVE * aRecv)
{
	CSP_ANS_NPCREMOVE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x16;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.iNpcIndex = aRecv->iNpcIndex;
	pMsg.iNpcNumber = aRecv->iNpcNumber;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqNpcRemove %d, %d, %d",aRecv->wMapSvrNum,aRecv->iNpcNumber,aRecv->iNpcIndex) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 1400195B0 head 0x80:17
void CDataServerProtocol::GS_DGAnsCastleStateSync(int aIndex,CSP_REQ_CASTLESTATESYNC * aRecv)
{
	CSP_ANS_CASTLESTATESYNC pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x17;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;
	pMsg.iCastleState = aRecv->iCastleState;
	pMsg.iTaxHuntZone = aRecv->iTaxHuntZone;
	pMsg.iTaxRateChaos = aRecv->iTaxRateChaos;
	pMsg.iTaxRateStore = aRecv->iTaxRateStore;

	memcpy(pMsg.szOwnerGuildName,aRecv->szOwnerGuildName,0x08);

	for(int i=0;i<MAX_SERVER;i++)
	{
		if(g_ServerMng.GetServer(i)->m_Index != -1 
			&& g_ServerMng.GetServer(i)->m_Type == g_ServerMng.GetServer(aIndex)->m_Type
			&& g_ServerMng.GetServer(i)->m_ServerGroup == aRecv->wMapSvrNum )
		{
			DataSend(i,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
		}
	}
}

// 140019680 head 0x80:18
void CDataServerProtocol::GS_DGAnsCastleTributeMoney(int aIndex,CSP_REQ_CASTLETRIBUTEMONEY * aRecv)
{
	/***********************************
	NEED TESTINGS HERE
	***********************************/
	CSP_ANS_MONEYCHANGE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(CSP_ANS_CASTLETRIBUTEMONEY);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x18;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(aRecv->iCastleTributeMoney > 0)
	{
		pMsg.h.size = sizeof(CSP_ANS_MONEYCHANGE);

		if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ModifyMoney %d, %d",aRecv->wMapSvrNum,aRecv->iCastleTributeMoney) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
		{
			pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
			pMsg.i64CastleMoney = this->m_CastleDB.GetAsInteger64("MONEY");
		}
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019750 head 0x80:19
void CDataServerProtocol::GS_DGAnsResetCastleTaxInfo(int aIndex,CSP_REQ_RESETCASTLETAXINFO * aRecv)
{
	CSP_ANS_RESETCASTLETAXINFO pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x19;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ResetCastleTaxInfo %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 1400197F0 head 0x80:1A
void CDataServerProtocol::GS_DGAnsResetSiegeGuildInfo(int aIndex,CSP_REQ_RESETSIEGEGUILDINFO * aRecv)
{
	CSP_ANS_RESETSIEGEGUILDINFO pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x1A;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ResetSiegeGuildInfo %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019890 head 0x80:1B
void CDataServerProtocol::GS_DGAnsResetRegSiegeInfo(int aIndex,CSP_REQ_RESETREGSIEGEINFO * aRecv)
{
	CSP_ANS_RESETREGSIEGEINFO pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x80;
	pMsg.h.subcode = 0x1B;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ResetRegSiegeInfo %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.iResult = this->m_CastleDB.GetAsInteger("QueryResult");
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019930 head 0x83
void CDataServerProtocol::GS_DGAnsAllGuildMarkRegInfo(int aIndex,CSP_REQ_ALLGUILDREGINFO * aRecv)
{
	BYTE SendData[sizeof(CSP_ANS_ALLGUILDREGINFO) + sizeof(CSP_GUILDREGINFO) * MAX_CS_GUILDLIST] = {0};

	CSP_ANS_ALLGUILDREGINFO * lpMsg = (CSP_ANS_ALLGUILDREGINFO *)SendData;
	CSP_GUILDREGINFO * lpMsgBody = (CSP_GUILDREGINFO *)&SendData[sizeof(CSP_ANS_ALLGUILDREGINFO)];

	lpMsg->h.c = 0xC2;
	lpMsg->h.headcode = 0x83;
	lpMsg->iResult = TRUE;

	lpMsg->iIndex = aRecv->iIndex;
	lpMsg->wMapSvrNum = aRecv->wMapSvrNum;
	lpMsg->iCount = 0;
	int iCount = 0;
	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetAllGuildMarkRegInfo %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		do
		{
			this->m_CastleDB.GetAsString("REG_SIEGE_GUILD",lpMsgBody[iCount].szGuildName,sizeof(lpMsgBody->szGuildName));
			lpMsgBody[iCount].iRegMarkCount = this->m_CastleDB.GetAsInteger("REG_MARKS");
			lpMsgBody[iCount].bIsGiveUp = this->m_CastleDB.GetAsInteger("IS_GIVEUP");
			lpMsgBody[iCount].btRegRank = this->m_CastleDB.GetAsInteger("SEQ_NUM");
		}
		while( (iCount++) < MAX_CS_GUILDLIST && this->m_CastleDB.Fetch() != SQL_NO_DATA);
	}

	lpMsg->iCount = iCount;
	int size = sizeof(CSP_ANS_ALLGUILDREGINFO) + sizeof(CSP_GUILDREGINFO) * lpMsg->iCount;

	lpMsg->h.sizeH = SET_NUMBERH(size);
	lpMsg->h.sizeL = SET_NUMBERL(size);

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)SendData,size, __FUNCTION__);
}

// 140019AC0 head 0x84
void CDataServerProtocol::GS_DGAnsFirstCreateNPC(int aIndex,CSP_REQ_NPCSAVEDATA * aRecv)
{
	CSP_ANS_NPCSAVEDATA pMsg;

	CSP_NPCSAVEDATA * lpMsgBody = (CSP_NPCSAVEDATA *)((PBYTE)aRecv + sizeof(CSP_REQ_NPCSAVEDATA));

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x84;
	pMsg.iResult = 0;

	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("DELETE FROM MuCastle_NPC WHERE MAP_SVR_GROUP = %d",aRecv->wMapSvrNum) == TRUE)
	{
		int iCount = aRecv->iCount;
		for(int i = 0; i < iCount;i++)
		{
			pMsg.iResult = 1;
			this->m_CastleDB.Close();

			if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqNpcBuy %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
				aRecv->wMapSvrNum,lpMsgBody[i].iNpcNumber,lpMsgBody[i].iNpcIndex,
				lpMsgBody[i].iNpcDfLevel,lpMsgBody[i].iNpcRgLevel,lpMsgBody[i].iNpcMaxHp,
				lpMsgBody[i].iNpcHp,lpMsgBody[i].btNpcX,lpMsgBody[i].btNpcY,lpMsgBody[i].btNpcDIR) != TRUE)
			{
				pMsg.iResult = 0;
				break;
			}
		}
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 140019C30 head 0x85
void CDataServerProtocol::GS_DGAnsCalcRegGuildList(int aIndex,CSP_REQ_CALCREGGUILDLIST * aRecv)
{
	BYTE SendData[sizeof(CSP_ANS_CALCREGGUILDLIST) + sizeof(CSP_CALCREGGUILDLIST) * MAX_CS_GUILDLIST] = {0};
	
	CSP_ANS_CALCREGGUILDLIST * lpMsg = (CSP_ANS_CALCREGGUILDLIST *)SendData;
	CSP_CALCREGGUILDLIST * lpMsgBody = (CSP_CALCREGGUILDLIST *)&SendData[sizeof(CSP_ANS_CALCREGGUILDLIST)];

	lpMsg->h.c = 0xC2;
	lpMsg->h.headcode = 0x85;
	lpMsg->wMapSvrNum = aRecv->wMapSvrNum;
	lpMsg->iResult = 0;

	int iCount = 0;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetCalcRegGuildList %d",aRecv->wMapSvrNum) == TRUE )
	{
		lpMsg->iResult = TRUE;

		if(this->m_CastleDB.Fetch() != SQL_NO_DATA)
		{
			do
			{
				this->m_CastleDB.GetAsString("REG_SIEGE_GUILD",lpMsgBody[iCount].szGuildName,sizeof(lpMsgBody->szGuildName));
				lpMsgBody[iCount].iRegMarkCount = this->m_CastleDB.GetAsInteger("REG_MARKS");
				lpMsgBody[iCount].iGuildMemberCount = this->m_CastleDB.GetAsInteger("GUILD_MEMBER");
				lpMsgBody[iCount].iGuildMasterLevel = this->m_CastleDB.GetAsInteger("GM_LEVEL");
				lpMsgBody[iCount].iSeqNum = this->m_CastleDB.GetAsInteger("SEQ_NUM");
			}
			while((iCount++) < MAX_CS_GUILDLIST && this->m_CastleDB.Fetch() != SQL_NO_DATA);
		}
	}

	int size = sizeof(CSP_ANS_CALCREGGUILDLIST) + sizeof(CSP_CALCREGGUILDLIST) * iCount;

	lpMsg->iCount = iCount;
	lpMsg->h.sizeH = SET_NUMBERH(size);
	lpMsg->h.sizeL = SET_NUMBERL(size);

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)SendData,size, __FUNCTION__);
}

// 140019DC0 head 0x86
void CDataServerProtocol::GS_DGAnsCsGulidUnionInfo(int aIndex,CSP_REQ_CSGUILDUNIONINFO * aRecv)
{
	BYTE SendData[sizeof(CSP_ANS_CSGUILDUNIONINFO) + sizeof(CSP_CSGUILDUNIONINFO) * MAX_CS_GUILDLIST * 3] = {0};

	CSP_CSGUILDUNIONINFO * aRecvBody = (CSP_CSGUILDUNIONINFO*)((PBYTE)aRecv + sizeof(CSP_REQ_CSGUILDUNIONINFO));

	CSP_ANS_CSGUILDUNIONINFO * lpMsg = (CSP_ANS_CSGUILDUNIONINFO*)SendData;
	CSP_CSGUILDUNIONINFO * lpMsgBody = (CSP_CSGUILDUNIONINFO*)&SendData[sizeof(CSP_ANS_CSGUILDUNIONINFO)];

	lpMsg->h.c = 0xC2;
	lpMsg->h.headcode = 0x86;
	lpMsg->iResult = TRUE;
	lpMsg->wMapSvrNum = aRecv->wMapSvrNum;

	int iCount = 0;

	for(int i = 0; i < aRecv->iCount; i++)
	{
		char szGuildName[9] = {0};
		szGuildName[8] = 0;
		memcpy(szGuildName,aRecvBody[i].szGuildName,8);

		if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetCsGuildUnionInfo '%s'",SQL_ESCAPE(szGuildName)) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
		{
			do
			{
				this->m_CastleDB.GetAsString("GUILD_NAME",lpMsgBody[iCount].szGuildName,sizeof(lpMsgBody->szGuildName));
				lpMsgBody[iCount].iCsGuildID = aRecvBody[i].iCsGuildID;
			}
			while((iCount++) < MAX_CS_GUILDLIST && this->m_CastleDB.Fetch() != SQL_NO_DATA);
		}
		else
		{
			lpMsg->iResult = 0;
			break;
		}
		this->m_CastleDB.Close();
	}

	int size = sizeof(CSP_ANS_CSGUILDUNIONINFO) + sizeof(CSP_CSGUILDUNIONINFO) * iCount;

	lpMsg->iCount = iCount;

	lpMsg->h.sizeH = SET_NUMBERH(size);
	lpMsg->h.sizeL = SET_NUMBERL(size);

	DataSend(aIndex,(PBYTE)SendData,size, __FUNCTION__);
}

// 140019F70 head 0x87
void CDataServerProtocol::GS_DGAnsCsSaveTotalGuildInfo(int aIndex,CSP_REQ_CSSAVETOTALGUILDINFO * aRecv)
{
	CSP_ANS_CSSAVETOTALGUILDINFO pMsg;
	CSP_CSSAVETOTALGUILDINFO * lpMsgBody = (CSP_CSSAVETOTALGUILDINFO*)((PBYTE)aRecv+sizeof(CSP_REQ_CSSAVETOTALGUILDINFO));

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x87;

	pMsg.iResult = TRUE;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	for(int i = 0; i < aRecv->iCount;i++)
	{
		char szGuildName[9] = {0};
		szGuildName[8] = 0;
		memcpy(szGuildName,lpMsgBody[i].szGuildName,8);

		if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_SetSiegeGuildInfo %d, '%s', %d, %d, %d",
			aRecv->wMapSvrNum,SQL_ESCAPE(szGuildName),lpMsgBody[i].iCsGuildID,lpMsgBody[i].iGuildInvolved,lpMsgBody[i].iGuildScore) == TRUE)
		{

		}
		else
		{
			pMsg.iResult = FALSE;
			break;
		}
	}
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001A050 head 0x88
void CDataServerProtocol::GS_DGAnsCsLoadTotalGuildInfo(int aIndex,CSP_REQ_CSLOADTOTALGUILDINFO * aRecv)
{
	BYTE SendData[sizeof(CSP_ANS_CSLOADTOTALGUILDINFO) + sizeof(CSP_CSLOADTOTALGUILDINFO) * MAX_CS_GUILDLIST] = {0};

	CSP_ANS_CSLOADTOTALGUILDINFO * lpMsg = (CSP_ANS_CSLOADTOTALGUILDINFO*)SendData;
	CSP_CSLOADTOTALGUILDINFO * lpMsgBody = (CSP_CSLOADTOTALGUILDINFO*)&SendData[sizeof(CSP_ANS_CSLOADTOTALGUILDINFO)];

	lpMsg->h.c = 0xC2;
	lpMsg->h.headcode = 0x88;
	lpMsg->wMapSvrNum = aRecv->wMapSvrNum;
	lpMsg->iResult = FALSE;

	int iCount = 0;

	if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_GetSiegeGuildInfo %d",aRecv->wMapSvrNum) == TRUE && this->m_CastleDB.Fetch() != SQL_NO_DATA)
	{
		lpMsg->iResult = TRUE;
		do
		{
			this->m_CastleDB.GetAsString("GUILD_NAME",lpMsgBody[iCount].szGuildName,sizeof(lpMsgBody->szGuildName));
			lpMsgBody[iCount].iCsGuildID = this->m_CastleDB.GetAsInteger("GUILD_ID");
			lpMsgBody[iCount].iGuildInvolved = this->m_CastleDB.GetAsInteger("GUILD_INVOLVED");
			lpMsgBody[iCount].iGuildScore = this->m_CastleDB.GetAsInteger("GUILD_SCORE");
		}
		while((iCount++) < MAX_CS_GUILDLIST && this->m_CastleDB.Fetch() != SQL_NO_DATA);
	}

	lpMsg->iCount = iCount;

	int size = sizeof(CSP_ANS_CSLOADTOTALGUILDINFO) + sizeof(CSP_CSLOADTOTALGUILDINFO) * iCount;

	lpMsg->h.sizeH = SET_NUMBERH(size);
	lpMsg->h.sizeL = SET_NUMBERL(size);

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)SendData,size, __FUNCTION__);
}

// 14001A1E0 head 0x89
void CDataServerProtocol::GS_DGAnsCastleNpcUpdate(int aIndex,CSP_REQ_NPCUPDATEDATA * aRecv)
{
	CSP_ANS_NPCUPDATEDATA pMsg;

	CSP_NPCUPDATEDATA * lpMsgBody = (CSP_NPCUPDATEDATA *)((PBYTE)aRecv + sizeof(CSP_REQ_NPCUPDATEDATA));

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x89;
	pMsg.iResult = FALSE;
	pMsg.wMapSvrNum = aRecv->wMapSvrNum;

	if(this->m_CastleDB.ExecQuery("DELETE FROM MuCastle_NPC WHERE MAP_SVR_GROUP = %d",aRecv->wMapSvrNum) == TRUE)
	{
		pMsg.iResult = TRUE;

		for(int i = 0; i < aRecv->iCount; i++)
		{
			this->m_CastleDB.Close();

			if(this->m_CastleDB.ExecQuery("EXEC WZ_CS_ReqNpcUpdate %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
				aRecv->wMapSvrNum,lpMsgBody[i].iNpcNumber,lpMsgBody[i].iNpcIndex,
				lpMsgBody[i].iNpcDfLevel,lpMsgBody[i].iNpcRgLevel,lpMsgBody[i].iNpcMaxHp,
				lpMsgBody[i].iNpcHp,lpMsgBody[i].btNpcX,lpMsgBody[i].btNpcY,lpMsgBody[i].btNpcDIR) == TRUE)
			{

			}
			else
			{
				pMsg.iResult = FALSE;
				break;
			}
		}
	}

	this->m_CastleDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001A330 head 0xB0
void CDataServerProtocol::DGAnsCrywolfSync(int aIndex,CWP_REQ_CRYWOLFSYNC * aRecv)
{
	CWP_ANS_CRYWOLFSYNC pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xB0;
	pMsg.btResult = TRUE;

	pMsg.iCrywolfState = aRecv->iCrywolfState;
	pMsg.iOccupationState = aRecv->iOccupationState;
	pMsg.iApplyBenefit = aRecv->iApplyBenefit;
	pMsg.iApplyPenalty = aRecv->iApplyPenalty;
	pMsg.iPlusChaosRate = aRecv->iPlusChaosRate;
	pMsg.iGemDropPenaltyRate = aRecv->iGemDropPenaltyRate;
	pMsg.iGettingExpPenaltyRate = aRecv->iGettingExpPenaltyRate;
	pMsg.iMinusMonHPBenefitRate = aRecv->iMinusMonHPBenefitRate;
	pMsg.iKundunHPRefillState = aRecv->iKundunHPRefillState;

	for(int i=0;i<MAX_SERVER;i++)
	{
		if(g_ServerMng.GetServer(i)->m_Index != -1 
			&& g_ServerMng.GetServer(i)->m_Type == g_ServerMng.GetServer(aIndex)->m_Type
			&& g_ServerMng.GetServer(i)->m_ServerGroup == aRecv->wMapSvrNum)
		{
			DataSend(i,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
		}
	}
}

// 14001A410 head 0xB1
void CDataServerProtocol::DGAnsCrywolfInfoLoad(int aIndex,CWP_REQ_CRYWOLFINFOLOAD * aRecv)
{
	CWP_ANS_CRYWOLFINFOLOAD pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xB1;
	pMsg.btResult = FALSE;

	if(this->m_CrywolfDB.ExecQuery("EXEC WZ_CW_InfoLoad %d",aRecv->wMapSvrNum) == TRUE && this->m_CrywolfDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.btResult = TRUE;
		pMsg.iOccupationState = this->m_CrywolfDB.GetAsInteger("CRYWOLF_OCCUFY");
		pMsg.iCrywolfState = this->m_CrywolfDB.GetAsInteger("CRYWOLF_STATE");
	}

	this->m_CrywolfDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001A4D0 head 0xB2
void CDataServerProtocol::DGAnsCrywolfInfoSave(int aIndex,CWP_REQ_CRYWOLFINFOSAVE * aRecv)
{
	CWP_ANS_CRYWOLFINFOSAVE pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xB2;
	pMsg.btResult = FALSE;

	if(this->m_CrywolfDB.ExecQuery("EXEC WZ_CW_InfoSave %d, %d, %d",aRecv->wMapSvrNum,aRecv->iCrywolfState,aRecv->iOccupationState) == TRUE)
	{
		pMsg.btResult = TRUE;
	}

	this->m_CrywolfDB.Close();
	DataSend(aIndex,(PBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// ---------------------------------------------------------------------------------------------
// 0xCE events (9.5 head 0xBE)
// ---------------------------------------------------------------------------------------------

// 14001C330 head 0xCE:01
void CDataServerProtocol::EGAnsEventChipInfo(int aIndex,PMSG_REQ_VIEW_EC_MN * lpMsg)
{
	int test = SQL_NO_DATA;
	PMSG_ANS_VIEW_EC_MN pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x01;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	memcpy(pMsg.szUID,lpMsg->szUID,sizeof(pMsg.szUID));
	pMsg.szUID[10] = 0;

	if(this->m_CharMiscDB.ExecQuery("SELECT EventChips, Check_Code, MuttoNumber FROM T_MU2003_EVENT WHERE AccountID='%s'",SQL_ESCAPE(lpMsg->szUID)) == FALSE)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		if(this->m_CharMiscDB.Fetch() != SQL_NO_DATA)
		{
			if(this->m_CharMiscDB.GetAsInteger("Check_Code") != 0)
			{
				pMsg.nEVENT_CHIPS = 0;
			}
			else
			{
				pMsg.nEVENT_CHIPS = (short)this->m_CharMiscDB.GetAsInteger("EventChips");
			}

			pMsg.iMUTO_NUM = this->m_CharMiscDB.GetAsInteger("MuttonNumber");
			pMsg.bSUCCESS = TRUE;
		}
		else
		{
			this->m_CharMiscDB.Close();
			if(this->m_CharMiscDB.ExecQuery("INSERT INTO T_MU2003_EVENT (AccountID) VALUES ('%s')",SQL_ESCAPE(pMsg.szUID)) == FALSE)
			{
				pMsg.bSUCCESS = FALSE;
			}
			else
			{
				pMsg.nEVENT_CHIPS = 0;
				pMsg.iMUTO_NUM = 0;
				pMsg.bSUCCESS = TRUE;
			}
		}
	}

	this->m_CharMiscDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001C460 head 0xCE:02
void CDataServerProtocol::EGAnsRegEventChipInfo(int aIndex,PMSG_REQ_REGISTER_EVENTCHIP * lpMsg)
{
	PMSG_ANS_REGISTER_EVENTCHIP pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x02;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.Pos = lpMsg->Pos;

	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;
	pMsg.bSUCCESS = FALSE;

	if(this->m_CharMiscDB.ExecQuery("UPDATE T_MU2003_EVENT SET EventChips = EventChips + 1 WHERE AccountID = '%s'",SQL_ESCAPE(pMsg.szUID)))
	{
		this->m_CharMiscDB.Close();

		if(this->m_CharMiscDB.ExecQuery("SELECT EventChips FROM T_MU2003_EVENT WHERE AccountID='%s'",SQL_ESCAPE(pMsg.szUID)))
		{
			if(this->m_CharMiscDB.Fetch() != SQL_NO_DATA)
			{
				pMsg.nEVENT_CHIPS = (short)this->m_CharMiscDB.GetAsInteger("EventChips");

				if(pMsg.nEVENT_CHIPS != -1)
				{
					pMsg.bSUCCESS = TRUE;
				}
			}
		}
	}

	this->m_CharMiscDB.Close();

	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001C570 head 0xCE:04
void CDataServerProtocol::EGAnsResetEventChip(int aIndex,PMSG_REQ_RESET_EVENTCHIP * lpMsg)
{
	PMSG_ANS_RESET_EVENTCHIP pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x04;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0;

	if(this->m_CharMiscDB.ExecQuery("UPDATE T_MU2003_EVENT SET Check_Code = 2 WHERE AccountID = '%s'",SQL_ESCAPE(pMsg.szUID)))
	{
		pMsg.bSUCCESS = TRUE;
	}
	else
	{
		pMsg.bSUCCESS = FALSE;
	}

	this->m_CharMiscDB.Close();

	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001C620 head 0xCE:05
void CDataServerProtocol::EGAnsEventStoneInfo(int aIndex,PMSG_REQ_VIEW_EC_MN * lpMsg)
{
	PMSG_ANS_VIEW_STONES pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x05;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;

	if(this->m_EventDB.ExecQuery("SELECT StoneCount, Check_Code FROM T_BLOOD_CASTLE WHERE AccountID='%s'",SQL_ESCAPE(pMsg.szUID)) == FALSE)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		if(this->m_EventDB.Fetch() != SQL_NO_DATA)
		{
			if(this->m_EventDB.GetAsInteger("Check_Code") != 0)
			{
				pMsg.iStoneCount = 0;
			}
			else
			{
				pMsg.iStoneCount = this->m_EventDB.GetAsInteger("StoneCount");
			}
			pMsg.bSUCCESS = TRUE;
		}
		else
		{
			this->m_EventDB.Close();

			if(this->m_EventDB.ExecQuery("INSERT INTO T_BLOOD_CASTLE (AccountID) VALUES ('%s')",SQL_ESCAPE(pMsg.szUID)))
			{
				pMsg.bSUCCESS = TRUE;
				pMsg.iStoneCount = 0;
			}
		}
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001C740 head 0xCE:06
void CDataServerProtocol::EGAnsRegEventStoneInfo(int aIndex,PMSG_REQ_REGISTER_STONES * lpMsg)
{
	PMSG_ANS_REGISTER_STONES pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x06;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.iPosition = lpMsg->iPosition;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;

	if(this->m_EventDB.ExecQuery("UPDATE T_BLOOD_CASTLE SET StoneCount = StoneCount + 1 WHERE AccountID = '%s'",SQL_ESCAPE(pMsg.szUID)))
	{
		this->m_EventDB.Close();
		if(this->m_EventDB.ExecQuery("SELECT StoneCount FROM T_BLOOD_CASTLE WHERE AccountID='%s'",SQL_ESCAPE(pMsg.szUID)))
		{
			if(this->m_EventDB.Fetch() != SQL_NO_DATA)
			{
				pMsg.iStoneCount = this->m_EventDB.GetAsInteger("StoneCount");

				if(pMsg.iStoneCount != -1)
				{
					pMsg.bSUCCESS = TRUE;
				}
			}
			else
			{
				pMsg.bSUCCESS = FALSE;
			}
		}
	}
	else
	{
		pMsg.bSUCCESS = FALSE;
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001C850 head 0xCE:07
void CDataServerProtocol::EGAnsDeleteStones(int aIndex,PMSG_REQ_DELETE_STONES * lpMsg)
{
	PMSG_ANS_DELETE_STONES pMsg = {0};

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x07;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	strcpy(pMsg.szUID,lpMsg->szUID);
	pMsg.szUID[10] = 0x00;

	pMsg.bSUCCESS = FALSE;

	if(this->m_EventDB.ExecQuery("SELECT StoneCount FROM T_BLOOD_CASTLE WHERE AccountID='%s'",SQL_ESCAPE(pMsg.szUID)) == FALSE || this->m_EventDB.Fetch() == SQL_NO_DATA)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		int Stones = this->m_EventDB.GetAsInteger("StoneCount");

		this->m_EventDB.Close();

		if(Stones != -1 && Stones >= lpMsg->iStoneCount)
		{
			if(this->m_EventDB.ExecQuery("UPDATE T_BLOOD_CASTLE SET StoneCount = StoneCount - %d WHERE AccountID='%s'",lpMsg->iStoneCount, SQL_ESCAPE(pMsg.szUID)) == FALSE)
			{

			}
			else
			{
				pMsg.bSUCCESS = TRUE;
				pMsg.iStoneCount = Stones - lpMsg->iStoneCount;
			}
		}
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001C9A0 head 0xCE:08
void CDataServerProtocol::EGAns2AnivRegSerial(int aIndex,PMSG_REQ_2ANIV_SERIAL * lpMsg)
{
	PMSG_ANS_2ANIV_SERIAL pMsg = {0};

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x08;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	char szName[11] = {0};
	szName[10] = 0;
	memcpy(szName, lpMsg->szUID, 10);
	pMsg.iINDEX = lpMsg->iINDEX;
	memcpy(pMsg.szUID, szName, 11);

	// dump 14001C9A0: SpaceSyntexCheck, QuoteSpaceSyntexCheck and PercentSyntaxCheck of each serial
	if (SpaceSyntexCheck(lpMsg->SERIAL1) == FALSE || QuoteSpaceSyntexCheck(lpMsg->SERIAL1) == FALSE || PercentSyntaxCheck(lpMsg->SERIAL1) == FALSE)
	{
		pMsg.btIsRegistered = 4;
		DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
		return;
	}

	if (SpaceSyntexCheck(lpMsg->SERIAL2) == FALSE || QuoteSpaceSyntexCheck(lpMsg->SERIAL2) == FALSE || PercentSyntaxCheck(lpMsg->SERIAL2) == FALSE)
	{
		pMsg.btIsRegistered = 4;
		DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
		return;
	}

	if (SpaceSyntexCheck(lpMsg->SERIAL3) == FALSE || QuoteSpaceSyntexCheck(lpMsg->SERIAL3) == FALSE || PercentSyntaxCheck(lpMsg->SERIAL3) == FALSE)
	{
		pMsg.btIsRegistered = 4;
		DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
		return;
	}

	if(this->m_EventDB.ExecQuery("EXEC SP_REG_SERIAL '%s', '%d', '%s', '%s', '%s'",SQL_ESCAPE(lpMsg->szUID),lpMsg->iMEMB_GUID,SQL_ESCAPE(lpMsg->SERIAL1),SQL_ESCAPE(lpMsg->SERIAL2),SQL_ESCAPE(lpMsg->SERIAL3)) && this->m_EventDB.Fetch() != SQL_NO_DATA)
	{
		pMsg.btIsRegistered = (BYTE)this->m_EventDB.GetAsInteger("RegResult");
		pMsg.iGiftNumber = this->m_EventDB.GetAsInteger("F_Register_Section");

		if(pMsg.iGiftNumber == -1)
		{
			pMsg.btIsRegistered = 4;
		}
	}
	else
	{
		pMsg.btIsRegistered = 4;
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001CB60 head 0xCE:09
void CDataServerProtocol::EGAnsResetStoneInfo(int aIndex,PMSG_REQ_RESET_EVENTCHIP * lpMsg)
{
	PMSG_ANS_RESET_EVENTCHIP pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x09;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	char szName[11] = {0};
	szName[10] = 0;
	memcpy(szName, lpMsg->szUID, 10);
	pMsg.iINDEX = lpMsg->iINDEX;
	memcpy(pMsg.szUID, szName, 11);
	pMsg.szUID[10] = 0;

	if(this->m_EventDB.ExecQuery("UPDATE T_BLOOD_CASTLE SET Check_Code = 2 WHERE AccountID = '%s'",SQL_ESCAPE(lpMsg->szUID)) == FALSE)
	{
		pMsg.bSUCCESS = FALSE;
	}
	else
	{
		pMsg.bSUCCESS = TRUE;
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001CC00 head 0xCE:15
void CDataServerProtocol::EGAnsRegCCOfflineGift(int aIndex,PMSG_REQ_REG_CC_OFFLINE_GIFT * lpMsg)
{
	PMSG_ANS_REG_CC_OFFLINE_GIFT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x15;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.wServerCode = lpMsg->wServerCode;
	strcpy(pMsg.szUID,lpMsg->szUID);
	strcpy(pMsg.szNAME,lpMsg->szNAME);
	pMsg.szUID[10] = 0x00;
	pMsg.szNAME[10] = 0x00;
	
	pMsg.iResultCode = 0;

	if(this->m_EventDB.ExecQuery("EXEC SP_REG_CC_OFFLINE_GIFT '%s', '%s', %d",SQL_ESCAPE(lpMsg->szUID),SQL_ESCAPE(lpMsg->szNAME),lpMsg->wServerCode) == FALSE || this->m_EventDB.Fetch() == SQL_NO_DATA)
	{

	}
	else
	{
		pMsg.iResultCode = this->m_EventDB.GetAsInteger("ResultCode");
		if(pMsg.iResultCode != -1)
		{
			this->m_EventDB.GetAsString("GiftName",pMsg.szGIFT_NAME,sizeof(pMsg.szGIFT_NAME) - 1);
		}
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001CD30 head 0xCE:16
void CDataServerProtocol::EGAnsRegDLOfflineGift(int aIndex,PMSG_REQ_REG_DL_OFFLINE_GIFT * lpMsg)
{
	PMSG_ANS_REG_DL_OFFLINE_GIFT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x16;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.wServerCode = lpMsg->wServerCode;
	strcpy(pMsg.szUID,lpMsg->szUID);
	strcpy(pMsg.szNAME,lpMsg->szNAME);
	pMsg.szUID[10] = 0x00;
	pMsg.szNAME[10] = 0x00;
	
	pMsg.iResultCode = 0;

	if(this->m_EventDB.ExecQuery("EXEC SP_REG_DL_OFFLINE_GIFT '%s', '%s', %d",SQL_ESCAPE(lpMsg->szUID),SQL_ESCAPE(lpMsg->szNAME),lpMsg->wServerCode) == FALSE || this->m_EventDB.Fetch() == SQL_NO_DATA)
	{

	}
	else
	{
		pMsg.iResultCode = this->m_EventDB.GetAsInteger("ResultCode");
		if(pMsg.iResultCode != -1)
		{
			this->m_EventDB.GetAsString("GiftName",pMsg.szGIFT_NAME,sizeof(pMsg.szGIFT_NAME));
		}
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001CE60 head 0xCE:17
void CDataServerProtocol::EGAnsRegHTOfflineGift(int aIndex,PMSG_REQ_REG_HT_OFFLINE_GIFT * lpMsg)
{
	PMSG_ANS_REG_HT_OFFLINE_GIFT pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x17;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iINDEX = lpMsg->iINDEX;
	pMsg.wServerCode = lpMsg->wServerCode;
	strcpy(pMsg.szUID,lpMsg->szUID);
	strcpy(pMsg.szNAME,lpMsg->szNAME);
	pMsg.szUID[10] = 0x00;
	pMsg.szNAME[10] = 0x00;
	
	pMsg.iResultCode = 0;

	if(this->m_EventDB.ExecQuery("EXEC SP_REG_HT_OFFLINE_GIFT '%s', '%s', %d",SQL_ESCAPE(lpMsg->szUID),SQL_ESCAPE(lpMsg->szNAME),lpMsg->wServerCode) == FALSE || this->m_EventDB.Fetch() == SQL_NO_DATA)
	{

	}
	else
	{
		pMsg.iResultCode = this->m_EventDB.GetAsInteger("ResultCode");
		if(pMsg.iResultCode != -1)
		{
			this->m_EventDB.GetAsString("GiftName",pMsg.szGIFT_NAME,sizeof(pMsg.szGIFT_NAME));
		}
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001D080 head 0xCE:18
void CDataServerProtocol::EGAnsRegLuckyCoin(int aIndex,PMSG_REQ_REGISTER_LUCKYCOIN * lpMsg)
{
	PMSG_ANS_REG_LUCKYCOIN pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x18;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iIndex= lpMsg->iIndex;
	pMsg.Pos = lpMsg->btPos;

	strcpy(pMsg.szUID,lpMsg->szAccountID);
	pMsg.szUID[10] = 0x00;
	pMsg.Result = FALSE;

	if(this->m_EventDB.ExecQuery("UPDATE T_LuckyCoin SET LuckyCoin = LuckyCoin + 1 WHERE AccountID = '%s'",SQL_ESCAPE(pMsg.szUID)))
	{
		this->m_EventDB.Close();

		if(this->m_EventDB.ExecQuery("SELECT LuckyCoin FROM T_LuckyCoin WHERE AccountID='%s'",SQL_ESCAPE(pMsg.szUID)))
		{
			if(this->m_EventDB.Fetch() != SQL_NO_DATA)
			{
				pMsg.LuckyCoins = (short)this->m_EventDB.GetAsInteger("LuckyCoin");

				if(pMsg.LuckyCoins != -1)
				{
					pMsg.Result = TRUE;
				}
			}
		}
	}

	this->m_EventDB.Close();

	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001CF90 head 0xCE:19
void CDataServerProtocol::EGAnsLuckyCoinInfo(int aIndex,PMSG_REQ_LUCKYCOIN * lpMsg)
{
	int test = SQL_NO_DATA;
	PMSG_ANS_LUCKYCOIN pMsg;

	pMsg.h.c = 0xC1;
	pMsg.h.headcode = 0xCE;
	pMsg.h.subcode = 0x19;
	pMsg.h.size = sizeof(pMsg);

	pMsg.iIndex= lpMsg->iIndex;
	memcpy(pMsg.szUID,lpMsg->szUID, sizeof(pMsg.szUID));
	pMsg.szUID[10] = 0;

	if(this->m_EventDB.ExecQuery("SELECT LuckyCoin FROM T_LuckyCoin WHERE AccountID='%s'",SQL_ESCAPE(lpMsg->szUID)) == FALSE)
	{
		pMsg.LuckyCoins = 0;
	}
	else
	{
		if(this->m_EventDB.Fetch() != SQL_NO_DATA)
		{
			pMsg.LuckyCoins = (short)this->m_EventDB.GetAsInteger("LuckyCoin");
		}
		else
		{
			this->m_EventDB.Close();
			if(this->m_EventDB.ExecQuery("INSERT INTO T_LuckyCoin (AccountID) VALUES ('%s')",SQL_ESCAPE(pMsg.szUID)) == FALSE)
			{
				pMsg.LuckyCoins = 0;
			}
			else
			{
				pMsg.LuckyCoins = 0;
			}
		}
	}

	this->m_EventDB.Close();
	DataSend(aIndex,(LPBYTE)&pMsg,sizeof(pMsg), __FUNCTION__);
}

// 14001D1D0 head 0xCE:20
void CDataServerProtocol::EGReqSantaCheck(int aIndex, PMSG_REQ_SANTACHECK * aRecv)
{
	PMSG_ANS_SANTACHECK pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xCE, 0x20, sizeof(pMsg));

	pMsg.aIndex = aRecv->aIndex;
	pMsg.gGameServerCode = aRecv->gGameServerCode;
	memcpy(pMsg.AccountID, aRecv->AccountID, 11);

	this->m_EventDB.ExecQuery("EXEC SP_SANTA_CHECK '%s'", SQL_ESCAPE(aRecv->AccountID));
	this->m_EventDB.Fetch();

	pMsg.Result = this->m_EventDB.GetAsInteger("Result");
	pMsg.UseCount = this->m_EventDB.GetAsInteger("VisitCount");

	this->m_EventDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
}

// 14001D2C0 head 0xCE:21
void CDataServerProtocol::EGReqSantaGift(int aIndex, PMSG_REQ_SANTAGIFT * aRecv)
{
	PMSG_ANS_SANTAGIFT pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xCE, 0x21, sizeof(pMsg));

	pMsg.aIndex = aRecv->aIndex;
	pMsg.gGameServerCode = aRecv->gGameServerCode;
	memcpy(pMsg.AccountID, aRecv->AccountID, 11);

	this->m_EventDB.ExecQuery("EXEC SP_SANTA_GIFT '%s', %d", SQL_ESCAPE(aRecv->AccountID), aRecv->gGameServerCode);
	this->m_EventDB.Fetch();

	pMsg.Result = this->m_EventDB.GetAsInteger("Result");
	pMsg.UseCount = this->m_EventDB.GetAsInteger("VisitCount");

	this->m_EventDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
}
// ---------------------------------------------------------------------------------------------
// 0xD0 period items and lucky items
// ---------------------------------------------------------------------------------------------

// 14001A550 head 0xD0:01
void CDataServerProtocol::DGAnsPeriodItemExInsert(int aIndex, PMSG_REQ_PERIODITEMEX_INSERT * aRecv)
{
	PMSG_ANS_PERIODITEMEX_INSERT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x01, sizeof(pMsg));

	if ( this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodItemInsertEx %d, '%s', %d, %d, %d, %d, %d, %I64d, %d, %I64d, %I64d",
		aRecv->dwUserGuid, SQL_ESCAPE(aRecv->chCharacterName), aRecv->btItemType, aRecv->wItemCode, aRecv->btEffectCategory,
		aRecv->btEffectType1, aRecv->btEffectType2, aRecv->Serial, aRecv->dwDuration, aRecv->lBuyDate, aRecv->lExpireDate) == FALSE )
	{
		pMsg.btResultCode = 0xFF;
	}
	else
	{
		if ( this->m_PeriodItemDB.Fetch() == SQL_NO_DATA )
		{
			pMsg.btResultCode = 0xFF;
		}
		else
		{
			pMsg.btResultCode = (BYTE)this->m_PeriodItemDB.GetAsInteger(0);
		}

		this->m_PeriodItemDB.Close();
	}

	pMsg.dwUserGuid = aRecv->dwUserGuid;
	pMsg.wUserIndex = aRecv->wUserIndex;
	pMsg.btItemtype = aRecv->btItemType;
	pMsg.wItemCode = aRecv->wItemCode;
	pMsg.btEffectCategory = aRecv->btEffectCategory;
	pMsg.btEffectType1 = aRecv->btEffectType1;
	pMsg.btEffectType2 = aRecv->btEffectType2;
	pMsg.Serial = aRecv->Serial;
	pMsg.dwDuration = aRecv->dwDuration;
	pMsg.lBuyDate = aRecv->lBuyDate;
	pMsg.lExpireDate = aRecv->lExpireDate;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
}

// 14001A6D0 head 0xD0:02
void CDataServerProtocol::DGAnsPeriodItemExDelete(int aIndex, PMSG_REQ_PERIODITEMEX_DELETE * aRecv)
{
	PMSG_ANS_PERIODITEMEX_DELETE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xD0, 0x02, sizeof(pMsg));

	if ( this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodItemDeleteEx %d, '%s', %d, %d, %I64d",
		aRecv->dwUserGuid, SQL_ESCAPE(aRecv->chCharacterName), aRecv->wItemCode, aRecv->btItemType, aRecv->Serial) == FALSE )
	{
		pMsg.btResultCode = 2;
	}
	else
	{
		pMsg.btResultCode = (this->m_PeriodItemDB.Fetch() == SQL_NO_DATA);
	}

	this->m_PeriodItemDB.Close();

	pMsg.dwUserGuid = aRecv->dwUserGuid;
	pMsg.wUserIndex = aRecv->wUserIndex;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
}

// 14001A7A0 head 0xD0:03 (answers C2 D0:03 expired list, C1 D0:05 per item, C1 D0:04 count)
void CDataServerProtocol::DGAnsPeriodItemExSelect(int aIndex, PMSG_REQ_PERIODITEMEX_SELECT * aRecv)
{
	char szName[11] = { 0 };
	memcpy(szName, aRecv->chCharacterName, 10);

	PMSG_ANS_PERIODITEMEX_EXPIRED_ITEMLIST pExpired;
	PMSG_ANS_PERIODITEMEX_LIST_COUNT pCount;
	PMSG_ANS_PERIODITEMEX_LIST pList;

	memset(&pExpired, 0, sizeof(pExpired));
	memset(&pCount, 0, sizeof(pCount));
	memset(&pList, 0, sizeof(pList));

	PHeadSubSetW((LPBYTE)&pExpired, 0xD0, 0x03, sizeof(pExpired));
	PHeadSubSetB((LPBYTE)&pCount, 0xD0, 0x04, sizeof(pCount));
	PHeadSubSetB((LPBYTE)&pList, 0xD0, 0x05, sizeof(pList));

	if ( this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodItemExpiredItemSelectEx %d, '%s'", aRecv->dwUserGuid, SQL_ESCAPE(szName)) == TRUE )
	{
		SQLRETURN Ret = this->m_PeriodItemDB.Fetch();

		while ( Ret != SQL_NO_DATA && Ret != SQL_ERROR )
		{
			pExpired.wItemCode[pExpired.btExpiredItemCount] = (WORD)this->m_PeriodItemDB.GetAsInteger("ItemCode");
			pExpired.Serial[pExpired.btExpiredItemCount] = this->m_PeriodItemDB.GetAsInteger64("SerialCode");
			pExpired.btExpiredItemCount++;

			if ( pExpired.btExpiredItemCount >= DS_MAX_PERIOD_EXPIRED_ITEM )
			{
				break;
			}

			Ret = this->m_PeriodItemDB.Fetch();
		}
	}

	this->m_PeriodItemDB.Close();

	pExpired.wUserIndex = aRecv->wUserIndex;
	DataSend(aIndex, (LPBYTE)&pExpired, sizeof(pExpired), __FUNCTION__);

	pCount.wUserIndex = aRecv->wUserIndex;
	pCount.dwUserGuid = aRecv->dwUserGuid;
	pCount.btListCount = 0;

	if ( this->m_PeriodItemDB.ExecQuery("EXEC IGC_PeriodItemSelectEx %d, '%s'", aRecv->dwUserGuid, SQL_ESCAPE(szName)) != TRUE )
	{
		pCount.btResult = 0xFD;
	}
	else
	{
		SQLRETURN Ret = this->m_PeriodItemDB.Fetch();

		while ( Ret != SQL_NO_DATA && Ret != SQL_ERROR )
		{
			int iResult = this->m_PeriodItemDB.GetAsInteger(0);

			if ( iResult < 0 )
			{
				pCount.btResult = (BYTE)iResult;
				break;
			}

			pList.dwUserGuid = aRecv->dwUserGuid;
			pList.wUserIndex = aRecv->wUserIndex;
			pList.btUsedInfo = 1;
			pList.wItemCode = (WORD)this->m_PeriodItemDB.GetAsInteger("ItemCode");
			pList.btItemType = (BYTE)this->m_PeriodItemDB.GetAsInteger("ItemType");
			pList.btEffectType1 = (BYTE)this->m_PeriodItemDB.GetAsInteger("EffectType1");
			pList.btEffectType2 = (BYTE)this->m_PeriodItemDB.GetAsInteger("EffectType2");
			pList.btEffectCategory = (BYTE)this->m_PeriodItemDB.GetAsInteger("OptionType");
			pList.Serial = this->m_PeriodItemDB.GetAsInteger64("SerialCode");
			pList.lItemBuyDate = this->m_PeriodItemDB.GetAsInteger64("BuyDateConvert");
			pList.lItemExpireDate = this->m_PeriodItemDB.GetAsInteger64("ExpireDateConvert");

			DataSend(aIndex, (LPBYTE)&pList, sizeof(pList), __FUNCTION__);

			pCount.btListCount++;

			if ( pCount.btListCount >= 100 )
			{
				break;
			}

			Ret = this->m_PeriodItemDB.Fetch();
		}
	}

	this->m_PeriodItemDB.Close();
	DataSend(aIndex, (LPBYTE)&pCount, sizeof(pCount), __FUNCTION__);
}

// 14001F3F0 head 0xD0:20 (answer C2 D4)
void CDataServerProtocol::GDReqLuckyItemSelect(int aIndex, PMSG_REQ_LUCKYITEM_SELECT * lpMsg)
{
	PMSG_LUCKYITME_DB_INFO ItemInfo[DS_MAX_LUCKYITEM];
	memset(ItemInfo, 0, sizeof(ItemInfo));

	BYTE SendData[sizeof(PMSG_ANS_LUCKYITEM_SELECT) + sizeof(ItemInfo)];
	memset(SendData, 0, sizeof(SendData));

	char szName[11] = { 0 };
	memcpy(szName, lpMsg->chCharacterName, 10);

	int iCount = 0;

	this->m_LuckyItemDB.ExecQuery("EXEC IGC_LuckyItemSelect '%s'", SQL_ESCAPE(szName));

	SQLRETURN Ret = this->m_LuckyItemDB.Fetch();

	while ( Ret != SQL_NO_DATA && Ret != SQL_ERROR )
	{
		ItemInfo[iCount].wItemCode = (WORD)this->m_LuckyItemDB.GetAsInteger("ItemCode");
		ItemInfo[iCount].Serial = this->m_LuckyItemDB.GetAsInteger64("ItemSerial");
		ItemInfo[iCount].wDurabilitySmall = (WORD)this->m_LuckyItemDB.GetAsInteger("DurabilitySmall");
		iCount++;

		if ( iCount >= DS_MAX_LUCKYITEM )
		{
			break;
		}

		Ret = this->m_LuckyItemDB.Fetch();
	}

	this->m_LuckyItemDB.Close();

	PMSG_ANS_LUCKYITEM_SELECT * pMsg = (PMSG_ANS_LUCKYITEM_SELECT *)SendData;
	memcpy(SendData + sizeof(PMSG_ANS_LUCKYITEM_SELECT), ItemInfo, iCount * sizeof(PMSG_LUCKYITME_DB_INFO));

	int iSize = sizeof(PMSG_ANS_LUCKYITEM_SELECT) + iCount * sizeof(PMSG_LUCKYITME_DB_INFO);
	PHeadSetW(SendData, 0xD4, iSize);
	pMsg->wUserIndex = lpMsg->wUserIndex;
	pMsg->btResultCode = 0;	// original defect, guarded: the dump (14001F3F0) sends this byte uninitialized
	pMsg->btItemCnt = (BYTE)iCount;

	DataSend(aIndex, SendData, iSize, __FUNCTION__);
}

// 14001F290 head 0xD0:22
void CDataServerProtocol::GDReqLuckyItemInsert(int aIndex, PMSG_REQ_LUCKYITEM_INSERT * lpMsg)
{
	this->m_LuckyItemDB.ExecQuery("EXEC IGC_LuckyItemInsert %d, '%s', %d, %I64d, %d", lpMsg->dwUserGuid, SQL_ESCAPE(lpMsg->szCharName),
		lpMsg->LuckyItemDBInfo.wItemCode, lpMsg->LuckyItemDBInfo.Serial, lpMsg->LuckyItemDBInfo.wDurabilitySmall);
	this->m_LuckyItemDB.Fetch();
	this->m_LuckyItemDB.Close();
}

// 14001F3A0 head 0xD0:23
void CDataServerProtocol::GDReqLuckyItemDelete(int aIndex, PMSG_REQ_LUCKYITEM_DELETE * lpMsg)
{
	// the dump formats the 64-bit serial with "%u" (only the low dword reaches the procedure); %I64u keeps the full serial
	this->m_LuckyItemDB.ExecQuery("EXEC IGC_LuckyItemDelete '%s', %d, %I64u", SQL_ESCAPE(lpMsg->szCharName), lpMsg->wItemCode, lpMsg->Serial);
	this->m_LuckyItemDB.Fetch();
	this->m_LuckyItemDB.Close();
}

// 14001F2F0 head 0xD0:24
void CDataServerProtocol::GDReqLuckyItemInsert2nd(int aIndex, PMSG_REQ_LUCKYITEM_INSERT_2ND * lpMsg)
{
	for ( int i = 0; i < lpMsg->btItemCnt; i++ )
	{
		this->m_LuckyItemDB.ExecQuery("EXEC IGC_LuckyItemInsert %d, '%s', %d, %I64d, %d", lpMsg->dwUserGuid, SQL_ESCAPE(lpMsg->szCharName),
			lpMsg->LuckyItemDBInfo[i].wItemCode, lpMsg->LuckyItemDBInfo[i].Serial, lpMsg->LuckyItemDBInfo[i].wDurabilitySmall);
		this->m_LuckyItemDB.Fetch();
		this->m_LuckyItemDB.Close();
	}
}

// ---------------------------------------------------------------------------------------------
// 0xD1..0xDC cash shop (WCoin / GoblinPoint)
// ---------------------------------------------------------------------------------------------

static const char * DSGetCoinColumn(BYTE btCoinType)
{
	return (btCoinType == 0) ? "WCoin" : "GoblinPoint";
}

// 14001B490 head 0xD1
void CDataServerProtocol::ReqInGameShopPoint(int aIndex, ISHOP_REQ_POINT * aRecv)
{
	ISHOP_ANS_POINT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	this->m_ItemShopDB.ExecQuery("SELECT WCoin, GoblinPoint FROM T_InGameShop_Point WHERE AccountID = '%s'", SQL_ESCAPE(aRecv->AccountID));

	if ( this->m_ItemShopDB.Fetch() == SQL_NO_DATA )
	{
		this->m_ItemShopDB.Close();
		this->m_ItemShopDB.ExecQuery("INSERT INTO T_InGameShop_Point VALUES ('%s', 0.00, 0.00)", SQL_ESCAPE(aRecv->AccountID));
		this->m_ItemShopDB.Close();
		pMsg.WCoin = 0;
		pMsg.GoblinPoint = 0;
	}
	else
	{
		int iWCoin = this->m_ItemShopDB.GetAsInteger("WCoin");
		int iGoblinPoint = this->m_ItemShopDB.GetAsInteger("GoblinPoint");
		pMsg.WCoin = (iWCoin < 0) ? 0 : iWCoin;
		pMsg.GoblinPoint = (iGoblinPoint < 0) ? 0 : iGoblinPoint;
		this->m_ItemShopDB.Close();
	}

	PHeadSetB((LPBYTE)&pMsg, 0xD1, sizeof(pMsg));
	pMsg.aIndex = aRecv->aIndex;
	memcpy(pMsg.AccountID, aRecv->AccountID, 11);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), __FUNCTION__);
}

// 14001AB30 head 0xD2
void CDataServerProtocol::ReqInGameShopItemList(int aIndex, ISHOP_REQ_ITEMLIST * aRecv)
{
	BYTE Buff[0x4000];
	memset(Buff, 0, sizeof(Buff));

	ISHOP_ANS_ITEMLIST * lpMsg = (ISHOP_ANS_ITEMLIST *)Buff;
	ISHOP_ITEMLIST * lpMsgBody = (ISHOP_ITEMLIST *)(Buff + sizeof(ISHOP_ANS_ITEMLIST));

	this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_GetItemsList '%s', %d", SQL_ESCAPE(aRecv->AccountID), aRecv->InvType);

	lpMsg->Count = 0;

	while ( this->m_ItemShopDB.Fetch() != SQL_NO_DATA )
	{
		ISHOP_ITEMLIST * lpItem = &lpMsgBody[lpMsg->Count];

		lpItem->UniqueCode = this->m_ItemShopDB.GetAsInteger("UniqueCode");
		lpItem->AuthCode = this->m_ItemShopDB.GetAsInteger("AuthCode");
		lpItem->UniqueID1 = this->m_ItemShopDB.GetAsInteger("UniqueID1");
		lpItem->UniqueID2 = this->m_ItemShopDB.GetAsInteger("UniqueID2");
		lpItem->UniqueID3 = this->m_ItemShopDB.GetAsInteger("UniqueID3");
		lpItem->InventoryType = (BYTE)this->m_ItemShopDB.GetAsInteger("InventoryType");

		if ( aRecv->InvType == 2 )
		{
			this->m_ItemShopDB.GetAsString("GiftName", lpItem->GiftName, sizeof(lpItem->GiftName));
			this->m_ItemShopDB.GetAsString("Message", lpItem->Message, sizeof(lpItem->Message));
		}

		lpMsg->Count++;

		if ( lpMsg->Count >= DS_ISHOP_MAX_ITEMLIST )
		{
			break;
		}
	}

	int PacketSize = sizeof(ISHOP_ANS_ITEMLIST) + lpMsg->Count * sizeof(ISHOP_ITEMLIST);

	lpMsg->Result = 1;
	this->m_ItemShopDB.Close();

	PHeadSubSetW(Buff, 0xD2, 0x02, PacketSize);
	lpMsg->aIndex = aRecv->aIndex;
	lpMsg->InvType = aRecv->InvType;
	lpMsg->InvNum = aRecv->InvNum;
	memcpy(lpMsg->AccountID, aRecv->AccountID, 11);

	DataSend(aIndex, Buff, PacketSize, __FUNCTION__);
}

// 14001AD70 head 0xD4
void CDataServerProtocol::ReqInGameShopCharacterCardBuy(int aIndex, ISHOP_CHARCARD_BUY * aRecv)
{
	static const char * szColumn[13] =
	{
		"Summoner", "RageFighter", "GrowLancer", "MagicGladiator", "DarkLord", "RuneWizard", "Slayer",
		"GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader",
	};

	if ( aRecv->Type < 13 )
	{
		this->m_ItemShopDB.ExecQuery("UPDATE AccountCharacter SET %s=1 WHERE Id = '%s'", szColumn[aRecv->Type], SQL_ESCAPE(aRecv->AccountID));
	}

	this->m_ItemShopDB.Close();
}

// 14001AE50 head 0xD5
void CDataServerProtocol::ReqInGameShopItemBuy(int aIndex, ISHOP_ITEM_BUY * aRecv)
{
	ISHOP_ITEM_BUYANS pResult;
	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xD5, sizeof(pResult));

	pResult.aIndex = aRecv->aIndex;
	memcpy(pResult.AccountID, aRecv->AccountID, 11);

	this->m_ItemShopDB.ExecQuery("SELECT %s AS Result FROM T_InGameShop_Point WHERE AccountID = '%s'", DSGetCoinColumn(aRecv->CoinType), SQL_ESCAPE(aRecv->AccountID));
	this->m_ItemShopDB.Fetch();
	int Coin = this->m_ItemShopDB.GetAsInteger("Result");
	this->m_ItemShopDB.Close();

	if ( Coin < aRecv->Price )
	{
		pResult.Result = 2;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_AddItem '%s', %d, %d, %d, %d, \"%s\"", SQL_ESCAPE(aRecv->AccountID), aRecv->ID1, aRecv->ID2, aRecv->ID3, 1, SQL_ESCAPE_DQ(aRecv->szExtra));
	this->m_ItemShopDB.Fetch();

	if ( this->m_ItemShopDB.GetAsInteger("Result") != 1 )
	{
		this->m_ItemShopDB.Close();
		pResult.Result = 3;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.Close();

	Coin -= aRecv->Price;
	this->m_ItemShopDB.ExecQuery("UPDATE T_InGameShop_Point SET %s = %d WHERE AccountID = '%s'", DSGetCoinColumn(aRecv->CoinType), Coin, SQL_ESCAPE(aRecv->AccountID));

	this->m_ItemShopLogDB.ExecQuery("INSERT INTO T_InGameShop_Log (AccountID, ID1, ID2, ID3, Price, CoinType, BuyDate, BuyType) VALUES ('%s', %d, %d, %d, %d, %d, GETDATE(), '%s')",
		SQL_ESCAPE(aRecv->AccountID), aRecv->ID1, aRecv->ID2, aRecv->ID3, aRecv->Price, aRecv->CoinType, "Single Item Buy");

	pResult.ID1 = aRecv->ID1;
	pResult.ID2 = aRecv->ID2;
	pResult.ID3 = aRecv->ID3;
	pResult.Result = 1;

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
}

// 14001B060 head 0xD6
void CDataServerProtocol::ReqInGameShopItemGift(int aIndex, ISHOP_ITEM_GIFT * aRecv)
{
	ISHOP_ITEM_GIFTANS pResult;
	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xD6, sizeof(pResult));

	pResult.aIndex = aRecv->aIndex;
	memcpy(pResult.AccountID, aRecv->AccountID, 11);

	if ( SQLSyntexCheck(aRecv->TargetName) == FALSE || SQLSyntexCheck(aRecv->Message) == FALSE ||
		PercentSyntaxCheck(aRecv->TargetName) == FALSE || PercentSyntaxCheck(aRecv->Message) == FALSE )
	{
		pResult.Result = 3;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.ExecQuery("SELECT %s AS Result FROM T_InGameShop_Point WHERE AccountID = '%s'", DSGetCoinColumn(aRecv->CoinType), SQL_ESCAPE(aRecv->AccountID));
	this->m_ItemShopDB.Fetch();
	int Coin = this->m_ItemShopDB.GetAsInteger("Result");
	this->m_ItemShopDB.Close();

	if ( Coin < aRecv->Price )
	{
		pResult.Result = 2;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.ExecQuery("EXEC IGC_IBS_CheckGiftTarget '%s'", SQL_ESCAPE(aRecv->TargetName));
	this->m_ItemShopDB.Fetch();

	if ( this->m_ItemShopDB.GetAsInteger("Result") == 3 )
	{
		this->m_ItemShopDB.Close();
		pResult.Result = 3;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.Close();

	Coin -= aRecv->Price;

	this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_AddGift '%s', %d, %d, %d, %d, '%s', '%s', \"%s\"", SQL_ESCAPE(aRecv->TargetName), aRecv->ID1, aRecv->ID2, aRecv->ID3, 2,
		SQL_ESCAPE(aRecv->Name), SQL_ESCAPE(aRecv->Message), SQL_ESCAPE_DQ(aRecv->szExtra));
	this->m_ItemShopDB.Fetch();

	pResult.Result = (BYTE)this->m_ItemShopDB.GetAsInteger("Result");
	pResult.ID1 = aRecv->ID1;
	pResult.ID2 = aRecv->ID2;
	pResult.ID3 = aRecv->ID3;

	this->m_ItemShopDB.Close();

	if ( pResult.Result == 1 )
	{
		this->m_ItemShopDB.ExecQuery("UPDATE T_InGameShop_Point SET %s = %d WHERE AccountID = '%s'", DSGetCoinColumn(aRecv->CoinType), Coin, SQL_ESCAPE(aRecv->AccountID));
		this->m_ItemShopDB.Close();

		this->m_ItemShopLogDB.ExecQuery("INSERT INTO T_InGameShop_Log (AccountID, ID1, ID2, ID3, Price, CoinType, BuyDate, BuyType) VALUES ('%s', %d, %d, %d, %d, %d, GETDATE(), '%s')",
			SQL_ESCAPE(aRecv->AccountID), aRecv->ID1, aRecv->ID2, aRecv->ID3, aRecv->Price, aRecv->CoinType, "Single Item Gift");
		this->m_ItemShopLogDB.Close();
	}

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
}

// 14001B5E0 head 0xD7:00
void CDataServerProtocol::ReqInGameShopAddPoint(int aIndex, ISHOP_POINT_ADD * aRecv)
{
	this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_AddCoin '%s', %d, %f", SQL_ESCAPE(aRecv->AccountID), aRecv->Type, (double)aRecv->Coin);
	this->m_ItemShopDB.Close();
}

// 14001B620 head 0xD7:01
void CDataServerProtocol::ReqInGameShopDecPoint(int aIndex, ISHOP_POINT_ADD * aRecv)
{
	this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_DecCoin '%s', %d, %f", SQL_ESCAPE(aRecv->AccountID), aRecv->Type, (double)aRecv->Coin);
	this->m_ItemShopDB.Close();
}

// 14001B660 head 0xD8:01 (answer C1 D5)
void CDataServerProtocol::ReqInGameShopPackageBuy(int aIndex, LPBYTE aRecv)
{
	ISHOP_ITEM_BUY_PACKAGE * lpMsg = (ISHOP_ITEM_BUY_PACKAGE *)aRecv;
	ISHOP_ITEM_PACKAGE * lpItem = (ISHOP_ITEM_PACKAGE *)(aRecv + sizeof(ISHOP_ITEM_BUY_PACKAGE));

	ISHOP_ITEM_BUYANS pResult;
	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xD5, sizeof(pResult));

	pResult.aIndex = lpMsg->aIndex;
	memcpy(pResult.AccountID, lpMsg->AccountID, 11);

	this->m_ItemShopDB.ExecQuery("SELECT %s AS Result FROM T_InGameShop_Point WHERE AccountID = '%s'", DSGetCoinColumn(lpMsg->CoinType), SQL_ESCAPE(lpMsg->AccountID));
	this->m_ItemShopDB.Fetch();
	int Coin = this->m_ItemShopDB.GetAsInteger("Result");
	this->m_ItemShopDB.Close();

	if ( Coin < lpMsg->Price )
	{
		pResult.Result = 2;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	Coin -= lpMsg->Price;

	pResult.Result = 1;
	pResult.ID1 = lpItem[0].ID1;
	pResult.ID2 = lpItem[0].ID2;
	pResult.ID3 = lpItem[0].ID3;

	this->m_ItemShopDB.ExecQuery("UPDATE T_InGameShop_Point SET %s = %d WHERE AccountID = '%s'", DSGetCoinColumn(lpMsg->CoinType), Coin, SQL_ESCAPE(lpMsg->AccountID));
	this->m_ItemShopDB.Close();

	for ( int i = 0; i < lpMsg->Count; i++ )
	{
		this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_AddItem '%s', %d, %d, %d, %d, \"%s\"", SQL_ESCAPE(lpMsg->AccountID), lpItem[i].ID1, lpItem[i].ID2, lpItem[i].ID3, 1, SQL_ESCAPE_DQ(lpItem[i].szExtra));
		this->m_ItemShopDB.Fetch();
		this->m_ItemShopDB.Close();

		this->m_ItemShopLogDB.ExecQuery("INSERT INTO T_InGameShop_Log (AccountID, ID1, ID2, ID3, Price, CoinType, BuyDate, BuyType) VALUES ('%s', %d, %d, %d, %d, %d, GETDATE(), '%s')",
			SQL_ESCAPE(lpMsg->AccountID), lpItem[i].ID1, lpItem[i].ID2, lpItem[i].ID3, lpMsg->Price, lpMsg->CoinType, "Package Item Buy");
		this->m_ItemShopLogDB.Close();
	}

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
}

// 14001B890 head 0xD8:02 (answer C1 D6)
void CDataServerProtocol::ReqInGameShopPackageGift(int aIndex, LPBYTE aRecv)
{
	ISHOP_ITEM_GIFT_PACKAGE * lpMsg = (ISHOP_ITEM_GIFT_PACKAGE *)aRecv;
	ISHOP_ITEM_PACKAGE * lpItem = (ISHOP_ITEM_PACKAGE *)(aRecv + sizeof(ISHOP_ITEM_GIFT_PACKAGE));

	ISHOP_ITEM_GIFTANS pResult;
	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xD6, sizeof(pResult));

	pResult.aIndex = lpMsg->aIndex;
	memcpy(pResult.AccountID, lpMsg->AccountID, 11);

	if ( SQLSyntexCheck(lpMsg->TargetName) == FALSE || SQLSyntexCheck(lpMsg->Message) == FALSE ||
		PercentSyntaxCheck(lpMsg->TargetName) == FALSE || PercentSyntaxCheck(lpMsg->Message) == FALSE )
	{
		pResult.Result = 3;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.ExecQuery("SELECT %s AS Result FROM T_InGameShop_Point WHERE AccountID = '%s'", DSGetCoinColumn(lpMsg->CoinType), SQL_ESCAPE(lpMsg->AccountID));
	this->m_ItemShopDB.Fetch();
	int Coin = this->m_ItemShopDB.GetAsInteger("Result");
	this->m_ItemShopDB.Close();

	if ( Coin < lpMsg->Price )
	{
		pResult.Result = 2;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.ExecQuery("EXEC IGC_IBS_CheckGiftTarget '%s'", SQL_ESCAPE(lpMsg->TargetName));
	this->m_ItemShopDB.Fetch();

	if ( this->m_ItemShopDB.GetAsInteger("Result") == 3 )
	{
		this->m_ItemShopDB.Close();
		pResult.Result = 3;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
		return;
	}

	this->m_ItemShopDB.Close();

	Coin -= lpMsg->Price;

	pResult.Result = 1;
	pResult.ID1 = lpItem[0].ID1;
	pResult.ID2 = lpItem[0].ID2;
	pResult.ID3 = lpItem[0].ID3;

	this->m_ItemShopDB.ExecQuery("UPDATE T_InGameShop_Point SET %s = %d WHERE AccountID = '%s'", DSGetCoinColumn(lpMsg->CoinType), Coin, SQL_ESCAPE(lpMsg->AccountID));
	this->m_ItemShopDB.Close();

	for ( int i = 0; i < lpMsg->Count; i++ )
	{
		this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_AddGift '%s', %d, %d, %d, %d, '%s', '%s', \"%s\"", SQL_ESCAPE(lpMsg->TargetName), lpItem[i].ID1, lpItem[i].ID2, lpItem[i].ID3, 2,
			SQL_ESCAPE(lpMsg->Name), SQL_ESCAPE(lpMsg->Message), SQL_ESCAPE_DQ(lpItem[i].szExtra));
		this->m_ItemShopDB.Fetch();
		this->m_ItemShopDB.Close();

		this->m_ItemShopLogDB.ExecQuery("INSERT INTO T_InGameShop_Log (AccountID, ID1, ID2, ID3, Price, CoinType, BuyDate, BuyType) VALUES ('%s', %d, %d, %d, %d, %d, GETDATE(), '%s')",
			SQL_ESCAPE(lpMsg->AccountID), lpItem[i].ID1, lpItem[i].ID2, lpItem[i].ID3, lpMsg->Price, lpMsg->CoinType, "Package Item Gift");
		this->m_ItemShopLogDB.Close();
	}

	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size, __FUNCTION__);
}

// 14001B330 head 0xD9
void CDataServerProtocol::ReqInGameShopItemUse(int aIndex, ISHOP_ITEM_USE * aRecv)
{
	ISHOP_ITEM_USEANS pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0xD9, sizeof(pMsg));

	this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_GetItemToUse '%s', %d, %d", SQL_ESCAPE(aRecv->AccountID), aRecv->UniqueCode, aRecv->AuthCode);
	this->m_ItemShopDB.Fetch();

	pMsg.Result = (BYTE)this->m_ItemShopDB.GetAsInteger("Result");
	pMsg.aIndex = aRecv->aIndex;
	pMsg.UniqueCode = aRecv->UniqueCode;
	pMsg.AuthCode = aRecv->AuthCode;

	if ( pMsg.Result == 1 )
	{
		pMsg.ID1 = this->m_ItemShopDB.GetAsInteger("UniqueID1");
		pMsg.ID2 = this->m_ItemShopDB.GetAsInteger("UniqueID2");
		pMsg.ID3 = this->m_ItemShopDB.GetAsInteger("UniqueID3");
	}

	this->m_ItemShopDB.Close();

	memcpy(pMsg.AccountID, aRecv->AccountID, 11);
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size, __FUNCTION__);
}

// 14001D190 head 0xDA
void CDataServerProtocol::ReqSetExpandedWarehouse(int aIndex, SDHP_EXPANDEDWAREHOUSE_SET * aRecv)
{
	if ( aRecv->ExpansionType == 2 )
	{
		this->m_CharDB.ExecQuery("UPDATE AccountCharacter SET WarehouseExpansion=%d WHERE Id='%s'", aRecv->ExpansionLevel, SQL_ESCAPE(aRecv->AccountID));
	}
	else if ( aRecv->ExpansionType == 1 )
	{
		this->m_CharDB.ExecQuery("UPDATE Character SET InventoryExpansion=%d WHERE Name='%s'", aRecv->ExpansionLevel, SQL_ESCAPE(aRecv->AccountID));
	}
}

// 14001BB70 head 0xDB
void CDataServerProtocol::ReqInGameShopItemDelete(int aIndex, ISHOP_ITEM_DELETE * aRecv)
{
	this->m_ItemShopDB.ExecQuery("EXEC WZ_IBS_DeleteItem '%s', %d, %d", SQL_ESCAPE(aRecv->AccountID), aRecv->UniqueCode, aRecv->AuthCode);
	this->m_ItemShopDB.Close();
}

// 14001BBB0 head 0xDC
void CDataServerProtocol::ReqInGameShopItemRollbackUse(int aIndex, ISHOP_ITEM_ROLLBACK * aRecv)
{
	this->m_ItemShopDB.ExecQuery("SELECT UsedItem FROM T_InGameShop_Items WHERE UniqueCode = %d AND AuthCode = %d AND AccountID = '%s'", aRecv->UniqueCode, aRecv->AuthCode, SQL_ESCAPE(aRecv->AccountID));
	this->m_ItemShopDB.Fetch();

	int iUsedFlag = this->m_ItemShopDB.GetAsInteger("UsedItem");

	this->m_ItemShopDB.Close();

	if ( iUsedFlag == 1 )
	{
		this->m_ItemShopDB.ExecQuery("UPDATE T_InGameShop_Items SET UsedItem = 0 WHERE UniqueCode = %d AND AuthCode = %d AND AccountID = '%s'", aRecv->UniqueCode, aRecv->AuthCode, SQL_ESCAPE(aRecv->AccountID));
	}
}

// ---------------------------------------------------------------------------------------------
// 0xAE / 0xAF MuHelper, 0xBE / 0xBF MuHelperPlus (Character.MuHelperData / MuHelperPlusData)
// ---------------------------------------------------------------------------------------------

static void DSMuHelperDataLoad(CQuery & Query, int aIndex, MUBOT_DATA * aRecv, BYTE btHead, const char * szColumn)
{
	MUBOT_DATA pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, btHead, sizeof(pMsg));

	char szAccountID[11] = { 0 };
	char szName[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);
	memcpy(szName, aRecv->Name, 10);

	char szQuery[256];
	wsprintf(szQuery, "SELECT %s FROM Character WHERE AccountID = '%s' AND Name = '%s'", szColumn, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName));

	if ( Query.GetAsBinary(szQuery, pMsg.MuBotData, sizeof(pMsg.MuBotData)) < sizeof(pMsg.MuBotData) )
	{
		memset(pMsg.MuBotData, -1, sizeof(pMsg.MuBotData));
	}

	pMsg.aIndex = aRecv->aIndex;
	memcpy(pMsg.AccountID, szAccountID, 11);
	memcpy(pMsg.Name, szName, 11);
	pMsg.btUnk = 0;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), (char *)__FUNCTION__);
}

static void DSMuHelperDataSave(CQuery & Query, MUBOT_DATA * aRecv, const char * szColumn)
{
	char szAccountID[11] = { 0 };
	char szName[11] = { 0 };
	memcpy(szAccountID, aRecv->AccountID, 10);
	memcpy(szName, aRecv->Name, 10);

	char szQuery[256];
	wsprintf(szQuery, "UPDATE Character SET %s=? WHERE AccountID = '%s' AND Name = '%s'", szColumn, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName));
	Query.SetAsBinary(szQuery, aRecv->MuBotData, sizeof(aRecv->MuBotData));
}

// 14001BEF0 head 0xAE
void CDataServerProtocol::ReqMuHelperDataLoad(int aIndex, MUBOT_DATA * aRecv)
{
	DSMuHelperDataLoad(this->m_MuHelperDB, aIndex, aRecv, 0xAE, "MuHelperData");
}

// 14001C060 head 0xAF
void CDataServerProtocol::ReqMuHelperDataSave(int aIndex, MUBOT_DATA * aRecv)
{
	DSMuHelperDataSave(this->m_MuHelperDB, aRecv, "MuHelperData");
}

// 14001C110 head 0xBE
void CDataServerProtocol::ReqMuHelperPlusDataLoad(int aIndex, MUBOT_DATA * aRecv)
{
	DSMuHelperDataLoad(this->m_MuHelperDB, aIndex, aRecv, 0xBE, "MuHelperPlusData");
}

// 14001C280 head 0xBF
void CDataServerProtocol::ReqMuHelperPlusDataSave(int aIndex, MUBOT_DATA * aRecv)
{
	DSMuHelperDataSave(this->m_MuHelperDB, aRecv, "MuHelperPlusData");
}
