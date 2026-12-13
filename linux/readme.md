# Linux compile

You can download binary file from CI artefacts. Dependencies for run: SDL2 i686, SDL_mixer i686.

### Dependencies for compilation

You need:

1. Clang compiler

```bash
sudo apt update
sudo apt install clang
```

2. Compiler tools

```bash
sudo apt install cmake
sudo apt install pkg-config
```

3. Some cross platform libs

```bash
sudo apt install libc6-dev-i386
sudo apt install gcc-multilib
sudo apt install g++-multilib
```

4. Install assembly compiler JWasm that understands masm syntax

```bash
git clone https://github.com/JWasm/JWasm.git 
cd JWasm 
cmake -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_C_STANDARD=17 . 
make
sudo cp jwasm /usr/local/bin 
```

5. Install x86 lib SDL2 not lower than version SDL 2.0.12. You may compile it yourself

```bash
git clone https://github.com/libsdl-org/SDL.git -b SDL2
cd SDL
mkdir build
cd build
../configure --host=i686-pc-linux-gnu CFLAGS=-m32 CXXFLAGS=-m32 LDFLAGS=-m32
make
sudo make install
```

6. Install x86 lib SDL2_mixer. You may compile it yourself

```bash
git clone https://github.com/libsdl-org/SDL_mixer.git -b SDL2
cd SDL_mixer
mkdir build
cd build
../configure --host=i686-pc-linux-gnu CFLAGS=-m32 CXXFLAGS=-m32 LDFLAGS=-m32
make
sudo make install
```

### Compile

To compile run build script from Bedlam/linux folder 

```bash
git clone https://github.com/8street/Bedlam.git
cd Bedlam/linux
chmod +x compile.sh
./compile.sh
```

### Tests

To build and run the test suite (no original game files required):

```bash
cd Bedlam/linux
chmod +x run_tests.sh
./run_tests.sh
```

The script uses the same 32 bit clang toolchain as compile.sh, compiles only the CPP_sources files under test plus the tests/ folder, links the result to bedlam_tests and runs it. The exit code is non-zero when an assertion fails.
