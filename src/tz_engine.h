// GreasyCratez Tinez: the piano. SPDX-License-Identifier: MIT. Copyright (c) 2026 GreasyCratez
//
// Our own design, written from published measurements and service manuals. No code from any other piano.
//
// A key strikes one BAR. The bar is four decaying rotations: the note, the second prong of the fork (the tone bar, a
// hair away in pitch, so the two swell against each other) and two overtones near 6.3-7.1 and 17.5-20 times the note.
// Its swing u and speed v are read by two pickups at once, each a law of where the bar is:
//     tine, a magnet:     out = v * 2u / (1 + u^2)^2       centred it gives the octave, off centre the note and its harmonics
//     reed, a capacitor:  out = v / (1 + u^2)^2            centred it is hollow (odd harmonics), off centre nasal; then the
//                                                          pickup's own resistor makes it thin
// Both are smooth and bounded, so a bigger swing means more harmonics that fall away evenly: bark without folding back.
// Morph mixes the two laws. They hear the same bar, so their notes are in phase and the mix is one piano changing.
//
// Bars are worked four at a time.
#pragma once
#include "tz_dsp.h"

namespace tz {

constexpr int NG = 8, NB = NG * 4;                // bars: up to 32 at once

struct Side {                                     // one piano's own settings (tine or reed)
    float hammer = 0.5f, strike = 0.4f, bell = 0.45f, ring = 0.45f, bar = 0.6f, bloom = 0.2f, decay = 0.5f, knock = 0.3f;
    float pos = 0.45f, dist = 0.45f, colour = 0.6f, level = 1.0f;     // colour: tine Coil, reed Thin
    float solder = 0.4f, buzz = 0.1f;
};

struct Ctl {
    float sr = 44100.0f;
    float morph = 0, byTouch = 0, byKey = 0, fade = 0, bark = 0, bell = 0, hammer = 0, ring = 0;
    Side tine, reed;
    float curve = 0, dyn = 0.7f, mellow = 0, opens = 0.6f, release = 0.25f, keyNoise = 0.15f, damper = 0.18f, spread = 0.25f;
    float age = 0.18f, stretch = 0.3f, tune = 0;
    int serial = 7;
    float twin = 0, twDet = 8, twWide = 0.6f; int twOct = 0;
    float glow = 0, gSwell = 0.45f, gShade = 0.3f; int gOct = 0;
    int trans = 0; float bendRange = 2;
    int wheel = 0;
    // each-note tremolo, worked out by the effects side
    float noteTrem = 0, tremHz = 4.6f, tremShape = 0.2f;
};

struct Body {                                     // what a bar needs besides its four rotations
    bool on = false, down = false, held = false, twin = false;
    int note = 0, ch = 0;
    float key = 60, f = 0, vel = 0, m = 0, m0 = 0, drift = 0, wT = 0, wR = 0, t60[4] = {}, r[4] = {}, ratio[4] = {}, tremPhase = 0;
    float glowTo = 0, glowK = 0, energy = 0;
    unsigned stamp = 0;
};

struct Piano {
    Ctl ctl;
    Rng rng;
    Body body[NB];
    // four rotations: x is the speed, y the place
    v4 x[4][NG], y[4][NG], c[4][NG], s[4][NG], r2[NG], r3[NG];
    v4 on[NG], onK[NG];                           // the hammer's push: the bar takes this long to get going
    v4 tg[NG], to[NG], rg[NG], ro[NG], bz[NG];    // each pickup: closeness and offset; buzz
    v4 wt[NG], wr[NG], dt[NG], dr[NG];            // the two laws' weights now, and their step a sample
    v4 rc[NG], rck[NG], lp1[NG], lp2[NG], k1[NG], k2[NG], pl[NG], pr[NG];
    v4 gx[2][NG], gy[2][NG], gc[2][NG], gs[2][NG], ga[NG], gt[NG], gk[NG];   // glow
    float bend = 0, wheelV = 0;
    bool pedal[16] = {};
    float lastPitchMul = -1;
    int tuneClock = 0;
    unsigned seq = 0;
    float dcl = 0, dcr = 0;                       // what a stolen bar leaves behind, faded out
    // knock and noise
    float kx[2] = {}, ky[2] = {}, kc[2] = {}, ks[2] = {}, nEnv = 0, nLow = 0, nz1 = 0, nz2 = 0, nTone = 0.2f;
    // loudness of each law with these settings
    float normT = 1, normR = 1, seen[8] = {};
    float fresh = -1;                             // how hard the newest note swings, for the picture
    int sounding = 0;
    float meter = 0, meterM = 0;

