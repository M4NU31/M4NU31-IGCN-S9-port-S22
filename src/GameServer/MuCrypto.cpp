//////////////////////////////////////////////////////////////////////
// MuCrypto.cpp
#include "stdafx.h"
#include "MuCrypto.h"
#include <3way.h>
#include <cast.h>
#include <rc5.h>
#include <rc6.h>
#include <mars.h>
#include <idea.h>
#include <gost.h>
#include <tea.h>

// the fixed key of the first cipher (the client DLL VM writes it at the SetKey argument, 10D70CB0): "I&(K@=<UaSvcpK[lqfCE6d13U8s-?yK"
// and a 0; the GS ExpToolTip.lsc check decrypts with it
static const BYTE g_btMuCryptoKey[MUCRYPTO_KEY_SIZE] =
{
	0x49, 0x26, 0x28, 0x4B, 0x40, 0x3D, 0x3C, 0x55, 0x61, 0x53, 0x76, 0x63, 0x70, 0x4B, 0x5B, 0x6C,
	0x71, 0x66, 0x43, 0x45, 0x36, 0x64, 0x31, 0x33, 0x55, 0x38, 0x73, 0x2D, 0x3F, 0x79, 0x4B, 0x00,
};

// ConcreteMuModulusCipher<T, N>: SetKey keys T with DEFAULT_KEYLENGTH (the length argument is not read), Decrypt runs
// ProcessAndXorBlock over ceil(size / BLOCKSIZE) blocks and returns the size, -1 when a pointer or the size is 0
template <class T, int N>
class ConcreteMuModulusCipher : public AbstractMuModulusCipher
{
public:
	bool SetKey(const BYTE* lpKey, int iKeyLen)
	{
		this->m_Dec.SetKey(lpKey, T::DEFAULT_KEYLENGTH);
		this->m_iRekeyInterval = N;
		this->m_iBlockSize = T::BLOCKSIZE;
		return true;
	}

	int Decrypt(const BYTE* lpSource, int iSize, BYTE* lpDest)
	{
		return Process(this->m_Dec, lpSource, iSize, lpDest);
	}

private:
	static int Process(CryptoPP::BlockTransformation& Cipher, const BYTE* lpSource, int iSize, BYTE* lpDest)
	{
		if (lpSource == NULL || iSize == 0 || lpDest == NULL)
		{
			return -1;
		}

		int iBlocks = (int)((unsigned int)(iSize - 1) / T::BLOCKSIZE) + 1;

		for (int i = 0; i < iBlocks; i++)
		{
			Cipher.ProcessAndXorBlock(lpSource + i * T::BLOCKSIZE, NULL, lpDest + i * T::BLOCKSIZE);
		}

		return iSize;
	}

	typename T::Decryption m_Dec;
};

// dump 140272710
MuCrypto::MuCrypto()
{
	InitializeCriticalSection(&this->m_Lock);
	this->m_lpCipher = NULL;
}

// the cipher is deleted (the client DLL destructor 10D6FFF0 does not delete the critical section)
MuCrypto::~MuCrypto()
{
	if (this->m_lpCipher != NULL)
	{
		delete this->m_lpCipher;
		this->m_lpCipher = NULL;
	}
}

// the algorithm & 7 picks the class in the order of the vtables, a new cipher replaces the previous one, then SetKey(key, 32)
bool MuCrypto::InitModulusCrypto(DWORD dwAlgorithm, const BYTE* lpKey, int iKeyLen)
{
	if (this->m_lpCipher != NULL)
	{
		delete this->m_lpCipher;
		this->m_lpCipher = NULL;
	}

	switch (dwAlgorithm & 7)
	{
		case 0:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::TEA, MUCRYPTO_REKEY_INTERVAL>;
			break;

		case 1:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::ThreeWay, MUCRYPTO_REKEY_INTERVAL>;
			break;

		case 2:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::CAST128, MUCRYPTO_REKEY_INTERVAL>;
			break;

		case 3:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::RC5, MUCRYPTO_REKEY_INTERVAL>;
			break;

		case 4:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::RC6, MUCRYPTO_REKEY_INTERVAL>;
			break;

		case 5:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::MARS, MUCRYPTO_REKEY_INTERVAL>;
			break;

		case 6:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::IDEA, MUCRYPTO_REKEY_INTERVAL>;
			break;

		default:
			this->m_lpCipher = new ConcreteMuModulusCipher<CryptoPP::GOST, MUCRYPTO_REKEY_INTERVAL>;
			break;
	}

	return this->m_lpCipher->SetKey(lpKey, iKeyLen);
}

// the cipher Decrypt in place, -1 without a cipher
int MuCrypto::BlockDecrypt(const BYTE* lpSource, int iSize, BYTE* lpDest)
{
	if (this->m_lpCipher == NULL)
	{
		return -1;
	}

	return this->m_lpCipher->Decrypt(lpSource, iSize, lpDest);
}

int MuCrypto::GetBlockSize()
{
	if (this->m_lpCipher == NULL)
	{
		return 0;
	}

	return this->m_lpCipher->GetBlockSize();
}

// dump 140272C50 (EnterCriticalSection of +0x10, then virtualized): the scheme of the client DLL 10D70CB0
bool MuCrypto::ModulusDecrypt(std::vector<BYTE>& vtData)
{
	EnterCriticalSection(&this->m_Lock);

	int iSize = (int)vtData.size();

	if (iSize >= MUCRYPTO_HEADER_SIZE)
	{
		BYTE btAlgorithmB = vtData[0];
		int iData = iSize - MUCRYPTO_HEADER_SIZE;

		this->InitModulusCrypto(vtData[1], g_btMuCryptoKey, MUCRYPTO_KEY_SIZE);

		int iBlockSize = this->GetBlockSize();
		int iWindow = (MUCRYPTO_WINDOW_SIZE / iBlockSize) * iBlockSize;

		if (iData > 4 * iWindow)
		{
			this->BlockDecrypt(&vtData[2 + iData / 2], iWindow, &vtData[2 + iData / 2]);
		}

		if (iData > iWindow)
		{
			this->BlockDecrypt(&vtData[iSize - iWindow], iWindow, &vtData[iSize - iWindow]);
			this->BlockDecrypt(&vtData[2], iWindow, &vtData[2]);
		}

		BYTE btKey[MUCRYPTO_KEY_SIZE];

		memcpy(btKey, &vtData[2], sizeof(btKey));

		this->InitModulusCrypto(btAlgorithmB, btKey, MUCRYPTO_KEY_SIZE);

		iBlockSize = this->GetBlockSize();

		int iLength = (iData / iBlockSize) * iBlockSize;

		if (iLength > 0)
		{
			this->BlockDecrypt(&vtData[MUCRYPTO_HEADER_SIZE], iLength, &vtData[MUCRYPTO_HEADER_SIZE]);
		}

		vtData.erase(vtData.begin(), vtData.begin() + MUCRYPTO_HEADER_SIZE);
	}

	LeaveCriticalSection(&this->m_Lock);
	return true;
}
