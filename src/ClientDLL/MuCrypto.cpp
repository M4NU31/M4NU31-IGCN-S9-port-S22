//////////////////////////////////////////////////////////////////////
// MuCrypto.cpp
#include "stdafx.h"
#include <memory>
#include "MuCrypto.h"
#include "..\Library\Cryptopp\3way.h"
#include "..\Library\Cryptopp\cast.h"
#include "..\Library\Cryptopp\rc5.h"
#include "..\Library\Cryptopp\rc6.h"
#include "..\Library\Cryptopp\mars.h"
#include "..\Library\Cryptopp\idea.h"
#include "..\Library\Cryptopp\gost.h"
#include "..\Library\Cryptopp\tea.h"

// dump 10D70CB0: the 32 bytes the VM writes at the SetKey argument of the first cipher of every file (and of the second one
// when the key block decrypts right), "I&(K@=<UaSvcpK[lqfCE6d13U8s-?yK" and a 0 (_port\tools\emu\t_xdc.py, SetKey hooks)
static const BYTE g_btMuCryptoKey[MUCRYPTO_KEY_SIZE] =
{
	0x49, 0x26, 0x28, 0x4B, 0x40, 0x3D, 0x3C, 0x55, 0x61, 0x53, 0x76, 0x63, 0x70, 0x4B, 0x5B, 0x6C,
	0x71, 0x66, 0x43, 0x45, 0x36, 0x64, 0x31, 0x33, 0x55, 0x38, 0x73, 0x2D, 0x3F, 0x79, 0x4B, 0x00,
};

// dump RTTI ConcreteMuModulusCipher<T, N> (vtables 10E8A0BC TEA, 10E8A0D0 ThreeWay, 10E8A0E4 CAST128, 10E8A0F8 RC5,
// 10E8A10C RC6, 10E8A120 MARS, 10E8A134 IDEA, 10E8A148 GOST). SetKey (10D71110 / 10D71160 / 10D70F30 / 10D71070 / 10D710C0 /
// 10D71020 / 10D70FD0 / 10D70F80) keys both directions with T::DEFAULT_KEYLENGTH (the length argument is not read);
// Encrypt / Decrypt (10D70800 / 10D70980 ... / 10D70790 ...) run ProcessAndXorBlock over ceil(size / BLOCKSIZE) blocks
// (a partial last block reads past the size, as the dump; ModulusDecrypt only passes whole blocks) and return the size,
// -1 when a pointer or the size is 0
template <class T, int N>
class ConcreteMuModulusCipher : public AbstractMuModulusCipher
{
public:
	bool SetKey(const BYTE* lpKey, int iKeyLen)
	{
		this->m_Enc.SetKey(lpKey, T::DEFAULT_KEYLENGTH);
		this->m_Dec.SetKey(lpKey, T::DEFAULT_KEYLENGTH);
		this->m_iRekeyInterval = N;
		this->m_iBlockSize = T::BLOCKSIZE;
		return true;
	}

