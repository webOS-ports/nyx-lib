#!/bin/sh
# Copyright (c) 2026 Herman van Hazendonk <github.com@herrie.org>
# SPDX-License-Identifier: Apache-2.0
#
# Build and run the tests on the build host. Needs glib-2.0 only; PmLogLib is
# stubbed.
#
# CC, CFLAGS   compiler and further flags, such as -fsanitize=address
# BUILD_DIR    where to build (a temporary directory by default)
# RUNNER       runs the tests, such as "valgrind -q"
set -e

here=$(cd "$(dirname "$0")" && pwd)
top=$(dirname "$here")
if [ -z "$BUILD_DIR" ]; then
    BUILD_DIR=$(mktemp -d)
    trap 'rm -rf "$BUILD_DIR"' EXIT
fi
build=$BUILD_DIR
mkdir -p "$build/gen" "$build/modules" "$build/modules.mock"

# configure_file()'s part
echo '#define NYX_LIBRARY_VERSION "host-test"' > "$build/gen/nyx_config.h"
version_in=$top/include/public/nyx/common/nyx_version.h.in
if [ -f "$version_in" ]; then
    mkdir -p "$build/gen/nyx/common"
    major=$(sed -n 's/^set(NYX_API_VERSION_MAJOR \([0-9]*\))/\1/p' "$top/CMakeLists.txt")
    minor=$(sed -n 's/^set(NYX_API_VERSION_MINOR \([0-9]*\))/\1/p' "$top/CMakeLists.txt")
    sed -e "s/@NYX_API_VERSION_MAJOR@/$major/" -e "s/@NYX_API_VERSION_MINOR@/$minor/" \
        "$version_in" > "$build/gen/nyx/common/nyx_version.h"
fi

cc="${CC:-cc} -std=gnu99 -g -Wall -D_GNU_SOURCE=1 ${CFLAGS:-}"
inc="-I$here/stubs -I$build/gen -I$top/include/public -I$top/include/internal
     -I$top/src/core -I$top/src/device $(pkg-config --cflags glib-2.0)"

fake() {    # directory, id, flags
    $cc $3 $inc -fPIC -shared "$here/fake_module.c" -o "$build/$1/nyxLed$2.module"
}

fake modules Main
fake modules NoOpen -DFAKE_NO_OPEN
fake modules NoClose -DFAKE_NO_CLOSE
fake modules NoMajor -DFAKE_NO_MAJOR
fake modules NoMinor -DFAKE_NO_MINOR
fake modules NoName -DFAKE_NO_NAME
fake modules NoType -DFAKE_NO_TYPE
fake modules OtherMajor -DFAKE_OTHER_MAJOR
fake modules.mock Mock
# None of these is a device for the iterator.
for name in nyxLed.module nyxLedReadme.txt libLedMain.module nyxKeysMain.module; do
    : > "$build/modules/$name"
done

$cc $inc -fPIC -shared -DNYX_MODULE_PREFIX='"nyx"' -DNYX_MODULE_SUFFIX='".module"' \
    -DNYX_MODULE_DIR="\"$build/modules\"" -DNYX_MODULE_MOCK_DIR="\"$build/modules.mock\"" \
    "$top"/src/core/*.c "$top"/src/device/*.c "$top"/src/utils/*.c \
    $(pkg-config --libs glib-2.0) -ldl -lpthread -lrt -o "$build/libnyx.so"

for t in ${TESTS:-test_device test_wrappers test_values}; do
    echo "== $t"
    $cc $inc -DNYX_MODULE_DIR="\"$build/modules\"" \
        -DNYX_MODULE_MOCK_DIR="\"$build/modules.mock\"" \
        "$here/$t.c" -L"$build" -Wl,-rpath,"$build" -lnyx \
        $(pkg-config --libs glib-2.0) -ldl -lpthread -o "$build/$t"
    ${RUNNER:-} "$build/$t" "$@"
done
