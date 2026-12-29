// Dibuja el arte del plugin: esculturas de plastilina sobre papel blanco, hechas con funciones de distancia.
// g++ -O3 -ffast-math -march=native -std=c++20 -pthread plastilina.cpp -o plastilina && ./plastilina <carpeta>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <thread>
#include <vector>
struct V { float x, y, z; };
static V operator+ (V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static V operator- (V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static V operator* (V a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static float dot (V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len (V a) { return std::sqrt (dot (a, a)); }
static V norm (V a) { return a * (1.0f / std::max (1e-6f, len (a))); }
static float mixf (float a, float b, float t) { return a + (b - a) * t; }
static V mixv (V a, V b, float t) { return a * (1 - t) + b * t; }
static float hashf (int x, int y, int z) { unsigned h = unsigned (x) * 374761393u + unsigned (y) * 668265263u + unsigned (z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return float ((h ^ (h >> 16)) & 0xffff) / 65535.0f; }
static float noise (V p)
{
    const int i = (int) std::floor (p.x), j = (int) std::floor (p.y), k = (int) std::floor (p.z); float f = p.x - i, g = p.y - j, h = p.z - k;
    f = f * f * (3 - 2 * f); g = g * g * (3 - 2 * g); h = h * h * (3 - 2 * h);
    auto L = [&] (int kk) { return mixf (mixf (hashf (i, j, kk), hashf (i + 1, j, kk), f), mixf (hashf (i, j + 1, kk), hashf (i + 1, j + 1, kk), f), g); };
    return mixf (L (k), L (k + 1), h) * 2 - 1;
}
static float smin (float a, float b, float k) { const float h = std::max (k - std::abs (a - b), 0.0f) / k; return std::min (a, b) - h * h * k * 0.25f; }

struct Prim { int t; V a, b; float r, r2; bool carve = false; }; // 0 elipsoide(a, radios b, giro r) 1 capsula conica 2 caja redondeada 3 aro
struct Obj { std::vector<Prim> p; V col; float k = 4; float x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9; int seed = 0; float rough = 1; int pat = 0; };
constexpr float FX0 = 40, FX1 = 720, FY0 = 80, FY1 = 366;
static float smaxf (float a, float b, float k) { return -smin (-a, -b, k); }
static float prim (const Prim& q, V p)
{
    const V d = p - q.a;
    if (q.t == 0) { const float c = std::cos (q.r), s = std::sin (q.r); const V e { (d.x * c + d.y * s) / q.b.x, (-d.x * s + d.y * c) / q.b.y, d.z / q.b.z };
        const V e2 { e.x / q.b.x, e.y / q.b.y, e.z / q.b.z }; const float k0 = len (e), k1 = len (e2); return k0 * (k0 - 1) / std::max (1e-5f, k1); }
    if (q.t == 1) { const V ba = q.b - q.a; const float h = std::clamp (dot (d, ba) / std::max (1e-6f, dot (ba, ba)), 0.0f, 1.0f); return len (d - ba * h) - mixf (q.r, q.r2, h); }
    if (q.t == 2) { const V e { std::abs (d.x) - q.b.x + q.r, std::abs (d.y) - q.b.y + q.r, std::abs (d.z) - q.b.z + q.r }; const V m { std::max (e.x, 0.f), std::max (e.y, 0.f), std::max (e.z, 0.f) }; return len (m) + std::min (std::max (e.x, std::max (e.y, e.z)), 0.0f) - q.r; }
    if (q.t == 4) { const V e { std::abs (p.x - (FX0 + FX1) / 2) - (FX1 - FX0) / 2, std::abs (p.y - (FY0 + FY1) / 2) - (FY1 - FY0) / 2, std::abs (p.z) - q.b.z }; const float top = q.a.x + q.a.y * std::sin (p.x * q.b.x + q.b.y) + q.a.y * 0.5f * std::sin (p.x * q.b.x * 2.3f + q.b.y * 3);
        return smaxf (smaxf (smaxf (e.x, e.y, 14), e.z, 5), top - p.y, 6); }
    const float l = std::sqrt (d.x * d.x + d.y * d.y) - q.b.x; return std::sqrt (l * l + d.z * d.z) - q.r;
}
static float dist (const Obj& o, V p)
{
    const float bx = std::max ({ o.x0 - p.x, p.x - o.x1, 0.0f }), by = std::max ({ o.y0 - p.y, p.y - o.y1, 0.0f }); const float bb = std::sqrt (bx * bx + by * by); if (bb > 16) return bb;
    float d = 1e9f; for (auto& q : o.p) if (! q.carve) d = smin (d, prim (q, p), o.k);
    for (auto& q : o.p) if (q.carve) d = -smin (-d, prim (q, p), 3.0f);
    if (d < 5) { const V s { p.x + o.seed * 37.1f, p.y - o.seed * 11.3f, p.z + o.seed * 5.0f }; // abolladuras de dedos + huellas
        if (o.pat) d += 0.55f * noise ({ s.x * 0.022f, s.y * 0.30f, 3 }) + 0.35f * noise ({ s.x * 0.06f, s.y * 0.7f, 9 });
        d += o.rough * (0.95f * noise (s * 0.085f) + 0.35f * noise (s * 0.24f));
        const int gx = (int) std::floor (s.x / 46), gy = (int) std::floor (s.y / 46); const V c { gx * 46 + 12 + 22 * hashf (gx, gy, 5), gy * 46 + 12 + 22 * hashf (gx, gy, 8), 0 }; const float fx = s.x - c.x, fy = (s.y - c.y) * 0.72f, qx = fx + 5, qy = fy - 9, rr = std::sqrt (fx * fx + fy * fy), rq = std::sqrt (qx * qx + qy * qy);
        const float mask = std::clamp (1.25f - rr / 11, 0.0f, 1.0f) * (hashf ((int) c.x, (int) c.y, o.seed) > 0.62f ? 1.f : 0.f); d += 0.085f * o.rough * mask * std::sin (rq * 2.7f + noise (s * 0.12f) * 3); }
    return d * 0.82f;
}
struct Scene
{
    std::vector<Obj> o; int seed = 1;
    Obj& add (V col, float k = 4) { o.push_back ({}); o.back().col = col; o.back().k = k; o.back().seed = seed++; return o.back(); }
    void finish() { for (auto& b : o) for (auto& q : b.p) { if (q.carve) continue; if (q.t == 4) { b.x0 = FX0 - 4; b.x1 = FX1 + 4; b.y0 = std::max (FY0, q.a.x - 2 * std::abs (q.a.y)) - 4; b.y1 = FY1 + 4; continue; } float e = q.t == 0 ? std::max (q.b.x, q.b.y) : q.t == 1 ? std::max (q.r, q.r2) : q.t == 2 ? 0 : q.b.x + q.r;
        const float ex = q.t == 2 ? q.b.x : e, ey = q.t == 2 ? q.b.y : e; auto inc = [&] (float x, float y) { b.x0 = std::min (b.x0, x - ex - 3); b.x1 = std::max (b.x1, x + ex + 3); b.y0 = std::min (b.y0, y - ey - 3); b.y1 = std::max (b.y1, y + ey + 3); }; inc (q.a.x, q.a.y); if (q.t == 1) inc (q.b.x, q.b.y); } }
struct Luz { V p, c; float r; }; std::vector<Luz> luces;
    static constexpr int TS = 16, TN = 64; std::vector<std::vector<int>> tiles;
    void mosaicos() { tiles.assign (TN * TN, {}); for (int ty = 0; ty < TN; ++ty) for (int tx = 0; tx < TN; ++tx) for (size_t i = 0; i < o.size(); ++i) { const float X = tx * TS - 64.0f, Y = ty * TS - 64.0f, m = 17; if (o[i].x1 > X - m && o[i].x0 < X + TS + m && o[i].y1 > Y - m && o[i].y0 < Y + TS + m) tiles[ty * TN + tx].push_back ((int) i); } }
    float map (V p, int* id = nullptr) const
    {
        const int tx = std::clamp (int ((p.x + 64) / TS), 0, TN - 1), ty = std::clamp (int ((p.y + 64) / TS), 0, TN - 1); float d = 16; if (id) *id = 0;
        for (int i : tiles[ty * TN + tx]) { const float e = dist (o[i], p); if (e < d) { d = e; if (id) *id = i; } } return d;
    }
};
static Prim E (float x, float y, float z, float rx, float ry, float rz, float rot = 0) { return { 0, { x, y, z }, { rx, ry, rz }, rot, 0 }; }
static Prim C (float x, float y, float z, float x2, float y2, float z2, float r, float r2) { return { 1, { x, y, z }, { x2, y2, z2 }, r, r2 }; }
static Prim B (float x, float y, float z, float hx, float hy, float hz, float r) { return { 2, { x, y, z }, { hx, hy, hz }, r, 0 }; }
static Prim T (float x, float y, float z, float R, float r) { return { 3, { x, y, z }, { R, 0, 0 }, r, 0 }; }
static Prim G (float top, float amp, float freq, float ph, float z) { return { 4, { top, amp, 0 }, { freq, ph, z }, 0, 0 }; } // terreno recortado al cuadro
static Prim cut (Prim p) { p.carve = true; return p; }

static const V kL = norm ({ -0.42f, -0.62f, 0.74f });
static V pintura (int pat, V p); static void render (Scene s, int W, int H, float ox, float oy, float scale, const std::string& path, bool fade = true)
{
    s.mosaicos(); const int w = int (W * scale), h = int (H * scale), ss = 3; std::vector<unsigned char> im ((size_t) w * h * 4); std::vector<std::thread> th; const int nt = 2;
    for (int t = 0; t < nt; ++t) th.emplace_back ([&, t] { for (int y = t; y < h; y += nt) for (int x = 0; x < w; ++x)
    {
        V acc { 0, 0, 0 }; float al = 0;
        for (int k = 0; k < ss; ++k)
        {
            const float jx = (k + 0.5f) / ss, jy = std::fmod (jx * 2 + 0.17f, 1.0f); V p { ox + (x + jx) / scale, oy + (y + jy) / scale, 60 }; int id = -1; bool hit = false;
            for (int i = 0; i < 90 && p.z > 0; ++i) { const float d = s.map (p, &id); if (d < 0.04f) { hit = true; break; } p.z -= std::max (d, 0.03f); }
            V n { 0, 0, 1 };
            if (hit) { const float e = 0.22f; const float d0 = s.map (p); n = norm ({ s.map (p + V { e, 0, 0 }) - d0, s.map (p + V { 0, e, 0 }) - d0, s.map (p + V { 0, 0, e }) - d0 }); } else p.z = 0;
            // sombra suave y oclusion
            float sh = 1; float tt = 1.2f; for (int i = 0; i < 40 && tt < 75; ++i) { const float d = s.map (p + n * 0.5f + kL * tt); sh = std::min (sh, 5.0f * d / tt + 0.25f); if (sh < 0.03f) break; tt += std::clamp (d, 0.8f, 6.0f); } sh = std::clamp (sh, 0.0f, 1.0f); sh = sh * sh * (3 - 2 * sh);
            float ao = 0, sc = 1; for (int i = 1; i <= 5; ++i) { const float hh = i * 2.1f; ao += std::max (0.0f, hh - s.map (p + n * hh)) * sc; sc *= 0.62f; } ao = std::clamp (1 - ao * 0.085f, 0.0f, 1.0f);
            if (hit)
            {
                const float df = std::max (0.0f, dot (n, kL)), sky = 0.5f + 0.5f * n.z; const V hv = norm (kL + V { 0, 0, 1 }); const float sp = std::pow (std::max (0.0f, dot (n, hv)), 22.0f) * 0.13f * sh;
                const V key { 1.0f, 0.95f, 0.87f }, amb { 0.40f, 0.43f, 0.50f }; V c = s.o[(size_t) id].pat ? pintura (s.o[(size_t) id].pat, p) : s.o[(size_t) id].col; const float g = 1 + 0.05f * noise (p * 0.5f); c = c * g;
                const float wrap = std::max (0.0f, (dot (n, kL) + 0.25f) / 1.25f) * 0.15f; const float lit = df * sh * 0.98f + wrap;
                V r { c.x * (key.x * lit + amb.x * ao * sky * 1.12f) + sp, c.y * (key.y * lit + amb.y * ao * sky * 1.12f) + sp, c.z * (key.z * lit + amb.z * ao * sky * 1.12f) + sp }; r.x += 0.04f * c.x * (1 - sh);
                for (auto& L : s.luces) { const V q = L.p - p; const float d2 = dot (q, q) / (L.r * L.r); const float f = (0.35f + 0.65f * std::max (0.0f, dot (n, norm (q)))) * std::exp (-2.2f * d2) ; r.x += L.c.x * f * (c.x + 0.10f); r.y += L.c.y * f * (c.y + 0.07f); r.z += L.c.z * f * (c.z + 0.03f); }
                acc = acc + r; al += 1;
            }
            else { const float a = 1 - (0.62f + 0.38f * sh) * (0.35f + 0.65f * ao); acc = acc + V { 0.10f, 0.075f, 0.11f } * a; al += a; } // solo sombra
        }
        acc = acc * (1.0f / ss); al /= ss; if (fade) { const float m = std::min ({ x, y, w - 1 - x, h - 1 - y }) / (7.0f * scale), f = std::clamp (m, 0.0f, 1.0f); acc = acc * f; al *= f; } unsigned char* q = &im[((size_t) y * w + x) * 4];
        auto enc = [&] (float v) { v = al > 1e-4f ? v / al : 0; return (unsigned char) std::lround (255 * std::pow (std::clamp (v, 0.0f, 1.0f), 1 / 2.2f)); };
        q[0] = enc (acc.x); q[1] = enc (acc.y); q[2] = enc (acc.z); q[3] = (unsigned char) std::lround (255 * std::clamp (al, 0.0f, 1.0f));
    } });
    for (auto& t : th) t.join();
    FILE* f = fopen ((path + ".rgba").c_str(), "wb"); fprintf (f, "%d %d\n", w, h); fwrite (im.data(), 1, im.size(), f); fclose (f); printf ("%s %dx%d\n", path.c_str(), w, h);
}
static V hex (int c) { auto f = [] (int v) { return std::pow (v / 255.0f, 2.2f); }; return { f (c >> 16), f ((c >> 8) & 255), f (c & 255) }; }
const V MOST = hex (0xd9a441), LADR = hex (0xb9573f), MUSG = hex (0x7d8a55), AZUL = hex (0x7391a8), MARR = hex (0x7a5a45), GRIS = hex (0xa39a94), OSC = hex (0x3d3432), ROSA = hex (0xd9a093), CREM = hex (0xeadfcf), NUBE = hex (0xc9d0d6), LLUV = hex (0x8ea6ba);

static V pintura (int pat, V p)
{
    const float st = 0.5f + 0.5f * noise ({ p.x * 0.012f, p.y * 0.16f, 1 }), fi = noise ({ p.x * 0.05f, p.y * 0.55f, 4 });
    if (pat == 1) // cielo: bandas de plastilina arrastradas con el dedo
    {
        const V k[5] = { hex (0x64788f), hex (0x8f8ca2), hex (0xc3979b), hex (0xe5ad8b), hex (0xf3cb93) }; float t = std::clamp ((p.y - 88) / 170 + (st - 0.5f) * 0.42f + fi * 0.05f, 0.0f, 0.999f) * 4; const int i = (int) t; float f = t - i; f = std::clamp ((f - 0.25f) * 2, 0.0f, 1.0f); return mixv (k[i], k[i + 1], f);
    }
    if (pat == 2) return mixv (hex (0x927a86), hex (0x7d6c80), st);                    // lomas lejanas
    if (pat == 3) return mixv (hex (0xc99b57), hex (0xa87a45), std::clamp (st + fi * 0.4f, 0.0f, 1.0f)); // rastrojo
    return mixv (hex (0x5f6a43), hex (0x49482f), std::clamp ((p.y - 296) / 60 + fi * 0.35f, 0.0f, 1.0f)); // pasto
}

using Pts = std::vector<std::pair<float, float>>;
static void coil (Obj& o, const Pts& p, float x, float y, float s, float r) { for (size_t i = 0; i + 1 < p.size(); ++i) o.p.push_back (C (x + p[i].first * s, y + p[i].second * s, r * 0.9f, x + p[i + 1].first * s, y + p[i + 1].second * s, r * 0.9f, r, r)); }
static Pts arc (float cx, float cy, float rx, float ry, float a0, float a1, int n = 12) { Pts p; for (int i = 0; i <= n; ++i) { const float a = (a0 + (a1 - a0) * i / n) * 3.14159f / 180; p.push_back ({ cx + rx * std::cos (a), cy + ry * std::sin (a) }); } return p; }

static void leaf (Scene& s, float x, float y, float r, V c) { auto& o = s.add (c, 3); const float co = std::cos (r), si = std::sin (r); o.p = { E (x, y, 1.6f, 11, 6.5f, 2.6f, r), C (x + 9 * co, y + 9 * si, 1.6f, x + 17 * co, y + 17 * si, 1.4f, 1.6f, 0.8f) }; for (int i = -1; i <= 1; ++i) o.p.push_back (cut (C (x - 7 * co, y - 7 * si, 5.0f, x + 8 * co, y + 8 * si, 5.0f, 0.9f, 0.9f))); }

static Scene fondo()
{
    Scene s; auto R = [i = 0] () mutable { return hashf (++i, 71, 13); };
    // titulo con chorizitos de plastilina (altura x = 1)
    { float x = 215; const float y = 32, k = 25, r = 3.9f; const V cols[] = { LADR, MOST, AZUL, MUSG, MARR };
      int ci = 0; auto L = [&] (std::vector<Pts> st, float adv) { auto& o = s.add (cols[ci++ % 5], 2.5f); const float dy = 1.6f * std::sin (ci * 2.3f); for (auto& p : st) coil (o, p, x, y + dy, k, r); x += adv * k; };
      const Pts bowl = arc (0.42f, 0.58f, 0.42f, 0.42f, 0, 360, 16);
      auto m = [&] { L ({ { { 0, .16f }, { 0, 1 } }, arc (.33f, .5f, .33f, .34f, 180, 360), { { .66f, .5f }, { .66f, 1 } }, arc (.99f, .5f, .33f, .34f, 180, 360), { { 1.32f, .5f }, { 1.32f, 1 } } }, 1.78f); };
      auto e = [&] { L ({ { { .02f, .58f }, { .82f, .56f } }, arc (.42f, .58f, .41f, .42f, 0, -310, 16) }, 1.25f); };
      m(); L ({ { { 0, .2f }, { 0, 1 } }, { { 0, -.22f }, { 0.01f, -.22f } } }, .46f); L ({ bowl, { { .84f, -.4f }, { .84f, 1 } } }, 1.28f);
      L ({ { { 0, .18f }, { .3f, 1 }, { .58f, .35f }, { .86f, 1 }, { 1.16f, .18f } } }, 1.55f); e();
      L ({ { { .66f, .28f }, { .42f, .17f }, { .14f, .24f }, { .1f, .44f }, { .36f, .58f }, { .62f, .7f }, { .62f, .92f }, { .34f, 1.02f }, { .04f, .92f } } }, 1.06f);
      L ({ { { .25f, -.24f }, { .25f, .8f }, { .4f, 1 }, { .62f, .96f } }, { { 0, .2f }, { .56f, .19f } } }, 1.5f); e(); m(); L ({ bowl }, 1.2f); }

    // ---- el cuadro
    { auto& o = s.add (AZUL); o.pat = 1; o.p = { G (0, 0, 0, 0, 4) }; }
    { auto& o = s.add (AZUL); o.pat = 2; o.p = { G (250, 5, 0.011f, 1, 6) }; }
    { auto& o = s.add (AZUL); o.pat = 3; o.p = { G (264, 3, 0.013f, 4, 8) }; }
    // postes que se pierden
{ auto X = [] (int i) { return 300 + i * 52.0f - i * i * 5; }; auto K = [] (int i) { return 1 - i * 0.17f; }; auto Yb = [] (int i) { return 278 - i * 3.0f; };
      for (int i = 0; i < 4; ++i) { const float k = K (i), x = X (i), y = Yb (i); auto& o = s.add (hex (0x6b5148), 1); o.rough = 0.4f; o.p = { C (x, y, 9, x + 1, y - 40 * k, 9, 1.7f * k, 1.4f * k) }; for (float h : { 37.0f, 30.0f }) o.p.push_back (C (x - 6 * k, y - h * k, 9.5f, x + 8 * k, y - h * k, 9.5f, 1.1f * k, 1.1f * k)); }
      for (int i = -1; i < 4; ++i) for (int w = 0; w < 2; ++w) { const float k0 = K (i), k1 = K (i + 1), h = w ? 30 : 37, x0 = X (i) + 7 * k0, y0 = Yb (i) - h * k0 - 1, x1 = X (i + 1) + 7 * k1, y1 = Yb (i + 1) - h * k1 - 1, mx = (x0 + x1) / 2, my = (y0 + y1) / 2 + 4 * k0; auto& o = s.add (hex (0x5a4550), 1); o.rough = 0.2f; o.p = { C (x0, y0, 9, mx, my, 9, 0.75f, 0.75f), C (mx, my, 9, x1, y1, 9, 0.75f, 0.75f) }; } }
    { auto& o = s.add (AZUL); o.pat = 4; o.p = { G (296, 4, 0.010f, 2.4f, 11) }; }
    // hamacas vacias
    { const V m = hex (0xa8493a); auto& o = s.add (m, 3); const float z = 17; o.p = { C (548, 212, z, 670, 210, z, 3.4f, 3.4f), C (548, 212, z, 532, 318, z + 2, 3.2f, 3.2f), C (548, 212, z - 4, 566, 304, z - 5, 2.8f, 2.8f), C (670, 210, z, 688, 318, z + 2, 3.2f, 3.2f), C (670, 210, z - 4, 653, 304, z - 5, 2.8f, 2.8f) };
      auto sw = [&] (float x, float dx, float yb, float tw) { auto& c = s.add (hex (0xb9ada3), 1); c.p = { C (x - 9, 213, z, x - 9 + dx, yb + tw, z + 1, 1.15f, 1.15f), C (x + 9, 213, z, x + 9 + dx, yb - tw, z + 1, 1.15f, 1.15f) }; auto& b = s.add (hex (0x4d6a86), 2); b.p = { C (x - 10 + dx, yb + 1 + tw, z + 1, x + 10 + dx, yb + 1 - tw, z + 1, 2.9f, 2.9f) }; };
      sw (588, 0, 284, 0); sw (633, 13, 279, 3); }
    // farol prendido
    { auto& o = s.add (hex (0x3f3a40), 3); o.p = { C (196, 322, 16, 196, 214, 16, 3.4f, 2.5f), C (196, 214, 16, 206, 199, 17, 2.5f, 2.3f), C (206, 199, 17, 222, 199, 18, 2.3f, 2.3f), E (225, 203, 18, 10, 5, 7), C (196, 322, 16, 196, 325, 16, 6, 6) };
      auto& l = s.add (hex (0xffe2a0), 1); l.rough = 0.4f; l.p = { E (225, 210, 18, 6.5f, 5.5f, 6) }; s.luces.push_back ({ { 225, 214, 34 }, { 2.3f, 1.45f, 0.55f }, 62 }); s.luces.push_back ({ { 222, 318, 40 }, { 0.62f, 0.40f, 0.14f }, 74 }); }
    // arbol y rama
    { auto& t = s.add (hex (0x5f473c), 9); t.p = { C (84, 336, 14, 88, 250, 16, 19, 13), C (88, 250, 16, 80, 160, 15, 13, 9), C (80, 160, 15, 66, 96, 13, 9, 5), C (84, 190, 15, 124, 118, 13, 7, 3.5f), C (84, 334, 13, 58, 344, 11, 9, 4), C (86, 334, 13, 116, 342, 11, 9, 4) };
      const Pts p { { 84, 184 }, { 150, 174 }, { 240, 177 }, { 330, 175 }, { 420, 168 }, { 500, 163 }, { 536, 157 } }; for (size_t i = 0; i + 1 < p.size(); ++i) t.p.push_back (C (p[i].first, p[i].second, 17, p[i + 1].first, p[i + 1].second, 17, 9.0f - i, 8.0f - i));
      t.p.push_back (C (152, 175, 17, 172, 194, 15, 4.4f, 2)); t.p.push_back (C (436, 167, 17, 462, 190, 15, 4, 1.7f)); t.p.push_back (C (490, 163, 17, 512, 138, 15, 3.2f, 1.5f)); }
    // copa: pellizcos de plastilina
    const V hojas[6] = { hex (0xc9572f), hex (0xdd8a2e), hex (0xe3ae3f), hex (0xa83f2c), hex (0xd2702c), hex (0x8f8a3f) };
    auto dab = [&] (float x, float y, float z, float r) { auto& o = s.add (hojas[(int) (R() * 5.99f)], 1); o.rough = 0.5f; o.p = { E (x, y, z, r, r * (0.55f + 0.2f * R()), 3.0f, R() * 3.14f) }; };
    for (int i = 0; i < 250; ++i) { const float a = R() * 6.283f, q = std::sqrt (R()); const bool der = R() > 0.62f; const float x = (der ? 132 : 78) + std::cos (a) * q * (der ? 58 : 52), y = (der ? 108 : 118) + std::sin (a) * q * (der ? 30 : 42); if (y < 72 || x < 26) continue; dab (x, y, 17 + 6 * R(), 6.5f + 3.5f * R()); }
    for (int i = 0; i < 9; ++i) dab (505 + 24 * (R() - 0.3f), 134 + 22 * R(), 19, 5 + 2 * R());
    for (int i = 0; i < 5; ++i) dab (456 + 14 * R(), 186 + 12 * R(), 18, 5 + 2 * R());
    for (int i = 0; i < 5; ++i) dab (166 + 14 * R(), 192 + 9 * R(), 18, 5 + 2 * R());
    // hojas caidas (mas cerca del arbol) y algunas en el aire
    for (int i = 0; i < 80; ++i) { const float q = R(), x = 52 + q * q * 640, y = 306 + 50 * R(); if (x > 206 && x < 432 && y > 316) continue; dab (x, y, 12.5f, 3.4f + 2.4f * R()); }
    for (auto [x, y] : { std::pair { 262.f, 226.f }, { 150.f, 246.f }, { 412.f, 236.f }, { 520.f, 212.f }, { 286.f, 284.f } }) dab (x, y, 12, 5);
    for (int i = 0; i < 70; ++i) { const float x = 50 + R() * 660, y = 312 + R() * 46; if (x > 206 && x < 432) continue; auto& o = s.add (R() > 0.5f ? hex (0x7a8250) : hex (0x6b6a3c), 1); o.rough = 0.3f; const float h = 6 + 5 * R(); o.p = { C (x, y, 11, x - 3, y - h, 13, 1.4f, 0.7f), C (x + 2, y, 11, x + 3.5f, y - h * 0.9f, 13, 1.4f, 0.7f) }; }
    // el ampli, en el pasto
    { const float cx = 474, cy = 312, k = 0.72f; auto X = [&] (float x) { return cx + (x - 672) * k; }; auto Y = [&] (float y) { return cy + (y - 420) * k; };
      auto& b = s.add (hex (0x8a4a35), 5); b.p = { B (cx, cy, 17, 50 * k, 42 * k, 12, 7) }; auto& g = s.add (CREM, 2); g.p = { B (cx, Y (430), 27, 39 * k, 25 * k, 5, 3) }; for (int i = -4; i <= 4; ++i) g.p.push_back (cut (C (X (672 + i * 8.6f), Y (408), 34, X (672 + i * 8.6f), Y (452), 34, 1.8f, 1.8f)));
      auto& a = s.add (OSC, 3); a.p = { C (X (652), Y (376), 18, X (658), Y (366), 19, 2.7f, 2.7f), C (X (658), Y (366), 19, X (686), Y (366), 19, 2.7f, 2.7f), C (X (686), Y (366), 19, X (692), Y (376), 18, 2.7f, 2.7f) };
      const V kc[3] = { MOST, CREM, AZUL }; for (int i = 0; i < 3; ++i) { auto& q = s.add (kc[i], 1); q.rough = 0.4f; q.p = { E (X (642 + i * 15.0f), Y (391), 29, 3.4f, 3.4f, 3.4f) }; } auto& l = s.add (hex (0xff7a4a), 1); l.rough = 0.3f; l.p = { E (X (704), Y (391), 29, 2.7f, 2.7f, 2.7f) }; s.luces.push_back ({ { X (704), Y (391), 34 }, { 1.6f, 0.5f, 0.2f }, 11 }); s.luces.push_back ({ { cx, Y (432), 52 }, { 0.42f, 0.25f, 0.08f }, 40 }); }
    // ---- perillas: tortitas con un surco para la bolita, sobre el papel blanco
    const V k[5] = { MOST, LADR, MUSG, AZUL, GRIS }; const float kx[5] = { 92, 206, 320, 434, 672 };
    for (int i = 0; i < 5; ++i) { auto& o = s.add (k[i], 6); o.rough = 1.2f; o.p = { E (kx[i], 432, 0, 40, 39, 15), E (kx[i] + 1, 432, 0, 37, 37, 16), cut (T (kx[i], 432, 19, 25, 7.0f)) }; }
    s.finish(); return s;
}
static Scene pajaro (bool canta, int v, bool duerme = false) // 80x70, patas en (40,60), mira a la derecha
{
    Scene s; s.seed = 40 + v * 9; auto& b = s.add (AZUL, 9); b.p = { E (37, 39, 11, 20, 16.5f, 13, 0.25f), E (52, 25, 13, 12.5f, 12, 11), C (20, 42, 9, 5, 50 - (canta ? 8 : 0), 7, 6, 3.4f) };
    auto& p = s.add (CREM, 5); p.p = { E (44, 44, 19, 11, 9, 5, 0.4f) }; auto& w = s.add (hex (0x55738c), 4); w.p = { E (29, canta ? 32 : 37, 23, 12, 7, 4, canta ? -0.5f : 0.35f) };
    auto& k = s.add (MOST, 2); if (canta) k.p = { C (62, 21, 14, 72, 15, 14, 3.4f, 1.3f), C (62, 25, 14, 71, 27, 14, 3, 1.2f) }; else k.p = { C (62, 27, 14, 72, 31, 13, 3.8f, 1.4f) };
    auto& e = s.add (OSC, 1); if (canta || duerme) coil (e, arc (55, 22, 3.6f, 3, canta ? 200 : 20, canta ? 340 : 160, 6), 0, 0, 1, 1.1f); else e.p = { E (56, 23, 23.5f, 2.5f, 2.5f, 2) }; if (canta || duerme) for (auto& q : e.p) { q.a.z = 24; q.b.z = 24; }
    auto& f = s.add (MOST, 1); f.p = { C (37, 53, 9, 37, 61, 13, 1.8f, 1.8f), C (45, 53, 9, 45, 61, 13, 1.8f, 1.8f) }; s.finish(); return s;
}
static Scene nido() // 110x44
{
    Scene s; s.seed = 77; for (int i = 0; i < 26; ++i) { const float t = hashf (i, 3, 1), u = hashf (i, 5, 2), y = 12 + (i % 6) * 4.1f, hw = 36 - (i % 6) * 3.6f, x = 55 + (t - 0.5f) * 16; auto& o = s.add (i % 3 == 0 ? hex (0xa98457) : i % 3 == 1 ? hex (0x8c6a48) : hex (0xc2a06c), 2); const float z = 17 + 3 * u - std::abs ((i % 6) - 2.5f), dy = (u - 0.5f) * 5; o.p = { C (x - hw * .85f, y - 3 - dy, z - 6, x, y + 3, z + 3, 2.2f, 2.7f), C (x, y + 3, z + 3, x + hw * .85f, y - 3 + dy, z - 6, 2.7f, 2.2f) }; }
    s.finish(); return s;
}
static Scene nube (bool llueve, int v) // 150x100
{
    Scene s; s.seed = 90 + v * 7; auto& n = s.add (llueve ? LLUV : NUBE, 10); n.p = { E (75, 60, 7, 54, 22, 14), E (46, 50, 9, 25, 23, 16), E (78, 36, 10, 29, 27, 18), E (106, 50, 9, 24, 21, 15) };
    auto& c = s.add (OSC, 1); const float z = 26; auto face = [&] (Pts p) { for (size_t i = 0; i + 1 < p.size(); ++i) c.p.push_back (C (p[i].first, p[i].second, z, p[i + 1].first, p[i + 1].second, z, 1.5f, 1.5f)); };
    if (llueve) { face (arc (63, 47, 5, 4, 200, 340, 6)); face (arc (91, 47, 5, 4, 200, 340, 6)); face (arc (77, 57, 4, 3.4f, 20, 160, 6)); } else { face (arc (62.5f, 44, 5, 3.4f, 15, 165, 6)); face (arc (91.5f, 44, 5, 3.4f, 15, 165, 6)); face ({ { 57, 38 }, { 65, 34.5f } }); face ({ { 89, 34.5f }, { 97, 38 } }); face (arc (77, 60, 5, 3.4f, 200, 340, 6)); }
    for (float x : { 54.0f, 100.0f }) { auto& r = s.add (ROSA, 2); r.p = { E (x, 54, 24.6f, 5, 3.4f, 2.8f) }; }
    s.finish(); return s;
}
int main (int, char** a)
{
    const std::string d = std::string (a[1]) + "/";
    render (fondo(), 760, 530, 0, 0, 2, d + "fondo", false);
    for (int v = 0; v < 3; ++v) { const auto n = std::to_string (v); render (pajaro (false, v), 104, 92, -8, -6, 2, d + "pajaro" + n); render (pajaro (false, v, true), 104, 92, -8, -6, 2, d + "duerme" + n); render (pajaro (true, v), 104, 92, -8, -6, 2, d + "canta" + n); render (nube (false, v), 176, 126, -8, -8, 2, d + "nube" + n); render (nube (true, v), 176, 126, -8, -8, 2, d + "llueve" + n); }
    render (nido(), 130, 70, -10, -10, 2, d + "nido");
    { Scene s; auto& o = s.add (CREM, 3); o.rough = 0.6f; o.p = { E (14, 14, 6, 7.5f, 7.5f, 7) }; s.finish(); render (s, 44, 44, -8, -8, 2, d + "bolita"); }
    for (int on = 0; on < 2; ++on) for (int i = 0; i < 2; ++i) // botones del chorus: sueltos o apretados con la lucecita prendida
    { Scene s; s.seed = 5 + i * 3; auto& o = s.add (on ? (i ? hex (0xd97b3c) : hex (0xe3b341)) : CREM, 4); o.p = { B (30, 40, on ? 3.0f : 8.0f, 19, 23, on ? 5.0f : 8.0f, 6) }; auto& l = s.add (on ? hex (0xff6a3a) : hex (0x8a5a50), 1); l.rough = 0.3f; l.p = { E (30, 9, 3, 4, 4, 4) }; if (on) s.luces.push_back ({ { 30, 9, 12 }, { 1.5f, 0.45f, 0.2f }, 13 });
      s.finish(); render (s, 60, 76, 0, 0, 2, d + "boton" + std::to_string (i + 1) + (on ? "si" : "no")); }
    { Scene s; auto& o = s.add (AZUL, 5); o.rough = 0.5f; o.p = { E (9, 14, 4, 4.4f, 4.8f, 4), C (9, 12, 4, 9, 4.5f, 3, 3, 1) }; s.finish(); render (s, 40, 44, -9, -8, 2, d + "gota"); }
}
