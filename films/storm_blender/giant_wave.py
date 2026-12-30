"""A warship under a giant wave, drawn by Blender. Ship, captain and lamps come from storm.cpp; sea, waves, foam, rain and sky are made here.
blender -b --factory-startup -P giant_wave.py -- <data> <out.png> --shot outside|ondeck [--res 540x960] [--spp 32] [--t 0] [--save x.blend]"""
import bpy, json, math, sys, time, os
import numpy as np
from mathutils import Matrix, Vector, Euler
A = sys.argv[sys.argv.index("--") + 1:]
def opt(n, d): return A[A.index(n) + 1] if n in A else d
D, OUT = os.path.abspath(A[0]), os.path.abspath(A[1]); T0 = time.time(); SHOT = opt("--shot", "outside"); T = float(opt("--t", "0"))
S = json.load(open(D + "/scene.json")); raw = open(D + "/geo.bin", "rb").read()
C = Matrix(((1, 0, 0, 0), (0, 0, -1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))          # y up -> z up
mat4 = lambda a: C @ Matrix([a[r::4] for r in range(4)])
V = lambda a: (C @ Vector((*a, 1))).to_3d()
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; col = sc.collection
SHIP = Matrix.Translation((0, 0, 1.6 + 0.4 * math.sin(T * 1.3))) @ Euler((math.radians(5 + 2 * math.sin(T * 1.1)), math.radians(-7 + 2 * math.sin(T * 0.9)), 0)).to_matrix().to_4x4()   # leans away from the wave, bow up
eye = V(S["camera"]["pos"]); RN = np.random.default_rng(5)

images = {}
def image(k):
    if k not in images: images[k] = bpy.data.images.load(f"{D}/tex_{k}.png")
    return images[k]
def material(q, k):
    m = bpy.data.materials.new(f"m{k}"); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); L = nt.links.new
    N = lambda t, **kw: (lambda n: ([setattr(n, a, b) for a, b in kw.items()], n)[1])(nt.nodes.new(t))
    out = N("ShaderNodeOutputMaterial"); c = (*q["col"], 1); src = alpha = None
    if q["tex"] >= 0:
        im = N("ShaderNodeTexImage", image=image(q["tex"])); mul = N("ShaderNodeMix", data_type="RGBA", blend_type="MULTIPLY"); mul.inputs[0].default_value = 1
        L(im.outputs[0], mul.inputs[6]); mul.inputs[7].default_value = c; src = mul.outputs[2]; alpha = im.outputs[1]
    if q["pat"] == 9:                                                         # planks along the ship
        g = N("ShaderNodeNewGeometry"); b = N("ShaderNodeTexBrick", offset=0.37, squash=1); L(g.outputs[0], b.inputs[0])
        b.inputs[1].default_value = c; b.inputs[2].default_value = (*[x * 0.72 for x in q["col"]], 1); b.inputs[3].default_value = (0.03, 0.02, 0.02, 1)
        b.inputs["Scale"].default_value = 1; b.inputs["Mortar Size"].default_value = 0.007; b.inputs["Brick Width"].default_value = q["w"]; b.inputs["Row Height"].default_value = q["h"]; src = b.outputs[0]
    if q["unlit"] and q["side"] == 1:                                         # pen line: the black skin, seen from inside only
        e = N("ShaderNodeEmission"); e.inputs[0].default_value = c; t = N("ShaderNodeBsdfTransparent"); mx = N("ShaderNodeMixShader"); g = N("ShaderNodeNewGeometry")
        L(g.outputs["Backfacing"], mx.inputs[0]); L(t.outputs[0], mx.inputs[1]); L(e.outputs[0], mx.inputs[2]); L(mx.outputs[0], out.inputs[0]); return m
    p = N("ShaderNodeBsdfPrincipled"); p.inputs["Base Color"].default_value = c
    if src: L(src, p.inputs["Base Color"])
    p.inputs["Metallic"].default_value = q["metal"]; p.inputs["Roughness"].default_value = 0.55 if q["rough"] > 0.7 else q["rough"]; p.inputs["Specular IOR Level"].default_value = 0.3
    if q["pat"] == 9: p.inputs["Roughness"].default_value = 0.2; p.inputs["Specular IOR Level"].default_value = 0.6   # wet deck
    if q["tex"] >= 0 and q["repeat"]:                                         # the sea: smooth water with ripples, so lamps and sky lie on it
        p.inputs["Roughness"].default_value = 0.12; p.inputs["Specular IOR Level"].default_value = 0.6; n = N("ShaderNodeTexNoise"); g = N("ShaderNodeNewGeometry"); L(g.outputs[0], n.inputs[0]); n.inputs["Scale"].default_value = 1.1; b = N("ShaderNodeBump"); b.inputs["Strength"].default_value = 0.5; b.inputs["Distance"].default_value = 0.25; L(n.outputs[0], b.inputs["Height"]); L(b.outputs[0], p.inputs["Normal"])
    if q["emit"]: p.inputs["Emission Color"].default_value = (*q["emitCol"], 1); p.inputs["Emission Strength"].default_value = q["emit"]
    last = p.outputs[0]
    if q["special"] == 1:                                                     # a drawn figure keeps its own light, lamps and shadows play over it
        d = N("ShaderNodeBsdfDiffuse"); L(src, d.inputs[0]); e = N("ShaderNodeEmission"); warm = N("ShaderNodeMix", data_type="RGBA", blend_type="MULTIPLY"); warm.inputs[0].default_value = 1; L(src, warm.inputs[6]); warm.inputs[7].default_value = (1, 0.93, 0.84, 1); L(warm.outputs[2], e.inputs[0]); e.inputs[1].default_value = FACE; ad = N("ShaderNodeAddShader"); L(d.outputs[0], ad.inputs[0]); L(e.outputs[0], ad.inputs[1]); last = ad.outputs[0]
    if alpha is not None and (q["blend"] in (1, 4)):
        t = N("ShaderNodeBsdfTransparent"); mx = N("ShaderNodeMixShader"); L(alpha, mx.inputs[0]); L(t.outputs[0], mx.inputs[1]); L(last, mx.inputs[2]); last = mx.outputs[0]
    elif False:                                                       # air: far things take the colour of the horizon
        cd = N("ShaderNodeCameraData"); a = N("ShaderNodeMath", operation="DIVIDE"); L(cd.outputs["View Distance"], a.inputs[0]); a.inputs[1].default_value = -S["hazeLen"]; x = N("ShaderNodeMath", operation="EXPONENT"); L(a.outputs[0], x.inputs[0])
        s = N("ShaderNodeMath", operation="MULTIPLY_ADD"); L(x.outputs[0], s.inputs[0]); s.inputs[1].default_value = -S["haze"]; s.inputs[2].default_value = S["haze"]; e = N("ShaderNodeEmission"); e.inputs[0].default_value = (*S["fog"], 1); mx = N("ShaderNodeMixShader"); L(s.outputs[0], mx.inputs[0]); L(last, mx.inputs[1]); L(e.outputs[0], mx.inputs[2]); last = mx.outputs[0]
    L(last, out.inputs[0]); return m
