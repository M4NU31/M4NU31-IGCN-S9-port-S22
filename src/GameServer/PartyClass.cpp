//////////////////////////////////////////////////////////////////////
// PartyClass.cpp
#include "stdafx.h"
#include "PartyClass.h"
#include "TLog.h"
#include "Protocol.h"
#include "winutil.h"
#include "configread.h"
#include "GameMain.h"
#include "IllusionTempleEvent_Renewal.h"
// GS-N 0.99.60T 0x0048E650
//	GS-N	1.00.18	JPN	0x004A9EB0	-	Completed

PartyClass::PartyClass()
{
	return;
}

PartyClass::~PartyClass()
{
	return;
}

void PartyClass::Init()
{
	this->m_PartyS = new PARTY_STRUCT[g_ConfigRead.server.GetObjectMaxUser()];
}

void PartyClass::Delete()
{
	delete [] this->m_PartyS;
}

BOOL PartyClass::IsParty(int party_number)
{
	if ( party_number < 0 || party_number > g_ConfigRead.server.GetObjectMaxUser()-1 )	// #error ObjectMax-1
	{
		return FALSE;
	}

	if ( this->m_PartyS[party_number].Count == 0 )
	{
		return FALSE;
	}

	return TRUE;
}

BOOL PartyClass::Isleader(int party_number, int usernumber, int dbnumber)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return FALSE;
	}

	if ( this->m_PartyS[party_number].Number[0] == usernumber && this->m_PartyS[party_number].DbNumber[0] == dbnumber )
	{
		return TRUE;
	}

	return FALSE;
}

int PartyClass::GetCount(int party_number)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return 0;
	}

	return this->m_PartyS[party_number].Count;
}

BOOL PartyClass::RevisionIndexUser(int party_number, BYTE *index, char *szName)
{
	if (this->IsParty(party_number) == FALSE)
	{
		return FALSE;
	}

	char szMemberName[MAX_ACCOUNT_LEN + 1];
	memcpy(szMemberName, szName, MAX_ACCOUNT_LEN + 1);

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int nNumber = this->m_PartyS[party_number].Number[i];

		if (ObjectMaxRange(nNumber) == false)
		{
			continue;
		}

		if (!strcmp(szMemberName, gObj[nNumber].Name))
		{
			*index = i;
			return TRUE;
		}
	}

	return FALSE;
}

BOOL PartyClass::GetIndexUser(int party_number, int index, int& usernumber,  int& dbnumber)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return FALSE;
	}

	if ( index <0 || index > MAX_USER_IN_PARTY-1 )
	{
		return FALSE;
	}

	usernumber = this->m_PartyS[party_number].Number[index];
	dbnumber = this->m_PartyS[party_number].DbNumber[index];

	return TRUE;
}


int PartyClass::GetIndex(int party_number, int usernumber, int dbnumber)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return 0;
	}

	for ( int n=0; n<MAX_USER_IN_PARTY;n++)
	{
		if ( this->m_PartyS[party_number].Number[n] == usernumber || this->m_PartyS[party_number].DbNumber[n] == dbnumber )
		{
			return n;
		}
	}

	return -1;
}

