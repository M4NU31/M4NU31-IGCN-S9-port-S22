//////////////////////////////////////////////////////////////////////
// DSprotocolExt_Item.cpp
// S22: DataServer heads 78 (season pass, experience recovery potion), 7D (harmony item data,
// gremory case), 7F (wing voucher), C0 (artifact), C5..C8 (wing core).
#include "stdafx.h"
#include "DSprotocolExt.h"
#include "DSprotocolExt_Internal.h"
#include "giocp.h"
#include "TLog.h"
#include "winutil.h"
#include <map>

// ---------------------------------------------------------------------------------------------
// 0x78 season pass

// 14002BD00
void DSExt_SeasonPassLoad(int aIndex, SDHP_REQ_SEASONPASS_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_SeasonPassDB;
	SDHP_ANS_SEASONPASS_LOAD pMsg;
	char szQuery[DSEXT_QUERY_LEN];
	SQLRETURN Result;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x78, 0x00, sizeof(pMsg));

	pMsg.iUserIndex = aRecv->iUserIndex;

	sprintf(szQuery, "SELECT pass_id, pass_type, pass_level, pass_experience, complete_mission, today_exp, mu_pass_reward, gold_pass_reward, premium_pass_reward, last_login FROM IGC_SeasonPass WHERE character_id = %d", aRecv->iCharacterID);

	if ( Query.ExecQuery("%s", szQuery) != TRUE )
	{
		pMsg.btResult = 2;
	}
	else if ( (Result = Query.Fetch()) == SQL_ERROR || Result == SQL_NO_DATA )
	{
		pMsg.btResult = 0;
	}
	else
	{
		pMsg.btResult = 1;
		pMsg.iPassID = Query.GetAsInteger("pass_id");
		pMsg.btPassType = Query.GetAsInteger("pass_type");
		pMsg.btPassLevel = Query.GetAsInteger("pass_level");
		pMsg.iPassExperience = Query.GetAsInteger("pass_experience");
		pMsg.iCompleteMission = Query.GetAsInteger("complete_mission");
		pMsg.iTodayExp = Query.GetAsInteger("today_exp");
		pMsg.btMuPassReward = Query.GetAsInteger("mu_pass_reward");
		pMsg.btGoldPassReward = Query.GetAsInteger("gold_pass_reward");
		pMsg.btPremiumPassReward = Query.GetAsInteger("premium_pass_reward");
		pMsg.i64LastLogin = Query.GetAsInteger64("last_login");
	}

	Query.Close();

	sprintf(szQuery, "SELECT ticket_count, special_point FROM IGC_SeasonPassTicket WHERE character_id = %d", aRecv->iCharacterID);

	if ( Query.ExecQuery("%s", szQuery) == TRUE )
	{
		if ( (Result = Query.Fetch()) == SQL_ERROR || Result == SQL_NO_DATA )
		{
			pMsg.iTicketCount = 0;
			pMsg.iSpecialPoint = 0;
		}
		else
		{
			pMsg.iTicketCount = Query.GetAsInteger("ticket_count");
			pMsg.iSpecialPoint = Query.GetAsInteger("special_point");
		}
	}

	Query.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14002BF70
void DSExt_SeasonPassSave(SDHP_REQ_SEASONPASS_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_SeasonPassDB;
	char szQuery[DSEXT_QUERY_LEN];
	SQLRETURN Result;

	sprintf(szQuery, "SELECT character_id FROM IGC_SeasonPass WHERE character_id = %d", aRecv->iCharacterID);
	Query.ExecQuery("%s", szQuery);

	if ( (Result = Query.Fetch()) != SQL_ERROR && Result != SQL_NO_DATA )
	{
		Query.Close();
		Query.ExecQuery("UPDATE IGC_SeasonPass SET pass_id = %d, pass_type = %d, pass_level = %d, pass_experience = %d, complete_mission = %d, today_exp = %d, mu_pass_reward = %d, gold_pass_reward = %d, premium_pass_reward = %d, last_login = %I64d WHERE character_id = %d",
			aRecv->iPassID, aRecv->btPassType, aRecv->btPassLevel, aRecv->iPassExperience, aRecv->iCompleteMission, aRecv->iTodayExp,
			aRecv->btMuPassReward, aRecv->btGoldPassReward, aRecv->btPremiumPassReward, aRecv->i64LastLogin, aRecv->iCharacterID);
	}
	else
	{
		Query.Close();
		Query.ExecQuery("INSERT INTO IGC_SeasonPass (character_id, pass_id, pass_type, pass_level, pass_experience, complete_mission, today_exp, mu_pass_reward, gold_pass_reward, premium_pass_reward, last_login) VALUES (%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %I64d)",
			aRecv->iCharacterID, aRecv->iPassID, aRecv->btPassType, aRecv->btPassLevel, aRecv->iPassExperience, aRecv->iCompleteMission,
			aRecv->iTodayExp, aRecv->btMuPassReward, aRecv->btGoldPassReward, aRecv->btPremiumPassReward, aRecv->i64LastLogin);
	}

	sprintf(szQuery, "SELECT character_id FROM IGC_SeasonPassTicket WHERE character_id = %d", aRecv->iCharacterID);
	Query.ExecQuery("%s", szQuery);

	if ( (Result = Query.Fetch()) != SQL_ERROR && Result != SQL_NO_DATA )
	{
		Query.Close();
		Query.ExecQuery("UPDATE IGC_SeasonPassTicket SET ticket_count = %d, special_point = %d WHERE character_id = %d",
			aRecv->iTicketCount, aRecv->iSpecialPoint, aRecv->iCharacterID);
	}
	else
	{
		Query.Close();
		Query.ExecQuery("INSERT INTO IGC_SeasonPassTicket (character_id, ticket_count, special_point) VALUES (%d, %d, %d)",
			aRecv->iCharacterID, aRecv->iTicketCount, aRecv->iSpecialPoint);
	}
}

