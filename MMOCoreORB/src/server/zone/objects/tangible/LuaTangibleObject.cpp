/*
 * LuaTangibleObject.cpp
 *
 *  Created on: 24/01/2012
 *      Author: xyborn
 */

#include "LuaTangibleObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/Container.h"
#include "templates/params/PaletteColorCustomizationVariable.h"
#include "templates/customization/AssetCustomizationManagerTemplate.h"
#include "templates/appearance/PaletteTemplate.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/tangible/attachment/Attachment.h"
#include "server/zone/objects/tangible/wearables/WearableObject.h"
#include "server/zone/objects/tangible/wearables/ArmorObject.h"
#include "server/zone/managers/skill/SkillModManager.h"

const char LuaTangibleObject::className[] = "LuaTangibleObject";

Luna<LuaTangibleObject>::RegType LuaTangibleObject::Register[] = {
		{ "_setObject", &LuaTangibleObject::_setObject },
		{ "_getObject", &LuaSceneObject::_getObject },
		{ "getOptionsBitmask", &LuaTangibleObject::getOptionsBitmask },
		{ "setOptionsBitmask", &LuaTangibleObject::setOptionsBitmask },
		{ "setPvpStatusBitmask", &LuaTangibleObject::setPvpStatusBitmask },
		{ "setPvpStatusBit", &LuaTangibleObject::setPvpStatusBit },
		{ "broadcastPvpStatusBitmask", &LuaTangibleObject::broadcastPvpStatusBitmask },
		{ "sendPvpStatusTo", &LuaTangibleObject::sendPvpStatusTo },
		{ "getPvpStatusBitmask", &LuaTangibleObject::getPvpStatusBitmask },
		{ "isChangingFactionStatus", &LuaTangibleObject::isChangingFactionStatus },
		{ "getFactionStatus", &LuaTangibleObject::getFactionStatus },
		{ "setFutureFactionStatus", &LuaTangibleObject::setFutureFactionStatus },
		{ "isOnLeave", &LuaTangibleObject::isOnLeave },
		{ "isOvert", &LuaTangibleObject::isOvert },
		{ "isCovert", &LuaTangibleObject::isCovert },
		{ "setCustomizationVariable", &LuaTangibleObject::setCustomizationVariable },
		{ "getPaletteColorCount", &LuaTangibleObject::getPaletteColorCount },
		{ "setConditionDamage", &LuaTangibleObject::setConditionDamage },
		{ "setMaxCondition", &LuaTangibleObject::setMaxCondition },
		{ "setMaxSockets", &LuaTangibleObject::setMaxSockets },
		{ "setFaction", &LuaTangibleObject::setFaction },
		{ "getFaction", &LuaTangibleObject::getFaction },
		{ "setFactionStatus", &LuaTangibleObject::setFactionStatus },
		{ "isImperial", &LuaTangibleObject::isImperial },
		{ "isRebel", &LuaTangibleObject::isRebel },
		{ "isNeutral", &LuaTangibleObject::isNeutral },
		{ "hasActiveArea", &LuaTangibleObject::hasActiveArea},
		{ "isInvisible", &LuaTangibleObject::isInvisible },
		{ "getLuaStringData", &LuaTangibleObject::getLuaStringData },
		{ "setLuaStringData", &LuaTangibleObject::setLuaStringData },
		{ "deleteLuaStringData", &LuaTangibleObject::deleteLuaStringData },
		{ "setOptionBit", &LuaTangibleObject::setOptionBit},
		{ "clearOptionBit", &LuaTangibleObject::clearOptionBit},
		{ "hasOptionBit", &LuaTangibleObject::hasOptionBit},
		{ "getCraftersName", &LuaTangibleObject::getCraftersName},
		{ "getJunkDealerNeeded", &LuaTangibleObject::getJunkDealerNeeded},
		{ "getJunkValue", &LuaTangibleObject::getJunkValue},
		{ "isBroken", &LuaTangibleObject::isBroken},
		{ "isSliced", &LuaTangibleObject::isSliced},
		{ "isNoTrade", &LuaTangibleObject::isNoTrade},
		{ "getMainDefender", &LuaTangibleObject::getMainDefender},
		{ "getConditionDamage", &LuaTangibleObject::getConditionDamage},
		{ "isActivated", &LuaTangibleObject::isActivated},
		{ "getCount", &LuaTangibleObject::getCount},
		{ "setCount", &LuaTangibleObject::setCount},
		{ "addAttachmentSkillModBonus", &LuaTangibleObject::addAttachmentSkillModBonus},
		{ "addMagicBit", &LuaTangibleObject::addMagicBit},
		{ "removeMagicBit", &LuaTangibleObject::removeMagicBit},
		{ "applyArmorBeskarTune", &LuaTangibleObject::applyArmorBeskarTune},
		{ "setLockedStatus", &LuaTangibleObject::setLockedStatus},
		{ "isContainerLocked", &LuaTangibleObject::isContainerLocked},
		{ 0, 0 }
};

