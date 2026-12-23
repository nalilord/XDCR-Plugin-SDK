# Build and validate a plug-in

Run the build script from the repository root in Bash. The script creates one folder per example under `build/`. Install a single package folder at a time. The `units` directory holds intermediate files.

| Command | Toolchain | Output |
| --- | --- | --- |
| `./build-examples.sh --clang` | Clang, Clang++ and LLD with the Windows x64 target | Six C examples and Ping in C++17 |
| `./build-examples.sh --delphi` | WSL and Delphi Win64 | Scoreboard and Scope |
| `./build-examples.sh` | Both toolchains | All nine examples |

The C examples use C11. The Clang build targets the Windows x64 calling convention and uses freestanding DLLs without CRT startup. When your own DLL needs runtime initialization, use the appropriate linker settings for that runtime. The C++ adapter borrows your object until release. Catch exceptions inside your callbacks.

For Delphi, place the checkout on a Windows drive. The script defaults to RAD Studio 37.0. Override `BDS_VERSION` for a different installation directory, or set `DCC64` to the compiler's WSL path and `DELPHI_LIB_WIN64` to the Win64 release RTL directory in Windows syntax. The Delphi examples reference the included binding directly.

## Inspect the package

A package contains a [manifest](../examples/Echo/plugin.json) and the DLL named in `runtime.win64`. Associate [manifest.schema.json](../manifest.schema.json) with `plugin.json` in an editor that supports JSON Schema Draft 2020-12. The schema checks the document structure. The host also checks paths, sizes, permissions, relationships between contributions and the loaded interfaces.

Check the exported symbol with LLVM tools if available.

```sh
llvm-readobj --coff-exports build/Echo/echo.dll
```

Look for `COFF-x86-64` and an unmangled `xdcr_plugin_query`.

## Optional host tools

If your XDCR build includes the standalone checker, use that checker with its matching worker. Set `CHECKER` in WSL to the path of `XDCRPluginCheck.exe`. Run these commands from the checkout on a Windows drive.

```sh
"$CHECKER" "$(wslpath -w "$PWD/build/Ping")"
printf '%s' '{}' >input.json
"$CHECKER" "$(wslpath -w "$PWD/build/Ping")" --probe ping input.json
```

The first check reads the same manifest, package path, permissions and
fingerprint as XDCR. It never loads the DLL. Passing this check does not
prove the binary implements the ABI. Use `--probe` **only on trusted code**.
It invokes query and release in a temporary rehearsal worker with the
current user's Windows access. Provide a declared method and a UTF-8 JSON
file to invoke it once. The checker validates typed arguments, state envelopes and provider rows,
then prints the raw ABI reply to the terminal.
Use synthetic inputs only. No package is installed or granted access.
A successful probe exits zero. It does not exercise project commit logic.
For Scoreboard, supply the worker envelope with both `args` and `values`.

For trusted media packages, run a synthetic clock in an isolated worker.
The optional count is 1–300 requests per contribution and defaults to 60.

```sh
"$CHECKER" "$(wslpath -w "$PWD/build/Beacon")" --media 120
"$CHECKER" "$(wslpath -w "$PWD/build/Tone")" --media 120
"$CHECKER" "$(wslpath -w "$PWD/build/Prism")" --media 120
```

Each line gives the ID, request count, total payload bytes, host-measured
round-trip times in microseconds and the number exceeding one source period
(40 ms for PCM). This includes IPC and validation. Calls run back to back.
Media calls carry the `XDCR_CALL_REHEARSAL` flag. The worker's synthetic
clock reads 1,000 ms and its media deadline reads 1,250 ms. The host still
enforces a real 250 ms timeout on each request. The probe checks the
response format and never plays or saves the media.
Use studio tests for contention, real-time scheduling and content checks.

## Install and recover

- The package store is `%LOCALAPPDATA%\XDCR\Plugins`, independent of the
  project. Each version has a separate directory containing `plugin.json`.
- Only enable trusted native code. A worker runs as your Windows user and
  can access files and the network. The job and memory limits contain common
  faults. They do not provide a Windows security sandbox.
- Approval matches the manifest and primary DLL. It does not authenticate
  the publisher or verify additional dependencies. This preview expects a
  self-contained DLL. Avoid changing a live directory in place.
- Enabling another version stops the previous worker for every instance.
  Choose the earlier version and enable it to switch back. See the version changes section
  for state compatibility and rollback.
- Use `XDCR.exe run --safe-plugins` to skip worker activation. A quarantined
  package requires explicit **Restart** after review. If the version is
  disabled, use **Retry** to review and grant access again. Normal activation
  and rescanning cannot clear quarantine.
- **Freeze** pauses display refresh. **Export report** saves the current
  supervisor's bounded metadata under `_state` in the package store.
  The exported report is the latest live data even when the display is frozen.
