/**
 * @file steam_extension.cpp
 *
 * @ingroup api_ext_steamworks
 */

#include "drm.hpp"
#include "lua_bindings.hpp"
#include "session.hpp"
#include "settings.hpp"
#include "steam.hpp"

#include <cstdlib>
#include <memory>
#include <toast/extensions/extension.hpp>
#include <toast/log.hpp>
#include <toast/run_mode.hpp>
#include <toast/world/node_owner.hpp>
#include <toast/world/owners.hpp>
#include <toast/world/world.hpp>
#include <typeinfo>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace steam {

namespace _detail {

static bool s_held = false;
static i32 s_app_id = spacewar_app_id;
static auto somethingPlays() -> bool {
	bool plays = false;
	toast::owners::forEach([&](toast::UID /*handle*/, toast::INodeOwner& owner) {
		// the World says play even in the editor
		plays |= typeid(owner) != typeid(toast::World) && owner.playMode() != toast::PlayMode::editor;
	});
	return plays;
}

auto connectionHeld() -> bool {
	return s_held;
}

void holdConnection(bool hold) {
	s_held = hold;
	if (hold) {
		connect(static_cast<u32>(s_app_id), false);
	} else if (!somethingPlays()) {
		disconnect();
	}
}

/**
 * @brief Ends the process before the game opens anything
 * @param message  Shown to the player, empty for none
 */
[[noreturn]]
static void quit(const std::string& message) {
	if (!message.empty()) {
#if defined(_WIN32)
		MessageBoxA(nullptr, message.c_str(), "Steam", MB_OK | MB_ICONWARNING);
#endif
		TOAST_ERROR("Steam", "{}", message);
	}
	disconnect();
	// no project, window or thread of the game exists yet
	std::_Exit(message.empty() ? 0 : 1);
}

}

class SteamExtension : public toast::Extension {
public:
	void init(toast::ExtensionContext& ctx) override {
		TOAST_INFO("Steam", "{} {} is starting", ctx.manifest().name, ctx.manifest().versionString());
		m_settings = std::make_unique<Settings>();
		bindLua(ctx);
	}

	void load(toast::ExtensionContext& /*ctx*/) override { connectPlayer(); }

	void earlyTick(toast::ExtensionContext& /*ctx*/) override {
		if (toast::runMode() == toast::RunMode::editor) {
			followPlayMode();
		}
		_detail::tick();
	}

	void unload(toast::ExtensionContext& /*ctx*/) override {
		_detail::disconnect();
		m_playing = false;
	}

	void destroy(toast::ExtensionContext& /*ctx*/) override {
		_detail::disconnect();
		m_settings.reset();
	}

private:
	void connectPlayer() {
		if (toast::runMode() == toast::RunMode::editor) {
			return;
		}
		const auto app = static_cast<u32>(m_settings->app_id);
		if (!toast::isPackedGame() || !drmEnabled()) {
			_detail::connect(app, true);
			return;
		}
		if (const std::string problem = _detail::checkLicense(app); !problem.empty()) {
			_detail::quit(problem == "restart" ? "" : problem);
		}
	}

	void followPlayMode() {
		_detail::s_app_id = m_settings->app_id;
		const bool plays = m_settings->editor_play && _detail::somethingPlays();
		if (plays && !m_playing) {
			_detail::connect(static_cast<u32>(m_settings->app_id), false);
		} else if (!plays && m_playing) {
			// also when the tool keeps the connection
			_detail::disconnect();
			if (_detail::connectionHeld()) {
				_detail::holdConnection(true);
			}
		}
		m_playing = plays;
	}

	std::unique_ptr<Settings> m_settings;
	bool m_playing = false;
};

}

TOAST_EXTENSION(steam::SteamExtension)
