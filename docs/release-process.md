# Release Process

1. Update `VERSION`.
2. Update [CHANGELOG.md](../CHANGELOG.md).
3. Build locally:

   ```powershell
   cmake -B build -S .
   cmake --build build --config Release -- /m:1
   ```

4. Verify metadata and package names locally if needed:

   ```powershell
   ./scripts/Assert-ReleaseMetadata.ps1 -BuildDir build
   ./scripts/Package-VST3Artifacts.ps1 -BuildDir build -OutputDir dist
   ```

5. Commit the release changes.
6. Create and push a tag named `vX.Y.Z`.
7. Let GitHub Actions build, verify, package, checksum, and publish the release.

Rules:

- Do not commit built `.vst3` files.
- All three variants ship under the same tag.
- If the tag does not match `VERSION`, the release workflow must fail.
