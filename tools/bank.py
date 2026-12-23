"""Tinez factory programs: the source of truth. Writes src/tz_bank.h.

    python tools/bank.py            write the header (uses tools/bank_levels.json when it is there)
    python tools/bank.py --level    read build/levels.txt (written by the probe) and store a Volume for every program
                                    so they all play at about the same loudness, then write the header

A program is a name plus the parameters that differ from the defaults (ids from tools/panel.py; a choice may be given
by its name). Names are moods and places, never brands or artists.
"""
import json, sys, pathlib
import panel

root = pathlib.Path(__file__).resolve().parents[1]
TARGET_DB = -19.0       # RMS of the probe's chord over three seconds
PEAK_MAX = 0.62         # ... but never a peak above this


def prog(name, **kw):
    v = {}
    for k, x in kw.items():
        assert k in panel.ID, (name, k)
        p = panel.params[panel.ID[k]]
        if isinstance(x, str):
            assert p[6] == "choice" and x in p[7], (name, k, x)
            x = p[7].index(x)
        v[k] = x
    return name, v


PROGRAMS = [
    # ---- the tine piano ----
    prog("Brass and Steel"),                                                       # the defaults: a tine piano in a good room
    prog("Stage Left", amp="Combo", drive=30, tdist=36, tpos=48, treble=2, squeeze=22),
    prog("Slow Drive Home", tdepth=55, trate=3.6, tshape=55, tbell=38, cmix=0, rmix=16, bass=1.5),
    prog("Glass Hammers", thammer=78, tbell=74, tring=62, tstrike=20, tdist=62, bass=-3, treble=3, cmix=35, ctype="Quad", amp="Direct"),
    prog("Felt Era", thammer=12, tbell=22, tpos=60, tdist=60, tknock=45, tcoil=38, treble=-2, rmix=18),
    prog("Octave Ghost", tpos=4, tdist=58, tbell=50, tbloom=45, cmix=20, rmix=28, air=60),
    prog("Growl Low", tdist=14, tpos=30, bark=22, drive=48, gritmid=30, amp="Combo", squeeze=35, tdecay=58),
    prog("Quiet Bells", tdist=88, tpos=50, tbell=60, thammer=40, rmix=26, rsize=60, tring=70, dyn=60),
    # ---- the reed piano ----
    prog("Lid Down", morph=100, tdepth=0, ttype="Amp", trate=5.6, rmix=8),
    prog("Shaky Lid", morph=100, ttype="Amp", trate=5.6, tdepth=62, tshape=10, drive=22, rmix=10),
    prog("Reed Bark", morph=100, rdist=18, rbuzz=48, rpos=58, drive=46, gritmid=25, squeeze=35, rhammer=68, rmix=8),
    prog("Sunday Reeds", morph=100, rdist=62, rthin=34, rhammer=30, redge=24, rbuzz=0, ttype="Amp", trate=5.2, tdepth=30, rmix=20),
    prog("Classroom", morph=100, amp="Lid Speakers", rthin=70, rpos=70, bass=-5, age=52, serial=23, damper=45, keynoise=40, rmix=10, rsize=25),
    prog("Hollow Reed", morph=100, rpos=0, rdist=42, rthin=40, redge=20, cmix=30, ctype="Ensemble", crate=0.8, rmix=18),
    prog("Pawn Shop", morph=100, age=88, serial=41, rbuzz=60, rknock=50, drive=34, hcut=6500, lofi=22, dust=15, rmix=8),
    # ---- between the two ----
    prog("Half and Half", morph=50, tbell=50, rmix=14),
    prog("Hit It And It Barks", morph=22, bytouch=85, drive=30, squeeze=28, rdist=28, rmix=10),
    prog("Reeds Below", morph=50, bykey=-85, spread=45, drive=20, cmix=15),
    prog("Reeds Above", morph=50, bykey=85, tdist=30, spread=40, rmix=14),
    prog("Turning Brass", morph=100, fade=-100, rdist=26, tdecay=66, tbloom=40, drive=20, rmix=18),
    prog("Two Pianos", morph=8, twin=78, twdet=9, twwide=85, spread=10, rmix=16, dyn=62),
    prog("Octave Twins", morph=0, twin=52, twoct="+1 Oct", twdet=6, twwide=70, cmix=25, rmix=20),
    prog("Wheel Is Morph", morph=0, wheel="Morph", drive=24, tdepth=25, rmix=12),
    # ---- chorus, phaser, tremolo ----
    prog("Four Buttons", cmix=78, ctype="Quad", crate=0.5, cdepth=60, tbell=60, thammer=58, amp="Direct", rmix=16),
    prog("Swarm Ballad", cmix=80, ctype="Swarm", crate=0.42, cdepth=58, tbell=66, tring=60, thammer=60, tdist=55, treble=2, amp="Direct", rmix=26, rsize=62),
    prog("Three Lines Wide", cmix=70, ctype="Tri", crate=0.6, morph=30, rmix=18),
    prog("Purple Swirl", pmix=88, prate=0.28, pdepth=72, pfb=45, tdist=38, drive=22, rmix=12),
    prog("Reed Swirl", morph=100, pmix=82, prate=0.9, pdepth=55, pfb=30, drive=30, rmix=10),
    prog("Every Note Alone", ttype="Each Note", trate=3.2, tdepth=72, tbell=55, morph=15, rmix=24, air=55),
    prog("Harmonic Sway", ttype="Harmonic", trate=2.6, tdepth=80, drive=26, amp="Combo", rmix=16),
    prog("Eighths", ttype="Pan", tsync="1/8", tdepth=78, tshape=80, emix=30, etime="1/8 D", rmix=12),
    # ---- the rotary speaker ----
    prog("Rotor Tines", rotary="On", speed="Slow", drive=26, cabdrive=22, amp="Direct", wheel="Rotor", rmix=12),
    prog("Reeds On Fast", morph=100, rotary="On", speed="Fast", drive=34, cabdrive=30, amp="Direct", wheel="Rotor", rmix=10),
    prog("Chapel Rotor", morph=35, rotary="On", speed="Slow", slowrate=0.6, micdist=80, glow=40, gswell=60, amp="Direct", rmix=38, rsize=72),
    # ---- lo-fi ----
    prog("Dusty Loop", lofi=62, dust=48, hiss=25, wow=50, hcut=4200, bits=32, srate=30, tdepth=25, trate=2.2, rmix=10),
    prog("Third Generation", lofi=85, wow=72, flutter=48, drops=55, tape=62, dust=8, hiss=42, hcut=3400, morph=20, rmix=14),
    prog("Twelve Bit Keys", lofi=70, bits=46, srate=52, alias=70, wow=8, flutter=5, warp=0, dust=6, hiss=5, tape=55, hcut=7800, morph=60, rmix=6),
    prog("Warped Lullaby", lofi=74, warp=62, wow=58, dust=38, hcut=3800, tdist=70, tbell=58, thammer=30, rmix=30, rsize=60, pump=35),
    prog("Rainy Window", lofi=48, dust=60, hiss=34, wow=38, cmix=35, ctype="Ensemble", crate=0.35, mellow=45, opens=50, glow=22, gshade=15, rmix=28),
    prog("Attic Reeds", morph=100, lofi=66, hum=30, hiss=36, mono=100, rthin=66, lcut=220, hcut=3600, ttype="Amp", trate=5.6, tdepth=40, rmix=8),
    # ---- beyond ----
    prog("Glow Under Glass", glow=62, gswell=58, gshade=34, tbell=60, tdist=62, cmix=40, rmix=36, rsize=70, air=55),
    prog("Pencil Sketch", mellow=42, opens=85, tdist=66, tbell=40, tpos=58, ttype="Each Note", trate=2.4, tdepth=34, amp="Direct", rmix=24, air=70, gritmid=12),
    prog("Touch Wah", wah="Touch", wfreq=22, wdepth=72, wreso=55, morph=45, drive=36, squeeze=30, rmix=8),
    prog("Tape Alley", emix=55, etime="1/8 D", efb=52, etone=35, tdepth=40, trate=1.8, morph=18, rmix=16),
    prog("Ice Fork", tpos=0, tdist=70, tbell=92, tring=88, tstrike=5, thammer=85, tbar=90, bass=-4, cmix=50, ctype="Swarm", rmix=42, rsize=80, air=80, amp="Direct"),
    prog("Rust", morph=62, bark=70, age=70, serial=66, gritlo=30, gritmid=70, grithi=45, drive=68, squeeze=55, amp="Combo", rbuzz=70, rmix=6),
    prog("Bass Fork", trans=-12, tdist=26, tbell=20, thammer=30, tdecay=62, bass=4, treble=-3, squeeze=40, drive=34, rmix=0, spread=0),
    prog("Sleepwalk", glow=48, goct="+1 Oct", gswell=72, gshade=8, morph=10, fade=60, tdist=72, ctype="Vibrato", crate=0.9, cdepth=22, cmix=100, emix=40, etime="1/4 D", rmix=46, rsize=78, air=60),
]


