//////////////////////////////////////////////////////////////////////
// GameProtocol.cpp
#include "stdafx.h"
#include "CustomOptions.h"
#include "IGCDashboard.h"
#include "PathSystem.h"
#include "GameProtocol.h"
#include "ProtocolParse.h"
#include "EncDec.h"
#include "Config.h"
#include "AntiHack.h"
#include "ReconnectSystem.h"
#include "WindowProc.h"
#include "CharacterInfo.h"
#include "RankBar.h"
#include "CharacterSelect.h"
#include "ItemExt.h"
#include "ExtendedOption.h"
#include "ViewportExt.h"
#include "MapAttrExt.h"
#include "GensExt.h"
#include "SpecialShop.h"
#include "HookManager.h"
#include "BuffToolTip.h"
#include "NewUIManager.h"
#include "UIRankingPanelV2.h"
#include "UIAddStats.h"
#include "UIDailyReward.h"
#include "DailyReward.h"
#include "UIItemBank.h"
#include "ItemBankMng.h"
#include "UICommandWindow.h"
#include "Language.h"
#include "FlagSystem.h"
#include "Controller.h"
#include "CustomMonster.h"
#include "CustomMap.h"
#include "LuaGameScript.h"
#include "CustomJewels.h"
#include "EventManagerEx.h"
#include "MainPatch.h"
#include "CameraNew.h"
#include "ExpToolTip.h"
#include "LuaManager.h"
#include "..\Library\Cryptopp\sha.h"
#include "..\Library\Cryptopp\hmac.h"
#include <wbemidl.h>
#pragma comment(lib, "wbemuuid.lib")

GameProtocol gGameProtocol;

// dump 10D357C0: the 32 byte key the VM gives to the HMAC<SHA256> ctor 10D35090 (_port\tools\emu\t_hwid.py sign, the same in
// every run)
static const BYTE g_btHWIDSignatureKey[HWID_SIGNATURE_KEY_SIZE] =
{
	0xA3, 0x7F, 0x14, 0xC8, 0x56, 0x2B, 0xE9, 0x01, 0xD4, 0x8A, 0x3C, 0x67, 0xF0, 0x19, 0x5E, 0x2D,
	0xB8, 0x4F, 0x93, 0x16, 0x7A, 0xE5, 0x28, 0xC1, 0x60, 0xD3, 0x4B, 0x9E, 0x82, 0xF7, 0x31, 0x6C,
};

GameProtocol::GameProtocol()
{
	memset(this->m_SessionData, 0, sizeof(this->m_SessionData));
}

GameProtocol::~GameProtocol()
{
}

// Local correction: validate the physical frame before any subcode/payload read.
static bool IsCompleteGameFrame(const BYTE* lpMsg, BYTE btHead, int iSize)
{
	if (lpMsg == NULL || iSize < 3 || iSize > 0xFFFF)
	{
		return false;
	}

	if (lpMsg[0] == 0xC1)
	{
		return lpMsg[1] == iSize && lpMsg[2] == btHead;
	}

	return lpMsg[0] == 0xC2 && iSize >= 4 && MAKEWORD(lpMsg[2], lpMsg[1]) == iSize && lpMsg[3] == btHead;
}

// Count is checked by division so a hostile signed count cannot overflow size arithmetic.
static bool HasCompletePacketRows(int iSize, int iPrefix, int iCount, int iRowSize)
{
	return iPrefix >= 0 && iSize >= iPrefix && iCount >= 0 && iRowSize > 0 && iCount <= (iSize - iPrefix) / iRowSize;
}

// Fixed-width network names need not contain a terminator. Never scan into the next field.
static std::string GetPacketTextUtf8(const char* lpText, size_t iCapacity)
{
	std::string Text(lpText, strnlen_s(lpText, iCapacity));

	return CLanguage::GetTextUtf8(Text.c_str());
}

