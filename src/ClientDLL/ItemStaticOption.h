//////////////////////////////////////////////////////////////////////
// ItemStaticOption.h
// S22 static item options, dump IGC.dll 22.1.1.0 T4: RTTI CItemStaticOption (vftable 10E86DCC), object 10F9A720.
//
// Load (10D3DDE0): Data\Local\ItemOptionSystem_Exc.bmd (XML, the 32 byte XOR of the .bmd files; missing -> message and
// exit, corrupted -> nothing loaded): <ItemOptionSystem Enabled> <Notices PrintRequirementNotice ColorID> with the
// <Strings><String Text> and <Requirements><Req Text> lists, <Items><Item> (Cat / Index -> options with requirements),
// <Muun><Item> (level range and two grouped items) and <Socket><Item> (kept, no reader found outside the loader).
// Apply (10D3F640, through 10D3F620 / 10D3F630) builds the tooltip lines of an item: option text of CLanguage section
// 12 with the item values, and the requirement text in the ColorID color when the item does not meet it. Apply is
// called by CItemExt::ApplyTooltipOptions (10D752F0), which adds the CExtendedOption lines too.
// InitHooks (10D3DDA0): jmp 0x8E5F47 -> 10D3FB20 and jmp 0x9631A0 -> 10D3FB70 join the text of the main with the
// lines (BuildTooltipText 10D3F350, each line by CExpToolTip::FormatLine) and pass it to the Lua call of the main.
//
// BuildTooltipText first replaces the first "Automatic\s+HP\s+Recovery\s+([1-7])\s*%?" of the text (icase) by
// "Automatic HP Recovery +<rate>%" (10D43C90), rate = the CItemExt float of the level (+0x70..+0x88, C1 FA:A1 [HPRecovery]
// OptionLevel1..7) truncated. The array +0x2C (100 x {string, byte}) has no reader outside the VM.
#ifndef ITEMSTATICOPTION_H
#define ITEMSTATICOPTION_H

#include <map>

#define ITEMSTATICOPTION_FILE		".\\Data\\Local\\ItemOptionSystem_Exc.bmd"	// dump 10E86A50
#define ITEMOPTION_TEXT_SIZE		0x64	// dump 10D3DCA8: option text
#define ITEMOPTION_REQ_SIZE			0x100	// dump 10D3F7E7: requirement text
#define ITEMOPTION_MAX_TEXT_OPTION	0x38	// dump 10D3DCBC: highest option with a CLanguage text

enum eItemOptionCheck
{
	ITEMOPTION_CHECK_OK = 0,		// requirements met
	ITEMOPTION_CHECK_FAILED = 1,	// shown with the requirement text (when the caller asks for it)
	ITEMOPTION_CHECK_SKIP = 2,		// not shown
};

// <Items><Item> option (dump 0x14 bytes)
struct ITEM_STATIC_OPTION
{
	int OptionIndex;		// +0x00 (the low byte selects the CLanguage text / color)
	int OptionValue;		// +0x04 float of the file, truncated
	int OptionProbability;	// +0x08 float of the file, truncated
	short Ancient;			// +0x0C > 0 ancient item needed, 0 not ancient, < 0 any
	BYTE Excellent;			// +0x0E minimum of extra options (CItemExt::CountExtraOptions)
	BYTE MinLevel;			// +0x0F
	BYTE SocketCount;		// +0x10 minimum of socket options
	BYTE SpecialOpt;		// +0x11 bits of +0x3A the item must have (else not shown)
	BYTE LegendaryWeapon;	// +0x12 minimum of CItemExt::CountSlotBits for the 0x2D.. items
	BYTE Reserved;			// +0x13 not set by the loader (0)
};

// <Muun><Item> option (dump 0x1C bytes)
struct MUUN_STATIC_OPTION
{
	BYTE MinLevel1;			// +0x00
	BYTE MaxLevel1;			// +0x01
	WORD Reserved02;		// +0x02 0
	int OptionIndex;		// +0x04
	float OptionValue;		// +0x08
	float OptionProbability;	// +0x0C
	bool IsGrouped;			// +0x10
	BYTE Reserved11;		// +0x11 0
	WORD Item2;				// +0x12 Cat2 * 512 + Index2
	BYTE MinLevel2;			// +0x14
	BYTE MaxLevel2;			// +0x15
	WORD Item3;				// +0x16 Cat3 * 512 + Index3
	BYTE MinLevel3;			// +0x18
	BYTE MaxLevel3;			// +0x19
	WORD Reserved1A;		// +0x1A 0
};

