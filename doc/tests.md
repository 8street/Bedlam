# Tests

The repository contains a small self-contained test suite (no third-party framework) in the tests/ folder. It builds the pure C++ parts of the engine (helper functions, resolutions, render positions, WAV loading, RLE/raw image drawing, File/save/BIN file formats) and runs them against fixtures generated at runtime, so no original game files are needed. The suite links tests/engine_stubs.cpp, a link-only TU that defines the assembly-owned globals and the SDL window/event/timer symbols referenced by bedlam_draw.cpp; the tests never call those functions.

### Windows

1. Open solution vs2019/Bedlam.sln in Visual Studio 2022
2. Build the BedlamTests project (x86 platform, Debug or Release)
3. Run vs2019/<Configuration>/BedlamTests.exe. SDL2.dll must be next to it; copy it from your original Bedlam folder or from the SDL2 release. SDL2_mixer.dll is not needed: the tested code does not call mixer functions. The CI job downloads SDL2 automatically.

### Linux

```bash
cd Bedlam/linux
chmod +x run_tests.sh
./run_tests.sh
```

The test binary prints one line per test case and exits with a non-zero status when an assertion fails. CI runs the suite in dedicated workflows: **WindowsTests** builds and runs BedlamTests.exe in both Debug and Release, **LinuxTests** builds and runs it via linux/run_tests.sh. The game build workflows (MSBuild, LinuxBuild) do not run the tests.