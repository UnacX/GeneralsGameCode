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

// TheSuperHackers @feature Player settings and key state for the improved camera controls.
// Everything here is client side only. Game logic must never read it, because every player
// may use different settings in the same multiplayer match.
// See docs/better-controls/ for the player guide and the design.

#pragma once

#include "GameClient/KeyDefs.h"

namespace cameracontrols
{

// What the current press of a W, A, S or D key is used for. Decided when the key goes down,
// so that pressing or releasing Shift while the key is held does not change its meaning.
enum KeyUse CPP_11(: Int)
{
	KEYUSE_NORMAL,  ///< Not a camera key right now. Handled like in the original game.
	KEYUSE_CAMERA,  ///< Moves the camera. Must not issue a command.
	KEYUSE_COMMAND  ///< Shift + letter. Issues the command of the plain letter.
};

enum Direction CPP_11(: Int)
{
	DIRECTION_NONE = -1,
	DIRECTION_UP = 0,
	DIRECTION_DOWN,
	DIRECTION_LEFT,
	DIRECTION_RIGHT,

	DIRECTION_COUNT
};

Bool isWASDEnabled();
void toggleWASD();                ///< Changes the setting until the game is closed.
Bool isSmoothScrollEnabled();
Bool areNewHotkeysEnabled();
Real getMaxZoomOutFactor();       ///< 1.0 is the original camera height limit.

Direction getWASDDirection(Int key);
void decideKeyUse(Int key, Int keyState); ///< Call once when a key goes down.
KeyUse getKeyUse(Int key);

} // namespace cameracontrols
