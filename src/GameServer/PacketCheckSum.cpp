//////////////////////////////////////////////////////////////////////
// PacketCheckSum.cpp
#include "stdafx.h"
#include "PacketCheckSum.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
// GS-N 0.99.60T 0x00452B80
// GS-N	1.00.18	JPN	0x00461F60	-	Completed

CPacketCheckSum gPacketCheckSum;


CPacketCheckSum::CPacketCheckSum()
{
	this->PaketChecksum = NULL;
}



CPacketCheckSum::~CPacketCheckSum()
{
	delete [] PaketChecksum;
	return;
}


// S22 IGC.GameServer_R_dump.exe sub_1405A8CC0 (ReadEventInfo, virtualized caller): ObjectMax x 0x58 checksum entries and
// the clear / average tables at 0. Defect of the original, fixed: the dump clears only the first 8 bytes of the new array
// (memset with the pointer size, 1405A8D50); here every entry starts at 0
void CPacketCheckSum::Init()
{
	if ( this->PaketChecksum != NULL )
	{
		delete [] this->PaketChecksum;
	}

	this->PaketChecksum = new PAKETCHECKSUM[g_ConfigRead.server.GetObjectMax()];

	this->m_ChecksumTableAllClearState = 0;
	memset(this->m_ChecksumTableClearState, 0, sizeof(this->m_ChecksumTableClearState));
	memset(this->m_ChecksumTableAVGCount, 0, sizeof(this->m_ChecksumTableAVGCount));
	memset(this->m_ChecksumTableAVG, 0, sizeof(this->m_ChecksumTableAVG));
	memset(this->PaketChecksum, 0, sizeof(PAKETCHECKSUM) * g_ConfigRead.server.GetObjectMax());
}



void CPacketCheckSum::Check(int aIndex)
{
	if ( aIndex < 0 || aIndex > g_ConfigRead.server.GetObjectMax()-1)
	{
		return;
	}

	for ( int i=0 ; i<MAX_PACKET_CHECKSUM_FUNCTION_INDEX ; i++)
	{
		if ( this->PaketChecksum[aIndex].Check[i] == 0 )
		{
			char szPacketError[256];

			g_Log.Add("PacketCheckSum Error [%d][%s][%s] %d",
				aIndex, gObj[aIndex].AccountID, gObj[aIndex].Name, i);
			
			wsprintf(szPacketError, "PacketCheckSum Error %d", i);

			this->ClearCheckSum(aIndex);

			if ( gDisconnectHackUser != FALSE )
			{
				gObjCloseSet(aIndex, 0);
			}

			return;
		}
	}

	g_Log.Add("Check PacketCheckSum [%d][%s][%s]", aIndex, gObj[aIndex].AccountID, gObj[aIndex].Name);
	this->ClearCheckSum(aIndex);
}


void CPacketCheckSum::ClearCheckSum(int aIndex)
{
	memset(&this->PaketChecksum[aIndex], 0, sizeof(PAKETCHECKSUM) );
}


BOOL CPacketCheckSum::Add(int aIndex, int funcindex, DWORD checksum)
{
	if ( aIndex < 0 || aIndex > g_ConfigRead.server.GetObjectMax()-1)
	{
		return FALSE;
	}

	if ( this->m_ChecksumTableAllClearState == 0 )
	{
		this->PaketChecksum[aIndex].Check[funcindex] = checksum;
		return TRUE;
	}
	
	if ( this->m_ChecksumTable[funcindex] == checksum )
	{
		this->PaketChecksum[aIndex].Check[funcindex] = checksum;
	}
	else
	{
		char szPacketError[256];

		g_Log.Add("PacketCheckSum : Compare Fail : [%d][%s][%s] (%d,%d)", aIndex,
			gObj[aIndex].AccountID, gObj[aIndex].Name, funcindex, checksum);

		wsprintf(szPacketError, "PacketCheckSum : Compare Fail : (%d,%d)", funcindex, checksum);

		if ( gDisconnectHackUser != FALSE )
		{
			gObjCloseSet(aIndex, 0);
		}
	}

	return TRUE;
}





//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

