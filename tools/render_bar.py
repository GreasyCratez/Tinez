"""Tinez's bar, rendered in Blender 5.x (Cycles): the picture behind PIANO's upper glass.

    blender -b -P tools/render_bar.py            all poses into build/bar/ (-- --part 0 of 3, 1, 2: share them out)
    blender -b -P tools/render_bar.py -- --test  three poses only
    python tools/render_bar.py                   the poses averaged into tools/chassis/bar.png (panel.MORPHS x panel.SWINGS frames)

One steel bar held in a block at the left. At Morph 0 it is a thin round rod with a tuning spring, a brass bar over it
and a coil with a chisel-tipped magnet at its end; at Morph 100 it is a flat reed with solder on its tip, between the
two arms of a red pickup plate. In between it is in between: the rod flattens, the brass bar draws back, the magnet
sinks away and the plate comes down. Every shape is rendered at POSES places of its swing; a swinging bar is their
average, weighted by how long it stays at each, which is what the eye sees. All geometry is original.
"""
import math
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import panel  # noqa: E402
import panel_geom as G  # noqa: E402

POSES = 21
SCALE = 2
SWING = [0.0, 0.18, 0.42, 0.70, 1.0]              # the size of the swing in each of panel.SWINGS frames
POSE_DIR = TOOLS.parent / "build/bar"
name = lambda m, p: POSE_DIR / ("m%d_p%02d.png" % (m, p))


def average():
    import numpy as np
    from PIL import Image
    lin = lambda v: np.where(v <= .04045, v / 12.92, ((v + .055) / 1.055) ** 2.4)
    enc = lambda v: np.where(v <= .0031308, v * 12.92, 1.055 * np.maximum(v, 0) ** (1 / 2.4) - .055)
    at = np.linspace(-1, 1, POSES)
    out = Image.new("RGB", (G.BAR_W, G.BAR_H * panel.MORPHS * panel.SWINGS))
    for m in range(panel.MORPHS):
        poses = np.stack([lin(np.asarray(Image.open(name(m, p)).convert("RGB"), np.float32) / 255) for p in range(POSES)])
        for s, size in enumerate(SWING):
            where = size * np.sin((np.arange(720) + .5) / 720 * 2 * math.pi)
            w = np.maximum(0, 1 - abs(where[:, None] - at[None]) * (POSES - 1) / 2).sum(0)
            im = Image.fromarray((np.clip(enc(np.tensordot(w / w.sum(), poses, 1)), 0, 1) * 255 + .5).astype("u1"))
            out.paste(im.resize((G.BAR_W, G.BAR_H), Image.LANCZOS), (0, G.BAR_H * (m * panel.SWINGS + s)))
    out.save(TOOLS / "chassis/bar.png", optimize=True)
    print("bar: %d frames, %d x %d" % (panel.MORPHS * panel.SWINGS, *out.size))


