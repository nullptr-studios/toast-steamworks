/**
 * @file net.cpp
 * @ingroup api_ext_steamworks
 */

#include "../steam.hpp"
#include "../steam_events.hpp"
#include "internal.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <toast/log.hpp>

namespace steam {

namespace _detail {

struct Net {
	/// @brief A peer wants to talk
	/// @param e  What Steam sent
	STEAM_CALLBACK(Net, onRequest, SteamNetworkingMessagesSessionRequest_t);
	/// @brief A connection failed
	/// @param e  What Steam sent
	STEAM_CALLBACK(Net, onFailed, SteamNetworkingMessagesSessionFailed_t);

	std::set<u64> peers;                                  ///< Peers messaged or accepted
	std::map<i32, std::vector<net::Message>> loopback;    ///< Messages to the user themself, by channel
};

/// @return The state, null while disconnected
static auto netState() -> std::unique_ptr<Net>& {
	static std::unique_ptr<Net> instance;
	return instance;
}

/**
 * @brief Makes the address of a peer
 * @param peer  Who
 * @return Steam's identity
 */
static auto identity(Id peer) -> SteamNetworkingIdentity {
	SteamNetworkingIdentity out;
	out.SetSteamID64(peer);
	return out;
}

void Net::onRequest(SteamNetworkingMessagesSessionRequest_t* e) {
	const u64 peer = e->m_identityRemote.GetSteamID64();
	const auto members = lobby::members();
	if (peers.contains(peer) || std::ranges::contains(members, peer, &lobby::Member::id)) {
		net::accept(peer);
		return;
	}
	event::send<SteamSessionRequest>(peer);
}

void Net::onFailed(SteamNetworkingMessagesSessionFailed_t* e) {
	const u64 peer = e->m_info.m_identityRemote.GetSteamID64();
	peers.erase(peer);
	event::send<SteamSessionFailed>(peer, std::string(static_cast<const char*>(e->m_info.m_szEndDebug)));
}

void startNet() {
	netState() = std::make_unique<Net>();
}

void stopNet() {
	const std::set<u64> peers = netState()->peers;
	for (const u64 peer : peers) {
		net::close(peer);
	}
	netState().reset();
}

}

using _detail::Access;
using _detail::netState;

namespace net {

auto send(Id peer, std::string_view data, bool reliable, i32 channel) -> bool {
	const Access steam;
	if (!steam || peer == 0) {
		return false;
	}
	if (peer == userId()) {
		// Steam opens a real connection for this, and hangs when it's shut down with it
		netState()->loopback[channel].push_back({.sender = peer, .data = std::string(data)});
		return true;
	}
	netState()->peers.insert(peer);
	const int flags = (reliable ? k_nSteamNetworkingSend_Reliable : k_nSteamNetworkingSend_UnreliableNoDelay) |
	                  k_nSteamNetworkingSend_AutoRestartBrokenSession;
	const EResult result = SteamNetworkingMessages()->SendMessageToUser(
	    _detail::identity(peer), data.data(), static_cast<uint32>(data.size()), flags, channel
	);
	// an unreliable message sent before the connection is up is dropped on purpose
	if (result != k_EResultOK && !(result == k_EResultIgnored && !reliable)) {
		TOAST_WARN("Steam", "Could not send {} bytes to {} (result {})", data.size(), peer, static_cast<int>(result));
		return false;
	}
	return true;
}

auto broadcast(std::string_view data, bool reliable, i32 channel) -> i32 {
	const Access steam;
	i32 sent = 0;
	const Id self = userId();
	for (const lobby::Member& member : lobby::members()) {
		if (member.id != self && send(member.id, data, reliable, channel)) {
			++sent;
		}
	}
	return sent;
}

auto receive(i32 channel) -> std::vector<Message> {
	std::vector<Message> out;
	const Access steam;
	if (!steam) {
		return out;
	}
	if (const auto own = netState()->loopback.find(channel); own != netState()->loopback.end()) {
		out = std::move(own->second);
		netState()->loopback.erase(own);
	}
	std::array<SteamNetworkingMessage_t*, 64> batch {};
	int count = 0;
	do {
		count = SteamNetworkingMessages()->ReceiveMessagesOnChannel(channel, batch.data(), static_cast<int>(batch.size()));
		for (int i = 0; i < count; ++i) {
			SteamNetworkingMessage_t* message = batch.at(static_cast<usize>(i));
			out.push_back(
			    {.sender = message->m_identityPeer.GetSteamID64(),
					 .data = std::string(static_cast<const char*>(message->GetData()), message->GetSize())}
			);
			message->Release();
		}
	} while (count == static_cast<int>(batch.size()));
	return out;
}

auto accept(Id peer) -> bool {
	const Access steam;
	if (!steam) {
		return false;
	}
	netState()->peers.insert(peer);
	return SteamNetworkingMessages()->AcceptSessionWithUser(_detail::identity(peer));
}

void close(Id peer) {
	const Access steam;
	if (steam) {
		netState()->peers.erase(peer);
		SteamNetworkingMessages()->CloseSessionWithUser(_detail::identity(peer));
	}
}

auto connection(Id peer) -> Connection {
	const Access steam;
	if (!steam) {
		return {};
	}
	SteamNetConnectionRealTimeStatus_t quick {};
	const auto state = SteamNetworkingMessages()->GetSessionConnectionInfo(_detail::identity(peer), nullptr, &quick);
	if (state != k_ESteamNetworkingConnectionState_Connected) {
		return {};
	}
	return {.connected = true, .ping = quick.m_nPing, .quality = quick.m_flConnectionQualityLocal};
}

}

}
