//////////////////////////////////////////////////////////////////////
// MapAttribute.h
// Data\Map\MapAttribute.xml, dump MapAttribute::LoadFile (200 maps, 80 bytes each)
#include "MapClass.h"
#include "prodef.h"

#pragma once

struct MAP_ATTRIBUTE
{
	int PvPType;
	int ItemRateDropBonus;
	float ExpBonus;
	float MasterExpBonus;
	float MajesticExpBonus;
	int IsVipMap;
	int PvMType;
	int PkIncrease;
	int GensSet;
	int UserRegen;
	int BlockEntry;
	int ViewRange;
	bool PartyUserMove;
	bool Enable3D;
	bool EnableMuHelper;
	bool EnableZenDrop;
	bool AllowPShopOpen;
	int ItemLootingTime;	// seconds, -1 ItemDropControl.ini
	int ItemDisappearTime;	// seconds, -1 ItemDropControl.ini
	BYTE PKCtrlMode;
	int MoveToGate;
	bool SkillAOETargettingMode;
	int PvMDamage;	// %
	int PvPDamage;	// %
	bool SelfDefenseActiveEnable;
	bool PKCustomItemDropEnable;

	void Clear()
	{
		this->PvPType = 0;
		this->ItemRateDropBonus = 0;
		this->ExpBonus = 0.0;
		this->MasterExpBonus = 0.0;
		this->MajesticExpBonus = 0.0;
		this->IsVipMap = 0;
		this->PvMType = 0;
		this->PkIncrease = 0;
		this->GensSet = -1;
		this->UserRegen = 0;
		this->BlockEntry = 0;
		this->ViewRange = 15;
		this->PartyUserMove = false;
		this->Enable3D = false;
		this->EnableMuHelper = true;
		this->EnableZenDrop = true;
		this->AllowPShopOpen = false;
		this->ItemLootingTime = -1;
		this->ItemDisappearTime = -1;
		this->PKCtrlMode = 0;
		this->MoveToGate = -1;
		this->SkillAOETargettingMode = true;
		this->PvMDamage = 100;
		this->PvPDamage = 100;
		this->SelfDefenseActiveEnable = true;
		this->PKCustomItemDropEnable = true;
	}
};

#pragma pack (1)
struct PMSG_MAP_PKCTRLMODE	// C2 FA:F7
{
	PWMSG_HEAD2 h;
	BYTE btPKCtrlMode[MAX_NUMBER_MAP];	// 5
};

// GS -> original CCameraNew: 200 map flags; 204 bytes, only when Camera3D is enabled.
// S22 GameProtocol sender sub_14061F400, recipient CCameraNew sub_10D18360.
struct PMSG_MAP_ENABLE3D
{
	PBMSG_HEAD2 h; // C3:FA:0A
	BYTE btEnable3D[MAX_NUMBER_MAP];	// 4
};
#pragma pack ()

class CMapAttribute
{
public:
	CMapAttribute(void);
	~CMapAttribute(void);

	void LoadFile(char * szFile);
	void SendPKCtrlMode(int aIndex);	// FA:F7, dump 140507F20
	void SendEnable3DMapList(int aIndex);	// SDK owner for GameProtocol sub_14061F400, C3:FA:0A.

	int GetPvPState(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].PvPType; }
	float GetExpBonus(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].ExpBonus; }
	float GetMasterExpBonus(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].MasterExpBonus; }
	float GetMajesticExpBonus(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].MajesticExpBonus; }	// dump 1405080D0
	int GetItemDropBonus(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].ItemRateDropBonus; }
	int CheckVIP(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].IsVipMap; }
	bool IsPartyUserMove(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false || this->m_MapAttr[MapNumber].PartyUserMove; }	// dump 140508280
	int CheckPkInc(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].PkIncrease; }
	int CheckUserRegen(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].UserRegen; }
	int GetMoveToGate(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false ? -1 : this->m_MapAttr[MapNumber].MoveToGate; }	// dump 140508500 (entry +0x44)
	int CheckBlockEntry(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->m_MapAttr[MapNumber].BlockEntry; }
	bool IsMuHelperEnabled(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false || this->m_MapAttr[MapNumber].EnableMuHelper; }
	int GetViewRange(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false ? 15 : this->m_MapAttr[MapNumber].ViewRange; }
	bool IsZenDropEnabled(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false || this->m_MapAttr[MapNumber].EnableZenDrop; }
	bool IsPShopOpenAllowed(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false || this->m_MapAttr[MapNumber].AllowPShopOpen; }
	int GetItemLootingTime(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false ? -1 : this->m_MapAttr[MapNumber].ItemLootingTime; }
	int GetItemDisappearTime(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false ? -1 : this->m_MapAttr[MapNumber].ItemDisappearTime; }
	int GetPvMDamage(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false ? 100 : this->m_MapAttr[MapNumber].PvMDamage; }
	bool IsSkillAOETargetting(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false || this->m_MapAttr[MapNumber].SkillAOETargettingMode; }
	bool IsSelfDefenseActive(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false || this->m_MapAttr[MapNumber].SelfDefenseActiveEnable; }	// dump 140508650
	int GetPvPDamage(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == false ? 100 : this->m_MapAttr[MapNumber].PvPDamage; }
	// dump 140508320: 0 for an instance area of the instance server (14043D390), else the byte +0x33 of the map
	bool IsEnable3D(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == true && this->m_MapAttr[MapNumber].Enable3D; }
	bool IsPKCustomItemDrop(int MapNumber) { MapNumber = this->GetBaseMap(MapNumber); return this->IsValidMap(MapNumber) == true && this->m_MapAttr[MapNumber].PKCustomItemDropEnable; }	// dump 1405086A0

	// dump: every getter (140507FE0..1405086A0) reads the base map of an instance map (server type 5: IsMapNumberInstanceArea
	// 14043D390, the MapClass base map +0xCC4 of 14050AC30)
	int GetBaseMap(int MapNumber);

private:
	bool IsValidMap(int MapNumber) { return MapNumber >= 0 && MapNumber < MAX_NUMBER_MAP; }

	MAP_ATTRIBUTE m_MapAttr[MAX_NUMBER_MAP];
};

extern CMapAttribute g_MapAttr;