// S22 IGC_dump.dll sub_10D77F50: original pre-dispatch owner; pass physical FA:B7 and FA:2A lengths to their receivers.
// Returning true also lets the main ProtocolCore process the packet.
bool GameProtocol::ProtocolCorePre(BYTE* lpMsg, BYTE btHead, int iSize, int iEnc)
{
	if (IsCompleteGameFrame(lpMsg, btHead, iSize) == false)
	{
		return false;
	}

	switch (btHead)
	{
		case 0x12:
			return gViewportExt.GCViewportPlayerRecv(lpMsg, iSize);	// sub_10D7CA50; reject an incomplete list before the main.

		case 0x14:
			return gViewportExt.GCViewportDestroyRecv(lpMsg, iSize);	// sub_10D7CAD0; decoded player indices, not header bytes.

		case 0x17:
			if (iSize < (int)sizeof(PMSG_OBJECT_DIE_RECV))
			{
				return false;
			}

			gCharacterInfo.GCObjectDieRecv((PMSG_OBJECT_DIE_RECV*)lpMsg);	// dump 10D79D10
			return true;

		case 0x26:
			if (iSize < (int)4)
			{
				return false;
			}

			if (lpMsg[3] == 0)
			{
				if (iSize < (int)sizeof(PMSG_SERVER_ADDRESS_RECV))
				{
					return false;
				}

				this->GCServerAddressRecv(lpMsg);	// dump 10D7A1B0
			}
			return true;

		case 0x27:
			if (iSize < (int)sizeof(PMSG_MANA_RECV))
			{
				return false;
			}

			gCharacterInfo.GCManaRecv((PMSG_MANA_RECV*)lpMsg);	// dump 10D7A120
			return true;

		case 0x2C:
			if (iSize < (int)sizeof(PMSG_FRUIT_RESULT_RECV))
			{
				return false;
			}

			gCharacterInfo.GCFruitResultRecv((PMSG_FRUIT_RESULT_RECV*)lpMsg);	// dump 10D77EE0
			return true;

		case 0x41:
			if (iSize < ((lpMsg[0] == 0xC2) ? 5 : 4))
			{
				return false;
			}

			if (lpMsg[0] == 0xC1)
			{
				switch (lpMsg[3])
				{
					case 0x04:
						gWindowProc.UpdateTitle(0, 0, 0, 0, false);	// dump 10D7807E
						break;

					case 0x08:
						if (iSize < (int)0x9C)
						{
							return false;
						}

						this->GCCharacterInfoRecv(lpMsg);
						break;

					case 0x20:
						if (iSize < (int)sizeof(PMSG_LEVEL_UP_RECV))
						{
							return false;
						}

						gCharacterInfo.GCLevelUpRecv((PMSG_LEVEL_UP_RECV*)lpMsg);	// dump 10D7A050
						break;

					case 0x23:
						if (iSize < (int)sizeof(PMSG_MASTER_INFO_RECV))
						{
							return false;
						}

						gCharacterInfo.GCMasterInfoRecv((PMSG_MASTER_INFO_RECV*)lpMsg);	// dump 10D7A1D0
						break;

					case 0x24:
						if (iSize < (int)sizeof(PMSG_MASTER_LEVEL_UP_RECV))
						{
							return false;
						}

						gCharacterInfo.GCMasterLevelUpRecv((PMSG_MASTER_LEVEL_UP_RECV*)lpMsg);	// dump 10D7A2A0
						break;

					case 0x11:
						if (iSize < (int)0x1D)
						{
							return false;
						}

						gViewportExt.GCFlagRecv(lpMsg, iSize);	// dump 10D79D70
						break;

					case 0x50:
						if (iSize < (int)sizeof(PMSG_STAT_POINT_RESULT_RECV))
						{
							return false;
						}

						gCharacterInfo.GCStatPointResultRecv((PMSG_STAT_POINT_RESULT_RECV*)lpMsg);	// dump 10D79FC0
						break;

					case 0x51:
						if (iSize < (int)sizeof(PMSG_REGEN_RECV))
						{
							return false;
						}

						gCharacterInfo.GCRegenRecv((PMSG_REGEN_RECV*)lpMsg);	// dump 10D796C0
						break;

					case 0x35:
						if (iSize < (int)sizeof(PMSG_SKILL_TARGET_LIST) || HasCompletePacketRows(iSize, sizeof(PMSG_SKILL_TARGET_LIST), ((PMSG_SKILL_TARGET_LIST*)lpMsg)->wCount, sizeof(WORD)) == false)
						{
							return false;
						}

						gCustomMonster.SetSkillTargets(reinterpret_cast<PMSG_SKILL_TARGET_LIST*>(lpMsg), iSize);
						break;
				}
			}
			else if (lpMsg[0] == 0xC2 && lpMsg[4] == 0x04)
			{
				gReconnectSystem.OnCharacterList();	// dump 10D7CB60
			}
			return true;

		case 0x90:
			if (iSize < (int)4)
			{
				return false;
			}

			if (lpMsg[3] == 0x02)
			{
				gReconnectSystem.OnJoinResult(lpMsg);	// dump 10D7CDD0
			}
			else if (lpMsg[3] == 0xFE)
			{
				if (iSize < 5)
				{
					return false;
				}

				gReconnectSystem.OnLoginResult(lpMsg);	// dump 10D79F40
			}
			return true;

		case 0xBF:
			if (iSize < (int)4)
			{
				return false;
			}

			if (lpMsg[3] == 0x51)
			{
				if (iSize < 13)
				{
					return false;
				}

				gReconnectSystem.SetMuHelperActive(lpMsg[12] == 0);	// dump 10D78686
			}
			return true;

		case 0x9C:
			if (iSize < (int)sizeof(PMSG_EXP_RECV))
			{
				return false;
			}

			gCharacterInfo.GCExpRecv((PMSG_EXP_RECV*)lpMsg);	// dump 10D79F70
			return true;

		case 0xA2:
			if (iSize < (int)sizeof(PMSG_DAMAGE_RECV))
			{
				return false;
			}

			gCharacterInfo.GCDamageRecv((PMSG_DAMAGE_RECV*)lpMsg);	// dump 10D79590
			return true;

		case 0xB2:
			if (iSize < (int)0x26)
			{
				return false;
			}

			ChangeAddress(MAIN_B2_VALUE, *(WORD*)(lpMsg + 0x24));	// dump 10D79DA0: the WORD +0x24 into the code of the main
			return true;

		case 0xDF:
			if (iSize < (int)sizeof(PMSG_LIFE_RECV))
			{
				return false;
			}

			gCharacterInfo.GCLifeRecv((PMSG_LIFE_RECV*)lpMsg);	// dump 10D7A4A0
			return true;

		case 0xC5:
			if (iSize < (int)4)
			{
				return false;
			}

			if (lpMsg[3] == 0x05)
			{
				if (iSize < 0xF7)
				{
					return false;
				}

				// dump 10D7C360: the five stats of the add stats window (WORD +0xC / 0x10 / 0x14 / 0x18 / 0x1C); the command row
				// is shown with a command value
				if (gNewUIManager.m_AddStats != NULL)
				{
					for (int n = 0; n < MAX_ADD_STATS; n++)
					{
						gNewUIManager.m_AddStats->SetStat(n, *(WORD*)(lpMsg + 0xC + n * 4));
					}

					gNewUIManager.m_AddStats->SetStatVisible(ADD_STATS_COMMAND, *(WORD*)(lpMsg + 0x1C) != 0);
				}

				gCharacterInfo.SetC505Value(*(WORD*)(lpMsg + 0xF5));
			}
			return true;

		case 0xF4:
			if (iSize < (int)5)
			{
				return false;
			}

			gWindowProc.UpdateTitle(0, 0, 0, 0, false);	// dump 10D77F7A

			if (gReconnectSystem.IsReconnecting() == true)
			{
				return false;
			}

			if (lpMsg[3] == 0x03)
			{
				if (iSize < 22)
				{
					return false;
				}

				gReconnectSystem.SaveServerAddress((char*)&lpMsg[4], *(WORD*)&lpMsg[20]);	// dump 10D7EC70
			}

			if (gReconnectSystem.IsAutoServerSelect() == true && lpMsg[4] == 0x06)
			{
				PMSG_SERVER_SELECT pMsg;

				pMsg.h.set((LPBYTE)&pMsg, 0xF4, 0x03, sizeof(pMsg));
				pMsg.wServerCode = gReconnectSystem.GetAutoServerCode();

				gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
			}
			return true;

		case 0xFA:
			if (iSize < ((lpMsg[0] == 0xC2) ? 5 : 4))
			{
				return false;
			}

			// handled by the DLL only (never by the main)
			if (lpMsg[0] == 0xC1)
			{
				switch (lpMsg[3])
				{
					case 0x31:	// S22 IGC_dump.dll sub_10D794F0
						gLuaManager.WindowOpenRecv(lpMsg, iSize);
						break;

					case 0x32:	// S22 IGC_dump.dll sub_10D6B060
						gLuaManager.QueueNetPacket(lpMsg, iSize);
						break;

					case 0x01:	// dump 10D7A480
						if (iSize < (int)(sizeof(PMSG_ANS_PLATFORM_HANDSHAKE)))
						{
							return false;
						}

						this->GCSessionDataRecv((PMSG_ANS_PLATFORM_HANDSHAKE*)lpMsg);
						break;

					case 0xA1:	// dump 10D7C430 (dump 10D7833B: encrypted only)
						if (iSize < (int)(sizeof(PMSG_CLIENT_CONFIG)))
						{
							return false;
						}

						if (iEnc == 1)
						{
							this->GCClientConfigRecv((PMSG_CLIENT_CONFIG*)lpMsg);
						}
						break;

					case 0xAA:	// dump 10D7C810 (dump 10D7837E: encrypted only)
						if (iSize < (int)(sizeof(PMSG_CLIENT_PLUGIN_CONFIG)))
						{
							return false;
						}

						if (iEnc == 1)
						{
							this->GCPluginConfigRecv((PMSG_CLIENT_PLUGIN_CONFIG*)lpMsg);
						}
						break;

					case 0x0D:	// dump 10D7A340
						gWindowProc.SetExitConfirm(false);
						gReconnectSystem.Disable();
						gProtocolParse.m_lpCloseSocket(*(DWORD*)(MAIN_SOCKET_OBJECT));
						break;

					case 0xA5:	// dump 10D79D50
						gWindowProc.SetExitConfirm(false);
						gReconnectSystem.Disable();
						gProtocolParse.CloseSessions();
						break;

					case 0xA6:	// dump 10D7840B: exit (import resolved, 10E832C4), then A7
						ExitProcess(0);
						break;

					case 0xA7:	// dump 10D79D40
						gReconnectSystem.Disable();
						break;

					case 0x11:	// dump 10D15F20
						if (iSize < (int)(5))
						{
							return false;
						}

						gAntiHack.GCApiCodeRecv(lpMsg);
						break;

					case 0x0A:	// dump 10D18360 (dump 10D781C4: encrypted only)
						if (iSize < (int)(4 + CAMERA_MAX_MAP))
						{
							return false;
						}

						if (iEnc == 1)
						{
							gCameraNew.SetMapList(lpMsg);
						}
						break;

					case 0x0B:	// dump 10D7C9B0
						if (iSize < (int)(sizeof(PMSG_RESET_COUNT_RECV)))
						{
							return false;
						}

						gCharacterInfo.GCResetCountRecv((PMSG_RESET_COUNT_RECV*)lpMsg);
						break;

					case 0x90:	// dump 10D79DC0
						if (iSize < (int)(sizeof(PMSG_LEVEL_UP_POINT_RECV)))
						{
							return false;
						}

						gCharacterInfo.GCLevelUpPointRecv((PMSG_LEVEL_UP_POINT_RECV*)lpMsg);
						break;

					case 0x91:	// dump 10D79E70
						if (iSize < (int)(sizeof(PMSG_STATS_RECV)))
						{
							return false;
						}

						gCharacterInfo.GCStatsRecv((PMSG_STATS_RECV*)lpMsg);
						break;

					case 0xDE:	// dump 10D7C0E0
						if (iSize < (int)(sizeof(PMSG_CHARLIST_ENABLE_CREATION)))
						{
							return false;
						}

						gCharacterSelect.GCEnableCreationRecv((PMSG_CHARLIST_ENABLE_CREATION*)lpMsg);
						break;

					case 0x10:	// dump 10D79700
						if (iSize < (int)(sizeof(PMSG_CHAT_RECV)))
						{
							return false;
						}

						this->GCChatRecv((PMSG_CHAT_RECV*)lpMsg);
						break;

					case 0x20:	// dump 10D7ACD0
						if (iSize < (int)(sizeof(PMSG_UI_SETTINGS_RECV)))
						{
							return false;
						}

						gNewUIManager.GCSettingsRecv((PMSG_UI_SETTINGS_RECV*)lpMsg);
						break;

					case 0x2B:	// dump 10D78DE0
						if (iSize < (int)(sizeof(PMSG_ITEM_BANK_RESULT_RECV)))
						{
							return false;
						}

						this->GCItemBankPurchaseRecv((PMSG_ITEM_BANK_RESULT_RECV*)lpMsg);
						break;

					case 0x2C:	// dump 10D79030
						if (iSize < (int)(sizeof(PMSG_ITEM_BANK_RESULT_RECV)))
						{
							return false;
						}

						this->GCItemBankDepositRecv((PMSG_ITEM_BANK_RESULT_RECV*)lpMsg);
						break;

					case 0x2D:	// dump 10D791F0
						if (iSize < (int)(sizeof(PMSG_ITEM_BANK_RESULT_RECV)))
						{
							return false;
						}

						this->GCItemBankWithdrawRecv((PMSG_ITEM_BANK_RESULT_RECV*)lpMsg);
						break;

					case 0x2E:	// dump 10D7A580
						if (iSize < (int)(sizeof(PMSG_DAILY_REWARD_LIST_RECV)))
						{
							return false;
						}

						this->GCDailyRewardListRecv((PMSG_DAILY_REWARD_LIST_RECV*)lpMsg);
						break;

					case 0x2F:	// dump 10D78AD0
						if (iSize < (int)(sizeof(PMSG_DAILY_REWARD_RESULT_RECV)))
						{
							return false;
						}

						this->GCDailyRewardResultRecv((PMSG_DAILY_REWARD_RESULT_RECV*)lpMsg);
						break;

					case 0x30:	// dump 10D78D70
						this->GCDailyRewardOpenRecv();
						break;

					case 0xA4:	// dump 10D771D0
						this->GCItemTypeHookRecv();
						break;

					case 0xA2:	// dump 10D7C0C0
						if (iSize < (int)(5))
						{
							return false;
						}

						gCharacterInfo.SetSkillListValue(lpMsg[4]);
						break;

					case 0xB1:	// dump 10D7A560
						if (iSize < (int)(sizeof(PMSG_EARTH_QUAKE)))
						{
							return false;
						}

						gWindowProc.SetEarthQuakeTime(((PMSG_EARTH_QUAKE*)lpMsg)->dwTime * 1000);
						break;

					case 0xB3:	// dump 10D24D20
						if (iSize < (int)(sizeof(PMSG_BUFF_SET_BONUS_RECV)))
						{
							return false;
						}

						gBuffToolTip.GCSetBonusRecv((PMSG_BUFF_SET_BONUS_RECV*)lpMsg);
						break;

					case 0xB5:	// dump 10D24CA0
						if (iSize < (int)(sizeof(PMSG_BUFF_LEVEL_BONUS_RECV)))
						{
							return false;
						}

						gBuffToolTip.GCLevelBonusRecv((PMSG_BUFF_LEVEL_BONUS_RECV*)lpMsg);
						break;

					case 0xB6:	// dump 10D24D80
						if (iSize < (int)(sizeof(PMSG_BUFF_PLAY_BONUS_RECV)))
						{
							return false;
						}

						gBuffToolTip.GCPlayBonusRecv((PMSG_BUFF_PLAY_BONUS_RECV*)lpMsg);
						break;

					case 0x5A:	// S22 IGC_dump.dll sub_10D86720
						gPathSystem.GCPathRecv((PMSG_PATH_SYSTEM_PATH_RECV*)lpMsg, iSize);
						break;

					case 0x5B:	// S22 IGC_dump.dll sub_10D86830
						gPathSystem.GCStateRecv((PMSG_PATH_SYSTEM_STATE_RECV*)lpMsg, iSize);
						break;

					case 0xC1:	// S22 IGC_dump.dll sub_10D2E060
						gCustomOptions.GCItemMoveRecv((PMSG_CUSTOM_OPTION_MOVE_RECV*)lpMsg, iSize);
						break;

					case 0xB8:	// dump 10D24DF0
						if (iSize < (int)(sizeof(PMSG_BUFF_GUILD_BONUS_RECV)))
						{
							return false;
						}

						gBuffToolTip.GCGuildBonusRecv((PMSG_BUFF_GUILD_BONUS_RECV*)lpMsg);
						break;
				}
			}
			else if (lpMsg[0] == 0xC2)
			{
				switch (lpMsg[4])
				{
					case 0x31:	// S22 IGC_dump.dll sub_10D6B1B0
					case 0x32:	// S22 IGC_dump.dll sub_10D6B060
						gLuaManager.QueueNetPacket(lpMsg, iSize);
						break;

					case 0x1A:	// dump 10D78490
						if (iSize < (int)sizeof(PMSG_EXP_TOOLTIP_RECV) || HasCompletePacketRows(iSize, sizeof(PMSG_EXP_TOOLTIP_RECV), ((PMSG_EXP_TOOLTIP_RECV*)lpMsg)->iCount, sizeof(PMSG_EXP_TOOLTIP_BONUS)) == false)
						{
							return false;
						}

						gExpToolTip.GCExpToolTipRecv((PMSG_EXP_TOOLTIP_RECV*)lpMsg, iSize);
						break;

					case 0xA4:	// dump 10D7A360
						if (iSize < (int)(sizeof(PMSG_ITEM_PRICE_RECV)))
						{
							return false;
						}

						gItemExt.GCItemPriceRecv((PMSG_ITEM_PRICE_RECV*)lpMsg);
						break;

					case 0xB2:	// dump 10D7C320
						if (iSize < (int)(sizeof(PMSG_CUSTOM_RANK_VIEWPORT)))
						{
							return false;
						}

						if (HasCompletePacketRows(iSize, sizeof(PMSG_CUSTOM_RANK_VIEWPORT), ((PMSG_CUSTOM_RANK_VIEWPORT*)lpMsg)->btCount, sizeof(PMSG_CUSTOM_RANK_ENTRY)) == false)
						{
							return false;
						}

						gRankBar.GCRankViewportRecv((PMSG_CUSTOM_RANK_VIEWPORT*)lpMsg);
						break;

					case 0xB7:	// dump 10D24E70
						gBuffToolTip.GCCustomTextRecv((PMSG_BUFF_CUSTOM_TEXT_RECV*)lpMsg, iSize);
						break;

					case 0xC0:	// S22 IGC_dump.dll sub_10D2E100
						gCustomOptions.GCOptionListRecv((PMSG_CUSTOM_OPTION_LIST_RECV*)lpMsg, iSize);
						break;

					case 0xC2:	// dump 10D31750
						if (iSize < (int)(sizeof(PMSG_EXTENDED_OPTION_LIST_RECV)))
						{
							return false;
						}

						gExtendedOption.GCExtendedOptionListRecv((PMSG_EXTENDED_OPTION_LIST_RECV*)lpMsg, iSize);
						break;

					case 0xF7:	// dump 10D6D560
						if (iSize < (int)(sizeof(PMSG_MAP_ATTR_EXT_RECV)))
						{
							return false;
						}

						gMapAttrExt.GCMapAttrRecv((PMSG_MAP_ATTR_EXT_RECV*)lpMsg);
						break;

					case 0xF8:	// dump 10D7C410
						if (iSize < (int)(sizeof(PMSG_GENS_BATTLEZONE_DATA_RECV)))
						{
							return false;
						}

						gGensExt.GCBattleZoneDataRecv((PMSG_GENS_BATTLEZONE_DATA_RECV*)lpMsg);
						break;

					case 0x21:	// dump 10D7B970
					case 0x22:	// dump 10D7A670
						this->GCPlayerRankingRecv((PMSG_PLAYER_RANKING_RECV*)lpMsg, iSize);
						break;

					case 0x23:	// dump 10D7AD00
						this->GCEventRankingRecv((PMSG_EVENT_RANKING_RECV*)lpMsg, iSize);
						break;

					case 0x2A:	// dump 10D7A610
						this->GCItemBankListRecv((PMSG_ITEM_BANK_LIST_RECV*)lpMsg, iSize);
						break;
				}
			}

			return false;
	}

	return true;
}