// 14002C160
void DSExt_SeasonPassDelete(SDHP_REQ_SEASONPASS_CHARACTER * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_SeasonPassDB;

	Query.ExecQuery("DELETE FROM IGC_SeasonPass WHERE character_id = %d", aRecv->iCharacterID);
	Query.ExecQuery("DELETE FROM IGC_SeasonPassMission WHERE character_id = %d", aRecv->iCharacterID);
}

// 14002C1A0
void DSExt_SeasonPassMissionLoad(int aIndex, SDHP_REQ_SEASONPASS_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_SeasonPassDB;
	BYTE btBuffer[0x2000];
	SDHP_ANS_SEASONPASS_MISSION_LOAD pMsg;
	SEASONPASS_MISSION_DATA Data;
	char szQuery[DSEXT_QUERY_LEN];
	int iSize = sizeof(SDHP_ANS_SEASONPASS_MISSION_LOAD);
	int iCount = 0;
	SQLRETURN Result;

	memset(btBuffer, 0, sizeof(btBuffer));
	memset(&pMsg, 0, sizeof(pMsg));

	sprintf(szQuery, "SELECT mission_index, mission_type, current_step, current_amount FROM IGC_SeasonPassMission WHERE character_id = %d ORDER BY mission_index", aRecv->iCharacterID);

	if ( Query.ExecQuery("%s", szQuery) != TRUE )
	{
		pMsg.btResult = 0;
	}
	else
	{
		Result = Query.Fetch();

		while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
		{
			if ( iSize + sizeof(Data) > sizeof(btBuffer) )	// not in the dump (no bound check)
			{
				break;
			}

			memset(&Data, 0, sizeof(Data));
			Data.btMissionIndex = Query.GetAsInteger("mission_index");
			Data.btMissionType = Query.GetAsInteger("mission_type");
			Data.btCurrentStep = Query.GetAsInteger("current_step");
			Data.iCurrentAmount = Query.GetAsInteger("current_amount");

			memcpy(&btBuffer[iSize], &Data, sizeof(Data));
			iSize += sizeof(Data);
			iCount++;

			Result = Query.Fetch();
		}

		pMsg.btResult = 1;
	}

	Query.Close();

	PHeadSubSetW((LPBYTE)&pMsg, 0x78, 0x03, iSize);
	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.btCount = iCount;

	memcpy(btBuffer, &pMsg, sizeof(pMsg));

	DataSend(aIndex, btBuffer, iSize);
}

// 14002C370
void DSExt_SeasonPassMissionSave(SDHP_REQ_SEASONPASS_MISSION_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_SeasonPassDB;
	SEASONPASS_MISSION_DATA * lpData = (SEASONPASS_MISSION_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_SEASONPASS_MISSION_SAVE));

	Query.ExecQuery("DELETE FROM IGC_SeasonPassMission WHERE character_id = %d", aRecv->iCharacterID);
	Query.Close();

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		Query.ExecQuery("INSERT INTO IGC_SeasonPassMission (character_id, mission_index, mission_type, current_step, current_amount) VALUES (%d, %d, %d, %d, %d)",
			aRecv->iCharacterID, lpData[i].btMissionIndex, lpData[i].btMissionType, lpData[i].btCurrentStep, lpData[i].iCurrentAmount);
		Query.Close();
	}
}

// 14002C410
void DSExt_SeasonPassMissionReset(SDHP_REQ_SEASONPASS_CHARACTER * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_SeasonPassDB;

	Query.ExecQuery("UPDATE IGC_SeasonPass SET complete_mission = 0, today_exp = 0 WHERE character_id = %d", aRecv->iCharacterID);
	Query.ExecQuery("DELETE FROM IGC_SeasonPassMission WHERE character_id = %d", aRecv->iCharacterID);
}

// ---------------------------------------------------------------------------------------------
// 0x78 experience recovery potion

