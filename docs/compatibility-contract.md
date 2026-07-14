# Compatibility Contract

This document defines the public behavior that must remain stable during the Z-Filter v2 cleanup. The executable contract in `Tests/ContractTests.cpp` is authoritative and must pass before changes merge.

## Plugin identities

| Variant | Product | Variant ID | Plugin code | Window |
| --- | --- | --- | --- | --- |
| Main | `Z-Filter2` | `main` | `ZF21` | 1200 x 344 |
| Mini | `Z-FilterMini2` | `mini` | `ZF2M` | 723 x 342 |
| XL | `Z-FilterXL2` | `xl` | `ZF2X` | 1200 x 450 |

The manufacturer is `SleepingSword` and the manufacturer code is `ZFlt`. Product names and plugin codes must not change in a refactor release.

## Parameter rules

The following are compatibility-sensitive:

- parameter ID and version hint;
- parameter order exposed to the host;
- parameter type, range, interval, and default;
- choice count and choice order;
- normalized automation mapping;
- state-tree root and property names.

Adding values to an `AudioParameterChoice` preserves APVTS state indices but changes its normalized host mapping. Main expanded `filterTypeA` and `filterTypeB` from four to sixteen values in v2.1.0. Static saved states remain index-compatible, but automation written by a v2.0 host may select a different v2.1 model. Do not change these choices again until a DAW automation migration strategy is implemented and tested.

## State rules

State uses the `Parameters` value tree. Saved state includes:

- `pluginVersion`;
- `variantId`;
- `variantDisplayName`;
- `variantBundleName`;
- `variantPluginCode`;
- `variantAssetSet`.

Fixtures under `Tests/Fixtures/State` lock representative v2.0.0 states. A state loaded from an older version must restore known parameters and must acquire current version metadata when it is saved again.

## DSP parity rules

Mechanical refactors must preserve a recognized deterministic Windows regression fingerprint for each variant. The test renders all filter models plus representative routing, morph, smoothing, modulation, EQ, analog, bypass, and Z-Output paths. Main and XL have separate exact baselines for the local Windows desktop and GitHub-hosted MSVC environments because their transcendental-heavy paths produce machine-dependent low-order float bits; unrecognized fingerprints still fail.

An intentional sound change requires all of the following:

1. a changelog entry explaining the audible difference;
2. updated regression expectations in a dedicated commit;
3. manual listening and DAW validation;
4. an appropriate release-version change.

## Release gates

Every pull request must:

1. build all enabled VST3 and Standalone targets;
2. pass CTest contract, legacy-state, DSP-fingerprint, and finite-output checks;
3. pass pluginval at strictness level 5;
4. verify embedded product names and versions;
5. package immutable versioned artifacts successfully.
