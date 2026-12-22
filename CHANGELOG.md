# Changelog

Changes to this repository compared with the original server suite and client DLL it was ported from. Newest first.

When you contribute, add a line under the newest dated heading in the matching section: what was wrong (or what is new), the cause if known, and any setting it introduces.

## 2026-12-18

### DiscordBot

- **Gateway disconnected every ~2 minutes (`4003 Not authenticated`).** Heartbeats were only sent from the WebSocket receive loop, but the receive timeout was set on the WinHTTP session handle instead of the WebSocket handle, so when no traffic arrived the loop blocked and stopped sending heartbeats, and Discord closed the session after about 120 seconds. Heartbeats now run on their own thread with an atomic sequence number, and the receive timeout is also applied to the WebSocket handle. Backup: `_backups\DISCORDBOT_FIX_20261218_1827`.
- **Resume failed with "invalid session".** When reconnecting to resume, the bot closed the connection with the normal close code 1000, which invalidates the session on Discord. Reconnects for a resume now drop the connection without a close frame, and after a 4003 the bot clears the session and identifies again. A small race in sending the presence was also locked.
- **Nickname 403 repeated on every refresh and reconnect.** The account link was saved in the database, but the bot kept retrying the nickname change. It no longer retries until the wanted nickname changes or 60 minutes pass, and the log says that Discord never lets a bot change the nickname of the server owner. Discord blocks this for the owner only; other members work when the bot role is above theirs and has Manage Nicknames.
- **Admin-only commands and permanent panels.** `/vincular`, `/desvincular`, `/micuenta`, `/personaje-principal` and `/personaje` stay available to everyone. `/online`, `/estado`, `/top`, `/eventos` and the new `/canal` are limited to the Administrator permission (`default_member_permissions = 8`), so normal users do not see them, and the bot checks the permission again when they run. `/estado [channel]`, `/top [channel]` and `/eventos [channel]` post a permanent message in the given channel (or the current one) and keep it updated; the channel and message ID are saved in `DiscordBot.ini`. `/online` answers the admin privately.
- **Notification channels set from Discord.** `/canal` sets or turns off the channels for links, events, bosses and announcements (`type`, optional `channel`, optional `active`). The change applies at once and is saved in `[Notifications]` of `DiscordBot.ini`. Account link and unlink notices are only posted after a links channel is set. Backup: `_backups\DISCORDBOT_PANELS_20261218_1842`.

### ConnectServer

- **Build shipped with a private LAN address.** The built-in default of `[AutoUpdate] HostURL` was the LAN address of the development machine, compiled into `IGC.ConnectServer.exe`. The default is now `127.0.0.1`. The `HostURL` setting in `Config.ini` is unchanged, so a server that sets it keeps its value. Changed in `src\ConnectServer\Config.cpp` and `Config.h`.

## 2026-12-17

### Server Data / Config

- **MuHelper Plus duplicate hunt area 329.** Line 503 of `run\IGCData\MuHelper.xml` had two areas with `ID="329"`, and the server skipped the second one ("duplicated hunt area ID (329)"). Following `Lang De Encrypted\MapSearchInfo.txt`, the second area is now 330 and the next ones are 331-339 (they were 330-338). Those ten areas had `Index="30" MapNumber="145"` and now have `Index="31" MapNumber="146"`, and `ChannelChangeY` of area 330 changed from 160 to 158, as in the client. Backup: `_backups\MUHELPER_BC_20261217_0136`.
- **MuHelper Plus areas 280-289 had different coordinates.** The areas 280-289 (Index 26, map 141), lines 454-463 of `MuHelper.xml`, had Start/End and HuntEntrance coordinates different from the client. They now use the client values, and all 340 hunt areas match the client field by field. Backup: `_backups\MUHELPER_280_20261217_0201`.
- **MuHelper Plus zone names.** The 11 `<HuntAreas>` names that differed from the client (Index 1, 5, 17, 18, 19, 20, 21, 22, 23, 29 and 31, for example "Uruk Montain" and "Raklion of Oblivion") were replaced with the client names (Index 31 is now "Forgotten Raklion"). All 32 names match the client. Backup: `_backups\MUHELPER_NAMES_20261217_0205`.
- **BattleCore listed with the wrong code.** `run\2. ConnectServer\ServerList.xml` listed BattleCore as `Code="480"`. It is now `Code="120"`, the same as the BattleCore GameServer `ServerCode` and `MapServerInfo.xml`. Backup: `_backups\MUHELPER_BC_20261217_0136`.

