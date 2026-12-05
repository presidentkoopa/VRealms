#!/bin/sh
# tools/doors_test/run.sh -- the original's door subsystem against roth_doors (VR_DESIGN.md §18 step 1).
#
# ROTH.C's doors.c is compiled WHOLE and unchanged, with the five callees it reaches outside itself cut out of
# their own files here at build time (rotate_quad, restart_door_open_sound, scan_portal_walls_near_query,
# point_to_wall_distance_sq, point_segment_distance_sq), 32-bit (the original stores pointers into its records),
# beside src/roth/roth_doors.cpp, and both are driven through the same seeded operations on real retail maps
# (test_doors.cpp says what is compared).
#
#   tools/doors_test/run.sh [ops-per-map] [map.RAW ...]     default: 20000 ops on every map in the install
#   ROTHC_SRC     ROTH.C's engine sources (default: the pinned submodule)
#   ROTH_INSTALL  the retail install (default /mnt/user-data/uploads/Realms of the Haunting)
set -e
cd "$(dirname "$0")/../.."
SRC=${ROTHC_SRC:-reference/ROTH.C/roth_c/src/engine}
INST=${ROTH_INSTALL:-"/mnt/user-data/uploads/Realms of the Haunting"}
OUT=${TMPDIR:-/tmp}/doors_test
mkdir -p "$OUT"
[ -f "$SRC/doors.c" ] || { echo "no ROTH.C under $SRC (git submodule update --init reference/ROTH.C)"; exit 2; }
cut_fn() { # file, the function's first line, output
	{ echo '#include "common.h"'; echo "/* cut from $1 by tools/doors_test/run.sh */"
	  awk -v head="$2" 'index($0, head) == 1 {f=1} f{print} f&&/^}/{exit}' "$1"; } > "$3"
	n=$(wc -l < "$3"); [ "$n" -gt 8 ] || { echo "could not cut '$2' out of $1 ($n lines)"; exit 2; }
}
cut_fn "$SRC/renderer.c" 'uint32_t rotate_quad(uint32_t eax, uint8_t *edi)' "$OUT/orig_rotate_quad.c"
cut_fn "$SRC/audio.c" 'void restart_door_open_sound(uint32_t door)' "$OUT/orig_restart_sound.c"
cut_fn "$SRC/collision_physics.c" 'int scan_portal_walls_near_query(uint32_t eax_sector, uint16_t dx)' "$OUT/orig_scan_portal.c"
cut_fn "$SRC/raw_commands.c" 'uint32_t point_to_wall_distance_sq(uint32_t rec, uint16_t radius)' "$OUT/orig_point_wall.c"
cut_fn "$SRC/raw_commands.c" 'uint32_t point_segment_distance_sq(uint16_t radius, uint32_t a, uint32_t b, uint32_t point)' "$OUT/orig_point_seg.c"
C="gcc -m32 -std=gnu11 -O1 -w -Itools/doors_test -c"
# compiled from a copy: `#include "common.h"` looks beside the source first, and ROTH.C's own common.h is there
cp "$SRC/doors.c" "$OUT/orig_doors.c"
$C "$OUT/orig_doors.c" -o "$OUT/orig_doors.o"
for f in rotate_quad restart_sound scan_portal point_wall point_seg; do $C "$OUT/orig_$f.c" -o "$OUT/orig_$f.o"; done
$C tools/doors_test/env.c -o "$OUT/env.o"
R=src/roth
g++ -m32 -std=c++17 -O1 -g -Wall -Wextra -I$R -o "$OUT/test_doors" tools/doors_test/test_doors.cpp \
	$R/roth_doors.cpp $R/roth_playermove.cpp $R/roth_actors.cpp $R/roth_actor_*.cpp $R/roth_raw.cpp $R/roth_dbase100.cpp \
	$R/roth_das.cpp $R/roth_palette.cpp $R/roth_cmdcore.cpp $R/roth_commands.cpp $R/roth_install.cpp \
	"$OUT"/orig_*.o "$OUT/env.o"
OPS=20000
case "$1" in ''|*[!0-9]*) ;; *) OPS=$1; shift ;; esac
if [ $# -gt 0 ]; then "$OUT/test_doors" "$OPS" "$@"; else "$OUT/test_doors" "$OPS" "$INST"/ROTH/M/*.RAW; fi
