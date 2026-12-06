//////////////////////////////////////////////////////////////////////
// MobileCryptor.cpp
// S22 mobile client packet encryption - see MobileCryptor.h
#include "stdafx.h"
#include "MobileCryptor.h"
#include "TLog.h"
#include <aes.h>
#include <modes.h>

CMobileCryptor g_MobileRecvCryptor;
CMobileCryptor g_MobileSendCryptor;

// dump 14007B5B0 / 14007B5D0 (std::map constructor)
CMobileCryptor::CMobileCryptor()
{
}

// dump 1400BF230
CMobileCryptor::~CMobileCryptor()
{
	for (std::map<int, MOBILE_CRYPTOR_DATA *>::iterator It = this->m_mapSession.begin(); It != this->m_mapSession.end(); ++It)
	{
		delete It->second;
	}

	this->m_mapSession.clear();
}

// dump 1400BF350
MOBILE_CRYPTOR_DATA * CMobileCryptor::Find(int aIndex)
{
	std::map<int, MOBILE_CRYPTOR_DATA *>::iterator It = this->m_mapSession.find(aIndex);

	return (It != this->m_mapSession.end()) ? It->second : NULL;
}

// dump 1400BF390: replaces any previous session of the index. The dump fills key and IV with CryptGenRandom (1402E25F0);
// the port takes them from the same generator as the handshake nonce (Crypto++ AutoSeededRandomPool, also the OS one)
bool CMobileCryptor::Open(int aIndex)
{
	this->Close(aIndex);

	MOBILE_CRYPTOR_DATA * lpSession = new MOBILE_CRYPTOR_DATA;
	memset(lpSession, 0, sizeof(MOBILE_CRYPTOR_DATA));

	CryptoPP::AutoSeededRandomPool rng;

	try
	{
		rng.GenerateBlock(lpSession->btKey, sizeof(lpSession->btKey));
	}

	catch (const CryptoPP::Exception &)
	{
		g_Log.AddC(TColor::Red, "[MobileCrypto] Failed to generate key for index %d", aIndex);
		delete lpSession;
		return false;
	}

	try
	{
		rng.GenerateBlock(lpSession->btIV, sizeof(lpSession->btIV));
	}

	catch (const CryptoPP::Exception &)
	{
		g_Log.AddC(TColor::Red, "[MobileCrypto] Failed to generate IV for index %d", aIndex);
		delete lpSession;
		return false;
	}

	memcpy(lpSession->btFirstIV, lpSession->btIV, sizeof(lpSession->btFirstIV));

	this->m_mapSession[aIndex] = lpSession;
	return true;
}

// dump 1400BF510: the session is wiped before it is freed
void CMobileCryptor::Close(int aIndex)
{
	std::map<int, MOBILE_CRYPTOR_DATA *>::iterator It = this->m_mapSession.find(aIndex);

	if (It == this->m_mapSession.end())
	{
		return;
	}

	if (It->second != NULL)
	{
		memset(It->second, 0, sizeof(MOBILE_CRYPTOR_DATA));
		delete It->second;
	}

	this->m_mapSession.erase(It);
}

// dump 1400BF5B0: key and current IV of the index (the 0xFB key packet)
bool CMobileCryptor::GetKey(int aIndex, BYTE * lpKey, BYTE * lpIV)
{
	MOBILE_CRYPTOR_DATA * lpSession = this->Find(aIndex);

	if (lpSession == NULL)
	{
		return false;
	}

	memcpy(lpKey, lpSession->btKey, sizeof(lpSession->btKey));
	memcpy(lpIV, lpSession->btIV, sizeof(lpSession->btIV));
	return true;
}