FACE = float(opt("--face", "0.74"))
mats = [material(q, k) for k, q in enumerate(S["mats"])]

vt = np.dtype([("p", "<f4", 3), ("n", "<f4", 3), ("uv", "<f4", 2)]); meshes = {}
def mesh(g, m):
    if (g, m) in meshes: return meshes[g, m]
    off, nv, ni = S["geos"][g]; v = np.frombuffer(raw, vt, nv, off); i = np.frombuffer(raw, "<u4", ni, off + nv * 32).reshape(-1, 3)
    me = bpy.data.meshes.new(f"g{g}"); me.from_pydata(v["p"].tolist(), [], i.tolist()); uv = me.uv_layers.new(); li = np.empty(len(me.loops), "i4"); me.loops.foreach_get("vertex_index", li); uv.data.foreach_set("uv", v["uv"][li].ravel())
    me.shade_smooth(); me.normals_split_custom_set_from_vertices(v["n"].tolist()); me.materials.append(mats[m]); meshes[g, m] = me; return me
for o in S["objs"]:
    q = S["mats"][o["m"]]
    if q["special"] in (2, 3) or q["blend"] == 3: continue                    # painted ground shadows: here the lamps make real ones
    W = mat4(o["M"])
    for I in o.get("inst", [None]):
        X = W if I is None else W @ Matrix([I[r::4] for r in range(4)])
        if I is not None and (X.to_3x3().determinant() < 1e-7): continue
        ob = bpy.data.objects.new("o", mesh(o["g"], o["m"])); ob.matrix_world = SHIP @ X; col.objects.link(ob)
        pen = q["unlit"] and q["side"] == 1
        if pen or (q["emit"] >= 2): ob.visible_shadow = False
        if pen: ob.visible_diffuse = ob.visible_glossy = False


# ================================================================ helpers
def grid(name, P, attrs, m):
    """P: rows x columns x 3 -> one smooth sheet with numbers on its points"""
    h, w = P.shape[:2]; me = bpy.data.meshes.new(name); me.vertices.add(h * w); me.vertices.foreach_set("co", P.astype("f4").ravel())
    a = (np.arange(h - 1)[:, None] * w + np.arange(w - 1)[None]).ravel(); q = np.stack([a, a + 1, a + w + 1, a + w], 1).astype("i4"); faces(me, q, 4)
    for k, v in attrs.items(): me.attributes.new(k, "FLOAT", "POINT").data.foreach_set("value", v.astype("f4").ravel())
    me.shade_smooth(); me.materials.append(m); ob = bpy.data.objects.new(name, me); col.objects.link(ob); return ob
def faces(me, q, n):
    me.loops.add(q.size); me.loops.foreach_set("vertex_index", q.ravel()); me.polygons.add(len(q)); me.polygons.foreach_set("loop_start", np.arange(0, q.size, n, dtype="i4")); me.update(calc_edges=True); me.validate()
