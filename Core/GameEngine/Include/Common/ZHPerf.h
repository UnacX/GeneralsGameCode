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

// Time measurement for finding what makes big matches slow. See docs/performance/measuring.md.
// Off unless the environment variable ZH_PERF names an output file. It only reads the clock,
// so it does not change the result of the game simulation.

#pragma once

namespace ZHPerf
{
	enum Section
	{
		// Whole main loop step, without the frame rate limiter.
		Frame,
		FrameLimiter,
		Audio,
		Radar,
		Network,

		// Game simulation (30 steps per second).
		Logic,
		LogicScripts,
		LogicTerrain,
		LogicCrc,
		LogicCommands,
		LogicObjectUpdates,
		LogicAI,
		LogicPathQueue,
		LogicAIPlayers,
		LogicPartitionUpdate,
		LogicDestroy,

		// Parts of the simulation that are called from several places.
		PartitionQuery,
		FindPath,
		PathExists,

		// Drawing and the rest of the client.
		Client,
		ClientDrawables,
		ClientTerrain,
		ClientDisplayUpdate,
		ClientParticles,
		Draw,
		DrawShroud,
		DrawPrepare,
		DrawViews,
		DrawSceneCollect,
		DrawSceneFlush,
		DrawShadows,
		DrawTrees,
		DrawMeshes,
		DrawSorted,
		DrawUI,
		DrawPresent,

		SectionCount
	};

	extern bool g_enabled;

	__int64 now();
	void add(Section section, __int64 ticks);
	void addModuleTime(int nameKey, __int64 ticks);
	void endLogicFrame(unsigned int frame, unsigned int objects, unsigned int particles);

	class Scope
	{
	public:
		Scope(Section section) : m_section(section), m_start(g_enabled ? now() : 0) {}
		~Scope() { if (m_start != 0) add(m_section, now() - m_start); }
	private:
		Section m_section;
		__int64 m_start;
	};

	class ModuleScope
	{
	public:
		ModuleScope(int nameKey) : m_nameKey(nameKey), m_start(g_enabled ? now() : 0) {}
		~ModuleScope() { if (m_start != 0) addModuleTime(m_nameKey, now() - m_start); }
	private:
		int m_nameKey;
		__int64 m_start;
	};
}

#define ZH_PERF_SCOPE(section) ZHPerf::Scope zhPerfScope##section(ZHPerf::section)