    void reset(float sr)
    {
        ctl.sr = sr;
        rng.s = 0x2545F491u;
        for (auto& b : body) b = Body{};
        std::memset(x, 0, sizeof x); std::memset(y, 0, sizeof y); std::memset(c, 0, sizeof c); std::memset(s, 0, sizeof s);
        v4* z[] = { r2, r3, on, onK, tg, to, rg, ro, bz, wt, wr, dt, dr, rc, rck, lp1, lp2, k1, k2, pl, pr, ga, gt, gk };
        for (v4* a : z) std::memset(a, 0, sizeof(v4) * NG);
        std::memset(gx, 0, sizeof gx); std::memset(gy, 0, sizeof gy); std::memset(gc, 0, sizeof gc); std::memset(gs, 0, sizeof gs);
        bend = wheelV = 0; std::memset(pedal, 0, sizeof pedal); lastPitchMul = -1;
        dcl = dcr = 0; nEnv = nLow = nz1 = nz2 = 0;
        const float hz[2] = { 88.0f, 171.0f }, t[2] = { 0.13f, 0.07f };
        for (int i = 0; i < 2; ++i)
        {
            const float a = 2 * kPi * hz[i] / sr, r = std::pow(10.0f, -3.0f / (t[i] * sr));
            kx[i] = ky[i] = 0; kc[i] = r * std::cos(a); ks[i] = r * std::sin(a);
        }
        seen[0] = -99; sounding = 0; meter = 0; fresh = -1;
    }

    // ---- the pickups' geometry ------------------------------------------------------------------------------------------
    static float gain(float dist, float bark) { return std::exp2(1.35f - 2.9f * dist + 1.3f * bark); }       // 1 / distance
    static float offT(float pos) { return 1.15f * pos; }
    static float gainR(float dist, float bark) { return 1.85f * gain(dist, bark); }
    static float offR(float pos) { return -(0.02f + 1.2f * pos); }     // the other way, so both laws bend the wave the same way and the Morph has no hole

    // the RMS each law gives for a middling note, so that moving a pickup changes the tone and not the volume
    void norms()
    {
        const float now[8] = { ctl.tine.pos, ctl.tine.dist, ctl.reed.pos, ctl.reed.dist, ctl.bark, 1, 1, 1 };
        if (std::memcmp(now, seen, sizeof now) == 0) return;
        std::memcpy(seen, now, sizeof now);
        const float a = 0.55f, g1 = gain(ctl.tine.dist, ctl.bark), o1 = offT(ctl.tine.pos), g2 = gainR(ctl.reed.dist, ctl.bark), o2 = offR(ctl.reed.pos);
        float t = 0, r = 0;
        for (int i = 0; i < 32; ++i)
        {
            const float ph = (float)i / 32.0f, pos = a * sinT(ph + 0.25f), spd = a * sinT(ph + 0.5f);
            float u = pos * g1 + o1, q = 1 / (1 + u * u);
            const float yt = 2 * u * q * q * spd * g1;
            u = pos * g2 + o2; q = 1 / (1 + u * u);
            const float yr = q * q * spd * g2;
            t += yt * yt; r += yr * yr;
        }
        normT = 0.30f / std::sqrt(t / 32 + 0.0006f);
        normR = 0.30f / std::sqrt(r / 32 + 0.0006f);
    }

