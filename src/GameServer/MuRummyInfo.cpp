//////////////////////////////////////////////////////////////////////
// MuRummyInfo.cpp
#include "stdafx.h"
#include "MuRummyInfo.h"

CMuRummyInfo::CMuRummyInfo()
{
	this->Init();
}

CMuRummyInfo::~CMuRummyInfo()
{
}

// dump 1405314B0
void CMuRummyInfo::Init()
{
	this->m_bMuRummyInfoLoad = false;
	this->Clear();
}

// dump 140531710 (the dump leaves the X3 flag +29, the start and the DataServer load always set it; reset here too)
void CMuRummyInfo::Clear()
{
	for (int i = 0; i < MAX_MURUMMY_CARD_INFO; i++)
	{
		this->m_CCardInfo[i].SetColor(0);
		this->m_CCardInfo[i].SetNumber(0);
		this->m_CCardInfo[i].SetState(0);
		this->m_CCardInfo[i].SetSlotNum(-1);
	}

	for (int i = 0; i < MAX_MURUMMY_SPECIALCARD_INFO; i++)
	{
		this->m_CSpecialCardInfo[i].SetColor(0);
		this->m_CSpecialCardInfo[i].SetNumber(0);
		this->m_CSpecialCardInfo[i].SetState(0);
		this->m_CSpecialCardInfo[i].SetSlotNum(-1);
	}

	memset(this->m_btSlotCardIndex, 0xFF, sizeof(this->m_btSlotCardIndex));
	memset(this->m_btSpecialSlotCardIndex, 0xFF, sizeof(this->m_btSpecialSlotCardIndex));

	this->m_iScore = 0;
	this->m_iCardDeckCnt = 0;
	this->m_bPlayCard = false;
	this->m_bWaitReward = false;
	this->m_bSpecialGame = false;
	this->m_iSpecialCardCnt = 0;
	this->m_iSpecialCardUseCnt = 0;
	this->m_bX3Game = false;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

