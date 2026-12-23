/**
 * @file launch.cpp
 *
 * @ingroup api_ext_steamworks
 */

#include "launch.hpp"

#include <charconv>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <algorithm>
#include <fstream>
#include <iterator>
#endif

namespace steam {

auto lobbyFromCommandLine(std::string_view command_line) -> u64 {
	constexpr std::string_view flag = "+connect_lobby";
	const auto at = command_line.find(flag);
	if (at == std::string_view::npos) {
		return 0;
	}
	auto rest = command_line.substr(at + flag.size());
	const auto start = rest.find_first_not_of(" \"");
	if (start == 0 || start == std::string_view::npos) {
		return 0;
	}
	rest.remove_prefix(start);
	u64 lobby = 0;
	const auto [end, error] = std::from_chars(rest.data(), rest.data() + rest.size(), lobby);
	if (error != std::errc {} || (end != rest.data() + rest.size() && *end != ' ' && *end != '"')) {
		return 0;
	}
	return lobby;
}

auto processCommandLine() -> std::string {
#if defined(_WIN32)
	return GetCommandLineA();
#else
	std::ifstream in("/proc/self/cmdline", std::ios::binary);
	std::string text {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
	std::ranges::replace(text, '\0', ' ');
	return text;
#endif
}

}
