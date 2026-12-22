# Better controls: changelog

## Added

- The screen is drawn at up to 120 frames per second while the game speed stays
  the same (`MaxRenderFps`).
- The game runs as a borderless window at the size of your screen by default
  (`BorderlessWindow`).

* Optional WASD camera movement, off by default. With it on, Shift + letter gives
  the command.
  F11 switches it.
* Hotkeys: comma and period rotate, Home resets the camera, ` selects the next
  idle worker.
* Zoom out up to 150 percent of the old limit by default (100 to 250).
* Settings: `CameraWASD`, `CameraSmoothScroll`, `CameraMaxZoomOut`,
  `CameraNewHotkeys`, `HighResolutionTextScale`.

## Changed

* Key and screen edge scrolling ease in and out. Diagonals are not faster.
* With Control Bar Pro, text keeps growing from 1440p upwards.
* The game starts and resets the camera at the new zoom limit.

## Fixed

* Screen edge scrolling works in the borderless window.
- The logging build no longer stops with an "Assertion Failure" box for errors in
  the game data. They are still written to the log (Zero Hour).
- The fog of war data is released before the ground is set up again.

* A direction key whose release was lost (focus change, chat, cutscene) no longer
  keeps the camera moving.
