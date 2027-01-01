#include "malam.h"

namespace mc {

void GabungMalam::tambah(const uint8_t *y, int ly, const uint8_t *u, const uint8_t *v, int luv, int lp) {
  U8 a(w, h), b(w / 2, h / 2), c(w / 2, h / 2);
  bagi(h, [&](int s, int z) { for (int j = s; j < z; j++) memcpy(a.b(j), y + (size_t)j * ly, w); });
  bagi(h / 2, [&](int s, int z) { for (int j = s; j < z; j++) { const uint8_t *p = u + (size_t)j * luv, *q = v + (size_t)j * luv; uint8_t *m = b.b(j), *n = c.b(j); for (int i = 0; i < w / 2; i++) { m[i] = p[i * lp]; n[i] = q[i * lp]; } } });
  // Ketajaman diukur pada setengah ukuran supaya derau tidak terhitung tajam.
  double t = 0; for (int j = 8; j < h - 8; j += 8) for (int i = 8; i < w - 8; i += 4) { auto r = [&](int x, int q) { return a(x, q) + a(x + 1, q) + a(x, q + 1) + a(x + 1, q + 1); }; int l = 4 * r(i, j) - r(i - 4, j) - r(i + 4, j) - r(i, j - 4) - r(i, j + 4); t += (double)l * l; }
  if (pantau) kumpulkan(a, b, c);
  Y.push_back(std::move(a)); U.push_back(std::move(b)); V.push_back(std::move(c)); tajamnya.push_back((float)t);
}

static F32 kotakkan(const U8 &a, int q) { F32 o(a.w / q, a.h / q); float s1 = 1.f / (q * q); bagi(o.h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < o.w; x++) { int s0 = 0; for (int j = 0; j < q; j++) { const uint8_t *p = a.b(y * q + j) + x * q; for (int i = 0; i < q; i++) s0 += p[i]; } o(x, y) = s0 * s1; } }); return o; }
void GabungMalam::kumpulkan(const U8 &y, const U8 &u, const U8 &v) {
  F32 a = kotakkan(y, 4), b = kotakkan(u, 2), c = kotakkan(v, 2);
  if (!nk) { k0 = a; kY = std::move(a); kU = std::move(b); kV = std::move(c); nk = 1; return; }
  // Goyangan tangan diluruskan kasar dengan satu geseran untuk seluruh gambar.
  auto nilai = [&](int dx, int dy, int lg) { double t = 0; int n = 0; for (int j = 16; j < a.h - 16; j += lg) for (int i = 16; i < a.w - 16; i += lg) { float d = a.jepit(i + dx, j + dy) - k0(i, j); t += std::min(std::fabs(d), 24.f); n++; } return t / std::max(1, n); };
  int bx = 0, by = 0; double bs = nilai(0, 0, 6) * 0.995; for (int l : {4, 2, 1}) { int ox = bx, oy = by, r = l == 4 ? 3 : 1; for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { if (!i && !j) continue; double t = nilai(ox + i * l, oy + j * l, 6); if (t < bs) { bs = t; bx = ox + i * l; by = oy + j * l; } } }
  bagi(a.h, [&](int s, int z) { for (int j = s; j < z; j++) for (int i = 0; i < a.w; i++) { kY(i, j) += a.jepit(i + bx, j + by); kU(i, j) += b.jepit(i + bx, j + by); kV(i, j) += c.jepit(i + bx, j + by); } }); nk++;
}
bool GabungMalam::intip(int dari, float cerah, vector<uint8_t> &out, int &iw, int &ih) const {
  if (!nk) return false; iw = kY.w; ih = kY.h; out.assign((size_t)iw * ih * 4, 255); float s1 = 1.f / nk; double lg = 0; int c = 0; for (size_t i = 0; i < kY.d.size(); i += 7) { lg += std::log(keLinear(std::min(1.f, kY.d[i] * s1 / 255)) + 6e-4f); c++; } lg = std::exp(lg / std::max(1, c));
  float naik = std::min(22.f, std::max(1.f, (float)std::pow(0.17 / lg, 0.78))) * cerah; naik = 1 + (naik - 1) * (0.12f + 0.88f * std::min(1.f, nk / (float)std::max(1, dari)));
  F32 u, v; halus(kU, u, 2.5f); halus(kV, v, 2.5f);
  bagi(ih, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < iw; x++) { size_t i = (size_t)y * iw + x; float g = kY.d[i] * s1, U0 = u.d[i] * s1 - 128, V0 = v.d[i] * s1 - 128, j = g * g / (g * g + 40.f), q[3] = {g + 1.402f * V0 * j, g - (0.344f * U0 + 0.714f * V0) * j, g + 1.772f * U0 * j}; for (int k = 0; k < 3; k++) { float l = keLinear(std::min(1.f, std::max(0.f, q[k] / 255))) * naik; l = l * (1 + l / 6.f) / (1 + l * 0.86f); out[i * 4 + k] = (uint8_t)std::lround(keSandi(std::min(1.f, l)) * 255); } } });
  return true;
}

