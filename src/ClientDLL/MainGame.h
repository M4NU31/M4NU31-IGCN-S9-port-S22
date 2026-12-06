#ifndef MAINGAME_H
#define MAINGAME_H

// Shared non-owning main bridges used by Game scripting and custom monsters.
// These are entry points/data of the matching S22 main, not the reference DLL.
#define MAIN_CAMERA_MATRIX			0x0C138E1C	// Existing camera3x4 floats, sub_10D4CF20.
#define MAIN_ALPHA_BLEND			0x0C138DCC	// Main blend mode, shadow Begin sub_10D81630.
#define MAIN_DISABLE_TEXTURE		0x0162835E	// cdecl(char alphaTest), S5 DisableTexture; sub_10D81A20.
#define MAIN_DISABLE_DEPTH_MASK		0x0162833E	// cdecl(), same shadow drawing sequence.
#define MAIN_ENABLE_DEPTH_MASK		0x0162831E	// cdecl(), paired cleanup.
#define MAIN_ENABLE_ALPHA_TEST		0x0162856B	// cdecl(bool depthMask), sub_10D4DF90.
#define MAIN_ENABLE_ALPHA_BLEND		0x01628606	// cdecl(), sub_10D4CF20.
#define MAIN_VECTOR_ROTATE			0x00A6D735	// cdecl(float3,matrix3x4,float3), sub_10D87A80.
#define MAIN_VECTOR_TRANSFORM		0x00A6D93A	// Same arguments, with translation; sub_10D87B10.
#define MAIN_CONCAT_TRANSFORMS		0x00A6CEC6	// cdecl(matrix3x4,matrix3x4,matrix3x4), sub_10D87BB0.
#define MAIN_ANGLE_QUATERNION		0x00A6DDAC	// cdecl(float3 radians,float4), sub_10D88339/348.
#define MAIN_ACOSF					0x006DB947	// cdecl(float), ST0 rounded tofloat by sub_10D891A9.
#define MAIN_SINF					0x006A4C46	// cdecl(float radians), ST0 float; sub_10D87DE0.
#define MAIN_COSF					0x0073BE18	// Same float ABI, original cosine entry.
#define MAIN_ANGLE_MATRIX			0x00A6C9B2	// cdecl(float* angles,float* matrix), sub_10D4DF90.
#define MAIN_RENDER_PLANE_3D		0x01629D4C	// cdecl(float width,float height,float* matrix,int count).
#define MAIN_RENDER_BITMAP_UV		0x0162D2EF	// cdecl(int,float x,y,w,h,u,v,uw,vh), sub_10D4DD30.
#define MAIN_BEGIN_MODEL_RENDER		0x010717BC	// thiscall BMD,float alpha, sub_10D4E5D0.
#define MAIN_END_MODEL_RENDER		0x010717CE	// thiscall BMD, sub_10D4E640.
#define MAIN_RENDER_MODEL_MESH		0x006A3963	// thiscall BMD, eight mesh arguments, sub_10D4E7B0.
#define MAIN_GET_CHARACTER_MACHINE	0x0069BD81	// cdecl(), sub_10D4EDB0.
#define MAIN_GET_CHARACTER			0x006DF2A0	// thiscall(machine,int slot), sub_10D4EDB0.
#define MAIN_ADD_TERRAIN_LIGHT		0x014A3FDC	// cdecl(float x,y,float* RGB,int radius,float* terrain).
#define MAIN_GRASS_HOOK				0x014AAE2A	// Main terrain grass glBegin call, sub_10D87310.
#define MAIN_GRASS_GL_BEGIN			0x01D1C6DC	// Main IAT slot for glBegin, checked import descriptor.
#define MAIN_TERRAIN_VERTEX			0x0B9573E0	// S5 TerrainVertex[4][3], sub_10D87370.
#define MAIN_TERRAIN_CORNER_INDEX	0x0B9573AC	// S5 TerrainIndex1..4, contiguous four tile indices.
#define MAIN_TERRAIN_TEXTURE_COORD	0x0B95744C	// S5 terrain TextureCoord[4][2], sub_10D872B0.
#define MAIN_TERRAIN_LIGHT			0x0BD68938	// Existing main terrain light buffer, sub_10D26FE0.
#define MAIN_STOP_SOUND				0x007AFD18	// cdecl(int sound), sub_10D29F40.
#define MAIN_SET_MONSTER_TYPE		0x01176D09	// cdecl(CHARACTER*,int), original18 type-call targets.
#define MAIN_MONSTER_DATA			0x0732EAD8	// main name/height/mark data owner, sub_10D2ACB0.
#define MAIN_MONSTER_NAME			0x00EE29AF	// thiscall(owner,int type) ->char*.
#define MAIN_MONSTER_NAME_HEIGHT		0x00EE29C8	// thiscall(owner,int type) ->WORD.
#define MAIN_MONSTER_NAME_MARK		0x00EE29E1	// thiscall(owner,int type) ->int.
#define MAIN_MONSTER_LIGHT_FLAG		0x00EE29FA	// thiscall(owner,int type) ->BYTE.
#define MAIN_SET_CHARACTER_NAME		0x010564F7	// thiscall(CHARACTER*,const char*).
#define MAIN_SELECTED_CHARACTER		0x0733D71C	// target slot used by original type initialization.
#define MAIN_RENDER_MONSTER_BODY		0x014B8A91	// cdecl(BMD*,OBJECT*,type,alpha,flags,bright,mesh).
#define MAIN_WORLD_TIME				0x073417F8	// float milliseconds, sub_10D4E5A0.
#define MAIN_TERRAIN_HEIGHT			0x014A5E53	// float cdecl(float x,float y), world units, sub_10D4E4E0.
#define MAIN_TERRAIN_INDEX			0x014ACEB5	// int cdecl(int tileX,int tileY), sub_10D4E540.
#define MAIN_TERRAIN_HEIGHT_PRIMARY	0x0B9974E8	// float[256*256], S5 TerrainHeightPrimary; sub_10D828B0.
#define MAIN_TERRAIN_LAYER1			0x0B9D74E8	// BYTE[256*256], S5 TerrainMappingLayer1.
#define MAIN_FRUSTRUM_X				0x0B9574C8	// float[4] terrain tiles, S5 FrustrumX; native10D828B0.
#define MAIN_FRUSTRUM_Y				0x0B9574D8	// float[4], S5 FrustrumY; native10D828B0.
#define MAIN_TERRAIN_WALL			0x0BA374E8	// WORD terrain attributes, indexed by MAIN_TERRAIN_INDEX.
#define TERRAIN_SCALE				100.0		// Native double10E83BD8, world units per tile.
#define MAIN_AMBIENT_OBJECTS			0x0C133CE0	// Object base; Lua indices1..10, sub_10D4CAE0.
#define MAIN_BOID_OBJECTS			0x0C12A320	// Object base; Lua indices1..40, sub_10D4D350.
#define MAIN_OBJECT_BYTES			0x3D8		// Main OBJECT stride, both native pool accessors.
#define MAIN_MOVE_AMBIENT			0x01068AE6	// cdecl(object,index0,poolFirst,count), sub_10D4D880.
#define MAIN_LOAD_WAVE				0x007AFB0D	// cdecl(sound,const std::string&), sub_10D4D6F0/10D2BEF0.
#define MAIN_PLAY_SOUND				0x007AFC38	// cdecl(sound,object,loop), sub_10D295D0/10D2C3F0.
#define MAIN_SET_ACTION				0x0106911D	// cdecl(existing main OBJECT*,action), sub_10D4F3D0.
#define MAIN_CREATE_EFFECT			0x0117F5D2	// sub_10D4F490: fourteen stack arguments.
#define MAIN_CREATE_JOINT			0x013076A5	// sub_10D4F6F0/10D4E260: fourteen stack arguments.
#define MAIN_CREATE_PARTICLE			0x014653BA	// sub_10D4F7E0/10D4E350: eight stack arguments.
#define MAIN_CREATE_SPRITE			0x0146884E	// sub_10D4F8C0: nine stack arguments.
#define MAIN_SPRITES				0x0A74D558	// S5 Sprites;1000 borrowed OBJECTs, sub_10D89B10.
#define MAIN_SPRITE_CREATE			0x01467E94	// thiscall(pool,9 args), sub_10D89960.
#define MAIN_SPRITE_LIMIT			0x01467EAE	// DWORD original pool-limit operand1000.
#define MAIN_SPRITE_DELETE			0x01468259	// thiscall(pool,owner), sub_10D89A90.
#define MAIN_SPRITES_DELETE			0x014681DF	// thiscall(pool), sub_10D89AE0.
#define MAIN_SPRITES_RENDER			0x0146809A	// stdcall(BYTE pass), sub_10D89B10/ret4.
#define MAIN_SPRITE_RENDER			0x01629FDB	// cdecl(texture,position,width,height,light,rotation,u,v,uw,vh,mask).
#define MAIN_OBJECT_SET_LIVE			0x01057B51	// thiscall(OBJECT*,BYTE), retains OBJECT cleanup.
#define MAIN_GET_TEXTURE			0x00C40B17	// thiscall(Bitmaps*,int)->borrowed BITMAP_t*.
#define MAIN_BITMAPS				0x0C139408	// Original bitmap owner, sub_10D8987C.
#define MAIN_BIND_TEXTURE			0x016288D1	// cdecl(texture), S5 BindTexture.
#define MAIN_CACH_TEXTURE			0x0205E600	// int S5 CachTexture, sub_10D893ED.
#define MAIN_ALPHA_TEST_ENABLE		0x0C138DBD	// BYTE S5 AlphaTestEnable, main162856B.
#define MAIN_FOG_ENABLE				0x0C138E80	// BYTE S5 FogEnable, sub_10D89CD0.
#define MAIN_TEXTURE_ENABLE			0x0C138E81	// BYTE S5 TextureEnable, main162856B.
#define MAIN_CULL_FACE_ENABLE		0x0C138E83	// BYTE S5 CullFaceEnable, main16282D8/2FB.
#define MAIN_DEPTH_MASK_ENABLE		0x0C138E84	// BYTE S5 DepthMaskEnable, main162831E/33E.
#define MAIN_ENABLE_ALPHA_BLEND_MINUS 0x01628692 // cdecl(), S5 EnableAlphaBlendMinus.
#define MAIN_ENABLE_ALPHA_BLEND2		0x01628721	// cdecl(), S5 EnableAlphaBlend2.
#define MAIN_DISABLE_ALPHA_BLEND	0x016283CE	// cdecl(), S5 DisableAlphaBlend.
#define MAIN_ENABLE_LIGHT_MAP		0x0162844D	// cdecl(), S5 EnableLightMap, native84A80.
#define MAIN_ENABLE_LIGHT_MAP_ALPHA	0x016284DC	// cdecl(), S22 EnableLightMapAlpha.
#define MAIN_DISABLE_DEPTH_TEST		0x016282B5	// cdecl(), S5 DisableDepthTest, native84A80.
#define MAIN_ENABLE_CULL_FACE		0x016282D8	// cdecl(), S5 EnableCullFace, native85EED.
#define MAIN_WATER_TEXTURE_NUMBER	0x0B9574A8	// int S5 WaterTextureNumber, native85B62.