def smooth(a, b, x): u = np.clip((x - a) / (b - a), 0, 1); return u * u * (3 - 2 * u)
def wavy(x, seed, *f): return sum(math.pow(0.6, k) * np.sin(x * q + seed * (k + 1.7)) for k, q in enumerate(f))
def paint(name):
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear()
    def N(t, inp=None, **kw):
        n = nt.nodes.new("ShaderNode" + t)
        for a, b in kw.items(): setattr(n, a, b)
        for a, b in (inp or {}).items():
            if hasattr(b, "links"): nt.links.new(b, n.inputs[a])
            else: n.inputs[a].default_value = b
        return n
    def M(op, a, b=0.0, c=0.0): return N("Math", {0: a, 1: b, 2: c}, operation=op).outputs[0]
    def R(x, a, b, c=0.0, d=1.0): return N("MapRange", {0: x, 1: a, 2: b, 3: c, 4: d}, interpolation_type="SMOOTHSTEP").outputs[0]
    def mix(k, a, b): n = N("Mix", {0: k, 6: a, 7: b}, data_type="RGBA"); return n.outputs[2]
    return m, N, M, R, mix
def rgb(h, k=1.0): c = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]; return (*[k * (x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4) for x in c], 1)
def ramp(N, x, stops):
    r = N("ValToRGB", {0: x}); e = r.color_ramp.elements; e[0].position, e[0].color = stops[0][0], rgb(stops[0][1]); e[1].position, e[1].color = stops[-1][0], rgb(stops[-1][1])
    for p, c in stops[1:-1]: q = e.new(p); q.color = rgb(c)
    return r.outputs[0]

# ================================================================ the sea: one sheet. Blender's own ocean gives the ripples, the giant wave is a curve that the sheet follows
TILE = 120.0; me = bpy.data.meshes.new("src"); so = bpy.data.objects.new("src", me); col.objects.link(so); md = so.modifiers.new("O", "OCEAN")
for a, v in dict(geometry_mode="GENERATE", resolution=20, viewport_resolution=20, spatial_size=int(TILE), wave_scale=6.5, choppiness=1.25, wind_velocity=20, wave_alignment=0.3, wave_direction=1.9, damping=0.3, random_seed=4, use_foam=True, foam_layer_name="foam", foam_coverage=0.25, time=3 + T).items(): setattr(md, a, v)
ev_ = so.evaluated_get(bpy.context.evaluated_depsgraph_get()); d = ev_.to_mesh(); n = int(round(len(d.vertices) ** 0.5)); v = np.empty(n * n * 3, "f4"); d.vertices.foreach_get("co", v); v = v.reshape(n, n, 3)
li = np.empty(len(d.loops), "i4"); d.loops.foreach_get("vertex_index", li); fc = np.empty(len(d.loops) * 4, "f4"); d.attributes["foam"].data.foreach_get("color", fc); f_ = np.zeros(n * n, "f4"); np.maximum.at(f_, li, fc.reshape(-1, 4)[:, 0]); f_ = f_.reshape(n, n)
lin = np.linspace(-TILE / 2, TILE / 2, n); OC = np.concatenate([v - np.stack([*np.meshgrid(lin, lin), np.zeros((n, n))], 2), f_[..., None]], 2)[:-1, :-1]; ev_.to_mesh_clear(); bpy.data.objects.remove(so); n -= 1
def ocean(x, y):
    a, b = (x / TILE % 1) * n, (y / TILE % 1) * n; i, j = np.floor(a).astype(int), np.floor(b).astype(int); p, q = (a - i)[..., None], (b - j)[..., None]; i %= n; j %= n; I, J = (i + 1) % n, (j + 1) % n
    return (OC[j, i] * (1 - p) + OC[j, I] * p) * (1 - q) + (OC[J, i] * (1 - p) + OC[J, I] * p) * q
# profile of the giant wave, from the trough in front of it over the hollow, the lip and the back. (y, z, how thin the water is, how much foam)
PR = np.array([(-60, 0, 0, 0), (-30, 0, 0, 0), (-8, -1, 0, 0.05), (6, -2.6, 0, 0.35), (13, -1.6, 0, 0.55), (19, 3, 0.0, 0.26), (23.4, 9.5, 0.04, 0.12), (25, 16, 0.12, 0.08), (23.8, 22.5, 0.3, 0.08), (19.6, 28, 0.55, 0.08), (13.6, 30.6, 0.85, 0.12), (8.2, 29.2, 1, 0.3), (5.2, 25.6, 1, 0.95), (4.7, 25.4, 1, 1), (5.2, 28.6, 1, 0.62), (9.5, 33, 0.9, 0.3), (17, 35.6, 0.62, 0.26), (26, 35, 0.35, 0.24), (38, 28, 0.15, 0.25), (52, 17, 0, 0.2), (72, 7, 0, 0.1), (100, 1, 0, 0), (130, 0, 0, 0)], float)
def curve(P, m):
    s = np.concatenate([[0], np.cumsum(np.maximum(0.6, np.hypot(*np.diff(P[:, :2], axis=0).T)))]); u = np.linspace(0, s[-1], m); k = np.clip(np.searchsorted(s, u, "right") - 1, 0, len(P) - 2); t = ((u - s[k]) / (s[k + 1] - s[k]))[:, None]
    T_ = np.zeros_like(P); T_[1:-1] = (P[2:] - P[:-2]) / (s[2:] - s[:-2])[:, None]; h = (s[k + 1] - s[k])[:, None]
    return (2 * t**3 - 3 * t**2 + 1) * P[k] + (t**3 - 2 * t**2 + t) * h * T_[k] + (3 * t**2 - 2 * t**3) * P[k + 1] + (t**3 - t**2) * h * T_[k + 1], u, s[-1]
