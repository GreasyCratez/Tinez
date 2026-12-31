# GreasyCratez Tinez 0.1.2

![Tinez](docs/screenshots/tinez.png)

Standalone instrument • own skin • standard MIDI • version 0.1.2, 23 December 2026

An electric piano for Akai MPC standalones that turns smoothly from **tine** (a steel rod under a brass bar, sung into
a magnet) to **reed** (a flat steel tongue between two plates). It is made to sit beside Drawbarz.

**One bar, two pickups.** Most ways of blending two electric pianos fade between two recordings. Here every note is a
single vibrating bar, and both kinds of pickup listen to that same bar. **Morph** changes the hammer, the bar's
overtones, its decay and how much of each pickup you hear, so half way is one odd piano, not two playing at once.
Morph can also follow your touch (**By Touch**: soft notes tine, hard notes reed), the keyboard (**By Key**) or time
(**Fade**), and the mod wheel can hold it.

It does not try to be a measured copy of any particular piano. It keeps what makes those pianos feel good (hard notes
bark, soft notes chime, every key slightly different) and lets you go past them.

The picture on the first page is live: the bar changes shape with Morph and swings as you play. Under it is a pad, left
to right Morph, up and down Bark; each small wave on it is worked out from the engine's own pickup formulas.

## Status (honest)

- **0.1.2 was tested on an MPC Key 61 (MPC OS 3.11.0.12)** (`tested.json`). Not tried on a 64-bit MPC.
- **Built and tested on the PC** (2026-12-22): engine probe (in tune within 3 cents at Morph 0, 50 and 100; the same
  loudness across the Morph within 1 dB; sweeping Morph under a held note does not click; every knob changes the sound;
  pedal holds and releases; every program finite, bounded, balanced and silent after release; a random stress run at
  44.1 / 48 / 96 kHz), chord check (`tests/chord_imd.py`: at the default Drive a chord differs from its single notes
  by -42 to -47 dB; Drive keeps its loudness within 0.4 dB), SDK validator 0 errors / 0 warnings, host simulator 19
  passed / 0 warnings / 0 failures, preset report PASS, logo check PASS, native + arm32 + arm64 builds, all nine pages
  looked at in previews.
- The 48 programs were written from how the engine works and **levelled by measurement** (-19 dB RMS for a held chord,
  peaks at most 0.62). **None has been auditioned by ear.** Expect some to need tuning once heard. Demo renders:
  `python tools/build_all.py --wav` writes one WAV per program to `build/demo/`.
- CPU on the PC: the first program with five keys down 1.2 to 1.6 % of one core, Dusty Loop 1.6 to 2.6 %, the heaviest setting tried
  (all notes, twin, glow and every effect) 3.7 to 4.6 %. The MPC's processor is several times slower and no hardware
  figure is claimed. If the CPU meter climbs, turn **Twin** to 0 first (it doubles the bars).
- Worth watching on an MPC, not proven there yet: the live bar's film strip unpacks to 10 MB. It is moved only when the
  picture really changes, and not at all for 2 seconds after a load.

## Pages

