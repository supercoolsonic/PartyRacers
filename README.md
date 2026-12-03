<p align="center">
    <img src="./party/readme/PartyRacers_BraningIGuess.gif" width="500">
  </a>
</p>

A fork of [Dr. Robotnik's Ring Racers](www.kartkrew.org/) and [radioracers](https://github.com/blondedradio/RadioRacers), making several tweaks to the game balance to make it a more chaotic experience for those who find the vanilla game to be either too hard or not quite to their tastes. The codebase was merged with radioracers, so all QoL additions and changes from that build are available here, as well.
Updated for version 2.4.

## Links

- [Kart Krew Dev Website](https://www.kartkrew.org/)
- [Kart Krew Dev Discord](https://www.kartkrew.org/discord)
- [SRB2 Forums](https://mb.srb2.org/)

## Features

-23 new items, original and returning from Xitem mods from SRB2Kart.


<img src="./party/readme/DRPR_CheckerDemo_New.gif" width="500">

<img src="./party/readme/DRPR_DecaBananaDemo_New2.gif" width="500">

<img src="./party/readme/DRPR_NormalShieldDemo_New.gif" width="500">

<img src="./party/readme/DRPR_RingGunDemo_New.gif" width="500">

<img src="./party/readme/DRPR_SolDemo2.gif" width="500">

<img src="./party/readme/DRPR_IcedusDemo2.gif" width="500">

<img src="./party/readme/DRPR_SlicerDemo.gif" width="500">

* Adjustments to several mechanics, nerfs and buffs, and some new things...

* Invincibility buffed, Grow buffed, stun nerfed, and more.

* Shields now demonstrate their elemental properites a bit more. For example, try to avoid water when using a Fire Shield.

<img src="./party/readme/DRPR_FireShieldDemo_New.gif" width="500">

* 32 players is now the maximum amount of players possible per race. (There are some issues with this. I'd recommend not going above 23 players online currently. If you want absolute guaranteed stability online, use the 16 player limit branch build instead.)
* CHECK warnings now appear sooner. There are new CHECK warnings, as well.
* Insta-whip charges a little faster and drains rings much slower.
* EXP item lockout is gone, so use any item you can to win the race.
* You can now item spy opponent Ring Box slots.
* Speed Assist is removed.
* Sonic Booms are now completely consistent regardless of your positioning - no more needing to keep track of your speed and distance from 1st place to guess if you'll make it through a tripwire. 1st place still isn't really allowed to pass through them without an item, though.
* Items are no longer filtered by what the game thinks you need - you have access to all items at all times based on your distance from 1st place.
* Several MRs have been integrated, fixing some bugs, exposing more aspects of the game to lua, and allowing CPUs to use Ballhog!

There's a lot more... Check out the changelog included with the assets for a full list, along with descriptions and tips on how to use the new items!

## Disclaimers
* Online has been tested a fair bit. The 32-player version (this version) can indeed be played online, however, due to the large packet size required for so many players, some routers may not be able to properly connect to online games, and if your internet connection is dodgy, your game may crash. If you experience issues, please use the 16-player-limit branch instead.
* Battle mode has also been decently tested, although it features fewer new additions than Race mode does.

## How To Use

* Get the [latest copy](www.kartkrew.org) of Dr. Robotnik's Ring Racers installed on your computer.
* Download the assets needed for this build [here](https://github.com/supercoolsonic/PartyRacers/releases/).
* Make a copy of the Ring Racers install folder.
* Extract the assets into the directory of the copy of the install of Ring Racers.
* Leave the radioracer assets in the folder alongside the .exe, and overwrite the other three assets in the 'data' folder.
* Compile the build, place the ringracers_party.exe into the folder, and remove the vanilla .exe.
* Run the ringracers_party.exe to play.


## Credits
Butler Hyudoro sprites: modifications by YKJavi, original Hyudoro sprites by VelocitOni

Original Fancy Hyudoro mod here: https://mb.srb2.org/addons/fancy-hyudoros.8370/


Checker Wrecker: item made by Ashnal, sprites by Raivolt and Mr. Logan

Original Checker Wrecker mod here: https://mb.srb2.org/addons/the-checker-wrecker.5730/


Master Emerald: item made by RetroStation, sprites by Mitsuo.

Original Master Emerald mod here: https://mb.srb2.org/addons/master-emerald.5123/


Ring Gun, Egg Blaster, and Chameleon Blaster: original items made by RetroStation, Chameleon Blaster and its sounds are from Seventh Sentinel (credit to TehRealSalt, who's the lead programmer for that game), energy blast graphics by Velocit Oni

Original Eggsplosive Depot mod here: https://mb.srb2.org/addons/eggsplosive-depot.6041/


Armageddon Shield: item by DoMikoto ツ

Original mod here: https://srb2workshop.org/resources/armageddon-shield-item.172/


Time Stone: sprites by Mr. Logan, mod by JugadorXEI.

Original Time Travel mod here: https://mb.srb2.org/addons/time-travel.5860/


Mega Chopper: from Battle Plus by Snu. Touched-up sprites by me.

Original Battle Plus mod here: https://mb.srb2.org/addons/srb2kart-battle-plus-kl_bp-v2-0-pk3.2350/


Blinker Mine: sprites by ArtoMeister


Custom Sprites for Double Banana, Triple Banana, Quad Banana, Double Sneakers, Triple Sneakers, and Dual Jawz by Spee, Jin, and Momphi, originally used in Sunflower's Garden/Saturn/Blankart. Small modifications by me.

Saturn Build here: https://github.com/Indev450/SRB2Kart-Saturn

Blankart Build here: https://codeberg.org/NepDisk/blankart


Normal Shield, Yellow Spring, Blue Spring, Octus, Balkiry, Ring Bonus Box items by me, graphics by me, except the Normal Shield sprites, which are from SRB2. Item icons for Egg Blaster, Chameleon Blaster, and Ring Gun by me.

Pickpocket Hyudoro item icon sprites by me.


Eggmark and Chaos Emerald CHECK sprites from Battle Plus.

Signpost ribbon from Expanded Signposts mod for SRB2Kart.
Original Expanded Signposts mode here: https://mb.srb2.org/addons/expanded-signposts.4968/


Icedus, Sol, and Slicer sprites by Sieggy. Model render by AboAlrokDawn.

Swap Sticker concept by Sieggy and Javi, HUD sprites by Javi, track sprites by me.


Help with getting 32-player online stable: Pura/mileswolfgang
