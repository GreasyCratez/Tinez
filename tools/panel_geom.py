"""panel_geom.py - where everything sits on Tinez's nine pages, in final screen pixels (1280 x 628).

The print painter (panel_paint.py), the Blender bakes (render_plates.py, render_bar.py) and the skin (make_skin.py) all
read this one file, so the art, the hardware and the touch areas cannot drift apart. It needs only panel.py.

The bake's camera is orthographic and tilted TILT degrees, so a rectangle on the panel stays a rectangle on the screen
and a point of the panel's top lands exactly where it is written here. Only things that stand up shift upwards, by
height * sin(TILT) * PPU pixels (a knob's cap: about 9 px).

The instrument: a powder blue moulded lid with navy print, a champagne metal control plate with a red pilot jewel
across the top and a speaker grille where a page has room; black pebbled vinyl cheeks with chrome rails and corners;
black knobs with spun aluminium tops; dark glass. Brass always means the tine and tomato red always means the reed.
PIANO adds the live block on the left: the bar itself behind glass, turning from tine to reed and swinging as you
play, and under it the pad.
Same route as Contourz and Strataz (handbook references/synth-panel.md).
"""
import math
import os

import panel

W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))    # a circle on the panel is this much flatter on the screen
PANEL_Z = 0.42                    # top of the panel over the chassis
CHEEK = 36                        # each vinyl cheek, in screen pixels
KNOB = (0.33, 0.37)               # skirt radius and height, in units (1 unit = PPU pixels)
CAP = 0.56                        # the cap's radius, in skirt radii
SWEEP = 270.0                     # a knob's travel in degrees, centred on 12 o'clock

HEADER_Y = 32                     # centre line of the header print
PLATE_BOX = (43, 7, W - 43, 55)    # the control plate
JEWEL = (W - 84, HEADER_Y)        # the pilot jewel on it
COL_TOP, COL_BOT = 64, 620        # a column's printed frame
TAB_H = 26                        # its title tab
ROW0, PITCH, CELL_H = 98, 129, 124
WIN_H = 42                        # a read-out's glass

# ---- the colours every tool shares (RGB) -----------------------------------------------------------------------------
CREAM = (182, 215, 227)           # the lid as painted: powder blue
INK = (20, 32, 44)                # print
SOFT = (42, 62, 78)               # notes, the page's description
RULE = (104, 142, 160)            # small scale marks
TAB = (28, 48, 66)                # a column's title tab: navy
TAB_TEXT = (240, 243, 240)
PLATE = (208, 203, 189)           # the control plate: champagne metal
PLATE_SOFT = (74, 72, 66)         # small print on it
BRASS = (214, 164, 78)            # the tine, as light
BRASS_INK = (142, 96, 26)         # the tine, as print
TOMATO = (226, 82, 58)            # the reed, as light; the focus outline
TOMATO_INK = (182, 52, 34)        # the reed, as print; the bipolar zeros
CORAL, CORAL_INK = TOMATO, TOMATO_INK
WARM = (250, 240, 220)            # live text on dark glass


def columns_x(page):
    """(x of the first column, column width, gap)."""
    return (470, 250, 8) if page == "PIANO" else (44, 292, 8)


def cell_rect(page, c, r):
    x0, w, gap = columns_x(page)
    x = x0 + (w + gap) * c
    return (x + 5, ROW0 + PITCH * r, x + w - 5, ROW0 + PITCH * r + CELL_H)


def parts(cell):
    """Where a cell's parts are: knob centre on the panel, the name's left-middle point, the read-out's glass."""
    x0, y0, x1, y1 = cell
    return dict(knob=(x0 + 50, y0 + 66), name=(x0 + 104, y0 + 36), window=(x0 + 100, y0 + 56, x1 - 9, y0 + 56 + WIN_H))


# ---- PIANO's left side: the live block ------------------------------------------------------------------------------
LIVE_FRAME = (44, COL_TOP, 462, COL_BOT)
BAR_GLASS = (58, 98, 448, 248)            # 390 x 150: the bar
BAR_XY, BAR_W, BAR_H = (60, 100), 386, 146
PAD_GLASS = (58, 266, 448, 550)           # 390 x 284: left to right Morph, up and down Bark
PAD_XY, PAD_W, PAD_H = (60, 268), 386, 280
PAD_IN = (30, 26)                         # the touch pad starts this far in: its puck stays on the glass, on a wave
LEGEND = (62, 575, 26, ["Left to right: tine to reed.", "Up: pickups closer, more bark."])


def glasses(page):
    return [BAR_GLASS, PAD_GLASS] if page == "PIANO" else []


