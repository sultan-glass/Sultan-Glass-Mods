#!/bin/bash
# Compiles the mods with Windhawk's own compiler, to check that they build. Run in Git Bash:
#   bash build.sh            all mods
#   ./build.sh tray-bin   one mod
# The results go to the folder "build". Windhawk itself doesn't need this: it compiles a mod when you save it.
cd "$(dirname "$0")" || exit 1
W="${WINDHAWK:-/c/Program Files/Windhawk}"
lib=$(ls "$W"/Engine/*/64/windhawk.lib | sort -V | tail -1)
mkdir -p build
one() {
    f=mods/$1-sultan.wh.cpp
    id=$(sed -n 's/^\/\/ @id *//p' "$f" | head -1)
    v=$(sed -n 's/^\/\/ @version *//p' "$f" | head -1)
    o=$(sed -n 's/^\/\/ @compilerOptions *//p' "$f" | head -1)
    if "$W/Compiler/bin/clang++.exe" -std=c++23 -O2 -shared -DUNICODE -D_UNICODE -DWINVER=0x0A00 -D_WIN32_WINNT=0x0A00 \
        -D_WIN32_IE=0x0A00 -DNTDDI_VERSION=0x0A000008 -D__USE_MINGW_ANSI_STDIO=0 -DWH_MOD "-DWH_MOD_ID=L\"$id\"" \
        "-DWH_MOD_VERSION=L\"$v\"" "$lib" "$f" -include windhawk_api.h -target x86_64-w64-mingw32 \
        -Wl,--export-all-symbols $o -o "build/$id.dll" > "build/$id.log" 2>&1
    then echo "ok      $id $v"; else echo "FAILED  $id, see build/$id.log"; return 1; fi
}
[ -n "$1" ] && { one "$1"; exit; }
export -f one; export W lib
ls mods | sed 's/-sultan\.wh\.cpp$//' | xargs -P 4 -I{} bash -c 'one {}'