| Key | Page | What is on it |
|---|---|---|
| 1 | **PIANO** | The live bar and the pad. BLEND: Morph, By Touch, By Key, Fade. TONE: Bark, Bell, Hammer, Ring (both pianos at once). FINISH: Tremolo, Chorus, Lo-Fi, Room |
| 2 | **TINE** | STRIKE: Hammer, Strike Point, Bell, Bell Ring. FORK: Tone Bar, Bloom, Decay, Knock. PICKUP: Position, Distance, Coil, Level |
| 2 again | **REED** | STRIKE: Hammer, Strike Point, Edge, Edge Ring. REED: Solder, Buzz, Decay, Knock. PICKUP: Position, Distance, Thin, Level |
| 3 | **KEYS** | TOUCH: Touch Curve, Dynamics, Mellow, Touch Opens. ACTION: Release, Key Noise, Damper Noise, Key Spread. CONDITION: Age, Serial No., Stretch, Fine Tune. TWIN: a second piano from the other end of the Morph, with Detune, Octave, Width |
| 4 | **AMP** | Amp model (Match follows the Morph), Drive, Bass, Treble; Grit in three bands and Squeeze; Wah (touch, sweep, wheel); Glow, a soft held pad under the piano |
| 5 | **MOTION** | Tremolo (Amp, Pan, Each Note, Harmonic), Chorus (Quad, Ensemble, Tri, Swarm, Vibrato), Phaser, tempo sync, what the mod wheel does |
| 5 again | **ROTARY** | Rotary on / off, Slow / Brake / Fast, both speeds, Inertia, horn and drum balance, tone and drive, microphones, Doppler, Mix |
| 6 | **LO-FI** | Amount, Low Cut, High Cut, Narrow; TAPE: Wow, Flutter, Drive, Dropouts; RECORD: Dust, Hiss, Hum, Warp; SAMPLER: Bit Crush, Rate Crush, Alias, Pump |
| 6 again | **SPACE** | Echo (in time with the MPC), Room, Transpose, Bend, Volume, Width |

Every page is laid out in vertical columns of four for the Q-Links. Brass always means the tine, red always means the
reed.

## Playing it

- **Start with Morph and Bark**, on the pad. Low down is mellow, high up bites. The middle is where the new sounds are.
- **By Touch** up and Morph near 20: gentle playing is a tine, digging in brings the reed out.
- **Position** is the biggest tone control on either piano. On TINE, 0 makes the octave sing over the note; turn it up
  for the round note. On REED, 0 is hollow and higher is nasal.
- **Each Note** tremolo gives every key its own pulse from when you struck it. No real piano does that.
- **Swarm** is the biggest chorus: many slow voices. **Quad** is the still, wide one. **Vibrato** has no dry sound.
- **Serial No.** picks another piano off the line: same model, different faults. **Age** says how large the faults are.
- **Lo-Fi** on the first page is one knob for the whole LO-FI page; that page sets what it brings.
- Sustain pedal, pitch bend and mod wheel work as usual.

## Not in this version

No MPE, no half pedal, no arpeggiator, no user samples (nothing here is
sampled), no desktop (MPC software) layout of its own (the desktop shows the touch pages), no hardware-controller CC
map.

## Install

Copy the folder `GreasyCratez - VST - Tinez` into a `VST2 Plugins` folder on a drive of your MPC. The MPC needs MPC OS
3.10.1 or later, and External plugins switched on: Preferences → Enhancements (Beta) → Enable Enhancements and External
Plugin Support. It is an instrument, so it does not run on the MPC Sample.

## Building

`python tools/build_all.py` from this folder (inside the MPC Plugin SDK at `plugins/Tinez`): parameter contract, factory
bank, engine probe, native build, skin, logo check, tile, arm32 + arm64, host simulator, preset report, previews, zip.
The plates and the bar in `tools/chassis/` are baked art (Blender 5.x): `python tools/panel_paint.py`, then
`blender -b -P tools/render_plates.py -- --all`; `blender -b -P tools/render_bar.py`, then `python tools/render_bar.py`.
The normal build never runs Blender.

All DSP is our own; no code, tables or samples from anyone else.

## Changes

- **0.1.2** (2026-12-23): the first note after a load no longer fades in; it now starts at its full level. Nothing else in the sound or the knobs changed. Tested on the MPC Key 61.
- **0.1.1** (2026-12-22): first release.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez) and [mpcplug.com](https://mpcplug.com).
The plugins are free. [Leave a tip](https://ko-fi.com/greazy).

## Licence

MIT, Copyright (c) 2026 GreasyCratez. Fonts: Barlow Semi Condensed and Titillium Web (SIL Open Font License, see
`tools/fonts/`).
