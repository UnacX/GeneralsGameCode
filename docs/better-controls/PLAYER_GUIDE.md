# Better controls: player guide

This version of Zero Hour adds WASD camera movement, a smoother camera, more
zoom out, a few hotkeys and larger text on high resolution screens.

It only changes what you see and how you give input. It does not change the
game rules.

## The most important change

**W, A, S and D now move the camera.**

To use the command on one of these letters, hold **Shift** and press the letter.

| You want | Before | Now |
|---|---|---|
| Stop | S | Shift + S |
| Attack move | A | Shift + A |
| A button that shows W, A, S or D | the letter | Shift + the letter |

In the English game many buttons use these letters. Examples: Attack Move and
Ambulance (A), Stop, Scorpion and Sniper (S), Construction Dozer and Demo Trap
(D). The button text still shows the letter. Add Shift.

Press Shift **before** the letter. If you hold W first and then press Shift, the
camera keeps moving.

If you do not like this, press **F11**, or turn it off for good (see below).

## Keys

| Key | What it does |
|---|---|
| W, A, S, D | Move the camera up, left, down, right |
| Arrow keys | Move the camera, as before |
| Shift + W, A, S, D | The command of that letter |
| F11 | WASD camera on or off (until you close the game) |
| , (comma) | Turn the camera left while held |
| . (period) | Turn the camera right while held |
| Home | Reset the camera |
| ` (key left of 1) | Select the next idle worker |

Old keys still work. For example, the number pad turns and zooms the camera,
and Ctrl + I also selects an idle worker.

WASD uses the key **positions**. On a French keyboard these are Z, Q, S, D.

WASD also works while you hold Ctrl (force fire) or Alt (waypoints).

In menus and in chat the letters work as normal.

## Settings

Close the game. Open this file in Notepad:

`Documents\Command and Conquer Generals Zero Hour Data\Options.ini`

Make a copy of the file first. Then add the lines you want. Each setting goes on
its own line. You only need the lines that you want to change.

| Setting | Default | Values | What it does |
|---|---|---|---|
| `CameraWASD` | `yes` | yes, no | WASD moves the camera |
| `CameraSmoothScroll` | `yes` | yes, no | Camera starts and stops softly. Diagonal is not faster than straight |
| `CameraMaxZoomOut` | `150` | 100 to 250 | How far you can zoom out, in percent of the old limit |
| `CameraNewHotkeys` | `yes` | yes, no | The comma, period, Home and ` keys |
| `HighResolutionTextScale` | `yes` | yes, no | Larger text at 1440p and 4K with Control Bar Pro |

Example:

```
CameraMaxZoomOut = 180
CameraSmoothScroll = no
```

### Get the old game back

```
CameraWASD = no
CameraSmoothScroll = no
CameraMaxZoomOut = 100
CameraNewHotkeys = no
HighResolutionTextScale = no
```

F11 still switches WASD on with these lines.

## Camera speed

WASD, the arrow keys and the screen edges use the **Scroll Speed** slider in the
game options. If the camera is very slow, move that slider up. In `Options.ini`
it is called `ScrollFactor`. A value of `0` is the slowest possible speed.

## Zoom out

The game now starts zoomed out to your limit. Use the mouse wheel to zoom in.
The Home key goes back to your limit.

Campaign cutscenes keep the old height.

A high limit draws more ground. This needs more work from your PC.

## Text size on a 4K screen

Text only changes if the **game** runs at 1440p or higher. Your screen size alone
does not matter. If your game runs at 1920x1080 on a 4K screen, nothing changes.
To get sharp text, pick 3840x2160 in the game options.

Without Control Bar Pro, the game already made text larger. It is unchanged.

With Control Bar Pro, text stopped growing too early. This version fixes that.
The text now has the same size on the screen as at 1080p.

**Using a Control Bar Pro package made for 1440p or 4K?** Those packages already
have larger text. Set `HighResolutionTextScale = no`.

You can still set `ResolutionFontAdjustment` as before.

## Install

1. Find your Zero Hour game folder (the folder with `generalszh.exe` or `Generals.exe`).
2. Copy the new `generalszh.exe` into it with a **new name**, for example
   `generalszh-controls.exe`. Do not replace any file.
3. Start `generalszh-controls.exe`.

## Undo

Delete `generalszh-controls.exe`. Then remove the lines you added to
`Options.ini`, or restore your copy.

## Multiplayer

All players should use the **same exe**. These changes do not touch the game
rules, but different builds of this community code can still go out of sync.
