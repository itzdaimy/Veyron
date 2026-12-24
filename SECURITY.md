# Security policy

## Supported versions

Only the [latest release](https://github.com/itzdaimy/Veyron/releases/latest) receives fixes.

## Reporting a problem

Please do not report security problems in public issues. Use [private vulnerability reporting](https://github.com/itzdaimy/Veyron/security/advisories/new) instead, with:

- the Veyron version
- what an attacker could do
- the steps or file needed to reproduce it

Examples include a crafted `Veyron.ini` or `banner.png` that crashes the game or runs code, or a release file whose hash does not match `SHA256SUMS.txt`.

Once a fix is released, the report will be credited unless you prefer otherwise.

## Verifying downloads

Download Veyron only from this repository's [releases](https://github.com/itzdaimy/Veyron/releases) or from [GTA 6 Mods](https://gta6mods.site/mod/1), which gets the same files. The site adds a small `gta6mods.json` to the zip, so compare the hash of `Veyron.asi` instead of the zip when you download it there. The built-in updater only connects to gta6mods.site and checks the SHA-256 of every download. Each release is built by GitHub Actions from the tagged source and lists the SHA-256 hash of every file.
