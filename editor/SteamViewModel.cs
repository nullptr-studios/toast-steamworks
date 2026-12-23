/**
 * @file SteamViewModel.cs
 * @author Xein
 * @date 23 Dec 2026
 */

using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Globalization;
using System.Linq;
using System.Text.Json;
using System.Threading.Tasks;
using Avalonia;
using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Media.Imaging;
using Avalonia.Threading;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using editor.Components.Modals;
using editor.Tools;
using Lucide.Avalonia;

namespace editor.Steam;

public sealed record AchievementRow(string Id, string Name, string Description, bool Unlocked, string State, Bitmap? Art, Share? Players, IRelayCommand ToggleCommand) {
	public string Action => Unlocked ? "Lock it again" : "Unlock it";
}

public sealed record MemberRow(string Name, string Id, string Role) {
	public Level Shade => Role.Length > 0 ? Level.Accent : Level.None;
}

public sealed record FileRow(string Name, string Size, string Changed);

public sealed class StatRow(SteamStat stat, Func<string, double, bool> set) : ObservableObject {
	private double m_value = stat.Value;
	private bool m_refused;

	public string Name { get; } = stat.Name;
	public bool Whole { get; } = stat.Whole;

	public int Integer { get => (int)m_value; set => Change(value); }
	public float Real { get => (float)m_value; set => Change(value); }
	public bool Refused { get => m_refused; private set => SetProperty(ref m_refused, value); }

	// the game changed it, or Steam kept the old value
	public void Show(double value) {
		if (value == m_value) return;
		m_value = value;
		OnPropertyChanged(Whole ? nameof(Integer) : nameof(Real));
	}

	private void Change(double value) {
		if (value == m_value) return;
		Refused = !set(Name, value);
		if (!Refused) m_value = value;
		OnPropertyChanged(Whole ? nameof(Integer) : nameof(Real));
	}
}

public sealed partial class SteamViewModel : ToolViewModel {
	private static readonly JsonSerializerOptions s_json = new() { PropertyNamingPolicy = JsonNamingPolicy.SnakeCaseLower };

	private readonly Dictionary<int, Bitmap> m_images = [];
	private string m_last = "";

	// nothing here changes faster than a person clicks
	protected override TimeSpan RefreshEvery => TimeSpan.FromMilliseconds(500);

	public SteamViewModel() => Message = "The Steamworks extension isn't loaded";

	public bool Connected { get; private set; }
	public bool CanConnect { get; private set; }
	public bool CanDisconnect { get; private set; }
	public string EmptyTitle { get; private set; } = "";
	public string EmptyHint { get; private set; } = "";

	public string User { get; private set; } = "";
	public string App { get; private set; } = "";
	public Bitmap? Avatar { get; private set; }
	public Share? Progress { get; private set; }

	public bool HasAchievements => Achievements.Count > 0;
	public IReadOnlyList<AchievementRow> Achievements { get; private set; } = [];

	public bool NoStats => Stats.Count == 0;
	public ObservableCollection<StatRow> Stats { get; } = [];

	public bool InLobby { get; private set; }
	public IReadOnlyList<Row> Lobby { get; private set; } = [];
	public IReadOnlyList<MemberRow> Members { get; private set; } = [];
	public bool NoPresence => Presence.Count == 0;
	public IReadOnlyList<Row> Presence { get; private set; } = [];

	public Verdict? CloudState { get; private set; }
	public Share? CloudUse { get; private set; }
	public bool HasFiles => Files.Count > 0;
	public IReadOnlyList<FileRow> Files { get; private set; } = [];

	[ObservableProperty]
	private string m_newStat = "";

	[ObservableProperty]
	private string m_statProblem = "";

	protected override void OnActiveChanged(bool active) {
		// the connection is only for looking at Steam from here, so it goes with the tool
		if (!active) SteamNative.Hold(false);
	}

	protected override void OnSampleChanged() => m_last = "";

	protected override async Task Refresh() {
		var text = UseSample ? Sample : await SteamNative.Tool.TextAsync("toast_steam_snapshot");
		if (text is null) {
			HasData = false;
			m_last = "";
			return;
		}
		if (text == m_last) return;
		if (JsonSerializer.Deserialize<SteamSnapshot>(text, s_json) is not { Status: not null } snap) return;
		m_last = text;
		Apply(snap);
		HasData = true;
		NotifyAll();
	}

	private void Apply(SteamSnapshot snap) {
		var sdk = snap.Sdk.Length > 0;
		// the next connection hands out the same handles for other pictures
		if (!snap.Connected) m_images.Clear();
		Connected = snap.Connected;
		CanConnect = sdk && !snap.Connected;
		CanDisconnect = snap.Connected && snap.Held;
		EmptyTitle = !sdk ? "No Steamworks SDK" : snap.Status == "Not connected" ? "Not connected" : "Steam refused the connection";
		EmptyHint = !sdk ? "Choose it in Project Settings > Steamworks" : snap.Status == "Not connected" ? "Steam connects when you press Play" : snap.Status;

		User = snap.User;
		App = $"App ID {snap.App}";
		Avatar = Image(snap.Avatar);
		ApplyAchievements(snap.Achievements);
		ApplyStats(snap.Stats);

		InLobby = snap.Members.Length > 0;
		Lobby = InLobby ? [new Row("Lobby", snap.Lobby), new Row("Members", snap.Members.Length.ToString(CultureInfo.InvariantCulture))] : [];
		Members = snap.Members.Select(m => new MemberRow(m.Name, m.Id, m.Owner ? "Owner" : "")).ToList();
		Presence = snap.Presence.Select(p => new Row(p.Key, p.Value)).ToList();

		var used = snap.CloudTotal - snap.CloudFree;
		CloudState = snap.Cloud ? new Verdict("Cloud", "On", Level.Good, $"{snap.Files.Length} files") : new Verdict("Cloud", "Off", Level.Warn, "for this App ID or this user");
		CloudUse = snap.CloudTotal > 0 ? new Share(used / snap.CloudTotal, $"{Bytes(used)} of {Bytes(snap.CloudTotal)}", Level.Info) : null;
		Files = snap.Files.OrderByDescending(f => f.Time).Select(f => new FileRow(f.Name, Bytes(f.Size), Date(f.Time))).ToList();
	}

