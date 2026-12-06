//////////////////////////////////////////////////////////////////////
// IceWindValley.h
// S22 Plugins\IceWindValley.xml (dump CIceWindValley 1412D7610, 1403399F0..14033C310): weekly guild siege of the
// Devias Ice Wind castle on the configured server: guild masters register with Commands.ini [custom] RegIceWind,
// at the start time the guilds fight for the throne (225, 237) and the guild sitting TotalSitdownTime seconds owns
// the castle: rewards, flame effect, the CityLord map and the CustomRank lord icon.
#ifndef ICEWINDVALLEY_H
#define ICEWINDVALLEY_H

#pragma once

#include "prodef.h"

#define ICEWIND_THRONE_X		225	// dump word 1412D7740
#define ICEWIND_THRONE_Y		237
#define ICEWIND_DEVIAS3_GATE	73	// dump gObjMoveGate: blocked while BlockMoveDevias3
#define MAX_ICEWIND_STRING		18
#define MAX_ICEWIND_DB_GUILD	16380	// C2 WORD size: 12-byte prefix + 4 bytes per guild, maximum65532 bytes; not a playable guild cap

enum ICEWIND_STATE
{
	ICEWIND_STATE_CLOSED = 0,
	ICEWIND_STATE_REGISTRATION = 1,
	ICEWIND_STATE_PREPARE = 2,
	ICEWIND_STATE_PLAYING = 3,
	ICEWIND_STATE_END = 4,
};

struct ICEWIND_SCHEDULE	// dump 28 bytes
{
	int iDayOfWeek;	// 0 Sunday
	int iRegHour;
	int iRegMinute;
	int iRegDuration;	// minutes
	int iHour;
	int iMinute;
	int iDuration;	// minutes
};

struct ICEWIND_REWARD
{
	int iWCoin;
	int iGoblinPoint;
	int iRuud;
	int iContribution;
	int iBuffId;
	int iBuffDuration;
	int iBuffEffect;
	int iBuffEffectValue;
	bool bEventBag;
};

struct ICEWIND_GUILD	// SDK guild identity/counters; native24-byte row also caches a pointer, resolved by GetGuild here
{
	int iGuildNumber;	// Guild DB identity; native row+8, not a wire struct
	int iLeaveTime;	// Seconds unoccupied for PlayType1; native row+12
	int iSitTime;	// Seconds seated for PlayType1; native row+16
	bool bOffline;	// No online guild at start; native row+20
};

#pragma pack(push, 1)
// GS <-> DS (dump 1403CDD30..1403CE070, DS dump 140027D70..140028080); only the event server sends them
struct SDHP_ICEWIND_DATA	// C1 C3:50 request (empty) and answer, C1 C3:53 save (IGC_IceWind_Data)
{
	PBMSG_HEAD2 h;
	int iCastleState;	// +4
	int iOwnerGuildNumber;	// +8
	int iOccupied;	// +12
	int iReserved;	// +16
};

struct SDHP_ICEWIND_GUILD_LIST	// C2 C3:51 DS -> GS + wCount DWORD guild numbers (IGC_IceWind_RegGuildList)
{
	PWMSG_HEAD2 h;
	BYTE btReserved;	// +5
	WORD wCount;	// +6
	BYTE btReserved2[4];	// +8
};

struct SDHP_ICEWIND_REG_GUILD	// C1 C3:52 GS -> DS
{
	PBMSG_HEAD2 h;
	int iGuildNumber;
};
// GS -> original client DLL, sub_14061F5A0 / DLL sub_10D7A560: duration seconds, converted to milliseconds by DLL.
struct PMSG_ICEWIND_VIBRATION
{
	PBMSG_HEAD2 h;	// C1:FA:B1
	int iDuration;	// +4, seconds; packet8 bytes, verified externally
};

#pragma pack(pop)

struct OBJECTSTRUCT;
struct _GUILD_INFO_STRUCT;

class CIceWindValley
{
public:
	int GetServerCode() const { return this->m_iServerCode; }	// ServerCode (dump 1412D767C)
	CIceWindValley();
	virtual ~CIceWindValley();

	void Load(LPSTR szFile);	// dump CConfigread::ReadConfig_3
	void Run();	// dump 14033A090
	void RegisterGuild(OBJECTSTRUCT * lpObj);	// dump CIceWindValley::RegisterGuild
	bool NpcTalk(OBJECTSTRUCT * lpNpc, OBJECTSTRUCT * lpObj);	// dump 14033C0A0
	bool IsMoveBlocked(OBJECTSTRUCT * lpObj, int iGate, int iMapNumber);	// dump gObjMoveGate
	void UserLogin(OBJECTSTRUCT * lpObj);	// dump 14033BEB0
	void SendTimer(OBJECTSTRUCT * lpObj);	// dump 14033B1E0
	bool IsCastleOwnerMaster(OBJECTSTRUCT * lpObj);
	void UserSecondProc(OBJECTSTRUCT * lpObj);	// dump 140683D70 / gObjSecondProc_2
	void UserMove(OBJECTSTRUCT * lpObj);	// dump PMoveProc
	void RegisterGuildOnEnter(OBJECTSTRUCT * lpObj);	// dump 140339F10: Type 0, the guild master enters the castle
	bool IsBattleMap(OBJECTSTRUCT * lpObj);	// the battle is on and the player is in Devias
	bool IsBattleEnemy(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj);	// participants of different guilds
	bool IsViewportEnemy(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj);	// dump 14033AC20: viewport PK level 6 of the enemy guilds
	bool IsBattleAlly(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj);	// participants of the same guild
	bool IsHiddenPlayer(OBJECTSTRUCT * lpObj);	// HideUnregisteredPlayer: no skills
	int GetRemainMinutes(int & iDays);	// dump 14033C150: 0 running, -1 in iDays days
	bool IsEnabled() { return this->m_bEnable; }	// dump 140338A80
	int GetState() { return this->m_iState; }	// dump 140338AB0
	bool IsBattleActive() { return this->m_bEnable == true && (this->m_iState == ICEWIND_STATE_PREPARE || this->m_iState == ICEWIND_STATE_PLAYING); }	// dump 14033C120

