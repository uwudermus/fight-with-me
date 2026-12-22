#include "FWM/VitalShift.h"

#include "FWM/Game.h"
#include "FWM/Log.h"
#include "FWM/Party.h"
#include "FWM/PathsLink.h"

namespace FWM::VitalShift
{
	namespace
	{
		constexpr std::size_t kRow = 16;  // id, health, magicka, stamina

		std::unordered_map<RE::FormID, Vitals::Shift> applied;

		void Add(RE::Actor* a_actor, RE::ActorValue a_value, std::int32_t a_amount)
		{
			if (a_amount != 0) {
				a_actor->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, a_value, static_cast<float>(a_amount));
			}
		}
	}

	Vitals::Own OwnOf(RE::Actor* a_actor)
	{
		Vitals::Own own;
		if (!a_actor) {
			return own;
		}
		auto*      values = a_actor->AsActorValueOwner();
		const auto it = applied.find(a_actor->GetFormID());
		const auto on = it != applied.end() ? it->second : Vitals::Shift{};
		own.health = values->GetPermanentActorValue(RE::ActorValue::kHealth) - static_cast<float>(on.health);
		own.magicka = values->GetPermanentActorValue(RE::ActorValue::kMagicka) - static_cast<float>(on.magicka);
		own.stamina = values->GetPermanentActorValue(RE::ActorValue::kStamina) - static_cast<float>(on.stamina);
		return own;
	}

	void Refresh()
	{
		for (const auto& member : Party::Members()) {
			auto actor = member.CanTakeRole() ? member.handle.get() : nullptr;
			if (!actor || actor->IsDead() || actor->IsPlayerRef()) {
				continue;
			}
			const auto* progress = PathsLink::Find(member.id);
			if (!progress) {
				continue;
			}
			auto       wanted = progress->record.shift;
			const auto it = applied.find(member.id);
			const auto on = it != applied.end() ? it->second : Vitals::Shift{};
			if (wanted == Vitals::Shift{} && on == Vitals::Shift{}) {
				continue;
			}
			// Another mod has lowered what it was taken from: give everything back before they are
			// left with next to nothing.
			const auto own = OwnOf(actor.get());
			if (own.health + static_cast<float>(wanted.health) < 50.0f || own.magicka + static_cast<float>(wanted.magicka) < 0.0f ||
				own.stamina + static_cast<float>(wanted.stamina) < 0.0f) {
				Log::Info("[Vitals] {} no longer has enough to share out as asked ({:.0f} / {:.0f} / {:.0f} of their own); put back."sv, member.name,
					own.health, own.magicka, own.stamina);
				(void)PathsLink::Unshift(member.id);
				wanted = {};
			}
			if (wanted == on) {
				continue;
			}
			Add(actor.get(), RE::ActorValue::kHealth, wanted.health - on.health);
			Add(actor.get(), RE::ActorValue::kMagicka, wanted.magicka - on.magicka);
			Add(actor.get(), RE::ActorValue::kStamina, wanted.stamina - on.stamina);
			if (wanted == Vitals::Shift{}) {
				applied.erase(member.id);
			} else {
				applied[member.id] = wanted;
			}
			Log::Info("[Vitals] {}: {:+} health, {:+} magicka, {:+} stamina on their own {:.0f} / {:.0f} / {:.0f}."sv, member.name, wanted.health,
				wanted.magicka, wanted.stamina, own.health, own.magicka, own.stamina);
		}
	}

	std::vector<std::uint8_t> Encode()
	{
		std::vector<std::uint8_t> out;
		out.reserve(applied.size() * kRow);
		for (const auto& [id, shift] : applied) {
			const std::array<std::int32_t, 4> row{ static_cast<std::int32_t>(id), shift.health, shift.magicka, shift.stamina };
			const auto                        at = out.size();
			out.resize(at + kRow);
			std::memcpy(out.data() + at, row.data(), kRow);
		}
		return out;
	}

	void Decode(const std::vector<std::uint8_t>& a_bytes, const std::function<RE::FormID(RE::FormID)>& a_resolve)
	{
		applied.clear();
		for (std::size_t at = 0; at + kRow <= a_bytes.size(); at += kRow) {
			std::array<std::int32_t, 4> row{};
			std::memcpy(row.data(), a_bytes.data() + at, kRow);
			if (const auto id = a_resolve(static_cast<RE::FormID>(row[0]))) {
				applied[id] = { row[1], row[2], row[3] };
			}
		}
	}

	void Clear()
	{
		applied.clear();
	}
}