// S22 IGC.DataServer_dump.exe sub_14002C450. Same query/order/ten rows;
// failed Exec/Fetch is not an empty successful load. Echo SDK name/join key.
void DSExt_ExpRecoveryPotionLoad(int aIndex, SDHP_REQ_EXP_RECOVERY_POTION_LOAD* lpMsg)
{
	std::lock_guard<std::mutex> lock(g_DSProtocolExtDB.m_ExpRecoveryLock);
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ExpRecoveryDB;
	char szName[MAX_ACCOUNT_LEN + 1]{};
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);
	BYTE btBuffer[sizeof(SDHP_ANS_EXP_RECOVERY_POTION_LOAD) + 10 * sizeof(EXP_RECOVERY_POTION_DATA)]{};
	SDHP_ANS_EXP_RECOVERY_POTION_LOAD* lpReply = (SDHP_ANS_EXP_RECOVERY_POTION_LOAD*)btBuffer;
	EXP_RECOVERY_POTION_DATA* lpData = (EXP_RECOVERY_POTION_DATA*)(btBuffer + sizeof(*lpReply));

	if (lpQuery->ExecQuery("SELECT TOP 10 Experience,DeathTime  FROM IGC_ExperienceRecoveryPotion WHERE Name = '%s' ORDER BY DeathTime DESC", SQL_ESCAPE(szName)) == FALSE)
	{
		lpQuery->Close();
		return;
	}

	SQLRETURN sqlResult = lpQuery->Fetch();

	while ((sqlResult == SQL_SUCCESS || sqlResult == SQL_SUCCESS_WITH_INFO) && lpReply->btCount < 10)
	{
		lpData[lpReply->btCount].u64Experience = lpQuery->GetAsInteger64("Experience");
		lpData[lpReply->btCount].i64DeathTime = lpQuery->GetAsInteger64("DeathTime");
		lpReply->btCount++;
		sqlResult = lpQuery->Fetch();
	}

	lpQuery->Close();

	if (sqlResult != SQL_NO_DATA)
	{
		return;
	}

	int iSize = sizeof(*lpReply) + lpReply->btCount * sizeof(EXP_RECOVERY_POTION_DATA);
	PHeadSubSetW(btBuffer, 0x78, 0x20, iSize);
	lpReply->iUserIndex = lpMsg->iUserIndex;
	memcpy(lpReply->szName, szName, sizeof(szName));
	lpReply->dwJoinKey = lpMsg->dwJoinKey;
	DataSend(aIndex, btBuffer, iSize);
}

// S22 IGC.DataServer_dump.exe sub_14002C5D0. Local correction keeps the
// existing delete+insert queries in one transaction; a failed insert must not
// erase the previous death history. No new SQL object or ACK is introduced.
void DSExt_ExpRecoveryPotionSave(SDHP_REQ_EXP_RECOVERY_POTION_SAVE* lpMsg)
{
	std::lock_guard<std::mutex> lock(g_DSProtocolExtDB.m_ExpRecoveryLock);
	CQuery* lpQuery = &g_DSProtocolExtDB.m_ExpRecoveryDB;
	char szName[MAX_ACCOUNT_LEN + 1]{};
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);

	BOOL bResult = lpQuery->ExecQuery("BEGIN TRANSACTION");
	lpQuery->Close();

	if (bResult == FALSE)
	{
		return;
	}

	bResult = lpQuery->ExecQuery("DELETE FROM IGC_ExperienceRecoveryPotion WHERE Name = '%s'", SQL_ESCAPE(szName));
	lpQuery->Close();

	for (int i = 0; i < lpMsg->btCount && bResult != FALSE; i++)
	{
		bResult = lpQuery->ExecQuery("IGC_SaveExperienceRecoveryPotionData '%s', %llu, %lld", SQL_ESCAPE(szName), lpMsg->m_Data[i].u64Experience, lpMsg->m_Data[i].i64DeathTime);
		lpQuery->Close();
	}

	if (bResult != FALSE)
	{
		bResult = lpQuery->ExecQuery("COMMIT TRANSACTION");
		lpQuery->Close();
	}

	if (bResult == FALSE)
	{
		lpQuery->ExecQuery("IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION");
		lpQuery->Close();
	}
}

// ---------------------------------------------------------------------------------------------
// 0x7D harmony item data

// Fills the options of a HARMONY_ITEM_DATA from the current row (140029E00 / 14002A320)
static void DSExt_GetHarmonyOptions(CQuery & Query, HARMONY_ITEM_DATA * lpData)
{
	lpData->btOpt1 = Query.GetAsInteger("Opt1");
	lpData->wOpt1Value = Query.GetAsInteger("Opt1value");
	lpData->btOpt2 = Query.GetAsInteger("Opt2");
	lpData->wOpt2Value = Query.GetAsInteger("Opt2value");
	lpData->btOpt3 = Query.GetAsInteger("Opt3");
	lpData->wOpt3Value = Query.GetAsInteger("Opt3value");
}