## 2026-12-16

### DiscordBot

- **New `IGC.DiscordBot`.** A Discord bot with the same window style as the servers. It shows the online player count as its status and keeps a status embed updated. Commands: `/online`, `/estado`, `/top`, `/personaje <name>`, `/eventos`, `/vincular`, `/desvincular`, `/micuenta` and `/personaje-principal`. `/vincular` gives a private code that the player types in game with `/discord <code>`; the bot then links the account and sets the nickname to the chosen character with level (normal + master) and resets. It also announces upcoming events and sends event and boss notifications. Settings are in `DiscordBot.ini`, `DiscordBot_notifications.ini` and the text files. Folder: `run\DiscordBot`. Backup: `_backups\DISCORDBOT_20261216_2105`.
- **Tormented Square schedule.** The bot now reads the Tormented Square schedule (EventSchedule plus the TournamentCycleDay days) and was rebuilt.

### GameServer

- **`/discord <code>` command.** New in-game command that links the game account to the Discord user who asked for the code with `/vincular`. The link is passed to the bot through the queue folder set in `DiscordLink.ini` (`QueuePath ..\DiscordBot\linkqueue`). New files `DiscordLink.cpp` / `DiscordLink.h`, command added in `GMMng.cpp`.

### Database

- **Discord link tables.** New tables `IGC_DiscordLink` and `IGC_DiscordLinkCode` in `MuOnlineS22` (script `sql\IGC_DiscordLink.sql`). No existing table was changed.

### Deploy

- **Unified deploy at 23:06.** With the servers stopped, the builds with STAB1, the Arca GM commands, phase 2 and `/discord` were installed: `IGC.GameServer.exe` in run\4 to run\9, `IGC.DataServer.exe` in run\1 and run\1b, `IGC.ConnectServer.exe` in run\2, `DiscordLink.ini` next to each GameServer. Backup of the previous files: `_backups\DEPLOY_FINAL_20261216_2306`.

## 2026-12-15

### DataServer

- **DataServer hung when several GameServers connected.** On 2026-12-15 at 16:56 the DataServer stopped responding when Siege, Market, Instance, Arca and BattleCore connected at the same time, and after that logins timed out. `CServerMng::AddServer` (`ServerEngine.cpp`) called `ExDBServerConnect` while holding the socket locks, while ExDB dispatch takes its lock first and then the socket locks, which is an ABBA deadlock. `ExDBServerConnect` is now called by the accept thread after both locks are released (`giocp.cpp`). Backup: `_backups\STAB1_20261215_1706`.

### GameServer

- **Arca mark registration with an empty chaos box.** Registering marks with nothing in the chaos box gave `iItemPos == -1`, and the log line read `pChaosBox[-1]` and `ItemAttribute` out of bounds. The log is written only when the position is valid, otherwise "Empty box" (`ArcaBattle.cpp`).
- **`<ActiveDay>` with more than 7 attributes** overflowed the 7-day cycle array in `ArcaBattle.cpp` and `AcheronGuardianEvent.cpp`. Only the first 7 days are read now.
- **Acheron Guardian schedule grew on reload.** The schedule list was not cleared before loading, so a reload added the schedule again. It is cleared now (`AcheronGuardianEvent.cpp`).
- **`/arcastart` and `/arcastate` GM commands.** `/arcastart` moves Arca War to master clan registration (state 3) and then follows the normal cycle of `ArcaBattle.xml`. `/arcastate <n>` forces a state from 1 to 10. They need the event GM permission, like `/bcstart`, and work from any GameServer; from another server the command is relayed through the DataServer. The commands are in `Commands.ini`. Backup: `_backups\ARCACMD_20261215_1722`.
- **Pet Trainer mixes logged "error-L3 : pTransaction".** `PetTrainerMix.cpp` called `gObjInventoryCommit` without an open transaction. A helper commits only when a transaction is open.
- **Monster pentagram attribute error on Arca start.** `GetPentagramMainAttribute` (`MonsterSetBase.cpp`) logged "ERROR" for summoned and event monsters with table number -1. It now returns silently for negative numbers.
- **Chat packet bounds (SEC-1).** `C2S_CHAT` / `PChatProc` (`protocol.cpp`) ran `strlen` on the raw receive buffer; the packet is copied to a zero-terminated local structure first. The BattleCore branch copied `h.size` bytes from a 100-byte buffer into the chat message, which could read and write past the packet; the copy is clamped now. The "!!" GM announcement uses `_snprintf_s` with truncation. Backup: `_backups\PHASE2_20261215_1934`.

