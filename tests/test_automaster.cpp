#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "Signals.h"
#include "polisher/AutoMaster.h"
#include "polisher/FilterDesign.h"
#include "polisher/SongListener.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <numbers>
#include <random>

using namespace polisher;
using Catch::Matchers::WithinAbs;

namespace {

AudioClip lowPassed (AudioClip c, double hz)
{
    for (auto& ch : c.channels)
    {
        std::array<Biquad, 4> f {};
        for (auto& q : f) design::apply (q, design::butterworth (false, hz, c.sampleRate));
        for (auto& v : ch)
        {
            double x = v;
            for (auto& q : f) x = q.process (x);
            v = static_cast<float> (x);
        }
    }
    return c;
}

/** Adds a stereo (side-only) 50 Hz tone: bass that isn't mono. */
AudioClip withStereoSub (AudioClip c, double db)
{
    const double a = std::pow (10.0, db / 20.0);
    for (int i = 0; i < c.numSamples(); ++i)
    {
        const auto s = static_cast<float> (a * std::sin (2.0 * std::numbers::pi * 50.0 * i / c.sampleRate));
        c.channels[0][static_cast<size_t> (i)] += s;
        c.channels[1][static_cast<size_t> (i)] -= s;
    }
    return c;
}

void checkWellFormed (const AutoMasterResult& r)
{
    REQUIRE (r.ok);
    CHECK_FALSE (r.summary.empty());
    for (const char* module : { "eq", "ts", "rt", "bass", "dyn", "img", "sat", "clip", "max" })
    {
        INFO ("module " << module);
        CHECK (std::any_of (r.reasons.begin(), r.reasons.end(), [&] (const auto& x) { return x.module == module; }));
    }
    for (const auto& x : r.reasons)
    {
        INFO (x.module << " / " << x.control);
        CHECK_FALSE (x.why.empty());
        CHECK_FALSE (x.value.empty());
    }
    // Every warning carries a plan: whether to act, and how.
    for (const auto& n : r.notes)
    {
        INFO (n);
        CHECK (n.find ("\nNEED: ") != std::string::npos);
        CHECK (n.find ("\nSTEP: ") != std::string::npos);
    }
    // What was promised is what the chain delivers.
    CHECK (r.output.truePeakDbtp <= r.chain.limiter.ceilingDbtp + 0.05);
}

} // namespace

TEST_CASE ("Auto-Master refuses to guess on silence", "[automaster]")
{
    const auto r = autoMaster (testsig::silence (48000.0, 2, 12.0), {});
    CHECK_FALSE (r.ok);
    CHECK_FALSE (r.summary.empty());
}

TEST_CASE ("Auto-Master lands the target and explains every module", "[automaster]")
{
    const auto mix = testsig::musicLike (48000.0, 12.0, -14.0);
    for (auto target : { LoudnessTarget::stream, LoudnessTarget::loud })
    {
        AutoMasterSettings s;
        s.target = target;
        s.intensity = Intensity::punchy;
        const auto t0 = std::chrono::steady_clock::now();
        const auto r = autoMaster (mix, s);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        INFO (r.summary << " (" << secs << " s)");
        checkWellFormed (r);
        if (r.reachedTarget)
            CHECK_THAT (r.output.integratedLufs, WithinAbs (targetLufs (target), 0.3));
        else
            CHECK (r.loudnessCostDb <= 5.5 + 0.3);

        // Rendering the chosen settings reproduces the reported result.
        const auto check = measure (renderMaster (mix, r.chain));
        CHECK_THAT (check.integratedLufs, WithinAbs (r.output.integratedLufs, 0.05));
    }
}

TEST_CASE ("Auto-Master sets EQ bands together, accounting for their overlap", "[automaster][eq]")
{
    auto rmsError = [] (const std::array<double, kEqBands>& got, const std::array<double, kEqBands>& want)
    {
        double e = 0.0;
        for (size_t b = 0; b < want.size(); ++b)
            e += (got[b] - want[b]) * (got[b] - want[b]);
        return std::sqrt (e / static_cast<double> (want.size()));
    };
    std::array<double, kEqBands> limits {};
    limits.fill (4.0);

    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const std::array<std::array<double, kEqBands>, 3> wishes { {
            { 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0 },     // all bands +2: set alone, Upper Mid lands at ~3 dB
            { 0.0, 1.5, -1.5, 0.0, 0.0, 2.0, 2.5 },
            { -2.5, 1.0, 0.0, -1.0, 0.0, 0.0, 3.0 },
        } };
        for (const auto& want : wishes)
        {
            TonalEQParams naive;
            naive.gainDb = want;   // the old way: each band set to its own wish
            const double before = rmsError (eqBandChangeDb (naive, sr), want);

            TonalEQParams solved;
            solved.gainDb = solveEqGains (want, limits, sr);
            const auto got = eqBandChangeDb (solved, sr);
            const double after = rmsError (got, want);
            INFO ("sr " << sr << " before " << before << " after " << after);
            CHECK (after < 0.75 * before);
            CHECK (after < 0.4);
            for (size_t b = 0; b < want.size(); ++b)
            {
                // Bands move only the way they were asked to, and never past the limit.
                CHECK (solved.gainDb[b] * want[b] >= 0.0);
                CHECK (std::abs (solved.gainDb[b]) <= limits[b]);
            }
        }
    }

    // The audit case: all bands +2 at 44.1 kHz used to put 3.1 dB into Upper Mid.
    std::array<double, kEqBands> plus2 {};
    plus2.fill (2.0);
    TonalEQParams solved;
    solved.gainDb = solveEqGains (plus2, limits, 44100.0);
    CHECK_THAT (eqBandChangeDb (solved, 44100.0)[4], WithinAbs (2.0, 0.3));
}

