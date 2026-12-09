#include "stdafx.h"
#include "Engine.h"
#include "Config.h"
#include "ShadowRenderer.h"
#include "DecalRenderer.h"
#include "ModelTransform.h"
#include "GrassRenderer.h"
#include "MeshRenderer.h"
#include "FrameLimiter.h"
#include "WalkSpeedFix.h"
#include "ModelAnimation.h"
#include "SpriteRenderer.h"
#include "ModelLookup.h"
#include "PathSystem.h"
#include "MathOptimizer.h"

CEngine gEngine;

// S22 IGC_dump.dll sub_10D81F00. Component-owned backups/readiness are
// initialized by their existing constructors; this owner retains shared state.
CEngine::CEngine() : m_bInitialized(false), m_bOptimize(false), m_dwDisabledFeatures(0)
{
}

// S22 IGC_dump.dll sub_10D82430. Backups are retained before their detours;
// the original component preparation, cache and selector order is preserved.
void CEngine::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	this->m_bInitialized = true;
	gShadowRenderer.Initialize();
	gModelTransform.Initialize();
	gPathSystem.Initialize();
	gDecalRenderer.Initialize();
	gGrassRenderer.Initialize();
	gMeshRenderer.Initialize();
	gFrameLimiter.Initialize();
	gMathOptimizer.Initialize();
	gModelAnimation.Initialize();
	gSpriteRenderer.Initialize();
	gModelLookup.Initialize();
	this->m_bOptimize = g_Config.GetEngineOptimize();

	gDecalRenderer.Apply();
	gModelTransform.Select();
	gMeshRenderer.Select();
	gFrameLimiter.Select();
	gPathSystem.UpdateHook();
	gMathOptimizer.Select();
	gModelAnimation.Select();
	gSpriteRenderer.Select();
	gModelLookup.Select();
	gWalkSpeedFix.Initialize();	// ours (S22DB-001 client part)
}

// Local accessor for original Engine+1, consumed by selectors81FA0..82300.
bool CEngine::IsOptimizeEnabled() const
{
	return this->m_bOptimize;
}

// S22 IGC_dump.dll sub_10D82570: all verified callers pass bit indices0..6.
bool CEngine::IsFeatureAllowed(ENGINE_FEATURE Feature) const
{
	return (this->m_dwDisabledFeatures & (1u << Feature)) == 0;
}
