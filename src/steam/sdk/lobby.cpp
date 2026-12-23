/**
 * @file lobby.cpp
 *
 * @ingroup api_ext_steamworks
 */

#include "../launch.hpp"
#include "../steam.hpp"
#include "../steam_events.hpp"
#include "internal.hpp"

#include <algorithm>
#include <array>
#include <toast/log.hpp>

namespace steam {

namespace _detail {

struct Lobby {
	/// @brief Somebody entered or left
	/// @param e  What Steam sent
	STEAM_CALLBACK(Lobby, onMember, LobbyChatUpdate_t);
	/// @brief Data changed
	/// @param e  What Steam sent
	STEAM_CALLBACK(Lobby, onData, LobbyDataUpdate_t);
	/// @brief A chat message
	/// @param e  What Steam sent
	STEAM_CALLBACK(Lobby, onChat, LobbyChatMsg_t);
	/// @brief The user accepted an invite
	/// @param e  What Steam sent
	STEAM_CALLBACK(Lobby, onInvite, GameLobbyJoinRequested_t);

	CSteamID current;                      ///< Lobby the game is in
	u32 attempt = 0;                       ///< Raised by create, join and leave, an older answer is dropped
	std::vector<lobby::Result> results;    ///< Last search
};

/// @return The state, null while disconnected
static auto lobbyState() -> std::unique_ptr<Lobby>& {
	static std::unique_ptr<Lobby> instance;
	return instance;
}

void Lobby::onMember(LobbyChatUpdate_t* e) {
	if (e->m_ulSteamIDLobby != current.ConvertToUint64()) {
		return;
	}
	const bool joined = (e->m_rgfChatMemberStateChange & k_EChatMemberStateChangeEntered) != 0;
	const u64 member = e->m_ulSteamIDUserChanged;
	if (!joined) {
		net::close(member);
	}
	event::send<SteamLobbyMember>(member, std::string(SteamFriends()->GetFriendPersonaName(CSteamID(member))), joined);
}

void Lobby::onData(LobbyDataUpdate_t* e) {
	if (e->m_ulSteamIDLobby == current.ConvertToUint64() && e->m_bSuccess != 0) {
		event::send<SteamLobbyDataChanged>(e->m_ulSteamIDMember == e->m_ulSteamIDLobby ? 0 : e->m_ulSteamIDMember);
	}
}

void Lobby::onChat(LobbyChatMsg_t* e) {
	if (e->m_ulSteamIDLobby != current.ConvertToUint64()) {
		return;
	}
	std::array<char, 4096> text {};
	CSteamID sender;
	EChatEntryType type = k_EChatEntryTypeInvalid;
	const int size = SteamMatchmaking()->GetLobbyChatEntry(
	    current, static_cast<int>(e->m_iChatID), &sender, text.data(), static_cast<int>(text.size()), &type
	);
	if (size > 0 && type == k_EChatEntryTypeChatMsg) {
		event::send<SteamLobbyChat>(sender.ConvertToUint64(), std::string(text.data(), static_cast<usize>(size)));
	}
}

void Lobby::onInvite(GameLobbyJoinRequested_t* e) {
	event::send<SteamLobbyInviteAccepted>(e->m_steamIDLobby.ConvertToUint64(), e->m_steamIDFriend.ConvertToUint64());
}

void startLobby() {
	lobbyState() = std::make_unique<Lobby>();
}

void stopLobby() {
	lobby::leave();
	lobbyState().reset();
}

/**
 * @brief Turns the answer to entering a lobby into words
 * @param response  Steam's code
 * @return The reason, empty for success
 */
static auto enterError(u32 response) -> std::string {
	switch (response) {
		case k_EChatRoomEnterResponseSuccess: return {};
		case k_EChatRoomEnterResponseDoesntExist: return "the lobby doesn't exist anymore";
		case k_EChatRoomEnterResponseNotAllowed: return "not allowed to enter";
		case k_EChatRoomEnterResponseFull: return "the lobby is full";
		case k_EChatRoomEnterResponseBanned: return "banned from the lobby";
		case k_EChatRoomEnterResponseLimited: return "limited Steam accounts can't enter";
		case k_EChatRoomEnterResponseMemberBlockedYou: return "a member has blocked the user";
		case k_EChatRoomEnterResponseYouBlockedMember: return "the user has blocked a member";
		case k_EChatRoomEnterResponseRatelimitExceeded: return "too many attempts, wait a moment";
		default: return "Steam could not enter the lobby (code " + std::to_string(response) + ")";
	}
}

/// @return Whether the user is in a lobby they own
static auto ownsLobby() -> bool {
	const CSteamID lobby = lobbyState()->current;
	return lobby.IsValid() && SteamMatchmaking()->GetLobbyOwner(lobby) == SteamUser()->GetSteamID();
}

}

using _detail::Access;
using _detail::lobbyState;

namespace lobby {

void create(Type type, i32 limit) {
	const Access steam;
	if (!steam) {
		event::send<SteamLobbyJoined>(0, false, true, statusText());
		return;
	}
	leave();
	const u32 attempt = ++lobbyState()->attempt;
	_detail::await<LobbyCreated_t>(
	    SteamMatchmaking()->CreateLobby(static_cast<ELobbyType>(type), std::clamp(limit, 1, 250)),
	    [attempt](const LobbyCreated_t& r, bool ok) {
		    if (!ok || r.m_eResult != k_EResultOK) {
			    event::send<SteamLobbyJoined>(
			        0, false, true, "Steam could not create the lobby (result " + std::to_string(r.m_eResult) + ")"
			    );
			    return;
		    }
		    // left or joined another one while Steam was creating this
		    if (attempt != lobbyState()->attempt) {
			    SteamMatchmaking()->LeaveLobby(CSteamID(r.m_ulSteamIDLobby));
			    return;
		    }
		    lobbyState()->current = CSteamID(r.m_ulSteamIDLobby);
		    event::send<SteamLobbyJoined>(r.m_ulSteamIDLobby, true, true, std::string {});
	    }
	);
}

void join(Id lobby) {
	const Access steam;
	if (!steam) {
		event::send<SteamLobbyJoined>(lobby, false, false, statusText());
		return;
	}
	leave();
	const u32 attempt = ++lobbyState()->attempt;
	_detail::await<LobbyEnter_t>(SteamMatchmaking()->JoinLobby(CSteamID(lobby)), [attempt, lobby](const LobbyEnter_t& r, bool ok) {
		const std::string error = ok ? _detail::enterError(r.m_EChatRoomEnterResponse) : "Steam didn't answer";
		if (error.empty() && attempt != lobbyState()->attempt) {
			SteamMatchmaking()->LeaveLobby(CSteamID(lobby));
			return;
		}
		if (error.empty()) {
			lobbyState()->current = CSteamID(lobby);
		}
		event::send<SteamLobbyJoined>(lobby, error.empty(), false, error);
	});
}

void leave() {
	const Access steam;
	if (!steam) {
		return;
	}
	++lobbyState()->attempt;
	if (!lobbyState()->current.IsValid()) {
		return;
	}
	const Id self = SteamUser()->GetSteamID().ConvertToUint64();
	for (const Member& member : members()) {
		if (member.id != self) {
			net::close(member.id);
		}
	}
	SteamMatchmaking()->LeaveLobby(lobbyState()->current);
	lobbyState()->current = CSteamID();
}

auto current() -> Id {
	const Access steam;
	return steam && lobbyState()->current.IsValid() ? lobbyState()->current.ConvertToUint64() : 0;
}

auto owner() -> Id {
	const Access steam;
	return current() != 0 ? SteamMatchmaking()->GetLobbyOwner(lobbyState()->current).ConvertToUint64() : 0;
}

auto isOwner() -> bool {
	const Access steam;
	return steam && _detail::ownsLobby();
}

auto members() -> std::vector<Member> {
	std::vector<Member> out;
	const Access steam;
	if (current() == 0) {
		return out;
	}
	const CSteamID lobby = lobbyState()->current;
	const CSteamID owner = SteamMatchmaking()->GetLobbyOwner(lobby);
	const int count = SteamMatchmaking()->GetNumLobbyMembers(lobby);
	for (int i = 0; i < count; ++i) {
		const CSteamID id = SteamMatchmaking()->GetLobbyMemberByIndex(lobby, i);
		out.push_back({.id = id.ConvertToUint64(), .name = SteamFriends()->GetFriendPersonaName(id), .owner = id == owner});
	}
	return out;
}

auto setData(const std::string& key, const std::string& value) -> bool {
	const Access steam;
	if (!steam || !_detail::ownsLobby()) {
		return false;
	}
	return value.empty() ? SteamMatchmaking()->DeleteLobbyData(lobbyState()->current, key.c_str())
	                     : SteamMatchmaking()->SetLobbyData(lobbyState()->current, key.c_str(), value.c_str());
}

auto data(const std::string& key, Id lobby) -> std::string {
	const Access steam;
	const Id id = lobby != 0 ? lobby : current();
	return steam && id != 0 ? SteamMatchmaking()->GetLobbyData(CSteamID(id), key.c_str()) : "";
}

void setMemberData(const std::string& key, const std::string& value) {
	const Access steam;
	if (current() != 0) {
		SteamMatchmaking()->SetLobbyMemberData(lobbyState()->current, key.c_str(), value.c_str());
	}
}

auto memberData(Id member, const std::string& key) -> std::string {
	const Access steam;
	return current() != 0 ? SteamMatchmaking()->GetLobbyMemberData(lobbyState()->current, CSteamID(member), key.c_str()) : "";
}

auto setJoinable(bool joinable) -> bool {
	const Access steam;
	return steam && _detail::ownsLobby() && SteamMatchmaking()->SetLobbyJoinable(lobbyState()->current, joinable);
}

auto chat(const std::string& text) -> bool {
	const Access steam;
	return current() != 0 && !text.empty() && text.size() <= 4096 &&
	       SteamMatchmaking()->SendLobbyChatMsg(lobbyState()->current, text.data(), static_cast<int>(text.size()));
}

auto invite(Id user) -> bool {
	const Access steam;
	return current() != 0 && SteamMatchmaking()->InviteUserToLobby(lobbyState()->current, CSteamID(user));
}

void search(const std::vector<Filter>& filters, i32 count) {
	const Access steam;
	if (!steam) {
		event::send<SteamLobbiesFound>(0);
		return;
	}
	for (const Filter& filter : filters) {
		SteamMatchmaking()->AddRequestLobbyListStringFilter(filter.key.c_str(), filter.value.c_str(), k_ELobbyComparisonEqual);
	}
	SteamMatchmaking()->AddRequestLobbyListResultCountFilter(std::clamp(count, 1, 50));
	_detail::await<LobbyMatchList_t>(SteamMatchmaking()->RequestLobbyList(), [](const LobbyMatchList_t& r, bool ok) {
		auto& found = lobbyState()->results;
		found.clear();
		for (u32 i = 0; ok && i < r.m_nLobbiesMatching; ++i) {
			const CSteamID id = SteamMatchmaking()->GetLobbyByIndex(static_cast<int>(i));
			found.push_back(
			    {.id = id.ConvertToUint64(),
					 .members = SteamMatchmaking()->GetNumLobbyMembers(id),
					 .limit = SteamMatchmaking()->GetLobbyMemberLimit(id)}
			);
		}
		event::send<SteamLobbiesFound>(static_cast<i32>(found.size()));
	});
}

auto results() -> std::vector<Result> {
	const Access steam;
	return steam ? lobbyState()->results : std::vector<Result> {};
}

auto launchInvite() -> Id {
	const Access steam;
	if (!steam) {
		return 0;
	}
	if (const u64 lobby = lobbyFromCommandLine(processCommandLine()); lobby != 0) {
		return lobby;
	}
	// a steam:// link goes through here instead of the command line
	std::array<char, 1024> text {};
	SteamApps()->GetLaunchCommandLine(text.data(), static_cast<int>(text.size()));
	return lobbyFromCommandLine(text.data());
}

}

}
