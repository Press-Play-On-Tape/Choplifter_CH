#!/bin/sh
# Plays Choplifter on this computer (not the board): an autopilot through
# every screen, saving a frame of each to scripts/host_test/shots/*.ppm (and
# .png, 2x, if python3 has Pillow).
#
#     sh scripts/host_test/run.sh              (from anywhere)
#
# inc/ stands in for the CHGame library, enough to see the layout.
set -e
cd "$(dirname "$0")"
rm -rf shots; mkdir -p shots
clang++ -std=c++17 -O1 -g -fsanitize=undefined -fno-sanitize-recover=undefined -Wno-everything \
    -Iinc -I../.. main.cpp $(find ../../src -name '*.cpp') -o choplifter_host

# The story, and four lots of random games, at the same time.
pids=""
./choplifter_host & pids="$!"
for seed in 1 2 3 4; do ./choplifter_host $seed 25 & pids="$pids $!"; done
failed=0
for p in $pids; do wait "$p" || failed=1; done
python3 -c "
import glob
from PIL import Image
for p in glob.glob('shots/*.ppm'): Image.open(p).resize((256, 256), Image.NEAREST).save(p[:-4] + '.png')
" 2>/dev/null || true
[ "$failed" = 0 ] || { echo "FAILED"; exit 1; }