// dump 10D7CC40: after the main ProtocolCore
bool GameProtocol::ProtocolCorePost(BYTE* lpMsg, BYTE btHead, int iSize, int iEnc)
{
	if (IsCompleteGameFrame(lpMsg, btHead, iSize) == false)
	{
		return false;
	}

	gCustomMonster.RestoreGateFacing();

	if (btHead == 0xAE)
	{
		void* lpHero = ((void* (__cdecl *)())0x0069BCF4)();

		((void (__thiscall *)(void*))0x0068E462)(lpHero);

		if (gReconnectSystem.IsMuHelperActive() == true)
		{
			PMSG_MUHELPER_STATE_REQ pMsg;

			pMsg.h.set((LPBYTE)&pMsg, 0xBF, 0x51, sizeof(pMsg));
			pMsg.btState = 0;

			gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
		}
	}

	else if (btHead == 0x31 && lpMsg[0] == 0xC2 && iSize >= 5 && lpMsg[4] == 0x1C)
	{
		gSpecialShop.GCItemListRecv(lpMsg, iSize);	// dump 10D7CCC2
	}
	else if (btHead == 0x34 && lpMsg[0] == 0xC1 && iSize >= 4 && lpMsg[3] == 0x0C)
	{
		gSpecialShop.GCItemIdRecv(lpMsg, iSize);	// dump 10D7CD06
	}
	else if (btHead == 0x34 && lpMsg[0] == 0xC1 && iSize >= 4 && lpMsg[3] == 0x10)
	{
		gSpecialShop.GCPointRecv(lpMsg, iSize);	// dump 10D7CCEF
	}

	else if (btHead == 0x71 && lpMsg[0] == 0xC2 && iSize >= 5 && lpMsg[4] == 0x15 && g_Config.GetTestKey1() == true)
	{
		this->GCWindowResetRecv();	// dump 10D7CD2B
	}

	return true;
}

// dump 10D35EA0 (native, called only by the virtualized 10D35A60; the original name is not recoverable)
// First non empty text of a WMI property on ROOT\CIMV2: "SELECT <property> FROM <class>" or "... WHERE <where>", read as
// VT_BSTR, converted with CP_ACP and with the trailing spaces removed. Returns false when COM / WMI fails or no
// instance gives a text.
static bool GetWmiText(const wchar_t* lpszClass, const wchar_t* lpszProperty, const wchar_t* lpszWhere, char* lpszText, int iTextSize)
{
	bool bResult = false;
	bool bUninitialize = false;
	IWbemLocator* lpLocator = NULL;
	IWbemServices* lpServices = NULL;
	IEnumWbemClassObject* lpEnum = NULL;
	wchar_t szQuery[256];

	HRESULT hResult = CoInitializeEx(NULL, COINIT_MULTITHREADED);

	if (SUCCEEDED(hResult))
	{
		bUninitialize = true;
	}
	else if (hResult != RPC_E_CHANGED_MODE)
	{
		return false;
	}

	if (SUCCEEDED(CoCreateInstance(CLSID_WbemLocator, NULL, CLSCTX_INPROC_SERVER, IID_IWbemLocator, (LPVOID*)&lpLocator)))
	{
		BSTR bstrNamespace = SysAllocString(L"ROOT\\CIMV2");

		hResult = lpLocator->ConnectServer(bstrNamespace, NULL, NULL, NULL, 0, NULL, NULL, &lpServices);

		SysFreeString(bstrNamespace);

		if (SUCCEEDED(hResult))
		{
			CoSetProxyBlanket(lpServices, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE);

			if (lpszWhere != NULL && lpszWhere[0] != 0)
			{
				swprintf_s(szQuery, 256, L"SELECT %s FROM %s WHERE %s", lpszProperty, lpszClass, lpszWhere);
			}
			else
			{
				swprintf_s(szQuery, 256, L"SELECT %s FROM %s", lpszProperty, lpszClass);
			}

			BSTR bstrQuery = SysAllocString(szQuery);
			BSTR bstrLanguage = SysAllocString(L"WQL");

			hResult = lpServices->ExecQuery(bstrLanguage, bstrQuery, WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, NULL, &lpEnum);

			SysFreeString(bstrLanguage);
			SysFreeString(bstrQuery);

			if (SUCCEEDED(hResult))
			{
				IWbemClassObject* lpObject = NULL;
				ULONG uReturn = 0;

				while (lpEnum->Next(WBEM_INFINITE, 1, &lpObject, &uReturn) == WBEM_S_NO_ERROR)
				{
					VARIANT vtValue;

					VariantInit(&vtValue);

					if (lpObject->Get(lpszProperty, 0, &vtValue, NULL, NULL) == WBEM_S_NO_ERROR && vtValue.vt == VT_BSTR && vtValue.bstrVal != NULL && vtValue.bstrVal[0] != 0)
					{
						WideCharToMultiByte(CP_ACP, 0, vtValue.bstrVal, -1, lpszText, iTextSize, NULL, NULL);

						for (int i = (int)strlen(lpszText) - 1; i >= 0 && lpszText[i] == ' '; i--)
						{
							lpszText[i] = 0;
						}

						if (lpszText[0] != 0)
						{
							bResult = true;
						}
					}

					VariantClear(&vtValue);
					lpObject->Release();

					if (bResult != false)
					{
						break;
					}
				}

				lpEnum->Release();
			}
		}
	}

	if (lpServices != NULL)
	{
		lpServices->Release();
	}

	if (lpLocator != NULL)
	{
		lpLocator->Release();
	}

	if (bUninitialize != false)
	{
		CoUninitialize();
	}

	return bResult;
}

