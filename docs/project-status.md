# Project status

Audit date: 2026-07-14

Z-Filter v2 is buildable and its last released source, v2.1.1, is now the canonical `main` branch of `sleepingsw0rd/Z-Filter-v2`. The repository builds three side-by-side Windows products from one CMake project: Z-Filter2, Z-FilterMini2, and Z-FilterXL2.

## Health snapshot

- The v2.1.1 release and repaired `main` CI baseline pass on GitHub Actions.
- Deterministic tests now lock plugin identities, parameter order and metadata, saved-state migration, and recognized exact Windows DSP fingerprints for every filter model and routing family.
- pluginval strictness level 5 covers editor construction, processing, automation, state, and bus layouts for all three VST3 bundles.
- Release tooling checks both VST3 and Standalone metadata and packages both formats.
- Shared UI and DSP support code has begun replacing exact copies while fingerprints protect behavior.

## Known gaps

- CI and packaged releases currently target Windows only. The runner is pinned to Windows Server 2022/Visual Studio 2022 so compiler-image drift cannot silently change DSP output or release binaries.
- Visual behavior and real DAW workflows still require manual testing; there is no screenshot or host-integration regression suite.
- The large variant-specific stereo DSP routines remain intentionally conservative. Their host boundary and parameter capture are separated, but filter-algorithm extraction should continue only behind exact regression tests.
- The project itself does not yet declare a license. Airwindows-derived DSP notices are documented in `THIRD_PARTY_NOTICES.md`, but the maintainer must choose the license for Z-Filter's original code and assets.
- Linux and macOS build support, signing, notarization, and installer packaging have not been established.

## Safe next refactors

1. Add DAW smoke-test notes for Ableton Live, REAPER, and at least one additional VST3 host.
2. Extract coefficient and cascade helpers one model family at a time, rejecting any unintended DSP fingerprint change.
3. Replace remaining editor layout duplication with shared components while preserving fixed dimensions and pixel coordinates.
4. Add macOS and Linux build jobs before claiming those platforms as supported.
5. Decide and publish the project license before accepting substantial outside contributions.
