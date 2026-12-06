//////////////////////////////////////////////////////////////////////
// ScrambleWords.cpp
#include "stdafx.h"
#include "ScrambleWords.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "configread.h"
#include "winutil.h"
#include "BagManager.h"
#include <algorithm>
#include <random>

CScrambleWords g_ScrambleWords;

CScrambleWords::CScrambleWords()
{
	this->m_bEnable = false;
	this->m_iState = SCRAMBLEWORDS_STATE_NONE;
	this->m_iTimeToStart = 0;
	this->m_iMaxEventTime = 0;
	this->m_bNotifyWinner = false;
	this->m_bChatMessage = false;
	memset(this->m_btChatColor, 0, sizeof(this->m_btChatColor));
	this->m_iRemainMSec = 0;
	this->m_dwTickCount = 0;
	this->m_dwNoticeTick = 0;
	this->m_iNotifyMinute = -1;
	this->m_iDifficulty = 0;
	this->m_iRound = 0;
}

CScrambleWords::~CScrambleWords()
{
}

bool CScrambleWords::Load(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Scramble Words] Info file Load Fail [%s] [%s]", szFile, res.description());
		return false;
	}

	this->m_vtSchedule.clear();
	this->m_vtDifficulty.clear();

	pugi::xml_node main = file.child("ScrambleWords");
	pugi::xml_node event = main.child("Event");
	pugi::xml_node chat = main.child("ChatMessage");

	this->m_bEnable = event.attribute("Enable").as_bool(false);
	this->m_iTimeToStart = event.attribute("TimeToStartMinutes").as_int(0);
	this->m_iMaxEventTime = event.attribute("MaxEventTimeMinutes").as_int(0);
	this->m_bNotifyWinner = event.attribute("NotifyWinner").as_bool(false);
	this->m_bChatMessage = chat.attribute("Enable").as_bool(false);
	this->m_btChatColor[0] = chat.attribute("Red").as_int(0);
	this->m_btChatColor[1] = chat.attribute("Green").as_int(0);
	this->m_btChatColor[2] = chat.attribute("Blue").as_int(0);

	for (pugi::xml_node start = main.child("Schedule").child("Start"); start; start = start.next_sibling())
	{
		SCRAMBLEWORDS_TIME Time;

		Time.iHour = start.attribute("Hour").as_int(0);
		Time.iMinute = start.attribute("Minute").as_int(0);
		this->m_vtSchedule.push_back(Time);
	}

	int iLevel = 0;

	for (pugi::xml_node difficulty = main.child("WordsList").child("Difficulty"); difficulty; difficulty = difficulty.next_sibling(), iLevel++)
	{
		SCRAMBLEWORDS_DIFFICULTY Difficulty;

		Difficulty.iRoundsCount = difficulty.attribute("RoundsCount").as_int(0);
		Difficulty.iScrambleType = difficulty.attribute("ScrambleType").as_int(0);
		Difficulty.iItemBagID = difficulty.attribute("ItemBagID").as_int(0);

		for (pugi::xml_node word = difficulty.child("Word"); word; word = word.next_sibling())
		{
			SCRAMBLEWORDS_WORD Word;

			Word.bUsed = false;
			Word.szWord = word.attribute("Data").as_string("");
			Word.szHint = word.attribute("Hint").as_string("");
			Difficulty.vtWord.push_back(Word);
		}

		if (Difficulty.vtWord.empty() == true)
		{
			g_Log.MsgBox("[Scramble Words] Error -> Word Bank is empty, ignoring difficulty level %d", iLevel + 1);
			continue;
		}

		if (Difficulty.iRoundsCount > (int)Difficulty.vtWord.size())
		{
			g_Log.MsgBox("[Scramble Words] Error -> Rounds Count higher than Word Bank");
			Difficulty.iRoundsCount = Difficulty.vtWord.size();
		}

		this->m_vtDifficulty.push_back(Difficulty);
	}

	g_Log.Add("%s file load!", szFile);

	this->m_iState = SCRAMBLEWORDS_STATE_NONE;
	this->SetState(SCRAMBLEWORDS_STATE_CLOSED);
	return true;
}

