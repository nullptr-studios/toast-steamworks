/**
 * @file lua_bindings.cpp
 *
 * @ingroup api_ext_steamworks
 */

#include "lua_bindings.hpp"

#include "steam.hpp"

#include <cmath>
#include <optional>
#include <toast/scripting/lua.hpp>

namespace steam::_detail {

template<typename T>
static void field(lua_State* l, std::string_view key, const T& value) {
	toast::lua::Convert<T>::push(l, value);
	toast::lua::_detail::setField(l, key);
}

template<typename T>
static auto read(lua_State* l, i32 index, std::string_view key, T fallback) -> T {
	toast::lua::_detail::getField(l, index, key);
	const auto value = toast::lua::Convert<std::optional<T>>::get(l, -1, key);
	toast::lua::_detail::pop(l, 1);
	return value.value_or(std::move(fallback));
}

}

#define STEAM_LUA_TABLE(Type, ...)                  \
	template<>                                        \
	struct toast::lua::Convert<Type> {                \
		static void push(lua_State* l, const Type& v) { \
			using steam::_detail::field;                  \
			_detail::newTable(l);                         \
			__VA_ARGS__                                   \
		}                                               \
	}

STEAM_LUA_TABLE(
    steam::Friend, field(l, "id", v.id); field(l, "name", v.name); field(l, "online", v.online); field(l, "in_game", v.in_game);
);
STEAM_LUA_TABLE(
    steam::achievements::Achievement, field(l, "id", v.id); field(l, "name", v.name); field(l, "description", v.description);
    field(l, "hidden", v.hidden); field(l, "unlocked", v.unlocked); field(l, "unlock_time", v.unlock_time);
);
STEAM_LUA_TABLE(
    steam::leaderboards::Entry, field(l, "user", v.user); field(l, "name", v.name); field(l, "rank", v.rank);
    field(l, "score", v.score);
);
STEAM_LUA_TABLE(steam::cloud::File, field(l, "name", v.name); field(l, "size", v.size); field(l, "time", v.time););
STEAM_LUA_TABLE(steam::cloud::Quota, field(l, "total", v.total); field(l, "available", v.available););
STEAM_LUA_TABLE(steam::lobby::Member, field(l, "id", v.id); field(l, "name", v.name); field(l, "owner", v.owner););
STEAM_LUA_TABLE(steam::lobby::Result, field(l, "id", v.id); field(l, "members", v.members); field(l, "limit", v.limit););
STEAM_LUA_TABLE(steam::net::Message, field(l, "sender", v.sender); field(l, "data", v.data););
STEAM_LUA_TABLE(
    steam::net::Connection, field(l, "connected", v.connected); field(l, "ping", v.ping); field(l, "quality", v.quality);
);

#undef STEAM_LUA_TABLE

template<>
struct toast::lua::Convert<steam::timeline::Event> {
	static auto get(lua_State* l, i32 index, std::string_view what) -> steam::timeline::Event {
		using steam::_detail::read;
		const i32 at = _detail::absolute(l, index);
		if (!_detail::isTable(l, at)) {
			throw Error(std::string(what) + ": expected a table with a title");
		}
		steam::timeline::Event e;
		e.title = read<std::string>(l, at, "title", {});
		if (e.title.empty()) {
			throw Error(std::string(what) + ": a timeline event needs a title");
		}
		e.description = read<std::string>(l, at, "description", {});
		e.icon = read<std::string>(l, at, "icon", e.icon);
		e.priority = read<u32>(l, at, "priority", e.priority);
		e.offset = read<f32>(l, at, "offset", e.offset);
		e.duration = read<f32>(l, at, "duration", e.duration);
		e.clip = read<steam::timeline::Clip>(l, at, "clip", e.clip);
		return e;
	}
};

