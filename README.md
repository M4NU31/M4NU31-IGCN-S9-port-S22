# IGCN S9 port S22

Sources of a MU Online server suite (Season 9 based) ported to the Season 22 protocol, plus the client DLL (`IGC.dll`) that goes with it.

| Folder | What |
|---|---|
| `src/GameServer` | GameServer (x64) |
| `src/DataServer` | DataServer (x64, SQL Server through ODBC) |
| `src/ConnectServer` | ConnectServer (x64) |
| `src/ChatServer` | ChatServer for the friend chat rooms (x64, new; protocol reference: OpenMU, MIT) |
| `src/ClientDLL` | `IGC.dll`, loaded by the Season 22 client (Win32) |
| `src/Library` | Third-party libraries, see [THIRD_PARTY.md](THIRD_PARTY.md) |

The game client and server data files are not in this repository.

## Build

Visual Studio 2022 or newer with the C++ workload, then:

```
build.bat
```

Details and troubleshooting in [BUILD.md](BUILD.md).

## Running

A full server is the DataServer, the ConnectServer, the ChatServer and four GameServers (Regular, Siege, Market, Instance), all built from this repository. Siege, Market and Instance are the same `IGC.GameServer.exe` with a different `GameServer.ini`. See [SERVERS.md](SERVERS.md).

Which IP goes where, for players on other machines: [SERVERS.md, IP addresses](SERVERS.md#ip-addresses).

## Changes

Everything fixed or added compared with the original suite is in [CHANGELOG.md](CHANGELOG.md).

## Community

Questions, bug reports and news: [Discord](https://discord.sephirotcore.com).

A ready-to-run build for testers, with the game client and the client editor, is in [IGCN-S9-port-S22-Compiled](https://github.com/M4NU31/IGCN-S9-port-S22-Compiled).

## Contributing

Fixes are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) first: check whether a problem is a configuration issue before treating it as a bug, and keep new behavior configurable instead of hardcoded.

## Legal

Unofficial project, not affiliated with Webzen or IGCN. See [NOTICE.md](NOTICE.md) for what is and isn't licensed, and [LICENSE](LICENSE) for the MIT terms of the project's own tools.
