# Trunk Candy by FlppaWave v2.5 — development source

Native standalone MPC instrument for MPC OS 3.10.1+ with External Plugin Support enabled. Manufacturer FlppaWave; UID Tk8S retained for continuity. This changes the MPC installation folder and displayed vendor/name; old development projects may need to reselect the instrument. Original genre-inspired synthesis; no samples from commercial music or copied Initial Audio assets.

60 built-in programs (15 per era, 1986–1995, 1996–2005, 2006–2015, 2016–2026). Programs 1–32 retain their original order; new programs 33–60 are appended in era order. Three selectable oscillators, octave-down sine sub, note-priority glide, ADSR, pitch drop, harmonics, sample layer, LFO amplitude/pitch, six drive modes, lowpass and three-band EQ. Native program selector and six custom radio/dashboard Q-Link pages (BASS, SLIDE, SHAPE, DRIVE, TONE, TRUNK), with walnut end caps from the approved concept, brushed champagne radio grille, live amber parameter text, 61-frame segmented green parameter gauges and machined gold controls. The BASS tab has 12 editable controls around a central classic-car graphic; oscillator controls remain on DRIVE. The gauges represent parameter position, not audio output telemetry.

The sample layer defaults to an original generated kick transient. To use your own sample, put a short mono/stereo WAV rooted at MIDI 36 (C2) in the installed plugin's Content/Layer.wav and reopen the instrument. Max 4 MiB and 4 seconds, 8–192 kHz; invalid/missing files fall back to the original transient. No on-device file picker. Only use samples you have permission to use.

Live waveform visualization and external sidechain routing are not implemented: the instrument has zero audio inputs; the documented simple skin has no audio waveform telemetry. No simulated UI widgets. CPU and sound quality require hardware review. Saturation is not oversampled (aliasing may be audible at high pitches); use primarily as a bass instrument.

Build from SDK root:
```sh
python -m pip install Pillow==11.3.0
python tools/build.py plugins/SubEra808 --target native
python plugins/SubEra808/build_skin.py
python tools/build.py plugins/SubEra808
.sdk-tools/host_sim plugins/SubEra808/build/native/trunk-candy.so test --seconds 3 --wav plugins/SubEra808/build/test.wav
python tools/package.py plugins/SubEra808
```
Use .dylib on macOS, .dll on Windows. The branch is development-only until native/ARM builds, host simulator and hardware checks pass. See SDK docs/install-and-test.md. No deployment or main merge authorized.

Install only after successful tests: unzip into USB/SD root VST2 Plugins, enable both Enhancements (Beta) and External Plugin Support, select External Plugins > Trunk Candy. Save projects before testing; remove the folder if it crashes. Test every preset, Q-Links, overlap/slide, state recall and CPU on your actual MPC.

## Factory programs

**1986–1995**: Miami Trunk, Electro Knock, New Jack Bounce, Golden Crate, Memphis Tape, West Coast Low, Quiet Storm, Bass Planet, 808 Boulevard, Boom Box 86, Freestyle Kick, Cassette Low, Silk Swing, Chrome Funk, Subwoofer 94.

**1996–2005**: Dirty South, Crunk Impact, Houston Crawl, Bounce Floor, Future RnB, Club Chrome, Slow Jam, Radio Low, Dungeon Knock, Snap Circuit, Swang Sub, Bounce Speaker, Digital Satin, Two Step Low, Velvet Radio.

**2006–2015**: Trap Foundation, Brick Bass, Cloud Sub, 808 Heart, Festival Drop, Ratchet Snap, Late Night, Arena Trap, Trap Hammer, Redline 808, Purple Haze Sub, Heartbreak Low, Mainstage Bass, Pocket Knock, After Hours 14.

**2016–2026**: Drill Slide, Rage Core, Memphis Revival, Jersey Thump, Alt Soul, Pop Precision, Phone Pressure, Midnight Glide, UK Slide 808, Opium Edge, Phonk Blower, Club Stomp 23, Neo Soul Weight, Glass Pop Sub, Mobile Monster.

## Preset smoke test (Linux)

```sh
c++ -std=c++17 -O2 -Iframework plugins/SubEra808/tests/presets.cpp -ldl -o /tmp/sub-era-presets
/tmp/sub-era-presets
```