TEST_CASE ("Auto-Master's EQ lands the band changes it plans on the mix itself", "[automaster]")
{
    // The band-overlap model assumed a spectrum falling 4.5 dB/oct: on an 808-heavy mix it predicted
    // +2.0 dB for Low End +3 where the band really moved +1.3 (on musicLike +0.9). With the mix's own
    // spectrum the prediction is what analyseMix() then measures.
    for (double sr : { 44100.0, 48000.0 })
        for (const auto& clip : { testsig::trapLike (sr, 12.0), testsig::musicLike (sr, 12.0, -6.0, 3) })
        {
            const auto before = analyseMix (clip);
            REQUIRE (before.spectrum.valid);
            std::array<double, kEqBands> limits {};
            limits.fill (6.0);
            for (const auto& want : { std::array<double, kEqBands> { 2.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 },
                                      std::array<double, kEqBands> { 0.0, 1.5, -1.5, 0.0, 0.0, 2.0, 2.5 },
                                      std::array<double, kEqBands> { -2.5, 1.0, 0.0, -1.0, 0.0, 0.0, 3.0 } })
            {
                TonalEQParams eq;
                eq.gainDb = solveEqGains (want, limits, sr, &before.spectrum);
                const auto planned = eqBandChangeDb (eq, sr, &before.spectrum);
                const auto after = analyseMix (renderEq (clip, eq));
                // analyseMix reports levels relative to the mean of bands 1-5: compare the same way.
                auto rel = [] (const std::array<double, kEqBands>& x, size_t b) { return x[b] - (x[1] + x[2] + x[3] + x[4] + x[5]) / 5.0; };
                double worst = 0.0;
                for (size_t b = 0; b < static_cast<size_t> (kEqBands); ++b)
                    worst = std::max (worst, std::abs ((after.bandDb[b] - before.bandDb[b]) - rel (planned, b)));
                INFO (sr << " Hz, wish " << want[0] << " / " << want[5] << ": worst gap between planned and measured band change " << worst << " dB");
                CHECK (worst < 0.25);
                if (want[0] > 0.0)
                {
                    // The Low End wish itself: the typical-spectrum model landed 45-65 % of it. (Not all of it
                    // now either where the shelf barely reaches the mix's sub: the solver prefers the smaller
                    // of near-equal fits, so a band that needs +6 dB for +2 gets a little less.)
                    TonalEQParams typical;
                    typical.gainDb = solveEqGains (want, limits, sr);
                    const double oldLow = analyseMix (renderEq (clip, typical)).bandDb[0] - before.bandDb[0];
                    const double newLow = after.bandDb[0] - before.bandDb[0];
                    INFO ("Low End +2 wished: lands " << newLow << " dB (typical-spectrum model: " << oldLow << " dB)");
                    CHECK (newLow > 1.4);
                    CHECK (std::abs (newLow - want[0]) < std::abs (oldLow - want[0]) - 0.2);
                }
            }
        }
}

TEST_CASE ("Auto-Master calls a flat band 'covered' only when its neighbours really move it", "[automaster]")
{
    // A band the solver leaves at 0 dB is "covered" when the neighbours' moves give at least half of its
    // wished-for change, the right way; otherwise the report says it was left flat. 1,600 random wishes
    // (the audit found 2-4 per 400 labelled covered that moved the wrong way or not at all).
    const auto mix = analyseMix (testsig::trapLike (48000.0, 8.0));
    std::mt19937 rng (5);
    std::uniform_real_distribution<double> u (-1.0, 1.0);
    int covered = 0, held = 0;
    for (int t = 0; t < 1600; ++t)
    {
        std::array<double, kEqBands> wanted {}, lim {};
        const double eqMax = t % 3 == 0 ? 1.5 : t % 3 == 1 ? 3.0 : 4.0;
        for (size_t b = 0; b < static_cast<size_t> (kEqBands); ++b)
        {
            double w = u (rng) * eqMax * 1.3;
            if (std::abs (u (rng)) < 0.35 || std::abs (w) < 0.3) w = 0.0;
            wanted[b] = std::clamp (w, -eqMax, eqMax);
            lim[b] = eqMax;
        }
        TonalEQParams eq;
        eq.gainDb = solveEqGains (wanted, lim, 48000.0, t % 2 == 0 ? &mix.spectrum : nullptr);
        const auto moved = eqBandChangeDb (eq, 48000.0, t % 2 == 0 ? &mix.spectrum : nullptr);
        for (size_t b = 0; b < static_cast<size_t> (kEqBands); ++b)
            if (eq.gainDb[b] == 0.0 && std::abs (wanted[b]) >= 0.4)
            {
                if (eqBandCovered (wanted[b], moved[b]))
                {
                    ++covered;
                    CHECK (moved[b] * wanted[b] > 0.0);
                }
                else
                {
                    ++held;
                }
            }
    }
    INFO ("covered " << covered << ", left flat " << held);
    CHECK (covered > 0);
    CHECK (held > 0);

    // ...and the report uses the same rule: every band it calls covered moved toward its target.
    for (auto genre : { Genre::trapHipHop, Genre::pop, Genre::acoustic })
        for (const auto& clip : { testsig::trapLike (48000.0, 12.0), lowPassed (testsig::musicLike (48000.0, 12.0, -14.0), 3000.0) })
        {
            AutoMasterSettings s;
            s.genre = genre;
            const auto r = autoMaster (clip, s);
            REQUIRE (r.ok);
            const auto moved = eqBandChangeDb (r.chain.eq, 48000.0, &r.analysis.spectrum);
            const auto target = genreTargetCurve (genre);
            const double tRef = (target[1] + target[2] + target[3] + target[4] + target[5]) / 5.0;
            for (const auto& x : r.reasons)
                if (x.module == "eq" && x.control.rfind ("Covered", 0) == 0)
                    for (int b = 0; b < kEqBands; ++b)
                    {
                        static const char* const names[kEqBands] = { "Low End", "Bass", "Low Mid", "Mid", "Upper Mid", "Presence", "Air" };
                        if (x.why.find (names[b]) != 0 && x.why.find (std::string (", ") + names[b]) == std::string::npos
                            && x.why.find (std::string (" and ") + names[b]) == std::string::npos)
                            continue;
                        const auto i = static_cast<size_t> (b);
                        const double diff = (target[i] - tRef) - r.analysis.bandDb[i];
                        INFO (genreName (genre) << ": " << x.why << " (" << names[b] << " moved " << moved[i] << " dB, mix vs target " << diff << ")");
                        CHECK (moved[i] * diff > 0.0);
                        CHECK (std::abs (moved[i]) >= 0.2);
                    }
        }
}

TEST_CASE ("Auto-Master brightens a dull mix and calms a harsh one", "[automaster]")
{
    const auto base = testsig::musicLike (48000.0, 12.0, -14.0);
    const auto dull = autoMaster (lowPassed (base, 2500.0), {});
    checkWellFormed (dull);
    CHECK (dull.chain.eq.gainDb[5] > 0.0);   // Presence up
    CHECK (dull.chain.eq.gainDb[6] > 0.0);   // Air up
    CHECK (dull.chain.eq.gainDb[5] <= 3.0);  // within the Balanced cap

    // Pink noise is much brighter than music in this view: highs come down.
    const auto bright = autoMaster (base, {});
    CHECK (bright.chain.eq.gainDb[6] < 0.0);
}

