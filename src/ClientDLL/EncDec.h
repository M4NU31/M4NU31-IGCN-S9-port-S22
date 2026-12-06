//////////////////////////////////////////////////////////////////////
// EncDec.h
// S22: packet XOR filter and account XOR of the client, dump IGC.dll 22.1.1.0 T4.
// RTTI CEncDec (vftable 10E8B058), global object 10FB16A0 (0x28 bytes): +0x04 XOR filter[32], +0x24 bux code[3].
#ifndef ENCDEC_H
#define ENCDEC_H

#define ENCDEC_XOR_FILTER_SIZE	32
#define ENCDEC_BUX_CODE_SIZE	3

class CEncDec
{
public:
	CEncDec();			// dump 10D71DA0 (static init of 10FB16A0)
	virtual ~CEncDec();	// dump 10D71DF0

	// dump 10D71EB0: client -> server stream XOR, Buff = first byte after the header, SizeOfHeader = 3 (C1) / 4 (C2)
	void EncXor32(BYTE* Buff, int SizeOfHeader, int Len);
	// dump 10D71E60: reverse of EncXor32 (the main XORs every packet before its SendPacket, the DLL undoes it to read it)
	void DecXor32(BYTE* Buff, int SizeOfHeader, int Len);
	// dump 10D71E20: account / password / HWID XOR of the login packets
	void BuxConvert(BYTE* Buff, int Size);

	// dump 10D1D450 (free function in the dump): CRC of the B0 HWID field and of the files of the 9.5 CRC check
	static DWORD ComputeCRC(const BYTE* data, int size);
	static DWORD ComputeFileCRC(const char* file);

private:
	BYTE m_btXorFilter[ENCDEC_XOR_FILTER_SIZE];	// +0x04
	BYTE m_btBuxCode[ENCDEC_BUX_CODE_SIZE];		// +0x24
};

extern CEncDec g_EncDec;	// dump 10FB16A0
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