### ConnectServer

- **Minimum packet length checks (SEC-2).** The version check, the F4 head, the server select and the UDP 0x01 server info request now check the minimum packet length (`protocol.cpp`).

### Database

- **Restore-item list not saved for characters without a row.** `IGC_SetSaveRestoreInventory` only updated existing rows, and `SET NOCOUNT ON` made the DataServer log "[SQL Error] SetAsBinary: no row updated" on every logout; when a character had no row, the first save was stored as an empty list. The procedure now updates the row if it exists or inserts the received data. Applied live in `MuOnlineS22`; the previous definition and 12 rows are backed up in `_backups\PHASE2_20261215_1934`.


### Server Data / Config

- **Skill data aligned with the client.** In `Skills\SkillList.xml`, Fire Blow (723) `ReqLevel` went back from 380 to 160, and Ice Blood (731), Ice Blood Enhancement (1095), Chaos Blade (2012) and Chaos Blade Enhancement (1214) went back from Distance 6 to 3. These were the 2026-12-09 changes, reverted because the client (`Skill(kor).txt` in Lang.mpr) has 160 and 3. Backup: `_backups\DIFFFIX_20261215_1746`.
- **Sword Blow requirement.** `SkillRequire.xml`: Sword Blow (1501) now requires skill 723 (Fire Blow), as the client does (it required 43, Death Stab).
- **Slayer agility specialization.** `StatSpecialize.xml`, class 10 Agility: option 1 limits 1800/2100 changed to 1500/2000, and the second limit of option 6 changed from 2100 to 2500, as in the client `statoption.bmd`.
- **Muun 380 added.** `MuunInfo.xml` now has Muun 380 (item 16,174, Gun Crusher), as in the client `muuninfo.bmd`.
- **Gate 728 (Raklion of Oblivion).** `GateSettings.xml`: `GoToGate` changed from -1 to 728, as in the client `Gate.txt`. The GameServer does not read `GoToGate`, so the warp works as before. Backup: `_backups\GATE728_20261215_1933`.
- **Monster Soul Converter level 2 bag name.** `ItemBags\Item_(14,461,0)_[Lvl2]_Monster_Soul_Converter.xml` had the level 1 name in BagConfig. Only the name changed.


## 2026-12-10

### GameServer

- **Dark Lord Lord Emperor lost the skill tree after a map change.** `ChangeUP` was calculated by counting evolution bits, so for Dark Lord, Magic Gladiator, Rage Fighter and Grow Lancer (which start at 2nd class with bits 2 / 6 / 14) it gave 1 / 2 / 3 instead of 2 / 3 / 4, and the evolution flags resent on a map change (CharSet) sent 0x01 instead of 0x02. New helper `gObjGetChangeUpFromDbClass` (`user.h`) uses the highest set bit; `user.cpp`, `QuestInfo.cpp` and `ClassChangeCmd.cpp` use it.
- **Chaos Castle countdown shown twice.** Chaos Castle runs its own countdown on every GameServer that has it (Regular and Market), and the group relay showed each notice twice. The notices are now sent only to the players of the same server (`LocalEventMapNotice`, `EventMapPoint.cpp` / `ChaosCastle.cpp`).

### ConnectServer

- **UDP port 57667 could not be opened.** ConnectServer stayed in Standby with "Bind error, UDP port [57667] already in use" because Windows reserved UDP 57601-57700. The ConnectServer UDP port moved to 47667 (`GameServerPort` in `run\2. ConnectServer\Config.ini`, `ConnectServerPort` in `GameServer.ini` of run\4 to run\9). The client TCP port 44406 did not change. Backup: `_backups\cs_udp_port_20261210_092715`.


### Server Data / Config

- **Arca Battle test setting.** `Events\ArcaBattle\ArcaBattle.xml`: `MinGuildMember` changed from 10 to 1 for the Arca War test. Backup: `_backups\arca_test_schedule_20261210_005257`.

## 2026-12-09

### GameServer