TEST_CASE ("Auto-Master makes stereo bass mono and explains why", "[automaster]")
{
    AutoMasterSettings s;
    s.genre = Genre::rock;   // not a bass-heavy default: only acts because the bass is stereo
    const auto mono = autoMaster (testsig::musicLike (48000.0, 12.0, -14.0), s);
    CHECK (mono.chain.bass.monoHz < kBassMonoOffHz);

    const auto wide = autoMaster (withStereoSub (testsig::musicLike (48000.0, 12.0, -14.0), -16.0), s);
    INFO ("width " << wide.analysis.bassWidthPercent);
    CHECK (wide.analysis.bassWidthPercent > 20.0);
    CHECK (wide.chain.bass.monoHz >= 80.0);
    const auto it = std::find_if (wide.reasons.begin(), wide.reasons.end(), [] (const auto& x) { return x.control == "Mono Below"; });
    REQUIRE (it != wide.reasons.end());
    CHECK (it->why.find ("stereo") != std::string::npos);
}

TEST_CASE ("Gentle stops at its limiting budget and says so", "[automaster]")
{
    AutoMasterSettings s;
    s.intensity = Intensity::gentle;
    s.target = LoudnessTarget::club;
    const auto r = autoMaster (testsig::musicLike (48000.0, 12.0, -20.0), s);
    checkWellFormed (r);
    CHECK_FALSE (r.chain.clipper.enabled);
    CHECK (r.loudnessCostDb <= 2.0 + 0.3);
    if (! r.reachedTarget)
    {
        const auto it = std::find_if (r.reasons.begin(), r.reasons.end(), [] (const auto& x) { return x.module == "max" && x.control == "Drive"; });
        REQUIRE (it != r.reasons.end());
        INFO (it->why);
        CHECK (it->why.find ("stopped") != std::string::npos);
    }
}

TEST_CASE ("Acoustic masters are gentler than trap on the same mix", "[automaster]")
{
    const auto mix = testsig::musicLike (48000.0, 12.0, -14.0);
    AutoMasterSettings acoustic, trap;
    acoustic.genre = Genre::acoustic;
    trap.genre = Genre::trapHipHop;
    const auto a = autoMaster (mix, acoustic);
    const auto t = autoMaster (mix, trap);
    checkWellFormed (a);
    checkWellFormed (t);

    CHECK (a.chain.bass.tame == 0.0);                                   // played bass isn't "tamed"
    if (a.chain.clipper.enabled)                                        // Balanced: the clipper never adds density...
        CHECK (a.chain.clipper.makeupDb == 0.0);                        // ...and the Maximizer keeps a share
    CHECK (a.output.integratedLufs <= t.output.integratedLufs + 0.05);  // acoustic stops earlier, never louder
    CHECK (std::any_of (a.notes.begin(), a.notes.end(), [] (const auto& n) { return n.find ("acoustic releases") != std::string::npos; }));
}

TEST_CASE ("Auto-Master won't master a single instrument", "[automaster]")
{
    // A lone synth line (what Auto-Master heard when Masterology sat on a HALion track): harmonics
    // between 500 Hz and 2 kHz, nothing below or above.
    AudioClip synth = testsig::silence (48000.0, 2, 12.0);
    for (int i = 0; i < synth.numSamples(); ++i)
    {
        const double t = i / synth.sampleRate;
        const double env = 0.6 + 0.4 * std::sin (2.0 * std::numbers::pi * 2.0 * t);
        double x = 0.0;
        for (double f : { 660.0, 990.0, 1320.0, 1650.0 })
            x += std::sin (2.0 * std::numbers::pi * f * t) / (f / 660.0);
        synth.channels[0][static_cast<size_t> (i)] = synth.channels[1][static_cast<size_t> (i)] = static_cast<float> (0.2 * env * x);
    }
    for (auto genre : { Genre::trapHipHop, Genre::acoustic })
    {
        AutoMasterSettings s;
        s.genre = genre;
        const auto r = autoMaster (synth, s);
        INFO (r.summary);
        CHECK_FALSE (r.ok);                 // nothing gets applied
        CHECK (r.notAFullMix);
        CHECK (r.analysis.usable);
        CHECK (r.summary.find ("full mix") != std::string::npos);
        CHECK (r.tip.find ("{daw:loadOnMaster}") != std::string::npos);   // the window says how, in your DAW's words
    }
}

TEST_CASE ("A honky or muddy mix is still a mix", "[automaster]")
{
    // Real mixes can be badly balanced: +8 dB of honk at 1 kHz or of mud at 300 Hz gets fixed, not refused.
    for (double hz : { 1000.0, 300.0 })
    {
        auto mix = testsig::musicLike (48000.0, 12.0, -14.0);
        for (auto& ch : mix.channels)
        {
            Biquad f;
            design::apply (f, design::bell (hz, 8.0, 0.7, mix.sampleRate));
            for (auto& v : ch) v = static_cast<float> (f.process (v));
        }
        const auto r = autoMaster (mix, {});
        INFO (hz << " Hz: " << r.summary);
        CHECK_FALSE (r.notAFullMix);
        checkWellFormed (r);
    }
}

TEST_CASE ("Auto-Master sets Dynamics, Stereo Imager and Saturation and explains them", "[automaster]")
{
    const auto mix = testsig::musicLike (48000.0, 12.0, -14.0);
    for (auto genre : { Genre::trapHipHop, Genre::acoustic })
    {
        AutoMasterSettings s;
        s.genre = genre;
        const auto r = autoMaster (mix, s);
        INFO (genreName (genre) << ": " << r.summary);
        for (const auto& x : r.reasons) if (x.module == "dyn" || x.module == "img" || x.module == "sat") INFO (x.module << " " << x.control << " " << x.value << ": " << x.why);
        checkWellFormed (r);
        for (const char* module : { "dyn", "img", "sat" })
            CHECK (std::any_of (r.reasons.begin(), r.reasons.end(), [&] (const auto& x) { return x.module == module; }));

        // Saturation: the mode fits the genre and the drive lands near the genre's harmonics target.
        CHECK (r.chain.saturation.mode == (genre == Genre::trapHipHop ? SaturationMode::tube : SaturationMode::tape));
        CHECK (r.chain.saturation.focus == (genre == Genre::trapHipHop ? SaturationFocus::bass : SaturationFocus::full));
        CHECK (r.chain.saturation.driveDb > 0.0);
        CHECK (r.chain.saturation.mix == 50.0);

        // Imager never widens the lows, and keeps widening modest.
        CHECK (r.chain.imager.lowWidth == 100.0);
        CHECK (r.chain.imager.highWidth <= 125.0);
        CHECK (r.chain.imager.midWidth <= 110.0);

        // Dynamics: gentle ratios, levels given back within a few dB.
        for (const auto& b : r.chain.dynamics.bands)
        {
            CHECK (b.ratio <= 2.5);
            CHECK (b.gainDb >= 0.0);
            CHECK (b.gainDb <= 3.0);
        }

        // What the plug-in will play (the whole chain) measures what Auto-Master promised.
        const auto check = measure (renderMaster (mix, r.chain));
        CHECK_THAT (check.integratedLufs, WithinAbs (r.output.integratedLufs, 0.05));
        CHECK (check.truePeakDbtp <= r.chain.limiter.ceilingDbtp + 0.05);
    }
}

