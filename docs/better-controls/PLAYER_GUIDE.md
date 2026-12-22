# Better controls: player guide

This version of Zero Hour adds a smoother camera, more zoom out, a few hotkeys
and larger text on high resolution screens. It also fits itself to your screen.
You can turn on WASD camera movement if you like. The right mouse button and all
letter keys work as before.

It only changes what you see and how you give input. It does not change the
game rules.

## Screen size

You do not need to set anything. The game reads the size of your main screen and
runs in a window without a border that covers it. This works the same on a
1080p, 1440p, 4K or wide screen. The screen does not change mode, so Alt + Tab
does not turn it black.

In this mode:

- The resolution box in the game options is greyed out. The resolution you saved
  before is kept.
- The brightness slider has no effect. Windows only allows it in fullscreen.

To get the old fullscreen back, add `BorderlessWindow = no` to `Options.ini`.
Then you can choose the resolution in the game options again. A weak PC can do
this to run at a lower resolution. The start options `-win`, `-fullscreen`,
`-xres` and `-yres` also switch the automatic mode off.

## Smoother picture

The game now draws the screen up to 120 times a second, or your screen's refresh
rate if that is lower. Before, it was 30. The game itself runs at the same speed.

The camera, the mouse and the building preview move more smoothly. Units still
move in 30 steps a second.

To change it, add `MaxRenderFps = 60` (or another number from 30 up) to
`Options.ini`. `30` gives the old behavior. During a game, Ctrl + Numpad Plus and
Minus change it too. A weak PC may not reach the number; the game speed stays
normal as long as it reaches 30.

## Keys

| Key | What it does |
|---|---|
| F11 | WASD camera on or off (until you close the game) |
| , (comma) | Turn the camera left while held |
| . (period) | Turn the camera right while held |
| Home | Reset the camera |
| ` (key left of 1) | Select the next idle worker |

Old keys still work. For example, the number pad turns and zooms the camera,
and Ctrl + I also selects an idle worker.

## WASD camera (optional)

WASD is **off** unless you turn it on with F11 or with `CameraWASD = yes`.

While it is on, W, A, S and D move the camera. To use the command on one of
these letters, hold **Shift** and press the letter. For example, Stop is
Shift + S and attack move is Shift + A. Press Shift before the letter.

WASD uses the key **positions**. On a French keyboard these are Z, Q, S, D. It
also works while you hold Ctrl (force fire) or Alt (waypoints). In menus and in
chat the letters work as normal.

## Settings

Close the game. Open this file in Notepad:

`Documents\Command and Conquer Generals Zero Hour Data\Options.ini`

Make a copy of the file first. Then add the lines you want. Each setting goes on
its own line. You only need the lines that you want to change.

| Setting | Default | Values | What it does |
|---|---|---|---|
| `BorderlessWindow` | `yes` | yes, no | The game covers your screen at its own size |
| `MaxRenderFps` | screen, max 120 | 30 to 1000 | How often the screen is drawn |
| `CameraWASD` | `no` | yes, no | WASD moves the camera |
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
BorderlessWindow = no
MaxRenderFps = 30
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

Text only changes if the **game** runs at 1440p or higher. By default the game
runs at the size of your screen, so a 4K screen gets the larger text.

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
