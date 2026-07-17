# Contributing to Z-Filter v2

Thanks for helping revive Z-Filter. The three variants ship from one source tree, so compatibility across Main, Mini, and XL is part of every change.

## Development setup

Requirements:

- CMake 3.22 or newer
- A C++17 compiler
- Windows with MSVC for the currently supported release pipeline

Configure, build, and run the contract suite:

```powershell
cmake -B build -S .
cmake --build build --config Release -- /m:1
ctest --test-dir build -C Release --output-on-failure
```

JUCE 7.0.12 is fetched by CMake. To run the same plugin validation used in CI:

```powershell
$pluginval = ./scripts/Get-Pluginval.ps1 -OutputDir build/tools/pluginval
./scripts/Run-Pluginval.ps1 -PluginvalPath $pluginval -BuildDir build -StrictnessLevel 5
```

## Compatibility rules

Read [docs/compatibility-contract.md](docs/compatibility-contract.md) before changing parameters, plugin identity, saved state, or DSP. In particular:

- do not rename, reorder, or repurpose parameter IDs;
- do not change plugin manufacturer or plugin codes;
- do not update DSP fingerprints unless an intentional sound change is documented and reviewed;
- keep old state fixtures loading successfully;
- validate all three variants even when a change appears variant-specific.

## Pull requests

Keep commits focused and explain user-visible or sonic impact. Pull requests should include the contract test result and pluginval result. Audio changes should also describe manual DAW checks, including sample rates, automation, and preset/state recall.

The project license is not yet declared. Until the maintainer chooses one, do not add third-party code or assets without documenting their source and license in `THIRD_PARTY_NOTICES.md`.