int PartyClass::Create(int usernumber, int dbnumber, int level)
{
	int n = this->m_PartyCount;
	int loopcount = 0;

	while ( true )
	{
		if ( this->m_PartyS[n].Count == 0 )
		{
			this->m_PartyS[n].Count = 1;
			this->m_PartyS[n].Number[0] = usernumber;
			this->m_PartyS[n].DbNumber[0] = dbnumber;

			if (gObj[usernumber].m_PlayerData->m_bUsePartyMatching && gObj[usernumber].m_PlayerData->m_bPartyMatchingLeader)
			{
				this->m_PartyS[n].bUsePartyMatching = true;
				this->m_PartyS[n].nMatchingPartyCount = gObj[usernumber].m_PlayerData->m_nPartyMatchingMemberCount;
			}

			else
			{
				this->m_PartyS[n].bUsePartyMatching = false;
				this->m_PartyS[n].nMatchingPartyCount = 0;
			}

			for ( int i=1;i<MAX_USER_IN_PARTY;i++)
			{
				this->m_PartyS[n].DbNumber[i] = -1;
				this->m_PartyS[n].Number[i] = -1;
				this->m_PartyS[n].bITLEnterOK[i] = 0;
				this->m_PartyS[n].bITRWithYouOk[i] = 0;
				this->m_PartyS[n].bDSFEnterOK[i] = 0;
				this->m_PartyS[n].bDSNEnterOK[i] = 0;
			}

			// dump 1405A9140: the leader holds the waiting place 0
			this->m_PartyS[n].nWaitCount = 1;
			memset(this->m_PartyS[n].bWaitSlot, 0x00, sizeof(this->m_PartyS[n].bWaitSlot));
			memset(this->m_PartyS[n].szWaitName, 0x00, sizeof(this->m_PartyS[n].szWaitName));
			memset(this->m_PartyS[n].btMuHelperAssist, 0x00, sizeof(this->m_PartyS[n].btMuHelperAssist));
			this->m_PartyS[n].bWaitSlot[0] = 1;
			memcpy(this->m_PartyS[n].szWaitName[0], gObj[usernumber].Name, MAX_ACCOUNT_LEN);
			g_Log.Add("[PMATCHING_R][CreateParty] PNum:%d, LeaderIdx:%d, LeaderName:%s", n, usernumber, gObj[usernumber].Name);

			this->m_PartyCount++;
			this->m_PartyS[n].m_MaxLevel = 0;
			this->m_PartyS[n].m_MinLevel = 0;
			this->SetLevel(n, level);

			if ( this->m_PartyCount > g_ConfigRead.server.GetObjectMaxUser()-1 )
			{
				this->m_PartyCount=0;
			}

			this->m_PartyS[n].m_UserPKLevel[0] = gObj[usernumber].m_PK_Level;

			if (this->m_PartyS[n].m_UserPKLevel[0] < 5)
			{
				this->m_PartyS[n].m_PKPartyLevel = 3;
				this->m_PartyS[n].m_nPKUserCount = 0;
			}

			else
			{
				this->m_PartyS[n].m_PKPartyLevel = this->m_PartyS[n].m_UserPKLevel[0];
				this->m_PartyS[n].m_nPKUserCount = 1;
			}

			return n;
		}

		n++;

		if ( n> g_ConfigRead.server.GetObjectMaxUser()-1 )
		{
			n=0;
		}

		loopcount++;

		if ( loopcount > g_ConfigRead.server.GetObjectMaxUser()-1 )
		{
			break;
		}
	}

	return -1;
}

BOOL PartyClass::SetLevel(int party_number, int level)
{
	if ( this->m_PartyS[party_number].m_MaxLevel  < level )
	{
		this->m_PartyS[party_number].m_MaxLevel  = level;
	}

	if ( this->m_PartyS[party_number].m_MinLevel  == 0 )
	{
		this->m_PartyS[party_number].m_MinLevel = level;
	}

	if ( this->m_PartyS[party_number].m_MinLevel > level )	// In Case of Error
	{
		this->m_PartyS[party_number].m_MinLevel = level;
	}

	return TRUE;
}

BOOL PartyClass::GetLevel(int party_number, int& maxlevel, int& minlevel)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return FALSE;
	}

	maxlevel = this->m_PartyS[party_number].m_MaxLevel;
	minlevel = this->m_PartyS[party_number].m_MinLevel;

	return TRUE;
}

