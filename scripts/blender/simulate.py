"""Lets Blender work out a movement that the engine cannot (water, cloth, sea) and writes it as a .shape file for BakedShape.
blender -b --factory-startup -P simulate.py -- <pour|splash|flag|cape|sea|object> <out.shape> [--seconds 3] [--detail 64] [--size 2] [--blend file.blend --object name]"""
import bpy, math, os, struct, sys, tempfile, time
import numpy as np
A = sys.argv[sys.argv.index("--") + 1:]
def opt(n, d): return A[A.index(n) + 1] if n in A else d
KIND, OUT, FPS = A[0], os.path.abspath(A[1]), 30
SEC, DET, SIZE = float(opt("--seconds", "3")), int(opt("--detail", "64")), float(opt("--size", "2")); FR = max(1, round(SEC * FPS)); T0 = time.time()
if KIND == "object": bpy.ops.wm.open_mainfile(filepath=os.path.abspath(opt("--blend", "")))
else: bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene; sc.render.fps = FPS; sc.frame_start, sc.frame_end = 1, FR
def cube(name, at, size):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at); o = bpy.context.object; o.name = name; o.scale = size; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True); return o
def active(o): bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o
first = 1; smooth = True
if KIND in ("pour", "splash"):                                                # water in a box SIZE wide and high; the floor of the box is y = 0 in the film
    D = cube("domain", (0, 0, SIZE / 2), (SIZE, SIZE, SIZE)); m = D.modifiers.new("f", "FLUID"); m.fluid_type = "DOMAIN"; d = m.domain_settings
    d.domain_type = "LIQUID"; d.resolution_max = DET; d.use_mesh = True; d.mesh_scale = 1; d.cache_type = "ALL"; d.cache_frame_start, d.cache_frame_end = 1, FR; d.cache_directory = tempfile.mkdtemp(prefix="fluid_"); d.use_adaptive_domain = False
    if KIND == "pour": bpy.ops.mesh.primitive_uv_sphere_add(radius=SIZE * 0.07, location=(0, 0, SIZE * 0.84))
    else: bpy.ops.mesh.primitive_uv_sphere_add(radius=SIZE * 0.2, location=(0, 0, SIZE * 0.6))
    s = bpy.context.object; m = s.modifiers.new("f", "FLUID"); m.fluid_type = "FLOW"; q = m.flow_settings; q.flow_type = "LIQUID"; q.flow_behavior = "INFLOW" if KIND == "pour" else "GEOMETRY"
    if KIND == "pour": q.use_initial_velocity = True; q.velocity_coord = (0, 0, -SIZE)
    active(D); r = bpy.ops.fluid.bake_all(); print("bake", r, flush=True); target = D