- **Ruud skill items did not work for every class.** Skill beads, orbs and scrolls, and the Elf's Dex Booster Bead, were refused for some classes. `CMagicDamage::GetSkillByItem` (`MagicDamage.cpp`) finds the skill an item teaches: SkillRequire.xml first, then a table of the S22 skill items that have no SkillRequire row. The use check (`protocol.cpp`) accepts every group 12 skill item, and group 16 and higher no longer fall into the scroll branch. Skill scrolls 290-292 teach skills 724-726 (`GetSkillNumberInex`, `MagicInf.cpp`). Under test: use each item on each class.
- **Contract Stones could not be used.** Contracts (20/383-387) and Contract Stones (20/388-391) apply their buff when they are used (`CGUseItemRecv`, `protocol.cpp`). Only one of the boosting buffs 455-458 can be active at a time, and the item is used up only when its buff was applied. The MU Helper (`OfflineLevelling.cpp`) follows the same rules. Buffs 450-458 are counted by `CalcCharacter` (`gObjIsCalcCharacterBuff`, `BuffEffectSlot.cpp`).
- **Level-up counted the class HP and MP twice.** `gObjLevelUp` (`user.cpp`) added `LevelLife` and `LevelMana` to `MaxLife` and `MaxMana` after `CalcCharacter`, which already includes them.
- **Dex Booster walk speed in safe zones.** `gObjPathPlayerSpeed` (`PathSystem.cpp`) skips the Dex Booster walk speed in a safe zone, as it already does for the wings. The client part is in the Client DLL section.
- **Anti-hack detections in a fixed-field log.** `AntiHackEvent()` (`GameMain.cpp`) writes each detection to `ANTIHACK_EVENTS`, next to `ANTIHACK_LOG`: check, account, name, IP, HWID, map, position and detail. The old log lines are unchanged.
- **`/bbtstart` GM command.** Opens the Boss Battle Together entry when the event is closed, instead of waiting for the schedule (`CBossBattleEvent::ForceOpenEntry`). Command name in the commands section of the GM command file.
- **Gens reward notice only when a reward can be claimed.** The day check asks `IGC_GensRewardCheck` whether the character is flagged and the class has a reward item. The claim answers 2 for not eligible and 3 for a full inventory (`GensSystemDS.cpp`, `EDSProtocol.cpp`).
- **Shop buy prices include the store tax** (x3 on the Arca Battle server), as `CGBuyRequestRecv` charges them (`GCPriceSend`, `Shop.cpp`).
- **Blood Castle countdown sent once.** Market ran the same timer, so every minute reached the group twice. Only the Regular server sends it now (`BloodCastle.cpp`).
- **Ruud and contract use diagnostics.** Logs why a Ruud cast was rejected (`RuudDiag`) and every Contract use request (`[ContractStone]`). Diagnostics only.
- **Faster map server switching.** `CGReqMapSvrAuth` (`protocol.cpp`) waited a fixed 5000 ms before asking the JoinServer for the character on the destination server. New `Common.ini` setting `[General] MapServerAuthDelay`, set to 1000 (default 5000 if missing, clamped 500..10000 in `configread.cpp`).
- **Crash guards.** `BootyExchange` (`ArcaBattle.cpp`) read `pChaosBox[-1]` for its log line when the chaos box was empty; it logs "empty chaos box" now. `ItemSellPriceDivisor` is clamped to 1..255, `ShieldGageConstB` below 1 becomes 30 and `PointDeductionDivisor` below 1 becomes 1 (`configread.cpp`); the current values were already valid.
- **Trophies of Battle combination froze.** The level 1 reward list had item 12,141, which is not in ItemList, so the server dropped the request without a reply and the window and ChaosLock stayed locked. `BootyExchange` (`ArcaBattle.cpp`) checks that the reward exists, otherwise it answers a mix error, unlocks and keeps the trophies; `LoadScriptBootyMix` skips and logs rows with missing items, and the reward roll uses the loaded rows. The data part is in Server Data / Config.
- **Mana not refilled on the bar after leveling up during a skill.** In `CObjUseSkill::UseSkill` (`ObjUseSkill.cpp`) the server computed the mana and AG left after paying the skill before running it; if the kill leveled the character up, the level-up refilled and sent the mana, and the function then wrote and sent the older value. The level and master level are saved before the skill, and if either went up the old values are not written back.
- **Premium Pass not shown until the next login.** `CSeasonPassMng::SetPassType` (`SeasonPass.cpp`) only sent 34:0E, which says whether a paid pass is active but not Gold or Premium; 34:13 (`GCSendPassInfo`) was only sent on login, pass change and day change. `SetPassType` now also sends `GCSendPassInfo` and saves the pass with `GDReqSave`, so it is not lost if the server stops before logout.
- **AC_Trader bot left the trade open.** After trading with the bot the player kept `pTransaction=1`, and later item pickups failed. The bot is in a monster slot with shared inventories and no skill backup, so `gObjInventoryTrans(bot)` failed (`user.cpp`). `AddBot` (`BotSystem.cpp`) gives BOT_TRADE bots private inventories and skill backup, and the transaction and rollback handle a bot without backup and null pointers.