BOOL PartyClass::Destroy(int party_number)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return FALSE;
	}

	this->m_PartyS[party_number].Count = 0;
	this->m_PartyS[party_number].Number[0] = -1;
	this->m_PartyS[party_number].DbNumber[0] = -1;
	this->m_PartyS[party_number].bUsePartyMatching = false;
	this->m_PartyS[party_number].nMatchingPartyCount = 0;
	this->m_PartyS[party_number].bITLEnterOK[0] = 0;
	this->m_PartyS[party_number].bITRWithYouOk[0] = 0;
	this->m_PartyS[party_number].bDSFEnterOK[0] = 0;
	this->m_PartyS[party_number].bDSNEnterOK[0] = 0;
	this->m_PartyS[party_number].nWaitCount = 0;	// dump 1405A94E0
	memset(this->m_PartyS[party_number].bWaitSlot, 0x00, sizeof(this->m_PartyS[party_number].bWaitSlot));
	memset(this->m_PartyS[party_number].szWaitName, 0x00, sizeof(this->m_PartyS[party_number].szWaitName));
	memset(this->m_PartyS[party_number].btMuHelperAssist, 0x00, sizeof(this->m_PartyS[party_number].btMuHelperAssist));
	this->m_PartyCount--;

	g_Log.Add("[PMATCHING_R][DestroyParty] PNum:%d", party_number);
	return FALSE;
}

int PartyClass::Add(int party_number, int usernumber, int dbnumber, int level)
{
	if ( this->IsParty(party_number ) == FALSE )
	{
		return -1;
	}

	if ( this->m_PartyS[party_number].Count >= MAX_USER_IN_PARTY)	// Useless
	{
		return -1;
	}

	if (this->m_PartyS[party_number].nMatchingPartyCount >= 5 && this->m_PartyS[party_number].bUsePartyMatching)
	{
		return -1;
	}

	for ( int i = 0; i<MAX_USER_IN_PARTY ; i++)
	{
		if ( (this->m_PartyS[party_number].Number[i] >= 0) && (this->m_PartyS[party_number].Number[i] == usernumber) && (this->m_PartyS[party_number].DbNumber[i] == dbnumber) )
		{
			return -2;
		}
	}

	int iSlot = this->JoinWaitMember(party_number, usernumber);	// dump 1405A9620: his waiting place first

	if (iSlot > 0)
	{
		return iSlot;
	}

	for (int i = 0; i<MAX_USER_IN_PARTY ; i++ )
	{
		if ( this->m_PartyS[party_number].Number[i] == -1 && this->m_PartyS[party_number].bWaitSlot[i] == 0 )
		{
			this->m_PartyS[party_number].Number[i] = usernumber;
			this->m_PartyS[party_number].DbNumber[i] = dbnumber;
			this->m_PartyS[party_number].Count++;
			this->SetLevel(party_number, level);
			this->m_PartyS[party_number].m_UserPKLevel[i] = gObj[usernumber].m_PK_Level;
			if (this->m_PartyS[party_number].m_UserPKLevel[i] >= 5)
			{
				if (this->m_PartyS[party_number].m_PKPartyLevel < this->m_PartyS[party_number].m_UserPKLevel[i])
				{
					this->m_PartyS[party_number].m_PKPartyLevel = this->m_PartyS[party_number].m_UserPKLevel[i];
				}

				this->m_PartyS[party_number].m_nPKUserCount++;
			}

			this->m_PartyS[party_number].nWaitCount++;
			this->m_PartyS[party_number].bWaitSlot[i] = 1;
			memcpy(this->m_PartyS[party_number].szWaitName[i], gObj[usernumber].Name, MAX_ACCOUNT_LEN);
			return i;
		}
	}

	return -1;
}

// dump 1405AAAA0: a member with a waiting place in the party joins again in his slot
int PartyClass::JoinWaitMember(int party_number, int usernumber)
{
	if ( this->IsParty(party_number) == FALSE || gObjIsConnected(usernumber) == FALSE )
	{
		return -1;
	}

	PARTY_STRUCT & Party = this->m_PartyS[party_number];

	for ( int i = 0; i < MAX_USER_IN_PARTY; i++ )
	{
		if ( Party.Number[i] != -1 || Party.bWaitSlot[i] != 1 || strncmp(Party.szWaitName[i], gObj[usernumber].Name, MAX_ACCOUNT_LEN) != 0 )
		{
			continue;
		}

		if ( i == 0 )	// as the dump, the leader place is not taken back here
		{
			return 0;
		}

		Party.Number[i] = usernumber;
		Party.DbNumber[i] = gObj[usernumber].DBNumber;
		Party.Count++;
		this->SetLevel(party_number, gObj[usernumber].Level);
		Party.m_UserPKLevel[i] = gObj[usernumber].m_PK_Level;

		if ( Party.m_UserPKLevel[i] >= 5 )
		{
			if ( Party.m_PKPartyLevel < Party.m_UserPKLevel[i] )
			{
				Party.m_PKPartyLevel = Party.m_UserPKLevel[i];
			}

			Party.m_nPKUserCount++;
		}

		g_Log.Add("[PMATCHING_R][JoinWaitMember] PNum:%d, Slot:%d, MemberName:%s, MemberIdx:%d", party_number, i, gObj[usernumber].Name, usernumber);
		return i;
	}

	return -1;
}

