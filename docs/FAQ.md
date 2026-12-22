# Common questions

**Can my vehicle work without the loader?** Yes, if it only uses [the game's format](OFFICIAL_MODS.md). Test it directly through the MODS page.

**Do players need the SDK?** No. The player ZIP contains the runtime. Authors can use the offline tools separately.

**How do I get a machine out of my save for good?** Open F10 in the site and pick the tab **In this save**. Delete the entry, then let the game save. Entries under *Mod missing or off* are what the game keeps in case the mod comes back, so only delete them when you are done with that mod. Your depot is shared by all maps, so a map that still has the machine can put its name back. Only the host can do this in a session. Keep a copy of a save you care about.

**A mod says it needs loader 4.1, but I have the newest Community Loader.** Update to 4.0.12 or later. The Community Loader and the Dirt Town Mod Loader count their versions separately, so 4.0.12 here is not older than 4.1 there. Mods made for the Dirt Town Mod Loader up to 4.1.x run on this one.

**Can I keep F10 without developer mode?** Yes. Set `spawner = true` and restart. It also works independently of extended Luau.

**Does removing the DLL undo copies in profiles?** Copies can remain. Follow the [rollback instructions](../INSTALL.txt).

**What changed for an existing setup?** See the [3.x migration table](COMPATIBILITY.md) and [troubleshooting](TROUBLESHOOTING.md).
