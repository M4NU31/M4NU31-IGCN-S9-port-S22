#ifndef MAPEFFECTS_H
#define MAPEFFECTS_H

// DLL free helpers in the CCustomMap unit, sub_10D295D0/29640/26FE0/29F40.
// No RTTI/S5 class name exists for these globals; this SDK owner groups only
// their two light buffers and the32 sound leases, not the main effect pools.
enum eMapEffectLimit
{
	MAX_MAP_TERRAIN_LIGHTS = 256,
	MAX_MAP_LOOP_SOUNDS = 32,
	MAP_LOOP_SOUND_LEASE_MS = 250,
};

// Native24-byte light entry: world XY, three RGB floats, integer tile radius.
// Equal XY/radius replaces RGB; this is not an OBJECT/vector/matrix type.
struct MAP_TERRAIN_LIGHT
{
	float fX;
	float fY;
	float Light[3];
	int iRadius;
};

// Native8-byte loop lease. DWORD tick subtraction retains wrap semantics.
struct MAP_LOOP_SOUND
{
	int iSound;
	DWORD dwLastUsed;
};

class CMapEffects
{
public:
	CMapEffects();
	void AddTerrainLight(float fX, float fY, float fRed, float fGreen, float fBlue, int iRadius);
	void RenderTerrainLights();
	void PlaySound(int iSound, bool bLoop);
	void UpdateSounds();
	void StopSounds();	// Local enable/shutdown cleanup of owned leases.

private:
	MAP_TERRAIN_LIGHT m_PendingLights[MAX_MAP_TERRAIN_LIGHTS];
	MAP_TERRAIN_LIGHT m_RenderLights[MAX_MAP_TERRAIN_LIGHTS];
	int m_iPendingLights;
	int m_iRenderLights;
	bool m_bRepeatedLights;
	MAP_LOOP_SOUND m_LoopSounds[MAX_MAP_LOOP_SOUNDS];
	int m_iLoopSounds;
};

extern CMapEffects gMapEffects;

#endif