// dump 1405AAC90: the waiting place of a member that is not on this server any more
bool PartyClass::DelWaitMember(int party_number, char * szName)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return false;
	}

	PARTY_STRUCT & Party = this->m_PartyS[party_number];

	for ( int i = 0; i < MAX_USER_IN_PARTY; i++ )
	{
		if ( Party.Number[i] == -1 && Party.bWaitSlot[i] == 1 && strncmp(Party.szWaitName[i], szName, MAX_ACCOUNT_LEN) == 0 )
		{
			g_Log.Add("[PMATCHING_R][DelWaitMember] PNum:%d, Slot:%d, MemberName:%s", party_number, i, szName);
			Party.bWaitSlot[i] = 0;
			memset(Party.szWaitName[i], 0x00, sizeof(Party.szWaitName[i]));
			Party.nWaitCount--;
			return true;
		}
	}

	return false;
}

// dump 1405A9930
int PartyClass::GetMuHelperAssistCount(int party_number)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return -1;
	}

	int iCount = 0;

	for ( int i = 1; i < MAX_USER_IN_PARTY; i++ )
	{
		if ( this->m_PartyS[party_number].btMuHelperAssist[i] == 1 )
		{
			iCount++;
		}
	}

	return iCount;
}

int PartyClass::Delete(int party_number, int usernumber, int dbnumber, bool bClearWait)	// Kick a User from Party
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return -1;
	}

	for ( int i = 0 ; i<MAX_USER_IN_PARTY ; i++ )
	{
		if ( (this->m_PartyS[party_number].Number[i] == usernumber) && (this->m_PartyS[party_number].DbNumber[i] == dbnumber) )
		{
			this->m_PartyS[party_number].Number[i] = -1;
			this->m_PartyS[party_number].DbNumber[i] = -1;
			this->m_PartyS[party_number].Count--;
			this->m_PartyS[party_number].m_UserPKLevel[i] = 3;
			this->m_PartyS[party_number].btMuHelperAssist[i] = 0;

			if ( bClearWait == true && this->m_PartyS[party_number].bWaitSlot[i] == 1 )
			{
				this->m_PartyS[party_number].nWaitCount--;
				this->m_PartyS[party_number].bWaitSlot[i] = 0;
				memset(this->m_PartyS[party_number].szWaitName[i], 0x00, sizeof(this->m_PartyS[party_number].szWaitName[i]));
			}

			g_Log.Add("[PMATCHING_R][DelPartyMember] PNum:%d, Slot:%d, MemberIdx:%d, MemberName:%s", party_number, i, usernumber, gObj[usernumber].Name);
			return i;
		}
	}

	return -1;
}

void PartyClass::Delete(int party_number, int index, bool bClearWait)	// Kick a User Again
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return;
	}

	if ( index < 0 || index > MAX_USER_IN_PARTY -1 )
	{
		return;
	}

	if ( this->m_PartyS[party_number].Number[index] >= 0 )
	{
		this->m_PartyS[party_number].Number[index] = -1;
		this->m_PartyS[party_number].DbNumber[index] = -1;
		this->m_PartyS[party_number].Count--;
		this->m_PartyS[party_number].m_UserPKLevel[index] = 3;
		this->m_PartyS[party_number].btMuHelperAssist[index] = 0;

		if ( bClearWait == true && this->m_PartyS[party_number].bWaitSlot[index] == 1 )
		{
			this->m_PartyS[party_number].nWaitCount--;
			this->m_PartyS[party_number].bWaitSlot[index] = 0;
			memset(this->m_PartyS[party_number].szWaitName[index], 0x00, sizeof(this->m_PartyS[party_number].szWaitName[index]));
		}
	}
}

