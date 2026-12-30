"""A dragon breathes fire between lava mountains, drawn by Blender. Its shape comes from dragon.cpp; volumetric fire, materials, smoke, sky and light are made here.
blender -b --factory-startup -P dragon.py -- <data> <out.png> [--res 540x960] [--spp 32]"""
import bpy, json, math, sys, time, os, openvdb
import numpy as np
from mathutils import Matrix, Vector
A = sys.argv[sys.argv.index("--") + 1:]
def opt(n, d): return A[A.index(n) + 1] if n in A else d
D, OUT = os.path.abspath(A[0]), os.path.abspath(A[1]); T0 = time.time()
S = json.load(open(D + "/scene.json")); raw = open(D + "/geo.bin", "rb").read()
C = Matrix(((1, 0, 0, 0), (0, 0, -1, 0), (0, 1, 0, 0), (0, 0, 0, 1))); mat4 = lambda a: C @ Matrix([a[r::4] for r in range(4)]); V = lambda a: (C @ Vector((*a, 1))).to_3d()
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; col = sc.collection; RN = np.random.default_rng(5)
def rgb(h, k=1.0): c = [int(h[i:i + 2], 16) / 255 for i in (1, 3, 5)]; return (*[k * (x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4) for x in c], 1)
def nodes(nt):
    def N(t, inp=None, **kw):
        n = nt.nodes.new("ShaderNode" + t)
        for a, b in kw.items(): setattr(n, a, b)
        for a, b in (inp or {}).items():
            if hasattr(b, "links"): nt.links.new(b, n.inputs[a])
            else: n.inputs[a].default_value = b
        return n
    return N
def paint(name): m = bpy.data.materials.new(name); m.use_nodes = True; m.node_tree.nodes.clear(); return m, nodes(m.node_tree)
def M(N, op, a, b=0.0, c=0.0): return N("Math", {0: a, 1: b, 2: c}, operation=op).outputs[0]
def R(N, x, a, b, c=0.0, d=1.0): return N("MapRange", {0: x, 1: a, 2: b, 3: c, 4: d}, interpolation_type="SMOOTHSTEP").outputs[0]
def ramp(N, x, stops):
    r = N("ValToRGB", {0: x}); e = r.color_ramp.elements; e[0].position, e[0].color = stops[0][0], rgb(stops[0][1]); e[1].position, e[1].color = stops[-1][0], rgb(stops[-1][1])
    for p, c in stops[1:-1]: q = e.new(p); q.color = rgb(c)
    return r.outputs[0]

# ================================================================ surfaces
images = {}
def image(k):
    if k not in images: images[k] = bpy.data.images.load(f"{D}/tex_{k}.png")
    return images[k]
