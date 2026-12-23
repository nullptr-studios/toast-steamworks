/**
 * @file SdkImport.cs
 * @author Xein
 * @date 23 Dec 2026
 */

using System;
using System.IO;
using System.IO.Compression;
using System.Linq;

namespace editor.Steam;

internal static class SdkImport {
	public static string Home => Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), ".toast", "steamworks", "sdk");

	public static void Run(string zip) => Run(zip, Home);

	internal static void Run(string zip, string home) {
		using var archive = ZipFile.OpenRead(zip);
		const string header = "public/steam/steam_api.h";
		var entry = archive.Entries.FirstOrDefault(e => Normal(e.FullName).EndsWith(header, StringComparison.Ordinal))
		            ?? throw new InvalidDataException("That zip isn't the Steamworks SDK, it has no public/steam/steam_api.h");
		var prefix = Normal(entry.FullName)[..^header.Length];

		var fresh = home + ".new";
		var old = home + ".old";
		if (Directory.Exists(fresh)) Directory.Delete(fresh, true);
		try {
			Extract(archive, prefix, fresh);
			if (Directory.Exists(old)) Directory.Delete(old, true);
			if (Directory.Exists(home)) Directory.Move(home, old);
			Directory.Move(fresh, home);
		} catch {
			if (Directory.Exists(fresh)) Directory.Delete(fresh, true);
			if (!Directory.Exists(home) && Directory.Exists(old)) Directory.Move(old, home);
			throw;
		}

		if (Directory.Exists(old)) Directory.Delete(old, true);
	}

	private static void Extract(ZipArchive archive, string prefix, string folder) {
		var root = Path.GetFullPath(folder) + Path.DirectorySeparatorChar;
		foreach (var e in archive.Entries) {
			var name = Normal(e.FullName);
			if (!name.StartsWith(prefix, StringComparison.Ordinal) || name.EndsWith('/')) continue;
			var target = Path.GetFullPath(Path.Combine(root, name[prefix.Length..]));
			if (!target.StartsWith(root, StringComparison.OrdinalIgnoreCase)) throw new InvalidDataException($"The zip writes outside its folder: {e.FullName}");
			Directory.CreateDirectory(Path.GetDirectoryName(target)!);
			e.ExtractToFile(target, true);
		}
	}

	private static string Normal(string name) => name.Replace('\\', '/');
}
