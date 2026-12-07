#!/bin/bash
#
#	Authored 2026, Phillip Stanley-Marbell.
#
#	Copyright (c) 2026, Signaloid.
#
#	Permission is hereby granted, free of charge, to any person obtaining a copy
#	of this software and associated documentation files (the "Software"), to deal
#	in the Software without restriction, including without limitation the rights
#	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
#	copies of the Software, and to permit persons to whom the Software is
#	furnished to do so, subject to the following conditions:
#
#	The above copyright notice and this permission notice shall be included in all
#	copies or substantial portions of the Software.
#
#	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
#	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
#	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
#	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
#	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
#	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
#	SOFTWARE.
#

# build-ngspice.sh
# Build libngspice.a (static archive) from the UxHw-modified ngspice source tree
# for the native build. `make local-build` runs it when the archive is missing.
# The Signaloid cloud build does not use it.
#
# Step 1 mirrors submodules/ngspice into ngspice-build/ as symlinks and copies
# the files that ngspice-uxhw-modifications/MANIFEST lists over them.
#
# Strategy: ngspice's --with-ngshared requires shared library support in libtool,
# so we build normally with --with-ngshared, then collect all object files into
# a static archive for easy linking.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NGSPICE_SRC="$SCRIPT_DIR/submodules/ngspice"
MODS_DIR="$SCRIPT_DIR/ngspice-uxhw-modifications"
BUILD_DIR="$SCRIPT_DIR/ngspice-build"
STATIC_BUILD_DIR="$BUILD_DIR/build-static"
LIBNGSPICE_A="$STATIC_BUILD_DIR/libngspice.a"

echo "[build-ngspice] Step 1: Creating the ngspice source tree (symlinks + modifications)..."
if [ ! -f "$NGSPICE_SRC/autogen.sh" ]; then
	echo "ERROR: $NGSPICE_SRC is empty. Run: git submodule update --init"
	exit 1
fi
if [ ! -f "$MODS_DIR/MANIFEST" ]; then
	echo "ERROR: No MANIFEST found in $MODS_DIR/"
	echo "Create it with lines of: modified_filename | target/path/in/ngspice"
	exit 1
fi

rm -rf "$BUILD_DIR"

# Mirror the directory structure, then symlink every file. The links are
# absolute because NGSPICE_SRC is.
find "$NGSPICE_SRC" -type d | while read -r dir; do
	mkdir -p "$BUILD_DIR/${dir#"$NGSPICE_SRC"}"
done
find "$NGSPICE_SRC" -type f | while read -r file; do
	ln -sf "$file" "$BUILD_DIR/${file#"$NGSPICE_SRC"/}"
done

# Replace the files listed in the manifest with the UxHw-modified versions.
while IFS='|' read -r mod_file target_path; do
	mod_file=$(echo "$mod_file" | xargs)
	target_path=$(echo "$target_path" | xargs)
	[ -z "$mod_file" ] && continue
	[[ "$mod_file" == \#* ]] && continue
	rm -f "$BUILD_DIR/$target_path"
	cp "$MODS_DIR/$mod_file" "$BUILD_DIR/$target_path"
	echo "Replaced: $target_path"
done < "$MODS_DIR/MANIFEST"

echo "[build-ngspice] Step 2: Running autogen.sh..."
cd "$BUILD_DIR"
./autogen.sh

echo "[build-ngspice] Step 3: Creating out-of-tree build directory..."
mkdir -p "$STATIC_BUILD_DIR"
cd "$STATIC_BUILD_DIR"

echo "[build-ngspice] Step 4: Configuring ngspice with --with-ngshared..."
../configure \
	--with-ngshared \
	--disable-xspice \
	--disable-osdi \
	--with-fftw3=no \
	--disable-openmp \
	CFLAGS="-O2"

echo "[build-ngspice] Step 5: Building..."
make -j"$(nproc 2>/dev/null || sysctl -n hw.ncpu)"

echo "[build-ngspice] Step 6: Creating static archive from object files..."
rm -f "$LIBNGSPICE_A"
find "$STATIC_BUILD_DIR/src" -name '*.o' -path '*/.libs/*' | sort | xargs ar rcs "$LIBNGSPICE_A"
ranlib "$LIBNGSPICE_A"

OBJ_COUNT=$(ar t "$LIBNGSPICE_A" | wc -l)
LIB_SIZE=$(du -h "$LIBNGSPICE_A" | cut -f1)
echo "[build-ngspice] Build successful: $LIBNGSPICE_A ($OBJ_COUNT objects, $LIB_SIZE)"
