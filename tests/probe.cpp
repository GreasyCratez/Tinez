// Tinez probe: runs the real plugin class with no host.   build/probe [--wav]
// Tuning, the harmonics of both pianos by key and touch, loudness along the Morph, clicks when it moves, decay and release,
// folding, every knob does something, every program (finite, bounded, audible, balanced, ends), a random stress run, speed.
// Writes build/levels.txt for tools/bank.py --level.
#define GC_PLUGIN_ENTRY(X)
#include "../src/Tinez.cpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using E = mpc::MidiEvent;
using Clock = std::chrono::steady_clock;

static void check(bool ok, const char* label) {
    if (!ok) { std::fprintf(stderr, "FAIL %s\n", label); std::exit(1); }
}
static Tinez* plugin;
static float L[512], R[512], *out[] = {L, R};
static double rate = 44100, spent = 0;
static long rendered = 0;
static std::vector<float> tape;
static bool record = false;

static void block(int n, std::initializer_list<E> events = {}) {
    mpc::ProcessContext c;
    c.outputs = out; c.numOutputs = 2; c.numFrames = n;
    c.midi = events.begin(); c.numMidiEvents = int(events.size());
    c.sampleRate = rate;
    auto start = Clock::now();
    plugin->process(c);
    spent += std::chrono::duration<double>(Clock::now() - start).count();
    rendered += n;
    for (int j = 0; j < n; j++) {
        check(std::isfinite(L[j]) && std::isfinite(R[j]), "finite");
        check(std::fabs(L[j]) <= 1.0f && std::fabs(R[j]) <= 1.0f, "bounded");
        if (record) { tape.push_back(L[j]); tape.push_back(R[j]); }
    }
}
static void run(double seconds) { for (int s = 0; s < int(seconds * rate); s += 128) block(128); }
static void fresh(int program) {
    delete plugin;
    plugin = new Tinez();
    plugin->prepare(rate, 512);
    plugin->setProgram(program);
    plugin->reset();
}
static void setp(int id, float v) { plugin->set(id, v); }
static void wav(const char* path) {
    FILE* f = std::fopen(path, "wb");
    check(f, "wav file");
    uint32_t bytes = uint32_t(tape.size() * 2), sr = uint32_t(rate);
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 4, 1, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 8, 1, f); u32(16); u16(1); u16(2);
    u32(sr); u32(sr * 4); u16(4); u16(16); std::fwrite("data", 4, 1, f); u32(bytes);
    for (float s : tape) { int16_t v = int16_t(std::lround(clampf(s, -1, 1) * 32767)); std::fwrite(&v, 2, 1, f); }
    std::fclose(f);
}
static int programCalled(const char* name) {
    for (int i = 0; i < plugin->numPrograms(); i++)
        if (!std::strcmp(plugin->programName(i), name)) return i;
    check(false, name);
    return 0;
}
static std::vector<double> capture(int N, const float* ch = L) {
    std::vector<double> x(N);
    for (int s = 0; s < N; s += 128) { block(128); for (int i = 0; i < 128; i++) x[s + i] = ch[i]; }
    return x;
}
static double power(const std::vector<double>& x, double hz) {       // Blackman-Harris window, one DFT bin
    const double pi = 3.14159265358979323846;
    int N = int(x.size());
    double re = 0, im = 0, w = 2 * pi * hz / rate;
    for (int i = 0; i < N; i++) {
        double a = 2 * pi * i / N, v = x[i] * (0.35875 - 0.48829 * std::cos(a) + 0.14128 * std::cos(2 * a) - 0.01168 * std::cos(3 * a));
        re += v * std::cos(w * i); im -= v * std::sin(w * i);
    }
    return re * re + im * im;
}
static double pdB(double p) { return 10 * std::log10(p + 1e-30); }
static double rms(const std::vector<double>& x, int a, int b) { double s = 0; for (int i = a; i < b; i++) s += x[i] * x[i]; return std::sqrt(s / std::max(1, b - a)); }

