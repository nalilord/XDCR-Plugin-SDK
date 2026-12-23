# XDCR Plug-in SDK

Build native Windows x64 plug-ins for [XENOME Digital Control Room](https://xdcr.app). Add a scoreboard to a scene, process a stereo channel, design a transition or send Program to a custom destination.

**Developer preview · ABI 1**

You can build the examples independently. Running them requires a compatible XDCR build with **Studio → Plug-ins**. This repository provides source and documentation. The application, worker and optional command-line checker are distributed separately.

## Start with Echo

From a Bash shell with Clang, Clang++ and LLD installed, run

```sh
git clone https://github.com/nalilord/XDCR-Plugin-SDK.git
cd XDCR-Plugin-SDK
./build-examples.sh --clang
```

Open [Echo's manifest](examples/Echo/plugin.json) alongside [its C entry point](examples/Echo/echo.c). The manifest declares one command and requests no permissions. The DLL exports `xdcr_plugin_query`, negotiates a control interface and returns the JSON object sent to `echo`.

1. Open a disposable project in a compatible XDCR build. Open **Studio → Plug-ins → Packages**.
2. Copy the complete `build/Echo` folder into the package store. It contains `plugin.json` and `echo.dll`.
3. Choose **Rescan**, review Echo and choose **Enable**.
4. Use **Run plug-in command** with instance `demo`, method `echo` and input `{"hello":true}`. Expect the same object back.

> **Trust matters.** A plug-in runs in a separate worker process with your Windows account's access to files and the network. Only enable code you trust. Process isolation helps contain crashes but provides no security sandbox.

## Pick an example

| Example | Language | What you can build |
| --- | --- | --- |
| [Echo](examples/Echo) | C | A command with a JSON response |
| [Ping](examples/Ping) | C++17 | A small control object using the C++ adapter |
| [Scoreboard](examples/Scoreboard) | Delphi | A persistent overlay with a dockable panel, commands, events and scoring history |
| [Beacon](examples/Beacon) | C | An animated video source with transparency |
| [Prism](examples/Prism) | C | A picture filter and a two-scene transition |
| [Tone](examples/Tone) | C | A generated stereo mixer input |
| [Width](examples/Width) | C | A stereo insert with latency compensation |
| [Scope](examples/Scope) | Delphi | A confidence monitor for raw video and an optional audio track |
| [Sentinel](examples/Sentinel) | C | An encoded H.264 and AAC destination |

For Delphi, use WSL with the checkout on a Windows drive. Run `./build-examples.sh --delphi` for Scoreboard and Scope, or `./build-examples.sh` for all nine. See [compiler setup](docs/build.md) for version overrides and optional validation.

## Developer guides

- [ABI and manifest](docs/abi.md) covers memory ownership, callbacks, version negotiation and migrations.
- [Scoreboard walkthrough](docs/scoreboard.md) connects a scene source to a panel, widgets and automation.
- [Media interfaces](docs/media.md) describes pixel formats, audio timing, filters, transitions and output consent.
- [Lua, WebSocket and Stream Deck](docs/integrations.md) includes a [PowerShell client](client/Scoreboard.ps1) for local control.
- [Rehearsal and diagnostics](docs/diagnostics.md) explains the Inspector, counters, call traces, quarantine and recovery.

Start your own package with the [C header](include/xdcr_plugin.h), [C++ adapter](include/xdcr_plugin.hpp) or [Delphi binding](delphi/XDCR.PluginAPI.pas). Use the [JSON Schema](manifest.schema.json) to check your manifest as you edit.

## License

The SDK, examples and documentation in this repository are available under the [MIT License](LICENSE).
