//////////////////////////////////////////////////////////////////////
// DSprotocolExt_Internal.h
// S22: shared state of the DSprotocolExt module (only included by the DSprotocolExt*.cpp files).
// In the dump the handlers use CQuery members of m_DSProtocol (1400BC9A8 + n * 0x7400, all connected to
// CharacterDB by CDataServerProtocol::Init); here the module has its own CQuery objects, one per member
// of the dump that the module uses (index n of the dump in the comments).
#ifndef DSPROTOCOLEXT_INTERNAL_H
#define DSPROTOCOLEXT_INTERNAL_H

#pragma once

#include "Query.h"
#include <mutex>
#include "DSprotocolExt_Packets.h"

#define DSEXT_QUERY_LEN	1024

class CDSProtocolExtDB	// helper object of the module (no virtual functions)
{
public:
	CDSProtocolExtDB();
	~CDSProtocolExtDB();

	CQuery m_ClassQuestDB;		// [0]  1400BC9A8: 14 (class quest monster kill), 16 (change name)
	CQuery m_ItemBankDB;		// [8]  1400F69A8: DD (IBS item list search)
	CQuery m_WarpChatDB;		// [10] 1401051A8: 6D (favourite warp), 6E (block chat), C1 (moss lottery log)
	CQuery m_ITLDB;				// [17] 140137DA8: F0 (Illusion Temple League)
	CQuery m_EvoMonDB;			// [25] 140171DA8: 3E (evolution monster)
	CQuery m_HuntingDB;			// [28] 1401879A8: BC (hunting record)
	CQuery m_MuItemsDB;			// [29] 14018EDA8: 13 (MuItems)
	CQuery m_MixLostDB;			// [30] 1401961A8: C4 (mix lost item info)
	CQuery m_MonsterSoulDB;		// [32] 1401A49A8: 4D (monster soul converter)
	CQuery m_EGQuestDB;			// [36] 1401C19A8: FF (EG quest system)
	CQuery m_HarmonyDB;			// [39] 1401D75A8: 7D (harmony item data / gremory case)
	CQuery m_PlayTimeDB;		// [40] 1401DE9A8: 79 (play time event)
	CQuery m_AnniversaryDB;		// [41] 1401E5DA8: 7A (anniversary)
	CQuery m_ArtifactDB;		// [44] 1401FB9A8: C0 (artifact)
	CQuery m_BlessingBoxDB;		// [45] 140202DA8: 7B (blessing box)
	CQuery m_WingVoucherDB;		// [46] 14020A1A8: 7F (wing voucher)
	CQuery m_SeasonPassDB;		// [47] 1402115A8: 78 00..05 (season pass)
	CQuery m_WingCoreDB;		// [51] 14022E5A8: C5..C8 (wing core)
	std::mutex m_ExpRecoveryLock; // serializes both handlers and their whole SQL unit
	CQuery m_ExpRecoveryDB;		// [53] 14023CDA8: 78 20 / 21 (experience recovery potion)
	CQuery m_ManualPlayDB;		// [55] 14024B5A8: EE (ManualPlayServer play time)

	CRITICAL_SECTION m_EGQuestCriti;	// m_DSProtocol +0x1A4830 (1402611D0) in the dump: FF handlers
	int m_iConnectionCount;
};

extern CDSProtocolExtDB g_DSProtocolExtDB;