static void bank(bool save) {
    FILE* lv = std::fopen("build/levels.txt", "w");
    check(lv, "build/levels.txt");
    int count = plugin->numPrograms();
    for (int pr = 0; pr < count; pr++) {
        fresh(pr);
        run(2.2);                                            // the two seconds after a load
        record = save; tape.clear();
        block(128, {E::noteOn(0, 43, 100), E::noteOn(0, 60, 100), E::noteOn(0, 64, 96), E::noteOn(0, 67, 104), E::noteOn(0, 72, 110)});
        double sl = 0, sr2 = 0, peak = 0; long n = 0;
        for (int s = 0; s < int(3 * rate); s += 128) {
            block(128);
            for (int i = 0; i < 128; i++) { sl += L[i] * L[i]; sr2 += R[i] * R[i]; peak = std::max(peak, double(std::max(std::fabs(L[i]), std::fabs(R[i])))); n++; }
        }
        block(128, {E::noteOff(0, 43), E::noteOff(0, 60), E::noteOff(0, 64), E::noteOff(0, 67), E::noteOff(0, 72)});
        run(14);
        double tail = 0;
        for (int i = 0; i < 128; i++) tail = std::max(tail, double(std::fabs(L[i])));
        double l = pdB(sl / n), r = pdB(sr2 / n), both = pdB((sl + sr2) / (2 * n));
        std::printf("program %2d %-18s %6.1f dB rms, peak %.2f, L-R %+.1f dB\n", pr, plugin->programName(pr), both, peak, l - r);
        std::fprintf(lv, "LEVEL\t%s\t%.2f\t%.4f\n", plugin->programName(pr), both, peak);
        check(both > -45, "a program is audible");
        check(std::fabs(l - r) < 5, "a program is balanced");     // a slow horn leans a short note to one microphone
        check(tail < 1e-4, "a program ends after its keys are up");
        if (save) { char path[160]; std::snprintf(path, sizeof path, "build/demo/%02d %s.wav", pr, plugin->programName(pr)); wav(path); record = false; }
    }
    std::fclose(lv);
}

static void stress() {
    Rng rng;
    for (double sr : {44100.0, 48000.0, 96000.0}) {
        rate = sr;
        fresh(0);
        int held[8] = {0};
        for (int b = 0; b < 2500; b++) {
            if (rng.uni() < 0.3f)
                for (int k = 0; k < 6; k++) {
                    int j = int(rng.uni() * kSound);
                    const auto& d = plugin->param(j);
                    setp(j, d.min + (d.max - d.min) * rng.uni());
                }
            if (rng.uni() < 0.02f) plugin->setProgram(int(rng.uni() * plugin->numPrograms()));
            int slot = int(rng.uni() * 8), n = 1 + int(rng.uni() * rng.uni() * 511);
            E ev[3]; int ne = 0;
            if (rng.uni() < 0.4f) {
                if (held[slot]) { ev[ne++] = E::noteOff(slot % 3, held[slot], 0); held[slot] = 0; }
                else { held[slot] = 20 + int(rng.uni() * 90); ev[ne++] = E::noteOn(slot % 3, held[slot], 1 + int(rng.uni() * 126), int(rng.uni() * n)); }
            }
            if (rng.uni() < 0.1f) ev[ne++] = E::cc(0, rng.uni() < 0.5f ? 1 : 64, int(rng.uni() * 127), n - 1);
            if (rng.uni() < 0.05f) { E e; e.size = 3; e.data[0] = 0xE0; e.data[1] = uint8_t(rng.uni() * 127); e.data[2] = uint8_t(rng.uni() * 127); e.sampleOffset = 0; ev[ne++] = e; }
            std::sort(ev, ev + ne, [](const E& a, const E& b2) { return a.sampleOffset < b2.sampleOffset; });
            mpc::ProcessContext c;
            c.outputs = out; c.numOutputs = 2; c.numFrames = n; c.midi = ev; c.numMidiEvents = ne; c.sampleRate = rate;
            plugin->process(c);
            for (int j = 0; j < n; j++) check(std::isfinite(L[j]) && std::isfinite(R[j]) && std::fabs(L[j]) <= 1 && std::fabs(R[j]) <= 1, "stress: finite and bounded");
        }
    }
    rate = 44100;
    std::printf("stress: random knobs, programs and notes at 44.1, 48 and 96 kHz, blocks of 1 to 512: fine\n");
}


