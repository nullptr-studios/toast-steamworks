/**
 * @file stats.cpp
 * @ingroup api_ext_steamworks
 */

#include "../steam.hpp"
#include "../steam_events.hpp"
#include "internal.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <toast/log.hpp>

namespace steam {

namespace _detail {

constexpr std::chrono::seconds store_interval {60};

struct Stats {
	/// @brief Steam saved an achievement
	/// @param e  What Steam sent
	STEAM_CALLBACK(Stats, onAchievement, UserAchievementStored_t);
	/// @brief Steam saved the stats, or refused some
	/// @param e  What Steam sent
	STEAM_CALLBACK(Stats, onStored, UserStatsStored_t);

	bool changed = false;                                ///< Something isn't stored yet
	std::chrono::steady_clock::time_point changed_at;    ///< When the oldest unstored change happened
	std::map<std::string, TouchedStat> touched;          ///< Stats used since Steam connected
};

/// @return The bookkeeping, null while disconnected
static auto stats() -> std::unique_ptr<Stats>& {
	static std::unique_ptr<Stats> instance;
	return instance;
}

void Stats::onAchievement(UserAchievementStored_t* e) {
	// a progress popup sends this too, with a maximum
	if (e->m_nMaxProgress == 0) {
		event::send<SteamAchievementStored>(std::string(e->m_rgchAchievementName));
	}
}

void Stats::onStored(UserStatsStored_t* e) {
	if (e->m_eResult == k_EResultInvalidParam) {
		TOAST_WARN(
		    "Steam", "Steam refused some stats, they broke a limit set on the Steamworks site and went back to their old values"
		);
	} else if (e->m_eResult != k_EResultOK) {
		TOAST_WARN("Steam", "Steam could not store the stats (result {})", static_cast<int>(e->m_eResult));
		changed = true;
		changed_at = std::chrono::steady_clock::now();
	}
}

void startStats() {
	stats() = std::make_unique<Stats>();
}

void stopStats() {
	if (stats() && stats()->changed) {
		SteamUserStats()->StoreStats();
	}
	stats().reset();
}

void tickStats() {
	if (stats()->changed && std::chrono::steady_clock::now() - stats()->changed_at >= store_interval) {
		steam::stats::store();
	}
}

auto touchedStats() -> std::map<std::string, TouchedStat> {
	const std::scoped_lock lock(mutex());
	return stats() ? stats()->touched : std::map<std::string, TouchedStat> {};
}

/**
 * @brief Logs a name Steam doesn't know
 * @param kind  `achievement` or `stat`
 * @param name  Name
 * @return False, to return from the caller
 */
static auto unknown(const char* kind, const std::string& name) -> bool {
	TOAST_WARN(
	    "Steam",
	    "There's no {} called {} in App ID {}, is it published on the Steamworks site?",
	    kind,
	    name,
	    SteamUtils()->GetAppID()
	);
	return false;
}

}

using _detail::Access;

namespace achievements {

auto unlock(const std::string& id) -> bool {
	const Access steam;
	if (!steam) {
		return false;
	}
	bool had = false;
	if (!SteamUserStats()->GetAchievement(id.c_str(), &had)) {
		return _detail::unknown("achievement", id);
	}
	if (had) {
		return true;
	}
	return SteamUserStats()->SetAchievement(id.c_str()) && stats::store();
}

auto clear(const std::string& id) -> bool {
	const Access steam;
	if (!steam) {
		return false;
	}
	return SteamUserStats()->ClearAchievement(id.c_str()) ? stats::store() : _detail::unknown("achievement", id);
}

auto isUnlocked(const std::string& id) -> bool {
	const Access steam;
	bool unlocked = false;
	return steam && SteamUserStats()->GetAchievement(id.c_str(), &unlocked) && unlocked;
}

auto showProgress(const std::string& id, u32 current, u32 maximum) -> bool {
	const Access steam;
	return steam && SteamUserStats()->IndicateAchievementProgress(id.c_str(), current, maximum);
}

auto list() -> std::vector<Achievement> {
	std::vector<Achievement> out;
	const Access steam;
	if (!steam) {
		return out;
	}
	const u32 count = SteamUserStats()->GetNumAchievements();
	for (u32 i = 0; i < count; ++i) {
		const char* id = SteamUserStats()->GetAchievementName(i);
		Achievement a {.id = id};
		u32 time = 0;
		SteamUserStats()->GetAchievementAndUnlockTime(id, &a.unlocked, &time);
		a.unlock_time = time;
		a.name = SteamUserStats()->GetAchievementDisplayAttribute(id, "name");
		a.description = SteamUserStats()->GetAchievementDisplayAttribute(id, "desc");
		a.hidden = std::string_view(SteamUserStats()->GetAchievementDisplayAttribute(id, "hidden")) == "1";
		out.push_back(std::move(a));
	}
	return out;
}

}

namespace stats {

auto get(const std::string& name) -> std::optional<f64> {
	const Access steam;
	if (!steam) {
		return std::nullopt;
	}
	std::optional<f64> value;
	int32 whole = 0;
	float real = 0.0F;
	const bool is_whole = SteamUserStats()->GetStat(name.c_str(), &whole);
	if (is_whole) {
		value = whole;
	} else if (SteamUserStats()->GetStat(name.c_str(), &real)) {
		value = real;
	} else {
		_detail::unknown("stat", name);
		return std::nullopt;
	}
	_detail::stats()->touched[name] = {.value = *value, .whole = is_whole};
	return value;
}

auto set(const std::string& name, f64 value) -> bool {
	const Access steam;
	if (!steam) {
		return false;
	}
	// a call with the wrong type fails, so try the declared one: only one of these reads works
	int32 whole = 0;
	float real = 0.0F;
	bool ok = false;
	const bool is_whole = SteamUserStats()->GetStat(name.c_str(), &whole);
	if (is_whole) {
		value = std::round(std::clamp<f64>(value, std::numeric_limits<int32>::min(), std::numeric_limits<int32>::max()));
		ok = SteamUserStats()->SetStat(name.c_str(), static_cast<int32>(value));
	} else if (SteamUserStats()->GetStat(name.c_str(), &real)) {
		ok = SteamUserStats()->SetStat(name.c_str(), static_cast<float>(value));
	} else {
		return _detail::unknown("stat", name);
	}
	if (!ok) {
		TOAST_WARN("Steam", "Steam refused {} for the stat {}, it breaks a limit set on the Steamworks site", value, name);
		return false;
	}
	auto& book = *_detail::stats();
	book.touched[name] = {.value = value, .whole = is_whole};
	if (!book.changed) {
		book.changed = true;
		book.changed_at = std::chrono::steady_clock::now();
	}
	return true;
}

auto add(const std::string& name, f64 amount) -> bool {
	const Access steam;
	const auto value = get(name);
	return value && set(name, *value + amount);
}

auto store() -> bool {
	const Access steam;
	if (!steam) {
		return false;
	}
	_detail::stats()->changed = false;
	return SteamUserStats()->StoreStats();
}

auto resetAll(bool achievements_too) -> bool {
	const Access steam;
	if (!steam || !SteamUserStats()->ResetAllStats(achievements_too)) {
		return false;
	}
	_detail::stats()->touched.clear();
	return store();
}

}

}
