# SUB ERA 808 v2 — development source

Native standalone MPC instrument for MPC OS 3.10.1+ with External Plugin Support enabled. Manufacturer TK, UID Tk8S. Original genre-inspired synthesis; no samples from commercial music or copied Initial Audio assets.

32 built-in programs (eight per era, 1986–1995, 1996–2005, 2006–2015, 2016–2026). Three selectable oscillators, octave-down sine sub, note-priority glide, ADSR, pitch drop, harmonics, sample layer, LFO amplitude/pitch, six drive modes, lowpass and three-band EQ. Native program selector and generated amber Q-Link pages.

The sample layer defaults to an original generated kick transient. To use your own sample, put a short mono/stereo WAV rooted at MIDI 36 (C2) in the installed plugin's Content/Layer.wav and reopen the instrument. Max 4 MiB and 4 seconds, 8–192 kHz; invalid/missing files fall back to the original transient. No on-device file picker. Only use samples you have permission to use.

Live waveform visualization and external sidechain routing are not implemented: the instrument has zero audio inputs; the documented simple skin has no audio waveform telemetry. No simulated UI widgets. CPU and sound quality require hardware review. Saturation is not oversampled (aliasing may be audible at high pitches); use primarily as a bass instrument.

Build from SDK root:
```sh
python tools/build.py plugins/SubEra808
.sdk-tools/host_sim plugins/SubEra808/build/native/sub-era-808.so test --seconds 3 --wav plugins/SubEra808/build/test.wav
python tools/package.py plugins/SubEra808
```
Use .dylib on macOS, .dll on Windows. The branch is development-only until native/ARM builds, host simulator and hardware checks pass. See SDK docs/install-and-test.md. No deployment or main merge authorized.

Install only after successful tests: unzip into USB/SD root VST2 Plugins, enable both Enhancements (Beta) and External Plugin Support, select External Plugins > SUB ERA 808. Save projects before testing; remove the folder if it crashes. Test every preset, Q-Links, overlap/slide, state recall and CPU on your actual MPC.
