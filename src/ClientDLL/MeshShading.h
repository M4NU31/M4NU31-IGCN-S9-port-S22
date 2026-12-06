#ifndef MESHSHADING_H
#define MESHSHADING_H

// Local owner of free S22 chrome/lighting helpers84B70 and85430. S5 BMD
// supplies g_chrome/LightTransform/IntensityTransform and RenderFlag names.
// BMD, Mesh_t and existing float arrays remain borrowed, without another
// vector/matrix class. All colors/intensities/UV values are dimensionless.
// BuildChrome consumes one mesh's normals; native bounds include index15000
// (<=MAX_VERTICES), not just14999. No new bound or representation is added.
// UpdateLight uses BMD+50 LightEnable/+54 BodyLight/+CB secondary-light mode,
// Mesh+6 NumNormals and existing main per-mesh15000-element arrays.
class CMeshShading
{
public:
	void BuildChrome(const BYTE* lpMesh, DWORD dwRenderFlags, const float (*lpNormals)[3]);
	void UpdateLight(BYTE* lpModel, int iMesh, const float* lpIntensity);
};

extern CMeshShading gMeshShading;

#endif