namespace steam {

namespace _detail {

static void bindProgress(toast::lua::Namespace& lua) {
	lua.sub("achievements")
	    .function("unlock", [](const std::string& id) { return achievements::unlock(id); })
	    .function("clear", [](const std::string& id) { return achievements::clear(id); })
	    .function("isUnlocked", [](const std::string& id) { return achievements::isUnlocked(id); })
	    .function(
	        "showProgress",
	        [](const std::string& id, u32 current, u32 maximum) { return achievements::showProgress(id, current, maximum); }
	    )
	    .function("list", [] { return achievements::list(); });

	lua.sub("stats")
	    .raw(
	        "get",
	        [](lua_State* l) -> i32 {
		        const auto value = stats::get(toast::lua::Convert<std::string>::get(l, 1, "argument 1"));
		        if (!value) {
			        toast::lua::_detail::pushNil(l);
		        } else if (*value == std::floor(*value)) {
			        toast::lua::Convert<i64>::push(l, static_cast<i64>(*value));
		        } else {
			        toast::lua::Convert<f64>::push(l, *value);
		        }
		        return 1;
	        }
	    )
	    .function("set", [](const std::string& name, f64 value) { return stats::set(name, value); })
	    .function("add", [](const std::string& name, std::optional<f64> amount) { return stats::add(name, amount.value_or(1.0)); })
	    .function("store", [] { return stats::store(); })
	    .function("resetAll", [](std::optional<bool> achievements_too) {
		    return stats::resetAll(achievements_too.value_or(false));
	    });

	auto boards = lua.sub("leaderboards");
	boards.enumeration<leaderboards::Range>(
	    "Range",
	    {
	      {    "top",     leaderboards::Range::top},
        { "around",  leaderboards::Range::around},
        {"friends", leaderboards::Range::friends}
	}
	);
	boards
	    .function(
	        "submit",
	        [](const std::string& board, i32 score, std::optional<bool> keep_best) {
		        leaderboards::submit(board, score, keep_best.value_or(true));
	        }
	    )
	    .function(
	        "load",
	        [](const std::string& board, std::optional<leaderboards::Range> range, std::optional<i32> count) {
		        leaderboards::load(board, range.value_or(leaderboards::Range::top), count.value_or(10));
	        }
	    )
	    .function("entries", [](const std::string& board) { return leaderboards::entries(board); });
}

/// @brief Binds presence, cloud, overlay, screenshots and timeline
/// @param lua  The `steam` table
static void bindPlatform(toast::lua::Namespace& lua) {
	lua.sub("presence")
	    .function("set", [](const std::string& key, const std::string& value) { return presence::set(key, value); })
	    .function("clear", [] { presence::clear(); })
	    .function("get", [](Id user, const std::string& key) { return presence::get(user, key); });

	lua.sub("cloud")
	    .function("isEnabled", [] { return cloud::isEnabled(); })
	    .function("write", [](const std::string& name, const std::string& data) { return cloud::write(name, data); })
	    .function("read", [](const std::string& name) { return cloud::read(name); })
	    .function("exists", [](const std::string& name) { return cloud::exists(name); })
	    .function("remove", [](const std::string& name) { return cloud::remove(name); })
	    .function("list", [] { return cloud::list(); })
	    .function("quota", [] { return cloud::quota(); });

	lua.sub("overlay")
	    .function("isAvailable", [] { return overlay::isAvailable(); })
	    .function("isOpen", [] { return overlay::isOpen(); })
	    .function("open", [](std::optional<std::string> page) { return overlay::open(page.value_or("friends")); })
	    .function("openUrl", [](const std::string& url) { return overlay::openUrl(url); })
	    .function("openStore", [](std::optional<u32> app) { return overlay::openStore(app.value_or(0)); })
	    .function("openInvite", [] { return overlay::openInvite(); });

	lua.sub("screenshots")
	    .function("take", [] { screenshots::take(); })
	    .function("hook", [](bool hooked) { screenshots::hook(hooked); })
	    .function("add", [](const std::string& file, i32 width, i32 height) { return screenshots::add(file, width, height); })
	    .function(
	        "addPixels", [](const std::string& rgb, i32 width, i32 height) { return screenshots::addPixels(rgb, width, height); }
	    )
	    .function("setLocation", [](u32 screenshot, const std::string& location) {
		    return screenshots::setLocation(screenshot, location);
	    });

	auto time = lua.sub("timeline");
	time.enumeration<timeline::Mode>(
	    "Mode",
	    {
	      {"playing", timeline::Mode::playing},
	      {"staging", timeline::Mode::staging},
	      {  "menus",   timeline::Mode::menus},
	      {"loading", timeline::Mode::loading}
	}
	);
	time.enumeration<timeline::Clip>(
	    "Clip",
	    {
	      {    "none",     timeline::Clip::none},
        {"standard", timeline::Clip::standard},
        {"featured", timeline::Clip::featured}
	}
	);
	time.function("setMode", [](timeline::Mode mode) { timeline::setMode(mode); })
	    .function(
	        "setDescription",
	        [](const std::string& text, std::optional<f32> offset) { timeline::setDescription(text, offset.value_or(0.0F)); }
	    )
	    .function("add", [](const timeline::Event& event) { return timeline::add(event); })
	    .function("start", [](const timeline::Event& event) { return timeline::start(event); })
	    .function("finish", [](u64 handle) { timeline::finish(handle); })
	    .function("remove", [](u64 handle) { timeline::remove(handle); })
	    .function("startPhase", [](std::optional<std::string> id) { timeline::startPhase(id.value_or("")); })
	    .function("endPhase", [] { timeline::endPhase(); })
	    .function(
	        "tagPhase",
	        [](const std::string& name, const std::string& group, std::optional<std::string> icon, std::optional<u32> priority) {
		        timeline::tagPhase(name, group, icon.value_or("steam_marker"), priority.value_or(0));
	        }
	    )
	    .function("setPhaseAttribute", [](const std::string& group, const std::string& value, std::optional<u32> priority) {
		    timeline::setPhaseAttribute(group, value, priority.value_or(0));
	    });
}

/// @brief Binds lobbies and networking
/// @param lua  The `steam` table
static void bindMultiplayer(toast::lua::Namespace& lua) {
	auto rooms = lua.sub("lobby");
	rooms.enumeration<lobby::Type>(
	    "Type",
	    {
	      {  "private", lobby::Type::private_lobby},
	      {  "friends",       lobby::Type::friends},
	      {   "public",          lobby::Type::open},
	      {"invisible",     lobby::Type::invisible}
	}
	);
	rooms
	    .function(
	        "create",
	        [](std::optional<lobby::Type> type, std::optional<i32> limit) {
		        lobby::create(type.value_or(lobby::Type::friends), limit.value_or(4));
	        }
	    )
	    .function("join", [](Id id) { lobby::join(id); })
	    .function("leave", [] { lobby::leave(); })
	    .function("current", [] { return lobby::current(); })
	    .function("owner", [] { return lobby::owner(); })
	    .function("isOwner", [] { return lobby::isOwner(); })
	    .function("members", [] { return lobby::members(); })
	    .function("setData", [](const std::string& key, const std::string& value) { return lobby::setData(key, value); })
	    .function("data", [](const std::string& key, std::optional<Id> id) { return lobby::data(key, id.value_or(0)); })
	    .function("setMemberData", [](const std::string& key, const std::string& value) { lobby::setMemberData(key, value); })
	    .function("memberData", [](Id member, const std::string& key) { return lobby::memberData(member, key); })
	    .function("setJoinable", [](bool joinable) { return lobby::setJoinable(joinable); })
	    .function("chat", [](const std::string& text) { return lobby::chat(text); })
	    .function("invite", [](Id user) { return lobby::invite(user); })
	    .function("results", [] { return lobby::results(); })
	    .function("launchInvite", [] { return lobby::launchInvite(); })
	    // search({ mode = "coop" }, 20)
	    .raw("search", [](lua_State* l) -> i32 {
		    namespace raw = toast::lua::_detail;
		    std::vector<lobby::Filter> filters;
		    if (!raw::isNil(l, 1)) {
			    if (!raw::isTable(l, 1)) {
				    throw toast::lua::Error("argument 1: expected a table of lobby data, such as { mode = \"coop\" }");
			    }
			    raw::pushNil(l);
			    while (raw::next(l, 1)) {
				    filters.push_back({.key = raw::toString(l, -2, "key"), .value = raw::toString(l, -1, "value")});
				    raw::pop(l, 1);
			    }
		    }
		    lobby::search(filters, toast::lua::Convert<std::optional<i32>>::get(l, 2, "argument 2").value_or(20));
		    return 0;
	    });

	lua.sub("net")
	    .function(
	        "send",
	        [](Id peer, const std::string& data, std::optional<bool> reliable, std::optional<i32> channel) {
		        return net::send(peer, data, reliable.value_or(true), channel.value_or(0));
	        }
	    )
	    .function(
	        "broadcast",
	        [](const std::string& data, std::optional<bool> reliable, std::optional<i32> channel) {
		        return net::broadcast(data, reliable.value_or(true), channel.value_or(0));
	        }
	    )
	    .function("receive", [](std::optional<i32> channel) { return net::receive(channel.value_or(0)); })
	    .function("accept", [](Id peer) { return net::accept(peer); })
	    .function("close", [](Id peer) { net::close(peer); })
	    .function("connection", [](Id peer) { return net::connection(peer); });
}

}

void bindLua(toast::ExtensionContext& ctx) {
	auto lua = ctx.lua();
	lua.function("isConnected", [] { return isConnected(); })
	    .function("statusText", [] { return statusText(); })
	    .function("appId", [] { return appId(); })
	    .function("userId", [] { return userId(); })
	    .function("userName", [](std::optional<Id> user) { return userName(user.value_or(0)); })
	    .function("language", [] { return language(); })
	    .function("friends", [] { return friends(); });
	_detail::bindProgress(lua);
	_detail::bindPlatform(lua);
	_detail::bindMultiplayer(lua);
}

}
