/**
 * @file stub.cpp
 *
 * What the extension does when it's built without Valve's SDK: nothing, with the same answers a game gets when Steam
 * isn't running.
 *
 * @ingroup api_ext_steamworks
 */

#include "../session.hpp"
#include "../steam.hpp"
#include "../steam_events.hpp"

#include <toast/log.hpp>

namespace steam {

namespace _detail {

constexpr const char* no_sdk_text =
    "The Steamworks SDK is missing. Open Project Settings > Steamworks and choose the zip from partner.steamgames.com";

auto mutex() -> std::recursive_mutex& {
	static std::recursive_mutex instance;
	return instance;
}

auto connect(u32 /*app*/, bool /*overlay*/) -> bool {
	static bool said = false;
	if (!said) {
		said = true;
		TOAST_WARN("Steam", "{}", no_sdk_text);
	}
	return false;
}

void disconnect() { }

void tick() { }

auto checkLicense(u32 /*app*/) -> std::string {
	return no_sdk_text;
}

auto sdkVersion() -> std::string {
	return {};
}

auto touchedStats() -> std::map<std::string, TouchedStat> {
	return {};
}

auto achievementArt(const std::string& /*id*/) -> AchievementArt {
	return {};
}

auto avatar() -> i32 {
	return 0;
}

auto image(i32 /*handle*/) -> Image {
	return {};
}

auto presenceKeys() -> std::vector<std::pair<std::string, std::string>> {
	return {};
}

}

auto isConnected() -> bool {
	return false;
}

auto status() -> Status {
	return Status::no_sdk;
}

auto statusText() -> std::string {
	return _detail::no_sdk_text;
}

auto appId() -> u32 {
	return 0;
}

auto userId() -> Id {
	return 0;
}

auto userName(Id /*user*/) -> std::string {
	return {};
}

auto language() -> std::string {
	return {};
}

auto friends() -> std::vector<Friend> {
	return {};
}

namespace achievements {
auto unlock(const std::string& /*id*/) -> bool {
	return false;
}

auto clear(const std::string& /*id*/) -> bool {
	return false;
}

auto isUnlocked(const std::string& /*id*/) -> bool {
	return false;
}

auto showProgress(const std::string& /*id*/, u32 /*current*/, u32 /*maximum*/) -> bool {
	return false;
}

auto list() -> std::vector<Achievement> {
	return {};
}
}

namespace stats {
auto get(const std::string& /*name*/) -> std::optional<f64> {
	return std::nullopt;
}

auto set(const std::string& /*name*/, f64 /*value*/) -> bool {
	return false;
}

auto add(const std::string& /*name*/, f64 /*amount*/) -> bool {
	return false;
}

auto store() -> bool {
	return false;
}

auto resetAll(bool /*achievements_too*/) -> bool {
	return false;
}
}

namespace leaderboards {
void submit(const std::string& board, i32 /*score*/, bool /*keep_best*/) {
	event::send<SteamScoreSubmitted>(board, false, false, 0);
}

void load(const std::string& board, Range /*range*/, i32 /*count*/) {
	event::send<SteamLeaderboardLoaded>(board, false);
}

auto entries(const std::string& /*board*/) -> std::vector<Entry> {
	return {};
}
}

namespace presence {
auto set(const std::string& /*key*/, const std::string& /*value*/) -> bool {
	return false;
}

void clear() { }

auto get(Id /*user*/, const std::string& /*key*/) -> std::string {
	return {};
}
}

namespace cloud {
auto isEnabled() -> bool {
	return false;
}

auto write(const std::string& /*name*/, std::string_view /*data*/) -> bool {
	return false;
}

auto read(const std::string& /*name*/) -> std::optional<std::string> {
	return std::nullopt;
}

auto exists(const std::string& /*name*/) -> bool {
	return false;
}

auto remove(const std::string& /*name*/) -> bool {
	return false;
}

auto list() -> std::vector<File> {
	return {};
}

auto quota() -> Quota {
	return {};
}
}

namespace overlay {
auto isAvailable() -> bool {
	return false;
}

auto isOpen() -> bool {
	return false;
}

auto open(const std::string& /*page*/) -> bool {
	return false;
}

auto openUrl(const std::string& /*url*/) -> bool {
	return false;
}

auto openStore(u32 /*app*/) -> bool {
	return false;
}

auto openInvite() -> bool {
	return false;
}
}

namespace screenshots {
void take() { }

void hook(bool /*hooked*/) { }

auto add(const std::string& /*file*/, i32 /*width*/, i32 /*height*/) -> u32 {
	return 0;
}

auto addPixels(std::string_view /*rgb*/, i32 /*width*/, i32 /*height*/) -> u32 {
	return 0;
}

auto setLocation(u32 /*screenshot*/, const std::string& /*location*/) -> bool {
	return false;
}
}

namespace timeline {
void setMode(Mode /*mode*/) { }

void setDescription(const std::string& /*text*/, f32 /*offset*/) { }

auto add(const Event& /*event*/) -> u64 {
	return 0;
}

auto start(const Event& /*event*/) -> u64 {
	return 0;
}

void finish(u64 /*handle*/) { }

void remove(u64 /*handle*/) { }

void startPhase(const std::string& /*id*/) { }

void endPhase() { }

void tagPhase(const std::string& /*name*/, const std::string& /*group*/, const std::string& /*icon*/, u32 /*priority*/) { }

void setPhaseAttribute(const std::string& /*group*/, const std::string& /*value*/, u32 /*priority*/) { }
}

namespace lobby {
void create(Type /*type*/, i32 /*limit*/) {
	event::send<SteamLobbyJoined>(0, false, true, statusText());
}

void join(Id lobby) {
	event::send<SteamLobbyJoined>(lobby, false, false, statusText());
}

void leave() { }

auto current() -> Id {
	return 0;
}

auto owner() -> Id {
	return 0;
}

auto isOwner() -> bool {
	return false;
}

auto members() -> std::vector<Member> {
	return {};
}

auto setData(const std::string& /*key*/, const std::string& /*value*/) -> bool {
	return false;
}

auto data(const std::string& /*key*/, Id /*lobby*/) -> std::string {
	return {};
}

void setMemberData(const std::string& /*key*/, const std::string& /*value*/) { }

auto memberData(Id /*member*/, const std::string& /*key*/) -> std::string {
	return {};
}

auto setJoinable(bool /*joinable*/) -> bool {
	return false;
}

auto chat(const std::string& /*text*/) -> bool {
	return false;
}

auto invite(Id /*user*/) -> bool {
	return false;
}

void search(const std::vector<Filter>& /*filters*/, i32 /*count*/) {
	event::send<SteamLobbiesFound>(0);
}

auto results() -> std::vector<Result> {
	return {};
}

auto launchInvite() -> Id {
	return 0;
}
}

namespace net {
auto send(Id /*peer*/, std::string_view /*data*/, bool /*reliable*/, i32 /*channel*/) -> bool {
	return false;
}

auto broadcast(std::string_view /*data*/, bool /*reliable*/, i32 /*channel*/) -> i32 {
	return 0;
}

auto receive(i32 /*channel*/) -> std::vector<Message> {
	return {};
}

auto accept(Id /*peer*/) -> bool {
	return false;
}

void close(Id /*peer*/) { }

auto connection(Id /*peer*/) -> Connection {
	return {};
}
}

}