    static uint32_t hash(uint32_t a) { a ^= a >> 16; a *= 0x7feb352dU; a ^= a >> 15; a *= 0x846ca68bU; a ^= a >> 16; return a; }
    float quirk(int key, int what) const          // this key's own fault, -1..1: always the same for one Serial No.
    {
        const uint32_t h = hash((uint32_t)(key + 1) * 7919u + (uint32_t)what * 104729u + (uint32_t)ctl.serial * 1299709u);
        const uint32_t g = hash(h ^ 0x9E3779B9u);
        return ((float)(h >> 8) + (float)(g >> 8)) * (1.0f / 16777216.0f) - 1.0f;
    }

    void setRotation(int i, float mul)            // pitch and decay -> the four rotations
    {
        Body& b = body[i];
        const int g = i >> 2, e = i & 3;
        const float sr = ctl.sr;
        for (int k = 0; k < 4; ++k)
        {
            const float f = b.f * mul * b.ratio[k];
            const float a = 2 * kPi * std::min(f, 0.49f * sr) / sr, r = b.r[k];
            c[k][g][e] = r * std::cos(a); s[k][g][e] = r * std::sin(a);
        }
        const float fg = b.f * mul * std::exp2((float)ctl.gOct);
        for (int k = 0; k < 2; ++k)
        {
            const float a = 2 * kPi * std::min(fg * (k ? 1.0024f : 0.9976f), 0.2f * sr) / sr;
            gc[k][g][e] = std::cos(a); gs[k][g][e] = std::sin(a);
        }
    }

    void setDecay(Body& b) { for (int k = 0; k < 4; ++k) b.r[k] = std::pow(10.0f, -3.0f / (b.t60[k] * ctl.sr)); }

    int take()                                    // a free bar, else the quietest that is let go, else the quietest
    {
        int best = -1; float bs = 1e9f;
        for (int i = 0; i < NB; ++i)
        {
            if (!body[i].on) return i;
            const float sc = body[i].energy + (body[i].down || body[i].held ? 100.0f : 0.0f);
            if (sc < bs) { bs = sc; best = i; }
        }
        const int g = best >> 2, e = best & 3;
        dcl += lp2[g][e] * pl[g][e]; dcr += lp2[g][e] * pr[g][e];
        return best;
    }

