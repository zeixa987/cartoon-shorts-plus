"""One picture of a film, drawn by Blender (EEVEE) in place of the engine. short.py blender calls it.
blender -b --factory-startup -P render.py -- <data> <out.png> [--res 540x960] [--spp 32] [--expo 0] [--look "High Contrast"] [--save scene.blend]
The shapes, colours, camera, lamps, fire, smoke and explosions come from the film. Patterns that the engine paints by formula (brick, asphalt) turn plain here; change material() for a film that needs more."""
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
def material(q, k):
    m, N = paint(f"m{k}"); L = m.node_tree.links.new; out = N("OutputMaterial"); c = (*q["col"], 1); src = alpha = None
    if q["unlit"] and q["side"] == 1:                                         # pen line: seen from inside only
        L(N("MixShader", {0: N("NewGeometry").outputs["Backfacing"], 1: N("BsdfTransparent").outputs[0], 2: N("Emission", {0: c}).outputs[0]}).outputs[0], out.inputs[0]); return m
    if q["tex"] >= 0: im = N("TexImage", image=image(q["tex"])); src = N("Mix", {0: 1.0, 6: im.outputs[0], 7: c}, data_type="RGBA", blend_type="MULTIPLY").outputs[2]; alpha = M(N, "MULTIPLY", im.outputs[1], q["opacity"])
    if q["special"] == 1:                                                     # drawn people keep part of their own light, lamps and shadows play over them
        d = N("AddShader", {0: N("BsdfDiffuse", {0: src}).outputs[0], 1: N("Emission", {0: src, 1: 0.4}).outputs[0]}).outputs[0]
        L(N("MixShader", {0: im.outputs[1], 1: N("BsdfTransparent").outputs[0], 2: d}).outputs[0], out.inputs[0]); return m
    if q["unlit"]: last = N("Emission", {0: src or c, 1: max(1.0, q["emit"])}).outputs[0]
    else:
        p = N("BsdfPrincipled", {"Base Color": src or c, "Metallic": q["metal"], "Roughness": q["rough"], "Specular IOR Level": 0.4}); last = p.outputs[0]
        if q["emit"]:
            if src: L(src, p.inputs["Emission Color"])
            else: p.inputs["Emission Color"].default_value = (*q["emitCol"], 1)
            p.inputs["Emission Strength"].default_value = min(q["emit"], 3)
        if q["pat"] and q["tex"] < 0: L(N("Bump", {"Strength": 0.35, "Distance": 0.03, "Height": N("TexNoise", {"Vector": N("NewGeometry").outputs[0], "Scale": 6.0, "Detail": 6.0}).outputs[0]}).outputs[0], p.inputs["Normal"])
    if q["blend"] or q["opacity"] < 1: last = N("MixShader", {0: alpha if alpha is not None else q["opacity"], 1: N("BsdfTransparent").outputs[0], 2: last}).outputs[0]; m.surface_render_method = "BLENDED"
    L(last, out.inputs[0]); return m
mats = [material(q, k) for k, q in enumerate(S["mats"])]; vt = np.dtype([("p", "<f4", 3), ("n", "<f4", 3), ("uv", "<f4", 2)]); meshes = {}
def mesh(g, m):
    if (g, m) in meshes: return meshes[g, m]
    off, nv, ni = S["geos"][g]; v = np.frombuffer(raw, vt, nv, off); i = np.frombuffer(raw, "<u4", ni, off + nv * 32).reshape(-1, 3); me = bpy.data.meshes.new(f"g{g}"); me.from_pydata(v["p"].tolist(), [], i.tolist()); uv = me.uv_layers.new(); li = np.empty(len(me.loops), "i4"); me.loops.foreach_get("vertex_index", li); uv.data.foreach_set("uv", v["uv"][li].ravel())
    me.shade_smooth(); me.normals_split_custom_set_from_vertices(v["n"].tolist()); me.materials.append(mats[m]); meshes[g, m] = me; return me