FINE = "--coarse" not in A
W, U, UL = curve(PR, 420 if FINE else 220); X = np.linspace(-190, 150, 850 if FINE else 420); far = np.concatenate([-60 - np.geomspace(700, 0.7, 60), ]); bk = 130 + np.geomspace(0.7, 700, 40)
row_y = np.concatenate([far, W[:, 0], bk]); row_z = np.concatenate([far * 0, W[:, 1], bk * 0]); row_t = np.concatenate([far * 0, W[:, 2], bk * 0]); row_f = np.concatenate([far * 0, W[:, 3], bk * 0]); row_u = np.concatenate([far + 60, U, bk - 130 + UL]); flat = np.concatenate([far, -60 + 190 * U / UL, bk])
X = np.concatenate([-190 - np.geomspace(600, 0.8, 50), X, 150 + np.geomspace(0.8, 600, 50)]); XX = X[None]; tall = np.exp(-np.abs((XX + 8) / 66) ** 2.2) * (1 + 0.07 * wavy(XX, 2, 0.06, 0.13)) ; tall = np.clip(tall, 0, 1.12); sh = smooth(0, 0.9, tall)
lip = np.clip(row_t[:, None] - 0.7, 0, 1) / 0.3 * smooth(20, 26, row_z)[:, None]; finger = 0.9 * wavy(XX, 1, 0.55, 1.1, 2.3) + 1.5 * wavy(XX, 4, 0.11, 0.23)
YY = flat[:, None] * (1 - sh) + (row_y[:, None] + 2.2 * wavy(XX, 3, 0.05, 0.09)) * sh - lip * sh * finger * 0.6; ZZ = row_z[:, None] * tall - lip * sh * np.abs(finger) * 0.5
o = ocean(XX + 0 * YY, flat[:, None] + 0 * XX); hull = np.sqrt((np.maximum(0, np.abs(XX) - 30) / 6) ** 2 + (np.maximum(0, np.abs(YY) - 3) / 4.2) ** 2); near = smooth(2.6, 1.1, hull) * (ZZ < 12); k = (1 - 0.72 * near) * (1 - 0.6 * smooth(4, 14, ZZ))
P = np.stack([XX + o[..., 0] * k, YY + o[..., 1] * k * (1 - 0.6 * lip), ZZ + o[..., 2] * k], 2)
hullfoam = smooth(1.75, 1.0, hull) * (np.abs(YY) < 14) * (ZZ < 10)
foam = np.clip(o[..., 3] * 0.9 * (1 - sh * smooth(3, 10, ZZ)) + row_f[:, None] * sh + 0.5 * hullfoam + 0.35 * smooth(1.2, 4.2, o[..., 2]), 0, 1)
m, N, M, R, mix = paint("sea_sheet")
at = lambda a: N("Attribute", attribute_name=a).outputs["Fac"]
along, up = at("u"), at("v"); pos = N("CombineXYZ", {0: along, 1: up}).outputs[0]; warp = N("TexNoise", {"Vector": pos, "Scale": 0.35, "Detail": 3.0}).outputs["Color"]; pw = N("VectorMath", {0: pos, 1: N("VectorMath", {0: warp, 3: 3.2}, operation="SCALE").outputs[0]}, operation="ADD").outputs[0]
def lace(scale, wide): e = N("TexVoronoi", {"Vector": pw, "Scale": scale}, feature="DISTANCE_TO_EDGE").outputs[0]; return M("SUBTRACT", 1.0, R(e, 0.0, wide))
fm = at("foam"); net = M("MAXIMUM", lace(0.42, 0.16), M("MULTIPLY", lace(1.15, 0.2), 0.85)); streak = N("TexNoise", {"Vector": N("CombineXYZ", {0: M("MULTIPLY", along, 1.5), 1: M("MULTIPLY", up, 0.16)}).outputs[0], "Scale": 1.0, "Detail": 4.0}).outputs[0]
body_ = R(M("ADD", fm, M("MULTIPLY", M("SUBTRACT", streak, 0.5), 0.9)), 0.52, 0.8); f = M("MAXIMUM", body_, M("MULTIPLY", net, R(M("ADD", fm, M("MULTIPLY", M("SUBTRACT", streak, 0.5), 0.8)), 0.12, 0.42))); f = M("MINIMUM", f, 1.0)
h, thin = at("h"), at("thin"); water = ramp(N, h, [(0, "#062a3a"), (0.25, "#0b4a5e"), (0.45, "#12788a"), (0.7, "#1fa7ae"), (1, "#7fe6dc")]); base = mix(f, water, rgb("#f2fbfb"))
bump = N("Bump", {"Height": N("TexNoise", {"Vector": pos, "Scale": 1.6, "Detail": 6.0}).outputs[0], "Strength": 0.45, "Distance": 0.22}).outputs[0]; bump = N("Bump", {"Height": f, "Strength": 0.5, "Distance": 0.12, "Normal": bump}).outputs[0]
glow = mix(f, ramp(N, thin, [(0, "#03131c"), (0.35, "#0a5a66"), (0.7, "#22c3b6"), (1, "#a6fff0")]), rgb("#9fd4dc", 0.55)); p = N("BsdfPrincipled", {"Base Color": base, "Roughness": M("ADD", 0.1, M("MULTIPLY", f, 0.6)), "Specular IOR Level": 0.55, "Normal": bump, "Emission Color": glow, "Emission Strength": 0.42})
air = M("SUBTRACT", 1.0, M("EXPONENT", M("DIVIDE", N("CameraData").outputs["View Distance"], -330.0))); hz = N("Emission", {0: rgb("#5b7f96"), 1: 0.55}); N("OutputMaterial", {0: N("MixShader", {0: air, 1: p.outputs[0], 2: hz.outputs[0]}).outputs[0]})
hh = np.clip((P[..., 2] + 4) / 34, 0, 1); hh = np.maximum(hh, 0.9 * row_t[:, None] * sh); hollow = ((row_y > 15) & (row_y < 26) & (np.arange(len(row_y)) < np.argmax(row_z)))[:, None] * sh; hh = hh * (1 - 0.5 * hollow * (1 - row_t[:, None]))
grid("sea_sheet", P, dict(foam=foam, h=hh, thin=row_t[:, None] * sh, u=XX + 0 * YY, v=row_u[:, None] + 0 * XX), m)

