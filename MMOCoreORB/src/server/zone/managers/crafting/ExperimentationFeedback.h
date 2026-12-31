/*
 * ExperimentationFeedback.h
 *
 * Pure (engine-free) formatting logic for the Bellum Gero Crafting Experimentation Precision feature.
 *
 * Inputs are the authoritative crafting percentages as fractions (0.8982 == 89.82%). Nothing here
 * feeds back into crafting: rounding is applied to the text only.
 */

#ifndef EXPERIMENTATIONFEEDBACK_H_
#define EXPERIMENTATIONFEEDBACK_H_

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace ExperimentationFeedback {
	constexpr int DEFAULT_DECIMAL_PLACES = 2;
	constexpr int MAX_DECIMAL_PLACES = 4; // a float fraction carries about 7 significant digits

	// Differences smaller than this (in percentage points) are float round-trip noise, not a change.
	constexpr double NOISE_TOLERANCE = 0.0001;

	struct Options {
		int decimalPlaces = DEFAULT_DECIMAL_PLACES;
		bool showPreviousValue = true;
		bool showImprovement = true;
		bool showMaximumPotential = true;
		bool showRemainingPotential = true;
	};

	struct Attribute {
		std::string name;
		std::string result; // success classification; empty if this attribute was not experimented on
		float previous = 0.f;
		float current = 0.f;
		float maximum = 0.f;
	};

	inline int validateDecimalPlaces(int places) {
		if (places < 0 || places > MAX_DECIMAL_PLACES)
			return DEFAULT_DECIMAL_PLACES;

		return places;
	}

	// Index matches CraftingManager::AMAZINGSUCCESS (0) through CraftingManager::CRITICALFAILURE (8).
	inline const char* resultName(int result) {
		static const char* names[] = {
			"Amazing Success", "Great Success", "Good Success", "Moderate Success", "Success",
			"Marginal Success", "OK", "Barely Successful", "Critical Failure"
		};

		if (result < 0 || result > 8)
			return "Unknown";

		return names[result];
	}

	// Percentage expressed in units of the smallest displayed digit, so that all arithmetic between
	// displayed numbers is exact and "-0.00" cannot occur.
	inline long long toDisplayUnits(double percent, int places) {
		return std::llround(percent * std::pow(10.0, places));
	}

	inline std::string formatUnits(long long units, int places) {
		long long scale = 1;

		for (int i = 0; i < places; ++i)
			scale *= 10;

		const long long absolute = std::llabs(units);
		char buffer[48];

		if (places == 0)
			std::snprintf(buffer, sizeof(buffer), "%s%lld", units < 0 ? "-" : "", absolute);
		else
			std::snprintf(buffer, sizeof(buffer), "%s%lld.%0*lld", units < 0 ? "-" : "", absolute / scale, places, absolute % scale);

		return buffer;
	}

	inline std::string formatPercent(float fraction, int places) {
		return formatUnits(toDisplayUnits(fraction * 100.0, places), places) + "%";
	}

	inline bool isChange(float previous, float current) {
		return std::fabs((current - (double)previous) * 100.0) >= NOISE_TOLERANCE;
	}

	// Signed change in percentage points. Agrees with the difference of the two displayed values.
	inline std::string formatChange(float previous, float current, int places) {
		if (!isChange(previous, current))
			return formatUnits(0, places);

		const long long units = toDisplayUnits(current * 100.0, places) - toDisplayUnits(previous * 100.0, places);
		const char* sign = current > previous ? "+" : "-";

		if (units == 0) // a real change, but too small to show at this precision
			return std::string(sign) + "<" + formatUnits(1, places);

		return std::string(sign) + formatUnits(std::llabs(units), places);
	}

	inline bool isAtMaximum(float current, float maximum) {
		return (maximum - (double)current) * 100.0 < NOISE_TOLERANCE;
	}

	inline std::string formatRemaining(float current, float maximum, int places) {
		if (isAtMaximum(current, maximum))
			return formatUnits(0, places);

		const long long units = toDisplayUnits(maximum * 100.0, places) - toDisplayUnits(current * 100.0, places);

		if (units <= 0)
			return "<" + formatUnits(1, places);

		return formatUnits(units, places);
	}

	// Full block used when a single attribute is reported.
	inline std::string buildDetailed(const Attribute& att, const Options& opt) {
		const int places = validateDecimalPlaces(opt.decimalPlaces);
		std::string text = "========== Experimentation Results ==========\n";

		if (!att.result.empty())
			text += "Result: " + att.result + "\n";

		text += "Attribute: " + att.name + "\n";

		if (opt.showPreviousValue)
			text += "Previous Value: " + formatPercent(att.previous, places) + "\n";

		text += "New Value: " + formatPercent(att.current, places);

		if (opt.showImprovement) {
			const bool loss = isChange(att.previous, att.current) && att.current < att.previous;

			text += std::string("\n") + (loss ? "Change: " : "Improvement: ") + formatChange(att.previous, att.current, places) + " percentage points";
		}

		if (opt.showMaximumPotential)
			text += "\nMaximum Potential: " + formatPercent(att.maximum, places);

		if (opt.showRemainingPotential) {
			text += "\nRemaining Potential: " + formatRemaining(att.current, att.maximum, places) + " percentage points";

			if (isAtMaximum(att.current, att.maximum))
				text += "\nMaximum experimentation potential reached.";
		}

		return text;
	}

	// One line per attribute, used when several are reported at once.
	inline std::string buildCompactLine(const Attribute& att, const Options& opt, bool showResult) {
		const int places = validateDecimalPlaces(opt.decimalPlaces);
		std::string text = att.name + ": ";

		if (opt.showPreviousValue)
			text += formatPercent(att.previous, places) + " -> ";

		text += formatPercent(att.current, places);

		if (opt.showImprovement)
			text += " (" + formatChange(att.previous, att.current, places) + " pp)";

		if (opt.showMaximumPotential)
			text += ", max " + formatPercent(att.maximum, places);

		if (opt.showRemainingPotential) {
			if (isAtMaximum(att.current, att.maximum))
				text += ", maximum reached";
			else
				text += ", remaining " + formatRemaining(att.current, att.maximum, places) + " pp";
		}

		if (showResult && !att.result.empty())
			text += " [" + att.result + "]";

		return text;
	}

	// Returns an empty string when there is nothing to report.
	inline std::string buildReport(const std::vector<Attribute>& attributes, const Options& opt) {
		if (attributes.empty())
			return "";

		if (attributes.size() == 1)
			return buildDetailed(attributes[0], opt);

		// Print the result once if every experimented attribute rolled the same, otherwise per line.
		std::string shared;
		bool mixed = false;

		for (const auto& att : attributes) {
			if (att.result.empty())
				continue;

			if (shared.empty())
				shared = att.result;
			else if (shared != att.result)
				mixed = true;
		}

		std::string text = "Experimentation Result";

		if (!mixed && !shared.empty())
			text += ": " + shared;

		for (const auto& att : attributes)
			text += "\n" + buildCompactLine(att, opt, mixed);

		return text;
	}
}

#endif /* EXPERIMENTATIONFEEDBACK_H_ */
