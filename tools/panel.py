"""One ordered contract for Tinez: the parameter list (order and ids are permanent once released), the page and Q-Link
column of each parameter, and src/tz_params.h for the engine. tools/make_skin.py imports it to draw the skin.

    python tools/panel.py        writes src/tz_params.h and refreshes plugin.json
"""
import json, pathlib

VERSION = "0.1.2"
UID = "Tinz"
DESCRIPTION = ("Electric piano that turns smoothly from tine to reed. Every note is one vibrating bar heard by two pickups, "
               "so the Morph knob changes one piano into the other instead of fading between two. Morph can follow your "
               "touch, the keyboard or time. Hammer, tone bar, solder and pickup controls for both pianos, age and "
               "irregular keys, a second twin piano, a soft glow pad, amp and speaker, three-band grit, wah, phaser, five "
               "choruses, four tremolos, a rotary speaker, tape and record lo-fi, echo and room.")
root = pathlib.Path(__file__).resolve().parents[1]

AMPS = ["Match", "Direct", "Suitcase", "Lid Speakers", "Combo"]
WAHS = ["Off", "Touch", "Sweep", "Wheel"]
TREMS = ["Amp", "Pan", "Each Note", "Harmonic"]
CHORUSES = ["Quad", "Ensemble", "Tri", "Swarm", "Vibrato"]
SYNC = ["Free", "1 Bar", "1/2", "1/4", "1/8 D", "1/8", "1/8 T", "1/16"]
ETIMES = ["1/16", "1/8 T", "1/8", "1/8 D", "1/4", "1/4 D", "1/2", "Slap", "Tape"]
SPEEDS = ["Slow", "Brake", "Fast"]
WHEELS = ["Tremolo", "Morph", "Bark", "Rotor", "Off"]
OCTS = ["-1 Oct", "Same", "+1 Oct"]

pages = {}      # page -> list of columns, each (caption, [parameter indices])
params = []     # (id, name, default, lo, hi, unit, kind, choices, decimals)
slots = []


def page(label):
    global cols
    cols = pages.setdefault(label, [])


def col(caption):
    global slots
    slots = []
    cols.append((caption, slots))


def add(id, name, val, lo=0, hi=100, unit="%", kind="float", choices=None, dec=0):
    slots.append(len(params))
    params.append((id, name, val, lo, hi, unit, kind, choices, dec))


def again(*ids):
    """parameters shown in a second place"""
    for id in ids:
        slots.append(("ref", id))


def both(id, name, val=0):
    add(id, name, val, -100, 100, "")


def choice(id, name, opts, index=0):
    add(id, name, index, 0, len(opts) - 1, "", "choice", opts)


def whole(id, name, val, lo, hi, unit=""):
    add(id, name, val, lo, hi, unit, "int")


# Parameter 0 is the master volume: the MPC nudges parameter 0 on every load. It is drawn on SPACE (OUT).
add("volume", "Volume", -6, -40, 6, "dB", dec=1)

page("PIANO")
col("BLEND")
add("morph", "Morph", 0)                             # 0 = tine, 100 = reed (also the pad, left to right)
both("bytouch", "By Touch")                          # + : hard notes lean to the reed; - : to the tine
both("bykey", "By Key")                              # + : high keys lean to the reed, low keys to the tine
both("fade", "Fade")                                 # a held note drifts to the reed (+) or the tine (-)
col("TONE")
both("bark", "Bark")                                 # both pickups closer or further (also the pad, up and down)
both("bell", "Bell")                                 # both pianos' overtones
both("hammer", "Hammer")                             # both hammers softer or harder
both("ring", "Ring")                                 # both decays shorter or longer
col("FINISH")
again("tdepth", "cmix")
add("lofi", "Lo-Fi", 0)                              # how much of the LO-FI page
again("rmix")

page("TINE")
col("STRIKE")
add("thammer", "Tine Hammer", 45)                    # felt to hard rubber
add("tstrike", "Tine Strike", 40)                    # where the hammer lands: changes which overtones speak
add("tbell", "Tine Bell", 45)                        # level of the high chime
add("tring", "Tine Bell Ring", 45)                   # how long the chime lasts
col("FORK")
add("tbar", "Tine Tone Bar", 60)                     # how much of the note the second prong keeps singing
add("tbloom", "Tine Bloom", 22)                      # the two prongs beat slowly: the note swells after the attack
add("tdecay", "Tine Decay", 50)
add("tknock", "Tine Knock", 28)                      # the wooden thump under the attack
col("PICKUP")
add("tpos", "Tine Position", 31)                     # 0 = centred on the magnet: the octave; 100 = off to the side
add("tdist", "Tine Distance", 45)                    # 0 = touching: bark; 100 = far: pure
add("tcoil", "Tine Coil", 62)                        # treble of the pickup coil
add("tlevel", "Tine Level", 0, -12, 12, "dB", dec=1)

