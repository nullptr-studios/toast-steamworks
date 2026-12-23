/**
 * @file lua_bindings.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief The `steam` table in Lua
 * @ingroup api_ext_steamworks
 */

#pragma once

#include <toast/extensions/extension.hpp>

namespace steam {

void bindLua(toast::ExtensionContext& ctx);

}