using I16 = Bidang<int16_t>;
static I16 setengah(const U8 &a) { I16 o(a.w / 2, a.h / 2); bagi(o.h, [&](int s, int z) { for (int y = s; y < z; y++) { const uint8_t *p = a.b(y * 2), *q = a.b(y * 2 + 1); int16_t *r = o.b(y); for (int x = 0; x < o.w; x++) r[x] = (int16_t)(p[2 * x] + p[2 * x + 1] + q[2 * x] + q[2 * x + 1]); } }); return o; }
static I16 seperempat(const I16 &a) { I16 o(a.w / 4, a.h / 4); bagi(o.h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < o.w; x++) { int v = 0; for (int j = 0; j < 4; j++) { const int16_t *p = a.b(y * 4 + j) + x * 4; v += p[0] + p[1] + p[2] + p[3]; } o(x, y) = (int16_t)(v >> 4); } }); return o; }

struct Gerak { float x = 0, y = 0; };
using Medan = Bidang<Gerak>;
static const int P = 16;

static inline int beda(const I16 &a, const I16 &b, int x, int y, int dx, int dy, int batas) {
  int s = 0; int bx = x + dx, by = y + dy;
  if (bx >= 0 && by >= 0 && bx + P <= b.w && by + P <= b.h) { for (int j = 0; j < P; j++) { const int16_t *p = a.b(y + j) + x, *q = b.b(by + j) + bx; int t = 0; for (int i = 0; i < P; i++) t += std::abs(p[i] - q[i]); s += t; if (s >= batas) return s; } return s; }
  for (int j = 0; j < P; j++) for (int i = 0; i < P; i++) s += std::abs(a(x + i, y + j) - b.jepit(bx + i, by + j)); return s;
}
static Medan cariGerak(const I16 &a, const I16 &b, const Medan *awal, float skala, int jari, float derau) {
  int gw = std::max(1, a.w / P), gh = std::max(1, a.h / P); Medan m(gw, gh);
  bagi(gh, [&](int s, int z) { for (int j = s; j < z; j++) for (int i = 0; i < gw; i++) { int x = i * P, y = j * P; int cx[5] = {0}, cy[5] = {0}, nc = 1; float tx = 0, ty = 0;
    if (awal) { nc = 0; int u = std::min(awal->w - 1, (int)((i + 0.5f) * awal->w / gw)), v = std::min(awal->h - 1, (int)((j + 0.5f) * awal->h / gh)); const int X[] = {0, 1, -1, 0, 0}, Y[] = {0, 0, 0, 1, -1}; for (int k = 0; k < 5; k++) { int p = u + X[k], q = v + Y[k]; if (p < 0 || q < 0 || p >= awal->w || q >= awal->h) continue; Gerak g = (*awal)(p, q); int gx = (int)std::lround(g.x * skala), gy = (int)std::lround(g.y * skala); bool sama = false; for (int t = 0; t < nc; t++) if (cx[t] == gx && cy[t] == gy) sama = true; if (!sama) { cx[nc] = gx; cy[nc] = gy; nc++; } } tx = cx[0]; ty = cy[0]; }
    int bx = cx[0], by = cy[0], bs = 1 << 30; for (int k = 0; k < nc; k++) { int t = beda(a, b, x, y, cx[k], cy[k], bs); if (t < bs) { bs = t; bx = cx[k]; by = cy[k]; } }
    int ox = bx, oy = by; float bh = bs; // Petak datar lebih baik mengikuti tebakan daripada mengikuti derau.
    for (int v = -jari; v <= jari; v++) for (int u = -jari; u <= jari; u++) { if (!u && !v) continue; float d = derau * 2.2f * std::sqrt((float)(u * u + v * v)) + derau * 3; int t = beda(a, b, x, y, ox + u, oy + v, (int)std::max(0.f, bh - d)); if (t + d < bh) { bh = t + d; bx = ox + u; by = oy + v; } }
    (void)tx; (void)ty; m(i, j) = {(float)bx, (float)by}; } }, 1);
  return m;
}
static void halusGerak(Medan &m) { Medan o = m; for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) { float a[9], b[9]; int n = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= m.w || Y >= m.h) continue; a[n] = m(X, Y).x; b[n++] = m(X, Y).y; } std::nth_element(a, a + n / 2, a + n); std::nth_element(b, b + n / 2, b + n); if (std::fabs(m(x, y).x - a[n / 2]) + std::fabs(m(x, y).y - b[n / 2]) > 1.5f) o(x, y) = {a[n / 2], b[n / 2]}; } m = o; }
// Ketelitian di bawah satu piksel dengan langkah Lucas Kanade.
static void halusPiksel(const I16 &a, const I16 &b, Medan &m) { bagi(m.h, [&](int s, int z) { for (int j = s; j < z; j++) for (int i = 0; i < m.w; i++) { int x = i * P, y = j * P; Gerak g = m(i, j); Gerak asal = g; for (int k = 0; k < 3; k++) { double A = 1, B = 0, C = 1, D = 0, E = 0; int X = (int)std::floor(g.x), Y = (int)std::floor(g.y); float fx = g.x - X, fy = g.y - Y; for (int v = 1; v < P - 1; v++) for (int u = 1; u < P - 1; u++) { int q = x + u + X, r = y + v + Y; if (q < 0 || r < 0 || q >= b.w - 1 || r >= b.h - 1) continue; const int16_t *p0 = b.b(r) + q, *p1 = b.b(r + 1) + q; float w = (p0[0] * (1 - fx) + p0[1] * fx) * (1 - fy) + (p1[0] * (1 - fx) + p1[1] * fx) * fy; float gx = 0.5f * (a(x + u + 1, y + v) - a(x + u - 1, y + v)), gy = 0.5f * (a(x + u, y + v + 1) - a(x + u, y + v - 1)); float e = a(x + u, y + v) - w; A += gx * gx; B += gx * gy; C += gy * gy; D += gx * e; E += gy * e; }
        A += 1500; C += 1500; double t = A * C - B * B; double dx = (C * D - B * E) / t, dy = (A * E - B * D) / t; if (!(std::fabs(dx) < 1 && std::fabs(dy) < 1)) break; g.x += (float)dx; g.y += (float)dy; if (std::fabs(dx) + std::fabs(dy) < 0.02) break; }
      if (std::fabs(g.x - asal.x) <= 1.2f && std::fabs(g.y - asal.y) <= 1.2f) m(i, j) = g; } }, 1); }
