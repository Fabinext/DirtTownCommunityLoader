# Dirt Town Community Loader

A community-maintained mod loader for Dirt Town, based on the [Dirt Town Mod Loader](#credits) by veilednet (MIT License). It is not made or endorsed by veilednet. It stays a drop-in replacement: the same `version.dll`, `mods/` folder, `mod_configs/mod_loader.ini`, SDK API v5 and `loader = "x.y"` manifest field, so mods made for the Dirt Town Mod Loader keep working.

Updates: https://github.com/Fabinext/DirtTownCommunityLoader/releases

**4.0.12** for Windows x64 supports public `8bc760ee0dcf` (Steam 27535554), staging3 `6b14b4017d86` (Steam 27489676), public `25c710534b58` (Steam 27366926) and staging2 `3c3449b46d64` (Steam 27345207). The loader handles file replacements, text edits, packaged sites and native plugins. Check [game builds](docs/GAME_VERSIONS.md) for older versions and plugin compatibility.

**Making a machine?** Start with Dirt Town's [own mod format](docs/OFFICIAL_MODS.md). The game loads the machine, runs its standard Luau scripts and lists it at the station. Use the game's MODS page, Reload and Workshop for native content. None of those features requires this DLL.

| What you're doing | What to use |
| --- | --- |
| Adding a vehicle, implement, cab script or other supported machine feature | The game's tools and MODS folder |
| Replacing a picture, editing a stock machine or combining prop entries | [Data mod](docs/QUICKSTART.md) |
| Shipping a site with its assets | [Site package](docs/MAKING_MODS.md) |
| Adding in-game behavior that needs native events | [Plugin SDK](docs/CODE_MODS.md) on a supported build |
| Opening a machine menu anywhere | Optional F10 spawner |
| Accessing the world from a trusted script | Optional [extended Luau](docs/LUAU.md) |
| Inspecting a site or rebuilding a plugin while testing | [Modder mode](docs/MODDER_MODE.md) |

## Players

Use the **player ZIP**. Close the game, back up your profiles and existing loader, then copy only `version.dll` next to `dirttown.exe`. Put trusted loader mods in `mods/` beside the executable and restart. Use one ZIP or one folder per mod. Prefix it with `_` to disable it.

Read [installation and rollback](INSTALL.txt) before upgrading. The first launch creates `mod_configs/mod_loader.ini`. F10, extended Luau and developer tools default to off. Existing settings are preserved. [Changes from v3](docs/COMPATIBILITY.md) and [troubleshooting](docs/TROUBLESHOOTING.md) cover older packs.

## Authors

Unpack the **SDK ZIP** in a work folder. [Choose a format](docs/README.md), try an example, then ship only your own mod. Leave the DLL and player settings out of your release. SDK API v5 is unchanged.

## Building the loader from source

Use the repository checkout, Visual Studio with Desktop development with C++ (x64) and Python 3.11+. From the repository root run

```bat
build.bat
tests\run.bat
python -B tools\package.py
```

The build stays under `build/v4/`. Packaging writes separate player and SDK ZIPs to `build/v4/release/`. See [runtime and test notes](docs/HOW_IT_WORKS.md) for additional local checks.

## Credits

The Dirt Town Community Loader is based on the Dirt Town Mod Loader by veilednet (keemm4), released under the MIT License. Its full history is kept in this repository. Copyright (c) 2026 veilednet; changes since 4.0.6 copyright (c) 2026 Fabinext, also MIT. Dear ImGui is by Omar Cornut (MIT License).

[License](LICENSE)
