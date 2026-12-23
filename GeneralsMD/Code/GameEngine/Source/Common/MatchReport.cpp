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

// See MatchReport.h. Everything here is read-only for the game. All data that the report
// needs is copied while the match runs, so writing the file needs no game objects.
//
// Files: the page template "MatchReport.html" lies next to the game exe. The report is
// written to <user data>\MatchReports\. Without the template, nothing is written.

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include <shellapi.h>
#include <string>
#include <vector>

#include "Common/MatchReport.h"
#include "Common/GlobalData.h"
#include "Common/Money.h"
#include "Common/NameKeyGenerator.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/PlayerTemplate.h"
#include "Common/ThingTemplate.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameNetwork/GameInfo.h"

namespace
{
	const UnsignedInt SAMPLE_FRAMES = 90;	// 3 seconds of game time
	const char *const DATA_MARKER = "/*MATCH_DATA*/null";

	struct PlayerEntry
	{
		Int index;			// index in ThePlayerList
		Int team;				// lobby team, -1 = none
		Bool isLocal;
		std::string name;
		std::string side;
		std::string ai;	// empty for a human
	};

	struct Sample
	{
		UnsignedInt frame;
		Int player;			// position in s_players
		Int army, money, earned, unitsBuilt, unitsLost, buildingsDestroyed, hasBuildings, free;
	};

	struct Loss
	{
		UnsignedInt frame;
		Int player;
		Int building;
		Int cost;
		Int x, y;				// map position, for the story of where the fight was
		std::string name;
	};

	Bool s_active = FALSE;
	Bool s_ended = FALSE;
	UnsignedInt s_lastFrame = 0;
	std::vector<PlayerEntry> s_players;
	std::vector<Sample> s_samples;
	std::vector<Loss> s_losses;
	std::vector<Int> s_free;
	std::string s_map;
	std::string s_reportPath;

	std::string toUtf8(const WideChar *text)
	{
		char buffer[512];
		const int length = WideCharToMultiByte(CP_UTF8, 0, text, -1, buffer, sizeof(buffer), nullptr, nullptr);
		return std::string(length > 0 ? buffer : "");
	}

	// Quoted string that is safe inside a <script> element.
	std::string quoted(const std::string &text)
	{
		std::string out("\"");
		char code[8];
		size_t i;
		for (i = 0; i < text.size(); ++i)
		{
			const unsigned char c = static_cast<unsigned char>(text[i]);
			if (c < 32 || c == '"' || c == '\\' || c == '<')
			{
				sprintf(code, "\\u%04x", c);
				out += code;
			}
			else
				out += text[i];
		}
		out += "\"";
		return out;
	}

	void appendNumber(std::string &out, Int value)
	{
		char buffer[16];
		sprintf(buffer, "%d", value);
		out += buffer;
	}

	Bool isRecordedGame()
	{
		const GameMode mode = TheGameLogic->getGameMode();
		return mode == GAME_SKIRMISH || mode == GAME_LAN || mode == GAME_INTERNET || mode == GAME_REPLAY;
	}

	Int findPlayer(const Player *player)
	{
		size_t i;
		for (i = 0; i < s_players.size(); ++i)
			if (player && s_players[i].index == player->getPlayerIndex())
				return static_cast<Int>(i);
		return -1;
	}

	Bool isFightingUnit(const Object *o)
	{
		return o->isKindOf(KINDOF_CAN_ATTACK)
			&& (o->isKindOf(KINDOF_INFANTRY) || o->isKindOf(KINDOF_VEHICLE) || o->isKindOf(KINDOF_AIRCRAFT))
			&& !o->isKindOf(KINDOF_DOZER) && !o->isKindOf(KINDOF_HARVESTER);
	}

	struct ArmyCount
	{
		const Player *player;
		Int value;
	};

	void addArmyValue(Object *o, void *userData)
	{
		ArmyCount *count = static_cast<ArmyCount *>(userData);
		if (!o->isEffectivelyDead() && !o->testStatus(OBJECT_STATUS_UNDER_CONSTRUCTION) && isFightingUnit(o))
			count->value += o->getTemplate()->calcCostToBuild(count->player);
	}

