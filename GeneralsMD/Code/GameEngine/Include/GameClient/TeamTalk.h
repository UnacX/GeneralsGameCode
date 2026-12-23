/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 TheSuperHackers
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

// FILE: TeamTalk.h ///////////////////////////////////////////////////////////
// Fixed messages between a human player and allied AI players.

#pragma once

#include "Common/MessageStream.h"

class DisplayString;
class Player;

// Sent over the network as an integer argument of MSG_TEAM_TALK.
enum TeamTalkRequest CPP_11(: Int)
{
	TEAM_TALK_HELP_ME,
	TEAM_TALK_ATTACK_WITH_ME,
	TEAM_TALK_ATTACK_HERE,
	TEAM_TALK_HOLD_BACK,

	TEAM_TALK_COUNT
};

/** Called by the game logic on every PC. It only changes what is on screen,
	* so it cannot cause a mismatch. */
void TeamTalkReceive( Player *sender, Int request, const Coord3D &pos );

/** Draws the "Team" button and its menu. */
void TeamTalkDraw();

/** Handles clicks on the menu. Must be attached before the MetaEventTranslator,
	* which turns raw mouse buttons into game clicks. */
class TeamTalkTranslator : public GameMessageTranslator
{
public:
	TeamTalkTranslator();
	virtual ~TeamTalkTranslator() override;
	virtual GameMessageDisposition translateGameMessage( const GameMessage *msg ) override;
};
