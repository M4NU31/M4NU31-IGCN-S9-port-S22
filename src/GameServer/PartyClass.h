//////////////////////////////////////////////////////////////////////
// PartyClass.h
#ifndef PARTYCLASS_H
#define PARTYCLASS_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_USER_IN_PARTY 5
#define MAX_PARTY_DISTANCE_EFFECT	10

struct PARTY_STRUCT	// S22 160 bytes (dump party table qword_14197BAA0)
{
	int		Count;	// 0
	int		Number[MAX_USER_IN_PARTY];	// 4
	int		DbNumber[MAX_USER_IN_PARTY];	// 18
	short	m_MaxLevel;	// 2C
	short	m_MinLevel;	// 2E
	char	m_UserPKLevel[5];	// 30
	char	m_PKPartyLevel;	// 35
	int		m_nPKUserCount;	// 38
	BOOL	bUsePartyMatching;	// 3C
	int		nMatchingPartyCount;	// 40
	BYTE	bITLEnterOK[MAX_USER_IN_PARTY];	// 44
	BYTE	bITRWithYouOk[MAX_USER_IN_PARTY];	// 49
	BYTE	bDSFEnterOK[MAX_USER_IN_PARTY];	// 4E
	BYTE	bDSNEnterOK[MAX_USER_IN_PARTY];	// 53 - Tormented Square Battle
	// waiting places: every slot keeps the name of its member, so a member of a matching party that went to another
	// channel (or logged out) gets the same slot back when he joins again (dump 1405A9620 / 1405AAAA0)
	int		nWaitCount;	// 58
	BYTE	bWaitSlot[MAX_USER_IN_PARTY];	// 5C
	char	szWaitName[MAX_USER_IN_PARTY][11];	// 61 - MAX_ACCOUNT_LEN + 1 (not declared yet here)
	BYTE	btMuHelperAssist[MAX_USER_IN_PARTY];	// 98 - the member assists the MuHelper of the leader (A4:10 / A4:11)

	PARTY_STRUCT()
	{
		this->Count = 0;
		memset(this->Number, 0x00, sizeof(this->Number));
		memset(this->DbNumber, 0x00, sizeof(this->DbNumber));
		this->m_MaxLevel = 0;
		this->m_MinLevel = 0;
		memset(this->m_UserPKLevel, 0x00, sizeof(this->m_UserPKLevel));
		this->m_PKPartyLevel = 0;
		this->m_nPKUserCount = 0;
		memset(this->bITLEnterOK, 0x00, sizeof(this->bITLEnterOK));
		memset(this->bITRWithYouOk, 0x00, sizeof(this->bITRWithYouOk));
		memset(this->bDSFEnterOK, 0x00, sizeof(this->bDSFEnterOK));
		memset(this->bDSNEnterOK, 0x00, sizeof(this->bDSNEnterOK));
		this->nWaitCount = 0;
		memset(this->bWaitSlot, 0x00, sizeof(this->bWaitSlot));
		memset(this->szWaitName, 0x00, sizeof(this->szWaitName));
		memset(this->btMuHelperAssist, 0x00, sizeof(this->btMuHelperAssist));
	}
};

static_assert(sizeof(PARTY_STRUCT) == 160, "PARTY_STRUCT must be 160 bytes");

class PartyClass
{

public:

	PartyClass();
	virtual ~PartyClass();

	void Init();
	void Delete();

	BOOL IsParty(int party_number);
	int Create(int usernumber, int dbnumber, int level);
	BOOL Destroy(int party_number);
	int Add(int party_number, int usernumber, int dbnumber,  int level);
	void Delete(int party_number, int index, bool bClearWait = true);
	int Delete(int party_number, int usernumber, int dbnumber, bool bClearWait = true);	// dump 1405A97C0, bClearWait 0 keeps the waiting place
	int GetCount(int party_number);
	int RevisionIndexUser(int party_number, BYTE *index, char *szName);
	int GetIndexUser(int party_number, int index, int& usernumber,  int& dbnumber);
	int GetPartyCount(int party_number);
	int GetIndex(int party_number, int usernumber, int dbnumber);
	BOOL SetLevel(int party_number, int level);
	BOOL GetLevel(int party_number, int& maxlevel, int& minlevel);
	BOOL Isleader(int party_number, int usernumber, int dbnumber);
	void Paint(int party_number);
	void PartyMemberLifeSend(int party_number);
	void PartyMemberLifeSendS8E3(int party_number);
	char GetPKPartyPenalty(int party_number);
	void UpdatePKUserInfo(int party_number, int usernumber, int dbnumber, char userPKLevel);
	void UpdatePKPartyPanalty(int party_number);
	void ChangeLeader(int party_number);	// dump 1405AA590
	bool ChangeLeaderMatching(int party_number, char * szNewLeader);	// dump 1405AA640
	bool GetBattleCoreMemberName(int party_number, char * szRealName, char * szName);	// dump 1405AADB0
	bool GetSlotByName(int party_number, char * szName, int & iSlot);	// dump 1405A8FA0
	bool SwapLeader(int party_number, int iSlot);	// dump 1405AA870
	int JoinWaitMember(int party_number, int usernumber);	// dump 1405AAAA0, slot > 0 or -1
	bool DelWaitMember(int party_number, char * szName);	// dump 1405AAC90
	int GetMuHelperAssistCount(int party_number);	// dump 1405A9930, members (not the leader) assisting the MuHelper
	BOOL EnterITL_PartyAuth(int partynumber, int userindex);
	char ReturnOKCount(int partynumber);
	void ClearPartyAuthITL(int partynumber);
	bool AllAgreeEnterITL(int partynumber);
	BOOL EnterITR_PartyAuth(int partynumber, int userindex);
	char ReturnOKCountITR(int partynumber);
	void ClearPartyAuthITR(int partynumber);
	bool AllAgreeEnterITR(int partynumber);
	BOOL EnterDSF_PartyAuth(int partynumber, int userindex);
	char DSFReturnOKCount(int partynumber);
	void ClearPartyAuthDSF(int partynumber);
	bool AllAgreeEnterDSF(int partynumber);
	BOOL EnterDSN_PartyAuth(int partynumber, int userindex);
	char DSNReturnOKCount(int partynumber);
	void ClearPartyAuthDSN(int partynumber);
	bool AllAgreeEnterDSN(int partynumber);
	char GetLorenMarketUserCount(int partynumber);

public:

	int m_PartyCount;	// 4
	PARTY_STRUCT * m_PartyS;	// 8
	char m_szTempPaint[256];	// 56B88

};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

