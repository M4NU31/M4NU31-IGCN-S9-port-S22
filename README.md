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
| `tools/SephirotCoreClientEditor` | Desktop editor for client files: connection, Discord, config.ini, cash shop (client + server), XML `.bmd` ([README](tools/SephirotCoreClientEditor/README.md)) |
| `tools/ClientConfig` | Windows tool to edit the client's window title and Discord Rich Presence (`Data\Local\ServerInfo.bmd`) |
| `tools/bmdxml.py` | Decodes and encodes the client's XML `.bmd` files |
| `tools/muerror_decode.py` | Decodes the client's `MuError.log` |

The game client and server data files are not in this repository.

## Build

Visual Studio 2022 or newer with the C++ workload, then:

```
build.bat
```

Details and troubleshooting in [BUILD.md](BUILD.md).

## Running

A full server is the DataServer, the ConnectServer, the ChatServer and four GameServers (Regular, Siege, Market, Instance), all built from this repository. Siege, Market and Instance are the same `IGC.GameServer.exe` with a different `GameServer.ini`. See [SERVERS.md](SERVERS.md).

## Changes

Everything fixed or added compared with the original suite is in [CHANGELOG.md](CHANGELOG.md).

## Contributing

Fixes are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) first: check whether a problem is a configuration issue before treating it as a bug, and keep new behavior configurable instead of hardcoded.

## Legal

Unofficial project, not affiliated with Webzen or IGCN. See [NOTICE.md](NOTICE.md) for what is and isn't licensed, and [LICENSE](LICENSE) for the MIT terms of the project's own tools.