TEST_CASE ("Auto-Master widens a narrow mix's highs but leaves a wide one alone", "[automaster]")
{
    auto narrow = testsig::musicLike (48000.0, 12.0, -14.0);
    for (int i = 0; i < narrow.numSamples(); ++i)   // narrow: mostly center, a little stereo
    {
        const float l = narrow.channels[0][static_cast<size_t> (i)], r = narrow.channels[1][static_cast<size_t> (i)];
        const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * 0.2f;
        narrow.channels[0][static_cast<size_t> (i)] = m + sd;
        narrow.channels[1][static_cast<size_t> (i)] = m - sd;
    }
    const auto n = autoMaster (narrow, {});
    INFO ("narrow: high side " << n.analysis.highSideDb << " corr " << n.analysis.correlation);
    CHECK (n.chain.imager.highWidth > 105.0);

    const auto wide = autoMaster (testsig::musicLike (48000.0, 12.0, -14.0), {});   // independent L/R noise: very wide
    INFO ("wide: high side " << wide.analysis.highSideDb << " mid side " << wide.analysis.midSideDb << " corr " << wide.analysis.correlation);
    CHECK (wide.chain.imager.highWidth <= 100.0);

    // A mono mix has nothing to widen: left alone, and Learn says why.
    auto mono = testsig::musicLike (48000.0, 12.0, -14.0);
    mono.channels[1] = mono.channels[0];
    const auto m = autoMaster (mono, {});
    CHECK (m.chain.imager.highWidth == 100.0);
    CHECK (m.chain.imager.midWidth == 100.0);
}

TEST_CASE ("Auto-Master turns the Unlimiter on only for squashed audio", "[automaster]")
{
    const auto open = testsig::musicLike (48000.0, 12.0, -14.0, 4);
    const auto r = autoMaster (open, {});
    REQUIRE (r.ok);
    UNSCOPED_INFO ("open squash " << Unlimiter::measureSquashDb (open.channels, 48000.0));
    CHECK (r.chain.unlimiter.amount == 0.0);
    CHECK (std::any_of (r.reasons.begin(), r.reasons.end(), [] (const AutoMasterReason& x) { return x.module == "ul"; }));

    // An open trap loop whose held 808 sits close to its peaks (peak minus average alone reads about
    // 9 dB, "squashed"): nothing limited it, so the Unlimiter stays off and doesn't claim otherwise.
    {
        AudioClip trap = testsig::silence (48000.0, 2, 12.0);
        std::mt19937 rng (3);
        std::normal_distribution<double> white (0.0, 1.0);
        double ph = 0.0, phk = 0.0;
        for (size_t i = 0; i < trap.channels[0].size(); ++i)
        {
            const double t = static_cast<double> (i) / 48000.0, tk = std::fmod (t, 1.0), th = std::fmod (t, 0.125);
            ph += 2.0 * std::numbers::pi * 45.0 / 48000.0;
            phk += 2.0 * std::numbers::pi * (50.0 + 120.0 * std::exp (-tk * 40.0)) / 48000.0;
            const double v = 0.3 * std::tanh (1.5 * std::sin (ph)) + 0.3 * std::exp (-tk * 18.0) * std::sin (phk) + 0.1 * white (rng) * std::exp (-th * 120.0)
                           + 0.05 * std::sin (2.0 * std::numbers::pi * 330.0 * t);
            trap.channels[0][i] = trap.channels[1][i] = static_cast<float> (v);
        }
        double e = 0.0;
        for (float v : trap.channels[0]) e += static_cast<double> (v) * v;
        const double crest = measure (trap).truePeakDbtp - 10.0 * std::log10 (e / static_cast<double> (trap.channels[0].size()));
        UNSCOPED_INFO ("808 loop: peak minus average " << crest << " dB, Squash " << Unlimiter::measureSquashDb (trap.channels, 48000.0) << " dB");
        CHECK (crest < Unlimiter::kOpenSquashDb - 2.0);   // read on peaks and average alone, it would count as squashed
        const auto t = autoMaster (trap, {});
        REQUIRE (t.ok);
        CHECK (t.chain.unlimiter.amount == 0.0);
        for (const auto& x : t.reasons)
            if (x.module == "ul") { INFO (x.why); CHECK (x.why.find ("limited") == std::string::npos); }
        for (const auto& n : t.notes) CHECK (n.find ("SQUASHED INPUT") == std::string::npos);
    }

    // A brickwalled beat (about -7.7 LUFS): mastered for Stream -14 the Unlimiter wins back punch the
    // Maximizer keeps. For Loud -9 or Club -7 the Maximizer would press the restored hits straight back
    // down (it used to switch on anyway and leave the hits flatter than without it), so it stays off
    // and says why. Either way its Squash reading is stored, so playback and export lift alike.
    LimiterParams lp; lp.driveDb = 16.0; lp.ceilingDbtp = -0.3; lp.releaseMs = 30.0; lp.adaptiveRelease = false;
    const auto wall = renderLimited (testsig::musicLike (48000.0, 12.0, -6.0, 4), lp);
    for (auto target : { LoudnessTarget::stream, LoudnessTarget::loud, LoudnessTarget::club })
    {
        AutoMasterSettings s;
        s.target = target;
        const auto w = autoMaster (wall, s);
        REQUIRE (w.ok);
        CHECK (w.chain.unlimiter.amount == (target == LoudnessTarget::stream ? 75.0 : 0.0));
        CHECK (w.chain.unlimiter.squashDb > 0.0);
        CHECK (w.chain.unlimiter.squashDb < Unlimiter::kOpenSquashDb);
        CHECK (w.output.truePeakDbtp <= w.chain.limiter.ceilingDbtp + 0.05);
        for (const auto& x : w.reasons)
            if (x.module == "ul")
            {
                INFO (x.why);
                CHECK (x.why.find (target == LoudnessTarget::stream ? "MATCH" : "straight back down") != std::string::npos);
            }
    }
}