    void strike(int ch, int note, float vel, bool twin)
    {
        const Ctl& q = ctl;
        const float sr = q.sr;
        const int i = take(), g = i >> 2, e = i & 3;
        Body& b = body[i];
        b = Body{};
        b.on = b.down = true; b.note = note; b.ch = ch; b.stamp = ++seq; b.twin = twin;
        const int k = note + q.trans + (twin ? 12 * q.twOct : 0);
        const float key = (float)std::min(115, std::max(12, k));
        b.key = key;
        b.vel = vel;

        // where on the Morph this note is
        float m = twin ? 1.0f - q.morph : q.morph;
        m += q.byTouch * (vel - 0.55f) * 1.8f + q.byKey * (key - 62.0f) / 26.0f;
        b.m0 = sat(m); b.m = b.m0; b.drift = 0;
        const float M = b.m0;
        auto mix = [&](float Side::*p) { return lerp(q.tine.*p, q.reed.*p, M); };

        const float ag = q.age * q.age;
        const float st = (key - 62.0f) / 40.0f;
        const float cents = q.tune + q.stretch * 14.0f * st * st * st + ag * 14.0f * quirk(k, 0) + (twin ? q.twDet : -0.35f * q.twDet * q.twin);
        b.f = 440.0f * std::exp2((key - 69.0f + cents * 0.01f) / 12.0f);

        // the blow: how far the bar swings (bigger in the bass) and how sharp the hammer is
        const float swing = 1.55f * std::exp2((60.0f - key) / 27.0f) * (key > 84 ? std::exp2((84.0f - key) / 20.0f) : 1.0f);
        const float blow = 0.045f + 0.955f * std::pow(vel, 1.55f);
        const float hard = clampf(mix(&Side::hammer) + 0.5f * q.hammer + 0.10f * st, 0.0f, 1.2f);
        const float A = std::min(swing, 2.4f) * blow;

        // decay of the note, seconds to -60 dB
        const float ringMul = std::exp2(2.0f * q.ring);
        const float tT = 17.0f * std::exp2((48.0f - key) / 21.0f) * std::exp2((q.tine.decay - 0.5f) * 4.0f);
        const float dbs = 0.26f * std::exp(0.049f * key);
        const float tR = clampf(60.0f / dbs, 0.9f, 26.0f) * std::exp2((q.reed.decay - 0.5f) * 4.0f) * std::exp2((q.reed.solder - 0.4f) * 0.8f);
        const float T = std::max(0.08f, std::exp(lerp(std::log(tT), std::log(tR), M)) * ringMul * (1.0f + 0.5f * ag * quirk(k, 1)));
        const float bar = lerp(0.12f + 0.80f * q.tine.bar, 0.72f, M);
        const float bloomHz = lerp(q.tine.bloom, 0.04f, M) * lerp(0.35f, 1.5f, sat((key - 30.0f) / 60.0f)) * (1.0f + 0.4f * quirk(k, 2));
        b.t60[0] = std::max(0.06f, T * lerp(0.16f, 0.34f, M)); b.t60[1] = T;
        b.ratio[0] = 1.0f; b.ratio[1] = 1.0f + bloomHz / b.f;
        // overtones: the tine's sit higher (its tuning spring), the reed's move with the solder
        b.ratio[2] = lerp(7.05f, 6.27f + 1.1f * q.reed.solder, M) * (1.0f + 0.02f * q.age * quirk(k, 3));
        b.ratio[3] = lerp(19.6f, 17.55f + 2.6f * q.reed.solder, M) * (1.0f + 0.03f * q.age * quirk(k, 4));
        const float ring = std::exp2((mix(&Side::ring) - 0.45f) * 5.0f + 1.5f * q.ring) * std::exp2((60.0f - key) / 30.0f);
        b.t60[2] = clampf(lerp(0.95f, 0.30f, M) * ring, 0.02f, 8.0f);
        b.t60[3] = clampf(lerp(0.22f, 0.10f, M) * ring, 0.01f, 3.0f);
        const float nyq = 0.46f * sr;
        const float where = lerp(q.tine.strike, q.reed.strike, M);
        const float n2 = 0.15f + std::fabs(std::cos(kPi * (0.12f + 0.62f * where))) * 1.1f, n3 = 0.15f + std::fabs(std::cos(kPi * (0.3f + 1.7f * where)));
        const float bl = std::max(0.0f, mix(&Side::bell) + 0.5f * q.bell) * (1.0f + 0.7f * q.age * quirk(k, 5));
        const float sharp = std::exp2((hard - 0.5f) * 3.2f) * (0.35f + 0.65f * vel);
        const float top = std::min(swing, 1.6f) * std::pow(vel, 1.15f);
        float a2 = top * bl * bl * 1.25f * sharp * n2 / b.ratio[2];
        float a3 = top * bl * bl * 0.75f * sharp * sharp * n3 / b.ratio[3];
        if (b.f * b.ratio[2] > nyq) a2 = 0;
        if (b.f * b.ratio[3] > nyq) a3 = 0;
        const float amp[4] = { A * (1 - bar), A * bar, a2, a3 };
        const float ph1 = -0.16f * lerp(q.tine.bloom, 0.0f, M);                       // the second prong starts a little behind
        for (int j = 0; j < 4; ++j) { x[j][g][e] = amp[j]; y[j][g][e] = 0; }
        x[1][g][e] = amp[1] * std::cos(2 * kPi * ph1); y[1][g][e] = amp[1] * std::sin(2 * kPi * ph1);
        r2[g][e] = b.ratio[2]; r3[g][e] = b.ratio[3];
        setDecay(b);
        setRotation(i, pitchMul());

        // the push: a soft hammer stays on the bar longer
        const float ms = std::min(lerp(5.0f, 0.35f, sat(hard)) * (1.25f - 0.55f * vel), 900.0f / b.f);
        on[g][e] = 0; onK[g][e] = 1.0f / std::max(2.0f, ms * 0.001f * sr);

        // this key's pickups
        const float w = std::exp2(0.55f * ag * quirk(k, 6));
        tg[g][e] = gain(q.tine.dist, q.bark) * w; to[g][e] = offT(q.tine.pos) + 0.35f * ag * quirk(k, 7);
        rg[g][e] = gainR(q.reed.dist, q.bark) * w; ro[g][e] = offR(q.reed.pos) + 0.35f * ag * quirk(k, 8);
        bz[g][e] = q.reed.buzz * q.reed.buzz * 2.2f * std::exp2(std::min(0.0f, (62.0f - key) / 12.0f));
        rck[g][e] = onePole(rcHz(), sr);

        // loudness: the swing already makes hard notes louder and the bass bigger; Dynamics and the voicing even that out
        const float flat = std::pow(std::min(swing, 2.4f) / 1.55f, -0.85f);
        const float even = std::pow(blow / 0.42f, -(1.0f - lerp(0.25f, 1.12f, q.dyn)));
        const float lv = flat * even * dB(3.0f * ag * quirk(k, 9)) * (twin ? 1.0f : 1.0f);
        const float rcGain = std::sqrt(1.0f + (b.f / rcHz()) * (b.f / rcHz()));
        b.wT = lv; b.wR = lv * rcGain;
        wt[g][e] = wr[g][e] = dt[g][e] = dr[g][e] = 0; rc[g][e] = lp1[g][e] = lp2[g][e] = 0;
        aim(i, true);

        // the coil, then the soft filter that hard notes open
        const float coil = lerp(1700.0f * std::exp2(3.2f * q.tine.colour), 9500.0f, M);
        k1[g][e] = onePole(coil, sr);
        const float close = q.mellow * (1.0f - q.opens * vel);
        const float cut = q.mellow > 0.001f ? std::min(18000.0f, std::max(b.f * 1.1f, 260.0f) * std::exp2((1.0f - close) * 5.2f)) : 20000.0f;
        k2[g][e] = q.mellow > 0.001f ? onePole(cut, sr) : 1.0f;

        float pan = q.spread * clampf((key - 64.0f) / 34.0f, -1.0f, 1.0f) * 0.8f;
        if (q.twin > 0.001f) pan += (twin ? 0.5f : -0.5f * q.twin) * q.twWide;
        pan = clampf(pan, -1.0f, 1.0f);
        pl[g][e] = std::sqrt(0.5f * (1 - pan)) * 1.4142f; pr[g][e] = std::sqrt(0.5f * (1 + pan)) * 1.4142f;
        b.tremPhase = 0.61803f * (float)(b.stamp & 63);

        // glow: starts silent, swells while the key is down
        ga[g][e] = 0;
        b.glowTo = twin ? 0.0f : (0.35f + 0.65f * vel) * std::exp2((60.0f - std::max(key, 60.0f)) / 36.0f);
        b.glowK = timeCoef(0.004f + q.gSwell * q.gSwell * 2.2f, sr);
        gt[g][e] = b.glowTo; gk[g][e] = b.glowK;
        for (int j = 0; j < 2; ++j) { const float a = 2 * kPi * rng.uni(); gx[j][g][e] = std::cos(a); gy[j][g][e] = std::sin(a); }

        if (!twin)
        {
            const float kn = mix(&Side::knock), thump = kn * kn * vel * vel * 0.55f;
            for (int j = 0; j < 2; ++j) ky[j] += thump * (j ? 0.6f : 1.0f);
            nEnv = std::min(1.2f, nEnv + q.keyNoise * q.keyNoise * (0.10f + 0.5f * vel) + kn * kn * 0.20f * vel * vel * hard);
            nTone = 0.10f + 0.22f * hard;
            fresh = A;
        }
    }

