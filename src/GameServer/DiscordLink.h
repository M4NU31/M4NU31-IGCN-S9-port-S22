// DiscordLink.h: DISCORDLINK - in-game command /discord <code> for the account linking of IGC.DiscordBot.
// The GameServer has no SQL connection, so the request is passed to the DiscordBot through small files in a queue folder:
//   <QueuePath>\redeem\<CODE>_<tick>.txt   written here: [Redeem] Code, Account, Character
//   <QueuePath>\result\<CODE>.txt          written by the DiscordBot: [Result] Result=ok|invalid|expired|taken|error
// Settings: DiscordLink.ini next to the GameServer exe ([DiscordLink] Enable, QueuePath, WaitMs).
#pragma once

class DiscordLink
{
public:
	// Handles "/discord <code>" typed by the player aIndex.
	void Command(int aIndex, const char* szCode);
};

extern DiscordLink g_DiscordLink;