# ================================================================ camera
cam = bpy.data.cameras.new("cam"); co = bpy.data.objects.new("cam", cam); col.objects.link(co); sc.camera = co; cam.sensor_fit = "VERTICAL"; cam.lens_unit = "FOV"; cam.clip_start = 0.08; cam.clip_end = 2500
if SHOT == "ondeck":
    f, u = (C.to_3x3() @ Vector(S["camera"]["dir"])), (C.to_3x3() @ Vector(S["camera"]["up"])); r = f.cross(u); Q = Matrix((r, u, -f)).transposed().to_4x4(); Q.translation = eye; co.matrix_world = SHIP @ Q; cam.angle = math.radians(S["camera"]["fov"])
else:
    at_, to, roll = Vector((80, -23, 6.5)), Vector((0, 6.5, 17)), math.radians(-5); f = (to - at_).normalized(); r = f.cross(Vector((0, 0, 1))).normalized(); u = r.cross(f); r, u = r * math.cos(roll) + u * math.sin(roll), u * math.cos(roll) - r * math.sin(roll); Q = Matrix((r, u, -f)).transposed().to_4x4(); Q.translation = at_; co.matrix_world = Q; cam.angle = math.radians(50)
E3 = np.array(co.matrix_world.to_3x3()); AX = (E3[:, 0], E3[:, 1]); EY = np.array(co.matrix_world.translation); FW = -E3[:, 2]

# ================================================================ spray: drops and mist
DROPS = []
def balls(name, P, r, m, stretch=None):
    DROPS.append((P, r))
    g_ = (1 + 5 ** 0.5) / 2; a = np.array([(-1, g_, 0), (1, g_, 0), (-1, -g_, 0), (1, -g_, 0), (0, -1, g_), (0, 1, g_), (0, -1, -g_), (0, 1, -g_), (g_, 0, -1), (g_, 0, 1), (-g_, 0, -1), (-g_, 0, 1)], float) / 1.9; t = np.array([(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)])
    away = np.linalg.norm(P - EY, axis=1); keep = (away > 5) & ((P - EY) @ FW > 0); P, r = P[keep], np.minimum(r, away * 0.0016)[keep]
    q = P[:, None] + a[None] * r[:, None, None]
    if stretch is not None: q += stretch[:, None] * a[None, :, 2:3]
    me = bpy.data.meshes.new(name); me.vertices.add(len(q) * 12); me.vertices.foreach_set("co", q.astype("f4").ravel()); faces(me, (t[None] + 12 * np.arange(len(q))[:, None, None]).reshape(-1, 3).astype("i4"), 3); me.shade_smooth(); me.materials.append(m); ob = bpy.data.objects.new(name, me); ob.visible_shadow = False; col.objects.link(ob)
