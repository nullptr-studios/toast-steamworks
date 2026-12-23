/**
 * @file launch.hpp
 * @author Xein
 * @date 23 Dec 2026
 * @brief What Steam puts on the command line when an invite starts the game
 * @ingroup api_ext_steamworks
 */

#pragma once

#include <string>
#include <string_view>
#include <toast/types.hpp>

namespace steam {

auto lobbyFromCommandLine(std::string_view command_line) -> u64;

auto processCommandLine() -> std::string;

}