// The piano alone: no knock, noise, age, amp, squeeze, room.
static void bare(double morph) {
    fresh(0);
    for (int k : {ktknock, krknock, kkeynoise, kdamper, kage, kdrive, ksqueeze, krmix, kspread, kstretch}) setp(k, 0);
    setp(kamp, 1); setp(kvolume, -12); setp(kmorph, float(morph));
}
static void tuning() {
    for (double m : {0.0, 50.0, 100.0})
        for (int note : {33, 57, 81}) {
            bare(m); setp(ktbloom, 0); setp(ktbell, 0); setp(kredge, 0);
            block(128, {E::noteOn(0, note, 80)}); run(0.2);
            auto x = capture(16384);
            double want = 440 * std::pow(2.0, (note - 69) / 12.0), best = -1e9, at = 0;
            for (double c = -30; c <= 30; c += 1) { double p = power(x, want * std::pow(2, c / 1200)); if (p > best) { best = p; at = c; } }
            check(std::fabs(at) <= 3, "in tune");
        }
    std::printf("tuning: A1, A3, A5 within 3 cents at Morph 0, 50 and 100\n");
}
static double level(double seconds = 0.4) { auto x = capture(int(seconds * rate / 128) * 128); return 20 * std::log10(rms(x, 0, int(x.size())) + 1e-12); }
static void harmonics() {
    std::printf("harmonics (dB against the loudest), 0.1 to 0.47 s after the strike\n");
    for (double m : {0.0, 50.0, 100.0})
        for (int note : {36, 48, 60, 72, 84})
            for (int vel : {35, 80, 120}) {
                bare(m);
                block(128, {E::noteOn(0, note, vel)}); run(0.1);
                auto x = capture(16384);
                double f = 440 * std::pow(2.0, (note - 69) / 12.0), h[8], top = -300;
                for (int k = 0; k < 8; k++) { h[k] = f * (k + 1) < 20000 ? pdB(power(x, f * (k + 1))) : -300; top = std::max(top, h[k]); }
                std::printf("  morph %3.0f note %d vel %3d:", m, note, vel);
                for (double v : h) std::printf(" %5.0f", std::max(-99.0, v - top));
                std::printf("   level %.1f dB\n", 20 * std::log10(rms(x, 0, 8192)));
            }
}
static void morphing() {
    // turning Morph changes the tone and not the loudness, with the knob set before the note and while it is held
    double lo = 1e9, hi = -1e9;
    for (int m = 0; m <= 100; m += 10) {
        bare(m); block(128, {E::noteOn(0, 55, 90), E::noteOn(0, 62, 90)}); run(0.05);
        double v = level(); lo = std::min(lo, v); hi = std::max(hi, v);
        std::printf("morph %3d: %.1f dB\n", m, v);
    }
    check(hi - lo < 4.5, "one loudness from tine to reed");
    bare(0); block(128, {E::noteOn(0, 50, 100)}); run(0.3);
    double jump = 0; float last = L[127];
    for (int s = 0; s < 400; s++) { setp(kmorph, s / 4.0f); block(64); for (int i = 0; i < 64; i++) { jump = std::max(jump, double(std::fabs(L[i] - last))); last = L[i]; } }
    std::printf("morph: swept while a note is held, biggest step between samples %.4f\n", jump);
    check(jump < 0.06, "no clicks when Morph moves");
}
static void decays() {
    for (double m : {0.0, 100.0})
        for (int note : {36, 60, 84}) {
            bare(m); block(128, {E::noteOn(0, note, 90)}); run(0.05);
            double a = level(0.2); run(0.8); double b = level(0.2); run(1.8); double c = level(0.2);
            std::printf("decay: morph %3.0f note %d: %.1f dB after 1 s, %.1f dB after 3 s\n", m, note, b - a, c - a);
            check(c < a - 1.5 && c > a - 60, "a held note dies away, slowly");
        }
    bare(0); block(128, {E::noteOn(0, 60, 90)}); run(0.5); double a = level(0.05);
    block(128, {E::noteOff(0, 60)}); run(0.5); double b = level(0.05);
    std::printf("release: %.1f dB half a second after the key is up\n", b - a);
    check(b < a - 40, "the felt stops the bar");
    bare(0); block(128, {E::cc(0, 64, 127), E::noteOn(0, 60, 90)}); run(0.5); a = level(0.05);
    block(128, {E::noteOff(0, 60)}); run(0.5); b = level(0.05);
    check(b > a - 8, "the pedal holds it");
    block(128, {E::cc(0, 64, 0)}); run(1.0);
    check(level(0.05) < a - 60, "and lets it go");
}
static void folding() {
    // hard, high, close: energy between the harmonics (the bar's own overtones off)
    for (double m : {0.0, 100.0})
        for (int note : {72, 84, 96}) {
            bare(m); setp(ktbell, 0); setp(kredge, 0); setp(ktdist, 10); setp(krdist, 10); setp(kbark, 60); setp(ktbloom, 0); setp(krbuzz, 100);
            block(128, {E::noteOn(0, note, 127)}); run(0.05);
            auto x = capture(16384);
            double f = 440 * std::pow(2.0, (note - 69) / 12.0), top = -300, worst = -300;
            for (int k = 1; k * f < 0.48 * rate; k++) top = std::max(top, pdB(power(x, k * f)));
            for (double hz = 200; hz < 0.45 * rate; hz += 23) { double k = std::round(hz / f); if (std::fabs(hz - k * f) > 60) worst = std::max(worst, pdB(power(x, hz))); }
            std::printf("folding: morph %3.0f note %d, everything close and hard: %.1f dB\n", m, note, worst - top);
            check(worst - top < -32, "harmonics do not fold back");
        }
}
static void parts() {
    // every sound parameter changes the sound: each at its two ends in a setting where it can be heard
    std::vector<std::string> dead;
    auto play = [&](int id, float v) {
        fresh(0); rate = 44100;
        setp(kmorph, 50); setp(ktwin, 50); setp(kglow, 50); setp(klofi, 70); setp(kcmix, 50); setp(kpmix, 50); setp(kemix, 50); setp(krmix, 40);
        setp(ktdepth, 60); setp(kwah, 2); setp(kmellow, 50); setp(krotary, 1); setp(kpump, 30); setp(krbuzz, 50); setp(kgritmid, 20); setp(khum, 40);
        if (id == kfastrate) setp(kspeed, 2);
        if (id == ktsync || id == ktrate) setp(kttype, 0);
        setp(id, v);
        std::vector<double> all;
        E bend; bend.size = 3; bend.data[0] = 0xE0; bend.data[1] = 0; bend.data[2] = 90; bend.sampleOffset = 0;
        run(0.1); block(128, {bend, E::cc(0, 1, 90), E::noteOn(0, 41, 60), E::noteOn(0, 65, 120)});
        auto a = capture(128 * 120); all.insert(all.end(), a.begin(), a.end());
        block(128, {E::noteOff(0, 41), E::noteOff(0, 65)});
        auto b = capture(128 * 160); all.insert(all.end(), b.begin(), b.end());
        return all;
    };
    for (int j = 1; j < kSound; j++) {
        const auto& d = plugin->param(j);
        float lo = d.min, hi = d.max; std::string name = d.name;
        auto a = play(j, lo), b = play(j, hi);
        double df = 0, s = 0;
        for (size_t i = 0; i < a.size(); i++) { df += (a[i] - b[i]) * (a[i] - b[i]); s += a[i] * a[i] + b[i] * b[i]; }
        if (df < 1e-5 * s) dead.push_back(name);
    }
    for (auto& n : dead) std::printf("dead knob: %s\n", n.c_str());
    check(dead.empty(), "every knob does something");
    std::printf("parts: all %d sound knobs change the sound\n", kSound - 1);
}
static void speed() {
    auto time = [&](const char* what) { spent = 0; rendered = 0; run(6); std::printf("speed: %s: %.2f %% of one core of this PC\n", what, 100 * spent / (rendered / rate)); };
    fresh(0); run(1);
    block(128, {E::noteOn(0, 48, 100), E::noteOn(0, 55, 100), E::noteOn(0, 60, 100), E::noteOn(0, 64, 100), E::noteOn(0, 67, 100)});
    time("first program, five keys");
    fresh(programCalled("Dusty Loop")); block(128, {E::noteOn(0, 48, 100), E::noteOn(0, 55, 100), E::noteOn(0, 60, 100), E::noteOn(0, 64, 100), E::noteOn(0, 67, 100)});
    time("Dusty Loop, five keys");
    fresh(0);
    for (int k : {ktwin, kglow, kcmix, kpmix, kemix, klofi, krbuzz, kgritlo, kdrive, kcabdrive, kmellow, ksqueeze}) setp(k, 60);
    setp(kmorph, 50); setp(krotary, 1); setp(kctype, 3); setp(kwah, 2); setp(kttype, 2); setp(ktdepth, 60);
    block(128, {E::cc(0, 64, 127)});
    for (int k = 0; k < 16; k++) block(128, {E::noteOn(0, 40 + 3 * k, 110)});
    time("worst case: 32 bars and every effect");
}
// probe [part ...] [--wav]: the parts do not depend on each other, so they can run side by side (speed last, alone)
// The first note after a load against the same note later: does it come in at its full level, or fade in? `soon`: it arrives in the
// very first block, before a silent one could settle anything. Peak of the first 12 ms and level of the first 3 ms, in dB.
template <class F> static void firstNote(const char* name, int note, F setup) {
    for (bool soon : {false, true}) {
        double peak[2] = {}, sum[2] = {};
        fresh(0); setup();
        if (!soon) run(0.5);
        for (int k = 0; k < 2; k++) {
            block(128, {E::noteOn(0, note, 100)});
            for (int b = 0; b < 4; b++) {
                for (int i = 0; i < 128; i++) { peak[k] = std::max(peak[k], double(std::fabs(L[i]))); if (b == 0) sum[k] += double(L[i]) * L[i]; }
                block(128);
            }
            block(128, {E::noteOff(0, note)}); run(4);
        }
        const double p = 20 * std::log10(peak[0] / peak[1]), e = 10 * std::log10((sum[0] + 1e-20) / (sum[1] + 1e-20));
        std::printf("first note, %-22s %s: peak %+5.1f dB, first 3 ms %+5.1f dB against the second\n", name, soon ? "at once    " : "after 0.5 s", p, e);
        if (!std::getenv("MEASURE")) check(std::fabs(p) < 1.5, "the first note does not fade in");
    }
}
static void firstNotes() {
    firstNote("as it comes, tine", 45, [] { setp(krmix, 0); setp(kmorph, 0); });
    firstNote("as it comes, reed", 45, [] { setp(krmix, 0); setp(kmorph, 100); });
    firstNote("Squeeze 100", 45, [] { setp(krmix, 0); setp(ksqueeze, 100); });
    firstNote("Drive 100", 45, [] { setp(krmix, 0); setp(kdrive, 100); });
}
int main(int argc, char** argv) {
    bool save = false; std::vector<std::string> want;
    for (int i = 1; i < argc; i++) if (!std::strcmp(argv[i], "--wav")) save = true; else want.push_back(argv[i]);
    auto on = [&](const char* n) { return want.empty() || std::find(want.begin(), want.end(), n) != want.end(); };
    plugin = new Tinez();
    if (on("piano")) { tuning(); harmonics(); morphing(); decays(); folding(); firstNotes(); }
    if (on("parts")) parts();
    if (on("bank")) bank(save);
    if (on("stress")) stress();
    if (!want.empty() && on("first")) firstNotes();
    if (on("speed")) speed();
    std::printf("probe: all checks passed\n");
    return 0;
}
