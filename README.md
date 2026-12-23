# JF Native Controls • Touch 1.3.3-linux.13
PengVIn x86-64 ABI 1.6. Uses PengVIn's built-in RICO, with no TrueKeys or other companion mod required.

## Start here
Launch the original **PengVIn LSFG** after fully exiting any running game and launcher. This mod targets stock 0.3.1 (2aba0df3a036). Your existing keyboard profile is retained. The mod asks stock PengVIn to hide the pointer while the weapon or item wheel is active. Mouse selection still uses PengVIn's pointer tracking. A visible cursor request from another mod takes priority.

- Hotwiring uses your four movement keys for the left ring, including diagonals. Move the mouse for the right ring. The pink key cluster follows movement inside the left ring and returns to center when released. During hotwiring the mod requests an empty sprite for the stock left-stick prompt. Only the pink keys are drawn, with no background. If the game signature is unsupported the stock icon remains visible.
- The map shortcut tries normal opening first. If it stalls, the mod requests pause from gameplay and sends one paired controller confirmation when the pause actions match the recorded menu. Another key press, mouse button or scroll cancels the pending attempt. The retry expires after 1.75 seconds. The JF map messages report fallback attempts.

## Trunk, wheel and map
- F handles trunk and storage prompts. Hold Tab for Loadout. Search for Loadout to change its key together with the weapon wheel. Slots 1–4 have their own row.
- Hold Tab and press R to switch weapons/items. E equips the selected item. Assigning either primary key to the other action swaps them.
- Tap M to open the map or use Enter on the pause menu. F1 remains a fallback. Move the mouse to point, left drag to pan, left click to mark and scroll to zoom outdoors. The JF camera helpers require matching executable signatures. F2 → Mouse / Camera switches mouse following on or off for the session. WASD pans the map. Right opens locations, Up and Down browse them and Left closes the list. Search Map for the individual controls. Invite uses the extra option shared with other menus. A failed M shortcut can briefly show the pause menu during the retry. The regular map uses the game's cursor. Interior zoom and list hover differ from JF on Windows.
- F enters or exits a vehicle and operates Slim Jim. G smashes the window. Search for Zombix and Adrenaline to edit the quick slots. Focus mode / Action stays on CapsLock. Toggle and Exit are absent from F2. Their internal rules require the same action to be both active and inactive so they never fire and RICO does not assign a fallback key from L3. The fresh profile switches weapon tabs with R and equips with E. The installed profile has those keys swapped.
- Search Eat for the shared held-item binding, WAiNK IT for the scanner's Study key, and Stow for Space on context confirmations. These use shared game actions and may also affect other prompts. The held-item and stash actions are inferred and still need in-game confirmation.

## Vehicle radio
Hold the radio key (X by default). Scroll up toward Vehicle and down toward On Demand. Search Radio in F2 under Vehicles. Tab moves to the previous vehicle option and E moves to the next. Search Previous option to change Tab. Q and E still control station selection and volume where supported. R toggles power and also defaults to the next tab where available. Adjust both rows if you want to move both functions. Radio power shares the non-weapon-wheel use action. Restart after saving.

F2 uses native pixel tiles at 1440p and 4K. Above 4096 pixels on either axis or if canvas allocation fails, it uses the host overlay.

## Controls
- Move with WASD. PengVIn also uses these keys for driving. Keep the four movement keys exclusive. Aircraft yaw uses Z and C.
- Press F2 to open the five-tab JF panel. Hover over a keyboard or mouse button to preview its actions. Click it to keep the selection. Click an action in the right column to jump to its row.
- Settings → All actions includes specialized controls. Search also includes hidden actions. Ctrl+F2 is the recovery shortcut.
- Click a slot to change it. Use + for an alternate, right click to remove one key, the circular arrow for defaults and X to clear a row. Scroll over +N for additional keys. Restart to apply. For single-key and conditional rules the alternate relays the primary key and can also trigger its other actions. Use an unused alternate. Clearing a row may allow a built-in host fallback.
- Mouse / Camera adjusts phone sensitivity, dot color and opacity. Steering controls steering speed. Settings changes list visibility and panel position. LAB controls the gym. These settings last for the session.
- Middle click opens the phone. Move the mouse to see the dot. Left click taps, hold and move to drag, use the wheel to scroll and right click to go back. F3 toggles phone tracking. Keep MiddleClick, Enter and Esc for phone, accept and cancel.
- Hold Mouse 4 and move horizontally while driving to steer with A/D pulses.
- Exercise controls or known prompts activate the gym automatically. Hold RMB and move up or down. PengVIn displays its original typing prompts. Tap LMB or the Lift / Gym effort key (F on the current machine, E in the fresh profile).
- F4 remains an optional override. F2 → LAB offers Automatic, Always on and Off.

## Installation
For a fresh install close the game, PengVIn and TrueKeys. Run python3 install.py from the distribution folder. Requires Python 3.11+, configured game and mods directories, and PengVIn's keyboard and mouse setting enabled. The installer backs up settings, enables RICO with jf-touch.txt and disables the earlier jf-controls mod. If a known TrueKeys loader is detected it offers to restore the original DLL. Leave TrueKeys disabled. To undo a fresh install run python3 install.py --restore. This restores backed-up settings, replacing any later changes. The profile is retained.

This update has also been installed directly on the development machine. Use the PengVIn LSFG shortcut there. Do not run the installer again over an existing install.

## Scope and verification
Gym input uses PAD::SET_CONTROL_VALUE_NEXT_FRAME from PengVIn. Automatic prompt recognition and the game's response to pressure need live testing. The stock host still displays the typing prompt. The panel follows the downloaded JF source layout. The panel uses Cairo with condensed bold type, falling back to host text when canvases are unavailable. Some unnamed prompts use descriptive labels based on the RICO profile comments. The profile uses all 36 conditional slots in the installed RICO version. Adding more distinct conditions may drop a later shortcut. Full vehicle detection, scope smoothing and other custom minigames are outside this build. See untranslated.txt.

Based on jfmmm's GPL JF PC Native Controls 1.3.3 at d0c7879795ae853cf8e7224a59cb2d51a32fca97. Upstream https://git.gtahub.st/jfmmm/jf-pc-native-controls
Build and test with bash source/port/build.sh from the distribution root. Requires GCC, Cairo development headers, pkg-config, Rust stable and installed PengVIn headers. Optionally supply the matching game_scarlett_master.exe as the first argument for offline phone signature verification.


The generated action and keyboard tables are included. To regenerate them, run python3 catalog.py /path/to/jf-pc-native-controls in source/port. The generator reads the upstream English labels, binding groups and keyboard coordinates. groups.txt maps PengVIn actions to display names. specialized.txt selects the rows hidden in Standard. The profile itself is unchanged by catalog generation.