// 140029E00
void DSExt_HarmonyItemLoad(int aIndex, SDHP_REQ_HARMONY_ITEM_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HarmonyDB;
	BYTE btBuffer[0x2000];
	SDHP_ANS_HARMONY_ITEM_LOAD * lpMsg = (SDHP_ANS_HARMONY_ITEM_LOAD *)btBuffer;
	HARMONY_ITEM_DATA * lpData = (HARMONY_ITEM_DATA *)&btBuffer[sizeof(SDHP_ANS_HARMONY_ITEM_LOAD)];
	HARMONY_ITEM_REQ_DATA * lpReq = (HARMONY_ITEM_REQ_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_HARMONY_ITEM_LOAD));
	const int iMaxCount = (sizeof(btBuffer) / sizeof(HARMONY_ITEM_DATA)) - 1;
	SQLRETURN Result;

	memset(btBuffer, 0, sizeof(btBuffer));

	if ( aRecv->wType == 0 )
	{
		for ( int i = 0; i < aRecv->iCount; i++ )
		{
			Query.ExecQuery("SELECT Opt1, Opt1value, Opt2, Opt2value, Opt3, Opt3value FROM IGC_HarmonyItemData WHERE Serial=%I64d", lpReq[i].i64Serial);

			if ( Query.Fetch() != SQL_NO_DATA && lpMsg->iCount < iMaxCount )	// count bound: not in the dump
			{
				HARMONY_ITEM_DATA * lpItem = &lpData[lpMsg->iCount];

				DSExt_GetHarmonyOptions(Query, lpItem);
				lpItem->btPos = lpReq[i].btPos;
				lpItem->i64Serial = lpReq[i].i64Serial;
				lpMsg->iCount++;
			}

			Query.Close();
		}
	}
	else
	{
		for ( int i = 0; i < aRecv->iCount; i++ )
		{
			Query.ExecQuery("EXEC IGC_BattleCore_JewelOfHarmonyLoad %I64d, %d", lpReq[i].i64Serial, aRecv->wServerCode);

			if ( (Result = Query.Fetch()) != SQL_NO_DATA && Result != SQL_ERROR && lpMsg->iCount < iMaxCount )	// count bound: not in the dump
			{
				HARMONY_ITEM_DATA * lpItem = &lpData[lpMsg->iCount];

				DSExt_GetHarmonyOptions(Query, lpItem);
				lpItem->btPos = lpReq[i].btPos;
				lpItem->i64Serial = lpReq[i].i64Serial;
				lpMsg->iCount++;
			}

			Query.Close();
		}
	}

	int iSize = (lpMsg->iCount + 1) * sizeof(HARMONY_ITEM_DATA);

	PHeadSubSetW((LPBYTE)lpMsg, 0x7D, 0x00, iSize);
	lpMsg->iUserIndex = aRecv->iUserIndex;
	lpMsg->iValue = aRecv->iValue;
	memcpy(lpMsg->szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN);
	lpMsg->szAccountID[MAX_ACCOUNT_LEN] = 0;

	DataSend(aIndex, btBuffer, iSize);
}

// 14002A100
void DSExt_HarmonyItemSave(SDHP_REQ_HARMONY_ITEM_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HarmonyDB;
	HARMONY_ITEM_SAVE_DATA * lpData = (HARMONY_ITEM_SAVE_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_HARMONY_ITEM_SAVE));

	if ( aRecv->wType == 0 )
	{
		for ( int i = 0; i < aRecv->iCount; i++ )
		{
			Query.ExecQuery("SELECT Serial FROM IGC_HarmonyItemData WHERE Serial=%I64d", lpData[i].i64Serial);

			if ( Query.Fetch() == SQL_NO_DATA )
			{
				Query.Close();
				Query.ExecQuery("INSERT INTO IGC_HarmonyItemData (Serial, Opt1, Opt1value, Opt2, Opt2value, Opt3, Opt3value) VALUES (%I64d, %d, %d, %d, %d, %d, %d)",
					lpData[i].i64Serial, lpData[i].btOpt1, lpData[i].wOpt1Value, lpData[i].btOpt2, lpData[i].wOpt2Value, lpData[i].btOpt3, lpData[i].wOpt3Value);
			}
			else
			{
				Query.Close();
				Query.ExecQuery("UPDATE IGC_HarmonyItemData SET Opt1=%d, Opt1value=%d, Opt2=%d, Opt2value=%d, Opt3=%d, Opt3value=%d WHERE Serial=%I64d",
					lpData[i].btOpt1, lpData[i].wOpt1Value, lpData[i].btOpt2, lpData[i].wOpt2Value, lpData[i].btOpt3, lpData[i].wOpt3Value, lpData[i].i64Serial);
			}

			Query.Close();
		}
	}
	else
	{
		for ( int i = 0; i < aRecv->iCount; i++ )
		{
			Query.ExecQuery("EXEC IGC_BattleCore_JewelOfHarmonySave %d, %d, %d, %d, %d, %d, %I64d, %d",
				lpData[i].btOpt1, lpData[i].wOpt1Value, lpData[i].btOpt2, lpData[i].wOpt2Value, lpData[i].btOpt3, lpData[i].wOpt3Value,
				lpData[i].i64Serial, aRecv->wServerCode);
			Query.Close();
		}
	}
}

