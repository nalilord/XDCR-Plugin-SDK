# Rehearsal and diagnostics

## Rehearse a command

Select an enabled Scoreboard in **Studio > Plug-ins** and switch **Call
timeline** to **Rehearsal**. Pick `addPoint` and `home`, then choose
**Step**. Each step runs in a new disposable worker with the initial
values or the previous step's synthetic result. Execution pauses at every
command boundary. **Replay** uses the last input again and compares the
reply without advancing. **Reset** forgets the sample. This deliberately
excludes untyped commands and free-text fields.

The sample stays in memory. In the automation debugger or Lua Studio use
the literal instance `rehearsal` with that method and argument. A script
can break on the call line and inspect the result. A running rehearsal
keeps its own snapshot until restarted. Synthetic call IDs are negative.
A missing or mismatched fixture never invokes a real command.

```lua
function execute(args)
  local id = "org.example.scoreboard"
  local result, info = plugins.command(id, "rehearsal", "addPoint", "home")
  if not result then error(info) end
  args.points = plugins.value(id, "rehearsal", "home")
  args.call = info.pluginCallId
end
```

The debugger reuses a synthetic reply. Repeated calls in the debugger do
not accumulate points. Only **Step** advances the example. Live actions
run real commands, including when a source is named `rehearsal`.

During a rehearsal the ABI sets `XDCR_CALL_REHEARSAL` in the call flags,
fixes `now_ms()` at 1,000 and reports a virtual deadline of 2,000. The
supervisor still limits execution to one real second. No XDCR events,
project writes or device services are dispatched. Native code still runs
with the user's Windows permissions. Keep external effects out of the
worker and use only trusted packages.

## Read the inspector

**Package details** lists the local DLL path, approval fingerprint, requested
permissions and contributions. The optional manifest field `publisher` is a
self-declared display label up to 96 characters. XDCR does not verify its
identity. The report excludes this field and local paths.

In **View > Stats**, choose **Plug-ins**, select a worker or video source
and choose **Inspect plug-in**. A source link uses the project instance ID,
even when two sources have the same display name. **Project media** lists
up to 256 video, audio and insert routes from the current studio snapshot.
It shows the package state separately from the route's use and keeps
entries with missing packages visible. Use **Media sources** for actual
delivery statistics.

**Call rates** compares the current second and 59 preceding seconds
with the session and the 12 most recent worker generations, newest first.
A generation spans until its replacement, including recovery time. Rates
use elapsed time with a minimum denominator of one second. Finished counts
each completed or rejected call once. Failed includes every non-OK result.
Rejected, denied, slow, uncertain, cancelled and timed-out counts can overlap.
Select a row for byte totals, denied calls and uncertain outcomes. Counters
remain available after individual trace entries expire. The report's
`activity` object includes `session`, `recent` and `generations`. Disabling
or explicitly restarting a package creates a new supervisor and session.

Switch **Call timeline** to **By command** or **By instance**. Each row
reports the retained window's nearest-rank p50, p95, p99 and maximum time,
including queue and commit. Calls taking at least 100 ms count as slow.
Failed includes rejected calls. Rejections have no duration sample.
Select a row to see byte counts. Package totals span the running
supervisor's lifetime. Individual calls and summaries use its last 512
records.

Use the search field in **Call timeline** to combine words from an instance,
command, result or caller. Use `#42` for one call, `@257` for an automation run
or `gen:2` for a worker generation. Use `instance:home` for an exact instance match. For example, `Lua is:failed` finds failed
Lua calls. `is:slow` and `is:uncertain` identify calls over the time threshold
and calls with an unknown outcome. **Freeze** keeps the displayed calls
available for searching while new calls continue. Search never reads
payloads. It filters the local view only.

Select a call in **Call timeline** to see its origin, parent automation and
available publication timing. XDCR assigns the origin. A remote request
that triggered Lua is
shown as **WebSocket / Lua**. No account or remote client names are needed.

Open **Incidents** to see the last twelve worker failures in this supervisor.
Each row shows the generation, affected operation and instance when known,
the failed call, exit code if observed, recovery decision and reason. A
failure between callbacks is shown as a worker failure. Select a row to
inspect the last successful call and its age when the failure occurred.
Export before manually restarting, replacing or disabling the package.

**Export report** saves the summary and calls as `.report.json`, a readable
incident summary as `.report.txt`, and trace viewer events as
`.report.trace.json`. The latter uses one lane per worker generation,
host submission timestamps and end-to-end durations. Overlaps can include
queueing. No input or reply bodies are exported.

## Supervisor and report format 1

At most 32 calls are outstanding per package, including one running.
A queued expiry has no execution. A dispatched call that loses its reply
has an unknown outcome. Never retry a side effect solely because its
response was lost. Three faults in 60 seconds during a supervision session
persist a quarantine marker. The worker heartbeat runs independently of
the callback. A responsive heartbeat cannot extend a command deadline.

Report times are host observations. Submission, start, finish and deadline
use monotonic milliseconds. `queueUs` and `roundTripUs` use the high-resolution
host clock. Round trip covers dispatch, processing, transfer and wire validation.
`commitUs` counts subsequent validation and storage work. A nonzero
`published` is the first observed host graphic publication time in monotonic
milliseconds. This is a best-effort correlation, not a display scan-out time.
A hidden source, coalesced state change or contended trace can leave it zero.
`latencyMsPow2` buckets completed calls into upper bounds 1, 2, 4, …, 4096 ms,
including cancellation and expiry. `offered = completed + rejected + pending`.
The last 512 call records carry generation, correlation ID, parent, instance,
method, origin, status and byte counts. `lost` counts overwritten records.
The `incidents` array survives automatic worker restarts. `latestIncident`
retains up to 512 calls from the preceding 30 seconds in `before` and
the first 512 calls from the next ten seconds in `after`. The latter
includes cancellations. Further calls in that interval increment
`afterDropped`. A new failure replaces this context. No incident files
are written automatically. Exporting again replaces the previous report. Do not use
private user information for IDs. The normal report omits request and response
bodies, package paths, stack dumps and arbitrary exception text.

| Code | Host result |
| --- | --- |
| 100–103 | Invalid protocol, load failed, exception, incompatible interface |
| 104–107 | Deadline exceeded, worker exited, cancelled, heartbeat lost |
| 108–111 | Denied, queue full, offline, quarantined |
| 112 | State could not be saved |