// dump 10D35A60 (virtualized), recovered by emulation (_port\tools\emu\t_hwid.py,
// t_hwid_20261026.txt): the 4 WMI texts that are found are joined in this order (strncat_s 10E52F90, 0x280 bytes),
// SHA-256 of the result (CryptoPP::SHA256, 10D35960), the 32 byte digest folded to 16 bytes (d[i] ^ d[i + 16]) and
// written as "XXXX-XXXX-XXXX-XXXX-XXXX-XXXX-XXXX-XXXX" (10D361C0, 39 characters + 0 = the 40 bytes)
void GameProtocol::GetHWID(BYTE* lpHWID)
{
	static const wchar_t* lpszQuery[4][3] =
	{
		{ L"Win32_BIOS", L"SerialNumber", NULL },
		{ L"Win32_BaseBoard", L"SerialNumber", NULL },
		{ L"Win32_DiskDrive", L"SerialNumber", L"Index=0" },
		{ L"Win32_ComputerSystemProduct", L"UUID", NULL },
	};

	char szValue[5][128];
	char szText[640];
	int iCount = 0;
	BYTE btDigest[CryptoPP::SHA256::DIGESTSIZE];
	BYTE btFold[16];

	memset(szValue, 0, sizeof(szValue));
	memset(szText, 0, sizeof(szText));

	for (int i = 0; i < 4; i++)
	{
		if (GetWmiText(lpszQuery[i][0], lpszQuery[i][1], lpszQuery[i][2], szValue[iCount], sizeof(szValue[iCount])) != false)
		{
			iCount++;
		}
	}

	for (int i = 0; i < iCount; i++)
	{
		strncat_s(szText, sizeof(szText), szValue[i], _TRUNCATE);
	}

	if (szText[0] == 0)
	{
		// Pending SDK producer: sub_10DC1C65 is stdcall(output buffer), ret4.
		// The captured path writes 41 bytes; sub_10D35A60 uses an intermediate
		// buffer, then hashes/formats its text into this separate 40-byte field.
		// Do not copy the captured SDK ID or invent its machine-dependent source.
		// This existing zero fallback is still an omission, not original parity.
		memset(lpHWID, 0, 40);
		return;
	}

	CryptoPP::SHA256().CalculateDigest(btDigest, (const BYTE*)szText, strlen(szText));

	for (int i = 0; i < 16; i++)
	{
		btFold[i] = btDigest[i] ^ btDigest[i + 16];
	}

	sprintf_s((char*)lpHWID, 40, "%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X", btFold[0], btFold[1], btFold[2], btFold[3], btFold[4], btFold[5], btFold[6], btFold[7], btFold[8], btFold[9], btFold[10], btFold[11], btFold[12], btFold[13], btFold[14], btFold[15]);
}

// dump 10D357C0 (virtualized), recovered by emulation (_port\tools\emu\t_hwid.py <max> sign,
// t_hwid_20261026.txt): called as 10D357C0(plain HWID, 10F98E64, &F3:03 + 0x6B) by 10D77D60, 10D7CDD0 and 10D7E380, after
// 10D35A60 and before the BuxConvert of the HWID. The 40 HWID bytes and the 16 session bytes are joined (56 bytes),
// HMAC<SHA256> (ctor 10D35090, CalculateDigest 10D20C90) with the fixed 32 byte key, the first 4 digest bytes are written
void GameProtocol::SignHWID(const BYTE* lpHWID, const BYTE* lpSessionData, BYTE* lpSignature)
{
	BYTE btData[40 + SESSION_DATA_SIZE];
	BYTE btDigest[CryptoPP::HMAC<CryptoPP::SHA256>::DIGESTSIZE];

	memcpy(btData, lpHWID, 40);
	memcpy(btData + 40, lpSessionData, SESSION_DATA_SIZE);

	CryptoPP::HMAC<CryptoPP::SHA256>(g_btHWIDSignatureKey, sizeof(g_btHWIDSignatureKey)).CalculateDigest(btDigest, btData, sizeof(btData));

	memcpy(lpSignature, btDigest, HWID_SIGNATURE_SIZE);
}

// dump 10D7C430 (virtualized, __thiscall, "ret 4"), recovered by emulation (_port\tools\emu\t_fa_a1_map.py:
// each field alone against the zero packet, t_fa_a1_map_20261027.txt): the native functions the VM calls, in its order; the
// conditional ones need the byte == 1 (2 does not call them)
void GameProtocol::GCClientConfigRecv(PMSG_CLIENT_CONFIG* lpMsg)
{
	// Protected SDK boundary: btBlockVirtualMachine -> 10DC1C6B (virtual machine check); implementation is deferred, with no fabricated call result.

	gItemExt.SetPersonalStoreMuunItems(lpMsg->btPersonalStoreAllowMuunItems);	// 10D754F0
	gSpecialShop.SetTabEnabled(lpMsg->btSeasonPassSpecialShop);	// 10D34FF0

	if (lpMsg->btOverrideDefense == 1)
	{
		CCharacterInfo::PatchOverrideDefense();	// 10D1B240
	}

	gCharacterInfo.SetMaxLevel(lpMsg->wMaxNormalLevel);	// 10D7D1C0
	gCharacterInfo.SetMaxMasterLevel(lpMsg->wMaxMasterLevelFor3rdClass);	// 10D7D1B0
	CCharacterInfo::SetMaxAttackSpeed(lpMsg->iMaxAttackSpeed);	// 10D1B3C0

	if (lpMsg->btNotAddMasterLevelToLevel == 1)
	{
		CCharacterInfo::PatchNotAddMasterLevel();	// 10D1B2D0
		CCharacterInfo::SubtractShownLevel(lpMsg->wMaxNormalLevel);	// 10D1A7E0
	}

	CCharacterSelect::SetDeleteMaxLevel(lpMsg->iCharacterDeleteMaxLevel);	// 10D1BC70
	CEventManagerEx::SetBossBattleTime(lpMsg->iBossBattleToStart, lpMsg->iBossBattleToClose, lpMsg->iBossBattlePlayDuration);	// 10D71F30

	if (lpMsg->btLiftPKPartyRestriction == 1)
	{
		CMainPatch::PatchLiftPKPartyRestriction();	// 10D6D2F0
	}

	gItemExt.SetExcellentOnSocket(lpMsg->btAllowExcellentOnSocket);	// 10D7D110
	gItemExt.SetExcellentOnLucky(lpMsg->btAllowExcellentOnLucky);	// 10D7D100
	gItemExt.SetEnchantLuckyItem(lpMsg->btAllowEnchantLuckyItemByJewels);	// 10D7D0F0
	gItemExt.SetMaxItemOption(lpMsg->btMaxItemOption);	// 10D7D1A0
	CItemExt::PatchMaxItemOption(lpMsg->btMaxItemOption);	// 10D74000
	CItemExt::PatchWeaponSocketLimit(lpMsg->btTotalWeaponSocketLimit);	// 10D742A0
	CItemExt::PatchErrtelRankUp();	// 10D754B0 (btMaxErrtelRankUp is passed and not used)

	if (lpMsg->btAllowRepairLuckyItemDur0 == 1)
	{
		CItemExt::PatchRepairLuckyItem();	// 10D73F20
	}

	if (lpMsg->btSpellStoneAllowMixAllItem == 1)
	{
		CItemExt::PatchSpellStoneMixAll();	// 10D73F50
	}

	CItemExt::PatchSpellStone(lpMsg->btSpellStoneCreateCount[0], lpMsg->btSpellStoneCreateCount[1], lpMsg->btSpellStoneCreateCount[2],
		lpMsg->btSpellStoneCreateCount[3], lpMsg->btSpellStoneCreateItemMinLevel, lpMsg->btSpellStoneCreateItemMinOption);	// 10D742C0

	if (lpMsg->btAllowTOCAWithTOL == 1)
	{
		CItemExt::PatchTOCAWithTOL();	// 10D73FB0
	}

	if (lpMsg->btAllowETOCAWithETOL == 1)
	{
		CItemExt::PatchETOCAWithETOL();	// 10D73F70
	}

	if (lpMsg->btAllowSameEnhancedOption == 1)
	{
		CItemExt::PatchSameEnhancedOption();	// 10D73FA0
	}

	if (lpMsg->btExpPotionUseAnyChangeUp == 1)
	{
		CItemExt::PatchExpPotionAnyChangeUp();	// 10D73FE0
	}

	gCustomJewels.SetCustomJewelOnLucky(lpMsg->btAllowCustomJewelOnLuckyItem);	// 10D7D0E0
	gCustomJewels.SetDarkBlessMaxLevel(lpMsg->btDarkBlessMaxLevel);	// 10D7D140
	gCustomJewels.SetDarkSoulMaxLevel(lpMsg->btDarkSoulMaxLevel);	// 10D7D150
	gMapAttrExt.SetSwitchEnable(lpMsg->btAllowAllMapPKCtrlMode != 0);	// 10D7D0D0

	if (lpMsg->btCustomEventWindowMove == 1)
	{
		CEventManagerEx::PatchEventWindowMove();	// 10D71F60
	}

	g_btRankingResetsColumn = lpMsg->btResetSystemEnable;	// 10D7D170 (CServerInfoBMD +0x49C)

	if (lpMsg->btExpToolTipMod == 1)
	{
		gLuaManager.InitializeExp();	// local SDK initialization of the native ExpSystemCalc consumer
		gExpToolTip.InitHooks();	// 10D33D10
	}

	for (int i = 0; i < 7; i++)
	{
		gItemExt.SetHPRecoveryLevel(i, (float)lpMsg->iHPRecoveryOptionLevel[i]);	// 10D7D1D0
	}

	gItemExt.SetLuckyCoinExchangeCount(lpMsg->iLuckyCoinExchangeCount);	// 10D7D190
	gCustomJewels.SetBlessSoulOnItems(lpMsg->btUseBlessSoulOnItems);	// 10D7D210
}

// dump 10D7C810 (virtualized, __thiscall, "ret 4"), recovered by emulation (_port\tools\emu\t_fa_aa.py: the
// packet with each field alone, t_fa_aa_20261027.txt): the native functions the VM calls, in its order, with the fields
void GameProtocol::GCPluginConfigRecv(PMSG_CLIENT_PLUGIN_CONFIG* lpMsg)
{
	gFlagSystem.SetTradeEnable(lpMsg->btFlagItemOption != 0);	// 10D34790

	gAntiLag.SetEnable(lpMsg->btAntiLag != 0);	// 10D7D160

	if (lpMsg->btAntiLag == 1)
	{
		gAntiLag.Init();	// 10D16A90
	}

	if (lpMsg->btLicenseValue != 0)
	{
		gIGCDashboard.Start();	// S22 IGC_dump.dll sub_10D36940, recovered nonzero branch.
	}

	// The initialized zero-license branch of sub_10D36940 still enters an
	// unidentified protected call. Retain the existing omission until recovered;
	// do not substitute an invented SDK/license action or force a GS value.

	gCameraNew.SetCamera3D(lpMsg->btCamera3D);	// 10D19A20 (virtualized, _port\tools\emu\t_cam.py)

	g_Config.SetOption6B(lpMsg->btLuaCustomMapEnable != 0);	// 10D7D130

	gCustomMap.SetScriptKey(reinterpret_cast<const BYTE*>(lpMsg->szLuaGameScriptKey));	// sub_10D29D70.
	gCustomMap.SetEnable(lpMsg->btLuaCustomMapEnable != 0);	// sub_10D26D40, including fog.

	gCustomMonster.SetEnable(lpMsg->btLuaCustomMapEnable != 0);	// 10D2A710

	if (lpMsg->btLuaUIEnable == 1)
	{
		g_Config.SetOption6A(lpMsg->btClientDevMode != 0);	// 10D7D180
	}

	// LuaManager 10D4A140/10D4A0B0: VM, bindings, keyed Windows and load event.
	gLuaManager.InitializeUIBase(lpMsg->btLuaUIEnable == 1, reinterpret_cast<const BYTE*>(lpMsg->szLuaUIScriptKey), lpMsg->btLuaUIEnable == 1 && lpMsg->btClientDevMode != 0);
}

