# Using the menu

Veyron starts closed. Press **F3** in story mode to open it in the top-left corner. The world keeps running while the menu is open, and you can still walk, look around and drive.

## Controls

| Action | Keyboard | Controller |
| --- | --- | --- |
| Open or close | F3 | Use F3 |
| Move the selection | Up, Down | D-pad up, down |
| Change a value | Left, Right | D-pad left, right |
| Select | Enter | Bottom face button (Cross, A) |
| Back, or close on Home | Backspace | Right face button (Circle, B) |
| Pin a car to Favorites | F | Left face button (Square, X) |

On Nintendo-style controllers Select is B, Back is A and Pin is Y, matching the button positions. Holding a direction repeats it. Select and Back act once per press.

While the menu is open, Veyron reserves the keys and buttons above so they do not also open the phone, jump, crouch or change the radio. F and the left face button are only reserved on car lists, so on other pages F still gets you into a car. Movement, camera, steering, throttle and brakes keep working.

The menu closes when you press F3, press Back on Home, pick Close menu, switch away from the game window or open VISE Menu.

### Controllers

Veyron reads DualSense and DualSense Edge controllers directly over USB or Bluetooth, without taking them away from the game. Other controllers work through the runner's SDL3 gamepads, with XInput as a fallback. The button prompts in the footer follow the device you used last.

## Pages

Home lists Player, Weapons, Vehicle and Teleport. Scroll down for World, Settings, Controls and Close menu. Back returns to the page you came from with the same row selected. Deeper pages show the path above the title, for example VEHICLE › SPAWN › BROWSE BY CLASS.

Most gameplay actions only work in free roam. During a mission they show “Free roam only”.

### Player

| Option | What it does |
| --- | --- |
| Heal & armor | Fills your health and body armor. Also works during missions. |
| God mode | Toggle. You take no damage. |
| Invisible | Toggle. Hides your character. It is only visual, people still notice you. |
| Movement | Opens Run speed, Super jump and No ragdoll. |
| Abilities | Opens Infinite stamina, Infinite Focus and Infinite breath. |
| Wanted & police | Opens the wanted level and police options. |
| Money | Opens your wallet, bank and stash. |

#### Movement

| Option | What it does |
| --- | --- |
| Run speed | 1.00x to 3.00x in steps of 0.25. Only works on foot. |
| Super jump | Toggle. Jumps take you about 8 meters up, and you land without getting hurt. |
| No ragdoll | Toggle. You stay on your feet when something hits you, explosions included. |

#### Abilities

| Option | What it does |
| --- | --- |
| Infinite stamina | Toggle. Sprint and swim without running out of stamina. |
| Infinite Focus | Toggle. Keeps the Focus meter full once you have unlocked Focus in the story. |
| Infinite breath | Toggle. Stay underwater as long as you want. |

#### Wanted & police

| Option | What it does |
| --- | --- |
| Clear wanted & heat | Removes your wanted stars, then clears the red heat that lingers after a chase. A progress bar shows while it searches, for up to six seconds. Heat clearing is specific to GTA VI 1.0.2.1. |
| Wanted level | Use Left and Right to pick 1 to 6 stars, then Select to set it. Turn off Never wanted first. |
| Never wanted | Toggle. Police never give you stars, and active stars clear within a second. Turning it off restores the normal wanted cap. |
| Cops ignore you | Toggle. Police leave you alone. |
| Everyone ignores you | Toggle. Nobody reacts to what you do. |

#### Money

| Option | What it does |
| --- | --- |
| Account | Wallet, Bank or Stash. The wallet holds up to $1,000,000, the bank and stash up to $999,999,999. |
| Balance | What is in the selected account now. |
| Amount | $1,000, $5,000, $10,000, $50,000, $100,000, $500,000 or $1,000,000. |
| Add money | Adds the amount, or as much as still fits. |
| Remove money | Removes the amount, or everything if there is less. A second bank removal right after the first can say “Still processing, try again”. |

Money changes are saved with your story, so back up your save first. If VISE is too old for this, the page says “Needs a newer VISE”.

### Weapons

Everything here also works during missions.

| Option | What it does |
| --- | --- |
| Infinite ammo | Toggle. None of your weapons run out of ammo. |
| No reload | Toggle. You keep shooting without reloading. |
| Refill ammo | Fills the weapon you are holding. Without one that uses ammo it says “Nothing to refill”. |
| Damage | 1x, 2x, 5x, 10x, 50x or 100x. Counts for guns, melee and explosives. |
| Special ammo | Off, Explosive or Fire. Explosive ammo can hurt you up close, so turn on God mode first. |

### Vehicle

| Option | What it does |
| --- | --- |
| Spawn vehicle | Opens the spawner, described below. |
| Repair vehicle | Fixes the body, engine and tires of the vehicle you are in. On foot it says “Enter a vehicle first”. |
| Wash vehicle | Removes all dirt from the vehicle you are in. |
| Vehicle god mode | Repairs your current vehicle when enabled or when you get in, applies damage protection, and repairs cosmetic and mechanical damage that gets through. Protection ends when you exit or turn it off. |
| Auto flip | Toggle. When your car is tilted past about 60° and has nearly stopped for a second, Veyron sets it back on its wheels. Cars that are still rolling are left alone. |

