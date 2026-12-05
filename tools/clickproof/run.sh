#!/bin/bash
# tools/clickproof/run.sh <port log> -- the original's side of the click proof (VR_DESIGN.md §18 step 0).
#
# 1. make_script.py turns the port's run of tools/claude_bridge/cfg/click_proof.cfg (its log, from the
#    owner's PC) into the click probe's script: the same poses in the original's terms, the same clicks,
#    the same dumps, at the same tics.
# 2. clickprobe.c is built against the ROTH.C SDK and run in the ORIGINAL (ROTH.C, headless) on a new game.
# 3. compare.py compares the port's roth_proof_dump lines with the original's, label by label, and the pose of
#    every click; scancompare.py the roth_scan sweeps (tools/claude_bridge/cfg/scan_proof.cfg), cell by cell;
#    doorcompare.py the door pool tic by tic (door_proof.cfg, roth_door_trace).
#
# Env: ORACLE (setup_oracle.sh's build, default $HOME/oracle_build/rothc), ROTHC / ROTHC_SDK (its binary and
#      sdk/include, by default inside ORACLE), ROTH_INSTALL (the retail install, holding ROTH/ and DATA/),
#      CLICK_WORK (scratch, default /tmp/clickproof; nothing is written into the repo).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
PORTLOG=$(realpath "${1:?usage: run.sh <port log>}")
ORACLE=${ORACLE:-$HOME/oracle_build/rothc}
ROTHC=${ROTHC:-$ORACLE/roth_c/roth}
SDK=${ROTHC_SDK:-$ORACLE/sdk/include}
# NO DRIFT: the oracle must be built from the ROTH.C commit this repo pins (setup_oracle.sh writes it to PINNED).
REPO=$(cd "$HERE/../.." && pwd)
PIN=$(git -C "$REPO" ls-tree HEAD reference/ROTH.C | awk '{print $3}')
if [ ! -f "$ORACLE/PINNED" ] || [ "$(cat "$ORACLE/PINNED")" != "$PIN" ]; then
	echo "the oracle at $ORACLE is not built from the pinned ROTH.C $PIN: run tools/clickproof/setup_oracle.sh"; exit 3
fi
INST=${ROTH_INSTALL:-"/mnt/user-data/uploads/Realms of the Haunting"}
WORK=${CLICK_WORK:-/tmp/clickproof}
G=$WORK/game
rm -rf "$G"; mkdir -p "$G/mods/clickprobe" "$G/DATA" "$G/M"
for f in ROTH.INI ROTH.RES DBASE100.DAT DBASE200.DAT DBASE400.DAT; do ln -sf "$INST/ROTH/$f" "$G/$f"; done
for f in DBASE300.DAT DBASE500.DAT; do ln -sf "$INST/DATA/$f" "$G/$f"; done   # DBASE500: speech, opened by prime_voice_clip
for f in "$INST"/ROTH/DATA/*; do ln -sf "$f" "$G/DATA/"; done
for f in FILELIST.TXT FX22.SFX; do [ -e "$INST/DATA/DATA/$f" ] && ln -sf "$INST/DATA/DATA/$f" "$G/DATA/$f"; done
for f in "$INST"/ROTH/M/*; do ln -sf "$f" "$G/M/"; done
sed -e 's/^SourcePath=.*/SourcePath=./I' -e 's/^DestinationPath=.*/DestinationPath=./I' "$INST/ROTH/CONFIG.INI" > "$G/CONFIG.INI"
gcc -m32 -shared -fPIC -std=gnu11 -O1 -Wall -Wextra -I"$SDK" -o "$G/mods/clickprobe/plugin.so" "$HERE/clickprobe.c"
python3 "$HERE/make_script.py" "$PORTLOG" "$WORK/script.txt"
# Only this run's output may be compared: a stale original.log from an earlier run would pass a dead oracle.
rm -f "$WORK/original.log" "$WORK/rothc.log"
ldd "$ROTHC" 2>&1 | grep -q 'not found' && { echo "the oracle cannot load its libraries ($ROTHC): run tools/clickproof/setup_oracle.sh"; exit 3; }
( cd "$G" && CLICK_SCRIPT="$WORK/script.txt" CLICK_OUT="$WORK/original.log" timeout ${CLICK_TIMEOUT:-300} "$ROTHC" --game-dir . --headless > "$WORK/rothc.log" 2>&1 ) || true
grep -q '^END$' "$WORK/original.log" || { echo "the original did not finish the script: $WORK/original.log, $WORK/rothc.log"; tail -5 "$WORK/rothc.log"; exit 1; }
rc=0
python3 "$HERE/compare.py" "$PORTLOG" "$WORK/original.log" || rc=1
if grep -q ' scan ' "$WORK/script.txt"; then python3 "$HERE/scancompare.py" "$PORTLOG" "$WORK/original.log" || rc=1; fi
if grep -q 'DOORT ' "$PORTLOG"; then python3 "$HERE/doorcompare.py" "$PORTLOG" "$WORK/original.log" || rc=1; fi
exit $rc
