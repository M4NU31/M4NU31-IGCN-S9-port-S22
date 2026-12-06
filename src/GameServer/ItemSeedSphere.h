//////////////////////////////////////////////////////////////////////
// ItemSeedSphere.h
#include "zzzitem.h"

#define MAX_SEED_SPHERE_LEVEL	20	// S22 SocketOption.xml BonusValue1..20

enum
{
	SEED_TYPE_NONE = 0x0,
	SEED_TYPE_FIRE = 0x1,
	SEED_TYPE_WATER = 0x2,
	SEED_TYPE_ICE = 0x3,
	SEED_TYPE_WIND = 0x4,
	SEED_TYPE_LIGHTNING = 0x5,
	SEED_TYPE_EARTH = 0x6,
	SEED_TYPE_UNIQUE = 0x7,
	SEED_TYPE_MAX = 0x8,
};

// S22 seed sphere items: sphere levels 1..5 (12,100..129), 6..20 (12,311..400), 6 seed types per level
int GetSeedSphereItemCode(BYTE SeedType, BYTE SphereLevel);

class CSeedItem
{
public:
	CSeedItem();
	~CSeedItem();

	void SetOption(BYTE SeedIndex, BYTE SeedType, BYTE ItemLevel, BYTE SeedOptionValueType, int* SeedOptionValue, int ExtractRate);
	void Clear();

public:
	BYTE m_SeedIndex;
	BYTE m_SeedType;
	BYTE m_ItemLevel;
	BYTE m_SeedOptionValueType;
	WORD m_SeedOptionValue[MAX_SEED_SPHERE_LEVEL];
	int m_ItemCode;
	int m_SeedExtractRate;
};

class CSeedSphereItem
{
public:
	CSeedSphereItem();
	~CSeedSphereItem();

	bool SetOption(CSeedItem* SeedItem, BYTE SphereLevel);
	void Clear();

	int GetItemCode()
	{
		return m_ItemCode;
	}

public:
	WORD m_SeedSphereIndex;	// (SphereLevel - 1) * 50 + SeedIndex, the value kept in a socket slot
	BYTE m_SeedIndex;
	BYTE m_SeedType;
	int m_ItemCode;
	BYTE m_ItemLevel;
	BYTE m_SeedOptionValueType;
	WORD m_SeedOptionValue;
	BYTE m_SphereLevel;	// 1..20
};
