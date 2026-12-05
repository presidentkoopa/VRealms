#!/bin/sh
# tools/click_test/run.sh -- the original's click, engine-free (VR_DESIGN.md §18 step 0).
#
# Three functions of ROTH.C, each cut out of the ORIGINAL'S OWN SOURCE here, at build time, and
# compiled unchanged against logging stubs, beside this port's version of it:
#   classify_cursor_target_object   input.c     -> src/roth/roth_cursor.h  ClassifyCursorFacts
#   activate_targeted_object        input.c     -> src/roth/roth_click.h   ActivateTargetedObject
#   run_gameplay_frame              game_core.c -> src/roth/roth_click.h   RunGameplayFrame
#
#   ROTHC_SRC  ROTH.C's engine sources (default: the pinned submodule, reference/ROTH.C)
set -e
cd "$(dirname "$0")/../.."
SRC=${ROTHC_SRC:-reference/ROTH.C/roth_c/src/engine}
OUT=${TMPDIR:-/tmp}/click_test
mkdir -p "$OUT"
[ -f "$SRC/input.c" ] || { echo "no ROTH.C under $SRC (git submodule update --init reference/ROTH.C, or set ROTHC_SRC)"; exit 2; }
cut_fn() { # file, the function's first line, output
	{ echo '#include "orig_prelude.h"'; echo "/* cut from $1 by tools/click_test/run.sh */"
	  awk -v head="$2" 'index($0, head) == 1 {f=1} f{print} f&&/^}/{exit}' "$1"; } > "$3"
	n=$(wc -l < "$3"); [ "$n" -gt 20 ] || { echo "could not cut '$2' out of $1 ($n lines)"; exit 2; }
}
cut_fn "$SRC/input.c" 'int32_t classify_cursor_target_object(const regs_t *in)' "$OUT/orig_classify.c"
cut_fn "$SRC/input.c" 'int32_t activate_targeted_object(const regs_t *in)' "$OUT/orig_activate.c"
cut_fn "$SRC/game_core.c" 'void run_gameplay_frame(void)' "$OUT/orig_frame.c"
C="gcc -std=c11 -O1 -w -Itools/click_test -c"
$C "$OUT/orig_classify.c" -o "$OUT/orig_classify.o"
$C "$OUT/orig_activate.c" -o "$OUT/orig_activate.o"
$C "$OUT/orig_frame.c" -o "$OUT/orig_frame.o"
$C tools/click_test/classify_env.c -o "$OUT/classify_env.o"
$C tools/click_test/activate_env.c -o "$OUT/activate_env.o"
$C tools/click_test/frame_env.c -o "$OUT/frame_env.o"
OBJS="$OUT/orig_classify.o $OUT/orig_activate.o $OUT/orig_frame.o $OUT/classify_env.o $OUT/activate_env.o $OUT/frame_env.o"
for t in classify activate frame; do
	g++ -std=c++17 -O2 -Wall -Werror -Isrc/roth tools/click_test/test_$t.cpp $OBJS -o "$OUT/test_$t"
done
rc=0
for t in classify activate frame; do "$OUT/test_$t" || rc=1; done
exit $rc
