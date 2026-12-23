/**
 * @file SteamView.axaml.cs
 * @author Xein
 * @date 23 Dec 2026
 */

using Avalonia.Controls;
using editor.Tools;

namespace editor.Steam;

public partial class SteamView : ToolView {
	public SteamView() {
		InitializeComponent();
		if (!Design.IsDesignMode) DataContext = new SteamViewModel();
	}
}
