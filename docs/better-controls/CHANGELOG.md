# Better controls: changelog

## Added

* WASD camera movement, on by default. Shift + letter gives the old command.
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

* A direction key whose release was lost (focus change, chat, cutscene) no longer
  keeps the camera moving.
