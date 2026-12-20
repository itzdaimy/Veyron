# Troubleshooting

Most problems show up in `vise.log`. Every Veyron message starts with `Veyron:`.

## Log messages

| Message | Meaning | What to do |
| --- | --- | --- |
| `ready, v…, ABI 1.10, GTA VI 1.0.2.1, closed (F3)` | Veyron loaded and is waiting for F3. | Nothing. |
| `expected GTA VI build 1.0.2.1` | The game build is not supported. | Use GTA VI 1.0.2.1. |
| `incompatible host, requires VISE ABI 1.10` | The VISE version does not match. | Use VISE 0.9.1. |
| `live mode requires overlay_draw, keyboard, menu state and natives` | VISE started without a feature Veyron needs. | Enable the VISE overlay and use a full VISE 0.9.1 install. |
| `startup failed (…)` | Veyron could not register with VISE. | Check the Veyron message just before it. If there is none, report it. |
| `could not save Veyron.ini, keeping changes for this session` | The settings file could not be written. | Make sure the `plugins` folder is writable and `Veyron.ini` is not read-only. |
| `could not locate banner.png` | The plugin folder could not be resolved for a custom header image. | The built-in header is used instead. |
| `some menu inputs may also trigger game actions` | Veyron could not reserve every menu button. | Report it with your input device. |
| `DualSense HID input active` | A DualSense is being read directly. | Nothing. |
| `SDL or XInput controller active` | Another controller is in use. | Nothing. |

## Common problems

**F3 does nothing.** Check that `Veyron: ready` is in `vise.log`. Click into the game window first, since Veyron ignores F3 when the game is not focused. Close VISE Menu, because Veyron stays closed while it is open. Make sure no other plugin or overlay uses F3.

**The menu closes by itself.** Veyron closes when the game loses focus, when VISE Menu opens and when the game stops drawing frames for half a second, for example in a loading screen. Press F3 to open it again.

**The controller does not move the selection.** Use the D-pad, not the sticks. Check `vise.log` for `DualSense HID input active` or `SDL or XInput controller active` after pressing F3. If neither appears, reconnect the controller and open the menu again.

**A gameplay option says “Free roam only”.** Finish or leave the mission first.

**Clear wanted & heat messages.** “Stars cleared. No heat found.” means there was no lingering heat to clear. “No stars or heat found” means there was nothing to clear at all. “Heat clear unavailable” or “Heat check timed out” means the heat part could not run; heat clearing only works on GTA VI 1.0.2.1. Include the exact message if you report a problem.

**Teleport says “No ground found there”.** The destination did not finish loading in time, so Veyron left you where you were. Try again, or set the waypoint a little to the side.

**Settings reset to defaults.** `Veyron.ini` contained a line Veyron could not read. See the [file format](configuration.md#veyronini).

## Known limitations

- Toggles are not undone if VISE unloads or hot-reloads Veyron mid-session, because game calls are only allowed on the script thread. Turn toggles off first, or restart the game.
- After a hot reload with Never wanted on, the wanted cap can stay at zero until the game restarts or you toggle Never wanted again.

## Reporting a bug

Open a [bug report](https://github.com/itzdaimy/Veyron/issues/new?template=bug_report.yml) with your Veyron, VISE and game versions, the input device, the steps that cause the problem and every `Veyron:` line from `vise.log`.