## Audio audition library

The build workflow renders all 60 actual factory patches from the instrument source. Each clip uses an identical MIDI phrase (C2, G2, overlapping C3, then release) at velocity 100 and 44.1 kHz, 16-bit mono. No normalization or processing outside the plugin, apart from a short terminal fade to silence. The audition folder contains the numbered WAV files, a continuous montage, and a timestamp index. These are previews, not a claim of hardware compatibility.

## Experimental reactive dashboard (v2.4)

The BASS car image is a 17-frame non-focusable SDK Image film strip bound to appended non-automatable VST parameter 31 (`lamp_activity`). The 31 original sound parameters and 60 preset values are unchanged. MIDI note velocity and held-note amplitude drive a brief onset pulse and a short fade on final note-off; panic/reset clear the lights. No host callbacks, automation events or screen rebuilds are sent by the audio thread. The SDK persists parameter values in chunks, but playback/reset overwrites this display-only value. Hardware must confirm whether the MPC polls plugin-driven parameter changes; if it does not, the unlit car remains visible. The gauges are parameter-position indicators, not live peak meters. A hardware test must verify short notes, velocity, legato, release, idle, preset recall, CPU and Q-Links. Do not advertise reactive lights as hardware-verified yet.

## Reference Artwork Edition (v2.4, skin-only variant)

The approved 1536 x 864 concept JPEG and its reproducible skin patcher are in `reference/`. CI builds and tests the unchanged v2.4 instrument, packages the baseline, verifies the two source checksums, applies the reference artwork, then runs the SDK validator on the extracted final plugin. The separate `trunk-candy-reference-edition-mpc` artifact contains the installable reference ZIP and offline dashboard preview. The baseline artifact remains a rollback option; do not install both variants simultaneously because they share vendor, name and UID.

Reproduce after the build and package steps above, from the SDK root:

```sh
cd plugins/SubEra808
sha256sum -c reference/SHA256SUMS
mkdir -p build/reference-edition
python reference/trunk_reference_skin.py reference/approved-reference.jpg dist/trunk-candy-2.5.0-mpc.zip build/reference-edition/Trunk-Candy-v2.5-reference-edition-MPC.zip build/reference-edition/Trunk-Candy-reference-dashboard-preview.png
cd ../..
python -m zipfile -e plugins/SubEra808/build/reference-edition/Trunk-Candy-v2.5-reference-edition-MPC.zip plugins/SubEra808/build/reference-edition/unpacked
python tools/validate.py "plugins/SubEra808/build/reference-edition/unpacked/FlppaWave - VST - Trunk Candy" --params plugins/SubEra808/build/params.json
```

The reference layout has 14 editable BASS controls and the original car artwork with 17 intensity frames. All 31 sound parameters and six tabs remain accessible, and the two ARM shared libraries, manifest and version file are checked byte-for-byte against the baseline. The display uses real parameter bindings and host preset selection, not baked-in mock values. Q-Link bank rectangles may overlap in the free-position dashboard; validate on hardware. The offline preview is not a physical MPC screenshot. The host's native fonts and polling of the non-automatable taillight parameter remain hardware-dependent. No public release or main branch merge is implied by this development build.

## MPC X SE hardware corrective candidate v2.5

The default reference edition keeps the original car statically illuminated because hardware 3.10.1 did not refresh the non-automatable activity handle. Do not advertise live taillights as working. The source retains the experimental animation and generator option `--experimental-lamps` (after preview path). Main gauges use native ColourBar sliders and native values; secondary gauges and the distortion selector use native SDK slider widgets. Curved artwork is a dim decorative scale, not telemetry. Distortion mode needs Drive above zero; for an audible comparison set Drive to 80–95%. Six mode algorithms are independently regression-tested. MIDI now counts paired overlapping same-pitch note-ons, retriggers same-note attacks, restores a decayed held note and applies a 2 ms transition blend. Factory parameter values are unchanged; retrigger audio is intentionally changed. A custom WAV is loaded on instrument creation from Content/Layer.wav, with an INT/WAV indicator on Layer Level. The SDK does not expose a supported on-device file picker; the Content folder contains installation instructions. Hardware retest is mandatory.
