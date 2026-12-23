/**
 * @file tool.cpp
 * @ingroup api_ext_steamworks
 */

#include "internal.hpp"

namespace steam::_detail {

static bool s_asked_rarity = false;

void stopTool() {
	s_asked_rarity = false;
}

auto achievementArt(const std::string& id) -> AchievementArt {
	const Access steam;
	if (!steam) {
		return {};
	}
	if (!s_asked_rarity) {
		s_asked_rarity = true;
		await<GlobalAchievementPercentagesReady_t>(SteamUserStats()->RequestGlobalAchievementPercentages(), [](const auto&, bool) {
		});
	}
	AchievementArt art {.icon = SteamUserStats()->GetAchievementIcon(id.c_str())};
	float percent = 0.0F;
	if (SteamUserStats()->GetAchievementAchievedPercent(id.c_str(), &percent)) {
		art.players = percent;
	}
	return art;
}

auto avatar() -> i32 {
	const Access steam;
	return steam ? SteamFriends()->GetMediumFriendAvatar(SteamUser()->GetSteamID()) : 0;
}

auto image(i32 handle) -> Image {
	const Access steam;
	Image out;
	if (!steam || handle <= 0 || !SteamUtils()->GetImageSize(handle, &out.width, &out.height)) {
		return {};
	}
	out.pixels.resize(static_cast<usize>(out.width) * out.height * 4);
	return SteamUtils()->GetImageRGBA(handle, out.pixels.data(), static_cast<int>(out.pixels.size())) ? out : Image {};
}

auto presenceKeys() -> std::vector<std::pair<std::string, std::string>> {
	std::vector<std::pair<std::string, std::string>> out;
	const Access steam;
	if (!steam) {
		return out;
	}
	const CSteamID self = SteamUser()->GetSteamID();
	const int count = SteamFriends()->GetFriendRichPresenceKeyCount(self);
	for (int i = 0; i < count; ++i) {
		const std::string key = SteamFriends()->GetFriendRichPresenceKeyByIndex(self, i);
		out.emplace_back(key, SteamFriends()->GetFriendRichPresence(self, key.c_str()));
	}
	return out;
}

}
