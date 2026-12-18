// HeadCrackKits.h - 10 Cee-Lo inspired Boom Bap drum kit blueprints for HeadCrack!
//
// SPDX-License-Identifier: MIT
//
// Each kit defines both:
//   1. An acoustic/vintage-sampler timbre recipe for all 8 drum voices
//      (Kick, Snare, Rim, Clap, CHat, OHat, Tom, Dice/Perc), so turning the
//      "Kit" selector immediately swaps the drum hardware character.
//   2. Curated factory program defaults including classic Boom Bap hardware
//      sampler architecture (SP-1200 / MPC60 / MPC3000 / SP-303 Vinyl Sim),
//      45 RPM pitch-down aliasing, SSM2044-style DAC filter, 303 pumping,
//      flutter, acoustic break-room layer, bass-carve HPF, and Dilla pocket.

#ifndef HEADCRACK_KITS_H
#define HEADCRACK_KITS_H

namespace headcrack {

constexpr int kNumKits = 10;
constexpr int kNumDrums = 8;

enum DrumType
{
    kKick = 0,
    kSnare,
    kRim,
    kClap,
    kCHat,
    kOHat,
    kTom,
    kDice
};

enum SamplerMode
{
    kSamplerSP1200 = 0,   // E-mu SP-1200: 26.04 kHz / 12-bit ZOH aliasing + SSM2044 warmth
    kSamplerMPC60  = 1,   // Akai MPC60:   40.0 kHz / 12-bit Roger Linn punch & mid snap
    kSamplerMPC3K  = 2,   // Akai MPC3000: 44.1 kHz / 16-bit warm high-headroom knock
    kSamplerSP303  = 3    // Boss SP-303:  31.25 kHz lo-fi + Vinyl Sim pumping & flutter
};

struct KickSpec
{
    float baseHz;       // fundamental frequency (Hz)
    float sweepMult;    // initial pitch-drop multiplier
    float sweepMs;      // pitch-drop time (ms)
    float minDecayMs;   // decay at 0%
    float maxDecayMs;   // decay at 100%
    float clickAmt;     // beater / knock transient amount
    float clickHz;      // bandpass frequency for beater knock
    float bodyDrive;    // warm shell saturation
    float subHarm;      // 2nd harmonic warmth mix (0..0.5)
    float lpHz;         // vintage sampler low-pass warmth
};

struct SnareSpec
{
    float bodyHz;       // shell fundamental (Hz)
    float overtoneRatio;// 2nd shell mode ratio
    float bodyMix;      // shell body weight
    float wireHz;       // snare-wire bandpass center (Hz)
    float wireQ;        // snare-wire resonance (0..0.85)
    float wireMix;      // snare-wire level
    float crackAmt;     // stick / rim crack transient
    float flamMs;       // subtle pre-snap pocket flam (0 = tight)
    float drive;        // saturation warmth
};

struct RimSpec
{
    float mode1Hz;      // primary wooden shell resonance
    float mode2Hz;      // upper stick ping resonance
    float clickAmt;     // transient stick crack
    float drive;        // saturation
};

struct ClapSpec
{
    float bpHz;         // clap formant center (Hz)
    float bpQ;          // bandpass resonance
    int   burstCount;   // staggered hand bursts (3..4)
    float burstMs;      // spacing between bursts (ms)
    float tailMix;      // room/tail weight
};

struct HatSpec
{
    float metalBaseHz;  // inharmonic metallic base (Hz)
    float bpHz;         // sheen bandpass center (Hz)
    float hpHz;         // highpass cleanup (Hz)
    float airMix;       // filtered noise blend (acoustic brass air)
    float closedMinMs;  // CHat min decay
    float closedMaxMs;  // CHat max decay
    float openMinMs;    // OHat min decay
    float openMaxMs;    // OHat max decay
};

struct TomSpec
{
    float baseHz;       // floor/rack tom fundamental (Hz)
    float sweepMult;    // pitch bend amount
    float sweepMs;      // pitch sweep time (ms)
    float drive;        // warm saturation
    float skinAmt;      // mallet/skin transient
};

struct DiceSpec
{
    int   mode;         // 0 = dice-in-cup rattle, 1 = crisp street shaker, 2 = concrete metallic/cowbell + dice
    float toneHz;       // primary resonant frequency (Hz)
    int   grainCount;   // tumbling dice micro-bounces (2..6)
    float grainMs;      // spacing between bounces (ms)
    float metallicMix;  // tonal ring vs rattle noise
};

struct KitSpec
{
    const char* shortName;      // <= 12 chars for MPC parameter display
    const char* programName;    // <= 24 chars for MPC preset browser
    KickSpec    kick;
    SnareSpec   snare;
    RimSpec     rim;
    ClapSpec    clap;
    HatSpec     hat;
    TomSpec     tom;
    DiceSpec    dice;