def main():
    levels_file = root / "tools/bank_levels.json"
    levels = json.loads(levels_file.read_text()) if levels_file.exists() else {}
    if "--level" in sys.argv:
        import math
        for line in (root / "build/levels.txt").read_text().splitlines():
            parts = line.split("\t")
            if len(parts) < 4 or parts[0] != "LEVEL":
                continue
            name, rms, peak = parts[1], float(parts[2]), float(parts[3])
            now = levels.get(name, panel.params[0][2])
            step = min(TARGET_DB - rms, 20 * math.log10(PEAK_MAX / max(peak, 1e-6)))
            levels[name] = round(max(-30.0, min(3.0, now + step)), 1)
        levels_file.write_text(json.dumps(levels, indent=1) + "\n")
    names = [n for n, _ in PROGRAMS]
    assert len(set(names)) == len(names)
    out = ["// Written by tools/bank.py: do not edit.", "#pragma once", '#include "tz_params.h"', "namespace tz {",
           "struct BankValue { int id; float value; };", "struct BankProgram { const char* name; int count; BankValue values[48]; };",
           "static const BankProgram factoryBank[] = {"]
    for name, v in PROGRAMS:
        v = dict(v)
        if name in levels:
            v["volume"] = levels[name]
        for k, x in v.items():
            _, _, _, lo, hi, _, _, _, _ = panel.params[panel.ID[k]]
            assert lo <= x <= hi, (name, k, x)
        assert len(v) <= 48 and len(name) <= 24, name
        items = ", ".join("{k%s, %gf}" % (k, x) if isinstance(x, float) and x != int(x) else "{k%s, %d}" % (k, x)
                          for k, x in v.items())
        out.append('    {"%s", %d, {%s}},' % (name, len(v), items))
    out += ["};", "}"]
    (root / "src/tz_bank.h").write_text("\n".join(out) + "\n")
    print("bank: %d programs%s" % (len(PROGRAMS), "" if levels else " (not levelled yet)"))


if __name__ == "__main__":
    main()
