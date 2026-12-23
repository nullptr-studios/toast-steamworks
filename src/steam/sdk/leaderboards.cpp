/**
 * @file leaderboards.cpp
 * @ingroup api_ext_steamworks
 */

#include "../steam.hpp"
#include "../steam_events.hpp"
#include "internal.hpp"

#include <algorithm>
#include <toast/log.hpp>
#include <unordered_map>

namespace steam {

namespace _detail {

struct Boards {
	std::unordered_map<std::string, SteamLeaderboard_t> handles;                  ///< Boards found so far, by name
	std::unordered_map<std::string, std::vector<leaderboards::Entry>> entries;    ///< Last download of each
};

static auto boards() -> Boards& {
	static Boards instance;
	return instance;
}

void stopLeaderboards() {
	boards() = {};
}

/**
 * @brief Finds a board and calls a function with its handle
 * @param board  API name
 * @param then   Gets the handle, 0 when it doesn't exist or Steam didn't answer
 */
static void findBoard(const std::string& board, std::function<void(SteamLeaderboard_t)> then) {
	if (const auto it = boards().handles.find(board); it != boards().handles.end()) {
		then(it->second);
		return;
	}
	await<LeaderboardFindResult_t>(
	    SteamUserStats()->FindLeaderboard(board.c_str()),
	    [board, then = std::move(then)](const LeaderboardFindResult_t& found, bool ok) {
		    if (!ok || found.m_bLeaderboardFound == 0) {
			    TOAST_WARN("Steam", "There's no leaderboard called {}", board);
			    then(0);
			    return;
		    }
		    boards().handles[board] = found.m_hSteamLeaderboard;
		    then(found.m_hSteamLeaderboard);
	    }
	);
}

}

using _detail::Access;

namespace leaderboards {

void submit(const std::string& board, i32 score, bool keep_best) {
	const Access steam;
	if (!steam) {
		event::send<SteamScoreSubmitted>(board, false, false, 0);
		return;
	}
	_detail::findBoard(board, [board, score, keep_best](SteamLeaderboard_t handle) {
		if (handle == 0) {
			event::send<SteamScoreSubmitted>(board, false, false, 0);
			return;
		}
		const auto method = keep_best ? k_ELeaderboardUploadScoreMethodKeepBest : k_ELeaderboardUploadScoreMethodForceUpdate;
		_detail::await<LeaderboardScoreUploaded_t>(
		    SteamUserStats()->UploadLeaderboardScore(handle, method, score, nullptr, 0),
		    [board](const LeaderboardScoreUploaded_t& r, bool ok) {
			    event::send<SteamScoreSubmitted>(board, ok && r.m_bSuccess != 0, r.m_bScoreChanged != 0, r.m_nGlobalRankNew);
		    }
		);
	});
}

void load(const std::string& board, Range range, i32 count) {
	const Access steam;
	if (!steam) {
		event::send<SteamLeaderboardLoaded>(board, false);
		return;
	}
	count = std::clamp(count, 1, 100);
	_detail::findBoard(board, [board, range, count](SteamLeaderboard_t handle) {
		if (handle == 0) {
			event::send<SteamLeaderboardLoaded>(board, false);
			return;
		}
		ELeaderboardDataRequest request = k_ELeaderboardDataRequestGlobal;
		int first = 1;
		int last = count;
		if (range == Range::around) {
			request = k_ELeaderboardDataRequestGlobalAroundUser;
			first = -(count / 2);
			last = first + count - 1;
		} else if (range == Range::friends) {
			request = k_ELeaderboardDataRequestFriends;
		}
		_detail::await<LeaderboardScoresDownloaded_t>(
		    SteamUserStats()->DownloadLeaderboardEntries(handle, request, first, last),
		    [board](const LeaderboardScoresDownloaded_t& r, bool ok) {
			    if (ok) {
				    std::vector<Entry> list;
				    for (int i = 0; i < r.m_cEntryCount; ++i) {
					    LeaderboardEntry_t e {};
					    if (SteamUserStats()->GetDownloadedLeaderboardEntry(r.m_hSteamLeaderboardEntries, i, &e, nullptr, 0)) {
						    list.push_back(
						        {.user = e.m_steamIDUser.ConvertToUint64(),
										 .name = SteamFriends()->GetFriendPersonaName(e.m_steamIDUser),
										 .rank = e.m_nGlobalRank,
										 .score = e.m_nScore}
						    );
					    }
				    }
				    _detail::boards().entries[board] = std::move(list);
			    }
			    event::send<SteamLeaderboardLoaded>(board, ok);
		    }
		);
	});
}

auto entries(const std::string& board) -> std::vector<Entry> {
	const Access steam;
	if (!steam) {
		return {};
	}
	const auto it = _detail::boards().entries.find(board);
	if (it == _detail::boards().entries.end()) {
		return {};
	}
	// names of strangers arrive after the entries do
	for (Entry& e : it->second) {
		e.name = SteamFriends()->GetFriendPersonaName(CSteamID(e.user));
	}
	return it->second;
}

}

}