    // Curated program defaults for the global character section (params 0..11)
    float defMaster;
    float defPunch;
    float defGrit;
    float defTone;
    float defDust;
    float defDiceRoll;
    float defComp;
    float defKitTune;
    float defTightness;
    float defWidth;

    // Per-voice program defaults: {Tune, Decay, Char, Level} x 8 drums (params 12..43)
    float voiceTune[kNumDrums];
    float voiceDecay[kNumDrums];
    float voiceChar[kNumDrums];
    float voiceLevel[kNumDrums];

    // v1.2.0 Hardware Emulation & Boom Bap Research defaults (params 44..52)
    int   defSampler;    // 0=SP12, 1=MPC60, 2=MPC3K, 3=SP303
    bool  defRpm45;      // 45 RPM pitch-down aliasing switch
    float defDacLp;      // SSM2044-style DAC lowpass cutoff (1200..18000 Hz)
    float defDacReso;    // DAC filter resonance (0..100%)
    float defPump303;    // Boss SP-303 Vinyl Sim pumping (0..100%)
    float defFlutter;    // Vinyl/tape pitch flutter (0..100%)
    float defBreakLyr;   // Dusty acoustic break-room layer (0..100%)
    float defBassCut;    // Low-end bass-carve HPF (20..160 Hz)
    float defPocket;     // Velocity ghost-note / Dilla pocket dynamics (0..100%)
};

// 10 Cee-Lo inspired Boom Bap kits (paired with authentic classic hardware):
//  0: 4-5-6 HeadCrack  - SP-1200 flagship dusty NYC 90s knock
//  1: Trips 6-6-6      - SP-1200 + 45 RPM dark underground sub-punch & gritty low snare
//  2: 1-2-3 Auto-Loss  - SP-303 + 45 RPM raw basement Vinyl Sim lo-fi crunch
//  3: Point Six        - MPC60 hard East Coast golden-era chest thump & rim crack
//  4: Point Five       - MPC3000 warm swing pocket, woody acoustic snare
//  5: Point Four       - MPC60 dusty jazz-hop crate kit, tight piccolo & bright ride-hats
//  6: Fade The Pot     - SP-1200 + 45 RPM grimy underground overdriven knock & dry slap
//  7: Side Bet         - SP-303 dusty soul-chop Dilla pocket, rubbery knock & flammy snare
//  8: Corner Concrete  - MPC60 street cypher rooftop freestyle, metallic perc & bark
//  9: Bankroll         - MPC3000 clean heavyweight studio boom bap, deep & glossy
inline const KitSpec& getKitSpec(int index)
{
    static const KitSpec kKits[kNumKits] = {
        // 0: 4-5-6 HeadCrack (SP-1200 Flagship NYC 90s Boom Bap)
        {
            "4-5-6 Crack", "01 4-5-6 HeadCrack",
            { 53.0f, 5.2f, 44.0f, 130.0f, 620.0f, 0.58f, 1850.0f, 2.2f, 0.24f, 3600.0f },
            { 192.0f, 1.62f, 0.62f, 3100.0f, 0.44f, 0.92f, 0.68f, 0.0f, 1.85f },
            { 520.0f, 1850.0f, 0.72f, 2.1f },
            { 1220.0f, 0.55f, 3, 10.5f, 0.85f },
            { 41.0f, 7600.0f, 6400.0f, 0.42f, 28.0f, 190.0f, 190.0f, 1150.0f },
            { 92.0f, 1.45f, 82.0f, 1.65f, 0.28f },
            { 0, 1480.0f, 4, 12.0f, 0.35f },
            -4.0f, 52.0f, 38.0f, -6.0f, 28.0f, 32.0f, 45.0f, 0.0f, 0.0f, 65.0f,
            {  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f },
            { 48.0f, 46.0f, 38.0f, 44.0f, 36.0f, 48.0f, 52.0f, 46.0f },
            { 58.0f, 62.0f, 54.0f, 50.0f, 52.0f, 55.0f, 50.0f, 58.0f },
            { 92.0f, 88.0f, 70.0f, 72.0f, 68.0f, 66.0f, 74.0f, 68.0f },
            kSamplerSP1200, false, 10200.0f, 22.0f, 24.0f, 10.0f, 36.0f, 30.0f, 42.0f
        },

        // 1: Trips 6-6-6 (SP-1200 + 45 RPM Heavy Dark Underground)
        {
            "Trips 6-6-6", "02 Trips 6-6-6",
            { 44.0f, 4.4f, 58.0f, 180.0f, 860.0f, 0.42f, 1350.0f, 3.1f, 0.36f, 2400.0f },
            { 154.0f, 1.54f, 0.78f, 2350.0f, 0.50f, 0.86f, 0.56f, 2.5f, 2.4f },
            { 440.0f, 1580.0f, 0.60f, 2.6f },
            { 980.0f, 0.60f, 4, 12.5f, 0.92f },
            { 35.0f, 6300.0f, 5100.0f, 0.34f, 32.0f, 220.0f, 240.0f, 1350.0f },
            { 76.0f, 1.60f, 105.0f, 2.2f, 0.22f },
            { 2, 740.0f, 3, 15.0f, 0.68f },
            -4.5f, 68.0f, 50.0f, -24.0f, 36.0f, 26.0f, 58.0f, -1.0f, 8.0f, 55.0f,
            { -1.5f, -2.0f, -1.5f, -2.0f, -2.5f, -2.0f, -2.0f, -1.5f },
            { 64.0f, 56.0f, 46.0f, 58.0f, 42.0f, 58.0f, 64.0f, 54.0f },
            { 52.0f, 56.0f, 44.0f, 62.0f, 36.0f, 40.0f, 66.0f, 62.0f },
            { 96.0f, 86.0f, 68.0f, 70.0f, 62.0f, 64.0f, 78.0f, 70.0f },
            kSamplerSP1200, true, 6600.0f, 30.0f, 36.0f, 16.0f, 44.0f, 26.0f, 38.0f
        },

        // 2: 1-2-3 Auto-Loss (SP-303 + 45 RPM Raw Basement Vinyl Sim Lo-Fi)
        {
            "1-2-3 Lo-Fi", "03 1-2-3 Auto-Loss",
            { 59.0f, 3.8f, 36.0f, 110.0f, 480.0f, 0.72f, 1500.0f, 2.9f, 0.32f, 1950.0f },
            { 216.0f, 1.72f, 0.52f, 2600.0f, 0.58f, 1.05f, 0.76f, 4.5f, 2.7f },
            { 610.0f, 1680.0f, 0.80f, 2.9f },
            { 1080.0f, 0.66f, 4, 14.0f, 0.95f },
            { 37.0f, 5900.0f, 4800.0f, 0.55f, 24.0f, 165.0f, 175.0f, 920.0f },
            { 104.0f, 1.35f, 72.0f, 2.4f, 0.36f },
            { 0, 1280.0f, 5, 13.5f, 0.25f },
            -4.5f, 62.0f, 74.0f, -34.0f, 62.0f, 55.0f, 52.0f, -0.5f, -10.0f, 42.0f,
            {  0.5f, -1.0f,  1.0f, -1.5f, -1.0f, -1.5f,  0.0f,  1.0f },
            { 42.0f, 40.0f, 34.0f, 48.0f, 32.0f, 44.0f, 46.0f, 52.0f },
            { 68.0f, 72.0f, 48.0f, 74.0f, 38.0f, 42.0f, 60.0f, 72.0f },
            { 90.0f, 88.0f, 72.0f, 76.0f, 64.0f, 62.0f, 72.0f, 74.0f },
            kSamplerSP303, true, 5200.0f, 34.0f, 68.0f, 46.0f, 50.0f, 48.0f, 64.0f
        },

        // 3: Point Six (MPC60 Hard-Hitting East Coast Golden Era)
        {
            "Point Six", "04 Point Six",
            { 57.0f, 6.4f, 34.0f, 115.0f, 540.0f, 0.82f, 2650.0f, 2.5f, 0.22f, 4600.0f },
            { 208.0f, 1.66f, 0.58f, 3800.0f, 0.42f, 1.00f, 0.88f, 0.0f, 2.1f },
            { 590.0f, 2240.0f, 0.86f, 2.3f },
            { 1420.0f, 0.52f, 3, 9.5f, 0.78f },
            { 46.0f, 8600.0f, 7200.0f, 0.38f, 22.0f, 155.0f, 175.0f, 1050.0f },
            { 96.0f, 1.75f, 70.0f, 1.85f, 0.38f },
            { 1, 2150.0f, 4, 10.0f, 0.42f },
            -4.0f, 66.0f, 32.0f, 14.0f, 20.0f, 22.0f, 56.0f, 0.0f, -6.0f, 70.0f,
            {  0.5f,  1.0f,  0.5f,  0.5f,  1.0f,  0.5f,  0.0f,  0.5f },
            { 42.0f, 44.0f, 34.0f, 40.0f, 30.0f, 46.0f, 46.0f, 40.0f },
            { 74.0f, 76.0f, 68.0f, 54.0f, 66.0f, 64.0f, 64.0f, 56.0f },
            { 95.0f, 92.0f, 74.0f, 74.0f, 70.0f, 66.0f, 74.0f, 68.0f },
            kSamplerMPC60, false, 13800.0f, 16.0f, 22.0f, 6.0f, 38.0f, 34.0f, 40.0f
        },

        // 4: Point Five (MPC3000 Warm Swing Pocket)
        {
            "Point Five", "05 Point Five",
            { 50.0f, 4.6f, 50.0f, 145.0f, 660.0f, 0.46f, 1650.0f, 1.85f, 0.28f, 3100.0f },
            { 176.0f, 1.58f, 0.74f, 2850.0f, 0.46f, 0.85f, 0.58f, 1.8f, 1.65f },
            { 485.0f, 1720.0f, 0.66f, 1.75f },
            { 1150.0f, 0.50f, 3, 11.5f, 0.82f },
            { 40.0f, 7200.0f, 5800.0f, 0.48f, 30.0f, 205.0f, 220.0f, 1240.0f },
            { 88.0f, 1.40f, 90.0f, 1.5f, 0.25f },
            { 1, 1750.0f, 5, 12.5f, 0.28f },
            -4.0f, 44.0f, 28.0f, -10.0f, 30.0f, 38.0f, 40.0f, 0.0f, 4.0f, 68.0f,
            { -0.5f, -0.5f,  0.0f,  0.0f, -0.5f,  0.0f, -0.5f,  0.0f },
            { 54.0f, 52.0f, 42.0f, 48.0f, 40.0f, 54.0f, 56.0f, 56.0f },
            { 48.0f, 54.0f, 50.0f, 52.0f, 50.0f, 52.0f, 48.0f, 64.0f },
            { 90.0f, 86.0f, 72.0f, 70.0f, 68.0f, 68.0f, 76.0f, 72.0f },
            kSamplerMPC3K, false, 15200.0f, 12.0f, 26.0f, 10.0f, 42.0f, 28.0f, 58.0f
        },

        // 5: Point Four (MPC60 Jazz-Hop / Dusty Crate-Digging Kit)
        {
            "Point Four", "06 Point Four",
            { 62.0f, 3.6f, 38.0f, 105.0f, 460.0f, 0.50f, 2100.0f, 1.45f, 0.18f, 4200.0f },
            { 238.0f, 1.69f, 0.64f, 4100.0f, 0.36f, 0.90f, 0.72f, 0.0f, 1.40f },
            { 645.0f, 2380.0f, 0.84f, 1.55f },
            { 1520.0f, 0.44f, 3, 9.0f, 0.72f },
            { 49.0f, 9200.0f, 7600.0f, 0.58f, 26.0f, 180.0f, 260.0f, 1480.0f },
            { 114.0f, 1.28f, 76.0f, 1.25f, 0.30f },
            { 1, 2550.0f, 6, 9.5f, 0.22f },
            -4.0f, 32.0f, 20.0f, 10.0f, 38.0f, 44.0f, 30.0f, 0.5f, -4.0f, 78.0f,
            {  1.0f,  1.5f,  1.5f,  1.0f,  1.5f,  1.5f,  1.5f,  1.0f },
            { 40.0f, 42.0f, 36.0f, 38.0f, 38.0f, 62.0f, 48.0f, 58.0f },
            { 46.0f, 64.0f, 66.0f, 44.0f, 70.0f, 72.0f, 42.0f, 70.0f },
            { 86.0f, 84.0f, 78.0f, 66.0f, 72.0f, 74.0f, 72.0f, 74.0f },
            kSamplerMPC60, false, 12800.0f, 14.0f, 18.0f, 14.0f, 52.0f, 44.0f, 68.0f
        },

        // 6: Fade The Pot (SP-1200 + 45 RPM Grimy Underground Overdriven Slap)
        {
            "Fade Pot", "07 Fade The Pot",
            { 47.0f, 5.8f, 48.0f, 140.0f, 720.0f, 0.66f, 1600.0f, 3.4f, 0.34f, 2700.0f },
            { 168.0f, 1.56f, 0.70f, 2650.0f, 0.54f, 0.96f, 0.80f, 3.2f, 2.85f },
            { 460.0f, 1640.0f, 0.74f, 2.8f },
            { 1060.0f, 0.62f, 4, 13.0f, 0.94f },
            { 36.0f, 6500.0f, 5200.0f, 0.36f, 24.0f, 160.0f, 195.0f, 1120.0f },
            { 82.0f, 1.65f, 92.0f, 2.35f, 0.32f },
            { 2, 620.0f, 3, 14.0f, 0.75f },
            -4.5f, 74.0f, 58.0f, -18.0f, 44.0f, 34.0f, 64.0f, -0.5f, -8.0f, 58.0f,
            { -1.0f, -1.5f, -1.0f, -1.0f, -1.5f, -1.0f, -1.5f, -1.0f },
            { 52.0f, 46.0f, 36.0f, 54.0f, 32.0f, 46.0f, 54.0f, 46.0f },
            { 70.0f, 68.0f, 56.0f, 66.0f, 42.0f, 46.0f, 72.0f, 68.0f },
            { 96.0f, 92.0f, 72.0f, 74.0f, 62.0f, 60.0f, 74.0f, 72.0f },
            kSamplerSP1200, true, 7400.0f, 28.0f, 46.0f, 18.0f, 40.0f, 32.0f, 44.0f
        },

        // 7: Side Bet (SP-303 Dusty Soul-Chop / J Dilla Drunk Pocket)
        {
            "Side Bet", "08 Side Bet",
            { 64.0f, 4.2f, 32.0f, 95.0f, 430.0f, 0.60f, 1900.0f, 2.1f, 0.30f, 2850.0f },
            { 188.0f, 1.64f, 0.66f, 3000.0f, 0.48f, 0.88f, 0.64f, 7.5f, 1.95f },
            { 545.0f, 1960.0f, 0.78f, 1.95f },
            { 1260.0f, 0.56f, 4, 14.5f, 0.84f },
            { 43.0f, 7400.0f, 6100.0f, 0.52f, 20.0f, 140.0f, 165.0f, 960.0f },
            { 102.0f, 1.50f, 68.0f, 1.75f, 0.34f },
            { 0, 1620.0f, 5, 11.0f, 0.32f },
            -4.0f, 50.0f, 44.0f, -12.0f, 40.0f, 62.0f, 46.0f, 0.0f, -12.0f, 62.0f,
            {  1.0f,  0.0f,  0.5f,  0.5f,  0.5f,  0.0f,  0.5f,  0.5f },
            { 38.0f, 42.0f, 32.0f, 44.0f, 26.0f, 40.0f, 44.0f, 44.0f },
            { 60.0f, 58.0f, 58.0f, 72.0f, 48.0f, 50.0f, 56.0f, 68.0f },
            { 92.0f, 88.0f, 74.0f, 76.0f, 66.0f, 64.0f, 72.0f, 72.0f },
            kSamplerSP303, false, 8600.0f, 24.0f, 58.0f, 28.0f, 46.0f, 38.0f, 78.0f
        },

        // 8: Corner Concrete (MPC60 Street Cypher / Rooftop Freestyle Bark)
        {
            "Concrete", "09 Corner Concrete",
            { 55.0f, 6.8f, 38.0f, 120.0f, 580.0f, 0.88f, 3100.0f, 2.75f, 0.25f, 5200.0f },
            { 204.0f, 1.74f, 0.54f, 4200.0f, 0.52f, 1.08f, 0.90f, 1.2f, 2.35f },
            { 670.0f, 2420.0f, 0.92f, 2.55f },
            { 1560.0f, 0.58f, 3, 9.0f, 0.86f },
            { 47.0f, 8900.0f, 7400.0f, 0.44f, 24.0f, 170.0f, 195.0f, 1180.0f },
            { 94.0f, 1.85f, 74.0f, 2.15f, 0.42f },
            { 2, 860.0f, 4, 11.0f, 0.82f },
            -4.2f, 70.0f, 42.0f, 20.0f, 24.0f, 28.0f, 58.0f, 0.5f, -4.0f, 72.0f,
            {  0.5f,  1.0f,  1.0f,  0.5f,  1.0f,  0.5f,  0.0f,  1.0f },
            { 46.0f, 48.0f, 38.0f, 46.0f, 34.0f, 50.0f, 50.0f, 48.0f },
            { 78.0f, 80.0f, 74.0f, 58.0f, 68.0f, 66.0f, 68.0f, 78.0f },
            { 94.0f, 92.0f, 76.0f, 74.0f, 70.0f, 68.0f, 76.0f, 76.0f },
            kSamplerMPC60, false, 14600.0f, 18.0f, 28.0f, 8.0f, 42.0f, 34.0f, 36.0f
        },

        // 9: Bankroll (MPC3000 Heavyweight Studio Boom Bap)
        {
            "Bankroll", "10 Bankroll",
            { 46.0f, 5.6f, 46.0f, 150.0f, 740.0f, 0.70f, 2400.0f, 2.0f, 0.26f, 6200.0f },
            { 184.0f, 1.60f, 0.68f, 3550.0f, 0.40f, 0.96f, 0.78f, 0.0f, 1.75f },
            { 540.0f, 2050.0f, 0.78f, 1.85f },
            { 1380.0f, 0.48f, 3, 10.0f, 0.88f },
            { 44.0f, 9400.0f, 7800.0f, 0.46f, 25.0f, 185.0f, 210.0f, 1300.0f },
            { 86.0f, 1.55f, 88.0f, 1.65f, 0.30f },
            { 0, 1920.0f, 4, 11.5f, 0.45f },
            -3.8f, 56.0f, 16.0f, 12.0f, 14.0f, 20.0f, 52.0f, 0.0f, 2.0f, 80.0f,
            {  0.0f,  0.5f,  0.0f,  0.5f,  0.5f,  0.5f,  0.0f,  0.0f },
            { 54.0f, 50.0f, 40.0f, 46.0f, 34.0f, 52.0f, 54.0f, 48.0f },
            { 66.0f, 68.0f, 62.0f, 54.0f, 64.0f, 66.0f, 58.0f, 60.0f },
            { 94.0f, 90.0f, 72.0f, 74.0f, 70.0f, 68.0f, 76.0f, 70.0f },
            kSamplerMPC3K, false, 17400.0f, 10.0f, 18.0f, 4.0f, 28.0f, 28.0f, 35.0f
        }
    };

    if (index < 0) index = 0;
    if (index >= kNumKits) index = kNumKits - 1;
    return kKits[index];
}

} // namespace headcrack

#endif // HEADCRACK_KITS_H
