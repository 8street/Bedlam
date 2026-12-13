#!/bin/bash

# Builds and runs the unit/integration tests. The test binary needs neither the
# ASM sources nor the original game files: every fixture is generated in code.
# It links only the CPP_sources files under test plus the tests directory and
# uses the same 32 bit clang toolchain as compile.sh.

rm -f bedlam_tests

mkdir -p o_tests
cd o_tests || exit 1
rm -rf -- *

echo
echo ============= compile tests =============
clang++ -m32 -c -DSDL_MAIN_HANDLED -I ../../CPP_sources -std=c++17 \
    $(pkg-config --cflags SDL2_mixer sdl2) \
    ../../CPP_sources/bin_file.cpp \
    ../../CPP_sources/bedlam_draw.cpp \
    ../../CPP_sources/helper_draw.cpp \
    ../../CPP_sources/file.cpp \
    ../../CPP_sources/helper.cpp \
    ../../CPP_sources/render_position.cpp \
    ../../CPP_sources/resolutions.cpp \
    ../../CPP_sources/save.cpp \
    ../../CPP_sources/wav.cpp \
    ../../tests/main.cpp \
    ../../tests/engine_stubs.cpp \
    ../../tests/test_bin_file.cpp \
    ../../tests/test_bedlam_draw.cpp \
    ../../tests/test_file.cpp \
    ../../tests/test_helper.cpp \
    ../../tests/test_render_position.cpp \
    ../../tests/test_resolutions.cpp \
    ../../tests/test_save.cpp \
    ../../tests/test_wav.cpp || exit 1

cd ..

echo
echo ============= link tests =============
clang++ -m32 o_tests/*.o -o bedlam_tests -lstdc++fs \
    $(pkg-config --libs SDL2_mixer sdl2) || exit 1

chmod 755 bedlam_tests

echo
echo ============= run tests =============
./bedlam_tests