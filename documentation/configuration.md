# Configuration

Everything can be changed from the Settings page in game. This page documents the files behind it.

## Veyron.ini

Veyron keeps its settings in `Veyron.ini`, in the same folder as `Veyron.asi`. When VISE runs a hot-reload copy from `.vise-hot`, Veyron uses the folder above it, so the file stays in `plugins`.

```ini
[Veyron]
scale=100
opacity=95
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
```

| Key | Values | Default |
| --- | --- | --- |
| `scale` | 80 to 125, a multiple of 5 | 100 |
| `opacity` | 60 to 100, a multiple of 5 | 95 |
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

Toggle names are `god_mode`, `never_wanted`, `infinite_stamina`, `vehicle_god_mode`, `auto_flip`, `invisible`, `no_ragdoll`, `infinite_focus`, `infinite_breath`, `cops_ignore`, `everyone_ignore`, `super_jump`, `infinite_ammo`, `no_reload`, `drift_mode`, `nitrous`, `bulletproof_tires` and `infinite_fuel`. Any other value for `damage`, `special_ammo`, `wind`, `traffic`, `people`, `engine_power`, `top_speed`, `drive_style` or `drive_speed` means its default. With `remember_toggles=0`, Veyron ignores `toggles`, `run_speed`, `damage`, `special_ammo`, `wind`, `traffic`, `people`, `engine_power` and `top_speed`, and saves them as their defaults. Your loadouts, driving options and plate are always kept. Freeze time, Freeze weather and Slow motion are never saved.

Spawn option names are `warp_in`, `delete_previous`, `ready`, `remove_tracker` and `custom_plate`. `custom_plate` only counts when `plate` is set. Favorites and recent use the game's model names, such as `banshee`. Unknown option or model names are skipped, so a list survives a car being renamed or removed.

The first line must be `[Veyron]`, and `scale` and `opacity` are required. The other keys are optional, so files from 0.2.x and later load as they are. If any line is invalid or unknown, Veyron ignores the whole file and starts with the defaults. It does not overwrite the file until you change a setting.

### When it saves

Veyron saves shortly after you change a setting or a toggle, when the menu closes and when the game exits. It writes a temporary file first and then replaces `Veyron.ini`, so a failed write never leaves a half-written file. If saving fails, the menu shows Save failed and keeps your changes for the current session.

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

## Header image

Veyron has a harbor photo built in behind the wordmark. To use your own, put a PNG at `plugins/Veyron/banner.png`. Veyron crops it to the header automatically, so a landscape image at least 960 pixels wide works best. Delete the file to go back to the built-in photo.

The image is read once when the game starts. Restart the game after replacing it.
