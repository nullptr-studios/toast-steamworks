--[[
 * @file steamworks_sdk.lua
 * @author Xein
 * @date 23 Dec 2026
 * @brief Finds Valve's SDK without asking for a path
]]

import("utils.archive")

--- The folder of the user where the SDK is kept
function home()
	local user = is_host("windows") and os.getenv("USERPROFILE") or os.getenv("HOME")
	return path.join(user, ".toast", "steamworks")
end

function valid(dir)
	return os.isfile(path.join(dir, "public", "steam", "steam_api.h")) and os.isdir(path.join(dir, "redistributable_bin"))
end

-- steamworks_sdk_165.zip gives 165
local function version_of(file)
	return tonumber(path.basename(file):match("^steamworks_sdk_(%d+)")) or 0
end

local function newest_zip()
	local best
	for _, file in ipairs(os.files(path.join(path.directory(path.directory(home())), "Downloads", "steamworks_sdk_*.zip"))) do
		if not best or version_of(file) > version_of(best) then
			best = file
		end
	end
	return best
end

---@return string? dir nil when there is no SDK on this computer
function find()
	local sdk = path.join(home(), "sdk")
	if valid(sdk) then
		return sdk
	end

	local zip = newest_zip()
	if not zip then
		return nil
	end

	-- unpack next to the destination and move it
	local temporary = path.join(home(), "unpacking")
	os.tryrm(temporary)
	os.mkdir(temporary)
	cprint("${dim}[steamworks] unpacking %s into %s", zip, home())
	archive.extract(zip, temporary)
	local unpacked = path.join(temporary, "sdk")
	if not valid(unpacked) then
		os.tryrm(temporary)
		wprint("[steamworks] %s is not a Steamworks SDK", zip)
		return nil
	end
	if os.isdir(sdk) then
		os.tryrm(temporary)
		wprint("[steamworks] %s exists but is not a complete SDK, import it again from the Steam settings page", sdk)
		return nil
	end
	os.mv(unpacked, sdk)
	os.tryrm(temporary)
	return sdk
end

--- Where the runtime and link library of a platform are inside the SDK
---@return table { dir, link, runtime }
function library(sdk, plat, arch)
	local bin = path.join(sdk, "redistributable_bin")
	if plat == "windows" then
		return { dir = path.join(bin, "win64"), link = "steam_api64", runtime = "steam_api64.dll" }
	elseif plat == "macosx" then
		return { dir = path.join(bin, "osx"), link = "steam_api", runtime = "libsteam_api.dylib" }
	end
	local folder = arch:find("arm64") and "linuxarm64" or "linux64"
	return { dir = path.join(bin, folder), link = "steam_api", runtime = "libsteam_api.so" }
end
