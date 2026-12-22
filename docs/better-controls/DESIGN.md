# Better controls: technical design

Scope: camera input, camera feel, zoom limit, a few hotkeys and text scaling.
Everything is client side. Unit motion interpolation is deliberately not part of
this work.

## Architecture

```mermaid
flowchart TD
    KB[Keyboard device] -->|MSG_RAW_KEY_DOWN / UP| W
    W[10 WindowTranslator<br>text boxes and script lock consume keys] --> M
    M[20 MetaEventTranslator<br>decides KeyUse for W A S D] --> H
    H[25 HotKeyTranslator<br>command buttons, on key up] --> L
    L[60 LookAtTranslator<br>camera keys, eased scrolling] --> C
    C[70 CommandTranslator<br>idle worker, commands]
    L -->|userScrollBy| V[W3DView]
    O[(Options.ini)] --> S[cameracontrols settings]
    S --> M
    S --> H
    S --> L
    S --> V
```

### Why the key use is decided in MetaEventTranslator

The original chain has two consumers ahead of the camera:

* `MetaEventTranslator` turns S into STOP and destroys the key down.
* `HotKeyTranslator` presses a command button on key **up** and destroys that
  message. Handling WASD only in `LookAtTranslator` would lose the key up and
  leave the camera moving.

So the first of them classifies the press (`cameracontrols::decideKeyUse`):

| Situation at key down | KeyUse | MetaEvent | HotKey | LookAt |
|---|---|---|---|---|
| WASD off, or shell or quit menu open | NORMAL | as original | as original | ignores |
| Shift only | COMMAND | ignores Shift | ignores Shift | ignores |
| CommandMap binds key + these modifiers | NORMAL | runs binding | as original | ignores |
| anything else | CAMERA | skips | skips | scrolls |

The decision is stored until the next key down, so releasing or pressing Shift
during a hold cannot change what the release does.

Text boxes need no special case here: `WindowTranslator` consumes the key first.

### Stuck key protection

A key release can get lost: focus loss (`Keyboard::resetKeys` only emits releases
for modifier keys), chat opened while a key is held, or a script that disables
input. `LookAtTranslator::releaseLostKeys` checks every frame that each held
direction is still down (`Keyboard::isKeyHeld`) and that no text box has focus.
`resetModes` now also forgets the direction keys. Both also fix this for the arrow
keys, where the problem already existed.

### Smooth scrolling

Keys and screen edges produce a direction. It is normalised, then the velocity
approaches it exponentially: `v += (target - v) * (1 - exp(-dt / tau))`, with
tau 0.07 s when starting and 0.05 s when stopping. `dt` comes from
`FramePacer::getBaseOverUpdateFpsRatio`, so the result does not depend on the
frame rate. Right-button drag scrolling is unchanged: its speed already follows
the mouse.

Wheel zoom was already eased by `W3DView::zoomCameraToDesiredHeight`, so it is
unchanged.

### Zoom limit

`View::getUserMaxHeightAboveGround` = original maximum x `CameraMaxZoomOut`,
only while the user controls the camera. The original maximum
(`m_maxHeightAboveGround`) stays as it was, so script zoom values, bookmarks and
replay camera values keep their meaning.

* When a scripted camera takes over, a higher camera is first brought back to the
  original maximum (`W3DView::setUserControlled`).
* `MaxCameraHeight` itself is not changed: it also sets the camera distance, and
  so the view geometry.
* Above 120 percent, the larger terrain draw area (already used for low camera
  pitch) is used all the time. It depends on the setting, not on the current
  height, to avoid rebuilding terrain while zooming. The far clip plane follows
  the draw area by itself.

### Text scaling

The default method (`ClassicNoCeiling`) already grows with resolution.
Control Bar Pro forces `Classic`, which stops at 2x. For that method only, and
only from a height of 1440, `GlobalLanguage::adjustFontSize` multiplies by
height / 1080. So 2160p text has the same screen proportion as 1080p text.
1080p and 1200p are unchanged.

