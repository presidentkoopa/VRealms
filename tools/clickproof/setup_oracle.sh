#!/bin/bash
# tools/clickproof/setup_oracle.sh -- build the ORIGINAL (ROTH.C, headless) that tools/clickproof/run.sh diffs the
# port against, from nothing but this repo and the owner's retail install. Run it in any fresh Linux session; it
# is safe to re-run (each step checks what is already there).
#
#   tools/clickproof/setup_oracle.sh            build (or verify) the oracle, check the install, smoke-test it
#
# What it does, in order:
#   (Do not move the built tree: the binary carries its SDL library's absolute path. Build where it will live.)
#   1. the toolchain: gcc-multilib (32-bit), cmake, make, git, pkg-config (apt-get, only what is missing);
#   2. the source: reference/ROTH.C at the commit THIS repo pins (git submodule), exported with `git archive`
#      into $ORACLE (no stray files), its commit written to $ORACLE/PINNED -- run.sh refuses to compare against
#      an oracle whose PINNED is not the repo's pin;
#   3. 32-bit SDL3 with ROTH.C's own pinned builder (tools/build_sdl3_i386.sh, release-3.4.12) plus one flag,
#      SDL_UNIX_CONSOLE_BUILD=ON: a cloud session has no X11, and the headless oracle never opens a window;
#   4. `make roth`;
#   5. the retail install at $ROTH_INSTALL: every file run.sh links, listed with its path on the owner's PC when
#      missing (they are copied up through the device bridge, D:\SteamLibrary\steamapps\Common\Realms of the
#      Haunting\...), exit 2 until they are all there;
#   6. a smoke run: a new game in the oracle through the probe, which must reach gameplay (Adam's four starting
#      items given) and read the view's sine table (peak 16384).
#
# Env: ORACLE (default $HOME/oracle_build/rothc), ROTH_INSTALL (default /mnt/user-data/uploads/Realms of the
#      Haunting). Nothing it builds or copies goes into this repo: the binary and the retail data never get
#      committed.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../.." && pwd)
ORACLE=${ORACLE:-$HOME/oracle_build/rothc}
INST=${ROTH_INSTALL:-"/mnt/user-data/uploads/Realms of the Haunting"}
say() { printf '[setup_oracle] %s\n' "$*"; }
die() { printf '[setup_oracle] FAILED: %s\n' "$*" >&2; exit 1; }

