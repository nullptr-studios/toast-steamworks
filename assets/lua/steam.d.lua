--[[
 * @file steam.d.lua
 * @author Xein
 * @date 23 Dec 2026
 * @brief The `steam` table: achievements, stats, leaderboards, presence, cloud, overlay, screenshots, timeline, lobbies
 * and peer-to-peer messages
 *
 * Every function is safe to call when Steam isn't connected: it does nothing and returns false, 0, nil or an empty table.
 * Answers that take time arrive as events, such as `Events.SteamLobbyJoined`.
]]

---@class SteamFriend
---@field id integer
---@field name string
---@field online boolean signed in to Steam
---@field in_game boolean playing this game right now

---@class SteamAchievement
---@field id string API name
---@field name string name shown to the player
---@field description string
---@field hidden boolean
---@field unlocked boolean
---@field unlock_time integer Unix time, 0 when it's locked

---@class SteamLeaderboardEntry
---@field user integer
---@field name string
---@field rank integer 1 is the best
---@field score integer

---@class SteamCloudFile
---@field name string
---@field size integer bytes
---@field time integer Unix time it was last written

---@class SteamCloudQuota
---@field total integer bytes allowed
---@field available integer bytes left

---@class SteamLobbyMemberInfo
---@field id integer
---@field name string
---@field owner boolean

---@class SteamLobbyResult
---@field id integer pass it to `steam.lobby.join()`
---@field members integer people inside
---@field limit integer room for this many

---@class SteamNetMessage
---@field sender integer
---@field data string bytes, exactly as sent

---@class SteamNetConnection
---@field connected boolean
---@field ping integer milliseconds, -1 when unknown
---@field quality number 0 to 1, -1 when unknown

---@class SteamTimelineEvent
---@field title string
---@field description? string
---@field icon? string `steam_marker` by default
---@field priority? integer 0 to 1000
---@field offset? number seconds from now, negative is the past
---@field duration? number seconds, 0 for a moment
---@field clip? SteamTimelineClip

---@class steamlib
steam = {}

--- Whether Steam is connected
---@return boolean
function steam.isConnected() end

--- Why Steam is or isn't available, as a sentence
---@return string
function steam.statusText() end

--- App ID in use, 0 when not connected
---@return integer
function steam.appId() end

--- Id of the signed-in user, 0 when not connected
---@return integer
function steam.userId() end

--- A user's display name
---@param user? integer the signed-in one by default
---@return string
function steam.userName(user) end

--- Language the player picked for the game, such as `english`
---@return string
function steam.language() end

--- The friends list
---@return SteamFriend[]
function steam.friends() end

--- Achievements, defined on the Steamworks site
steam.achievements = {}

--- Gives the user an achievement and stores it right away
---@param id string API name
---@return boolean ok
function steam.achievements.unlock(id) end

--- Locks an achievement again, for testing
---@param id string API name
---@return boolean ok
function steam.achievements.clear(id) end

--- Whether the user has an achievement
---@param id string API name
---@return boolean
function steam.achievements.isUnlocked(id) end

--- Shows a progress popup such as 7/10, without giving or saving anything
---@param id string API name
---@param current integer above 0 and below `maximum`
---@param maximum integer
---@return boolean ok
function steam.achievements.showProgress(id, current, maximum) end

--- Every achievement of the app
---@return SteamAchievement[]
function steam.achievements.list() end

--- Numbers per user, defined on the Steamworks site
steam.stats = {}

--- Reads a stat
---@param name string API name
---@return number? value nil if Steam doesn't know it
function steam.stats.get(name) end

--- Changes a stat, stored within a minute, on `store()` or when Steam disconnects
---@param name string API name
---@param value number
---@return boolean ok
function steam.stats.set(name, value) end

--- Adds to a stat
---@param name string API name
---@param amount? number 1 by default
---@return boolean ok
function steam.stats.add(name, amount) end

--- Sends changed stats to Steam now
---@return boolean ok
function steam.stats.store() end

--- Sets every stat back to its default, for testing
---@param achievements_too? boolean locks every achievement as well
---@return boolean ok
function steam.stats.resetAll(achievements_too) end

--- Leaderboards, answers arrive as `SteamLeaderboardLoaded` and `SteamScoreSubmitted`
steam.leaderboards = {}

---@enum SteamLeaderboardRange
steam.leaderboards.Range = {
    top = 0,
    around = 1,
    friends = 2,
}

