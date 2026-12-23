/**
 * @file drm.cpp
 *
 * @ingroup api_ext_steamworks
 */

#include "drm.hpp"

namespace steam {

namespace _detail {

extern const volatile char drm_marker[];
const volatile char drm_marker[] = "TOAST_STEAM_DRM=0";

}

auto drmEnabled() -> bool {
	return _detail::drm_marker[sizeof("TOAST_STEAM_DRM=0") - 2] == '1';
}

}
