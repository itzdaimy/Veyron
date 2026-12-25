# Building from source

## Requirements

- Windows 10 or 11, x64
- Visual Studio 2022 or newer with the **Desktop development with C++** workload and a Windows SDK
- CMake 3.24 or newer
- Internet access on the first configure, to download the VISE SDK

## Build

From the repository root:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The plugin is written to `build/Release/Veyron.asi`. Veyron only builds for Windows x64, and configuring for anything else stops with an error.

### VISE SDK

CMake downloads the [VISE 0.9.10 Developer SDK](https://github.com/letilav0/VISE/releases/tag/v0.9.10) and checks it against a pinned SHA-256. After the SDK pin changes, reconfigure an existing build with `cmake -S . -B build -A x64 -U VISE_SDK_ARCHIVE` to clear the old cached URL or path.

To configure without internet access, download the Developer SDK archive once and point CMake at it.

```powershell
cmake -S . -B build -A x64 "-DVISE_SDK_ARCHIVE=C:/path/to/VISE-Developer-SDK-0.9.10-windows-x64.zip"
```

The archive must match the pinned hash.

### GTA 6 Mods SDK

The updater uses the [GTA 6 Mods update SDK](https://github.com/gta6mods-site/sdk). CMake fetches it with Git, pinned to a commit in `CMakeLists.txt`. To build without internet access, point CMake at a copy with `-DFETCHCONTENT_SOURCE_DIR_GTA6MODS=C:/path/to/sdk`.

`update_live` asks the real site what a given version would be offered, without installing anything:

```powershell
cmake --build build --config Release --target update_live
build\Release\update_live.exe 0.5.0
```

## Tests

All tests run offline, without the game.

| Test | What it checks |
| --- | --- |
| `sdk_host` | The built plugin loads, ticks and shuts down in the VISE SDK host |
| `callbacks` | Plugin callbacks against a simulated live host: registration, focus, stale frames, input reservation, settings files and reloads |
| `gameplay` | Repair, wanted level and time of day against a simulated game |
| `toggles` | Each toggle applying, re-applying and undoing itself |
| `effects` | Weapon options, weather, world effects and their pause during missions |
| `plates` | Number plate text, writing it to a simulated game, plates on spawned cars and the game build check |
| `last_car` | Bringing your last car, going to it, and what happens when it is gone or taken |
| `profiles` | Reading, writing and sharing profile files, including broken and hostile ones |
| `update` | What the menu shows and logs for every answer from the update SDK |
| `teleport` | Waypoint, landmark, undo and cancel flows, including ground and water probes |
| `heat` | The heat record search with synthetic memory |
| `dualsense` | DualSense USB and Bluetooth report parsing |
| `layout` | Menu layout at 720p, 1080p, 1440p and ultrawide |
| `menu_gallery` | Every page of the menu opens and draws inside the panel |

The `layout` test also renders preview images such as `home.png`, `player.png` and `teleport.png` into the build folder. Shapes are approximated with GDI+, while text uses the same Oswald and Outfit rendering as the game. CI uploads them as the `menu-previews` artifact on every run.

### Menu images

The `menu_gallery` test opens every page of the menu by itself and saves it to `menu-images` in the build folder, with the same tree as the menu: `home-1.png`, `vehicle/vehicle-1.png`, `vehicle/spawn/spawn-1.png` and so on. Pages with more than four rows get several images. New pages show up without extra work, as long as another page links to them.

On every push to `main` that changes code, CI replaces the [`menu-images` branch](https://github.com/itzdaimy/Veyron/tree/menu-images) with the new images. That branch always holds a single commit, so don't build on it. Pull requests only get the `menu-images` artifact. After changing only fonts or the banner in `assets`, start the CI workflow by hand to refresh it.

With a DualSense plugged in, an optional hardware check opens and releases the controller three times:

```powershell
cmake --build build --config Release --target dualsense_device
.\build\Release\dualsense_device.exe
```

## Packaging

To build the same zip the release workflow publishes:

```powershell
.\scripts\package.ps1 -BuildDir build
```

The zip, a loose `Veyron.asi` and `SHA256SUMS.txt` are written to `bin/dist`. The version comes from `project(Veyron VERSION …)` in `CMakeLists.txt`.

## Project layout

| Path | Contents |
| --- | --- |
| `src/vise` | Plugin entry, VISE callbacks and menu input reservation |
| `src/menu` | Menu state, pages and the HUD overlay |
| `src/menu/speedometer`, `src/menu/camera_bar` | What shows on screen while the menu is closed |
| `src/menu/search` | The index behind Search, built by walking the menu |
| `src/menu/render` | Drawing helpers, wordmark, icons and the header image |
| `src/menu/render/text` | Embedded fonts, text rendering and the label cache |
| `src/gameplay` | Toggles and one-time actions |
| `src/gameplay/camera` | Free camera and its movement |
| `src/gameplay/player/outfits` | Reading and changing clothes |
| `src/gameplay/player/bodyguards` | Hiring bodyguards and looking after them |
| `src/gameplay/law` | Wanted level, heat and the criminal record |
| `src/gameplay/travel` | Teleport, landmarks and places |
| `src/gameplay/vehicle/customize` | Paint, parts, stance, lights and plates |
| `src/game` | Access to game memory for plates, parts and wheels, behind a build check |
| `src/input` | Menu navigation, camera controls and DualSense parsing |
| `src/input/windows` | DualSense HID, SDL3 and XInput readers |
| `src/settings` | `Veyron.ini` loading and saving |
| `src/settings/profiles` | Profile files |
| `src/settings/garage` | Saved car files |
| `src/settings/outfits` | Saved outfit files |
| `src/settings/locations` | Saved location files |
| `src/settings/library.hpp` | Saving, renaming and deleting, shared by cars, outfits and locations |
| `src/json` | JSON reader for profiles, saved cars, outfits and locations |
| `src/update` | Update check on top of the GTA 6 Mods SDK |
| `src/platform` | Windows helpers, the clipboard and Explorer |
| `tests` | Offline tests, organized like `src` |
| `assets/fonts` | Oswald and Outfit, compiled into `Veyron.asi` |
| `assets/branding` | Logo and banner. `banner-header.jpg` is the built-in header, a 960×220 crop of `banner.png` compiled into `Veyron.asi` |
| `cmake` | Build helper that embeds the fonts and header image |
| `scripts` | Packaging and release helpers |