	int Encrypt(const BYTE* lpSource, int iSize, BYTE* lpDest)
	{
		return Process(this->m_Enc, lpSource, iSize, lpDest);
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

	typename T::Encryption m_Enc;
	typename T::Decryption m_Dec;
};

// dump 10D6FFC0
MuCrypto::MuCrypto()
{
	InitializeCriticalSection(&this->m_Lock);
	this->m_lpCipher = NULL;
}

// S22 IGC_dump.dll sub_10D70450 -> sub_10D6FFF0: deletes the cipher.
// Original defect corrected locally: sub_10D6FFC0 initializes the critical
// section, but the destructor omitted its matching release.
MuCrypto::~MuCrypto()
{
	if (this->m_lpCipher != NULL)
	{
		delete this->m_lpCipher;
		this->m_lpCipher = NULL;
	}

	DeleteCriticalSection(&this->m_Lock);
}

// dump 10D711B0 (virtualized; emulation: the algorithm & 7 picks the class in the order of the vtables, a new cipher
// replaces the previous one, then SetKey(key, 32))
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

// dump 10D70470 (virtualized; emulation: the cipher Decrypt in place, -1 without a cipher)
int MuCrypto::BlockDecrypt(const BYTE* lpSource, int iSize, BYTE* lpDest)
{
	if (this->m_lpCipher == NULL)
	{
		return -1;
	}

	return this->m_lpCipher->Decrypt(lpSource, iSize, lpDest);
}

// dump 10D709F0
int MuCrypto::GetBlockSize()
{
	if (this->m_lpCipher == NULL)
	{
		return 0;
	}

	return this->m_lpCipher->GetBlockSize();
}

// S22 IGC_dump.dll sub_10D70CB0: fixed-key form of the two-stage file
// algorithm. Local deduplication shares its windows with native10D70A00;
// the existing32-byte common key and one lock/unlock are preserved.
bool MuCrypto::ModulusDecrypt(std::vector<BYTE>& vtData)
{
	if (static_cast<int>(vtData.size()) < MUCRYPTO_HEADER_SIZE)
	{
		EnterCriticalSection(&this->m_Lock);
		LeaveCriticalSection(&this->m_Lock);
		return true;
	}

	return this->ModulusDecrypt(vtData, g_btMuCryptoKey, MUCRYPTO_KEY_SIZE);
}

// S22 IGC_dump.dll sub_10D70A00: explicit key and unsigned byte count.
// Reject NULL/zero/short data after locking, cap to32, zero-pad shorter keys,
// decrypt the same windows and remove the34-byte header. Length0 final
// block calls are retained; BlockDecrypt rejects them and its result is unused.
bool MuCrypto::ModulusDecrypt(std::vector<BYTE>& vtData, const BYTE* lpFileKey, unsigned int uiKeyLen)
{
	EnterCriticalSection(&this->m_Lock);

	int iSize = (int)vtData.size();

	if (lpFileKey == NULL || uiKeyLen == 0 || iSize < MUCRYPTO_HEADER_SIZE)
	{
		LeaveCriticalSection(&this->m_Lock);
		return false;
	}

	BYTE btAlgorithmB = vtData[0];
	int iData = iSize - MUCRYPTO_HEADER_SIZE;
	BYTE FirstKey[MUCRYPTO_KEY_SIZE]{};
	unsigned int uiFirstKeySize = uiKeyLen > MUCRYPTO_KEY_SIZE ? MUCRYPTO_KEY_SIZE : uiKeyLen;

	memcpy(FirstKey, lpFileKey, uiFirstKeySize);
	this->InitModulusCrypto(vtData[1], FirstKey, MUCRYPTO_KEY_SIZE);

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

	this->BlockDecrypt(vtData.data() + MUCRYPTO_HEADER_SIZE, iLength, vtData.data() + MUCRYPTO_HEADER_SIZE);
	vtData.erase(vtData.begin(), vtData.begin() + MUCRYPTO_HEADER_SIZE);

	LeaveCriticalSection(&this->m_Lock);
	return true;
}

// S22 IGC_dump.dll sub_10D6F090: read the whole file ("rb"), then decrypt.
// Local keyed handoff uses native10D70A00 with32 bytes; ordinary files keep
// native10D70CB0. IO failure still returns false before creating MuCrypto.
bool ReadEncryptedFile(const std::string& strPath, std::vector<BYTE>& vtData, const BYTE* lpFileKey)
{
	FILE* lpFile = NULL;

	if (fopen_s(&lpFile, strPath.c_str(), "rb") != 0 || lpFile == NULL)
	{
		return false;
	}

	// Close the ordinary file if the existing vector allocation unwinds.
	std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(lpFile, &fclose);

	fseek(lpFile, 0, SEEK_END);

	long lSize = ftell(lpFile);

	rewind(lpFile);

	vtData.resize((lSize > 0) ? lSize : 0);
	vtData.resize(fread(vtData.data(), 1, vtData.size(), lpFile));

	FileOwner.reset();

	MuCrypto Crypto;

	if (lpFileKey != NULL)
	{
		return Crypto.ModulusDecrypt(vtData, lpFileKey, MUCRYPTO_KEY_SIZE);
	}

	return Crypto.ModulusDecrypt(vtData);
}