    float rcHz() const { return 180.0f * std::exp2(ctl.reed.colour * 4.6f); }                    // Thin: 180 Hz .. 4.4 kHz, 880 at 50
    float pitchMul() const { return std::exp2(bend * ctl.bendRange / 12.0f); }

    void aim(int i, bool now)                     // the two laws' weights for this bar, 16 samples from now
    {
        Body& b = body[i];
        const int g = i >> 2, e = i & 3;
        const Ctl& q = ctl;
        float base = b.twin ? 1.0f - q.morph : q.morph;
        base += q.byTouch * (b.vel - 0.55f) * 1.8f + q.byKey * (b.key - 62.0f) / 26.0f;
        const float m = sat(sat(base) + q.fade * b.drift);
        b.m += (m - b.m) * (now ? 1.0f : 0.06f);
        float lv = b.twin ? q.twin : 1.0f;
        if (q.noteTrem > 0.001f)
        {
            float o = sinT(b.tremPhase);
            o = lerp(o, shape(o * 4.0f), q.tremShape);
            lv *= 1.0f - q.noteTrem * (0.5f + 0.5f * o) * 0.9f;
        }
        const float a = (1.0f - b.m) * b.wT * normT * q.tine.level * lv, r = b.m * b.wR * normR * q.reed.level * lv;
        if (now) { wt[g][e] = a; wr[g][e] = r; dt[g][e] = dr[g][e] = 0; }
        else { dt[g][e] = (a - wt[g][e]) * (1.0f / TICK); dr[g][e] = (r - wr[g][e]) * (1.0f / TICK); }
    }

