# Win64 plug-in interfaces

## Manifest and ABI 1

Validate the package against the [JSON Schema](../manifest.schema.json). Use [plugin.json](../examples/Echo/plugin.json) as the minimal example.
The manifest is a UTF-8 object of at most 65,536 bytes. Use a lowercase,
publisher-qualified ID and a unique version. Use one to 64 distinct
contributions. Declare only the required permissions from `projectStorage`,
`videoFrames`, `encodedProgram`, `rawVideo`, `mixAudio` and `channelAudio`. Use ASCII letters,
digits, dots, underscores or hyphens for identifiers, beginning with an
alphanumeric character, up to 96 bytes. Use a relative DLL path with
forward slashes, at most four components. Links and parent traversal are
rejected. Only the worker resolves the entry point.

The [C header](../include/xdcr_plugin.h) and [Delphi binding](../delphi/XDCR.PluginAPI.pas)
declare the same Win64 interface. Export the exact unmangled symbol
`xdcr_plugin_query`. Check the interface ID, major version and record sizes
before dereferencing later fields. The host clock is monotonic milliseconds.
All interface calls use the Windows x64 calling convention.

| Record | Bytes | Contract |
| --- | ---: | --- |
| View | 16 | Borrowed bytes. Text is counted UTF-8 without a trailing zero |
| Buffer | 16 | Write into the supplied storage. Change only length |
| Host | 16 | Valid until release |
| Call | 72 | Instance, method and JSON views expire when invoke returns |
| Control | 32 | Context owned by the plug-in, invoke and release callbacks |
| Video / audio source call | 72 / 80 | Render one requested frame or PCM batch |
| Video effect call | 144 | Process one or two borrowed BGRA images |
| Output call | 128 | Consume a media packet or end a session |
| Media interface table | 32 | Context, render / process / consume callback and release |

A worker serializes calls. For control calls, check the deadline, return a UTF-8 JSON object
of at most 65,536 bytes and depth 32, and return zero. Error results 1–4
mean unsupported, invalid input, insufficient space and failure. Never pass
managed strings, exceptions or allocator ownership across this boundary.
Release frees local state on a graceful stop. A worker can be terminated
without release. Never rely on shutdown to save critical data.

## Compatibility and migration

The preview targets native Windows x64 DLLs. Each interface is negotiated
independently at major 1. The host checks the declared capabilities at
load. Keep the header and Delphi unit from the same SDK. Pair the worker
executable with the XDCR build that supplied it. The private transport may
change independently of the public interface tables.

| Interface | ID | Tested sample | Compatibility limit |
| --- | ---: | --- | --- |
| Control | 1 | Echo (C), Ping (C++17), Scoreboard (Delphi) | Required for every package |
| Video source | 2 | Beacon (C) | CPU BGRA8 |
| Audio source | 3 | Tone (C) | 48 kHz stereo float32 |
| Video effect | 4 | Prism (C) | One or two CPU BGRA8 inputs |
| Output | 5 | Sentinel (C), Scope (Delphi) | Dedicated raw or encoded package |
| Audio insert | 6 | Width (C) | Dedicated package, 480-frame blocks |

The example build uses Delphi 37 and Clang targeting the MSVC x64 ABI.
Managed runtimes, other architectures and shared GPU textures are unqualified.
Source overlays, values, conditions, tables, events and panels use the
control interface and manifest. They do not require new entry points.

To move from Scoreboard 0.2 to 0.3, keep the same package and source IDs
and state version 2. Add the panel contribution, set a distinct package
version and stage the new folder alongside the old one. Rescan, review the
new digest, enable it, then check both scores before taking the overlay
live. Re-enable the previous folder to remove the panel while retaining
the current score. A pre-panel host needs the old manifest. An unknown
contribution or incompatible major fails validation. To change the state
shape, use a new state version and the migration procedure below.

## Version changes

Enabling a version pauses new commands for its package, drains pending
calls, checks state, then tests startup and shutdown in a disposable
worker. A failed check leaves the earlier worker and grant intact.

To opt in to an upgrade, set `"migrateFrom": 1` and `"stateVersion": 2`
on the new manifest. When the destination file is absent and the prior
file exists, XDCR invokes the reserved `$migrate` method once for each
saved instance. It supplies `{"args":{"from":1,"to":2},"values":{...}}`.
Return the normal values envelope. Do not register this method as a
command. The worker must complete the batch within three seconds. The
host validates every result before installing the new file and writes no
migration events. A project opened later with an older state file needs
an explicit **Restart** in the inspector to approve the migration.

The old file remains available when you select the earlier package.
Returning to a version with an existing file restores that version's
last state. Branches of project data do not merge. Versions sharing a
state number must accept the same data.
