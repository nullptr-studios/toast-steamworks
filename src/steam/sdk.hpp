/**
 * @file sdk.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief Valve's own API
 *
 * @ingroup api_ext_steamworks
 */

#pragma once

#if !__has_include(<steam/steam_api.h>)
#error "toast-steamworks was built without the Steamworks SDK, add it from Project Settings > Steamworks in Toast Editor"
#endif

#include <steam/steam_api.h>    // IWYU pragma: export

#if defined(_MSC_VER)
#pragma comment(lib, "steam_api64.lib")
#endif