TEST_CASE ("Auto-Master's loudness matches the plug-in with Stem EQ moves on squashed input", "[automaster]")
{
    LimiterParams lp; lp.driveDb = 16.0; lp.ceilingDbtp = -0.3; lp.releaseMs = 30.0; lp.adaptiveRelease = false;
    const auto wall = renderLimited (testsig::musicLike (48000.0, 12.0, -6.0, 4), lp);
    for (double move : { -6.0, 6.0 })
    {
        AutoMasterSettings s;
        s.target = LoudnessTarget::stream;   // where the Unlimiter pays off on a beat this loud
        s.stem.gainDb[kStemDrums] = move;
        s.stem.gainDb[kStemBass] = -move;
        const auto r = autoMaster (wall, s);
        REQUIRE (r.ok);
        CHECK (r.chain.unlimiter.amount > 0.0);
        const auto check = measure (renderMaster (wall, r.chain));
        CHECK_THAT (check.integratedLufs, WithinAbs (r.output.integratedLufs, 0.05));
    }
}

TEST_CASE ("A mix already louder than the target is turned down with Input Trim and lands on it", "[automaster]")
{
    // A finished-sounding, hot mix (limited to about -6 LUFS) mastered for Stream -14: Drive can't go
    // below 0 dB, so without Input Trim the master would stay ~8 dB over the target.
    LimiterParams hot;
    hot.driveDb = 14.0;
    hot.ceilingDbtp = -0.3;
    const auto mix = renderLimited (testsig::musicLike (48000.0, 12.0, -6.0), hot);
    const double mixLufs = measure (mix).integratedLufs;
    REQUIRE (mixLufs > -9.0);

    AutoMasterSettings s;
    s.target = LoudnessTarget::stream;
    const auto r = autoMaster (mix, s);
    checkWellFormed (r);
    INFO ("mix " << mixLufs << " LUFS, trim " << r.chain.trimDb << " dB, drive " << r.chain.driveDb << " dB, master " << r.output.integratedLufs);
    CHECK (r.chain.trimDb < -4.0);
    CHECK (r.chain.trimDb >= kMinTrimDb);
    CHECK (r.reachedTarget);
    CHECK_THAT (r.output.integratedLufs, WithinAbs (-14.0, 0.3));
    // The plug-in's chain (trim included) gives what Auto-Master measured...
    CHECK_THAT (measure (renderMaster (mix, r.chain)).integratedLufs, WithinAbs (r.output.integratedLufs, 0.1));
    // ...the report describes the mix as it arrives, and explains the trim.
    AutoMasterSettings club = s;
    club.target = LoudnessTarget::club;                       // louder than this mix: no trim
    const auto untrimmed = autoMaster (mix, club);
    CHECK (untrimmed.chain.trimDb == 0.0);
    CHECK_THAT (r.analysis.loudness.integratedLufs, WithinAbs (untrimmed.analysis.loudness.integratedLufs, 0.01));
    CHECK (r.summary.find ("Input Trim") != std::string::npos);
    CHECK (std::any_of (r.reasons.begin(), r.reasons.end(), [] (const auto& x) { return x.module == "max" && x.control == "Input Trim"; }));

    // Punchy on the same brickwalled beat: the clipper's make-up moves with the trim, so the search
    // settles a little differently, but the report must not claim the trim ran out (review finding).
    AutoMasterSettings punchy = s;
    punchy.intensity = Intensity::punchy;
    const auto rp = autoMaster (mix, punchy);
    checkWellFormed (rp);
    CHECK (rp.reachedTarget);
    for (const auto& x : rp.reasons)
        if (x.module == "max")
        {
            INFO (x.control << ": " << x.why);
            CHECK (x.why.find ("limit") == std::string::npos);
        }

    // A mix below the target keeps Input Trim at 0 dB.
    const auto quiet = autoMaster (testsig::musicLike (48000.0, 12.0, -20.0), s);
    CHECK (quiet.chain.trimDb == 0.0);
}

TEST_CASE ("Auto-Master gives the 808 Bass only harmonics for trap and lands the harmonics target", "[automaster][saturation]")
{
    const auto beat = testsig::trapLike (48000.0, 12.0);
    for (auto genre : { Genre::trapHipHop, Genre::rnb, Genre::pop })
    {
        AutoMasterSettings s;
        s.genre = genre;
        const auto r = autoMaster (beat, s);
        INFO (genreName (genre) << ": " << r.summary);
        for (const auto& x : r.reasons) if (x.module == "sat") INFO ("sat " << x.control << " " << x.value << ": " << x.why);
        checkWellFormed (r);
        const auto& sat = r.chain.saturation;
        const bool bassLed = genre != Genre::pop;
        CHECK (sat.focus == (bassLed ? SaturationFocus::bass : SaturationFocus::full));
        const auto focus = std::find_if (r.reasons.begin(), r.reasons.end(), [] (const auto& x) { return x.module == "sat" && x.control == "Focus"; });
        REQUIRE (focus != r.reasons.end());
        CHECK (focus->value == (bassLed ? "Bass only" : "Full"));
        if (bassLed) CHECK (focus->why.find ("phone") != std::string::npos);

        // What the plug-in's Harmonics meter will read on the music reaching Saturation, against the target.
        const auto drive = std::find_if (r.reasons.begin(), r.reasons.end(), [] (const auto& x) { return x.module == "sat" && x.control == "Drive"; });
        REQUIRE (drive != r.reasons.end());
        const bool dense = drive->why.find ("already dense") != std::string::npos;
        const double target = (genre == Genre::trapHipHop ? -25.0 : -28.0) - (dense ? 4.0 : 0.0);
        MasterChainParams pre = r.chain;
        pre.saturation = SaturationParams {};
        const auto beforeSat = renderPreDrive (beat, pre);
        Saturation meter;
        meter.prepare (beforeSat.sampleRate, beforeSat.numChannels());
        meter.setParams (sat);
        meter.reset();
        auto c = beforeSat;
        float* ch[2] = { c.channels[0].data(), c.channels[1].data() };
        meter.process (ch, 2, c.numSamples());
        const double reads = meter.takeHarmonicsDb();
        INFO ("Drive " << sat.driveDb << " dB: the meter reads " << reads << " dB, target " << target);
        CHECK (sat.driveDb > 0.0);
        CHECK (sat.driveDb < Saturation::kMaxDriveDb);
        CHECK_THAT (reads, WithinAbs (target, 2.0));
    }

    // A trap song with no 808 in the part heard (everything below 150 Hz filtered out): Bass only would have
    // nothing to work on, so the whole mix gets the harmonics, and the report says why.
    AudioClip thin = beat;
    for (auto& ch : thin.channels)
    {
        std::array<Biquad, 4> f {};
        for (auto& q : f) design::apply (q, design::butterworth (true, 150.0, thin.sampleRate));
        for (auto& v : ch)
        {
            double x = v;
            for (auto& q : f) x = q.process (x);
            v = static_cast<float> (x);
        }
    }
    AutoMasterSettings s;
    const auto r = autoMaster (thin, s);
    INFO (r.summary);
    REQUIRE (r.ok);
    CHECK (r.chain.saturation.focus == SaturationFocus::full);
    const auto focus = std::find_if (r.reasons.begin(), r.reasons.end(), [] (const auto& x) { return x.module == "sat" && x.control == "Focus"; });
    REQUIRE (focus != r.reasons.end());
    INFO (focus->why);
    CHECK (focus->why.find ("very little low end") != std::string::npos);
}