	void begin()
	{
		s_players.clear();
		s_samples.clear();
		s_losses.clear();
		s_free.clear();
		s_ended = FALSE;
		s_map = "";

		if (!TheGameInfo)
			return;

		const char *mapPath = TheGameInfo->getMap().str();
		const char *slash = strrchr(mapPath, '\\');
		s_map = slash ? slash + 1 : mapPath;

		Int slotNum;
		for (slotNum = 0; slotNum < MAX_SLOTS; ++slotNum)
		{
			const GameSlot *slot = TheGameInfo->getConstSlot(slotNum);
			if (!slot || !slot->isOccupied())
				continue;

			AsciiString key;
			key.format("player%d", slotNum);
			Player *player = ThePlayerList->findPlayerWithNameKey(TheNameKeyGenerator->nameToKey(key));
			if (!player || !player->isPlayableSide() || player->isPlayerObserver() || !player->getPlayerTemplate())
				continue;

			PlayerEntry entry;
			entry.index = player->getPlayerIndex();
			entry.team = slot->getTeamNumber();
			entry.isLocal = player == ThePlayerList->getLocalPlayer();
			entry.side = toUtf8(player->getPlayerTemplate()->getDisplayName().str());
			entry.name = toUtf8(player->getPlayerDisplayName().str());
			switch (slot->getState())
			{
				case SLOT_EASY_AI:   entry.ai = "Easy"; break;
				case SLOT_MED_AI:    entry.ai = "Medium"; break;
				case SLOT_BRUTAL_AI: entry.ai = "Hard"; break;	// the game's own name for this slot is wrong
				default: break;
			}
			s_players.push_back(entry);
			s_free.push_back(0);
		}

		s_active = !s_players.empty();
	}

	void sample()
	{
		size_t i;
		const UnsignedInt frame = TheGameLogic->getFrame();
		for (i = 0; i < s_players.size(); ++i)
		{
			Player *player = ThePlayerList->getNthPlayer(s_players[i].index);
			if (!player)
				continue;

			ArmyCount count;
			count.player = player;
			count.value = 0;
			player->iterateObjects(addArmyValue, &count);

			ScoreKeeper *score = player->getScoreKeeper();
			Sample s;
			s.frame = frame;
			s.player = static_cast<Int>(i);
			s.army = count.value;
			s.money = static_cast<Int>(player->getMoney()->countMoney());
			s.earned = score->getTotalMoneyEarned();
			s.unitsBuilt = score->getTotalUnitsBuilt();
			s.unitsLost = score->getTotalUnitsLost();
			s.buildingsDestroyed = score->getTotalBuildingsDestroyed();
			s.hasBuildings = player->hasAnyBuildings() ? 1 : 0;
			s.free = s_free[i];
			s_samples.push_back(s);
		}
	}

	std::string buildData()
	{
		std::string out("{\"map\":");
		out += quoted(s_map);
		out += ",\"players\":[";
		size_t i;
		for (i = 0; i < s_players.size(); ++i)
		{
			const PlayerEntry &p = s_players[i];
			out += i ? ",{" : "{";
			out += "\"name\":" + quoted(p.name) + ",\"side\":" + quoted(p.side) + ",\"ai\":" + quoted(p.ai);
			out += ",\"team\":";
			appendNumber(out, p.team);
			out += p.isLocal ? ",\"you\":true}" : ",\"you\":false}";
		}

		// [second, player, army, money, earned, unitsBuilt, unitsLost, buildingsDestroyed, hasBuildings, free]
		out += "],\"samples\":[";
		for (i = 0; i < s_samples.size(); ++i)
		{
			const Sample &s = s_samples[i];
			const Int values[] = { static_cast<Int>(s.frame / LOGICFRAMES_PER_SECOND), s.player, s.army, s.money,
				s.earned, s.unitsBuilt, s.unitsLost, s.buildingsDestroyed, s.hasBuildings, s.free };
			size_t v;
			out += i ? ",[" : "[";
			for (v = 0; v < ARRAY_SIZE(values); ++v)
			{
				if (v)
					out += ",";
				appendNumber(out, values[v]);
			}
			out += "]";
		}

		// [second, player, name, isBuilding, cost, x, y]
		out += "],\"losses\":[";
		for (i = 0; i < s_losses.size(); ++i)
		{
			const Loss &l = s_losses[i];
			out += i ? ",[" : "[";
			appendNumber(out, static_cast<Int>(l.frame / LOGICFRAMES_PER_SECOND));
			out += ",";
			appendNumber(out, l.player);
			out += "," + quoted(l.name) + ",";
			appendNumber(out, l.building);
			out += ",";
			appendNumber(out, l.cost);
			out += ",";
			appendNumber(out, l.x);
			out += ",";
			appendNumber(out, l.y);
			out += "]";
		}
		out += "]}";
		return out;
	}

