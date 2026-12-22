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

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/OptionPreferences.h"
#include "GameClient/CameraControls.h"
#include "GameClient/InGameUI.h"
#include "GameClient/MetaEvent.h"
#include "GameClient/Shell.h"

namespace cameracontrols
{

namespace
{

struct Settings
{
	Bool loaded;
	Bool wasd;
	Bool smoothScroll;
	Bool newHotkeys;
	Real maxZoomOut;
};

Settings s_settings = { FALSE, TRUE, TRUE, TRUE, 1.0f };

KeyUse s_keyUse[DIRECTION_COUNT] = { KEYUSE_NORMAL, KEYUSE_NORMAL, KEYUSE_NORMAL, KEYUSE_NORMAL };

const Settings &getSettings()
{
	// Loaded on first use, because Options.ini is not available during static initialization.
	if (!s_settings.loaded)
	{
		OptionPreferences prefs;
		s_settings.wasd = prefs.getCameraWASDEnabled();
		s_settings.smoothScroll = prefs.getCameraSmoothScrollEnabled();
		s_settings.newHotkeys = prefs.getCameraNewHotkeysEnabled();
		s_settings.maxZoomOut = prefs.getCameraMaxZoomOutFactor();
		s_settings.loaded = TRUE;
	}
	return s_settings;
}

// Tells whether a CommandMap entry uses this key together with exactly these modifiers.
Bool isBoundWithModifiers(Int key, Int modState)
{
	if (modState == NONE || TheMetaMap == nullptr)
		return FALSE;

	for (const MetaMapRec *map = TheMetaMap->getFirstMetaMapRec(); map; map = map->m_next)
	{
		if (map->m_key == key && map->m_modState == modState)
			return TRUE;
	}
	return FALSE;
}

} // namespace

Bool isWASDEnabled()
{
	return getSettings().wasd;
}

void toggleWASD()
{
	getSettings();
	s_settings.wasd = !s_settings.wasd;
}

Bool isSmoothScrollEnabled()
{
	return getSettings().smoothScroll;
}

Bool areNewHotkeysEnabled()
{
	return getSettings().newHotkeys;
}

Real getMaxZoomOutFactor()
{
	return getSettings().maxZoomOut;
}

Direction getWASDDirection(Int key)
{
	// These are physical key positions, so the same keys work on other keyboard layouts.
	switch (key)
	{
		case KEY_W: return DIRECTION_UP;
		case KEY_S: return DIRECTION_DOWN;
		case KEY_A: return DIRECTION_LEFT;
		case KEY_D: return DIRECTION_RIGHT;
	}
	return DIRECTION_NONE;
}

void decideKeyUse(Int key, Int keyState)
{
	const Direction direction = getWASDDirection(key);
	if (direction == DIRECTION_NONE)
		return;

	KeyUse use = KEYUSE_NORMAL;

	// Menus keep their original button hotkeys.
	const Bool inMenu = (TheShell && TheShell->isShellActive())
		|| (TheInGameUI && TheInGameUI->isQuitMenuVisible());

	if (isWASDEnabled() && !inMenu)
	{
		Int modState = NONE;
		if (keyState & KEY_STATE_CONTROL)
			modState |= CTRL;
		if (keyState & KEY_STATE_SHIFT)
			modState |= SHIFT;
		if (keyState & KEY_STATE_ALT)
			modState |= ALT;

		if (modState == SHIFT)
			use = KEYUSE_COMMAND;
		else if (!isBoundWithModifiers(key, modState))
			use = KEYUSE_CAMERA; // also while Ctrl (force fire) or Alt (waypoints) is held
	}

	s_keyUse[direction] = use;
}

KeyUse getKeyUse(Int key)
{
	const Direction direction = getWASDDirection(key);
	return direction == DIRECTION_NONE ? KEYUSE_NORMAL : s_keyUse[direction];
}

} // namespace cameracontrols
