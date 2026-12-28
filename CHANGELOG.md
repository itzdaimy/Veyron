# Changelog

All notable changes to Veyron are listed here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and Veyron uses [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.7.2]

### Added

- `menu_key` in `Veyron.ini` sets the key that opens and closes the menu: F1 to F12, Insert, Delete, Home, End, PageUp or PageDown. The default is still F3, and the Controls page and the camera bar show your key.

### Changed

- Veyron writes `Veyron.ini` the first time the game starts without one, so there is a file to edit.
- Built against the VISE 1.2.0 Developer SDK. Older VISE versions with ABI 1.10 still work.

### Fixed

- The menu flashed once and stayed closed for the rest of the session with VISE 1.2.0, because two overlays drew it at the same time.
- Paint, parts, stance, number plates and clearing heat were off in Tequila's native version of the game.

## [0.7.1] - 2026-12-25

### Added

- Player → Outfits saves what Jason or Lucia is wearing, up to 50 outfits, and puts it back on later. Your face, hair and body stay as they are. Undo outfit change goes back to what you wore before. Every outfit is a `.json` file you can share.
- Player → Bodyguards hires up to 7 people of eight kinds who follow you, ride with you and fight for you. Pick their weapon, make them invincible, heal them, bring them to you or send them away.
- Player → Movement → Start noclip flies you, or the vehicle you are in, through walls and ground, with four speeds. You take no damage until you have landed.
- Teleport → Saved locations keeps up to 50 spots of your own and takes you back to exactly where you stood, also indoors. Every spot is a `.json` file you can share.

## [0.7.0] - 2026-12-24

### Added

- Camera on Home flies a free camera around while your character waits, with four speeds, zoom, tilt, Freeze the world and Go to camera. It works on keyboard and controller.
- Vehicle → My garage saves up to 50 cars with their paint, parts, stance, plate and dirt. Spawn them again or put a saved look on the same model. Every car is a `.json` file you can share.
- Vehicle → Customize → Paint changes the colors of your car, with your own mix or the paint it came with.
- Vehicle → Customize → Parts shows every part that fits your car in seven groups, with Full upgrade and Back to stock.
- Vehicle → Customize → Stance sets height, camber and wheel width, front and rear, with four presets.
- Vehicle → Speedometer shows your speed while the menu is closed, in km/h or mph.
- Teleport → Places takes you to 876 shops, garages, safehouses, banks and more, nearest first and with search.
- Player → Wanted & police → Crimes give no stars, Clean record and Criminal profile.
- World → Reveal map clears the fog on the whole map for good. It asks you to press again first.

### Changed

- Built against the VISE 0.9.10 Developer SDK. ABI 1.10 is unchanged.
- An unknown toggle name in `Veyron.ini` is skipped instead of resetting all settings.

### Fixed

- A teleport no longer stops when the game hangs for a moment while it loads the destination. The menu stays open, and if it does close by itself, you still get there.

## [0.6.1] - 2026-12-23

### Added

- Vehicle → Customize → Plate → Type plate puts your own text on the number plate, up to 8 letters, digits and spaces. Typing needs a keyboard. With a controller it puts your saved plate on the vehicle.
- Vehicle → Customize → Plate → Use on spawned cars gives every car you spawn your plate. Both are saved in `Veyron.ini`.

### Changed

