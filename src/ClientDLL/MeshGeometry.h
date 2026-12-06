#ifndef MESHGEOMETRY_H
#define MESHGEOMETRY_H

// Native85A10 stack descriptor consumed by84A10 and83C80..84265.
// Two BYTE flags followed by aligned floats: UV offsets in texture units,
// alpha0..1 normally. Padding bytes2..3 carry no identified data.
struct MESH_DRAW_SETTINGS
{
	BYTE bPerVertexColor;
	BYTE bUVOffset;
	float fU;
	float fV;
	float fAlpha;
};

// Last emitted values restored to the main's GL current state by85A10.
// UV[2] and RGB[3]; uncolored paths leave RGB unchanged, empty paths leave
// everything unchanged. This is transient draw state, not a math type.
struct MESH_DRAW_CURRENT
{
	float UV[2];
	float Color[3];
};

// Interleaved native vertex formats from83A40..84265: UV/RGBA/XYZ36bytes
// or UV/XYZ20bytes. Main's existing float arrays remain the data sources.
struct MESH_DRAW_VERTEX
{
	float UV[2];
	float Color[4];
	float Position[3];
};

struct MESH_DRAW_VERTEX_TEXTURE
{
	float UV[2];
	float Position[3];
};

// Local owner of free S22 geometry builders, with no RTTI/S5 type identity
// recovered. S5 Mesh_t/Triangle_t names and their indices are verified S22:
// mesh NumTriangles SHORT+A, TexCoords*14, Triangles*18; triangle stride36,
// Polygon signed BYTE+0, VertexIndex SHORT[4]+2, NormalIndex+A, UVIndex+12.
// Caller supplies a buffer for the sum of positive polygon counts. Real
// triangles have3/4 vertices; the original builder preserves signed counts.
// Only geometry is implemented here; mesh hooks/buffers/GL stay with main
// until the complete mesh consumer and protected selector are recovered.
class CMeshGeometry
{
public:
	int BuildChrome(const BYTE* lpMesh, const float (*lpPositions)[3], bool bUVOffset, float fU, float fV, void* lpOutput, bool bCompact, MESH_DRAW_CURRENT* lpCurrent);
	int BuildTextured(const BYTE* lpMesh, const float (*lpPositions)[3], const float (*lpColors)[3], const MESH_DRAW_SETTINGS* lpSettings, void* lpOutput, bool bCompact, MESH_DRAW_CURRENT* lpCurrent);

private:
	static int BuildVertices(const BYTE* lpMesh, const float (*lpPositions)[3], const float (*lpColors)[3], const float (*lpUV)[2], bool bChrome, bool bPerVertexColor, bool bUVOffset, float fU, float fV, float fAlpha, void* lpOutput, bool bCompact, MESH_DRAW_CURRENT* lpCurrent);
};

extern CMeshGeometry gMeshGeometry;

#endif
