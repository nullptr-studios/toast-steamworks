/**
 * @file ffi.cpp
 * @ingroup api_ext_steamworks
 */

#include "session.hpp"
#include "steam.hpp"

#include <algorithm>
#include <format>
#include <toast/extensions/extension.hpp>

namespace steam::_detail {

/**
 * @brief Writes a text as a JSON string
 * @param text  Text
 * @return The text in quotes, escaped
 */
static auto jsonString(std::string_view text) -> std::string {
	std::string out = "\"";
	for (const char c : text) {
		if (c == '"' || c == '\\') {
			out += '\\';
			out += c;
		} else if (static_cast<unsigned char>(c) < 0x20) {
			out += std::format("\\u{:04x}", static_cast<unsigned>(c));
		} else {
			out += c;
		}
	}
	return out + '"';
}

/**
 * @brief Writes a list as JSON
 * @param items  Anything iterable
 * @param write  Turns an item into JSON
 * @return The array
 */
template<typename Items, typename Write>
static auto array(const Items& items, Write write) -> std::string {
	std::string out = "[";
	for (const auto& item : items) {
		if (out.size() > 1) {
			out += ',';
		}
		out += write(item);
	}
	return out + ']';
}

/// @return Everything the Steam tool shows, as JSON
static auto snapshot() -> std::string {
	const std::scoped_lock lock(mutex());
	std::string out = std::format(
	    R"({{"sdk":{},"connected":{},"held":{},"status":{},"app":{},"user":{},"avatar":{})",
	    jsonString(sdkVersion()),
	    isConnected(),
	    connectionHeld(),
	    jsonString(statusText()),
	    appId(),
	    jsonString(userName()),
	    avatar()
	);
	out += R"(,"achievements":)" + array(achievements::list(), [](const achievements::Achievement& a) {
		       const AchievementArt art = achievementArt(a.id);
		       return std::format(
		           R"({{"id":{},"name":{},"description":{},"unlocked":{},"time":{},"icon":{},"players":{}}})",
		           jsonString(a.id),
		           jsonString(a.name),
		           jsonString(a.description),
		           a.unlocked,
		           a.unlock_time,
		           art.icon,
		           art.players
		       );
	       });
	out += R"(,"stats":)" + array(touchedStats(), [](const auto& entry) {
		       return std::format(
		           R"({{"name":{},"value":{},"whole":{}}})", jsonString(entry.first), entry.second.value, entry.second.whole
		       );
	       });
	// ids are strings, a JSON number would lose their last digits in some readers
	out += std::format(R"(,"lobby":"{}","members":)", lobby::current());
	out += array(lobby::members(), [](const lobby::Member& m) {
		return std::format(R"({{"id":"{}","name":{},"owner":{}}})", m.id, jsonString(m.name), m.owner);
	});
	out += R"(,"presence":)" + array(presenceKeys(), [](const auto& entry) {
		       return std::format(R"({{"key":{},"value":{}}})", jsonString(entry.first), jsonString(entry.second));
	       });
	const auto quota = cloud::quota();
	out +=
	    std::format(R"(,"cloud":{},"cloud_total":{},"cloud_free":{},"files":)", cloud::isEnabled(), quota.total, quota.available);
	out += array(cloud::list(), [](const cloud::File& f) {
		return std::format(R"({{"name":{},"size":{},"time":{}}})", jsonString(f.name), f.size, f.time);
	});
	return out + '}';
}

}

extern "C" {

/**
 * @brief Returns the state of the connection, the achievements and the stats
 * @return JSON, valid until the next call
 */
TOAST_EXTENSION_EXPORT const char* toast_steam_snapshot() noexcept {
	static std::string text;
	try {
		text = steam::_detail::snapshot();
	} catch (const std::exception&) { text = "{}"; }
	return text.c_str();
}

/**
 * @brief Copies a picture of the snapshot, an avatar or an achievement's icon
 * @param handle    From the snapshot
 * @param out       Gets RGBA pixels, may be null to only ask for the size
 * @param capacity  Bytes `out` holds
 * @param width     Gets the width
 * @param height    Gets the height
 * @return Bytes the picture has, 0 when there's none
 */
TOAST_EXTENSION_EXPORT int toast_steam_image(int handle, unsigned char* out, int capacity, int* width, int* height) noexcept {
	try {
		const auto image = steam::_detail::image(handle);
		*width = static_cast<int>(image.width);
		*height = static_cast<int>(image.height);
		const int bytes = static_cast<int>(image.pixels.size());
		if (out != nullptr && capacity >= bytes) {
			std::ranges::copy(image.pixels, out);
		}
		return bytes;
	} catch (const std::exception&) { return 0; }
}

/// @brief Connects or disconnects while no scene plays
/// @param hold  1 to connect, 0 to disconnect
TOAST_EXTENSION_EXPORT void toast_steam_hold(int hold) noexcept {
	steam::_detail::holdConnection(hold != 0);
}

/**
 * @brief Gives or takes away an achievement
 * @param id        API name
 * @param unlocked  1 to give it, 0 to take it away
 * @return 1 when Steam accepted it
 */
TOAST_EXTENSION_EXPORT int toast_steam_achievement(const char* id, int unlocked) noexcept {
	return (unlocked != 0 ? steam::achievements::unlock(id) : steam::achievements::clear(id)) ? 1 : 0;
}

/**
 * @brief Reads a stat, which adds it to the snapshot
 * @param name  API name
 * @return 1 when Steam knows it
 */
TOAST_EXTENSION_EXPORT int toast_steam_watch_stat(const char* name) noexcept {
	return steam::stats::get(name) ? 1 : 0;
}

/**
 * @brief Changes a stat, stored within a minute because dragging a value calls this many times
 * @param name   API name
 * @param value  Value
 * @return 1 when Steam accepted it
 */
TOAST_EXTENSION_EXPORT int toast_steam_set_stat(const char* name, double value) noexcept {
	return steam::stats::set(name, value) ? 1 : 0;
}

/// @brief Resets the stats and locks the achievements of the signed-in user
/// @return 1 when Steam accepted it
TOAST_EXTENSION_EXPORT int toast_steam_reset() noexcept {
	return steam::stats::resetAll(true) ? 1 : 0;
}
}
