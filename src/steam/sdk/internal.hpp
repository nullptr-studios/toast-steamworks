/**
 * @file internal.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief What the files that call Valve's SDK share
 * @ingroup api_ext_steamworks
 */

#pragma once

#include "../session.hpp"

#include <functional>
#include <memory>
#include <steam/steam_api.h>
#include <toast/types.hpp>
#include <utility>

namespace steam::_detail {

class Access {
public:
	Access();

	/// @return Whether Steam is connected
	explicit operator bool() const { return m_ready; }

private:
	std::scoped_lock<std::recursive_mutex> m_lock;    ///< Held for the whole call
	bool m_ready;                                     ///< Connected when the lock was taken
};

/// An answer Steam hasn't given yet
struct PendingCall {
	PendingCall() = default;
	PendingCall(const PendingCall&) = delete;
	PendingCall(PendingCall&&) = delete;
	auto operator=(const PendingCall&) -> PendingCall& = delete;
	auto operator=(PendingCall&&) -> PendingCall& = delete;
	virtual ~PendingCall() = default;

	bool done = false;    ///< Answered, deleted at the end of the tick
};

/// @brief Keeps a call alive until it's answered or Steam disconnects
/// @param call  The call
void keep(std::unique_ptr<PendingCall> call);

/**
 * @brief A PendingCall for one kind of answer
 * @tparam Result  Steam's result struct
 */
template<typename Result>
struct TypedCall : PendingCall {
	/// Gets the answer, `ok` is false when Steam lost the connection
	using Handler = std::function<void(const Result& result, bool ok)>;

	/**
	 * @brief Starts waiting
	 * @param call     Handle Steam returned
	 * @param handler  Gets the answer
	 */
	TypedCall(SteamAPICall_t call, Handler handler) : handler(std::move(handler)) { result.Set(call, this, &TypedCall::answered); }

	/**
	 * @brief Called by Steam
	 * @param value       Answer
	 * @param io_failure  Whether the connection was lost
	 */
	void answered(Result* value, bool io_failure) {
		done = true;
		handler(*value, !io_failure);
	}

	Handler handler;                          ///< Gets the answer
	CCallResult<TypedCall, Result> result;    ///< Steam's registration, removed with this object
};

/**
 * @brief Calls a function with the answer of an asynchronous Steam call
 * @tparam Result  Steam's result struct
 * @param call     Handle Steam returned
 * @param handler  Gets the answer on the main thread, or a default one right away when the call is invalid
 */
template<typename Result>
void await(SteamAPICall_t call, typename TypedCall<Result>::Handler handler) {
	if (call == k_uAPICallInvalid) {
		handler(Result {}, false);
		return;
	}
	keep(std::make_unique<TypedCall<Result>>(call, std::move(handler)));
}

/// @brief Registers the callbacks of achievements and stats
void startStats();
/// @brief Stores the stats and drops the callbacks
void stopStats();
/// @brief Stores changed stats once a minute
void tickStats();
/// @brief Forgets the downloaded leaderboards
void stopLeaderboards();
/// @brief Registers the overlay and join callbacks
void startSocial();
/// @brief Drops them, and the rich presence
void stopSocial();
/// @brief Registers the screenshot callbacks
void startScreenshots();
/// @brief Drops them
void stopScreenshots();
/// @brief Registers the lobby callbacks
void startLobby();
/// @brief Leaves the lobby and drops the callbacks
void stopLobby();
/// @brief Registers the networking callbacks
void startNet();
/// @brief Closes every connection and drops the callbacks
void stopNet();

/// @brief Forgets what the Steam tool asked for
void stopTool();

/// @return Whether this process may show the overlay
auto overlayAllowed() -> bool;

}
