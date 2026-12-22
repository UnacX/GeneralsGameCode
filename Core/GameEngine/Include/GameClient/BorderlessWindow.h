/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 TheSuperHackers
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

#include "Lib/BaseType.h"

// TheSuperHackers @feature Runs the game as a borderless window that covers the screen at its current
// resolution, so that no display mode switch happens. See docs/better-controls/PLAYER_GUIDE.md
namespace borderless
{

// True unless the player turned it off with BorderlessWindow = no in Options.ini, chose a display mode
// on the command line (-win, -fullscreen, -xres, -yres), or runs without a window (-headless).
Bool isActive();

// Size in pixels of the primary screen, which the game window is created on.
void getScreenSize(Int *width, Int *height);

// Frames per second to draw when the player did not choose: the screen refresh rate, at most 120.
Int getDefaultRenderFps();

} // namespace borderless
