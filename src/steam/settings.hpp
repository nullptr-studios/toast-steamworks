/**
 * @file settings.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief The `steam` settings group
 * @ingroup api_ext_steamworks
 */

#pragma once

#include <toast/settings/group.hpp>
#include <toast/types.hpp>

namespace steam {

inline constexpr i32 spacewar_app_id = 480;

struct Settings : toast::params::Group<"steam"> {
	i32 app_id = param(
	    &app_id, "app_id", spacewar_app_id,
	    {.name = "App ID",
			 .min = 1,
			 .description = "Your game's number on Steam. 480 is Spacewar, Valve's test game",
			 .requires_restart = true}
	);
	bool editor_play = param(
	    &editor_play, "editor_play", true,
	    {.name = "Connect in play mode", .description = "Connects to Steam while a scene plays in the editor"}
	);
	bool drm = param(
	    &drm, "drm", false,
	    {.name = "DRM in release builds",
			 .description = "Release builds only run when started by Steam, by an account that owns the game"}
	);
};

}