FAR = S["hazeLen"]
def material(q, k):
    m, N = paint(f"m{k}"); L = m.node_tree.links.new; out = N("OutputMaterial"); c = (*q["col"], 1); src = alpha = None
    if q["unlit"] and q["side"] == 1:                                         # pen line: seen from inside only
        L(N("MixShader", {0: N("NewGeometry").outputs["Backfacing"], 1: N("BsdfTransparent").outputs[0], 2: N("Emission", {0: c}).outputs[0]}).outputs[0], out.inputs[0]); return m
    if q["tex"] >= 0: im = N("TexImage", image=image(q["tex"])); src = N("Mix", {0: 1.0, 6: im.outputs[0], 7: c}, data_type="RGBA", blend_type="MULTIPLY").outputs[2]; alpha = im.outputs[1]
    if q["special"] == 1:                                                     # the drawn man keeps his own light, lamps and shadows play over him
        d = N("AddShader", {0: N("BsdfDiffuse", {0: src}).outputs[0], 1: N("Emission", {0: N("Mix", {0: 1.0, 6: src, 7: (1, 0.86, 0.74, 1)}, data_type="RGBA", blend_type="MULTIPLY").outputs[2], 1: 0.5}).outputs[0]}).outputs[0]
        L(N("MixShader", {0: alpha, 1: N("BsdfTransparent").outputs[0], 2: d}).outputs[0], out.inputs[0]); return m
    p = N("BsdfPrincipled", {"Base Color": src or c, "Metallic": q["metal"], "Roughness": 0.45 if q["rough"] > 0.6 else q["rough"], "Specular IOR Level": 0.45}); pos = N("NewGeometry").outputs[0]; big = q["tex"] >= 0 and q["emit"] > 0.3; last = p.outputs[0]
    if big:                                                                   # ground, mountains, lava: what is hot glows, what is cold is rough stone
        s = N("SeparateColor", {0: src}); hot = M(N, "MAXIMUM", M(N, "SUBTRACT", s.outputs[0], M(N, "MULTIPLY", s.outputs[2], 1.6)), 0.0); L(src, p.inputs["Emission Color"]); L(M(N, "MULTIPLY", R(N, hot, 0.03, 0.7), 1.45 if not q["repeat"] else 1.3), p.inputs["Emission Strength"])
        far = q["tex"] >= 0 and q["emit"] > 1; n = N("TexNoise", {"Vector": pos, "Scale": 0.16 if far else 1.3, "Detail": 9.0, "Roughness": 0.62}).outputs[0]; L(N("Bump", {"Strength": 0.9 if far else 0.5, "Distance": 4.0 if far else 0.08, "Height": M(N, "ADD", n, M(N, "MULTIPLY", hot, -0.7))}).outputs[0], p.inputs["Normal"]); L(N("Mix", {0: 1.0, 6: src, 7: ramp(N, n, [(0.3, "#6a6270"), (0.7, "#ffffff")])}, data_type="RGBA", blend_type="MULTIPLY").outputs[2], p.inputs["Base Color"])
    elif q["tex"] >= 0 and q["side"] == 2:                                    # wings: skin that lets the fire shine through
        L(src, p.inputs["Emission Color"]); p.inputs["Emission Strength"].default_value = 0.42; last = N("MixShader", {0: 0.5, 1: last, 2: N("BsdfTranslucent", {0: src}).outputs[0]}).outputs[0]
    elif q["tex"] >= 0:                                                       # scales stand out and catch the light
        L(N("Bump", {"Strength": 0.75, "Distance": 0.09, "Height": N("RGBToBW", {0: im.outputs[0]}).outputs[0]}).outputs[0], p.inputs["Normal"]); p.inputs["Roughness"].default_value = 0.3
    elif q["emit"]: p.inputs["Emission Color"].default_value = (*q["emitCol"], 1); p.inputs["Emission Strength"].default_value = min(q["emit"], 1.5)
    if q["tex"] < 0 and 0.65 < q["rough"] < 0.75: L(N("Bump", {"Strength": 0.8, "Distance": 0.12, "Height": N("TexNoise", {"Vector": pos, "Scale": 3.0, "Detail": 7.0}).outputs[0]}).outputs[0], p.inputs["Normal"])
    x = M(N, "MULTIPLY", M(N, "SUBTRACT", 1.0, M(N, "EXPONENT", M(N, "DIVIDE", N("CameraData").outputs["View Distance"], -FAR))), 0.42)
    if big: last = N("MixShader", {0: x, 1: last, 2: N("Emission", {0: rgb("#8e3430"), 1: 0.8}).outputs[0]}).outputs[0]
    L(last, out.inputs[0]); return m
mats = [material(q, k) for k, q in enumerate(S["mats"])]; vt = np.dtype([("p", "<f4", 3), ("n", "<f4", 3), ("uv", "<f4", 2)]); meshes = {}
def mesh(g, m):
    if (g, m) in meshes: return meshes[g, m]
    off, nv, ni = S["geos"][g]; v = np.frombuffer(raw, vt, nv, off); i = np.frombuffer(raw, "<u4", ni, off + nv * 32).reshape(-1, 3); me = bpy.data.meshes.new(f"g{g}"); me.from_pydata(v["p"].tolist(), [], i.tolist()); uv = me.uv_layers.new(); li = np.empty(len(me.loops), "i4"); me.loops.foreach_get("vertex_index", li); uv.data.foreach_set("uv", v["uv"][li].ravel())
    me.shade_smooth(); me.normals_split_custom_set_from_vertices(v["n"].tolist()); me.materials.append(mats[m]); meshes[g, m] = me; return me
for o in S["objs"]:
    q = S["mats"][o["m"]]
    if q["special"] in (2, 3) or q["blend"] in (1, 3) or (q["blend"] == 4 and q["special"] != 1): continue   # painted ground shadows, flat flames, puffs: made anew here
    W = mat4(o["M"])
    for I in o.get("inst", [None]):
        ob = bpy.data.objects.new("o", mesh(o["g"], o["m"])); ob.matrix_world = W if I is None else W @ Matrix([I[r::4] for r in range(4)]); col.objects.link(ob); pen = q["unlit"] and q["side"] == 1
        if pen or q["emit"] >= 2: ob.visible_shadow = False
        if pen: ob.visible_diffuse = ob.visible_glossy = False

