# Changelog

Changes to this repository compared with the original server suite and client DLL it was ported from. Newest first.

When you contribute, add a line under the newest dated heading in the matching section: what was wrong (or what is new), the cause if known, and any setting it introduces.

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

### DataServer

- **New characters see names until their options are saved.** A character without a saved option row got zero option bits, which turns the name display off. It gets the default bits 0x1D (`JGGetCharacterInfo`, `DSprotocol.cpp`).

### Client DLL (IGC.dll)

- **Dex Booster walk speed in towns.** The walk speed buff check at `main.exe` 0x011526EF (`WalkSpeedFix.cpp`) skips the Dex Booster bonus on safe-zone tiles. The hero's tile (+0x188 / +0x18C) is read from the attribute table at 0x0BA374E8 (bit 0). Each change of state is logged to `WalkSpeedFix.log` in the client folder. Under test: walk in Lorencia, Noria and Devias, then outside them, and check the log.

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
