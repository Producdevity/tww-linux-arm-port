#!/bin/bash
# Builds the PortMaster port folder (the layout a ports/windwaker pull request uses)
# and an installable windwaker.zip from an aarch64 build directory. The committed
# packaging/ports/windwaker/windwaker/programs.list ships as windwaker/programs.list so the
# game builds those shaders in the background before they are first drawn; PROGRAM_LIST
# replaces it with another list.
# A build without TWW_PROFILE_USE packages as windwaker-no-pgo.zip, so it is not shared as a release.
# Usage: [PROGRAM_LIST=FILE] tools/package-portmaster.sh BUILD_DIR OUTPUT_DIR
set -euo pipefail

if [ $# -ne 2 ]; then
    echo "usage: [PROGRAM_LIST=FILE] $0 BUILD_DIR OUTPUT_DIR" >&2
    exit 2
fi
if [ -n "${PROGRAM_LIST:-}" ] && ! head -1 "$PROGRAM_LIST" | grep -qx '# starlet program list 1'; then
    echo "PROGRAM_LIST is not a program list: $PROGRAM_LIST" >&2
    exit 1
fi
root=$(cd "$(dirname "$0")/.." && pwd)
build=$(cd "$1" && pwd)
mkdir -p "$2"
out=$(cd "$2" && pwd)
if grep -q '^TWW_DEV_TOOLS:BOOL=ON' "$build/CMakeCache.txt"; then
    echo "$build has TWW_DEV_TOOLS on: development hooks never ship" >&2
    exit 1
fi
strip=$(sed -n 's/^CMAKE_STRIP:FILEPATH=//p' "$build/CMakeCache.txt")
if grep -q '^TWW_PROFILE_GENERATE:BOOL=ON' "$build/CMakeCache.txt"; then
    echo "$build is an instrumented build: it never ships" >&2
    exit 1
fi
zip_name=windwaker.zip
grep -q '^TWW_PROFILE_USE:FILEPATH=.' "$build/CMakeCache.txt" || zip_name=windwaker-no-pgo.zip
port="$out/windwaker"

for binary in windwaker windwaker-setup; do
    [ -f "$build/$binary" ] || { echo "missing $build/$binary; build the windwaker and windwaker-setup targets" >&2; exit 1; }
done
# The catalogue images are device captures of the game, kept out of the repository.
for image in screenshot.jpg cover.jpg; do
    [ -f "$root/packaging/ports/windwaker/$image" ] || { echo "missing packaging/ports/windwaker/$image (640x480 JPEG from a device capture)" >&2; exit 1; }
done

rm -rf "${port:?}" "${out:?}/windwaker.zip" "${out:?}/windwaker-no-pgo.zip"
cp -R "$root/packaging/ports/windwaker" "$port"
# PortMaster ships scripts without the executable bit; the launcher sets it at run time.
chmod 644 "$port/The Wind Waker.sh" "$port/windwaker/windwaker-prepare"
# The symbol table stays: crash reports in log.txt name the functions.
"$strip" --strip-debug -o "$port/windwaker/windwaker.aarch64" "$build/windwaker"
"$strip" -o "$port/windwaker/windwaker-setup" "$build/windwaker-setup"
cp "$root/tools/assets/GZLE01-gamedata.sha1" "$port/windwaker/windwaker-gamedata.sha1"
# The version and commit the game prints, so a log names the package even when the game never ran.
sed -n 's/^extern const char tww_port_version\[\] = "\(.*\)";$/\1/p' "$build/tww_version.cpp" > "$port/windwaker/VERSION"
[ -s "$port/windwaker/VERSION" ] || { echo "no version in $build/tww_version.cpp" >&2; exit 1; }
[ -z "${PROGRAM_LIST:-}" ] || cp "$PROGRAM_LIST" "$port/windwaker/programs.list"
# .gitignore excludes gamefiles/, so the folder and its note come from here.
mkdir "$port/windwaker/gamefiles" "$port/windwaker/licenses"
cp "$root/tools/assets/gamefiles-README.txt" "$port/windwaker/gamefiles/README.txt"
cp "$root/LICENSE" "$port/windwaker/licenses/LICENSE.windwaker.txt"
cp "$root/third_party/tww/LICENSE" "$port/windwaker/licenses/LICENSE.tww-decompilation.txt"
cp "$root/third_party/switchwaker/LICENSE" "$port/windwaker/licenses/LICENSE.switchwaker.txt"
cp "$root/third_party/sbc-port-overlay/LICENSE" "$port/windwaker/licenses/LICENSE.sbc-port-overlay.txt"
cp "$root/third_party/kenney-input-prompts/License.txt" "$port/windwaker/licenses/LICENSE.kenney-input-prompts.txt"
starlet=$(sed -n 's/^TWW_STARLET_DIR:PATH=//p' "$build/CMakeCache.txt")
[ -f "$starlet/LICENSE" ] || { echo "no Starlet LICENSE in $starlet" >&2; exit 1; }
cp "$starlet/LICENSE" "$port/windwaker/licenses/LICENSE.starlet.txt"
cp "$starlet/third_party/zstd/LICENSE" "$port/windwaker/licenses/LICENSE.zstd.txt"

# PortMaster's release zips keep the launcher at the root and move the catalogue
# files into the port folder, with the README renamed after the port.
stage=$(mktemp -d)
trap 'rm -rf "${stage:?}"' EXIT
cp "$port/The Wind Waker.sh" "$stage/"
cp -R "$port/windwaker" "$stage/windwaker"
cp "$port/port.json" "$port/gameinfo.xml" "$port/screenshot.jpg" "$port/cover.jpg" "$stage/windwaker/"
cp "$port/README.md" "$stage/windwaker/windwaker.md"
(cd "$stage" && COPYFILE_DISABLE=1 zip -qrX9 "$out/$zip_name" "The Wind Waker.sh" windwaker)
echo "$port"
echo "$out/$zip_name"
