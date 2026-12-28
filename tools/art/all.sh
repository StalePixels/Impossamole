#!/bin/sh
# Paints everything and makes the masks. Needs original/IMPOSSAM.TAP, Pillow and numpy.
set -e
cd "$(dirname "$0")/../.."
python3 tools/art/ground.py
python3 tools/art/things.py
python3 tools/art/loading.py
python3 tools/art/skies.py
for l in klondike orient amazon iceland bermuda; do
    tools/masks.py palette ${l}_ground art/${l}_ground/half1.png
done
tools/masks.py palette common art/common/93d8.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make common klondike orient amazon iceland bermuda klondike_ground orient_ground amazon_ground iceland_ground bermuda_ground loading
tools/masks.py check
