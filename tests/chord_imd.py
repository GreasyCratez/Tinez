"""How much a chord differs from the sum of its single notes (the drive's intermodulation), in dB under the chord.

    python tests/chord_imd.py        needs build/native/tinez.dll and the SDK's host_sim
"""
import concurrent.futures as cf, os, subprocess, wave
from pathlib import Path
import numpy as np
root = Path(__file__).resolve().parents[1]
sim = Path(os.environ.get("MPC_SDK", root.parents[1])) / ".sdk-tools/host_sim.exe"
OFF = {"Room": 0, "Key Noise": 0, "Damper Noise": 0, "Squeeze": 0, "Age": 0, "Tine Knock": 0, "Reed Knock": 0, "Tremolo": 0, "Chorus": 0, "Volume": -14}
CHORD = [48, 60, 64, 67]


def play(job):
    tag, sets, notes = job
    out = root / "build" / ("imd_%s.wav" % tag)
    a = [sim, root / "build/native/tinez.dll", "render", "--out", out, "--24bit", "--seconds", "1.6", "--notes", ",".join("0.1:%d:100:1.4" % n for n in notes)]
    for k, v in {**OFF, **sets}.items():
        a += ["--set", "%s=%s" % (k, v)]
    subprocess.run([str(x) for x in a], check=True, stdout=subprocess.DEVNULL)
    w = wave.open(str(out)); b = np.frombuffer(w.readframes(w.getnframes()), "u1").reshape(-1, 3).astype(np.int32)
    w.close()
    out.unlink()
    return ((b[:, 0] << 8 | b[:, 1] << 16 | b[:, 2] << 24) >> 8).reshape(-1, 2)[:, 0] / 2.0 ** 23


jobs = {}
for m in (0, 50, 100):
    for amp in ("Direct", "Match"):
        for d in (0, 12, 25, 50, 75, 100):
            for i, notes in enumerate([CHORD] + [[n] for n in CHORD]):
                jobs[m, amp, d, i] = ("%d_%s_%d_%d" % (m, amp, d, i), {"Morph": m, "Amp": amp, "Drive": d}, notes)
with cf.ThreadPoolExecutor(6) as ex:
    r = dict(zip(jobs, ex.map(play, jobs.values())))
for m in (0, 50, 100):
    for amp in ("Direct", "Match"):
        row = []
        for d in (0, 12, 25, 50, 75, 100):
            c, s = r[m, amp, d, 0], sum(r[m, amp, d, i] for i in range(1, 5))
            row.append("%5.1f" % (20 * np.log10(np.std(c - s) / np.std(c))))
        level = " ".join("%5.1f" % (20 * np.log10(np.std(r[m, amp, d, 0]) / np.std(r[m, amp, 0, 0]))) for d in (0, 12, 25, 50, 75, 100))
        print("morph %3d %-7s drive 0/12/25/50/75/100: %s dB" % (m, amp, " ".join(row)) + "   level: " + level)
