# Server set

A Season 22 server needs these programs running. All of them are built from this repository (see [BUILD.md](BUILD.md)).

| Server | Program | Needed for |
|---|---|---|
| DataServer | `IGC.DataServer.exe` | Database access (SQL Server) and login. Start it first. |
| ConnectServer | `IGC.ConnectServer.exe` | The server list the client connects to first. |
| GameServer **Regular** | `IGC.GameServer.exe` | The normal game world. |
| GameServer **Siege** | `IGC.GameServer.exe` | Castle Siege and its maps (Valley of Loren, Land of Trials, Crywolf...). |
| GameServer **Market** | `IGC.GameServer.exe` | Loren Market. |
| GameServer **Instance** | `IGC.GameServer.exe` | Instanced content (Labyrinth of Dimensions, Imperial Guardian, 4th/5th class quests). |

Siege, Market and Instance are **not separate programs**: they are the same `IGC.GameServer.exe`, copied into its own folder with its own `GameServer.ini`. Without them the client still logs in, but moving to one of their maps fails.

Not covered yet:

- **Arca** (ServerType 2) and **BattleCore** (ServerType 4): same exe, not set up or tested.
- **ChatServer**: not included. Normal, party and guild chat work without it; chat rooms and friend invites do not.

## One folder per GameServer

```
DataServer\               IGC.DataServer.exe + its ini
ConnectServer\            IGC.ConnectServer.exe, Config.ini, ServerList.xml
GameServer_Regular\       IGC.GameServer.exe, GameServer.ini
GameServer_Siege\         IGC.GameServer.exe, GameServer.ini
GameServer_Market\        IGC.GameServer.exe, GameServer.ini
GameServer_Instance\      IGC.GameServer.exe, GameServer.ini
IGCData\                  shared data, read by every GameServer
```

After every build, copy the new `IGC.GameServer.exe` into **every** GameServer folder (with the servers closed). A folder left with an old exe makes map moves into it fail.

## What differs between the GameServer.ini files

Only these keys of `[GameServerInfo]` change; everything else can be identical.

| Server | ServerName | ServerCode | ServerType | GameServerPort (example) |
|---|---|---|---|---|
| Regular | Regular | 0 | 0 | 57900 |
| Market | Market | 12 | 3 | 57912 |
| Arca | Arca | 13 | 2 | 57913 |
| Siege | Siege | 14 | 1 | 57914 |
| Instance | Instance | 15 | 5 | 57915 |
| BattleCore | BattleCore | 480 | 4 | 57120 |

ServerType values: 0 normal, 1 castle siege, 2 Arca, 3 market, 4 BattleCore, 5 instance.

## Wiring them together

Three files must agree on the server codes, IPs and ports:

1. **Each `GameServer.ini`**: `ServerCode`, `ServerType`, `GameServerPort`.
2. **`IGCData\MapServerInfo.xml`**:
   - one `<Server Code IP Port>` line per GameServer. The IP is the one the **client** connects to: a map move sends it to the client, so use the public or LAN address, not 127.0.0.1, when players are on other machines.
   - the map routing lines, for example `<Server Code="0" MoveAble="0" MapNumber="79" DestServerCode="12"/>` sends players entering map 79 from Regular to Market.
3. **ConnectServer `ServerList.xml`**: one `<Server Code Name IP Port Visible>` line per GameServer. Regular is `Visible="1"`; Siege, Market and Instance are usually `Visible="0"` (players reach them through map moves, not the server list).

## Start order

1. DataServer, then wait until it is connected to SQL Server.
2. ConnectServer.
3. The GameServers, in any order.

Close the GameServers before the DataServer. If the DataServer freezes, restart all servers.

## Port clash on Windows

Windows hands out outgoing ports from its dynamic range (49152-65535 by default). If a server port such as 57900 is in that range, another program (often the DataServer's own SQL connection) can take it first, and the GameServer fails with a bind error ("server cannot be launched twice"). Either use ports below 49152, or move the dynamic range above your ports (administrator prompt):

```
netsh int ipv4 set dynamicport tcp start=60000 num=5536
netsh int ipv6 set dynamicport tcp start=60000 num=5536
```

Undo with `start=49152 num=16384`. Do not use `excludedportrange` for this: it also blocks your own servers from binding those ports.
