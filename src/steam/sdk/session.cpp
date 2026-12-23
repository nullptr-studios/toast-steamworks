/**
 * @file session.cpp
 * @ingroup api_ext_steamworks
 */

#include "../session.hpp"

#include "../steam.hpp"
#include "../steam_events.hpp"
#include "internal.hpp"

#include <array>
#include <cstdlib>
#include <toast/log.hpp>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace steam {

namespace _detail {

struct Session {
	Status status = Status::offline;                       ///< Where it is
	std::string error;                                     ///< Steam's message after a failure
	bool overlay = false;                                  ///< Whether this process may show the overlay
	std::vector<std::unique_ptr<PendingCall>> pending;     ///< Calls without an answer
	std::vector<std::unique_ptr<PendingCall>> incoming;    ///< Calls started since the last sweep
};

/// @return The only session
static auto session() -> Session& {
	static Session instance;
	return instance;
}

/**
 * @brief Sets a variable of this process, where Steam looks for the App ID when it didn't start the game
 * @param name   Variable
 * @param value  Value
 */
static void setVariable(const char* name, const std::string& value) {
#if defined(_WIN32)
	SetEnvironmentVariableA(name, value.c_str());
#else
	setenv(name, value.c_str(), 1);
#endif
}

/**
 * @brief Receives the warnings of Steam's API
 * @param severity  1 for a warning
 * @param text      Message
 */
static void S_CALLTYPE onWarning(int severity, const char* text) {
	if (severity > 0) {
		TOAST_WARN("Steam", "{}", text);
	} else {
		TOAST_TRACE("Steam", "{}", text);
	}
}

auto mutex() -> std::recursive_mutex& {
	static std::recursive_mutex instance;
	return instance;
}

Access::Access() : m_lock(mutex()), m_ready(session().status == Status::connected) { }

void keep(std::unique_ptr<PendingCall> call) {
	session().incoming.push_back(std::move(call));
}

auto overlayAllowed() -> bool {
	return session().overlay;
}

auto connect(u32 app, bool overlay) -> bool {
	const std::scoped_lock lock(mutex());
	Session& s = session();
	if (s.status == Status::connected) {
		return true;
	}

	const std::string id = std::to_string(app);
	setVariable("SteamAppId", id);
	setVariable("SteamGameId", id);
	if (!overlay) {
		// keeps the overlay from drawing over the editor's own windows
		setVariable("SteamNoOverlayUIDrawing", "1");
	}

	SteamErrMsg message {};
	if (SteamAPI_InitEx(&message) != k_ESteamAPIInitResult_OK) {
		s.status = Status::failed;
		s.error = static_cast<const char*>(message);
		TOAST_WARN("Steam", "Could not connect to Steam with App ID {}: {}. The game goes on without it", app, s.error);
		return false;
	}

	s.status = Status::connected;
	s.error.clear();
	s.overlay = overlay;
	SteamUtils()->SetWarningMessageHook(&onWarning);
	SteamNetworkingUtils()->InitRelayNetworkAccess();
	startStats();
	startSocial();
	startScreenshots();
	startLobby();
	startNet();

	TOAST_INFO("Steam", "Connected as {} with App ID {}", SteamFriends()->GetPersonaName(), SteamUtils()->GetAppID());
	event::send<SteamConnectionChanged>(true);
	return true;
}

void disconnect() {
	const std::scoped_lock lock(mutex());
	Session& s = session();
	// a failure stays, so the editor can still show why after the scene stops
	if (s.status != Status::connected) {
		return;
	}
	stopLobby();
	stopNet();
	stopScreenshots();
	stopSocial();
	stopLeaderboards();
	stopStats();
	stopTool();
	// results still on their way would arrive in freed objects
	s.pending.clear();
	s.incoming.clear();
	s.status = Status::offline;
	s.overlay = false;
	SteamAPI_Shutdown();
	TOAST_INFO("Steam", "Disconnected");
	event::send<SteamConnectionChanged>(false);
}

void tick() {
	const std::scoped_lock lock(mutex());
	Session& s = session();
	if (s.status != Status::connected) {
		return;
	}
	// a handler may start another call, which goes to incoming so pending isn't changed while Steam walks it
	for (auto& call : s.incoming) {
		s.pending.push_back(std::move(call));
	}
	s.incoming.clear();
	SteamAPI_RunCallbacks();
	std::erase_if(s.pending, [](const auto& call) { return call->done; });
	std::erase_if(s.incoming, [](const auto& call) { return call->done; });
	tickStats();
}

auto checkLicense(u32 app) -> std::string {
	// before connect(), which sets the variable this looks for to know whether Steam started the game
	if (SteamAPI_RestartAppIfNecessary(app)) {
		return "restart";
	}
	if (!connect(app, true)) {
		return "This game needs Steam. Start Steam and try again.\n\n" + session().error;
	}
	if (!SteamApps()->BIsSubscribed()) {
		return "This Steam account doesn't own the game.";
	}
	return {};
}

auto sdkVersion() -> std::string {
	return TOAST_STEAMWORKS_VERSION;
}

}

using _detail::Access;

auto isConnected() -> bool {
	return static_cast<bool>(Access {});
}

auto status() -> Status {
	const std::scoped_lock lock(_detail::mutex());
	return _detail::session().status;
}

auto statusText() -> std::string {
	const std::scoped_lock lock(_detail::mutex());
	switch (_detail::session().status) {
		case Status::offline: return "Not connected";
		case Status::connected: return "Connected";
		case Status::no_sdk: return "Built without the Steamworks SDK";
		case Status::failed: return _detail::session().error;
	}
	return {};
}

auto appId() -> u32 {
	const Access steam;
	return steam ? SteamUtils()->GetAppID() : 0;
}

auto userId() -> Id {
	const Access steam;
	return steam ? SteamUser()->GetSteamID().ConvertToUint64() : 0;
}

auto userName(Id user) -> std::string {
	const Access steam;
	if (!steam) {
		return {};
	}
	return user == 0 ? SteamFriends()->GetPersonaName() : SteamFriends()->GetFriendPersonaName(CSteamID(user));
}

auto language() -> std::string {
	const Access steam;
	return steam ? SteamApps()->GetCurrentGameLanguage() : "";
}

auto friends() -> std::vector<Friend> {
	std::vector<Friend> out;
	const Access steam;
	if (!steam) {
		return out;
	}
	const int count = SteamFriends()->GetFriendCount(k_EFriendFlagImmediate);
	for (int i = 0; i < count; ++i) {
		const CSteamID id = SteamFriends()->GetFriendByIndex(i, k_EFriendFlagImmediate);
		FriendGameInfo_t game {};
		const bool playing = SteamFriends()->GetFriendGamePlayed(id, &game);
		out.push_back(
		    {.id = id.ConvertToUint64(),
				 .name = SteamFriends()->GetFriendPersonaName(id),
				 .online = SteamFriends()->GetFriendPersonaState(id) != k_EPersonaStateOffline,
				 .in_game = playing && game.m_gameID.AppID() == SteamUtils()->GetAppID()}
		);
	}
	return out;
}

}
