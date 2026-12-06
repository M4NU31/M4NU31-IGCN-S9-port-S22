//////////////////////////////////////////////////////////////////////
// BuffOverride.h
// S22 BuffOverride.xml (dump object 14129EDE8, loader 14030BB80 from the virtualized ReadConfig at 1403FFBC6, after BombGame.xml):
// buffs given at the end of every reset (legacy ResetCommand and ResetSystem.xml, dump 14030C580) with the effect values and the
// duration of the reset range of the character, kept as period buffs in the DataServer; the Multiplier1 of buff index 3 is a damage
// percent by resets (dump 14030C630) and DamageDecCap / PercDecByReset / ResetCap lower the damage of a user with less resets than
// its user target (CObjAttack::Attack, dump 14056D20A)
#ifndef BUFFOVERRIDE_H
#define BUFFOVERRIDE_H

#include <vector>
#include <map>
#include <string>

#define BUFF_OVERRIDE_DAMAGE_BUFF	3	// dump 14030C630 / 140309490: the buff index of the damage percent by resets

struct BUFF_OVERRIDE_RANGE	// 32 bytes in the dump
{
	int iMinReset;	// +0
	int iMaxReset;	// +4
	double dMultiplier1;	// +8
	double dMultiplier2;	// +16
	int iDuration;	// +24, seconds
};

struct BUFF_OVERRIDE_INFO	// map value (node +32..+144 in the dump)
{
	int iIndex;	// +40 (BuffIndex)
	int iEffectType1;	// +44
	int iEffectType2;	// +48
	bool bApplyOnReset;	// +52
	std::string strMessage1;	// +56
	std::string strMessage2;	// +88
	std::vector<BUFF_OVERRIDE_RANGE> vtRange;	// +120
};

class CBuffOverride
{
public:
	CBuffOverride();
	virtual ~CBuffOverride();

	void Load(char * szFileName);	// dump 14030BB80

	bool IsEnable() { return this->m_bEnable; }

	void ApplyResetBuffs(struct OBJECTSTRUCT * lpObj);	// dump 14030C580, end of every reset
	void RestoreBuff(struct OBJECTSTRUCT * lpObj, int iBuffIndex, int iDuration);	// dump 14030C3A0, CBuffEffect::DGPeriodItemExSelect
	void OnRemoveBuff(struct OBJECTSTRUCT * lpObj, int iBuffIndex);	// dump gObjRemoveBuffEffect 140309490
	void CalcDamage(struct OBJECTSTRUCT * lpObj, struct OBJECTSTRUCT * lpTargetObj, INT64 & iAttackDamage);	// dump CObjAttack::Attack 14056D20A

private:
	BUFF_OVERRIDE_INFO * GetBuff(int iBuffIndex);
	BUFF_OVERRIDE_RANGE * GetRange(BUFF_OVERRIDE_INFO * lpBuff, int iResets);
	bool ApplyBuff(struct OBJECTSTRUCT * lpObj, int iBuffIndex);	// dump 14030C1C0
	void SendBuffMessages(struct OBJECTSTRUCT * lpObj, BUFF_OVERRIDE_INFO * lpBuff, BUFF_OVERRIDE_RANGE * lpRange, int iDuration);
	int GetDamagePercent(int iResets);	// dump 14030C630

	bool m_bEnable;	// +16
	int m_iDamageDecCap;	// +20
	int m_iPercDecByReset;	// +24
	int m_iResetCap;	// +28
	std::map<int, BUFF_OVERRIDE_INFO> m_mapBuff;	// +0, by Index
};

extern CBuffOverride g_BuffOverride;

#endif
