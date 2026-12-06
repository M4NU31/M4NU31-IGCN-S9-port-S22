#include "stdafx.h"
#include "MeshBuffer.h"
#include "Config.h"
#include <cstring>

CMeshBuffer gMeshBuffer;

// Local ownership of S22 IGC_dump.dll buffer globals and initial flagEDFCE8.
CMeshBuffer::CMeshBuffer() : m_iVertexCount(0), m_lpClientActiveTexture(NULL), m_lpBindBuffer(NULL), m_lpFenceSync(NULL), m_lpClientWaitSync(NULL), m_lpDeleteSync(NULL), m_lpBindVertexArray(NULL), m_uiBuffer(0), m_lpMappedBuffer(NULL), m_dwWriteOffset(0), m_iPage(0), m_Fences{}, m_uiVertexArray(0), m_uiColorVertexArray(0), m_iPreviousVertexArray(0), m_bCaptureVertexArray(true)
{
}

// S22 IGC_dump.dll sub_10D823B0: WGL sentinel values0/1/2/3/-1 are invalid.
PROC CMeshBuffer::GetProcedure(const char* lpName)
{
	PROC lpProcedure = wglGetProcAddress(lpName);
	DWORD dwProcedure = reinterpret_cast<DWORD>(lpProcedure);
	return (dwProcedure > 3 && dwProcedure != 0xFFFFFFFF) ? lpProcedure : NULL;
}

// S22 IGC_dump.dll sub_10D84EA0 reads SYSTEM_INFO.MaximumApplicationAddress.
// This tests the process address-space limit, not physical RAM capacity.
bool CMeshBuffer::HasLargeAddressSpace()
{
	SYSTEM_INFO Info{};
	GetSystemInfo(&Info);
	return reinterpret_cast<DWORD>(Info.lpMaximumApplicationAddress) > 0x80000000;
}

// Integration of the GL preparation in S22 IGC_dump.dll sub_10D852A0,
//852E9..85342. Mesh prologue/decoder/trampoline stay with the mesh renderer.
bool CMeshBuffer::Initialize()
{
	this->m_lpClientActiveTexture = reinterpret_cast<GLEEPFNGLCLIENTACTIVETEXTUREPROC>(CMeshBuffer::GetProcedure("glClientActiveTexture"));

	if (this->m_lpClientActiveTexture == NULL)
	{
		return false;
	}

	this->m_lpBindBuffer = reinterpret_cast<GLEEPFNGLBINDBUFFERPROC>(CMeshBuffer::GetProcedure("glBindBuffer"));

	if (g_Config.GetEngineOptimize() != false && g_Config.GetEngineMesh() != false && g_Config.GetEngineMeshBuffer() != false)
	{
		if (CMeshBuffer::HasLargeAddressSpace() != false || g_Config.GetEngineMeshBufferForce() != false)
		{
			this->CreateStorage();
		}
	}

	return true;
}

