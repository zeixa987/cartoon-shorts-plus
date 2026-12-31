// All GPU programs.
#pragma once
namespace rk::glsl {
#define GLV "#version 410 core\n"
// ------------------------------------------------------------------ shared: noise and soft shadows
inline const char* COMMON = R"(
float h21(vec2 p){ p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
float vn(vec2 p){ vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float h31(vec3 p){ p = fract(p * vec3(0.1031, 0.1030, 0.0973) * 3.7); p += dot(p, p.yzx + 33.33); return fract((p.x + p.y) * p.z); }
float vn3(vec3 p){ vec3 i = floor(p), f = fract(p); f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0); vec2 e = vec2(0.0, 1.0); return mix(mix(mix(h31(i), h31(i + e.yxx), f.x), mix(h31(i + e.xyx), h31(i + e.yyx), f.x), f.y), mix(mix(h31(i + e.xxy), h31(i + e.yxy), f.x), mix(h31(i + e.xyy), h31(i + e.yyy), f.x), f.y), f.z); }
float fb(vec2 p){ return vn(p) * 0.5 + vn(p * 2.1 + 3.0) * 0.28 + vn(p * 4.3 + 7.0) * 0.15 + vn(p * 9.0) * 0.07; }
float ign(vec2 p){ return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
vec2 vogel(int i, float n, float phi){ float r = sqrt((float(i) + 0.5) / n), t = float(i) * 2.399963 + phi; return r * vec2(cos(t), sin(t)); }
vec3 toLin(vec3 c){ return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
)";
inline const char* SHADOW = R"(
uniform sampler2D shMap[2]; uniform mat4 shMat[2]; uniform vec4 shPar[2]; // x: penumbra (uv per unit depth), y: 1 / map size, z: metres per texel, w: depth range
// share of the four nearest map cells that let the sun through, blended by position: no stair steps, no fraying
float lit4(sampler2D m, vec2 u, float z, float px){ vec2 g = u / px - 0.5, f = fract(g); vec4 d = textureGather(m, (floor(g) + 1.0) * px, 0), s = step(vec4(z), d); return mix(mix(s.w, s.z, f.x), mix(s.x, s.y, f.x), f.y); }
float shadowOne(sampler2D m, vec3 c, vec4 q, float phi){
  float px = q.y, search = max(q.x * 0.10, 3.0 * px), zb = 0.0, nb = 0.0; c.z -= 0.012 / q.w;
  for (int i = 0; i < 14; i++) { float d = textureLod(m, c.xy + vogel(i, 14.0, phi) * search, 0.0).r; if (d < c.z) { zb += d; nb += 1.0; } }
  if (nb < 0.5) return 1.0; zb /= nb; float r = clamp((c.z - zb) * q.x, 2.3 * px, search), s = 0.0;
  for (int i = 0; i < 26; i++) s += lit4(m, c.xy + vogel(i, 26.0, phi) * r, c.z, px);
  return s / 26.0; }
// contact-hardening: sharp where things touch, softer with distance. A crisp map round the action, a wide one for the street, blended at the border.
float sunShadow(vec3 wp, vec3 n){
  float phi = ign(gl_FragCoord.xy) * 6.2831853; vec3 a = (shMat[0] * vec4(wp + n * (shPar[0].z * 1.6 + 0.004), 1.0)).xyz, b = (shMat[1] * vec4(wp + n * (shPar[1].z * 1.6 + 0.01), 1.0)).xyz;
  vec2 e = abs(a.xy - 0.5); float k = smoothstep(0.42, 0.49, max(e.x, e.y)); if (a.z > 1.0) k = 1.0; float s = 0.0;
  if (k < 1.0) s += (1.0 - k) * shadowOne(shMap[0], a, shPar[0], phi);
  if (k > 0.0) { vec2 f = abs(b.xy - 0.5); s += k * (max(f.x, f.y) > 0.495 || b.z > 1.0 ? 1.0 : shadowOne(shMap[1], b, shPar[1], phi)); }
  return s; }
)";
inline const char* SKYFN = R"(
uniform vec3 skyA, skyB, skyC, sunCol, sunDir, moonDir; uniform float clouds, dark, stars, moon, skyT; uniform vec4 bank;
// the air: fogCol = its colour; fogR = distance haze; mistR = low fog (strength per metre, ground height, how high it reaches in metres, sky veil); wind = metres per second along x and z
uniform vec3 fogCol; uniform vec2 fogR, wind; uniform vec4 mistR; uniform float fogFrom, fogThin;
float hazeAt(float d){ return fogR.x < 0.0 ? -fogR.x * (1.0 - exp(-max(d - fogFrom, 0.0) / fogR.y)) : smoothstep(fogR.x, fogR.y, d); }  // thickens quickly at first, then stops at a limit. Or the old near/far fog
float lowFog(vec3 e, vec3 p){ if (mistR.x <= 0.0) return 0.0; float d = distance(e, p), a = max((e.y - mistR.y) / mistR.z, 0.0), b = max((p.y - mistR.y) / mistR.z, 0.0), h = b - a, m = abs(h) < 1e-3 ? exp(-a) : (exp(-a) - exp(-b)) / h; vec2 q = mix(e.xz, p.xz, 0.75) * 0.11 - wind * skyT * 0.11; return 1.0 - exp(-mistR.x * d * m * (0.15 + 1.7 * smoothstep(0.25, 0.75, fb(q)))); }
float airAt(vec3 e, vec3 p){ return 1.0 - (1.0 - hazeAt(distance(e, p)) * (1.0 - fogThin * smoothstep(6.0, 50.0, p.y - e.y))) * (1.0 - lowFog(e, p)); }
vec3 skyGrad(float y){ vec3 k = mix(skyC, skyB, smoothstep(0.0, 0.28, y)); return mix(k, skyA, smoothstep(0.22, 0.85, y)); }
)";
// ------------------------------------------------------------------ surfaces
inline const char* MESH_VS = GLV R"(
layout(location = 0) in vec3 p; layout(location = 1) in vec3 n; layout(location = 2) in vec2 uv; layout(location = 3) in mat4 inst; layout(location = 7) in vec3 icol;
uniform vec4 clipP; uniform mat4 M, VP; uniform bool isInst, localPat; out vec3 vWP, vWN, vPP, vPN, vCol, vOP, vON; out vec2 vUv;
void main(){ mat4 im = isInst ? M * inst : M; vec4 w = im * vec4(p, 1.0); mat3 m = mat3(im); vWN = normalize(cross(m[1], m[2]) * n.x + cross(m[2], m[0]) * n.y + cross(m[0], m[1]) * n.z) * (determinant(m) < 0.0 ? -1.0 : 1.0); vWP = w.xyz;
  if (localPat) { vPP = isInst ? (inst * vec4(p, 1.0)).xyz : p; vPN = isInst ? normalize(mat3(inst) * n) : n; } else { vPP = vWP; vPN = vWN; } vCol = isInst ? icol : vec3(1.0); vUv = uv; vOP = p * vec3(length(im[0].xyz), length(im[1].xyz), length(im[2].xyz)); vON = n; gl_Position = VP * w; gl_ClipDistance[0] = dot(clipP, w); }
)";
inline const char* MESH_FS = R"(
in vec3 vWP, vWN, vPP, vPN, vCol, vOP, vON; in vec2 vUv; layout(location = 0) out vec4 o;
uniform vec3 eye, col, inkCol, emitCol, sheen, sunK, up, side, low, shelterAt, shelterHalf; uniform vec2 pwh, off; uniform float rough, metal, inkK, joint, grime, emit, alphaTest, bump, bumpScale, duo, env, opacity, spec, lampN, melt; uniform vec3 backK, backDir, edgeK; uniform float real;
uniform int pat, special, stage; uniform bool hasMap, unlit, foggy, opaque; uniform sampler2D map; uniform vec4 lampP[8], lampC[8]; uniform vec3 castCol, mulCol, glowCol; uniform vec4 glowAt; uniform float fogK, relief; uniform bool rich; uniform sampler2D keyMap[8]; uniform mat4 keyM[8]; uniform int keyI[8];
uniform sampler2D mirC[2], mirD[2]; uniform vec4 shine, mirP; uniform vec2 shineY, frame; uniform float soak, violet, undev, deep, faceK; // shine: strength, puddles, darkening, roughness. mirP: rain, number of heights, near, far
float farOf(float z){ return 2.0 * mirP.z * mirP.w / (mirP.w + mirP.z - (z * 2.0 - 1.0) * (mirP.w - mirP.z)); }
// rings of falling drops: which way the water tilts here
vec2 rings(vec2 q){ vec2 s = vec2(0.0); for (int j = 0; j < 2; j++) { vec2 g = q * (j == 0 ? 2.3 : 3.7) + float(j) * 5.3, id = floor(g); float t = skyT * (0.9 + 0.5 * h21(id + 3.0)) + h21(id), n = floor(t), a = fract(t); vec2 at = vec2(0.3) + 0.4 * vec2(h21(id + n), h21(id + n + 9.0)), d = fract(g) - at; float l = length(d), w = (l - a * 0.3) * 60.0; s += d / max(l, 1e-3) * sin(clamp(w, -6.2832, 6.2832)) * (1.0 - a) * smoothstep(0.0, 0.05, l); } return s; }
// what stands on the ground, seen in it: sharp where it touches, smeared downward the higher the thing is
vec3 mirrored(sampler2D C, sampler2D D, vec2 uv, float rough){ float zf = farOf(gl_FragCoord.z), gap = clamp(farOf(textureLod(D, uv, 0.0).r) - zf, 0.0, 60.0), b = 0.004 * rough + 0.055 * rough * gap / (zf + gap), lod = max(log2(b * frame.y / 5.0), 0.0); vec3 s = vec3(0.0); float n = 0.0;
  for (int i = -5; i <= 5; i++) { float x = float(i) / 5.0, w = exp(-2.2 * x * x); vec2 u = uv + vec2(0.0, x * b); s += w * min(textureLod(C, clamp(u, 0.002, 0.998), lod).rgb, vec3(7.0)); n += w; } return s / n; }