// 14002A2B0
void DSExt_HarmonyItemDelete(SDHP_REQ_HARMONY_ITEM_DELETE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HarmonyDB;

	if ( aRecv->wType == 0 )
	{
		Query.ExecQuery("DELETE FROM IGC_HarmonyItemData WHERE Serial=%I64d", aRecv->i64Serial);
		Query.Close();
	}
	else if ( aRecv->wType == 1 )
	{
		Query.ExecQuery("EXEC IGC_BattleCore_JewelOfHarmonyDelete %I64d, %d", aRecv->i64Serial, aRecv->wServerCode);
		Query.Close();
	}
}

// 14002A320
void DSExt_GremoryCaseHarmonyLoad(int aIndex, SDHP_REQ_GREMORYCASE_HARMONY_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_HarmonyDB;
	BYTE btBuffer[0x2000];
	SDHP_ANS_GREMORYCASE_HARMONY_LOAD * lpMsg = (SDHP_ANS_GREMORYCASE_HARMONY_LOAD *)btBuffer;
	HARMONY_ITEM_DATA * lpData = (HARMONY_ITEM_DATA *)&btBuffer[sizeof(SDHP_ANS_GREMORYCASE_HARMONY_LOAD)];
	const int iMaxCount = (sizeof(btBuffer) - sizeof(SDHP_ANS_GREMORYCASE_HARMONY_LOAD)) / sizeof(HARMONY_ITEM_DATA);
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];
	std::map<int, INT64> mapItem;	// GremoryCaseIndex -> ItemSerial (first row of each index)
	SQLRETURN Result;

	memcpy(szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN);
	szAccountID[MAX_ACCOUNT_LEN] = 0;
	memcpy(szName, aRecv->szName, MAX_ACCOUNT_LEN);
	szName[MAX_ACCOUNT_LEN] = 0;

	memset(btBuffer, 0, sizeof(btBuffer));

	Query.ExecQuery("EXEC IGC_GremoryCaseSelect '%s', '%s', %d", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), aRecv->btStorageType);

	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		int iGremoryCaseIndex = Query.GetAsInteger("GremoryCaseIndex");
		INT64 i64ItemSerial = Query.GetAsInteger64("ItemSerial");

		if ( i64ItemSerial != 0 )
		{
			mapItem.insert(std::pair<int, INT64>(iGremoryCaseIndex, i64ItemSerial));
		}

		Result = Query.Fetch();
	}

	Query.Close();

	for ( std::map<int, INT64>::iterator it = mapItem.begin(); it != mapItem.end(); it++ )
	{
		Query.ExecQuery("SELECT Opt1, Opt1value, Opt2, Opt2value, Opt3, Opt3value FROM IGC_HarmonyItemData WHERE Serial=%I64d", it->second);

		if ( Query.Fetch() != SQL_NO_DATA && lpMsg->iCount < iMaxCount )	// count bound: not in the dump
		{
			HARMONY_ITEM_DATA * lpItem = &lpData[lpMsg->iCount];

			DSExt_GetHarmonyOptions(Query, lpItem);
			lpItem->btPos = (BYTE)it->first;
			lpItem->i64Serial = it->second;
			lpMsg->iCount++;
		}

		Query.Close();
	}

	int iSize = sizeof(SDHP_ANS_GREMORYCASE_HARMONY_LOAD) + lpMsg->iCount * sizeof(HARMONY_ITEM_DATA);

	PHeadSubSetW((LPBYTE)lpMsg, 0x7D, 0x11, iSize);
	lpMsg->iUserIndex = aRecv->iUserIndex;
	lpMsg->btStorageType = aRecv->btStorageType;
	memcpy(lpMsg->szAccountID, szAccountID, sizeof(szAccountID));
	memcpy(lpMsg->szName, szName, sizeof(szName));

	DataSend(aIndex, btBuffer, iSize);
}

// ---------------------------------------------------------------------------------------------
// 0x7F wing voucher

// 14002BA60
void DSExt_WingVoucherLoad(int aIndex, SDHP_REQ_WING_VOUCHER_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_WingVoucherDB;
	BYTE btBuffer[0x2000];
	SDHP_ANS_WING_VOUCHER_LOAD * lpMsg = (SDHP_ANS_WING_VOUCHER_LOAD *)btBuffer;
	WING_VOUCHER_DATA * lpData = (WING_VOUCHER_DATA *)&btBuffer[sizeof(SDHP_ANS_WING_VOUCHER_LOAD)];
	HARMONY_ITEM_REQ_DATA * lpReq = (HARMONY_ITEM_REQ_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_WING_VOUCHER_LOAD));
	const int iMaxCount = (sizeof(btBuffer) - sizeof(SDHP_ANS_WING_VOUCHER_LOAD)) / sizeof(WING_VOUCHER_DATA);

	memset(btBuffer, 0, sizeof(btBuffer));

	for ( int i = 0; i < aRecv->iCount; i++ )
	{
		Query.ExecQuery("SELECT selected_wing, rand_optionlist FROM IGC_WingVoucherInfo WHERE item_serial = %I64d", lpReq[i].i64Serial);

		if ( Query.Fetch() != SQL_NO_DATA && lpMsg->iCount < iMaxCount )	// count bound: not in the dump
		{
			WING_VOUCHER_DATA * lpItem = &lpData[lpMsg->iCount];

			lpItem->btSelectedWing = Query.GetAsInteger("selected_wing");
			lpItem->btRandOptionList = Query.GetAsInteger("rand_optionlist");
			lpItem->btPos = lpReq[i].btPos;
			lpItem->i64Serial = lpReq[i].i64Serial;
			lpMsg->iCount++;
		}

		Query.Close();
	}

	int iSize = sizeof(SDHP_ANS_WING_VOUCHER_LOAD) + lpMsg->iCount * sizeof(WING_VOUCHER_DATA);

	PHeadSubSetW((LPBYTE)lpMsg, 0x7F, 0x00, iSize);
	lpMsg->iUserIndex = aRecv->iUserIndex;
	memcpy(lpMsg->szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN);
	lpMsg->szAccountID[MAX_ACCOUNT_LEN] = 0;

	DataSend(aIndex, btBuffer, iSize);
}

