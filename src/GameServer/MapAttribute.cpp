//////////////////////////////////////////////////////////////////////
// MapAttribute.cpp
#include "stdafx.h"
#include "MapAttribute.h"
#include "TLog.h"
#include "user.h"
#include "winutil.h"
#include "GameMain.h"
#include "InstanceSystem.h"

CMapAttribute g_MapAttr;



CMapAttribute::CMapAttribute(void)
{
}

CMapAttribute::~CMapAttribute(void)
{
}

void CMapAttribute::LoadFile(char * szFile)
{
	for (int i = 0; i < MAX_NUMBER_MAP; i++)
	{
		this->m_MapAttr[i].Clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result result = file.load_file(szFile);

	if (result.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file!", szFile);
		g_Log.AddC(TColor::Red, "[ERROR] MapAttribute load failed: %s", szFile);
		return;
	}

	pugi::xml_node main_section = file.child("MapAttribute");
	pugi::xml_node config_section = main_section.child("Config");

	for (pugi::xml_node map = config_section.child("Map"); map; map = map.next_sibling())
	{
		int MapNumber = map.attribute("Number").as_int(-1);

		if ( MapNumber < 0 || MapNumber >= MAX_NUMBER_MAP )
		{
			g_Log.MsgBox("[Map Attribute] Invalid MapNumber (%d)", MapNumber);
			continue;
		}

		MAP_ATTRIBUTE & Attr = this->m_MapAttr[MapNumber];

		Attr.PvPType = map.attribute("PvPConfig").as_int(0);
		Attr.ItemRateDropBonus = map.attribute("ItemDropRateBonus").as_int(0);
		Attr.ExpBonus = map.attribute("ExpBonus").as_float(0.0);
		Attr.MasterExpBonus = map.attribute("MasterExpBonus").as_float(0.0);
		Attr.MajesticExpBonus = map.attribute("MajesticExpBonus").as_float(0.0);
		Attr.IsVipMap = map.attribute("VipLevel").as_int(0);
		Attr.PvMType = map.attribute("PvMConfig").as_int(0);
		Attr.PkIncrease = map.attribute("PkLevelIncrease").as_int(1);
		Attr.GensSet = map.attribute("Gens").as_int(-1);
		Attr.UserRegen = map.attribute("RegenOnSamePlace").as_int(0);
		Attr.BlockEntry = map.attribute("BlockEntry").as_int(0);
		Attr.PartyUserMove = map.attribute("PartyUserMove").as_int(0) != 0;
		Attr.ViewRange = map.attribute("ViewRange").as_int(15);
		Attr.Enable3D = map.attribute("Enable3D").as_bool(false);
		Attr.EnableMuHelper = map.attribute("EnableMuHelper").as_bool(true);
		Attr.EnableZenDrop = map.attribute("EnableZenDrop").as_bool(true);
		Attr.AllowPShopOpen = map.attribute("AllowPShopOpen").as_bool(false);
		Attr.ItemLootingTime = map.attribute("ItemLootingTime").as_int(-1);
		Attr.ItemDisappearTime = map.attribute("ItemDisappearTime").as_int(-1);
		Attr.PKCtrlMode = map.attribute("PKCtrlMode").as_bool(false);
		Attr.MoveToGate = map.attribute("MoveToGate").as_int(-1);
		Attr.SkillAOETargettingMode = map.attribute("SkillAOETargettingMode").as_bool(true);
		Attr.PvMDamage = map.attribute("PvMDamage").as_int(100);
		Attr.PvPDamage = map.attribute("PvPDamage").as_int(100);
		Attr.SelfDefenseActiveEnable = map.attribute("SelfDefenseActiveEnable").as_bool(true);
		Attr.PKCustomItemDropEnable = map.attribute("PKCustomItemDropEnable").as_bool(true);
	}

	g_Log.AddC(TColor::DarkOrange, "MapAttribute::LoadFile() -> Success!");
}

// C2 FA:F7, PKCtrlMode of every map (sent with the character list)
void CMapAttribute::SendPKCtrlMode(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	PMSG_MAP_PKCTRLMODE pMsg;

	PHeadSubSetW((LPBYTE)&pMsg, 0xFA, 0xF7, sizeof(pMsg));

	for (int i = 0; i < MAX_NUMBER_MAP; i++)
	{
		pMsg.btPKCtrlMode[i] = this->m_MapAttr[i].PKCtrlMode;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_14061F400: GameProtocol sends 200 Enable3D flags.
// Local SDK integration keeps the existing CMapAttribute owner/getter. The original
// requires IGC license feature 16 and CPluginsManager::Camera3D; the SDK has no license gate.
void CMapAttribute::SendEnable3DMapList(int aIndex)
{
	if (g_ConfigRead.plugin.bCamera3D == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING)
	{
		return;
	}

	PMSG_MAP_ENABLE3D pMsg{};

	PHeadSubSetBE((LPBYTE)&pMsg, 0xFA, 0x0A, sizeof(pMsg));

	for (int i = 0; i < MAX_NUMBER_MAP; i++)
	{
		pMsg.btEnable3D[i] = this->IsEnable3D(i);
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

// dump 14043D390 / 14050AC30: an instance map slot uses the attributes of its base map (the port allocates the slots only on
// the instance server, the server type 5 check of the dump)
int CMapAttribute::GetBaseMap(int MapNumber)
{
	if (IS_INSTANCE_MAP(MapNumber))
	{
		return GetClientMapNumber(MapNumber);
	}

	return MapNumber;
}
