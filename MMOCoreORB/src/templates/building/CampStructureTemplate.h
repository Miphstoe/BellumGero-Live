/*
 * SharedStructureObjectTemplate.h
 *
 *  Created on: May 22, 2010
 *      Author: crush
 */

#ifndef CAMPSTRUCTURETEMPLATE_H_
#define CAMPSTRUCTURETEMPLATE_H_

#include "templates/building/SharedBuildingObjectTemplate.h"

class CampStructureTemplate : public SharedBuildingObjectTemplate {
protected:
	uint16 experience;
	uint16 duration;
	uint16 radius;
	uint16 aggroMod;
	uint16 skillRequired;
	uint16 healthWoundRegenRate;
	uint16 actionWoundRegenRate;
	uint16 mindWoundRegenRate;

	// Skill mods granted only to the camp's current owner while the camp is not abandoned
	// (the structure's regular skillMods apply to every visitor). Optional in the Lua template.
	VectorMap<String, int> ownerSkillMods;

public:
	CampStructureTemplate() : experience(0), duration(0), radius(0), aggroMod(0), skillRequired(0), healthWoundRegenRate(0),
		actionWoundRegenRate(0), mindWoundRegenRate(0) {
		ownerSkillMods.setNoDuplicateInsertPlan();
		ownerSkillMods.setNullValue(0);
	}

	~CampStructureTemplate() {

	}

	void readObject(LuaObject* templateData);

	bool isCampStructureTemplate() {
		return true;
	}

	inline int getDuration() const {
		return duration;
	}

	inline int getExperience() const {
		return experience;
	}

	inline int getRadius() const {
		return radius;
	}

	inline int getAggroMod() const {
		return aggroMod;
	}

	inline int getSkillRequired() const {
		return skillRequired;
	}

	inline int getHealthWoundRegenRate() {
		return healthWoundRegenRate;
	}

	inline int getActionWoundRegenRate() {
		return actionWoundRegenRate;
	}

	inline int getMindWoundRegenRate() {
		return mindWoundRegenRate;
	}

	inline const VectorMap<String, int>* getOwnerSkillMods() const {
		return &ownerSkillMods;
	}

};

#endif /* CAMPSTRUCTURETEMPLATE_H_ */