// 14002BBF0
void DSExt_WingVoucherSave(SDHP_REQ_WING_VOUCHER_SAVE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_WingVoucherDB;
	WING_VOUCHER_SAVE_DATA * lpData = (WING_VOUCHER_SAVE_DATA *)((LPBYTE)aRecv + sizeof(SDHP_REQ_WING_VOUCHER_SAVE));

	for ( int i = 0; i < aRecv->iCount; i++ )
	{
		Query.ExecQuery("SELECT item_serial FROM IGC_WingVoucherInfo WHERE item_serial = %I64d", lpData[i].i64Serial);

		if ( Query.Fetch() == SQL_NO_DATA )
		{
			Query.Close();
			Query.ExecQuery("INSERT INTO IGC_WingVoucherInfo (item_serial, selected_wing, rand_optionlist) VALUES (%I64d, %d, %d)",
				lpData[i].i64Serial, lpData[i].btSelectedWing, lpData[i].btRandOptionList);
		}
		else
		{
			Query.Close();
			Query.ExecQuery("UPDATE IGC_WingVoucherInfo SET selected_wing = %d, rand_optionlist = %d WHERE item_serial = %I64d",
				lpData[i].btSelectedWing, lpData[i].btRandOptionList, lpData[i].i64Serial);
		}

		Query.Close();
	}
}

// 14002BCD0
void DSExt_WingVoucherDelete(SDHP_REQ_WING_VOUCHER_DELETE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_WingVoucherDB;

	Query.ExecQuery("DELETE FROM IGC_WingVoucherInfo WHERE item_serial = %I64d", aRecv->i64Serial);
	Query.Close();
}

// ---------------------------------------------------------------------------------------------
// 0xC0 artifact

// 14002B580
void DSExt_ArtifactLoad(int aIndex, SDHP_REQ_ARTIFACT_LOAD * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_ArtifactDB;
	BYTE btBuffer[0x1000];
	SDHP_ARTIFACT_INFO_LIST * lpMsg = (SDHP_ARTIFACT_INFO_LIST *)btBuffer;
	ARTIFACT_INFO * lpData = (ARTIFACT_INFO *)&btBuffer[sizeof(SDHP_ARTIFACT_INFO_LIST)];
	const int iMaxCount = (sizeof(btBuffer) - sizeof(SDHP_ARTIFACT_INFO_LIST)) / sizeof(ARTIFACT_INFO);
	char szName[MAX_ACCOUNT_LEN + 1];
	SQLRETURN Result;

	memset(btBuffer, 0, sizeof(btBuffer));

	memcpy(szName, aRecv->szName, MAX_ACCOUNT_LEN);
	szName[MAX_ACCOUNT_LEN] = 0;

	lpMsg->iUserIndex = aRecv->iUserIndex;
	memcpy(lpMsg->szName, szName, sizeof(szName));
	lpMsg->btCount = 0;

	Query.ExecQuery("SELECT * FROM IGC_ArtifactInfo WHERE Name = '%s'", SQL_ESCAPE(szName));

	Result = Query.Fetch();

	while ( Result != SQL_NO_DATA && Result != SQL_ERROR )
	{
		if ( lpMsg->btCount >= iMaxCount )	// not in the dump (no bound check)
		{
			break;
		}

		ARTIFACT_INFO * lpItem = &lpData[lpMsg->btCount];

		lpItem->btPosition = Query.GetAsInteger("Position");
		lpItem->btArtifactLevel = Query.GetAsInteger("ArtifactLevel");
		lpItem->btArtifactType = Query.GetAsInteger("ArtifactType");
		lpItem->i64Serial = Query.GetAsInteger64("Serial");
		lpItem->btOption1Index = Query.GetAsInteger("Option1Index");
		lpItem->btOption1Value = Query.GetAsInteger("Option1Value");
		lpItem->btOption2Index = Query.GetAsInteger("Option2Index");
		lpItem->btOption2Value = Query.GetAsInteger("Option2Value");
		lpItem->btOption3Index = Query.GetAsInteger("Option3Index");
		lpItem->btOption3Value = Query.GetAsInteger("Option3Value");
		lpItem->btPage = Query.GetAsInteger("Page");
		lpItem->btRI = (Query.GetAsInteger("RI") != 0);

		lpMsg->btCount++;

		Result = Query.Fetch();
	}

	Query.Close();

	int iSize = sizeof(SDHP_ARTIFACT_INFO_LIST) + lpMsg->btCount * sizeof(ARTIFACT_INFO);

	PHeadSubSetW((LPBYTE)lpMsg, 0xC0, 0x00, iSize);

	DataSend(aIndex, btBuffer, iSize);
}