    void damp(int i, float seconds)               // the felt lands on the bar
    {
        Body& b = body[i];
        b.down = b.held = false;
        const float up = std::exp2((60.0f - b.key) / 40.0f);
        for (int k = 0; k < 4; ++k) b.t60[k] = std::min(b.t60[k], std::max(0.008f, seconds * up * (k < 2 ? 1.0f : 0.3f)));
        setDecay(b);
        setRotation(i, pitchMul());
        gt[i >> 2][i & 3] = 0;
        gk[i >> 2][i & 3] = timeCoef(0.05f + 0.5f * ctl.release + 0.5f * ctl.gSwell * ctl.gSwell, ctl.sr);
    }
    float releaseTime() const { return 0.05f * std::exp2(ctl.release * 6.2f); }                  // 50 ms .. 3.7 s

    void noteOn(int ch, int note, float v)
    {
        const float vel = std::pow(clampf(v, 0.004f, 1.0f), std::exp2(ctl.curve * 1.2f));
        for (int i = 0; i < NB; ++i)              // the hammer lands on a bar that still rings: it stops it first
            if (body[i].on && body[i].note == note && body[i].ch == ch) damp(i, 0.035f);
        strike(ch, note, vel, false);
        if (ctl.twin > 0.001f) strike(ch, note, vel, true);
    }
    void noteOff(int ch, int note)
    {
        bool any = false;
        for (int i = 0; i < NB; ++i)
        {
            Body& b = body[i];
            if (!b.on || !b.down || b.note != note || b.ch != ch) continue;
            b.down = false;
            if (pedal[ch]) b.held = true;
            else { damp(i, releaseTime()); any = true; }
        }
        if (any) felt(1.0f);
    }
    void felt(float n)
    {
        const float d = ctl.damper * ctl.damper * n;
        nLow = std::min(1.0f, nLow + 0.5f * d);
        ky[0] += 0.10f * d;
    }
    void setPedal(int ch, bool down)
    {
        if (pedal[ch] && !down)
        {
            int n = 0;
            for (int i = 0; i < NB; ++i) if (body[i].on && body[i].held && body[i].ch == ch) { damp(i, releaseTime()); ++n; }
            if (n) felt(std::min(2.0f, 0.8f + 0.2f * (float)n));
        }
        pedal[ch] = down;
    }
    void allOff(int ch, bool hard)
    {
        for (int i = 0; i < NB; ++i) if (body[i].on && body[i].ch == ch) damp(i, hard ? 0.01f : releaseTime());
    }