static inline Gerak ambil(const Medan &m, float x, float y) { x = std::min(std::max(x, 0.f), m.w - 1.001f); y = std::min(std::max(y, 0.f), m.h - 1.001f); if (m.w < 2 || m.h < 2) return m(0, 0); int i = (int)x, j = (int)y; float u = x - i, v = y - j; Gerak a = m(i, j), b = m(i + 1, j), c = m(i, j + 1), d = m(i + 1, j + 1); return {(a.x * (1 - u) + b.x * u) * (1 - v) + (c.x * (1 - u) + d.x * u) * v, (a.y * (1 - u) + b.y * u) * (1 - v) + (c.y * (1 - u) + d.y * u) * v}; }
template <class T> static inline float titik(const Bidang<T> &g, float x, float y) { int i = (int)std::floor(x), j = (int)std::floor(y); float u = x - i, v = y - j; if (i < 0 || j < 0 || i >= g.w - 1 || j >= g.h - 1) return (g.jepit(i, j) * (1 - u) + g.jepit(i + 1, j) * u) * (1 - v) + (g.jepit(i, j + 1) * (1 - u) + g.jepit(i + 1, j + 1) * u) * v; const T *a = g.b(j) + i, *b = g.b(j + 1) + i; return (a[0] * (1 - u) + a[1] * u) * (1 - v) + (b[0] * (1 - u) + b[1] * u) * v; }
static inline void bobot4(float t, float *k) { k[0] = ((-0.5f * t + 1.f) * t - 0.5f) * t; k[1] = (1.5f * t - 2.5f) * t * t + 1.f; k[2] = ((-1.5f * t + 2.f) * t + 0.5f) * t; k[3] = (0.5f * t - 0.5f) * t * t; }
static inline float titik4(const U8 &g, float x, float y) { int i = (int)std::floor(x), j = (int)std::floor(y); if (i < 1 || j < 1 || i >= g.w - 2 || j >= g.h - 2) return titik(g, x, y); float a[4], b[4]; bobot4(x - i, a); bobot4(y - j, b); float s = 0; for (int v = 0; v < 4; v++) { const uint8_t *p = g.b(j - 1 + v) + i - 1; s += b[v] * (a[0] * p[0] + a[1] * p[1] + a[2] * p[2] + a[3] * p[3]); } return s; }

// Derau diukur langsung dari beda dua foto pada tiap skala dan tiap tingkat terang, sebab derau kamera HP menggumpal dan berbeda tiap tipe.
static const int KB = 7;
static inline float tingkat(float y8) { return std::min(KB - 1.001f, std::max(0.f, std::log2(std::max(1.f, y8)) - 1.5f)); }
struct Ukuran {
  vector<float> q; int sk; double n = 0;
  explicit Ukuran(int s) : q((size_t)s * KB, 0.f), sk(s) {}
  void tambah(const F32 &beda, const F32 &terang, const F32 &percaya, const float *sg) {
    F32 naik = beda, hal; n++;
    for (int t = 0; t < sk; t++) { if (sg[t] < 3) gauss(naik, hal, sg[t]); else halus(naik, hal, sg[t]);
      vector<vector<float>> v(KB); int lg = std::max(3, (int)sg[t]); for (int y = 2; y < beda.h - 2; y += lg) for (int x = 2; x < beda.w - 2; x += lg) if (percaya(x, y) > 0.6f) v[(int)(tingkat(terang(x, y)) + 0.5f)].push_back(std::fabs(naik(x, y) - hal(x, y)));
      float akhir = -1; for (int b = KB - 1; b >= 0; b--) { auto &a = v[b]; if (a.size() >= 60) { float bt = persen(a, 0.97f); double j = 0; int m = 0; for (float z : a) if (z <= bt) { j += z * z; m++; } akhir = (float)std::sqrt(j / std::max(1, m) * 1.25 / 2); } isi(t, b, akhir); }
      for (int b = KB - 1; b >= 0; b--) if (sem[b] < 0) { float d = -1; for (int c = b - 1; c >= 0 && d < 0; c--) d = sem[c]; isi(t, b, d); }
      for (int b = 0; b < KB; b++) q[(size_t)t * KB + b] += std::max(0.f, sem[b]); naik = hal; } }
  float ambil(int t, float y8) const { float p = tingkat(y8); int b = (int)p; float f = p - b; const float *z = &q[(size_t)t * KB]; return (float)((z[b] * (1 - f) + z[b + 1] * f) / std::max(1.0, n)) + 0.02f; }
 private:
  float sem[KB]; void isi(int, int b, float v) { sem[b] = v; }
};