// S22 IGC_dump.dll sub_10D84FD0. Optional persistent mapping; failure keeps
// the CPU path. GL resource lifetime follows the original main GL context.
bool CMeshBuffer::CreateStorage()
{
	const char* lpVersion = reinterpret_cast<const char*>(glGetString(GL_VERSION));
	const char* lpExtensions = reinterpret_cast<const char*>(glGetString(GL_EXTENSIONS));
	int iMajor = 0;
	int iMinor = 0;

	if (lpVersion == NULL || sscanf(lpVersion, "%d.%d", &iMajor, &iMinor) != 2)
	{
		return false;
	}

	if (iMajor < 4 || (iMajor == 4 && iMinor < 4))
	{
		if (lpExtensions == NULL || strstr(lpExtensions, "GL_ARB_buffer_storage") == NULL || strstr(lpExtensions, "GL_ARB_vertex_array_object") == NULL || strstr(lpExtensions, "GL_ARB_sync") == NULL)
		{
			return false;
		}
	}

	GLEEPFNGLGENBUFFERSPROC lpGenBuffers = reinterpret_cast<GLEEPFNGLGENBUFFERSPROC>(CMeshBuffer::GetProcedure("glGenBuffers"));
	void (APIENTRY* lpBufferStorage)(GLenum, GLsizeiptr, const void*, GLbitfield) = reinterpret_cast<void(APIENTRY*)(GLenum, GLsizeiptr, const void*, GLbitfield)>(CMeshBuffer::GetProcedure("glBufferStorage"));
	GLEEPFNGLMAPBUFFERRANGEPROC lpMapBufferRange = reinterpret_cast<GLEEPFNGLMAPBUFFERRANGEPROC>(CMeshBuffer::GetProcedure("glMapBufferRange"));
	GLEEPFNGLGENVERTEXARRAYSPROC lpGenVertexArrays = reinterpret_cast<GLEEPFNGLGENVERTEXARRAYSPROC>(CMeshBuffer::GetProcedure("glGenVertexArrays"));
	this->m_lpFenceSync = reinterpret_cast<GLEEPFNGLFENCESYNCPROC>(CMeshBuffer::GetProcedure("glFenceSync"));
	this->m_lpClientWaitSync = reinterpret_cast<GLEEPFNGLCLIENTWAITSYNCPROC>(CMeshBuffer::GetProcedure("glClientWaitSync"));
	this->m_lpDeleteSync = reinterpret_cast<GLEEPFNGLDELETESYNCPROC>(CMeshBuffer::GetProcedure("glDeleteSync"));
	this->m_lpBindVertexArray = reinterpret_cast<GLEEPFNGLBINDVERTEXARRAYPROC>(CMeshBuffer::GetProcedure("glBindVertexArray"));

	if (this->m_lpBindBuffer == NULL || lpGenBuffers == NULL || lpBufferStorage == NULL || lpMapBufferRange == NULL || lpGenVertexArrays == NULL || this->m_lpFenceSync == NULL || this->m_lpClientWaitSync == NULL || this->m_lpDeleteSync == NULL || this->m_lpBindVertexArray == NULL)
	{
		return false;
	}

	lpGenBuffers(1, &this->m_uiBuffer);
	lpGenVertexArrays(1, &this->m_uiVertexArray);
	lpGenVertexArrays(1, &this->m_uiColorVertexArray);

	if (this->m_uiBuffer == 0 || this->m_uiVertexArray == 0 || this->m_uiColorVertexArray == 0)
	{
		return false;
	}

	this->m_lpBindBuffer(GL_ARRAY_BUFFER, this->m_uiBuffer);
	lpBufferStorage(GL_ARRAY_BUFFER, MESH_BUFFER_BYTES, NULL, MESH_BUFFER_WRITE_PERSISTENT_COHERENT);
	BYTE* lpMapped = reinterpret_cast<BYTE*>(lpMapBufferRange(GL_ARRAY_BUFFER, 0, MESH_BUFFER_BYTES, MESH_BUFFER_WRITE_PERSISTENT_COHERENT));

	if (lpMapped != NULL)
	{
		this->m_lpClientActiveTexture(GL_TEXTURE0);
		this->m_lpBindVertexArray(this->m_uiVertexArray);
		glEnableClientState(GL_VERTEX_ARRAY);
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		glVertexPointer(3, GL_FLOAT, sizeof(MESH_DRAW_VERTEX_TEXTURE), reinterpret_cast<void*>(8));
		glTexCoordPointer(2, GL_FLOAT, sizeof(MESH_DRAW_VERTEX_TEXTURE), NULL);

		this->m_lpBindVertexArray(this->m_uiColorVertexArray);
		glEnableClientState(GL_VERTEX_ARRAY);
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);
		glEnableClientState(GL_COLOR_ARRAY);
		glVertexPointer(3, GL_FLOAT, sizeof(MESH_DRAW_VERTEX), reinterpret_cast<void*>(24));
		glTexCoordPointer(2, GL_FLOAT, sizeof(MESH_DRAW_VERTEX), NULL);
		glColorPointer(4, GL_FLOAT, sizeof(MESH_DRAW_VERTEX), reinterpret_cast<void*>(8));
		this->m_lpBindVertexArray(0);
	}

	this->m_lpBindBuffer(GL_ARRAY_BUFFER, 0);
	this->m_lpMappedBuffer = lpMapped;
	return lpMapped != NULL;
}

// S22 IGC_dump.dll sub_10D86180, vector growth in84740. Reserve one CPU
// vertex per positive polygon corner; preserve existing values and size.
bool CMeshBuffer::PrepareVertices(const BYTE* lpMesh)
{
	int iTriangles = *reinterpret_cast<const short*>(lpMesh + 0xA);
	const BYTE* lpTriangle = *reinterpret_cast<BYTE* const*>(lpMesh + 0x18);
	this->m_iVertexCount = 0;

	for (int i = 0; i < iTriangles; i++, lpTriangle += 36)
	{
		int iPolygon = *reinterpret_cast<const signed char*>(lpTriangle);

		if (iPolygon > 0)
		{
			this->m_iVertexCount += iPolygon;
		}
	}

	if (this->m_Vertices.size() < static_cast<size_t>(this->m_iVertexCount))
	{
		try
		{
			this->m_Vertices.resize(this->m_iVertexCount);
		}
		catch (...)
		{
			return false;
		}
	}

	return true;
}

