# Build a scoreboard

Use the [Delphi example](../examples/Scoreboard/Scoreboard.dpr) after [building its package](build.md). Run the following steps in a disposable project.

## Run Scoreboard

1. Copy the complete `build/Scoreboard` directory into
   **Studio > Plug-ins > Packages**. Choose **Rescan**, review the version
   and project storage request, then enable it.
2. Add **Scoreboard** in the scene editor. Give the source a name such as
   Court A. Edit the team names and colors, then save the scene. Create a
   second source for an independent game. Two placements of the same
   source share its score.
3. In an automation, add **Plug-ins > Run plug-in command**. Pick Scoreboard,
   Court A, Add point and `home`. Run the action. The source name resolves
   to its saved UUID. **Read plug-in value** with `tied` returns a boolean
   for a condition. To clear a score, use `reset` with no arguments.
4. Trigger another action with **Plug-in event** and select `scoreChanged`.
   Inspect `%plugin.home%`, `%plugin.away%`, `%pluginCallId%` and
   `%pluginParentId%`. Only committed changes raise events. Chains stop
   after eight commands. The host retains the newest 64 pending events per
   package. The report counts overwritten events in `eventsLost`.
5. In **Studio > Plug-ins**, select the call to inspect the parent action,
   time to commit and first observed overlay update. Hiding every placement
   stops drawing. An action can still change the saved value while hidden.

A Lua script can use the same commands. Replace `alpha` with the instance
ID from `plugins.list()` to control a particular scene source.

```lua
function execute(args)
  local packageId, sourceId = "org.example.scoreboard", "alpha"
  local reply, info = plugins.command(packageId, sourceId, "addPoint", "away")
  if not reply then error(info) end
  args.call = info.pluginCallId
  args.tied = plugins.value(packageId, sourceId, "tied")
end
```

