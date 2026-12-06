//////////////////////////////////////////////////////////////////////
// EncDec.cpp
#include "stdafx.h"
#include "EncDec.h"
#include <memory>
#pragma optimize("g", on)

CEncDec g_EncDec;

// dump .data 10FB16A4 (filter) / 10FB16C4 (bux code)
static const BYTE g_btXorFilter[ENCDEC_XOR_FILTER_SIZE] =
{
	0xAB, 0x11, 0xCD, 0xFE, 0x18, 0x23, 0xC5, 0xA3, 0xCA, 0x33, 0xC1, 0xCC, 0x66, 0x67, 0x21, 0xF3,
	0x32, 0x12, 0x15, 0x35, 0x29, 0xFF, 0xFE, 0x1D, 0x44, 0xEF, 0xCD, 0x41, 0x26, 0x3C, 0x4E, 0x4D,
};

static const BYTE g_btBuxCode[ENCDEC_BUX_CODE_SIZE] = { 0xFC, 0xCF, 0xAB };

// dump 10D71DA0 (the filter and the bux code are stored as immediates)
CEncDec::CEncDec()
{
	memcpy(this->m_btXorFilter, g_btXorFilter, sizeof(this->m_btXorFilter));
	memcpy(this->m_btBuxCode, g_btBuxCode, sizeof(this->m_btBuxCode));
}

// dump 10D71DF0
CEncDec::~CEncDec()
{
}

// S22 IGC_dump.dll10D1D450 uses eight modular32-bit LEA/XOR steps per byte.
// Unsigned storage defines the same wrap without signed-left-shift overflow.
DWORD CEncDec::ComputeCRC(const BYTE* data, int size)
{
	// Local invalid-domain correction: avoid decrementing INT_MIN.
	// Native SUB32/JS wraps that one negative value into a read path.
	if (size <= 0)
	{
		return 0;
	}

	DWORD crc;
	int i;

	crc = 0;

	const BYTE* ptr = data;
	int count = size;

	while(--count >= 0)
	{
		crc = crc ^ (DWORD)*ptr++ << 8;
		for(i = 0; i < 8; ++i)
			if(crc & 0x8000)
				crc = crc << 1 ^ 0x10213465;
			else
				crc = crc << 1;
	}

	return crc;
}

// S22 IGC_dump.dll10D1D520: CRC of a complete file, open failure returns0.
// Local correction: failed seeks/tell or a short read also return0 instead of
// allocating from a negative size or hashing bytes that fread did not write.
// Owners close/release on every return and during allocation failure unwinding.
DWORD CEncDec::ComputeFileCRC(const char* file)
{
	std::unique_ptr<FILE, int(*)(FILE*)> hFile(fopen(file, "rb"), &fclose);

	if (!hFile || fseek(hFile.get(), 0, SEEK_END) != 0)
	{
		return 0;
	}

	long size = ftell(hFile.get());

	if (size < 0 || fseek(hFile.get(), 0, SEEK_SET) != 0)
	{
		return 0;
	}

	std::unique_ptr<BYTE[]> buff(new BYTE[size]);

	if (fread(buff.get(), 1, size, hFile.get()) != static_cast<size_t>(size))
	{
		return 0;
	}

	return ComputeCRC(buff.get(), size);
}

// dump 10D71EB0
void CEncDec::EncXor32(BYTE* Buff, int SizeOfHeader, int Len)
{
	for (int i = 0; i < Len; i++)
	{
		Buff[i] ^= Buff[i - 1] ^ this->m_btXorFilter[(SizeOfHeader + i) & 0x1F];
	}
}

// dump 10D71E60
void CEncDec::DecXor32(BYTE* Buff, int SizeOfHeader, int Len)
{
	for (int i = Len - 1; i >= 0; i--)
	{
		Buff[i] ^= Buff[i - 1] ^ this->m_btXorFilter[(SizeOfHeader + i) & 0x1F];
	}
}

// dump 10D71E20
void CEncDec::BuxConvert(BYTE* Buff, int Size)
{
	for (int i = 0; i < Size; i++)
	{
		Buff[i] ^= this->m_btBuxCode[i % ENCDEC_BUX_CODE_SIZE];
	}
}

#pragma optimize("g", off)

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