def render(todo):
    import bmesh
    import bpy
    from mathutils import Vector
    import render_plates as R
    scene = R.setup_scene()
    scene.cycles.samples = 28
    scene.render.use_persistent_data = True
    scene.render.resolution_x, scene.render.resolution_y = G.BAR_W * SCALE, G.BAR_H * SCALE
    scene.view_settings.exposure = 0.35
    lerp = lambda a, b, t: a + (b - a) * t
    ease = lambda t: t * t * (3 - 2 * t)
    steel = R.material("Steel", (0.78, 0.79, 0.78), 1.0, 0.24)
    brass = R.material("Brass", (0.74, 0.44, 0.13), 1.0, 0.30)
    copper = R.material("Coil", (0.62, 0.25, 0.09), 1.0, 0.42)
    solder = R.material("Solder", (0.62, 0.63, 0.65), 1.0, 0.36)
    red = R.material("Plate", R.srgb((196, 52, 34)), 0.0, 0.42, 0.3)
    dark = R.material("Block", (0.052, 0.058, 0.066), 0.6, 0.45)
    wall = R.material("Wall", R.srgb((30, 43, 56)), 0.0, 0.8)
    R.box("Wall", (0, 1.5, 0), (9, 0.1, 6), wall, 0)
    R.box("Floor", (0, 0, -2.0), (9, 4, 0.1), wall, 0)
    R.box("Block", (-1.86, 0, 0.12), (0.62, 0.62, 0.98), dark, 0.05)
    for z in (0.0, 0.42):
        o = R.lathe(scene, "Clamp", -1.555, 0, z, [(0, .12, 0), (.05, .12, 0), (.07, .10, 0), (.07, .01, 0)], steel, seg=6)
        o.rotation_euler = (0, math.pi / 2, 0)

    def tube(nm, mat, stations, seg=40):
        """a skin over rounded cross-sections: (x, z, half width, half height, roundness exponent)"""
        bm = bmesh.new()
        loops = []
        for x, z, a, b, n in stations:
            ring = []
            for i in range(seg):
                t = i * math.tau / seg
                c, s = math.cos(t), math.sin(t)
                ring.append(bm.verts.new((x, a * math.copysign(abs(c) ** (2 / n), c), z + b * math.copysign(abs(s) ** (2 / n), s))))
            loops.append(ring)
        for p, q in zip(loops, loops[1:]):
            for i in range(seg):
                bm.faces.new((p[i], p[(i + 1) % seg], q[(i + 1) % seg], q[i]))
        bm.faces.new(loops[0][::-1])
        bm.faces.new(loops[-1])
        me = bpy.data.meshes.new(nm)
        bm.to_mesh(me)
        bm.free()
        for f in me.polygons:
            f.use_smooth = len(f.vertices) == 4
        o = bpy.data.objects.new(nm, me)
        me.materials.append(mat)
        scene.collection.objects.link(o)
        return o

    def area(loc, power, color, sx, sy, aim):
        bpy.ops.object.light_add(type="AREA", location=loc)
        o = bpy.context.object
        o.rotation_euler = (Vector(aim) - o.location).to_track_quat("-Z", "Y").to_euler()
        o.data.energy, o.data.color, o.data.shape, o.data.size, o.data.size_y = power, color, "RECTANGLE", sx, sy

    area((-1.5, -3.2, 4.2), 170, (1, .95, .86), 4, 1.6, (0, 0, 0))
    area((3.2, -2.0, 1.6), 60, (.86, .95, 1), 1, 3, (.6, 0, 0))
    area((0, 0.9, 2.6), 60, (1, .92, .80), 5, .5, (0, .2, 0))
    area((0, 1.42, .85), 11, (.93, 1, .95), 5, .8, (0, 0, .1))        # above the picture: what the flat reed's face mirrors
    tilt = math.radians(24)
    bpy.ops.object.camera_add(location=(0, -20 * math.cos(tilt), 20 * math.sin(tilt) + .14), rotation=(math.pi / 2 - tilt, 0, 0))
    cam = bpy.context.object
    cam.data.type, cam.data.ortho_scale = "ORTHO", G.BAR_W / 100.0
    scene.camera = cam

    X0, X1 = -1.56, 0.92
    for m, p in todo:
        t = m / (panel.MORPHS - 1.0)
        d = (p / (POSES - 1.0) * 2 - 1) * 0.18
        bend = lambda x: d * (lambda u: u * u * (1.5 - .5 * u))(max(0, (x - X0) / (X1 - X0)))
        made = []
        e = ease(t)
        st = []
        for i in range(41):
            u = i / 40.0
            x = lerp(X0, X1, u)
            wide = lerp(lerp(.062, .040, min(1, u * 5)), lerp(.215, .125, u), e)
            thick = lerp(lerp(.062, .040, min(1, u * 5)), lerp(.034, .020, min(1, u * 2)), e)
            st.append((x, bend(x), wide, thick, lerp(2, 6, e)))
        made.append(tube("Bar", steel, st))
        k = 1 - ease(min(1, t * 1.6))                         # the tuning spring
        if k > .03:
            for i in range(7):
                x = .30 + i * .034
                bpy.ops.mesh.primitive_torus_add(major_radius=.046 + .020 * k, minor_radius=.0165 * k, location=(x, 0, bend(x)), rotation=(0, math.pi / 2 + .12, 0),
                                                 major_segments=32, minor_segments=10)
                o = bpy.context.object
                o.data.materials.append(copper)
                bpy.ops.object.shade_smooth()
                made.append(o)
        k = ease(max(0, (t - .15) / .85))                       # the solder
        if k > .03:
            x = X1 - .10
            bpy.ops.mesh.primitive_uv_sphere_add(radius=1, location=(x, 0, bend(x) + .012 + .02 * k), segments=40, ring_count=20)
            o = bpy.context.object
            o.scale = (.17 * k, .115 * k + .02, .075 * k)
            o.data.materials.append(solder)
            bpy.ops.object.shade_smooth()
            made.append(o)
        k = 1 - ease(min(1, t * 1.15))                          # the brass bar draws back into the block
        if k > .02:
            end = lerp(X0, .70, k)
            z = lambda x: .42 - bend(x) * .10
            made.append(tube("Tone bar", brass, [(lerp(X0, end, i / 12.0), z(lerp(X0, end, i / 12.0)), .125, .036, 7) for i in range(13)]))
        mz, px = -1.25 * t ** 1.6, 1.02          # the coil sinks away
        if t < .95:
            made.append(tube("Magnet", steel, [(px, mz, .13, .012, 5), (px + .13, mz, .13, .10, 3), (px + .17, mz, .13, .13, 2), (px + .3, mz, .13, .13, 2)]))
            for x, r, mat in ((px + .22, .24, dark), (px + .64, .24, dark)):
                made.append(tube("Flange", mat, [(x, mz, r, r, 2), (x + .05, mz, r, r, 2)]))
            made.append(tube("Coil", copper, [(px + .27 + i * .37 / 24, mz, .195 + .010 * (i % 2), .195 + .010 * (i % 2), 2) for i in range(25)]))
            made.append(tube("Shaft", steel, [(px + .69, mz, .08, .08, 2), (px + 2, mz, .08, .08, 2)]))
        pz = 1.30 * (1 - t) ** 1.6           # the plate comes down
        if t > .1:
            for loc, dims in (((.99, -.265, pz), (1.02, .16, .07)), ((.99, .265, pz), (1.02, .16, .07)), ((1.40, 0, pz), (.40, .69, .07)), ((1.75, 0, pz), (.5, .3, .07))):
                made.append(R.box("Plate", loc, dims, red, .018, 3))
        scene.render.filepath = str(name(m, p))
        bpy.ops.render.render(write_still=True)
        for o in made:
            bpy.data.objects.remove(o, do_unlink=True)


if __name__ == "__main__":
    if "bpy" in sys.modules or "-b" in sys.argv:
        part = int(sys.argv[sys.argv.index("--part") + 1]) if "--part" in sys.argv else 0
        POSE_DIR.mkdir(parents=True, exist_ok=True)
        render([(0, 10), (4, 15), (8, 5)] if "--test" in sys.argv else
               [(m, p) for m in range(panel.MORPHS) for p in range(POSES)][part::3 if "--part" in sys.argv else 1])
    else:
        average()
