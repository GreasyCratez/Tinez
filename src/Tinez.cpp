// GreasyCratez Tinez: an electric piano that turns from tine to reed. SPDX-License-Identifier: MIT
// Copyright (c) 2026 GreasyCratez
//
// Signal flow (the piano is src/tz_engine.h, the effects are src/tz_fx.h):
//   MIDI -> bars (up to 32). Each bar: the note + the tone bar + two overtones, read by the tine's magnet and the reed's
//   capacitor at the same time; Morph mixes what they hear -> coil -> touch filter. Knock, key and felt noise. Glow, a soft pad.
//   -> grit in three bands -> valve drive (2x oversampled) -> bass / treble -> speaker -> squeeze -> wah -> phaser -> chorus
//   -> tremolo -> rotary speaker -> echo -> lo-fi (tape, record, old sampler) -> room -> width -> volume -> out.
//
// Parameters (the list, order and ids live in tools/panel.py, which writes src/tz_params.h; never reorder them):
//   0 Volume (the MPC nudges parameter 0 on every load, so it is the harmless one), then PIANO (the blend, both pianos'
//   tone, Lo-Fi), TINE, REED, KEYS (touch, action, condition, twin), AMP (amp, grit, wah, glow), MOTION (tremolo, chorus,
//   phaser, control), ROTARY, LO-FI, SPACE (echo, room, tuning, out). Last: Bar View, the picture of the bar on PIANO: worked
//   out about ten times a second on the audio thread, reported only when the picture changes, never in the two seconds after a
//   load. Nothing in the sound reads it.
//
// Realtime: no allocation, locks, files or logging in process(). Everything is built in the constructor and prepare().
#include "tz_engine.h"
#include "tz_fx.h"
#include "tz_params.h"
#include "tz_bank.h"
#include "gc_preset_report.h"

#include <memory>

using namespace tz;

class Tinez : public mpc::Plugin {
    std::unique_ptr<Piano> piano;
    std::unique_ptr<Fx> fx;
    FxSet set_;
    std::atomic<bool> clear{true};
    float sr = 44100.0f, wheel = 0;
    bool wheelMoved = false;
    int shown = -1, liveClock = 0, liveQuiet = 0;
    float swing = 0;

    static mpc::PluginInfo infoForHost() {
        mpc::PluginInfo i;
        i.name = "Tinez";
        i.vendor = "GreasyCratez";
        i.isInstrument = true;
        i.uniqueId = MPC_FOURCC('T', 'i', 'n', 'z');     // == "uid" in plugin.json
        i.version = 1020;                               // 0.1.2 = X*10000 + Y*1000 + Z*10
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 441000;
        return i;
    }
    static int pick(float x, int n) { return std::min(n - 1, std::max(0, int(x + 0.5f))); }
    static int whole(float x) { return int(std::floor(x + 0.5f)); }

