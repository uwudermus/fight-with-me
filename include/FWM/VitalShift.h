#pragma once

#include "FWM/Vitals.h"

// The split of health, magicka and stamina the player asked for, put on the companion. It sits on
// the permanent modifier, which the save keeps, so what is on goes in the co-save beside it and is
// only ever corrected by the difference. Paths' own; main thread.

namespace FWM::VitalShift
{
	// With the roster: brings everyone in reach to what their record asks.
	void Refresh();

	// Their maximums without what was moved, and without passing buffs.
	[[nodiscard]] Vitals::Own OwnOf(RE::Actor* a_actor);

	[[nodiscard]] std::vector<std::uint8_t> Encode();
	void Decode(const std::vector<std::uint8_t>& a_bytes, const std::function<RE::FormID(RE::FormID)>& a_resolve);
	void Clear();
}