// Penggabungan beberapa pajanan lewat piramida, mengikuti gagasan HDR+. Masukan linear, keluaran sudah bersandi sRGB.
static F32 susut(const F32 &a) { F32 t, o((a.w + 1) / 2, (a.h + 1) / 2); gauss(a, t, 1.0f); bagi(o.h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < o.w; x++) o(x, y) = t.jepit(x * 2, y * 2); }); return o; }
static F32 kembang(const F32 &a, int w, int h) { F32 o(w, h); bagi(h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < w; x++) o(x, y) = contoh(a, x * 0.5f, y * 0.5f); }); return o; }
static F32 paduPajanan(const F32 &L, float pendek, float nisbah, int np) {
  vector<F32> P(np), W(np); F32 jml(L.w, L.h, 1e-6f);
  for (int k = 0; k < np; k++) { float g = pendek * (np > 1 ? std::pow(nisbah, (float)k / (np - 1)) : nisbah); P[k] = F32(L.w, L.h); W[k] = F32(L.w, L.h); for (size_t i = 0; i < L.d.size(); i++) { float l = L.d[i] * g, e = keSandi(l < 0.7f ? l : 0.7f + 0.3f * (1 - std::exp(-(l - 0.7f) / 0.3f))); P[k].d[i] = e; float d = (e - 0.52f) / 0.21f, b = std::exp(-0.5f * d * d) + 1e-4f; if (k == np - 1 && e < 0.52f) b = 1; if (k == 0 && e > 0.52f) b = 1; W[k].d[i] = b; jml.d[i] += b; } }
  for (auto &x : W) for (size_t i = 0; i < x.d.size(); i++) x.d[i] /= jml.d[i]; if (np == 1) return P[0];
  int tk = 1; for (int s = std::min(L.w, L.h); s > 24; s /= 2) tk++; vector<F32> R(tk);
  for (int k = 0; k < np; k++) { F32 a = std::move(P[k]), b = std::move(W[k]); for (int t = 0; t < tk; t++) { F32 lap = a, kecil; if (t < tk - 1) { kecil = susut(a); F32 k2 = kembang(kecil, a.w, a.h); for (size_t i = 0; i < lap.d.size(); i++) lap.d[i] -= k2.d[i]; } if (!k) R[t] = F32(a.w, a.h, 0.f); for (size_t i = 0; i < lap.d.size(); i++) R[t].d[i] += lap.d[i] * b.d[i]; if (t < tk - 1) { b = susut(b); a = std::move(kecil); } } }
  F32 o = std::move(R[tk - 1]); for (int t = tk - 2; t >= 0; t--) { F32 k2 = kembang(o, R[t].w, R[t].h); for (size_t i = 0; i < k2.d.size(); i++) k2.d[i] += R[t].d[i]; o = std::move(k2); } for (auto &x : o.d) x = std::min(1.f, std::max(0.f, x)); return o;
}
// Koefisien saringan terpandu, supaya peta terang yang kecil bisa dipakai di ukuran penuh tanpa lingkaran cahaya di tepi benda.
static void koefPandu(const F32 &I, const F32 &p, int r, float eps, F32 &a, F32 &b) {
  F32 mI, mp, t1(I.w, I.h), t2(I.w, I.h), c1, c2; kotak(I, mI, r); kotak(p, mp, r); for (size_t i = 0; i < I.d.size(); i++) { t1.d[i] = I.d[i] * I.d[i]; t2.d[i] = I.d[i] * p.d[i]; } kotak(t1, c1, r); kotak(t2, c2, r);
  for (size_t i = 0; i < I.d.size(); i++) { float v = c1.d[i] - mI.d[i] * mI.d[i], k = (c2.d[i] - mI.d[i] * mp.d[i]) / (v + eps); t1.d[i] = k; t2.d[i] = mp.d[i] - k * mI.d[i]; } kotak(t1, a, r); kotak(t2, b, r);
}

/* Terang tiap foto disamakan sebelum digabung. Beberapa foto pertama sering masih memakai setelan kamera yang lama, dan lampu listrik berkedip.
   Yang bedanya terlalu jauh tidak dipakai, supaya tidak pernah menjadi acuan. */
int GabungMalam::samakan() {
  int n = (int)Y.size(); pakai.assign(n, 1); if (n < 2) return 0; const int GX = 16, GY = 12; vector<vector<float>> q(n, vector<float>(GX * GY)); vector<float> lin(256), rata(n); for (int i = 0; i < 256; i++) lin[i] = keLinear(i / 255.f);
  bagi(n, [&](int s, int z) { for (int k = s; k < z; k++) { double semua = 0; for (int v = 0; v < GY; v++) for (int u = 0; u < GX; u++) { double t = 0; int c = 0; for (int y = v * h / GY; y < (v + 1) * h / GY; y += 7) { const uint8_t *p = Y[k].b(y); for (int x = u * w / GX; x < (u + 1) * w / GX; x += 7) { t += lin[p[x]]; c++; } } q[k][v * GX + u] = (float)(t / std::max(1, c)); semua += t / std::max(1, c); } rata[k] = (float)(semua / (GX * GY)); } }, 1);
  vector<int> urut(n); for (int i = 0; i < n; i++) urut[i] = i; std::sort(urut.begin(), urut.end(), [&](int a, int b) { return rata[a] < rata[b]; }); int baku = urut[n / 2], hilang = 0;
  for (int k = 0; k < n; k++) { if (k == baku) continue; vector<float> r; for (int i = 0; i < GX * GY; i++) if (q[baku][i] > 2e-4f && q[baku][i] < 0.8f && q[k][i] < 0.8f) r.push_back((q[k][i] + 2e-5f) / (q[baku][i] + 2e-5f)); if (r.size() < 12) continue; float t = persen(r, 0.5f);
    if (t < 0.6f || t > 1.7f) { pakai[k] = 0; hilang++; continue; } if (std::fabs(t - 1) < 0.03f) continue;
    uint8_t ty[256], tc[256]; float g = std::pow(1 / t, 1 / 2.2f); for (int i = 0; i < 256; i++) { ty[i] = (uint8_t)std::lround(std::min(1.f, keSandi(lin[i] / t)) * 255); tc[i] = (uint8_t)std::lround(std::min(255.f, std::max(0.f, 128 + (i - 128) * g))); } for (auto &x : Y[k].d) x = ty[x]; for (auto &x : U[k].d) x = tc[x]; for (auto &x : V[k].d) x = tc[x]; }
  return hilang;
}