# ================================================================ the breath: a real cloud of fire
nrm = lambda v: v / np.linalg.norm(v); H, SZ = np.array([0.15, 11.25, -3.05]), 1.28; f = nrm(np.array([0.42, -0.58, 0.72])); r = nrm(np.cross(f, [0, 1, 0])); u = np.cross(r, f)
MO, br, hit = H + (f * 1.4 - u * 0.33) * SZ, nrm(f - u * 0.26), np.array([2.7, 0.15, 1.6]); t = np.linspace(0, 1, 90)[:, None]; q = MO + br * 4.6; PA = (MO * (1 - t) + q * t) * (1 - t) + (q * (1 - t) + hit * t) * t
b = lambda p: np.stack([p[..., 0], -p[..., 2], p[..., 1]], -1); PA, HI = b(PA), b(hit); t = t[:, 0]; RA = 0.13 + 0.95 * t ** 1.05
VX = float(opt("--voxel", "0.05")); lo, hi = np.array([-0.6, -4.6, -0.3]), np.array([5.8, 3.4, 11.4]); n = np.ceil((hi - lo) / VX).astype(int); g = [lo[k] + (np.arange(n[k]) + 0.5) * VX for k in range(3)]
LA = RN.random((64, 64, 64)).astype("f4")
def vn(x, y, z):
    i, j, k = (np.floor(a).astype("i4") for a in (x, y, z)); a, c, e = x - i, y - j, z - k; a, c, e = (w * w * (3 - 2 * w) for w in (a, c, e)); G = lambda p, q, s: LA[(i + p) & 63, (j + q) & 63, (k + s) & 63]; X = lambda q, s: G(0, q, s) * (1 - a) + G(1, q, s) * a
    return (X(0, 0) * (1 - c) + X(1, 0) * c) * (1 - e) + (X(0, 1) * (1 - c) + X(1, 1) * c) * e
fbm = lambda x, y, z, o=5: sum(0.5 ** k * vn(x * 2.05 ** k + 7 * k, y * 2.05 ** k + 3 * k, z * 2.05 ** k + 5 * k) for k in range(o)) / sum(0.5 ** k for k in range(o))
X, Y, Z = (a.astype("f4") for a in np.meshgrid(*g, indexing="ij")); best = np.full(X.shape, 9e9, "f4"); T_ = np.zeros(X.shape, "f4"); DI = np.zeros(X.shape, "f4")
for k in range(90): d = np.sqrt((X - PA[k, 0]) ** 2 + (Y - PA[k, 1]) ** 2 + (Z - PA[k, 2]) ** 2); w = d / RA[k]; s = w < best; best[s] = w[s]; T_[s] = t[k]; DI[s] = d[s]
near = best < 2.2; pool = np.sqrt(((X - HI[0]) / 2.3) ** 2 + ((Y - HI[1]) / 2.0) ** 2 + (np.maximum(Z, 0) / 1.5) ** 2); near |= pool < 1.8; w_ = np.nonzero(near); x, y, z = X[w_], Y[w_], Z[w_]; bb, tt = best[w_], T_[w_]
fr = 2.1 / (0.35 + tt); sw = fbm(x * 0.9, y * 0.9, z * 0.9, 3) - 0.5; no = fbm(x * fr * 0.62 + 2.5 * sw, y * fr * 0.62, (z * 0.62) * fr + 2.5 * sw) - 0.5; po = fbm(x * 1.5 + 2 * sw, y * 1.5, z * 0.95) - 0.5
heat = np.maximum(1 - bb - 1.9 * no, (1 - pool[w_]) * 0.95 - 1.9 * po); den = np.zeros(X.shape, "f4"); tem = den.copy(); den[w_] = np.clip(heat / 0.12, 0, 1) * np.clip((z + 0.05) / 0.1, 0, 1); tem[w_] = np.clip(heat, 0, 1.2)
vd = os.path.join(os.path.dirname(OUT), "api.vdb"); gs = []
for name, a in (("density", den), ("temperature", tem)): v = openvdb.FloatGrid(); v.copyFromArray(a, tolerance=1e-3); v.name = name; v.gridClass = openvdb.GridClass.FOG_VOLUME; tr = openvdb.createLinearTransform(VX); tr.postTranslate(tuple(lo + VX / 2)); v.transform = tr; gs.append(v)
openvdb.write(vd, grids=gs); vo = bpy.data.volumes.new("api"); vo.filepath = vd; vo.grids.load(); fm, N = paint("api"); i = N("VolumeInfo"); at = N("Attribute", attribute_name="temperature").outputs["Fac"]
co_ = ramp(N, at, [(0, "#c01004"), (0.1, "#ee3404"), (0.25, "#ff6a08"), (0.5, "#ffa31c"), (0.85, "#ffd65a")]); st = M(N, "MULTIPLY_ADD", M(N, "POWER", at, 1.35), 42.0, 0.9)
fm.node_tree.links.new(N("VolumePrincipled", {"Color": rgb("#201010"), "Density": M(N, "MULTIPLY", i.outputs["Density"], M(N, "MULTIPLY_ADD", at, 9.0, 1.6)), "Emission Color": co_, "Emission Strength": M(N, "MULTIPLY", st, M(N, "MULTIPLY", i.outputs["Density"], float(opt("--api", "1")))), "Blackbody Intensity": 0.0}).outputs[0], N("OutputMaterial").inputs["Volume"]); vo.materials.append(fm); ob = bpy.data.objects.new("api", vo); ob.visible_shadow = False; col.objects.link(ob)