elif KIND in ("flag", "cape"):                                                # flag: pole at x = 0, 1.5 x SIZE wide. cape: hangs from its upper edge, SIZE high
    W, H = (SIZE * 1.5, SIZE) if KIND == "flag" else (SIZE * 0.7, SIZE); n = max(8, DET // 2); k = max(8, round(n * H / W)); me = bpy.data.meshes.new("cloth")
    P = [(W * i / n - (0 if KIND == "flag" else W / 2), 0.01 * math.sin(i * 0.9 + j * 0.4), H * j / k) for j in range(k + 1) for i in range(n + 1)]; me.from_pydata(P, [], [(j * (n + 1) + i, j * (n + 1) + i + 1, (j + 1) * (n + 1) + i + 1, (j + 1) * (n + 1) + i) for j in range(k) for i in range(n)])
    uv = me.uv_layers.new(); [setattr(uv.data[l.index], "uv", ((l.vertex_index % (n + 1)) / n, (l.vertex_index // (n + 1)) / k)) for l in me.loops]
    o = bpy.data.objects.new("cloth", me); sc.collection.objects.link(o); g = o.vertex_groups.new(name="pin"); g.add([j * (n + 1) for j in range(k + 1)] if KIND == "flag" else [k * (n + 1) + i for i in range(n + 1)], 1.0, "REPLACE")
    m = o.modifiers.new("c", "CLOTH"); m.settings.vertex_group_mass = "pin"; m.settings.quality = 8; m.settings.mass = 0.15; m.settings.air_damping = 1; m.settings.tension_stiffness = m.settings.compression_stiffness = 15; m.settings.bending_stiffness = 0.05; m.collision_settings.use_self_collision = True; m.collision_settings.self_distance_min = 0.01
    bpy.ops.object.effector_add(type="WIND"); e = bpy.context.object; m.settings.effector_weights.gravity = 0.25 if KIND == "flag" else 0.8; e.field.strength = 1800 if KIND == "flag" else 350; e.field.noise = 4; e.field.flow = 0.6; e.rotation_euler = (0, math.pi / 2, 0.25) if KIND == "flag" else (math.pi / 2 - 0.2, 0, 0)
    first = 46; m.point_cache.frame_start, m.point_cache.frame_end = 1, FR + first; sc.frame_end = FR + first; target = o   # it has been blowing for 1.5 s when the film starts
elif KIND == "sea":                                                           # SIZE metres square, fits onto itself on all sides (put copies next to each other)
    me = bpy.data.meshes.new("sea"); o = bpy.data.objects.new("sea", me); sc.collection.objects.link(o); m = o.modifiers.new("O", "OCEAN"); r = max(4, DET // 8)
    for a, v in dict(geometry_mode="GENERATE", resolution=r, viewport_resolution=r, spatial_size=max(1, round(SIZE)), wave_scale=float(opt("--waves", "1.5")), choppiness=1.1, wind_velocity=14, wave_alignment=0.3, random_seed=4).items(): setattr(m, a, v)
    target = o
else:
    target = bpy.data.objects.get(opt("--object", "")) or sys.exit("object: --blend file.blend --object name, there is no such object"); first = sc.frame_start
frames = []
for k in range(first if KIND not in ("pour", "splash", "sea") else 1, (first if KIND not in ("pour", "splash", "sea") else 1) + FR) if KIND not in ("flag", "cape") else range(1, FR + first):
    if KIND == "sea": target.modifiers[0].time = 1 + (k - 1) / FPS
    sc.frame_set(k)
    if KIND in ("flag", "cape") and k < first: continue
    ev = target.evaluated_get(bpy.context.evaluated_depsgraph_get()); me = ev.to_mesh(); me.calc_loop_triangles(); nl, nt = len(me.loops), len(me.loop_triangles)
    if not nt or (KIND in ("pour", "splash") and len(me.vertices) == 8): frames.append((np.empty((0, 8), "<f4"), np.empty(0, "<u4"))); ev.to_mesh_clear(); continue
    co = np.empty(len(me.vertices) * 3, "f4"); me.vertices.foreach_get("co", co); co = co.reshape(-1, 3); no = np.empty(len(me.vertices) * 3, "f4"); me.vertices.foreach_get("normal", no); no = no.reshape(-1, 3); lv = np.empty(nl, "i4"); me.loops.foreach_get("vertex_index", lv); tr = np.empty(nt * 3, "i4"); me.loop_triangles.foreach_get("loops", tr)
    M = np.array(ev.matrix_world); co = co @ M[:3, :3].T + M[:3, 3]; no = no @ np.linalg.inv(M[:3, :3]); no /= np.maximum(np.linalg.norm(no, axis=1, keepdims=True), 1e-9); uv = np.zeros((len(co), 2), "f4")
    if me.uv_layers.active: u = np.empty(nl * 2, "f4"); me.uv_layers.active.data.foreach_get("uv", u); uv[lv] = u.reshape(-1, 2)
    turn = lambda a: np.stack([a[:, 0], a[:, 2], -a[:, 1]], 1); frames.append((np.concatenate([turn(co), turn(no), uv], 1).astype("<f4"), lv[tr].astype("<u4"))); ev.to_mesh_clear()
if not any(len(i) for _, i in frames): sys.exit("Blender worked out nothing: the shape is empty in every picture")
with open(OUT, "wb") as f:
    f.write(b"SHP1" + struct.pack("<If", len(frames), FPS)); at = 12 + 8 * len(frames)
    for v, i in frames: f.write(struct.pack("<Q", at)); at += 8 + v.nbytes + i.nbytes
    for v, i in frames: f.write(struct.pack("<II", len(v), len(i)) + v.tobytes() + i.tobytes())
print(f"RESULT {OUT}: {len(frames)} pictures, up to {max(len(i) for _, i in frames) // 3} triangles, {os.path.getsize(OUT) / 1e6:.0f} MB, {time.time() - T0:.0f} s", flush=True)