	void GDReqData();	// TimerProcQueue timer 1002 while not requested, dump 140339940 (virtualized)
	bool IsDataRequested() { return this->m_bDataRequested; }	// dump +0x161 (1412D7771)
	void DGAnsGuildList(LPBYTE aRecv, int iSize);	// dump 1403CDF90
	void DGAnsCastleData(SDHP_ICEWIND_DATA * lpMsg, int iSize);	// dump 1403CE070

	bool IsParticipant(OBJECTSTRUCT * lpObj);	// dump 14033B450
private:
	void GDReqGuildList();	// C3:51, dump 1403CDD90
	void GDReqCastleData();	// C3:50, dump 1403CDDF0
	void GDReqRegisterGuild(int iGuildNumber);	// C3:52, dump 1403CDD30
	void GDReqDeleteGuildList();	// C3:54, dump 1403CDE70
	void GDReqSaveState();	// C3:53, dump 1403CDEC0

	bool IsEventServer();
	void ApplyLoadedState();	// Consume received50 state once both existing load responses are valid
	void SetState(int iState);	// dump 14033A100
	void SetStateRegistration();	// dump 14033A1F0
	void SetStatePlaying();	// dump 14033A2D0
	void SetStateEnd();	// dump 14033A590
	void ProcSitPlayType0();	// dump 14033AF70
	void ProcSitPlayType1();	// dump 14033ACF0
	bool IsInCastle(OBJECTSTRUCT * lpObj);	// dump 14033ACC0
	bool IsSitting(OBJECTSTRUCT * lpObj);
	bool CanSit(OBJECTSTRUCT * lpObj);
	_GUILD_INFO_STRUCT * GetGuild(int iGuildNumber);
	void SendTimerToGuilds(int iMode);	// dump 14033B290
	void SendSitTimerToGuilds(int iSitTime);	// dump 14033B3A0
	void GiveRewards();	// dump 14033B550
	void GiveReward(OBJECTSTRUCT * lpObj, ICEWIND_REWARD * lpReward, int iDivider, int iBagID, LPSTR szFunction);	// dump 14033B820 / 14033B9A0 / 14033BB00
	void Vibration(OBJECTSTRUCT * lpObj);
	bool HasOwnerFlame(OBJECTSTRUCT * lpObj) const;	// Exact native permanent157/zero-effect tuple; temporary Fire is not ownership state
	void SendNoticeAll(LPSTR szMsg);
	const char * GetString(int iID);

	bool m_bEnable;
	int m_iServerCode;
	int m_iType;	// 0 everyone, 1 registration
	std::vector<ICEWIND_SCHEDULE> m_vtSchedule;
	int m_iMinGuildMember;
	int m_iMaxGuildMember;
	int m_iWCoin;
	int m_iGoblinPoint;
	int m_iRuud;
	int m_iContribution;
	int m_iZen;
	bool m_bMoveToDevias;
	int m_iMoveGateID;
	bool m_bBlockMoveDevias3;
	bool m_bHideUnregisteredPlayer;
	int m_iMaxLeaveTime;	// seconds
	int m_iTotalSitdownTime;	// seconds
	bool m_bGuildAssistantCanSit;
	bool m_bGuildMemberCanSit;
	int m_iPlayType;
	bool m_bVibrationEffect;
	int m_iVibrationDuration;
	bool m_bApplyFlameEffect;
	bool m_bCityLordMap;
	int m_iCityLordMap;
	int m_iCityLordGate;
	int m_iCityLordNpc;
	int m_iCityLordNpcMap;
	int m_iCityLordNpcX;
	int m_iCityLordNpcY;
	int m_iCastleStartX;
	int m_iCastleStartY;
	int m_iCastleEndX;
	int m_iCastleEndY;
	std::string m_strString[MAX_ICEWIND_STRING];
	ICEWIND_REWARD m_RewardLeader;
	ICEWIND_REWARD m_RewardMember;
	ICEWIND_REWARD m_RewardPlayer;

	int m_iState;	// +236
	bool m_bGuildListLoaded;	// Native+8: a complete C3:51 guild snapshot arrived
	bool m_bCastleDataLoaded;	// Local bootstrap gate: valid existing C3:50 owner/state received; no wire/DB field
	int m_iPendingState;	// Local load coordination: state0..4 awaiting list, -1 none; no wire/DB field
	bool m_bDataRequested;	// +0x161, guild list and castle data asked (setter 140338AA0), cleared by Load
	std::vector<ICEWIND_GUILD> m_vtGuild;	// +272
	ULONGLONG m_ui64RegisterTick;	// 1412D7738
	int m_iRegDuration;	// 1412D7774
	int m_iStartMinute;	// 1412D7778
	int m_iDuration;	// 1412D777C, minutes
	time_t m_tBattleEnd;	// Local transient absolute seconds, start minute + configured duration; no DS/DB field
	int m_iSitTime;	// 1412D7748
	int m_iSitIndex;	// 1412D7750
	int m_iSitGuild;	// 1412D7758
	int m_iLeaveTime;	// 1412D775C
	bool m_bWinner;	// 1412D7764
	int m_iWinnerGuild;	// 1412D7768
	int m_iOwnerGuild;	// 1412D776C
	bool m_bSeatEmpty;	// 1412D7770
};

extern CIceWindValley g_IceWindValley;

#endif