### DataServer

- **New characters see names until their options are saved.** A character without a saved option row got zero option bits, which turns the name display off. It gets the default bits 0x1D (`JGGetCharacterInfo`, `DSprotocol.cpp`).

### Client DLL (IGC.dll)

- **Dex Booster walk speed in towns.** The walk speed buff check at `main.exe` 0x011526EF (`WalkSpeedFix.cpp`) skips the Dex Booster bonus on safe-zone tiles. The hero's tile (+0x188 / +0x18C) is read from the attribute table at 0x0BA374E8 (bit 0). Each change of state is logged to `WalkSpeedFix.log` in the client folder. Under test: walk in Lorencia, Noria and Devias, then outside them, and check the log.
- **Attack blocked when out of mana.** When the mana check of the pending skill failed, main.exe returned without clearing the pending action, so the client retried that skill every frame and ignored basic attacks and clicks until moving or getting mana back. `ManaAttackFix.cpp` clears the action when the mana check fails (memory patch, main.exe on disk not changed).
- **Mana bar not full after leveling up.** The server refills life and mana and sends the current mana right after the level-up packet; the DLL stored the full mana, but the visible MP bar kept the old value until a left click. `CharacterInfo.cpp` refreshes the interface after the level-up and each current-mana packet (`RefreshHPMP`), and repeats it for about 0.8 s after a level-up.
- **LevelMana diagnostic log.** Diagnostic only: `IGC.dll` wrote received level-up, mana and life packets and the DLL state to `LevelMana.log`. Turned off on 2026-12-15.

### Server Data / Config