// DSprotocolExt.cpp
void DSExt_MuItemsSave(int aIndex, SDHP_REQ_MUITEMS_SAVE * aRecv);								// 13
void DSExt_ClassQuestMonsterKillLoad(int aIndex, SDHP_REQ_CLASSQUEST_MONSTERKILL_LOAD * aRecv);	// 14 00
void DSExt_ClassQuestMonsterKillSave(SDHP_REQ_CLASSQUEST_MONSTERKILL_SAVE * aRecv);			// 14 01
void DSExt_ChangeCharacterName(int aIndex, SDHP_REQ_CHARACTER_NAME_CHANGE * aRecv);			// 16
void DSExt_EvoMonInfoLoad(int aIndex, SDHP_REQ_EVOMON_INFO_LOAD * aRecv);						// 3E 01
void DSExt_EvoMonInfoSave(SDHP_REQ_EVOMON_INFO_SAVE * aRecv);									// 3E 02
void DSExt_MonsterSoulConverterInsert(SDHP_REQ_MONSTERSOUL_CONVERTER_INSERT * aRecv);			// 4D 02
void DSExt_MonsterSoulConverterUpdate(SDHP_REQ_MONSTERSOUL_CONVERTER_UPDATE * aRecv);			// 4D 03
void DSExt_MonsterSoulConverterGainInfoSet(SDHP_REQ_MONSTERSOUL_CONVERTER_GAININFO * aRecv);	// 4D 04
void DSExt_MonsterSoulConverterSelect(int aIndex, SDHP_REQ_MONSTERSOUL_SELECT * aRecv);		// 4D 05
void DSExt_MonsterSoulPurchasesSelect(int aIndex, SDHP_REQ_MONSTERSOUL_SELECT * aRecv);		// 4D 06
void DSExt_MonsterSoulPurchasesUpdate(SDHP_REQ_MONSTERSOUL_PURCHASES_UPDATE * aRecv);			// 4D 07
void DSExt_FavoriteWarpLoad(int aIndex, SDHP_REQ_FAVORITE_WARP_LOAD * aRecv);					// 6D 00
void DSExt_FavoriteWarpSave(SDHP_REQ_FAVORITE_WARP_SAVE * aRecv);								// 6D 01
void DSExt_BlockChatLoad(int aIndex, SDHP_REQ_BLOCKCHAT_LOAD * aRecv);							// 6E 00
void DSExt_BlockChatSave(SDHP_REQ_BLOCKCHAT_SAVE * aRecv);										// 6E 01
void DSExt_MossLotteryLog(SDHP_REQ_MOSS_LOTTERY_LOG * aRecv);									// C1
void DSExt_MixLostItemInfo(SDHP_REQ_MIX_LOST_ITEM_INFO * aRecv);								// C4
void DSExt_IBSItemListSearch(int aIndex, SDHP_REQ_IBS_ITEMLIST_SEARCH * aRecv);				// DD

// DSprotocolExt_Item.cpp
void DSExt_SeasonPassLoad(int aIndex, SDHP_REQ_SEASONPASS_LOAD * aRecv);						// 78 00
void DSExt_SeasonPassSave(SDHP_REQ_SEASONPASS_SAVE * aRecv);									// 78 01
void DSExt_SeasonPassDelete(SDHP_REQ_SEASONPASS_CHARACTER * aRecv);							// 78 02
void DSExt_SeasonPassMissionLoad(int aIndex, SDHP_REQ_SEASONPASS_LOAD * aRecv);				// 78 03
void DSExt_SeasonPassMissionSave(SDHP_REQ_SEASONPASS_MISSION_SAVE * aRecv);					// 78 04 (C2)
void DSExt_SeasonPassMissionReset(SDHP_REQ_SEASONPASS_CHARACTER * aRecv);						// 78 05
void DSExt_ExpRecoveryPotionLoad(int aIndex, SDHP_REQ_EXP_RECOVERY_POTION_LOAD * aRecv);		// 78 20
void DSExt_ExpRecoveryPotionSave(SDHP_REQ_EXP_RECOVERY_POTION_SAVE * aRecv);					// 78 21 (C2)
void DSExt_HarmonyItemLoad(int aIndex, SDHP_REQ_HARMONY_ITEM_LOAD * aRecv);					// 7D 00
void DSExt_HarmonyItemSave(SDHP_REQ_HARMONY_ITEM_SAVE * aRecv);								// 7D 01
void DSExt_HarmonyItemDelete(SDHP_REQ_HARMONY_ITEM_DELETE * aRecv);							// 7D 02
void DSExt_GremoryCaseHarmonyLoad(int aIndex, SDHP_REQ_GREMORYCASE_HARMONY_LOAD * aRecv);		// 7D 11
void DSExt_WingVoucherLoad(int aIndex, SDHP_REQ_WING_VOUCHER_LOAD * aRecv);					// 7F 00
void DSExt_WingVoucherSave(SDHP_REQ_WING_VOUCHER_SAVE * aRecv);								// 7F 01
void DSExt_WingVoucherDelete(SDHP_REQ_WING_VOUCHER_DELETE * aRecv);							// 7F 02
void DSExt_ArtifactLoad(int aIndex, SDHP_REQ_ARTIFACT_LOAD * aRecv);							// C0 00
void DSExt_ArtifactSave(SDHP_ARTIFACT_INFO_LIST * aRecv);										// C0 01 (C2)
void DSExt_ArtifactUpdate(SDHP_REQ_ARTIFACT_UPDATE * aRecv);									// C0 02
void DSExt_WingCoreLoad(int aIndex, SDHP_REQ_WING_CORE_LOAD * aRecv);							// C5
void DSExt_WingCoreSaveAll(SDHP_REQ_WING_CORE_SAVE_ALL * aRecv);								// C6
void DSExt_WingCoreDelete(SDHP_REQ_WING_CORE_DELETE * aRecv);									// C7
void DSExt_WingCoreSave(SDHP_REQ_WING_CORE_SAVE * aRecv);										// C8

