# Releasing

Releases are built and published by the [Release workflow](../.github/workflows/release.yml) when a version tag is pushed. Nothing is uploaded by hand.

## Versioning

Veyron follows [Semantic Versioning](https://semver.org). While the version is below 1.0, a minor bump (0.5.0) adds features and a patch bump (0.4.2) only fixes things.

## Steps

1. Make sure `main` is green in CI.
2. In `CHANGELOG.md`, rename `## [Unreleased]` to the new version and date, and add a fresh empty `## [Unreleased]` above it:

   ```md
   ## [Unreleased]

   ## [0.4.2] - 2026-12-24
   ```

   Update the link references at the bottom of the file:

   ```md
   [Unreleased]: https://github.com/itzdaimy/Veyron/compare/v0.4.2...HEAD
   [0.4.2]: https://github.com/itzdaimy/Veyron/compare/v0.4.1...v0.4.2
   ```

3. Set the same version in `CMakeLists.txt`:

   ```cmake
   project(Veyron VERSION 0.4.2 LANGUAGES CXX)
   ```

4. Preview the release notes:

   ```powershell
   .\scripts\release-notes.ps1
   ```

   This writes `bin/dist/release-notes.md` and fails if the changelog has no entry for the version.

5. Commit, then tag and push:

   ```powershell
   git tag -a v0.4.2 -m "Veyron 0.4.2"
   git push origin main v0.4.2
   ```

## What the workflow does

1. Checks that the tag matches the version in `CMakeLists.txt`. A mismatch stops the release.
2. Builds the Release configuration and runs every test.
3. Packages `Veyron-<version>-windows-x64.zip` with `Veyron.asi`, `INSTALL.md`, `CHANGELOG.md`, `LICENSE.txt` and `THIRD_PARTY_NOTICES.md`.
4. Writes release notes from the version's changelog section, install steps and SHA-256 hashes.
5. Publishes the GitHub release with the zip, a loose `Veyron.asi` for quick updates, `SHA256SUMS.txt` and `update.json`.
6. Updates [Veyron on GTA 6 Mods](https://gta6mods.site/mod/1) with the same zip, the version and its changes.

Veyron 0.6.1 and later get their updates from GTA 6 Mods, so players are offered a release once the last job is done. Versions 0.4.4 to 0.6.0 still update through `update.json` and the loose `Veyron.asi` on GitHub, so keep shipping both. `update.json` holds the version, the SHA-256 of the loose `Veyron.asi`, and the VISE ABI and game build from `VEYRON_VISE_ABI_MAJOR`, `VEYRON_VISE_ABI_MINOR` and `VEYRON_GAME_BUILD` in `CMakeLists.txt`. Change those values in `CMakeLists.txt` when Veyron moves to a new VISE ABI or game build.

GTA 6 Mods only knows the game build, from `game-version` in `.gta6mods/mod.yml`. Packaging stops when it differs from `VEYRON_GAME_BUILD`. The site does not know the VISE ABI: when a release needs a newer VISE, say so at the top of the changelog, because players on an older VISE are offered it too.

## GTA 6 Mods

The last job uses the site's [publish action](https://github.com/gta6mods-site/publish) and needs no key. The repository has to be linked once under **Publish from GitHub** on the mod's edit page.

The texts on the mod page come from the `.gta6mods` folder and replace what is on the site with every release, so edit them here:

| File | What it holds |
| --- | --- |
| `mod.yml` | The mod number on the site and the game build |
| `description.md` | The description. Images and links need a full `https` address. |
| `install.md` | The installation guide |

The screenshots in the gallery are managed on the site. If only this job fails, the GitHub release is already out. Fix the cause and choose **Re-run failed jobs**.

## Fixing a failed release

If a step fails before publishing, fix the problem on `main`, then move the tag to the fixed commit:

```powershell
git tag -fa v0.4.2 -m "Veyron 0.4.2"
git push origin v0.4.2 --force
```

Only do this if the release was never published. To rebuild a release that already exists, delete the release on GitHub (keep the tag), then run the Release workflow from the Actions tab with the tag as input.
