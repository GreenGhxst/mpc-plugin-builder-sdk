// HeadCrack! - 10-Kit Cee-Lo Inspired Boom Bap Drum Instrument for Akai MPC
// Author / Manufacturer: FlippaWave
//
// SPDX-License-Identifier: MIT
//
// Signal flow:
//   MIDI Notes (36..43, wrapped mod 8)
//     -> Cee-Lo "Dice Roll" 3-die micro-variation (pitch, tone, snap, accent)
//     -> 8 Drum Voices (Kick, Snare, Rim, Clap, CHat, OHat [choked by CHat], Tom, Dice/Perc)
//        shaped by the active KitSpec (10 distinct Boom Bap kits) + per-voice Tune/Decay/Char/Level
//     -> Stereo Panning (controlled by Width) & Multi-Out Routing (Main 1-2 / Aux 3-4)
//     -> Per-Bus Boom Bap Character Chain:
//          Hit-Gated Vinyl Dust -> SP-1200/MPC60 Grit (SR + Bit) ->
//          Transformer Punch & Warmth -> Tilt Tone EQ ->
//          Bus Glue Comp -> Master Volume -> Soft Ceiling Limiter
//
// MIDI note map (MPC Bank A Pads 1-8; other notes wrap mod 8):
//   36 = Kick, 37 = Snare, 38 = Rim, 39 = Clap,
//   40 = CHat (chokes OHat), 41 = OHat, 42 = Tom, 43 = Dice (Cee-Lo perc/rattle)
//   Pitch Bend = +/-2 st live kit bend; Mod Wheel (CC 1) = live extra Grit.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/oscillator.h"
#include "dsp/noise.h"
#include "dsp/svf.h"
#include "dsp/onepole.h"
#include "dsp/biquad.h"
#include "dsp/smoother.h"
#include "HeadCrackKits.h"

#include <cmath>
#include <string>
#include <vector>

using namespace mpc::dsp;
using namespace headcrack;

class HeadCrack : public mpc::Plugin
{
public:
    static constexpr int kFirstNote = 36;

    // Permanent parameter layout: NEVER reorder or rename IDs once released.
    // Parameter 0 is Master Volume (harmless when nudged by the MPC host on load).
    enum GlobalParam
    {
        kMaster = 0,     // Master output level (-40..+6 dB)
        kKit,            // Active Cee-Lo Boom Bap kit (10 kits)
        kPunch,          // Analog bus drive & low-mid knock (0..100%)
        kGrit,           // SP-1200 / MPC60 12-bit crunch & SR reduction (0..100%)
        kTone,           // Master boom-bap tilt EQ (-100..+100%)
        kDust,           // Hit-gated vinyl dust & crackle texture (0..100%)
        kDiceRoll,       // Cee-Lo 3-die hit humanizer (0..100%)
        kComp,           // Boom-bap drum bus glue compressor (0..100%)
        kKitTune,        // Global kit tuning offset (-12..+12 st)
        kTightness,      // Global decay scaling (-50..+50%)
        kWidth,          // Stereo spread for hats/rim/clap/tom/dice (0..100%)
        kRouting,        // Output bus routing: All Main / Hats>Aux / Kick>Aux
        kNumGlobalParams
    };

    enum VoiceParam
    {
        kVTune = 0,      // Per-drum pitch offset (-12..+12 st)
        kVDecay,         // Per-drum decay length (0..100%)
        kVChar,          // Per-drum tone/character (Snap/Wire/Tone/Spread/Punch/Shake)
        kVLevel,         // Per-drum mix level (0..100%)
        kParamsPerVoice
    };

    static int voiceParam(int drum, VoiceParam which)
    {
        return kNumGlobalParams + drum * kParamsPerVoice + which;
    }

    static constexpr int kNumParams = kNumGlobalParams + kNumDrums * kParamsPerVoice;

    HeadCrack() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;

        std::vector<std::string> kitNames;
        kitNames.reserve(kNumKits);
        for (int k = 0; k < kNumKits; ++k)
            kitNames.emplace_back(getKitSpec(k).shortName);

        // --- Global parameters (0..11) ---
        addParam(floatParam("master",    "Master",    -40.0f,  6.0f,  -4.0f, "dB", 1));
        addParam(choiceParam("kit",      "Kit",       kitNames, 0));
        addParam(floatParam("punch",     "Punch",       0.0f, 100.0f, 52.0f, "%",  0));
        addParam(floatParam("grit",      "Grit",        0.0f, 100.0f, 38.0f, "%",  0));
        addParam(floatParam("tone",      "Tone",     -100.0f, 100.0f,  0.0f, "%",  0));
        addParam(floatParam("dust",      "Dust",        0.0f, 100.0f, 28.0f, "%",  0));
        addParam(floatParam("dice_roll", "Dice Roll",   0.0f, 100.0f, 32.0f, "%",  0));
        addParam(floatParam("comp",      "Comp",        0.0f, 100.0f, 45.0f, "%",  0));
        addParam(floatParam("kit_tune",  "Kit Tune",  -12.0f,  12.0f,  0.0f, "st", 1));
        addParam(floatParam("tightness", "Tightness", -50.0f,  50.0f,  0.0f, "%",  0));
        addParam(floatParam("width",     "Width",       0.0f, 100.0f, 65.0f, "%",  0));
        addParam(choiceParam("routing",  "Routing",   {"All Main", "Hats>Aux", "Kick>Aux"}, 0));

        // --- Per-voice parameters (12..43), names all <= 11 chars ---
        static const char* const kIds[kNumDrums]       = {"kick", "snare", "rim", "clap", "chat", "ohat", "tom", "dice"};
        static const char* const kNames[kNumDrums]     = {"Kick", "Snare", "Rim", "Clap", "CHat", "OHat", "Tom", "Dice"};
        static const char* const kCharNames[kNumDrums] = {
            "Kick Snap", "Snare Wire", "Rim Tone", "Clap Spread",
            "CHat Tone", "OHat Tone", "Tom Punch", "Dice Shake"
        };