// 14002B7D0
void DSExt_ArtifactSave(SDHP_ARTIFACT_INFO_LIST * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_ArtifactDB;
	ARTIFACT_INFO * lpData = (ARTIFACT_INFO *)((LPBYTE)aRecv + sizeof(SDHP_ARTIFACT_INFO_LIST));

	for ( int i = 0; i < aRecv->btCount; i++ )
	{
		Query.ExecQuery("EXEC IGC_ArtifactUpdate '%s', %d, %I64d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
			SQL_ESCAPE(aRecv->szName), lpData[i].btPosition, lpData[i].i64Serial, lpData[i].btRI, lpData[i].btArtifactLevel, lpData[i].btArtifactType,
			lpData[i].btOption1Index, lpData[i].btOption1Value, lpData[i].btOption2Index, lpData[i].btOption2Value,
			lpData[i].btOption3Index, lpData[i].btOption3Value, lpData[i].btInventoryType, lpData[i].btPage);
		Query.Fetch();
		Query.Close();
	}
}

// 14002B930
void DSExt_ArtifactUpdate(SDHP_REQ_ARTIFACT_UPDATE * aRecv)
{
	CQuery & Query = g_DSProtocolExtDB.m_ArtifactDB;

	if ( aRecv->btMode == 0 )
	{
		Query.ExecQuery("DELETE FROM IGC_ArtifactInfo WHERE Serial=%I64d AND Name='%s'", aRecv->m_Info.i64Serial, SQL_ESCAPE(aRecv->szName));
	}
	else if ( aRecv->btMode == 1 )
	{
		Query.ExecQuery("UPDATE IGC_ArtifactInfo SET Position = %d, ArtifactLevel = %d, ArtifactType = %d, Option1Index = %d, Option1Value = %d, Option2Index = %d, Option2Value = %d, Option3Index = %d, Option3Value = %d, InventoryType = %d, Page = %d WHERE Name ='%s' AND Serial = %I64d",
			aRecv->m_Info.btPosition, aRecv->m_Info.btArtifactLevel, aRecv->m_Info.btArtifactType,
			aRecv->m_Info.btOption1Index, aRecv->m_Info.btOption1Value, aRecv->m_Info.btOption2Index, aRecv->m_Info.btOption2Value,
			aRecv->m_Info.btOption3Index, aRecv->m_Info.btOption3Value, aRecv->m_Info.btInventoryType, aRecv->m_Info.btPage,
			SQL_ESCAPE(aRecv->szName), aRecv->m_Info.i64Serial);
	}
}

// ---------------------------------------------------------------------------------------------
// 0xC5..0xC8 wing core

// Account / name of the wing core packets: 10 bytes + terminator, length 1..10 (140028A80 .. 1400290E0)
static bool DSExt_WingCoreGetNames(char * szAccountIn, char * szNameIn, char * szAccountID, char * szName)
{
	memcpy(szAccountID, szAccountIn, MAX_ACCOUNT_LEN);
	szAccountID[MAX_ACCOUNT_LEN] = 0;
	memcpy(szName, szNameIn, MAX_ACCOUNT_LEN);
	szName[MAX_ACCOUNT_LEN] = 0;

	size_t iLen = strlen(szAccountID);

	if ( iLen == 0 || iLen > MAX_ACCOUNT_LEN )
	{
		return false;
	}

	iLen = strlen(szName);

	if ( iLen == 0 || iLen > MAX_ACCOUNT_LEN )
	{
		return false;
	}

	return true;
}

