#ifndef WALKSPEEDFIX_H
#define WALKSPEEDFIX_H

// ours (S22DB-001, client part): the Dex Booster buff (395) adds a walk speed bonus (formula group 7, index 39)
// in the main's move speed function 0x011520C3. The server does not give that bonus in a safe zone (PathSystem.cpp),
// so the client must not either: otherwise the hero walks faster in the cities than the server allows.
// The bonus is added only after the buff check call at 0x011526EF (buff list check 0x0104DC41, buff 395).
// While the hero stands on a safe-zone tile (CHARACTER+0x10 = 1, set by the tile update 0x0072CE7B from the map
// attribute bit 0), that check returns "no buff". Nothing else reads this call, so the rest of the buff stays.
class CWalkSpeedFix
{
public:
	CWalkSpeedFix();
	void Initialize();

private:
	bool m_bInitialized;
};

extern CWalkSpeedFix gWalkSpeedFix;

#endif
