# Better controls: test plan and results

Base commit: `487357021` (origin/main). Preset: `vc6-releaselog`. Dated
22 December 2026.

## Automated and compile checks

| Check | Result |
|---|---|
| Zero Hour, clean build | Passed |
| Generals, clean build | Passed |
| Headless replay check, 10 Zero Hour replays from `GeneralsReplays` (VC6), new exe | 10 of 10, exit code 0 |
| Same replays, unmodified build of the base commit | 10 of 10, exit code 0 |

The replay check shows that game logic still matches the recorded games. It does
not exercise the camera, the hotkeys or the text.

Replays ran one at a time on one core at below normal priority. Builds used two
compile jobs on four logical processors at below normal priority.

Note: ninja cannot track header files with VC6. After a header change, build
with `--clean-first`, or old object files stay.

## In the game

**Not tested.** The game was not started with a window, no key was pressed and no
screen was looked at, because other tasks had games running on this PC.
Everything about behaviour in the game comes from reading the code. Please use
the checklist below.

## Manual checklist

Render rate (not yet seen on screen):

- [ ] The counter at the top left reaches 120. A timer in game runs at real speed.
- [ ] The speed slider at 60 still doubles the game speed.
- [ ] Menus, moving background, videos and animations do not run fast.
- [ ] A campaign cutscene and pause behave as before.

Borderless window (not yet seen on screen):

- [ ] Start with no options: the menu fills the screen, with no mode switch.
- [ ] Alt + Tab away and back. Win + D, then restore from the taskbar.
- [ ] Videos, the moving menu background and the control bar look right.
- [ ] Edge scrolling works on all four sides.
- [ ] The resolution box is greyed out. `Options.ini` keeps its `Resolution`.
- [ ] With `BorderlessWindow = no` the game starts fullscreen as before.

Start a skirmish with one easy opponent.

Camera
- [ ] Without F11, W, A, S, D give the same commands as the old game.
- [ ] Press F11. W, A, S, D move the camera. Two keys together move diagonally, not faster.
- [ ] The camera starts and stops softly, and still feels quick enough.
- [ ] Arrow keys and screen edges still work. Right mouse drag as before.
- [ ] Mouse wheel zooms out further than before. Screen edges show terrain, no
      black or missing areas, also at the map border.
- [ ] Home resets. Comma and period turn. ` selects an idle worker.

Keys
- [ ] Select a unit: Shift + S stops it, Shift + A gives attack move.
- [ ] Plain W, A, S, D never give a command.
- [ ] Select a dozer or barracks: Shift + the letter presses the button.
- [ ] Press F11 again. A and S work as in the old game.

Stuck camera
- [ ] Hold W, press Alt + Tab, release, return. The camera stands still.
- [ ] Hold W, press Enter (chat), release. The camera stands still. Typing w, a,
      s, d writes letters.
- [ ] Hold D, open the menu with Esc, release, close. The camera stands still.

Other
- [ ] Watch a replay: WASD and zoom work.
- [ ] Campaign mission with a cutscene: the cutscene looks as before, and the
      camera moves normally afterwards.
- [ ] At 3840x2160: money, tooltips, messages and buttons are readable and nothing
      is cut off.
- [ ] Frame rate when zoomed far out is still good.

Multiplayer
- [ ] All players use the same exe.
