// Scripted route measurement. Only compiled with the ZH_PATHTEST build switch.
// Start a skirmish map with "-file". One vehicle at a time drives the same legs
// between a few buildings. Every frame goes to pathtest.csv, then the game quits.

#include "GameLogic/TerrainLogic.h"
#include "GameLogic/Module/PhysicsUpdate.h"

static const char *const PATHTEST_UNITS[] =
{
	"ChinaVehicleDozer", "AmericaVehicleDozer", "ChinaTankBattleMaster",
	"AmericaTankCrusader", "AmericaVehicleHumvee", "ChinaVehicleSupplyTruck"
};

// Positions in (forward, side) units, seen from the Player 1 start toward the map centre.
static const Real PATHTEST_LEGS[][2] =
{
	{ 420.0f, 0.0f }, { 120.0f, 130.0f }, { 420.0f, 220.0f }, { 260.0f, -140.0f }, { 0.0f, 0.0f }
};

static const Real PATHTEST_BUILDINGS[][2] =
{
	{ 140.0f, -20.0f }, { 280.0f, 60.0f }, { 210.0f, 170.0f }
};

static const UnsignedInt PATHTEST_FIRST_FRAME = 60;
static const UnsignedInt PATHTEST_LEG_TIMEOUT = 1800;

static Coord3D pathTestPoint(const Coord3D &origin, const Coord2D &fwd, Real forward, Real side)
{
	Coord3D p;
	p.x = origin.x + fwd.x * forward - fwd.y * side;
	p.y = origin.y + fwd.y * forward + fwd.x * side;
	p.z = TheTerrainLogic->getGroundHeight(p.x, p.y);
	return p;
}

static Object *pathTestCreate(const char *name, const Coord3D &pos, Real angle)
{
	const ThingTemplate *what = TheThingFactory->findTemplate(name);
	if (what == nullptr)
		return nullptr;
	Object *obj = TheThingFactory->newObject(what, ThePlayerList->getLocalPlayer()->getDefaultTeam());
	obj->setPosition(&pos);
	obj->setOrientation(angle);
	return obj;
}

static void updatePathTest(UnsignedInt now)
{
	static FILE *out = nullptr;
	static Coord3D origin;
	static Coord2D fwd;
	static Int unitIndex = 0;
	static Int leg = -1;
	static ObjectID unitID = INVALID_ID;
	static UnsignedInt legStart = 0;
	static Bool done = FALSE;

	if (done || now < PATHTEST_FIRST_FRAME || TheTerrainLogic == nullptr)
		return;

	if (out == nullptr)
	{
		Region3D extent;
		TheTerrainLogic->getExtent(&extent);
		origin.x = (extent.lo.x + extent.hi.x) * 0.5f;
		origin.y = (extent.lo.y + extent.hi.y) * 0.5f;
		for (Waypoint *way = TheTerrainLogic->getFirstWaypoint(); way != nullptr; way = way->getNext())
		{
			if (way->getName().compareNoCase("Player_1_Start") == 0)
				origin = *way->getLocation();
		}
		fwd.x = (extent.lo.x + extent.hi.x) * 0.5f - origin.x;
		fwd.y = (extent.lo.y + extent.hi.y) * 0.5f - origin.y;
		const Real len = WWMath::Sqrt(fwd.x * fwd.x + fwd.y * fwd.y);
		if (len < 1.0f)
		{
			fwd.x = 1.0f;
			fwd.y = 0.0f;
		}
		else
		{
			fwd.x /= len;
			fwd.y /= len;
		}

		out = fopen("pathtest.csv", "w");
		if (out == nullptr)
		{
			done = TRUE;
			return;
		}
		for (Int b = 0; b < ARRAY_SIZE(PATHTEST_BUILDINGS); ++b)
		{
			const Coord3D pos = pathTestPoint(origin, fwd, PATHTEST_BUILDINGS[b][0], PATHTEST_BUILDINGS[b][1]);
			Object *building = pathTestCreate("AmericaPowerPlant", pos, 0.0f);
			if (building != nullptr)
			{
				TheAI->pathfinder()->addObjectToPathfindMap(building);
				fprintf(out, "building,%.2f,%.2f\n", pos.x, pos.y);
			}
		}
		for (Int l = 0; l < ARRAY_SIZE(PATHTEST_LEGS); ++l)
		{
			const Coord3D pos = pathTestPoint(origin, fwd, PATHTEST_LEGS[l][0], PATHTEST_LEGS[l][1]);
			fprintf(out, "target,%d,%.2f,%.2f\n", l, pos.x, pos.y);
		}
		legStart = now;
		return;
	}

	Object *unit = TheGameLogic->findObjectByID(unitID);
	if (unit == nullptr)
	{
		// Wait a moment so that the previous vehicle is gone before the next one appears.
		if (now < legStart + 30)
			return;
		if (unitIndex >= ARRAY_SIZE(PATHTEST_UNITS))
		{
			fprintf(out, "end\n");
			fclose(out);
			done = TRUE;
			TheGameEngine->setQuitting(TRUE);
			return;
		}
		const Coord3D pos = pathTestPoint(origin, fwd, 0.0f, 0.0f);
		unit = pathTestCreate(PATHTEST_UNITS[unitIndex], pos, WWMath::Atan2(fwd.y, fwd.x));
		if (unit == nullptr || unit->getAIUpdateInterface() == nullptr)
		{
			fprintf(out, "missing,%s\n", PATHTEST_UNITS[unitIndex]);
			++unitIndex;
			return;
		}
		unitID = unit->getID();
		leg = -1;
		legStart = now;
		return;
	}

	AIUpdateInterface *ai = unit->getAIUpdateInterface();
	const Coord3D *pos = unit->getPosition();
	if (leg >= 0)
	{
		const PhysicsBehavior *physics = unit->getPhysics();
		fprintf(out, "frame,%s,%d,%u,%.2f,%.2f,%.3f,%.3f\n", PATHTEST_UNITS[unitIndex], leg, now - legStart,
			pos->x, pos->y, unit->getOrientation(), physics ? physics->getVelocityMagnitude() : 0.0f);
	}

	const Bool arrived = now > legStart + 15 && ai->isIdle();
	const Bool timedOut = now > legStart + PATHTEST_LEG_TIMEOUT;
	if (arrived || timedOut)
	{
		if (leg >= 0)
		{
			const Coord3D target = pathTestPoint(origin, fwd, PATHTEST_LEGS[leg][0], PATHTEST_LEGS[leg][1]);
			const Real dx = target.x - pos->x;
			const Real dy = target.y - pos->y;
			fprintf(out, "leg,%s,%d,%u,%.1f,%s\n", PATHTEST_UNITS[unitIndex], leg, now - legStart,
				WWMath::Sqrt(dx * dx + dy * dy), timedOut ? "timeout" : "arrived");
		}
		++leg;
		if (leg >= ARRAY_SIZE(PATHTEST_LEGS))
		{
			TheGameLogic->destroyObject(unit);
			unitID = INVALID_ID;
			++unitIndex;
			legStart = now;
			return;
		}
		const Coord3D target = pathTestPoint(origin, fwd, PATHTEST_LEGS[leg][0], PATHTEST_LEGS[leg][1]);
		ai->aiMoveToPosition(&target, CMD_FROM_PLAYER);
		legStart = now;
	}
}