void CScrambleWords::SetState(int iState)
{
	if (this->m_iState == SCRAMBLEWORDS_STATE_PLAYING && iState == SCRAMBLEWORDS_STATE_CLOSED)	// event over: words free again
	{
		for (std::vector<SCRAMBLEWORDS_DIFFICULTY>::iterator it = this->m_vtDifficulty.begin(); it != this->m_vtDifficulty.end(); it++)
		{
			for (std::vector<SCRAMBLEWORDS_WORD>::iterator word = it->vtWord.begin(); word != it->vtWord.end(); word++)
			{
				word->bUsed = false;
			}
		}
	}

	this->m_iState = iState;

	switch (iState)
	{
		case SCRAMBLEWORDS_STATE_CLOSED:
			if (this->m_bEnable == true)
			{
				this->SetStateClosed();
			}
			else
			{
				this->m_iState = SCRAMBLEWORDS_STATE_NONE;
			}
			break;
		case SCRAMBLEWORDS_STATE_READY:
			this->SetStateReady();
			break;
		case SCRAMBLEWORDS_STATE_PLAYING:
			this->SetStatePlaying();
			break;
	}
}

// milliseconds to the next scheduled start
void CScrambleWords::SetStateClosed()
{
	if (this->m_vtSchedule.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[Scramble Words] No Schedule Time Data");
		this->m_iState = SCRAMBLEWORDS_STATE_NONE;
		return;
	}

	SYSTEMTIME tNow;
	GetLocalTime(&tNow);

	int iNow = tNow.wHour * 60 + tNow.wMinute;
	int iNext = -1;
	int iFirst = -1;

	for (std::vector<SCRAMBLEWORDS_TIME>::iterator it = this->m_vtSchedule.begin(); it != this->m_vtSchedule.end(); it++)
	{
		int iTime = it->iHour * 60 + it->iMinute;

		if (iTime > iNow && (iNext == -1 || iTime < iNext))
		{
			iNext = iTime;
		}

		if (iFirst == -1 || iTime < iFirst)
		{
			iFirst = iTime;
		}
	}

	int iMinutes = (iNext != -1) ? (iNext - iNow) : (iFirst + 24 * 60 - iNow);

	this->m_iRemainMSec = (iMinutes * 60 - tNow.wSecond) * 1000;
	this->m_dwTickCount = GetTickCount();
	this->m_iNotifyMinute = -1;

	g_Log.Add("[Scramble Words] Sync Start Time. [%d] min remain (START HOUR:%d, MIN:%d)", this->m_iRemainMSec / 60000,
		(iNext != -1 ? iNext : iFirst) / 60, (iNext != -1 ? iNext : iFirst) % 60);
}

// S22 IGC.GameServer_R_dump.exe sub_140481E50
void CScrambleWords::SetStateReady()
{
	this->m_iRemainMSec = 60000 * this->m_iTimeToStart;
	this->m_dwTickCount = GetTickCount();
	GSProtocol.GCServerMsgStringSendAllLang(0, 758, this->m_iTimeToStart);
}

// S22 IGC.GameServer_R_dump.exe sub_140481750: texts 752 (round + 1, scrambled word) and 757 (difficulty + 1, hint) in every
// language (the dump builds one notice per language and multicasts it)
void CScrambleWords::SendRoundNotice()
{
	GSProtocol.GCServerMsgStringSendAllLang(0, 752, this->m_iRound + 1, this->m_szScrambled.c_str());
	GSProtocol.GCServerMsgStringSendAllLang(0, 757, this->m_iDifficulty + 1, this->m_szHint.c_str());
}