# ================================================================ camera, plumes
cam = bpy.data.cameras.new("cam"); co = bpy.data.objects.new("cam", cam); col.objects.link(co); sc.camera = co; f_, u_ = V(S["camera"]["dir"]), V(S["camera"]["up"]); r_ = f_.cross(u_).normalized(); Q = Matrix((r_, u_, -f_)).transposed().to_4x4(); Q.translation = V(S["camera"]["pos"]); co.matrix_world = Q; cam.sensor_fit = "VERTICAL"; cam.angle_y = math.radians(S["camera"]["fov"]); cam.clip_start, cam.clip_end = 0.1, 1500
sm, N = paint("asap"); uv = N("TexCoord").outputs["UV"]; di = N("VectorMath", {0: uv, 1: (0.5, 0.5, 0)}, operation="DISTANCE").outputs[1]; ps = N("NewGeometry").outputs[0]; n1 = N("TexNoise", {"Vector": ps, "Scale": 0.09, "Detail": 7.0, "Roughness": 0.6}).outputs[0]
al = M(N, "MULTIPLY", R(N, M(N, "ADD", di, M(N, "MULTIPLY", M(N, "SUBTRACT", n1, 0.5), 0.55)), 0.44, 0.2), 0.8); cl = N("Mix", {0: R(N, N("SeparateXYZ", {0: ps}).outputs[2], 250.0, 135.0), 6: ramp(N, n1, [(0.35, "#140c1c"), (0.7, "#4a2c3c")]), 7: ramp(N, n1, [(0.35, "#3a141c"), (0.7, "#e0582c")])}, data_type="RGBA").outputs[2]; N("OutputMaterial", {0: N("MixShader", {0: al, 1: N("BsdfTransparent").outputs[0], 2: N("Emission", {0: cl, 1: 0.8}).outputs[0]}).outputs[0]}); sm.surface_render_method = "BLENDED"
AX = [np.array(r_), np.array(u_)]
for cx, cy, top, wide in ((-50, 165, 136, 9), (74, 225, 158, 12)):
    for k in range(34): h = k / 33; e = wide * (0.8 + 2.6 * h) * RN.uniform(0.8, 1.2); p = np.array([cx + 34 * h ** 1.4 + RN.normal() * wide * (0.25 + 0.5 * h), cy - 0.05 * k, top + 130 * h]); c4 = [p - AX[0] * e - AX[1] * e, p + AX[0] * e - AX[1] * e, p + AX[0] * e + AX[1] * e, p - AX[0] * e + AX[1] * e]; me = bpy.data.meshes.new("asap"); me.from_pydata([tuple(c) for c in c4], [], [(0, 1, 2, 3)]); me.uv_layers.new().data.foreach_set("uv", [0, 0, 1, 0, 1, 1, 0, 1]); me.materials.append(sm); ob = bpy.data.objects.new("asap", me); ob.visible_shadow = False; col.objects.link(ob)

