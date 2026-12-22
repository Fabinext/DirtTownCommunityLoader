# Loader package reference

The loader reads `mods/<id>/` and ZIPs under `mods/` next to the executable. Prefer a ZIP containing `mods/<id>/mod.toml`. A bare manifest at ZIP root uses the ZIP stem as its ID. A folder takes priority over a ZIP for the same ID. Prefix the whole folder or ZIP with `_` or `.` to disable it.

## Manifest

Place root keys before the first table. All keys below are optional. A plain replacement needs only its paths and an empty `mod.toml`. The loader accepts a subset of TOML, including quoted strings, arrays, numbers, booleans and arrays of tables.

| Key | Meaning |
| --- | --- |
| `name = "My mod"`, `version = "1.0"` | Display text and release version |
| `enabled = false` | Skip this package |
| `loader = "4.0"` | Minimum loader version. Use this if you depend on v4 behavior, and only ask for what you need: `"4.0"` runs for the most players. This loader also accepts mods that ask for Dirt Town Mod Loader up to `4.1.x` |
| `game = ["3c3449b46d64"]` | Restrict to tested build IDs. Omit for portable mods |
| `needs = ["ui/card.jpg"]` | Files required inside your package, relative to the file root below |
| `requires = ["base_pack"]` | Other active loader folder IDs, case-insensitive. Missing or circular dependencies skip the dependent package |
| `events = ["tick"]` | Native [events](CODE_MODS.md) needed at startup |

For a game-native machine, use the game's [`[[requires]]` rows](OFFICIAL_MODS.md#native-dependencies) in the inner manifest. The loader's `requires` array refers only to loader folders.

A dependency orders packages. It cannot guarantee that a DLL initialized successfully. Official machines live in the game's own registry.

## Files and order

If `override/` exists it is the file root. Otherwise put game paths beside `mod.toml`. Keep documentation under `docs/`. The manifest, root README.txt or README.md, root DLLs and ZIPs, and `docs/`, `sites/`, `loader/`, `official/` are excluded from direct replacement. Legacy override, site and plugin folders can still load without a manifest.

Discovery starts in folder ID order and defers dependents until prerequisites are ready. Later packages win same-path conflicts, which appear in the log. Text edits then apply in load order to the winning file or the original game file. Use relative game paths with forward slashes.

```toml
[[site_edit]]
file = "machines/dirtbike.toml"
find = "mass = 190"
replace = "mass = 180"
```

Despite its historical name, `site_edit` works on text files generally. `find` must match exactly once. Omitting `replace` removes the matched text. Use `append` to add a block at the end. Use `spawner_display` on a machine replacement if an existing F10 entry needs a label. A mod whose trailers have their own control seat can list them with `[[spawner_trailer]]` (`trailer = "<id>"`, optional `combination = "<id>"` for a truck-and-trailer row to hide while that trailer is offered) so F10 shows them under Trailers. Generated files go in `mods/.cache/`.

## Plugins and settings

Keep each trusted 64-bit DLL beside the manifest. The loader skips `version.dll`. Declare events before tables. Each setting creates an entry in `mod_configs/<id>.ini`. Existing values survive upgrades.

```toml
[[setting]]
name = "say hello"
default = "Ctrl+H"
help = "Show a greeting in a site."
```

See [site layout](MAKING_MODS.md) for `sites/<site>/`. The reserved `official/` folder makes the package a [machine installer](OFFICIAL_MODS.md). Its outer DLLs, overrides and loader dependencies do not participate. Ship extra behavior separately.