int PartyClass::GetPartyCount(int party_number)
{
	if ( this->IsParty( party_number ) == FALSE )
	{
		return -1;
	}

	return this->m_PartyS[party_number].Count;
}

void PartyClass::Paint(int party_number)
{
	if (this->IsParty(party_number) == FALSE )
	{
		return;
	}

	int usern = 0;
	wsprintf( this->m_szTempPaint, "PartyMember(%d) :", this->m_PartyS[party_number].Count);

	for ( int i = 0; i< MAX_USER_IN_PARTY ; i++ )
	{
		if ( (this->m_PartyS[party_number].Number[i] != 0 ) && (this->m_PartyS[party_number].DbNumber[i] != 0 ) )
		{
			usern = this->m_PartyS[party_number].Number[i];

			if ( !gObjIsConnected(usern) )
				continue;

			strcat(this->m_szTempPaint, "[");
			strcat(this->m_szTempPaint, gObj[usern].AccountID);
			strcat(this->m_szTempPaint, "][");
			strcat(this->m_szTempPaint, gObj[usern].Name);
			strcat(this->m_szTempPaint, "], ");
		}
	}

	g_Log.Add(this->m_szTempPaint);
}


struct PMSG_DEFAULT_COUNT
{
	PBMSG_HEAD h;
	BYTE Count;	// 3
};

#pragma pack (1)
struct PMSG_PARTYLIFEALL	// C1 44 entry, 14 bytes in S22 (dump 1405AA220..1405AA25B)
{
	BYTE Life;	// % of MaxLife + AddLife
	BYTE Mana;	// % of MaxMana + AddMana
	BYTE BP;	// S22: % of MaxBP + AddBP (AG)
	char Name[11];
};
#pragma pack ()

void PartyClass::PartyMemberLifeSend(int party_number)
{
	if ( this->IsParty(party_number) == FALSE )
	{
		return;
	}

	PMSG_DEFAULT_COUNT pCount;
	PMSG_PARTYLIFEALL pList;
	int usern;
	char sendbuf[512];
	int lOfs = 0;
	int tlife = 0;

	PHeadSetB((LPBYTE)&pCount, 0x44, sizeof(pCount));
	pCount.Count = this->m_PartyS[party_number].Count;
	lOfs += sizeof(pCount);

	int numbercount = 0;
	
	for ( int i = 0; i<MAX_USER_IN_PARTY ; i++ )
	{
		if ( (this->m_PartyS[party_number].Number[i] >= 0 ) && (this->m_PartyS[party_number].DbNumber[i] >= 0) )
		{
			usern = this->m_PartyS[party_number].Number[i];

			if ( gObjIsConnected(usern) != PLAYER_EMPTY )
			{
				pList.Life = ((gObj[usern].Life) * 100.0f / (gObj[usern].MaxLife+gObj[usern].AddLife));
				pList.Mana = ((gObj[usern].Mana) * 100.0f / (gObj[usern].MaxMana+gObj[usern].AddMana));
				pList.BP = (gObj[usern].MaxBP + gObj[usern].AddBP > 0) ? (BYTE)(gObj[usern].BP * 100 / (gObj[usern].MaxBP + gObj[usern].AddBP)) : 0;	// dump 1405AA248

				if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
				{
					memcpy(pList.Name, gObj[usern].m_PlayerData->m_RealNameOfUBF, MAX_ACCOUNT_LEN+1);
				}

				else
				{
					memcpy(pList.Name, gObj[usern].Name, MAX_ACCOUNT_LEN+1);
				}

				memcpy(&sendbuf[lOfs], &pList, sizeof(pList));
				lOfs += sizeof(pList);
			}

			else
			{
				this->m_PartyS[party_number].Number[i] = -1;
				this->m_PartyS[party_number].DbNumber[i] = -1;
				this->m_PartyS[party_number].Count--;
			}
		}
	}

	pCount.h.size = lOfs;
	memcpy(sendbuf, &pCount, sizeof(pCount));

	for (int i=0 ; i<MAX_USER_IN_PARTY ; i++ )
	{
		usern = this->m_PartyS[party_number].Number[i];

		if ( usern >= 0 )
		{
			IOCP.DataSend(usern, (unsigned char*)sendbuf, lOfs);
		}
	}
}

