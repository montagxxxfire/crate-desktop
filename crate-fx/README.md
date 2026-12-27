# Crate FX

Every Crate effect in one plug-in (VST3 and Audio Unit): 32 effects with moving pictures and
their own presets, 277 chains, eight macros, Crate's modulators, and printing a track through
the chain. It was called Crate Bass, then Crate Dubplate, and opens projects made with either,
because the bundle ID and plug-in codes are the same.

* `engine/`: the effects, modulators and presets, in plain C++.
* `plugin/`: the JUCE processor and window.
* `web/`: the same engine for the page (`build-web.sh`, needs clang with wasm32).
* `scripts/`: read chains and presets from Crate's page.
* `build.sh`: builds and installs it. `INSTALL=0 ARCHS="arm64;x86_64"` only builds.
