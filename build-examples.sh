#!/usr/bin/env bash
# Build Windows x64 DLLs. Only Delphi needs a Windows-accessible path.
set -euo pipefail
cd "$(dirname "$0")"
case "${1:---all}" in
    --all) native=1; pascal=1 ;;
    --clang) native=1; pascal=0 ;;
    --delphi) native=0; pascal=1 ;;
    *) echo "Usage: $0 [--clang|--delphi|--all]" >&2; exit 2 ;;
esac
out="$PWD/build"
mkdir -p "$out/units"
if ((native)); then
    flags=(--target=x86_64-pc-windows-msvc -ffreestanding -Wall -Wextra -Werror -Iinclude -O1 -c)
    for sample in Beacon Echo Ping Prism Sentinel Tone Width; do
        base=${sample,,}
        obj="$out/units/$base.obj"
        mkdir -p "$out/$sample"
        if [[ $sample == Ping ]]; then
            clang++ "${flags[@]}" -std=c++17 -fno-exceptions -fno-rtti "examples/$sample/$base.cpp" -o "$obj"
        else
            clang "${flags[@]}" -std=c11 "examples/$sample/$base.c" -o "$obj"
        fi
        lld-link /dll /noentry /nodefaultlib "/implib:$out/units/$base.lib" \
            "/out:$out/$sample/$base.dll" "$obj"
        cp "examples/$sample/plugin.json" "$out/$sample/"
        echo "Built build/$sample"
    done
fi
if ((pascal)); then
    dcc=${DCC64:-"/mnt/c/Program Files (x86)/Embarcadero/Studio/${BDS_VERSION:-37.0}/bin/dcc64.exe"}
    [[ -x "$dcc" ]] || { echo "Set DCC64 to dcc64.exe in WSL or run with --clang." >&2; exit 1; }
    lib=${DELPHI_LIB_WIN64:-$(wslpath -w "$(dirname "$dcc")/../lib/win64/release")}
    units=$(wslpath -w "$out/units")
    for sample in Scoreboard Scope; do (
        cd "examples/$sample"
        mkdir -p "$out/$sample"
        "$dcc" -B '-NSSystem;Winapi' "-U$lib" "-N0$units" "-NU$units" \
            "-E$(wslpath -w "$out/$sample")" "$sample.dpr"
        cp plugin.json "$out/$sample/"
        echo "Built build/$sample"
    ); done
fi
