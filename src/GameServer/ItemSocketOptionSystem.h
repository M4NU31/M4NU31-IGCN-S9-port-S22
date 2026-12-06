//////////////////////////////////////////////////////////////////////
// ItemSocketOptionSystem.h
// S22 socket system (dump CItemSocketOptionSystem 1404E3560..1404E7C00, Items\Sockets\SocketOption.xml and SocketSystem.xml).
// A slot keeps the seed sphere index ((sphere level - 1) * 50 + seed index, levels 1..20) in 10 bits: the low byte in
// CItem::m_SocketOption, the high 2 bits in CItem::m_SetOption (slot 0 bits 6-7 .. slot 3 bits 0-1) and in bits 4-5 of
// CItem::m_NewOption (slot 4). Raw 254 / 255 with no high bits = empty slot / no slot, so indexes from 254 are kept + 2.
#if !defined(AFX_ITEMSOCKETOPTIONSYSTEM_H__A18208BC_3285_4EB6_9540_22B7877904EF__INCLUDED_)
#define AFX_ITEMSOCKETOPTIONSYSTEM_H__A18208BC_3285_4EB6_9540_22B7877904EF__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "itemsocketoptiondefine.h"
#include "zzzitem.h"
#include "TRandomPoolMgr.h"
#include "ItemSeedSphere.h"
#include <map>

#define MAX_SEED_OPTION				50
#define MAX_BONUS_SOCKET_OPTION		30
#define MAX_BONUS_SOCKET_ITEM_KIND	18
#define MAX_SET_SOCKET_OPTION		2
#define MAX_SOCKET_BONUS_TIER		5	// SocketOption.xml SocketBonusTierSettings Tier Index 0..4 (dump object +5828, stride 20)

#define SOCKET_SLOT_EMPTY			0xFE
#define SOCKET_SLOT_NONE			0xFF
#define SEED_SPHERE_INDEX_NONE		0xFFFF

class OBJECTSTRUCT;
typedef OBJECTSTRUCT* LPOBJECTSTRUCT;

typedef struct BONUS_SOCKET_OPTION
{
	BYTE OptionIndex;
	BYTE EffectType;
	BYTE OptionValueType;
	WORD OptionValue;
	int ExtractRate;
	BYTE SocketSlotType[5];
	BYTE SocketSlotCount;
	BYTE SeedMinLevel;	// dump entry +18, read by 1404E3600 and not used by the bonus functions
	BYTE SeedMaxLevel;	// dump entry +19
	BYTE ItemKind[MAX_BONUS_SOCKET_ITEM_KIND];	// SocketBonusItemType KindB_1..18 (ItemList KindB)

	void Clear()
	{
		OptionIndex = 0xFF;
		EffectType = SEED_EFFECT_TYPE_FIRE_BEGIN;
		OptionValueType = 0;
		OptionValue = 0;
		ExtractRate = 0;
		SocketSlotCount = 0;
		SeedMinLevel = 0;	// dump 1404E3560: the dword +16 is reset to 0x14000000
		SeedMaxLevel = 20;
		memset(SocketSlotType, 0, sizeof(SocketSlotType));
		memset(ItemKind, 0xFF, sizeof(ItemKind));
	}
}BONUS_SOCKET_OPTION, *LPBONUS_SOCKET_OPTION;

struct SET_SOCKET_OPTION
{
	BYTE OptionIndex;
	BYTE OptionValueType;
	WORD OptionValue;
	BYTE EffectType;
	int ExtractRate;
	BYTE SeedTypeTable[6];
};

// SocketOption.xml <SocketBonusTierSettings><Tier Index SeedMinLevel SeedMaxLevel BonusStartIndex BonusEndIndex>
// (dump 1404E3600, object +5828 + 20 * Index); seed levels are the sphere level - 1 (0..19)
struct SOCKET_BONUS_TIER
{
	int Index;
	int SeedMinLevel;
	int SeedMaxLevel;
	int BonusStartIndex;
	int BonusEndIndex;
};

class CItemSocketOptionSystem
{
	CSeedItem m_SeedData[MAX_SEED_OPTION];
	BONUS_SOCKET_OPTION m_BonusSocketOptionData[MAX_BONUS_SOCKET_OPTION];
	SET_SOCKET_OPTION m_SetSocketOptionData[MAX_SET_SOCKET_OPTION];
	SOCKET_BONUS_TIER m_SocketBonusTier[MAX_SOCKET_BONUS_TIER];
	bool m_bUseLevelBasedSeedOption;	// SocketBonusSettings UseLevelBasedSeedOption (dump object +6044)
	TRandomPoolMgr m_SeedExtractPool;
	TRandomPoolMgr m_TwoHandWeaponMakeSocketSlotCountPool;
	std::map<int, TRandomPoolMgr> m_mapSocketSlotCountPool;

public:
	CItemSocketOptionSystem();
	virtual ~CItemSocketOptionSystem();