Limit: the game cannot tell which resolution a Control Bar Pro package was made
for. Packages made for 1440p or 4K need `HighResolutionTextScale = no`.

## Borderless window

`borderless::isActive()` decides once per start. It is off for `-headless`, for
`-win`, `-fullscreen`, `-xres` or `-yres`, and for `BorderlessWindow = no`.
When it is on, `WinMain` creates a popup window of the primary screen size, and
`GlobalData` uses windowed mode at that size. The saved `Resolution` is not
written, because the options menu disables the box. Moving and resizing the
window is blocked and the quit question is kept, as in fullscreen.

## Render rate

The engine already runs logic and drawing separately when a logic time scale is
set. `FramePacer` now has a render cap next to the fps limit. While the cap is
higher, the fps limit is used as the logic rate, so the skirmish speed slider and
scripted speed changes keep their meaning. Network games take the logic rate from
the network, as before. The frame rate that is sent to other players is clamped
to 30 by the existing run ahead code.

Code that counts drawn frames uses `FramePacer::isGameRateTick()`: screen
fades, cinematic text, credits, radar attack glow, explosion lights and the
guard hint.

`feat/smooth-unit-motion` also changes `OptionPreferences.h` and `.cpp`. Merging
the two needs both sets of getters.

## Changed files

| File (under `Core/`) | Change and reason |
|---|---|
| `.../GameClient/CameraControls.h/.cpp` | New. Settings and the KeyUse decision in one place |
| `GameEngine/CMakeLists.txt` | Adds the new files |
| `.../MetaEvent.cpp` | Decides KeyUse, skips camera keys, strips Shift for commands |
| `.../HotKey.cpp` | Same rules for command buttons |
| `.../LookAtXlat.h/.cpp` | WASD, easing, lost key release, new hotkeys, F11 |
| `.../Keyboard.h` | `isKeyHeld` |
| `.../View.h/.cpp` | Player zoom limit |
| `.../W3DView.cpp` | Uses the limit, scripted camera clamp, terrain draw area |
| `.../OptionPreferences.h/.cpp` | Five settings |
| `.../GlobalLanguage.h/.cpp` | High resolution text scale |

The code is in `Core`, so it applies to Generals and Zero Hour.

## Decisions and rejected alternatives

| Decision | Rejected | Why |
|---|---|---|
| Shift + letter for displaced commands | Ctrl, Alt | Ctrl is force fire and has bindings; Alt is waypoints. Shift + these letters was unused |
| Ctrl / Alt + WASD still moves | ignore | Panning while force firing or placing waypoints |
| Physical key positions | letters | WASD shape stays on every layout |
| Settings in Options.ini | GlobalData fields | One place for both games, no INI data change |
| New defaults in code | CommandMap.ini | No game data files to install |
| Comma and period rotate | Q and E | Q selects all and E selects matching units |
| F11 toggle, not saved | write Options.ini | A game hotkey should not rewrite the user's file |
| Extended limit as start and reset height | keep old start height | Original rule: the default is fully zoomed out |

The new keys are handled after `MetaEventTranslator`. A CommandMap entry without
modifiers on the same key therefore wins automatically.

## Multiplayer safety

* No file under `GameLogic/` is changed.
* No logic random number is used. No network message type or argument changes.
  The only new message source is the ` key, which emits the existing
  `MSG_META_SELECT_NEXT_IDLE_WORKER`, the same as Ctrl + I.
* The settings live in `cameracontrols` and `GlobalLanguage`. Game logic does not
  read them, and they are not part of any CRC.
* Camera position, height and terrain draw area already differ between players in
  the original game (window size, zoom, pitch).
* In single player and skirmish, the replay camera records the camera position,
  as before. A replay recorded zoomed far out stores those values.

All players should still use the same exe.

## Known limits

* The F11 and new-hotkey messages are English text in code.
* The new keys are not listed in the in-game keyboard options.
* Rebinding camera keys is not supported. A CommandMap binding on a plain WASD
  letter moves to Shift + letter while WASD is on.
