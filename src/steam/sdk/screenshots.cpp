/**
 * @file screenshots.cpp
 * @ingroup api_ext_steamworks
 */

#include "../steam.hpp"
#include "../steam_events.hpp"
#include "internal.hpp"

#include <toast/log.hpp>

namespace steam {

namespace _detail {

struct Screenshots {
	/// @brief The user or take() asked for one while hooked
	STEAM_CALLBACK(Screenshots, onRequested, ScreenshotRequested_t);
	/// @brief One was saved
	/// @param e  What Steam sent
	STEAM_CALLBACK(Screenshots, onReady, ScreenshotReady_t);

	bool hooked = false;    ///< Whether the game takes them itself
};

/// @return The callbacks, null while disconnected
static auto shots() -> std::unique_ptr<Screenshots>& {
	static std::unique_ptr<Screenshots> instance;
	return instance;
}

void Screenshots::onRequested(ScreenshotRequested_t* /*e*/) {
	event::send<SteamScreenshotRequested>();
}

void Screenshots::onReady(ScreenshotReady_t* e) {
	event::send<SteamScreenshotReady>(e->m_hLocal, e->m_eResult == k_EResultOK);
}

void startScreenshots() {
	shots() = std::make_unique<Screenshots>();
}

void stopScreenshots() {
	SteamScreenshots()->HookScreenshots(false);
	shots().reset();
}

}

using _detail::Access;

namespace screenshots {

void take() {
	const Access steam;
	if (!steam) {
		return;
	}
	if (_detail::shots()->hooked) {
		// Steam would only send the request back, and not even that without the overlay
		event::send<SteamScreenshotRequested>();
		return;
	}
	SteamScreenshots()->TriggerScreenshot();
}

void hook(bool hooked) {
	const Access steam;
	if (steam) {
		_detail::shots()->hooked = hooked;
		SteamScreenshots()->HookScreenshots(hooked);
	}
}

auto add(const std::string& file, i32 width, i32 height) -> u32 {
	const Access steam;
	return steam ? SteamScreenshots()->AddScreenshotToLibrary(file.c_str(), nullptr, width, height) : 0;
}

auto addPixels(std::string_view rgb, i32 width, i32 height) -> u32 {
	const Access steam;
	if (!steam) {
		return 0;
	}
	if (width <= 0 || height <= 0 || rgb.size() != static_cast<usize>(width) * static_cast<usize>(height) * 3) {
		TOAST_WARN("Steam", "A {}x{} screenshot needs width * height * 3 bytes, not {}", width, height, rgb.size());
		return 0;
	}
	// the parameter isn't const, Steam only reads it
	std::string pixels(rgb);
	return SteamScreenshots()->WriteScreenshot(pixels.data(), static_cast<uint32>(pixels.size()), width, height);
}

auto setLocation(u32 screenshot, const std::string& location) -> bool {
	const Access steam;
	return steam && SteamScreenshots()->SetLocation(screenshot, location.c_str());
}

}

namespace timeline {

void setMode(Mode mode) {
	const Access steam;
	if (steam) {
		SteamTimeline()->SetTimelineGameMode(static_cast<ETimelineGameMode>(mode));
	}
}

void setDescription(const std::string& text, f32 offset) {
	const Access steam;
	if (!steam) {
		return;
	}
	if (text.empty()) {
		SteamTimeline()->ClearTimelineTooltip(offset);
	} else {
		SteamTimeline()->SetTimelineTooltip(text.c_str(), offset);
	}
}

auto add(const Event& event) -> u64 {
	const Access steam;
	if (!steam) {
		return 0;
	}
	const auto clip = static_cast<ETimelineEventClipPriority>(event.clip);
	if (event.duration > 0.0F) {
		return SteamTimeline()->AddRangeTimelineEvent(
		    event.title.c_str(), event.description.c_str(), event.icon.c_str(), event.priority, event.offset, event.duration, clip
		);
	}
	return SteamTimeline()->AddInstantaneousTimelineEvent(
	    event.title.c_str(), event.description.c_str(), event.icon.c_str(), event.priority, event.offset, clip
	);
}

auto start(const Event& event) -> u64 {
	const Access steam;
	return steam ? SteamTimeline()->StartRangeTimelineEvent(
	                   event.title.c_str(),
	                   event.description.c_str(),
	                   event.icon.c_str(),
	                   event.priority,
	                   event.offset,
	                   static_cast<ETimelineEventClipPriority>(event.clip)
	               )
	             : 0;
}

void finish(u64 handle) {
	const Access steam;
	if (steam) {
		SteamTimeline()->EndRangeTimelineEvent(handle, 0.0F);
	}
}

void remove(u64 handle) {
	const Access steam;
	if (steam) {
		SteamTimeline()->RemoveTimelineEvent(handle);
	}
}

void startPhase(const std::string& id) {
	const Access steam;
	if (!steam) {
		return;
	}
	SteamTimeline()->StartGamePhase();
	if (!id.empty()) {
		SteamTimeline()->SetGamePhaseID(id.c_str());
	}
}

void endPhase() {
	const Access steam;
	if (steam) {
		SteamTimeline()->EndGamePhase();
	}
}

void tagPhase(const std::string& name, const std::string& group, const std::string& icon, u32 priority) {
	const Access steam;
	if (steam) {
		SteamTimeline()->AddGamePhaseTag(name.c_str(), icon.c_str(), group.c_str(), priority);
	}
}

void setPhaseAttribute(const std::string& group, const std::string& value, u32 priority) {
	const Access steam;
	if (steam) {
		SteamTimeline()->SetGamePhaseAttribute(group.c_str(), value.c_str(), priority);
	}
}

}

}