char PartyClass::GetPKPartyPenalty(int party_number)
{
	return m_PartyS[party_number].m_PKPartyLevel;
}

void PartyClass::UpdatePKUserInfo(int party_number, int usernumber, int dbnumber, char userPKLevel)
{
	if( IsParty(party_number) == FALSE )	return;

	for(int i = 0; i<MAX_USER_IN_PARTY; i++)
	{
		if( m_PartyS[party_number].Number[i] == usernumber && 
			m_PartyS[party_number].DbNumber[i] == dbnumber )
		{
			m_PartyS[party_number].m_UserPKLevel[i] = userPKLevel;
			break;
		}
	}
}

void PartyClass::UpdatePKPartyPanalty(int party_number)
{
	int PKUserCount = 0;
	int usern = 0;
	for(int i = 0; i<MAX_USER_IN_PARTY; i++)
	{
		usern = m_PartyS[party_number].Number[i];
		if(usern >= 0 && m_PartyS[party_number].m_UserPKLevel[i] >= 5)
		{
			if( m_PartyS[party_number].m_PKPartyLevel < m_PartyS[party_number].m_UserPKLevel[i] )
			{
				m_PartyS[party_number].m_PKPartyLevel = m_PartyS[party_number].m_UserPKLevel[i];
			}
			PKUserCount++;
		}
	}
	
	m_PartyS[party_number].m_nPKUserCount = PKUserCount;
	if( PKUserCount == 0 )
	{
		m_PartyS[party_number].m_PKPartyLevel = 3;
	}
}

// dump 1405A8FA0: slot of a member of this server by name
bool PartyClass::GetSlotByName(int party_number, char * szName, int & iSlot)
{
	if (this->IsParty(party_number) == FALSE)
	{
		return false;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iUser = this->m_PartyS[party_number].Number[i];

		if (ObjectMaxRange(iUser) == true && strncmp(gObj[iUser].Name, szName, MAX_ACCOUNT_LEN) == 0)
		{
			iSlot = i;
			return true;
		}
	}

	return false;
}

// dump 1405AA870: the member of iSlot becomes the leader (slot 0) and the old leader takes its slot
bool PartyClass::SwapLeader(int party_number, int iSlot)
{
	if (this->IsParty(party_number) == FALSE || iSlot <= 0 || iSlot >= MAX_USER_IN_PARTY)
	{
		return false;
	}

	PARTY_STRUCT & Party = this->m_PartyS[party_number];

	if (ObjectMaxRange(Party.Number[0]) == false || ObjectMaxRange(Party.Number[iSlot]) == false)
	{
		return false;
	}

	std::swap(Party.Number[0], Party.Number[iSlot]);
	std::swap(Party.DbNumber[0], Party.DbNumber[iSlot]);
	std::swap(Party.m_UserPKLevel[0], Party.m_UserPKLevel[iSlot]);
	std::swap(Party.bITLEnterOK[0], Party.bITLEnterOK[iSlot]);
	std::swap(Party.bITRWithYouOk[0], Party.bITRWithYouOk[iSlot]);
	std::swap(Party.bDSFEnterOK[0], Party.bDSFEnterOK[iSlot]);
	std::swap(Party.bDSNEnterOK[0], Party.bDSNEnterOK[iSlot]);
	std::swap(Party.bWaitSlot[0], Party.bWaitSlot[iSlot]);

	char szName[MAX_ACCOUNT_LEN + 1];
	memcpy(szName, Party.szWaitName[0], sizeof(szName));
	memcpy(Party.szWaitName[0], Party.szWaitName[iSlot], sizeof(szName));
	memcpy(Party.szWaitName[iSlot], szName, sizeof(szName));

	g_Log.Add("[PMATCHING_R][SwapLeader] PNum:%d, OldLeader:%s -> NewLeader:%s", party_number, gObj[Party.Number[iSlot]].Name, gObj[Party.Number[0]].Name);
	return true;
}