LuaTangibleObject::LuaTangibleObject(lua_State *L) : LuaSceneObject(L) {
#ifdef DYNAMIC_CAST_LUAOBJECTS
	realObject = dynamic_cast<TangibleObject*>(_getRealSceneObject());

	E3_ASSERT(!_getRealSceneObject() || realObject != nullptr);
#else
	realObject = static_cast<TangibleObject*>(lua_touserdata(L, 1));
#endif
}

LuaTangibleObject::~LuaTangibleObject(){
}

int LuaTangibleObject::_setObject(lua_State* L) {
	LuaSceneObject::_setObject(L);

#ifdef DYNAMIC_CAST_LUAOBJECTS
	auto obj = dynamic_cast<TangibleObject*>(_getRealSceneObject());

	if (realObject != obj)
		realObject = obj;

	E3_ASSERT(!_getRealSceneObject() || realObject != nullptr);
#else
	auto obj = static_cast<TangibleObject*>(lua_touserdata(L, -1));

	if (realObject != obj)
		realObject = obj;
#endif

	return 0;
}

int LuaTangibleObject::setCustomizationVariable(lua_State* L) {
	String type = lua_tostring(L, -2);
	int value = lua_tonumber(L, -1);

	Locker locker(realObject);

	realObject->setCustomizationVariable(type, value, true);

	return 0;
}

int LuaTangibleObject::getPaletteColorCount(lua_State* L) {
	String variableName = lua_tostring(L, -1);

	String appearanceFilename = realObject->getObjectTemplate()->getAppearanceFilename();
	VectorMap<String, Reference<CustomizationVariable*> > variables;
	AssetCustomizationManagerTemplate::instance()->getCustomizationVariables(appearanceFilename.hashCode(), variables, false);

	int colors = 0;

	for (int i = 0; i < variables.size(); ++i) {
		const String& varkey = variables.elementAt(i).getKey();

		if (varkey.contains(variableName)) {
			CustomizationVariable* customizationVariable = variables.get(varkey).get();

			if (customizationVariable == nullptr)
				continue;

			PaletteColorCustomizationVariable* palette = dynamic_cast<PaletteColorCustomizationVariable*>(customizationVariable);

			if (palette != nullptr) {
				const auto& paletteFileName = palette->getPaletteFileName();
				UniqueReference<PaletteTemplate*> paletteTemplate(TemplateManager::instance()->getPaletteTemplate(paletteFileName));

				if (paletteTemplate == nullptr)
					continue;

				colors = paletteTemplate->getColorCount();

				break;
			}
		}
	}

	lua_pushinteger(L, colors);

	return 1;
}

int LuaTangibleObject::setOptionsBitmask(lua_State* L) {
	uint32 bitmask = lua_tointeger(L, -1);

	realObject->setOptionsBitmask(bitmask, true);

	return 0;
}

int LuaTangibleObject::setPvpStatusBitmask(lua_State* L) {
	uint32 bitmask = lua_tointeger(L, -1);

	realObject->setPvpStatusBitmask(bitmask, true);

	return 0;
}

int LuaTangibleObject::setPvpStatusBit(lua_State* L) {
	uint32 bit = lua_tointeger(L, -1);

	realObject->setPvpStatusBit(bit, true);

	return 0;
}

int LuaTangibleObject::getPvpStatusBitmask(lua_State* L) {
	uint32 bitmask = realObject->getPvpStatusBitmask();

	lua_pushinteger(L, bitmask);

	return 1;
}

int LuaTangibleObject::broadcastPvpStatusBitmask(lua_State* L) {
	realObject->broadcastPvpStatusBitmask();

	return 0;
}

int LuaTangibleObject::sendPvpStatusTo(lua_State* L) {
	CreatureObject* creature = (CreatureObject*) lua_touserdata(L, -1);

	if (creature == nullptr)
		return 0;

	realObject->sendPvpStatusTo(creature);

	return 0;
}

int LuaTangibleObject::isChangingFactionStatus(lua_State* L) {
	lua_pushboolean(L, realObject->getFutureFactionStatus() >= 0);

	return 1;
}

int LuaTangibleObject::setFutureFactionStatus(lua_State* L) {
	float status = lua_tonumber(L, -1);

	realObject->setFutureFactionStatus(status);

	return 0;
}

int LuaTangibleObject::getFactionStatus(lua_State* L) {
	lua_pushinteger(L, realObject->getFactionStatus());

	return 1;
}

