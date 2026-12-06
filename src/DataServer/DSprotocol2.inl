// DSprotocol2.inl
// Members of CDataServerProtocol for the heads E0..FE and C3 (DS-A2), included inside the class in DSprotocol.h.
// Packets in DSprotocol2.h. Handlers in DSprotocol2.cpp (E0..EB, F1..FE) and DSprotocol2_C3.cpp (C3, LuaQuery,
// ExtendedItemOption).
public:
	void Init2();	// connections of the CQuery members below (part of Init 14000FE10)
	bool ProtocolCore2(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);	// heads of 1400118E0 owned by DS-A2, false: not handled

	// ExtendedItemOption (CQuery [57], critical section 1402611F8), also used by the heads 06 / 52 / warehouse of DS-A1
	void ExtendedItemOptionLoad(std::vector<UINT64> & vSerials, std::vector<EXTENDED_ITEM_OPTION_DS> & vOptions);	// 14002D290
	void ExtendedItemOptionSend(int aIndex, int iUserIndex, std::vector<EXTENDED_ITEM_OPTION_DS> & vOptions, BYTE btType);	// 14002D610
	void ExtendedItemOptionChangeSerial(UINT64 OldSerial, UINT64 NewSerial);	// 14002D980

	// Character data sent after the character info (head 06 of DS-A1)
	void GDGrandResetRewardLoad(int aIndex, int iCharacterId, int iUserIndex);	// 140026620 C1 C3:12
	void GDPkClearCooldownLoad(int aIndex, int iCharacterId, int iUserIndex);	// 140026A20 C1 C3:30
	void GDValueLimitLoad(int aIndex, int iUserIndex, int iCharacterId);		// 140026C50 C1 C3:42
	void GDStatsSystemLoad(int aIndex, char * szName, int iUserIndex);			// 14002B230 C2 C3:90

	void PentagramInfoConvert();	// 140029860 (end of Init): IGC_PentagramInfo_old -> IGC_PentagramInfo
	void ValueLimitDailyReset();	// 140026DD0 (timer 1 s)
	void FixQuestMonsterKill();		// 140024940 (menu)
	void FixGiantQuest();			// 140024E50 (menu)

