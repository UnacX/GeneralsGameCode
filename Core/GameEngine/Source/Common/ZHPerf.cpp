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

#include "PreRTS.h"

#include "Common/NameKeyGenerator.h"
#include "Common/ZHPerf.h"

#include <stdio.h>

namespace ZHPerf
{

namespace
{
	const unsigned int REPORT_INTERVAL = 300;	// logic frames, 10 seconds of game time
	const int MAX_MODULES = 256;

	const char *const s_names[SectionCount] =
	{
		"Frame", "FrameLimiter", "Audio", "Radar", "Network",
		"Logic", "LogicScripts", "LogicTerrain", "LogicCrc", "LogicCommands", "LogicObjectUpdates",
		"LogicAI", "LogicPathQueue", "LogicAIPlayers", "LogicPartitionUpdate", "LogicDestroy",
		"PartitionQuery", "FindPath", "PathExists",
		"Client", "ClientDrawables", "ClientTerrain", "ClientDisplayUpdate", "ClientParticles",
		"Draw", "DrawShroud", "DrawPrepare", "DrawViews", "DrawSceneCollect", "DrawSceneFlush",
		"DrawShadows", "DrawTrees", "DrawMeshes", "DrawSorted", "DrawUI", "DrawPresent"
	};

	struct Total
	{
		__int64 ticks;
		__int64 maxTicks;
		unsigned int calls;

		void add(__int64 t)
		{
			ticks += t;
			if (t > maxTicks)
				maxTicks = t;
			++calls;
		}
	};

	struct ModuleTotal
	{
		int nameKey;
		Total total;
	};

	Total s_sections[SectionCount];
	ModuleTotal s_modules[MAX_MODULES];
	int s_moduleCount = 0;
	FILE *s_file = nullptr;
	double s_msPerTick = 0.0;

	bool openOutput()
	{
		char path[MAX_PATH];
		DWORD length = GetEnvironmentVariableA("ZH_PERF", path, MAX_PATH);
		if (length == 0 || length >= MAX_PATH)
			return false;

		LARGE_INTEGER frequency;
		if (!QueryPerformanceFrequency(&frequency))
			return false;
		s_msPerTick = 1000.0 / (double)frequency.QuadPart;

		s_file = fopen(path, "a");
		if (s_file == nullptr)
			return false;
		fprintf(s_file, "frame,kind,name,calls,total_ms,max_ms\n");
		return true;
	}

	void writeRow(unsigned int frame, const char *kind, const char *name, const Total &total)
	{
		fprintf(s_file, "%u,%s,%s,%u,%.3f,%.3f\n", frame, kind, name, total.calls,
			(double)total.ticks * s_msPerTick, (double)total.maxTicks * s_msPerTick);
	}
}

bool g_enabled = openOutput();

__int64 now()
{
	LARGE_INTEGER counter;
	QueryPerformanceCounter(&counter);
	return counter.QuadPart;
}

void add(Section section, __int64 ticks)
{
	s_sections[section].add(ticks);
}

void addModuleTime(int nameKey, __int64 ticks)
{
	int i;
	for (i = 0; i < s_moduleCount; ++i)
	{
		if (s_modules[i].nameKey == nameKey)
			break;
	}
	if (i == s_moduleCount)
	{
		if (s_moduleCount == MAX_MODULES)
			return;
		s_modules[i].nameKey = nameKey;
		++s_moduleCount;
	}
	s_modules[i].total.add(ticks);
}

void endLogicFrame(unsigned int frame, unsigned int objects, unsigned int particles)
{
	if (!g_enabled || frame == 0 || frame % REPORT_INTERVAL != 0)
		return;

	fprintf(s_file, "%u,count,Objects,%u,0,0\n", frame, objects);
	fprintf(s_file, "%u,count,Particles,%u,0,0\n", frame, particles);

	int i;
	for (i = 0; i < SectionCount; ++i)
	{
		if (s_sections[i].calls != 0)
			writeRow(frame, "section", s_names[i], s_sections[i]);
	}
	for (i = 0; i < s_moduleCount; ++i)
	{
		if (s_modules[i].total.calls != 0)
		{
			AsciiString name = TheNameKeyGenerator->keyToName((NameKeyType)s_modules[i].nameKey);
			writeRow(frame, "module", name.str(), s_modules[i].total);
		}
	}
	fflush(s_file);

	memset(s_sections, 0, sizeof(s_sections));
	memset(s_modules, 0, sizeof(s_modules));
	s_moduleCount = 0;
}

} // namespace ZHPerf