    // ---- parameters -> settings, once a block ------------------------------------------------------------------
    void derive(const float* p, const mpc::ProcessContext& ctx) {
        auto pc = [&](int k) { return p[k] * 0.01f; };
        Ctl& c = piano->ctl;
        FxSet& f = set_;
        c.sr = f.sr = sr;
        const int wh = pick(p[kwheel], 5);
        const float w = wheelMoved ? wheel : 0.0f;
        c.wheel = wh;
        c.morph = sat(pc(kmorph) + (wh == 1 ? w : 0));
        c.byTouch = pc(kbytouch); c.byKey = pc(kbykey); c.fade = pc(kfade);
        c.bark = pc(kbark) + (wh == 2 ? w : 0); c.bell = pc(kbell); c.hammer = pc(khammer); c.ring = pc(kring);
        Side& t = c.tine;
        t.hammer = pc(kthammer); t.strike = pc(ktstrike); t.bell = pc(ktbell); t.ring = pc(ktring);
        t.bar = pc(ktbar); t.bloom = pc(ktbloom); t.decay = pc(ktdecay); t.knock = pc(ktknock);
        t.pos = pc(ktpos); t.dist = pc(ktdist); t.colour = pc(ktcoil); t.level = dB(p[ktlevel]);
        Side& r = c.reed;
        r.hammer = pc(krhammer); r.strike = pc(krstrike); r.bell = pc(kredge); r.ring = pc(krring);
        r.solder = pc(krsolder); r.buzz = pc(krbuzz); r.decay = pc(krdecay); r.knock = pc(krknock);
        r.pos = pc(krpos); r.dist = pc(krdist); r.colour = pc(krthin); r.level = dB(p[krlevel]);
        c.curve = pc(kcurve); c.dyn = pc(kdyn); c.mellow = pc(kmellow); c.opens = pc(kopens);
        c.release = pc(krelease); c.keyNoise = pc(kkeynoise); c.damper = pc(kdamper); c.spread = pc(kspread);
        c.age = pc(kage); c.serial = whole(p[kserial]); c.stretch = pc(kstretch); c.tune = p[ktune];
        c.twin = pc(ktwin); c.twDet = p[ktwdet]; c.twOct = pick(p[ktwoct], 3) - 1; c.twWide = pc(ktwwide);
        c.glow = pc(kglow); c.gSwell = pc(kgswell); c.gShade = pc(kgshade); c.gOct = pick(p[kgoct], 3) - 1;
        c.trans = whole(p[ktrans]); c.bendRange = float(whole(p[kbend]));

        float bpm = float(ctx.transport.bpm);
        if (!ctx.transport.tempoValid || !(bpm >= 20 && bpm <= 400)) bpm = 120;
        f.amp = pick(p[kamp], 5); f.drive = pc(kdrive); f.bassDb = p[kbass]; f.trebleDb = p[ktreble]; f.morph = c.morph;
        f.lo = pc(kgritlo); f.mid = pc(kgritmid); f.hi = pc(kgrithi); f.squeeze = pc(ksqueeze);
        f.wah = pick(p[kwah], 4); f.wFreq = pc(kwfreq); f.wDepth = pc(kwdepth); f.wReso = pc(kwreso); f.wheel = wheel;
        static const float tb[] = {0, 4, 2, 1, 0.75f, 0.5f, 1.0f / 3, 0.25f};          // beats a turn
        const int ts = pick(p[ktsync], 8);
        f.tType = pick(p[kttype], 4); f.tHz = ts ? bpm / (60.0f * tb[ts]) : p[ktrate];
        f.tDepth = sat(pc(ktdepth) + (wh == 0 ? w : 0)); f.tShape = pc(ktshape);
        c.noteTrem = f.tType == 2 ? f.tDepth : 0.0f; c.tremHz = f.tHz; c.tremShape = f.tShape;
        f.cType = pick(p[kctype], 5); f.cHz = p[kcrate]; f.cDepth = pc(kcdepth); f.cMix = pc(kcmix);
        f.pHz = p[kprate]; f.pDepth = pc(kpdepth); f.pFb = pc(kpfb); f.pMix = pc(kpmix);
        f.rotary = p[krotary] > 0.5f; f.speed = pick(p[kspeed], 3); f.slow = p[kslowrate]; f.fast = p[kfastrate];
        f.inertia = std::max(0.1f, pc(kinertia)); f.balance = pc(kbalance); f.hornTone = pc(khorntone); f.cabDrive = pc(kcabdrive);
        f.micWidth = pc(kmicwidth); f.micDist = pc(kmicdist); f.doppler = pc(kdoppler); f.rotMix = pc(krotmix);
        f.lofi = pc(klofi); f.lcut = p[klcut]; f.hcut = p[khcut]; f.mono = pc(kmono);
        f.wow = pc(kwow); f.flutter = pc(kflutter); f.tape = pc(ktape); f.drops = pc(kdrops);
        f.dust = pc(kdust); f.hiss = pc(khiss); f.hum = pc(khum); f.warp = pc(kwarp);
        f.bits = pc(kbits); f.rate = pc(ksrate); f.alias = pc(kalias); f.pump = pc(kpump);
        static const float eb[] = {0.25f, 1.0f / 3, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f};
        const int et = pick(p[ketime], 9);
        f.eMix = pc(kemix); f.eTape = et == 8; f.eSamples = (et < 7 ? eb[et] * 60.0f / bpm : et == 7 ? 0.105f : 0.34f) * sr;
        f.eFb = pc(kefb); f.eTone = pc(ketone);
        f.rMix = pc(krmix); f.rSize = pc(krsize); f.rDamp = pc(krdamp); f.air = pc(kair);
        f.width = pc(kwidth); f.volume = dB(p[kvolume]);
    }

    void midi(const mpc::MidiEvent& e) {
        const int ch = e.channel();
        if (e.isNoteOn()) { piano->noteOn(ch, e.note() & 127, float(e.velocity()) / 127.0f); return; }
        if (e.isNoteOff()) { piano->noteOff(ch, e.note() & 127); return; }
        if (e.isPitchBend()) { piano->bend = float(e.pitchBend()) / 8192.0f; return; }
        if (!e.isController()) return;
        const int cc = e.controller(), v = e.controllerValue();
        if (cc == 1) {
            wheel = float(v) / 127.0f; wheelMoved = true;
            if (piano->ctl.wheel == 3) fx->speedOver = v >= 64 ? 2 : 0;
        } else if (cc == 64) piano->setPedal(ch, v >= 64);
        else if (cc == 121) { piano->bend = 0; wheel = 0; wheelMoved = false; piano->setPedal(ch, false); }
        else if (cc == 120 || cc == 123) { piano->setPedal(ch, false); piano->allOff(ch, cc == 120); }
    }

