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

// FILE: TeamTalk.cpp /////////////////////////////////////////////////////////
// Fixed messages between a human player and allied AI players.

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/Player.h"
#include "Common/PlayerList.h"

#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GameFont.h"
#include "GameClient/InGameUI.h"
#include "GameClient/TeamTalk.h"
#include "GameClient/View.h"

#include "GameLogic/GameLogic.h"

namespace
{

const Int FONT_SIZE = 11;
const Int PADDING = 6;
const Int BUTTON_WIDTH = 150;
const Int BUTTON_HEIGHT = 26;
const Int TOP = 90;									// below the money and timers at the top of the screen
const UnsignedInt SEND_COOLDOWN_MS = 3000;

// Button 0 opens and closes the menu. Buttons 1.. are the requests, in TeamTalkRequest order.
const Int BUTTON_COUNT = TEAM_TALK_COUNT + 1;

const WideChar *const BUTTON_TEXT[BUTTON_COUNT] =
{
	L"Team", L"Help me!", L"Attack with me", L"Attack here", L"Hold back"
};

DisplayString *s_labels[BUTTON_COUNT] = { nullptr };
Bool s_menuOpen = FALSE;
Bool s_pickingTarget = FALSE;				// "Attack here" was pressed, the next click on the map is the target
Bool s_swallowLeftUp = FALSE;				// we used a button down, so the matching button up is ours too
UnsignedInt s_lastSendTime = 0;

Bool isAlliedWith( Player *a, Player *b )
{
	return a->getRelationship( b->getDefaultTeam() ) == ALLIES;
}

Bool isAIAlly( Player *ai, Player *human )
{
	return ai != human && ai->isSkirmishAIPlayer() && ai->isPlayerActive() && isAlliedWith( human, ai );
}

/// The menu is only for a living human player with at least one AI ally in a running game.
Bool isAvailable()
{
	if (TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isInReplayGame())
		return FALSE;

	if (ThePlayerList == nullptr || TheInGameUI == nullptr || !TheInGameUI->getInputEnabled())
		return FALSE;

	Player *local = ThePlayerList->getLocalPlayer();
	if (local == nullptr || !local->isPlayerActive())
		return FALSE;

	Int i;
	for (i = 0; i < ThePlayerList->getPlayerCount(); ++i)
	{
		if (isAIAlly( ThePlayerList->getNthPlayer( i ), local ))
			return TRUE;
	}
	return FALSE;
}

/// The buttons are in one column at the right edge of the screen.
void getButtonRect( Int button, IRegion2D &rect )
{
	rect.lo.x = TheDisplay->getWidth() - BUTTON_WIDTH - PADDING;
	rect.lo.y = TOP + button * (BUTTON_HEIGHT + PADDING);
	rect.hi.x = rect.lo.x + BUTTON_WIDTH;
	rect.hi.y = rect.lo.y + BUTTON_HEIGHT;
}

/// Returns the visible button at this screen position, or -1.
Int findButton( const ICoord2D &mouse )
{
	const Int visible = s_menuOpen ? BUTTON_COUNT : 1;
	Int i;
	for (i = 0; i < visible; ++i)
	{
		IRegion2D rect;
		getButtonRect( i, rect );
		if (mouse.x >= rect.lo.x && mouse.x < rect.hi.x && mouse.y >= rect.lo.y && mouse.y < rect.hi.y)
			return i;
	}
	return -1;
}

/// The only way a choice leaves this file: a network message, so every PC gets it in the same game frame.
void sendRequest( Int request, const Coord3D &pos )
{
	const UnsignedInt now = timeGetTime();
	if (s_lastSendTime != 0 && now - s_lastSendTime < SEND_COOLDOWN_MS)
		return;
	s_lastSendTime = now;

	GameMessage *msg = TheMessageStream->appendMessage( GameMessage::MSG_TEAM_TALK );
	msg->appendIntegerArgument( request );
	msg->appendLocationArgument( pos );
}

void onButton( Int button )
{
	if (button == 0)
	{
		s_menuOpen = !s_menuOpen;
		s_pickingTarget = FALSE;
		return;
	}

	const Int request = button - 1;
	if (request == TEAM_TALK_ATTACK_HERE)
	{
		s_pickingTarget = TRUE;
		TheInGameUI->messageNoFormat( UnicodeString( L"Click on the map where your AI ally must attack. Right click to cancel." ) );
	}
	else
	{
		Coord3D pos;
		pos.zero();
		sendRequest( request, pos );
	}
	s_menuOpen = FALSE;
}

} // namespace