private:
	// E0..E3 pentagram
	void GDReqPentagramJewelLoad(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_LOAD * aRecv);		// 14001F5A0
	void GDReqPentagramJewelSave(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_SAVE * aRecv);		// 14001F9D0
	void GDReqPentagramJewelDelete(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_DELETE * aRecv);	// 14001FCB0
	void GDReqPentagramJewelInsert(int aIndex, SDHP_REQ_PENTAGRAM_JEWEL_INSERT * aRecv);	// 14001FDA0
	// E4 period buff
	void GDReqPeriodBuffInsert(int aIndex, SDHP_REQ_PERIOD_BUFF_INSERT * aRecv);		// 14001EE60
	void GDReqPeriodBuffDelete(int aIndex, SDHP_REQ_PERIOD_BUFF_DELETE * aRecv);		// 14001EEC0
	void GDReqPeriodBuffSelect(int aIndex, SDHP_REQ_PERIOD_BUFF_SELECT * aRecv);		// 14001EEF0
	// E5 arca battle joined users
	void GDReqArcaBattleAllJoinUser(int aIndex);											// 14001ECA0
	// E6 / E7 event inventory
	void GDReqEventInventoryLoad(int aIndex, SDHP_REQ_EVENT_INVENTORY_LOAD * aRecv);		// 1400209D0
	void GDReqEventInventorySave(int aIndex, SDHP_REQ_EVENT_INVENTORY_SAVE * aRecv);		// 140020B80
	// E8 MuRummy / bomb game
	void GDReqMuRummyLoad(int aIndex, SDHP_REQ_MURUMMY_LOAD * aRecv);					// 140020C10
	void GDReqMuRummyInsert(int aIndex, SDHP_REQ_MURUMMY_INSERT * aRecv);				// 140020E40
	void GDReqMuRummyScoreUpdate(int aIndex, SDHP_REQ_MURUMMY_SCORE_UPDATE * aRecv);	// 140020F50
	void GDReqMuRummyUpdate(int aIndex, SDHP_REQ_MURUMMY_UPDATE * aRecv);				// 140021060
	void GDReqMuRummyDelete(int aIndex, SDHP_REQ_MURUMMY_DELETE * aRecv);				// 1400210C0
	void GDReqMuRummySlotUpdate(int aIndex, SDHP_REQ_MURUMMY_SLOT_UPDATE * aRecv);		// 140021100
	void GDReqMuRummyInfoUpdate(int aIndex, SDHP_REQ_MURUMMY_INFO_UPDATE * aRecv);		// 140021170
	void GDReqMuRummyLog(int aIndex, SDHP_REQ_MURUMMY_LOG * aRecv);					// 140021280
	void GDReqBombGameScore(int aIndex, SDHP_REQ_BOMB_GAME_SCORE * aRecv);			// 140024830
	// E9 daily reward / extended item option
	void GDReqDailyRewardLoad(int aIndex, SDHP_REQ_DAILY_REWARD_LOAD * aRecv);		// 14002C660
	void GDReqDailyRewardSave(int aIndex, SDHP_REQ_DAILY_REWARD_SAVE * aRecv);		// 14002C880
	void GDReqDailyRewardLog(int aIndex, SDHP_REQ_DAILY_REWARD_LOG * aRecv);			// 14002C980
	void GDReqExtendedItemOptionSave(SDHP_EXTENDED_ITEM_OPTION_SAVE * aRecv);			// 14002D7C0
	void GDReqExtendedItemOptionDelete(SDHP_REQ_EXTENDED_ITEM_OPTION_DELETE * aRecv);	// 14002D770
	void GDReqExtendedItemOptionSerial(SDHP_REQ_EXTENDED_ITEM_OPTION_SERIAL * aRecv);	// 14002D930
	// EB ability card
	void GDReqAbilityCardLoad(int aIndex, SDHP_REQ_ABILITY_CARD_LOAD * aRecv);		// 140029200
	void GDReqAbilityCardSave(int aIndex, SDHP_REQ_ABILITY_CARD_SAVE * aRecv);		// 140029400
	// F1 muun
	void GDReqMuunInventoryLoad(int aIndex, SDHP_REQ_MUUN_INVENTORY_LOAD * aRecv);	// 1400203A0
	void GDReqMuunInventorySave(int aIndex, SDHP_REQ_MUUN_INVENTORY_SAVE * aRecv);	// 140020560
	void GDReqMuunPeriodInfoSelect(int aIndex, SDHP_REQ_MUUN_INFO_LOAD * aRecv);		// 1400205F0
	void GDReqMuunConditionInfoLoad(int aIndex, SDHP_REQ_MUUN_INFO_LOAD * aRecv);		// 140020890
	void GDReqMuunConditionInfoSave(int aIndex, SDHP_REQ_MUUN_CONDITION_INFO_SAVE * aRecv);	// 140020820
	void GDReqMuunConditionInfoDelete(int aIndex, SDHP_REQ_MUUN_INFO_LOAD * aRecv);	// 1400209A0
	void GDReqMuunPeriodInfoInsert(int aIndex, SDHP_REQ_MUUN_PERIOD_INFO_INSERT * aRecv);	// 140020780
	void GDReqMuunPeriodInfoUpdate(int aIndex, SDHP_REQ_MUUN_PERIOD_INFO_UPDATE * aRecv);	// 1400207D0
	// F3 battle core
	void GDReqBattleCoreUserInfo(int aIndex, SDHP_REQ_BATTLECORE_USERINFO * aRecv);		// 140021900
	void GDReqBattleCoreRegister(int aIndex, SDHP_REQ_BATTLECORE_REGISTER * aRecv);		// 140021A20
	void GDReqBattleCoreCopy(int aIndex, SDHP_REQ_BATTLECORE_COPY * aRecv);				// 140021B30
	void GDReqBattleCoreGetReward(int aIndex, SDHP_REQ_BATTLECORE_GET_REWARD * aRecv);	// 140021E70
	void GDReqBattleCoreCancel(int aIndex, SDHP_REQ_BATTLECORE_CANCEL * aRecv);			// 140021D10
	void GDReqBattleCoreSetReward(int aIndex, SDHP_REQ_BATTLECORE_SET_REWARD * aRecv);	// 1400221A0
	void GDReqBattleCoreCopyPetItem(SDHP_BATTLECORE_COPY_ITEM * aRecv);					// 140021C30
	void GDReqBattleCoreCopyJOHItem(SDHP_BATTLECORE_COPY_ITEM * aRecv);					// 140021CA0
	// F4 gremory case
	void GDReqGremoryCaseAddItem(int aIndex, SDHP_REQ_GREMORY_CASE_ADD * aRecv);			// 140022AE0
	void GDReqGremoryCaseUseItem(int aIndex, SDHP_REQ_GREMORY_CASE_USE * aRecv, BYTE btSub);	// 140022E10 / 140022F50 / 140023090
	void GDReqGremoryCaseItemList(int aIndex, SDHP_REQ_GREMORY_CASE_LIST * aRecv);		// 1400231D0
	// F6 MuQuest / GuideQuest
	void GDReqMuQuestInfoLoad(int aIndex, SDHP_REQ_QUEST_INFO_LOAD * aRecv);			// 140025AD0
	void GDReqMuQuestInfoSave(int aIndex, SDHP_REQ_QUEST_INFO_SAVE * aRecv);			// 140025C80
	void GDReqMuQuestInfoDelete(int aIndex, SDHP_REQ_QUEST_INFO_DELETE * aRecv);		// 140025D00
	void GDReqGuideQuestInfoLoad(int aIndex, SDHP_REQ_QUEST_INFO_LOAD * aRecv);		// 140025D30
	void GDReqGuideQuestInfoSave(int aIndex, SDHP_REQ_QUEST_INFO_SAVE * aRecv);		// 140025EF0
	void GDReqGuideQuestInfoDelete(int aIndex, SDHP_REQ_QUEST_INFO_DELETE * aRecv);	// 140025F70
	// F8 arca battle / acheron guardian
	void GDReqArcaBattleGuildJoin(int aIndex, SDHP_REQ_ARCA_GUILD_JOIN * aRecv);			// 14001D990
	void GDReqArcaBattleGuildMemberJoin(int aIndex, SDHP_REQ_ARCA_GUILD_JOIN * aRecv);		// 14001DA40
	void GDReqArcaBattleEnter(int aIndex, SDHP_REQ_ARCA_ENTER * aRecv);					// 14001DAF0
	void GDReqArcaBattleWinGuildInfoInsert(int aIndex, SDHP_REQ_ARCA_WIN_GUILD_INSERT * aRecv);	// 14001DBA0
	void GDReqArcaBattleWinGuildInfo(int aIndex);											// 14001DD80
	void GDReqDeleteArcaBattleInfo(int aIndex);											// 14001DF30
	void GDReqArcaBattleProcMultiCast(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv);			// 14001DF70
	void GDReqArcaBattleProcState(int aIndex);												// 14001E050
	void GDReqArcaBattleJoinMemberUnder(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv);		// 14001E0D0
	void GDReqArcaBattleJoinMemberUnderReq(int aIndex, SDHP_REQ_ARCA_JOIN_CANCEL * aRecv);	// 14001E2A0
	void GDReqArcaBattleRegisteredMemberCnt(int aIndex, SDHP_REQ_ARCA_REG_MEMBER_CNT * aRecv);	// 14001E4B0
	void GDReqRemoveAllGuildBuffMultiCast(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv);		// 14001E540
	void GDReqArcaBattleMarkCnt(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv);			// 14001E5E0
	void GDReqArcaBattleMarkReg(int aIndex, SDHP_REQ_ARCA_MARK_REG * aRecv);				// 14001E6A0
	void GDReqArcaBattleMarkRank(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv);			// 14001E790
	void GDReqArcaBattleMarkRegDel(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv);		// 14001E960
	void GDReqArcaBattleIsTopRank(int aIndex, SDHP_REQ_ARCA_GUILD_NUMBER * aRecv);		// 14001E9A0
	void GDReqArcaBattleMarkRegAllDel(int aIndex);											// 14001EA60
	void GDReqArcaBattleAllGuildMarkCnt(int aIndex);										// 14001EAA0
	void GDReqArcaBattleMarkRegSet(int aIndex, SDHP_REQ_ARCA_MARK_REG_SET * aRecv);		// 14001EC30
	void GDReqArcaBattleGuildRegInit(int aIndex);											// 14001EC50
	void GDReqAcheronGuardianProcMultiCast(int aIndex, SDHP_REQ_ARCA_MAPSVR * aRecv);		// 140021490
	// F9 chaos castle final
	void GDReqChaosCastleFinalSave(int aIndex, SDHP_REQ_CCF_SAVE * aRecv);				// 14001FFD0
	void GDReqChaosCastleFinalPermission(int aIndex, SDHP_REQ_CCF_PERMISSION * aRecv);	// 140020030
	void GDReqChaosCastleFinalLoad(int aIndex, SDHP_REQ_CCF_TYPE * aRecv);				// 1400200F0
	void GDReqChaosCastleFinalRenew(int aIndex, SDHP_REQ_CCF_TYPE * aRecv);				// 140020270
	void GDReqChaosCastleFinalSendMsgAllSvr(int aIndex, SDHP_REQ_CCF_INFO_ALL_SERVER * aRecv);	// 1400202B0
	void GDReqChaosCastleFinalReset(int aIndex);											// 140020370
	// FA / FB / FC / FD / FE
	void GDReqSetCtlCode(int aIndex, SDHP_REQ_SET_CTLCODE * aRecv);						// 14001D3B0
	void GDReqSetSecCode(int aIndex, SDHP_REQ_ACCOUNT_LOCK_CODE * aRecv);					// 14001D3E0
	void GDReqSetILC(int aIndex, SDHP_REQ_ACCOUNT_LOCK_CODE * aRecv);						// 14001D450
	void GDReqDSFCanPartyEnter(int aIndex, SDHP_REQ_DSF_CAN_PARTY_ENTER * aRecv);			// 1400222D0
	void GDReqDSFSavePartyPoint(int aIndex, SDHP_REQ_DSF_SAVE_PARTY_POINT * aRecv);		// 1400223B0
	void GDReqDSFPartyRankRenew(int aIndex, SDHP_REQ_DSF_TYPE * aRecv);					// 140022430
	void GDReqDSFGoFinalParty(int aIndex, SDHP_REQ_DSF_TYPE * aRecv);						// 1400224A0
	void GDReqLuaQuery(int aIndex, SDHP_REQ_LUA_QUERY * aRecv);							// 14002CD90
	void GDReqMonsterKillCountLoad(int aIndex, SDHP_REQ_MONSTER_KILL_COUNT_LOAD * aRecv);	// 14001D4C0
	void GDReqMonsterKillCountSave(int aIndex, SDHP_REQ_MONSTER_KILL_COUNT_SAVE * aRecv);	// 14001D640
	void GDReqPlayerKillerSave(int aIndex, SDHP_REQ_PLAYER_KILLER_SAVE * aRecv);			// 14001D6B0
	// C3
	bool ProtocolCoreC3(int aIndex, LPBYTE aRecv, int iSize);	// case 0xC3 of 1400118E0
	void GDDisconnectOtherChannel(int aIndex, SDHP_DISCONNECT_OTHER_CHANNEL * aRecv);		// 1400226C0
	void GDReqDuelLog(int aIndex, SDHP_REQ_DUEL_LOG * aRecv);								// 1400257F0
	void GDReqGrandResetRewardSave(int aIndex, SDHP_GRAND_RESET_REWARD * aRecv);			// 140026790
	void GDReqServerRelayValue(int aIndex, SDHP_SERVER_RELAY_VALUE * aRecv);				// 140026800
	void GDReqServerRelayData(int aIndex, SDHP_SERVER_RELAY_DATA * aRecv);				// 1400268E0
	void GDReqPkClearCooldownSave(int aIndex, SDHP_PK_CLEAR_COOLDOWN * aRecv);			// 1400269E0
	void GDReqLimitedUseCommandLoad(int aIndex, SDHP_LIMITED_USE_COMMAND * aRecv);		// 140026B10
	void GDReqLimitedUseCommandIncrease(int aIndex, SDHP_LIMITED_USE_COMMAND * aRecv);	// 140026C20
	void GDReqValueLimitSave(int aIndex, SDHP_VALUE_LIMIT * aRecv);						// 140026D70
	void GDReqIceWindCastleData(int aIndex);												// 140027F30
	void GDReqIceWindGuildList(int aIndex);												// 140027E20
	void GDReqIceWindGuildRegister(int aIndex, SDHP_REQ_ICE_WIND_GUILD_REGISTER * aRecv);	// 140027D70
	void GDReqIceWindCastleDataSave(int aIndex, SDHP_ICE_WIND_CASTLE_DATA * aRecv);		// 140028080
	void GDReqIceWindGuildListReset(int aIndex);											// 140028060
	void GDReqDivorce(int aIndex, SDHP_CHARACTER_NAME_DS * aRecv);						// 140028170
	void GDReqDivorceNotify(int aIndex, SDHP_CHARACTER_NAME_DS * aRecv);					// 140028190
	void GDReqHuntPointLoad(int aIndex, SDHP_REQ_HUNT_POINT_LOAD * aRecv);				// 140028260
	void GDReqHuntPointSave(int aIndex, SDHP_REQ_HUNT_POINT_SAVE * aRecv);				// 1400284E0
	void GDReqHuntPointWeekReset(int aIndex, SDHP_REQ_HUNT_POINT_WEEK_RESET * aRecv);		// 1400286E0
	void GDReqHuntPointMonstersReset(int aIndex);											// 140028720
	void GDReqCustomQuestSave(int aIndex, SDHP_CUSTOM_QUEST_INFO * aRecv);				// 140027000
	void GDReqCustomQuestLoad(int aIndex, SDHP_REQ_CHARACTER_INFO_DS * aRecv);			// 140026EC0
	void GDReqResetInfoLoad(int aIndex, SDHP_REQ_CHARACTER_INFO_DS * aRecv);				// 140028740
	void GDReqResetInfoSave(int aIndex, SDHP_REQ_RESET_INFO_SAVE * aRecv);				// 140028810
	void GDReqResetInfoReset(int aIndex, SDHP_REQ_RESET_INFO_SAVE * aRecv);				// 140028830
	void GDReqRestrictedItemList(int aIndex, SDHP_REQ_RESTRICTED_ITEM_LIST * aRecv);		// 140028850
	void GDReqRestrictedItemAdd(int aIndex, SDHP_REQ_RESTRICTED_ITEM_ADD * aRecv);		// 140028A00
	void GDReqAutoStatLoad(int aIndex, SDHP_REQ_CHARACTER_INFO_DS * aRecv);				// 14002CB10
	void GDReqAutoStatSave(int aIndex, SDHP_REQ_AUTO_STAT_SAVE * aRecv);					// 14002CD00
	void GDReqStatsSystemSave(int aIndex, SDHP_STATS_SYSTEM * aRecv);			// 14002B3E0