// S5 bitmap names, direct S22 values checked in main1629FDB/146809A
// and the owned S22 resource registrations. No version-index remapping.
enum
{
	BITMAP_FONT_HIT = 32243,
	BITMAP_BLOOD1 = 32585,
	BITMAP_FORMATION_MARK = 32746,
};

// S5 _enum.h ENUM_WORLD, extended name retained from the owned S22 enum.
// Main14AB7DF and IGCData/Map/MapList.xml141_TormentaIsland.att verify141.
enum ENUM_WORLD
{
	WD141_TORMENTED_ISLAND = 141,
};

// S5 _define.h names; direct S22 bits in10D86C83/10D82E54 and main14AB7DF.
enum TERRAIN_WALL_FLAG
{
	TW_NOGROUND = 0x0008,
	TW_ACTION = 0x0020,
	TW_ATT1 = 0x0200,
};

// S22 main sub_1629FDB, shared identity with ZzzOpenglUtilRender.h.
// These are axis bits of a sprite quad, not a new vector representation.
enum SPRITE_ROTATION_MASK
{
	SPRITE_ROTATE_NONE = 0,
	SPRITE_ROTATE_X = 1,
	SPRITE_ROTATE_Y = 2,
	SPRITE_ROTATE_Z = 4,
};

// Original main sub_74E6AC/1467E94, also named in the owned FPS source:
// columns/rows are integers; FrameDuration is float WorldTime frames. This
//12-byte argument descriptor is borrowed by CreateSprite, never retained.
struct SPRITE_TEXTURE_ATLAS
{
	// S22 main_dump.exe sub_74E6AC, default1/1/1.0.
	SPRITE_TEXTURE_ATLAS()
	{
		this->Columns = 1;
		this->Rows = 1;
		this->FrameDuration = 1.0f;
	}

	int Columns;
	int Rows;
	float FrameDuration;
};

struct DIVINE_FALL_CAST_INFO;

// ABI bridges to the existing main owners, as pushed by the DLL callers
// above and the matching main sources. OBJECT storage is borrowed as BYTE*;
// no client data class, math type or effect pool is duplicated in this DLL.
typedef BYTE* (__cdecl* tMainCreateEffect)(int, float*, float*, float*, int, BYTE*, short, WORD, WORD, WORD, float, short, const DIVINE_FALL_CAST_INFO*, DWORD);
typedef void (__cdecl* tMainCreateJoint)(int, float*, float*, float*, int, BYTE*, float, short, WORD, WORD, int, const float*, short, DWORD);
typedef void (__cdecl* tMainCreateParticle)(int, float*, float*, float*, int, float, BYTE*, int);
typedef int (__cdecl* tMainCreateSprite)(int, float*, float, float*, BYTE*, float, int, unsigned int, const SPRITE_TEXTURE_ATLAS&);

#endif