// real shadow of one lamp
float keyShadow(sampler2D keyMap, mat4 keyM, vec3 wp, vec3 n){ vec4 h = keyM * vec4(wp + n * 0.035, 1.0); if (h.w <= 0.0) return 1.0; vec3 c = h.xyz / h.w; vec2 e = abs(c.xy - 0.5); float edge = smoothstep(0.42, 0.5, max(e.x, e.y)); if (edge >= 1.0) return 1.0; float phi = ign(gl_FragCoord.xy) * 6.2831853, s = 0.0; for (int i = 0; i < 20; i++) s += lit4(keyMap, c.xy + vogel(i, 20.0, phi) * 0.006, c.z - 0.0006 * (1.0 - c.z) - 0.00002, 1.0 / 2048.0); return mix(s / 20.0, 1.0, edge); }
#define PW pwh.x
#define PH pwh.y
#define JW joint
#define INKK inkK
#define INKC inkCol
float gW;
float fadeP(float k){ return 1.0 - smoothstep(0.35, 1.0, gW * k); }
// seams: about 1.3 px wide far away, `joint` metres wide close up, gone before they turn to noise
float lineP(vec2 g, vec2 z){ vec2 f = fract(g + 0.5) - 0.5, w = fwidth(g) + 1e-5; vec2 hw = max(vec2(1.0), 0.5 * JW / (z * w)); vec2 a = 1.0 - smoothstep(hw - 0.45, hw + 0.45, abs(f) / w); vec2 k = 1.0 - smoothstep(vec2(0.10), vec2(0.34), w); return max(a.x * k.x, a.y * k.y); }
float lineO(vec2 g, vec2 z, float q){ vec2 w = fwidth(g); return lineP(g - max(2.0 * w, JW / z), z); }
void brickP(vec2 q, vec2 z, inout vec3 c, float k){ vec2 g = q / z; float r = floor(g.y); g.x += 0.5 * mod(r, 2.0) + 0.18 * h21(vec2(r, 1.0)); vec2 id = vec2(floor(g.x), r); float far = 1.0 - smoothstep(0.10, 0.30, fwidth(q.y / z.y));
  c *= mix(1.0, 0.975 + 0.05 * h21(id), far); vec2 f = fract(g), w = fwidth(q / z) + 1e-5; vec2 jw = max(vec2(1.0), JW / (z * w)); float ly = 1.0 - smoothstep(jw.y - 0.45, jw.y + 0.45, f.y / w.y), lx = 1.0 - smoothstep(jw.x - 0.45, jw.x + 0.45, f.x / w.x);
  float da = step(0.25, h21(floor(vec2(q.x * 9.0, r)))), db = step(0.35, h21(floor(vec2(q.y * 14.0, id.x)))); float l = max(ly * mix(1.0, da, 0.55), lx * mix(1.0, db, 0.6)); c = mix(c, INKC, l * far * k); vec2 hp = abs(f - (jw + 1.3) * w) / w; float hi = max(1.0 - smoothstep(0.6, 1.5, hp.y), 1.0 - smoothstep(0.6, 1.5, hp.x)); c *= 1.0 + 0.30 * hi * far; }