// dump 1400BF5F0 + 1400BF6D0: PKCS7 (1..16 bytes of the padding size), AES-256-CBC with the session IV, the last cipher
// block becomes the IV of the next packet. lpDest NULL = size of the result. Returns the cipher text size or -1
int CMobileCryptor::Encrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	MOBILE_CRYPTOR_DATA * lpSession = this->Find(aIndex);

	if (lpSession == NULL || lpSource == NULL || iSize <= 0)
	{
		return -1;
	}

	if (lpDest == NULL)
	{
		return (iSize & ~(MOBILE_CRYPTOR_BLOCK_SIZE - 1)) + MOBILE_CRYPTOR_BLOCK_SIZE;
	}

	int iPadding = MOBILE_CRYPTOR_BLOCK_SIZE - (iSize % MOBILE_CRYPTOR_BLOCK_SIZE);
	int iTotal = iSize + iPadding;

	BYTE * lpBuffer = new BYTE[iTotal];
	memcpy(lpBuffer, lpSource, iSize);
	memset(&lpBuffer[iSize], iPadding, iPadding);

	try
	{
		CryptoPP::CBC_Mode<CryptoPP::AES>::Encryption Encryption(lpSession->btKey, sizeof(lpSession->btKey), lpSession->btIV);
		Encryption.ProcessData(lpBuffer, lpBuffer, iTotal);
	}

	catch (const CryptoPP::Exception &)
	{
		delete[] lpBuffer;
		return -1;
	}

	memcpy(lpDest, lpBuffer, iTotal);
	memcpy(lpSession->btIV, &lpDest[iTotal - MOBILE_CRYPTOR_BLOCK_SIZE], sizeof(lpSession->btIV));

	delete[] lpBuffer;
	return iTotal;
}

// dump 1400BF650 + 1400BF940: the input must be block aligned; the PKCS7 padding is checked by hand and removed. The IV
// (last cipher block of the input) is kept only when the padding is valid. Returns the plain text size or -1
int CMobileCryptor::Decrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	MOBILE_CRYPTOR_DATA * lpSession = this->Find(aIndex);

	if (lpSession == NULL || lpSource == NULL || lpDest == NULL || iSize <= 0)
	{
		return -1;
	}

	if ((iSize % MOBILE_CRYPTOR_BLOCK_SIZE) != 0)
	{
		g_Log.AddC(TColor::Red, "[MobileCrypto] Input size %d not block-aligned for index %d", iSize, aIndex);
		return -1;
	}

	BYTE btNextIV[MOBILE_CRYPTOR_IV_SIZE];
	memcpy(btNextIV, &lpSource[iSize - MOBILE_CRYPTOR_BLOCK_SIZE], sizeof(btNextIV));

	BYTE * lpBuffer = new BYTE[iSize];

	try
	{
		CryptoPP::CBC_Mode<CryptoPP::AES>::Decryption Decryption(lpSession->btKey, sizeof(lpSession->btKey), lpSession->btIV);
		Decryption.ProcessData(lpBuffer, lpSource, iSize);
	}

	catch (const CryptoPP::Exception &)
	{
		delete[] lpBuffer;
		return -1;
	}

	int iResult = -1;
	BYTE btPadding = lpBuffer[iSize - 1];

	if (btPadding == 0 || btPadding > MOBILE_CRYPTOR_BLOCK_SIZE)
	{
		g_Log.AddC(TColor::Red, "[MobileCrypto] Invalid PKCS7 padding: %d", btPadding);
	}

	else
	{
		bool bValid = true;

		for (int i = 0; i < btPadding; i++)
		{
			if (lpBuffer[iSize - 1 - i] != btPadding)
			{
				bValid = false;
				break;
			}
		}

		if (bValid == false)
		{
			g_Log.AddC(TColor::Red, "[MobileCrypto] PKCS7 padding verification failed");
		}

		else
		{
			iResult = iSize - btPadding;
			memcpy(lpDest, lpBuffer, iResult);
			memcpy(lpSession->btIV, btNextIV, sizeof(lpSession->btIV));
		}
	}

	delete[] lpBuffer;
	return iResult;
}
