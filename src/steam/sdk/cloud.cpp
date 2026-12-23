/**
 * @file cloud.cpp
 * @ingroup api_ext_steamworks
 */

#include "../steam.hpp"
#include "internal.hpp"

#include <toast/log.hpp>

namespace steam {

using _detail::Access;

namespace cloud {

auto isEnabled() -> bool {
	const Access steam;
	return steam && SteamRemoteStorage()->IsCloudEnabledForAccount() && SteamRemoteStorage()->IsCloudEnabledForApp();
}

auto write(const std::string& name, std::string_view data) -> bool {
	const Access steam;
	if (!steam) {
		return false;
	}
	if (data.size() > k_unMaxCloudFileChunkSize) {
		TOAST_WARN("Steam", "{} is too big for the cloud, a file can have {} bytes", name, k_unMaxCloudFileChunkSize);
		return false;
	}
	if (!SteamRemoteStorage()->FileWrite(name.c_str(), data.data(), static_cast<int32>(data.size()))) {
		TOAST_WARN("Steam", "Could not write {} to the cloud, check its name and the quota", name);
		return false;
	}
	return true;
}

auto read(const std::string& name) -> std::optional<std::string> {
	const Access steam;
	if (!steam || !SteamRemoteStorage()->FileExists(name.c_str())) {
		return std::nullopt;
	}
	std::string data(static_cast<usize>(SteamRemoteStorage()->GetFileSize(name.c_str())), '\0');
	const int32 got = SteamRemoteStorage()->FileRead(name.c_str(), data.data(), static_cast<int32>(data.size()));
	if (got != static_cast<int32>(data.size())) {
		TOAST_WARN("Steam", "Could not read {} from the cloud", name);
		return std::nullopt;
	}
	return data;
}

auto exists(const std::string& name) -> bool {
	const Access steam;
	return steam && SteamRemoteStorage()->FileExists(name.c_str());
}

auto remove(const std::string& name) -> bool {
	const Access steam;
	return steam && SteamRemoteStorage()->FileDelete(name.c_str());
}

auto list() -> std::vector<File> {
	std::vector<File> out;
	const Access steam;
	if (!steam) {
		return out;
	}
	const int32 count = SteamRemoteStorage()->GetFileCount();
	for (int32 i = 0; i < count; ++i) {
		int32 size = 0;
		const std::string name = SteamRemoteStorage()->GetFileNameAndSize(i, &size);
		out.push_back({.name = name, .size = size, .time = SteamRemoteStorage()->GetFileTimestamp(name.c_str())});
	}
	return out;
}

auto quota() -> Quota {
	const Access steam;
	uint64 total = 0;
	uint64 available = 0;
	if (steam) {
		SteamRemoteStorage()->GetQuota(&total, &available);
	}
	return {.total = total, .available = available};
}

}

}