public:
	// CQuery members of DS-A2 (index of the dump member = (offset - 0x08) / 0x7400); the shared ones (m_CharDB [0],
	// m_CastleDB [4], m_PeriodItemDB [9], m_CharMiscDB [10], m_BattleCoreDB [23]) are declared by DS-A1.
	CQuery m_PentagramDB;		// [6]  +0x2B808 pentagram jewels
	CQuery m_ArcaDB;			// [11] +0x4FC08 arca battle
	CQuery m_QuestExpDB;		// [12] +0x57008 MuQuest / GuideQuest
	CQuery m_CCFinalDB;			// [14] +0x65808 chaos castle final
	CQuery m_RummyDB;			// [15] +0x6CC08 MuRummy / bomb game
	CQuery m_EventInvDB;		// [18] +0x82808 event inventory
	CQuery m_MuunDB;			// [19] +0x89C08 muun
	CQuery m_GremoryCaseDB;		// [22] +0x9F808 gremory case
	CQuery m_DSFinalDB;			// [24] +0xAE008 devil square final
	CQuery m_ValueLimitDB;		// [34] +0xF6808 IGC_ValueLimit
	CQuery m_CustomQuestDB;		// [36] +0x105008 IGC_CustomQuestData (FF heads of DS-B use their own query)
	CQuery m_IceWindDB;			// [37] +0x10C408 ice wind castle
	CQuery m_MarryDB;			// [38] +0x113808 divorce
	CQuery m_StatsSystemDB;		// [42] +0x130808 IGC_StatsSystem save
	CQuery m_StatsSystemLoadDB;	// [43] +0x137C08 IGC_StatsSystemLoad
	CQuery m_ResetInfoDB;		// [48] +0x15C008 IGC_ResetInfo*
	CQuery m_RestrictedItemDB;	// [49] +0x163408 IGC_RestrictedItemInfo
	CQuery m_AbilityCardDB;		// [52] +0x179008 IGC_AbilityCardInfo
	CQuery m_DailyRewardDB;		// [54] +0x187808 IGC_DailyReward
	CQuery m_LuaQueryDB;		// [56] +0x196008 LuaQuery
	CQuery m_ExtendedOptionDB;	// [57] +0x19D408 ExtendedItemOption

	CRITICAL_SECTION m_ValueLimitCriti;		// 1402611A8 (C3:41..43, C3:81, daily reset)
	CRITICAL_SECTION m_ExtendedOptionCriti;	// 1402611F8 (ExtendedItemOption)
	bool m_bInit2Criti;						// critical sections initialized by Init2
	int m_iValueLimitLastDay;				// 14026869C (day of the month of the last IGC_ValueLimit reset)
