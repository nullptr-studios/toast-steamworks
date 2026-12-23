--[[
 * @file xmake.lua
 * @author Xein
 * @date 23 Dec 2026
]]

set_project("toast-steamworks")
set_xmakever("3.0.0")
add_rules("mode.debug", "mode.releasedbg", "mode.release")

includes(path.join(os.getenv("TOAST_SDK"), "xmake"))

-- Valve's SDK is found by xmake/steamworks_sdk.lua
rule("steamworks", function ()
	on_load( function (target)
		import("steamworks_sdk", { rootdir = path.join(target:scriptdir(), "xmake") })

		local sdk = steamworks_sdk.find()
		if not sdk then
			wprint("[steamworks] no Steamworks SDK on this computer, add it from Project Settings > Steamworks")
			target:add("files", path.join(target:scriptdir(), "src/steam/stub/*.cpp"))
			return
		end

		local lib = steamworks_sdk.library(sdk, target:plat(), target:arch())
		target:data_set("steamworks.sdk", sdk)
		target:data_set("steamworks.library", lib)
		target:add("files", path.join(target:scriptdir(), "src/steam/sdk/*.cpp"))
		local version = (io.readfile(path.join(sdk, "Readme.txt")) or ""):match("\nv(%d+%.%d+%a?)") or "unknown"
		target:add("defines", "TOAST_STEAMWORKS_VERSION=\"" .. version .. "\"")
		target:add("sysincludedirs", path.join(sdk, "public"))
		target:add("linkdirs", lib.dir)
		target:add("links", lib.link)
		if not target:is_plat("windows") then
			target:add("rpathdirs", "$ORIGIN")
		end
		-- toast.extension copies this next to the library
		target:add("values", "toast.bin_files", path.join(lib.dir, lib.runtime))
	end)

	-- C++ game code can include <steam/sdk.hpp> and call Valve's API itself
	after_install( function (target)
		local sdk = target:data("steamworks.sdk")
		if not sdk then
			return
		end
		local lib = target:data("steamworks.library")
		os.mkdir(path.join(target:installdir(), "include", "steam"))
		os.cp(path.join(sdk, "public", "steam", "*.h"), path.join(target:installdir(), "include", "steam"))
		if target:is_plat("windows") then
			os.cp(path.join(lib.dir, lib.link .. ".lib"), path.join(target:installdir(), "lib"))
		end
	end)
end)

target("steam", function ()
	add_rules("toast.extension", "steamworks")
	add_files("src/steam/*.cpp")
	add_toast_public_headers("steam/steam_events.hpp", "steam/sdk.hpp")
	if is_plat("windows") then
		add_syslinks("user32")
	end
end)