- Veyron now gets its updates from [GTA 6 Mods](https://gta6mods.site/mod/1) instead of GitHub. It still asks before it installs anything, and Settings → Check for updates still turns it off.
- When an update can't be installed from the menu, the update page has Copy download link instead of Update now.
- After an update, your previous version is in `gta6mods/1/backup` in the game folder. `plugins/Veyron/backup` is no longer used.
- Random plate moved to Vehicle → Customize → Plate.

## [0.6.0] - 2026-12-23

### Added

- Search on Home finds every option, page, weapon, animation and car, and you can use the results right there. It needs a keyboard.
- Profiles save your whole setup under a name, up to 20. Each one is a `.json` file you can share: send the file, or copy it as text and let someone else add it from their clipboard.
- Profiles → Everything off turns off every toggle and puts speeds, damage, weather and traffic back to normal.
- Vehicle → Bring my car puts the last car or bike you were in in front of you. If the game already removed it, you get a new one of the same model.
- Teleport → To my car takes you to the last vehicle you were in.
- Vehicle → Performance with Engine power from 1x to 10x, Top speed up to +100% and Drift mode. The car goes back to normal when you get out or turn them off.
- Vehicle → Drive to waypoint lets your car follow the GPS route by itself, calm or fast, from 40 to 200 km/h. Steer, brake or accelerate to take over.
- Vehicle → Performance has Nitrous that stays full, Bulletproof tires and Infinite fuel. They also work during missions and end when you get out.
- Vehicle → Customize → Lights & sirens switches the headlights, high beams, hazards, indicators and siren, and can keep the siren lights on without the sound.
- Vehicle → Customize has Dirt in ten steps from clean to filthy, and Random plate.
- Player → Animations with 640 of the game's own animations in nine groups, from dancing to smoking and working out, with search. Walk or choose Stop animation to end one.
- Weapons → Give weapon with 84 weapons in eight groups, each with full ammo.
- Weapons → Loadouts saves the weapons you carry in three slots and gets them back. There are four ready-made loadouts too.
- Weapons → Explosives & gear with grenades, Molotovs, sticky bombs, body armor and Fill all ammo.
- Weapons page with Infinite ammo, No reload, Refill ammo, Damage from 1x to 100x and Special ammo, which makes your bullets explosive or sets things on fire. It also works during missions.
- World → Weather with 12 types, and Freeze weather to keep the current one.
- World → Freeze time, Wind, Slow motion down to 10%, and Traffic and People from none to 3x. These and Freeze weather pause during missions and come back afterwards.
- Damage, Special ammo, Wind, Traffic and People are saved in `Veyron.ini` with your toggles. Freeze time, Freeze weather and Slow motion always start off.
- Engine power, Top speed, Drift mode, Nitrous, Bulletproof tires, Infinite fuel, your loadouts and the driving style and speed are saved in `Veyron.ini` too.

### Changed

- Run speed and Super jump adjust to Slow motion.
- All icons are redrawn in one style. Repair vehicle, Browse by class and Invisible have new ones that fit better.

### Fixed

- Icons, arrows and controller buttons no longer look bumpy. They were put together from short lines and are now drawn as smooth shapes, like the menu text.
- Long values no longer touch the arrows next to them.

## [0.5.0] - 2026-12-22

### Added

- Player → Heal & armor fills your health and body armor. It also works during missions.
- Player → Invisible hides your character. It is only visual, people still notice you.
- Player → Movement with Run speed from 1.00x to 3.00x, Super jump and No ragdoll.
- Player → Abilities with Infinite Focus and Infinite breath next to Infinite stamina.
- Player → Wanted & police with a Wanted level of 1 to 6 stars, Cops ignore you and Everyone ignores you.
- Player → Money shows your wallet, bank and stash balance and adds or removes up to $1,000,000 at a time. It uses VISE's own money functions and is saved with your story.
- Run speed is saved as `run_speed` in `Veyron.ini` together with your toggles.
- https://gta6mods.site/mod/1

### Changed

- Clear wanted & heat and Never wanted moved to Player → Wanted & police, and Infinite stamina moved to Player → Abilities.
- Updated the build to the VISE 0.9.7 Developer SDK with ABI 1.10.

### Fixed

- Clear wanted & heat now also clears the heat left after high or set wanted levels, and looks a second time for heat that starts just after the stars disappear.
- God mode no longer puts your character in a combat stance.
- Vehicle god mode now runs the same repair as the Repair vehicle button on entry and repairs cosmetic crash damage even when the vehicle still reports full health.

## [0.4.4] - 2026-12-21

### Added

- Car lists show the game's own photo of the selected car in a card next to the menu, with its name and class. Photos are read from your game's `ttdb_ui.ttpf` while you browse, so no images ship with Veyron. 279 of the 329 cars have one.
- Settings → Vehicle photos turns the photo card off. It is saved as `photos` in `Veyron.ini`, and Restore defaults turns it back on.
- Updater. Once per session Veyron checks GitHub for a newer release. The next time you open the menu it asks whether to update: Update now, Later or Skip this version. Update now downloads the new `Veyron.asi`, checks its SHA-256 and swaps it in for the next game start, keeping the old one in `plugins/Veyron/backup`. Only releases built for your VISE ABI and game build are offered.
- Settings → Check for updates turns the check off. While an update is waiting, Settings also shows Update Veyron.

### Fixed

- Menu text no longer switches to the default font after you browse a few pages. Veyron now draws all of its text from two shared textures instead of one per label, staying well inside the overlay's limit of 16 images shared by all plugins.

## [0.4.3] - 2026-12-21

### Added

- Vehicle → Spawn vehicle spawns any of 329 cars in front of you. Browse 25 classes, search by name, pin favorites, or respawn one of your last 10 cars from Recent.
- Spawn options: Warp in, Delete previous, Unlocked & ready and Remove tracker. All four are on by default and saved in `Veyron.ini` with your favorites and recent cars.
- Vehicle → Wash vehicle.
- Pin a car with F or the left face button (Square, X).

### Changed

- The menu is now a nested page tree. Back returns to the page you came from, and deeper pages show their path above the title.
- Restore defaults also turns all spawn options back on. Favorites and recent cars stay.
- Built against the VISE 0.9.5 SDK. ABI 1.10 is unchanged.

## [0.4.2] - 2026-12-20

### Added

- The harbor header photo is built into `Veyron.asi`, so the menu shows it without any extra files. A PNG at `plugins/Veyron/banner.png` still replaces it.

### Changed

- Menu text uses Oswald for titles and prompts and Outfit for rows, the same fonts as the VISE site, drawn by Veyron at the exact size for your resolution and scale.
- Square corners on the selection bar, toggles, key caps and scroll bar, and the VISE site's pink.

### Fixed

- Menu text looked wobbly, mostly while the panel slid in or at resolutions above 1080p. Page titles were drawn from line segments and text landed between pixels. Text and panel edges now snap to whole pixels.

## [0.4.1] - 2026-12-20

### Added

- Toggles are saved to `Veyron.ini` and turn back on when the game starts.
- Settings → Remember toggles switches saving toggles off. Restore defaults leaves your toggles alone.

### Changed

- Auto flip now triggers when the car is tilted past about 60° and nearly stopped, including on its side. Slow helicopters and idle boats are left alone.
- Redrew the row icons as one consistent outline set.

### Fixed

- Vehicle god mode let cars take damage. It now blocks dents, smoke, flat tires and explosions, and repairs anything that gets through.

## [0.4.0] - 2026-12-20

### Added

- Player toggles: God mode, Never wanted and Infinite stamina.
- Vehicle toggles: Vehicle god mode and Auto flip.
- Toggles stay active while the menu is closed, follow you when you switch characters and are undone when turned off.
- Teleport page with To waypoint, 18 landmark locations and Undo teleport. Veyron loads the destination and finds the ground or water surface before placing you, and moves your vehicle with you. Back or F3 cancels a teleport in progress.

### Changed

- Home now lists Player, Vehicle, Teleport and World, followed by Settings, Controls and Close menu.

## [0.3.3] - 2026-12-20

### Fixed

- Menu buttons no longer trigger game actions such as the phone, jump, crouch or radio while you navigate. Only the buttons and keys the menu uses are reserved, so movement and driving still work.

## [0.3.2] - 2026-12-20

### Changed

- Movement, camera and driving stay active while the menu is open.
- Controller navigation uses the D-pad only. The sticks no longer move the selection.

### Fixed

- The heat check could get stuck. It is now faster, can be cancelled, gives up after four seconds and logs its result.

## [0.3.1] - 2026-12-20

### Added

- Clear wanted & heat also clears the red heat that lingers after a chase on GTA VI 1.0.2.1.

### Changed

- Gameplay options are grouped into Player, Vehicle and World, each with its own icon.
- About 30% fewer draw calls on Home by caching the header artwork and controller lookup.

## [0.3.0] - 2026-12-20

### Added

- Repair vehicle, Clear wanted level and Time of day with a 24-hour picker.
- Actions run in free roam only and show their result in the menu.

## [0.2.2] - 2026-12-20

### Added

- Optional photo header loaded from `plugins/Veyron/banner.png` and cropped to fit. Without it the header uses a plum gradient.

## [0.2.1] - 2026-12-20

### Changed

- Refined the heading lettering and moved the Save failed indicator.

## [0.2.0] - 2026-12-20

### Added

- Settings are saved to `Veyron.ini`: UI scale (80–125%), panel opacity (60–100%) and Restore defaults.
- Controls page listing every binding.
- Scrolling lists with a scrollbar and position counter.
- Veyron wordmark and header artwork.
- Button prompts that follow the device you last used, with PlayStation, Xbox and Nintendo labels.
- A Save failed notice when `Veyron.ini` cannot be written. Your changes still apply for the session.

## [0.1.2] - 2026-12-20

### Added

- Native DualSense and DualSense Edge support over USB and Bluetooth, shared with the game and read only.

### Fixed

- DualSense controllers did not respond when the runner did not expose them through SDL.

## [0.1.1] - 2026-12-20

### Added

- Home and Settings pages, kept for the current session.
- Controller support through SDL3 gamepads with an XInput fallback.

## [0.1.0] - 2026-12-20

### Added

- First build as a VISE plugin (ABI 1.10) for GTA VI 1.0.2.1.
- F3 opens and closes a test overlay in the top left. Veyron starts closed.

[Unreleased]: https://github.com/itzdaimy/Veyron/compare/v0.6.1...HEAD
[0.6.1]: https://github.com/itzdaimy/Veyron/compare/v0.6.0...v0.6.1
[0.4.1]: https://github.com/itzdaimy/Veyron/releases/tag/v0.4.1
