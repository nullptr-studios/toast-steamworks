/**
 * @file steam_events.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief Events the extension sends when Steam answers or something happens
 * @ingroup api_ext_steamworks
 */

#pragma once

#include <string>
#include <toast/events/event.hpp>
#include <toast/types.hpp>

namespace steam {

/**
 * @brief Steam connected or disconnected
 * @ingroup api_ext_steamworks
 */
struct SteamConnectionChanged : event::Event<SteamConnectionChanged> {
	/// @brief Makes the event
	/// @param connected  New state
	explicit SteamConnectionChanged(bool connected) : connected(connected) { }

	bool connected;    ///< Whether calls work now
};

/**
 * @brief The overlay opened or closed, the moment to pause a single player game
 * @ingroup api_ext_steamworks
 */
struct SteamOverlayChanged : event::Event<SteamOverlayChanged> {
	/// @brief Makes the event
	/// @param open  New state
	explicit SteamOverlayChanged(bool open) : open(open) { }

	bool open;    ///< Whether it's open now
};

/**
 * @brief Steam saved an achievement
 * @ingroup api_ext_steamworks
 */
struct SteamAchievementStored : event::Event<SteamAchievementStored> {
	/// @brief Makes the event
	/// @param id  API name
	explicit SteamAchievementStored(std::string id) : id(std::move(id)) { }

	std::string id;    ///< API name
};

/**
 * @brief leaderboards::load() finished
 * @ingroup api_ext_steamworks
 */
struct SteamLeaderboardLoaded : event::Event<SteamLeaderboardLoaded> {
	/**
	 * @brief Makes the event
	 * @param board  Leaderboard
	 * @param ok     Whether it worked
	 */
	SteamLeaderboardLoaded(std::string board, bool ok) : board(std::move(board)), ok(ok) { }

	std::string board;    ///< Leaderboard, for leaderboards::entries()
	bool ok;              ///< False when the board doesn't exist or Steam didn't answer
};

/**
 * @brief leaderboards::submit() finished
 * @ingroup api_ext_steamworks
 */
struct SteamScoreSubmitted : event::Event<SteamScoreSubmitted> {
	/**
	 * @brief Makes the event
	 * @param board     Leaderboard
	 * @param ok        Whether it worked
	 * @param improved  Whether the stored score changed
	 * @param rank      New global rank
	 */
	SteamScoreSubmitted(std::string board, bool ok, bool improved, i32 rank)
	    : board(std::move(board)),
	      ok(ok),
	      improved(improved),
	      rank(rank) { }

	std::string board;    ///< Leaderboard
	bool ok;              ///< False when the board doesn't exist or Steam didn't answer
	bool improved;        ///< Whether the stored score changed
	i32 rank;             ///< New global rank, 0 when it didn't change
};

/**
 * @brief The user pressed the screenshot key while screenshots::hook() is on
 * @ingroup api_ext_steamworks
 */
struct SteamScreenshotRequested : event::Event<SteamScreenshotRequested> { };

/**
 * @brief A screenshot is in the library
 * @ingroup api_ext_steamworks
 */
struct SteamScreenshotReady : event::Event<SteamScreenshotReady> {
	/**
	 * @brief Makes the event
	 * @param screenshot  Handle
	 * @param ok          Whether it was saved
	 */
	SteamScreenshotReady(u32 screenshot, bool ok) : screenshot(screenshot), ok(ok) { }

	u32 screenshot;    ///< Handle for screenshots::setLocation()
	bool ok;           ///< Whether it was saved
};

/**
 * @brief lobby::create() or lobby::join() finished
 * @ingroup api_ext_steamworks
 */
struct SteamLobbyJoined : event::Event<SteamLobbyJoined> {
	/**
	 * @brief Makes the event
	 * @param lobby    Lobby
	 * @param ok       Whether the user is inside
	 * @param created  Whether the user made it
	 * @param error    Why it failed
	 */
	SteamLobbyJoined(u64 lobby, bool ok, bool created, std::string error)
	    : lobby(lobby),
	      ok(ok),
	      created(created),
	      error(std::move(error)) { }

