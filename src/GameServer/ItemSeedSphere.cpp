//////////////////////////////////////////////////////////////////////
// ItemSeedSphere.cpp
#include "stdafx.h"
#include "ItemSeedSphere.h"

// dump 1404E4E40 (inverse): 12,100 + (level - 1) * 6 up to level 5, then 12,311 + (level - 6) * 6
int GetSeedSphereItemCode(BYTE SeedType, BYTE SphereLevel)
{
	if (SeedType < SEED_TYPE_FIRE || SeedType > SEED_TYPE_EARTH || SphereLevel < 1 || SphereLevel > MAX_SEED_SPHERE_LEVEL)
	{
		return -1;
	}

	if (SphereLevel <= 5)
	{
		return ITEMGET(12, 100 + (SphereLevel - 1) * 6 + (SeedType - 1));
	}

	return ITEMGET(12, 311 + (SphereLevel - 6) * 6 + (SeedType - 1));
}

CSeedItem::CSeedItem()
{
	Clear();
}

CSeedItem::~CSeedItem()
{

}

void CSeedItem::Clear()
{
	m_SeedIndex = 0;
	m_SeedType = SEED_TYPE_NONE;
	m_ItemLevel = 0;
	m_SeedOptionValueType = 0;

	for(int i = 0; i < MAX_SEED_SPHERE_LEVEL; i++)
	{
		m_SeedOptionValue[i] = 0;
	}

	m_SeedExtractRate = 0;
	m_ItemCode = 0;
}

void CSeedItem::SetOption(BYTE SeedIndex, BYTE SeedType, BYTE ItemLevel, BYTE SeedOptionValueType, int* SeedOptionValue, int ExtractRate)
{
	m_SeedIndex = SeedIndex;
	m_SeedType = SeedType;
	m_ItemLevel = ItemLevel;
	m_SeedOptionValueType = SeedOptionValueType;

	for(int i = 0; i < MAX_SEED_SPHERE_LEVEL; i++)
	{
		m_SeedOptionValue[i] = SeedOptionValue[i];
	}

	m_SeedExtractRate = ExtractRate;

	switch ( SeedType )
	{
		case SEED_TYPE_FIRE:		m_ItemCode = ITEMGET(12,60); break;
		case SEED_TYPE_WATER:		m_ItemCode = ITEMGET(12,61); break;
		case SEED_TYPE_ICE:			m_ItemCode = ITEMGET(12,62); break;
		case SEED_TYPE_WIND:		m_ItemCode = ITEMGET(12,63); break;
		case SEED_TYPE_LIGHTNING:	m_ItemCode = ITEMGET(12,64); break;
		case SEED_TYPE_EARTH:		m_ItemCode = ITEMGET(12,65); break;
		case SEED_TYPE_UNIQUE:		m_ItemCode = ITEMGET(12,66); break;
	}
}

CSeedSphereItem::CSeedSphereItem()
{
	Clear();
}

CSeedSphereItem::~CSeedSphereItem()
{

}

void CSeedSphereItem::Clear()
{
	m_SeedSphereIndex = 0;
	m_SeedIndex = 0;
	m_SeedType = SEED_TYPE_NONE;
	m_ItemLevel = 0;
	m_SeedOptionValueType = 0;
	m_SeedOptionValue = 0;
	m_ItemCode = 0;
	m_SphereLevel = 0;
}

bool CSeedSphereItem::SetOption(CSeedItem *SeedItem, BYTE SphereLevel)
{
	if(SeedItem == NULL || SphereLevel == 0 || SphereLevel > MAX_SEED_SPHERE_LEVEL)	return false;

	int iItemCode = GetSeedSphereItemCode(SeedItem->m_SeedType, SphereLevel);

	if (iItemCode == -1)	return false;

	m_SeedSphereIndex = (SphereLevel - 1) * 50 + SeedItem->m_SeedIndex;
	m_SeedIndex = SeedItem->m_SeedIndex;
	m_SeedType = SeedItem->m_SeedType;
	m_ItemLevel = SeedItem->m_ItemLevel;
	m_SeedOptionValueType = SeedItem->m_SeedOptionValueType;
	m_SphereLevel = SphereLevel;
	m_SeedOptionValue = SeedItem->m_SeedOptionValue[SphereLevel-1];
	m_ItemCode = iItemCode;
	return true;
}