// DSprotocolExt_Event.cpp
void DSExt_PlayTimeEventLoad(int aIndex, SDHP_PLAYTIME_EVENT_INFO * aRecv);					// 79 01
void DSExt_PlayTimeEventSave(SDHP_PLAYTIME_EVENT_INFO * aRecv);								// 79 02
void DSExt_AnniversaryQuestLoad(int aIndex, SDHP_REQ_ANNIVERSARY_INFO_LOAD * aRecv);			// 7A 00
void DSExt_AnniversaryQuestSave(SDHP_REQ_ANNIVERSARY_INFO_SAVE * aRecv);						// 7A 01 (C2)
void DSExt_AnniversaryRewardLoad(int aIndex, SDHP_REQ_ANNIVERSARY_INFO_LOAD * aRecv);			// 7A 02
void DSExt_AnniversaryRewardSave(SDHP_REQ_ANNIVERSARY_INFO_SAVE * aRecv);						// 7A 03 (C2)
void DSExt_BlessingBoxLoadRegen(int aIndex, SDHP_BLESSINGBOX_REGEN * aRecv);					// 7B 00
void DSExt_BlessingBoxSaveRegen(SDHP_BLESSINGBOX_REGEN * aRecv);								// 7B 01
void DSExt_BlessingBoxGetUser(int aIndex, SDHP_BLESSINGBOX_USER * aRecv);						// 7B 02
void DSExt_BlessingBoxAddUser(SDHP_REQ_BLESSINGBOX_ADD_USER * aRecv);							// 7B 03
void DSExt_BlessingBoxIncSpread(SDHP_REQ_BLESSINGBOX_ADD_USER * aRecv);						// 7B 04
void DSExt_BlessingBoxRanking(int aIndex, SDHP_REQ_BLESSINGBOX_RANKING * aRecv);				// 7B 05
void DSExt_HuntingRecordLoad(int aIndex, SDHP_REQ_HUNTING_RECORD * aRecv);						// BC 10
void DSExt_HuntingRecordSave(SDHP_REQ_HUNTING_RECORD_SAVE * aRecv);							// BC 11 (C2)
void DSExt_HuntingRecordUserOpenLoad(int aIndex, SDHP_REQ_HUNTING_RECORD * aRecv);				// BC 12
void DSExt_HuntingRecordUserOpenSave(SDHP_REQ_HUNTING_RECORD * aRecv);							// BC 13
void DSExt_HuntingRecordLoadCurrent(int aIndex, SDHP_REQ_HUNTING_RECORD * aRecv);				// BC 14
void DSExt_HuntingRecordDelete(SDHP_REQ_HUNTING_RECORD * aRecv);								// BC 15
void DSExt_ManualPlayTimeLoad(int aIndex, SDHP_REQ_MANUAL_PLAY_TIME_LOAD * aRecv);				// EE 00
void DSExt_ManualPlayTimeSave(SDHP_REQ_MANUAL_PLAY_TIME_SAVE * aRecv);							// EE 01
void DSExt_ITLSaveGuildPoint(SDHP_REQ_ITL_SAVE_GUILD_POINT * aRecv);							// F0 A1
void DSExt_ITLSaveUserPoint(SDHP_REQ_ITL_SAVE_USER_POINT * aRecv);								// F0 A2
void DSExt_ITLRenewGuildRank(SDHP_REQ_ITL_BYTE * aRecv);										// F0 A5
void DSExt_ITLGetGuildRank(int aIndex);														// F0 A6
void DSExt_ITLGetTournament(int aIndex, SDHP_REQ_ITL_BYTE * aRecv);							// F0 A7
void DSExt_ITLUserRewardRenew();																// F0 A8
void DSExt_ITLGetUserRewardList(int aIndex);													// F0 A9
void DSExt_ITLGiveReward(SDHP_REQ_ITL_REWARD * aRecv);											// F0 AA
void DSExt_ITLGetGuildCount(int aIndex, SDHP_REQ_ITL_GUILD_COUNT * aRecv);							// F0 AB
void DSExt_ITLGetUserEnterCount(int aIndex, SDHP_REQ_ITL_NAME * aRecv);						// F0 AC
void DSExt_ITLRelay(int aIndex, LPBYTE aRecv);													// F0 FD
void DSExt_EGQuestSave(SDHP_REQ_EGQUEST_SAVE * aRecv);											// FF 1A
void DSExt_EGQuestIndexInfo(SDHP_REQ_EGQUEST_INDEX_INFO * aRecv, int aIndex);					// FF 1B
void DSExt_EGQuestAddStat(SDHP_REQ_EGQUEST_ADD_STAT * aRecv);									// FF 1C

#endif