dm, N, M, R, mix = paint("drop_list"); N("OutputMaterial", {0: N("BsdfPrincipled", {"Base Color": rgb("#e8fbff"), "Roughness": 0.3, "Emission Color": rgb("#bff0f2"), "Emission Strength": 0.5}).outputs[0]})
tip = int(np.argmin(np.abs(row_u - (U[np.argmin(np.where(W[:, 1] > 20, W[:, 0], 99))])))); xs = np.nonzero((X > -75) & (X < 50))[0]
c = RN.choice(xs, 5200); s0 = P[tip, c]; e = RN.exponential(1, 5200); dirs = RN.normal(size=(5200, 3)); L_ = s0 + dirs * (0.5 + 1.0 * e)[:, None] * [0.7, 0.8, 0.7] + np.stack([0 * e, -0.7 * e, -2.4 * e], 1); balls("lip", L_, 0.025 + 0.13 * RN.random(5200) ** 6, dm)
back = P[np.argmax(row_z), :][RN.choice(xs, 2600)]; e = RN.exponential(1, 2600); balls("blown", back + np.stack([RN.normal(size=2600) * 1.5, 2 * e, 0.4 + 1.6 * e * RN.random(2600)], 1), 0.025 + 0.1 * RN.random(2600) ** 6, dm)
def fan(at, dirs, n, power, spread):                                          # water thrown up by the hull
    t = RN.random(n) ** 0.6 * 1.25; v = np.array(dirs)[None] * power * (0.45 + 0.75 * RN.random(n))[:, None] + RN.normal(size=(n, 3)) * spread; return np.array(at)[None] + RN.normal(size=(n, 3)) * [2.4, 0.5, 0.3] + v * t[:, None] - np.array([0, 0, 4.9])[None] * (t**2)[:, None]
bow = SHIP @ Vector((31, 0, 1.2)); BW = np.concatenate([fan((bow.x - 2, bow.y + s * 1.8, 1.5), (0.05, s * 0.85, 0.8), 5000, 11.5, 1.2) for s in (-1, 1)]); balls("haluan", BW, 0.03 + 0.2 * RN.random(len(BW)) ** 6, dm)

mm, N, M, R, mix = paint("mist_cards"); uv = N("TexCoord").outputs["UV"]; dist = N("VectorMath", {0: uv, 1: (0.5, 0.5, 0)}, operation="DISTANCE").outputs[1]; no = N("TexNoise", {"Vector": N("NewGeometry").outputs[0], "Scale": 0.5, "Detail": 5.0}).outputs[0]
a_ = M("MULTIPLY", M("MULTIPLY", R(dist, 0.5, 0.05), R(no, 0.36, 0.7)), 0.5); N("OutputMaterial", {0: N("MixShader", {0: a_, 1: N("BsdfTransparent").outputs[0], 2: N("Emission", {0: rgb("#d4eef0"), 1: 0.72}).outputs[0]}).outputs[0]}); mm.surface_render_method = "BLENDED"
def cards(name, P, r, ax, m):                                                 # soft pictures that face the lens
    r_, u_ = ax; q = np.stack([P + (-r_ - u_)[None] * r[:, None], P + (r_ - u_)[None] * r[:, None], P + (r_ + u_)[None] * r[:, None], P + (u_ - r_)[None] * r[:, None]], 1); me = bpy.data.meshes.new(name); me.vertices.add(len(P) * 4); me.vertices.foreach_set("co", q.astype("f4").ravel()); faces(me, np.arange(len(P) * 4, dtype="i4").reshape(-1, 4), 4)
    uvl = me.uv_layers.new(); uvl.data.foreach_set("uv", np.tile(np.array([0, 0, 1, 0, 1, 1, 0, 1], "f4"), len(P))); me.materials.append(m); ob = bpy.data.objects.new(name, me); ob.visible_shadow = False; col.objects.link(ob)

c = RN.choice(xs, 70); cards("mist_cards1", P[tip, c] + RN.normal(size=(70, 3)) * [2, 1.2, 1.5] + [0, -0.5, -1.5], 2.2 + 3.2 * RN.random(70), AX, mm); c = RN.choice(xs, 50); cards("mist_cards2", P[np.argmax(row_z), c] + RN.normal(size=(50, 3)) * [2, 2, 1] + [0, 3, 1.2], 2.5 + 3.5 * RN.random(50), AX, mm)
if SHOT == "outside": k = RN.choice(len(BW), 60); cards("mist_cards3", BW[k] * [1, 1, 0.8], 1.0 + 2.2 * RN.random(60), AX, mm)
# rain: thin slanted lines in a box before the lens
rm, N, M, R, mix = paint("rain_lines"); N("OutputMaterial", {0: N("MixShader", {0: 0.3, 1: N("BsdfTransparent").outputs[0], 2: N("Emission", {0: rgb("#cfe8f2"), 1: 0.8}).outputs[0]}).outputs[0]}); rm.surface_render_method = "BLENDED"
n = 1500; dd = 2.5 + 45 * RN.random(n) ** 1.3; HP = EY + FW * dd[:, None] + AX[0] * (RN.uniform(-0.5, 0.5, n) * dd * 1.0)[:, None] + AX[1] * (RN.uniform(-0.8, 0.8, n) * dd * 1.4)[:, None]; fall = np.array([-0.12, -0.42, -1.0]); w_ = AX[0] * 0.0011; lng = 0.035
q = np.stack([HP - w_ * dd[:, None], HP + w_ * dd[:, None], HP + w_ * dd[:, None] + fall * (lng * dd)[:, None], HP - w_ * dd[:, None] + fall * (lng * dd)[:, None]], 1); me = bpy.data.meshes.new("rain_lines"); me.vertices.add(n * 4); me.vertices.foreach_set("co", q.astype("f4").ravel()); faces(me, np.arange(n * 4, dtype="i4").reshape(-1, 4), 4); me.materials.append(rm); ob = bpy.data.objects.new("rain_lines", me); ob.visible_shadow = False; col.objects.link(ob)