# ================================================================ lights and sky
def point(p, c, e, size, reach=None): d = bpy.data.lights.new("lamp", "POINT"); d.color = rgb(c)[:3]; d.energy = e; d.shadow_soft_size = size; ob = bpy.data.objects.new("lamp", d); ob.location = p; col.objects.link(ob)
FI = float(opt("--lamp", "0.5"))
for k, e in ((8, 500), (40, 1300), (62, 1600), (80, 1500)): point(PA[k], "#ff8a3a", e * FI, 0.5)
point(HI + [0, 0, 1.6], "#ff8a3a", 2200 * FI, 0.9)
for p, e in (((-9, 14, -3.5), 5000), ((10, 15, -3.5), 5000), ((0, 26, -4), 9000)): point(p, "#ff4a14", e * FI, 3)
def sun(frm, c, e, soft): d = bpy.data.lights.new("sun", "SUN"); d.color = rgb(c)[:3]; d.energy = e; d.angle = soft; ob = bpy.data.objects.new("sun", d); ob.rotation_euler = Vector(frm).to_track_quat("Z", "Y").to_euler(); col.objects.link(ob)
sun((0.55, -0.62, 0.5), "#ffb27a", 1.7, 0.15); sun((-0.8, 0.45, 0.4), "#ff5a30", 2.0, 0.2); sun((-0.4, -0.8, 0.6), "#7a78e0", 0.3, 0.5)
w = bpy.data.worlds.new("sky"); sc.world = w; w.use_nodes = True; w.node_tree.nodes.clear(); N = nodes(w.node_tree); g = N("TexCoord").outputs["Generated"]; z = N("SeparateXYZ", {0: g}).outputs[2]; cl = N("TexNoise", {"Vector": N("Mapping", {"Vector": g, "Scale": (1, 1, 2.8)}).outputs[0], "Scale": 2.3, "Detail": 8.0, "Distortion": 0.5}).outputs[0]
sky = ramp(N, z, [(0, "#ffa04a"), (0.18, "#e8622e"), (0.4, "#94304a"), (0.62, "#4a1f52"), (0.9, "#231238")]); cd = ramp(N, cl, [(0.42, "#1c0e24"), (0.56, "#5a2038"), (0.66, "#c04a30")]); sky = N("Mix", {0: M(N, "MULTIPLY", R(N, cl, 0.4, 0.62), R(N, z, 0.12, 0.4, 0.15, 0.85)), 6: sky, 7: cd}, data_type="RGBA").outputs[2]
N("OutputWorld", {0: N("MixShader", {0: N("LightPath").outputs["Is Diffuse Ray"], 1: N("Background", {0: sky, 1: 0.85}).outputs[0], 2: N("Background", {0: rgb("#6a4a9a"), 1: 0.22}).outputs[0]}).outputs[0]})

# ================================================================ render
rx, ry = map(int, opt("--res", "540x960").split("x")); rd = sc.render; rd.resolution_x, rd.resolution_y, rd.resolution_percentage = rx, ry, 100; rd.filepath = OUT; rd.image_settings.file_format = "PNG"; sc.view_settings.view_transform = "Standard"; sc.view_settings.look = "High Contrast"; sc.view_settings.exposure = float(opt("--expo", "0.2"))
rd.engine = "BLENDER_EEVEE"; ev = sc.eevee; ev.taa_render_samples = int(opt("--spp", "32")); ev.use_raytracing = True; ev.use_shadows = True; ev.shadow_pool_size = "1024"; ev.volumetric_tile_size = opt("--tile", "2"); ev.volumetric_samples = 160; ev.volumetric_sample_distribution = 0.0; ev.use_volume_custom_range = True; ev.volumetric_start, ev.volumetric_end = 9.0, 22.0; ev.volumetric_light_clamp = 0; ev.use_volumetric_shadows = False
ng = bpy.data.node_groups.new("finish", "CompositorNodeTree"); ng.interface.new_socket("Image", in_out="OUTPUT", socket_type="NodeSocketColor"); sc.compositing_node_group = ng
rl = ng.nodes.new("CompositorNodeRLayers"); gl = ng.nodes.new("CompositorNodeGlare"); go = ng.nodes.new("NodeGroupOutput"); gl.inputs["Type"].default_value = "Bloom"; gl.inputs["Threshold"].default_value = 1.1; gl.inputs["Strength"].default_value = 0.55; gl.inputs["Size"].default_value = 0.6; ng.links.new(rl.outputs[0], gl.inputs["Image"]); ng.links.new(gl.outputs[0], go.inputs[0])
if "--save" in A: bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(opt("--save", "")))
t1 = time.time(); bpy.ops.render.render(write_still=True); print(f"RESULT {rx}x{ry}: set up {t1 - T0:.1f} s, render {time.time() - t1:.1f} s", flush=True)
