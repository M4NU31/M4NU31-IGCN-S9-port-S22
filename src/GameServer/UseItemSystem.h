//////////////////////////////////////////////////////////////////////
// UseItemSystem.h
// S22 Plugins\UseInventoryItem.xml (dump object 1412990A0, loader 1402E9530, toggle 1402E97C0): items worn from the
// inventory like the figurines and charms (durability 254 active, 255 inactive) with the buff of BuffEffectManager.xml
// and the options of ItemOptionManager.xml; up to MaxConcurrentUse different items, one of each kind.
#ifndef USEITEMSYSTEM_H
#define USEITEMSYSTEM_H

#pragma once

struct OBJECTSTRUCT;

class CUseItemSystem
{
public:
	CUseItemSystem();
	virtual ~CUseItemSystem();

	void Load(LPSTR szFile);	// dump 1402E9530
	bool IsUseItem(int iItemType);	// dump 1402E9790
	int Toggle(OBJECTSTRUCT * lpObj, int iPos, BYTE btValue);	// dump 1402E97C0 (CGInventoryEquipment), the answer result
	void ApplyBuffs(OBJECTSTRUCT * lpObj);	// dump gObjInventoryEquipment

private:
	bool m_bEnable;	// +0
	WORD m_wMaxConcurrentUse;	// +2
	std::string m_strErrorMessage;	// +8
	std::string m_strErrorMessage2;	// +40
	std::vector<WORD> m_vtItem;	// +72
};

extern CUseItemSystem g_UseItemSystem;

#endif