# ================================================================ lights, sky, lightning
for l in S["lamps"]:
    d = bpy.data.lights.new("lamp", "POINT"); d.color = l["col"]; d.energy = l["k"] * 4 * math.pi ** 2 * float(opt("--lamp", "2.6")); d.shadow_soft_size = 0.22; ob = bpy.data.objects.new("lamp", d); ob.location = SHIP @ V(l["at"]); col.objects.link(ob)
def sun(name, frm, c, e, soft=0.05, shadow=True): d = bpy.data.lights.new(name, "SUN"); d.color = rgb(c)[:3]; d.energy = e; d.angle = soft; d.use_shadow = shadow; d.specular_factor = 0.12 if name == "back_sun" else 1; ob = bpy.data.objects.new(name, d); ob.rotation_euler = Vector(frm).to_track_quat("Z", "Y").to_euler(); col.objects.link(ob)
sun("front_sun", (0.75, -0.75, 0.75), "#bfe2ff", 1.5, 0.3); sun("back_sun", (-0.75, 0.35, 0.3), "#ffb27a", 1.3, 0.1)
w = bpy.data.worlds.new("sky"); sc.world = w; w.use_nodes = True; nt = w.node_tree; nt.nodes.clear()
def N(t, inp=None, **kw):
    n = nt.nodes.new("ShaderNode" + t)
    for a, b in kw.items(): setattr(n, a, b)
    for a, b in (inp or {}).items():
        if hasattr(b, "links"): nt.links.new(b, n.inputs[a])
        else: n.inputs[a].default_value = b
    return n
g = N("TexCoord").outputs["Generated"]; z = N("SeparateXYZ", {0: g}).outputs[2]; cl = N("TexNoise", {"Vector": N("Mapping", {"Vector": g, "Scale": (1, 1, 2.6)}).outputs[0], "Scale": 2.6, "Detail": 7.0, "Distortion": 0.6}).outputs[0]
sky = ramp(N, z, [(0, "#e8a878"), (0.06, "#b98f8c"), (0.16, "#5d7290"), (0.4, "#2c4163"), (0.8, "#172540")]); dark = ramp(N, cl, [(0.36, "#16203a"), (0.52, "#33476a"), (0.66, "#7f93ad"), (0.75, "#c7cfd8")])
sky = N("Mix", {0: N("MapRange", {0: z, 1: 0.02, 2: 0.3, 3: 0.25, 4: 0.8}).outputs[0], 6: sky, 7: dark}, data_type="RGBA").outputs[2]
lp = N("LightPath"); N("OutputWorld", {0: N("MixShader", {0: lp.outputs["Is Diffuse Ray"], 1: N("Background", {0: sky, 1: 0.8}).outputs[0], 2: N("Background", {0: rgb("#6f93bd"), 1: 0.55}).outputs[0]}).outputs[0]})
bm, N, M, R, mix = paint("bolt_line"); N("OutputMaterial", {0: N("Emission", {0: rgb("#e9f4ff"), 1: 7.0}).outputs[0]})
def bolt(a, b, wide, seed, deep=0):
    q = np.random.default_rng(seed); p = [np.array(a, float), np.array(b, float)]; s = 0.2 * np.linalg.norm(p[1] - p[0])
    for _ in range(6): p = [x for i in range(len(p) - 1) for x in (p[i], (p[i] + p[i + 1]) / 2 + (AX[0] * q.normal() + AX[1] * 0.4 * q.normal()) * s * 0.42)] + [p[-1]]; s *= 0.52
    p = np.array(p); ww = np.linspace(wide, wide * 0.3, len(p))[:, None]; grid("bolt_line", np.stack([p - AX[0] * ww, p + AX[0] * ww], 1), {}, bm).visible_shadow = False
    if deep < 1:
        for i, k in ((14, 0.4), (30, 0.55)): bolt(p[i], p[i] + (b - p[0]) * k * 0.6 + AX[0] * q.choice([-1, 1]) * 60 * k, wide * 0.5, seed + i, 1)