	void write()
	{
		if (s_samples.empty() || s_samples.back().frame < 30 * LOGICFRAMES_PER_SECOND)
			return;	// too short to say anything

		char exePath[_MAX_PATH];
		const DWORD length = GetModuleFileNameA(nullptr, exePath, sizeof(exePath));
		if (length == 0 || length >= sizeof(exePath))
			return;
		std::string templatePath(exePath);
		templatePath.erase(templatePath.rfind('\\') + 1);
		templatePath += "MatchReport.html";

		FILE *in = fopen(templatePath.c_str(), "rb");
		if (!in)
			return;
		std::string page;
		char buffer[4096];
		size_t read;
		while ((read = fread(buffer, 1, sizeof(buffer), in)) > 0)
			page.append(buffer, read);
		fclose(in);

		const size_t marker = page.find(DATA_MARKER);
		if (marker == std::string::npos)
			return;
		page.replace(marker, strlen(DATA_MARKER), buildData());

		std::string folder(TheGlobalData->getPath_UserData().str());
		folder += "MatchReports";
		CreateDirectoryA(folder.c_str(), nullptr);

		SYSTEMTIME now;
		GetLocalTime(&now);
		char fileName[64];
		sprintf(fileName, "\\%04d-%02d-%02d_%02d-%02d-%02d.html",
			now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
		const std::string path = folder + fileName;

		FILE *out = fopen(path.c_str(), "wb");
		if (!out)
			return;
		fwrite(page.data(), 1, page.size(), out);
		fclose(out);
		s_reportPath = path;
	}
}

void MatchReport::update()
{
	if (!TheGameLogic || !ThePlayerList || !isRecordedGame())
		return;

	const UnsignedInt frame = TheGameLogic->getFrame();
	if (frame == 0)
		return;

	if (s_active && frame < s_lastFrame)
		s_active = FALSE;	// another match was loaded
	s_lastFrame = frame;

	if (!s_active)
	{
		begin();
		if (s_active)
			sample();
		return;
	}

	if (s_ended)
		return;

	// The game stops scoring when the match is decided.
	if (!TheGameLogic->isScoringEnabled() && frame > 30 * LOGICFRAMES_PER_SECOND)
	{
		sample();
		s_ended = TRUE;
	}
	else if (frame % SAMPLE_FRAMES == 0)
		sample();
}

void MatchReport::finish()
{
	if (!s_active)
		return;
	if (!s_ended)
		sample();
	write();
	s_active = FALSE;
}

void MatchReport::shutdown()
{
	if (s_active)
	{
		write();	// uses only the recorded data
		s_active = FALSE;
	}
	if (!s_reportPath.empty() && !(TheGlobalData && TheGlobalData->m_headless))
		ShellExecuteA(nullptr, "open", s_reportPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void MatchReport::objectLost(const Object *victim)
{
	if (!s_active || s_ended || !victim || !TheGameLogic->isScoringEnabled())
		return;

	const Bool building = victim->isKindOf(KINDOF_STRUCTURE);
	if (!building && !isFightingUnit(victim) && !victim->isKindOf(KINDOF_DOZER) && !victim->isKindOf(KINDOF_HARVESTER))
		return;
	if (victim->testStatus(OBJECT_STATUS_UNDER_CONSTRUCTION))
		return;

	const Player *owner = victim->getControllingPlayer();
	const Int player = findPlayer(owner);
	if (player < 0)
		return;

	Loss loss;
	loss.frame = TheGameLogic->getFrame();
	loss.player = player;
	loss.building = building ? 1 : 0;
	loss.cost = victim->getTemplate()->calcCostToBuild(owner);
	loss.x = static_cast<Int>(victim->getPosition()->x);
	loss.y = static_cast<Int>(victim->getPosition()->y);
	loss.name = toUtf8(victim->getTemplate()->getDisplayName().str());
	if (loss.name.empty())
		loss.name = victim->getTemplate()->getName().str();
	s_losses.push_back(loss);
}

void MatchReport::freeMoney(const Player *player, Int amount)
{
	const Int position = findPlayer(player);
	if (s_active && position >= 0 && amount > 0)
		s_free[position] += amount;
}