    // n samples, n <= TICK, stereo
    void render(float* L, float* R, int n)
    {
        norms();
        const float sr = ctl.sr;
        const float mul = pitchMul();
        bool retune = false;
        if (--tuneClock <= 0) { tuneClock = 3; retune = mul != lastPitchMul; lastPitchMul = mul; }     // about 900 times a second is smooth
        const float dk = 1.0f - std::exp(-(float)TICK / (1.1f * sr)), ti = ctl.tremHz * (float)n / sr;
        const bool glowOn = ctl.glow > 0.001f;
        v4 accL[TICK], accR[TICK];
        std::memset(accL, 0, sizeof accL); std::memset(accR, 0, sizeof accR);
        const v4 one = splat(1.0f), two = splat(2.0f);
        sounding = 0; meter = 0;
        float mSum = 0, eSum = 1e-9f;
        const float shade = ctl.gShade, glowG = ctl.glow * ctl.glow * 0.42f;
        const v4 h2 = splat(shade * 0.9f), h3 = splat(shade * shade * 0.9f), gg = splat(glowG);
        const v4 buzzAt = splat(-2.1f), buzzQ = splat(5.0f);
        for (int g = 0; g < NG; ++g)
        {
            bool any = false, buzz = false;
            for (int e = 0; e < 4; ++e)
            {
                const int i = g * 4 + e;
                Body& b = body[i];
                if (!b.on) continue;
                any = true;
                ++sounding;
                if (retune) setRotation(i, mul);
                b.drift += dk * (1.0f - b.drift);
                b.tremPhase += ti; if (b.tremPhase >= 1.0f) b.tremPhase -= 1.0f;
                aim(i, false);
                buzz = buzz || (bz[g][e] > 0.003f && b.m > 0.01f);
            }
            if (!any) continue;
            v4 X0 = x[0][g], Y0 = y[0][g], X1 = x[1][g], Y1 = y[1][g], X2 = x[2][g], Y2 = y[2][g], X3 = x[3][g], Y3 = y[3][g];
            const v4 C0 = c[0][g], S0 = s[0][g], C1 = c[1][g], S1 = s[1][g], C2 = c[2][g], S2 = s[2][g], C3 = c[3][g], S3 = s[3][g];
            const v4 R2 = r2[g], R3 = r3[g], TG = tg[g], TO = to[g], RG = rg[g], RO = ro[g], DT = dt[g], DR = dr[g], RK = rck[g], K1 = k1[g], K2 = k2[g];
            const v4 OK = onK[g], BZ = bz[g], PL = pl[g], PR = pr[g];
            v4 O = on[g], W1 = wt[g], W2 = wr[g], RC = rc[g], L1 = lp1[g], L2 = lp2[g];
            for (int i = 0; i < n; ++i)
            {
                O = O + OK; O = (v4)(((O < one) & (__typeof__(O < one))O) | ((O >= one) & (__typeof__(O < one))one));
                const v4 E = O * O * (splat(3.0f) - two * O);
                const v4 u = (Y0 + Y1 + Y2 + Y3) * E, v = (X0 + X1 + R2 * X2 + R3 * X3) * E;
                v4 t = X0 * C0 - Y0 * S0; Y0 = X0 * S0 + Y0 * C0; X0 = t;
                t = X1 * C1 - Y1 * S1; Y1 = X1 * S1 + Y1 * C1; X1 = t;
                t = X2 * C2 - Y2 * S2; Y2 = X2 * S2 + Y2 * C2; X2 = t;
                t = X3 * C3 - Y3 * S3; Y3 = X3 * S3 + Y3 * C3; X3 = t;
                const v4 ut = u * TG + TO, qt = recip(one + ut * ut);
                const v4 ur = u * RG + RO;
                v4 qr = recip(one + ur * ur); qr = qr * qr;
                if (buzz) { const v4 z = ur - buzzAt; qr += BZ * recip(one + buzzQ * z * z); }
                RC += RK * (qr * v * RG - RC);
                const v4 mixd = W1 * two * ut * qt * qt * v * TG + W2 * RC;
                W1 += DT; W2 += DR;
                L1 += K1 * (mixd - L1);
                L2 += K2 * (L1 - L2);
                accL[i] += L2 * PL; accR[i] += L2 * PR;
            }
            x[0][g] = X0; y[0][g] = Y0; x[1][g] = X1; y[1][g] = Y1; x[2][g] = X2; y[2][g] = Y2; x[3][g] = X3; y[3][g] = Y3;
            on[g] = O; wt[g] = W1; wr[g] = W2; rc[g] = RC; lp1[g] = L1; lp2[g] = L2;
            if (glowOn)
            {
                v4 G = ga[g];
                const v4 GT = gt[g], GK = gk[g];
                for (int k = 0; k < 2; ++k)
                {
                    v4 GX = gx[k][g], GY = gy[k][g], A = G;
                    const v4 GC = gc[k][g], GS = gs[k][g];
                    v4* out = k ? accR : accL; v4* other = k ? accL : accR;
                    for (int i = 0; i < n; ++i)
                    {
                        A += GK * (GT - A);
                        const v4 w = (GY * (one + h2 * GX) + h3 * GY * (splat(0.75f) - GY * GY)) * A * gg;
                        const v4 t = GX * GC - GY * GS; GY = GX * GS + GY * GC; GX = t;
                        out[i] += w; other[i] += splat(0.35f) * w;
                    }
                    const v4 r = splat(1.5f) - splat(0.5f) * (GX * GX + GY * GY);
                    gx[k][g] = GX * r; gy[k][g] = GY * r;
                    if (k) G = A;
                }
                ga[g] = G;
            }
            const v4 en = X0 * X0 + Y0 * Y0 + X1 * X1 + Y1 * Y1 + splat(20.0f) * (X2 * X2 + Y2 * Y2) + splat(100.0f) * (X3 * X3 + Y3 * Y3);
            for (int e = 0; e < 4; ++e)
            {
                Body& b = body[g * 4 + e];
                if (!b.on) continue;
                b.energy = en[e];
                mSum += en[e] * b.m; eSum += en[e];
                const bool pad = glowOn && (gt[g][e] > 0 || ga[g][e] > 2e-4f);
                if (en[e] < 4e-9f && !pad)
                {
                    b.on = false; ga[g][e] = 0;
                    for (int k = 0; k < 4; ++k) x[k][g][e] = y[k][g][e] = 0;
                    wt[g][e] = wr[g][e] = dt[g][e] = dr[g][e] = rc[g][e] = lp1[g][e] = lp2[g][e] = 0;
                }
            }
        }
        meter = std::sqrt(eSum); meterM = sounding ? mSum / eSum : ctl.morph;
        // knock, key and felt noise, what stolen bars left
        const float dq = std::exp(-1.0f / (0.004f * sr)), nk = std::exp(-1.0f / (0.012f * sr)), lk = std::exp(-1.0f / (0.030f * sr));
        for (int i = 0; i < n; ++i)
        {
            float m = 0;
            for (int j = 0; j < 2; ++j) { const float t = kx[j] * kc[j] - ky[j] * ks[j]; ky[j] = kx[j] * ks[j] + ky[j] * kc[j]; kx[j] = t; m += t; }
            if (nEnv > 1e-5f || nLow > 1e-5f)
            {
                const float w = rng.bi();
                nz1 += nTone * (w * nEnv - nz1); nz2 += 0.05f * (w * nLow - nz2);
                m += 0.8f * nz1 + 1.6f * nz2;
                nEnv *= nk; nLow *= lk;
            }
            dcl *= dq; dcr *= dq;
            const v4 a = accL[i], b = accR[i];
            L[i] = a[0] + a[1] + a[2] + a[3] + m + dcl;
            R[i] = b[0] + b[1] + b[2] + b[3] + m + dcr;
        }
        for (int j = 0; j < 2; ++j) if (std::fabs(kx[j]) + std::fabs(ky[j]) < 1e-7f) kx[j] = ky[j] = 0;
    }
};

}  // namespace tz
