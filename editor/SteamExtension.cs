/**
 * @file SteamExtension.cs
 * @author Xein
 * @date 23 Dec 2026
 */

using System;
using System.Runtime.InteropServices;
using Avalonia;
using Avalonia.Media.Imaging;
using Avalonia.Platform;
using editor.Extensions;
using editor.Tools;

namespace editor.Steam;

public sealed class SteamExtension : IEditorExtension {
	public static IEditorHost? Host { get; private set; }

	public void Register(IEditorHost host) {
		Host = host;
		host.AddToastTool(new SteamTool());
		host.AddSettingsPanel("steam", () => new SteamPanel());
		host.AddBuildStep("finish the Steam build", DrmStep.Run);
	}

	public void Unregister() {
		SteamNative.Hold(false);
		Host = null;
	}
}

public sealed record SteamAchievement(string Id, string Name, string Description, bool Unlocked, long Time, int Icon, double Players);

public sealed record SteamStat(string Name, double Value, bool Whole);

public sealed record SteamMember(string Id, string Name, bool Owner);

public sealed record SteamPresence(string Key, string Value);

public sealed record SteamFile(string Name, long Size, long Time);

public sealed record SteamSnapshot(string Sdk, bool Connected, bool Held, string Status, uint App, string User, int Avatar, SteamAchievement[] Achievements,
	SteamStat[] Stats, string Lobby, SteamMember[] Members, SteamPresence[] Presence, bool Cloud, double CloudTotal, double CloudFree, SteamFile[] Files);

internal static class SteamNative {
	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	private delegate int AchievementFn([MarshalAs(UnmanagedType.LPUTF8Str)] string id, int unlocked);

	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	private delegate int WatchFn([MarshalAs(UnmanagedType.LPUTF8Str)] string name);

	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	private delegate int SetStatFn([MarshalAs(UnmanagedType.LPUTF8Str)] string name, double value);

	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	private delegate int ResetFn();

	[UnmanagedFunctionPointer(CallingConvention.Cdecl)]
	private delegate int ImageFn(int handle, byte[]? pixels, int capacity, out int width, out int height);

	public static readonly ToolNative Tool = new(() => SteamExtension.Host, "Steam");

	public static void Hold(bool hold) => Tool.Flag("toast_steam_hold", hold);

	public static bool SetAchievement(string id, bool unlocked) => Ask<AchievementFn>("toast_steam_achievement", fn => fn(id, unlocked ? 1 : 0));

	public static bool WatchStat(string name) => Ask<WatchFn>("toast_steam_watch_stat", fn => fn(name));

	public static bool SetStat(string name, double value) => Ask<SetStatFn>("toast_steam_set_stat", fn => fn(name, value));

	public static bool Reset() => Ask<ResetFn>("toast_steam_reset", fn => fn());

	public static Bitmap? Image(int handle) {
		var width = 0;
		var height = 0;
		byte[] pixels = [];
		Tool.Call<ImageFn>("toast_steam_image", fn => {
			pixels = new byte[fn(handle, null, 0, out width, out height)];
			if (pixels.Length > 0) fn(handle, pixels, pixels.Length, out width, out height);
		});
		if (pixels.Length == 0) return null;
		var pin = GCHandle.Alloc(pixels, GCHandleType.Pinned);
		try {
			return new Bitmap(PixelFormat.Rgba8888, AlphaFormat.Unpremul, pin.AddrOfPinnedObject(), new PixelSize(width, height), new Vector(96, 96), width * 4);
		} finally {
			pin.Free();
		}
	}

	private static bool Ask<T>(string export, Func<T, int> call) where T : Delegate {
		var answer = 0;
		Tool.Call<T>(export, fn => answer = call(fn));
		return answer != 0;
	}
}
