/*
 * RareCrystalQuality.h
 *
 * Pure (engine-free) logic for the Rare Crystal and Pearl Quality Roll feature.
 *
 * Probabilities are stored as integer parts-per-million (PPM) so the roll has exactly
 * 1,000,000 equally likely outcomes. 0.0005 (0.05%) -> 500 PPM, 0.005 (0.50%) -> 5000 PPM.
 *
 * Roll layout over r in [0, 999999]:
 *     [0, flawless)                    -> FLAWLESS
 *     [flawless, flawless + premium)   -> PREMIUM
 *     [flawless + premium, 1000000)    -> NONE (keep the natural, creature-level based quality)
 */

#ifndef RARECRYSTALQUALITY_H_
#define RARECRYSTALQUALITY_H_

#include <cmath>
#include <cstdint>

namespace RareCrystalQuality {
	constexpr uint32_t ROLL_RESOLUTION = 1000000; // Number of equally likely roll outcomes

	enum RollResult {
		ROLL_NONE = 0,
		ROLL_PREMIUM = 1,
		ROLL_FLAWLESS = 2
	};

	// Convert a fractional probability (0.005 == 0.5%) to PPM. Returns false (and leaves out untouched)
	// for NaN/inf, negative values, or values above 1.0.
	inline bool chanceToPPM(double chance, uint32_t& out) {
		if (!std::isfinite(chance) || chance < 0.0 || chance > 1.0)
			return false;

		out = (uint32_t)std::llround(chance * ROLL_RESOLUTION);
		return true;
	}

	// Validates both chances together. Combined probability must not exceed 100%.
	inline bool validateChances(double premiumChance, double flawlessChance, uint32_t& premiumPPM, uint32_t& flawlessPPM) {
		uint32_t p = 0, f = 0;

		if (!chanceToPPM(premiumChance, p) || !chanceToPPM(flawlessChance, f))
			return false;

		if ((uint64_t)p + (uint64_t)f > ROLL_RESOLUTION)
			return false;

		premiumPPM = p;
		flawlessPPM = f;
		return true;
	}

	// roll must be in [0, ROLL_RESOLUTION - 1] (System::random(ROLL_RESOLUTION - 1) is inclusive of its argument).
	inline RollResult resolveRoll(uint32_t roll, uint32_t premiumPPM, uint32_t flawlessPPM) {
		if (roll < flawlessPPM)
			return ROLL_FLAWLESS;

		if (roll < flawlessPPM + premiumPPM)
			return ROLL_PREMIUM;

		return ROLL_NONE;
	}

	// Quality tiers match LightsaberCrystalComponent::PREMIUM / FLAWLESS. The upgrade never lowers quality:
	// returns the tier to apply, or -1 when the item must be left untouched.
	inline int resolveUpgradeTier(RollResult result, int currentQuality, int premiumTier, int flawlessTier) {
		if (result == ROLL_FLAWLESS && currentQuality < flawlessTier)
			return flawlessTier;

		if (result == ROLL_PREMIUM && currentQuality < premiumTier)
			return premiumTier;

		return -1;
	}
}

#endif /* RARECRYSTALQUALITY_H_ */
