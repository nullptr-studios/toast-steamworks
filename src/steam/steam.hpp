/**
 * @file steam.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief Achievements, stats, leaderboards, presence, cloud, overlay, screenshots, timeline,
 * lobbies and peer-to-peer messages
 *
 * @ingroup api_ext_steamworks
 * @see @ref manual_ext_steamworks
 */

#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <toast/types.hpp>
#include <vector>

namespace steam {

using Id = u64;

/// Why Steam is or isn't available
enum class Status : u8 {
	offline,      ///< Not connected yet, or disconnected
	connected,    ///< Everything works
	no_sdk,       ///< The extension was built without Valve's SDK
	failed,       ///< Steam refused, statusText() has its message
};

/// @return Whether Steam is connected
/// @threadsafe
STEAM_API auto isConnected() -> bool;
/// @return Why Steam is or isn't available
/// @threadsafe
STEAM_API auto status() -> Status;
/// @return The status as a sentence, with Steam's own message after a failure
/// @threadsafe
STEAM_API auto statusText() -> std::string;
/// @return App ID in use, 0 when not connected
/// @threadsafe
STEAM_API auto appId() -> u32;
/// @return Id of the signed-in user, 0 when not connected
/// @threadsafe
STEAM_API auto userId() -> Id;
/**
 * @brief Returns a user's display name
 * @param user  User, 0 for the signed-in one
 * @return The name, empty or `[unknown]` until Steam has it
 * @threadsafe
 */
STEAM_API auto userName(Id user = 0) -> std::string;
/// @return Language the player picked for the game, such as `english`
/// @threadsafe
STEAM_API auto language() -> std::string;

/// One friend of the signed-in user
struct Friend {
	Id id = 0;               ///< Who it is
	std::string name;        ///< Display name
	bool online = false;     ///< Signed in to Steam
	bool in_game = false;    ///< Playing this game right now
};

/// @return The friends list
/// @threadsafe
STEAM_API auto friends() -> std::vector<Friend>;

/// Achievements, defined on the Steamworks site
namespace achievements {

/// One achievement and its state
struct Achievement {
	std::string id;             ///< API name
	std::string name;           ///< Name shown to the player, in their language
	std::string description;    ///< Description shown to the player
	bool hidden = false;        ///< Marked hidden on the Steamworks site
	bool unlocked = false;      ///< Whether the user has it
	i64 unlock_time = 0;        ///< Unix time it was unlocked, 0 when it isn't
};

/**
 * @brief Gives the user an achievement and stores it right away
 * @param id  API name
 * @return False if Steam doesn't know it
 * @threadsafe
 */
STEAM_API auto unlock(const std::string& id) -> bool;
/**
 * @brief Locks an achievement again, for testing
 * @param id  API name
 * @return False if Steam doesn't know it
 * @threadsafe
 */
STEAM_API auto clear(const std::string& id) -> bool;
/**
 * @brief Tells whether the user has an achievement
 * @param id  API name
 * @return True when unlocked
 * @threadsafe
 */
STEAM_API auto isUnlocked(const std::string& id) -> bool;
/**
 * @brief Shows a progress popup such as 7/10, without giving or saving anything
 * @param id       API name
 * @param current  Progress so far, above 0 and below @p maximum
 * @param maximum  Progress that would complete it
 * @return False if Steam refused
 * @threadsafe
 */
STEAM_API auto showProgress(const std::string& id, u32 current, u32 maximum) -> bool;
/// @return Every achievement of the app
/// @threadsafe
STEAM_API auto list() -> std::vector<Achievement>;

}

/// Stats, numbers per user defined on the Steamworks site
namespace stats {

/**
 * @brief Reads a stat, whether it was declared as an integer or a float
 * @param name  API name
 * @return The value, nothing if Steam doesn't know it
 * @threadsafe
 */
STEAM_API auto get(const std::string& name) -> std::optional<f64>;
/**
 * @brief Changes a stat, stored within a minute, on store() or when Steam disconnects
 * @param name   API name
 * @param value  New value, rounded when the stat is an integer
 * @return False if Steam doesn't know it or refused the value
 * @threadsafe
 */
STEAM_API auto set(const std::string& name, f64 value) -> bool;
/**
 * @brief Adds to a stat
 * @param name    API name
 * @param amount  Amount to add
 * @return False if Steam doesn't know it or refused the value
 * @threadsafe
 */
STEAM_API auto add(const std::string& name, f64 amount) -> bool;
/// @brief Sends changed stats to Steam now
/// @return False if Steam refused
/// @threadsafe
STEAM_API auto store() -> bool;
/**
 * @brief Sets every stat of the user back to its default, for testing
 * @param achievements_too  Locks every achievement as well
 * @return False if Steam refused
 * @threadsafe
 */
STEAM_API auto resetAll(bool achievements_too) -> bool;

}

/// Leaderboards, answers arrive as SteamLeaderboardLoaded and SteamScoreSubmitted
namespace leaderboards {

/// Which part of a board to download
enum class Range : u8 {
	top,        ///< The best entries
	around,     ///< Entries around the user
	friends,    ///< The user's friends
};

/// One downloaded line of a board
struct Entry {
	Id user = 0;         ///< Who
	std::string name;    ///< Their display name
	i32 rank = 0;        ///< Global rank, 1 is the best
	i32 score = 0;       ///< Their score
};

/**
 * @brief Submits a score
 * @param board       API name of the leaderboard
 * @param score       Score
 * @param keep_best   False replaces a better old score
 * @threadsafe
 */
STEAM_API void submit(const std::string& board, i32 score, bool keep_best = true);
/**
 * @brief Downloads entries of a board
 * @param board  API name of the leaderboard
 * @param range  Which entries
 * @param count  How many, 1 to 100, ignored for friends
 * @threadsafe
 */
STEAM_API void load(const std::string& board, Range range = Range::top, i32 count = 10);
/**
 * @brief Returns the entries of the last load() of a board
 * @param board  API name of the leaderboard
 * @return The entries, empty before SteamLeaderboardLoaded
 * @threadsafe
 */
STEAM_API auto entries(const std::string& board) -> std::vector<Entry>;

}

/// Rich presence, what friends see the user doing
namespace presence {

/**
 * @brief Sets a rich presence key
 *
 * `steam_display` picks a localization token from the Steamworks site. `connect` makes the friends list offer
 * Join Game, and its value comes back in SteamJoinRequested.
 *
 * @param key    Key
 * @param value  Value, empty removes the key
 * @return False if Steam refused
 * @threadsafe
 */
STEAM_API auto set(const std::string& key, const std::string& value) -> bool;
/// @brief Removes every key
/// @threadsafe
STEAM_API void clear();
/**
 * @brief Reads a key of a friend
 * @param user  Friend
 * @param key   Key
 * @return Its value, empty when it isn't set
 * @threadsafe
 */
STEAM_API auto get(Id user, const std::string& key) -> std::string;

}

/// Files Steam keeps in sync between the user's computers
namespace cloud {

/// A file in the cloud
struct File {
	std::string name;    ///< Name, may contain slashes
	i64 size = 0;        ///< Bytes
	i64 time = 0;        ///< Unix time it was last written
};

/// Space the user has for this game
struct Quota {
	u64 total = 0;        ///< Bytes allowed
	u64 available = 0;    ///< Bytes left
};

/// @return Whether files sync, both the user and the app must have the cloud on
/// @threadsafe
STEAM_API auto isEnabled() -> bool;
/**
 * @brief Writes a whole file
 * @param name  File name, forward slashes, no `..`
 * @param data  Contents, at most 100 MiB
 * @return False if the name is refused, the quota is full or Steam failed
 * @threadsafe
 */
STEAM_API auto write(const std::string& name, std::string_view data) -> bool;
/**
 * @brief Reads a whole file
 * @param name  File name
 * @return Its contents, nothing when it doesn't exist
 * @threadsafe
 */
STEAM_API auto read(const std::string& name) -> std::optional<std::string>;
/**
 * @brief Tells whether a file exists
 * @param name  File name
 * @return True when it does
 * @threadsafe
 */
STEAM_API auto exists(const std::string& name) -> bool;
/**
 * @brief Deletes a file, from every computer
 * @param name  File name
 * @return False when it doesn't exist
 * @threadsafe
 */
STEAM_API auto remove(const std::string& name) -> bool;
/// @return Every file of the user for this game
/// @threadsafe
STEAM_API auto list() -> std::vector<File>;
/// @return Space used and left
/// @threadsafe
STEAM_API auto quota() -> Quota;

}

/// The Steam overlay, only in the player, every call does nothing in the editor
namespace overlay {

/// @return Whether the overlay is ready, which can take a few seconds after the start
/// @threadsafe
STEAM_API auto isAvailable() -> bool;
/// @return Whether the overlay is open right now
/// @threadsafe
STEAM_API auto isOpen() -> bool;
/**
 * @brief Opens a page of the overlay
 * @param page  `friends`, `community`, `players`, `settings`, `officialgamegroup`, `stats` or `achievements`
 * @return False when the overlay isn't available
 * @threadsafe
 */
STEAM_API auto open(const std::string& page = "friends") -> bool;
/**
 * @brief Opens a web page in the overlay's browser
 * @param url  Full address, with `https://`
 * @return False when the overlay isn't available
 * @threadsafe
 */
STEAM_API auto openUrl(const std::string& url) -> bool;
/**
 * @brief Opens a store page
 * @param app  App ID, 0 for this game
 * @return False when the overlay isn't available
 * @threadsafe
 */
STEAM_API auto openStore(u32 app = 0) -> bool;
/// @brief Opens the invite dialog for the current lobby
/// @return False without a lobby or when the overlay isn't available
/// @threadsafe
STEAM_API auto openInvite() -> bool;

}

/// Screenshots in the user's Steam library
namespace screenshots {

/// @brief Takes a screenshot as if the user pressed the key, or sends SteamScreenshotRequested when hooked
/// @threadsafe
STEAM_API void take();
/**
 * @brief Makes the game responsible for screenshots, for games the overlay can't capture
 * @param hooked  True sends SteamScreenshotRequested instead of taking one
 * @threadsafe
 */
STEAM_API void hook(bool hooked);
/**
 * @brief Adds an image file to the library
 * @param file    Absolute path of a JPEG, PNG or TGA
 * @param width   Its width in pixels
 * @param height  Its height in pixels
 * @return Handle, 0 on failure
 * @threadsafe
 */
STEAM_API auto add(const std::string& file, i32 width, i32 height) -> u32;
/**
 * @brief Adds raw pixels to the library
 * @param rgb     Tightly packed 8-bit RGB
 * @param width   Width in pixels
 * @param height  Height in pixels
 * @return Handle, 0 on failure
 * @threadsafe
 */
STEAM_API auto addPixels(std::string_view rgb, i32 width, i32 height) -> u32;
/**
 * @brief Writes where in the game a screenshot was taken
 * @param screenshot  Handle from add() or SteamScreenshotReady
 * @param location    Place name
 * @return False if Steam refused
 * @threadsafe
 */
STEAM_API auto setLocation(u32 screenshot, const std::string& location) -> bool;

}

/// Markers on the timeline of Steam's game recording
namespace timeline {

/// What the game is doing, the color of the timeline
enum class Mode : u8 {
	playing = 1,    ///< In the game
	staging = 2,    ///< In a lobby or picking a character
	menus = 3,      ///< In menus
	loading = 4,    ///< On a loading screen
};

/// Whether Steam suggests an event as a clip
enum class Clip : u8 {
	none = 1,        ///< It doesn't
	standard = 2,    ///< It does
	featured = 3,    ///< It does, before the standard ones
};

/// A marker or a range on the timeline
struct Event {
	std::string title;                    ///< Title, in the user's language
	std::string description;              ///< Text under it
	std::string icon = "steam_marker";    ///< `steam_...` or an icon uploaded to the Steamworks site
	u32 priority = 0;                     ///< 0 to 1000, higher stands out more
	f32 offset = 0.0F;                    ///< Seconds from now, negative is the past
	f32 duration = 0.0F;                  ///< Seconds, 0 for a moment, at most 600
	Clip clip = Clip::none;               ///< Whether to suggest it as a clip
};

/// @brief Changes the color of the timeline
/// @param mode  What the game is doing
/// @threadsafe
STEAM_API void setMode(Mode mode);
/**
 * @brief Describes the current moment, until the next call
 * @param text    Text in the user's language, empty clears it
 * @param offset  Seconds from now, negative is the past
 * @threadsafe
 */
STEAM_API void setDescription(const std::string& text, f32 offset = 0.0F);
/**
 * @brief Adds an event
 * @param event  What to add
 * @return Handle, 0 on failure
 * @threadsafe
 */
STEAM_API auto add(const Event& event) -> u64;
/**
 * @brief Starts an event that finish() ends
 * @param event  What to add, its duration is ignored
 * @return Handle, 0 on failure
 * @threadsafe
 */
STEAM_API auto start(const Event& event) -> u64;
/// @brief Ends an event started with start()
/// @param handle  Its handle
/// @threadsafe
STEAM_API void finish(u64 handle);
/// @brief Removes an event
/// @param handle  Its handle
/// @threadsafe
STEAM_API void remove(u64 handle);
/// @brief Starts a phase, a match or a chapter, and ends the one before
/// @param id  Your own id for it, up to 63 characters, may be empty
/// @threadsafe
STEAM_API void startPhase(const std::string& id = {});
/// @brief Ends the phase
/// @threadsafe
STEAM_API void endPhase();
/**
 * @brief Tags the current phase
 * @param name      Tag, in the user's language
 * @param group     Group of tags it belongs to
 * @param icon      Icon name
 * @param priority  0 to 1000
 * @threadsafe
 */
STEAM_API void
    tagPhase(const std::string& name, const std::string& group, const std::string& icon = "steam_marker", u32 priority = 0);
/**
 * @brief Sets a text of the current phase, such as a final score
 * @param group     Label
 * @param value     Text, replaces the one before
 * @param priority  0 to 1000
 * @threadsafe
 */
STEAM_API void setPhaseAttribute(const std::string& group, const std::string& value, u32 priority = 0);

}

/// Lobbies, a game is in one at a time
namespace lobby {

/// Who can find and enter a lobby
enum class Type : u8 {
	private_lobby = 0,    ///< Only by invite
	friends = 1,          ///< Friends of the members, not in searches
	open = 2,             ///< Everybody, shown in searches
	invisible = 3,        ///< In searches, hidden from friends
};

/// Someone in the lobby
struct Member {
	Id id = 0;             ///< Who
	std::string name;      ///< Display name
	bool owner = false;    ///< Owns the lobby
};

/// A lobby found by search()
struct Result {
	Id id = 0;          ///< Lobby to pass to join()
	i32 members = 0;    ///< People inside
	i32 limit = 0;      ///< Room for this many
};

/// A pair of lobby data to search for
struct Filter {
	std::string key;      ///< Data key
	std::string value;    ///< Exact value it needs
};

/**
 * @brief Creates a lobby and enters it, SteamLobbyJoined follows
 * @param type   Who can enter
 * @param limit  Most members, 1 to 250
 * @threadsafe
 */
STEAM_API void create(Type type = Type::friends, i32 limit = 4);
/// @brief Enters a lobby, leaving the current one, SteamLobbyJoined follows
/// @param lobby  Lobby id
/// @threadsafe
STEAM_API void join(Id lobby);
/// @brief Leaves the lobby and closes the connections to its members
/// @threadsafe
STEAM_API void leave();
/// @return The lobby the game is in, 0 for none
/// @threadsafe
STEAM_API auto current() -> Id;
/// @return Owner of the lobby, 0 without one
/// @threadsafe
STEAM_API auto owner() -> Id;
/// @return Whether the user owns the lobby
/// @threadsafe
STEAM_API auto isOwner() -> bool;
/// @return Everybody in the lobby, the user included
/// @threadsafe
STEAM_API auto members() -> std::vector<Member>;
/**
 * @brief Sets data every member sees, only the owner can
 * @param key    Key
 * @param value  Value, empty removes the key
 * @return False if the user isn't the owner
 * @threadsafe
 */
STEAM_API auto setData(const std::string& key, const std::string& value) -> bool;
/**
 * @brief Reads lobby data
 * @param key    Key
 * @param lobby  Lobby, 0 for the current one, or one search() found
 * @return Value, empty when it isn't set
 * @threadsafe
 */
STEAM_API auto data(const std::string& key, Id lobby = 0) -> std::string;
/// @brief Sets data of the user that every member sees
/// @param key    Key
/// @param value  Value
/// @threadsafe
STEAM_API void setMemberData(const std::string& key, const std::string& value);
/**
 * @brief Reads data of a member
 * @param member  Member
 * @param key     Key
 * @return Value, empty when it isn't set
 * @threadsafe
 */
STEAM_API auto memberData(Id member, const std::string& key) -> std::string;
/**
 * @brief Opens or closes the lobby to new members, only the owner can
 * @param joinable  False when the match started
 * @return False if the user isn't the owner
 * @threadsafe
 */
STEAM_API auto setJoinable(bool joinable) -> bool;
/**
 * @brief Sends a chat message, the sender gets it too as SteamLobbyChat
 * @param text  Up to 4 KiB
 * @return False without a lobby or when it's too long
 * @threadsafe
 */
STEAM_API auto chat(const std::string& text) -> bool;
/**
 * @brief Invites a friend to the lobby
 * @param user  Friend
 * @return False without a lobby
 * @threadsafe
 */
STEAM_API auto invite(Id user) -> bool;
/**
 * @brief Looks for lobbies, SteamLobbiesFound follows
 * @param filters  Data they need, all of it
 * @param count    Most results, 1 to 50
 * @threadsafe
 */
STEAM_API void search(const std::vector<Filter>& filters = {}, i32 count = 20);
/// @return What the last search() found
/// @threadsafe
STEAM_API auto results() -> std::vector<Result>;
/// @return Lobby of the invite that started the game, 0 for none, join it from your first scene
/// @threadsafe
STEAM_API auto launchInvite() -> Id;

}

/// Messages between players, through Valve's relays so no address is shared and no port is opened
namespace net {

/// A received message
struct Message {
	Id sender = 0;       ///< Who sent it
	std::string data;    ///< Bytes, exactly as sent
};

/// State of the connection to a peer
struct Connection {
	bool connected = false;    ///< Messages are flowing
	i32 ping = -1;             ///< Milliseconds, -1 when unknown
	f32 quality = -1.0F;       ///< 0 to 1, share of packets that arrive, -1 when unknown
};

/**
 * @brief Sends a message, connecting first when needed
 * @param peer      Who to send it to
 * @param data      Bytes, up to 512 KiB, keep unreliable ones below 1200
 * @param reliable  Arrives for sure and in order, slower when packets get lost
 * @param channel   Your own number, read with receive()
 * @return False if Steam refused
 * @threadsafe
 */
STEAM_API auto send(Id peer, std::string_view data, bool reliable = true, i32 channel = 0) -> bool;
/**
 * @brief Sends a message to everybody else in the lobby
 * @param data      Bytes
 * @param reliable  Arrives for sure and in order
 * @param channel   Your own number
 * @return How many members it was sent to
 * @threadsafe
 */
STEAM_API auto broadcast(std::string_view data, bool reliable = true, i32 channel = 0) -> i32;
/**
 * @brief Takes the messages that arrived, call it every tick
 * @param channel  Channel they were sent on
 * @return The messages, oldest first per sender
 * @threadsafe
 */
STEAM_API auto receive(i32 channel = 0) -> std::vector<Message>;
/// @brief Accepts a peer that isn't in the lobby, after SteamSessionRequest
/// @param peer  Who
/// @return False if there was no request
/// @threadsafe
STEAM_API auto accept(Id peer) -> bool;
/// @brief Closes the connection to a peer
/// @param peer  Who
/// @threadsafe
STEAM_API void close(Id peer);
/**
 * @brief Looks at the connection to a peer
 * @param peer  Who
 * @return Its state
 * @threadsafe
 */
STEAM_API auto connection(Id peer) -> Connection;

}

}