--- Submits a score
---@param board string API name of the leaderboard
---@param score integer
---@param keep_best? boolean true by default, false replaces a better old score
function steam.leaderboards.submit(board, score, keep_best) end

--- Downloads entries of a board
---@param board string API name of the leaderboard
---@param range? SteamLeaderboardRange top by default
---@param count? integer 1 to 100, 10 by default
function steam.leaderboards.load(board, range, count) end

--- What the last `load()` of a board got
---@param board string API name of the leaderboard
---@return SteamLeaderboardEntry[]
function steam.leaderboards.entries(board) end

--- Rich presence, what friends see the user doing
steam.presence = {}

--- Sets a key
---@param key string
---@param value string empty removes the key
---@return boolean ok
function steam.presence.set(key, value) end

--- Removes every key
function steam.presence.clear() end

--- Reads a key of a friend
---@param user integer
---@param key string
---@return string
function steam.presence.get(user, key) end

--- Files Steam keeps in sync between the user's computers
steam.cloud = {}

--- Whether files sync
---@return boolean
function steam.cloud.isEnabled() end

--- Writes a whole file
---@param name string forward slashes, no `..`
---@param data string
---@return boolean ok
function steam.cloud.write(name, data) end

--- Reads a whole file
---@param name string forward slashes, no `..`
---@return string? data nil when it doesn't exist
function steam.cloud.read(name) end

--- Whether a file exists
---@param name string forward slashes, no `..`
---@return boolean
function steam.cloud.exists(name) end

--- Deletes a file, from every computer
---@param name string forward slashes, no `..`
---@return boolean ok
function steam.cloud.remove(name) end

--- Every file of the user for this game
---@return SteamCloudFile[]
function steam.cloud.list() end

--- Space used and left
---@return SteamCloudQuota
function steam.cloud.quota() end

--- The Steam overlay, only in the player, every call does nothing in the editor
steam.overlay = {}

--- Whether the overlay is ready, which can take a few seconds after the start
---@return boolean
function steam.overlay.isAvailable() end

--- Whether the overlay is open right now
---@return boolean
function steam.overlay.isOpen() end

--- Opens a page
---@param page? string `friends` by default, also `community`, `players`, `settings`, `officialgamegroup`, `stats` or `achievements`
---@return boolean ok
function steam.overlay.open(page) end

--- Opens a web page in the overlay's browser
---@param url string full address, with `https://`
---@return boolean ok
function steam.overlay.openUrl(url) end

--- Opens a store page
---@param app? integer this game by default
---@return boolean ok
function steam.overlay.openStore(app) end

--- Opens the invite dialog for the current lobby
---@return boolean ok
function steam.overlay.openInvite() end

--- Screenshots in the user's Steam library
steam.screenshots = {}

--- Takes a screenshot, or sends `SteamScreenshotRequested` when hooked
function steam.screenshots.take() end

--- Makes the game responsible for screenshots
---@param hooked boolean
function steam.screenshots.hook(hooked) end

--- Adds an image file to the library
---@param file string absolute path of a JPEG, PNG or TGA
---@param width integer
---@param height integer
---@return integer handle 0 on failure
function steam.screenshots.add(file, width, height) end

--- Adds raw pixels to the library
---@param rgb string tightly packed 8-bit RGB
---@param width integer
---@param height integer
---@return integer handle 0 on failure
function steam.screenshots.addPixels(rgb, width, height) end

--- Writes where in the game a screenshot was taken
---@param screenshot integer handle
---@param location string
---@return boolean ok
function steam.screenshots.setLocation(screenshot, location) end

--- Markers on the timeline of Steam's game recording
steam.timeline = {}

---@enum SteamTimelineMode
steam.timeline.Mode = {
    playing = 1,
    staging = 2,
    menus = 3,
    loading = 4,
}

---@enum SteamTimelineClip
steam.timeline.Clip = {
    none = 1,
    standard = 2,
    featured = 3,
}

--- Changes the color of the timeline
---@param mode SteamTimelineMode
function steam.timeline.setMode(mode) end

--- Describes the current moment, until the next call
---@param text string empty clears it
---@param offset? number seconds from now
function steam.timeline.setDescription(text, offset) end

--- Adds an event
---@param event SteamTimelineEvent
---@return integer handle 0 on failure
function steam.timeline.add(event) end