void CScrambleWords::SetStatePlaying()
{
	this->m_iRemainMSec = 60000 * this->m_iMaxEventTime;
	this->m_dwTickCount = GetTickCount();
	this->m_dwNoticeTick = GetTickCount();

	if (this->SelectWord() == false)
	{
		this->SetState(SCRAMBLEWORDS_STATE_CLOSED);
		return;
	}

	this->SendRoundNotice();
}

// S22 IGC.GameServer_R_dump.exe sub_140482190: a free word of the current difficulty, scrambled backward or shuffled. The dump
// logs an empty word bank apart (140482217) and starts its free word search at LegendaryRand(0, size - 1); the port draws among
// the free words
bool CScrambleWords::SelectWord()
{
	if (this->m_iDifficulty < 0 || this->m_iDifficulty >= (int)this->m_vtDifficulty.size())
	{
		g_Log.AddC(TColor::Red, "[Scramble Words] Error -> Difficulty Level Out of bound %d/%d", this->m_iDifficulty, this->m_vtDifficulty.size());
		return false;
	}

	SCRAMBLEWORDS_DIFFICULTY & Difficulty = this->m_vtDifficulty[this->m_iDifficulty];

	if (Difficulty.vtWord.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[Scramble Words] Error -> No words available for Difficulty Level %d", this->m_iDifficulty);
		return false;
	}

	std::vector<int> vtFree;

	for (int i = 0; i < (int)Difficulty.vtWord.size(); i++)
	{
		if (Difficulty.vtWord[i].bUsed == false)
		{
			vtFree.push_back(i);
		}
	}

	if (vtFree.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[Scramble Words] Error -> No Free Words for Difficulty Level %d", this->m_iDifficulty);
		return false;
	}

	SCRAMBLEWORDS_WORD & Word = Difficulty.vtWord[vtFree[rand() % vtFree.size()]];

	Word.bUsed = true;
	this->m_szWord = Word.szWord;
	this->m_szHint = Word.szHint;
	this->m_szScrambled = Word.szWord;

	if (Difficulty.iScrambleType == 1)
	{
		std::mt19937 Random(GetTickCount());
		std::shuffle(this->m_szScrambled.begin(), this->m_szScrambled.end(), Random);
	}
	else
	{
		std::reverse(this->m_szScrambled.begin(), this->m_szScrambled.end());
	}

	return true;
}

void CScrambleWords::Run()
{
	if (this->m_iState == SCRAMBLEWORDS_STATE_NONE)
	{
		return;
	}

	DWORD dwElapsed = GetTickCount() - this->m_dwTickCount;

	if (dwElapsed >= 1000)
	{
		this->m_iRemainMSec -= dwElapsed;
		this->m_dwTickCount = GetTickCount();
	}

	switch (this->m_iState)
	{
		case SCRAMBLEWORDS_STATE_CLOSED:
			this->ProcStateClosed();
			break;
		case SCRAMBLEWORDS_STATE_READY:
			this->ProcStateReady();
			break;
		case SCRAMBLEWORDS_STATE_PLAYING:
			this->ProcStatePlaying();
			break;
	}
}

void CScrambleWords::ProcStateClosed()
{
	if (this->m_iRemainMSec > 0 && this->m_iRemainMSec <= 300000 && this->m_iRemainMSec / 60000 != this->m_iNotifyMinute)
	{
		this->m_iNotifyMinute = this->m_iRemainMSec / 60000;

		if (this->m_iNotifyMinute == 4)
		{
			GSProtocol.GCServerMsgStringSendAllLang(0, 750);
		}
	}

	if (this->m_iRemainMSec > 0)
	{
		return;
	}

	if (this->m_bEnable == false)
	{
		this->m_iState = SCRAMBLEWORDS_STATE_NONE;
		return;
	}

	GSProtocol.GCServerMsgStringSendAllLang(0, 751);
	this->m_iDifficulty = 0;
	this->m_iRound = 0;
	this->SetState(SCRAMBLEWORDS_STATE_PLAYING);
	g_Log.Add("[Scramble Words] - Event Started");
}

