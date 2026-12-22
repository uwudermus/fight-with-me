#pragma once

#include <algorithm>
#include <cstdint>

// The player's own split of a companion's health, magicka and stamina. Only what is moved is
// kept, never the totals: whatever another mod or a level adds later still arrives, and putting
// everything back leaves them exactly as they were. A point moves one for one. No game types.

namespace FWM::Vitals
{
	enum class Vital : std::uint8_t { kHealth, kMagicka, kStamina };

	// Added to each on top of their own. Always adds up to nothing.
	struct Shift
	{
		std::int32_t health{ 0 };
		std::int32_t magicka{ 0 };
		std::int32_t stamina{ 0 };

		friend bool operator==(const Shift&, const Shift&) = default;
	};

	// Their own maximums, without the shift.
	struct Own
	{
		float health{ 0.0f };
		float magicka{ 0.0f };
		float stamina{ 0.0f };
	};

	inline constexpr std::int32_t kHealthFloor = 100;  // enough to live through one blow
	inline constexpr std::int32_t kOtherFloor = 10;    // an empty bar divides by nothing

	[[nodiscard]] constexpr std::int32_t& At(Shift& a_shift, Vital a_vital)
	{
		return a_vital == Vital::kHealth ? a_shift.health : a_vital == Vital::kMagicka ? a_shift.magicka : a_shift.stamina;
	}
	[[nodiscard]] constexpr float Of(const Own& a_own, Vital a_vital)
	{
		return a_vital == Vital::kHealth ? a_own.health : a_vital == Vital::kMagicka ? a_own.magicka : a_own.stamina;
	}
	[[nodiscard]] constexpr std::int32_t Floor(Vital a_vital) { return a_vital == Vital::kHealth ? kHealthFloor : kOtherFloor; }

	[[nodiscard]] constexpr bool Balanced(const Shift& a_shift)
	{
		return static_cast<std::int64_t>(a_shift.health) + a_shift.magicka + a_shift.stamina == 0;
	}

	// How much can still be taken out of one.
	[[nodiscard]] constexpr std::int32_t Spare(const Own& a_own, Shift a_shift, Vital a_from)
	{
		return std::max(static_cast<std::int32_t>(Of(a_own, a_from)) + At(a_shift, a_from) - Floor(a_from), 0);
	}

	// Moves up to a_points from one to another; returns how many went.
	constexpr std::int32_t Move(const Own& a_own, Shift& a_shift, Vital a_from, Vital a_to, std::int32_t a_points)
	{
		if (a_from == a_to || a_points <= 0) {
			return 0;
		}
		const auto moved = std::min(a_points, Spare(a_own, a_shift, a_from));
		At(a_shift, a_from) -= moved;
		At(a_shift, a_to) += moved;
		return moved;
	}
}
