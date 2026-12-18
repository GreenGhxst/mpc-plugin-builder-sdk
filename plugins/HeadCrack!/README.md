# HeadCrack! — by FlippaWave

**HeadCrack!** is a standalone Akai MPC drum instrument plugin inspired by the NYC streets and the dice game **Cee-Lo**, packing **10 distinct Boom Bap drum kits** with classic **SP-1200, MPC60, MPC3000, and Boss SP-303 Vinyl Sim** hardware emulation into a low-CPU, sample-free real-time synthesis engine.

## The 10 Cee-Lo Boom Bap Kits

Available both via the **Kit** selector knob (double-tap on MPC to pick from the menu) and as **10 built-in factory presets**, each paired with its signature hardware sampler box:

| # | Kit / Program | Hardware Box | Character |
|---|---|---|---|
| 1 | **01 4-5-6 HeadCrack** (`4-5-6 Crack`) | **SP-1200** | Instant-win flagship 90s NYC boom bap: dusty 26 kHz / 12-bit knock kick, dry snappy snare, crisp choked hats, wooden dice rattle |
| 2 | **02 Trips 6-6-6** (`Trips 6-6-6`) | **SP-1200 + 45 RPM** | Heavy dark underground boom bap: pitched-down 19 kHz crunch, deep 44 Hz saturated sub-kick, menacing low snare |
| 3 | **03 1-2-3 Auto-Loss** (`1-2-3 Lo-Fi`) | **SP-303 + 45 RPM** | Raw basement broken-tape lo-fi: heavy SP-303 Vinyl Sim pumping, pitch flutter, muffled warm kick & dusty vinyl texture |
| 4 | **04 Point Six** (`Point Six`) | **MPC60** | Hard-hitting East Coast golden-era knock: 40 kHz / 12-bit Roger Linn mid-punch, chest-thump kick & rim-cracking snare |
| 5 | **05 Point Five** (`Point Five`) | **MPC3000** | Warm 16-bit swing pocket: rounded warm kick, woody fat acoustic snare, brassy hats & street shaker |
| 6 | **06 Point Four** (`Point Four`) | **MPC60** | Dusty jazz-hop / crate-digging kit: high Dilla pocket dynamics, break-room ambience, tight piccolo snare & ride-like hats |
| 7 | **07 Fade The Pot** (`Fade Pot`) | **SP-1200 + 45 RPM** | Grimy underground slap: heavily overdriven thump kick, dry cavernous snare, sparse dark hats & street-pipe metallic perc |
| 8 | **08 Side Bet** (`Side Bet`) | **SP-303** | Dusty soul-chop Dilla pocket: rubbery mid-knock kick, micro-flammed snare pocket, heavy 303 pump & high dice-roll feel |
| 9 | **09 Corner Concrete** (`Concrete`) | **MPC60** | Rooftop freestyle / street cypher: aggressive mid-punch kick, sharp rim+snare bark, sizzling hats & steel cowbell/dice |
| 10 | **10 Bankroll** (`Bankroll`) | **MPC3000** | Heavyweight studio boom bap: deep tight 16-bit modern-meets-90s knock, wide stereo image & punchy bus glue |

## Classic Hardware Emulation (v1.2.0 — `SAMPLER` Tab)

- **Sampler (`SP12` / `MPC60` / `MPC3K` / `SP303`)**: Switches hardware converter clock, bit depth, DAC warmth, and tonal signature:
  - **`SP12`**: E-mu SP-1200 (`26.04 kHz` / 12-bit zero-order-hold aliasing + SSM2044 filter warmth)
  - **`MPC60`**: Akai MPC60 (`40 kHz` / 12-bit + Roger Linn punch & mid-forward snap)
  - **`MPC3K`**: Akai MPC3000 (`44.1 kHz` / 16-bit warm high-headroom knock)
  - **`SP303`**: Boss SP-303 (`31.25 kHz` lo-fi + intrinsic Vinyl Sim pumping & subtle flutter)
- **`45 RPM`**: Classic 90s producer trick — engages `0.74×` pitch-down clock aliasing (~`19.3 kHz` on SP-1200) and heavyweight `-1.8 st` pitch drop.
- **`DAC LP` & `DAC Reso`**: SSM2044-style resonant analog output filter (`1.2–18 kHz`).
- **`303 Pump` & `Flutter`**: Boss SP-303 Vinyl Sim bouncy bus pumping compression + vintage vinyl/cassette pitch warble.
- **`Break Lyr` & `Bass Cut`**: Short 70s wooden drum-booth early-reflection break layer + `20–160 Hz` high-pass filter (dial to `100–150 Hz` to carve low-end space for basslines).
- **`Pocket`**: Velocity-sensitive Dilla ghost-note dynamics (soft hits darken & tighten into dusty ghost notes; hard hits push analog drive & transient snap).

## MPC Pad / MIDI Note Map

Mapped across MPC Bank A Pads 1–8 (notes outside 36–43 wrap modulo 8):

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
- **Mod Wheel (CC 1):** adds live extra Grit

## Controls & NYC Street Touch UI Pages (Row Q-Link Groups)

- **Page 1 — `MAIN`**: `THE ROLL` (`Kit`, `Punch`, `Grit`, `Master`), `STREET FLAVOR` (`Tone`, `Dust`, `Dice Roll`, `Comp`), `THE CORNER` (`Kit Tune`, `Tightness`, `Width`, `Routing`), `THE POT` (`Kick/Snare/CHat/Dice Level`)
- **Page 2 — `KIT A`**: Per-row Q-Link controls for Pads 1–4 (`Kick`, `Snare`, `Rim`, `Clap`)
- **Page 3 — `KIT B`**: Per-row Q-Link controls for Pads 5–8 (`CHat`, `OHat`, `Tom`, `Dice`)
- **Page 4 — `SAMPLER`**: `THE BOX` (`Sampler`, `45 RPM`, `DAC LP`, `DAC Reso`), `VINYL SIM` (`303 Pump`, `Flutter`, `Dust`, `Grit`), `CRATE BREAK` (`Break Lyr`, `Pocket`, `Bass Cut`, `Dice Roll`), `MASTER BUS` (`Punch`, `Comp`, `Tone`, `Master`)

## Installing on Akai MPC Standalone

1. Copy the **`FlippaWave - VST - HeadCrack!/`** folder into **`VST2 Plugins/`** on your MPC's internal drive, SD card, or USB drive.
2. Ensure your MPC is running **MPC OS 3.10.1 or later**.
3. Enable external plugins on the device: **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support**.
4. Restart or rescan plugins and load **HeadCrack!** under **External Plugins**.

## Licence

MIT. Built with the Akai MPC Plugin SDK (`framework/mpc_plugin.h` and `framework/dsp/*`, MIT).