page("REED")
col("STRIKE")
add("rhammer", "Reed Hammer", 50)
add("rstrike", "Reed Strike", 35)
add("redge", "Reed Edge", 38)                        # the reed's metallic overtones
add("rring", "Reed Edge Ring", 25)
col("REED")
add("rsolder", "Reed Solder", 40)                    # weight on the tip: lowers and lengthens, stretches the overtones
add("rbuzz", "Reed Buzz", 12)                        # hard notes touch the plate
add("rdecay", "Reed Decay", 50)
add("rknock", "Reed Knock", 22)
col("PICKUP")
add("rpos", "Reed Position", 58)                     # 0 = in the middle of the slot: hollow; 100 = to one side: nasal
add("rdist", "Reed Distance", 40)
add("rthin", "Reed Thin", 50)                        # the pickup's own high-pass
add("rlevel", "Reed Level", 0, -12, 12, "dB", dec=1)

page("KEYS")
col("TOUCH")
both("curve", "Touch Curve")                         # - soft hands, + heavy hands
add("dyn", "Dynamics", 70)                           # loudness range; the tone keeps its own range
add("mellow", "Mellow", 0)                           # closes a soft filter ...
add("opens", "Touch Opens", 60)                      # ... that hard notes open again
col("ACTION")
add("release", "Release", 25)
add("keynoise", "Key Noise", 15)
add("damper", "Damper Noise", 18)
add("spread", "Key Spread", 25)                      # low keys left, high keys right
col("CONDITION")
add("age", "Age", 18)                                # every key a little different: pitch, pickup, level, decay
whole("serial", "Serial No.", 7, 1, 99)              # which piano off the line: another set of differences
add("stretch", "Stretch", 30)
add("tune", "Fine Tune", 0, -100, 100, "ct")
col("TWIN")
add("twin", "Twin", 0)                               # a second bar from the other end of the Morph
add("twdet", "Twin Detune", 8, 0, 50, "ct", dec=1)
choice("twoct", "Twin Octave", OCTS, 1)
add("twwide", "Twin Width", 60)

page("AMP")
col("AMP")
choice("amp", "Amp", AMPS, 0)                        # Match = the speaker follows the Morph
add("drive", "Drive", 12)
add("bass", "Bass", 0, -12, 12, "dB", dec=1)
add("treble", "Treble", 0, -12, 12, "dB", dec=1)
col("GRIT")
add("gritlo", "Grit Low", 0)                         # drive in three bands
add("gritmid", "Grit Mid", 0)
add("grithi", "Grit High", 0)
add("squeeze", "Squeeze", 15)                        # compressor
col("WAH")
choice("wah", "Wah", WAHS, 0)
add("wfreq", "Wah Tone", 35)
add("wdepth", "Wah Depth", 60)
add("wreso", "Wah Peak", 45)
col("GLOW")
add("glow", "Glow", 0)                               # a soft held pad under the piano
add("gswell", "Glow Swell", 45)
add("gshade", "Glow Shade", 30)
choice("goct", "Glow Octave", OCTS, 1)

page("MOTION")
col("TREMOLO")
choice("ttype", "Tremolo Type", TREMS, 1)
add("trate", "Tremolo Rate", 4.6, 0.1, 14, "Hz", "log", dec=2)
add("tdepth", "Tremolo", 0)
add("tshape", "Tremolo Shape", 20)                   # round to square
col("CHORUS")
choice("ctype", "Chorus Type", CHORUSES, 0)
add("crate", "Chorus Rate", 0.5, 0.05, 8, "Hz", "log", dec=2)
add("cdepth", "Chorus Depth", 55)
add("cmix", "Chorus", 0)
col("PHASER")
add("prate", "Phaser Rate", 0.35, 0.03, 8, "Hz", "log", dec=2)
add("pdepth", "Phaser Depth", 65)
add("pfb", "Phaser Peak", 35)
add("pmix", "Phaser", 0)
col("CONTROL")
choice("tsync", "Tremolo Sync", SYNC, 0)
choice("wheel", "Mod Wheel", WHEELS, 0)
again("rotary", "speed")

page("ROTARY")
col("ROTOR")
choice("rotary", "Rotary", ["Off", "On"], 0)
choice("speed", "Rotor Speed", SPEEDS, 0)
add("slowrate", "Slow Rate", 0.8, 0.2, 2, "Hz", dec=2)
add("fastrate", "Fast Rate", 6.6, 3, 9, "Hz", dec=1)
col("CABINET")
add("inertia", "Inertia", 100, 10, 200)
both("balance", "Horn / Drum")
add("horntone", "Horn Tone", 50)
add("cabdrive", "Cab Drive", 10)
col("MICS")
add("micwidth", "Mic Width", 75)
add("micdist", "Mic Distance", 40)
add("doppler", "Doppler", 100, 0, 200)
add("rotmix", "Rotary Mix", 100)

