//////////////////////////////////////////////////////////////////////
// RankBar.cpp
#include "stdafx.h"
#include "RankBar.h"
#include "CustomRank.h"
#include "ReconnectSystem.h"

CRankBar gRankBar;

// dump 10D717D0
CRankBar::CRankBar()
{
	this->Clear();
}

// dump 10D71800
CRankBar::~CRankBar()
{
}

// dump 10D71880
void CRankBar::Clear()
{
	for (int i = 0; i < MAX_RANKBAR_USER; i++)
	{
		this->m_User[i].wIndex = RANKBAR_INDEX_NONE;
		this->m_User[i].btRank = RANKBAR_RANK_NONE;
		this->m_User[i].btPad = 0;
	}
}

// dump 10D7C320: C2 FA:B2, the list replaces the previous one
void CRankBar::GCRankViewportRecv(PMSG_CUSTOM_RANK_VIEWPORT* lpMsg)
{
	this->Clear();

	PMSG_CUSTOM_RANK_ENTRY* lpEntry = (PMSG_CUSTOM_RANK_ENTRY*)((BYTE*)lpMsg + sizeof(PMSG_CUSTOM_RANK_VIEWPORT));

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		this->Add(&lpEntry[i]);
	}
}

// dump 10D718E0: every frame, main scene only
void CRankBar::FrameTick()
{
	if (*(int*)MAIN_SCENE != MAIN_SCENE_MAIN)
	{
		return;
	}

	for (int i = 0; i < MAX_RANKBAR_USER; i++)
	{
		void* lpManager = ((tMainCharacterManager)MAIN_CHARACTER_MANAGER)();
		BYTE* lpCharacter = ((tMainGetCharacter)MAIN_GET_CHARACTER)(lpManager, i);

		if (lpCharacter == NULL || lpCharacter[CHARACTER_LIVE] == 0 || lpCharacter[CHARACTER_KIND] != 1)
		{
			continue;
		}

		PMSG_CUSTOM_RANK_ENTRY* lpEntry = this->Find(*(WORD*)&lpCharacter[CHARACTER_KEY]);

		if (lpEntry == NULL || lpEntry->btRank == RANKBAR_RANK_NONE)
		{
			continue;
		}

		CUSTOM_RANK_INFO* lpRank = gCustomRank.GetRank(lpEntry->btRank);

		if (lpRank == NULL)
		{
			continue;
		}

		float* lpPosition = (float*)&lpCharacter[CHARACTER_POSITION];
		float Position[3] = { lpPosition[0], lpPosition[1], lpPosition[2] + RANKBAR_HEAD_HEIGHT };
		int iX = 0;
		int iY = 0;

		((tMainProjection)MAIN_PROJECTION)(Position, &iX, &iY);

		float fY = (float)iY - (GetHeadOffset(lpCharacter) + 40.0f);	// dump 10E8A168

		gCustomRank.Render(lpRank->Bitmap, (float)(iX - RANKBAR_LEFT), fY, RANKBAR_WIDTH, RANKBAR_HEIGHT);
	}
}

// dump 10D71840: entry of the object index, NULL when it is not in the list
PMSG_CUSTOM_RANK_ENTRY* CRankBar::Find(WORD wIndex)
{
	for (int i = 0; i < MAX_RANKBAR_USER; i++)
	{
		if (this->m_User[i].wIndex != RANKBAR_INDEX_NONE && this->m_User[i].wIndex == wIndex)
		{
			return &this->m_User[i];
		}
	}

	return NULL;
}

// dump 10D718A0: first free entry (a full list ignores the rest)
void CRankBar::Add(PMSG_CUSTOM_RANK_ENTRY* lpEntry)
{
	for (int i = 0; i < MAX_RANKBAR_USER; i++)
	{
		if (this->m_User[i].wIndex == RANKBAR_INDEX_NONE)
		{
			this->m_User[i].wIndex = lpEntry->wIndex;
			this->m_User[i].btRank = lpEntry->btRank;
			this->m_User[i].btPad = 0;
			return;
		}
	}
}

// dump 10D719CF..10D71AF3 / 10D71B60: height of the icon over the head by the mount, the helm model and the wings
float CRankBar::GetHeadOffset(BYTE* lpCharacter)
{
	WORD wHelm = *(WORD*)&lpCharacter[CHARACTER_HELM];
	WORD wWing = *(WORD*)&lpCharacter[CHARACTER_WING];
	BYTE btState = lpCharacter[CHARACTER_CLASS_STATE];

	if (lpCharacter[CHARACTER_MOUNT] > 0)
	{
		return 55.0f;	// dump 10E8A16C
	}

	if (btState == 0 && wHelm == 0xFFFF)
	{
		return (wWing == 0xFFFF) ? 15.0f : 25.0f;	// dump 10E8A160 / 10E8A164
	}

	if (btState > 1 || wHelm == 0xFFFF)
	{
		return 15.0f;
	}

	switch (wHelm)
	{
		case 0x1833:
		case 0x1834:
		case 0x1835:
		case 0x1836:
			return 75.0f;	// dump 10E89A04

		case 0x184B:
		case 0x184C:
		case 0x1853:
		case 0x1854:
		case 0x185D:
		case 0x185E:
		case 0x19D7:
		case 0x19E3:
		case 0x19E4:
		case 0x1A04:
		case 0x28F7:
			return 45.0f;	// dump 10E89A00
	}

	return 25.0f;
}