for o in S["objs"]:
    q = S["mats"][o["m"]]
    if q["special"] in (2, 3) or q["blend"] == 3: continue                                       # painted ground shadows: Blender throws real ones
    W = mat4(o["M"])
    for I in o.get("inst", [None]):
        ob = bpy.data.objects.new("o", mesh(o["g"], o["m"])); ob.matrix_world = W if I is None else W @ Matrix([I[r::4] for r in range(4)]); col.objects.link(ob); pen = q["unlit"] and q["side"] == 1
        if pen or q["emit"] >= 2 or not o["cast"]: ob.visible_shadow = False
        if pen: ob.visible_diffuse = ob.visible_glossy = False

# ================================================================ fire, smoke, explosions: real clouds, made like the ones of the engine
b3 = lambda a: np.array([a[0], -a[2], a[1]], float); eye = b3(S["camera"]["pos"]); reach = []
LA = RN.random((64, 64, 64)).astype("f4")
def vn(x, y, z):
    i, j, k = (np.floor(a).astype("i4") for a in (x, y, z)); a, c, e = x - i, y - j, z - k; a, c, e = (w * w * (3 - 2 * w) for w in (a, c, e)); G = lambda p, q, s: LA[(i + p) & 63, (j + q) & 63, (k + s) & 63]; X = lambda q, s: G(0, q, s) * (1 - a) + G(1, q, s) * a
    return (X(0, 0) * (1 - c) + X(1, 0) * c) * (1 - e) + (X(0, 1) * (1 - c) + X(1, 1) * c) * e
