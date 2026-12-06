# Changelog

Changes to this repository compared with the original server suite and client DLL it was ported from. Newest first.

When you contribute, add a line under **Unreleased** in the matching section: what was wrong (or what is new), the cause if known, and any setting it introduces.

## Unreleased

### ChatServer (new)

- **Friend chat rooms work.** New `src/ChatServer` (`IGC.ChatServer.exe`), written from scratch; the client protocol follows the OpenMU ChatServer (MIT License) as reference. It registers with the DataServer's ExDB port, creates rooms and tickets for the DataServer (A0/A1, answers A0/A2), and serves the messenger windows: ticket check, member list, join/leave notices, messages, keep-alive. Expired tickets, idle members and empty rooms are cleaned up.
- All values in `ChatServer.ini`: ports, ExDB address, room and member limits, timeouts, XOR32/XOR3 keys, logging (`LogPackets` for troubleshooting). See [SERVERS.md](SERVERS.md).
- `build.bat chatserver` (Release x64, static runtime).

### Tools

- **Sephirot Core Client Editor** (new, `tools/SephirotCoreClientEditor`, Tauri 2 + Rust). It edits the client's connection, window title and Discord settings (`ServerInfo.bmd`), `config.ini` and window mode, the cash shop on both the client and the server (with link checks and a new-item wizard), and any XML `.bmd`. Every save is backed up and can be restored. See its [README](tools/SephirotCoreClientEditor/README.md).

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

- **Window size.** `config.ini` `[Display] Width` and `Height` set the game resolution in windowed mode (0 = the game's own choice). The game itself always fell back to 800x600.
- **Debug trace.** `config.ini` `[Debug] TraceIO = 1` writes `TraceIO-<pid>.log` (registry, file and window calls). Off by default.
- **Window title suffix.** Optional `<Main GameWindowSuffix="...">` in `ServerInfo.xml`. Absent = the client's default "- Powered by IGCN"; empty = the window name only.
- **Discord Rich Presence.** Optional `<Discord Enabled AppID LargeImage LargeText MenuText ShowMap>` in `ServerInfo.xml`. It shows the character, level, master level, resets and map. Off when the node or the AppID is missing.
- **3 and 4 inventory expansions.** The game only built the grids for 2 expansions and crashed at login with more. The DLL patches it to build 4 (it checks the original bytes first).

### Tools

- `tools/ClientConfig`: Windows tool to edit the window title and Discord settings in the client's `ServerInfo.bmd`.
- `tools/bmdxml.py`: decode and encode the client's XML `.bmd` files.
- `tools/muerror_decode.py`: decode the client's `MuError.log`.

### Known issues

- Full screen mode crashes the client; use windowed mode.
- Arca and BattleCore servers not set up or tested.
- The chaos machine item list still uses the old 6-byte header; it may show wrong items, as the warehouse did.
- No set options exist for the Imperial (Crusader) sets in `ItemSetOption.xml`.
- Temporary debug log lines still in the GameServer: `[ShopDbg]` (cash shop packets) and `[MapJoinDebug]` (map-server auth).
