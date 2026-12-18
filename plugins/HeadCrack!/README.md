# HeadCrack! — by FlippaWave

**HeadCrack!** is a standalone Akai MPC drum instrument plugin inspired by the street dice game **Cee-Lo**, packing **10 distinct Boom Bap drum kits** into a low-CPU, sample-free real-time synthesis engine with SP-style vintage sampler grit, bus punch, hit-gated vinyl dust, and a Cee-Lo **Dice Roll** micro-humanizer.

## The 10 Cee-Lo Boom Bap Kits

Available both via the **Kit** selector knob (double-tap on MPC to pick from the menu) and as **10 built-in factory presets**:

| # | Kit / Program | Character |
|---|---|---|
| 1 | **4-5-6 HeadCrack** (`4-5-6 Crack`) | Instant-win flagship 90s NYC boom bap: dusty SP-1200 knock kick, dry snappy snare, crisp choked hats, wooden dice rattle |
| 2 | **Trips 6-6-6** (`Trips 6-6-6`) | Heavy dark underground boom bap: deep 44 Hz saturated sub-kick, menacing low snare, dark hats, metallic perc |
| 3 | **1-2-3 Auto-Loss** (`1-2-3 Lo-Fi`) | Raw basement broken-tape lo-fi: heavy 12-bit crunch, muffled warm kick, trashy loose snare, dusty vinyl texture |
| 4 | **Point Six** (`Point Six`) | Hard-hitting East Coast golden-era knock: tight chest-thump kick with sharp beater click, loud cracking snare & rim |
| 5 | **Point Five** (`Point Five`) | Warm MPC60 / 3000 swing pocket: rounded warm kick, woody fat acoustic snare, brassy hats & street shaker |
| 6 | **Point Four** (`Point Four`) | Dusty jazz-hop / crate-digging kit: organic acoustic-feeling kick, tight piccolo snare, airy ride-like hats & shaker |
| 7 | **Fade The Pot** (`Fade Pot`) | Grimy underground slap: heavily overdriven thump kick, dry cavernous snare, sparse dark hats & street-pipe metallic perc |
| 8 | **Side Bet** (`Side Bet`) | Dusty soul-chop pocket: rubbery mid-knock kick, micro-flammed snare pocket, tight dry hats, high dice-roll feel |
| 9 | **Corner Concrete** (`Concrete`) | Rooftop freestyle / street cypher: aggressive mid-punch kick, sharp rim+snare bark, sizzling hats & steel cowbell/dice |
| 10 | **Bankroll** (`Bankroll`) | Heavyweight studio boom bap: deep tight modern-meets-90s knock, wide stereo image, glossy hats & punchy bus glue |

## MPC Pad / MIDI Note Map

Mapped across MPC Bank A Pads 1–8 (notes outside 36–43 wrap modulo 8 so other banks and keyboards always trigger drums):

| MIDI Note | MPC Pad | Voice | Notes |
|---|---|---|---|
| **36 (C1)** | Pad A01 | **Kick** | Pitch-swept body, 2nd harmonic warmth, beater knock transient |
| **37 (C#1)** | Pad A02 | **Snare** | Dual shell modes, white+pink snare wire, stick crack, optional kit flam |
| **38 (D1)** | Pad A03 | **Rim** | Resonant wooden shell & sharp sidestick crack |
| **39 (D#1)** | Pad A04 | **Clap** | 3–4 staggered bandpass bursts into warm room tail |
| **40 (E1)** | Pad A05 | **CHat** | 6-osc metallic core + brass air noise (**chokes OHat** smoothly) |
| **41 (F1)** | Pad A06 | **OHat** | Shimmering open hi-hat tail (smooth 3.5 ms anti-click choke on CHat) |
| **42 (F#1)** | Pad A07 | **Tom** | Deep woody boom-bap floor/rack tom with pitch drop |
| **43 (G1)** | Pad A08 | **Dice** | Cee-Lo tumbling dice rattle / street shaker / concrete metallic perc |

- **Pitch Bend:** ±2 semitones live global kit bend
- **Mod Wheel (CC 1):** adds live extra SP-style Grit

## Controls & Touch UI Pages (Row Q-Link Groups)

- **Page 1 — `MAIN`**
  - Row 1: `Kit` (menu knob), `Punch`, `Grit`, `Master`
  - Row 2: `Tone` (tilt EQ), `Dust` (hit-gated vinyl crackle), `Dice Roll` (3-die per-hit variation + 4-5-6/Trips subtle accent), `Comp` (bus glue)
  - Row 3: `Kit Tune`, `Tightness` (global decay scale), `Width` (stereo spread), `Routing` (`All Main` / `Hats>Aux` / `Kick>Aux` across 4 outputs)
  - Row 4: Quick Mix (`Kick Level`, `Snare Level`, `CHat Level`, `Dice Level`)
- **Page 2 — `KIT A`**
  - One Q-Link row per drum (Kick, Snare, Rim, Clap): `Tune`, `Decay`, Voice Character (`Kick Snap`, `Snare Wire`, `Rim Tone`, `Clap Spread`), `Level`
- **Page 3 — `KIT B`**
  - One Q-Link row per drum (CHat, OHat, Tom, Dice): `Tune`, `Decay`, Voice Character (`CHat Tone`, `OHat Tone`, `Tom Punch`, `Dice Shake`), `Level`

## What Works & Scope Notes

- All 10 kits are 100% synthesized in real time using the SDK's lightweight DSP primitives (no external sample pack files required, tiny binary footprint, instant load times).
- **Hit-gated Vinyl Dust** tracks the drum bus envelope and drops cleanly to silence when idle so it never leaves constant hiss on empty bars.
- **Multi-out routing** provides 2 stereo output pairs (Main 1–2 and Aux 3–4); falls back gracefully to stereo if a host opens 2 outputs.
- **CPU:** designed for standalone MPC ARM hardware with no per-sample transcendentals in inner loops and auto-sleeping voices below -60 dB.
- **Not included:** user WAV sample import or built-in step sequencing (sequence from the MPC's native pad/grid sequencer).

## Installing on Akai MPC Standalone

1. Copy the built folder `FlippaWave - VST - HeadCrack!/` into the `VST2 Plugins` folder on your MPC's internal drive, SD card, or USB drive.
2. Ensure your MPC is running **MPC OS 3.10.1 or later**.
3. Enable external plugins on the device: **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support**.
4. Restart or rescan plugins and load **HeadCrack!** under **External Plugins**.

## Licence

MIT. Built with the Akai MPC Plugin SDK (`framework/mpc_plugin.h` and `framework/dsp/*`, MIT).
