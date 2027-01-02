# Longlight

A synth for large atmospheric pads, and the counterpart to Lowlife. VST3 and Audio Unit, and it runs inside Crate.

Two of thirty materials at a time, and the sound morphs from one to the other by moving the spectrum itself (Source/Spectrum.h), along a path you draw. Air, a filter, tape, ensemble, tuned resonance, echo and a hall that can shimmer or freeze.

- `Source/Engine.h`, `Spectrum.h`, `Dsp.h`: the sound, no framework
- `Source/Ui.h`: the window, drawn through a small canvas so the plug-in and the browser share it
- `Presets/bank.py`: the sounds. `python3 Presets/gen.py` writes `Source/Presets.h`
- `Web/`, `pack-web.py`: the browser build that Crate loads
- `cmake -B build -DLONGLIGHT_TESTS=ON && cmake --build build --target LonglightTests`
