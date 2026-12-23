# Control plug-ins from XDCR and external clients

Follow the [Scoreboard walkthrough](scoreboard.md) to enable the package and add a scene source first. A package ID identifies the plug-in. An instance ID selects the scoreboard whose state you want to read or change.

## Lua

The following calls are available in XDCR automation scripts. Each returns a primary value followed by a result table on success. A boolean field can be false. Check for a missing result before treating it as an error.

| Function | Primary result | Additional fields |
| --- | --- | --- |
| `plugins.list()` | Enabled packages and contributions as JSON | `plugins` |
| `plugins.command(plugin, instance, command, args)` | JSON reply | `pluginResult`, `pluginCallId` |
| `plugins.value(plugin, instance, field)` | Saved integer, boolean or text | `pluginValue`, `pluginStale` |
| `plugins.rows(plugin, instance, provider)` | Rows as a JSON array | `pluginRows`, `tableRows`, `pluginStale` |
| `plugins.loadTable(plugin, instance, provider, table)` | Number of rows copied | `tableRows` |
| `plugins.health()` | Host counters and worker health as JSON | `pluginHealth` |

For commands, pass a choice or a JSON object encoded as text. The [scoring example](scoreboard.md#run-scoreboard) shows how to correlate an update with a call in the Inspector. To read history without changing it, substitute the actual source ID for `alpha`.

```lua
function execute(args)
  local rows, info = plugins.rows("org.example.scoreboard", "alpha", "history")
  if not rows then error(info) end
  if info.pluginStale then return end
  args.history = xdcr.json.decode(rows)
  args.count = info.tableRows
end
```

## WebSocket

Enable **File → Settings → Connections → Remote control**. Create a named client in **Remote clients**, copy its token and save the settings. Keep the connection local. The [PowerShell example](../client/Scoreboard.ps1) reads `XDCR_PLUGIN_TOKEN` from the process environment. Keep real tokens out of code and example files.

Connect to `ws://127.0.0.1:4670/remote` using protocol 2. Send one JSON object per text frame. Start with a hello, replacing the placeholder in memory.

```json
{"op":"hello","protocol":2,"token":"<client token>","events":["plugins.changed"]}
```

Wait for a successful reply before sending requests. For a diagnostics-only client, use `"events":[]` in the hello.

| Access | Required scopes |
| --- | --- |
| List packages, read fields or rows, subscribe to changes | `plugins` |
| Run a command or copy rows | `plugins`, `automation`, `control` |
| Read health without payloads | `pluginHealth` |

Give a named client `plugins`, `automation` and `control` for commands.
Use `plugins.list` to discover package IDs, instances, parameters and
fields. For example, to add one home point, substitute the actual source
ID for `alpha`.

```json
{"op":"request","id":42,"request":"plugins.command","data":{
  "plugin":"org.example.scoreboard","instance":"alpha",
  "command":"addPoint","args":{"side":"home"}
}}
```

The result contains `pluginCallId` and JSON text in `pluginResult`. If
the connection drops, check `plugins.value` before retrying. Subscribe to
`plugins.changed` to observe committed changes. Generic `automation.event`
subscriptions exclude these changes. A client with only `pluginHealth`
can request `plugins.health`. That reply is a sampled snapshot and may
lag a completed call by about a second. Each package includes a `recent`
summary for the current second and 59 preceding seconds. It gives
`durationMs`, `callsPerSecond`, `calls`, `failed`, `rejected`, `denied`,
`timeouts`, `cancelled`, `slow`, `uncertain`, `inputBytes` and `outputBytes`.
Calls count completed and rejected operations. Diagnostic categories can
overlap. The health grant does not include call details or project labels.

The health response includes `frames` for complete
worker replies and `frameFailures` for unsuccessful or cancelled video
requests. In `plugins.list`, `videoSources` lists each contribution's ID,
title, width, height and target fps. Zero fps denotes a host-drawn graphic
that changes only when its data or settings change. The `audioSources`
array lists each available input's ID, title, rate and channel count.
`audioInserts` lists effects with those fields and `delayFrames`, the total
delay applied to both the effect and original signal. Divide by 48 for
milliseconds. Only the local Audio Matrix assigns an insert to a channel.
The health snapshot includes `audioReplies` and `audioFailures` for PCM
batches. Successful replies may arrive too late for playback. Check the
channel in Audio Matrix for missed mixer blocks.

Discover picture processors in `plugins.list` under `packages[].videoEffects`.
Each entry includes its ID, title, layout version, ordered settings and
input count. One input denotes a filter and two denote a transition.
Use `plugins.health` for `effectReplies` and `effectFailures`. They count
worker responses and failures, including cancellations. They do not
measure frames actually displayed. These requests expose no pixel data.

Encoded destinations advertise an `encodedOutput` ID in `plugins.list`.
With the separate diagnostics grant, `plugins.health` includes the
destination's `output` object. Check `armed`, `waitingForKey`, `delivering`,
`video`, `audio`, `queued`, `dropped`, `failures`, `starts`, `ends`,
`lagMs` and `peakLagMs`. Delivery counts worker acknowledgments. No
remote request can grant the worker access to Program. Use **Studio →
Plug-ins → Share Program** locally. Starting a recording or stream
does not grant that access.

Raw destinations advertise `rawOutput` with `id`, `format` (`bgra8`) and
`audio` (whether a track may be offered). The operator chooses Program
or Preview and an optional track locally with **Share feed**. This
works with recording and streaming off. Preview pauses outside Studio
mode. The same health fields apply. For raw destinations `queued`
counts video frames and `audioQueued` counts PCM blocks. The API
exposes neither the media nor a command to start sharing.

Discover typed tables under `plugins.list` → `packages[].tables`. Each
descriptor includes the provider ID, maximum rows and column definitions.
A `plugins` grant allows this read.

```json
{"op":"request","id":43,"request":"plugins.rows","data":{
  "plugin":"org.example.scoreboard","instance":"alpha","provider":"history"}}
```

The reply includes a typed `rows` array, `tableRows` count and `pluginStale`
flag. `plugins.value` also reports `pluginStale`. After a worker fault the
last confirmed snapshot can be read but should be treated as stale. A
missing or disabled package returns an error. For a live copy use
`plugins.loadTable` with the same fields plus `"table":"Scores"`. This
requires `plugins`, `automation` and `control`. Create the table first with
column names matching the exact provider IDs. A successful copy replaces
its runtime rows. Stale or incompatible data leaves it unchanged.

The independent `pluginHealth` grant includes `snapshotReads` in
`plugins.health`. Each consumer reports reads, stale reads and the latest
instance's row count and serialized size. The reply omits all cell values.

## Stream Deck

Use a named XDCR remote client with `read`, `plugins`, `automation` and
`control`. Allow `plugins.list` and `plugins.command` if you use a function
allow list. Drag **Plug-in command** to a key, then choose a package,
instance and command. For Scoreboard, choose the source ID for Court A,
**Add point** and **home**. A press submits once. If it fails, check the
score before pressing again. The key never retries on reconnect.