// dump 10D7A480 (virtualized, __thiscall, "ret 4"), recovered by emulation
// (_port\tools\emu\t_fa01.py, t_fa01_20261026.txt): the 16 bytes at +4 of C1 FA:01 are copied to 10F98E64; nothing else
void GameProtocol::GCSessionDataRecv(PMSG_ANS_PLATFORM_HANDSHAKE* lpMsg)
{
	memcpy(this->m_SessionData, lpMsg->SessionData, sizeof(this->m_SessionData));
}

// the C1 F3:03 the dump builds in 10D77D60, 10D7E380 and 10D7CDD0 (the same 111 bytes in the three, one helper here)
void GameProtocol::SendJoinIdPass(const char* lpszId, const char* lpszPass, DWORD dwTickCount, const BYTE* lpVersion, const BYTE* lpSerial)
{
	PMSG_IDPASS pMsg;

	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.h.set((LPBYTE)&pMsg, 0xF3, sizeof(pMsg));
	pMsg.subcode = 0x03;

	pMsg.TickCount = dwTickCount;
	memcpy(pMsg.Id, lpszId, sizeof(pMsg.Id));
	memcpy(pMsg.Pass, lpszPass, sizeof(pMsg.Pass));
	memcpy(pMsg.CliVersion, lpVersion, sizeof(pMsg.CliVersion));
	memcpy(pMsg.CliSerial, lpSerial, sizeof(pMsg.CliSerial));
	pMsg.iLanguage = g_Config.GetLanguage();
	pMsg.iPlatform = 0;

	GetHWID(pMsg.HWID);
	SignHWID(pMsg.HWID, this->m_SessionData, pMsg.Signature);	// dump 10D77E37 / 10D7D045 / 10D7E4BB
	g_EncDec.BuxConvert(pMsg.HWID, sizeof(pMsg.HWID));

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);
}

// dump 10D77D60
void GameProtocol::CGJoinIdPassRequest(PMSG_IDPASS_MAIN* lpMsg)
{
	this->SendJoinIdPass(lpMsg->Id, lpMsg->Pass, lpMsg->TickCount, lpMsg->CliVersion, lpMsg->CliSerial);

	gReconnectSystem.SetAccount(lpMsg->Id);
	gReconnectSystem.SetPassword(lpMsg->Pass);
	gReconnectSystem.ClearLoginState();
}

// dump 10D77BA0
void GameProtocol::CGReqMapSvrAuth(PMSG_REQ_MAPSERVERAUTH_MAIN* lpMsg)
{
	PMSG_REQ_MAPSERVERAUTH pMsg;

	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.h.set((LPBYTE)&pMsg, 0xF7, 0x01, sizeof(pMsg));

	memcpy(pMsg.szAccountID, lpMsg->szAccountID, sizeof(pMsg.szAccountID));
	memcpy(pMsg.szCharName, lpMsg->szCharName, sizeof(pMsg.szCharName));
	pMsg.iLanguage = g_Config.GetLanguage();
	pMsg.iJoinAuthCode1 = lpMsg->iJoinAuthCode1;
	pMsg.iJoinAuthCode2 = lpMsg->iJoinAuthCode2;
	pMsg.iJoinAuthCode3 = lpMsg->iJoinAuthCode3;
	pMsg.iJoinAuthCode4 = lpMsg->iJoinAuthCode4;
	pMsg.iTickCount = lpMsg->iTickCount;
	memcpy(pMsg.btCliVersion, lpMsg->btCliVersion, sizeof(pMsg.btCliVersion));
	memcpy(pMsg.btCliSerial, lpMsg->btCliSerial, sizeof(pMsg.btCliSerial));
	pMsg.iPlatform = gProtocolParse.GetPlatform();

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);
}

// dump 10D77840
void GameProtocol::CGLiveClient(PMSG_CLIENTTIME_MAIN* lpMsg)
{
	PMSG_CLIENTTIME pMsg;
	BYTE btHWID[40];
	char szVersion[16];
	BYTE* lpAttribute = *(BYTE**)(MAIN_CHARACTER_ATTRIBUTE);

	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.h.set((LPBYTE)&pMsg, 0xB0, sizeof(pMsg));

	pMsg.wTimeH = (BYTE)(lpMsg->Time >> 8);
	pMsg.wTimeL = (BYTE)(lpMsg->Time);
	pMsg.Agility = *(WORD*)(lpAttribute + 0x1A0) + *(WORD*)(lpAttribute + 0x192);
	pMsg.AttackSpeed = lpMsg->AttackSpeed;
	pMsg.MagicSpeed = lpMsg->MagicSpeed;

	memset(szVersion, 0, sizeof(szVersion));
	_snprintf(szVersion, sizeof(szVersion) - 1, "%s %s", GAMEPROTOCOL_DLL_VERSION, GAMEPROTOCOL_DLL_BUILD);
	strncpy(pMsg.Version, szVersion, sizeof(pMsg.Version));

	GetHWID(btHWID);
	pMsg.dwHWIDCrc = CEncDec::ComputeCRC(btHWID, sizeof(btHWID));
	pMsg.dwLiveValue1 = gAntiHack.GetLiveValue1();
	pMsg.dwLiveValue2 = gAntiHack.GetLiveValue2();

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);
}

// dump 10D77740
void GameProtocol::CGAttack(PMSG_ATTACK* lpMsg)
{
	PMSG_ATTACK pMsg;

	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.h.set((LPBYTE)&pMsg, 0x10, sizeof(pMsg));

	pMsg.NumberH = lpMsg->NumberH;
	pMsg.NumberL = lpMsg->NumberL;
	pMsg.AttackAction = lpMsg->AttackAction;
	pMsg.DirDis = lpMsg->DirDis;
	pMsg.dwAttackKey = CAntiHack::GetNextAttackKey(gAntiHack.m_dwAttackKey);
	gAntiHack.m_dwAttackKey = pMsg.dwAttackKey;

	gProtocolParse.DataSend((BYTE*)&pMsg, pMsg.h.size, 1, 0);
}

// dump 10D77EB0
void GameProtocol::CGSendProcessId()
{
	PMSG_PROCESSID pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xF4, 0x3D, sizeof(pMsg));

	pMsg.dwProcessId = GetCurrentProcessId();

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D7A530
void GameProtocol::CGSendBF0D()
{
	PMSG_BF0D pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xBF, 0x0D, sizeof(pMsg));

	// Native 10FDA014 is CItemExt10FD9F88+0x8C, updated by the FA:A1 setter.
	pMsg.dwValue = static_cast<DWORD>(gItemExt.GetLuckyCoinExchangeCount());

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D77CF0
void GameProtocol::CGCustomMenuSend(BYTE btType)
{
	PMSG_REQ_CUSTOM_MENU pMsg;

	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x20, sizeof(pMsg));

	pMsg.btType = btType;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D77C50
void GameProtocol::CGLevelUpPointAddSend(BYTE btType, WORD wCount)
{
	PMSG_MASS_STATS_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x90, sizeof(pMsg));

	pMsg.btType = btType;
	pMsg.wCount = wCount;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D77C90
void GameProtocol::CGLevelUpPointRemoveSend(BYTE btType, WORD wCount)
{
	PMSG_MASS_STATS_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x91, sizeof(pMsg));

	pMsg.btType = btType;
	pMsg.wCount = wCount;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D77CD0
void GameProtocol::CGPlayerRankingSend()
{
	PMSG_PLAYER_RANKING_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x21, sizeof(pMsg));

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// part of UIRankingPanelV2 10DB2F30 (the packet is built inline there)
void GameProtocol::CGPlayerRankingClassSend(BYTE btClass)
{
	PMSG_PLAYER_RANKING_CLASS_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x22, sizeof(pMsg));

	pMsg.btClass = btClass;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D779F0
void GameProtocol::CGEventRankingSend(BYTE btType, BYTE btLevel)
{
	PMSG_EVENT_RANKING_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x23, sizeof(pMsg));

	pMsg.btType = btType;
	pMsg.btLevel = btLevel;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D779A0
void GameProtocol::CGDailyRewardSend(int iType, int iValue)
{
	PMSG_DAILY_REWARD_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x2F, sizeof(pMsg));

	pMsg.iType = iType;
	pMsg.iValue = iValue;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D77A30
void GameProtocol::CGItemBankPurchaseSend(int iType, int iLevel)
{
	PMSG_ITEM_BANK_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x2B, sizeof(pMsg));

	pMsg.iType = iType;
	pMsg.iValue = iLevel;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D77A80
void GameProtocol::CGItemBankDepositSend(int iType, int iCount)
{
	PMSG_ITEM_BANK_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x2C, sizeof(pMsg));

	pMsg.iType = iType;
	pMsg.iValue = iCount;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D77AD0
void GameProtocol::CGItemBankWithdrawSend(int iType, int iCount)
{
	PMSG_ITEM_BANK_REQ pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x2D, sizeof(pMsg));

	pMsg.iType = iType;
	pMsg.iValue = iCount;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 0, 0);
}

// dump 10D7CB90: the text ("%s" 10E8B4A4, 256 bytes) as a S2C notice given to the main; the size counts the text from its
// 5th byte (strlen at +0x11), as the dump
void GameProtocol::PostNotice(const char* lpszText)
{
	PMSG_NOTICE_FAKE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.h.set((LPBYTE)&pMsg, 0x0D, 0);

	_snprintf_s(pMsg.szMessage, sizeof(pMsg.szMessage), _TRUNCATE, "%s", lpszText);

	pMsg.h.size = (BYTE)((strlen(&pMsg.szMessage[4]) + NOTICE_SIZE_BASE) % 0xFF);

	gProtocolParse.m_lpProtocolCore(pMsg.h.headcode, (BYTE*)&pMsg, pMsg.h.size, 0);
}

