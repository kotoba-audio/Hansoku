# Hansoku

Half-speed effect plugin by Kotoba Audio (VST3, AU, Standalone). It slows any audio down to half
speed (also 1.5x and 4x), locked to the host tempo, with loop length, band split, fades and a
dry/wet mix.

## Build

Requires CMake 3.25+ and a C++20 compiler. JUCE 8.0.15 is fetched by CMake.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
ctest --test-dir build
```

Plugins are written to `build/Hansoku_artefacts/Release/`.

## UI preview without a host

```bash
./build/tests/HansokuSnapshot_artefacts/Release/HansokuSnapshot ui.png 2
```

## Fonts

Outfit and a subset of Noto Sans JP, SIL OFL 1.1 (licences in `resources/fonts`).
