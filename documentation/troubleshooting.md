# Troubleshooting

Most problems show up in `vise.log`. Every Veyron message starts with `Veyron:`.

## Log messages

| Message | Meaning | What to do |
| --- | --- | --- |
| `ready, v…, ABI 1.10, GTA VI 1.0.2.1, closed (F3)` | Veyron loaded and is waiting for F3, or for the key you chose. | Nothing. |
| `menu_key is not a key Veyron can use, using F3` | `Veyron.ini` has a key Veyron does not support. | Pick one from the [list](configuration.md#menu-key). |
| `expected GTA VI build 1.0.2.1` | The game build is not supported. | Use GTA VI 1.0.2.1. |
| `incompatible host, requires VISE ABI 1.10` | The VISE host ABI is too old. | Use a VISE release with ABI 1.10 or newer, such as 1.2.0. |
| `live mode requires overlay_draw, keyboard, menu state and natives` | VISE started without a feature Veyron needs. | Enable the VISE overlay and use a full VISE install. |
| `startup failed (…)` | Veyron could not register with VISE. | Check the Veyron message just before it. If there is none, report it. |
| `could not save Veyron.ini, keeping changes for this session` | The settings file could not be written. | Make sure the `plugins` folder is writable and `Veyron.ini` is not read-only. |
| `skipped profile …` | A file in `plugins/Veyron/profiles` is not a Veyron profile, or there are already 20. | Fix or remove the file, then open Profiles again. |
| `could not locate banner.png` | The plugin folder could not be resolved for a custom header image. | The built-in header is used instead. |
| `vehicle photos from …` | Car photos are read from that file. | Nothing. |
| `vehicle photos are off, ttdb_ui.ttpf was not found next to the game` | Veyron could not find the game's picture store. | Set the `VISE_GAME_DIR` environment variable to the game folder and restart. |
| `vehicle photos are off, could not read …` | The picture store was found but could not be opened. | Verify the game files, then report it with the message. |
| `update … is available` | A newer version was found. | Press F3 to see the update page. |
| `update … is available on the mod page only` | A newer version was found, but the site can't offer the file to the menu. | Copy the link on the update page and install it by hand. |
| `up to date (…)` | The update check found nothing to install. | Nothing. |
| `… is for another game build, not offered` | The latest version is for a different game build. | Update the game first, or wait for a matching version. |
| `update check failed, …` | gta6mods.site could not be reached or answered with an error. | Check your connection. The check runs again next session. |
| `installed …, restart the game to use it` | The update is in place. | Restart the game. |
| `update … was not installed, …` | The download failed or did not match its checksum, or `Veyron.asi` could not be replaced. | Try Update now again. Make sure `plugins` is writable and no antivirus blocks the game. |
| `menu opened on VISE Menu's overlay` | VISE's own overlay is not drawing, so the menu uses plain text and shows no photos. | Set `enable_overlay = true` in `vise.ini`, and `frame_gen_compat = off` if frame generation is on. |
| `some menu inputs may also trigger game actions` | Veyron could not reserve every menu button. | Report it with your input device. |
| `DualSense HID input active` | A DualSense is being read directly. | Nothing. |
| `SDL or XInput controller active` | Another controller is in use. | Nothing. |

## Common problems

**F3 does nothing.** Check that `Veyron: ready` is in `vise.log`. Click into the game window first, since Veyron ignores F3 when the game is not focused. Close VISE Menu, because Veyron stays closed while it is open. Make sure no other plugin or overlay uses F3, or pick [another key](configuration.md#menu-key). If you already did, the `ready` line in `vise.log` shows which key Veyron uses.

**The menu closes by itself.** Veyron closes when the game loses focus, when VISE Menu opens and when the game stops drawing frames for half a second, for example in a loading screen. It waits up to five seconds while you teleport. Press F3 to open it again.

**The controller does not move the selection.** Use the D-pad, not the sticks. Check `vise.log` for `DualSense HID input active` or `SDL or XInput controller active` after pressing F3. If neither appears, reconnect the controller and open the menu again.

**Paint, parts or stance says it is off this session.** Something in the game did not look the way Veyron expected, so it stopped using that feature. Restart the game to try again, and report it with the car you were in.

**The free camera doesn't start.** “The game didn't start the camera” means the game kept its own camera, and everything is back to how it was. Try again on foot, away from a scene or a shop.

**A gameplay option says “Free roam only”.** Finish or leave the mission first.

**Clear wanted & heat messages.** “Stars cleared. No heat found.” means there was no lingering heat to clear. “No stars or heat found” means there was nothing to clear at all. “Heat clear unavailable” or “Heat check timed out” means the heat part could not run; heat clearing only works on GTA VI 1.0.2.1. Include the exact message if you report a problem.

**Teleport says “No ground found there”.** The destination did not finish loading in time, so Veyron left you where you were. Try again, or set the waypoint a little to the side.

**No car photo next to the menu.** Check that Settings → Vehicle photos is on, then look for `vehicle photos` in `vise.log`. Veyron looks for `data\ttdb\ui\ttdb_ui.ttpf` in `VISE_GAME_DIR`, up to five folders above the plugin, the game's folder, Vodka's `gameDir` and the current folder. Some cars have no photo in the game files and never show a card.

**An update broke something.** Close the game, copy `Veyron.asi` from `gta6mods/1/backup/<version>/plugins` in the game folder over `plugins/Veyron.asi`, then choose Skip this version the next time Veyron offers it, and report the problem.

**Settings reset to defaults.** `Veyron.ini` contained a line Veyron could not read. See the [file format](configuration.md#veyronini).

## Known limitations

- Toggles are not undone if VISE unloads or hot-reloads Veyron mid-session, because game calls are only allowed on the script thread. Turn toggles off first, or restart the game.
- After a hot reload with Never wanted on, the wanted cap can stay at zero until the game restarts or you toggle Never wanted again.

## Reporting a bug

Open a [bug report](https://github.com/itzdaimy/Veyron/issues/new?template=bug_report.yml) with your Veyron, VISE and game versions, the input device, the steps that cause the problem and every `Veyron:` line from `vise.log`.
