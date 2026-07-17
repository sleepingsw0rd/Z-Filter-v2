# Z-Filter v2

Z-Filter v2 is a single-repo JUCE build that ships three plugin variants from one codebase:

- `Z-Filter2`: the primary Main variant
- `Z-FilterMini2`: the compact single-filter variant
- `Z-FilterXL2`: the expanded dual-filter variant

The old `sleepingsw0rd/Z-Filter` repo remains the v1/prototype reference. v2 releases live in this repo and are published through GitHub Releases, not branch-tracked binaries.

## Variants

| Variant | Screenshot | Notes |
| --- | --- | --- |
| `Z-FilterMini2` | ![Mini](GUI/screenshot-mini.png) | Four classic filters, compact UI |
| `Z-Filter2` | ![Main](GUI/Screenshot-main.png) | Classic, EQ Morph, and analog filters with A/B morph, LFO, and envelope modulation |
| `Z-FilterXL2` | ![XL](GUI/Screenshot-XL.png) | Dual filters, serial/parallel routing, dual LFOs, and dedicated morph LFO |

## Downloads

- [Latest release](https://github.com/sleepingsw0rd/Z-Filter-v2/releases/latest)
- [Old v1/prototype repo](https://github.com/sleepingsw0rd/Z-Filter)

Each release publishes immutable versioned assets:

- `Z-Filter2-x.y.z-win-vst3.zip`
- `Z-FilterMini2-x.y.z-win-vst3.zip`
- `Z-FilterXL2-x.y.z-win-vst3.zip`
- `Z-Filter2-x.y.z-win-standalone.zip`
- `Z-FilterMini2-x.y.z-win-standalone.zip`
- `Z-FilterXL2-x.y.z-win-standalone.zip`

## Build

Requirements:

- CMake 3.22+
- Visual Studio 2022 or another C++17-capable toolchain
- JUCE 7.0.12 (fetched automatically by CMake)

Build all variants:

```powershell
cmake -B build -S .
cmake --build build --config Release -- /m:1
```

Build a subset:

```powershell
cmake -B build -S . -DZFILTER_BUILD_MINI=OFF
cmake --build build --config Release -- /m:1
```

Outputs:

- `build/ZFilter2_artefacts/Release/VST3/Z-Filter2.vst3`
- `build/ZFilterMini2_artefacts/Release/VST3/Z-FilterMini2.vst3`
- `build/ZFilterXL2_artefacts/Release/VST3/Z-FilterXL2.vst3`

Standalone executables are built under each target's `Release/Standalone` directory and are included by the current release workflow.

## Validation

The repository locks the public parameter/state contract and deterministic DSP output for all three variants:

```powershell
ctest --test-dir build -C Release --output-on-failure
$pluginval = ./scripts/Get-Pluginval.ps1
./scripts/Run-Pluginval.ps1 -PluginvalPath $pluginval -BuildDir build -StrictnessLevel 5
```

See [docs/compatibility-contract.md](docs/compatibility-contract.md) before changing parameters, state serialization, filter ordering, or DSP arithmetic.
See [docs/project-status.md](docs/project-status.md) for the dated recovery audit and remaining gaps.

## Versioning

- `VERSION` is the single source of truth for the repo release version.
- All three variants share the same release tag, for example `v2.0.0`.
- Variant identity comes from distinct product names and plugin codes: `ZF21`, `ZF2M`, and `ZF2X`.
- State serialization includes version and variant metadata so saved projects remain identifiable.

## Development Model

- Default branch: `main`
- No long-lived variant branches
- Shared work lands once and is consumed by all three variants in one build
- Release binaries are never committed to the repo

The old `v2-repo` branch is retained temporarily as the source of the v2.1.1 release and should be removed after the resurrection work is merged and verified on `main`.

Legacy tags preserved before the reorg:

- `legacy-main-1.0.0`
- `legacy-mini-1.0.0`
- `legacy-xl-2.0.0-prototype`

## Release Process

See [docs/release-process.md](docs/release-process.md).

## Licensing

Airwindows-derived DSP retains its upstream MIT notice; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The Z-Filter project's own license has not yet been declared.

Development and validation guidance is in [CONTRIBUTING.md](CONTRIBUTING.md).