#### Spawn vehicle

| Option | What it does |
| --- | --- |
| Search | Type part of a name to find a car. Matches at the start of a name come first. Backspace erases a letter, and on an empty search it goes back. Search needs a keyboard. |
| Favorites | Cars you pinned, up to 50. |
| Recent | The last 10 cars you spawned, newest first. |
| Browse by class | 329 cars in 25 classes, such as Super, Sports and Off-road. Left and Right jump four cars at a time. |
| Spawn options | Four toggles that apply to every spawn, all on by default. |

Select a car to spawn it in front of you, a little further ahead when you are driving. A bar shows while the model loads. Press Pin on any car to add it to Favorites or remove it, and a star marks pinned cars.

When a car is selected, a card next to the menu shows the game's photo of it with its name and class. The photo appears a moment after you stop on a car, so scrolling stays smooth. Cars without a photo in the game files show no card. Settings → Vehicle photos turns the card off.

| Spawn option | What it does |
| --- | --- |
| Warp in | Puts you in the driver's seat. |
| Delete previous | Removes the last car Veyron spawned, unless you are sitting in it. |
| Unlocked & ready | Unlocks the doors, removes the need for keys and starts the engine. |
| Remove tracker | Takes the tracker off the car. |

### Teleport

| Option | What it does |
| --- | --- |
| To waypoint | Teleports to your map waypoint. Without one it says “Set a map waypoint first”. |
| Location | Use Left and Right to pick one of 18 places, then Select to go there. |
| Undo teleport | Returns you to where you were before the last teleport, facing the same way. Use it again to go back. |

Veyron loads the destination and looks for the ground or water surface before it moves you. If you are in a vehicle, the vehicle comes with you. If no ground is found in time you stay where you are and see “No ground found there”. Landmarks fall back to a preset height instead. Press Back or F3 while “Teleporting” shows to cancel.

The 18 locations are Vice City Coast, Eastern Metro, Urban Overpass, Vice City North, Vice City South, East Bay, Downtown Tower, West Central, Vice Keys, Vice Keys North, Keys Waterfront, South Coast, Southern Beach, Grassrivers, Ambrosia, NW Highlands, Port Gellhorn and Mount Kalaga.

### World

| Option | What it does |
| --- | --- |
| Time of day | Use Left and Right to pick an hour, then Select to set it. Time keeps running afterwards unless Freeze time is on. |
| Freeze time | Toggle. Stops the clock. |
| Weather | Use Left and Right to pick Sun, Clear, Clouds, Overcast, Drizzle, Rain, Thunder, Hurricane, Hail, Fog, Wind or Snow, then Select to set it. The game moves on to other weather later unless Freeze weather is on. If the game does not take it, the menu says “The game refused that weather”. |
| Freeze weather | Toggle. Keeps the current weather. You can still pick another one. |
| Wind | Normal, or 2 to 12. It can only make it windier than the weather already is. |
| Slow motion | Off, 75%, 50%, 25% or 10% of the normal game speed. |
| Traffic | 0x, 0.25x, 0.5x, Normal, 2x or 3x. Streets fill up or empty gradually. High values can cost performance. |
| People | The same steps as Traffic, for people on foot. |

Freeze time, Freeze weather, Wind, Slow motion, Traffic and People pause during missions and come back afterwards. Freeze time, Freeze weather and Slow motion always start off when you launch the game.

### Settings

| Option | What it does |
| --- | --- |
| UI scale | 80% to 125% in steps of 5. Left and Right stop at the limits. Select steps up and wraps around. |
| Panel opacity | 60% to 100% in steps of 5, with the same controls. |
| Remember toggles | When on, your toggles, run speed, weapon options, wind, traffic and people are saved and turn back on the next time the game starts. |
| Vehicle photos | Shows the game's photo of the selected car next to the menu. |
| Check for updates | Looks for a new Veyron on GitHub once per session. See [Updates](#updates). |
| Restore defaults | Sets 100% scale, 95% opacity, Remember toggles, Vehicle photos, Check for updates and all spawn options on, and forgets a skipped version. Your toggles, run speed, weapon and world options, favorites and recent cars stay as they are. |

While an update is waiting, Update Veyron appears at the top of Settings and opens the update page.

### Updates

With Check for updates on, Veyron asks GitHub for its latest release a few seconds after the game starts. If there is a newer version made for your VISE and game build, the next time you press F3 the Update available page opens on top of Home.

| Option | What it does |
| --- | --- |
| Update now | Downloads the new `Veyron.asi`, checks it against the release's SHA-256 and puts it in place. The new version runs from your next game start. Back cancels the download. |
| Later | Closes the page. Veyron asks again the next time you play. |
| Skip this version | Veyron stays quiet until an even newer version is out. You can still update from Settings. |

Your current `Veyron.asi` is kept in `plugins/Veyron/backup`. The check sends one request to GitHub per session, plus the download if you choose Update now. Nothing else leaves your PC.

Changes save automatically. See [configuration](configuration.md) for the file format.

### Controls

Lists every binding for the device you are using.

## Toggles

Toggles stay active while the menu is closed. They follow you when you switch characters, and each one is fully undone when you turn it off. With Remember toggles on, they turn back on as soon as you load into the game, without opening the menu.