void PartyClass::ChangeLeader(int party_number)
{
	int usern = 0;
	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		usern = m_PartyS[party_number].Number[i];
		if (usern >= 0)
		{
			m_PartyS[party_number].Number[0] = m_PartyS[party_number].Number[i];
			m_PartyS[party_number].Number[i] = -1;
			m_PartyS[party_number].DbNumber[0] = m_PartyS[party_number].DbNumber[i];
			m_PartyS[party_number].DbNumber[i] = -1;
			m_PartyS[party_number].m_UserPKLevel[0] = m_PartyS[party_number].m_UserPKLevel[i];
			m_PartyS[party_number].m_UserPKLevel[i] = 3;
			break;
		}
	}
}

// the first member found leads with his slot data and waiting place; he is the leader of the matching party
bool PartyClass::ChangeLeaderMatching(int party_number, char * szNewLeader)
{
	if (this->IsParty(party_number) == FALSE)
	{
		return false;
	}

	PARTY_STRUCT & Party = this->m_PartyS[party_number];

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int usern = Party.Number[i];

		if (usern < 0)
		{
			continue;
		}

		g_Log.Add("[PMATCHING_R][ChangeLeader] PNum:%d, OldLeader:%s -> NewLeader:%s", party_number, Party.szWaitName[0], Party.szWaitName[i]);

		Party.Number[0] = Party.Number[i];
		Party.Number[i] = -1;
		Party.DbNumber[0] = Party.DbNumber[i];
		Party.DbNumber[i] = -1;
		Party.m_UserPKLevel[0] = Party.m_UserPKLevel[i];
		Party.m_UserPKLevel[i] = 3;
		Party.bITLEnterOK[0] = Party.bITLEnterOK[i];
		Party.bITLEnterOK[i] = 0;
		Party.bITRWithYouOk[0] = Party.bITRWithYouOk[i];
		Party.bITRWithYouOk[i] = 0;
		Party.bDSFEnterOK[0] = Party.bDSFEnterOK[i];
		Party.bDSFEnterOK[i] = 0;
		Party.bDSNEnterOK[0] = Party.bDSNEnterOK[i];
		Party.bDSNEnterOK[i] = 0;
		Party.bWaitSlot[0] = Party.bWaitSlot[i];
		Party.bWaitSlot[i] = 0;
		memcpy(Party.szWaitName[0], Party.szWaitName[i], sizeof(Party.szWaitName[0]));
		memset(Party.szWaitName[i], 0x00, sizeof(Party.szWaitName[i]));

		memcpy(szNewLeader, gObj[usern].Name, MAX_ACCOUNT_LEN + 1);
		gObj[usern].m_PlayerData->m_bPartyMatchingLeader = true;
		return true;
	}

	return false;
}

// BattleCore: the server name of the member whose real name is szRealName
bool PartyClass::GetBattleCoreMemberName(int party_number, char * szRealName, char * szName)
{
	if (this->IsParty(party_number) == FALSE || g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE)
	{
		return false;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int usern = this->m_PartyS[party_number].Number[i];

		if (usern > -1 && strcmp(gObj[usern].m_PlayerData->m_RealNameOfUBF, szRealName) == 0)
		{
			strcpy(szName, gObj[usern].Name);
			return true;
		}
	}

	return false;
}

BOOL PartyClass::EnterITL_PartyAuth(int partynumber, int userindex)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return FALSE;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].Number[i] == userindex)
		{
			this->m_PartyS[partynumber].bITLEnterOK[i] = TRUE;
			return TRUE;
		}
	}

	return FALSE;
}

char PartyClass::ReturnOKCount(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return -1;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].bITLEnterOK[i] == TRUE)
		{
			bReturn++;
		}
	}

	return bReturn;
}

