#include "LuaShipObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/ship/ShipObject.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/intangible/ShipControlDevice.h"
#include "server/zone/objects/intangible/tasks/StoreShipTask.h"
#include "server/zone/objects/ship/events/DestroyShipTask.h"
#include "conf/ConfigManager.h"
#include "server/zone/Zone.h"
#include <cmath>

const char LuaShipObject::className[] = "LuaShipObject";

Luna<LuaShipObject>::RegType LuaShipObject::Register[] = {
	{ "_setObject", &LuaShipObject::_setObject },
	{ "_getObject", &LuaSceneObject::_getObject },
	{ "getControlDeviceID", &LuaShipObject::getControlDeviceID },
	{ "storeShip", &LuaShipObject::storeShip },
	{ "getTotalShipDamage", &LuaShipObject::getTotalShipDamage },
	{ "repairShip", &LuaShipObject::repairShip },
	{ "getRepairableDamagePercent", &LuaShipObject::getRepairableDamagePercent },
	{ "getLastDamageReceivedMili", &LuaShipObject::getLastDamageReceivedMili },
	{ "getLastStationRepairMili", &LuaShipObject::getLastStationRepairMili },
	{ "isHyperspacing", &LuaShipObject::isHyperspacing },
	{ "performSpaceStationRepair", &LuaShipObject::performSpaceStationRepair },
	{ "getPilot", &LuaShipObject::getPilot },
	{ "getPilotID", &LuaShipObject::getPilotID },
	{ "getOwner", &LuaShipObject::getOwner },
	{ "getOwnerID", &LuaShipObject::getOwnerID },
	{ "scheduleDestroyShipTask", &LuaShipObject::scheduleDestroyShipTask },
	{ "ejectPassenger", &LuaShipObject::ejectPassenger },
	{ "canBePilotedBy", &LuaShipObject::canBePilotedBy },
	{ "hasUpperTurret", &LuaShipObject::hasUpperTurret },
	{ "hasLowerTurret", &LuaShipObject::hasLowerTurret },
	{ "isUpperTurretFunctional", &LuaShipObject::isUpperTurretFunctional },
	{ "isLowerTurretFunctional", &LuaShipObject::isLowerTurretFunctional },
	{ "getShipName", &LuaShipObject::getShipName },
	{ "setHyperspacing", &LuaShipObject::setHyperspacing },
	{ "setShipFactionString", &LuaShipObject::setShipFactionString },
	{ "getSpawnPointInFrontOfShip", &LuaShipObject::getSpawnPointInFrontOfShip },

	{ 0, 0}
};

LuaShipObject::LuaShipObject(lua_State *L) : LuaTangibleObject(L) {
#ifdef DYNAMIC_CAST_LUAOBJECTS
	realObject = dynamic_cast<ShipObject*>(_getRealSceneObject());
	assert(!_getRealSceneObject() || realObject != nullptr);
#else
	realObject = static_cast<ShipObject*>(lua_touserdata(L, 1));
#endif
}

LuaShipObject::~LuaShipObject(){
}

int LuaShipObject::_setObject(lua_State* L) {
	LuaTangibleObject::_setObject(L);

#ifdef DYNAMIC_CAST_LUAOBJECTS
	auto obj = dynamic_cast<ShipObject*>(_getRealSceneObject());

	if (obj != realObject)
		realObject = obj;

	assert(!_getRealSceneObject() || realObject != nullptr);
#else
	auto obj = static_cast<ShipObject*>(lua_touserdata(L, -1));

	if (realObject != obj)
		realObject = obj;
#endif

	return 0;
}

int LuaShipObject::getControlDeviceID(lua_State* L) {
	lua_pushinteger(L, realObject->getControlDeviceID());
	return 1;
}