void CScrambleWords::ProcStateReady()
{
	if (this->m_iRemainMSec <= 0)
	{
		this->SetState(SCRAMBLEWORDS_STATE_PLAYING);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140481EB0 (ProcStatePlaying; the remain time decrement of the dump is in Run): the word is
// repeated every minute (texts 752 / 757); nobody guessed in MaxEventTimeMinutes: event over
void CScrambleWords::ProcStatePlaying()
{
	if (GetTickCount() - this->m_dwNoticeTick >= 60000)
	{
		this->m_dwNoticeTick = GetTickCount();
		this->SendRoundNotice();
	}

	if (this->m_iRemainMSec <= 0)
	{
		GSProtocol.GCServerMsgStringSendAllLang(0, 753);
		this->SetState(SCRAMBLEWORDS_STATE_CLOSED);
	}
}

void CScrambleWords::CGReqAnswer(int aIndex, LPSTR szAnswer)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return;
	}

	if (gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_iState != SCRAMBLEWORDS_STATE_PLAYING)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,754));
		return;
	}

	if (this->m_iDifficulty < 0 || this->m_iDifficulty >= (int)this->m_vtDifficulty.size())
	{
		g_Log.AddC(TColor::Red, "[Scramble Words] Error -> Difficulty Level Out of bound %d/%d", this->m_iDifficulty, this->m_vtDifficulty.size());
		this->SetState(SCRAMBLEWORDS_STATE_READY);
		return;
	}

	std::string szWord = (szAnswer != NULL) ? szAnswer : "";

	if (this->m_bChatMessage == true)
	{
		this->SendChatMessage(lpObj, (LPSTR)szWord.c_str());
	}

	if (szWord != this->m_szWord)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,755));
		return;
	}

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,756));

	if (this->m_bNotifyWinner == true)
	{
		GSProtocol.GCServerMsgStringSendAllLang(0, 759, lpObj->Name, szWord.c_str());
	}

	SCRAMBLEWORDS_DIFFICULTY & Difficulty = this->m_vtDifficulty[this->m_iDifficulty];

	g_BagManager.SearchAndUseBag(aIndex, BAG_EVENT, Difficulty.iItemBagID, aIndex);
	g_Log.Add("[Scramble Words][%s][%s] Correct answer [%s] Difficulty %d Round %d", lpObj->AccountID, lpObj->Name, szWord.c_str(),
		this->m_iDifficulty + 1, this->m_iRound + 1);

	this->m_iRound++;

	if (this->m_iRound >= Difficulty.iRoundsCount)
	{
		this->m_iRound = 0;
		this->m_iDifficulty++;

		if (this->m_iDifficulty >= (int)this->m_vtDifficulty.size())
		{
			GSProtocol.GCServerMsgStringSendAllLang(0, 753);
			this->SetState(SCRAMBLEWORDS_STATE_CLOSED);
			return;
		}
	}

	this->SetState(SCRAMBLEWORDS_STATE_READY);
}

// the answers are shown in the chat of every player (FA:10 type 3)
void CScrambleWords::SendChatMessage(LPOBJ lpObj, LPSTR szAnswer)
{
	PMSG_POST_DATA pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x10, sizeof(pMsg));
	pMsg.btType = 3;
	memcpy(pMsg.btColorRGB, this->m_btChatColor, sizeof(pMsg.btColorRGB));
	memcpy(pMsg.szServerName, g_ConfigRead.server.GetServerName(), sizeof(pMsg.szServerName));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	_snprintf(pMsg.szMessage, sizeof(pMsg.szMessage) - 1, " %s", szAnswer);

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER)
		{
			strncpy(pMsg.szTag, Lang.GetText(gObj[n].m_iLangID,760), sizeof(pMsg.szTag));	// dump 140482A00: in the language of the receiver
			IOCP.DataSend(n, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}
