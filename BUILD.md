# Building

Everything builds from a fresh checkout. The third-party libraries (Boost, Crypto++, pugixml, Lua, LuaJIT, mpir, iniparser, GLee, MinHook, VLD) are in `src/Library`, mostly as prebuilt `.lib` files, so there is nothing else to download.

## Requirements

- Windows 10 or 11.
- **Visual Studio 2022** (any edition, Build Tools too) with the **Desktop development with C++** workload. It includes the v143 toolset the projects use.
- **Visual Studio 2026** works as well, but add the **MSVC v143 build tools (x64/x86)** component in the installer: the projects target v143, and VS 2026 only installs v145 by default.
- A **Windows 10/11 SDK** (part of the same workload).
- For `tools/ClientConfig`: the **.NET 10 SDK**.
- For the Python helpers in `tools/`: Python 3.

## Build

From a command prompt in the repository folder:

```
build.bat                         all five projects
build.bat gameserver              one project: gameserver, connectserver, dataserver, chatserver or clientdll
build.bat gameserver clientdll    several
```

`build-gameserver.bat`, `build-connectserver.bat`, `build-dataserver.bat`, `build-chatserver.bat` and `build-clientdll.bat` are shortcuts for one project each.

The script finds Visual Studio with `vswhere`, so it does not matter where it is installed. Opening the solutions in `src/` (`GameServer.sln`, `ConnectServer.sln`, `DataServer.sln`, `ChatServer.sln`, `IGC_DLL.sln`) and building in the IDE gives the same result.

| Project | Configuration | Output |
|---|---|---|
| GameServer | Debug x64 | `bin\IGC.GameServer.exe` |
| ConnectServer | Debug x64 | `bin\IGC.ConnectServer.exe` |
| DataServer | Release x64 | `bin\IGC.DataServer.exe` |
| ChatServer | Release x64 | `bin\IGC.ChatServer.exe` and a `ChatServer.ini` template |
| Client DLL | Release Win32 | `bin\client\IGC.dll` |

The servers are built as Debug because their Release configurations combine `/ZI` with `/GL` and do not link. The client DLL's build step also compiles LuaJIT from `src/Library/LuaJIT` (with PowerShell), so the first client build takes longer.

Copy the executables into your server folders and `IGC.dll` next to the client's `main.exe`.

## Troubleshooting

- **"Visual Studio with the C++ tools was not found"**: install the C++ workload, see Requirements.
- **MSB8020, "The build tools for v143 cannot be found"**: VS 2026 without the v143 component. Add it in the Visual Studio Installer (Individual components > "MSVC v143 - VS 2022 C++ x64/x86 build tools").
- **Cannot open include file `corecrt.h` or `stdio.h`**: no Windows SDK, or MSBuild picked a wrong Windows Kits folder. `build.bat` already points the Universal CRT at `C:\Program Files (x86)\Windows Kits\10` when that folder exists.