# ---- what is on each page -------------------------------------------------------------------------------------------
PAGES = [t[0] for t in panel.TABS]
SUBTITLE = {
    "PIANO": "tine and reed electric piano",
    "TINE": "a steel rod, a brass bar and a magnet",
    "REED": "a flat steel reed between two plates",
    "KEYS": "touch, action, condition and the twin piano",
    "AMP": "amplifier, grit, wah and the glow pad",
    "MOTION": "tremolo, chorus and phaser",
    "ROTARY": "a horn and a drum that turn",
    "LO-FI": "tape, record and sampler",
    "SPACE": "echo, room, tuning and output",
}
# Notes: (column, title, paragraphs). They fill the columns a page does not use; panel_paint breaks the lines.
NOTES = {
    "TINE": [(3, "THE TINE", ["Position 0 puts the rod over the middle of the magnet and the octave sings. Turn it up for the round note.",
                              "Distance down is bark: hard notes growl, soft notes stay clean.",
                              "Bloom lets the two prongs beat, so a held note swells."])],
    "REED": [(3, "THE REED", ["Position 0 is hollow, like a clarinet. Turn it up for the nasal bite.",
                              "Solder is the weight on the tip: more of it is darker and rings longer.",
                              "Buzz lets hard notes touch the plate."])],
    "ROTARY": [(3, "TRY THIS", ["Set Mod Wheel on MOTION to Rotor and speed it up by hand.",
                                "Chorus before the rotor, slow: a wide, slow swim.",
                                "Rotary Mix near 50 keeps the piano's attack in front."])],
}
NOTE_SIZE, NOTE_PITCH, NOTE_GAP = 23, 30, 17

# A cell's printed name drops its column's own word. PREFIX is tried in order; NAMES overrides by parameter id.
PREFIX = ("Tine ", "Reed ", "Twin ", "Glow ", "Wah ", "Grit ", "Tremolo ", "Chorus ", "Phaser ", "Rotor ", "Echo ", "Room ")
NAMES = {"tstrike": "STRIKE POINT", "rstrike": "STRIKE POINT", "curve": "TOUCH CURVE", "opens": "TOUCH OPENS"}
OWN = {"Tremolo": "AMOUNT", "Chorus": "AMOUNT", "Phaser": "AMOUNT", "Lo-Fi": "AMOUNT", "Echo": "AMOUNT", "Room": "AMOUNT",
       "Glow": "AMOUNT", "Twin": "AMOUNT", "Amp": "MODEL", "Wah": "MODE"}           # a column's own amount
TINTS = {"TINE": BRASS_INK, "REED": TOMATO_INK}       # these pages' title tabs


def short(i, caption=""):
    pid, name = panel.params[i][:2]
    if pid in NAMES:
        return NAMES[pid]
    if name.upper() == caption and name in OWN:
        return OWN[name]
    for pre in PREFIX:
        if name.startswith(pre) and len(name) > len(pre):
            name = name[len(pre):]
            break
    return name.upper()


def columns(page):
    """[(caption, frame rectangle, [(parameter index, cell rectangle)])] for a page's Q-Link columns."""
    x0, w, gap = columns_x(page)
    out = []
    for c, (caption, ids) in enumerate(panel.pages[page]):
        x = x0 + (w + gap) * c
        out.append((caption, (x, COL_TOP, x + w, COL_BOT), [(i, cell_rect(page, c, r)) for r, i in enumerate(ids)]))
    return out


def cells(page):
    """Every knob cell of a page: (parameter index, cell rectangle, printed name)."""
    return [(i, q, short(i, caption)) for caption, _, col in columns(page) for i, q in col]


def notes(page):
    """(frame rectangle, title, x, first line's centre y, text width, paragraphs) for each block of notes."""
    x0, w, gap = columns_x(page)
    out = []
    for c, title, paragraphs in NOTES.get(page, []):
        assert c >= len(panel.pages[page]), "notes go in a spare column"
        x = x0 + (w + gap) * c
        out.append(((x, COL_TOP, x + w, COL_BOT), title, x + 18, COL_TOP + 62, w - 34, paragraphs))
    return out


GRILLE_Y = 446                    # notes stop above this


def grilles(page):
    """The speaker grille: under the notes, and in the empty half of SPACE's two short columns."""
    x0, w, gap = columns_x(page)
    if page == "SPACE":
        return [(x0 + (w + gap) * c + 16, ROW0 + 2 * PITCH + 14, x0 + (w + gap) * c + w - 16, COL_BOT - 16) for c in (2, 3)]
    return [(x + 0, GRILLE_Y, x + w - 32, COL_BOT - 16) for x in (x0 + (w + gap) * c + 16 for c, _, _ in NOTES.get(page, []))]


def plate(page, kind="plate"):
    return "%s_%s.png" % (kind, page.lower().replace("-", ""))


CHASSIS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "chassis")