- **Data enabled on 2026-12-09 (13:22-13:46).** `Plugins\IceWindValley.xml` `Enabled=1`; `Warps\MoveLevel.xml` adds Debenter 95, Urk Mountain 100 and Nars 110; `BattleCore.xml` `Enable=1` with GameServer 9 (ServerCode 120) and the code 120 rows in `MapServerInfo.xml`; map 143 spawns 963-965; `CalcMonster.ini` `ExpLevelPercent=1000`.
- **Moss Merchant rates rebalanced.** `MiracleBoxShop.xml`: only the Rate attributes changed (122 lines). In a second pass the single-filler boxes 5, 7, 8, 9 and 10 got their filler at 40% by raising the mid-tier rewards. Loaded at GameServer start.
- **Trophies of Battle reward lists.** `Events\ArcaBattle\ArcaBattle_BootyMix.xml`: the 12,141 row was removed, Large Complex Potion 150000 changed to 200000, the level 3 "Jewel of Guardian x10" row is 14,31 instead of the duplicate Jewel of Soul 14,14, and level 9 was trimmed from 1,050,000 to 1,000,000; every level sums 1,000,000.
- **Monster spawns.** `Monsters\MonsterSpawn.xml`: 138 spawns that could not be placed (all 7x7 cells blocked) moved to the nearest walkable spot (map 138 Volcano Ignis 126, Dungeon 4, map 122 7, map 136 1). Map 31 class 294 was left as is. New elite spawns: Ignis 914-916, Swamp of Destruction 972-974, Aquila's Temple 978-980 and Kardamahal Underground Temple 966-968.
- **Elite drop bags.** 28 new `ItemBags\Monster_(id)_Elite_*.xml` files (copied from the 986 bag: Jewel of Harmony 40%, Garuda's Flame 9%). The 986-988 bags added earlier were never registered, so all 31 are now registered in `Scripts\ItemBags\ItemBagScript.lua`.
- **Class renewal data.** `Skills\SkillList.xml`: Fire Blow 723 `ReqLevel` 160 to 380; Chaos Blade 2012, Chaos Blade Enhancement 1214, Ice Blood 731 and Ice Blood Enhancement 1095 Distance 3 to 6. `Scripts\Skills\DarkKnight.lua`: Swell Life (48, 356, 360, 363) `SkillTime = 3600`. The skill level and distance changes were reverted on 2026-12-15 to match the client.
- **`/reset` enabled.** `ResetSystem.xml`: `Enable` 0 to 1, `Cost` and `CostAuto` 5000000 to 1000000 in the 10 ranges, `MultiplyCostPerResets` 1 to 0 (fixed 1,000,000 zen), and later `RemoveEquipment` 1 to 0. `MinLevel=400` and `ResetStats=0` unchanged. Backups: `_backups\mub39_mub40_*`, `_backups\mub40_removeequipment_*`.
- **Map entry max levels removed.** `Warps\MoveReq.xml`: `MaxLevel="-1"` for Atlans, Atlans 2, Atlans 3, Kanturu Ruins and Kanturu Ruins 2 (before 220, 250, 300, 350 and 350). The client files `movereq(kor).txt`, `JPmovereq.txt`, `Gate.txt` and `JPGate.txt` in `Lang De Encrypted` got -1 too; Lang.mpr still has to be re-encrypted from them. Backup: `_backups\mub41_maxlevel_20261209_231638`.

### Tools

- **SephirotS22Editor: Guardian mount options.** In the item editor, Guardian mounts (group 12) show a Guardian level field and a Guardian options panel: 4 option selects (bytes 11-14) and 1 elite option set (byte 15), each with the value at the current level. The ridden flag (byte 10) is not touched, and changing level or durability no longer wipes the options.

## 2026-12-08

### GameServer

- **Class evolution did not show until the next login.** After the quest of an evolution (2nd to 5th class) the character kept its old class, model and animation until it logged in again. The class change packet (C1 A3, types 201 / 204 / 206 / 207) had the change-up bits as a byte at offset 7; the original server sends them as a WORD at offset 8 (offset 7 is padding), so the client read 0 bits and ignored the class change. `PMSG_SETQUEST_PRIZE` (`protocol.cpp`) now has the original layout.

### DataServer

- **A new character had the same skill in every skill slot.** A character without saved key settings (no `OptionData` row) got a skill key buffer of zeros, and zero points at the first slot of the skill list, so the first skill the character got showed up in every slot of the skill bar. Empty slots are 0xFF now, the empty marker the skill list already uses (`JGGetCharacterInfo`, `DSprotocol.cpp`). Characters that already saved a zero buffer keep it. Under test: create a character and check that the skill bar is empty.

## 2026-12-07

### GameServer

- **Imperial Guardian (Varka): Enter on the level selection did nothing.** The Enter request is ignored unless the event is enabled for the server type, and the event table had Imperial Guardian switched off for the Instance server (SetEventTable, configread.cpp), so the request was dropped without a message. It is on for the Instance server now, which also starts the event loop there. Under test: open the event window, go to the waiting room, talk to Jerint, Enter Varka, choose the level and press Enter.

- **Blood Castle and Chaos Castle could not be entered.** The event window (Ctrl+T) on Regular sends the entry to the Market server through the DataServer, but the Market event table had Blood Castle and Chaos Castle switched off, so Market always answered "The time to enter Blood Castle has passed". Both are enabled on Market now (`SetEventTable`, `configread.cpp`). The castles run on Market, the server of Event Square (map 79): start them there with `/bcstart` or `/ccstart`.
- **Blood Castle had no monsters on Market.** Market refused to add monsters to the Blood Castle maps because they are not listed for it in `MapServerInfo.xml` ("Angel King - gObjAdd() failed (no space to add monster)"). The Blood Castle maps are now exempt from that check on Market, like Chaos Castle, Illusion Temple and the Final maps already were.
- **Enter button of the event window disabled for Blood Castle** ("You cannot enter the zone with the number of members exceeding the limit"). The server sent the number of players already in the castle where the client expects the free places, so an empty castle looked full. It sends the free places now (10 minus the players inside).
- New `Common.ini` setting, `[CustomChaveMestra]` section: `CustomEventWindowMove = 1` makes the event window's Enter on Regular move the player to gate `CustomEventWindowMoveGateBC` (504, next to Archangel's Spirit on Event Square) instead of entering directly. Default 0 (direct entry).
- **Crywolf monsters had no element.** Season 22 (Webzen Season 21-1) makes the whole Crywolf attack elemental, but only Balgass got the element of the week; the other attackers spawned without one. Every monster group now gets the element when the attack starts (READY state). The element changes every Thursday: a week set to `Element="-1"` in `CryWolf.xml` gets a random element (the same one for the whole week, on every server), a value from 1 to 5 fixes it (1 Fire, 2 Water, 3 Earth, 4 Wind, 5 Darkness). The Siege log shows "[ Crywolf ] Monster element of the week: N".
- **Boss Battle Together never succeeded: a killed boss came back alive.** The dead-monster dispatch in `gObjSetState` (`user.cpp`) sets a dead monster alive again with full life before it asks the map for a respawn position. The Boss Battle map (139) refuses to respawn its monsters, so the bosses came back alive with full life every tick. The event then saw a boss alive until the time ran out and sent the failed notice. Monsters on map 139 now skip that revive and stay dead until the event ends (the event deletes them then). Under test: enter, kill both bosses, the event ends with the result and the rewards.