// scales, woven cloth, wood grain, marble: one side of the thing, blended round it so that round things have no seam
vec3 made(vec3 c, vec2 q){
  float k = fadeP(2.2 / PW);
  if (pat == 19) { vec2 g = q / vec2(PW, PW * 0.8); float best = 0.0, id = 0.0, edge = 1.0; for (int j = 0; j < 3; j++) { float r = floor(g.y) + float(j), x = g.x + 0.5 * mod(r, 2.0); vec2 f = vec2(fract(x) - 0.5, g.y - r); float d = length(f * vec2(1.05, 0.62) + vec2(0.0, 0.28)); if (d < 0.62 && best == 0.0) { best = 1.0; id = h21(vec2(floor(x), r)); edge = d / 0.62; } }
    vec3 s = c * (0.72 + 0.42 * id) * mix(1.25, 0.62, smoothstep(0.25, 0.92, edge)); s = mix(s, c * 0.16, smoothstep(0.86, 0.97, edge)); return mix(c * 0.85, s, k); }
  if (pat == 20) { vec2 g = q / PW, f = fract(g) - 0.5; float over = mod(floor(g.x) + floor(g.y), 2.0), t = over > 0.5 ? f.x : f.y; return c * (mix(1.0, 0.80 + 0.32 * (1.0 - 4.0 * t * t), k) * (0.94 + 0.10 * vn(q * 5.0))); }
  if (pat == 21) { vec2 g = q / PW; float bend = vn(vec2(g.x * 1.1, g.y * 0.8)) * 1.4, rings = fract(g.y * 5.0 + bend * 2.2), line = smoothstep(0.55, 0.95, rings) * (1.0 - smoothstep(0.95, 1.0, rings)); float fine = vn(vec2(g.x * 5.0, g.y * 90.0)); return c * (1.10 - 0.38 * line * fadeP(6.0 / PW) - 0.18 * fine * fadeP(90.0 / PW)); }
  float n = vn(q / PW * 2.0) + 0.5 * vn(q / PW * 5.0) + 0.25 * vn(q / PW * 11.0), v = abs(sin((q.x + q.y * 0.6) / PW * 3.0 + n * 6.0)); return mix(c * vec3(0.52, 0.54, 0.60), c * (0.94 + 0.06 * n), smoothstep(0.0, 0.22, v));
}
void pattern(inout vec3 c, vec2 q, vec3 an, inout vec3 glow){
  vec2 z = vec2(PW, PH);
  if (pat == 1) c *= 0.95 + 0.09 * vn(q * 0.9);
  else if (pat == 2) brickP(q, z, c, INKK);
  else if (pat == 3) brickP(q, z, c, INKK * 0.8);
  else if (pat == 4) { vec2 g = q / z, id = floor(g); c *= 0.96 + 0.08 * h21(id); vec2 gr = q * (1.85 / PW); c *= 0.91 + 0.10 * vn(vec2(gr.x * 0.8 + gr.y * 0.3, gr.y * 14.0)) + 0.07 * vn(vec2(gr.x * 2.0, gr.y * 46.0)); float s = lineP(g, z); c = mix(c, INKC, s * INKK); float hl = lineO(g, z, 0.02); c = mix(c, c * 1.25, hl * 0.5); c *= 1.0 - 0.5 * step(0.985, vn(q * 9.0 + 7.0)) * fadeP(9.0); }
  else if (pat == 5) { float n = h21(floor(q * 46.0)); c *= 1.0 - 0.30 * step(0.93, n) * fadeP(46.0); c *= 0.97 + 0.06 * vn(q * 1.4); }
  else if (pat == 6) { float y = fract(q.y / PH), w = fwidth(q.y / PH); c *= 1.0 - 0.22 * (1.0 - smoothstep(0.0, 0.16, y)) * (1.0 - smoothstep(0.25, 0.7, w)); c = mix(c, INKC, (1.0 - smoothstep(0.0, 1.4 * w, y)) * 0.55 * INKK * (1.0 - smoothstep(0.1, 0.4, w))); }
  else if (pat == 7) { float y = fract(q.y / PH), w = fwidth(q.y / PH), f = 1.0 - smoothstep(0.3, 0.8, w); c *= mix(1.0, 0.80 + 0.20 * smoothstep(0.0, 0.45, y), f); }
  else if (pat == 8) { vec2 g = q / z, f = fract(g), w = fwidth(g); float a = max(1.0 - smoothstep(0.12, 0.12 + max(0.12, w.x * 1.3), f.x), 0.45 * (1.0 - smoothstep(0.10, 0.10 + max(0.08, w.y * 1.3), f.y))); c = mix(c, vec3(0.12, 0.125, 0.155), mix(a, 0.22, smoothstep(0.35, 0.9, w.x))); }
  else if (pat == 9) { vec2 g = q / z; float id = floor(g.y); g.x += h21(vec2(id, 3.0)); c *= 0.86 + 0.26 * h21(vec2(id, floor(g.x))); c *= 0.93 + 0.12 * vn(vec2(q.x * 1.6, q.y * 26.0)); c = mix(c, INKC, lineP(g, z) * INKK); }
  else if (pat == 10) { float n = vn(q * 7.0), m = vn(q * 0.6); c *= 0.72 + 0.5 * n * fadeP(7.0) + 0.24 * m; c = mix(c, c * vec3(1.25, 1.18, 0.7), step(0.72, vn(q * 19.0)) * fadeP(19.0) * 0.6); }
  else if (pat == 11) { float g = 0.085 * (vn(q * 26.0) - 0.5) * fadeP(26.0) + 0.11 * (vn(q * 61.0 + 3.0) - 0.5) * fadeP(61.0) + 0.09 * (vn(q * 140.0) - 0.5) * fadeP(140.0); c *= (1.0 + 0.045 * (vn(q * 0.45) - 0.5) + 0.03 * (vn(q * 1.7 + 5.0) - 0.5)) * (1.0 + g); } // tarmac by day: soft blotches, and three sizes of mottled grain. Each fades out before it is smaller than a pixel, so grain grows toward the lens and never shimmers
  else if (pat == 12) c *= 0.78 + 0.34 * vn(q * 1.2) + 0.16 * vn(q * 6.0) * fadeP(6.0);
  else if (pat == 13) { float n = vn(q * 1.1) + 0.5 * vn(q * 2.7); c *= 0.62 + 0.42 * n; c = mix(c, INKC, 0.35 * (1.0 - smoothstep(0.0, 0.05, abs(fract(n * 3.0) - 0.5)))); }
  else if (pat == 14) c *= 0.88 + 0.22 * vn(vec2(q.x * 0.6, q.y * 5.0));
  else if (pat == 15) { float u = normalize(vWN).y; c = mix(vec3(0.045, 0.10, 0.62), vec3(0.9, 0.86, 0.95), smoothstep(0.02, 0.22, u)); c = mix(c, vec3(0.30, 0.36, 0.75), smoothstep(-0.55, -0.95, u) * 0.7); glow += c * 0.55; c *= vec3(0.12, 0.16, 0.25); }
  else if (pat == 16) { vec2 g = q * vec2(7.0, 9.0), id = floor(g), fr = fract(g); float d1 = 9.0, d2 = 9.0, n = 0.0; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { vec2 e = vec2(float(a), float(b)); vec2 k = e + vec2(0.15 + 0.7 * h21(id + e), 0.15 + 0.7 * h21(id + e + 7.0)) - fr; float d = dot(k, k); if (d < d1) { d2 = d1; d1 = d; n = h21(id + e + 3.0); } else if (d < d2) d2 = d; } c = mix(vec3(0.05, 0.045, 0.05), c * (0.72 + 0.4 * n), smoothstep(0.03, 0.12, sqrt(d2) - sqrt(d1))); }
  else if (pat == 17) { float a1 = vn(q * vec2(34.0, 60.0)), a2 = vn(q * vec2(90.0, 70.0) + a1 * 3.0); float cr = 1.0 - smoothstep(0.0, 0.10, abs(a2 - 0.5)); c *= 0.95 + 0.08 * a1; c *= 1.0 - 0.20 * cr * fadeP(70.0); }
  else if (pat == 18) { float pc = an.y > 0.6 ? q.y : q.x, al = an.y > 0.6 ? q.x : q.y, g = pc / PW, gf = abs(fract(g) - 0.5) * PW, fw = max(fwidth(pc), 1e-5); gf = 0.5 * PW - gf; float f1 = fadeP(26.0); vec2 hq = vec2(pc, al) / 0.0135, hf = fract(hq) - 0.5; float hole = 1.0 - smoothstep(0.20, 0.20 + max(0.10, gW / 0.0135), length(hf)); hole *= step(0.021, gf); c *= 1.0 - 0.62 * hole * fadeP(52.0); c *= 1.0 - 0.55 * (1.0 - smoothstep(0.002, 0.002 + fw * 1.2, gf)) * f1; float st = (1.0 - smoothstep(0.0011, 0.0011 + fw, abs(gf - 0.0105))) * step(0.32, fract(al / 0.0115)); c = mix(c, INKC, st * f1); }
  else if (pat == 23) { // old upright boards: every board its own tone, grain, knots, two nails at each end, paint gone where rain and hands reach. w = width of a board, h = its length
    float id = floor(q.x / PW), fx = fract(q.x / PW), yy = q.y / PH + h21(vec2(id, 4.0)), row = floor(yy), fy = fract(yy), s = h21(vec2(id, row)), w = fwidth(q.x / PW), wy = fwidth(yy);
    vec2 kn = vec2(0.28 + 0.44 * h21(vec2(id, row + 8.0)), 0.2 + 0.6 * s), kd = (vec2(fx, fy) - kn) * vec2(PW, PH); float kr = length(kd * vec2(1.0, 0.45)), knot = step(0.45, h21(vec2(id + 5.0, row))) * exp(-kr * kr * 900.0);
    float bend = fx * 7.0 + 1.6 * vn(vec2(id * 7.0 + fx * 1.5, q.y * 1.1)) + knot * 3.0, ring = fract(bend), grain = smoothstep(0.45, 0.95, ring) * (1.0 - smoothstep(0.95, 1.0, ring)), fine = vn(vec2(q.x * 170.0, q.y * 5.0 + id * 9.0));
    float g1 = fadeP(7.0 / PW), g2 = fadeP(120.0); vec3 paintC = c * (0.80 + 0.36 * s) * (1.0 - 0.26 * grain * g1 - 0.16 * fine * g2), bare = mix(vec3(0.30, 0.22, 0.15), vec3(0.42, 0.36, 0.29), h21(vec2(id, row + 2.0))) * (1.05 - 0.45 * grain * g1 - 0.25 * fine * g2);
    float edge = min(fx, 1.0 - fx), off2 = vn(vec2(q.x * 9.0, q.y * 1.3 + id * 3.0)) + 0.35 * vn(vec2(q.x * 46.0, q.y * 7.0)) + 0.22 * (1.0 - smoothstep(0.0, 0.14, edge)) + 0.30 * (1.0 - smoothstep(0.0, 0.9, q.y)); float worn = smoothstep(1.02, 1.12, off2); c = mix(paintC, bare, worn);
    c *= 1.0 - 0.75 * knot * fadeP(20.0); float gap = 1.0 - smoothstep(max(JW / PW * 0.5, 0.7 * w), max(JW / PW * 0.5, 0.7 * w) + max(w, 0.012), edge), cutE = 1.0 - smoothstep(max(0.004 / PH, 0.7 * wy), max(0.004 / PH, 0.7 * wy) + wy, min(fy, 1.0 - fy)); float far = 1.0 - smoothstep(0.12, 0.45, w);
    c = mix(c, INKC, max(gap, cutE) * far * mix(0.6, 1.0, INKK)); c *= 1.0 + 0.22 * (smoothstep(0.02, 0.05, fx) - smoothstep(0.05, 0.12, fx)) * far; vec2 nl = vec2(abs(fx - 0.5) * PW - PW * 0.28, min(fy, 1.0 - fy) * PH - 0.06); float nd = length(nl), nw = gW; c = mix(c, vec3(0.05, 0.045, 0.05), (1.0 - smoothstep(0.007, 0.007 + nw, nd)) * fadeP(60.0)); c *= 1.0 - 0.35 * (1.0 - smoothstep(0.0, 0.012, abs(nl.x))) * step(nl.y, 0.0) * step(-0.05, nl.y) * step(0.5, fy) * fadeP(50.0); }
  else if (pat == 24) { // old bricks: every one another red, broken corners, wide pale mortar, soot above and moss below. w, h = one brick
    vec2 g = q / z; float r = floor(g.y); g.x += 0.5 * mod(r, 2.0) + 0.10 * h21(vec2(r, 1.0)); vec2 id = vec2(floor(g.x), r), f = (fract(g) - 0.5) * z, hs = 0.5 * z - max(JW, 0.009) * (0.42 + 0.35 * h21(id + 9.0)); float a = h21(id), b = h21(id + 31.0);
    float chip = 0.016 * (vn(q * 42.0) - 0.35) + 0.010 * (vn(q * 95.0) - 0.5) * fadeP(95.0), k = 0.010 + 0.022 * b * b; vec2 d = abs(f) - hs + k; float sd = length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - k + chip, far = 1.0 - smoothstep(0.12, 0.42, fwidth(q.y / PH));
    vec3 br = c * mix(vec3(0.62, 0.56, 0.60), vec3(1.32, 1.16, 0.98), a); br = mix(br, vec3(dot(br, vec3(0.33))) * vec3(0.75, 0.70, 0.74), step(0.90, b) * 0.8); br *= 0.78 + 0.30 * vn(q * 16.0 + a * 40.0) * fadeP(16.0) + 0.20 * vn(q * 74.0) * fadeP(74.0); br *= 1.0 - 0.45 * step(0.80, vn(q * 33.0 + 5.0)) * fadeP(33.0);
    vec3 mo = mix(vec3(0.26, 0.235, 0.20), vec3(0.38, 0.345, 0.29), vn(q * 9.0)) * (0.80 + 0.30 * vn(q * 90.0) * fadeP(90.0)); float in1 = 1.0 - smoothstep(-0.5 * gW, 0.5 * gW + 0.002, sd); mo *= mix(0.62, 1.0, smoothstep(0.0, 0.010, sd)); br *= 1.0 - 0.32 * smoothstep(-0.012, 0.0, sd); br *= 1.0 + 0.25 * (smoothstep(-0.020, -0.012, sd) - smoothstep(-0.012, -0.004, sd)) * step(0.0, f.y);
    vec3 whole = mix(mix(c, mo, 0.22) * (0.92 + 0.16 * vn(q * 2.0)), mix(mo, br, in1), far); float moss = (1.0 - smoothstep(0.05, 0.9, q.y)) * smoothstep(0.40, 0.72, vn(q * 3.1) * 0.7 + 0.3 * vn(q * 21.0)); c = mix(whole, vec3(0.16, 0.20, 0.07), 0.65 * moss * mix(1.0, 0.45, in1)); c *= 1.0 - 0.22 * smoothstep(0.55, 0.85, vn(vec2(q.x * 3.0, q.y * 0.5))); }
  else if (pat >= 19) { vec3 w = pow(an, vec3(5.0)); w /= w.x + w.y + w.z; vec3 a = made(c, vPP.zy - off), b = made(c, vPP.xz - off), d = made(c, vPP.xy - off); c = a * w.x + b * w.y + d * w.z; }
}
// what a shiny surface mirrors: sky, a broken line of roofs, warm road
vec3 around(vec3 r){ float y = r.y; vec3 s = skyGrad(max(y, 0.0)) * 1.15 + sunCol * pow(max(dot(r, sunDir), 0.0), 24.0) * 0.5; float az = atan(r.z, r.x) * 5.0, id = floor(az); float top = 0.10 + 0.26 * h21(vec2(id, 5.0)); vec3 b = mix(vec3(0.10, 0.085, 0.12), vec3(0.34, 0.25, 0.22), h21(vec2(id, 9.0))) * 0.8; s = mix(b, s, smoothstep(top - 0.03, top + 0.03, y)); return mix(vec3(0.10, 0.085, 0.085), s, smoothstep(-0.06, 0.0, y)); }
void main(){
  vec4 t = hasMap ? texture(map, vec2(vUv.x, 1.0 - vUv.y)) : vec4(1.0); vec3 tc = hasMap ? toLin(clamp(t.rgb / max(t.a, 1e-3), 0.0, 1.0)) : vec3(1.0); float dist = distance(vWP, eye);
  if (special == 2) { float foot = glowAt.w, h = clamp((vUv.y - foot) / (1.0 - foot), 0.0, 1.0); vec2 p = vec2((vUv.x - glowAt.x) * glowAt.y, (vUv.y - foot) * glowAt.z); float R = 0.2, y1 = 1.7, s = mix(0.03, 0.10, h); vec2 e = vec2(abs(p.x) - R, max(p.y - y1, -p.y - 0.02) * 0.6) + 0.06; float d = length(max(e, 0.0)) + min(max(e.x, e.y), 0.0) - 0.06, a = opacity * (1.0 - smoothstep(-s, s, d)) * mix(1.0, 0.74, h) * (1.0 - 0.8 * smoothstep(0.7, 0.97, -fogR.x)) * (1.0 - airAt(eye, vWP)); o = vec4(mix(vec3(1.0), col, a), 1.0); return; }  // thick air: hardly any shadow
  if (special == 3) { vec3 s = abs(vWP - shelterAt) - shelterHalf; if (max(s.x, max(s.y, s.z)) < 0.0) discard; o = vec4(mix(col, fogCol, 0.6 * airAt(eye, vWP)), opacity * smoothstep(glowAt.x, glowAt.x * 2.0 + 0.1, dist) * (1.0 - smoothstep(glowAt.y * 0.6, glowAt.y, dist))); return; }  // dust, rain, snow: gone near the lens and far off, and never inside the shelter
  if (special == 1) { if (t.a < 0.04) discard; float lit = sunShadow(vWP, sunDir * 0.5); vec3 c = tc * mix(castCol, vec3(1.0), lit) * mulCol; c += c * glowCol * smoothstep(glowAt.z, 0.0, distance(vUv, glowAt.xy)) * glowAt.w;
    if (rich) { vec3 base = c, add = vec3(0.0); float most = 0.0, turned = 1.0, soft5 = log2(max(float(textureSize(map, 0).x) * 0.055, 1.0)); vec3 dx = dFdx(vWP), dy = dFdy(vWP); vec2 ux = dFdx(vUv), uy = dFdy(vUv); for (int i = 0; i < int(lampN); i++) { vec3 L = lampP[i].xyz - vWP; float d = length(L); L /= d; float w = clamp(1.0 - pow(d / lampP[i].w, 4.0), 0.0, 1.0); vec2 s = vec2(dot(L, dx) / max(dot(dx, dx), 1e-12), dot(L, dy) / max(dot(dy, dy), 1e-12)), q = ux * s.x + uy * s.y; float rim = 0.0; for (int j = 1; j <= 5; j++) { vec2 u = vUv + q * 0.022 * float(j); rim += 1.0 - texture(map, vec2(u.x, 1.0 - u.y)).a; } vec3 k = lampC[i].rgb * pow(max(d, 0.4), -1.8) * w * w; float g = max(k.r, max(k.g, k.b)); k /= 1.0 + g; float lit2 = 0.0; for (int j = 1; j <= 7; j++) { vec2 u = vUv + q * 0.055 * float(j); lit2 += 1.0 - textureLod(map, vec2(u.x, 1.0 - u.y), soft5).a; } lit2 = smoothstep(0.0, 0.85, lit2 / 7.0); if (g > most) { most = g; turned = lit2; } add += k * (tc * (0.12 + 1.15 * lit2) + (tc * 0.8 + 0.12) * rim / 5.0 * 1.3); } c = mix(base, base * mix(1.0, mix(0.42, 1.0, turned), min(most * 1.5, 1.0)) + add, faceK); } c = mix(c, fogCol, airAt(eye, vWP) * mix(fogK, 1.0, smoothstep(0.7, 0.95, -fogR.x))); if (undev > 0.0) { float y = clamp(dot(c, vec3(0.2126, 0.7152, 0.0722)), 0.001, 0.86), A = 1.0 - 0.983729 * y, B = 0.0245786 - 0.432951 * y, D = 0.0000905 + 0.238081 * y; c *= (-B + sqrt(B * B + 4.0 * A * D)) / (2.0 * A) * 0.6 / (undev * y); } o = vec4(c, t.a * opacity); return; }  // undev: figures skip the film curve, their mirror image does not, so it is taken back beforehand
  float a = t.a * opacity; if (alphaTest > 0.0 && t.a < alphaTest) discard;
  vec3 N = normalize(vWN), V = normalize(eye - vWP); if (!gl_FrontFacing) N = -N; vec3 c = col * vCol * tc, glow = vec3(0.0), an = abs(normalize(vPN)); vec2 q = an.y > 0.6 ? vPP.xz : (an.x > an.z ? vPP.zy : vPP.xy); q -= off; gW = max(fwidth(q.x), fwidth(q.y));
  pattern(c, q, an, glow); if (grime > 0.0) { float st = vn(vec2(q.x * 5.0, q.y * 0.35)) * vn(vec2(q.x * 17.0, 3.0)); c *= 1.0 - grime * smoothstep(0.25, 0.7, st); }
  if (duo > 0.0) c *= mix(1.0 - duo, 1.0, smoothstep(-0.1, 0.12, (vWP.y - eye.y) / dist));
  if (bump > 0.0) { vec2 b = q * bumpScale; float x = vn(b), y = vn(b + vec2(0.35, 0.0)), z = vn(b + vec2(0.0, 0.35)); vec3 g = an.y > 0.6 ? vec3(x - y, 0.0, x - z) : an.x > an.z ? vec3(0.0, x - z, x - y) : vec3(x - y, x - z, 0.0); N = normalize(N + g * bump * (1.0 - smoothstep(0.3, 1.2, gW * bumpScale))); }
  float rel = relief; bool cut = pat == 2 || pat == 3 || pat == 4 || pat == 6 || pat == 9 || pat == 13 || pat >= 23; if (rel <= 0.0 && deep > 0.0 && cut) rel = 0.010 * deep;
  if (rel > 0.0 && (hasMap || pat >= 19 || cut)) { float h = hasMap && !cut ? dot(tc, vec3(0.3, 0.5, 0.2)) : dot(c, vec3(0.33)) / max(dot(col, vec3(0.33)), 0.02); vec3 sx = dFdx(vWP), sy = dFdy(vWP), r1 = cross(sy, N), r2 = cross(N, sx); float det = dot(sx, r1); vec3 g = sign(det) * (dFdx(h) * r1 + dFdy(h) * r2) * rel; N = normalize(abs(det) * N - clamp(g, -abs(det), abs(det))); }
  float wet = 0.0, pool = 0.0; int lev = -1; if (shine.x > 0.0 && soak > 0.0 && !unlit && vWN.y > 0.85) { for (int j = 0; j < int(mirP.y); j++) if (abs(vWP.y - shineY[j]) < 0.035) lev = j; if (lev >= 0) { float seam = smoothstep(0.30, 0.75, dot(c, vec3(0.33)) / max(dot(col * vCol * tc, vec3(0.33)), 0.004)), f = fb(vWP.xz * 0.42 + 11.0) + 0.10 * (vn(vWP.xz * 5.0) - 0.5); pool = shine.y > 0.0 ? smoothstep(0.0, 0.05, f - mix(0.80, 0.22, shine.y)) : 0.0; wet = min(shine.x * soak * mix(shine.y > 0.0 ? 0.62 : 1.0, 1.0, pool), 1.0); c *= mix(1.0, shine.z * mix(1.0, 0.75, pool), wet); wet *= mix(seam, 1.0, 0.75 * pool); N = normalize(mix(N, normalize(vWN), pool)); } }
  // nothing in life is one even colour: blotches, brush marks, small dents that catch the lamp. Sticks to the thing itself, so it does not swim when it moves
  if (deep > 0.0 && opaque && !unlit && emit <= 0.0 && env < 0.4 && alphaTest <= 0.0 && (pat <= 7 || pat == 9 || pat == 13)) { vec3 on = abs(normalize(vON)); vec2 h = on.y > 0.6 ? vOP.xz : on.x > on.z ? vOP.zy : vOP.xy; h += 3.7; float w3 = max(fwidth(h.x), fwidth(h.y)), k1 = 1.0 - smoothstep(0.3, 1.0, w3 * 9.0), k2 = 1.0 - smoothstep(0.3, 1.0, w3 * 42.0), quiet = hasMap ? 0.35 : 1.0;
    float big = fb(h * 1.4), mid = vn(h * vec2(9.0, 6.0)), fine = vn(h * 42.0), worn = smoothstep(0.60, 0.74, fb(h * 3.1 + 31.0)); c *= 1.0 + deep * quiet * (0.34 * (big - 0.5) + 0.12 * (mid - 0.5) * k1 + 0.10 * (fine - 0.5) * k2 - 0.16 * worn * (0.6 + 0.4 * fine));
    float e = 0.06, f = 0.4; vec2 g = vec2(vn((h + vec2(e, 0.0)) * vec2(9.0, 6.0)) - mid, vn((h + vec2(0.0, e)) * vec2(9.0, 6.0)) - mid) * 0.16 * k1 + vec2(vn(h * 42.0 + vec2(f, 0.0)) - fine, vn(h * 42.0 + vec2(0.0, f)) - fine) * 0.14 * k2; vec3 T = normalize(cross(abs(N.y) > 0.9 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0), N)), B = cross(N, T); N = normalize(N - deep * quiet * (1.0 - 0.8 * wet) * (T * g.x + B * g.y)); }
  if (melt > 0.0) a *= pow(abs(dot(N, V)), melt); vec3 r; if (unlit) r = c; else {
    float nl = max(dot(N, sunDir), 0.0), nv = max(dot(N, V), 1e-3), sh = nl > 0.0 && dot(sunK, sunK) > 0.0 ? sunShadow(vWP, N) : 0.0; vec3 E = side + (up - side) * max(N.y, 0.0) + (low - side) * max(-N.y, 0.0); E *= 1.0 - 0.30 * deep; vec3 dif = c * (1.0 - metal), F0 = mix(vec3(0.04) * spec, c, metal);
    float lit = dot(sunK, vec3(0.33)) * nl * sh; r = dif * (E + sunK * nl * sh); vec3 near = vec3(0.0);
    for (int i = 0; i < int(lampN); i++) { vec3 L = lampP[i].xyz - vWP; float d = length(L); L /= d; float k = lampP[i].w, w = clamp(1.0 - pow(d / k, 4.0), 0.0, 1.0); float ks = i == keyI[0] ? keyShadow(keyMap[0], keyM[0], vWP, N) : i == keyI[1] ? keyShadow(keyMap[1], keyM[1], vWP, N) : i == keyI[2] ? keyShadow(keyMap[2], keyM[2], vWP, N) : i == keyI[3] ? keyShadow(keyMap[3], keyM[3], vWP, N) : i == keyI[4] ? keyShadow(keyMap[4], keyM[4], vWP, N) : i == keyI[5] ? keyShadow(keyMap[5], keyM[5], vWP, N) : i == keyI[6] ? keyShadow(keyMap[6], keyM[6], vWP, N) : i == keyI[7] ? keyShadow(keyMap[7], keyM[7], vWP, N) : 1.0; vec3 lc = lampC[i].rgb * pow(max(d, 0.05), -1.8) * w * w * ks; float ln = max(dot(N, L), 0.0); r += dif * lc * ln; if (deep > 0.0 && ln > 0.0) { float nh = max(dot(N, normalize(V + L)), 0.0); r += lc * ln * deep * min(soak, 1.0) * (0.05 * pow(nh, 18.0) + 0.10 * pow(nh, 70.0)) * (0.35 + 0.65 * c / max(max(c.r, max(c.g, c.b)), 0.05)); } lit += dot(lc, vec3(0.33)) * ln; if (wet > 0.0 && ln > 0.0) { float nh = max(dot(N, normalize(V + L)), 0.0), al = mix(0.10, 0.03, pool), D = al / (3.14159 * pow(nh * nh * (al - 1.0) + 1.0, 2.0)); r += lc * ln * min(D, 14.0) * wet * 0.10; } near += lampC[i].rgb * pow(max(d, 0.6), -1.8) * w * w * (0.65 + 0.35 * dot(N, L));
      if ((rich || real > 0.0) && ln > 0.0 && (spec > 0.0 || metal > 0.0)) { vec3 H = normalize(V + L); float al = max(rough * rough, 0.02), a2 = al * al, nh = max(dot(N, H), 0.0), D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0)); r += lc * ln * min(D, 12.0) * 0.8 * (F0 + (1.0 - F0) * pow(1.0 - max(dot(V, H), 0.0), 5.0) * spec); } }
    if ((spec > 0.0 || metal > 0.0) && nl > 0.0) { vec3 H = normalize(V + sunDir); float al = max(rough * rough, 0.003), a2 = al * al, nh = max(dot(N, H), 0.0), vh = max(dot(V, H), 0.0), D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0)), G = 0.5 / max(nl * sqrt(nv * nv * (1.0 - a2) + a2) + nv * sqrt(nl * nl * (1.0 - a2) + a2), 1e-4); r += 3.14159 * sunK * nl * sh * D * G * (F0 + (1.0 - F0) * pow(1.0 - vh, 5.0) * spec); }
    if (deep > 0.0) { if (nl > 0.0) { float nh = max(dot(N, normalize(V + sunDir)), 0.0); r += sunK * nl * sh * deep * min(soak, 1.0) * (0.03 * pow(nh, 18.0) + 0.07 * pow(nh, 70.0)); } r += skyGrad(max(reflect(-V, N).y, 0.0)) * deep * 0.22 * pow(1.0 - nv, 4.0) * smoothstep(-0.2, 0.3, N.y + 0.2) * (1.0 - wet); }
    vec3 bk = backK.r > 0.0 ? backK : edgeK * real; if (bk.r > 0.0) { float bl = max(dot(N, backDir), 0.0); r += dif * bk * bl; if (spec > 0.0 || metal > 0.0) { vec3 H = normalize(V + backDir); float al = max(rough * rough, 0.03), a2 = al * al, nh = max(dot(N, H), 0.0), D = a2 / (3.14159 * pow(nh * nh * (a2 - 1.0) + 1.0, 2.0)); r += bk * bl * min(D, 10.0) * (F0 + (1.0 - F0) * pow(1.0 - max(dot(V, H), 0.0), 5.0) * spec); } }
    if (env > 0.0) { float f = pow(1.0 - nv, 4.0), k = env * mix(real > 0.0 ? mix(0.28, 0.95, metal) : 0.28, 1.0, f); vec3 rv = reflect(-V, N), e = rich || real > 0.0 ? mix(low * 0.7 + 0.02, skyGrad(max(rv.y, 0.0)) * 1.2, smoothstep(-0.12, 0.08, rv.y)) : around(rv); if (real > 0.0) { e = mix(e, E, max(smoothstep(0.15, 0.75, rough), 0.3 * metal)); e = mix(e, vec3(dot(e, vec3(0.3, 0.55, 0.15))) * 1.15, 0.65 * metal); } if (real > 0.0) { near /= 1.0 + 0.6 * max(near.r, max(near.g, near.b)); e += mix(near, vec3(dot(near, vec3(0.3, 0.55, 0.15))), 0.55) * 0.30 * metal * mix(0.6, 1.0, smoothstep(0.45, -0.25, rv.y)); } if (metal > 0.0) e *= mix(vec3(1.0), c * 1.3, metal); if (opaque) r = r * (1.0 - k * 0.6) + e * k; else { float na = a + (1.0 - a) * k; r = (r * a + e * k) / max(na, 1e-3); a = na; } }
    if (violet > 0.0) { float g = dot(E, vec3(0.3, 0.55, 0.15)); r += dif * (g * vec3(1.06, 0.84, 1.52) - E) * violet / (1.0 + 5.0 * lit); }
    r += sheen * pow(1.0 - nv, 3.0) * (1.0 - wet);
    if (wet > 0.0) { vec2 tilt = (vec2(vn(vWP.xz * 3.1), vn(vWP.xz * 3.1 + 17.0)) - 0.5) * 0.030 * (1.0 - pool) * smoothstep(0.0, 0.3, shine.w); if (pat == 4) { vec2 id = floor(q / pwh); tilt += (vec2(h21(id + 2.0), h21(id + 8.0)) - 0.5) * vec2(0.014, 0.030) * (1.0 - pool); } if (mirP.x > 0.0) tilt += rings(vWP.xz) * 0.012 * mirP.x * mix(0.35, 1.0, pool) * (1.0 - smoothstep(5.0, 14.0, dist));
      vec2 uv = gl_FragCoord.xy / frame + tilt * min(2.5 / dist, 1.3); float ro = shine.w * mix(1.0, 0.5, pool), k = wet * mix(0.24, 0.95, pow(1.0 - max(dot(normalize(vWN), V), 0.0), 2.6)); vec3 m = lev == 0 ? mirrored(mirC[0], mirD[0], uv, ro) : mirrored(mirC[1], mirD[1], uv, ro); r = r * (1.0 - 0.8 * k) + m * k * 0.85; } }
  r += glow + emitCol * emit * (hasMap ? tc : vec3(1.0)); if (foggy) r = mix(r, fogCol, airAt(eye, vWP));
  if (stage == 1 && !unlit) r = vec3(0.34) * (0.45 + 0.75 * max(dot(N, normalize(vec3(0.35, 0.85, 0.45))), 0.0)); else if (stage > 1 && !unlit) r = c * 0.85;
  o = vec4(r, opaque ? (inkK < 0.0 ? 0.06 : 0.0) : a); }  // ink < 0: a small mark keeps the pen away from it (embers, sparks)
)";
inline const char* DEPTH_VS = GLV R"(
layout(location = 0) in vec3 p; layout(location = 2) in vec2 uv; layout(location = 3) in mat4 inst; uniform mat4 M, VP; uniform bool isInst; out vec2 vUv; void main(){ vUv = uv; gl_Position = VP * (isInst ? M * inst : M) * vec4(p, 1.0); }
)";
inline const char* DEPTH_FS = GLV R"(
in vec2 vUv; uniform sampler2D map; uniform float alphaTest; void main(){ if (alphaTest > 0.0 && texture(map, vec2(vUv.x, 1.0 - vUv.y)).a < alphaTest) discard; }
)";
// ------------------------------------------------------------------ sky
inline const char* QUAD_VS = GLV R"(
out vec2 vUv; uniform float z; void main(){ vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0); vUv = p * 0.5 + 0.5; gl_Position = vec4(p, z, 1.0); }
)";
inline const char* SKY_FS = R"(
in vec2 vUv; out vec4 o; uniform mat4 invVP; uniform vec3 eye; uniform vec4 under;
void main(){ vec4 h = invVP * vec4(vUv * 2.0 - 1.0, 1.0, 1.0); vec3 v = normalize(h.xyz / h.w - eye); float y = clamp(v.y, 0.0, 1.0); vec3 k = skyGrad(y);
  if (clouds > 0.0 && v.y > 0.02) { // soft blurred banks: noise in 3D along the view direction, so nothing stretches and there is no seam
    vec3 p = vec3(v.x, v.y * 3.4, v.z) * 2.9 + vec3(3.7 + skyT * 0.006, 1.9, 8.2); float wv = vn3(p * 1.3 + 4.0), f = vn3(p + wv * 0.9) * 0.55 + vn3(p * 2.1 + wv + 7.0) * 0.28 + vn3(p * 4.3 + 2.0) * 0.12 + vn3(p * 9.0) * 0.05; float m = smoothstep(0.60 - clouds * 0.24, 0.90 - clouds * 0.16, f) * smoothstep(0.02, 0.26, v.y); vec3 w = mix(mix(vec3(0.86, 0.92, 1.0), sunCol, 0.12), skyA * 0.75 + 0.02, dark); if (under.w > 0.0) { w = mix(w, under.rgb, under.w * smoothstep(0.95, 0.45, f) * smoothstep(1.15, 0.5, v.y)); m = smoothstep(0.46, 0.66, f) * smoothstep(0.02, 0.2, v.y); } k = mix(k, w * mix(0.86, 1.0, smoothstep(0.6, 0.95, f)), m * mix(0.5, 0.85, dark) * (stars > 0.0 ? 0.3 : 1.0)); }
  if (bank.w > 0.0) { vec3 e = v - bank.xyz, r = normalize(cross(bank.xyz, vec3(0.0, 1.0, 0.001))), q = cross(r, bank.xyz); vec2 p = vec2(dot(e, r) * 1.5, dot(e, q)); float f = fb(p * 3.4 + 4.0), m = smoothstep(0.62, 0.0, length(p) + (f - 0.5) * 0.9); k = mix(k, vec3(0.93, 0.94, 1.0), m * bank.w); }
  if (stars > 0.0) { vec2 q = v.xy / max(0.2, abs(v.z) + 0.3) * 60.0; float s = h21(floor(q)); k += stars * step(0.985, s) * smoothstep(0.35, 0.0, length(fract(q) - 0.5)) * vec3(0.9, 0.95, 1.2) * (0.5 + s * 0.5); }
  if (moon > 0.0) { float m = dot(v, moonDir); k = mix(k, vec3(1.7, 1.75, 1.9), smoothstep(0.9986, 0.9989, m)); k += vec3(0.25, 0.32, 0.55) * pow(max(m, 0.0), 260.0) * 0.8; }
  k += sunCol * pow(max(dot(v, sunDir), 0.0), 40.0) * (stars > 0.0 ? 0.0 : 0.16);
  if (mistR.w > 0.0) k = mix(k, fogCol, max(mistR.w * exp(-y * mix(7.0, 0.1, mistR.w)), 0.0)); if (mistR.x > 0.0) k = mix(k, fogCol, lowFog(eye, eye + v * min(400.0, mistR.z * 6.0 / max(y, 0.001)))); o = vec4(k, 1.0); }
)";
// ------------------------------------------------------------------ fire with depth, marched through the finished scene
inline const char* FIRE_FS = R"(
in vec2 vUv; out vec4 o; uniform sampler2D tD; uniform sampler3D nz; uniform mat4 invVP; uniform vec3 eye, fwd, lo, hi, cA, cV, cE; uniform vec4 P[20]; uniform float sig[20]; uniform vec4 poolA, poolB; uniform vec4 T; uniform float seed, sc, life, lampN;
uniform int kind; uniform vec3 smokeCol, glowCol, sunK, up, low, tint; uniform vec4 lampP[8], lampC[8];
// T: seconds since it started, how far the front is (0..1 of the length), how far the tail is, brightness. P: place and radius; sig: length so far counted in radii. sc: size of its curls against a one metre fire
float n3(vec3 p){ return texture(nz, p).r; }
float curl(vec3 q){ return (n3(q) - 0.5) + 0.5 * (n3(q * 2.1 + 0.17) - 0.5) + 0.28 * (n3(q * 4.3 + 0.41) - 0.5) + 0.13 * (n3(q * 9.1 + 0.73) - 0.5); }
vec3 body(vec3 p){  // how deep inside (> 0 is matter), share of the way, how hot
  if (kind == 2) { float a = T.x, R = poolA.w * (1.0 - 0.94 * exp(-6.5 * a)) * (1.0 + 0.10 * a); vec3 d = p - poolA.xyz - vec3(0.0, R * (0.25 + 0.22 * a), 0.0); float e = length(d) / R; if (e > 1.9) return vec3(-1.0, 0.0, 0.0); vec3 q = d / R * 0.17 + seed; q.y -= a * 0.035; q += (n3(q * 0.6 + 0.3) - 0.5) * 0.12; float n = curl(q), h = 1.0 - e - 2.0 * n - 2.6 * max(a / life - 0.35, 0.0); return vec3(h, 0.0, (h * 1.5 + 0.10 - 0.9 * n) * exp(-1.9 * a) * (1.0 + 1.4 * exp(-9.0 * a)) - 0.10 * smoothstep(0.2, 1.0, a)); }
  float u = 0.0, best = 9e9; for (int i = 0; i < 20; i += (i == 18 ? 1 : 3)) { vec3 e = p - P[i].xyz; float w = dot(e, e); if (w < best) { best = w; u = float(i) / 19.0; } }  // nearest of a few points, then slide along the smooth curve
  vec3 dv, tg; for (int i = 0; i < 4; i++) { dv = p - mix(mix(cA, cV, u), mix(cV, cE, u), u); tg = 2.0 * mix(cV - cA, cE - cV, u); u = clamp(u + dot(dv, tg) / max(dot(tg, tg), 1e-6), 0.0, 1.0); } dv = p - mix(mix(cA, cV, u), mix(cV, cE, u), u); tg = 2.0 * mix(cV - cA, cE - cV, u);
  int at = int(min(u * 19.0, 18.0)); float k = u * 19.0 - float(at), R = mix(P[at].w, P[at + 1].w, k), s = mix(sig[at], sig[at + 1], k), b = length(dv) / R;
  float heat = -1.0;
  if (b < 2.4) { vec3 f = normalize(tg), x = normalize(cross(f, vec3(0.31, 0.2, 0.93))), y = cross(f, x); vec3 q = vec3(dot(dv, x), dot(dv, y), 0.0) / (R + 0.10 * sc); q.z = s * 0.62 - T.x * 7.0; q = q * 0.105 + seed; float w = n3(q * 0.5 + 0.3) - 0.5; q += w * 0.10; float n = curl(q);
    if (kind == 1) { heat = 1.0 - b - 2.0 * n * smoothstep(0.0, 0.10, u + 0.04) - 0.5 * smoothstep(0.6, 1.0, u); } else heat = 1.0 - b - 1.75 * n * smoothstep(0.0, 0.12, u + 0.03);
    heat -= 6.0 * max(u - T.y, 0.0) + 6.0 * max(T.z - u, 0.0); }
  if (poolA.w > 0.0) { vec3 d = p - poolA.xyz; float e = length(vec3(d.x / poolA.w, max(d.y, 0.0) / poolB.x, d.z / (poolA.w * 0.85))); if (e < 1.9) { vec3 q = vec3(d.x, d.y - T.x * 3.4 * sc, d.z) * vec3(0.13, 0.085, 0.13) / sc + seed + 0.5; q += (n3(q * 0.6) - 0.5) * 0.13; float n = curl(q); heat = max(heat, (1.0 - e) * 1.15 - 1.75 * n - 3.0 * (1.0 - poolB.y)); } }
  return vec3(heat, u, heat); }