int LuaTangibleObject::isOnLeave(lua_State* L) {
	lua_pushboolean(L, realObject->getFactionStatus() == FactionStatus::ONLEAVE);

	return 1;
}

int LuaTangibleObject::isOvert(lua_State* L) {
	lua_pushboolean(L, realObject->getFactionStatus() == FactionStatus::OVERT);

	return 1;
}

int LuaTangibleObject::isCovert(lua_State* L) {
	lua_pushboolean(L, realObject->getFactionStatus() == FactionStatus::COVERT);

	return 1;
}

int LuaTangibleObject::setConditionDamage(lua_State* L) {
	float damage = lua_tonumber(L, -1);

	Locker locker(realObject);

	realObject->setConditionDamage(damage, true);

	return 0;
}

int LuaTangibleObject::setMaxCondition(lua_State* L) {
	float damage = lua_tonumber(L, -1);

	realObject->setMaxCondition(damage, true);

	return 0;
}

int LuaTangibleObject::setMaxSockets(lua_State* L) {
    int sockets = lua_tointeger(L, -1);
    WearableObject* wear = cast<WearableObject*>(realObject);
    if (wear != nullptr) {
        wear->setMaxSockets(sockets); // clamped to MAXSOCKETS (4)
    }
    return 0;
}

int LuaTangibleObject::setFaction(lua_State* L){
	uint32 faction = lua_tointeger(L, -1);

	realObject->setFaction(faction);

	return 0;
}

int LuaTangibleObject::getFaction(lua_State* L){
	uint32 faction = realObject->getFaction();

	lua_pushinteger(L, faction);

	return 1;
}

int LuaTangibleObject::isImperial(lua_State* L){
	lua_pushboolean(L, realObject->isImperial());

	return 1;
}

int LuaTangibleObject::isRebel(lua_State* L){
	lua_pushboolean(L, realObject->isRebel());

	return 1;
}

int LuaTangibleObject::isNeutral(lua_State* L){
	lua_pushboolean(L, realObject->isNeutral());

	return 1;
}

int LuaTangibleObject::hasActiveArea(lua_State* L) {
	uint64 objectid = lua_tointeger(L, -1);

	bool res = realObject->hasActiveArea(objectid);

	lua_pushboolean(L, res);

	return 1;
}

int LuaTangibleObject::isInvisible(lua_State* L) {
	bool retVal = realObject->isInvisible();
	lua_pushboolean(L, retVal);

	return 1;
}

int LuaTangibleObject::setLuaStringData(lua_State *L) {
	Locker locker(realObject);

	String key = lua_tostring(L, -2);
	String data = lua_tostring(L, -1);

	realObject->setLuaStringData(key, data);
	return 0;
}

int LuaTangibleObject::deleteLuaStringData(lua_State* L) {
	Locker locker(realObject);

	String key = lua_tostring(L, -1);

	realObject->deleteLuaStringData(key);

	return 0;
}

int LuaTangibleObject::getLuaStringData(lua_State *L) {
	String key = lua_tostring(L, -1);
	String data = realObject->getLuaStringData(key);

	lua_pushstring(L, data.toCharArray());

	return 1;
}

int LuaTangibleObject::getOptionsBitmask(lua_State* L) {
	uint32 bitmask = realObject->getOptionsBitmask();

	lua_pushinteger(L, bitmask);

	return 1;
}

int LuaTangibleObject::setOptionBit(lua_State* L) {
	uint32 bit = lua_tointeger(L, -1);

	Locker locker(realObject);

	realObject->setOptionBit(bit, true);

	return 0;
}

int LuaTangibleObject::clearOptionBit(lua_State* L) {
	uint32 bit = lua_tointeger(L, -1);

	Locker locker(realObject);

	realObject->clearOptionBit(bit, true);

	return 0;
}

int LuaTangibleObject::hasOptionBit(lua_State* L) {
	uint32 bit = lua_tointeger(L, -1);

	bool retVal = realObject->getOptionsBitmask() & bit;
	lua_pushboolean(L, retVal);

	return 1;
}

int LuaTangibleObject::getCraftersName(lua_State* L) {
	lua_pushstring(L, realObject->getCraftersName().toCharArray());

	return 1;
}

int LuaTangibleObject::setFactionStatus(lua_State* L) {
	int status = lua_tointeger(L, -1);

	realObject->setFactionStatus(status);

	return 0;
}

int LuaTangibleObject::getJunkDealerNeeded(lua_State* L){
	int dealer = realObject->getJunkDealerNeeded();

	lua_pushinteger(L, dealer);

	return 1;
}

int LuaTangibleObject::getJunkValue(lua_State* L){
	int value = realObject->getJunkValue();

	lua_pushinteger(L, value);

	return 1;
}