int LuaShipObject::storeShip(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 5) {
		realObject->error() << "Improper number of arguments in LuaShipObject::storeShip.";
		return 0;
	}

	float y = lua_tonumber(L, -1);
	float z =  lua_tonumber(L, -2);
	float x = lua_tonumber(L, -3);
	String zoneName =  lua_tostring(L, -4);
	CreatureObject* player = (CreatureObject*) lua_touserdata(L, -5);

	if (player == nullptr)
		return 0;

	ZoneServer* zoneServer = player->getZoneServer();

	if (zoneServer == nullptr)
		return 0;

	ManagedReference<SceneObject*> device = zoneServer->getObject(realObject->getControlDeviceID());

	if (device == nullptr || !device->isShipControlDevice())
		return 0;

	ShipControlDevice* shipControlDevice = device.castTo<ShipControlDevice*>();

	if (shipControlDevice == nullptr)
		return 0;

	Vector3 coordinates(x, y, z);

	StoreShipTask* task = new StoreShipTask(player, shipControlDevice, zoneName, coordinates);

	if (task != nullptr)
		task->schedule(500);

	return 0;
}

int LuaShipObject::getTotalShipDamage(lua_State* L) {
	Locker lock(realObject);

	float totalDamage = realObject->getTotalShipDamage();

	lua_pushnumber(L, totalDamage);
	return 1;
}

int LuaShipObject::repairShip(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 3 && numberOfArguments != 4) {
		realObject->error() << "Improper number of arguments in LuaShipObject::repairShip.";
		return 0;
	}

	bool decay = true;
	int totalCost = 0;
	float repairPercent = 0.f;
	CreatureObject* player = nullptr;

	if (numberOfArguments == 4) {
		decay = lua_toboolean(L, -1);
		totalCost = lua_tointeger(L, -2);
		repairPercent = lua_tonumber(L, -3);
		player = (CreatureObject*) lua_touserdata(L, -4);
	} else {
		totalCost = lua_tointeger(L, -1);
		repairPercent = lua_tonumber(L, -2);
		player = (CreatureObject*) lua_touserdata(L, -3);
	}

	if (player == nullptr)
		return 0;

	// Lock the ship
	Locker lock(realObject);

	realObject->repairShip(repairPercent, decay);

	Locker clock(player, realObject);

	TransactionLog logCash(player, realObject, TrxCode::SHIPPINGSYSTEM, totalCost, true);

	// Deduct cost from player
	player->subtractCashCredits(totalCost);

	return 0;
}

int LuaShipObject::getRepairableDamagePercent(lua_State* L) {
	Locker lock(realObject);

	double percent = (double) realObject->getRepairableDamageRatio() * 100.0;

	lua_pushnumber(L, percent);
	return 1;
}

int LuaShipObject::getLastDamageReceivedMili(lua_State* L) {
	Locker lock(realObject);

	lua_pushinteger(L, realObject->getLastDamageReceivedMili());
	return 1;
}

int LuaShipObject::getLastStationRepairMili(lua_State* L) {
	Locker lock(realObject);

	lua_pushinteger(L, realObject->getLastStationRepairMili());
	return 1;
}

int LuaShipObject::isHyperspacing(lua_State* L) {
	Locker lock(realObject);

	lua_pushboolean(L, realObject->isHyperspacing());
	return 1;
}

