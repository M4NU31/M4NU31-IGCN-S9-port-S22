#include "stdafx.h"
#include "MeshLayout.h"
#include "MainModel.h"
#include "MainGame.h"

CMeshLayout gMeshLayout;

// S22 IGC_dump.dll sub_10D48E80: little-endian unaligned32-bit operand.
int CMeshLayout::ReadInteger(const BYTE* lpCode)
{
	int iValue;
	memcpy(&iValue, lpCode, sizeof(iValue));
	return iValue;
}

// S22 IGC_dump.dll sub_10D853F0: JNE rel8 or JNE rel32 only.
const BYTE* CMeshLayout::GetNotEqualTarget(const BYTE* lpBranch)
{
	if (lpBranch[0] == 0x75)
	{
		return lpBranch + 2 + static_cast<signed char>(lpBranch[1]);
	}

	if (lpBranch[0] == 0x0F && lpBranch[1] == 0x85)
	{
		return lpBranch + 6 + CMeshLayout::ReadInteger(lpBranch + 2);
	}

	return NULL;
}

// S22 IGC_dump.dll sub_10D84900: ADD EAX,imm32 or ADD r32,imm32.
bool CMeshLayout::HasTextureAddition(const BYTE* lpBegin, const BYTE* lpEnd, int iTexture)
{
	for (const BYTE* lpCode = lpBegin; lpCode + 5 <= lpEnd; lpCode++)
	{
		if (lpCode[0] == 0x05 && CMeshLayout::ReadInteger(lpCode + 1) == iTexture)
		{
			return true;
		}

		if (lpCode + 6 <= lpEnd && lpCode[0] == 0x81 && (lpCode[1] & 0xF8) == 0xC0 && CMeshLayout::ReadInteger(lpCode + 2) == iTexture)
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D84970: MOVZX byte[reg+0xA5], BMD.HideSkin.
bool CMeshLayout::HasHideSkinRead(const BYTE* lpBegin, const BYTE* lpEnd)
{
	for (const BYTE* lpCode = lpBegin; lpCode + 7 <= lpEnd; lpCode++)
	{
		if (lpCode[0] == 0x0F && lpCode[1] == 0xB6 && (lpCode[2] & 0xC0) == 0x80 && CMeshLayout::ReadInteger(lpCode + 3) == 0xA5)
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D848A0: scan backward3..31 bytes before PUSH;
// AND EAX,imm8 is sign-extended, AND EAX,imm32 retains all bits.
DWORD CMeshLayout::GetChromeFlags(const BYTE* lpPush, const BYTE* lpBegin)
{
	for (const BYTE* lpCode = lpPush - 3; lpCode >= lpBegin && lpCode > lpPush - 32; lpCode--)
	{
		if (lpCode[0] == 0x83)
		{
			if (lpCode[1] == 0xE0)
			{
				return static_cast<DWORD>(static_cast<int>(static_cast<signed char>(lpCode[2])));
			}
		}
		else if (lpCode[0] == 0x25 && lpCode + 5 <= lpPush)
		{
			return static_cast<DWORD>(CMeshLayout::ReadInteger(lpCode + 1));
		}
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D853C0, signed count, exact integer membership.
bool CMeshLayout::ContainsTexture(const int* lpTextures, int iCount, int iTexture)
{
	for (int i = 0; i < iCount; i++)
	{
		if (lpTextures[i] == iTexture)
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D855F0: recover the complete texture switch,
// restored skin IDs, chrome flag/texture pairs and skip range from the main.
const char* CMeshLayout::Decode(MESH_TEXTURE_LAYOUT* lpLayout)
{
	memset(lpLayout, 0, sizeof(*lpLayout));
	lpLayout->iHiddenTexture = -1;
	lpLayout->iHiddenWithSkinTexture = -1;
	lpLayout->iWaterTexture = -1;
	lpLayout->iChromeSkipFirst = -1;
	lpLayout->iChromeSkipLast = -1;
	const BYTE* lpBegin = reinterpret_cast<const BYTE*>(MAIN_BMD_RENDER_MESH);
	const BYTE* lpLimit = lpBegin + 0x4000;
	const BYTE* lpEnd = NULL;

	for (const BYTE* lpCode = lpBegin; lpCode + 3 <= lpLimit; lpCode++)
	{
		if (lpCode[0] == 0xC2 && lpCode[1] == 0x2C && lpCode[2] == 0)
		{
			lpEnd = lpCode;
			break;
		}
	}

	if (lpEnd == NULL)
	{
		return "no ret 0x2C";
	}

	const BYTE* lpTextureCompare = NULL;

	for (const BYTE* lpCode = lpBegin; lpCode + 6 <= lpEnd; lpCode++)
	{
		if (lpCode[0] == 0x89 && lpCode[1] == 0x45 && lpCode[3] == 0x81 && lpCode[4] == 0x7D && lpCode[5] == lpCode[2])
		{
			lpTextureCompare = lpCode + 3;
			break;
		}
	}

	if (lpTextureCompare == NULL)
	{
		return "no texture compare";
	}

	BYTE byTextureLocal = lpTextureCompare[2];

	for (const BYTE* lpCode = lpTextureCompare; lpCode + 7 <= lpEnd; lpCode++)
	{
		if (lpCode[0] == 0x81 && lpCode[1] == 0x7D && lpCode[2] == byTextureLocal)
		{
			int iTexture = CMeshLayout::ReadInteger(lpCode + 3);
			const BYTE* lpBranch = lpCode + 7;

			if (lpBranch[0] == 0x7C || (lpBranch[0] == 0x0F && lpBranch[1] == 0x8C))
			{
				lpLayout->iChromeSkipFirst = iTexture;
			}
			else if (lpBranch[0] == 0x7F || (lpBranch[0] == 0x0F && lpBranch[1] == 0x8F))
			{
				lpLayout->iChromeSkipLast = iTexture;
			}
			else
			{
				const BYTE* lpTarget = CMeshLayout::GetNotEqualTarget(lpBranch);

				if (lpTarget != NULL)
				{
					const BYTE* lpBody = lpBranch + ((lpBranch[0] == 0x75) ? 2 : 6);
					bool bAdd = CMeshLayout::HasTextureAddition(lpBody, lpTarget, iTexture);
					bool bHide = CMeshLayout::HasHideSkinRead(lpBody, lpTarget);

					if (bAdd != false && bHide != false)
					{
						if (lpLayout->iSkinCount >= MAX_MESH_SKIN_TEXTURES)
						{
							return "too many skin cases";
						}

						lpLayout->SkinTextures[lpLayout->iSkinCount++] = iTexture;
					}
					else if (bAdd != false)
					{
						if (lpLayout->iWaterTexture != -1)
						{
							return "two water cases";
						}

						lpLayout->iWaterTexture = iTexture;
					}
					else if (bHide != false)
					{
						if (lpLayout->iHiddenWithSkinTexture != -1)
						{
							return "two hide-skin cases";
						}

						lpLayout->iHiddenWithSkinTexture = iTexture;
					}
					else
					{
						if (lpLayout->iHiddenTexture != -1)
						{
							return "two hide cases";
						}

						lpLayout->iHiddenTexture = iTexture;
					}
				}
			}

			lpCode += 6;
		}
		else if (lpCode[0] == 0x81 && lpCode[1] == 0x3C)
		{
			if (lpLayout->iRestoredSkinCount >= MAX_MESH_SKIN_TEXTURES)
			{
				return "too many restored skins";
			}

			lpLayout->RestoredSkinTextures[lpLayout->iRestoredSkinCount++] = CMeshLayout::ReadInteger(lpCode + 3);
			lpCode += 6;
		}
		else if (lpCode[0] == 0x68 && lpCode + 10 <= lpEnd && lpCode[5] == 0xE8)
		{
			DWORD dwCall = reinterpret_cast<DWORD>(lpCode) + static_cast<DWORD>(CMeshLayout::ReadInteger(lpCode + 6));

			if (dwCall == MAIN_BIND_TEXTURE - 10)
			{
				if (lpLayout->iChromeCount >= MAX_MESH_CHROME_TEXTURES)
				{
					return "too many chrome binds";
				}

				int iIndex = lpLayout->iChromeCount++;
				lpLayout->ChromeFlags[iIndex] = CMeshLayout::GetChromeFlags(lpCode, lpTextureCompare);
				lpLayout->ChromeTextures[iIndex] = CMeshLayout::ReadInteger(lpCode + 1);
				lpCode += 9;
			}
		}
	}

	if (lpLayout->iHiddenTexture == -1 || lpLayout->iHiddenWithSkinTexture == -1 || lpLayout->iWaterTexture == -1 || lpLayout->iSkinCount == 0)
	{
		return "texture switch incomplete";
	}

	if (lpLayout->iChromeSkipFirst == -1 || lpLayout->iChromeSkipLast < lpLayout->iChromeSkipFirst)
	{
		return "no chrome skip range";
	}

	if (lpLayout->iChromeCount == 0 || lpLayout->iRestoredSkinCount == 0)
	{
		return "no chrome binds or restored skins";
	}

	for (int i = 0; i < lpLayout->iChromeCount; i++)
	{
		if (lpLayout->ChromeFlags[i] == 0 || (lpLayout->ChromeFlags[i] & ~MESH_CHROME_ALLOWED_FLAGS) != 0)
		{
			return "chrome bind under an unknown flag";
		}
	}

	for (int i = 0; i < lpLayout->iRestoredSkinCount; i++)
	{
		if (CMeshLayout::ContainsTexture(lpLayout->SkinTextures, lpLayout->iSkinCount, lpLayout->RestoredSkinTextures[i]) == false)
		{
			return "restored id is no skin";
		}
	}

	return NULL;
}
