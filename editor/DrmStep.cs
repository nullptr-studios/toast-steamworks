/**
 * @file DrmStep.cs
 * @author Xein
 * @date 23 Dec 2026
 */

using System;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using editor.Engine;
using editor.Extensions;

namespace editor.Steam;

internal static class DrmStep {
	private static readonly byte[] s_marker = "TOAST_STEAM_DRM=0"u8.ToArray();

	public static async Task Run(GameBuild build) {
		var app = ToastSettings.GetInt("steam.app_id");
		var drm = ToastSettings.GetBool("steam.drm");
		if (app == 480) build.Log("  the App ID is still 480, set yours in Project Settings > Steamworks before you upload this");

		if (!build.Release || !drm) {
			build.Log(drm ? "  DRM only goes in release builds" : "  DRM is off");
			return;
		}

		if (await SteamNative.Tool.JsonAsync<SteamSnapshot>("toast_steam_snapshot") is not { Sdk.Length: > 0 })
			throw new InvalidOperationException("Steam DRM is on but the extension was built without the Steamworks SDK, choose it in Project Settings > Steamworks");

		await Task.Run(() => Enable(Path.Combine(build.OutputDir, "extensions")));
		build.Log("  DRM is on");
	}

	private static void Enable(string folder) {
		var name = NativeExports.LibraryName("com.nullptr.toast.steamworks");
		var file = Directory.EnumerateFiles(folder).FirstOrDefault(f =>
			Path.GetFileNameWithoutExtension(f).EndsWith(name, StringComparison.OrdinalIgnoreCase) && Path.GetExtension(f) is (".dll" or ".so"))
			?? throw new FileNotFoundException($"The Steamworks library isn't in {folder}");

		var bytes = File.ReadAllBytes(file);
		var at = bytes.AsSpan().IndexOf(s_marker);
		if (at < 0 || bytes.AsSpan(at + s_marker.Length).IndexOf(s_marker) >= 0)
			throw new InvalidDataException($"{Path.GetFileName(file)} doesn't have the DRM switch, recompile the Steamworks extension");
		bytes[at + s_marker.Length - 1] = (byte)'1';
		File.WriteAllBytes(file, bytes);
	}
}