//-------------------------------------------------------------------------------------------------
void TeamTalkReceive( Player *sender, Int request, const Coord3D &pos )
{
	if (request < 0 || request >= TEAM_TALK_COUNT || TheInGameUI == nullptr)
		return;

	// Only the sender's own team sees the talk.
	Player *local = ThePlayerList->getLocalPlayer();
	if (local == nullptr || (local != sender && !isAlliedWith( local, sender )))
		return;

	RGBColor color;
	UnicodeString line;
	UnicodeString name = sender->getPlayerDisplayName();

	color.setFromInt( sender->getPlayerColor() );
	line.format( L"%ls: %ls", name.str(), BUTTON_TEXT[request + 1] );
	TheInGameUI->messageNoFormat( &color, line );

	Int i;
	for (i = 0; i < ThePlayerList->getPlayerCount(); ++i)
	{
		Player *ai = ThePlayerList->getNthPlayer( i );
		if (!isAIAlly( ai, sender ))
			continue;

		// The AI cannot act on requests yet. That needs the Brutal army code.
		name = ai->getPlayerDisplayName();
		color.setFromInt( ai->getPlayerColor() );
		line.format( L"%ls: I heard you, but I cannot do that yet.", name.str() );
		TheInGameUI->messageNoFormat( &color, line );
	}
}

//-------------------------------------------------------------------------------------------------
void TeamTalkDraw()
{
	if (!isAvailable())
	{
		s_menuOpen = FALSE;
		s_pickingTarget = FALSE;
		return;
	}

	const Int visible = s_menuOpen ? BUTTON_COUNT : 1;
	Int i;
	for (i = 0; i < visible; ++i)
	{
		if (s_labels[i] == nullptr)
		{
			s_labels[i] = TheDisplayStringManager->newDisplayString();
			s_labels[i]->setFont( TheFontLibrary->getFont( "Arial", FONT_SIZE, TRUE ) );
			s_labels[i]->setText( UnicodeString( BUTTON_TEXT[i] ) );
		}

		IRegion2D rect;
		getButtonRect( i, rect );
		TheDisplay->drawFillRect( rect.lo.x, rect.lo.y, BUTTON_WIDTH, BUTTON_HEIGHT, GameMakeColor( 8, 14, 26, 210 ) );
		TheDisplay->drawOpenRect( rect.lo.x, rect.lo.y, BUTTON_WIDTH, BUTTON_HEIGHT, 1.0f, GameMakeColor( 63, 110, 168, 255 ) );

		Int textWidth, textHeight;
		s_labels[i]->getSize( &textWidth, &textHeight );
		s_labels[i]->draw( rect.lo.x + (BUTTON_WIDTH - textWidth) / 2, rect.lo.y + (BUTTON_HEIGHT - textHeight) / 2,
			GameMakeColor( 255, 255, 255, 255 ), GameMakeColor( 0, 0, 0, 255 ) );
	}
}

//-------------------------------------------------------------------------------------------------
TeamTalkTranslator::TeamTalkTranslator()
{
}

//-------------------------------------------------------------------------------------------------
TeamTalkTranslator::~TeamTalkTranslator()
{
	Int i;
	for (i = 0; i < BUTTON_COUNT; ++i)
	{
		if (s_labels[i] != nullptr)
		{
			TheDisplayStringManager->freeDisplayString( s_labels[i] );
			s_labels[i] = nullptr;
		}
	}
}

//-------------------------------------------------------------------------------------------------
GameMessageDisposition TeamTalkTranslator::translateGameMessage( const GameMessage *msg )
{
	switch (msg->getType())
	{
		case GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN:
		case GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK:
		{
			if (!isAvailable())
				break;

			const ICoord2D mouse = msg->getArgument( 0 )->pixel;
			const Int button = findButton( mouse );
			if (button >= 0)
			{
				onButton( button );
				s_swallowLeftUp = TRUE;
				return DESTROY_MESSAGE;
			}

			if (s_pickingTarget)
			{
				Coord3D world;
				if (TheTacticalView->screenToTerrain( &mouse, &world ))
				{
					sendRequest( TEAM_TALK_ATTACK_HERE, world );
					s_pickingTarget = FALSE;
				}
				s_swallowLeftUp = TRUE;
				return DESTROY_MESSAGE;
			}
			break;
		}

		case GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_UP:
		{
			if (s_swallowLeftUp)
			{
				s_swallowLeftUp = FALSE;
				return DESTROY_MESSAGE;
			}
			break;
		}

		case GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_DOWN:
		{
			// Cancel, and let the game also see the right click.
			s_pickingTarget = FALSE;
			break;
		}

		default:
			break;
	}

	return KEEP_MESSAGE;
}
