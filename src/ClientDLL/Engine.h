#ifndef ENGINE_H
#define ENGINE_H

// Native82570 bit indices, verified at each S22 selector. A set bit disables
// that optimization; these indices are not RenderFlag values. All callers
// use0..6. Original81F00 initializes the mask to zero.
enum ENGINE_FEATURE
{
	ENGINE_FEATURE_DECAL = 0,
	ENGINE_FEATURE_TRANSFORM = 1,
	ENGINE_FEATURE_MESH = 2,
	ENGINE_FEATURE_MATH = 3,
	ENGINE_FEATURE_ANIMATION = 4,
	ENGINE_FEATURE_SPRITES = 5,
	ENGINE_FEATURE_LOOKUP = 6,
};

// Local owner of original81F00/82430/82570; no RTTI/S5 owner name recovered.
// Original10FDB520+0 initialized,+1 cached EngineOptimize,+24 disabled mask.
// Backups/readiness/path/reduced state stay with their existing components,
// rather than duplicating those owners or their borrowed main structures.
// Config Optimize is cached once, after preparation and before selection.
// Protected runtime inputs/external VM bytes remain in the audit harness.
class CEngine
{
public:
	CEngine();
	void Initialize();
	bool IsOptimizeEnabled() const;
	bool IsFeatureAllowed(ENGINE_FEATURE Feature) const;

private:
	bool m_bInitialized;
	bool m_bOptimize;
	DWORD m_dwDisabledFeatures;
};

extern CEngine gEngine;

#endif
