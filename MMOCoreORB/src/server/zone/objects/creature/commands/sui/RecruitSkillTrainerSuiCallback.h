/*
 * RecruitSkillTrainer.h
 *
 *  Created on: Apr. 26 2012
 *      Author: TragD
 */

#ifndef RECRUITSKILLTRAINERCALLBACK_H_
#define RECRUITSKILLTRAINERCALLBACK_H_

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/Zone.h"
#include "server/zone/managers/creature/CreatureManager.h"
#include "server/zone/managers/city/CityManager.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "conf/ConfigManager.h"

class RecruitSkillTrainerSuiCallback : public SuiCallback {
public:
	RecruitSkillTrainerSuiCallback(ZoneServer* server)
		: SuiCallback(server) {
	}

	// Mayor / militia recruit of an Imperial or Rebel Requisitions Officer. Free; at most ONE per faction per city; independent of
	// the skill trainer allocation; no maintenance (CityManager::collectMaintenance only walks the trainer list).
	void recruitRequisitionsOfficer(CreatureObject* player, CityRegion* city, Zone* zone, const String& faction) {
		const String factionName = faction == "imperial" ? "Imperial" : "Rebel";
		const String templateName = faction + "_requisitions_officer";
		const String logTag = "[FACTION-XP-OFFICER] ";

		ConfigManager* cm = ConfigManager::instance();

		if (!cm->getBool("Core3.FactionXPExchange.Enabled", false) || !cm->getBool("Core3.FactionXPExchange.EnableCityOfficers", true)) {
			player->sendSystemMessage("The Faction Experience Exchange service is currently unavailable.");
			return;
		}

		if (zone == nullptr || zone->getCreatureManager() == nullptr)
			return;

		Locker clocker(city, player);

		int minRank = cm->getInt("Core3.FactionXPExchange.MinimumCityRank", 2);

		if (city->getCityRank() < minRank) {
			player->sendSystemMessage("Your city must be at least Rank 2 - Village to recruit a Requisitions Officer.");
			Logger::console.info(logTag + "recruit denied (city rank " + String::valueOf((int)city->getCityRank()) + " < " + String::valueOf(minRank) + ") city=" + city->getCityRegionName());
			return;
		}

		if (player->isSwimming() || player->isIncapacitated() || player->isDead())
			return;

		// One officer per faction per city.
		for (int i = 0; i < city->getRequisitionOfficerCount(); ++i) {
			ManagedReference<SceneObject*> existing = city->getRequisitionOfficer(i);

			if (existing == nullptr || !existing->isAiAgent())
				continue;

			AiAgent* agent = existing->asAiAgent();

			if (agent != nullptr && agent->getCreatureTemplate() != nullptr && agent->getCreatureTemplate()->getTemplateName() == templateName) {
				player->sendSystemMessage("Your city already has a Requisitions Officer belonging to this faction.");
				Logger::console.info(logTag + "recruit denied (duplicate " + factionName + ") city=" + city->getCityRegionName());
				return;
			}
		}

		CreatureObject* officer = zone->getCreatureManager()->spawnCreature(
			templateName.hashCode(),
			0,
			player->getWorldPositionX(),
			player->getWorldPositionZ(),
			player->getWorldPositionY(),
			0,
			true
		);

		if (officer == nullptr) {
			player->sendSystemMessage("@city/city:st_fail"); // Failed to create the skill trainer for some reason. Try again.
			Logger::console.info(logTag + "recruit failed (spawn) city=" + city->getCityRegionName());
			return;
		}

		// Same removal radial as trainers (mayor/militia "Remove"); CityRemoveAmenityTask recognises officers.
		officer->setObjectMenuComponent("TrainerMenuComponent");
		officer->rotate(player->getDirectionAngle());

		city->addRequisitionOfficer(officer);

		if (!city->isRegistered())
			zone->unregisterObjectWithPlanetaryMap(officer);

		player->sendSystemMessage(String("Your city has successfully recruited an ") + factionName + " Requisitions Officer.");
		Logger::console.info(logTag + "recruited " + factionName + " officer city=" + city->getCityRegionName() + " by=" + player->getFirstName() + " oid=" + String::valueOf(officer->getObjectID()));
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		bool cancelPressed = (eventIndex == 1);

		if (cancelPressed)
			return;

		if (args->size() < 1)
			return;

		if (player->getParent() != nullptr)
			return;

		ManagedReference<CityRegion*> city = player->getCityRegion().get();
		CityManager* cityManager = player->getZoneServer()->getCityManager();
		if (city == nullptr || cityManager == nullptr)
			return;

		if (!city->isMayor(player->getObjectID()) &&
				!city->hasMilitiaPermission(player->getObjectID(), CityRegion::MILITIA_PERMISSION_RECRUIT_SKILL_TRAINER))
			return;

		Zone* zone = player->getZone();

		PlayerObject* ghost = player->getPlayerObject();
		if (ghost == nullptr)
			return;

		if (!ghost->hasAbility("recruitskilltrainer"))
			return;

		int option = Integer::valueOf(args->get(0).toString());

		// BG Faction XP Exchange: Requisitions Officers have their own rules (free, own limit, no maintenance, not a trainer slot),
		// so they must not pass through the skill trainer limit/treasury checks below.
		if (option == 44 || option == 45) {
			recruitRequisitionsOfficer(player, city, zone, option == 44 ? "imperial" : "rebel");
			return;
		}

		if (!cityManager->canSupportMoreTrainers(city)) {
					player->sendSystemMessage("@city/city:no_more_trainers"); // Your city can't support any more trainers at its current rank!
					return;
		}

		String trainerTemplatePath = "";
		bool isTrainingDummy = false;

		switch (option) {

		case 0: trainerTemplatePath = "trainer_architect";
				break;

		case 1: trainerTemplatePath = "trainer_armorsmith";
				break;

		case 2: trainerTemplatePath = "trainer_artisan";
				break;

		case 3: trainerTemplatePath = "trainer_bioengineer";
				break;

		case 4: trainerTemplatePath = "trainer_bountyhunter";
				break;

		case 5: trainerTemplatePath = "trainer_brawler";
				break;

		case 6: trainerTemplatePath = "trainer_carbine";
				break;

		case 7: trainerTemplatePath = "trainer_chef";
				break;

		case 8: trainerTemplatePath = "trainer_combatmedic";
				break;

		case 9: trainerTemplatePath = "trainer_commando";
				break;

		case 10: trainerTemplatePath = "trainer_creaturehandler";
				break;

		case 11: trainerTemplatePath = "trainer_dancer";
				break;

		case 12: trainerTemplatePath = "trainer_doctor";
				break;

		case 13: trainerTemplatePath = "trainer_droidengineer";
				break;

		case 14: trainerTemplatePath = "trainer_entertainer";
				break;

		case 15: trainerTemplatePath = "trainer_1hsword";
				break;

		case 16: trainerTemplatePath = "trainer_imagedesigner";
				break;

		case 17: trainerTemplatePath = "trainer_marksman";
				break;

		case 18: trainerTemplatePath = "trainer_medic";
				break;

		case 19: trainerTemplatePath = "trainer_merchant";
				break;

		case 20: trainerTemplatePath = "trainer_musician";
				break;

		case 21: trainerTemplatePath = "trainer_myswg";
				break;		

		case 22: trainerTemplatePath = "trainer_pistol";
				break;

		case 23: trainerTemplatePath = "trainer_polearm";
				break;

		case 24: trainerTemplatePath = "trainer_politician";
				break;

		case 25: trainerTemplatePath = "trainer_ranger";
				break;

		case 26: trainerTemplatePath = "trainer_rifleman";
				break;

		case 27: trainerTemplatePath = "trainer_scout";
				break;

		case 28: trainerTemplatePath = "trainer_smuggler";
				break;

		case 29: trainerTemplatePath = "trainer_squadleader";
				break;

		case 30: trainerTemplatePath = "trainer_2hsword";
				break;

		case 31: trainerTemplatePath = "trainer_tailor";
				break;

		case 32: trainerTemplatePath = "trainer_unarmed";
				break;

		case 33: trainerTemplatePath = "trainer_weaponsmith";
				break;

		case 34: trainerTemplatePath = "trainer_shipwright";
				break;		

		case 35: trainerTemplatePath = "trainer_informant_bh_l3";
				break;		

		case 36: trainerTemplatePath = "trainer_junkdealer";
				break;		

		case 37: trainerTemplatePath = "imperial_recruiter";
				break;		

		case 38: trainerTemplatePath = "rebel_recruiter";
				break;

		case 39: trainerTemplatePath = "training_dummy_raw";
				isTrainingDummy = true;
				break;

		case 40: trainerTemplatePath = "training_dummy_standard";
				isTrainingDummy = true;
				break;

		case 41: trainerTemplatePath = "training_dummy_acklay";
				isTrainingDummy = true;
				break;

		case 42: trainerTemplatePath = "training_dummy_krayt";
				isTrainingDummy = true;
				break;

		case 43: trainerTemplatePath = "training_dummy_jedi_hunter";
				isTrainingDummy = true;
				break;

		default:
				return;
		}

		if (trainerTemplatePath != "") {
			Locker clocker(city, player);

			if(city->getCityTreasury() < 1000) {
				StringIdChatParameter msg;
				msg.setStringId("@city/city:action_no_money");
				msg.setDI(1000);
				player->sendSystemMessage(msg); //"The city treasury must have %DI credits in order to perform that action.");
				return;

			}

			if(player->isSwimming() || player->isIncapacitated() || player->isDead()) {
				return;
			}

			CreatureObject* trainer = zone->getCreatureManager()->spawnCreature(
				trainerTemplatePath.hashCode(),
				0,
				player->getWorldPositionX(),
				player->getWorldPositionZ(),
				player->getWorldPositionY(),
				0,
				true
			);

			if (trainer == nullptr) {
				player->sendSystemMessage("@city/city:st_fail"); // Failed to create the skill trainer for some reason. Try again.
				return;
			}

			// spawnCreature() loads the mobile template after the persistent AI
			// object has initialized. Rebuild the behavior tree so the Training
			// Dummy's STATIONARY + NOAIAGGRO creature bitmask takes effect.
			if (isTrainingDummy && trainer->isAiAgent()) {
				AiAgent* trainingDummy = trainer->asAiAgent();

				if (trainingDummy != nullptr)
					trainingDummy->setAITemplate();
			}

			// Normal recruits use the city removal radial. Training Dummies use
			// their combined Reset + city removal component.
			trainer->setObjectMenuComponent(
				isTrainingDummy ? "TrainingDummyMenuComponent" : "TrainerMenuComponent"
			);

			trainer->rotate(player->getDirectionAngle());
			city->subtractFromCityTreasury(1000);
			city->addSkillTrainer(trainer);

			if (!city->isRegistered()) {
				zone->unregisterObjectWithPlanetaryMap(trainer);
			}
		}
	}
};

#endif /* RECRUITSKILLTRAINERCALLBACK_H_ */
