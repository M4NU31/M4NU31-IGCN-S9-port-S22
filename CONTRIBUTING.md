# Contributing

Bug fixes and improvements are welcome. Open an issue first for anything large.

## Before reporting a bug

Many "bugs" are settings. Check first whether the behavior comes from the server's configuration (`IGCData/*.ini`, `*.xml`, the database) or the client data. If a setting already controls it, the fix is a config change, not a code change. Say in the issue which files and values you checked.

A useful report has:

- what you did, what happened and what you expected;
- which server (GameServer, DataServer, ConnectServer) or the client DLL;
- the relevant log lines and settings.

## Code changes

- **Settings over hardcoding.** Anything a server owner may want to change (rates, limits, names, IDs, texts, on/off switches) goes in a config file with a sensible default, not in the code. Document new settings next to where they are read and in the config file's comments.
- **No branding.** No server names, IPs, Discord IDs or other values of one particular server in the code or the defaults.
- Keep the existing style and line endings (CRLF for the C++ sources and `.bat` files).
- Make sure `build.bat` still builds all four projects (see [BUILD.md](BUILD.md)).
- Add a line to [CHANGELOG.md](CHANGELOG.md) under **Unreleased**: what was wrong, the cause, and any new setting.
- Explain in the pull request what changed and how you tested it in game.

## Terms

Your contributions to `src/` are shared under the same terms as the rest of `src/` (see [NOTICE.md](NOTICE.md)). Contributions to the files listed in [LICENSE](LICENSE) are under the MIT License.