--- Starts an event that `finish()` ends
---@param event SteamTimelineEvent
---@return integer handle 0 on failure
function steam.timeline.start(event) end

--- Ends an event
---@param handle integer
function steam.timeline.finish(handle) end

--- Removes an event
---@param handle integer
function steam.timeline.remove(handle) end

--- Starts a phase, a match or a chapter, and ends the one before
---@param id? string your own id for it
function steam.timeline.startPhase(id) end

--- Ends the phase
function steam.timeline.endPhase() end

--- Tags the current phase
---@param name string
---@param group string
---@param icon? string
---@param priority? integer 0 to 1000
function steam.timeline.tagPhase(name, group, icon, priority) end

--- Sets a text of the current phase, such as a final score
---@param group string label
---@param value string
---@param priority? integer 0 to 1000
function steam.timeline.setPhaseAttribute(group, value, priority) end

--- Lobbies, a game is in one at a time
steam.lobby = {}

---@enum SteamLobbyType
steam.lobby.Type = {
    private = 0,
    friends = 1,
    public = 2,
    invisible = 3,
}

--- Creates a lobby and enters it, `SteamLobbyJoined` follows
---@param type? SteamLobbyType friends by default
---@param limit? integer 1 to 250, 4 by default
function steam.lobby.create(type, limit) end

--- Enters a lobby, leaving the current one, `SteamLobbyJoined` follows
---@param lobby integer
function steam.lobby.join(lobby) end

--- Leaves the lobby and closes the connections to its members
function steam.lobby.leave() end

--- The lobby the game is in, 0 for none
---@return integer
function steam.lobby.current() end

--- Owner of the lobby, 0 without one
---@return integer
function steam.lobby.owner() end

--- Whether the user owns the lobby
---@return boolean
function steam.lobby.isOwner() end

--- Everybody in the lobby, the user included
---@return SteamLobbyMemberInfo[]
function steam.lobby.members() end

--- Sets data every member sees, only the owner can
---@param key string
---@param value string empty removes the key
---@return boolean ok
function steam.lobby.setData(key, value) end

--- Reads lobby data
---@param key string
---@param lobby? integer the current one by default
---@return string
function steam.lobby.data(key, lobby) end

--- Sets data of the user that every member sees
---@param key string
---@param value string
function steam.lobby.setMemberData(key, value) end

--- Reads data of a member
---@param member integer
---@param key string
---@return string
function steam.lobby.memberData(member, key) end

--- Opens or closes the lobby to new members, only the owner can
---@param joinable boolean
---@return boolean ok
function steam.lobby.setJoinable(joinable) end

--- Sends a chat message, the sender gets it too as `SteamLobbyChat`
---@param text string up to 4 KiB
---@return boolean ok
function steam.lobby.chat(text) end

--- Invites a friend to the lobby
---@param user integer
---@return boolean ok
function steam.lobby.invite(user) end

--- Looks for lobbies, `SteamLobbiesFound` follows
---@param data? table<string, string> data they need, all of it
---@param count? integer 1 to 50, 20 by default
function steam.lobby.search(data, count) end

--- What the last `search()` found
---@return SteamLobbyResult[]
function steam.lobby.results() end

--- Lobby of the invite that started the game, 0 for none
---@return integer
function steam.lobby.launchInvite() end

--- Messages between players, through Valve's relays
steam.net = {}

--- Sends a message, connecting first when needed
---@param peer integer
---@param data string up to 512 KiB
---@param reliable? boolean arrives for sure and in order, true by default
---@param channel? integer 0 by default
---@return boolean ok
function steam.net.send(peer, data, reliable, channel) end

--- Sends a message to everybody else in the lobby
---@param data string
---@param reliable? boolean arrives for sure and in order, true by default
---@param channel? integer 0 by default
---@return integer count members it was sent to
function steam.net.broadcast(data, reliable, channel) end

--- Takes the messages that arrived, call it every tick
---@param channel? integer 0 by default
---@return SteamNetMessage[]
function steam.net.receive(channel) end

--- Accepts a peer that isn't in the lobby, after `SteamSessionRequest`
---@param peer integer
---@return boolean ok
function steam.net.accept(peer) end

--- Closes the connection to a peer
---@param peer integer
function steam.net.close(peer) end

--- State of the connection to a peer
---@param peer integer
---@return SteamNetConnection
function steam.net.connection(peer) end
