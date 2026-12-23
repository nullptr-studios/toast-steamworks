/**
 * @file social.cpp
 * @ingroup api_ext_steamworks
 */

#include "../steam.hpp"
#include "../steam_events.hpp"
#include "internal.hpp"

#include <toast/log.hpp>

namespace steam {

namespace _detail {

struct Social {
	/// @brief The overlay opened or closed
	/// @param e  What Steam sent
	STEAM_CALLBACK(Social, onOverlay, GameOverlayActivated_t);
	/// @brief The user pressed Join Game on a friend
	/// @param e  What Steam sent
	STEAM_CALLBACK(Social, onJoin, GameRichPresenceJoinRequested_t);

	bool open = false;    ///< Whether the overlay is open
};

/// @return The state, null while disconnected
static auto social() -> std::unique_ptr<Social>& {
	static std::unique_ptr<Social> instance;
	return instance;
}

void Social::onOverlay(GameOverlayActivated_t* e) {
	open = e->m_bActive != 0;
	event::send<SteamOverlayChanged>(open);
}

void Social::onJoin(GameRichPresenceJoinRequested_t* e) {
	event::send<SteamJoinRequested>(std::string(e->m_rgchConnect), e->m_steamIDFriend.ConvertToUint64());
}

void startSocial() {
	social() = std::make_unique<Social>();
}

void stopSocial() {
	SteamFriends()->ClearRichPresence();
	social().reset();
}

}

using _detail::Access;

namespace presence {

auto set(const std::string& key, const std::string& value) -> bool {
	const Access steam;
	if (!steam) {
		return false;
	}
	if (!SteamFriends()->SetRichPresence(key.c_str(), value.c_str())) {
		TOAST_WARN(
		    "Steam", "Steam refused the rich presence key {}, keys are limited to 63 characters, values to 255, and 30 keys", key
		);
		return false;
	}
	return true;
}

void clear() {
	const Access steam;
	if (steam) {
		SteamFriends()->ClearRichPresence();
	}
}

auto get(Id user, const std::string& key) -> std::string {
	const Access steam;
	return steam ? SteamFriends()->GetFriendRichPresence(CSteamID(user), key.c_str()) : "";
}

}

namespace overlay {

auto isAvailable() -> bool {
	const Access steam;
	return steam && _detail::overlayAllowed() && SteamUtils()->IsOverlayEnabled();
}

auto isOpen() -> bool {
	const Access steam;
	return steam && _detail::social()->open;
}

auto open(const std::string& page) -> bool {
	const Access steam;
	if (!isAvailable()) {
		return false;
	}
	SteamFriends()->ActivateGameOverlay(page.c_str());
	return true;
}

auto openUrl(const std::string& url) -> bool {
	const Access steam;
	if (!isAvailable()) {
		return false;
	}
	SteamFriends()->ActivateGameOverlayToWebPage(url.c_str());
	return true;
}

auto openStore(u32 app) -> bool {
	const Access steam;
	if (!isAvailable()) {
		return false;
	}
	SteamFriends()->ActivateGameOverlayToStore(app == 0 ? SteamUtils()->GetAppID() : app, k_EOverlayToStoreFlag_None);
	return true;
}

auto openInvite() -> bool {
	const Access steam;
	if (!isAvailable() || lobby::current() == 0) {
		return false;
	}
	SteamFriends()->ActivateGameOverlayInviteDialog(CSteamID(lobby::current()));
	return true;
}

}

}
