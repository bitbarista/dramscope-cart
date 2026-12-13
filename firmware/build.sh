#!/bin/sh
# Build the cartridge firmware: firmware/build/dramscope_cart.uf2
#
# The ROM it serves is the public DRAMscope release named in dramscope.pin,
# plus firmware/patches/*.patch in name order:
#   1. export that tag from the public repo -- never its working tree or build/
#   2. apply the patches
#   3. build DRAMscope with its own build.sh
#   4. no patches: the image must be byte-identical to the published release.
#      Patches: the public test suite must pass on the patched build (about
#      ten minutes, so the pass is remembered per tag + patch set)
#   5. build the firmware around it, with the tag, patches and image checksums
#      in the binary info (`picotool info -a`)
set -e
cd "$(dirname "$0")"
. ./dramscope.pin
PUB=${DRAMSCOPE_REPO:-$HOME/Projects/dramscope}
SRC=build/dramscope-src

# --- 1. the pinned release, and nothing else
git -C "$PUB" rev-parse -q --verify "refs/tags/$DRAMSCOPE_TAG^{commit}" >/dev/null || {
  echo "  *** $PUB has no tag $DRAMSCOPE_TAG (dramscope.pin)"; exit 1; }
rm -rf "$SRC"
mkdir -p "$SRC"
git -C "$PUB" archive "$DRAMSCOPE_TAG" | tar -x -C "$SRC"

# --- 2. the patches
# ⚠ patch(1), not git apply: $SRC is inside THIS repo's working tree, and git
# apply run there resolves paths against the cartridge repo, not the export.
patches=$(ls patches/*.patch 2>/dev/null | sort || true)
names=""
for p in $patches; do
  patch -p1 --forward --batch --quiet -d "$SRC" < "$p" || {
    echo "  *** $p does not apply to $DRAMSCOPE_TAG"; exit 1; }
  names="$names $(basename "$p" .patch)"
done
names=${names# }

# --- 3. build DRAMscope
(cd "$SRC" && bash build.sh) > build/dramscope-build.log 2>&1 || {
  echo "  *** DRAMscope build failed -- build/dramscope-build.log"; exit 1; }
md5() { md5sum "$1" | cut -d' ' -f1; }
roml=$(md5 "$SRC/build/dramscope_roml.bin")
romh=$(md5 "$SRC/build/dramscope_romh.bin")
crt=$(md5 "$SRC/build/dramscope.crt")

# --- 4. prove it
if [ -z "$patches" ]; then
  # ⚠ "The same as the public one" is measured, not assumed.
  if [ "$roml$romh$crt" != "$ROML_MD5$ROMH_MD5$CRT_MD5" ]; then
    echo "  *** $DRAMSCOPE_TAG built from the tag is NOT the published release:"
    echo "      roml $roml (want $ROML_MD5)"
    echo "      romh $romh (want $ROMH_MD5)"
    echo "      crt  $crt (want $CRT_MD5)"
    exit 1
  fi
  echo "  DRAMscope $DRAMSCOPE_TAG, unpatched: byte-identical to the published release"
else
  key=$( (echo "$DRAMSCOPE_TAG"; cat $patches) | md5sum | cut -d' ' -f1)
  stamp=build/tested-$key
  if [ -f "$stamp" ]; then
    echo "  DRAMscope $DRAMSCOPE_TAG + $names: public suite passed before ($key)"
  else
    echo "  DRAMscope $DRAMSCOPE_TAG + $names: running the public test suite (about 10 min)"
    # ⚠ The screenshot check compares docs/img against the crt it is given;
    # a patched crt is a different binary, so render this one's first.
    (cd "$SRC" && python3 tools/make-screenshots.py && bash test/run.sh) \
      > build/dramscope-test.log 2>&1 || {
      echo "  *** the public suite FAILS on the patched build -- build/dramscope-test.log"
      exit 1; }
    : > "$stamp"
    echo "  public suite passed"
  fi
fi

# --- 5. the firmware
export PICO_SDK_PATH=${PICO_SDK_PATH:-$HOME/tools/pico-sdk}
export PICO_TOOLCHAIN_PATH=${PICO_TOOLCHAIN_PATH:-$HOME/tools/arm-gnu-toolchain-14.2.rel1-x86_64-arm-none-eabi}
export PATH="$PICO_TOOLCHAIN_PATH/bin:$PATH"
desc="DRAMscope $DRAMSCOPE_TAG, patches: ${names:-none}, roml $roml romh $romh"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DDRAMSCOPE_BUILD="$(pwd)/$SRC/build" -DDRAMSCOPE_DESC="$desc" >/dev/null
cmake --build build -j"$(nproc)"
ls -la build/dramscope_cart.uf2
echo "  serves: $desc"