// --- Re-audit fixes: what the report quotes, the Bass only fallback, texts that fit the case, mono, cancel ---

namespace {
AudioClip atLufs (const AudioClip& c, double lufs) { return withGain (c, lufs - measure (c).integratedLufs); }
bool hasNote (const AutoMasterResult& r, const char* head)
{
    return std::any_of (r.notes.begin(), r.notes.end(), [&] (const auto& n) { return n.rfind (head, 0) == 0; });
}
const AutoMasterReason* reasonFor (const AutoMasterResult& r, const char* module, const char* control)
{
    const auto it = std::find_if (r.reasons.begin(), r.reasons.end(), [&] (const auto& x) { return x.module == module && x.control == control; });
    return it == r.reasons.end() ? nullptr : &*it;
}
} // namespace

TEST_CASE ("The report quotes the mix as it arrives, before the user's Stem EQ, and says when a Stem boost needs Input Trim", "[automaster]")
{
    const double sr = 48000.0;
    const auto mix = atLufs (testsig::trapLike (sr, 12.0), -17.0);
    const auto raw = measure (mix);
    for (const double bass : { 6.0, 12.0 })
    {
        AutoMasterSettings s;
        s.stem.gainDb[kStemBass] = bass;      // Keep Loudness off: the stage really gets louder (songs saved before it)
        s.stem.keepLoudness = false;
        const auto r = autoMaster (mix, s);
        REQUIRE (r.ok);
        INFO ("Bass +" << bass << ": " << r.summary);
        CHECK_THAT (r.analysis.loudness.integratedLufs, WithinAbs (raw.integratedLufs, 0.01));   // Learn's MIX column
        CHECK_THAT (r.analysis.loudness.truePeakDbtp, WithinAbs (raw.truePeakDbtp, 0.01));
        CHECK_THAT (r.capturedLufs, WithinAbs (raw.integratedLufs, 0.01));
        CHECK (r.summary.find ("Your mix measured \xE2\x88\x92" "17.0 LUFS") != std::string::npos);
        CHECK (r.summary.find ("with your Stem EQ moves") != std::string::npos);
        CHECK_FALSE (hasNote (r, "GOOD TO KNOW: the mix coming into Masterology peaks"));   // it peaks at -3.6 dBTP as it arrives
        CHECK (r.reachedTarget);
    }
    // A hot mix whose Stem boost pushes it past a Stream target: the trim says why.
    AutoMasterSettings s;
    s.target = LoudnessTarget::stream;
    s.stem.gainDb[kStemBass] = 6.0;
    const auto hot = atLufs (testsig::trapLike (sr, 12.0), -12.0);
    const auto r = autoMaster (hot, s);
    REQUIRE (r.ok);
    REQUIRE (r.chain.trimDb < 0.0);
    const auto* trim = reasonFor (r, "max", "Input Trim");
    REQUIRE (trim != nullptr);
    INFO (trim->why);
    CHECK (trim->why.rfind ("Your mix arrives at \xE2\x88\x92" "12.0 LUFS, and your Stem EQ moves raise it", 0) == 0);
    CHECK (trim->why.find ("Keep Loudness") != std::string::npos);
    CHECK_THAT (r.output.integratedLufs, WithinAbs (-14.0, 0.3));
}

TEST_CASE ("A mix that peaks over 0 dBTP as it arrives: said calm, the master is fine", "[automaster]")
{
    // v0.48: the user read their Stereo Out meter (-1.5, after Masterology) against the red "HEADS UP: your mix peaks at
    // +0.1 dBTP before Masterology" and couldn't see what needed fixing. Its answer started "Not for the master", which
    // the Learn panel didn't read as "No", so it showed as a warning.
    const auto hot = atLufs (testsig::trapLike (48000.0, 12.0), -6.0);
    const auto r = autoMaster (hot, AutoMasterSettings {});
    REQUIRE (r.ok);
    INFO ("arrives " << r.analysis.loudness.truePeakDbtp << " dBTP");
    REQUIRE (r.analysis.loudness.truePeakDbtp > 0.2);
    const auto it = std::find_if (r.notes.begin(), r.notes.end(), [] (const auto& n) { return n.rfind ("GOOD TO KNOW: the mix coming into Masterology peaks at", 0) == 0; });
    REQUIRE (it != r.notes.end());
    CHECK (it->find ("\nNEED: No. Your master is fine.") != std::string::npos);   // calm (blue) in the Learn panel
    CHECK (it->find ("the meter on {daw:master} shows your master, after Masterology") != std::string::npos);
    CHECK (it->find ("Also make room for Masterology") != std::string::npos);
}

TEST_CASE ("Bass only falls back to Full by the low end's share of the mix, not by how loud the mix arrives", "[automaster][saturation]")
{
    const double sr = 48000.0;
    const auto beat = testsig::trapLike (sr, 12.0);
    AudioClip thin = beat;                    // no 808: everything below 150 Hz filtered out
    for (auto& ch : thin.channels)
    {
        std::array<Biquad, 4> f {};
        for (auto& q : f) design::apply (q, design::butterworth (true, 150.0, sr));
        for (auto& v : ch) { double x = v; for (auto& q : f) x = q.process (x); v = static_cast<float> (x); }
    }
    for (const double level : { -17.0, -30.0, -36.0 })
    {
        AutoMasterSettings s;
        const auto r808 = autoMaster (atLufs (beat, level), s), rThin = autoMaster (atLufs (thin, level), s);
        INFO ("input " << level << " LUFS");
        REQUIRE (r808.ok);
        REQUIRE (rThin.ok);
        CHECK (r808.chain.saturation.focus == SaturationFocus::bass);   // the 808 is there at any level
        CHECK (rThin.chain.saturation.focus == SaturationFocus::full);
        const auto* focus = reasonFor (r808, "sat", "Focus");
        REQUIRE (focus != nullptr);
        CHECK (focus->why.find ("no 808") == std::string::npos);
    }
}