int LuaShipObject::performSpaceStationRepair(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 3) {
		realObject->error() << "Improper number of arguments in LuaShipObject::performSpaceStationRepair.";
		lua_pushinteger(L, 9);
		return 1;
	}

	int expectedCost = lua_tointeger(L, -1);
	SceneObject* station = (SceneObject*) lua_touserdata(L, -2);
	CreatureObject* player = (CreatureObject*) lua_touserdata(L, -3);

	if (player == nullptr || station == nullptr) {
		lua_pushinteger(L, 9);
		return 1;
	}

	// Result codes:
	// 0 = success, 1 = disabled, 2 = unauthorized pilot, 3 = station/range invalid,
	// 4 = combat lockout, 5 = cooldown, 6 = no repairable damage, 7 = insufficient credits,
	// 8 = quote changed, 9 = invalid request, 10 = transaction already active

	const auto settings = ConfigManager::instance()->getSpaceStationRepairSettings();

	auto logResult = [&](const String& result, double damagePercent, int cost, int cashDeducted, int bankDeducted, int code) {
		if (!settings.logTransactions || realObject == nullptr || player == nullptr)
			return;

		auto zone = realObject->getZone();
		String zoneName = zone != nullptr ? zone->getZoneName() : String("unknown");

		Time now;

		realObject->info(true) << "[SPACE-STATION-REPAIR] time=" << now.getFormattedTime()
			<< " player=\"" << player->getFirstName() << "\" (" << player->getObjectID() << ")"
			<< " ship=\"" << realObject->getShipName() << "\" (" << realObject->getObjectID() << ")"
			<< " station=\"" << station->getDisplayedName() << "\" (" << station->getObjectID() << ")"
			<< " zone=" << zoneName
			<< " damagePercent=" << damagePercent
			<< " cost=" << cost
			<< " cashDeducted=" << cashDeducted
			<< " bankDeducted=" << bankDeducted
			<< " result=" << result
			<< " code=" << code;
	};

	Locker lock(realObject);
	Locker clock(player, realObject);

	if (!settings.enabled) {
		logResult("DISABLED", 0.0, 0, 0, 0, 1);
		lua_pushinteger(L, 1);
		return 1;
	}

	if (realObject->isStationRepairInProgress()) {
		logResult("IN_PROGRESS", 0.0, 0, 0, 0, 10);
		lua_pushinteger(L, 10);
		return 1;
	}

	if (!station->isSpaceStation()) {
		logResult("INVALID_STATION", 0.0, 0, 0, 0, 3);
		lua_pushinteger(L, 3);
		return 1;
	}

	auto zone = realObject->getZone();

	if (zone == nullptr || player->getZone() != zone || station->getZone() != zone) {
		logResult("INVALID_ZONE", 0.0, 0, 0, 0, 3);
		lua_pushinteger(L, 3);
		return 1;
	}

	auto pilot = realObject->getPilot();

	if (pilot == nullptr || pilot != player || !player->isPilotingShip()) {
		logResult("UNAUTHORIZED_PILOT", 0.0, 0, 0, 0, 2);
		lua_pushinteger(L, 2);
		return 1;
	}

	if (realObject->isHyperspacing() || !realObject->checkInConversationRange(station)) {
		logResult("OUT_OF_RANGE", 0.0, 0, 0, 0, 3);
		lua_pushinteger(L, 3);
		return 1;
	}

	Time now;
	uint64 nowMili = now.getMiliTime();

	if (settings.requireOutOfCombat) {
		uint64 lastDamage = realObject->getLastDamageReceivedMili();

		if (lastDamage > 0 && nowMili >= lastDamage && (nowMili - lastDamage) < (uint64) settings.combatLockoutSeconds * 1000ULL) {
			logResult("COMBAT_LOCKOUT", 0.0, 0, 0, 0, 4);
			lua_pushinteger(L, 4);
			return 1;
		}
	}

	uint64 lastRepair = realObject->getLastStationRepairMili();

	if (lastRepair > 0 && nowMili >= lastRepair && (nowMili - lastRepair) < (uint64) settings.repairCooldownSeconds * 1000ULL) {
		logResult("COOLDOWN", 0.0, 0, 0, 0, 5);
		lua_pushinteger(L, 5);
		return 1;
	}

	double damagePercent = (double) realObject->getRepairableDamageRatio() * 100.0;

	if (!std::isfinite(damagePercent) || damagePercent <= 0.0) {
		logResult("NO_DAMAGE", 0.0, 0, 0, 0, 6);
		lua_pushinteger(L, 6);
		return 1;
	}

	if (damagePercent > 100.0)
		damagePercent = 100.0;

	int cost = (int) std::floor((damagePercent / 100.0) * (double) settings.maxCost + 0.5);

	if (cost < settings.minCost)
		cost = settings.minCost;

	if (cost > settings.maxCost)
		cost = settings.maxCost;

	if (expectedCost != cost) {
		logResult("QUOTE_CHANGED", damagePercent, cost, 0, 0, 8);
		lua_pushinteger(L, 8);
		return 1;
	}

	long long cashAvailable = settings.allowCashPayment ? player->getCashCredits() : 0;
	long long bankAvailable = settings.allowBankPayment ? player->getBankCredits() : 0;
	int cashDeduct = 0;
	int bankDeduct = 0;

	if (settings.allowCashPayment && cashAvailable >= cost) {
		cashDeduct = cost;
	} else if (settings.allowBankPayment && bankAvailable >= cost) {
		bankDeduct = cost;
	} else if (settings.allowCombinedPayment && (cashAvailable + bankAvailable) >= cost) {
		if (settings.allowCashPayment) {
			cashDeduct = (cashAvailable < (long long) cost) ? (int) cashAvailable : cost;
		}

		int remainder = cost - cashDeduct;

		if (remainder > 0 && settings.allowBankPayment)
			bankDeduct = remainder;
	}

	if ((long long) cashDeduct + bankDeduct < cost) {
		logResult("INSUFFICIENT_CREDITS", damagePercent, cost, 0, 0, 7);
		lua_pushinteger(L, 7);
		return 1;
	}

	realObject->setStationRepairInProgress(true);

	if (cashDeduct > 0) {
		TransactionLog logCash(player, realObject, TrxCode::SHIPPINGSYSTEM, cashDeduct, true);
		player->subtractCashCredits(cashDeduct);
	}

	if (bankDeduct > 0) {
		TransactionLog logBank(player, realObject, TrxCode::BANK, bankDeduct, false);
		player->subtractBankCredits(bankDeduct);
	}

	realObject->repairAllDamage(settings.repairChassis, settings.repairArmor, settings.repairComponents);
	realObject->updateLastStationRepair();
	realObject->setStationRepairInProgress(false);

	logResult("SUCCESS", damagePercent, cost, cashDeduct, bankDeduct, 0);

	lua_pushinteger(L, 0);
	return 1;
}

