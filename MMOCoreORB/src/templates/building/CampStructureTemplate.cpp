/*
 * CampStructureObjectTemplate.cpp
 *
 *  Created on: Jan 2, 2012
 *      Author: Kyle
 */


#include "CampStructureTemplate.h"


void CampStructureTemplate::readObject(LuaObject* templateData) {
	SharedBuildingObjectTemplate::readObject(templateData);

	duration = templateData->getIntField("duration");
	radius = templateData->getFloatField("radius");
	experience = templateData->getIntField("experience");
	aggroMod = templateData->getIntField("aggroMod");
	skillRequired = templateData->getIntField("skillRequired");

	healthWoundRegenRate = templateData->getIntField("healthWoundRegenRate");
	actionWoundRegenRate = templateData->getIntField("actionWoundRegenRate");
	mindWoundRegenRate = templateData->getIntField("mindWoundRegenRate");

	ownerSkillMods.removeAll();

	LuaObject ownerMods = templateData->getObjectField("ownerSkillMods");

	if (ownerMods.isValidTable()) {
		lua_State* L = ownerMods.getLuaState();

		for (int i = 1; i <= ownerMods.getTableSize(); ++i) {
			lua_rawgeti(L, -1, i);
			LuaObject mod(L);

			String modName = mod.getStringAt(1);
			int modValue = mod.getIntAt(2);

			if (!modName.isEmpty() && modValue != 0)
				ownerSkillMods.put(modName, modValue);

			mod.pop();
		}
	}

	ownerMods.pop();
}