TEST_CASE ("Report texts fit the case: Unlimiter at a low target, the louder tip, a quiet mix's clipper", "[automaster]")
{
    const double sr = 48000.0;
    // A brickwalled beat at -7 LUFS for Stream -14: the target already is far below it, so no "for example
    // Stream -14", and no "about as loud as your target".
    LimiterParams lp;
    lp.ceilingDbtp = -0.1;
    lp.releaseMs = 40.0;
    lp.adaptiveRelease = false;
    const auto loud = atLufs (testsig::trapLike (sr, 12.0), -14.0);
    lp.driveDb = findDriveForTarget (loud, -7.0, lp).driveDb;
    const auto walled = renderLimited (loud, lp);
    AutoMasterSettings stream;
    stream.target = LoudnessTarget::stream;
    const auto r = autoMaster (walled, stream);
    REQUIRE (r.ok);
    const auto* ul = reasonFor (r, "ul", "Amount");
    REQUIRE (ul != nullptr);
    INFO (ul->why);
    if (r.chain.unlimiter.amount == 0.0 && measure (walled).integratedLufs > -10.0)
    {
        CHECK (ul->why.find ("for example Stream") == std::string::npos);
        for (const auto& n : r.notes)
            CHECK (n.find ("about as loud as your target") == std::string::npos);
    }

    // "LOUDER, IF YOU WANT ... it will get closer to your target" only when the target was missed.
    for (const auto intensity : { Intensity::gentle, Intensity::balanced })
        for (const auto target : { LoudnessTarget::loud, LoudnessTarget::club })
        {
            AutoMasterSettings s;
            s.intensity = intensity;
            s.target = target;
            const auto x = autoMaster (atLufs (testsig::trapLike (sr, 12.0, 5), -17.0), s);
            REQUIRE (x.ok);
            if (x.reachedTarget)
                CHECK_FALSE (hasNote (x, "LOUDER, IF YOU WANT"));
        }

    // A very quiet mix: the target is out of reach, so the clipper text quotes the Drive it gets.
    AutoMasterSettings s;
    const auto quiet = autoMaster (atLufs (testsig::trapLike (sr, 12.0), -40.0), s);
    REQUIRE (quiet.ok);
    REQUIRE_FALSE (quiet.reachedTarget);
    const auto* clip = reasonFor (quiet, "clip", "Soft Clipper");
    REQUIRE (clip != nullptr);
    INFO (clip->why);
    CHECK (clip->why.find ("this target needs") == std::string::npos);
    CHECK (hasNote (quiet, "HEADS UP: your mix arrives very quiet"));

    // A tone kept from an earlier, longer listen (this one was finished after 15 s) says so.
    AutoMasterSettings kept;
    kept.songTone.valid = true;
    kept.songTone.seconds = 45.0;
    kept.songSeconds = 15.0;
    const auto k = autoMaster (atLufs (testsig::trapLike (sr, 12.0), -17.0), kept);
    REQUIRE (k.ok);
    const auto* target = reasonFor (k, "ts", "Target");
    REQUIRE (target != nullptr);
    INFO (target->why);
    CHECK (target->why.find ("learned earlier from 0:45 of your song in a longer listen (this one heard 0:15") != std::string::npos);
    kept.songSeconds = 45.0;
    const auto k2 = autoMaster (atLufs (testsig::trapLike (sr, 12.0), -17.0), kept);
    const auto* same = reasonFor (k2, "ts", "Target");
    REQUIRE (same != nullptr);
    CHECK (same->why.rfind ("I learned your song's overall tone from the 0:45 I heard.", 0) == 0);
}

TEST_CASE ("Auto-Master on a mono bus measures and lands one channel, as the plug-in's meters do", "[automaster]")
{
    const double sr = 48000.0;
    AudioClip mono = testsig::trapLike (sr, 12.0);
    for (size_t i = 0; i < mono.channels[0].size(); ++i)
        mono.channels[0][i] = 0.5f * (mono.channels[0][i] + mono.channels[1][i]);
    mono.channels.resize (1);
    mono = atLufs (mono, -17.0);
    const auto r = autoMaster (mono, {});
    REQUIRE (r.ok);
    CHECK_THAT (r.capturedLufs, WithinAbs (-17.0, 0.01));
    const auto master = renderMaster (mono, r.chain);
    REQUIRE (master.numChannels() == 1);
    const auto out = measure (master);
    INFO (r.summary);
    CHECK_THAT (out.integratedLufs, WithinAbs (r.output.integratedLufs, 0.05));   // the report reads what a mono meter reads
    if (r.reachedTarget)
        CHECK_THAT (out.integratedLufs, WithinAbs (r.targetLufs, 0.3));
    CHECK (out.truePeakDbtp <= r.chain.limiter.ceilingDbtp + 0.1);
}

TEST_CASE ("An Auto-Master analysis stops at once when it is cancelled", "[automaster]")
{
    const auto mix = atLufs (testsig::trapLike (96000.0, 12.0), -17.0);
    std::atomic<bool> stop { true };
    const auto t0 = std::chrono::steady_clock::now();
    bool cancelled = false;
    try
    {
        const ScopedCancelFlag cancellable (&stop);
        (void) autoMaster (mix, {});
    }
    catch (const AnalysisCancelled&)
    {
        cancelled = true;
    }
    const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    CHECK (cancelled);
    CHECK (took < 1.0);
    // Without a flag (or with it down) nothing changes.
    std::atomic<bool> down { false };
    const ScopedCancelFlag cancellable (&down);
    CHECK_NOTHROW (throwIfCancelled());
}

