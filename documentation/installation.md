# Installing Veyron

Veyron is a single plugin file, `Veyron.asi`, loaded by VISE. It only works in offline story mode.

## Requirements

| | Supported |
| --- | --- |
| System | Windows 10 or 11, x64 |
| Game | GTA VI 1.0.2.1 |
| Plugin host | VISE with ABI 1.10 or newer and the overlay enabled |
| Tested runners | Vodka, Tequila |
| Input | Keyboard, DualSense, DualSense Edge, SDL3 and XInput controllers |

Veyron checks the game build when it loads. On any other build it stays inactive and writes `Veyron: expected GTA VI build 1.0.2.1` to `vise.log`.

F3 opens the menu, so make sure nothing else in your setup uses F3. You can pick another key with [`menu_key`](https://github.com/itzdaimy/Veyron/blob/main/documentation/configuration.md#menu-key) in `Veyron.ini`.

## Install

1. Download `Veyron-<version>-windows-x64.zip` from the [latest release](https://github.com/itzdaimy/Veyron/releases/latest).
2. Close the game.
3. Extract the zip and copy `Veyron.asi` into the `plugins` folder that VISE loads plugins from. That is the folder that already holds other `.asi` plugins such as `vise-menu.asi`.
4. Start the game and load story mode.
5. Press **F3**. The menu opens in the top-left corner.

`vise.log` should contain a line like `Veyron: ready, v0.4.1, ABI 1.10, GTA VI 1.0.2.1, closed (F3)`, with your own key if you changed it.

### Check the download

Each release lists SHA-256 hashes in its notes and in `SHA256SUMS.txt`. In PowerShell:

```powershell
Get-FileHash .\Veyron-0.4.1-windows-x64.zip -Algorithm SHA256
```

The hash must match the one in the release.

## Files Veyron uses

| File | Purpose |
| --- | --- |
| `plugins/Veyron.asi` | The plugin |
| `plugins/Veyron.ini` | Your settings and saved toggles, written the first time the game starts with Veyron |
| `plugins/Veyron/profiles` | Your profiles, see [configuration](https://github.com/itzdaimy/Veyron/blob/main/documentation/configuration.md#profiles) |
| `plugins/Veyron/banner.png` | Optional header image, see [configuration](https://github.com/itzdaimy/Veyron/blob/main/documentation/configuration.md#header-image) |
| `gta6mods/1/` | Next to `plugins`. A download in progress, and the previous `Veyron.asi` in `backup` |

Veyron writes nothing else to disk.

## Update

Veyron can update itself. Once per session it asks [GTA 6 Mods](https://gta6mods.site/mod/1) for the latest version, and the next time you press F3 it offers the update. Choose Update now and restart the game when it says it is installed. See [usage](https://github.com/itzdaimy/Veyron/blob/main/documentation/usage.md#updates).

To update by hand, close the game and replace `plugins/Veyron.asi` with the new file. Keep `Veyron.ini`: newer versions read settings files from older versions.

To go back after an update, close the game and copy `Veyron.asi` from `gta6mods/1/backup/<version>/plugins` over `plugins/Veyron.asi`. Versions up to 0.6.0 kept it in `plugins/Veyron/backup`.

## Remove

Close the game and delete `plugins/Veyron.asi`. To remove everything, also delete `plugins/Veyron.ini` and the `plugins/Veyron` and `gta6mods/1` folders.

## Next steps

- [Using the menu](https://github.com/itzdaimy/Veyron/blob/main/documentation/usage.md)
- [Configuration](https://github.com/itzdaimy/Veyron/blob/main/documentation/configuration.md)
- [Troubleshooting](https://github.com/itzdaimy/Veyron/blob/main/documentation/troubleshooting.md)
