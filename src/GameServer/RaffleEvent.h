//////////////////////////////////////////////////////////////////////
// RaffleEvent.h
// S22 Plugins\RaffleEvent.xml (dump CRaffleEvent 141994DD0, 140473100..140477130): scheduled lotteries of three types,
// coupons bought with Commands.ini [RaffleEvent] /raffle, /lotto and /hitorder while the event is open, the draw at
// the end and the item bags to the winners that are online.
#ifndef RAFFLEEVENT_H
#define RAFFLEEVENT_H

#pragma once

#define MAX_RAFFLE_NUMBERS	30
#define RAFFLE_NAME_LEN		11	// MAX_ACCOUNT_LEN + 1

enum RAFFLE_TYPE
{
	RAFFLE_TYPE_RAFFLE = 0,
	RAFFLE_TYPE_LOTTO = 1,
	RAFFLE_TYPE_HITORDER = 2,
	MAX_RAFFLE_TYPE = 3,
};

enum RAFFLE_STATE
{
	RAFFLE_STATE_NONE = 0,
	RAFFLE_STATE_IDLE = 1,	// sync the next start
	RAFFLE_STATE_CLOSED = 2,	// waiting for the start
	RAFFLE_STATE_OPEN = 3,	// coupon sales
	RAFFLE_STATE_END = 4,	// draw done, waiting EndTime
};

enum RAFFLE_PRICE_TYPE
{
	RAFFLE_PRICE_ZEN = 0,
	RAFFLE_PRICE_WCOIN = 1,
	RAFFLE_PRICE_GOBLINPOINT = 2,
	RAFFLE_PRICE_RUUD = 3,
};

struct RAFFLE_SCHEDULE
{
	int iYear;
	int iMonth;
	int iDay;
	int iDayOfWeek;
	int iHour;
	int iMinute;
	int iSecond;
	int iType;
};

struct RAFFLE_REWARD	// dump 12 bytes
{
	int iMinNumbers;
	int iMaxNumbers;
	int iItemBag;
};

struct RAFFLE_CONFIG
{
	int iMaxCoupons;	// -1 no limit
	int iUserMaxCouponBuy;	// -1 no limit
	int iWinnerCount;	// raffle
	int iRewardItemBag;	// raffle
	bool bCouponUnique;
	bool bNumbersInOrder;	// lotto
	int iNumbersOnCoupon;
	int iDrawMinNumber;
	int iDrawMaxNumber;
	int iPriceType;
	int iPriceMoney;
	std::vector<RAFFLE_REWARD> vtReward;
};

struct RAFFLE_COUPON	// dump node 64 / 184 bytes
{
	int iNumber;	// +32
	int iNumbers[MAX_RAFFLE_NUMBERS];	// +36
	char szAccountID[RAFFLE_NAME_LEN];	// +156
	char szName[RAFFLE_NAME_LEN];	// +167
};

struct RAFFLE_WINNER	// dump +296 map by name
{
	int iCouponNumber;
	int iItemBag;
	int iCorrectNumbers;
};

struct OBJECTSTRUCT;

class CRaffleEvent
{
public:
	CRaffleEvent();
	virtual ~CRaffleEvent();

	void Load(LPSTR szFile);
	void Run();	// dump 140473610
	void BuyRaffleTicket(int aIndex);	// dump CRaffleEvent::BuyRaffleTicket
	void BuyLottoTicket(int aIndex, int * lpNumbers, int iCount);	// dump CRaffleEvent::BuyLottoTicket
	void BuyHitOrderTicket(int aIndex, int * lpNumbers, int iCount);	// dump CRaffleEvent::BuyHitOrderTicket

private:
	void SetState(int iState);	// dump 1404734B0
	void ProcStateIdle();	// dump 140473100
	void ProcStateClosed();	// dump 140473660
	void ProcStateOpen();	// dump 140473880
	void ProcStateEnd();	// dump 140473BB0
	bool UpdateRemainTime();
	void ClearCoupons();	// dump 140473300
	void Draw();	// dump 1404759E0
	void AnnounceWinners();	// dump 140476B20
	void GiveRewards();	// dump 140477130
	bool BuyCheck(OBJECTSTRUCT * lpObj, int iType, RAFFLE_CONFIG * lpConfig, int * lpNumbers, int iCount);
	bool CheckNumbers(RAFFLE_CONFIG * lpConfig, int iType, int * lpNumbers, int iCount, OBJECTSTRUCT * lpObj);	// dump 140474A30 + count check
	bool CheckUniqueCoupon(RAFFLE_CONFIG * lpConfig, int iType, int * lpNumbers, int iCount);	// dump 1404747F0
	bool Charge(OBJECTSTRUCT * lpObj, RAFFLE_CONFIG * lpConfig, LPSTR szFunction);
	void AddCoupon(OBJECTSTRUCT * lpObj, int iType, int * lpNumbers, int iCount, int iSuccessText);
	int GetUserCouponCount(int iType, LPSTR szName);	// dump 140474580
	int CountMatches(RAFFLE_CONFIG * lpConfig, int iType, RAFFLE_COUPON & Coupon, int * lpDraw);
	void SendNoticeLangAll(bool bFormat, int iTextID, ...);	// dump 14064CE40 / 14064CE80 + 14064CF80
	char * GetText(int iTextID, int iLangID = 0);	// player messages use the player language (dump OBJECTSTRUCT +0x28)

	bool m_bEnable;	// +8
	RAFFLE_CONFIG m_Config[MAX_RAFFLE_TYPE];	// +12 raffle, +40 lotto, +100 hit order
	int m_iOpenTime;	// +196, minutes
	int m_iEndTime;	// +200, minutes
	int m_iState;	// +204
	int m_iType;	// +208
	INT64 m_i64RemainMSec;	// +216
	ULONGLONG m_ui64Tick;
	int m_iNotifyMinute;
	int m_iCouponNumber;	// +288
	std::vector<RAFFLE_SCHEDULE> m_vtSchedule;
	std::vector<RAFFLE_COUPON> m_vtCoupon[MAX_RAFFLE_TYPE];	// +240 / +256 / +272
	std::map<std::string, RAFFLE_WINNER> m_mapWinner;	// +296
	CRITICAL_SECTION m_Lock;	// +312
};

extern CRaffleEvent g_RaffleEvent;

#endif