page("LO-FI")
col("LO-FI")
again("lofi")
add("lcut", "Low Cut", 90, 20, 800, "Hz", "log")
add("hcut", "High Cut", 5200, 900, 18000, "Hz", "log")
add("mono", "Narrow", 60)
col("TAPE")
add("wow", "Wow", 45)
add("flutter", "Flutter", 30)
add("tape", "Tape Drive", 40)
add("drops", "Dropouts", 20)
col("RECORD")
add("dust", "Dust", 35)
add("hiss", "Hiss", 25)
add("hum", "Hum", 8)
add("warp", "Warp", 20)                              # the record is not flat: once a turn
col("SAMPLER")
add("bits", "Bit Crush", 25)
add("srate", "Rate Crush", 25)
add("alias", "Alias", 30)                            # how much of the crushed grit is let through
add("pump", "Pump", 0)                               # the old limiter breathes

page("SPACE")
col("ECHO")
add("emix", "Echo", 0)
choice("etime", "Echo Time", ETIMES, 3)
add("efb", "Echo Repeat", 35, 0, 95)
add("etone", "Echo Tone", 45)
col("ROOM")
add("rmix", "Room", 12)
add("rsize", "Room Size", 45)
add("rdamp", "Room Damp", 45)
add("air", "Room Air", 30)                           # later and brighter: the room opens up
col("TUNE")
whole("trans", "Transpose", 0, -24, 24, "st")
whole("bend", "Bend", 2, 0, 12, "st")
col("OUT")
again("volume")
add("width", "Width", 100, 0, 200)

# Display parameter, appended after the sound. Not on a Q-Link, not automatable, no text. The engine sets it.
MORPHS, SWINGS = 9, 5                                # the picture of the bar: 9 shapes x 5 swings
page("LIVE")
col("LIVE")
add("view", "Bar View", 0, 0, 1, "")

ID = {p[0]: i for i, p in enumerate(params)}
for _cols in pages.values():
    for _, s in _cols:
        s[:] = [ID[x[1]] if isinstance(x, tuple) else x for x in s]
SOUND = ID["view"]
TABS = [("PIANO", 0, 0), ("TINE", 1, 0), ("REED", 1, 1), ("KEYS", 2, 0), ("AMP", 3, 0), ("MOTION", 4, 0), ("ROTARY", 4, 1),
        ("LO-FI", 5, 0), ("SPACE", 5, 1)]


def generate():
    p = {"name": "Tinez", "manufacturer": "GreasyCratez", "author": "GreasyCratez", "version": VERSION, "sdk-version": "1.2", "format": "vst2",
         "kind": "instrument", "uid": UID, "numInputs": 0, "numOutputs": 2, "category": "Synth",
         "file32": "VST/tinez-arm32.so", "file64": "VST/tinez-arm64.so", "description": DESCRIPTION,
         "url": "https://greasy.wtf/cratez", "license": "MIT"}
    (root / "plugin.json").write_text(json.dumps(p, indent=2) + "\n")
    src = ["// Written by tools/panel.py: do not edit. The order and the ids are permanent.", "#pragma once",
           '#include "mpc_plugin.h"', "namespace tz {", "enum Param { " + ", ".join("k" + a[0] for a in params) + ", Count };",
           "constexpr int kSound = k%s, kMorphs = %d, kSwings = %d;" % (params[SOUND][0], MORPHS, SWINGS),
           "inline mpc::Param descriptor(int i) {", "    switch (i) {"]
    for i, (id, name, v, lo, hi, u, k, c, dec) in enumerate(params):
        a = '%s,%s,%s,""' % (lo, hi, v)              # the unit is part of the value's text, so no host shows it twice
        if k in ("float", "log"):
            a += ",%d" % dec
        if k == "choice":
            a = "{" + ",".join(json.dumps(t) for t in c) + "}," + str(v)
        src.append('    case %d: return mpc::%sParam("%s","%s",%s);' % (i, k, id, name, a))
    (root / "src/tz_params.h").write_text("\n".join(src + ["    default: return {};", "    }", "}",
        "constexpr const char* unitOf[] = {" + ",".join('"%s"' % p[5] for p in params) + "};", "}"]) + "\n")
    print("panel: %d parameters (%d sound), %d pages" % (len(params), SOUND, len(TABS)))


if __name__ == "__main__":
    generate()
