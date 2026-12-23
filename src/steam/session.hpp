/**
 * @file session.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief The connection to Steam, driven by the extension and the editor
 * @ingroup api_ext_steamworks
 */

#pragma once

#include <map>
#include <mutex>
#include <string>
#include <toast/types.hpp>
#include <utility>
#include <vector>

namespace steam::_detail {

/// A stat the game used since Steam connected, for the Steam tool
struct TouchedStat {
	f64 value = 0.0;       ///< Current value
	bool whole = false;    ///< Declared as an integer on the Steamworks site
};

auto mutex() -> std::recursive_mutex&;

/**
 * @brief Connects to Steam, does nothing when it already is
 * @param app      App ID
 * @param overlay  Lets Steam draw its overlay in this process
 * @return Whether Steam is connected
 * @mainthread
 */
auto connect(u32 app, bool overlay) -> bool;

/// @brief Stores the stats, leaves the lobby and disconnects
/// @mainthread
void disconnect();

/// @brief Runs Steam's callbacks, once per frame
/// @mainthread
void tick();

/**
 * @brief Connects and checks that Steam started the game and the user owns it, for release builds with DRM
 * @param app  App ID
 * @return Empty to go on, `restart` when Steam is starting the game again, or a message for the player
 * @mainthread
 */
auto checkLicense(u32 app) -> std::string;

/**
 * @brief Keeps Steam connected in the editor while no scene plays, for the Steam tool
 * @param hold  False disconnects, unless a scene is playing
 * @mainthread
 */
void holdConnection(bool hold);

/// @return Whether the Steam tool keeps the connection
/// @mainthread
auto connectionHeld() -> bool;

/// @return Version of the SDK the extension was built with, such as `1.65`, empty without one
auto sdkVersion() -> std::string;

/// @return Stats read or written since Steam connected, for the Steam tool
auto touchedStats() -> std::map<std::string, TouchedStat>;

struct AchievementArt {
	i32 icon = 0;          ///< Handle for image(), 0 until Steam has downloaded it
	f64 players = -1.0;    ///< Percent of players who have it, -1 until Steam answers
};

/// @brief Returns the picture and the rarity of an achievement, the first call asks Steam for them
/// @param id  API name
/// @return What has arrived so far
auto achievementArt(const std::string& id) -> AchievementArt;

/// @return Handle of the user's avatar for image(), 0 until it's there
auto avatar() -> i32;

/// An RGBA picture
struct Image {
	u32 width = 0;             ///< Pixels
	u32 height = 0;            ///< Pixels
	std::vector<u8> pixels;    ///< width * height * 4 bytes, not premultiplied
};

/// @brief Copies a picture out of Steam
/// @param handle  From achievementArt() or avatar()
/// @return The picture, empty for an unknown handle
auto image(i32 handle) -> Image;

/// @return The rich presence keys of the user and their values
auto presenceKeys() -> std::vector<std::pair<std::string, std::string>>;

}
