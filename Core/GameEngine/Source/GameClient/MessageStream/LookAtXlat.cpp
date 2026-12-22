/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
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

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// LookAtXlat.cpp
// Translate raw input events into camera movement commands
// Author: Michael S. Booth, April 2001

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/FramePacer.h"
#include "Common/GameType.h"
#include "Common/GameEngine.h"
#include "Common/MessageStream.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/Recorder.h"
#include "Common/StatsCollector.h"
#include "Common/OptionPreferences.h"
#include "GameLogic/Object.h"
#include "GameLogic/PartitionManager.h"
#include "GameClient/BorderlessWindow.h"
#include "GameClient/CameraControls.h"
#include "GameClient/Display.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Keyboard.h"
#include "GameClient/GameText.h"
#include "GameClient/Mouse.h"
#include "GameClient/Shell.h"
#include "GameClient/GameClient.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/View.h"
#include "GameClient/Drawable.h"
#include "GameClient/LookAtXlat.h"
#include "GameLogic/Module/UpdateModule.h"
#include "GameLogic/GameLogic.h"

#include "Common/GlobalData.h"			// for camera pitch angle only

LookAtTranslator *TheLookAtTranslator = nullptr;

enum
{
	DIR_UP = 0,
	DIR_DOWN,
	DIR_LEFT,
	DIR_RIGHT
};

static Bool scrollDir[4] = { false, false, false, false };  // arrow keys
static Bool wasdDir[4] = { false, false, false, false };    // W, A, S, D, in the same direction order
static const KeyDefType arrowKeys[4] = { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT };
static const KeyDefType wasdKeys[4] = { KEY_W, KEY_S, KEY_A, KEY_D };

static Bool isScrollDirHeld(Int dir)
{
	return scrollDir[dir] || wasdDir[dir];
}

// TheSuperHackers @tweak Time constants of the eased camera movement in seconds. Short on purpose,
// so that the camera still feels direct. Stopping is quicker than starting.
static const Real SCROLL_EASE_IN_SECONDS = 0.07f;
static const Real SCROLL_EASE_OUT_SECONDS = 0.05f;

// TheSuperHackers @tweak Introduces the SCROLL_MULTIPLIER for all scrolling to
//
//  1. bring the RMB scroll speed back to how it was at 30 FPS in the retail game version
//  2. increase the upper limit of the Scroll Factor when set from the Options Menu (0.20 to 2.90 instead of 0.10 to 1.45)
//  3. increase the scroll speed for Edge/Key scrolling to better fit the high speeds of RMB scrolling
//
// The multiplier of 2 was logically chosen because originally the Scroll Factor did practically not affect the RMB scroll speed
// and because the default Scroll Factor is/was 0.5, it needs to be doubled to get to a neutral 1x multiplier.

constexpr const Real SCROLL_MULTIPLIER = 2.0f;
constexpr const Real SCROLL_AMT = 100.0f * SCROLL_MULTIPLIER;

static const Int edgeScrollSize = 3;

static Mouse::MouseCursor prevCursor = Mouse::ARROW;

//-----------------------------------------------------------------------------
void LookAtTranslator::setScrolling(ScrollType scrollType)
{
	if (!TheInGameUI->getInputEnabled())
		return;

	prevCursor = TheMouse->getMouseCursor();
	m_isScrolling = true;
	TheInGameUI->setScrolling( TRUE );
	TheTacticalView->setMouseLock( TRUE );
	m_scrollType = scrollType;
	if(TheStatsCollector)
		TheStatsCollector->startScrollTime();
}

//-----------------------------------------------------------------------------
void LookAtTranslator::stopScrolling()
{
	m_isScrolling = false;
	TheInGameUI->setScrolling( FALSE );
	TheTacticalView->setMouseLock( FALSE );
	TheMouse->setCursor(prevCursor);
	m_scrollType = SCROLL_NONE;

	// increment the stats if we have a stats collector
	if(TheStatsCollector)
		TheStatsCollector->endScrollTime();

}