// <Socket><Item> option (dump 0x1C bytes)
struct SOCKET_STATIC_OPTION
{
	BYTE MinLevel;			// +0x00
	BYTE MaxLevel;			// +0x01
	WORD Reserved02;
	int OptionIndex;		// +0x04
	float OptionValue;		// +0x08
	float OptionProbability;	// +0x0C
	BYTE SeedMinLevel;		// +0x10
	BYTE SeedMaxLevel;		// +0x11
	BYTE Reserved12;
	BYTE SeedCount[6];		// +0x13 Fire, Water, Ice, Wind, Light, Earth
	BYTE Reserved19[3];
};

static_assert(sizeof(ITEM_STATIC_OPTION) == 0x14, "ITEM_STATIC_OPTION must be 0x14 bytes");
static_assert(sizeof(MUUN_STATIC_OPTION) == 0x1C, "MUUN_STATIC_OPTION must be 0x1C bytes");
static_assert(sizeof(SOCKET_STATIC_OPTION) == 0x1C, "SOCKET_STATIC_OPTION must be 0x1C bytes");

// tooltip line built by Apply (dump 0x20 bytes, vector at +0x04)
struct ITEM_OPTION_LINE
{
	bool Failed;			// +0x00 requirement not met
	int Color;				// +0x04 CLanguage color of the option, or ColorID
	std::string Text;		// +0x08
};

class CItemStaticOption
{
public:
	CItemStaticOption();			// dump 10D3CB10
	virtual ~CItemStaticOption();	// dump 10D3D220 (scalar deleting 10D3AAC0)

	void Init();					// dump 10D3DDD0
	void InitHooks();				// dump 10D3DDA0
	void Load();					// dump 10D3DDE0
	static void ApplyHPRecoveryRate(std::string& strText);	// dump 10D43C90
	static void BuildTooltipText(const char* lpszText);	// dump 10D3F350
	static const char* GetTooltipText();				// dump 10D3DD80
	void ApplyNoNotice(BYTE* lpItem);	// dump 10D3F620
	void ApplyNotice(BYTE* lpItem);		// dump 10D3F630
	void Apply(BYTE* lpItem, bool bNotice);	// dump 10D3F640
	int CheckRequirements(const ITEM_STATIC_OPTION* lpOption, BYTE* lpItem, BYTE btLevel, bool bNotice);	// dump 10D3D860
	void GetRequirementText(ITEM_STATIC_OPTION Option, char* lpszText);	// dump 10D3D960
	void GetMuunRequirementText(MUUN_STATIC_OPTION Option, char* lpszText);	// dump 10D3DB40
	int GetOptionColor(BYTE btOption);	// dump 10D3DC60
	std::string GetOptionText(BYTE btOption, int iValue, int iProbability);	// dump 10D3DC80

	bool IsEnabled() { return this->m_bEnabled; }						// +0x10, read by 10D752F0
	bool IsPrintRequirementNotice() { return this->m_bPrintNotice; }	// +0xB1C, read by 10D752F0
	std::vector<ITEM_OPTION_LINE>& GetLines() { return this->m_Line; }	// +0x04

private:
	std::vector<ITEM_OPTION_LINE> m_Line;							// +0x04
	bool m_bEnabled;												// +0x10 <ItemOptionSystem Enabled>
	std::map<short, std::vector<ITEM_STATIC_OPTION> > m_ItemOption;	// +0x14 key Cat * 512 + Index
	std::map<short, std::vector<MUUN_STATIC_OPTION> > m_MuunOption;	// +0x1C
	std::map<short, std::vector<SOCKET_STATIC_OPTION> > m_SocketOption;	// +0x24
	bool m_bPrintNotice;											// +0xB1C <Notices PrintRequirementNotice>
	BYTE m_btNoticeColor;											// +0xB1D <Notices ColorID>
	std::vector<std::string> m_Requirement;							// +0xB20 <Requirements><Req Text>
	std::vector<std::string> m_String;								// +0xB2C <Strings><String Text>
};

extern CItemStaticOption gItemStaticOption;	// dump 10F9A720
#endif