### DataServer

- **Failed saves were not reported (warehouse, inventory, quest, magic list, skill key).** `CQuery::SetAsBinary` (`Query.cpp`) ignored the result of the SQL calls and never checked whether the UPDATE changed a row, so a save that failed left nothing in the log. It returns FALSE now when a call fails or no row matched, and logs `[SQL Error] SetAsBinary` with the query, to the main log and the SQL log. The callers still carry on as before, so a failed save is logged but not retried: the change made since the last good save can be lost. Under test: after a failed save the SQL log shows the `[SQL Error] SetAsBinary` line.

### Client DLL (IGC.dll)

- **Imperial Guardian (Varka) gates turned when hit by some skills.** Skills such as the Crusader's Sacred Impact and Sacred Impact of Gale make the game turn every target they hit, and it turned the gates and the statue too (the original client kept them still), so a gate kept facing the wrong way. The DLL now keeps each gate (and the statue) at the angle it had when it appeared: it puts the angle back after every server packet the game handles, before the next frame is drawn, and again before the gate is drawn (`CustomMonster.cpp`, `GameProtocol.cpp`). It needs `Data\Local\CustomMonster.xdc`, like the other custom-monster hooks.

## 2026-12-06

### ChatServer (new)

- **Friend chat rooms work.** New `src/ChatServer` (`IGC.ChatServer.exe`), written from scratch; the client protocol follows the OpenMU ChatServer (MIT License) as reference. It registers with the DataServer's ExDB port, creates rooms and tickets for the DataServer (A0/A1, answers A0/A2), and serves the messenger windows: ticket check, member list, join/leave notices, messages, keep-alive. Expired tickets, idle members and empty rooms are cleaned up.
- All values in `ChatServer.ini`: ports, ExDB address, room and member limits, timeouts, XOR32/XOR3 keys, logging (`LogPackets` for troubleshooting). See [SERVERS.md](SERVERS.md).
- `build.bat chatserver` (Release x64, static runtime).
- **The ChatServer has a window like the other servers**: title with the ports, menu, state band (Active when the ExDB link is up), colored log and status bar (users, rooms, members, ExDB). It no longer runs in a console. The log file is unchanged.
- **Default ports are 57906 (ExDB) and 57980 (ChatServer)** in the code defaults of the DataServer, GameServer and ChatServer and in `ChatServer.ini`, the same values as [SERVERS.md](SERVERS.md). The defaults were 55906/55980 (GameServer, ChatServer) and 56906/56980 (DataServer), so the servers did not reach each other on a fresh install. The 57xxx ports sit in the Windows dynamic range: if another program takes one, see the port clash note in SERVERS.md.

### ConnectServer

- **"WSASend failed with error 10038" and "CloseClient connect error" after a client leaves.** A queued send of the server list ran on the socket of a client that had already disconnected (its slot was freed). Sends now check that the slot is still connected with the same socket before they run; the slot could otherwise be reused by another client.

- **Send errors from the launcher status check.** The launcher checks the ConnectServer port every 30 s and closes at once. The ConnectServer sent its welcome and server list to that closed connection and logged "WSASend(679) failed with error 10053" each time. A connection closed by the peer (10053, 10054) is now a normal disconnect, and "Send ServerList" is logged only when the list was queued.

### GameServer

- **Errtel of Anger and other errtel lists did not load** ("Errtel List does not exist. (DB:5)"). The DataServer answers the errtel load with a 16-byte header; the GameServer read it as 13 bytes and dropped the answer. The struct is 16 bytes now (checked by a `static_assert`).
- **Mastery errtels lost their set option on load** (Fighting Spirit, Passionate). The set option is kept when the errtels are loaded from the database.
- **Jewel of Life stack looked gone after use.** Using a stack of Jewel of Life on an item left the stack invisible and untargetable until the Bundle button was used. The server takes one jewel per use (checked in the log: 50 -> 49), so the stack slot is now sent again after each use, and a `[JewelOfLife]` line logs the stack count before and after. Under test: if the stack still disappears, the log line shows what the server sent.
- **Warehouse refused on the Market server and in Loren Market.** The Safety Guardian (warehouse NPC) on Event Square (map 79) and on the Market server did nothing and logged "Try open Warehouse in Market Server or lorenmarket map". The check was in code, with no setting for it and no reason recorded, so it is removed; the battle core and unity battle refusal stays. Under test: put items in and out of the warehouse on Event Square, then check them on Regular.