void PartyClass::ClearPartyAuthITL(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		this->m_PartyS[partynumber].bITLEnterOK[i] = FALSE;
	}

	g_Log.Add("[ ITL ][ClearPartyAuthITL]PartyID:%d", partynumber);
}

bool PartyClass::AllAgreeEnterITL(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return false;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].bITLEnterOK[i] == TRUE)
		{
			bReturn++;
		}
	}

	return bReturn == MAX_USER_IN_PARTY;
}

BOOL PartyClass::EnterITR_PartyAuth(int partynumber, int userindex)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return FALSE;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].Number[i] == userindex)
		{
			this->m_PartyS[partynumber].bITRWithYouOk[i] = TRUE;
			return TRUE;
		}
	}

	return FALSE;
}

char PartyClass::ReturnOKCountITR(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return -1;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].bITRWithYouOk[i] == TRUE)
		{
			bReturn++;
		}
	}

	return bReturn;
}

void PartyClass::ClearPartyAuthITR(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		this->m_PartyS[partynumber].bITRWithYouOk[i] = FALSE;
	}

	g_Log.Add("[ ITR ][ClearPartyAuthITR]PartyID:%d", partynumber);
}

bool PartyClass::AllAgreeEnterITR(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return false;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].bITRWithYouOk[i] == TRUE)
		{
			bReturn++;
		}
	}

	return bReturn == g_IT_Event.m_iITR_MinUserInParty;
}

BOOL PartyClass::EnterDSF_PartyAuth(int partynumber, int userindex)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return FALSE;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].Number[i] == userindex)
		{
			this->m_PartyS[partynumber].bDSFEnterOK[i] = TRUE;
			return TRUE;
		}
	}

	return FALSE;
}

char PartyClass::DSFReturnOKCount(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return -1;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].bDSFEnterOK[i] == TRUE)
		{
			bReturn++;
		}
	}

	return bReturn;
}

void PartyClass::ClearPartyAuthDSF(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		this->m_PartyS[partynumber].bDSFEnterOK[i] = FALSE;
	}

	g_Log.Add("[DSF][ClearPartyAuthDSF]PartyID:%d", partynumber);
}

bool PartyClass::AllAgreeEnterDSF(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return false;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].bDSFEnterOK[i] == TRUE)
		{
			bReturn++;
		}
	}

	return bReturn == this->GetLorenMarketUserCount(partynumber) && bReturn == 2;
}

BOOL PartyClass::EnterDSN_PartyAuth(int partynumber, int userindex)	// dump 1405AB5D0
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return FALSE;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].Number[i] == userindex)
		{
			this->m_PartyS[partynumber].bDSNEnterOK[i] = TRUE;
			return TRUE;
		}
	}

	return FALSE;
}

char PartyClass::DSNReturnOKCount(int partynumber)	// dump 1405AB630
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return -1;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (this->m_PartyS[partynumber].bDSNEnterOK[i] == TRUE)
		{
			bReturn++;
		}
	}

	return bReturn;
}

void PartyClass::ClearPartyAuthDSN(int partynumber)	// dump 1405AB6B0
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		this->m_PartyS[partynumber].bDSNEnterOK[i] = FALSE;
	}

	g_Log.Add("[DSN][ClearPartyAuthDSN]PartyID:%d", partynumber);
}

bool PartyClass::AllAgreeEnterDSN(int partynumber)	// dump 1405AB720: every member of the party agreed
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return false;
	}

	return this->DSNReturnOKCount(partynumber) == this->GetCount(partynumber);
}

char PartyClass::GetLorenMarketUserCount(int partynumber)
{
	if (this->IsParty(partynumber) == FALSE)
	{
		return -1;
	}

	char bReturn = 0;

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		if (!ObjectMaxRange(this->m_PartyS[partynumber].Number[i]))
		{
			continue;
		}

		if (gObj[this->m_PartyS[partynumber].Number[i]].MapNumber == MAP_INDEX_LORENMARKET)
		{
			bReturn++;
		}
	}

	return bReturn;
}
			

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

