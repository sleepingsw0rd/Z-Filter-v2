# AGENTS.md

## Repository overview

Z-Filter v2 is a JUCE 7.0.12/C++17 audio-plugin family built from one repository. Three side-by-side products share build, release, state, UI, and DSP infrastructure while retaining variant-specific processors and editors.

| Variant | Product | Plugin code | Current role |
| --- | --- | --- | --- |
| Main | `Z-Filter2` | `ZF21` | Primary experimental filter with classic, EQ Morph, and analog models |
| Mini | `Z-FilterMini2` | `ZF2M` | Compact classic single-filter version |
| XL | `Z-FilterXL2` | `ZF2X` | Expanded dual-filter, dual-LFO, routing, and morph version |

The active repository is `sleepingsw0rd/Z-Filter-v2`. The old `sleepingsw0rd/Z-Filter` repository is a legacy v1/prototype reference. Development happens on `main`; legacy variant branches are not part of the v2 development model.

## Build and validation

```powershell
cmake -B build -S .
cmake --build build --config Release -- /m:1
ctest --test-dir build -C Release --output-on-failure
$pluginval = ./scripts/Get-Pluginval.ps1
./scripts/Run-Pluginval.ps1 -PluginvalPath $pluginval -BuildDir build -StrictnessLevel 5
./scripts/Assert-ReleaseMetadata.ps1 -BuildDir build -Version 2.1.1
```

Use the version returned by `./scripts/Get-Version.ps1` instead of hard-coding it in automation.

Build outputs:

- `build/ZFilter2_artefacts/Release/VST3/Z-Filter2.vst3`
- `build/ZFilterMini2_artefacts/Release/VST3/Z-FilterMini2.vst3`
- `build/ZFilterXL2_artefacts/Release/VST3/Z-FilterXL2.vst3`
- corresponding Standalone executables under each target's `Release/Standalone` directory

## Source layout

| Path | Role |
| --- | --- |
| `Source/Variants/Main/` | Main processor and editor |
| `Source/Variants/Mini/` | Mini processor and editor |
| `Source/Variants/XL/` | XL processor and editor |
| `Source/Shared/` | Variant metadata, state, UI primitives, and reusable DSP |
| `Source/EQMorph/` | EQ Morph preset schema, coefficient/runtime, and staging code |
| `Source/AirwindowsReference/` | Reference-only Airwindows material; not compiled |
| `Tests/` | Parameter/state contract and deterministic DSP regression tests |
| `cmake/` | Shared target, version, and test functions |
| `scripts/` | Release metadata, packaging, and plugin validation scripts |

## Current feature matrix

### Mini

- Four classic models: Lowpass, Highpass, Bandpass, Notch
- Single filter with poles, input, output, mix, bypass, and frequency smoothing
- Eight parameters
- Four cascaded biquad stages

### Main

- Four classic models, eight authored EQ Morph slots, and four analog SVF models
- Independent A/B enable and selection
- A/B morph or serial processing when both paths are enabled
- Shared cutoff, classic resonance, independent EQ Q controls
- Single LFO targeting cutoff, morph, or both
- Envelope follower with Peak, RMS, Punch, and Trigger modes
- Morph smoothing modes, frequency smoothing, Z-Output, wet/dry, and bypass
- Twenty-eight parameters

### XL

- Four classic models plus eight EQ Morph combinations
- Dual filters with independent poles and enable states
- Serial/parallel routing
- Dual cutoff LFOs, LFO linking, and dedicated morph LFO
- Morph smoothing modes, frequency smoothing, Z-Output, wet/dry, and bypass
- Twenty-eight parameters

## Compatibility rules

Read `docs/compatibility-contract.md` before changing processor parameters, state, filter ordering, or DSP. In particular:

- Do not rename or reorder existing parameters.
- Do not change plugin or manufacturer codes.
- Do not alter parameter ranges, defaults, choice ordering, or version hints in a refactor.
- Do not update deterministic DSP fingerprints merely to make tests pass.
- A deliberate sound change requires a dedicated changelog entry, listening validation, and a separately reviewed expectation update.
- Main's v2.0 four-choice filter automation may not map safely to the expanded v2.1 choice range; do not change that range again without a migration design.

## DSP conventions

- Float I/O with double-precision internal processing
- Transposed Direct Form II for classic biquads
- Airwindows array indexing and TPDF dither behavior remain compatibility-sensitive
- Parameter values are read from APVTS and interpolated within blocks
- `freqSmooth` performs per-sample coefficient recalculation
- Preserve clipping, trim, routing, opamp, wet/dry, and dither order
- Audio-thread code must not allocate, lock, perform file I/O, or construct strings

## Editing strategy

- Keep Mini, Main, and XL orchestration separate while extracting shared primitives.
- Prefer small mechanical commits that pass the DSP fingerprints.
- Extract helpers without changing arithmetic expression ordering.
- Keep fixed pixel layouts until screenshot regression coverage exists.
- Preserve unrelated user changes in a dirty worktree.
- Use `apply_patch` for source edits and non-interactive git commands.

## Release rules

- `VERSION` is the single version source.
- Release tags use `vX.Y.Z` and must match `VERSION`.
- GitHub Actions must build, run CTest, run pluginval, verify metadata, package assets, and generate checksums.
- Do not commit build outputs or release binaries.
- Update `CHANGELOG.md` before tagging.
- The project-level license is not yet declared; do not describe the project itself as MIT merely because the Airwindows-derived code is MIT licensed.