	private void ApplyAchievements(SteamAchievement[] all) {
		var unlocked = all.Count(a => a.Unlocked);
		Progress = all.Length > 0 ? new Share((double)unlocked / all.Length, $"{unlocked} of {all.Length} achievements") : null;
		Achievements = all.Select(a => new AchievementRow(
			a.Id,
			a.Name.Length > 0 ? a.Name : a.Id,
			a.Description.Length > 0 ? a.Description : a.Id,
			a.Unlocked,
			a.Unlocked ? Date(a.Time) : "Locked",
			Image(a.Icon),
			a.Players >= 0 ? new Share(a.Players / 100.0, $"{a.Players.ToString("0.#", CultureInfo.InvariantCulture)}% of players", Level.Info) : null,
			new RelayCommand(() => SteamNative.SetAchievement(a.Id, !a.Unlocked)))).ToList();
	}

	private void ApplyStats(SteamStat[] all) {
		// rows stay the same objects, so a value being dragged keeps its box
		foreach (var gone in Stats.Where(r => all.All(s => s.Name != r.Name)).ToList()) Stats.Remove(gone);
		for (var i = 0; i < all.Length; i++) {
			var stat = all[i];
			if (Stats.FirstOrDefault(r => r.Name == stat.Name) is { } row) row.Show(stat.Value);
			else Stats.Insert(i, new StatRow(stat, SteamNative.SetStat));
		}
	}

	private Bitmap? Image(int handle) {
		if (handle <= 0) return null;
		if (m_images.TryGetValue(handle, out var known)) return known;
		if (SteamNative.Image(handle) is not { } image) return null;
		return m_images[handle] = image;
	}

	private static string Bytes(double bytes) => bytes switch {
		>= 1 << 30 => $"{(bytes / (1 << 30)).ToString("0.#", CultureInfo.InvariantCulture)} GB",
		>= 1 << 20 => $"{(bytes / (1 << 20)).ToString("0.#", CultureInfo.InvariantCulture)} MB",
		>= 1 << 10 => $"{(bytes / (1 << 10)).ToString("0.#", CultureInfo.InvariantCulture)} KB",
		_ => $"{bytes.ToString("0", CultureInfo.InvariantCulture)} B"
	};

	private static string Date(long time) => time > 0 ? DateTimeOffset.FromUnixTimeSeconds(time).LocalDateTime.ToString("MMM d, yyyy", CultureInfo.InvariantCulture) : "";

	// the box commits on Enter or when it loses focus
	partial void OnNewStatChanged(string value) {
		var name = value.Trim();
		if (name.Length == 0) return;
		var known = SteamNative.WatchStat(name);
		StatProblem = known ? "" : $"Steam has no stat called {name}";
		// the box ignores a new value while it's still committing this one
		if (known) Dispatcher.UIThread.Post(() => NewStat = "");
	}

	[RelayCommand]
	private void Connect() => SteamNative.Hold(true);

	[RelayCommand]
	private void Disconnect() => SteamNative.Hold(false);

	[RelayCommand]
	private async Task Reset() {
		if (Application.Current?.ApplicationLifetime is not IClassicDesktopStyleApplicationLifetime { MainWindow: { } owner }) return;
		var yes = await new MessageModal(new ModalConfig("Reset Steam progress",
			$"Every stat of {User} goes back to its default and every achievement is locked, in this App ID. This can't be undone.",
			ModalButtons.OkCancel, LucideIconKind.TriangleAlert, OkLabel: "Reset")).ShowDialog<bool?>(owner);
		if (yes == true) SteamNative.Reset();
	}

	private const string Sample = """
		{"sdk":"1.65","connected":true,"held":true,"status":"Connected","app":480,"user":"Player","avatar":0,"achievements":[
		{"id":"ACH_WIN_ONE_GAME","name":"Winner","description":"Win one game.","unlocked":true,"time":1766500000,"icon":0,"players":62.1},
		{"id":"ACH_WIN_100_GAMES","name":"Champion","description":"Win 100 games.","unlocked":false,"time":0,"icon":0,"players":4.3}],
		"stats":[{"name":"NumGames","value":8,"whole":true},{"name":"FeetTraveled","value":5280.5,"whole":false}],
		"lobby":"109775241234567890","members":[{"id":"76561197960287930","name":"Player","owner":true}],
		"presence":[{"key":"status","value":"In the menu"}],"cloud":true,"cloud_total":104857600,"cloud_free":90000000,
		"files":[{"name":"save.dat","size":20480,"time":1766500000}]}
		""";
}