	void Initialize();
	bool LoadOptionScript(char* pchFileName);
	void LoadScript();

	bool IsEnableSocketItem(int ItemCode);
	bool IsEnableSocketItem(CItem* lpItemData);
	BYTE GetSlotCount(int ItemCode);

	WORD GetSocketSlot(CItem* lpItemData, BYTE btSlot);
	void SetSocketSlotRaw(CItem* lpItemData, BYTE btSlot, WORD wRaw);
	WORD GetSeedSphereIndex(CItem* lpItemData, BYTE btSlot);
	bool IsSeedSphereSlot(CItem* lpItemData, BYTE btSlot);

	int GetSocketSlotLimit(CItem* lpItemData);	// local: 3 slots for ITEMGET(0,20), 5 for the others (1404E4A46)
	BYTE GetEmptySlotCount(CItem* lpItemData);
	void GetSocketOption(CItem* lpItemData, BYTE *pbSocketOption, BYTE& pbSocketBonusOption);
	bool IsSocketItem(CItem* lpItemData);
	bool IsSeedItem(int ItemCode);
	bool IsSphereItem(int ItemCode);
	bool IsSeedSphereItem(int ItemCode);
	BYTE GetSeedSphereItemLevel(int ItemCode);
	BYTE GetSeedSphereItemType(int ItemCode);
	BYTE GetSeedIndex(int ItemCode, BYTE ItemLevel);
	BYTE GetSeedIndexByType(BYTE btSeedType, BYTE ItemLevel);
	bool CheckItemForSameSeedType(CItem* lpItemData, WORD wSeedSphereIndex);
	WORD GetSeedSphereIndexForItemCode(int ItemCode, BYTE ItemLevel);
	DWORD GetSeedSphereValue(WORD wSeedSphereIndex);
	bool CheckSetSeedSphereItemType(CItem* lpItemData, WORD wSeedSphereIndex);
	bool MakeSeedSphere(CSeedSphereItem* lpSeedSphere, BYTE btSeedIndex, BYTE btSphereLevel);
	CSeedItem* GetSeedData(BYTE btSeedIndex);
	BYTE GetExtractSeed();
	BYTE GetSocketType(WORD wSeedSphereIndex);
	int GetSeedSphereLevel(WORD wSeedSphereIndex);
	LPBONUS_SOCKET_OPTION GetBonusSocketOption(BYTE btBonusSocketOptionIndex);

	int ApplySeedSphereEffect(LPOBJECTSTRUCT lpObj, bool bStat);
	void ApplyBonusOptionEffect(LPOBJECTSTRUCT lpObj);
	void ApplySetOptionEffect(LPOBJECTSTRUCT lpObj);
	bool SetApplySocketEffect(LPOBJECTSTRUCT lpObj, bool bStat);	// bStat true: stat phase of CalcCharacter (earth seeds only)
	void SetClearSocketEffect(LPOBJECTSTRUCT lpObj);
	void SetEffect(LPOBJECTSTRUCT lpObj, BYTE btOptionType, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void SetStatEffect(LPOBJECTSTRUCT lpObj, BYTE btOptionType, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void AddSeedOptionList(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void _SetFireEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void _SetWaterEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void _SetIceEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void _SetWindEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void _SetThunderEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void _SetEarthEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	void _SetSetEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue);
	int CalcEffectValue(int iInputValue, WORD wEffectValue, BYTE btEffectValueType);
	void SetRequireStatOption(CItem* lpItemdata);
	void MakeSocketSlot(CItem* lpItemData, BYTE btSocketSlotCount);
	BYTE GetMakeSocketSlotCount(int iItemCode);
	void ClearUserData(LPOBJECTSTRUCT lpObj);
	bool SetSocketSlot(CItem* lpTargetItem, WORD wSeedSphereIndex, BYTE btSocketSlotIndex);
	bool SetBonusSocketOption(CItem* lpItemData);
	bool SetLevelBasedBonusSocketOption(CItem* lpItemData);
	bool IsBonusSocketMatched(LPBONUS_SOCKET_OPTION lpBonus, int iItemKind, BYTE * btSeedType);
	bool ClearSocketSlot(CItem* lpTargetItem, BYTE btSocketSlotIndex);
	void DeleteSockets(CItem* lpItemData);

	// SocketSystem.xml SocketMix
	int m_RequireMoneyForSeedExtract;
	int m_RequireMoneyForSeedSphereComposite;
	int m_RequireMoneyForSeedSphereSet;
	int m_RequireMoneyForSeedSphereRemove;
	int m_RequireMoneyForDeleteSocket;
	int m_RemoveSeedSphereRate;
	int m_TotalWeaponSocketLimit;
};

extern	CItemSocketOptionSystem	g_SocketOptionSystem;

#endif // !defined(AFX_ITEMSOCKETOPTIONSYSTEM_H__A18208BC_3285_4EB6_9540_22B7877904EF__INCLUDED_)