        const KitSpec& initKit = getKitSpec(0);
        for (int d = 0; d < kNumDrums; ++d)
        {
            std::string tuneId  = std::string(kIds[d]) + "_tune";
            std::string decayId = std::string(kIds[d]) + "_decay";
            std::string charId  = std::string(kIds[d]) + "_char";
            std::string levelId = std::string(kIds[d]) + "_level";

            std::string tuneName  = std::string(kNames[d]) + " Tune";
            std::string decayName = std::string(kNames[d]) + " Decay";
            std::string levelName = std::string(kNames[d]) + " Level";

            addParam(floatParam(tuneId.c_str(),  tuneName.c_str(),  -12.0f, 12.0f, initKit.voiceTune[d],  "st", 1));
            addParam(floatParam(decayId.c_str(), decayName.c_str(),   0.0f, 100.0f, initKit.voiceDecay[d], "%", 0));
            addParam(floatParam(charId.c_str(),  kCharNames[d],       0.0f, 100.0f, initKit.voiceChar[d],  "%", 0));
            addParam(floatParam(levelId.c_str(), levelName.c_str(),   0.0f, 100.0f, initKit.voiceLevel[d], "%", 0));
        }

        // --- 10 Built-in Cee-Lo Boom Bap Kit Programs ---
        for (int k = 0; k < kNumKits; ++k)
        {
            const KitSpec& ks = getKitSpec(k);
            std::vector<float> vals((size_t)kNumParams, 0.0f);
            vals[kMaster]    = ks.defMaster;
            vals[kKit]       = (float)k;
            vals[kPunch]     = ks.defPunch;
            vals[kGrit]      = ks.defGrit;
            vals[kTone]      = ks.defTone;
            vals[kDust]      = ks.defDust;
            vals[kDiceRoll]  = ks.defDiceRoll;
            vals[kComp]      = ks.defComp;
            vals[kKitTune]   = ks.defKitTune;
            vals[kTightness] = ks.defTightness;
            vals[kWidth]     = ks.defWidth;
            vals[kRouting]   = 0.0f;
            for (int d = 0; d < kNumDrums; ++d)
            {
                vals[(size_t)voiceParam(d, kVTune)]  = ks.voiceTune[d];
                vals[(size_t)voiceParam(d, kVDecay)] = ks.voiceDecay[d];
                vals[(size_t)voiceParam(d, kVChar)]  = ks.voiceChar[d];
                vals[(size_t)voiceParam(d, kVLevel)] = ks.voiceLevel[d];
            }
            addProgram(ks.programName, std::move(vals));
        }
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sr_ = sampleRate > 8000.0 ? sampleRate : 44100.0;
        for (int d = 0; d < kNumDrums; ++d)
            voices_[d].prepare((DrumType)d, sr_, 0x45600001u + (uint32_t)d * 7919u);

        mainBus_.prepare(sr_, 0xCEE10001u);
        auxBus_.prepare(sr_, 0xCEE10002u);

        masterSmoother_.setTime(10.0f, sr_);
        masterSmoother_.snap(dbToGain(get(kMaster)));
        punchSmoother_.setTime(15.0f, sr_);
        punchSmoother_.snap(get(kPunch) * 0.01f);
        gritSmoother_.setTime(15.0f, sr_);
        gritSmoother_.snap(get(kGrit) * 0.01f);
        dustSmoother_.setTime(25.0f, sr_);
        dustSmoother_.snap(get(kDust) * 0.01f);
        compSmoother_.setTime(20.0f, sr_);
        compSmoother_.snap(get(kComp) * 0.01f);