int LuaShipObject::getPilot(lua_State* L) {
	auto pilot = realObject->getPilot();

	if (pilot == nullptr) {
		lua_pushnil(L);
	} else {
		lua_pushlightuserdata(L, pilot);
	}

	return 1;
}

int LuaShipObject::getPilotID(lua_State* L) {
	auto pilot = realObject->getPilot();
	uint64 pilotID = 0;

	if (pilot != nullptr)
		pilotID = pilot->getObjectID();

	lua_pushinteger(L, pilotID);

	return 1;
}

int LuaShipObject::getOwner(lua_State* L) {
	auto owner = realObject->getOwner().get();

	if (owner == nullptr) {
		lua_pushnil(L);
	} else {
		lua_pushlightuserdata(L, owner);
	}

	return 1;
}

int LuaShipObject::getOwnerID(lua_State* L) {
	uint64 ownerID = realObject->getOwnerID();

	lua_pushinteger(L, ownerID);

	return 1;
}

int LuaShipObject::scheduleDestroyShipTask(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	int delay = 4000;

	if (numberOfArguments > 1) {
		delay = lua_tointeger(L, -1);
	}

	auto destroyTask = new DestroyShipTask(realObject);

	if (destroyTask == nullptr) {
		return 0;
	}

	destroyTask->schedule(delay);

	return 0;
}

int LuaShipObject::ejectPassenger(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 2) {
		realObject->error() << "Improper number of arguments in LuaShipObject::ejectPassenger.";
		return 0;
	}

	Reference<CreatureObject*> playerRef = (CreatureObject*) lua_touserdata(L, -2);
	Reference<ShipObject*> shipRef = realObject;
	int delay = lua_tointeger(L, -1);

	if (playerRef == nullptr) {
		return 0;
	}

	Core::getTaskManager()->scheduleTask([shipRef, playerRef] () {
		if (playerRef == nullptr || shipRef == nullptr) {
			return;
		}

		Locker lock(shipRef);

		const auto launchZone = shipRef->getSpaceLaunchZone();
		const auto launchLoc = shipRef->getSpaceLaunchLocation();

		Locker clock(playerRef, playerRef);

		// Remove the player from the onboard list
		shipRef->removePlayerOnBoard(playerRef);

		// Send the player to the launch location
		playerRef->switchZone(launchZone, launchLoc.getX(), launchLoc.getZ(), launchLoc.getY(), 0, false, -1);
	}, "EjectPassengerLambda", delay);

	return 0;
}