    // ---- the picture: which shape the bar has and how far it swings --------------------------------------------
    void show(int frames) {
        if (liveQuiet > 0) { liveQuiet -= frames; return; }
        if ((liveClock -= frames) > 0) return;
        liveClock = int(sr / 12);
        const float e = std::min(1.0f, piano->meter * 0.55f);
        const float lv = e > 1e-3f ? std::sqrt(e) : 0.0f;
        const float to = lv * float(kSwings - 1);
        swing = std::fabs(to - swing) > 0.35f ? to : swing;                // a little slack so it does not flicker
        const int sw = std::min(kSwings - 1, std::max(0, whole(swing)));
        const int mo = std::min(kMorphs - 1, std::max(0, whole(piano->meterM * float(kMorphs - 1))));
        const int v = mo * kSwings + sw;
        const float value = float(v) / float(kMorphs * kSwings - 1);
        if (v == shown && std::fabs(get(kview) - value) < 1e-4f) return;
        shown = v;
        set(kview, value);
        notifyHostParameterChanged(kview);
    }

  public:
    Tinez() : mpc::Plugin(infoForHost()), piano(std::make_unique<Piano>()), fx(std::make_unique<Fx>()) {
        std::vector<float> seed(Count);
        for (int j = 0; j < Count; j++) {
            auto d = descriptor(j);
            if (j >= kSound) d.automatable = false;
            addParam(d);
            seed[j] = d.def;
        }
        for (const auto& program : factoryBank) {
            std::vector<float> v = seed;
            for (int j = 0; j < program.count; j++) v[program.values[j].id] = program.values[j].value;
            addProgram(program.name, v);
        }
        piano->reset(sr); fx->reset(sr);
    }

    bool formatValue(int index, float value, std::string& out) override {
        if (index >= kSound) { out.clear(); return true; }               // the picture: no text
        char b[32];
        const int n = whole(value);
        auto two = [&](const char* lo, const char* hi, const char* mid) {
            if (n == 0) out = mid; else { std::snprintf(b, sizeof b, "%s %d", n < 0 ? lo : hi, std::abs(n)); out = b; }
            return true;
        };
        switch (index) {
            case kmorph: if (n <= 0) out = "Tine"; else if (n >= 100) out = "Reed"; else { std::snprintf(b, sizeof b, "%d %%", n); out = b; } return true;
            case kbytouch: case kbykey: case kfade: return two("Tine", "Reed", "Off");
            case kbark: return two("Soft", "Bark", "Stock");
            case kbell: return two("Dark", "Bell", "Stock");
            case khammer: return two("Felt", "Hard", "Stock");
            case kring: return two("Short", "Long", "Stock");
            case kcurve: return two("Light", "Heavy", "Even");
            case kbalance: return two("Drum", "Horn", "Even");
            case ktrans: std::snprintf(b, sizeof b, "%+d st", n); out = n ? b : "0 st"; return true;
            case kbend: if (n == 0) { out = "Off"; return true; } break;
            case klcut: case khcut:
                if (value >= 1000) std::snprintf(b, sizeof b, "%.1f kHz", value * 0.001f); else std::snprintf(b, sizeof b, "%d Hz", n);
                out = b; return true;
            default: break;
        }
        const char* u = unitOf[index];
        if (!*u) return false;
        out = param(index).display(value) + " " + u;                     // the MPC shows only this text, so the unit goes in it
        return true;
    }
    void prepare(double, int) override { reset(); }
    void reset() override { clear.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1) return;
        float p[Count];
        for (int j = 0; j < Count; j++) {
            const float x = get(j);
            p[j] = std::isfinite(x) ? x : param(j).def;
        }
        const float rate = ctx.sampleRate >= 16000 && ctx.sampleRate <= 192000 ? float(ctx.sampleRate) : 44100.0f;
        if (clear.exchange(false, std::memory_order_acq_rel) || sr != rate) {
            sr = rate;
            piano->reset(sr); fx->reset(sr);
            wheel = 0; wheelMoved = false;
            liveQuiet = int(2 * sr); shown = -1; swing = 0;
        }
        derive(p, ctx);
        int event = 0, done = 0;
        while (done < ctx.numFrames) {
            while (event < ctx.numMidiEvents && ctx.midi[event].sampleOffset <= done) midi(ctx.midi[event++]);
            int n = std::min(TICK, ctx.numFrames - done);
            if (event < ctx.numMidiEvents) n = std::min(n, std::max(1, ctx.midi[event].sampleOffset - done));
            float l[TICK], r[TICK];
            piano->render(l, r, n);
            fx->process(set_, l, r, n, piano->sounding > 0);
            for (int i = 0; i < n; i++) {
                ctx.outputs[0][done + i] = l[i];
                if (ctx.numOutputs > 1) ctx.outputs[1][done + i] = r[i];
            }
            done += n;
        }
        while (event < ctx.numMidiEvents) midi(ctx.midi[event++]);
        show(ctx.numFrames);
    }

    // for the probe
    Piano& engine() { return *piano; }
    Fx& effects() { return *fx; }
};
GC_PLUGIN_ENTRY(Tinez)
