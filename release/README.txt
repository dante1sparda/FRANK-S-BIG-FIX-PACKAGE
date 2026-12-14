==============================================================
  FRANK'S SPECIAL PACKAGE  v1.0
  In-game mod menu + cheats for
  Dead Rising 2: Off the Record  (PC / Steam)
==============================================================

WHAT IT ADDS
------------
An in-game menu (press F5) with these options:

  God Mode               Health stays full. Works live and can be turned
                         off again in the middle of the game.
  Infinite Money + PP    Sets money and PP to 999,999,999. They stay at that
                         value when you turn it off, and a save made while
                         it is on keeps it.
  Ghost Mode             Zombies can't see you.
  Unlimited Durability   Weapons never break. In testing this also stops
                         ammo from running out.
  Unlimited Survivor HP  Survivors you escort don't lose health.


REQUIREMENTS
------------
1. Dead Rising 2: Off the Record, Steam version, on Windows.
   (Tested with the Steam deadrising2otr.exe, 10,245 KB, on Windows 11.)

2. OffTheRecordPatch - a separate mod by another author, NOT included here.
   You need its three files:  dinput8.dll, OffTheRecordPatch.asi and
   OffTheRecordPatch.ini.
   God Mode, Infinite Money + PP and Ghost Mode work by switching on that
   mod's own cheat flags, and the framerate unlock also comes from it.
   Only the tested version works: OffTheRecordPatch.asi must be 72,704
   bytes. With any other version those three cheats switch themselves off
   (the log says "different version").

3. Only if you build from source: Visual Studio 2022 Build Tools with the
   "Desktop development with C++" workload.


INSTALLATION
------------
Game folder (usually):
  C:\Program Files (x86)\Steam\steamapps\common\Dead Rising 2 Off the Record\

STEP 1 - Install OffTheRecordPatch
  Copy dinput8.dll, OffTheRecordPatch.asi and OffTheRecordPatch.ini into
  the game folder, then open OffTheRecordPatch.ini and set:
      FPSLimit = 0          (0 = no cap, or pick a number such as 144)
      Borderless = true
  The framerate is set HERE. This mod's own framerate option is off.

STEP 2 - Get binkw32.dll (skip if release\binkw32.dll is already included)
  Run build.bat in the DROTR_Mod folder. If it can't find the compiler,
  open "x86 Native Tools Command Prompt for VS 2022" from the Start menu,
  go to the DROTR_Mod folder and run build.bat there.
  It must be a 32-bit (x86) build, because the game is 32-bit.
  Result: release\binkw32.dll

STEP 3 - Install Frank's Special Package
  a) In the game folder, RENAME the original binkw32.dll to
     binkw32_original.dll.   <- do this BEFORE copying ours!
  b) Copy release\binkw32.dll  into the game folder.
  c) Copy release\DROTR_Mod.ini into the game folder.
  d) Do NOT replace xlive.dll. The original one must stay.

STEP 4 - Turn the menu on
  Open DROTR_Mod.ini in Notepad and make sure it says:
      [Overlay]
      EnableOverlay=1

STEP 5 - Launch the game through Steam.

The game folder should now contain (besides the normal game files):
  binkw32.dll            <- ours
  binkw32_original.dll   <- the original, renamed
  DROTR_Mod.ini
  dinput8.dll, OffTheRecordPatch.asi, OffTheRecordPatch.ini
  xlive.dll              <- the ORIGINAL, untouched


CONTROLS
--------
  F5   open / close the menu
  F6   move up
  F7   move down
  F8   switch the selected option ON / OFF

The menu only reacts while the game window is in front, and it closes when
you alt-tab. Arrow keys and Enter are not used on purpose: the game already
binds them (for example, Down drops your item).


SETTINGS (DROTR_Mod.ini)
------------------------
  [Overlay]
  EnableOverlay=1          1 = menu available, 0 = mod does nothing visible

  [ModMenu]
  MenuKey=0x74             F5
  UpKey=0x75               F6
  DownKey=0x76             F7
  SelectKey=0x77           F8
  (Values are Windows virtual-key codes in hex.)

  [Framerate]
  ExperimentalFPSPatch=0   Leave at 0. It rewrites timing values that were
                           found by guessing, and OffTheRecordPatch already
                           handles the framerate properly.


KNOWN LIMITS
------------
- No FPS counter. Use Steam's in-game FPS counter instead.
- No free camera or no-clip yet.
- Unlimited Durability and Unlimited Survivor HP become available about 15
  seconds after the game starts. Switching them on before that does nothing.
- Money and PP are not restored when you switch the cheat off.
- If the menu doesn't appear, the game may be in true fullscreen. Use
  Borderless = true in OffTheRecordPatch.ini.


TROUBLESHOOTING
---------------
Look at DROTR_Mod.log in the game folder after a run. Useful lines:
  "binkw32_original.dll OK"        the original was found and loaded
  "Overlay + menu enabled"         EnableOverlay is on and the menu started
  "Durability: 0x..." and
  "SurvivorHP: 0x..."              those two cheats were found in memory
  "OffTheRecordPatch.asi is not loaded"
                                   dinput8.dll / the .asi are missing
  "... is a different version"     wrong OffTheRecordPatch.asi (see above)
The first log line shows the internal build number (v1.6) - that is normal.

Game won't start, or an "ordinal not found" error:
  Make sure the ORIGINAL xlive.dll is back in the game folder (Steam >
  right-click the game > Properties > Local Files > Verify integrity of
  game files restores it), and that binkw32_original.dll exists.

Something crashes: set EnableOverlay=0 and try again. If it is still
unstable, remove our binkw32.dll (see Uninstall) to confirm it is this mod.


UNINSTALL
---------
1. Delete our binkw32.dll from the game folder.
2. Rename binkw32_original.dll back to binkw32.dll.
3. Delete DROTR_Mod.ini and DROTR_Mod.log.
(OffTheRecordPatch is separate: delete dinput8.dll, OffTheRecordPatch.asi
 and OffTheRecordPatch.ini if you want that gone too.)


NOTES AND CREDITS
-----------------
For single-player use with your own copy of the game. Nothing on disk is
modified: the original binkw32.dll is only renamed, and every change is made
in memory while the game runs.

God Mode, Ghost Mode and Infinite Money + PP use the cheat flags of the
OffTheRecordPatch mod - credit to its author. The Unlimited Durability and
Unlimited Survivor HP patterns come from a Cheat Engine table for this game.
Written with help from Claude (Anthropic).
