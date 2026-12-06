//////////////////////////////////////////////////////////////////////
// CustomRank.cpp
#include "stdafx.h"
#include <memory>
#include "CustomRank.h"
#include "HookManager.h"
#include "MainPatch.h"
#include "ServerInfo.h"
#include "..\Library\Pugixml\src\pugixml.hpp"

CCustomRank gCustomRank;

// dump 10D2E2E0
CCustomRank::CCustomRank()
{
	for (int i = 0; i < MAX_CUSTOM_RANK; i++)
	{
		this->m_Rank[i].Index = -1;
	}

	memset(this->m_szPath, 0, sizeof(this->m_szPath));

	this->m_iNextBitmap = CUSTOMRANK_FIRST_BITMAP;
	this->m_iFrame = 0;
}

// dump 10D2E330
CCustomRank::~CCustomRank()
{
}

// dump 10D2E3B0: CustomRank.bmd, then 10D2E390 (10D77510(E8, 0xC3B6BE, 10D2E7A0))
void CCustomRank::Init()
{
	this->Load();

	SetOp(MAIN_LOADBITMAP_HOOK, ASM_CALL, (DWORD)&CCustomRank::LoadBitmaps);
}

// dump 10D2E370
CUSTOM_RANK_INFO* CCustomRank::GetRank(int iIndex)
{
	if ((unsigned int)iIndex > (MAX_CUSTOM_RANK - 1) || this->m_Rank[iIndex].Index != iIndex)
	{
		return NULL;
	}

	return &this->m_Rank[iIndex];
}

// dump 10D2E7E0: cell of the current frame (frames 0..4 row 0, 5..9 row 1, 10..11 row 2), then the frame of the time
void CCustomRank::Render(int iBitmap, float fX, float fY, float fWidth, float fHeight)
{
	float fU;
	float fV;

	if (this->m_iFrame < 5)
	{
		fU = (float)(this->m_iFrame % 5);
		fV = 0.0f;
	}
	else if (this->m_iFrame < 10)
	{
		fU = (float)(this->m_iFrame % 5);
		fV = CUSTOMRANK_FRAME_HEIGHT;
	}
	else
	{
		fU = (float)(this->m_iFrame % 2);
		fV = 0.2340f;	// dump 10D2E83E (0x3E6F9DB2)
	}

	((tMainRenderBitmap)MAIN_RENDER_BITMAP)(iBitmap, fX, fY, fWidth, fHeight, fU * CUSTOMRANK_FRAME_WIDTH, fV, CUSTOMRANK_FRAME_WIDTH, CUSTOMRANK_FRAME_HEIGHT, true, true, 1.0f);

	this->m_iFrame = (GetTickCount() / 100) % CUSTOMRANK_FRAMES;
}

// dump 10D2E430
void CCustomRank::Load()
{
	FILE* hFile = fopen(CUSTOMRANK_FILE, "rb");

	if (hFile == NULL)
	{
		MessageBoxA(NULL, "CustomRank.bmd file not found", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	// Close the ordinary file if the existing vector allocation unwinds.
	std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(hFile, &fclose);

	fseek(hFile, 0, SEEK_END);
	long lSize = ftell(hFile);
	fseek(hFile, 0, SEEK_SET);

	std::vector<BYTE> vtData((lSize > 0) ? lSize : 0);

	if (lSize > 0)
	{
		fread(&vtData[0], 1, lSize, hFile);
	}

	FileOwner.reset();

	ServerInfoDecodeBMD(vtData);	// dump 10D2E4DE: XOR with 10EDF86C

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(vtData.empty() ? "" : (const char*)&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (res.status != pugi::status_ok)
	{
		MessageBoxA(NULL, "CustomRank.bmd file corrupted", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	int iIndex = 0;

	for (pugi::xml_node Rank = file.child("CustomRanks").child("Rank"); Rank; Rank = Rank.next_sibling())
	{
		CUSTOM_RANK_INFO Info;

		memset(&Info, 0, sizeof(Info));

		Info.Index = iIndex;
		Info.MinLevel = Rank.attribute("MinLevel").as_int(0);
		Info.MaxLevel = Rank.attribute("MaxLevel").as_int(0);
		Info.MinReset = Rank.attribute("MinReset").as_int(0);
		Info.MaxReset = Rank.attribute("MaxReset").as_int(0);
		Info.VipType = Rank.attribute("VipType").as_int(0);
		Info.IWCLord = Rank.attribute("IWCLord").as_int(0);

		strncpy(Info.ImageName, Rank.attribute("ImageName").as_string(""), sizeof(Info.ImageName) - 1);

		if (this->SetRank(Info) == true)
		{
			iIndex++;
		}
	}
}

// dump 10D2E8D0
bool CCustomRank::SetRank(CUSTOM_RANK_INFO Info)
{
	if ((unsigned int)Info.Index > (MAX_CUSTOM_RANK - 1))
	{
		return false;
	}

	this->m_Rank[Info.Index] = Info;
	return true;
}

// dump 10D2E3C0
void CCustomRank::LoadImages()
{
	for (int i = 0; i < MAX_CUSTOM_RANK; i++)
	{
		CUSTOM_RANK_INFO* lpRank = this->GetRank(i);

		if (lpRank == NULL)
		{
			continue;
		}

		wsprintfA(this->m_szPath, "Custom\\Interface\\%s", lpRank->ImageName);

		((tMainLoadBitmap)MAIN_LOAD_BITMAP)(this->m_szPath, this->m_iNextBitmap, GL_LINEAR, GL_CLAMP, 1, 0);

		lpRank->Bitmap = this->m_iNextBitmap;
		this->m_iNextBitmap++;
	}
}

// dump 10D2E7A0: replaces 0xC3B7B6 (the main object in ecx is not used)
void CCustomRank::LoadBitmaps()
{
	((tMainLoadBitmap)MAIN_LOAD_BITMAP)("Interface\\newui_Figure_ground.tga", CUSTOMRANK_GROUND_BITMAP, GL_LINEAR, GL_CLAMP, 1, 0);

	gCustomRank.LoadImages();

	CMainPatch::LoadInterfaceBitmaps();	// dump 10D2E7CC: jmp 10D73140
}