fbm = lambda x, y, z, o=5: sum(0.5 ** k * vn(x * 2.05 ** k + 7 * k, y * 2.05 ** k + 3 * k, z * 2.05 ** k + 5 * k) for k in range(o)) / sum(0.5 ** k for k in range(o))
def cloud(q, k):
    kind, now = q["kind"], S["time"] - q["start"]
    if now <= 0 or (kind == "blast" and now > q["life"]): return
    a, v, e = b3(q["from"]), b3(q["via"]), b3(q["to"]); t = np.linspace(0, 1, 60)[:, None]; P = (a * (1 - t) + v * t) * (1 - t) + (v * (1 - t) + e * t) * t; t = t[:, 0]; R = q["r0"] + (q["r1"] - q["r0"]) * t ** 1.05
    if kind == "blast": rad = q["size"] * (1 - 0.94 * math.exp(-6.5 * now)) * (1 + 0.1 * now); mid = a + [0, 0, rad * (0.25 + 0.22 * now)]; lo, hi = mid - 1.9 * rad, mid + 1.9 * rad; sc_ = q["size"] / 2.2
    else:
        lo, hi = (P - 2 * R[:, None]).min(0), (P + 2 * R[:, None]).max(0); sc_ = max(q["r0"], q["r1"]) / 0.98
        if q["pool"] > 0: lo = np.minimum(lo, e - np.array([1.8 * q["pool"], 1.8 * q["pool"], 0.3])); hi = np.maximum(hi, e + np.array([1.8 * q["pool"], 1.8 * q["pool"], 1.8 * q["high"]]))
    vx = max(0.05 * sc_, (np.prod(hi - lo) / float(opt("--cells", "9e6"))) ** (1 / 3)); n = np.maximum(4, np.ceil((hi - lo) / vx)).astype(int); g = [lo[j] + (np.arange(n[j]) + 0.5) * vx for j in range(3)]; X, Y, Z = (w.astype("f4") for w in np.meshgrid(*g, indexing="ij")); den = np.zeros(X.shape, "f4"); tem = den.copy(); sd = q["seed"] * 5.3
    if kind == "blast":
        d = np.sqrt((X - mid[0]) ** 2 + (Y - mid[1]) ** 2 + (Z - mid[2]) ** 2) / rad; w = np.nonzero(d < 1.9); x, y, z = ((A_[w] - m) / rad * 2.2 + sd for A_, m in ((X, mid[0]), (Y, mid[1]), (Z, mid[2]))); z = z - now * 0.45; no = 1.7 * (fbm(x, y, z) - 0.5); h = 1 - d[w] - 2 * no - 2.6 * max(now / q["life"] - 0.35, 0)
        tem[w] = np.clip((h * 1.5 + 0.1 - 0.9 * no) * math.exp(-1.9 * now) * (1 + 1.4 * math.exp(-9 * now)) - 0.1 * min(1, max(0, (now - 0.2) / 0.8)), 0, 1.2); den[w] = np.clip(h / 0.12, 0, 1) * (1 - np.clip((now / q["life"] - 0.55) / 0.45, 0, 1))
    else:
        best = np.full(X.shape, 9e9, "f4"); T_ = np.zeros(X.shape, "f4")
        for j in range(60): w = np.sqrt((X - P[j, 0]) ** 2 + (Y - P[j, 1]) ** 2 + (Z - P[j, 2]) ** 2) / R[j]; s = w < best; best[s] = w[s]; T_[s] = t[j]
        near = best < 2.2; pool = np.full(X.shape, 9.0, "f4")
        if q["pool"] > 0: pool = np.sqrt(((X - e[0]) / q["pool"]) ** 2 + ((Y - e[1]) / (0.85 * q["pool"])) ** 2 + (np.maximum(Z - e[2], 0) / q["high"]) ** 2); near |= pool < 1.8
        w = np.nonzero(near); x, y, z = X[w] / sc_ + sd, Y[w] / sc_ + sd, Z[w] / sc_ + sd - now * 1.5; tt = T_[w]; fr = 1.3 / (0.35 + tt) if kind == "fire" else 1.1; sw = fbm(x * 0.9, y * 0.9, z * 0.9, 3) - 0.5; no = fbm(x * fr + 2.5 * sw, y * fr, z * fr + 2.5 * sw) - 0.5; h = 1 - best[w] - 1.9 * no
        if q["pool"] > 0: h = np.maximum(h, (1 - pool[w]) * 0.95 - 1.9 * (fbm(x * 1.5 + 2 * sw, y * 1.5, z * 0.95) - 0.5))
        den[w] = np.clip(h / 0.12, 0, 1) * (1 if kind == "fire" else (1 - np.clip((tt - 0.45) / 0.55, 0, 1)) ** 1.5); tem[w] = np.clip(h, 0, 1.2) if kind == "fire" else (np.clip(1 - tt * 2.6, 0, 1) ** 1.7 * 0.12 if q["glow"] else 0)
    vd = os.path.join(D, f"cloud{k}.vdb"); gs = []
    for name, arr in (("density", den), ("temperature", tem)): f = openvdb.FloatGrid(); f.copyFromArray(arr, tolerance=1e-3); f.name = name; f.gridClass = openvdb.GridClass.FOG_VOLUME; tr = openvdb.createLinearTransform(vx); tr.postTranslate(tuple(float(w) for w in lo + vx / 2)); f.transform = tr; gs.append(f)
    openvdb.write(vd, grids=gs); vo = bpy.data.volumes.new(f"cloud{k}"); vo.filepath = vd; vo.grids.load(); fm, N = paint(f"cloud{k}"); i = N("VolumeInfo"); at = N("Attribute", attribute_name="temperature").outputs["Fac"]; ds = i.outputs["Density"]
    co_ = ramp(N, at, [(0, "#c01004"), (0.1, "#ee3404"), (0.25, "#ff6a08"), (0.5, "#ffa31c"), (0.85, "#ffd65a")]); st = M(N, "MULTIPLY", M(N, "MULTIPLY_ADD", M(N, "POWER", at, 1.35), 42.0, 0.9 if kind == "fire" else 0.0), 1.0 / sc_)
    fm.node_tree.links.new(N("VolumePrincipled", {"Color": rgb("#201010" if kind == "fire" else q["col"]), "Density": M(N, "MULTIPLY", ds, M(N, "MULTIPLY_ADD", at, 9.0 / sc_, (1.6 if kind == "fire" else 5.0) / sc_)), "Emission Color": co_, "Emission Strength": M(N, "MULTIPLY", st, ds), "Blackbody Intensity": 0.0}).outputs[0], N("OutputMaterial").inputs["Volume"]); vo.materials.append(fm); ob = bpy.data.objects.new("cloud", vo); ob.visible_shadow = kind != "fire"; col.objects.link(ob)
    c = (lo + hi) / 2; r_ = np.linalg.norm(hi - lo) / 2; dist = np.linalg.norm(c - eye); reach.append((max(0.1, dist - r_), dist + r_))
for k, q in enumerate(S["volumes"]): cloud(q, k)

