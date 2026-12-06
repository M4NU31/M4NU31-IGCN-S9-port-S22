// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// MultiCheckSum.cpp 
// GS-N 0.99.60T 0x00523EC7 Status : Completed :)
//	GS-N	1.00.18	JPN	0x00595CA0	-	Completed

#include "stdafx.h"
#include "MultiCheckSum.h"
#include "TLog.h"
#include "user.h"

CMultiCheckSum g_MultiChecksum;

CMultiCheckSum::CMultiCheckSum()
{
	this->Init();
}

CMultiCheckSum::~CMultiCheckSum()
{
	return;
}

void CMultiCheckSum::Init()
{
	for (int i=0; i < MAX_MULTICHECKSUM; i++)
	{
		this->m_dwLoaded[i]=0;
	}
	this->m_sFilePath[0]=0;
}

int CMultiCheckSum::LoadFile()
{
	char filenames[256];
	int i;

	for (i=0; i<MAX_MULTICHECKSUM; i++)
	{
		if (i == 0)
		{
			wsprintf(filenames, "%s\\CheckSum.dat", this->m_sFilePath);
		}
		else
		{
			wsprintf(filenames, "%s\\CheckSum%d.dat", this->m_sFilePath, i);
		}
		if (this->LoadFile(filenames, i)  != 0)
		{
			this->m_dwLoaded[i]=1;
			g_Log.Add("Load Checksum file : %s", filenames);
		}
	}
	return 1;
}

BOOL CMultiCheckSum::LoadFile(char* filename, int index)
{
	FILE* fp;
	
	fp=fopen(filename, "rb");

	if (fp == 0)
	{
		return 0;
	}

	fread(this->m_dwgCheckSum[index], sizeof(m_dwgCheckSum[index]), 1, fp);
	fclose(fp);
	return TRUE;
}
	

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

