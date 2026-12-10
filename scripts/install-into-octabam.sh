#!/usr/bin/env bash
# Copy DIGISLICE's module, its patches to octabam and its remix into an octabam checkout.
#   scripts/install-into-octabam.sh /path/to/octabam
set -euo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
ob="${1:?usage: $0 /path/to/octabam}"
[ -f "$ob/tools/build/build_bus.py" ] || { echo "$ob is not an octabam checkout" >&2; exit 1; }
apply() {  # patch: applied once; a clash is reported, not forced
    if git -C "$ob" apply --check "$here/octabam/patches/$1.patch" 2>/dev/null; then
        git -C "$ob" apply "$here/octabam/patches/$1.patch" && echo "  patched: $1"
    else
        echo "  [!] $1.patch does not apply to this octabam checkout (made for octabam ad1523f2)" >&2; exit 1
    fi
}
mkdir -p "$ob/modules/slice" "$ob/remixes/digislice-alone"
cp -R "$here/octabam/modules/slice/." "$ob/modules/slice/"
cp "$here/octabam/remixes/digislice-alone/"* "$ob/remixes/digislice-alone/"
# MACHINES: double-tapping a DIGISLICE track opens straight on its sample list; mc_first_signed sets AMP HOLD
grep -q mc_first_signed "$ob/modules/machines/machines.c" || apply machines-chooser-pick
# DIGISLICE (module key SLICER) is a MACHINES client: its row in octabam's CLIENTS table (added once)
python3 - "$ob/modules/machines/manifest.py" <<'PY'
import re, sys
p = sys.argv[1]; s = open(p).read()
row = '    ("SLICER", "sl", b"SL\\x01", "DIGISLICE", FLEX, True, ("page", "tick")),\n'
s2 = re.sub(r'    \("SLICER?", "sl",[^\n]*\n', '', s)
i = s2.index("CLIENTS = (\n") + len("CLIENTS = (\n")
s2 = s2[:i] + row + s2[i:]
if s2 != s:
    open(p, "w").write(s2)
PY
echo "DIGISLICE installed. Build: (cd \"$ob\" && make image REMIX=digislice-alone BUILD=1 VERSION=DSLICE1)"
