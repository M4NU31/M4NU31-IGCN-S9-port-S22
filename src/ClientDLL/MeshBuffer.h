#ifndef MESHBUFFER_H
#define MESHBUFFER_H

#include "MeshGeometry.h"
#include <vector>

#define MESH_BUFFER_BYTES 33554432
#define MESH_BUFFER_PAGE_BYTES 4194304
#define MESH_BUFFER_PAGES 8

// Native84FD0 requests WRITE|PERSISTENT|COHERENT (OpenGL0xC2) for both
// allocation and mapping. The bundled GLee predates glBufferStorage, so its
// missing entry has an explicit API signature below, without another SDK.
enum MESH_BUFFER_ACCESS
{
	MESH_BUFFER_WRITE_PERSISTENT_COHERENT = 0x00C2,
};

// Local owner of S22 buffers10FE0D58..0DBC, helpers84D20/84EA0/84FD0/
//86180/862A0 and Frame855E0. No original RTTI/S5 buffer-owner name recovered.
// CPU stream holds36-byte MESH_DRAW_VERTEXs; its size only grows. GPU stream
// is32MiB with8pages of4MiB, aligned per20/36-byte format. Allocation returns
// a first-vertex index or-1 when count*stride+stride exceeds one page.
// GL names/fences/mapped pointer belong to the current main context. This
// component does not create a second BMD/OBJECT/math type or install hooks.
// Initialize is called by the complete mesh preparation, not a static ctor.
class CMeshBuffer
{
public:
	CMeshBuffer();
	bool Initialize();
	void FrameTick();
	bool PrepareVertices(const BYTE* lpMesh);
	int Allocate(DWORD dwCount, DWORD dwStride);
	void Draw(int iCount, int iFirst, bool bPerVertexColor);
	void* GetVertices();
	BYTE* GetMappedBuffer();
	int GetVertexCount() const;

private:
	static PROC GetProcedure(const char* lpName);
	static bool HasLargeAddressSpace();
	bool CreateStorage();

	std::vector<MESH_DRAW_VERTEX> m_Vertices;
	int m_iVertexCount;
	GLEEPFNGLCLIENTACTIVETEXTUREPROC m_lpClientActiveTexture;
	GLEEPFNGLBINDBUFFERPROC m_lpBindBuffer;
	GLEEPFNGLFENCESYNCPROC m_lpFenceSync;
	GLEEPFNGLCLIENTWAITSYNCPROC m_lpClientWaitSync;
	GLEEPFNGLDELETESYNCPROC m_lpDeleteSync;
	GLEEPFNGLBINDVERTEXARRAYPROC m_lpBindVertexArray;
	GLuint m_uiBuffer;
	BYTE* m_lpMappedBuffer;
	DWORD m_dwWriteOffset;
	int m_iPage;
	GLsync m_Fences[MESH_BUFFER_PAGES];
	GLuint m_uiVertexArray;
	GLuint m_uiColorVertexArray;
	GLint m_iPreviousVertexArray;
	bool m_bCaptureVertexArray;
};

extern CMeshBuffer gMeshBuffer;

#endif