## 2026-12-06: first public import

### Build

- `build.bat` builds every project from a fresh checkout. It finds Visual Studio through `vswhere`; no fixed paths. See [BUILD.md](BUILD.md).
- Project output goes to the repository's `bin\` (servers) and `bin\client\` (client DLL) instead of folders outside the repository.
- DataServer: removed its absolute library paths and its only ATL use (a string copy in the ban-time log), so it no longer needs the ATL component.

### ConnectServer

- **Empty server list.** The S22 client can open the server selection before it asks for the list, so the list stayed empty until the client asked again. The list is now also sent right after the connection is accepted, when at least one GameServer is connected.

### GameServer

- **Map moves bounced back.** `gObjReqMapSvrAuth` cleared the character name before the DataServer answered, so every map-server auth answer was dropped. Moving to Siege, Market or Instance maps works now.
- **Instance server.** `ServerType = 5` (instance) was rejected at start-up. It is accepted now.
- **Items in sections 16 to 21 could not be moved or equipped** ("Item information does not match"), for example Crusader cloaks. Bit 13 of the item type was not decoded in the item conversion and the two item-move paths.
- **Normal chat not shown.** The S22 client sends chat on 0x53 but expects it back on 0x00; the server forwarded 0x53. The reply now uses 0x00.
- **Warehouse always empty in game.** The item list used the old 6-byte header; the S22 client reads a 7-byte one. Items were never lost, only not shown.
- **Guide quest and MuQuest shared by every character of an account.** They were saved under the account id instead of the character id, so one character could get another class's quest and "Give Up" / "Go Now" did nothing. Existing servers: rows saved before this fix belong to the account's first character id and may need moving in `IGC_MuQuestInfo` / `IGC_GuideQuestInfo`.
- **Enhanced skills from the skill tree did nothing** (for example enhanced Sacred Impact). Skills with UseType 7 to 9 and 13 to 14 were refused with "Invalid Status".
- **A stack of jewels was consumed whole** when one jewel was used on an item. Bless, Soul, Life, Harmony, Extension, Rise and custom jewels now use one from the stack.
- **Cash shop purchase failed for every item.** The S22 buy packet has no sub-index, so the item lookup read garbage. Items are now matched by index, option and category.
- New setting, `Common.ini` `[General] MaxInventoryExpansion` (0 to 4, default 2): how many inventory expansions a character can have. The Magic Backpack and the cash shop both respect it. Values 3 and 4 need the client DLL from this repository (see Client DLL).
- Setting documented: `Common.ini` `[General] UseBlessSoulOnItems`. 1 allows dragging Bless/Soul onto items; 0 leaves only the Enchant window, as in Season 22.
- GM `/item` puts the item in the GM's inventory when there is room, and drops it otherwise.
- New administrator commands: `/setzen`, `/setruud`, `/setlvl`, `/setmlvl`, `/setstr`, `/setagi`, `/setvit`, `/setene`, `/setcmd`, `/setlvlpoints <character> <value>`. Their names are in `Commands.ini` `[commands]`; values are clamped to the server limits and the client is updated live.

### Client DLL (IGC.dll)

- **Debug trace.** `config.ini` `[Debug] TraceIO = 1` writes `TraceIO-<pid>.log` (registry, file and window calls). Off by default.
- **Window title suffix.** Optional `<Main GameWindowSuffix="...">` in `ServerInfo.xml`. Absent = the client's default "- Powered by IGCN"; empty = the window name only.
- **Discord Rich Presence.** Optional `<Discord Enabled AppID LargeImage LargeText MenuText ShowMap>` in `ServerInfo.xml`. It shows the character, level, master level, resets and map. Off when the node or the AppID is missing.
- **3 and 4 inventory expansions.** The game only built the grids for 2 expansions and crashed at login with more. The DLL patches it to build 4 (it checks the original bytes first).

### Known issues

- Arca and BattleCore servers not set up or tested.
- The chaos machine item list still uses the old 6-byte header; it may show wrong items, as the warehouse did.