# ================================================================ camera, lights, sky
cam = bpy.data.cameras.new("cam"); co = bpy.data.objects.new("cam", cam); col.objects.link(co); sc.camera = co; f_, u_ = V(S["camera"]["dir"]), V(S["camera"]["up"]); r_ = f_.cross(u_).normalized(); Q = Matrix((r_, u_, -f_)).transposed().to_4x4(); Q.translation = V(S["camera"]["pos"]); co.matrix_world = Q; cam.sensor_fit = "VERTICAL"; cam.angle_y = math.radians(S["camera"]["fov"]); cam.clip_start, cam.clip_end = 0.1, 1500
for q in S["lamps"]:
    if q["k"] > 0.01: d = bpy.data.lights.new("lamp", "POINT"); d.color = q["col"]; d.energy = 40 * q["k"] * float(opt("--lamp", "1")); d.shadow_soft_size = 0.35; ob = bpy.data.objects.new("lamp", d); ob.location = b3(q["at"]); col.objects.link(ob)
top = max(S["sun"]) or 1; d = bpy.data.lights.new("sun", "SUN"); d.color = [c / top for c in S["sun"]]; d.energy = 1.6 * top; d.angle = 0.03; ob = bpy.data.objects.new("sun", d); ob.rotation_euler = V(S["sunDir"]).to_track_quat("Z", "Y").to_euler(); col.objects.link(ob)
w = bpy.data.worlds.new("sky"); sc.world = w; w.use_nodes = True; w.node_tree.nodes.clear(); N = nodes(w.node_tree); g = N("TexCoord").outputs["Generated"]; z = N("SeparateXYZ", {0: g}).outputs[2]; r = N("ValToRGB", {0: z}); e = r.color_ramp.elements; e[0].position, e[0].color = 0.0, (*S["sky"][2], 1); e[1].position, e[1].color = 0.75, (*S["sky"][0], 1); q = e.new(0.3); q.color = (*S["sky"][1], 1)
N("OutputWorld", {0: N("MixShader", {0: N("LightPath").outputs["Is Diffuse Ray"], 1: N("Background", {0: r.outputs[0], 1: 1.0}).outputs[0], 2: N("Background", {0: (*S["amb"], 1), 1: 0.6}).outputs[0]}).outputs[0]})

# ================================================================ render
rx, ry = map(int, opt("--res", "540x960").split("x")); rd = sc.render; rd.resolution_x, rd.resolution_y, rd.resolution_percentage = rx, ry, 100; rd.filepath = OUT; rd.image_settings.file_format = "PNG"; sc.view_settings.view_transform = "Standard"; sc.view_settings.look = opt("--look", "Medium High Contrast"); sc.view_settings.exposure = float(opt("--expo", "0"))
rd.engine = "BLENDER_EEVEE"; ev = sc.eevee; ev.taa_render_samples = int(opt("--spp", "32")); ev.use_raytracing = True; ev.use_shadows = True; ev.shadow_pool_size = "1024"
if reach: ev.volumetric_tile_size = "2"; ev.volumetric_samples = 160; ev.volumetric_sample_distribution = 0.0; ev.use_volume_custom_range = True; ev.volumetric_start, ev.volumetric_end = min(a for a, _ in reach), max(b for _, b in reach); ev.volumetric_light_clamp = 0; ev.use_volumetric_shadows = any(q["kind"] != "fire" for q in S["volumes"])
ng = bpy.data.node_groups.new("finish", "CompositorNodeTree"); ng.interface.new_socket("Image", in_out="OUTPUT", socket_type="NodeSocketColor"); sc.compositing_node_group = ng
rl = ng.nodes.new("CompositorNodeRLayers"); gl = ng.nodes.new("CompositorNodeGlare"); go = ng.nodes.new("NodeGroupOutput"); gl.inputs["Type"].default_value = "Bloom"; gl.inputs["Threshold"].default_value = 1.1; gl.inputs["Strength"].default_value = 0.55; gl.inputs["Size"].default_value = 0.6; ng.links.new(rl.outputs[0], gl.inputs["Image"]); ng.links.new(gl.outputs[0], go.inputs[0])
if "--save" in A: bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(opt("--save", "")))
t1 = time.time(); bpy.ops.render.render(write_still=True); print(f"RESULT {OUT} {rx}x{ry}: preparation {t1 - T0:.0f} s, picture {time.time() - t1:.0f} s", flush=True)