px, py = (-0.78, 0.98) if SHOT == "outside" else (-0.7, 0.95); t_ = math.tan(cam.angle / 2); far_ = 700
top = EY + far_ * (FW + AX[0] * px * t_ * 9 / 16 + AX[1] * py * t_); bot = EY + far_ * (FW + AX[0] * (px + 0.25) * t_ * 9 / 16 + AX[1] * (py - 0.95) * t_); bolt(top, bot, 2.0, 11)


# the same sea, drops and cameras for our own engine
E = os.path.abspath(OUT); os.makedirs(E, exist_ok=True); eng = lambda p: np.stack([p[..., 0], p[..., 2], -p[..., 1]], -1)
def put(name, *arr): open(f"{E}/{name}", "wb").write(b"".join(np.asarray(a, "f4").tobytes() for a in arr))
if SHOT == "outside":
    put("sea_sheet.bin", [P.shape[0], P.shape[1]], eng(P))
    put("drop_list.bin", *[np.concatenate([eng(p), r[:, None]], 1) for p, r in DROPS]); put("mist_cards.bin", eng(P[tip, RN.choice(xs, 70)] + [0, -0.5, -1.5]), eng(P[np.argmax(row_z), RN.choice(xs, 50)] + [0, 3, 1.2]), eng(BW[RN.choice(len(BW), 60)] * [1, 1, 0.8]))
    TW, TH = 3072, 1536; r_ = np.linspace(0, P.shape[0] - 1, TH); c_ = np.linspace(0, P.shape[1] - 1, TW)
    def pull(a): a = np.stack([np.interp(r_, np.arange(a.shape[0]), a[:, k]) for k in range(a.shape[1])], 1); return np.stack([np.interp(c_, np.arange(a.shape[1]), a[k]) for k in range(TH)]).astype("f4")
    fo, hi, th = pull(foam), pull(hh), pull(row_t[:, None] * sh); u_, v_ = np.meshgrid(np.interp(c_, np.arange(len(X)), X), np.interp(r_, np.arange(len(row_u)), row_u)); u_, v_ = u_.astype("f4"), v_.astype("f4")
    hsh = lambda i, j, k: np.modf(np.abs(np.sin(i * 127.1 + j * 311.7 + k * 74.7) * 43758.5453))[0].astype("f4")
    def vn(x, y, k):
        i, j = np.floor(x), np.floor(y); a, b = x - i, y - j; a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b); return (hsh(i, j, k) * (1 - a) + hsh(i + 1, j, k) * a) * (1 - b) + (hsh(i, j + 1, k) * (1 - a) + hsh(i + 1, j + 1, k) * a) * b
    fb = lambda x, y, k: (vn(x, y, k) + 0.5 * vn(2 * x, 2 * y, k + 1) + 0.25 * vn(4 * x, 4 * y, k + 2)) / 1.75
    wx, wy = u_ + 3.2 * fb(u_ * 0.35, v_ * 0.35, 1), v_ + 3.2 * fb(u_ * 0.35, v_ * 0.35, 5)
    def lace_(sc_, wide):
        x, y = wx * sc_, wy * sc_; i, j = np.floor(x), np.floor(y); f1 = np.full(x.shape, 9, "f4"); f2 = f1.copy()
        for a in (-1, 0, 1):
            for b in (-1, 0, 1): d_ = np.hypot(i + a + hsh(i + a, j + b, 1) - x, j + b + hsh(i + a, j + b, 2) - y); f2 = np.minimum(f2, np.maximum(d_, f1)); f1 = np.minimum(f1, d_)
        return 1 - smooth(0, wide, (f2 - f1) * 0.5)
    st = (fb(u_ * 1.5, v_ * 0.16, 9) - 0.5); net_ = np.maximum(lace_(0.42, 0.16), 0.85 * lace_(1.15, 0.2)); F = np.clip(np.maximum(smooth(0.52, 0.8, fo + 0.9 * st), net_ * smooth(0.12, 0.42, fo + 0.8 * st)), 0, 1)[..., None]
    hexa = lambda h: np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], float); ps = [(0, "#062a3a"), (0.25, "#0b4a5e"), (0.45, "#12788a"), (0.7, "#1fa7ae"), (1, "#7fe6dc")]; col_ = np.stack([np.interp(hi, [p for p, _ in ps], [hexa(c)[k] for _, c in ps]) for k in range(3)], 2)
    img = col_ * (1 - F) + hexa("#f2fbfb") * F; put("cat.bin", [TW, TH]); open(f"{E}/cat.rgb", "wb").write(np.clip(img, 0, 255).astype("u1").tobytes())
b_ = [np.array(o.data.vertices[k].co) for o in col.objects if o.name.startswith("bolt_line") for k in range(len(o.data.vertices))]; put(f"bolt_line_{SHOT}.bin", eng(np.array(b_)))
mw = co.matrix_world; put(f"lens_at_{SHOT}.bin", eng(np.array(mw.translation)), eng(np.array(mw.to_3x3() @ Vector((0, 0, -1)))), eng(np.array(mw.to_3x3() @ Vector((0, 1, 0)))), [math.degrees(cam.angle)]); print("RESULT ekspor", SHOT)