// dump 10D78DE0: result 0 a new bank (the old one of the type is cleared, the first free slot gets it with 0 items),
// result 1 an upgrade (the level of the bank of the type), then the rows are built again; another result shows "Bank
// Purchase" and the text of the result (texts 23..29 for -1..-7, none for another one) in the message box of the window.
// The dump reads the window without a check in the message path; it is checked here.
void GameProtocol::GCItemBankPurchaseRecv(PMSG_ITEM_BANK_RESULT_RECV* lpMsg)
{
	if (lpMsg->iResult == 0)
	{
		CItemBankInfo* lpInfo = CItemBankMng::FindInfo(lpMsg->iType);

		if (lpInfo != NULL)
		{
			lpInfo->Clear();
		}

		for (int n = 0; n < MAX_ITEM_BANK_INFO; n++)
		{
			if (gItemBankInfo[n].m_bUsed == false)
			{
				gItemBankInfo[n].Set(lpMsg->iType, lpMsg->iValue, 0);
				break;
			}
		}

		gItemBankMng.UpdateWindow();
		return;
	}

	if (lpMsg->iResult == 1)
	{
		CItemBankInfo* lpInfo = CItemBankMng::FindInfo(lpMsg->iType);

		if (lpInfo != NULL)
		{
			lpInfo->Set(lpMsg->iType, lpMsg->iValue, lpInfo->m_iCount);
		}

		gItemBankMng.UpdateWindow();
		return;
	}

	std::string strTitle = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_PURCHASE);
	std::string strText;

	if (lpMsg->iResult >= -7 && lpMsg->iResult <= -1)	// jump table 10D79010
	{
		strText = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_PURCHASE_ERROR - 1 - lpMsg->iResult);
	}

	UIItemBank* lpWindow = gNewUIManager.m_ItemBank.get();

	if (lpWindow != NULL)
	{
		lpWindow->ShowMessage(strTitle, strText);	// dump 10D9F590
	}
}

// dump 10D79030: result 0 / 1 the items stored of the bank of the type, then the rows; another result shows "Bank
// Message" and the text of the result (texts 30..33 for -1..-4)
void GameProtocol::GCItemBankDepositRecv(PMSG_ITEM_BANK_RESULT_RECV* lpMsg)
{
	if (lpMsg->iResult == 0 || lpMsg->iResult == 1)
	{
		CItemBankInfo* lpInfo = CItemBankMng::FindInfo(lpMsg->iType);

		if (lpInfo != NULL)
		{
			lpInfo->m_iCount = lpMsg->iValue;
		}

		gItemBankMng.UpdateWindow();
		return;
	}

	std::string strTitle = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_MESSAGE);
	std::string strText;

	if (lpMsg->iResult >= -4 && lpMsg->iResult <= -1)	// jump table 10D791D4
	{
		strText = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_DEPOSIT_ERROR - 1 - lpMsg->iResult);
	}

	UIItemBank* lpWindow = gNewUIManager.m_ItemBank.get();

	if (lpWindow != NULL)
	{
		lpWindow->ShowMessage(strTitle, strText);	// dump 10D9F590
	}
}

// dump 10D791F0: result 0 / 1 the items stored, then the rows; another result shows "Bank Withdrawal" and the text of the
// result (texts 34..36 for -1..-3, -4 the commission the character lacks, text 37)
void GameProtocol::GCItemBankWithdrawRecv(PMSG_ITEM_BANK_RESULT_RECV* lpMsg)
{
	if (lpMsg->iResult == 0 || lpMsg->iResult == 1)
	{
		CItemBankInfo* lpInfo = CItemBankMng::FindInfo(lpMsg->iType);

		if (lpInfo != NULL)
		{
			lpInfo->m_iCount = lpMsg->iValue;
		}

		gItemBankMng.UpdateWindow();
		return;
	}

	std::string strTitle = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_WITHDRAWAL);
	std::string strText;

	if (lpMsg->iResult >= -3 && lpMsg->iResult <= -1)	// jump table 10D794DC
	{
		strText = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_WITHDRAW_ERROR - 1 - lpMsg->iResult);
	}
	else if (lpMsg->iResult == -4)
	{
		BYTE btCoinType = ITEM_BANK_COIN_FREE;
		int iValue = 0;

		gItemBankMng.GetCommission(lpMsg->iType, &btCoinType, &iValue);

		char szText[0x100];

		memset(szText, 0, sizeof(szText));

		std::string strPrice = gItemBankMng.GetPriceText(iValue, btCoinType);
		std::string strFormat = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_LACKING);

		sprintf_s(szText, strFormat.c_str(), strPrice.c_str());

		strText = szText;
	}

	UIItemBank* lpWindow = gNewUIManager.m_ItemBank.get();

	if (lpWindow != NULL)
	{
		lpWindow->ShowMessage(strTitle, strText);	// dump 10D9F590
	}
}

// S22 IGC_dump.dll sub_10D7A610: existing ItemBank owner.
// Local correction: Check the complete list frame before clearing 300 client slots; preserve a prior valid list on malformed input.
void GameProtocol::GCItemBankListRecv(PMSG_ITEM_BANK_LIST_RECV* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(PMSG_ITEM_BANK_LIST_RECV) || lpMsg->h.c != 0xC2 || MAKEWORD(lpMsg->h.sizeL, lpMsg->h.sizeH) != iSize || lpMsg->h.headcode != 0xFA || lpMsg->h.subcode != 0x2A)
	{
		return;
	}

	if (lpMsg->iCount < 0 || lpMsg->iCount > MAX_ITEM_BANK_INFO || iSize < (int)sizeof(PMSG_ITEM_BANK_LIST_RECV) + lpMsg->iCount * (int)sizeof(PMSG_ITEM_BANK))
	{
		return;
	}

	for (int n = 0; n < MAX_ITEM_BANK_INFO; n++)
	{
		gItemBankInfo[n].Clear();
	}

	PMSG_ITEM_BANK* lpBank = (PMSG_ITEM_BANK*)((BYTE*)lpMsg + sizeof(PMSG_ITEM_BANK_LIST_RECV));

	for (int n = 0; n < lpMsg->iCount; n++)
	{
		gItemBankInfo[n].Set(lpBank[n].iType, lpBank[n].iLevel, lpBank[n].iCount);
	}
}

// dump 10D7A580: with the window, the status bytes go to CDailyReward and each cell gets its status and the text of its
// LangID; without rewards this month every cell gets status 0 and the text 26
void GameProtocol::GCDailyRewardListRecv(PMSG_DAILY_REWARD_LIST_RECV* lpMsg)
{
	UIDailyReward* lpWindow = gNewUIManager.m_DailyReward.get();

	if (lpWindow == NULL)
	{
		return;
	}

	gDailyReward.SetStatus(lpMsg->btStatus);

	for (int n = 0; n < MAX_DAILY_REWARD_CELL; n++)
	{
		int iLangID = -1;

		if (n <= 30)
		{
			iLangID = gDailyReward.GetLangID(DAILY_REWARD_TYPE_DAY, n);
		}
		else if ((DWORD)(n - DAILY_REWARD_FIRST_WEEK) <= 3)
		{
			iLangID = gDailyReward.GetLangID(DAILY_REWARD_TYPE_WEEK, n - DAILY_REWARD_FIRST_WEEK);
		}
		else if (n == DAILY_REWARD_MONTH)
		{
			iLangID = gDailyReward.GetLangID(DAILY_REWARD_TYPE_MONTH, 0);
		}

		if (lpMsg->btAvailable != 0)
		{
			lpWindow->SetReward(n, lpMsg->btStatus[n], iLangID, true);
		}
		else
		{
			lpWindow->SetReward(n, 0, -1, false);
		}
	}
}

// dump 10D78AD0: the text of the result (jump table 10D78D40) in the message box of the window; no message for another result
void GameProtocol::GCDailyRewardResultRecv(PMSG_DAILY_REWARD_RESULT_RECV* lpMsg)
{
	static const int ResultText[10] =	// dump 10D78D40: results -9..0
	{
		DAILY_REWARD_TEXT_ONLINE_TIME, 25, 24, 23, DAILY_REWARD_TEXT_LEVEL, 21, 20, 19, 18, DAILY_REWARD_TEXT_SUCCESS,
	};

	UIDailyReward* lpWindow = gNewUIManager.m_DailyReward.get();

	if (lpWindow == NULL)
	{
		return;
	}

	std::string strText;

	if (lpMsg->iResult >= -9 && lpMsg->iResult <= 0)
	{
		int iText = ResultText[lpMsg->iResult + 9];

		strText = gLanguage.GetText(LANGUAGE_DAILY_REWARD, iText);

		if (iText == DAILY_REWARD_TEXT_LEVEL || iText == DAILY_REWARD_TEXT_ONLINE_TIME)
		{
			char szText[DAILY_REWARD_RESULT_SIZE];

			memset(szText, 0, sizeof(szText));

			sprintf_s(szText, strText.c_str(), lpMsg->iValue);

			strText = szText;
		}
	}

	if (strText != "")
	{
		lpWindow->ShowMessage(strText, std::string());
	}
}

// dump 10D78D70: shows the hidden window
void GameProtocol::GCDailyRewardOpenRecv()
{
	UIDailyReward* lpWindow = gNewUIManager.m_DailyReward.get();

	if (lpWindow != NULL && lpWindow->IsVisible() == false)
	{
		lpWindow->m_bVisible = true;
		lpWindow->UpdatePosition();
	}
}

// dump 10D7B970 (C2 FA:21) / 10D7A670 (C2 FA:22, the same code): the rows of the players replace the old rows (the header
// row is kept). The dump reads the window without a check; it exists while the GS answers its requests.
void GameProtocol::GCPlayerRankingRecv(PMSG_PLAYER_RANKING_RECV* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(*lpMsg) || HasCompletePacketRows(iSize, sizeof(*lpMsg), lpMsg->iCount, sizeof(PMSG_PLAYER_RANKING)) == false)
	{
		return;
	}

	UIRankingPanelV2* lpPanel = gNewUIManager.m_RankingPanel.get();

	if (lpPanel == NULL)
	{
		return;
	}

	lpPanel->ClearRows(true);

	std::string strDisplay;

	for (int n = 0; n < lpMsg->iCount; n++)
	{
		PMSG_PLAYER_RANKING* lpInfo = (PMSG_PLAYER_RANKING*)((BYTE*)lpMsg + sizeof(PMSG_PLAYER_RANKING_RECV) + n * sizeof(PMSG_PLAYER_RANKING));

		std::string strGuild = GetPacketTextUtf8(lpInfo->szGuild, sizeof(lpInfo->szGuild));
		std::string strName = GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName));

		if (strnlen_s(lpInfo->szGuild, sizeof(lpInfo->szGuild)) > RANKING_GUILD_MIN_LENGTH)
		{
			strDisplay = "[" + strGuild + "] " + strName;
		}
		else
		{
			strDisplay = strName;
		}

		lpPanel->AddPlayerRow(strDisplay, strName, GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iLevel, lpInfo->iResets, GameProtocol::GetMapText(lpInfo->wMap));
	}
}

