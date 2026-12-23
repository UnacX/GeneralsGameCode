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

// Records what happens in a skirmish or multiplayer match and writes a report page after it.
// It only READS the game state. It must never change anything that the simulation uses,
// because players without this code would then get a mismatch.

#pragma once

class Object;
class Player;

namespace MatchReport
{
	void update();	///< Call once per logic frame.
	void finish();	///< Call before the game data is cleared. Writes the report.
	void shutdown();	///< Call when the program closes. Opens the last report of this session.
	void objectLost(const Object *victim);	///< A unit or building was destroyed.
	void freeMoney(const Player *player, Int amount);	///< Money given by a script, not harvested.
}
