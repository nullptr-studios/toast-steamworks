/**
 * @file SteamPanel.axaml.cs
 * @author Xein
 * @date 23 Dec 2026
 */

using System;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using Avalonia;
using Avalonia.Controls;
using Avalonia.Media;
using Avalonia.Platform.Storage;
using Avalonia.Threading;
using editor.Extensions;
using editor.Workspace;

namespace editor.Steam;

internal sealed partial class SteamPanel : UserControl {
	private const string PartnerSite = "https://partner.steamgames.com/downloads/list";

	private readonly DispatcherTimer m_timer = new() { Interval = TimeSpan.FromSeconds(1.0) };

	public SteamPanel() {
		InitializeComponent();
		ChooseSdk.Click += async (_, _) => await Choose();
		Download.Click += async (_, _) => {
			if (TopLevel.GetTopLevel(this) is { } top) await top.Launcher.LaunchUriAsync(new Uri(PartnerSite));
		};
		m_timer.Tick += async (_, _) => await Refresh();
		AttachedToVisualTree += async (_, _) => {
			m_timer.Start();
			await Refresh();
		};
		DetachedFromVisualTree += (_, _) => m_timer.Stop();
	}

	private async Task Refresh() {
		if (await SteamNative.Tool.JsonAsync<SteamSnapshot>("toast_steam_snapshot") is not { Status: not null } snap) {
			Show(Sdk, "The extension isn't loaded, look at the Extensions page", "Orange");
			ConnectionRow.IsVisible = false;
			return;
		}

		var ready = snap.Sdk.Length > 0;
		Show(Sdk, ready ? snap.Sdk : "Missing, Steam calls do nothing", ready ? "Text" : "Orange");
		ConnectionRow.IsVisible = ready;
		if (snap.Connected) Show(Connection, $"{snap.User}, App ID {snap.App}", "Green");
		else if (snap.Status == "Not connected") Show(Connection, "Connects when you press Play", "TextMuted");
		else Show(Connection, snap.Status, "Orange");
		ChooseText.Text = ready ? "Change SDK" : "Choose SDK zip";
		Download.IsVisible = !ready;
	}

	private async Task Choose() {
		if (TopLevel.GetTopLevel(this) is not { } top) return;
		var picked = await top.StorageProvider.OpenFilePickerAsync(new FilePickerOpenOptions {
			Title = "Choose the Steamworks SDK zip",
			FileTypeFilter = [new FilePickerFileType("Steamworks SDK") { Patterns = ["*.zip"] }]
		});
		if (picked.FirstOrDefault()?.TryGetLocalPath() is not { } zip) return;

		Problem.IsVisible = false;
		ChooseSdk.IsEnabled = false;
		Show(Sdk, "Unpacking the SDK", "TextMuted");
		try {
			await Task.Run(() => SdkImport.Run(zip));
			if (SteamExtension.Host is not { } host) return;
			var id = host.ExtensionId;
			var self = ExtensionList.Read().Where(e => e.Id == id).ToList();
			if (!await ExtensionReload.RunAsync("Rebuild Steamworks", () => ExtensionCommands.Recompile([id]), self))
				Fail("The SDK is in place but the extension didn't build, the log has the compiler's output");
		} catch (Exception e) when (e is IOException or InvalidDataException or UnauthorizedAccessException) {
			Fail(e.Message);
		} finally {
			ChooseSdk.IsEnabled = true;
			await Refresh();
		}
	}

	private void Fail(string text) {
		Problem.Text = text;
		Problem.IsVisible = true;
	}

	private void Show(TextBlock line, string text, string color) {
		line.Text = text;
		if (this.TryFindResource(color, out var brush)) line.Foreground = brush as IBrush;
	}
}
