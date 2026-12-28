# Using the menu

Veyron starts closed. Press **F3** in story mode to open it in the top-left corner. The world keeps running while the menu is open, and you can still walk, look around and drive. F3 is the default, and [`menu_key`](configuration.md#menu-key) in `Veyron.ini` changes it. This page says F3 everywhere, so read your own key there.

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

Home opens on Player, with Weapons and Vehicle below it and Search one press Up. Scroll down for Teleport, World, Camera, Profiles, Settings, Controls and Close menu. Back returns to the page you came from with the same row selected. Deeper pages show the path above the title, for example VEHICLE › SPAWN › BROWSE BY CLASS.

Most gameplay actions only work in free roam. During a mission they show “Free roam only”.

### Search

Search on Home looks through the whole menu. Every word you type has to be in the name of an option, its page or its description, so “tires” finds both Bulletproof tires and Repair vehicle. Options and pages come first, then weapons, animations and cars, up to 50 results.

The results are the real options. Select flips a toggle, runs an action or opens a page, and Left and Right change a value. The page an option comes from is shown next to it, or below the list for options with a value. Backspace erases a letter, and on an empty search it goes back. Search needs a keyboard.

### Player

| Option | What it does |
| --- | --- |
| Heal & armor | Fills your health and body armor. Also works during missions. |
| God mode | Toggle. You take no damage. |
| Invisible | Toggle. Hides your character. It is only visual, people still notice you. |
| Movement | Opens Run speed, Super jump, No ragdoll and noclip. |
| Abilities | Opens Infinite stamina, Infinite Focus and Infinite breath. |
| Wanted & police | Opens the wanted level and police options. |
| Money | Opens your wallet, bank and stash. |
| Animations | Opens the animations, described below. |
| Outfits | Opens your saved outfits, described below. |
| Bodyguards | Opens your bodyguards, described below. |

#### Movement

| Option | What it does |
| --- | --- |
| Run speed | 1.00x to 3.00x in steps of 0.25. Only works on foot. |
| Super jump | Toggle. Jumps take you about 8 meters up, and you land without getting hurt. |
| No ragdoll | Toggle. You stay on your feet when something hits you, explosions included. |
| Start noclip | Closes the menu and flies you, or the vehicle you are in, through walls and ground. It becomes Stop noclip while you fly. |
| Noclip speed | Slow, Normal, Fast or Very fast. |

Noclip has the controls of the [free camera](#camera), without zoom and tilt: you fly where the game's own camera looks. They show at the bottom of the screen for five seconds. Backspace, Circle or B stops, and F3 opens the menu while you hover.

You and your vehicle can't get hurt until you have landed, for 8 seconds at most. If you stop inside a floor, you are put on top of it. Noclip only works in free roam and stops by itself when a mission starts, when you die, when you switch characters and when you get in or out of a vehicle. Teleporting and the free camera stop it too. It never starts by itself.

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
| Crimes give no stars | Toggle. Police don't act on what you do and witnesses don't call them. Stars you already have stay. |
| Clean record | Clears your crimes, witnesses and record. Use Clear wanted & heat for your stars. |
| Criminal profile | Professional, Hardened, Violent or Psycho, as shown in the pause menu for the character you are playing. Only for Jason and Lucia. It is part of your story save, so back up your save first. |

#### Money

| Option | What it does |
| --- | --- |
| Account | Wallet, Bank or Stash. The wallet holds up to $1,000,000, the bank and stash up to $999,999,999. |
| Balance | What is in the selected account now. |
| Amount | $1,000, $5,000, $10,000, $50,000, $100,000, $500,000 or $1,000,000. |
| Add money | Adds the amount, or as much as still fits. |
| Remove money | Removes the amount, or everything if there is less. A second bank removal right after the first can say “Still processing, try again”. |

Money changes are saved with your story, so back up your save first. If VISE is too old for this, the page says “Needs a newer VISE”.

#### Animations

| Option | What it does |
| --- | --- |
| Stop animation | Ends the animation. |
| Search | Type words from the name or group, such as “sit phone”. It shows up to 50 matches. Search needs a keyboard. |
| Groups | Dance, Sit, Lean, Lie down, Stand, Smoke & drink, Phone & camera, Workout and Work & chores, 640 animations in total. Left and Right jump four at a time. |

An animation plays on the spot until you walk or choose Stop animation, also with the menu closed. Animations for sitting, leaning and lying down play without furniture, so stand in front of a chair, wall or bed for the best result. They only work on foot in free roam.

#### Outfits

| Option | What it does |
| --- | --- |
| Save this outfit | Saves the clothes, shoes, hats, glasses and jewelry you have on, up to 50 outfits. |
| Undo outfit change | Puts back what you wore before the last change. |

Your outfits are listed below that, with the character they belong to. Pick one for these options:

| Option | What it does |
| --- | --- |
| Wear | Puts it on. It takes a moment, and the menu says how many pieces are on if some are missing. |
| Save over it | Replaces the saved outfit with what you are wearing. |
| Rename | Type a new name and press Enter. Needs a keyboard. |
| Delete | Deletes the outfit and its file. It asks you to press again first. |

Your face, hair and body stay as they are. An outfit only fits the character who wore it, so Lucia can't wear Jason's. Outfits only work in free roam as Jason or Lucia.

Veyron doesn't change your story wardrobe or your save. The game puts its own clothes back when you load a save, change in a wardrobe or start some missions. Wear the outfit again after that. See [the file format](configuration.md#outfits) to share one.

#### Bodyguards

| Option | What it does |
| --- | --- |
| Hire | Use Left and Right to pick a kind, then Select to hire one. You can have up to 7. |
| Weapon | Their own, Pistol, SMG, Rifle or Shotgun, for the ones you have and hire later. If a weapon doesn't arrive, they keep their own. |
| Bodyguard god mode | Toggle. Your bodyguards take no damage. |
| Bring them here | Puts them next to you, or in your vehicle if there is room. |
| Heal them | Fills their health and body armor. |
| Send them away | Removes all of them. |

The kinds are Private security, Female security, Penthouse security, Bouncers, Guardia, Coast Guard, Hitman and Valentina's bodyguard. Police can't be bodyguards, because the game turns them against you as soon as you are wanted.

They follow you, get in your vehicle and fight whoever fights you. Without a free seat they stay behind. Someone who is more than 60 meters away is brought back once you are on foot and they are not shooting. A bodyguard who dies leaves the group.

Bodyguards only work in free roam. When a mission starts or you switch characters, they stop following you. The kind, weapon and god mode are saved, the people are not.

### Weapons

Give weapon, Loadouts and explosives only work in free roam. Everything else here also works during missions.

| Option | What it does |
| --- | --- |
| Loadouts | Opens your saved and ready-made loadouts, described below. |
| Give weapon | Pistols, Revolvers, SMGs, Shotguns, Rifles, Snipers, Heavy & launchers and Melee. Pick one to get it with full ammo. If you are already full, it replaces one of the same kind. |
| Explosives & gear | Opens explosives, body armor and ammo, described below. |
| Infinite ammo | Toggle. None of your weapons run out of ammo. |
| No reload | Toggle. You keep shooting without reloading. |
| Refill ammo | Fills the weapon you are holding. Without one that uses ammo it says “Nothing to refill”. |
| Damage | 1x, 2x, 5x, 10x, 50x or 100x. Counts for guns, melee and explosives. |
| Special ammo | Off, Explosive or Fire. Explosive ammo can hurt you up close, so turn on God mode first. |

#### Loadouts

| Option | What it does |
| --- | --- |
| Loadout | Mine 1 to 3 are your own slots. Assault, Close quarters, Marksman and Heavy are ready-made. The weapons in it are listed at the bottom of the page. |
| Get loadout | Gives you the weapons in it with full ammo and body armor. Long guns, handguns or melee weapons that are not in the loadout are removed if the loadout has its own of that kind. Weapons of other kinds stay. |
| Save what I carry | Overwrites the selected slot with the weapons you carry now. Only for your own slots. Attachments and skins are not saved. |

The game lets you carry two long guns, two handguns and one melee weapon plus explosives. If it refuses a weapon, the page says how many you got.

#### Explosives & gear

| Option | What it does |
| --- | --- |
| Flash Grenade, Frag Grenade, Molotov, Sticky Bomb | Gives you as many as you can carry. |
| Body armor | Fills your body armor. Also works during missions. |
| Fill all ammo | Fills every weapon and explosive you carry. Also works during missions. |

### Vehicle

| Option | What it does |
| --- | --- |
| Spawn vehicle | Opens the spawner, described below. |
| My garage | Opens your saved cars, described below. |
| Customize | Opens the paint, parts, stance, lights, dirt and number plate, described below. |
| Performance | Opens Engine power, Top speed, Drift mode, Nitrous, Bulletproof tires and Infinite fuel, described below. |
| Drive to waypoint | Opens self-driving, described below. |
| Bring my car | Puts the last car or bike you were in on the ground in front of you. You have to be on foot, and nobody else can be driving it. If the game already removed it, you get a new one of the same model with your spawn options, without its old paint and parts. Boats, aircraft, trains and trailers stay where they are, use Teleport → To my car for those. |
| Repair vehicle | Fixes the body, engine and tires of the vehicle you are in. On foot it says “Enter a vehicle first”. |
| Wash vehicle | Removes all dirt from the vehicle you are in. |
| Vehicle god mode | Repairs your current vehicle when enabled or when you get in, applies damage protection, and repairs cosmetic and mechanical damage that gets through. Protection ends when you exit or turn it off. |
| Auto flip | Toggle. When your car is tilted past about 60° and has nearly stopped for a second, Veyron sets it back on its wheels. Cars that are still rolling are left alone. |
| Speedometer | Opens the speedometer options, described below. |

#### My garage

| Option | What it does |
| --- | --- |
| Save this car | Saves the car you are in with its paint, parts, stance, plate and dirt, up to 50 cars. It gets the name of the car. |

Your cars are listed below that. Pick one for these options:

| Option | What it does |
| --- | --- |
| Spawn | Spawns it with your spawn options and puts everything back on. Parts take a moment, and the menu says how many are on. |
| Put on this car | Puts the saved look on the car you are in, if it is the same model. |
| Save over it | Replaces the saved car with the one you are in. |
| Rename | Type a new name and press Enter. Needs a keyboard. |
| Delete | Deletes the car and its file. It asks you to press again first. |

A saved car is a copy, so your story cars stay where and how they are. Only cars from Browse by class can be saved. Engine power, top speed and the other Performance options are not part of it. See [the file format](configuration.md#garage) to share a car.

#### Customize

| Option | What it does |
| --- | --- |
| Paint | Opens the colors of your car, described below. |
| Parts | Opens the parts that fit your car, described below. |
| Stance | Opens the height, camber and width of the wheels, described below. |
| Lights & sirens | Headlights, High beams, Hazards, Left indicator, Right indicator, Siren and Lights only, which keeps the siren lights on without the sound. Siren and Lights only need a vehicle with a siren. |
| Dirt | Clean, 10% to 90%, or Filthy. Changes right away. |
| Plate | Opens Type plate, Use on spawned cars and Random plate, described below. |

These change the vehicle you are in, only in free roam. The light switches show what you last set on that vehicle with Veyron, not what the game or the driver did. To force headlights off that the game turned on, switch them on and off once.

Paint, Parts, Stance and My garage only work on the exact GTA VI 1.0.2.1 game files. If one of them runs into something unexpected, it stays off until you restart the game.

##### Paint

| Option | What it does |
| --- | --- |
| Primary, Secondary, Third | Use Left and Right to pick a color. It goes on your car right away. Not every car has all three. |
| Mix a color | Pick which color to change and set Red, Green and Blue from 0 to 255. Your car gets the closest paint in the game. |
| Original paint | Puts back the paint the car had before you changed it. |

The first change takes a moment, because Veyron reads the game's paints once per session.

##### Parts

| Option | What it does |
| --- | --- |
| Full upgrade | Fits the best engine, brakes and suspension the car can take. |
| Back to stock | Puts back the parts the car had before you changed them. |
| Performance, Body, Wheels & tires, Lights, Windows & interior, Stickers & wraps, Police | Everything that fits your car. Pick a slot and then a part. Factory puts back what the car came with. |

If a car refuses a part, the menu says “This car didn't take that part” and nothing changes.

##### Stance

| Option | What it does |
| --- | --- |
| Preset | Stock, Low, Slammed or Lifted. It shows Custom when you change something yourself. |
| Front height, Rear height | -120 to +120 mm. Below zero is lower than stock. |
| Front camber, Rear camber | -15° to +8°. Below zero tilts the top of the wheels inward. |
| Front width, Rear width | -120 to +200 mm. How far the wheels stick out. |

Stance only works on vehicles with four wheels. It stays on one car at a time, so changing another car puts the first one back. Save the car in My garage to keep it.

##### Plate

| Option | What it does |
| --- | --- |
| Type plate | Type up to 8 letters, digits and spaces. Enter saves the plate and puts it on the vehicle you are in. On foot it is only saved. Enter on an empty field removes your saved plate. With a controller, this puts your saved plate on the vehicle. |
| Use on spawned cars | Toggle, off by default. Every vehicle you spawn with Veyron gets your saved plate. Traffic keeps its own plates. |
| Random plate | Gives the vehicle a new random number plate. |

Vehicles without a plate, such as boats, are skipped. Type plate and Use on spawned cars only work on the exact GTA VI 1.0.2.1 game files.

#### Performance

| Option | What it does |
| --- | --- |
| Engine power | 1x, 1.5x, 2x, 3x, 5x or 10x. High power makes a car hard to control. |
| Top speed | Normal, +25%, +50%, +75% or +100%. |
| Drift mode | Toggle. Less grip, so you slide through corners. |
| Nitrous | Toggle. Gives your vehicle nitrous if it has none and keeps it full. Use it while accelerating with L3 or the horn key. |
| Bulletproof tires | Toggle. Your tires can't pop. |
| Infinite fuel | Toggle. Keeps the tank full. |

These apply to the vehicle you are in, also during missions. It goes back to normal when you get out, switch cars or turn them off.

#### Speedometer

| Option | What it does |
| --- | --- |
| Show speedometer | Toggle, off by default. Shows your speed while you are in a vehicle and the menu is closed, also during missions. |
| Units | km/h or mph. It starts with what Windows uses and also counts for the distances in Places. |
| Position | Bottom right, Bottom middle or Top right. |

Its size follows Settings → UI scale. It hides in the pause menu and while you use the free camera.

#### Drive to waypoint

| Option | What it does |
| --- | --- |
| Start driving | Your car follows the GPS route to your waypoint. It becomes Stop driving on the way. |
| Style | Calm follows traffic. Fast overtakes and ignores red lights. |
| Speed | 40 to 200 km/h in steps of 20. It slows down near the end. |

Set a waypoint and sit in the driver's seat of a car or bike first. You can close the menu while it drives. Steer, brake or accelerate to take over. It also stops when you arrive, leave the seat, remove the waypoint, teleport or start a mission. It only works in free roam and always starts off.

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
| Places | Opens 876 shops, garages, banks and other places, described below. |
| Saved locations | Opens your own spots, described below. |
| Location | Use Left and Right to pick one of 18 landmarks, then Select to go there. |
| To my car | Teleports you next to the last vehicle you were in. You have to be on foot. If the game already removed it, it says “Your car is gone”. |
| Undo teleport | Returns you to where you were before the last teleport, facing the same way. Use it again to go back. |

Veyron loads the destination and looks for the ground or water surface before it moves you. If you are in a vehicle, the vehicle comes with you. If no ground is found in time you stay where you are and see “No ground found there”. Landmarks fall back to a preset height instead. Press Back or F3 while “Teleporting” shows to cancel. If the menu closes by itself, for example because you switch windows, the teleport goes on.

The 18 locations are Vice City Coast, Eastern Metro, Urban Overpass, Vice City North, Vice City South, East Bay, Downtown Tower, West Central, Vice Keys, Vice Keys North, Keys Waterfront, South Coast, Southern Beach, Grassrivers, Ambrosia, NW Highlands, Port Gellhorn and Mount Kalaga.

#### Places

Places has eleven kinds: Gun stores, Pay 'n' Spray & garages, Safehouses & properties, Clothing, Gyms, Tattoos, Pawn shops & jewelers, Banks, Gas stations, Food & drinks and Shops. The nearest place is on top, with the distance on the right. Select takes you there at street level. If there is no ground at that height, Veyron looks higher up. Search finds a place by name, and so does Search on Home. It needs a keyboard.

Places can be closed, for example when you haven't reached them in the story. Going there does not open them.

#### Saved locations

Save this spot keeps where you stand and which way you face, up to 50 spots. A spot gets the name of the nearest shop, garage or other place within 100 meters. Your spots are listed below that, with the distance on the right. Pick one for these options:

| Option | What it does |
| --- | --- |
| Teleport | Takes you back to exactly that spot, also indoors, with the vehicle you are in. |
| Move it here | Replaces the saved spot with where you stand now. |
| Rename | Type a new name and press Enter. Needs a keyboard. |
| Delete | Deletes the spot and its file. It asks you to press again first. |

Undo teleport works here too. See [the file format](configuration.md#locations) to share one.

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
| Reveal map | Clears the fog on the whole map. It asks you to press again first, because it is part of your story save and can't be undone. Back up your save if you may want the fog back. A bar shows how far it is, and you can close the menu meanwhile. |

Freeze time, Freeze weather, Wind, Slow motion, Traffic and People pause during missions and come back afterwards. Freeze time, Freeze weather and Slow motion always start off when you launch the game.

### Camera

| Option | What it does |
| --- | --- |
| Start free camera | Closes the menu and flies a camera around. It becomes Stop free camera while the camera is on. |
| Speed | Slow, Normal, Fast or Very fast. |
| Field of view | 20° to 110°. Lower zooms in. |
| Freeze the world | Toggle. Slows the world down to 1% while you fly. Your Slow motion setting comes back afterwards. |
| Go to camera | Stops the camera and teleports you to the ground below it. |

| Action | Keyboard | Controller |
| --- | --- | --- |
| Move | W A S D | Left stick |
| Look | Mouse | Right stick |
| Up, down | Space, Ctrl | R2, L2 |
| Faster | Shift | L3 |
| Zoom in, out | Z, X | R1, L1 |
| Tilt | Q, E | D-pad left, right |
| Stop | Backspace | Circle, B |

These controls show at the bottom of the screen for five seconds, so they are not in your photo. Use your own screenshot key to take one. The game ignores them while you fly, and F3 opens the menu while the camera waits.

Your character stays in place and can't get hurt. If you were driving, your car continues at the same speed afterwards. The camera only works in free roam and stops by itself when a mission starts, when you die or when you switch characters. Far away, the world needs a moment to load. Freeze the world is not saved.

### Profiles

A profile is your whole setup under a name: all toggles, run speed, weapon and world options, engine power, top speed, and the driving style and speed. Your loadouts, number plate, saved cars, outfits, locations, bodyguards, noclip speed, favorites, recent cars, spawn options, speedometer, camera and menu settings are not part of it.

| Option | What it does |
| --- | --- |
| Everything off | Turns off every toggle and puts run speed, damage, special ammo, wind, slow motion, traffic, people, engine power and top speed back to normal. It also stops Drive to waypoint, the free camera, noclip and the animation that is playing, and sends your bodyguards away. Money, weapons, your wanted level, the time and your car's looks stay as they are. |
| Save as new | Type a name and press Enter to save your current setup. Without a name, or with a controller, it becomes Profile 1, Profile 2 and so on. |
| Add from clipboard | Adds a profile someone shared as text. Copy the text first. Adding a profile never loads it. |
| Open folder | Opens the folder with your profiles. |

Your profiles are listed below that, up to 20. The one that matches your current setup shows “Active”.

| Option | What it does |
| --- | --- |
| Load | Replaces your whole setup. What the profile doesn't turn on goes off. |
| Save over it | Replaces the profile with your current setup. |
| Show file | Opens the folder with the profile's file selected, so you can send it to someone. |
| Copy as text | Copies the profile, so you can paste it in a chat. |
| Delete | Deletes the profile and its file. It asks you to press again first. |

To add a file you got from someone, put the `.json` in the folder and open Profiles again. A profile can only change the options listed above. See [the file format](configuration.md#profiles).

Freeze time, Freeze weather and Slow motion are part of a profile, but still never turn on by themselves when the game starts.

### Settings

| Option | What it does |
| --- | --- |
| UI scale | 80% to 125% in steps of 5. Left and Right stop at the limits. Select steps up and wraps around. |
| Panel opacity | 60% to 100% in steps of 5, with the same controls. |
| Remember toggles | When on, your toggles, run speed, weapon options, engine power, top speed, wind, traffic and people are saved and turn back on the next time the game starts. |
| Vehicle photos | Shows the game's photo of the selected car next to the menu. |
| Check for updates | Asks GTA 6 Mods for a new Veyron once per session. See [Updates](#updates). |
| Restore defaults | Sets 100% scale, 95% opacity, Remember toggles, Vehicle photos, Check for updates and all four spawn options on, turns Use on spawned cars off, and forgets a skipped version. Your toggles, run speed, weapon, vehicle and world options, loadouts, saved plate, saved cars, speedometer, camera, favorites and recent cars stay as they are. |

While an update is waiting, Update Veyron appears at the top of Settings and opens the update page.

### Updates

With Check for updates on, Veyron asks [GTA 6 Mods](https://gta6mods.site/mod/1) for its latest version shortly after the game starts. If there is a newer version for your game build, the next time you press F3 the Update available page opens on top of Home.

| Option | What it does |
| --- | --- |
| Update now | Downloads the new version, checks its SHA-256 and puts it in place. It runs from your next game start. Back cancels the download. |
| Copy download link | Takes the place of Update now when the site can't offer the file to the menu. Paste the link in your browser and install that version by hand. |
| Later | Closes the page. Veyron asks again the next time you play. |
| Skip this version | Veyron stays quiet until an even newer version is out. You can still update from Settings. |

Your previous `Veyron.asi` is kept in `gta6mods/1/backup` in the game folder. If the file can't be replaced because it is in use, Veyron tries once more the next time the game starts.

The check sends one request to gta6mods.site per session with Veyron's mod number and version, plus the download if you choose Update now. Nothing else leaves your PC.

Changes save automatically. See [configuration](configuration.md) for the file format.

### Controls

Lists every binding for the device you are using.

## Toggles

Toggles stay active while the menu is closed. They follow you when you switch characters, and each one is fully undone when you turn it off. With Remember toggles on, they turn back on as soon as you load into the game, without opening the menu.
