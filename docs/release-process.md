# Release Process

1. Update `VERSION`.
2. Update [CHANGELOG.md](../CHANGELOG.md).
3. Build locally:

   ```powershell
   cmake -B build -S .
   cmake --build build --config Release -- /m:1
   ```

4. Run regression and plugin validation:

   ```powershell
   ctest --test-dir build -C Release --output-on-failure
   $pluginval = ./scripts/Get-Pluginval.ps1
   ./scripts/Run-Pluginval.ps1 -PluginvalPath $pluginval -BuildDir build -StrictnessLevel 5
   ```

5. Verify metadata and package names locally if needed:

   ```powershell
   ./scripts/Assert-ReleaseMetadata.ps1 -BuildDir build
   ./scripts/Package-ReleaseArtifacts.ps1 -BuildDir build -OutputDir dist
   ```

6. Commit the release changes.
7. Create and push a tag named `vX.Y.Z` from a commit already verified on `main`.
8. Let GitHub Actions build, test, validate, package, checksum, and publish the release.

CI and release jobs are pinned to the `windows-2022` runner because exact DSP fingerprints and distributable binaries must use the same MSVC generation as the v2.1.1 baseline.

Rules:

- Do not commit built `.vst3` files.
- All three variants ship under the same tag.
- If the tag does not match `VERSION`, the release workflow must fail.
- Do not update DSP fingerprints in the same commit as an unexplained implementation change.
