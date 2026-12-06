#pragma warning ( disable : 4786 )

#if !defined(AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
#define AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define TRACE_PACKET 0	
#define MAX_TYPE_PLAYER 8
#define MAX_NUMBER_MAP 101
#define CHECK_LIMIT(value, limit) (((value)< 0)?FALSE:((value)> limit-1)?FALSE:TRUE)
#define AUTO_REG 0
// S22: version string of the dump (log "eDataServer version: %s ..." and window title)
#define DATASERVER_VERSION "22.1.1.0"


// Windows Header Files:
#include <windows.h>
#include <winsock2.h>
#include <commctrl.h>
#include <sql.h>
#include <sqltypes.h>
#include <sqlext.h>
#include "dbghelp.h"

#pragma comment ( lib , "comctl32.lib" )
#pragma comment ( lib , "WS2_32.lib" )
//#pragma comment ( lib , "cryptlib.lib" )
#pragma warning (disable : 4244)
#pragma warning (disable : 4819)
#pragma warning (disable : 4996)
// C RunTime Header Files
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#include <time.h>
#include <stdio.h>
#include <vector>
#include <map>
#include <queue>
#include <list>
#include <set>
#include <string>
#include <algorithm>
#include <pugixml.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/exception_ptr.hpp>	// boost 1.63, its static bad_alloc_/bad_exception_ objects are in the dump

// Local Header Files
#include "prodef.h"
#include "Base.h"
#include "TColor.h"
#include "TLog.h"
#include "Config.h"
#include "Query.h"
#include "TServerInfoDisplayer.h"
#include "MapServerManager.h"
#include "CrashDump.h"
#include "DataServer.h"

#endif 