int LuaTangibleObject::isBroken(lua_State* L){
	bool broken = realObject->isBroken();

	lua_pushboolean(L, broken);

	return 1;
}

int LuaTangibleObject::isSliced(lua_State* L){
	bool sliced = realObject->isSliced();

	lua_pushboolean(L, sliced);

	return 1;
}

int LuaTangibleObject::isNoTrade(lua_State* L){
	bool noTrade = realObject->isNoTrade();

	lua_pushboolean(L, noTrade);

	return 1;
}

int LuaTangibleObject::getMainDefender(lua_State* L) {
	Locker lock(realObject);

	SceneObject* defender = realObject->getMainDefender();

	if (defender == nullptr || !defender->isTangibleObject()) {
		lua_pushnil(L);
		return 1;
	}

	lua_pushlightuserdata(L, defender);

	return 1;
}

int LuaTangibleObject::getConditionDamage(lua_State* L){
	int conditionDamage = realObject->getConditionDamage();

	lua_pushinteger(L, conditionDamage);

	return 1;
}

int LuaTangibleObject::isActivated(lua_State* L){
	bool isActivated = (realObject->getOptionsBitmask() & OptionBitmask::ACTIVATED);

	lua_pushboolean(L, isActivated);

	return 1;
}

int LuaTangibleObject::getCount(lua_State* L) {
	if (realObject == nullptr) {
		lua_pushinteger(L, 0);
		return 1;
	}

	lua_pushinteger(L, realObject->getUseCount());
	return 1;
}

int LuaTangibleObject::setCount(lua_State* L) {
	int count = lua_tointeger(L, -1);

	if (realObject == nullptr || count < 0)
		return 0;

	realObject->setUseCount((unsigned int)count, true);
	return 0;
}

int LuaTangibleObject::addAttachmentSkillModBonus(lua_State* L) {
	if (realObject == nullptr)
		return 0;

	String modName = lua_tostring(L, -2);
	int value = lua_tointeger(L, -1);

	if (modName.isEmpty() || value == 0)
		return 0;

	Locker locker(realObject);

	auto attachment = dynamic_cast<Attachment*>(realObject);

	if (attachment != nullptr) {
		attachment->addSkillMod(modName, value);
		attachment->addMagicBit(false);
		return 0;
	}

	auto wearable = dynamic_cast<WearableObject*>(realObject);

	if (wearable != nullptr) {
		wearable->addSkillMod(SkillModManager::WEARABLE, modName, value);
		wearable->addMagicBit(false);
	}

	return 0;
}

int LuaTangibleObject::addMagicBit(lua_State* L) {
	if (realObject == nullptr)
		return 0;

	bool notifyClient = lua_toboolean(L, -1);
	realObject->addMagicBit(notifyClient);

	return 0;
}

int LuaTangibleObject::removeMagicBit(lua_State* L) {
	if (realObject == nullptr)
		return 0;

	bool notifyClient = lua_toboolean(L, -1);
	realObject->removeMagicBit(notifyClient);

	return 0;
}

int LuaTangibleObject::applyArmorBeskarTune(lua_State* L) {
	if (realObject == nullptr) {
		lua_pushboolean(L, 0);
		return 1;
	}

	float kineticDelta = lua_tonumber(L, 2);
	float energyDelta = lua_tonumber(L, 3);
	float blastDelta = lua_tonumber(L, 4);
	float heatDelta = lua_tonumber(L, 5);
	float acidDelta = lua_tonumber(L, 6);
	int maxConditionBonus = lua_tointeger(L, 7);

	Locker locker(realObject);

	if (!realObject->isArmorObject()) {
		lua_pushboolean(L, 0);
		return 1;
	}

	ArmorObject* armor = cast<ArmorObject*>(realObject);
	if (armor == nullptr) {
		lua_pushboolean(L, 0);
		return 1;
	}

	int applied = armor->applyBellumBeskarTune(kineticDelta, energyDelta, blastDelta, heatDelta, acidDelta, maxConditionBonus);
	lua_pushinteger(L, applied);
	return 1;
}

int LuaTangibleObject::setLockedStatus(lua_State* L) {
	bool lock = lua_toboolean(L, -1);

	if (realObject == nullptr || !realObject->isContainerObject())
		return 0;

	Container* container = cast<Container*>(realObject);

	if (container == nullptr)
		return 0;

	Locker locker(container);

	container->setLockedStatus(lock);

	return 0;
}

int LuaTangibleObject::isContainerLocked(lua_State* L) {
	if (realObject == nullptr || !realObject->isContainerObject()) {
		lua_pushboolean(L, 0);
		return 1;
	}

	Container* container = cast<Container*>(realObject);

	lua_pushboolean(L, container != nullptr && container->isContainerLocked());

	return 1;
}