// dump 10D7AD00: the rows are added after the rows already shown (the drop down callbacks clear them before the request)
void GameProtocol::GCEventRankingRecv(PMSG_EVENT_RANKING_RECV* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < (int)sizeof(*lpMsg))
	{
		return;
	}

	int iRowSize = 0;

	switch (lpMsg->btType)
	{
		case EVENT_RANKING_BLOOD_CASTLE: iRowSize = sizeof(PMSG_RANKING_BLOOD_CASTLE); break;
		case EVENT_RANKING_DEVIL_SQUARE: iRowSize = sizeof(PMSG_RANKING_DEVIL_SQUARE); break;
		case EVENT_RANKING_CHAOS_CASTLE: iRowSize = sizeof(PMSG_RANKING_CHAOS_CASTLE); break;
		case EVENT_RANKING_ILLUSION_TEMPLE: iRowSize = sizeof(PMSG_RANKING_ILLUSION_TEMPLE); break;
		case EVENT_RANKING_LAST_MAN_STANDING: iRowSize = sizeof(PMSG_RANKING_LAST_MAN_STANDING); break;
		case EVENT_RANKING_ARCA_BATTLE: iRowSize = sizeof(PMSG_RANKING_KILLS); break;
		case EVENT_RANKING_CASTLE_SIEGE_KILLS: iRowSize = sizeof(PMSG_RANKING_KILLS); break;
		case EVENT_RANKING_CASTLE_SIEGE_TIME: iRowSize = sizeof(PMSG_RANKING_CASTLE_SIEGE_TIME); break;
	}

	if (iRowSize != 0 && HasCompletePacketRows(iSize, sizeof(*lpMsg), lpMsg->iCount, iRowSize) == false)
	{
		return;
	}

	if (lpMsg->iCount <= 0)
	{
		return;
	}

	UIRankingPanelV2* lpPanel = gNewUIManager.m_RankingPanel.get();

	if (lpPanel == NULL)
	{
		return;
	}

	BYTE* lpData = (BYTE*)lpMsg + sizeof(PMSG_EVENT_RANKING_RECV);

	switch (lpMsg->btType)
	{
		case EVENT_RANKING_BLOOD_CASTLE:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_BLOOD_CASTLE* lpInfo = (PMSG_RANKING_BLOOD_CASTLE*)(lpData + n * sizeof(PMSG_RANKING_BLOOD_CASTLE));

				lpPanel->AddBloodCastleRow(GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iPoints, lpInfo->iPlayCount);	// dump 10DA9890
			}
			break;

		case EVENT_RANKING_DEVIL_SQUARE:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_DEVIL_SQUARE* lpInfo = (PMSG_RANKING_DEVIL_SQUARE*)(lpData + n * sizeof(PMSG_RANKING_DEVIL_SQUARE));

				lpPanel->AddDevilSquareRow(GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iPoints);	// dump 10DABB20
			}
			break;

		case EVENT_RANKING_CHAOS_CASTLE:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_CHAOS_CASTLE* lpInfo = (PMSG_RANKING_CHAOS_CASTLE*)(lpData + n * sizeof(PMSG_RANKING_CHAOS_CASTLE));

				lpPanel->AddChaosCastleRow(GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iPvpKills, lpInfo->iPveKills, lpInfo->iExperience, lpInfo->iWinCount);	// dump 10DAA020
			}
			break;

		case EVENT_RANKING_ILLUSION_TEMPLE:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_ILLUSION_TEMPLE* lpInfo = (PMSG_RANKING_ILLUSION_TEMPLE*)(lpData + n * sizeof(PMSG_RANKING_ILLUSION_TEMPLE));

				lpPanel->AddIllusionTempleRow(GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iWins, lpInfo->iScore, lpInfo->iKills, lpInfo->iRelics, lpInfo->iStorage, lpInfo->iStatues, lpInfo->iPlayCount);	// dump 10DAC1C0
			}
			break;

		case EVENT_RANKING_LAST_MAN_STANDING:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_LAST_MAN_STANDING* lpInfo = (PMSG_RANKING_LAST_MAN_STANDING*)(lpData + n * sizeof(PMSG_RANKING_LAST_MAN_STANDING));

				lpPanel->AddLastManStandingRow(GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iWins, lpInfo->iLoses, lpInfo->iKills, lpInfo->iDeaths);	// dump 10DACE80
			}
			break;

		case EVENT_RANKING_ARCA_BATTLE:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_KILLS* lpInfo = (PMSG_RANKING_KILLS*)(lpData + n * sizeof(PMSG_RANKING_KILLS));

				lpPanel->AddArcaBattleRow(0, GetPacketTextUtf8(lpInfo->szGuild, sizeof(lpInfo->szGuild)), GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iKills, lpInfo->iDeaths);	// dump 10DA8EF0 (server 0)
			}
			break;

		case EVENT_RANKING_CASTLE_SIEGE_KILLS:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_KILLS* lpInfo = (PMSG_RANKING_KILLS*)(lpData + n * sizeof(PMSG_RANKING_KILLS));

				lpPanel->AddCastleSiegeKillsRow(GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GetPacketTextUtf8(lpInfo->szGuild, sizeof(lpInfo->szGuild)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iKills, lpInfo->iDeaths);	// dump 10DAA9D0
			}
			break;

		case EVENT_RANKING_CASTLE_SIEGE_TIME:
			for (int n = 0; n < lpMsg->iCount; n++)
			{
				PMSG_RANKING_CASTLE_SIEGE_TIME* lpInfo = (PMSG_RANKING_CASTLE_SIEGE_TIME*)(lpData + n * sizeof(PMSG_RANKING_CASTLE_SIEGE_TIME));

				lpPanel->AddCastleSiegeTimeRow(GetPacketTextUtf8(lpInfo->szName, sizeof(lpInfo->szName)), GetPacketTextUtf8(lpInfo->szGuild, sizeof(lpInfo->szGuild)), GameProtocol::GetClassText(lpInfo->btClass), lpInfo->iCrownTime, lpInfo->iSwitchTime);	// dump 10DAB270
			}
			break;
	}
}

// dump 10D72610: main text of a class code (switch 10D72DF4 / 10D72CC0), else CommandWindow text 13 and the code
std::string GameProtocol::GetClassText(BYTE btClass)
{
	static const int ClassText[256] =
	{
		0x14, 0x19, -1, 0x685, -1, -1, -1, 0x142B, -1, -1, -1, -1, -1, -1, -1, 0x188E,
		0x15, 0x1A, -1, 0x684, -1, -1, -1, 0x142C, -1, -1, -1, -1, -1, -1, -1, 0x188F,
		0x16, 0x1B, -1, 0x686, -1, -1, -1, 0x142D, -1, -1, -1, -1, -1, -1, -1, 0x1890,
		0x17, -1, 0x687, -1, -1, -1, 0x142F, -1, -1, -1, -1, -1, -1, -1, 0x1892, -1,
		0x18, -1, 0x688, -1, -1, -1, 0x1430, -1, -1, -1, -1, -1, -1, -1, 0x1893, -1,
		0x697, 0x698, -1, 0x699, -1, -1, -1, 0x142E, -1, -1, -1, -1, -1, -1, -1, 0x1891,
		0xC4E, -1, 0xC4F, -1, -1, -1, 0x1431, -1, -1, -1, -1, -1, -1, -1, 0x1894, -1,
		0x11EC, -1, 0x11ED, -1, -1, -1, 0x1432, -1, -1, -1, -1, -1, -1, -1, 0x1895, -1,
		0x14F8, 0x1518, -1, 0x1519, -1, -1, -1, 0x1526, -1, -1, -1, -1, -1, -1, -1, 0x1896,
		0x1596, 0x1597, -1, 0x1598, -1, -1, -1, 0x1599, -1, -1, -1, -1, -1, -1, -1, 0x1897,
		0x169A, 0x169B, -1, 0x169C, -1, -1, -1, 0x169D, -1, -1, -1, -1, -1, -1, -1, 0x1898,
		0x171A, 0x171B, -1, 0x171C, -1, -1, -1, 0x171D, -1, -1, -1, -1, -1, -1, -1, 0x1899,
		0x1723, 0x1724, -1, 0x1725, -1, -1, -1, 0x1726, -1, -1, -1, -1, -1, -1, -1, 0x189A,
		0x17AA, 0x17AB, -1, 0x17AC, -1, -1, -1, 0x17AD, -1, -1, -1, -1, -1, -1, -1, 0x189B,
		0x19FC, 0x19FD, -1, 0x19FE, -1, -1, -1, 0x19FF, -1, -1, -1, -1, -1, -1, -1, 0x1A00,
		0x1A92, 0x1A93, -1, 0x1A94, -1, -1, -1, 0x1A95, -1, -1, -1, -1, -1, -1, -1, 0x1A96,
	};

	if (ClassText[btClass] >= 0)
	{
		return CLanguage::GetMainTextUtf8(ClassText[btClass]);
	}

	return gLanguage.GetText(LANGUAGE_COMMAND_WINDOW, COMMAND_TEXT_INVALID_CLASS) + " (" + std::to_string((int)btClass) + ")";
}

// dump 10D72F10: CustomText section MapName, else RANKING_MISSING_MAP_NAME
std::string GameProtocol::GetMapText(int iMap)
{
	if (gLanguage.IsText(LANGUAGE_MAP_NAME, iMap) != false)
	{
		return gLanguage.GetText(LANGUAGE_MAP_NAME, iMap);
	}

	char szText[RANKING_MAP_TEXT_SIZE];

	memset(szText, 0, sizeof(szText));

	sprintf_s(szText, sizeof(szText), RANKING_MISSING_MAP_NAME, iMap);

	return std::string(szText);
}