vec3 tone(float h){  // red skin, orange body, yellow core. A tint keeps the same steps in another colour
  if (tint.r >= 0.0) { vec3 c = mix(tint * tint * 0.45, tint, smoothstep(0.0, 0.32, h)); return mix(c, mix(tint, vec3(1.0), 0.75), smoothstep(0.40, 1.05, h)); }
  vec3 c = mix(vec3(0.52, 0.006, 0.001), vec3(0.86, 0.036, 0.001), smoothstep(0.0, 0.10, h)); c = mix(c, vec3(1.0, 0.15, 0.002), smoothstep(0.08, 0.25, h)); c = mix(c, vec3(1.0, 0.38, 0.006), smoothstep(0.22, 0.50, h)); return mix(c, vec3(1.0, 0.66, 0.030), smoothstep(0.45, 0.90, h)); }
float glowing(float h){ return 0.95 + 9.0 * pow(h, 1.35); }
vec3 smoke(vec3 p, vec3 b){  // lit from the sun side, dark inside, warm where a lamp or a crater is near
  float d1 = body(p + sunDir * 0.30 * sc).x, d2 = body(p + vec3(0.0, 0.34 * sc, 0.0)).x, s = exp(-3.4 * max(d1 + 0.12, 0.0)), a = exp(-2.2 * max(d2 + 0.15, 0.0)); vec3 l = sunK * s * 0.8 + mix(low, up, 0.35 + 0.65 * a) * (0.45 + 0.75 * a);
  for (int i = 0; i < int(lampN); i++) { vec3 L = lampP[i].xyz - p; float d = length(L), w = clamp(1.0 - pow(d / lampP[i].w, 4.0), 0.0, 1.0); vec3 k = lampC[i].rgb * pow(max(d, 0.5), -1.8) * w * w; l += k / (1.0 + 0.5 * max(k.r, max(k.g, k.b))) * 0.5; }
  vec3 pq = (p - vec3(0.0, T.x * 1.1 * sc, 0.0)) / sc; float g = kind == 1 ? 0.55 * n3(pq * 0.13 + seed + 0.6) + 0.45 * n3(pq * 0.37 + seed) : 0.5; vec3 k = smokeCol * mix(0.22, 1.75, smoothstep(0.38, 0.62, g)); l += (kind == 2 ? vec3(1.25, 1.12, 1.2) : vec3(0.30, 0.29, 0.34)) * (0.10 + 1.0 * a * a + 0.35 * s) * (1.0 - smoothstep(0.3, 1.6, max(l.r, max(l.g, l.b))));  // never a black hole: smoke always catches a little light
  return k * l + glowCol * (kind == 1 ? pow(max(1.0 - b.y * 1.9, 0.0), 2.0) * (0.10 + 0.55 * smoothstep(0.45, 0.0, b.x)) * mix(0.35, 1.25, smoothstep(0.35, 0.62, g)) : 0.0); }