TEST_CASE ("Auto-Master masters to the song's style: Lo-Fi softer than Rage", "[automaster][handoff]")
{
    const auto mix = testsig::trapLike (44100.0, 12.0);
    auto run = [&] (Genre g, const char* style)
    {
        AutoMasterSettings s;
        s.genre = g;
        s.target = LoudnessTarget::loud;
        s.styleKey = style;
        const auto r = autoMaster (mix, s);
        REQUIRE (r.ok);
        return r;
    };
    const auto lofi = run (Genre::trapHipHop, "hiphop.lofi"), rage = run (Genre::trapHipHop, "trap.rage");
    // "Nothing sharp, nothing loud": less saturation and less clipping than Rage.
    CHECK (lofi.chain.saturation.driveDb < rage.chain.saturation.driveDb - 1.0);
    const double lofiClip = lofi.chain.clipper.thresholdDb - lofi.chain.limiter.ceilingDbtp;
    const double rageClip = rage.chain.clipper.thresholdDb - rage.chain.limiter.ceilingDbtp;
    CHECK ((! lofi.chain.clipper.enabled || ! rage.chain.clipper.enabled || lofiClip > rageClip + 1.0));
    CHECK ((rage.chain.clipper.enabled || ! lofi.chain.clipper.enabled));
    // Its tone: the EQ aims for less air than Rage's.
    CHECK (lofi.chain.eq.gainDb[6] <= rage.chain.eq.gainDb[6]);
    // The report says so, and suggests the softer target for a soft style.
    CHECK (lofi.summary.find ("Hip Hop - Lo-Fi (mastered as Trap / Hip-Hop)") != std::string::npos);
    bool soft = false;
    for (const auto& n : lofi.notes) soft = soft || n.find ("meant to sound soft") != std::string::npos;
    CHECK (soft);
    bool versus = false;
    for (const auto& x : lofi.reasons) versus = versus || (x.module == "eq" && x.why.find ("Hip Hop - Lo-Fi") != std::string::npos);
    CHECK (versus);

    // A style of another genre (you picked Rock for a Lo-Fi song) is left out: Rock alone.
    const auto rock = run (Genre::rock, ""), rockLofi = run (Genre::rock, "hiphop.lofi");
    CHECK (rockLofi.chain.eq.gainDb == rock.chain.eq.gainDb);
    CHECK (rockLofi.chain.saturation.driveDb == rock.chain.saturation.driveDb);
    CHECK (rockLofi.summary == rock.summary);
}

TEST_CASE ("Stream -14 aims the whole song at -14 when Auto-Master heard the whole song", "[automaster]")
{
    // Intro, then verse (4 dB under the chorus) and chorus three times, outro: the same trap-like beat.
    const double sr = 44100.0;
    const auto beat = testsig::trapLike (sr, 16.0, 11), beat2 = testsig::trapLike (sr, 16.0, 12);
    auto part = [] (const AudioClip& c, double seconds, double db)
    {
        AudioClip o = withGain (c, db);
        for (auto& ch : o.channels) ch.resize (static_cast<size_t> (std::lround (seconds * c.sampleRate)));
        return o;
    };
    AudioClip song;
    for (const auto& p : { part (beat, 8.0, -8.0), part (beat2, 8.0, -4.0), beat, part (beat2, 16.0, -4.0), beat,
                           part (beat2, 16.0, -4.0), beat, part (beat, 8.0, -8.0) })
    {
        if (song.channels.empty()) { song = p; continue; }
        for (size_t c = 0; c < 2; ++c) song.channels[c].insert (song.channels[c].end(), p.channels[c].begin(), p.channels[c].end());
    }
    SongListener l;
    l.prepare (sr, 12.0, 900.0);
    for (long i = 0; i + 512 <= static_cast<long> (song.numSamples()); i += 512)
        l.process (song.channels[0].data() + i, song.channels[1].data() + i, 512, static_cast<double> (i) / sr);
    const auto st = l.stats();
    AutoMasterSettings s;
    s.target = LoudnessTarget::stream;
    s.songTone = l.toneTarget();
    s.songSeconds = st.heardSeconds;

    // Before (and still when the whole song wasn't heard): the loudest 12 s at -14, the whole song about 1.6 dB under.
    const auto hookOnly = autoMaster (l.loudestWindow(), s);
    REQUIRE (hookOnly.ok);
    CHECK_THAT (hookOnly.targetLufs, WithinAbs (-14.0, 1.0e-9));
    const double before = measure (renderMaster (song, hookOnly.chain)).integratedLufs;
    CHECK (before < -15.0);

    // The whole song heard: its loudest part goes up by 0.8 of the gap, and the whole song reads about -14.
    s.songGapLu = st.loudestLufs - st.integratedLufs;
    REQUIRE (s.songGapLu > 1.5);
    const auto whole = autoMaster (l.loudestWindow(), s);
    REQUIRE (whole.ok);
    CHECK_THAT (whole.targetLufs, WithinAbs (-14.0 + std::round (kStreamGapShare * s.songGapLu * 10.0) / 10.0, 1.0e-9));
    CHECK (whole.reachedTarget);
    const auto master = measure (renderMaster (song, whole.chain));
    UNSCOPED_INFO ("gap " << s.songGapLu << " LU; whole song before " << before << ", now " << master.integratedLufs << " LUFS, " << master.truePeakDbtp << " dBTP");
    CHECK (std::abs (master.integratedLufs + 14.0) < 0.4);
    CHECK (master.truePeakDbtp <= whole.chain.limiter.ceilingDbtp + 0.1);
    CHECK (whole.summary.find ("whole song should read about") != std::string::npos);

    // Loud: services turn it down anyway, so the loudest part stays on the target.
    s.target = LoudnessTarget::loud;
    CHECK_THAT (autoMaster (l.loudestWindow(), s).targetLufs, WithinAbs (-9.0, 1.0e-9));
}

TEST_CASE ("Punch's reason for played bass at Balanced says why it stays at 0", "[automaster]")
{
    // Rock / Acoustic at Balanced leave the kick as played: the reason must say so, not that the kick already hits.
    const auto mix = testsig::trapLike (44100.0, 12.0);   // a sustained 808 under the kick
    for (const auto g : { Genre::rock, Genre::acoustic })
    {
        AutoMasterSettings s;
        s.genre = g;
        const auto r = autoMaster (mix, s);
        REQUIRE (r.ok);
        REQUIRE (r.analysis.hasLowEnd);
        REQUIRE (r.analysis.lowCrestDb < 9.0);
        CHECK (r.chain.bass.punch == 0.0);
        std::string why;
        for (const auto& x : r.reasons) if (x.module == "bass" && x.control == "Punch") why = x.why;
        INFO (why);
        CHECK (why.find ("choose Punchy") != std::string::npos);
        CHECK (why.find ("already hit clearly") == std::string::npos);
    }
}
