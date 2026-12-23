/**
 * @file SteamTool.cs
 * @author Xein
 * @date 23 Dec 2026
 */

using Avalonia.Controls;
using editor.Extensions;

namespace editor.Steam;

public sealed class SteamTool : ToastTool {
	public override string Id => "steam";
	public override string Title => "Steam";
	public override string Icon => "Cloud";
	public override ToolPlacement Placement => ToolPlacement.Side;

	public override Control CreateView() => new SteamView();
}
