# Configuration

Almost everything can be changed in game. The [menu key](#menu-key) is only in the file. This page documents the files behind the menu.

## Veyron.ini

Veyron keeps its settings in `Veyron.ini`, in the same folder as `Veyron.asi`. When VISE runs a hot-reload copy from `.vise-hot`, Veyron uses the folder above it, so the file stays in `plugins`.

```ini
[Veyron]
scale=100
opacity=95
menu_key=F3
remember_toggles=1
toggles=god_mode,auto_flip
run_speed=100
damage=1
special_ammo=off
wind=0
traffic=100
people=100
engine_power=100
top_speed=0
drive_style=calm
drive_speed=80
loadout1=
loadout2=
loadout3=
plate=
spawn_options=warp_in,delete_previous,ready,remove_tracker
favorites=banshee,akane
recent=banshee
photos=1
updates=1
skip_update=
speedometer=0
speed_unit=kmh
speedometer_position=bottom_right
camera_speed=normal
camera_fov=60
noclip_speed=normal
bodyguard_kind=private_security
bodyguard_weapon=own
bodyguard_god_mode=0
```

| Key | Values | Default |
| --- | --- | --- |
| `scale` | 80 to 125, a multiple of 5 | 100 |
| `opacity` | 60 to 100, a multiple of 5 | 95 |
| `menu_key` | The key that opens and closes the menu, see [Menu key](#menu-key). Any other value means F3. | `F3` |
| `remember_toggles` | `1` or `0` | `1` |
| `toggles` | Comma-separated toggle names, or empty | empty |
| `run_speed` | Percentage from 100 to 300, a multiple of 25. Any other value means 100. | 100 |
| `damage` | `1`, `2`, `5`, `10`, `50` or `100` | 1 |
| `special_ammo` | `off`, `explosive` or `fire` | `off` |
| `wind` | 0 to 12 in steps of 2. 0 is the game's own wind. | 0 |
| `traffic` | Percentage: `0`, `25`, `50`, `100`, `200` or `300` | 100 |
| `people` | The same values as `traffic` | 100 |
| `engine_power` | Percentage: `100`, `150`, `200`, `300`, `500` or `1000` | 100 |
| `top_speed` | Extra percentage: `0`, `25`, `50`, `75` or `100` | 0 |
| `drive_style` | `calm` or `fast` | `calm` |
| `drive_speed` | 40 to 200 km/h in steps of 20 | 80 |
| `loadout1`, `loadout2`, `loadout3` | Comma-separated weapon hashes, up to 10. Unknown ones are skipped. | empty |
| `plate` | Your number plate, up to 8 letters, digits and spaces. Other characters are skipped. | empty |
| `spawn_options` | Comma-separated spawn option names, or empty | all except `custom_plate` |
| `favorites` | Comma-separated model names, up to 50 | empty |
| `recent` | Comma-separated model names, newest first, up to 10 | empty |
| `photos` | `1` or `0`. Any other value keeps photos on. | `1` |
| `updates` | `1` or `0`. `0` turns the update check off. Any other value keeps it on. | `1` |
| `skip_update` | The version you chose to skip, such as `0.5.0`, or empty. | empty |
| `speedometer` | `1` or `0` | `0` |
| `speed_unit` | `kmh` or `mph` | What Windows uses |
| `speedometer_position` | `bottom_right`, `bottom_middle` or `top_right` | `bottom_right` |
| `camera_speed` | `slow`, `normal`, `fast` or `very_fast` | `normal` |
| `camera_fov` | 20 to 110 degrees, a multiple of 5 | 60 |
| `noclip_speed` | The same values as `camera_speed` | `normal` |
| `bodyguard_kind` | `private_security`, `female_security`, `penthouse_security`, `bouncers`, `guardia`, `coast_guard`, `hitman` or `valentinas_bodyguard` | `private_security` |
| `bodyguard_weapon` | `own`, `pistol`, `smg`, `rifle` or `shotgun` | `own` |
| `bodyguard_god_mode` | `1` or `0` | `0` |

Toggle names are `god_mode`, `never_wanted`, `infinite_stamina`, `vehicle_god_mode`, `auto_flip`, `invisible`, `no_ragdoll`, `infinite_focus`, `infinite_breath`, `cops_ignore`, `everyone_ignore`, `super_jump`, `infinite_ammo`, `no_reload`, `drift_mode`, `nitrous`, `bulletproof_tires`, `infinite_fuel` and `no_crimes`. Other names are skipped. Any other value for `damage`, `special_ammo`, `wind`, `traffic`, `people`, `engine_power`, `top_speed`, `drive_style` or `drive_speed` means its default. With `remember_toggles=0`, Veyron ignores `toggles`, `run_speed`, `damage`, `special_ammo`, `wind`, `traffic`, `people`, `engine_power` and `top_speed`, and saves them as their defaults. Your loadouts, driving options, plate, speedometer, camera, noclip and bodyguard options are always kept. Freeze time, Freeze weather, Slow motion and Freeze the world are never saved.

Spawn option names are `warp_in`, `delete_previous`, `ready`, `remove_tracker` and `custom_plate`. `custom_plate` only counts when `plate` is set. Favorites and recent use the game's model names, such as `banshee`. Unknown option or model names are skipped, so a list survives a car being renamed or removed.

The first line must be `[Veyron]`, and `scale` and `opacity` are required. The other keys are optional, so files from 0.2.x and later load as they are. If any line is invalid or unknown, Veyron ignores the whole file and starts with the defaults. It does not overwrite the file until you change a setting.

An older Veyron does not know keys that were added later, so keep a copy of the file if you want to go back a version.

### Menu key

`menu_key` picks the key that opens and closes the menu. To change it:

1. Close the game. While it runs, Veyron saves its own settings over your edit.
2. Open `plugins/Veyron.ini` and change the line, for example to `menu_key=F7`. Don't put spaces around the `=`. If the line isn't there yet, add it on its own line below `[Veyron]`.
3. Start the game. The Controls page and the bar of the free camera and noclip show your key.

You can use `F1` to `F12`, `Insert`, `Delete`, `Home`, `End`, `PageUp` and `PageDown`, in upper or lower case. Letters, digits, arrows, Enter and Backspace don't work, because the menu, search and the free camera use them. With a key Veyron can't use, the menu opens with F3 and `vise.log` says so.

VISE itself uses F6, F9 and F10, and VISE Menu uses F4 and Insert. Pick one of those only if you changed or turned off the other one. Restore defaults keeps your key, and profiles don't contain it.

### When it saves

Veyron writes the file with the defaults the first time the game starts without one. After that it saves shortly after you change a setting or a toggle, when the menu closes and when the game exits. It writes a temporary file first and then replaces `Veyron.ini`, so a failed write never leaves a half-written file. If saving fails, the menu shows Save failed and keeps your changes for the current session.

## Profiles

Every profile is a `.json` file in `plugins/Veyron/profiles`. You can copy, rename, share and delete these files yourself. Veyron reads the folder each time you open the Profiles page.

```json
{
  "veyron_profile": 1,
  "name": "Chaos",
  "toggles": ["god_mode", "drift_mode", "nitrous"],
  "run_speed": 150,
  "damage": 10,
  "special_ammo": "fire",
  "wind": 6,
  "slow_motion": 100,
  "traffic": 300,
  "people": 300,
  "engine_power": 300,
  "top_speed": 50,
  "drive_style": "fast",
  "drive_speed": 120
}
```

- `veyron_profile` is required. Files without it, larger than 16 KB or with broken JSON are left alone and not listed, and `vise.log` says which one was skipped.
- `name` can have up to 24 letters, digits, spaces, `-` and `'`. Other characters are removed. Without a name, the file name is used. A second profile with the same name gets a number.
- `slow_motion` is the game speed in percent: `100`, `75`, `50`, `25` or `10`. The other keys take the same values as in `Veyron.ini`. A missing or invalid value means its default.
- `toggles` takes the toggle names from `Veyron.ini`, plus `freeze_time` and `freeze_weather`. Unknown names and keys are skipped.
- Only the first 20 profiles are listed.

## Garage

Every saved car is a `.json` file in `plugins/Veyron/garage`. You can copy, rename, share and delete these files yourself. Veyron reads the folder each time you open My garage.

```json
{
  "veyron_car": 1,
  "name": "Banshee",
  "model": "banshee",
  "plate": "LEONIDA",
  "dirt": 0,
  "front_height": -40,
  "rear_height": -40,
  "front_camber": -2,
  "rear_camber": -2,
  "front_width": 10,
  "rear_width": 10,
  "parts": {
    "CF237743": "587B20F4"
  }
}
```

- `veyron_car` and `model` are required. `model` is a model name from the spawn list. Files without them, larger than 16 KB or with broken JSON are left alone and not listed, and `vise.log` says which one was skipped.
- `name` and `plate` follow the same rules as in profiles and `Veyron.ini`.
- `dirt` goes from 0 to 10. Heights and widths are in millimeters and camber is in degrees. Values outside the range in the menu are moved to the nearest limit.
- `parts` has the game's hash of each slot with the hash of the part in it, or `none`. Paint is in there too. Parts that don't fit are skipped by the game.
- Only the first 50 cars are listed.

## Outfits

Every saved outfit is a `.json` file in `plugins/Veyron/outfits`. You can copy, rename, share and delete these files yourself. Veyron reads the folder each time you open Outfits.

```json
{
  "veyron_outfit": 1,
  "name": "Beach day",
  "character": "lucia",
  "clothes": {
    "CF773D5A": "44E21C90"
  }
}
```

- `veyron_outfit`, `character` and `clothes` are required. `character` is `jason` or `lucia`. Files without them, larger than 16 KB or with broken JSON are left alone and not listed, and `vise.log` says which one was skipped.
- `name` follows the same rules as in profiles.
- `clothes` has the game's hash of each piece with the hash of its variant, up to 128 pieces. Pieces the game doesn't know are skipped, and so is anything that belongs to a face, hair or body.
- Only the first 50 outfits are listed.

## Locations

Every saved location is a `.json` file in `plugins/Veyron/locations`. You can copy, rename, share and delete these files yourself. Veyron reads the folder each time you open Saved locations.

```json
{
  "veyron_location": 1,
  "name": "Rooftop",
  "position": [-1204.5, 318.2, 71.4],
  "heading": 1.57
}
```

- `veyron_location` and `position` are required. Files without them, with a position outside the map, larger than 16 KB or with broken JSON are left alone and not listed, and `vise.log` says which one was skipped.
- `name` follows the same rules as in profiles.
- `position` is east, north and height in meters. `heading` is the way you face, in radians.
- Only the first 50 locations are listed.

## Header image

Veyron has a harbor photo built in behind the wordmark. To use your own, put a PNG at `plugins/Veyron/banner.png`. Veyron crops it to the header automatically, so a landscape image at least 960 pixels wide works best. Delete the file to go back to the built-in photo.

The image is read once when the game starts. Restart the game after replacing it.