void GabungMalam::selesai(const AturanMalam &A, vector<uint8_t> &out) {
  int n = (int)Y.size(); out.assign((size_t)w * h * 4, 255); if (!n) return;
  int buang = samakan();
  acuan = -1; for (int i = 0, c = 0; i < n && c < 8; i++) if (pakai[i]) { c++; if (acuan < 0 || tajamnya[i] > tajamnya[acuan] * 1.04f) acuan = i; }
  I16 a0 = setengah(Y[acuan]), a1 = seperempat(a0), a2 = seperempat(a1); int hw = a0.w, hh = a0.h;
  // Derau kasar dari beda tetangga, satuan setengah ukuran (0 sampai 1020).
  float derau; { vector<float> v; for (int y = 4; y < hh - 4; y += 5) for (int x = 4; x < hw - 4; x += 5) v.push_back(std::fabs(4.f * a0(x, y) - a0(x - 1, y) - a0(x + 1, y) - a0(x, y - 1) - a0(x, y + 1))); derau = persen(v, 0.4f) / 0.5244f / 4.47f + 0.5f; }
  double tm = 0; for (size_t i = 0; i < a0.d.size(); i += 11) tm += a0.d[i]; const float terangMasuk = (float)(tm / (a0.d.size() / 11.0) / 4);
  F32 sY(w, h), sU(w / 2, h / 2), sV(w / 2, h / 2), sW(hw, hh, 1.f);
  for (size_t i = 0; i < sY.d.size(); i++) sY.d[i] = Y[acuan].d[i]; for (size_t i = 0; i < sU.d.size(); i++) { sU.d[i] = U[acuan].d[i]; sV.d[i] = V[acuan].d[i]; }
  const float sgY[] = {0.8f, 1.6f, 3.2f, 6.4f, 12.8f}, sgC[] = {0.8f, 1.6f, 3.2f, 6.4f, 12.8f, 25.6f}; const int SY = 5, SC = 6; Ukuran uY(SY), uU(SC), uV(SC); int diukur = 0;
  F32 tr2(hw, hh); for (size_t i = 0; i < tr2.d.size(); i++) tr2.d[i] = a0.d[i] * 0.25f;
  float varW = -1; const int KT = 18; vector<float> var(KT, 2 * derau * derau); bool punyaVar = false; 
  for (int k = 0; k < n; k++) { if (k == acuan || !pakai[k]) continue;
    I16 b0 = setengah(Y[k]), b1 = seperempat(b0), b2 = seperempat(b1);
    Medan m = cariGerak(a2, b2, nullptr, 1, 5, derau * P * 0.25f); halusGerak(m); m = cariGerak(a1, b1, &m, 4, 4, derau * P * 0.5f); halusGerak(m); m = cariGerak(a0, b0, &m, 4, 4, derau * P); halusGerak(m); halusPiksel(a0, b0, m);
    F32 d(hw, hh); bagi(hh, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < hw; x++) { Gerak g = ambil(m, (x + 0.5f) / P - 0.5f, (y + 0.5f) / P - 0.5f); d(x, y) = titik(b0, x + g.x, y + g.y) - a0(x, y); } });
    // Kurva derau menurut terang, diukur langsung dari beda antar foto.
    if (!punyaVar) { vector<vector<float>> q(KT); for (int y = 0; y < hh; y += 3) for (int x = 0; x < hw; x += 3) q[std::min(KT - 1, (int)(a0(x, y) * KT / 1021))].push_back(d(x, y) * d(x, y)); float akhir = -1; for (int t = 0; t < KT; t++) { if (q[t].size() > 200) { float bt = persen(q[t], 0.98f); double j = 0; int c = 0; for (float z : q[t]) if (z <= bt) { j += z; c++; } akhir = var[t] = std::max(t < 2 ? 8.f : 3.f, std::max(persen(q[t], 0.5f) / 0.4f, (float)(j / std::max(1, c)))); } else if (akhir > 0) var[t] = akhir; } for (int t = KT - 2; t >= 0; t--) if (q[t].size() <= 200 && t < KT - 1 && akhir > 0 && q[t].empty()) var[t] = std::min(var[t], var[t + 1]); punyaVar = true; }
    F32 e(hw, hh), r(hw, hh); for (size_t i = 0; i < d.d.size(); i++) { float t = (float)a0.d[i] * KT / 1021 - 0.5f; int c = std::min(KT - 2, std::max(0, (int)t)); float f = std::min(1.f, std::max(0.f, t - c)); float v = var[c] * (1 - f) + var[c + 1] * f; e.d[i] = d.d[i] * d.d[i] / v; r.d[i] = d.d[i] / std::sqrt(v); }
    // Benda bergerak yang terangnya sama tetap ketahuan dari warnanya.
    F32 w1(hw, hh); bagi(hh, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < hw; x++) { Gerak g = ambil(m, (x + 0.5f) / P - 0.5f, (y + 0.5f) / P - 0.5f); float du = titik(U[k], x + g.x, y + g.y) - U[acuan](x, y), dv = titik(V[k], x + g.x, y + g.y) - V[acuan](x, y); w1(x, y) = du * du + dv * dv; } }); if (varW < 0) { vector<float> q; for (size_t i = 0; i < w1.d.size(); i += 7) q.push_back(w1.d[i]); varW = std::max(1.5f, persen(q, 0.5f) / 1.386f * 2.f); } F32 W2; kotak(w1, W2, 2);
    F32 E, R; kotak(e, E, 2); kotak(r, R, 4); F32 bb(hw, hh); for (size_t i = 0; i < bb.d.size(); i++) { float p = 1 - (E.d[i] - 1.5f) / 2.5f, q = 1 - (std::fabs(R.d[i]) * 9 - 3.2f) / 3.5f; float o = 1 - (W2.d[i] / varW - 1.8f) / 2.5f; bb.d[i] = std::min(1.f, std::max(0.f, std::min(o, std::min(p, q)))); } F32 wb; kotak(bb, wb, 1); for (size_t i = 0; i < wb.d.size(); i++) wb.d[i] = std::min(wb.d[i], bb.d[i]);
    if (diukur < 2) { diukur++; int cw = std::min(w, 2048) & ~1, ch = std::min(h, 2048) & ~1, x0 = (w - cw) / 4 * 2, y0 = (h - ch) / 4 * 2; F32 du(hw, hh), dv(hw, hh), dy(cw, ch), tp(cw, ch), pc(cw, ch);
      bagi(hh, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < hw; x++) { Gerak g = ambil(m, (x + 0.5f) / P - 0.5f, (y + 0.5f) / P - 0.5f); du(x, y) = titik(U[k], x + g.x, y + g.y) - U[acuan](x, y); dv(x, y) = titik(V[k], x + g.x, y + g.y) - V[acuan](x, y); for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { int X = 2 * x + i, Yy = 2 * y + j, p = X - x0, q = Yy - y0; if (p < 0 || q < 0 || p >= cw || q >= ch) continue; dy(p, q) = titik4(Y[k], X + 2 * g.x, Yy + 2 * g.y) - Y[acuan](X, Yy); tp(p, q) = tr2(x, y); pc(p, q) = wb(x, y); } } });
      uU.tambah(du, tr2, wb, sgC); uV.tambah(dv, tr2, wb, sgC); uY.tambah(dy, tp, pc, sgY); }
    bagi(h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < w; x++) { float gx = (x + 0.5f) * 0.5f, gy = (y + 0.5f) * 0.5f; Gerak g = ambil(m, gx / P - 0.5f, gy / P - 0.5f); float q = contoh(wb, gx - 0.5f, gy - 0.5f); if (q <= 0) { continue; } sY(x, y) += q * titik4(Y[k], x + 2 * g.x, y + 2 * g.y); } });
    bagi(hh, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < hw; x++) { float q = wb(x, y); if (q <= 0) continue; Gerak g = ambil(m, (x + 0.5f) / P - 0.5f, (y + 0.5f) / P - 0.5f); sU(x, y) += q * titik(U[k], x + g.x, y + g.y); sV(x, y) += q * titik(V[k], x + g.x, y + g.y); sW(x, y) += q; } });
    Y[k].lepas(); U[k].lepas(); V[k].lepas(); }
  double tw = 0; for (float v : sW.d) tw += v; rataGabung = (float)(tw / sW.d.size());
  bagi(h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < w; x++) { sY(x, y) /= contoh(sW, (x + 0.5f) * 0.5f - 0.5f, (y + 0.5f) * 0.5f - 0.5f); } }); for (size_t i = 0; i < sU.d.size(); i++) { sU.d[i] /= sW.d[i]; sV.d[i] /= sW.d[i]; }
  // Sisa derau dibersihkan menurut banyaknya foto yang berhasil digabung di tempat itu.
  auto ne = [&](int x, int y) { return std::max(1.f, sW(x, y)); };
  { F32 naik = sY, hal, kum(w, h, 0.f); const float ks[] = {2.3f, 2.3f, 2.1f, 1.8f, 1.5f};
    // Foto 8 bit tidak punya rincian di bawah satu tingkat. Di tempat hampir hitam, pola sekecil itu berasal dari pembacaan sensor, bukan dari benda.
    const float lantai[] = {1.4f, 0.9f, 0.45f, 0.2f, 0.1f};
    for (int t = 0; t < SY; t++) { if (sgY[t] < 3) gauss(naik, hal, sgY[t]); else halus(naik, hal, sgY[t]);
      bagi(h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < w; x++) { float th = ks[t] * A.bersih * uY.ambil(t, hal(x, y)) * 1.15f / std::sqrt(ne(std::min(hw - 1, x / 2), std::min(hh - 1, y / 2))); float gl = lantai[t] * std::min(1.f, std::max(0.f, (11.f - hal(x, y)) / 7.f)); th = std::sqrt(th * th + gl * gl); float d = naik(x, y) - hal(x, y), m = std::fabs(d); const float si = 0.1f - 0.1f * std::min(1.f, gl); kum(x, y) += m <= th ? si * d : (d > 0 ? m - (1 - si) * th : (1 - si) * th - m); } });
      naik = hal; }
    for (size_t i = 0; i < sY.d.size(); i++) sY.d[i] = kum.d[i] + naik.d[i]; }
  // Warna dibersihkan bersamaan untuk kedua bidang. Gumpalan yang tenaganya setara derau dibuang, tepi warna yang nyata dibiarkan.
  { F32 nU = sU, nV = sV, hU, hV, kU(hw, hh, 0.f), kV(hw, hh, 0.f), e(hw, hh), E;
    for (int t = 0; t < SC; t++) { if (sgC[t] < 3) { gauss(nU, hU, sgC[t]); gauss(nV, hV, sgC[t]); } else { halus(nU, hU, sgC[t]); halus(nV, hV, sgC[t]); }
      bagi(hh, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < hw; x++) { float q = 1.2f / std::sqrt(ne(x, y)), l = tr2(x, y), a = (nU(x, y) - hU(x, y)) / (uU.ambil(t, l) * q), b = (nV(x, y) - hV(x, y)) / (uV.ambil(t, l) * q); e(x, y) = 0.5f * (a * a + b * b); } });
      kotak(e, E, std::max(1, (int)std::lround(sgC[t] * 1.3f))); float lam = 4.5f * A.bersih;
      bagi(hh, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < hw; x++) { float g = E(x, y), f = std::max(0.f, 1 - lam / std::max(1e-3f, g)), t1 = std::max(0.f, 1 - lam * 1.6f / std::max(1e-3f, e(x, y))); f = std::min(f, std::sqrt(t1) + 0.5f * f); kU(x, y) += f * (nU(x, y) - hU(x, y)); kV(x, y) += f * (nV(x, y) - hV(x, y)); } });
      std::swap(nU, hU); std::swap(nV, hV); }
    for (size_t i = 0; i < sU.d.size(); i++) { sU.d[i] = kU.d[i] + nU.d[i]; sV.d[i] = kV.d[i] + nV.d[i]; } }
  // Ke ruang linear.
  F32 C[3]; for (auto &x : C) x = F32(w, h); F32 L(w, h);
  bagi(h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < w; x++) { float u = contoh(sU, x * 0.5f - 0.25f, y * 0.5f - 0.25f) - 128, v = contoh(sV, x * 0.5f - 0.25f, y * 0.5f - 0.25f) - 128, g = sY(x, y); float r0 = g + 1.402f * v, g0 = g - 0.344f * u - 0.714f * v, b0 = g + 1.772f * u; C[0](x, y) = keLinear(std::min(1.f, std::max(0.f, r0 / 255))); C[1](x, y) = keLinear(std::min(1.f, std::max(0.f, g0 / 255))); C[2](x, y) = keLinear(std::min(1.f, std::max(0.f, b0 / 255))); L(x, y) = luma(C[0](x, y), C[1](x, y), C[2](x, y)); } });
  // Hitam yang berkabut diturunkan sedikit, warna lampu jalan dinetralkan sebagian.
  vector<float> v; for (size_t i = 0; i < L.d.size(); i += 23) v.push_back(L.d[i]); float hitam = std::min(0.012f, persen(v, 0.004f) * 0.75f); double lg = 0, mr = 0, mg = 0, mb = 0; for (size_t i = 0; i < L.d.size(); i += 23) { lg += std::log(std::max(0.f, L.d[i] - hitam) + 6e-4f); if (L.d[i] < 0.8f) { mr += C[0].d[i]; mg += C[1].d[i]; mb += C[2].d[i]; } } lg = std::exp(lg / v.size());
  // Warna kehijauan atau keunguan hampir selalu salah ukur, jadi dikoreksi lebih kuat. Suasana lampu kuning dibiarkan sebagian.
  double rg = std::log((mr + 1e-6) / (mg + 1e-6)), bg = std::log((mb + 1e-6) / (mg + 1e-6)), hj = std::min(0.3, std::max(-0.3, 0.55 * (rg + bg) / 2)), hg = std::min(0.22, std::max(-0.22, 0.28 * (rg - bg) / 2)); float kr = (float)std::exp(-hj - hg), kb = (float)std::exp(-hj + hg);
  float naik = (float)std::pow(0.17 / lg, 0.84); naik = std::min(26.f, std::max(1.f, naik)) * A.cerah;
  // Di tempat hampir tanpa cahaya warnanya hanya tebakan, jadi dipudarkan menurut perbandingan cahaya dan derau.
  float hitam8 = keSandi(hitam) * 255.f; auto derau1 = [&](int x, int y) { float l = tr2(std::min(hw - 1, x / 2), std::min(hh - 1, y / 2)), a = uY.ambil(0, l), b = uY.ambil(1, l), c = uY.ambil(2, l); return std::sqrt(a * a + b * b + c * c) * 1.3f; };
  // Dari satu hasil gabungan dibuat beberapa pajanan, dari yang menjaga lampu sampai yang membuka bayangan, lalu tiap bagian mengambil yang paling pas.
  const float malamnya = std::min(1.f, std::max(0.f, (60.f - terangMasuk) / 50.f));
  F32 kl = kecilkan(L, 4); for (auto &x : kl.d) x = std::max(0.f, x - hitam); float sorot = std::max(0.02f, persen(kl.d, 0.995f)), pendek = std::min(naik, 0.9f / sorot), nisbah = std::min(malamnya > 0.5f ? 12.f : 8.f, naik / pendek); pendek = naik / nisbah; int np = nisbah < 1.15f ? 1 : nisbah < 3.f ? 2 : nisbah < 7.f ? 3 : 4;
  F32 ga, gb; { F32 padu = paduPajanan(kl, pendek, nisbah, np); F32 I(kl.w, kl.h), G(kl.w, kl.h); for (size_t i = 0; i < I.d.size(); i++) { I.d[i] = std::log2(kl.d[i] * naik + 2e-3f); G.d[i] = std::log2(keLinear(padu.d[i]) + 6e-4f) - std::log2(kl.d[i] + 6e-4f / naik); } koefPandu(I, G, std::max(3, kl.w / 90), 0.06f, ga, gb); }
  F32 Lh, Lk; gauss(L, Lh, 0.9f); gauss(L, Lk, 2.4f); const float sm = (1.13f + 0.17f * malamnya) * A.warna, lekuk = 0.42f - 0.1f * malamnya, sudut = 0.38f * std::min(1.f, std::max(0.f, (14.f - terangMasuk) / 12.f));
  bagi(h, [&](int s, int z) { for (int y = s; y < z; y++) for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; float l0 = std::max(0.f, L.d[i] - hitam), u = (x + 0.5f) / 4 - 0.5f, v = (y + 0.5f) / 4 - 0.5f; float lg2 = std::log2(l0 * naik + 2e-3f), g = std::exp2(contoh(ga, u, v) * lg2 + contoh(gb, u, v)); g = std::min(g, naik * 1.5f);
      float y8 = sY.d[i], yakin = y8 * y8 / (y8 * y8 + 40.f), am = std::min(1.f, sW(std::min(hw - 1, x / 2), std::min(hh - 1, y / 2)) / std::max(1.f, 0.5f * n)); float tj = ((L.d[i] - Lh.d[i]) * 0.85f + (Lh.d[i] - Lk.d[i]) * 0.3f) * g * A.tajam * yakin * am; float bt = 0.6f * l0 * g + 0.01f; tj = std::min(bt, std::max(-bt, tj));
      float nl = std::max(0.f, l0 * g + tj); { float px = (x - w * 0.5f) / (w * 0.5f), py = (y - h * 0.5f) / (h * 0.5f), r2 = (px * px + py * py) * 0.5f; nl *= 1 - sudut * r2 * r2; }
      // Lengkung huruf S. Hitam tetap hitam dan bagian tengah lebih berisi.
      float e = keSandi(std::min(1.2f, nl) / (1 + 0.1f * nl * nl)); e = std::min(1.f, e); e = e + lekuk * (e * e * (3 - 2 * e) - e) * (e < 0.5f ? 0.8f : 1.f); float nl2 = keLinear(std::max(0.f, e));
      float q = nl2 / std::max(1e-5f, l0); float o[3] = {std::max(0.f, C[0].d[i] - hitam) * q * kr, std::max(0.f, C[1].d[i] - hitam) * q, std::max(0.f, C[2].d[i] - hitam) * q * kb}; float ol = luma(o[0], o[1], o[2]), mx = std::max(o[0], std::max(o[1], o[2])), mn = std::min(o[0], std::min(o[1], o[2])), jn = mx > 1e-5f ? (mx - mn) / mx : 0;
      // Warna pucat diangkat lebih banyak daripada warna yang sudah pekat. Hijau dan biru sedikit dikuatkan.
      float js = sm * (1 + 0.22f * (1 - jn)) * (o[0] < mx ? 1.05f : 1.f); { float yy = std::max(0.f, y8 - hitam8), dr = derau1(x, y); js *= yy * yy / (yy * yy + 2.2f * dr * dr + 6.f); }
      // Kalau satu warna hampir penuh, ketiganya diturunkan bersama supaya lampu dan benda terang tetap berwarna, tidak menjadi putih.
      float p[3], pm = 0; for (int c = 0; c < 3; c++) { p[c] = std::max(0.f, ol + (o[c] - ol) * js); pm = std::max(pm, p[c]); }
      float tk = pm > 0.75f ? (0.75f + 0.25f * (1 - std::exp(-(pm - 0.75f) / 0.25f))) / pm : 1.f, kc = std::min(C[0].d[i], std::min(C[1].d[i], C[2].d[i])), putih = std::min(1.f, std::max(0.f, (kc - 0.85f) / 0.13f));
      for (int c = 0; c < 3; c++) { float t = p[c] * tk; t += (pm * tk - t) * putih; out[i * 4 + c] = (uint8_t)std::lround(std::min(1.f, keSandi(t)) * 255.f); } } });
  char t[160]; snprintf(t, sizeof t, "digabung rata-rata %.1f dari %d foto, diterangkan %.1f kali, terang masuk %.1f, dibuang %d", rataGabung, n, naik, terangMasuk, buang); catatan = t;
}

}  // namespace mc
