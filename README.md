# Vagabond Synth OSC2x
Built using the JUCE framework and the Maximilian sound library.

A two-layer polyphonic synth: each layer has its own oscillator (sine, saw,
square, or one of three combo waves), filter (low/high/band pass) and volume,
and both share one ADSR envelope.

## Building

You need CMake 3.22+ and a C++17 compiler (Xcode or the Command Line Tools on
macOS, Visual Studio 2022 on Windows). JUCE 9 and Maximilian are downloaded
automatically during configure, so there's no Projucer step and nothing to
copy into the source folder.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The plugins end up in `build/VagabondSynthOSC2x_artefacts/Release/`:

- `VST3/Vagabond Synth OSC2x.vst3`
- `AU/Vagabond Synth OSC2x.component` (macOS)
- `Standalone/Vagabond Synth OSC2x.app` (or `.exe`)

To install, copy the VST3 to `~/Library/Audio/Plug-Ins/VST3` (macOS) or
`C:\Program Files\Common Files\VST3` (Windows), and the AU to
`~/Library/Audio/Plug-Ins/Components`.

To use a JUCE checkout you already have instead of downloading one:

```bash
cmake -B build -DJUCE_DIR=/path/to/JUCE
```