// S22 IGC.DataServer_dump.exe sub_140028A80. Local correction: validate the complete request before executing SQL.
void DSExt_WingCoreLoad(int aIndex, SDHP_REQ_WING_CORE_LOAD * aRecv)
{
	if (aRecv->h.c != 0xC1 || aRecv->h.size < sizeof(*aRecv) || aRecv->h.headcode != 0xC5)
	{
		return;
	}

	CQuery & Query = g_DSProtocolExtDB.m_WingCoreDB;
	BYTE btBuffer[0x2000];
	SDHP_ANS_WING_CORE_LOAD pMsg;
	WING_CORE_INFO Info;
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];
	int iSize = sizeof(SDHP_ANS_WING_CORE_LOAD);
	int iCount = 0;
	SQLRETURN Result;

	if (DSExt_WingCoreGetNames(aRecv->szAccountID, aRecv->szName, szAccountID, szName) == false)
	{
		return;
	}

	memset(btBuffer, 0, sizeof(btBuffer));
	memset(&pMsg, 0, sizeof(pMsg));

	for (int iStorage = 0; iStorage < 2; iStorage++)
	{
		int iStorageCount = 0;

		Query.ExecQuery("EXEC IGC_WingCoreInfoSelect %d, '%s', '%s', %d", aRecv->iCharacterID, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), iStorage);

		Result = Query.Fetch();

		while (Result != SQL_NO_DATA && Result != SQL_ERROR && iStorageCount < MAX_WING_CORE_INFO)
		{
			Info.btCoreIndex = Query.GetAsInteger("CoreIndex");
			Info.wItemType = Query.GetAsInteger("ItemType");
			Info.btCoreLevel = Query.GetAsInteger("CoreLevel");
			Info.btOption1 = Query.GetAsInteger("Option1");
			Info.btOption2 = Query.GetAsInteger("Option2");
			Info.btStorage = iStorage;

			memcpy(&btBuffer[iSize], &Info, sizeof(Info));
			iSize += sizeof(Info);
			iCount++;
			iStorageCount++;

			Result = Query.Fetch();
		}

		Query.Close();
	}

	PHeadSetW((LPBYTE)&pMsg, 0xC5, iSize);
	pMsg.btCount = iCount;
	pMsg.iUserIndex = aRecv->iUserIndex;

	memcpy(btBuffer, &pMsg, sizeof(pMsg));

	DataSend(aIndex, btBuffer, iSize);
}

// S22 IGC.DataServer_dump.exe sub_140028E40. Local correction: validate the complete request before executing SQL.
void DSExt_WingCoreSaveAll(SDHP_REQ_WING_CORE_SAVE_ALL * aRecv)
{
	int iSize = MAKE_NUMBERW(aRecv->h.sizeH, aRecv->h.sizeL);
	int iBaseSize = sizeof(*aRecv) - sizeof(aRecv->m_Info);

	if (aRecv->h.c != 0xC2 || iSize < iBaseSize || aRecv->h.headcode != 0xC6)
	{
		return;
	}

	if (aRecv->btCount > MAX_WING_CORE_INFO * 2 || aRecv->btCount > (iSize - iBaseSize) / sizeof(WING_CORE_INFO))
	{
		return;
	}

	CQuery & Query = g_DSProtocolExtDB.m_WingCoreDB;
	WING_CORE_INFO Info[MAX_WING_CORE_INFO * 2];
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	if (DSExt_WingCoreGetNames(aRecv->szAccountID, aRecv->szName, szAccountID, szName) == false)
	{
		return;
	}

	int iCount = aRecv->btCount;

	memcpy(Info, aRecv->m_Info, iCount * sizeof(WING_CORE_INFO));

	for (int i = 0; i < iCount; i++)
	{
		Query.ExecQuery("EXEC IGC_WingCoreInfoUpdate %d, '%s', '%s', %d, %d, %d, %d, %d, %d", aRecv->iCharacterID, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName),
			Info[i].btStorage, Info[i].btCoreIndex, Info[i].wItemType, Info[i].btCoreLevel, Info[i].btOption1, Info[i].btOption2);
		Query.Close();
	}
}

// S22 IGC.DataServer_dump.exe sub_140028FF0. Local correction: validate the complete request before executing SQL.
void DSExt_WingCoreDelete(SDHP_REQ_WING_CORE_DELETE * aRecv)
{
	if (aRecv->h.c != 0xC1 || aRecv->h.size < sizeof(*aRecv) || aRecv->h.headcode != 0xC7)
	{
		return;
	}

	CQuery & Query = g_DSProtocolExtDB.m_WingCoreDB;
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	if (DSExt_WingCoreGetNames(aRecv->szAccountID, aRecv->szName, szAccountID, szName) == false)
	{
		return;
	}

	Query.ExecQuery("EXEC IGC_WingCoreInfoDelete %d, '%s', '%s', %d, %d", aRecv->iCharacterID, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName), aRecv->btStorage, aRecv->btCoreIndex);
	Query.Close();
}

// S22 IGC.DataServer_dump.exe sub_1400290E0. Local correction: validate the complete request before executing SQL.
void DSExt_WingCoreSave(SDHP_REQ_WING_CORE_SAVE * aRecv)
{
	if (aRecv->h.c != 0xC1 || aRecv->h.size < sizeof(*aRecv) || aRecv->h.headcode != 0xC8)
	{
		return;
	}

	CQuery & Query = g_DSProtocolExtDB.m_WingCoreDB;
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	if (DSExt_WingCoreGetNames(aRecv->szAccountID, aRecv->szName, szAccountID, szName) == false)
	{
		return;
	}

	Query.ExecQuery("EXEC IGC_WingCoreInfoUpdate %d, '%s', '%s', %d, %d, %d, %d, %d, %d", aRecv->iCharacterID, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szName),
		aRecv->m_Info.btStorage, aRecv->m_Info.btCoreIndex, aRecv->m_Info.wItemType, aRecv->m_Info.btCoreLevel,
		aRecv->m_Info.btOption1, aRecv->m_Info.btOption2);
	Query.Close();
}