# 1. toolchain
need=()
command -v cmake >/dev/null || need+=(cmake)
command -v make >/dev/null || need+=(make)
command -v git >/dev/null || need+=(git)
command -v pkg-config >/dev/null || need+=(pkg-config)
echo 'int main(void){return 0;}' > /tmp/m32probe.c
gcc -m32 -o /tmp/m32probe /tmp/m32probe.c 2>/dev/null || need+=(gcc-multilib)
if [ ${#need[@]} -gt 0 ]; then
	say "installing: ${need[*]}"
	SUDO=; [ "$(id -u)" -ne 0 ] && SUDO=sudo
	$SUDO apt-get update -qq && $SUDO apt-get install -y -qq "${need[@]}" >/dev/null || die "apt-get install ${need[*]}"
fi

# 2. source at the pinned commit
git -C "$REPO" submodule update --init reference/ROTH.C >/dev/null
PIN=$(git -C "$REPO" ls-tree HEAD reference/ROTH.C | awk '{print $3}')
HAVE=$(git -C "$REPO/reference/ROTH.C" rev-parse HEAD)
[ "$PIN" = "$HAVE" ] || die "reference/ROTH.C is checked out at $HAVE, the repo pins $PIN (git submodule update)"
# Built means: from the pinned commit AND loadable where it stands (the binary's SDL path is absolute, so a moved
# or half-deleted tree is rebuilt, never trusted).
if [ -f "$ORACLE/PINNED" ] && [ "$(cat "$ORACLE/PINNED")" = "$PIN" ] && [ -x "$ORACLE/roth_c/roth" ] \
   && ! ldd "$ORACLE/roth_c/roth" 2>&1 | grep -q 'not found'; then
	say "oracle already built from ROTH.C $PIN"
else
	say "exporting ROTH.C $PIN into $ORACLE"
	rm -rf "$ORACLE"; mkdir -p "$ORACLE"
	git -C "$REPO/reference/ROTH.C" archive "$PIN" | tar -x -C "$ORACLE"

	# 3. 32-bit SDL3 (ROTH.C's pinned builder, console build: no X11 here)
	sed -i 's/-DSDL_DISABLE_INSTALL_DOCS=ON$/-DSDL_DISABLE_INSTALL_DOCS=ON -DSDL_UNIX_CONSOLE_BUILD=ON/' "$ORACLE/tools/build_sdl3_i386.sh"
	grep -q 'SDL_UNIX_CONSOLE_BUILD=ON' "$ORACLE/tools/build_sdl3_i386.sh" || die "could not add the console flag to build_sdl3_i386.sh (its cmake line changed?)"
	say "building 32-bit SDL3"
	(cd "$ORACLE" && bash tools/build_sdl3_i386.sh >"$ORACLE/sdl3-build.log" 2>&1) || die "SDL3 build, see $ORACLE/sdl3-build.log"

	# 4. the engine
	say "building roth"
	(cd "$ORACLE/roth_c" && make -j"$(nproc)" roth >"$ORACLE/roth-build.log" 2>&1) || die "make roth, see $ORACLE/roth-build.log"
	echo "$PIN" > "$ORACLE/PINNED"
fi
[ -x "$ORACLE/roth_c/roth" ] || die "no binary at $ORACLE/roth_c/roth"
! ldd "$ORACLE/roth_c/roth" 2>&1 | grep -q 'not found' || die "the binary cannot load its libraries: $(ldd "$ORACLE/roth_c/roth" 2>&1 | grep 'not found')"
[ -f "$ORACLE/sdk/include/roth_sdk.h" ] || die "no SDK at $ORACLE/sdk/include"

# 5. the retail install: everything run.sh links
missing=()
for f in ROTH/ROTH.INI ROTH/ROTH.RES ROTH/CONFIG.INI ROTH/DBASE100.DAT ROTH/DBASE200.DAT ROTH/DBASE400.DAT \
         ROTH/DATA/BACKDROP.RAW ROTH/DATA/FXSCRIPT.SFX ROTH/DATA/ICONS.ALL \
         DATA/DBASE300.DAT DATA/DBASE500.DAT DATA/DATA/FILELIST.TXT DATA/DATA/FX22.SFX; do
	[ -s "$INST/$f" ] || missing+=("$f")
done
# every map and pack the install has (the oracle loads whichever a chapter needs)
for f in ABAGATE2 AELF ANUBIS AQUA1 AQUA2 CAVERNS CAVERNS2 CAVERNS3 CHURCH1 DOMINION DOPPLE ELOHIM1 GNARL1 GRAVE \
         LRINTH LRINTH1 MAS3 MAS4 MAS6 MAS7 MAUSO1EA MAUSO1EB MAZE OPTEMP1 RAQUIA1 RAQUIA2 RAQUIA3 RAQUIA4 RAQUIA5 \
         SALVAT SOULST2 SOULST3 STUDY1 STUDY2 STUDY3 STUDY4 TEMPLE1 TGATE1F TGATE1G TGATE1H TGATE1I TOWER1 VICAR VICAR1; do
	[ -s "$INST/ROTH/M/$f.RAW" ] || missing+=("ROTH/M/$f.RAW")
done
for f in ADEMO DEMO DEMO1 DEMO2 DEMO3 DEMO4; do [ -s "$INST/ROTH/M/$f.DAS" ] || missing+=("ROTH/M/$f.DAS"); done
if [ ${#missing[@]} -gt 0 ]; then
	say "the retail install is incomplete at $INST: ${#missing[@]} file(s) missing. Copy them up from the owner's PC"
	say "(device bridge, stage these paths; they land under $INST/):"
	for f in "${missing[@]}"; do printf '  D:\\SteamLibrary\\steamapps\\Common\\Realms of the Haunting\\%s\n' "${f//\//\\}"; done
	exit 2
fi

# 6. smoke: a new game, through the probe
W=$(mktemp -d)
G=$W/game
mkdir -p "$G/mods/clickprobe" "$G/DATA" "$G/M"
for f in ROTH.INI ROTH.RES DBASE100.DAT DBASE200.DAT DBASE400.DAT; do ln -sf "$INST/ROTH/$f" "$G/$f"; done
for f in DBASE300.DAT DBASE500.DAT; do ln -sf "$INST/DATA/$f" "$G/$f"; done
for f in "$INST"/ROTH/DATA/*; do ln -sf "$f" "$G/DATA/"; done
for f in FILELIST.TXT FX22.SFX; do ln -sf "$INST/DATA/DATA/$f" "$G/DATA/$f"; done
for f in "$INST"/ROTH/M/*; do ln -sf "$f" "$G/M/"; done
sed -e 's/^SourcePath=.*/SourcePath=./I' -e 's/^DestinationPath=.*/DestinationPath=./I' "$INST/ROTH/CONFIG.INI" > "$G/CONFIG.INI"
gcc -m32 -shared -fPIC -std=gnu11 -O1 -I"$ORACLE/sdk/include" -o "$G/mods/clickprobe/plugin.so" "$HERE/clickprobe.c"
printf '5 quit\n' > "$W/script.txt"
( cd "$G" && CLICK_SCRIPT="$W/script.txt" CLICK_OUT="$W/probe.log" timeout 200 "$ORACLE/roth_c/roth" --game-dir . --headless >"$W/roth.log" 2>&1 ) || true
grep -q '^END$' "$W/probe.log" || die "the oracle did not reach gameplay: $W/probe.log, $W/roth.log"
for id in 68 1 15 16; do grep -q "give_item -> $id\$" "$W/probe.log" || die "new game did not give item $id: $W/probe.log"; done
grep -q '^SINE peak 16384' "$W/probe.log" || die "the probe did not read the sine table: $W/probe.log"
rm -rf "$W"
say "ready: ROTH.C $PIN at $ORACLE/roth_c/roth, install complete, new game reaches gameplay"
