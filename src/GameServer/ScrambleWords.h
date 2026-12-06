//////////////////////////////////////////////////////////////////////
// ScrambleWords.h
// S22 Scramble Words event (dump CScrambleWords 140480C00..140482A00, ScrambleWords.cpp): Data\Events\ScrambleWords.xml.
// At each scheduled time a notice counts down TimeToStartMinutes and then rounds start: the word of the current
// difficulty is shown reversed (ScrambleType 0) or shuffled (1) with its hint, and the first /scramble <word> right
// answer wins the ItemBagID reward (Gremory Case). RoundsCount words per difficulty, then the next difficulty; the
// event ends after the last one or after MaxEventTimeMinutes without a winner. Messages 750..760 of the Lang file.
#ifndef SCRAMBLEWORDS_H
#define SCRAMBLEWORDS_H

#pragma once

#include <string>
#include <vector>

struct OBJECTSTRUCT;

enum SCRAMBLEWORDS_STATE
{
	SCRAMBLEWORDS_STATE_NONE = 0,
	SCRAMBLEWORDS_STATE_CLOSED = 1,	// waiting for the next schedule
	SCRAMBLEWORDS_STATE_READY = 2,	// between rounds
	SCRAMBLEWORDS_STATE_PLAYING = 3,	// a word is being guessed
};

struct SCRAMBLEWORDS_WORD
{
	bool bUsed;
	std::string szWord;
	std::string szHint;
};

struct SCRAMBLEWORDS_DIFFICULTY
{
	int iRoundsCount;
	int iScrambleType;	// 0 backward, 1 mixed letters
	int iItemBagID;
	std::vector<SCRAMBLEWORDS_WORD> vtWord;
};

struct SCRAMBLEWORDS_TIME
{
	int iHour;
	int iMinute;
};

class CScrambleWords
{
public:
	CScrambleWords();
	virtual ~CScrambleWords();

	bool Load(LPSTR szFile);	// dump 140480C00
	void Run();	// dump 140481C70
	void CGReqAnswer(int aIndex, LPSTR szAnswer);	// /scramble, dump 1404825E0

private:
	void SetState(int iState);	// dump 140481700
	void SetStateClosed();	// dump 140481500
	void SetStateReady();	// dump 140481750
	void SetStatePlaying();	// dump 140481800
	void ProcStateClosed();	// dump 140481CB0
	void ProcStateReady();	// dump 140481E50
	void ProcStatePlaying();	// dump 140481EB0
	bool SelectWord();	// dump 140482190
	void SendRoundNotice();
	void SendChatMessage(OBJECTSTRUCT * lpObj, LPSTR szAnswer);	// FA:10, dump 140482A00

	bool m_bEnable;
	int m_iState;
	int m_iTimeToStart;
	int m_iMaxEventTime;
	bool m_bNotifyWinner;
	bool m_bChatMessage;
	BYTE m_btChatColor[3];
	int m_iRemainMSec;
	DWORD m_dwTickCount;
	DWORD m_dwNoticeTick;
	int m_iNotifyMinute;
	int m_iDifficulty;
	int m_iRound;
	std::string m_szWord;
	std::string m_szHint;
	std::string m_szScrambled;
	std::vector<SCRAMBLEWORDS_TIME> m_vtSchedule;
	std::vector<SCRAMBLEWORDS_DIFFICULTY> m_vtDifficulty;
};

extern CScrambleWords g_ScrambleWords;

#endif
