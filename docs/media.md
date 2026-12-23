# Media interfaces

[Video sources](#add-a-moving-video-source) · [Filters and transitions](#filter-pictures-and-design-transitions) · [Encoded output](#monitor-encoded-program) · [Raw output](#monitor-raw-program-or-preview) · [Inserts](#process-a-mixer-channel) · [Audio sources](#add-a-mixer-input)

## Add a moving video source

Use the [Beacon manifest](../examples/Beacon/plugin.json) with its compiled DLL.
Enable the package, add **Signal beacon** in the scene editor, and show or
hide the layer. The example animates a cyan pulse on a transparent ribbon
without any file, account or capture device.

A video contribution with `format` set to `bgra8` requests a raster frame
instead of a row of cells. Supply a constant width of 16–1920 pixels,
height of 16–1080, a target of 1–60 fps and an empty `settings` array.
These are validation limits. Actual throughput still needs qualification.
After the control query the worker requests `XDCR_VIDEO_SOURCE` major 1
with storage for an `xdcr_video_source` table. Both tables have the same
size and header. Cast the final query argument according to the requested
ID. The worker releases each negotiated interface separately in reverse order.

| Video ABI | Bytes | Contents |
| --- | ---: | --- |
| `xdcr_video_source` | 32 | Size, major, opaque plug-in context, render, release |
| `xdcr_video_call` | 72 | Size, flags, request ID, deadline in ms, monotonic sample time in µs, instance and source ID views, width, height |

The worker serializes callbacks. For each request, write into the supplied
zeroed `xdcr_buffer` in top-down, tightly packed BGRA with straight alpha.
Set length to exactly `width * height * 4` before returning success. Neither
the buffer nor any pointer in the call may be retained. Derive animation
from `time_us` rather than counting calls. Time continues while hidden.

The host sends at most one outstanding frame per visible instance, four
per package, within the overall queue limit. Contention defers the request
to a later tick. The slot is sized for the largest declared frame. XDCR
copies returned pixels off the graph thread using only host-validated
dimensions. The graph polls for completed host copies. Missed frames hold
the last picture for up to one requested interval plus 250 ms, then the
layer becomes transparent. A dispatched frame exceeding 250 ms triggers
worker recovery. Hiding cancels pending publication. A replaced worker's
frame tickets cannot publish into its successor.

In **Studio > Plug-ins**, look for `$video.<source ID>`. The `frames` count
tracks complete replies, including those superseded before display.
`frameFailures` includes failed, cancelled and expired requests. Neither
counter measures the physical display. High-rate video can evict older
commands from the shared 512-entry trace, so check the loss counter.

## Filter pictures and design transitions

Build [Prism](../examples/Prism/plugin.json) and copy its package folder into
the plug-in store. In **Studio → Plug-ins**, scan and enable it. Review
the request for frame access first. Only use trusted code. Imported presets
cannot grant permission or load a DLL. The worker can see the selected
picture, even when the editor uses a frozen studio shot.

* In a source, layer or effect region's filter stack, select **Plug-ins**
  and add **Prism gradient**. Change Shadows, Highlights and Midtone bias.
  Use **Animate** for the mix envelope. Switch the row off to bypass it
  or save the stack as an effect preset.
* In **Transition Designer**, select **Fade** and choose **Prism reveal**
  in the effect settings. XDCR creates a separate preset. Select a parameter
  in the row below, then edit its value. Direction 0, 1, 2 and 3 start at
  the left, right, top and bottom respectively. Try Soft edge at 10%.
  The designer can use synthetic samples or matching packed Studio A/B
  pictures. Save and use the new preset to select it for the next take.
  The host owns the easing, clock, sound schedule and scene switch.

### Worker contract

Declare `videoFrames` exactly when contributing `videoFilter` or
`transition`. Each requires a distinct ID, title, `format` of `bgra8`,
settings layout version 1–65535 and an ordered `settings` array of zero to
five fields with defaults. Integer fields declare inclusive min and max.
The first two positions may also be colors. A manifest color is `#RRGGBB`.
The ABI passes it as 0x00BBGGRR. Keep the order and meaning of fields
stable within a layout version. Bump that version when changing either.
Projects retain the package ID, effect ID, layout version and argument
values across removal. A mismatched layout bypasses the saved effect.
Re-enable a compatible package to restore the saved settings.

Supply the required control table and return `xdcr_video_effect` for
`XDCR_VIDEO_EFFECT` major 1. Its 32 bytes contain size, major, context,
process and release. A call receives a 144-byte `xdcr_effect_call`
(`TXDCREffectCall` in Delphi). Dispatch by the counted effect ID.
The call includes a monotonic time in µs, a deadline in ms, instance ID,
an input count and a setting count. The two binary views start at byte 112.
Treat every input as read-only and borrowed until process returns.

| Field | Filter | Transition |
| --- | --- | --- |
| A | Previous pass, or clipped region | Outgoing picture |
| B | Null and zero length | Incoming picture |
| Progress | 0 | Eased 0–10,000 |
| Mix | 0–10,000 including animation | 10,000 |

Return exactly width × height × 4 bytes in the supplied destination.
Use straight-alpha BGRA8, top row first, with no row padding. Match the
original at zero mix and the two scenes at the transition endpoints.
A short or late reply cannot replace the original. The next valid frame
can restore the effect. Each adapter allows one outstanding request.
The worker timeout is 250 ms. XDCR discards results older than 50 ms
from submission and invalidates tickets when the worker goes away.

The preview supports up to 1920 × 1080 per pass. Larger passes bypass.
Direct3D uses up to eight asynchronous staging slots, and CPU pixels
cross the process boundary. Rotated Direct3D backdrop regions bypass
this pass. A scene reveal mask on the incoming layer takes precedence
over a plug-in transition. Check frame times in the [Inspector](diagnostics.md) before adding multiple full-resolution passes.

The [optional checker](build.md#optional-host-tools) uses opaque black and white synthetic 1080p pictures and
default settings. In the inspector, look for `$filter.map` and
`$transition.reveal`. `effectReplies` counts complete worker replies.
It can include a frame the compositor has already discarded.

## Monitor encoded Program

[Sentinel](../examples/Sentinel/plugin.json) validates decoder startup and
per-track decode timestamps locally. It never writes media or connects
to a network. Build the examples, copy the Sentinel folder to Packages,
rescan, review the package and enable it. In **Studio → Plug-ins** select
Sentinel and confirm **Share Program**. Make a short private recording
using synthetic sources. Inspect the counters and API timeline, then
choose **Stop sharing**. Feed access is separate from package approval.
Starting a feed never starts a recording or broadcast.

The preview supports one dedicated `encodedOutput` contribution per
package with format `h264-aac` and permission `encodedProgram`. It shares
the existing encoder while recording or streaming. Audio is the mix
selected for that encoder. This permission covers all Program content
during this session, including new takes. Consent survives an automatic
worker recovery. Disabling, replacing or manually restarting a package,
quarantine and restarting XDCR revoke the feed. A project cannot enable
one. Only install trusted native code.

Implement the required control interface and return `xdcr_media_output`
for `XDCR_MEDIA_OUTPUT` (5), major 1. Its `consume` callback receives a
128-byte `xdcr_output_call` (`TXDCROutputCall` in Delphi). Use the counted
`target` ID. All byte views expire when the callback returns.

| Kind | Data | Configuration |
| --- | --- | --- |
| `XDCR_OUTPUT_H264` | Access unit with four-byte big-endian NAL lengths | Current avcC |
| `XDCR_OUTPUT_AAC` | Raw AAC access unit | Current AudioSpecificConfig |
| `XDCR_OUTPUT_END` | Empty | Empty |

PTS, DTS and duration are signed ticks of `time_num / time_den` seconds.
DTS can start below zero. Use DTS for decode order. Video starts with
both `XDCR_OUTPUT_START` and `XDCR_OUTPUT_KEY`. Reset decoder state on
START, including a new `session` after a gap. Track configuration can
appear repeatedly. A stream can have no audio. END closes a session on
normal completion or explicit disconnection. Never rely on END after
failure. Return `XDCR_OK` for acceptance. A failure closes this worker
generation and discards queued packets. A replacement waits for a new
keyframe. Uncertain packets are never retried.

XDCR allows four destinations. Each encoded queue holds up to 128 packets
with a 16 MiB payload limit to absorb bursts during encoder shutdown. An individual payload is at most 8,294,400 bytes
plus up to 65,536 bytes of configuration. The supervisor skips packets
aged 200 ms or more and enforces a 250 ms deadline from enqueue.
On loss it waits for the encoder's next natural keyframe. The timeline
uses `$output.h264`, `$output.aac` and `$output.end`. Studio Stats,
the Inspector, JSON reports and `plugins.health` show local acceptance.
`delivering` requires a recent acknowledgment within one second. A
destination must independently verify any downstream network delivery.

## Monitor raw Program or Preview

[Scope](../examples/Scope/plugin.json) displays a local confidence monitor.
It runs entirely in the worker and opens a window on the first frame.
Its meters show peak levels. It never plays, records or transmits audio.
Closing the monitor minimizes it. **Stop sharing** ends the feed and
closes the window.

1. Enable Scope in **Studio → Plug-ins**. Choose **Program** or **Preview**.
   Preview requires Studio mode. It pauses outside Studio mode and never
   substitutes Program.
2. Keep **No audio** or select one mixer track from 1 through 6. The
   track is independent of the view. For example, Preview with Track 1
   receives the regular Track 1 mix, even if its sources differ from the
   staged picture. Private headphone monitoring is excluded.
3. Confirm **Share feed**. This shares media even when recording and
   streaming are off. Stop sharing before changing either selection.
   The same session limits and revocation rules as Sentinel apply.

Declare one dedicated `rawOutput` contribution with `"format":"bgra8"`
and the `rawVideo` permission. To offer the audio selector, include both
`"audio":"stereo-f32-48000"` and the `mixAudio` permission. For video only,
omit both. Query the same `XDCR_MEDIA_OUTPUT` interface as Sentinel.
Both raw kinds have empty configuration. DTS equals PTS. The two clocks
use the host monotonic time origin and distinct time bases.

| Kind | Data | Timestamps |
| --- | --- | --- |
| `XDCR_OUTPUT_BGRA` | Top-down BGRA8, tightly packed, up to 1920 × 1080 with aspect preserved | Capture submission in microseconds, duration 0 |
| `XDCR_OUTPUT_PCM` | Interleaved float32 left/right, up to 1,920 stereo frames | First sample frame and frame count at 48,000 Hz |

The first picture carries START. Reset on a new session and handle END
as for encoded media. PCM starts only after video becomes available.
Use each timestamp independently. A GPU copy can finish later than an
audio block with a newer timestamp. Gaps are possible and a still image
may refresh more slowly. This is a D3D11 monitor feed with asynchronous
readback. It does not guarantee delivery of every frame.

Raw and encoded destinations share four slots. Each raw destination
queues up to 16 pictures or 64 MiB, whichever comes first, plus 32 fixed PCM
slots with audio permission. At full HD the byte limit fits eight pictures.
Clean studio shutdown drains queued media. Changing views or revoking
permission discards pending media. Slow callbacks can lose media independently. Inspect
`$output.bgra`, `$output.pcm` and `$output.end` in the timeline.
`queued` counts waiting pictures and `audioQueued` counts PCM blocks.
For both kinds of destination, `capacity`, `byteLimit` and `peakQueued`
describe the picture or encoded queue. Peak depth is sampled at enqueue.
The `dropped` total includes six counters. `overflow` and `pcmOverflow`
indicate full queues, `unavailable` means the worker was offline, `expired`
counts missed queue deadlines, `gated` counts packets waiting for a header
or keyframe and `discarded` counts cleared or superseded media.

## Process a mixer channel

Enable [Width](../examples/Width/plugin.json) under **Studio → Plug-ins**.
In **Audio Matrix → Channel processing → Plug-ins**, select the strip
and choose **Half stereo width** (40 ms) or **Fold to mono** (20 ms).
The insert receives audio after built-in channel processing and before
Audio FX and the fader. Only trust packages that may access this audio.
The route and bypass setting are saved in the project.

- **Apply** rebuilds the graph while idle when the effect or its delay
  changes. Choose **No plug-in** to remove the route and delay.
- **Bypass** can be applied live. The original audio stays aligned while
  the plug-in is bypassed, missing, late, disabled or quarantined.
  The first healthy block fades back into the effect over 2 ms.
- The matrix reports processed and original blocks. The Inspector media
  view also shows skipped blocks, late work and recoveries. A successful
  worker reply can still miss its playback slot.

Declare only `audioInsert` contributions in a dedicated package and request
`channelAudio`. Specify `float32`, 48,000 Hz, two channels and `delayFrames`
from 960 through 3,840 in steps of 480. This is the total buffer delay
provided by XDCR. Return the processed samples for the **same** timestamps.
Extra internal delay would shift the output. A saved delay mismatch keeps
the channel on its original audio until the operator selects the new route.

Query `XDCR_AUDIO_INSERT` (6), major 1, for `xdcr_audio_insert`. Implement
`process(context, call, input, output)`. The 80-byte `xdcr_audio_call`
identifies the channel instance, insert ID in `source` and absolute first
frame. The separate input view borrows 480 interleaved stereo frames.
Write exactly 3,840 bytes into the provided output buffer, set its length
and return `XDCR_OK`. Each sample must be finite and in [−1, 1]. Tracking
the clock per instance lets you reset history after a gap. Do not retain
pointers. Inspect `$insert.<id>` calls in the timeline. Run
`XDCRPluginCheck.exe <Width-directory> --media 120` to measure both
processors on synthetic opposing left and right signals.

## Add a mixer input

Enable the [Tone example](../examples/Tone/plugin.json) in a private project.
Open **Audio Matrix > Channels & devices > New channel**, refresh the
input list and choose **Plug-in / 1 kHz reference**. Add the channel.
It starts disconnected. Route it to a test track and apply. The test tone
is continuous, so check the destinations and monitoring level first.
Muting the input or disconnecting all tracks stops requests. Hiding the
mixer strip leaves routing intact. Removing or disabling the package
leaves the channel silent and keeps its identity and routes for recovery.

Declare an `audioSource` with `format` set to `float32`, `rate` 48000 and
`channels` 2. Implement the control interface and answer the additional
`XDCR_AUDIO_SOURCE` query for major 1. The audio interface currently
generates samples. It receives no microphone or bus samples.

| Audio ABI | Bytes | Contents |
| --- | ---: | --- |
| `xdcr_audio_source` | 32 | Size, major, context, render, release |
| `xdcr_audio_call` | 80 | Size, flags, request ID, deadline in ms, first frame, instance and source ID views, frame count, rate, channels, reserved |

Use the channel UUID in `instance` and the manifest ID in `source`.
Generate samples from `first_frame`, the absolute stereo frame index
on the mixer clock. Gaps and clock resets are possible. Write interleaved
left and right samples to the supplied buffer and set its byte length to
exactly `frames * channels * sizeof(float)`. All views expire on return.
The host rejects a whole batch for a short write, a nonfinite sample or
any magnitude above 1. Subnormal samples become zero.

Each request covers 1,920 frames. The first request starts 40 ms ahead.
The background pump then requests batches up to 120 ms ahead to absorb
scheduling jitter. Each batch fills four 480-frame blocks at their exact
sample positions. This applies only to generated sources. It adds no
delay to live inputs or inserts. A missing block plays silence, with a 2 ms fade-in on recovery.
The 250 ms worker watchdog is a fault limit. Audio deadlines arrive much
sooner. A slow command in the same worker can cost the package audio.
Keep callbacks short. One batch per input and eight per package can be
outstanding. Revoking a generation invalidates its buffered blocks.

Inspect `$audio.<source ID>` calls under **Studio > Plug-ins**.
`audioReplies` counts validated batches and `audioFailures` counts
unsuccessful requests. Channel diagnostics show requested lead and
missed mixer blocks after playback began. A late reply can pass
validation and still miss its playback slot.

Choose **Media sources** in the inspector to see where each source is
used. Each video row names one visible placement per output. Audio rows
show destinations and delivery for the selected package ID. **Freeze**
holds the snapshot for inspection. Studio samples refresh roughly twice
per second and expire after two seconds without a new sample. The list
covers up to 256 studio inputs. These labels stay local to XDCR.
