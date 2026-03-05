# Z-Filter v2

Z-Filter v2 is a single-repo JUCE build that ships three plugin variants from one codebase:

- `Z-Filter2`: the primary Main variant
- `Z-FilterMini2`: the compact single-filter variant
- `Z-FilterXL2`: the expanded dual-filter variant

The old `sleepingsw0rd/Z-Filter` repo remains the v1/prototype reference. v2 releases live in this repo and are published through GitHub Releases, not branch-tracked binaries.

## Variants

| Variant | Screenshot | Notes |
| --- | --- | --- |
| `Z-FilterMini2` | ![Mini](GUI/screenshot-mini.png) | Single filter, compact UI |
| `Z-Filter2` | ![Main](GUI/Screenshot-main.png) | Primary Main variant, shared baseline for new work |
| `Z-FilterXL2` | ![XL](GUI/Screenshot-XL.png) | Dual filter, morph, expanded UI |

## Downloads

- Latest release: `https://github.com/sleepingsw0rd/Z-Filter-v2/releases/latest`
- Old v1/prototype repo: `https://github.com/sleepingsw0rd/Z-Filter`

Each release publishes immutable versioned assets:

- `Z-Filter2-x.y.z-win-vst3.zip`
- `Z-FilterMini2-x.y.z-win-vst3.zip`
- `Z-FilterXL2-x.y.z-win-vst3.zip`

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

Legacy tags preserved before the reorg:

- `legacy-main-1.0.0`
- `legacy-mini-1.0.0`
- `legacy-xl-2.0.0-prototype`

## Release Process

See [docs/release-process.md](docs/release-process.md).