//-----------------------------------------------------------------------------
Bool LookAtTranslator::canScrollAtScreenEdge() const
{
	if (!TheMouse->isCursorCaptured())
		return false;

	// TheSuperHackers @tweak A borderless window covers the screen, so it follows the fullscreen setting.
	if (TheDisplay->getWindowed() && !borderless::isActive())
	{
		if ((m_screenEdgeScrollMode & ScreenEdgeScrollMode_EnabledInWindowedApp) == 0)
			return false;
	}
	else
	{
		if ((m_screenEdgeScrollMode & ScreenEdgeScrollMode_EnabledInFullscreenApp) == 0)
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
LookAtTranslator::LookAtTranslator() :
	m_isScrolling(false),
	m_isRotating(false),
	m_isPitching(false),
	m_isPitchingToDefault(false),
	m_isChangingFOV(false),
	m_middleButtonDownTimeMsec(0),
	m_lastPlaneID(INVALID_DRAWABLE_ID),
	m_lastMouseMoveTimeMsec(0),
	m_rotateLeftKeyHeld(false),
	m_rotateRightKeyHeld(false),
	m_scrollType(SCROLL_NONE)
{
	stopScrollVelocity();
	m_anchor.x = m_anchor.y = 0;
	m_currentPos.x = m_currentPos.y = 0;
	m_originalAnchor.x = m_originalAnchor.y = 0;

	OptionPreferences prefs;
	m_screenEdgeScrollMode = prefs.getScreenEdgeScrollMode();

	DEBUG_ASSERTCRASH(!TheLookAtTranslator, ("Already have a LookAtTranslator - why do you need two?"));
	TheLookAtTranslator = this;
}

//-----------------------------------------------------------------------------
LookAtTranslator::~LookAtTranslator()
{
	if (TheLookAtTranslator == this)
		TheLookAtTranslator = nullptr;
}

const ICoord2D* LookAtTranslator::getRMBScrollAnchor()
{
	if (m_isScrolling && m_scrollType == SCROLL_RMB)
	{
		return &m_anchor;
	}
	return nullptr;
}

Bool LookAtTranslator::hasMouseMovedRecently()
{
	const UnsignedInt now = timeGetTime();
	const UnsignedInt lastMove = m_lastMouseMoveTimeMsec;

	const UnsignedInt elapsedMsec = now - lastMove;

	return elapsedMsec <= MSEC_PER_SECOND;
}

void LookAtTranslator::setCurrentPos( const ICoord2D& pos )
{
	m_currentPos = pos;
}

void LookAtTranslator::setScreenEdgeScrollMode(ScreenEdgeScrollMode mode)
{
	m_screenEdgeScrollMode = mode;
}

//-----------------------------------------------------------------------------
/**
 * The LookAt Translator is responsible for camera movements. It is directly responsible for
 * right mouse button scrolling, and CTRL-<F key> bookmarking. It also responds to certain
 * LOOKAT message on the message stream.
 */
GameMessageDisposition LookAtTranslator::translateGameMessage(const GameMessage *msg)
{
	GameMessageDisposition disp = KEEP_MESSAGE;

	GameMessage::Type t = msg->getType();
	switch (t)
	{
		//-----------------------------------------------------------------------------
		case GameMessage::MSG_RAW_KEY_DOWN:
		case GameMessage::MSG_RAW_KEY_UP:
		{
			// get key and state from args
			UnsignedByte key		= msg->getArgument( 0 )->integer;
			UnsignedByte state	= msg->getArgument( 1 )->integer;

			if (TheShell && TheShell->isShellActive())
				break;

			onRawKey(key, state);

			if (TheInGameUI->isSelecting() || (m_isScrolling && m_scrollType != SCROLL_KEY))
				break;

			// see if we need to start/stop scrolling
			Int numDirs = 0;
			for (Int i=0; i<4; ++i)
			{
				if (isScrollDirHeld(i))
					numDirs++;
			}

			if (numDirs && !m_isScrolling)
			{
				setScrolling( SCROLL_KEY );
			}
			else if (!numDirs && m_isScrolling)
			{
				stopScrolling();
			}
			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_DOWN:
		{
			m_lastMouseMoveTimeMsec = timeGetTime();

			m_anchor = msg->getArgument( 0 )->pixel;
			m_currentPos = msg->getArgument( 0 )->pixel;

			const Bool userWantsRMBScroll = !TheGlobalData->m_useAlternateMouse || TheGlobalData->m_useRightMouseScrollWithAlternateMouse;

			if (userWantsRMBScroll && !TheInGameUI->isSelecting() && !m_isScrolling)
			{
				setScrolling(SCROLL_RMB);
			}
			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_UP:
		{
			m_lastMouseMoveTimeMsec = timeGetTime();

			if (m_scrollType == SCROLL_RMB)
			{
				stopScrolling();
			}
			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_MIDDLE_BUTTON_DOWN:
		{
			const UnsignedInt now = timeGetTime();
			m_lastMouseMoveTimeMsec = now;
			m_middleButtonDownTimeMsec = now;

			m_isRotating = true;
			m_anchor = msg->getArgument( 0 )->pixel;
			m_anchorAngle = TheTacticalView->getAngle();
			m_originalAnchor = msg->getArgument( 0 )->pixel;
			m_currentPos = msg->getArgument( 0 )->pixel;
			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_MIDDLE_BUTTON_UP:
		{
			const UnsignedInt now = timeGetTime();
			m_lastMouseMoveTimeMsec = now;

			const UnsignedInt CLICK_DURATION_MSEC = 167;
			const UnsignedInt PIXEL_OFFSET = 5;

			m_isRotating = false;
			Int dx = m_currentPos.x-m_originalAnchor.x;
			if (dx<0) dx = -dx;
			Int dy = m_currentPos.y-m_originalAnchor.y;
			Bool didMove = dx>PIXEL_OFFSET || dy>PIXEL_OFFSET;

			const UnsignedInt elapsedMsec = now - m_middleButtonDownTimeMsec;

			// if middle button is "clicked", reset to "home" orientation
			if (!didMove && elapsedMsec < CLICK_DURATION_MSEC)
			{
				TheTacticalView->userResetPivotToGround();
				TheTacticalView->userSetAngleToDefault();
				TheTacticalView->userSetPitchToDefault();
				TheTacticalView->userSetZoomToDefault();
			}

			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_POSITION:
		{
			if (m_currentPos.x != msg->getArgument( 0 )->pixel.x || m_currentPos.y != msg->getArgument( 0 )->pixel.y)
				m_lastMouseMoveTimeMsec = timeGetTime();

			m_currentPos = msg->getArgument( 0 )->pixel;

			UnsignedInt height = TheDisplay->getHeight();
			UnsignedInt width  = TheDisplay->getWidth();

			if (TheInGameUI->getInputEnabled() == FALSE) {
				// We don't care how we're scrolling, just stop.
				if (m_isScrolling)
					stopScrolling();
				break;
			}

			if (canScrollAtScreenEdge())
			{
				if (m_isScrolling)
				{
					if ( m_scrollType == SCROLL_SCREENEDGE && (m_currentPos.x >= edgeScrollSize && m_currentPos.y >= edgeScrollSize && m_currentPos.y < height-edgeScrollSize && m_currentPos.x < width-edgeScrollSize) )
					{
						stopScrolling();
					}
				}
				else
				{
					if ( m_currentPos.x < edgeScrollSize || m_currentPos.y < edgeScrollSize || m_currentPos.y >= height-edgeScrollSize || m_currentPos.x >= width-edgeScrollSize )
					{
						setScrolling(SCROLL_SCREENEDGE);
					}
				}
			}

			// rotate the view
			if (m_isRotating)
			{
				const Real FACTOR = 0.01f;
				const Real angle = FACTOR * (m_currentPos.x - m_originalAnchor.x);
				Real targetAngle = m_anchorAngle + angle;

				// TheSuperHackers @tweak Stubbjax 13/11/2025 Snap angle to nearest 45 degrees
				// while using force attack mode for convenience.
				if (TheInGameUI->isInForceAttackMode())
				{
					const Real snapRadians = DEG_TO_RADF(45);
					targetAngle = WWMath::Roundf(targetAngle / snapRadians) * snapRadians;
				}

				TheTacticalView->userSetAngle(targetAngle);
				m_anchor = msg->getArgument( 0 )->pixel;
			}

			// rotate the view up/down
			if (m_isPitching)
			{
				constexpr const Real Scale = 0.01f;
				const Real angle = Scale * (m_currentPos.y - m_anchor.y);
				TheTacticalView->userSetPitch( TheTacticalView->getPitch() - angle );
				m_anchor = msg->getArgument( 0 )->pixel;
			}

#if defined(RTS_DEBUG)
			if (m_isPitchingToDefault)
			{
				constexpr const Real Scale = 0.01f;
				const Real angle = Scale * (m_currentPos.y - m_anchor.y);
				TheTacticalView->userSetDefaultPitch( TheTacticalView->getDefaultPitch() - angle );
				TheTacticalView->userSetPitchToDefault();
				m_anchor = msg->getArgument( 0 )->pixel;
			}

			// adjust the field of view
			if (m_isChangingFOV)
			{
				constexpr const Real Scale = 0.01f;
				const Real angle = Scale * (m_currentPos.y - m_anchor.y);
				TheTacticalView->userSetFieldOfView( TheTacticalView->getFieldOfView() + angle );
				m_anchor = msg->getArgument( 0 )->pixel;
			}
#endif
			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_RAW_MOUSE_WHEEL:
		{
			m_lastMouseMoveTimeMsec = timeGetTime();

			const Real spin = msg->getArgument( 1 )->real;
			const Real zoom = -spin * View::ZoomHeightPerSecond;
			TheTacticalView->userZoom(zoom);

			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_META_OPTIONS:
		{
			// stop the scrolling
			stopScrolling();
			stopScrollVelocity();
			// let the message drop through, cause we need to process this message for
			// selection as well.
			break;
		}

		//-----------------------------------------------------------------------------
		case GameMessage::MSG_FRAME_TICK:
		{
			Coord2D offset = {0, 0};
			// TheSuperHackers @bugfix The camera scrolling is now decoupled from the render update.
			const Real fpsRatio = TheFramePacer->getBaseOverUpdateFpsRatio();

			releaseLostKeys();

			if (!TheInGameUI->getInputEnabled() || (TheShell && TheShell->isShellActive()))
				stopScrollVelocity();

			if (m_isScrolling && !TheInGameUI->isScrolling())
			{
				// If we've been forced to stop scrolling (script action?)
				TheInGameUI->setScrollAmount(offset);
				TheTacticalView->scrollBy(&offset);
				stopScrolling();
				stopScrollVelocity();
			}
			else if (m_isScrolling)
			{
				// Scroll the view
				switch (m_scrollType)
				{
				case SCROLL_RMB:
					{
						stopScrollVelocity();

						if (TheInGameUI->shouldMoveRMBScrollAnchor())
						{
							Int maxX = TheDisplay->getWidth()/2;
							Int maxY = TheDisplay->getHeight()/2;

							if (m_currentPos.x + maxX < m_anchor.x)
								m_anchor.x = m_currentPos.x + maxX;
							else if (m_currentPos.x - maxX > m_anchor.x)
								m_anchor.x = m_currentPos.x - maxX;

							if (m_currentPos.y + maxY < m_anchor.y)
								m_anchor.y = m_currentPos.y + maxY;
							else if (m_currentPos.y - maxY > m_anchor.y)
								m_anchor.y = m_currentPos.y - maxY;
						}

						// TheSuperHackers @fix Mauller 16/06/2025 fix RMB scrolling to allow it to scale with the user adjusted scroll factor
						Coord2D vec;
						vec.x = (m_currentPos.x - m_anchor.x);
						vec.y = (m_currentPos.y - m_anchor.y);
						// TheSuperHackers @info calculate the length of the vector to obtain the movement speed before the vector is normalized
						float vecLength = vec.length();
						vec.normalize();
						offset.x = TheGlobalData->m_horizontalScrollSpeedFactor * fpsRatio * vecLength * vec.x * SCROLL_MULTIPLIER * TheGlobalData->m_keyboardScrollFactor;
						offset.y = TheGlobalData->m_verticalScrollSpeedFactor * fpsRatio * vecLength * vec.y * SCROLL_MULTIPLIER * TheGlobalData->m_keyboardScrollFactor;
					}
					break;
				case SCROLL_KEY:
					{
						Coord2D direction = {0, 0};
						if (isScrollDirHeld(DIR_UP))
							direction.y -= 1.0f;
						if (isScrollDirHeld(DIR_DOWN))
							direction.y += 1.0f;
						if (isScrollDirHeld(DIR_LEFT))
							direction.x -= 1.0f;
						if (isScrollDirHeld(DIR_RIGHT))
							direction.x += 1.0f;
						applyDirectionalScroll(direction, fpsRatio, offset);
					}
					break;
				case SCROLL_SCREENEDGE:
					{
						UnsignedInt height = TheDisplay->getHeight();
						UnsignedInt width  = TheDisplay->getWidth();
						Coord2D direction = {0, 0};
						if (m_currentPos.y < edgeScrollSize)
							direction.y -= 1.0f;
						if (m_currentPos.y >= height-edgeScrollSize)
							direction.y += 1.0f;
						if (m_currentPos.x < edgeScrollSize)
							direction.x -= 1.0f;
						if (m_currentPos.x >= width-edgeScrollSize)
							direction.x += 1.0f;
						applyDirectionalScroll(direction, fpsRatio, offset);
					}
					break;
				}

				TheInGameUI->setScrollAmount(offset);
				TheTacticalView->userScrollBy( &offset );
			}
			else if (m_scrollVelocity.x != 0.0f || m_scrollVelocity.y != 0.0f)
			{
				// The keys or screen edge were released. Let the camera glide to a stop.
				const Coord2D noDirection = {0, 0};
				applyDirectionalScroll(noDirection, fpsRatio, offset);
				TheInGameUI->setScrollAmount(offset);
				TheTacticalView->userScrollBy( &offset );
			}
			else
			{
				//not scrolling so reset amount
				TheInGameUI->setScrollAmount(offset);
				TheTacticalView->scrollBy(&offset);
			}

			//if (TheGlobalData->m_saveCameraInReplay /*&& TheRecorder->getMode() != RECORDERMODETYPE_PLAYBACK *//**/&& (TheGameLogic->isInSinglePlayerGame() || TheGameLogic->isInSkirmishGame())/**/)
			//if (TheGlobalData->m_saveCameraInReplay && (TheGameLogic->isInMultiplayerGame() || TheGameLogic->isInSinglePlayerGame() || TheGameLogic->isInSkirmishGame()))
			if (TheGlobalData->m_saveCameraInReplay && (TheGameLogic->isInSinglePlayerGame() || TheGameLogic->isInSkirmishGame()))
			{
				ViewLocation currentView;
				TheTacticalView->getLocation(&currentView);
				GameMessage *msg = TheMessageStream->appendMessage( GameMessage::MSG_SET_REPLAY_CAMERA );
				msg->appendLocationArgument( currentView.getPosition() );
				msg->appendRealArgument( currentView.getAngle() );
				msg->appendRealArgument( currentView.getPitch() );
				msg->appendRealArgument( currentView.getZoom() );
				msg->appendIntegerArgument( (Int)TheMouse->getMouseCursor() );
				msg->appendPixelArgument( m_currentPos );
				// TheSuperHackers @tweak Save 3D camera position and direction to recover optimal playback precision
				msg->appendLocationArgument( TheTacticalView->get3DCameraPosition() );
				msg->appendLocationArgument( TheTacticalView->get3DCameraDirection() );
			}
			break;
		}

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_BEGIN_ADJUST_PITCH:
		{
			DEBUG_ASSERTCRASH(!m_isPitching, ("hmm, mismatched m_isPitching"));
			m_isPitching = true;
			m_anchor = m_currentPos;
			disp = DESTROY_MESSAGE;
			break;
		}
#endif // #if defined(RTS_DEBUG)

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_END_ADJUST_PITCH:
		{
			DEBUG_ASSERTCRASH(m_isPitching, ("hmm, mismatched m_isPitching"));
			m_isPitching = false;
			disp = DESTROY_MESSAGE;
			break;
		}
#endif // #if defined(RTS_DEBUG)

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_BEGIN_ADJUST_DEFAULTPITCH:
		{
			DEBUG_ASSERTCRASH(!m_isPitchingToDefault, ("hmm, mismatched m_isPitchingToDefault"));
			m_isPitchingToDefault = true;
			m_anchor = m_currentPos;
			disp = DESTROY_MESSAGE;
			break;
		}
#endif // #if defined(RTS_DEBUG)

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_END_ADJUST_DEFAULTPITCH:
		{
			DEBUG_ASSERTCRASH(m_isPitchingToDefault, ("hmm, mismatched m_isPitchingToDefault"));
			m_isPitchingToDefault = false;
			disp = DESTROY_MESSAGE;
			break;
		}
#endif // #if defined(RTS_DEBUG)

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_DESHROUD:
		{
			ThePartitionManager->revealMapForPlayerPermanently( ThePlayerList->getLocalPlayer()->getPlayerIndex() );
			break;
		}
#endif // #if defined(RTS_DEBUG)

		// ------------------------------------------------------------------------
#if defined(_ALLOW_DEBUG_CHEATS_IN_RELEASE)
		case GameMessage::MSG_CHEAT_DESHROUD:
		{
			if (!TheGameLogic->isInMultiplayerGame())
			{
				ThePartitionManager->revealMapForPlayerPermanently( ThePlayerList->getLocalPlayer()->getPlayerIndex() );
			}
			break;
		}
#endif // #if defined(_ALLOW_DEBUG_CHEATS_IN_RELEASE)

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_ENSHROUD:
		{
			// Need to first undo the permanent Look laid down by DEMO_DESHROUD, then blast a shroud dollop.
			ThePartitionManager->undoRevealMapForPlayerPermanently( ThePlayerList->getLocalPlayer()->getPlayerIndex() );
			ThePartitionManager->shroudMapForPlayer( ThePlayerList->getLocalPlayer()->getPlayerIndex() );
			break;
		}
#endif // #if defined(RTS_DEBUG)

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_BEGIN_ADJUST_FOV:
		{
			//DEBUG_ASSERTCRASH(!m_isChangingFOV, ("hmm, mismatched m_isChangingFOV"));
			m_isChangingFOV = true;
			m_anchor = m_currentPos;
			disp = DESTROY_MESSAGE;
			break;
		}
#endif // #if defined(RTS_DEBUG)

		// ------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_END_ADJUST_FOV:
		{
		//	DEBUG_ASSERTCRASH(m_isChangingFOV, ("hmm, mismatched m_isChangingFOV"));
			m_isChangingFOV = false;
			disp = DESTROY_MESSAGE;
			break;
		}
#endif // #if defined(RTS_DEBUG)

		//-----------------------------------------------------------------------------------------
		case GameMessage::MSG_META_SAVE_VIEW1:
		case GameMessage::MSG_META_SAVE_VIEW2:
		case GameMessage::MSG_META_SAVE_VIEW3:
		case GameMessage::MSG_META_SAVE_VIEW4:
		case GameMessage::MSG_META_SAVE_VIEW5:
		case GameMessage::MSG_META_SAVE_VIEW6:
		case GameMessage::MSG_META_SAVE_VIEW7:
		case GameMessage::MSG_META_SAVE_VIEW8:
		{
			Int slot = t - GameMessage::MSG_META_SAVE_VIEW1 + 1;
			if ( slot > 0 && slot <= MAX_VIEW_LOCS )
			{
				TheTacticalView->getLocation( &m_viewLocation[slot-1] );
				UnicodeString msg;
				msg.format( TheGameText->fetch( "GUI:BookmarkXSet" ), slot );
				TheInGameUI->message( msg );
			}
			disp = DESTROY_MESSAGE;
			break;
		}

		//-----------------------------------------------------------------------------------------
		case GameMessage::MSG_META_VIEW_VIEW1:
		case GameMessage::MSG_META_VIEW_VIEW2:
		case GameMessage::MSG_META_VIEW_VIEW3:
		case GameMessage::MSG_META_VIEW_VIEW4:
		case GameMessage::MSG_META_VIEW_VIEW5:
		case GameMessage::MSG_META_VIEW_VIEW6:
		case GameMessage::MSG_META_VIEW_VIEW7:
		case GameMessage::MSG_META_VIEW_VIEW8:
		{
			Int slot = t - GameMessage::MSG_META_VIEW_VIEW1 + 1;
			if ( slot > 0 && slot <= MAX_VIEW_LOCS )
			{
				TheTacticalView->userSetLocation( &m_viewLocation[slot-1] );
			}
			disp = DESTROY_MESSAGE;
			break;
		}

		//-----------------------------------------------------------------------------
#if defined(RTS_DEBUG)
		case GameMessage::MSG_META_DEMO_LOCK_CAMERA_TO_PLANES:
		{
			Drawable *first = nullptr;

			if (m_lastPlaneID)
				first = TheGameClient->findDrawableByID( m_lastPlaneID );

			if (first == nullptr)
				first = TheGameClient->firstDrawable();

			if (first)
			{
				Drawable *d = first;
				Bool done = false;

				while(!done)
				{
					// get next Drawable, wrapping around to head of list if necessary
					d = d->getNextDrawable();
					if (d == nullptr)
						d = TheGameClient->firstDrawable();

					// if we've found an airborne object, lock onto it
// "isAboveTerrain" only indicates that we are currently in the air, but that
// could be the case if we are a buggy jumping a hill, or a unit being paradropped.
// the right thing would be to look at the locomotors.
// so this isn't really right, but will suffice for demo purposes.
					if (d->getObject() && d->getObject()->isAboveTerrain() )
					{
						Bool doLock = true;

						// but don't lock onto projectiles
						ProjectileUpdateInterface* pui = nullptr;
						for (BehaviorModule** u = d->getObject()->getBehaviorModules(); *u; ++u)
						{
							if ((pui = (*u)->getProjectileUpdateInterface()) != nullptr)
							{
								doLock = false;
								break;
							}
						}

						if (doLock)
						{
							TheTacticalView->userSetCameraLock( d->getObject()->getID() );
							m_lastPlaneID = d->getID();
							done = true;
							break;
						}
					}

					// if we're back to the first, quit
					if (d == first)
						break;
				}
			}

			disp = DESTROY_MESSAGE;
			break;
		}
#endif // #if defined(RTS_DEBUG)

	}

	return disp;

}

void LookAtTranslator::resetModes()
{
	m_isScrolling = FALSE;
	m_isRotating = FALSE;
	m_isPitching = FALSE;
	m_isPitchingToDefault = FALSE;
	m_isChangingFOV = FALSE;

	// TheSuperHackers @bugfix Also forget held direction keys, because their key releases are
	// not delivered while input is disabled. The camera could otherwise keep moving afterwards.
	for (Int i = 0; i < 4; ++i)
	{
		scrollDir[i] = false;
		wasdDir[i] = false;
	}
	stopScrollVelocity();
}

//-----------------------------------------------------------------------------
/** Track the camera keys. A key which a CommandMap entry uses never arrives here. */
void LookAtTranslator::onRawKey( UnsignedByte key, UnsignedByte state )
{
	const Bool isPressed = !(BitIsSet( state, KEY_STATE_UP ));
	const Bool isFirstPress = isPressed && !(BitIsSet( state, KEY_STATE_AUTOREPEAT ));
	const Bool hasModifiers = (state & KEY_STATE_MODIFIERS) != 0;

	switch (key)
	{
	case KEY_UP:
		scrollDir[DIR_UP] = isPressed;
		return;
	case KEY_DOWN:
		scrollDir[DIR_DOWN] = isPressed;
		return;
	case KEY_LEFT:
		scrollDir[DIR_LEFT] = isPressed;
		return;
	case KEY_RIGHT:
		scrollDir[DIR_RIGHT] = isPressed;
		return;
	}

	const cameracontrols::Direction direction = cameracontrols::getWASDDirection(key);
	if (direction != cameracontrols::DIRECTION_NONE)
	{
		wasdDir[direction] = isPressed && cameracontrols::getKeyUse(key) == cameracontrols::KEYUSE_CAMERA;
		return;
	}

	// TheSuperHackers @feature Extra hotkeys on keys which the original game leaves unused.
	if (key == KEY_F11)
	{
		if (isFirstPress && !hasModifiers)
		{
			cameracontrols::toggleWASD();
			for (Int i = 0; i < 4; ++i)
				wasdDir[i] = false;
			TheInGameUI->messageNoFormat( cameracontrols::isWASDEnabled()
				? UnicodeString(L"WASD camera is on. Use Shift + W, A, S or D for commands.")
				: UnicodeString(L"WASD camera is off.") );
		}
		return;
	}

	if (!cameracontrols::areNewHotkeysEnabled())
		return;

	switch (key)
	{
	case KEY_COMMA:
		if (isFirstPress && !hasModifiers)
		{
			m_rotateLeftKeyHeld = true;
			TheInGameUI->setCameraRotateLeft(true);
		}
		break;
	case KEY_PERIOD:
		if (isFirstPress && !hasModifiers)
		{
			m_rotateRightKeyHeld = true;
			TheInGameUI->setCameraRotateRight(true);
		}
		break;
	case KEY_HOME:
		if (isFirstPress && !hasModifiers)
			TheInGameUI->resetCamera();
		break;
	case KEY_TICK:
		if (isFirstPress && !hasModifiers && ThePlayerList->getLocalPlayer()->isPlayerActive())
			TheMessageStream->appendMessage( GameMessage::MSG_META_SELECT_NEXT_IDLE_WORKER );
		break;
	}
}

//-----------------------------------------------------------------------------
/**
 * TheSuperHackers @bugfix Stop using a held key when its release can no longer arrive: after the
 * window lost focus, or while a text box such as the chat has the keyboard.
 */
void LookAtTranslator::releaseLostKeys()
{
	GameWindow *focus = TheWindowManager ? TheWindowManager->winGetFocus() : nullptr;
	const Bool isTyping = focus && BitIsSet( focus->winGetStyle(), GWS_ENTRY_FIELD );

	Bool releasedAny = false;
	Bool heldAny = false;
	for (Int i = 0; i < 4; ++i)
	{
		if (scrollDir[i] && (isTyping || !TheKeyboard->isKeyHeld(arrowKeys[i])))
		{
			scrollDir[i] = false;
			releasedAny = true;
		}
		if (wasdDir[i] && (isTyping || !TheKeyboard->isKeyHeld(wasdKeys[i])))
		{
			wasdDir[i] = false;
			releasedAny = true;
		}
		heldAny = heldAny || isScrollDirHeld(i);
	}

	if (releasedAny && !heldAny && m_isScrolling && m_scrollType == SCROLL_KEY)
		stopScrolling();

	if (m_rotateLeftKeyHeld && (isTyping || !TheKeyboard->isKeyHeld(KEY_COMMA)))
	{
		m_rotateLeftKeyHeld = false;
		TheInGameUI->setCameraRotateLeft(false);
	}
	if (m_rotateRightKeyHeld && (isTyping || !TheKeyboard->isKeyHeld(KEY_PERIOD)))
	{
		m_rotateRightKeyHeld = false;
		TheInGameUI->setCameraRotateRight(false);
	}
}

//-----------------------------------------------------------------------------
/** Turn a key or screen edge direction into camera movement for this update. */
void LookAtTranslator::applyDirectionalScroll( Coord2D direction, Real fpsRatio, Coord2D &offset )
{
	if (cameracontrols::isSmoothScrollEnabled())
	{
		// Diagonal movement is as fast as straight movement.
		const Bool isMoving = direction.x != 0.0f || direction.y != 0.0f;
		if (isMoving)
			direction.normalize();

		// Exponential easing on real time, so that it looks the same at every frame rate.
		const Real seconds = std::min(fpsRatio / BaseFps, 0.1f);
		const Real timeConstant = isMoving ? SCROLL_EASE_IN_SECONDS : SCROLL_EASE_OUT_SECONDS;
		const Real blend = 1.0f - (Real)exp(-seconds / timeConstant);

		m_scrollVelocity.x += (direction.x - m_scrollVelocity.x) * blend;
		m_scrollVelocity.y += (direction.y - m_scrollVelocity.y) * blend;

		if (!isMoving && m_scrollVelocity.length() < 0.05f)
			stopScrollVelocity();
	}
	else
	{
		// The original behavior: full speed at once.
		m_scrollVelocity = direction;
	}

	offset.x = TheGlobalData->m_horizontalScrollSpeedFactor * fpsRatio * SCROLL_AMT * TheGlobalData->m_keyboardScrollFactor * m_scrollVelocity.x;
	offset.y = TheGlobalData->m_verticalScrollSpeedFactor * fpsRatio * SCROLL_AMT * TheGlobalData->m_keyboardScrollFactor * m_scrollVelocity.y;
}

//-----------------------------------------------------------------------------
void LookAtTranslator::stopScrollVelocity()
{
	m_scrollVelocity.x = 0.0f;
	m_scrollVelocity.y = 0.0f;
}