        diceRng_.reseed(0x456C3310u);
        pitchBendSemis_ = 0.0f;
        modWheelGrit_   = 0.0f;
        lastTone_       = -999.0f;
        lastPunchEq_    = -999.0f;
        reset();
    }

    void reset() override
    {
        for (auto& v : voices_) v.kill();
        mainBus_.reset();
        auxBus_.reset();
        masterSmoother_.snap(dbToGain(get(kMaster)));
        punchSmoother_.snap(get(kPunch) * 0.01f);
        gritSmoother_.snap(get(kGrit) * 0.01f);
        dustSmoother_.snap(get(kDust) * 0.01f);
        compSmoother_.snap(get(kComp) * 0.01f);
        pitchBendSemis_ = 0.0f;
        modWheelGrit_   = 0.0f;
        lastTone_       = -999.0f;
        lastPunchEq_    = -999.0f;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int numFrames = ctx.numFrames;
        if (numFrames <= 0 || ctx.outputs == nullptr || ctx.numOutputs < 1) return;

        // Read block parameters once (cheap atomics)
        activeKit_   = clamp(getInt(kKit), 0, kNumKits - 1);
        routing_     = clamp(getInt(kRouting), 0, 2);
        kitTune_     = get(kKitTune);
        tightness_   = get(kTightness) * 0.01f;   // -0.5 .. +0.5
        width_       = get(kWidth) * 0.01f;       // 0 .. 1
        diceRollAmt_ = get(kDiceRoll) * 0.01f;    // 0 .. 1

        const float toneParam  = get(kTone) * 0.01f;   // -1 .. +1
        const float punchParam = get(kPunch) * 0.01f;
        const float gritParam  = clamp(get(kGrit) * 0.01f + modWheelGrit_ * 0.55f, 0.0f, 1.0f);

        masterSmoother_.setTarget(dbToGain(get(kMaster)));
        punchSmoother_.setTarget(punchParam);
        gritSmoother_.setTarget(gritParam);
        dustSmoother_.setTarget(get(kDust) * 0.01f);
        compSmoother_.setTarget(get(kComp) * 0.01f);

        // Update block-rate bus EQ coefficients only when Tone or Punch changed
        if (std::fabs(toneParam - lastTone_) > 0.002f || std::fabs(punchParam - lastPunchEq_) > 0.002f)
        {
            lastTone_    = toneParam;
            lastPunchEq_ = punchParam;
            const float lowDb   = -toneParam * 4.5f + punchParam * 3.2f;
            const float highDb  =  toneParam * 5.0f - (1.0f - std::fabs(toneParam)) * 0.4f;
            const BiquadCoeffs lowC  = BiquadCoeffs::lowShelf(sr_, 135.0f, 0.72f, lowDb);
            const BiquadCoeffs highC = BiquadCoeffs::highShelf(sr_, 3400.0f, 0.707f, highDb);
            mainBus_.setToneCoeffs(lowC, highC);
            auxBus_.setToneCoeffs(lowC, highC);
        }

        // Sample-accurate MIDI dispatch + voice rendering
        int pos = 0;
        for (int e = 0; e < ctx.numMidiEvents; ++e)
        {
            const mpc::MidiEvent& ev = ctx.midi[e];
            if (ev.sampleOffset > pos)
            {
                renderVoices(ctx, pos, ev.sampleOffset);
                pos = ev.sampleOffset;
            }
            handleMidi(ev);
        }
        renderVoices(ctx, pos, numFrames);

        // Apply Boom Bap character bus processing on Main (0,1) and optionally Aux (2,3)
        const bool stereoMain = ctx.numOutputs >= 2 && ctx.outputs[1] != nullptr;
        const bool useAux     = ctx.numOutputs >= 4 && routing_ != 0 &&
                                ctx.outputs[2] != nullptr && ctx.outputs[3] != nullptr;

        float* mainL = ctx.outputs[0];
        float* mainR = stereoMain ? ctx.outputs[1] : nullptr;
        float* auxL  = useAux ? ctx.outputs[2] : nullptr;
        float* auxR  = useAux ? ctx.outputs[3] : nullptr;

        for (int i = 0; i < numFrames; ++i)
        {
            const float master = masterSmoother_.process();
            const float punch  = punchSmoother_.process();
            const float grit   = gritSmoother_.process();
            const float dust   = dustSmoother_.process();
            const float comp   = compSmoother_.process();

            float l = mainL[i];
            float r = mainR ? mainR[i] : l;
            mainBus_.processSample(l, r, punch, grit, dust, comp, master);
            mainL[i] = l;
            if (mainR) mainR[i] = r;

            if (useAux)
            {
                float al = auxL[i];
                float ar = auxR[i];
                auxBus_.processSample(al, ar, punch, grit, dust, comp, master);
                auxL[i] = al;
                auxR[i] = ar;
            }
        }
    }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "HeadCrack!";
        info.vendor       = "FlippaWave";
        info.uniqueId     = MPC_FOURCC(kUid[0], kUid[1], kUid[2], kUid[3]);
        info.version      = 1000;
        info.isInstrument = true;
        info.numInputs    = 0;
        info.numOutputs   = 4;
        info.tailSamples  = 0;
        return info;
    }

    static constexpr char kUid[5] = "Ftxf";

    // =========================================================================
    // Cee-Lo 3-Die Roll result for per-hit analog/sampler micro-humanization
    // =========================================================================
    struct DiceHit
    {
        float pitchOffsetSt = 0.0f;   // subtle semitone drift
        float toneScale     = 1.0f;   // subtle filter/brightness scaling
        float timingScale   = 1.0f;   // subtle burst/flam timing scaling
        float accentGain    = 1.0f;   // subtle dynamic humanization + 4-5-6/Trips boost
    };

    DiceHit rollCeeLo(float amount)
    {
        DiceHit h;
        if (amount <= 0.001f) return h;

        const int d1 = 1 + (int)(diceRng_.next() % 6u);
        const int d2 = 1 + (int)(diceRng_.next() % 6u);
        const int d3 = 1 + (int)(diceRng_.next() % 6u);

        // Map each die (1..6) to [-1, +1]
        const float n1 = ((float)d1 - 3.5f) * (1.0f / 2.5f);
        const float n2 = ((float)d2 - 3.5f) * (1.0f / 2.5f);
        const float n3 = ((float)d3 - 3.5f) * (1.0f / 2.5f);

        h.pitchOffsetSt = n1 * 0.42f * amount;
        h.toneScale     = 1.0f + n2 * 0.22f * amount;
        h.timingScale   = 1.0f + n3 * 0.24f * amount;
        h.accentGain    = 1.0f + n3 * 0.09f * amount;

        // Cee-Lo Easter egg: natural 4-5-6 ("HeadCrack!") or Trips adds subtle pocket punch
        const bool isTrips = (d1 == d2 && d2 == d3);
        const bool is456   = ((d1 + d2 + d3) == 15 && (d1 * d2 * d3) == 120);
        if (isTrips || is456)
            h.accentGain *= (1.0f + 0.07f * amount);

        return h;
    }

    // =========================================================================
    // Single Drum Voice (Boom Bap Acoustic/Vintage-Sampler Synthesis)
    // =========================================================================
    struct DrumVoice
    {
        DrumType type = kKick;
        double sr = 44100.0;
        bool active = false;

        float basePan = 0.0f;
        float gain = 0.0f;
        float vel = 1.0f;
        float charParam = 0.5f;

        // Envelopes & attack anti-click ramp
        float amp = 0.0f, ampCoef = 0.0f;
        float pitchEnv = 0.0f, pitchCoef = 0.0f;
        float noiseEnv = 0.0f, noiseCoef = 0.0f;
        float clickEnv = 0.0f, clickCoef = 0.0f;
        float attackRamp = 1.0f, attackInc = 1.0f;

        // Smooth choke (for Open Hat choked by Closed Hat)
        bool  choking = false;
        float chokeGain = 1.0f, chokeCoef = 0.99f;

        // Timbre parameters latched on trigger
        float baseHz = 50.0f;
        float sweepMult = 4.0f;
        float subHarm = 0.2f;
        float drive = 1.8f;
        float bodyMix = 0.6f;
        float wireMix = 0.9f;
        float clickAmt = 0.5f;
        float airMix = 0.4f;
        float tailMix = 0.85f;
        int   diceMode = 0;
        float diceMetalMix = 0.35f;

        // Multi-burst timers (Clap, Snare flam, Dice tumble)
        int   burstsLeft = 0;
        int   burstTimer = 0;
        int   burstInterval = 441;
        int   flamDelay = 0;

        // Oscillators, noise, filters
        WavetableSine sine, sine2;
        WhiteNoise white;
        PinkNoise pink;
        SVF svf;
        SVF svf2;
        OnePoleLP lp;
        OnePoleHP hp;
        float phases[6] = {0, 0, 0, 0, 0, 0};
        float incs[6]   = {0, 0, 0, 0, 0, 0};

        void prepare(DrumType t, double sampleRate, uint32_t seed)
        {
            type = t;
            sr = sampleRate;
            sine.setSampleRate(sr);
            sine2.setSampleRate(sr);
            svf.setSampleRate(sr);
            svf2.setSampleRate(sr);
            white.reseed(seed);
            pink.reseed(seed ^ 0x5A5A5A5Au);
            chokeCoef = decayCoef(3.5f);

            // Classic Boom Bap stereo image: Kick/Snare dead center, others tasteful stereo
            static const float kPans[kNumDrums] = {
                0.0f,   // Kick
                0.0f,   // Snare
                0.24f,  // Rim
               -0.20f,  // Clap
               -0.36f,  // CHat
                0.34f,  // OHat
               -0.28f,  // Tom
                0.44f   // Dice
            };
            basePan = kPans[t];
            kill();
        }

        void kill()
        {
            active = false;
            choking = false;
            amp = pitchEnv = noiseEnv = clickEnv = 0.0f;
            chokeGain = 1.0f;
            burstsLeft = 0;
            flamDelay = 0;
            svf.reset();
            svf2.reset();
            lp.reset();
            hp.reset();
            pink.reset();
        }

        void choke()
        {
            if (active) choking = true;
        }

        float decayCoef(float ms) const
        {
            const float safeMs = ms < 1.5f ? 1.5f : ms;
            return std::exp(-6.9078f / (0.001f * safeMs * (float)sr));
        }

        void setMetal(float base)
        {
            static const float kRatios[6] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
            for (int k = 0; k < 6; ++k)
                incs[k] = clamp(base * kRatios[k] * 2.5f / (float)sr, 0.0001f, 0.48f);
        }

        float processMetal(int count)
        {
            float s = 0.0f;
            for (int k = 0; k < count; ++k)
            {
                s += phases[k] < 0.5f ? 1.0f : -1.0f;
                phases[k] += incs[k];
                if (phases[k] >= 1.0f) phases[k] -= 1.0f;
            }
            return s / (float)count;
        }

        void trigger(const KitSpec& kit, float tuneSt, float decay01, float char01,
                     float velocity01, float level01, float tightness, const DiceHit& dice)
        {
            active = true;
            choking = false;
            chokeGain = 1.0f;

            vel = clamp(velocity01, 0.05f, 1.0f);
            charParam = clamp(char01, 0.0f, 1.0f);
            gain = clamp(level01, 0.0f, 1.0f) * (0.24f + 0.76f * vel) * dice.accentGain;

            // Global tightness scales decay from 0.45x (-50%) to 1.65x (+50%)
            const float tightMult = tightness >= 0.0f ? (1.0f + tightness * 1.3f) : (1.0f + tightness * 1.1f);
            const float totalTune = clamp(tuneSt + dice.pitchOffsetSt, -24.0f, 24.0f);
            const float pitchRatio = semitonesToRatio(totalTune);
            const float toneMod = clamp(dice.toneScale * (0.85f + 0.30f * vel), 0.5f, 1.6f);

            amp = 1.0f;
            pitchEnv = 1.0f;
            noiseEnv = 1.0f;
            clickEnv = 1.0f;
            attackRamp = 0.0f;
            attackInc = 1.0f / std::fmax(1.0f, 0.0004f * (float)sr); // 0.4ms click-free onset
            burstsLeft = 0;
            flamDelay = 0;

            switch (type)
            {
                case kKick:
                {
                    const KickSpec& ks = kit.kick;
                    baseHz    = clamp(ks.baseHz * pitchRatio, 24.0f, 240.0f);
                    sweepMult = ks.sweepMult * lerp(0.65f, 1.35f, charParam);
                    subHarm   = ks.subHarm;
                    drive     = ks.bodyDrive * lerp(0.75f, 1.35f, charParam);
                    clickAmt  = ks.clickAmt * lerp(0.25f, 1.55f, charParam);

                    const float decMs = lerp(ks.minDecayMs, ks.maxDecayMs, decay01) * tightMult;
                    ampCoef   = decayCoef(decMs);
                    pitchCoef = decayCoef(ks.sweepMs * lerp(0.8f, 1.2f, 1.0f - charParam));
                    clickCoef = decayCoef(7.5f);
                    noiseCoef = decayCoef(14.0f);

                    sine.setFrequency(baseHz);
                    sine2.setFrequency(baseHz * 2.0f);
                    sine.resetPhase(0.0f);
                    sine2.resetPhase(0.0f);
                    svf.reset();
                    svf.set(clamp(ks.clickHz * toneMod * lerp(0.7f, 1.35f, charParam), 400.0f, 8000.0f), 0.35f);
                    lp.setCutoff(clamp(ks.lpHz * toneMod, 900.0f, 12000.0f), sr);
                    break;
                }

                case kSnare:
                {
                    const SnareSpec& ss = kit.snare;
                    baseHz   = clamp(ss.bodyHz * pitchRatio, 90.0f, 520.0f);
                    bodyMix  = ss.bodyMix;
                    wireMix  = ss.wireMix * lerp(0.25f, 1.65f, charParam);
                    clickAmt = ss.crackAmt * lerp(0.6f, 1.3f, charParam);
                    drive    = ss.drive;

                    const float bodyMs = lerp(85.0f, 340.0f, decay01) * tightMult;
                    const float wireMs = lerp(95.0f, 520.0f, decay01) * tightMult;
                    ampCoef   = decayCoef(bodyMs);
                    noiseCoef = decayCoef(wireMs);
                    pitchCoef = decayCoef(32.0f);
                    clickCoef = decayCoef(5.5f);

                    // Subtle optional pocket flam on loose boom-bap kits
                    flamDelay = (ss.flamMs > 0.2f)
                        ? (int)(ss.flamMs * dice.timingScale * 0.001f * (float)sr)
                        : 0;

                    sine.setFrequency(baseHz);
                    sine2.setFrequency(baseHz * ss.overtoneRatio);
                    sine.resetPhase(0.0f);
                    sine2.resetPhase(0.15f);
                    svf.reset();
                    svf.set(clamp(ss.wireHz * toneMod * lerp(0.72f, 1.32f, charParam), 900.0f, 10000.0f), ss.wireQ);
                    hp.setCutoff(clamp(1600.0f * toneMod, 800.0f, 5500.0f), sr);
                    break;
                }

                case kRim:
                {
                    const RimSpec& rs = kit.rim;
                    baseHz   = clamp(rs.mode1Hz * pitchRatio, 180.0f, 1800.0f);
                    clickAmt = rs.clickAmt;
                    drive    = rs.drive;
                    bodyMix  = lerp(0.85f, 0.45f, charParam);
                    wireMix  = lerp(0.35f, 1.15f, charParam);

                    const float decMs = lerp(24.0f, 165.0f, decay01) * tightMult;
                    ampCoef   = decayCoef(decMs);
                    clickCoef = decayCoef(4.5f);
                    noiseCoef = decayCoef(decMs * 0.7f);
                    pitchCoef = decayCoef(16.0f);

                    sine.setFrequency(baseHz);
                    sine2.setFrequency(clamp(rs.mode2Hz * pitchRatio * lerp(0.8f, 1.25f, charParam), 400.0f, 7000.0f));
                    sine.resetPhase(0.0f);
                    sine2.resetPhase(0.25f);
                    svf.reset();
                    svf.set(clamp(rs.mode2Hz * 0.85f * toneMod, 600.0f, 8000.0f), 0.58f);
                    break;
                }

                case kClap:
                {
                    const ClapSpec& cs = kit.clap;
                    tailMix   = cs.tailMix;
                    ampCoef   = decayCoef(16.0f);
                    noiseCoef = decayCoef(lerp(110.0f, 640.0f, decay01) * tightMult);
                    burstsLeft    = cs.burstCount;
                    const float spacingMs = cs.burstMs * lerp(0.55f, 1.65f, charParam) * dice.timingScale;
                    burstInterval = (int)std::fmax(80.0f, spacingMs * 0.001f * (float)sr);
                    burstTimer    = burstInterval;

                    svf.reset();
                    svf.set(clamp(cs.bpHz * pitchRatio * toneMod, 500.0f, 5500.0f), cs.bpQ);
                    hp.setCutoff(550.0f, sr);
                    break;
                }

                case kCHat:
                case kOHat:
                {
                    const HatSpec& hs = kit.hat;
                    const float decMs = (type == kCHat)
                        ? lerp(hs.closedMinMs, hs.closedMaxMs, decay01) * tightMult
                        : lerp(hs.openMinMs,   hs.openMaxMs,   decay01) * tightMult;
                    ampCoef   = decayCoef(decMs);
                    clickCoef = decayCoef(5.0f);
                    noiseCoef = ampCoef;
                    airMix    = hs.airMix;

                    const float bright = lerp(0.68f, 1.38f, charParam) * toneMod;
                    setMetal(clamp(hs.metalBaseHz * pitchRatio, 18.0f, 140.0f));
                    svf.reset();
                    svf.set(clamp(hs.bpHz * bright, 2500.0f, 15500.0f), 0.32f);
                    hp.setCutoff(clamp(hs.hpHz * lerp(0.75f, 1.25f, charParam), 2200.0f, 13000.0f), sr);
                    break;
                }

                case kTom:
                {
                    const TomSpec& ts = kit.tom;
                    baseHz    = clamp(ts.baseHz * pitchRatio, 40.0f, 340.0f);
                    sweepMult = ts.sweepMult * lerp(0.6f, 1.55f, charParam);
                    drive     = ts.drive * lerp(0.8f, 1.4f, charParam);
                    clickAmt  = ts.skinAmt * lerp(0.5f, 1.4f, charParam);

                    ampCoef   = decayCoef(lerp(130.0f, 760.0f, decay01) * tightMult);
                    pitchCoef = decayCoef(ts.sweepMs);
                    noiseCoef = decayCoef(26.0f);

                    sine.setFrequency(baseHz);
                    sine2.setFrequency(baseHz * 1.98f);
                    sine.resetPhase(0.0f);
                    sine2.resetPhase(0.0f);
                    svf.reset();
                    svf.set(clamp(baseHz * 5.0f * toneMod, 250.0f, 3500.0f), 0.25f);
                    break;
                }

                case kDice:
                default:
                {
                    // Cee-Lo Dice Rattle / Street Shaker / Concrete Metallic Perc
                    const DiceSpec& ds = kit.dice;
                    diceMode     = ds.mode;
                    diceMetalMix = ds.metallicMix;

                    const float decMs = lerp(65.0f, 440.0f, decay01) * tightMult;
                    ampCoef   = decayCoef(18.0f);
                    noiseCoef = decayCoef(decMs);
                    clickCoef = decayCoef(11.0f);

                    // Grain bursts simulate tumbling dice bouncing on concrete
                    burstsLeft = clamp((int)std::lround((float)ds.grainCount * lerp(0.5f, 1.5f, charParam)), 2, 7);
                    const float gMs = ds.grainMs * lerp(0.65f, 1.45f, charParam) * dice.timingScale;
                    burstInterval = (int)std::fmax(120.0f, gMs * 0.001f * (float)sr);
                    burstTimer    = burstInterval;

                    const float f = clamp(ds.toneHz * pitchRatio * toneMod, 300.0f, 7500.0f);
                    incs[0] = clamp(f / (float)sr, 0.001f, 0.45f);
                    incs[1] = clamp((f * 1.44f) / (float)sr, 0.001f, 0.45f);
                    phases[0] = phases[1] = 0.0f;

                    svf.reset();
                    svf.set(f, diceMode == 1 ? 0.28f : 0.58f);
                    svf2.reset();
                    svf2.set(clamp(f * 1.25f, 350.0f, 9000.0f), 0.38f);
                    hp.setCutoff(diceMode == 1 ? 3200.0f : 1100.0f, sr);
                    break;
                }
            }
        }

        float process()
        {
            if (!active) return 0.0f;

            float y = 0.0f;
            switch (type)
            {
                case kKick:
                {
                    const float curHz = baseHz * (1.0f + sweepMult * pitchEnv);
                    sine.setFrequency(curHz);
                    sine2.setFrequency(curHz * 2.0f);

                    const float body = (sine.process() + sine2.process() * subHarm * pitchEnv) * amp;
                    const float knock = svf.process(white.process(), SVF::Mode::Bandpass) * clickEnv * clickAmt * 1.4f;
                    const float sat = fastTanh((body * drive) + knock);
                    y = lp.process(sat) * 0.92f;

                    pitchEnv *= pitchCoef;
                    clickEnv *= clickCoef;
                    noiseEnv *= noiseCoef;
                    amp      *= ampCoef;
                    break;
                }

                case kSnare:
                {
                    // Optional subtle pre-snap brush before main flam hit
                    if (flamDelay > 0)
                    {
                        --flamDelay;
                        const float pre = svf.process(white.process(), SVF::Mode::Bandpass) * 0.22f;
                        y = pre;
                    }
                    else
                    {
                        sine.setFrequency(baseHz * (1.0f + 0.65f * pitchEnv));
                        const float shell = (sine.process() * 0.72f + sine2.process() * 0.28f) * amp * bodyMix;
                        const float w = white.process();
                        const float p = pink.process();
                        const float wireIn = w * 0.65f + p * 0.55f;
                        const float wire = svf.process(wireIn, SVF::Mode::Bandpass) * noiseEnv * wireMix * 1.35f;
                        const float crack = hp.process(w) * clickEnv * clickAmt * 0.85f;
                        y = fastTanh((shell + wire + crack) * drive * 0.72f);

                        pitchEnv *= pitchCoef;
                        clickEnv *= clickCoef;
                        noiseEnv *= noiseCoef;
                        amp      *= ampCoef;
                    }
                    break;
                }

                case kRim:
                {
                    sine.setFrequency(baseHz * (1.0f + 0.22f * pitchEnv));
                    const float wood  = (sine.process() * bodyMix + sine2.process() * 0.45f) * amp;
                    const float bp    = svf.process(white.process(), SVF::Mode::Bandpass);
                    const float stick = bp * clickEnv * clickAmt * 2.2f;
                    const float ring  = bp * noiseEnv * wireMix * 0.35f;
                    y = fastTanh((wood + stick + ring) * drive * 0.7f);

                    pitchEnv *= pitchCoef;
                    clickEnv *= clickCoef;
                    noiseEnv *= noiseCoef;
                    amp      *= ampCoef;
                    break;
                }

                case kClap:
                {
                    const float n = hp.process(svf.process(white.process(), SVF::Mode::Bandpass)) * 2.4f;
                    if (burstsLeft > 0)
                    {
                        y = n * amp;
                        amp *= ampCoef;
                        if (--burstTimer <= 0)
                        {
                            amp = 0.88f + 0.12f * (float)(burstsLeft & 1);
                            burstTimer = burstInterval;
                            --burstsLeft;
                        }
                    }
                    else
                    {
                        y = n * noiseEnv * tailMix;
                        noiseEnv *= noiseCoef;
                        amp = noiseEnv;
                    }
                    y = fastTanh(y * 1.15f);
                    break;
                }

                case kCHat:
                case kOHat:
                {
                    const float m = processMetal(6);
                    const float air = white.process();
                    const float mix = m * (1.0f - airMix) + air * airMix;
                    const float shaped = hp.process(svf.process(mix, SVF::Mode::Bandpass));
                    const float chick = (type == kCHat) ? (1.0f + 0.65f * clickEnv) : (1.0f + 0.30f * clickEnv);
                    y = shaped * amp * chick * 1.65f;
                    clickEnv *= clickCoef;
                    amp      *= ampCoef;
                    noiseEnv  = amp;
                    break;
                }

                case kTom:
                {
                    const float curHz = baseHz * (1.0f + sweepMult * pitchEnv);
                    sine.setFrequency(curHz);
                    sine2.setFrequency(curHz * 1.98f);
                    const float body = (sine.process() * 0.82f + sine2.process() * 0.18f) * amp;
                    const float skin = svf.process(white.process(), SVF::Mode::Bandpass) * noiseEnv * clickAmt;
                    y = fastTanh((body + skin) * drive * 0.78f);

                    pitchEnv *= pitchCoef;
                    noiseEnv *= noiseCoef;
                    amp      *= ampCoef;
                    break;
                }

                case kDice:
                default:
                {
                    // Multi-grain tumbling dice clacks / street shaker / concrete metallic perc
                    const float w = white.process();
                    const float clack = svf.process(w, SVF::Mode::Bandpass) * 1.9f;
                    const float bell  = svf2.process(processMetal(2), SVF::Mode::Bandpass) * 1.55f;

                    float grain = 0.0f;
                    if (burstsLeft > 0)
                    {
                        grain = amp;
                        amp *= ampCoef;
                        if (--burstTimer <= 0)
                        {
                            // Each bounce gets slightly quieter and tighter like dice settling
                            amp = 0.55f + 0.10f * (float)burstsLeft;
                            burstInterval = (int)((float)burstInterval * 0.82f);
                            if (burstInterval < 90) burstInterval = 90;
                            burstTimer = burstInterval;
                            --burstsLeft;
                        }
                    }

                    if (diceMode == 0)
                    {
                        // Dice-in-cup rattle + crisp wooden clack
                        y = (clack * (0.65f * grain + 0.45f * noiseEnv) + bell * diceMetalMix * noiseEnv * 0.5f);
                    }
                    else if (diceMode == 1)
                    {
                        // Crisp boom-bap street shaker
                        y = hp.process(w) * (0.55f * grain + 0.65f * noiseEnv) * 1.15f +
                            clack * 0.30f * grain;
                    }
                    else
                    {
                        // Concrete metallic cowbell + rattling dice grains
                        y = bell * diceMetalMix * noiseEnv * 1.35f + clack * (0.55f * grain + 0.25f * noiseEnv);
                    }

                    y = fastTanh(y * 1.15f);
                    noiseEnv *= noiseCoef;
                    clickEnv *= clickCoef;
                    break;
                }
            }

            // Click-free onset ramp
            if (attackRamp < 1.0f)
            {
                attackRamp += attackInc;
                if (attackRamp > 1.0f) attackRamp = 1.0f;
                y *= attackRamp;
            }

            // Smooth anti-click choke fade (e.g. CHat choking OHat)
            if (choking)
            {
                chokeGain *= chokeCoef;
                y *= chokeGain;
                if (chokeGain < 0.001f) active = false;
            }

            // Auto-sleep below -60 dB to save MPC ARM CPU
            if (flamDelay == 0 && burstsLeft == 0 && amp < 0.0008f && noiseEnv < 0.0008f)
                active = false;

            return y * gain;
        }
    };

    // =========================================================================
    // Per-Bus Boom Bap Character Chain (Dust -> SP Grit -> Punch -> Tone -> Comp)
    // =========================================================================
    struct BusFX
    {
        double sr = 44100.0;

        // Vinyl dust (hit-gated so idle silence stays digital 0.0)
        PinkNoise dustPinkL, dustPinkR;
        Xorshift32 popRng;
        OnePoleLP popLpL, popLpR;
        float dustGate = 0.0f;
        float dustAttCoef = 0.01f, dustRelCoef = 0.0002f;

        // SP-1200 / MPC60 sample-rate & bit crunch
        float srhPhase = 0.0f;
        float heldL = 0.0f, heldR = 0.0f;
        OnePoleLP dacLpL, dacLpR;

        // Punch DC blockers & Tilt Tone shelves
        DCBlocker dcL, dcR;
        StereoBiquad lowShelf, highShelf;

        // Bus glue compressor envelope
        float compEnv = 0.0f;
        float compAttCoef = 0.01f, compRelCoef = 0.0005f;

        void prepare(double sampleRate, uint32_t seed)
        {
            sr = sampleRate;
            dustPinkL.reseed(seed);
            dustPinkR.reseed(seed ^ 0xA5A51234u);
            popRng.reseed(seed ^ 0x13579BDFu);

            popLpL.setCutoff(3800.0f, sr);
            popLpR.setCutoff(3800.0f, sr);
            dacLpL.setCutoff(12500.0f, sr);
            dacLpR.setCutoff(12500.0f, sr);
            dcL.prepare(sr, 12.0f);
            dcR.prepare(sr, 12.0f);

            dustAttCoef = onePoleCoeff(2.5f, sr);
            dustRelCoef = onePoleCoeff(210.0f, sr);
            compAttCoef = onePoleCoeff(3.5f, sr);
            compRelCoef = onePoleCoeff(68.0f, sr);

            lowShelf.setCoeffs(BiquadCoeffs::identity());
            highShelf.setCoeffs(BiquadCoeffs::identity());
            reset();
        }

        void reset()
        {
            dustPinkL.reset();
            dustPinkR.reset();
            popLpL.reset();
            popLpR.reset();
            dacLpL.reset();
            dacLpR.reset();
            dcL.reset();
            dcR.reset();
            lowShelf.reset();
            highShelf.reset();
            dustGate = 0.0f;
            srhPhase = 0.0f;
            heldL = heldR = 0.0f;
            compEnv = 0.0f;
        }

        void setToneCoeffs(const BiquadCoeffs& lo, const BiquadCoeffs& hi)
        {
            lowShelf.setCoeffs(lo);
            highShelf.setCoeffs(hi);
        }

        void processSample(float& l, float& r, float punch, float grit, float dust, float comp, float master)
        {
            // 1. Hit-gated Vinyl Dust & Crackle (adds crate warmth during hits, decays to pure silence)
            const float rawPeak = std::fmax(std::fabs(l), std::fabs(r));
            const float gateTarget = rawPeak > 0.0005f ? 1.0f : 0.0f;
            const float gCoef = gateTarget > dustGate ? dustAttCoef : dustRelCoef;
            dustGate += gCoef * (gateTarget - dustGate);
            if (dustGate < 0.0004f) dustGate = 0.0f;

            if (dust > 0.001f && dustGate > 0.0f)
            {
                const float hissL = dustPinkL.process();
                const float hissR = dustPinkR.process();
                float popL = 0.0f, popR = 0.0f;
                const uint32_t rnd = popRng.next();
                // Sparse tiny vinyl specks (~4-10 pops/sec when dust is high)
                if ((rnd & 0xFFFFu) < (uint32_t)(dust * 18.0f))
                {
                    const float amp = ((float)((rnd >> 16) & 0xFFu) * (1.0f / 255.0f) - 0.5f) * 0.45f;
                    if (rnd & 0x1000000u) popL = amp; else popR = amp;
                }
                const float crkL = popLpL.process(popL);
                const float crkR = popLpR.process(popR);
                const float env = dust * dustGate;
                l += (hissL * 0.022f + crkL * 0.35f) * env;
                r += (hissR * 0.022f + crkR * 0.35f) * env;
            }

            // 2. SP-1200 / MPC60 Vintage Grit (fractional SR reduction + 12-to-8-bit crush)
            if (grit > 0.002f)
            {
                // Effective sample rate sweeps smoothly from full sr down to ~13 kHz
                const float step = lerp(1.0f, clamp(13200.0f / (float)sr, 0.18f, 1.0f), grit * grit);
                srhPhase += step;
                if (srhPhase >= 1.0f)
                {
                    srhPhase -= 1.0f;
                    // Bit quantization: 12-bit at moderate grit down to ~8.5-bit at max
                    const float levels = lerp(4096.0f, 220.0f, grit);
                    const float invLevels = 1.0f / levels;
                    heldL = std::round(l * levels) * invLevels;
                    heldR = std::round(r * levels) * invLevels;
                }
                // Warm DAC reconstruction smoothing blends smoothly with dry
                const float crunchedL = flushDenormal(dacLpL.process(heldL));
                const float crunchedR = flushDenormal(dacLpR.process(heldR));
                const float wet = clamp(grit * 1.15f, 0.0f, 1.0f);
                l = lerp(l, crunchedL, wet);
                r = lerp(r, crunchedR, wet);
            }
            else
            {
                heldL = l;
                heldR = r;
            }

            // 3. Analog Transformer Punch (asymmetric soft saturation + DC removal)
            if (punch > 0.002f)
            {
                const float drive = 1.0f + punch * 2.25f;
                const float bias  = 0.055f * punch;
                const float invNorm = 1.0f / (1.0f + punch * 0.42f);
                l = flushDenormal(dcL.process(fastTanh(l * drive + bias) - fastTanh(bias)) * invNorm);
                r = flushDenormal(dcR.process(fastTanh(r * drive + bias) - fastTanh(bias)) * invNorm);
            }

            // 4. Master Tilt Tone & Punch Shelf EQ (reset tiny tail decay below -120 dB)
            lowShelf.process(l, r);
            highShelf.process(l, r);
            l = flushDenormal(l);
            r = flushDenormal(r);

            // 5. Boom Bap Bus Glue Compressor (algebraic soft-knee, zero pow/exp per sample)
            if (comp > 0.002f)
            {
                const float pk = std::fmax(std::fabs(l), std::fabs(r));
                const float c = pk > compEnv ? compAttCoef : compRelCoef;
                compEnv = flushDenormal(compEnv + c * (pk - compEnv));
                const float thresh = lerp(0.80f, 0.24f, comp);
                const float over = compEnv > thresh ? (compEnv - thresh) : 0.0f;
                const float ratio = 1.0f + comp * 4.2f;
                const float gainRed = 1.0f / (1.0f + over * ratio * 1.85f);
                const float makeup = 1.0f + comp * 0.58f;
                const float g = gainRed * makeup;
                l *= g;
                r *= g;
            }

            // 6. Master Volume + Smooth Safety Soft-Ceiling (prevents clipping > 0 dBFS)
            l = flushDenormal(fastTanh(l * master * 0.92f) * 0.95f);
            r = flushDenormal(fastTanh(r * master * 0.92f) * 0.95f);

            // Snap ultra-quiet filter ring (< -140 dB) to exact 0.0 to keep tails denormal-free
            if (std::fabs(l) < 1.0e-7f && rawPeak == 0.0f && dustGate == 0.0f) l = 0.0f;
            if (std::fabs(r) < 1.0e-7f && rawPeak == 0.0f && dustGate == 0.0f) r = 0.0f;
        }
    };

    void handleMidi(const mpc::MidiEvent& ev)
    {
        if (ev.isNoteOn())
        {
            // Canonical MPC pad map: 36..43 (wraps mod 8 so any bank/octave plays the kit)
            const int d = (((ev.note() - kFirstNote) % kNumDrums) + kNumDrums) % kNumDrums;

            // Closed Hat smoothly chokes Open Hat
            if (d == kCHat) voices_[kOHat].choke();

            const KitSpec& kit = getKitSpec(activeKit_);
            const float tuneSt  = get(voiceParam(d, kVTune)) + kitTune_ + pitchBendSemis_;
            const float decay01 = get(voiceParam(d, kVDecay)) * 0.01f;
            const float char01  = get(voiceParam(d, kVChar))  * 0.01f;
            const float level01 = get(voiceParam(d, kVLevel)) * 0.01f;
            const float vel01   = (float)ev.velocity() * (1.0f / 127.0f);

            const DiceHit dice = rollCeeLo(diceRollAmt_);
            voices_[d].trigger(kit, tuneSt, decay01, char01, vel01, level01, tightness_, dice);
        }
        else if (ev.isPitchBend())
        {
            pitchBendSemis_ = ((float)ev.pitchBend() * (1.0f / 8192.0f)) * 2.0f;
        }
        else if (ev.isController())
        {
            if (ev.controller() == 1)
                modWheelGrit_ = (float)ev.controllerValue() * (1.0f / 127.0f);
            else if (ev.controller() == 120 || ev.controller() == 123)
                for (auto& v : voices_) v.kill();
        }
    }

    int busFor(int drum) const
    {
        if (routing_ == 1) return (drum == kCHat || drum == kOHat || drum == kDice) ? 1 : 0; // Hats>Aux
        if (routing_ == 2) return (drum == kKick) ? 1 : 0;                                    // Kick>Aux
        return 0;
    }

    void renderVoices(mpc::ProcessContext& ctx, int from, int to)
    {
        const bool haveAux = ctx.numOutputs >= 4 && ctx.outputs[2] != nullptr && ctx.outputs[3] != nullptr;
        const bool stereo  = ctx.numOutputs >= 2 && ctx.outputs[1] != nullptr;

        for (int d = 0; d < kNumDrums; ++d)
        {
            DrumVoice& v = voices_[d];
            if (!v.active) continue;

            const int bus = haveAux ? busFor(d) : 0;
            float* outL = ctx.outputs[bus * 2];
            float* outR = (bus == 0) ? (stereo ? ctx.outputs[1] : nullptr) : ctx.outputs[3];

            float gl = 1.0f, gr = 1.0f;
            equalPowerPan(v.basePan * width_, gl, gr);

            for (int i = from; i < to && v.active; ++i)
            {
                const float s = v.process() * 0.72f;
                outL[i] += s * gl;
                if (outR) outR[i] += s * gr;
            }
        }
    }

    double sr_ = 44100.0;
    int    activeKit_ = 0;
    int    routing_ = 0;
    float  kitTune_ = 0.0f;
    float  tightness_ = 0.0f;
    float  width_ = 0.65f;
    float  diceRollAmt_ = 0.32f;
    float  pitchBendSemis_ = 0.0f;
    float  modWheelGrit_ = 0.0f;
    float  lastTone_ = -999.0f;
    float  lastPunchEq_ = -999.0f;

    Xorshift32 diceRng_{0x456C3310u};
    DrumVoice  voices_[kNumDrums];
    BusFX      mainBus_;
    BusFX      auxBus_;

    Smoother masterSmoother_;
    Smoother punchSmoother_;
    Smoother gritSmoother_;
    Smoother dustSmoother_;
    Smoother compSmoother_;
};

MPC_PLUGIN_ENTRY(HeadCrack)
