# StarfieldSymbolProbe

Experimental SFSE/CommonLibSF plugin for collecting runtime evidence that helps
name and type functions in Starfield.exe 1.16.244.

## Current milestone

- Version-aware JSONL evidence recorder.
- Optional hook for Address Library ID 173851, the `GetSpaceship` console/script
  handler studied in Ghidra.
- Captures RCX/RDX/R8/R9, return address, and 32-byte before/after snapshots.
- Validates the exact 1.16.244 prologue supplied from Ghidra before patching.
- Hook is disabled by default.

This build does **not** yet decode FormIDs from the internal reference wrapper,
scan the console registration table, or enumerate RTTI/vtables. Those are the
next milestones. It also does not call handlers directly; it only observes the
normal console path.

## Prerequisites

- Starfield 1.16.244.0.
- Matching SFSE runtime and Address Library.
- Visual Studio 2022 C++ tools.
- XMake 3.0+.
- CommonLibSF checked out next to this project as `../commonlibsf`.

CommonLibSF uses C++23 and its runtime still requires SFSE.

## Build

```powershell
xmake f -c -m releasedbg
xmake build -v
```

If the CommonLibSF checkout uses a different plugin rule/API than the one
expected by this project, the first build log is the source of truth. Do not
change relocations to make the build pass.

## Deploy

Copy from `dist/Data/SFSE/Plugins`:

- `StarfieldSymbolProbe.dll`
- `StarfieldSymbolProbe.pdb`
- `StarfieldSymbolProbe.ini`

## First safe run

Leave `bEnableGetSpaceshipProbe=false`. Start SFSE, load a save, quit, and inspect:

`Documents/My Games/Starfield/SFSE/Logs/StarfieldSymbolProbe.log`

Expected final line:

`StarfieldSymbolProbe loaded`

## GetSpaceship experiment

1. Back up the save and keep the PDB installed.
2. Set `bEnableGetSpaceshipProbe=true`.
3. Set a unique `sExperimentLabel`.
4. Start via SFSE and inspect the log. It must say that ID 173851 resolved and
   the prologue matched.
5. In the console select a known reference and run `refID.GetSpaceship` normally.
6. Quit cleanly.
7. Inspect `Data/SFSE/Plugins/StarfieldSymbolProbe/observations.jsonl`.

The plugin does not invent Form type information. The JSONL records raw evidence
for later correlation with MoreInformativeConsole-SF and Ghidra.

## Safety

- No hook is installed by default.
- Loaded module base is recorded; prologue and registration-slot pointer are checked.
- On prologue/registration mismatch the hook is skipped; with `bAbortOnRuntimeMismatch=true` load fails.
- Memory snapshots use `VirtualQuery` before copying.
- Maximum samples are bounded.
- Unknown handlers are not called directly.

## Known caveats

- The `SFSEPlugin_Version` declaration and XMake plugin rule follow the current
  CommonLibSF family of templates but have not been compiled in this sandbox.
  Build against your exact CommonLibSF checkout and use the compiler output to
  reconcile API differences.
- The current `GetSpaceship` handler type is intentionally provisional:
  `void(void*, void*, void*, void*)`.
- The prologue and registration-slot RVA are specific to Starfield 1.16.244.
- Installation replaces the verified registration-table handler pointer; it does not overwrite the function prologue.