int LuaShipObject::canBePilotedBy(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 1) {
		realObject->error() << "Improper number of arguments in LuaShipObject::canBePilotedBy.";
		return 0;
	}

	CreatureObject* player = (CreatureObject*)lua_touserdata(L, -1);
	bool canPilot = true;

	if (player != nullptr) {
		canPilot = realObject->canBePilotedBy(player);
	}

	lua_pushboolean(L, canPilot);

	return 1;
}

int LuaShipObject::hasUpperTurret(lua_State* L) {
	uint32 slot = Components::WEAPON_START;

	bool hasUpperTurret = realObject->isComponentInstalled(Components::WEAPON_START);

	lua_pushboolean(L, hasUpperTurret);

	return 1;
}

int LuaShipObject::hasLowerTurret(lua_State* L) {
	bool hasLowerTurret = realObject->isComponentInstalled(Components::WEAPON_START + 1);

	lua_pushboolean(L, hasLowerTurret);

	return 1;
}

int LuaShipObject::isUpperTurretFunctional(lua_State* L) {
	bool isUpperTurretFunctional = realObject->isComponentFunctional(Components::WEAPON_START);

	lua_pushboolean(L, isUpperTurretFunctional);

	return 1;
}

int LuaShipObject::isLowerTurretFunctional(lua_State* L) {
	bool isLowerTurretFunctional = realObject->isComponentFunctional(Components::WEAPON_START + 1);

	lua_pushboolean(L, isLowerTurretFunctional);

	return 1;
}

int LuaShipObject::getShipName(lua_State* L) {
	String shipName = realObject->getShipName();

	lua_pushstring(L, shipName.toCharArray());

	return 1;
}

int LuaShipObject::setHyperspacing(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 1) {
		realObject->error() << "Improper number of arguments in LuaShipObject::setHyperspacing.";
		return 0;
	}

	bool val = lua_toboolean(L, -1);

	Locker lock(realObject);

	realObject->setHyperspacing(val);

	return 0;
}

int LuaShipObject::setShipFactionString(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 1) {
		realObject->error() << "Improper number of arguments in LuaShipObject::setShipFactionString.";
		return 0;
	}

	String factionString = lua_tostring(L, -1);

	if (factionString.isEmpty()) {
		return 0;
	}

	Locker lock(realObject);

	realObject->setShipFactionString(factionString);
	realObject->broadcastPvpStatusBitmask();

	return 0;
}

int LuaShipObject::getSpawnPointInFrontOfShip(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	if (numberOfArguments != 2) {
		realObject->error() << "Improper number of arguments in LuaShipObject::setShipFactionString.";
		return 0;
	}

	float maxRange = lua_tonumber(L, -1);
	float minRange =  lua_tonumber(L, -2);

	if (minRange > maxRange) {
		std::swap(minRange, maxRange);
	}

	// Generate a random range value between minRange and maxRange
	float distance = System::random(maxRange - minRange) + minRange;

	Locker lock(realObject);

	const Vector3& shipPosition = realObject->getWorldPosition();
	const Matrix4& rotation = *realObject->getConjugateMatrix();

	// Get the forward vector
	Vector3 forward = Vector3(rotation[2][0], rotation[2][2], rotation[2][1]);

	// Scale by the chosen distance
	Vector3 newPosition = (forward * distance) + shipPosition;

	lua_newtable(L);
	lua_pushnumber(L, newPosition.getX());
	lua_pushnumber(L, newPosition.getZ());
	lua_pushnumber(L, newPosition.getY());
	lua_rawseti(L, -4, 3);
	lua_rawseti(L, -3, 2);
	lua_rawseti(L, -2, 1);

	return 1;
}