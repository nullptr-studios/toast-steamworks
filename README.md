# toast-steamworks

Steam for [Toast Engine](https://github.com/nullptr-studios/toast-engine) games, using Valve's Steamworks SDK

```lua
steam.achievements.unlock("ACH_WIN_ONE_GAME")
```

## Setup

1. Download the SDK from [partner.steamgames.com](https://partner.steamgames.com/downloads/list) and leave the zip in your Downloads folder
2. Add `https://github.com/nullptr-studios/toast-steamworks` under **Toast Engine > Extensions**
3. Set your App ID in **Project Settings > Steamworks**

The SDK is Valve's and isn't part of this repository. The build unpacks it to `~/.toast/steamworks`. Without it the
extension builds and every call does nothing.

## Documentation

[Getting started](https://docs.nullptr.es/start_ext_steamworks.html),
[manual](https://docs.nullptr.es/manual_ext_steamworks.html) and
[editor tool](https://docs.nullptr.es/editor_ext_steamworks.html)

## Building by hand

```powershell
$env:TOAST_SDK = "C:\path\to\toast-sdk"
xmake f -m releasedbg
xmake
xmake run steam-tests
```

MIT licensed, see [LICENSE](LICENSE). Valve's SDK has its own terms.