// S22 IGC_dump.dll sub_10D862A0. DWORD byte offsets retain original wrap,
// alignment and8-page rotation. Client wait uses at most two1-second waits.
int CMeshBuffer::Allocate(DWORD dwCount, DWORD dwStride)
{
	DWORD dwBytes = dwCount * dwStride;

	if (dwBytes + dwStride > MESH_BUFFER_PAGE_BYTES)
	{
		return -1;
	}

	DWORD dwOffset = this->m_dwWriteOffset + dwStride - 1;
	dwOffset -= dwOffset % dwStride;
	DWORD dwLimit = static_cast<DWORD>(this->m_iPage + 1) * MESH_BUFFER_PAGE_BYTES;

	if (dwOffset + dwBytes > dwLimit)
	{
		this->m_Fences[this->m_iPage] = this->m_lpFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
		this->m_iPage = (this->m_iPage + 1) % MESH_BUFFER_PAGES;
		GLsync lpFence = this->m_Fences[this->m_iPage];

		if (lpFence != NULL)
		{
			GLbitfield dwWaitFlags = GL_SYNC_FLUSH_COMMANDS_BIT;

			for (int i = 0; i < 2; i++)
			{
				if (this->m_lpClientWaitSync(lpFence, dwWaitFlags, 1000000000ULL) != GL_TIMEOUT_EXPIRED)
				{
					break;
				}

				dwWaitFlags = 0;
			}

			this->m_lpDeleteSync(lpFence);
			this->m_Fences[this->m_iPage] = NULL;
		}

		dwOffset = static_cast<DWORD>(this->m_iPage) * MESH_BUFFER_PAGE_BYTES + dwStride - 1;
		dwOffset -= dwOffset % dwStride;
	}

	this->m_dwWriteOffset = dwOffset + dwBytes;
	return static_cast<int>(dwOffset / dwStride);
}

// S22 IGC_dump.dll sub_10D855E0; capture the incoming VAO once per frame.
void CMeshBuffer::FrameTick()
{
	this->m_bCaptureVertexArray = true;
}

// S22 IGC_dump.dll sub_10D84D20. A negative first index selects CPU arrays;
// mapped draws select one of the two prepared VAOs and restore the saved VAO.
void CMeshBuffer::Draw(int iCount, int iFirst, bool bPerVertexColor)
{
	if (iFirst >= 0)
	{
		if (this->m_bCaptureVertexArray != false)
		{
			this->m_iPreviousVertexArray = 0;
			glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &this->m_iPreviousVertexArray);
			this->m_bCaptureVertexArray = false;
		}

		this->m_lpBindVertexArray(bPerVertexColor ? this->m_uiColorVertexArray : this->m_uiVertexArray);
		glDrawArrays(GL_TRIANGLES, iFirst, iCount);
		this->m_lpBindVertexArray(this->m_iPreviousVertexArray);
		return;
	}

	glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
	this->m_lpClientActiveTexture(GL_TEXTURE0);

	if (this->m_lpBindBuffer != NULL)
	{
		this->m_lpBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	BYTE* lpVertices = reinterpret_cast<BYTE*>(this->m_Vertices.data());
	glDisableClientState(GL_NORMAL_ARRAY);

	if (bPerVertexColor != false)
	{
		glEnableClientState(GL_COLOR_ARRAY);
		glColorPointer(4, GL_FLOAT, sizeof(MESH_DRAW_VERTEX), reinterpret_cast<void*>(reinterpret_cast<DWORD>(lpVertices) + 8));
	}
	else
	{
		glDisableClientState(GL_COLOR_ARRAY);
	}

	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	glEnableClientState(GL_VERTEX_ARRAY);
	glTexCoordPointer(2, GL_FLOAT, sizeof(MESH_DRAW_VERTEX), lpVertices);
	glVertexPointer(3, GL_FLOAT, sizeof(MESH_DRAW_VERTEX), reinterpret_cast<void*>(reinterpret_cast<DWORD>(lpVertices) + 24));
	glDrawArrays(GL_TRIANGLES, 0, iCount);
	glPopClientAttrib();
}

// Local access for original85A10, which borrows the vector data at10FE0D58.
void* CMeshBuffer::GetVertices()
{
	return this->m_Vertices.data();
}

// Local access for original85F3F, which writes into the mapped buffer0D84.
BYTE* CMeshBuffer::GetMappedBuffer()
{
	return this->m_lpMappedBuffer;
}

// Local access for original85F29, the polygon count computed by86180.
int CMeshBuffer::GetVertexCount() const
{
	return this->m_iVertexCount;
}