See the [Lua reference](integrations.md#lua) and
[remote grant examples](integrations.md#websocket).
The [Stream Deck key](integrations.md#stream-deck)
uses the same instance and method. Production commands are unavailable
in automation simulations and script rehearsals.

## Dock a tool panel

Open **View > Plug-in panel**. Select **Scorekeeper / Court A**. Add a
point or reset the scores. Reset requires confirmation. Drag the title bar
to a workspace edge or below Chat. XDCR saves the dock per workspace and
the last selected source per profile. Renaming or moving that source keeps
the binding. If it disappears, the panel waits for it or for you to choose
a replacement. A hidden panel stops polling.

Declare one `toolPanel` for a package with a video source. Each instance
uses its own committed values. List one to four distinct value or condition
IDs as `metrics` and one to eight buttons. Each button names a typed command
in this package, supplies the exact parameter object and optionally sets
`confirm` to true. Use `{}` for commands with no parameters.

```json
{
  "kind": "toolPanel", "id": "controls", "title": "Scorekeeper",
  "metrics": ["home", "away"],
  "buttons": [
    {"title": "+1 Home", "command": "addPoint", "args": {"side": "home"}},
    {"title": "+1 Away", "command": "addPoint", "args": {"side": "away"}},
    {"title": "Reset scores", "command": "reset", "args": {}, "confirm": true}
  ]
}
```

The host draws the controls, checks the approved build and source ID
again at dispatch and suppresses repeated clicks until the reply arrives.
There is no plug-in UI thread or window handle in XDCR. **Data providers**
counts panel reads separately. **Call timeline** records the commands.

## Bind a widget or read scoring history

For a goal widget, open its source properties. Choose **Live data > Plug-in
value**, then **Court A / Home score**. Set **Goal target** to 10. The
binding uses the stable package, instance and field IDs, so renaming Court A
does not break it. For an instance without a scene source, choose **Other
instance** and enter `org.example.scoreboard:alpha:home`. Use integer fields
for goals. Orbit and Signal designs can use a rule with the paths `name`,
`value` and `detail`. They receive the field title, value and goal target.

A visible widget checks for a change every 200 ms. It samples current state
and can skip intermediate values. Use `plugins.changed` for individual
updates. While a package is unavailable, the goal keeps its last value and
the operator sees a warning. A worker fault marks the cached snapshot stale
until a successful command confirms that instance. A newly enabled package
reloads its last validated project state.

Scoreboard 0.3 keeps the 32 most recent points in `history`. Reset clears
the rows. Upgrading from state version 1 preserves the score and starts an
empty history. Create an XDCR table named **Scores** with columns `side`,
`home`, `away` and `tied`, or any subset in any order. Run **Copy plug-in
rows to table**, select **Scoring history** and choose **Scores**. The copy
replaces all rows in the running engine, including when the source is empty.
It leaves the saved table on disk alone. Repeat the copy on `scoreChanged`
to keep the table current. Stale data, an unknown column or a missing package
leaves the previous table intact.

Use **Read plug-in rows** to inspect `%pluginRows%`, `%tableRows%` and
`%pluginStale%` without copying. Lua receives JSON text and a result table.

```lua
local id, instance = "org.example.scoreboard", "alpha"
local json, info = plugins.rows(id, instance, "history")
if not json then error(info) end
if not info.pluginStale and info.tableRows > 0 then
  local last = xdcr.json.decode(json)[info.tableRows]
  print(last.side, last.home, last.away)
end
```

A `dataTable` contribution declares an ID, title, `maxRows` (1–256) and
1–16 typed `columns` using the command parameter format. A package can
declare up to eight tables. Send every table as an array of complete objects
inside `values`. Columns use exact IDs. A malformed cell rejects the entire
update, including scalar changes. The serialized `values` object for an
instance with tables is limited to 32,768 UTF-8 bytes. The entire project
state file for that package version still has a 65,536-byte limit.

**Studio > Plug-ins > Data providers** shows host snapshot reads per
consumer since activation, including stale reads. Fields, tables, rows
and bytes describe the latest whole instance read by that consumer.
A read before a rejected table copy counts. These metrics exclude payloads.

## Control Scoreboard from outside XDCR

The [PowerShell example](../client/Scoreboard.ps1) connects to the local
WebSocket server. Set `XDCR_PLUGIN_TOKEN` in the process environment for
a named client. Use an instance ID from `plugins.list`. A read needs
`plugins`. To add a point, grant `automation` and `control` as well.
Substitute the real ID for `alpha`. The second command changes the score.

```powershell
.\client\Scoreboard.ps1 -Instance alpha
.\client\Scoreboard.ps1 -Instance alpha -AddPoint home
```

The client never retries a write. If a response is lost, check the
score and inspector before deciding whether to repeat it. The read-only
example issues two field requests. The two values can come from different
revisions if play continues between those reads.

## Stateful commands and host graphics

The [Scoreboard manifest](../examples/Scoreboard/plugin.json) declares
`projectStorage`, a positive `stateVersion`, the complete set of public
values, optional boolean conditions, events, typed commands and a declarative
overlay. Declare all required parameters in `params`, including `[]` for
a command with no inputs. One choice can be passed as a short string in
the action editor. The worker always sees typed JSON.

For a stateful command XDCR supplies the latest committed values just
before dispatch. For example, adding a point at 0–0 sends

```json
{"args":{"side":"home"},"values":{"home":0,"away":0,"tied":true,"history":[]}}
```

The worker proposes the entire next set of values.

```json
{"values":{"home":1,"away":0,"tied":false,"history":[{"side":"home","home":1,"away":0,"tied":false}]}}
```

XDCR validates the proposal, writes a temporary file and replaces
`plugin-state/<package>.v<stateVersion>.json` in the project before
announcing a change. The file may contain up to 256 instances and 65,536
bytes. Versions with the same state version share a file. Bump that
number for incompatible data. A new number starts at defaults, with the
previous file left intact. For explicit upgrades use `migrateFrom`. A stateless
command like Echo receives and returns a plain object.

Fields support `text`, `integer`, `boolean`, `color` and `choice`. Field
IDs omit dots. Default values and argument objects must match the declared
types and bounds. An overlay has one row of up to 16 cells, at most
2,048 pixels wide and 20–256 pixels high. Bind each cell's text to a
setting or public field and its optional background to a color setting.
The host validates references, duplicate names, defaults, total width
and file sizes in addition to the JSON schema. The plug-in has no
access to the native controls or the studio's frame buffers through this API.
