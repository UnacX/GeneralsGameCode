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

#include "GameClient/BorderlessWindow.h"

#include "Common/GlobalData.h"
#include "Common/OptionPreferences.h"

namespace borderless
{

static Bool hasDisplayModeArgument()
{
	for (int i = 1; i < __argc; ++i)
	{
		const char *arg = __argv[i];
		if (stricmp(arg, "-win") == 0 || stricmp(arg, "-fullscreen") == 0
			|| stricmp(arg, "-xres") == 0 || stricmp(arg, "-yres") == 0)
		{
			return TRUE;
		}
	}
	return FALSE;
}

Bool isActive()
{
	// Decided once, so that the window and the display always agree.
	static Int active = -1;

	if (active < 0)
	{
		if (TheGlobalData == nullptr)
			return FALSE;

		if (TheGlobalData->m_headless || hasDisplayModeArgument())
		{
			active = 0;
		}
		else
		{
			OptionPreferences pref;
			OptionPreferences::const_iterator it = pref.find("BorderlessWindow");
			active = (it == pref.end() || stricmp(it->second.str(), "no") != 0) ? 1 : 0;
		}
	}

	return active != 0;
}

void getScreenSize(Int *width, Int *height)
{
	*width = ::GetSystemMetrics(SM_CXSCREEN);
	*height = ::GetSystemMetrics(SM_CYSCREEN);
}

Int getDefaultRenderFps()
{
	DEVMODE mode;
	memset(&mode, 0, sizeof(mode));
	mode.dmSize = sizeof(mode);

	// Values of 0 and 1 stand for an unknown hardware default.
	if (!::EnumDisplaySettings(nullptr, ENUM_CURRENT_SETTINGS, &mode) || mode.dmDisplayFrequency <= 1)
		return 60;

	return clamp(30, (Int)mode.dmDisplayFrequency, 120);
}

} // namespace borderless