void main(){ vec4 h = invVP * vec4(vUv * 2.0 - 1.0, 1.0, 1.0); vec3 v = normalize(h.xyz / h.w - eye), iv = 1.0 / v, a = (lo - eye) * iv, b = (hi - eye) * iv, mn = min(a, b), mx = max(a, b); float t0 = max(max(mn.x, max(mn.y, mn.z)), 0.0), t1 = min(mx.x, min(mx.y, mx.z)), dep = 1.0 / iz(tD, vUv) / max(dot(v, fwd), 0.1); t1 = min(t1, dep); if (t1 <= t0) discard;
  float fine = 0.085 * sc, t = t0 + fine * ign(gl_FragCoord.xy), tr = 1.0, first = -1.0; vec3 c = vec3(0.0);
  for (int i = 0; i < 150 && t < t1 && tr > 0.015; i++) { vec3 p = eye + v * t; vec3 bd = body(p); float heat = bd.x; if (heat < -0.45) { t += 0.26 * sc; continue; }
    if (heat > 0.0) { if (first < 0.0) first = t; vec3 e; float dn;
      if (kind == 0) { float over = body(p + vec3(-0.10, 0.22, 0.12) * sc).x, sh = clamp(0.92 + 0.75 * (heat - over), 0.60, 1.30); dn = smoothstep(0.0, 0.16, heat) * (2.4 + 10.0 * heat); e = tone(heat) * glowing(heat) * mix(sh, 1.0, smoothstep(0.45, 1.0, heat)); }
      else { dn = smoothstep(0.0, 0.10, heat) * (3.0 + 9.0 * heat) * (kind == 1 ? pow(1.0 - smoothstep(0.45, 1.0, bd.y), 1.5) : 1.0 - smoothstep(0.55, 1.0, T.x / life)); e = smoke(p, bd); if (kind == 2 && bd.z > 0.0) e = mix(e, tone(bd.z) * glowing(bd.z), smoothstep(0.0, 0.14, bd.z)); }
      float al = 1.0 - exp(-dn * fine / sc); c += tr * al * e; tr *= 1.0 - al; } t += fine; }
  float al = 1.0 - tr; if (al < 0.004) discard; c *= T.w; if (kind == 1) c = mix(c, fogCol * al, airAt(eye, eye + v * first)); o = vec4(c, al); }
)";
// ------------------------------------------------------------------ picture finishing
inline const char* LIN = R"(uniform float near, far; float iz(sampler2D t, vec2 u){ float d = texture(t, u).r; return (far - d * (far - near)) / (near * far); }
)";
inline const char* AO_FS = R"(
in vec2 vUv; out vec4 o; uniform sampler2D tD; uniform vec2 px; uniform float fov, deep;
float gather(float c, float gx, float gy, float metres, float maxR, float phi){ float R = clamp(metres * fov * c, 3.0 * px.y, maxR), s0 = 0.0; for (int i = 0; i < 16; i++) { vec2 v = vogel(i, 16.0, phi); vec2 d = vec2(v.x * px.x / px.y, v.y) * R; float e = c + gx * d.x / px.x + gy * d.y / px.y, s = iz(tD, vUv + d); float zz = (1.0 / max(e, 1e-5) - 1.0 / max(s, 1e-5)) / metres; s0 += smoothstep(0.12, 0.9, zz) * (1.0 - smoothstep(2.2, 5.0, zz)); } return s0 / 16.0; }
void main(){ float c = iz(tD, vUv), z = 1.0 / c; if (z > far * 0.9) { o = vec4(1.0); return; } float gx = (iz(tD, vUv + vec2(px.x, 0.0)) - iz(tD, vUv - vec2(px.x, 0.0))) * 0.5, gy = (iz(tD, vUv + vec2(0.0, px.y)) - iz(tD, vUv - vec2(0.0, px.y))) * 0.5;
  float phi = ign(gl_FragCoord.xy) * 6.2831; float a = gather(c, gx, gy, 0.16, 0.045, phi), b = gather(c, gx, gy, 0.6, 0.11, phi + 1.7); float big = deep > 0.0 ? gather(c, gx, gy, 1.5, 0.20, phi + 3.1) : 0.0; o = vec4(vec3(mix(clamp(1.0 - a * 0.75 - b * (0.42 + 0.25 * deep) - big * 0.55 * deep, 0.0, 1.0), 1.0, smoothstep(14.0, 32.0, z))), 1.0); }  // far off the depth is too coarse for it: it drew a dark band along the horizon
)";
inline const char* AOB_FS = R"(
in vec2 vUv; out vec4 o; uniform sampler2D t, tD; uniform vec2 dir; void main(){ float c = iz(tD, vUv), s = 0.0, w = 0.0; for (int i = -4; i <= 4; i++) { vec2 u = vUv + dir * float(i); float k = exp(-float(i * i) * 0.10) * step(abs(iz(tD, u) / c - 1.0), 0.05); s += texture(t, u).r * k; w += k; } o = vec4(vec3(s / max(w, 1e-4)), 1.0); }
)";
inline const char* PRE_FS = GLV R"(
in vec2 vUv; out vec4 o; uniform sampler2D t; uniform float expo, thr; void main(){ vec4 k = texture(t, vUv); vec3 c = min(k.rgb * expo, vec3(9.0)) * (1.0 - clamp(k.a, 0.0, 1.0)); float m = max(c.r, max(c.g, c.b)); o = vec4(c * max(m - thr, 0.0) / max(m, 1e-4), 1.0); }
)";
inline const char* BLUR_FS = GLV R"(
in vec2 vUv; out vec4 o; uniform sampler2D t; uniform vec2 dir; void main(){ vec3 c = texture(t, vUv).rgb * 0.227027; c += (texture(t, vUv + dir * 1.384615).rgb + texture(t, vUv - dir * 1.384615).rgb) * 0.316216; c += (texture(t, vUv + dir * 3.230769).rgb + texture(t, vUv - dir * 3.230769).rgb) * 0.070270; o = vec4(c, 1.0); }
)";
inline const char* FINAL_FS = R"(
in vec2 vUv; out vec4 o; uniform sampler2D t, tD, tAO, b1, b2, b3, tCap; uniform vec4 capR; uniform vec3 airK; uniform float capOn, soft, expo, sat, bloomK, vig, inkK, fade, flash, lift, aoK; uniform vec2 px, shade; uniform vec3 inkCol, aoCol; uniform float bounce, hotK, filmK, now, deep; uniform vec4 heatR[4];
vec3 enc(vec3 c){ return mix(c * 12.92, 1.055 * pow(max(c, 0.0), vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }
vec3 aces(vec3 c){ c /= 0.6; c = vec3(dot(c, vec3(0.59719, 0.35458, 0.04823)), dot(c, vec3(0.07600, 0.90834, 0.01566)), dot(c, vec3(0.02840, 0.13383, 0.83777))); c = (c * (c + 0.0245786) - 0.000090537) / (c * (0.983729 * c + 0.4329510) + 0.238081); return clamp(vec3(dot(c, vec3(1.60475, -0.53108, -0.07367)), dot(c, vec3(-0.10208, 1.10813, -0.00605)), dot(c, vec3(-0.00327, -0.07276, 1.07602))), 0.0, 1.0); }
// Colours that glow keep their hue instead of washing out to cream: each channel runs into its own soft ceiling
vec3 vivid(vec3 c){ c = pow(max(c, 0.0), vec3(1.10)) * 1.12; return mix(c, 1.0 - 0.32 * exp(-(c - 0.68) / 0.32), step(0.68, c)); }
vec3 develop(vec3 c, out float glow){ glow = 0.0; vec3 s = aces(c); if (hotK + filmK <= 0.0) return s; float m = max(c.r, max(c.g, c.b)), k = 1.0 - min(c.r, min(c.g, c.b)) / max(m, 1e-4); glow = hotK * smoothstep(0.10, 0.50, m) * smoothstep(0.55, 0.88, k); return mix(s, vivid(c), max(filmK, glow)); }
// Hot air shivers above a fire, only in front of what stands behind it
vec2 shiver(vec2 p){ if (hotK <= 0.0) return p; vec2 a = vec2(0.0); float z = iz(tD, p); for (int i = 0; i < 4; i++) { if (heatR[i].z <= 0.0) continue; vec2 d = (p - heatR[i].xy) * vec2(px.y / px.x, 1.0) / heatR[i].z; d.y *= d.y > 0.0 ? 0.6 : 1.6; float g = exp(-1.6 * dot(d, d)) * (1.0 - smoothstep(0.9, 1.05, z / heatR[i].w)); float f = 7.0 / heatR[i].z; a += g * heatR[i].z * vec2(sin(p.y * f - now * 11.0 + 2.0 * sin(p.x * f * 0.7 + now * 3.0)), 0.6 * sin(p.x * f * 1.2 + p.y * f * 0.5 - now * 9.0)); } return p + a * 0.0042 * vec2(px.x / px.y, 1.0); }
vec3 one(vec2 p){ vec4 k = texture(t, p); float card = clamp(k.a, 0.0, 1.0); vec3 c = k.rgb; float ao = mix(1.0, texture(tAO, p).r, aoK); c *= mix(vec3(1.0), mix(aoCol, vec3(1.0), ao), 1.0 - card);
  if (bounce > 0.0) { vec3 far3 = vec3(0.0); for (int i = 0; i < 12; i++) far3 += texture(b3, p + vogel(i, 12.0, 0.7) * vec2(0.20, 0.1125)).rgb; c *= 1.0 + bounce * (far3 / 12.0 * 3.2 + texture(b3, p).rgb * 0.8) / (1.0 + 0.35 * dot(c, vec3(1.0))); }
  float z = iz(tD, p), l = iz(tD, p - vec2(px.x, 0.0)), r = iz(tD, p + vec2(px.x, 0.0)), u = iz(tD, p + vec2(0.0, px.y)), d = iz(tD, p - vec2(0.0, px.y)); float e = max(l + r - 2.0 * z, u + d - 2.0 * z) / max(z, 1e-5);  // > 0 on the far side of an edge
  vec2 toNear = vec2(r - l, u - d); float side = dot(-toNear / max(length(toNear), 1e-9), shade);  // which side of the nearer thing this edge is on: 1 = in the shade, -1 = toward the sun
  float lit2 = iz(tD, p - shade * px * 2.0), far2 = iz(tD, p + shade * px * 2.0), e2 = lit2 > far2 ? (lit2 + far2 - 2.0 * z) / max(z, 1e-5) : 0.0;  // and a second row of ink on the shade side only
  float ink = max(smoothstep(0.012, 0.05, e) * mix(0.34, 1.0, smoothstep(-0.6, 0.5, side)), smoothstep(0.03, 0.09, e2) * 0.9) * inkK * (1.0 - smoothstep(18.0, 60.0, 1.0 / max(z, 1e-5))) * (1.0 - airK.x * (1.0 - exp(-max(1.0 / max(z, 1e-5) - airK.z, 0.0) / airK.y))); float nb = max(max(texture(t, p - vec2(px.x, 0.0)).a, texture(t, p + vec2(px.x, 0.0)).a), max(texture(t, p + vec2(0.0, px.y)).a, texture(t, p - vec2(0.0, px.y)).a)); ink *= 1.0 - clamp(max(card, nb) * 30.0, 0.0, 1.0); c = mix(c, inkCol, ink);
  if (deep > 0.0) { float q = min(l + r - 2.0 * z, u + d - 2.0 * z) / max(z, 1e-5); c *= 1.0 + 0.55 * deep * smoothstep(0.0012, 0.010, -q) * (1.0 - clamp(max(card, nb) * 30.0, 0.0, 1.0)) * (1.0 - smoothstep(8.0, 20.0, 1.0 / max(z, 1e-5))); }  // edges that stand toward us are worn bright
  vec3 bl = texture(b1, p).rgb + texture(b2, p).rgb * 0.7 + texture(b3, p).rgb * 0.7; float glow; vec3 s = develop(c * expo, glow); float Y = dot(s, vec3(0.2126, 0.7152, 0.0722)); s = clamp(mix(vec3(Y), s, mix(sat, max(sat, 1.06), glow)), 0.0, 1.0);
  if (deep > 0.0) { vec3 e = sqrt(s); e = mix(e, e * e * (3.0 - 2.0 * e), 0.50 * deep) * (1.0 - 0.05 * deep); float m = max(e.r, max(e.g, e.b)), lo = min(e.r, min(e.g, e.b)), y = dot(e, vec3(0.2126, 0.7152, 0.0722)); e = max(mix(vec3(y), e, 1.0 + deep * 0.20 * (1.0 - (m - lo))), 0.0); e += deep * vec3(0.010, -0.006, 0.030) * (1.0 - smoothstep(0.0, 0.45, y)); e *= mix(vec3(1.0), vec3(1.035, 1.0, 0.94), deep * smoothstep(0.35, 0.85, y)); s = e * e; }  // darker darks, fuller colours, warm lights against cool shade
  c = mix(s, c, card); c = 1.0 - (1.0 - clamp(c, 0.0, 1.0)) * exp(-bl * bloomK * mix(1.0, 0.45, card)); return enc(clamp(c, 0.0, 1.0)); }
uniform vec3 lens;
float blurAt(vec2 p){ float z = 1.0 / max(iz(tD, p), 1e-5), d = max(abs(z - lens.y) - lens.z, 0.0); return lens.x * (z > lens.y ? d / (d + lens.y * 0.8) : min(1.6 * d / max(z, 0.2), 2.2)); }
/** Every point spreads over a disc as large as it is out of focus. What is sharp never smears into what is not; blurred things near the lens lie over everything. */
vec3 throughLens(vec2 p, vec3 sharp){ float me = blurAt(p), zMe = iz(tD, p), R = me; vec2 a = vec2(px.x / px.y, 1.0); for (int i = 0; i < 32; i++) { vec2 q = p + vogel(i, 32.0, 0.4) * a * lens.x * 2.2; if (iz(tD, q) > zMe) R = max(R, blurAt(q)); } if (R < px.y * 0.7) return sharp;
  float turn = 6.2832 * fract(52.9829 * fract(dot(gl_FragCoord.xy, vec2(0.06711, 0.00584)))), n = 1.0, m = 0.0; vec3 s = sharp, f = vec3(0.0); for (int i = 0; i < 56; i++) { vec2 o = vogel(i, 56.0, turn) * R, q = p + o * a; float d = length(o), c = blurAt(q), zq = iz(tD, q); bool front = zq > zMe * 1.02; float w = smoothstep(d - px.y, d + px.y, front ? c : me); if (w <= 0.0) continue; vec3 k = one(q); if (front) { f += k * w; m += w; continue; } w *= 1.0 + 1.5 * smoothstep(0.75, 1.0, min(k.r, min(k.g, k.b))); s += k * w; n += w; } return mix(s / n, f / max(m, 1e-3), clamp(m / 56.0, 0.0, 1.0)); }
void main(){ vec2 h = px * (0.25 + soft * smoothstep(20.0, 110.0, 1.0 / max(iz(tD, vUv), 1e-5)));  // far things a touch softer
  vec2 at = shiver(vUv); vec3 c = 0.25 * (one(at + h) + one(at - h) + one(at + vec2(h.x, -h.y)) + one(at + vec2(-h.x, h.y))); if (lens.x > 0.0) c = throughLens(at, c); c += lift * pow(1.0 - c, vec3(7.0)); vec2 q = vUv - 0.5; c *= 1.0 - vig * smoothstep(0.25, 0.75, dot(q, q) * 1.6); c = mix(c, vec3(1.0), flash); c *= fade;
  if (capOn > 0.5 && vUv.y >= capR.y && vUv.y <= capR.w) { vec4 g = texture(tCap, vec2(vUv.x, 1.0 - (vUv.y - capR.y) / (capR.w - capR.y))); c = c * (1.0 - g.a) + g.rgb; } o = vec4(c, 1.0); }
)";
}  // namespace rk::glsl