	u64 lobby;            ///< Lobby id
	bool ok;              ///< Whether the user is inside
	bool created;         ///< Whether it answers create()
	std::string error;    ///< Why it failed, empty when it didn't
};

/**
 * @brief Somebody else entered or left the lobby
 * @ingroup api_ext_steamworks
 */
struct SteamLobbyMember : event::Event<SteamLobbyMember> {
	/**
	 * @brief Makes the event
	 * @param member  Who
	 * @param name    Display name
	 * @param joined  Entered or left
	 */
	SteamLobbyMember(u64 member, std::string name, bool joined) : member(member), name(std::move(name)), joined(joined) { }

	u64 member;          ///< Who
	std::string name;    ///< Display name
	bool joined;         ///< True when they entered, false when they left or lost connection
};

/**
 * @brief Data of the lobby or of a member changed
 * @ingroup api_ext_steamworks
 */
struct SteamLobbyDataChanged : event::Event<SteamLobbyDataChanged> {
	/// @brief Makes the event
	/// @param member  Whose data
	explicit SteamLobbyDataChanged(u64 member) : member(member) { }

	u64 member;    ///< Member whose data changed, 0 for the lobby's own
};

/**
 * @brief A chat message in the lobby, the user's own included
 * @ingroup api_ext_steamworks
 */
struct SteamLobbyChat : event::Event<SteamLobbyChat> {
	/**
	 * @brief Makes the event
	 * @param sender  Who
	 * @param text    Message
	 */
	SteamLobbyChat(u64 sender, std::string text) : sender(sender), text(std::move(text)) { }

	u64 sender;          ///< Who wrote it
	std::string text;    ///< Message
};

/**
 * @brief lobby::search() finished
 * @ingroup api_ext_steamworks
 */
struct SteamLobbiesFound : event::Event<SteamLobbiesFound> {
	/// @brief Makes the event
	/// @param count  Results
	explicit SteamLobbiesFound(i32 count) : count(count) { }

	i32 count;    ///< How many lobby::results() has
};

/**
 * @brief The user accepted an invite to a lobby while the game runs
 * @ingroup api_ext_steamworks
 */
struct SteamLobbyInviteAccepted : event::Event<SteamLobbyInviteAccepted> {
	/**
	 * @brief Makes the event
	 * @param lobby  Lobby to join
	 * @param from   Who invited
	 */
	SteamLobbyInviteAccepted(u64 lobby, u64 from) : lobby(lobby), from(from) { }

	u64 lobby;    ///< Pass it to lobby::join()
	u64 from;     ///< Who invited, 0 when unknown
};

/**
 * @brief The user pressed Join Game on a friend whose `connect` presence is set
 * @ingroup api_ext_steamworks
 */
struct SteamJoinRequested : event::Event<SteamJoinRequested> {
	/**
	 * @brief Makes the event
	 * @param connect  Value of the friend's `connect` key
	 * @param from     Friend
	 */
	SteamJoinRequested(std::string connect, u64 from) : connect(std::move(connect)), from(from) { }

	std::string connect;    ///< Value of the friend's `connect` key
	u64 from;               ///< Friend
};

/**
 * @brief Somebody outside the lobby wants to send messages, net::accept() lets them
 * @ingroup api_ext_steamworks
 */
struct SteamSessionRequest : event::Event<SteamSessionRequest> {
	/// @brief Makes the event
	/// @param peer  Who
	explicit SteamSessionRequest(u64 peer) : peer(peer) { }

	u64 peer;    ///< Who
};

/**
 * @brief The connection to a peer failed or was lost
 * @ingroup api_ext_steamworks
 */
struct SteamSessionFailed : event::Event<SteamSessionFailed> {
	/**
	 * @brief Makes the event
	 * @param peer    Who
	 * @param reason  Steam's explanation
	 */
	SteamSessionFailed(u64 peer, std::string reason) : peer(peer), reason(std::move(reason)) { }

	u64 peer;              ///< Who
	std::string reason;    ///< Steam's explanation, in English
};

}