static DWORD g_dwItemTypeA1 = 0x0081FE36;
static DWORD g_dwItemTypeB1 = 0x0081FE9A;
static DWORD g_dwItemTypeA2 = 0x0082276E;
static DWORD g_dwItemTypeB2 = 0x008227CD;

// dump 10D77200 (jmp at 0x81FDF5): item eax of type 0x1CA0 / 0x1C0D / 0x1C0E / 0x29F4 / 0x29F5 -> 0x81FE36, else
// 0x81FE9A
static void __declspec(naked) ItemTypeHook1()
{
	__asm
	{
		CMP DWORD PTR DS:[EAX + 0x10], 0x1CA0;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x1C0D;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x1C0E;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x29F4;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x29F5;
		JE FOUND;
		MOV EDX, 0x0081FE9A;
		JMP EDX;
	FOUND:
		MOV EDX, 0x0081FE36;
		JMP EDX;
	}
}

// dump 10D77260 (jmp at 0x822765): the same types -> 0x82276E, else 0x8227CD
static void __declspec(naked) ItemTypeHook2()
{
	__asm
	{
		CMP DWORD PTR DS:[EAX + 0x10], 0x1CA0;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x1C0D;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x1C0E;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x29F4;
		JE FOUND;
		CMP DWORD PTR DS:[EAX + 0x10], 0x29F5;
		JE FOUND;
		MOV EDX, 0x008227CD;
		JMP EDX;
	FOUND:
		MOV EDX, 0x0082276E;
		JMP EDX;
	}
}

// dump 10D771D0 (C1 FA:A4): the two item type hooks (installed at every packet, nothing is read)
void GameProtocol::GCItemTypeHookRecv()
{
	SetOp(0x00822765, ASM_JMP, (DWORD)&ItemTypeHook2);
	SetOp(0x0081FDF5, ASM_JMP, (DWORD)&ItemTypeHook1);
}

typedef void (__thiscall* tChatTableCreate)(void* lpTable);
typedef void (__thiscall* tChatTableDestroy)(void* lpTable);
typedef void (__stdcall* tChatTableInit)(void* lpTable);
typedef void (__stdcall* tChatTableSetInt)(void* lpTable, const char* lpszKey, int iValue);
typedef void (__stdcall* tChatTableSetString)(void* lpTable, const char* lpszKey, const char* lpszValue);
typedef void* (__thiscall* tChatGetUI)(void* lpObject);
typedef void (__thiscall* tChatLuaCall)(void* lpObject, const char* lpszFunction, void* lpTable);

// dump 10D79700 (C1 FA:10): HTML line of the chat ("AddChatInfo" of the Lua UI, type 0x65)
void GameProtocol::GCChatRecv(PMSG_CHAT_RECV* lpMsg)
{
	if (lpMsg == NULL)
	{
		return;
	}

	char szMessage[sizeof(lpMsg->szMessage)];
	char szName[sizeof(lpMsg->szName) + 1];
	char szPrefix[sizeof(lpMsg->szPrefix) + 1];
	char szTag[sizeof(lpMsg->szTag) + 1];
	std::string Message;

	memcpy(szMessage, lpMsg->szMessage, sizeof(szMessage));
	szMessage[sizeof(szMessage) - 1] = 0;

	for (const char* lpszChar = szMessage + 1; *lpszChar != 0; lpszChar++)
	{
		if (*lpszChar == '&')
		{
			Message.append("&amp;", 5);
		}
		else if (*lpszChar == '<')
		{
			Message.append("&lt;", 4);
		}
		else if (*lpszChar == '>')
		{
			Message.append("&gt;", 4);
		}
		else
		{
			Message.push_back(*lpszChar);
		}
	}

	memcpy(szName, lpMsg->szName, sizeof(lpMsg->szName));
	szName[sizeof(lpMsg->szName)] = 0;
	memcpy(szPrefix, lpMsg->szPrefix, sizeof(lpMsg->szPrefix));
	szPrefix[sizeof(lpMsg->szPrefix)] = 0;
	memcpy(szTag, lpMsg->szTag, sizeof(lpMsg->szTag));
	szTag[sizeof(lpMsg->szTag)] = 0;

	char szText[CHAT_TEXT_SIZE];

	szText[0] = 0;	// the dump leaves the buffer as it is for the other types

	switch (lpMsg->btType)
	{
		case 0:
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "<FONT color='#FF%02X%02X%02X'>%s %s: %s</FONT><BR>", lpMsg->btColorR, lpMsg->btColorG, lpMsg->btColorB, szPrefix, szName, Message.c_str());
			break;

		case 1:
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "<FONT color='#FF%02X%02X%02X'>[%s] %s %s: %s</FONT><BR>", lpMsg->btColorR, lpMsg->btColorG, lpMsg->btColorB, szTag, szPrefix, szName, Message.c_str());
			break;

		case 2:
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "<FONT color='#FF%02X%02X%02X'>%s</FONT><BR>", lpMsg->btColorR, lpMsg->btColorG, lpMsg->btColorB, Message.c_str());
			break;

		case 3:
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "<FONT color='#FF%02X%02X%02X'>[%s] %s: %s</FONT><BR>", lpMsg->btColorR, lpMsg->btColorG, lpMsg->btColorB, szPrefix, szName, Message.c_str());
			break;

		case 4:
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "<FONT color='#FF%02X%02X%02X'>%s</FONT> <FONT color='#FF80ff00'>[%s]</FONT><BR>", lpMsg->btColorR, lpMsg->btColorG, lpMsg->btColorB, Message.c_str(), szPrefix);
			break;
	}

	int iWideSize = MultiByteToWideChar(g_Config.GetCodePage(), 0, szText, -1, NULL, 0);

	if (iWideSize == 0)
	{
		return;
	}

	wchar_t* lpszWide = (wchar_t*)malloc(iWideSize * sizeof(wchar_t));

	if (lpszWide == NULL)
	{
		return;
	}

	if (MultiByteToWideChar(g_Config.GetCodePage(), 0, szText, -1, lpszWide, iWideSize) == 0)
	{
		free(lpszWide);
		return;
	}

	int iMultiSize = WideCharToMultiByte(g_Config.GetCodePage(), 0, lpszWide, -1, NULL, 0, NULL, NULL);

	if (iMultiSize == 0)
	{
		free(lpszWide);
		return;
	}

	char* lpszMulti = (char*)malloc(iMultiSize);

	if (lpszMulti == NULL)
	{
		free(lpszWide);
		return;
	}

	if (WideCharToMultiByte(g_Config.GetCodePage(), 0, lpszWide, -1, lpszMulti, iMultiSize, NULL, NULL) == 0)
	{
		free(lpszWide);
		free(lpszMulti);
		return;
	}

	BYTE btTable[0x200];

	((tChatTableCreate)0x007F484A)(btTable);
	((tChatTableInit)0x009F79D3)(btTable);
	((tChatTableSetInt)0x00833372)(btTable, "type", CHAT_LUA_TYPE);
	((tChatTableSetString)0x008332A4)(btTable, "msg", lpszMulti);
	((tChatLuaCall)0x009F7F31)(((tChatGetUI)MAIN_CHAT_UI)((void*)MAIN_CHAT_OBJECT), "AddChatInfo", btTable);
	((tChatTableDestroy)0x007F4878)(btTable);

	free(lpszWide);
	free(lpszMulti);
}

typedef BYTE* (__cdecl* tWindowInterface)();
typedef bool (__thiscall* tWindowCheck)(BYTE* lpWindow);
typedef void (__thiscall* tWindowCall)(BYTE* lpWindow);

// dump 10D75600 (C2 71:15 with [Test] Key1): reset of the windows +0x2A4 / +0x2A8 / +0x2A0 of the interface of the main
void GameProtocol::GCWindowResetRecv()
{
	BYTE* lpInterface = ((tWindowInterface)0x0080C1A5)();

	if (lpInterface == NULL)
	{
		return;
	}

	BYTE* lpWindow = *(BYTE**)(lpInterface + 0x2A4);

	if (lpWindow != NULL)
	{
		*(DWORD*)(lpWindow + 0x8C) = 0;
		*(DWORD*)(lpWindow + 0xA4) = 0;
		*(DWORD*)(lpWindow + 0xBC) = 0;
		*(DWORD*)(lpWindow + 0xEC) = 0;
		*(DWORD*)(lpWindow + 0x21C) = 0xFFFFFFFF;
		*(DWORD*)(lpWindow + 0x224) = *(DWORD*)(lpWindow + 0x220);

		if (((BYTE(__thiscall*)(BYTE*))0x007F5E4F)(lpWindow) == 1)
		{
			((tWindowCall)0x007F5EBD)(lpWindow);
		}
	}

	lpWindow = *(BYTE**)(lpInterface + 0x2A8);

	if (lpWindow != NULL)
	{
		*(DWORD*)(lpWindow + 0x7C) = *(DWORD*)(lpWindow + 0x78);

		if (((BYTE(__thiscall*)(BYTE*))0x007F5E4F)(lpWindow) == 1)
		{
			((tWindowCall)0x007F5EBD)(lpWindow);
		}
	}

	lpWindow = *(BYTE**)(lpInterface + 0x2A0);

	if (lpWindow == NULL || ((BYTE(__thiscall*)(BYTE*))0x007F5E4F)(lpWindow) == 1 || *(DWORD*)(lpWindow + 0xA0) == *(DWORD*)(lpWindow + 0xA4))
	{
		return;
	}

	((tWindowCall)0x008660D6)(lpWindow);
	((tWindowCall)0x008646B5)(lpWindow);
	((tWindowCall)0x00864D7B)(lpWindow);
}

// dump 10D7A1B0 (C1 26:00)
void GameProtocol::GCServerAddressRecv(BYTE* lpMsg)
{
	PMSG_SERVER_ADDRESS_RECV* lpInfo = (PMSG_SERVER_ADDRESS_RECV*)lpMsg;

	if (lpInfo->btSave != 1)
	{
		return;
	}

	gReconnectSystem.SaveServerAddress(lpInfo->szIp, lpInfo->wPort);
}

// dump 10D795E0 (C1 41:08)
void GameProtocol::GCCharacterInfoRecv(BYTE* lpMsg)
{
	gCharacterInfo.GCCharacterInfoRecv(lpMsg);

	gAntiHack.m_dwAttackKey = *(DWORD*)(lpMsg + 112);
	gAntiHack.SendCheckValues();
	gReconnectSystem.OnCharacterInfo();
}
