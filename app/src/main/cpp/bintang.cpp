#include "bintang.h"
#include <map>
#include <queue>

namespace mc {

static F32 lumaDari(const Foto &f) {
  F32 L(f.w, f.h);
  bagi(f.h, [&](int a, int z) { for (int y = a; y < z; y++) { const uint16_t *r = f.c[0].b(y), *g = f.c[1].b(y), *b = f.c[2].b(y); float *o = L.b(y); for (int x = 0; x < f.w; x++) o[x] = luma(r[x], g[x], b[x]); } });
  return L;
}

// Latar kasar, median tiap petak 32 piksel.
static void latarKasar(const F32 &L, F32 &latar, F32 &derau, int p = 32) {
  int gw = std::max(2, L.w / p), gh = std::max(2, L.h / p); latar = F32(gw, gh); derau = F32(gw, gh);
  bagi(gh, [&](int a, int z) { vector<float> v; for (int j = a; j < z; j++) for (int i = 0; i < gw; i++) {
    v.clear(); int x0 = (int)((int64_t)i * L.w / gw), x1 = (int)((int64_t)(i + 1) * L.w / gw), y0 = (int)((int64_t)j * L.h / gh), y1 = (int)((int64_t)(j + 1) * L.h / gh);
    for (int y = y0; y < y1; y += 2) for (int x = x0; x < x1; x += 2) v.push_back(L(x, y));
    size_t m = v.size() / 2; std::nth_element(v.begin(), v.begin() + m, v.end()); float md = v[m]; for (auto &q : v) q = std::fabs(q - md);
    std::nth_element(v.begin(), v.begin() + m, v.end()); latar(i, j) = md; derau(i, j) = v[m] * 1.4826f; } }, 2);
}

vector<Bintangnya> cariBintang(const F32 &L, int paling, const U8 *larang, float ambang) {
  F32 S; gauss(L, S, 1.1f);
  F32 lk, dk; latarKasar(S, lk, dk);
  int w = L.w, h = L.h; float sx = (float)lk.w / w, sy = (float)lk.h / h;
  float dasar = persen(dk.d, 0.5f) * 0.5f + 1.f;
  int t = inti(); vector<vector<Bintangnya>> bag(h / 64 + 1);
  (void)t;
  bagi((int)bag.size(), [&](int a, int z) { for (int g = a; g < z; g++) for (int y = std::max(6, g * 64); y < std::min(h - 6, g * 64 + 64); y++) {
    const float *p = S.b(y), *q = S.b(y - 1), *r = S.b(y + 1);
    for (int x = 6; x < w - 6; x++) {
      float v = p[x];
      if (v <= p[x - 1] || v < p[x + 1] || v <= q[x] || v < r[x] || v <= q[x - 1] || v < r[x + 1] || v <= q[x + 1] || v < r[x - 1]) continue;
      float gx = (x + 0.5f) * sx - 0.5f, gy = (y + 0.5f) * sy - 0.5f; float bg = contoh(lk, gx, gy), sg = std::max(dasar, contoh(dk, gx, gy));
      if (v - bg < ambang * sg) continue;
      if (larang && (*larang)(x, y)) continue;
      // Bintik panas hanya satu piksel, sedangkan bintang selalu melebar.
      float pusat = L(x, y) - bg, tetangga = (L(x - 1, y) + L(x + 1, y) + L(x, y - 1) + L(x, y + 1)) * 0.25f - bg;
      if (tetangga < 0.12f * pusat) continue;
      // Tepi benda punya latar yang jauh berbeda di kedua sisinya.
      float k1 = S(x - 5, y), k2 = S(x + 5, y), k3 = S(x, y - 5), k4 = S(x, y + 5);
      if (std::max(std::fabs(k1 - k2), std::fabs(k3 - k4)) > 0.45f * (v - bg) + 2 * sg) continue;
      double sxw = 0, syw = 0, sw = 0;
      for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { float e = std::max(0.f, S(x + i, y + j) - bg - sg); sxw += e * i; syw += e * j; sw += e; }
      if (sw <= 0) continue;
      bag[g].push_back({(float)(x + sxw / sw), (float)(y + syw / sw), (float)sw});
    } } }, 1);
  vector<Bintangnya> s; for (auto &b : bag) s.insert(s.end(), b.begin(), b.end());
  std::sort(s.begin(), s.end(), [](auto &a, auto &b) { return a.terang > b.terang; });
  // Disebar merata supaya sudut gambar juga terwakili.
  const int kx = 8, ky = 6; int isi[kx * ky] = {0}, penuh = std::max(8, paling / (kx * ky) * 2); vector<Bintangnya> o;
  for (auto &b : s) { int k = std::min(kx - 1, (int)(b.x * kx / w)) + kx * std::min(ky - 1, (int)(b.y * ky / h)); if (isi[k]++ < penuh) { o.push_back(b); if ((int)o.size() >= paling) break; } }
  return o;
}

// Menyelesaikan persamaan linear kecil.
static bool pecahkan(vector<double> &A, vector<double> &b, int n) {
  for (int i = 0; i < n; i++) { int p = i; for (int j = i + 1; j < n; j++) if (std::fabs(A[j * n + i]) > std::fabs(A[p * n + i])) p = j;
    if (std::fabs(A[p * n + i]) < 1e-14) return false; if (p != i) { for (int k = 0; k < n; k++) std::swap(A[i * n + k], A[p * n + k]); std::swap(b[i], b[p]); }
    for (int j = i + 1; j < n; j++) { double f = A[j * n + i] / A[i * n + i]; if (f == 0) continue; for (int k = i; k < n; k++) A[j * n + k] -= f * A[i * n + k]; b[j] -= f * b[i]; } }
  for (int i = n - 1; i >= 0; i--) { for (int k = i + 1; k < n; k++) b[i] -= A[i * n + k] * b[k]; b[i] /= A[i * n + i]; }
  return true;
}
static Homo kali(const Homo &a, const Homo &b) { Homo o; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { o.m[i * 3 + j] = 0; for (int k = 0; k < 3; k++) o.m[i * 3 + j] += a.m[i * 3 + k] * b.m[k * 3 + j]; } return o; }
static Homo balik(const Homo &h) { const double *m = h.m; Homo o; double *q = o.m;
  q[0] = m[4] * m[8] - m[5] * m[7]; q[1] = m[2] * m[7] - m[1] * m[8]; q[2] = m[1] * m[5] - m[2] * m[4]; q[3] = m[5] * m[6] - m[3] * m[8]; q[4] = m[0] * m[8] - m[2] * m[6]; q[5] = m[2] * m[3] - m[0] * m[5]; q[6] = m[3] * m[7] - m[4] * m[6]; q[7] = m[1] * m[6] - m[0] * m[7]; q[8] = m[0] * m[4] - m[1] * m[3];
  double d = m[0] * q[0] + m[1] * q[3] + m[2] * q[6]; for (int i = 0; i < 9; i++) q[i] /= d; for (int i = 0; i < 9; i++) q[i] /= q[8] == 0 ? 1 : 1; return o; }

struct Pasang { double x, y, u, v, b; };
// derajat 4 serupa (geser, putar, besar), 6 afin, 8 homografi.
static bool hitungUbah(const vector<Pasang> &p, int derajat, Homo &H) {
  if ((int)p.size() * 2 < derajat) return false;
  double cx = 0, cy = 0; for (auto &q : p) { cx += q.x; cy += q.y; } cx /= p.size(); cy /= p.size(); double s = 0; for (auto &q : p) s += std::hypot(q.x - cx, q.y - cy); s = s / p.size() + 1e-9; double k = 1.0 / s;
  int n = derajat; vector<double> A(n * n, 0), b(n, 0);
  auto tambah = [&](const double *r, double t, double w) { for (int i = 0; i < n; i++) { if (r[i] == 0) continue; for (int j = 0; j < n; j++) A[i * n + j] += w * r[i] * r[j]; b[i] += w * r[i] * t; } };
  for (auto &q : p) { double x = (q.x - cx) * k, y = (q.y - cy) * k, u = (q.u - cx) * k, v = (q.v - cy) * k;
    if (n == 4) { double r1[4] = {x, -y, 1, 0}, r2[4] = {y, x, 0, 1}; tambah(r1, u, q.b); tambah(r2, v, q.b); }
    else if (n == 6) { double r1[6] = {x, y, 1, 0, 0, 0}, r2[6] = {0, 0, 0, x, y, 1}; tambah(r1, u, q.b); tambah(r2, v, q.b); }
    else { double r1[8] = {x, y, 1, 0, 0, 0, -u * x, -u * y}, r2[8] = {0, 0, 0, x, y, 1, -v * x, -v * y}; tambah(r1, u, q.b); tambah(r2, v, q.b); } }
  double ridge = 1e-9 * p.size(); for (int i = 0; i < n; i++) A[i * n + i] += ridge;
  if (!pecahkan(A, b, n)) return false;
  Homo N; double *m = N.m;
  if (n == 4) { m[0] = b[0]; m[1] = -b[1]; m[2] = b[2]; m[3] = b[1]; m[4] = b[0]; m[5] = b[3]; }
  else { for (int i = 0; i < 6; i++) m[i] = b[i]; if (n == 8) { m[6] = b[6]; m[7] = b[7]; } }
  Homo T, Ti; T.m[0] = T.m[4] = k; T.m[2] = -cx * k; T.m[5] = -cy * k; Ti.m[0] = Ti.m[4] = s; Ti.m[2] = cx; Ti.m[5] = cy;
  H = kali(Ti, kali(N, T)); double z = H.m[8]; for (auto &v : H.m) v /= z; return true;
}

bool cocokkan(const vector<Bintangnya> &a, const vector<Bintangnya> &b, const Homo &awal, double jarak, Homo &hasil, int &cocok, double &galat) {
  cocok = 0; if (a.size() < 6 || b.size() < 6) return false;
  // Kotak pencarian untuk bintang b.
  const int p = 24; float mx = 0, my = 0; for (auto &s : b) { mx = std::max(mx, s.x); my = std::max(my, s.y); } int gw = (int)mx / p + 1, gh = (int)my / p + 1; vector<vector<int>> kisi(gw * gh);
  for (int i = 0; i < (int)b.size(); i++) kisi[(int)b[i].y / p * gw + (int)b[i].x / p].push_back(i);
  Homo H = awal; double r = jarak; vector<Pasang> ps;
  for (int putar = 0; putar < 9; putar++) {
    ps.clear();
    for (auto &s : a) { double u, v; H.pakai(s.x, s.y, u, v); int i0 = (int)std::floor((u - r) / p), i1 = (int)std::floor((u + r) / p), j0 = (int)std::floor((v - r) / p), j1 = (int)std::floor((v + r) / p); double d1 = r * r, d2 = 1e18; int k = -1;
      for (int j = std::max(0, j0); j <= std::min(gh - 1, j1); j++) for (int i = std::max(0, i0); i <= std::min(gw - 1, i1); i++) for (int q : kisi[j * gw + i]) { double d = (b[q].x - u) * (b[q].x - u) + (b[q].y - v) * (b[q].y - v); if (d < d1) { d2 = d1; d1 = d; k = q; } else if (d < d2) d2 = d; }
      if (k < 0) continue; double rt = b[k].terang / std::max(1e-3f, s.terang); if (rt < 0.2 || rt > 5) continue; double e = std::sqrt(d1); ps.push_back({s.x, s.y, b[k].x, b[k].y, 1.0 / (1.0 + (e / (0.35 * r)) * (e / (0.35 * r)))}); }
    if (ps.size() < 6) return false;
    // Buang yang menyimpang dari arah kebanyakan.
    vector<float> ex, ey; for (auto &q : ps) { double u, v; H.pakai(q.x, q.y, u, v); ex.push_back(q.u - u); ey.push_back(q.v - v); } float mxx = persen(ex, 0.5f), myy = persen(ey, 0.5f); vector<float> em; for (size_t i = 0; i < ps.size(); i++) em.push_back(std::hypot(ex[i] - mxx, ey[i] - myy)); float mad = persen(em, 0.5f) + 0.05f;
    vector<Pasang> bersih; for (size_t i = 0; i < ps.size(); i++) if (em[i] < 3.f * mad + 0.3f) bersih.push_back(ps[i]); if (bersih.size() >= 6) ps.swap(bersih);
    int der = putar < 3 || ps.size() < 16 ? 4 : (ps.size() < 36 ? 6 : 8); Homo B; if (!hitungUbah(ps, der, B)) return false; H = B;
    r = std::max(1.5, r * 0.6);
  }
  double g = 0; int n = 0; for (auto &q : ps) { double u, v; H.pakai(q.x, q.y, u, v); double e = std::hypot(u - q.u, v - q.v); if (e < 1.5) { g += e * e; n++; } }
  cocok = n; galat = n ? std::sqrt(g / n) : 9; hasil = H;
  return n >= 6 && n >= 0.18 * std::min(a.size(), b.size()) && galat < 1.0;
}

// Tebakan awal bila geserannya besar, memakai pemungutan suara dari bintang paling terang.
static bool tebakGeser(const vector<Bintangnya> &a, const vector<Bintangnya> &b, Homo &H) {
  int na = std::min<int>(60, a.size()), nb = std::min<int>(60, b.size()); std::map<std::pair<int, int>, int> suara; int terbaik = 0; std::pair<int, int> k0;
  for (int i = 0; i < na; i++) for (int j = 0; j < nb; j++) { float dx = b[j].x - a[i].x, dy = b[j].y - a[i].y; if (std::fabs(dx) > 400 || std::fabs(dy) > 400) continue; int gx = (int)std::floor(dx / 8), gy = (int)std::floor(dy / 8); for (int u = 0; u < 2; u++) for (int v = 0; v < 2; v++) { int s = ++suara[{gx + u, gy + v}]; if (s > terbaik) { terbaik = s; k0 = {gx + u, gy + v}; } } }
  if (terbaik < 6) return false; H = Homo(); H.m[2] = k0.first * 8.0; H.m[5] = k0.second * 8.0; return true;
}

TumpukBintang::TumpukBintang(int w_, int h_) : w(w_), h(h_) {
  for (auto &x : dj) x = F32(w, h); dL = F32(w, h); dL2 = F32(w, h); dmaxL = F32(w, h, -1.f); dmax = Bidang<uint32_t>(w, h);
}

static inline uint32_t kemas(float r, float g, float b) { auto q = [](float v) { return (uint32_t)std::min(1023.f, std::sqrt(std::max(0.f, v) / 65535.f) * 1023.f + 0.5f); }; return q(r) | q(g) << 10 | q(b) << 20; }
static inline void buka(uint32_t p, float *o) { for (int i = 0; i < 3; i++) { float v = ((p >> (10 * i)) & 1023) / 1023.f; o[i] = v * v * 65535.f; } }

static void tambahkan(const float *r, const float *g, const float *b, int w, float bb, float *jr, float *jg, float *jb, float *L, float *L2, float *mL, uint32_t *m) {
  for (int x = 0; x < w; x++) { float l = luma(r[x], g[x], b[x]); jr[x] += r[x]; jg[x] += g[x]; jb[x] += b[x]; L[x] += l; L2[x] += l * l; if (l > mL[x]) { mL[x] = l; m[x] = kemas(r[x], g[x], b[x]); } }
  (void)bb;
}

void TumpukBintang::lihat(const Foto &f) {
  F32 L = lumaDari(f); daftar.push_back(cariBintang(L)); n++;
  bagi(h, [&](int a, int z) { vector<float> r(w), g(w), b(w); for (int y = a; y < z; y++) { const uint16_t *p = f.c[0].b(y), *q = f.c[1].b(y), *s = f.c[2].b(y); for (int x = 0; x < w; x++) { r[x] = p[x]; g[x] = q[x]; b[x] = s[x]; }
    tambahkan(r.data(), g.data(), b.data(), w, 1, dj[0].b(y), dj[1].b(y), dj[2].b(y), dL.b(y), dL2.b(y), dmaxL.b(y), dmax.b(y)); } });
}

void TumpukBintang::gelap(const Foto &f) {
  if (!ng) for (auto &x : gj) x = F32(w, h);
  ng++; for (int k = 0; k < 3; k++) for (size_t i = 0; i < gj[k].d.size(); i++) gj[k].d[i] += f.c[k].d[i];
}

// Membuang nilai tertinggi bila jauh dari yang lain (satelit, pesawat), lalu mengambil rata-rata.
static void rata(F32 *j, F32 &L, F32 &L2, F32 &mL, Bidang<uint32_t> &m, const F32 *cacah, int n, Foto &o) {
  int w = L.w, h = L.h; o = Foto(w, h);
  bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) { float c = cacah ? (*cacah)(x, y) : n; if (c < 0.5f) { for (int k = 0; k < 3; k++) o.c[k](x, y) = 0; continue; }
    float v[3] = {j[0](x, y), j[1](x, y), j[2](x, y)}; if (c >= 4) { float l = mL(x, y), s = L(x, y) - l, s2 = L2(x, y) - l * l, q = c - 1, rt = s / q, sd = std::sqrt(std::max(0.f, s2 / q - rt * rt)); if (l > rt + 3.5f * sd + 0.06f * rt + 20) { float e[3]; buka(m(x, y), e); for (int k = 0; k < 3; k++) v[k] = std::max(0.f, v[k] - e[k]); c -= 1; } }
    for (int k = 0; k < 3; k++) o.c[k](x, y) = (uint16_t)std::min(65535.f, v[k] / c + 0.5f); } });
}

// Bintik yang selalu menyala di tempat sama. Bintang bergerak sehingga tidak ikut terhitung.
void TumpukBintang::siapkanNoda() {
  F32 mL(w, h); for (size_t i = 0; i < mL.d.size(); i++) mL.d[i] = luma(diam.c[0].d[i], diam.c[1].d[i], diam.c[2].d[i]);
  larang = U8(w, h, 0); F32 ld, dd; latarKasar(mL, ld, dd); float sx = (float)ld.w / w, sy = (float)ld.h / h; vector<vector<Noda>> bag(h);
  bagi(h, [&](int a, int z) { for (int y = std::max(a, 2); y < std::min(z, h - 2); y++) for (int x = 2; x < w - 2; x++) {
    float v = mL(x, y), sg = contoh(dd, (x + 0.5f) * sx - 0.5f, (y + 0.5f) * sy - 0.5f) + 1.f; float cincin = 0; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (std::abs(i) == 2 || std::abs(j) == 2) cincin += mL(x + i, y + j); cincin /= 16;
    float lebih = v - cincin; if (lebih < 6.f * sg) continue;
    // Jejak bintang berupa garis dan lampu berupa lingkaran, sedangkan bintik panas berdiri sendiri.
    bool sendiri = true; for (int j = -1; j <= 1 && sendiri; j++) for (int i = -1; i <= 1; i++) if ((i || j) && mL(x + i, y + j) - cincin > 0.62f * lebih) { sendiri = false; break; } if (!sendiri) continue;
    float cc[3]; for (int k = 0; k < 3; k++) { float c = 0; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (std::abs(i) == 2 || std::abs(j) == 2) c += diam.c[k](x + i, y + j); cc[k] = c / 16; }
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { Noda q; q.i = (uint32_t)((size_t)(y + j) * w + x + i); for (int k = 0; k < 3; k++) q.d[k] = std::max(0.f, diam.c[k](x + i, y + j) - cc[k]); bag[y].push_back(q); } } });
  for (auto &b : bag) noda.insert(noda.end(), b.begin(), b.end());
  if (noda.size() > (size_t)w * h / 12) noda.clear();   // itu bukan bintik, melainkan isi gambar
  for (auto &q : noda) { larang.d[q.i] = 1; for (int k = 0; k < 3; k++) diam.c[k].d[q.i] = (uint16_t)std::max(0.f, diam.c[k].d[q.i] - q.d[k]); } panas = (int)noda.size() / 9;
}

bool TumpukBintang::sejajarkan(int pemandangan) {
  topeng = F32(w, h, 1.f);
  rata(dj, dL, dL2, dmaxL, dmax, nullptr, n, diam); for (auto &x : dj) x.lepas(); dL.lepas(); dL2.lepas(); dmaxL.lepas(); dmax.lepas();
  siapkanNoda();
  // Bintik panas dibuang dari daftar bintang, sebab ia tidak ikut bergerak.
  if (panas) for (auto &d : daftar) d.erase(std::remove_if(d.begin(), d.end(), [&](const Bintangnya &s) { int X = (int)std::lround(s.x), Y = (int)std::lround(s.y); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (larang.jepit(X + i, Y + j)) return true; return false; }), d.end());
  ubah.assign(n, Homo()); bobot.assign(n, 0.f); if (!n) return false;
  for (auto &x : sj) x = F32(w, h); sL = F32(w, h); sL2 = F32(w, h); smaxL = F32(w, h, -1.f); smax = Bidang<uint32_t>(w, h); masuk = F32(w, h); boleh = U8(w, h, 1);
  // Foto acuan diambil di tengah supaya tepi yang terpotong paling sedikit.
  vector<float> jml; for (auto &d : daftar) jml.push_back(d.size()); float md = persen(jml, 0.5f); acuan = n / 2; for (int g = 0; g < n; g++) { int k = n / 2 + (g % 2 ? -(g + 1) / 2 : g / 2); if (k >= 0 && k < n && daftar[k].size() >= 0.8f * md) { acuan = k; break; } }
  bintangAcuan = (int)daftar[acuan].size(); bobot[acuan] = 1; if (bintangAcuan < 8) { catatan = "bintang yang terlihat hanya " + std::to_string(bintangAcuan); dipakai = 1; return false; }
  double gj2 = 0; int ada = 1;
  for (int arah = -1; arah <= 1; arah += 2) { Homo akhir, langkah; bool punya = false; int gagal = 0;
    for (int i = acuan + arah; i >= 0 && i < n; i += arah) { Homo H; int c = 0; double e = 9; bool ok = false; Homo tebak = akhir; if (punya) for (int k = 0; k <= gagal; k++) tebak = kali(langkah, tebak);
      ok = cocokkan(daftar[acuan], daftar[i], tebak, punya ? 5 + 2 * gagal : 7, H, c, e);
      if (!ok) { Homo t; if (tebakGeser(daftar[acuan], daftar[i], t)) ok = cocokkan(daftar[acuan], daftar[i], t, 12, H, c, e); }
      if (!ok) { gagal++; continue; }
      langkah = kali(H, balik(akhir)); double z = langkah.m[8]; for (auto &v : langkah.m) v /= z; if (gagal) { punya = false; } else punya = true; akhir = H; gagal = 0; ubah[i] = H; gj2 += e; ada++;
      float q = daftar[i].size() / std::max(1.f, md); bobot[i] = std::min(1.15f, std::max(0.35f, q)); } }
  dipakai = ada; galatRata = ada > 1 ? gj2 / (ada - 1) : 0;
  buatTopeng(pemandangan);
  // Di foto mana pun, piksel pemandangan tidak boleh ikut ke tumpukan langit.
  { F32 t; int rb = std::max(6, w / 200); kotak(topeng, t, rb); float bts = 1.f - 0.5f / ((2 * rb + 1) * (2 * rb + 1)); for (size_t i = 0; i < t.d.size(); i++) boleh.d[i] = t.d[i] > bts ? 1 : 0; }
  return ada >= std::max(2, n / 4);
}

static inline float kubik(float t, int k) {  // Catmull-Rom
  switch (k) { case 0: return ((-0.5f * t + 1.f) * t - 0.5f) * t; case 1: return (1.5f * t - 2.5f) * t * t + 1.f; case 2: return ((-1.5f * t + 2.f) * t + 0.5f) * t; default: return (0.5f * t - 0.5f) * t * t; }
}

void TumpukBintang::tumpuk(int i, Foto &f) {
  if (i < 0 || i >= n || bobot[i] <= 0) return;
  // Kurangi bintik panas dan, bila ada, foto gelap. Dasar 0 digeser supaya derau negatif tidak terpotong.
  if (ng) for (int k = 0; k < 3; k++) { float s = 1.f / ng; float md = 0; { vector<float> v; for (size_t q = 0; q < gj[k].d.size(); q += 97) v.push_back(gj[k].d[q] * s); md = persen(v, 0.5f); } for (size_t q = 0; q < f.c[k].d.size(); q++) { float d = gj[k].d[q] * s - md; if (d > 0) f.c[k].d[q] = (uint16_t)std::max(0.f, f.c[k].d[q] - d); } }
  for (auto &q : noda) for (int k = 0; k < 3; k++) f.c[k].d[q.i] = (uint16_t)std::max(0.f, f.c[k].d[q.i] - q.d[k]);
  const Homo H = ubah[i]; float bb = bobot[i];
  bagi(h, [&](int a, int z) { vector<float> r(w), g(w), b(w); vector<uint8_t> sah(w);
    for (int y = a; y < z; y++) { for (int x = 0; x < w; x++) { double u, v; H.pakai(x, y, u, v); int X = (int)std::floor(u), Y = (int)std::floor(v); if (X < 1 || Y < 1 || X >= w - 2 || Y >= h - 2 || !boleh(X, Y)) { sah[x] = 0; r[x] = g[x] = b[x] = 0; continue; } sah[x] = 1; float fx = (float)(u - X), fy = (float)(v - Y), kx[4], ky[4]; for (int k = 0; k < 4; k++) { kx[k] = kubik(fx, k); ky[k] = kubik(fy, k); } float o[3];
        for (int c = 0; c < 3; c++) { float s = 0; for (int j = 0; j < 4; j++) { const uint16_t *p = f.c[c].b(Y - 1 + j) + X - 1; s += ky[j] * (kx[0] * p[0] + kx[1] * p[1] + kx[2] * p[2] + kx[3] * p[3]); } o[c] = std::max(0.f, s); } r[x] = o[0]; g[x] = o[1]; b[x] = o[2]; }
      float *J0 = sj[0].b(y), *J1 = sj[1].b(y), *J2 = sj[2].b(y), *l1 = sL.b(y), *l2 = sL2.b(y), *ml = smaxL.b(y), *mk = masuk.b(y); uint32_t *m = smax.b(y);
      for (int x = 0; x < w; x++) { if (!sah[x]) continue; float l = luma(r[x], g[x], b[x]);
        // Setelah beberapa foto, garis satelit dan pesawat dikenali dan diredam.
        float q = bb; if (mk[x] > 5) { float rt = l1[x] / mk[x], sd = std::sqrt(std::max(0.f, l2[x] / mk[x] - rt * rt)); if (l > rt + 5.f * sd + 0.25f * rt + 60) q *= 0.02f; }
        J0[x] += q * r[x]; J1[x] += q * g[x]; J2[x] += q * b[x]; l1[x] += q * l; l2[x] += q * l * l; mk[x] += q; if (l > ml[x] && q > 0.1f) { ml[x] = l; m[x] = kemas(r[x], g[x], b[x]); } } } });
}

// Memisahkan langit dan pemandangan. Petak berisi bintang pasti langit, lalu meluas sampai bertemu garis siluet.
void TumpukBintang::buatTopeng(int mode) {
  topeng = F32(w, h, 1.f); if (mode == 0) return;
  const int p = 12; F32 L(w, h); for (size_t i = 0; i < L.d.size(); i++) L.d[i] = luma(diam.c[0].d[i], diam.c[1].d[i], diam.c[2].d[i]);
  F32 k = kecilkan(L, p); int gw = k.w, gh = k.h; float dasar = persen(k.d, 0.5f) * 0.08f + 4; for (auto &v : k.d) v = std::log(v + dasar); F32 s; gauss(k, s, 1.0f);
  F32 kep(gw, gh); double tot = 0; for (auto &b : daftar[acuan]) { int x = std::min(gw - 1, (int)(b.x / p)), y = std::min(gh - 1, (int)(b.y / p)); int c = 0; for (int i = 0; i < n; i += std::max(1, n / 6)) { if (bobot[i] <= 0) continue; double u, v; ubah[i].pakai(b.x, b.y, u, v); for (auto &q : daftar[i]) if (std::fabs(q.x - u) < 1.6 && std::fabs(q.y - v) < 1.6) { c++; break; } } if (c >= 2) { kep(x, y) += 1; tot++; } }
  F32 kp; kotak(kep, kp, std::max(6, gw / 22)); float rt = (float)(tot / (gw * gh));
  // Derau gradien diukur di daerah berbintang.
  F32 gr(gw, gh); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float dx = s.jepit(x + 1, y) - s.jepit(x - 1, y), dy = s.jepit(x, y + 1) - s.jepit(x, y - 1); gr(x, y) = std::sqrt(dx * dx + dy * dy); }
  vector<float> gl; for (size_t i = 0; i < gr.d.size(); i++) if (kp.d[i] > 0.5f * rt) gl.push_back(gr.d[i]); float g0 = persen(gl, 0.75f) + 0.01f;
  // Benih pemandangan, yaitu bagian bawah yang kosong dari bintang.
  vector<std::pair<int, int>> bl, bt; for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) if (kep(x, y) > 0) bl.push_back({x, y});
  for (int x = 0; x < gw; x++) for (int y = gh - 1; y >= gh - std::max(2, gh / 40); y--) if (kp(x, y) < 0.04f * rt) bt.push_back({x, y});
  if (bt.size() < (size_t)(gw * 0.25) || bl.size() < 12) { if (mode != 1) return; }
  auto jalar = [&](const vector<std::pair<int, int>> &b) { F32 d(gw, gh, 1e9f); using Q = std::pair<float, int>; std::priority_queue<Q, vector<Q>, std::greater<Q>> q; for (auto &e : b) { d(e.first, e.second) = 0; q.push({0, e.second * gw + e.first}); } const int X[] = {1, -1, 0, 0, 1, 1, -1, -1}, Y[] = {0, 0, 1, -1, 1, -1, 1, -1};
    while (!q.empty()) { auto [v, i] = q.top(); q.pop(); int x = i % gw, y = i / gw; if (v > d(x, y)) continue; for (int t = 0; t < 8; t++) { int a = x + X[t], c = y + Y[t]; if (a < 0 || c < 0 || a >= gw || c >= gh) continue; float e = gr(a, c) / g0; float nv = v + (t > 3 ? 1.414f : 1.f) * (0.05f + e * e * 0.2f + std::fabs(s(a, c) - s(x, y)) * 8.f); if (nv < d(a, c)) { d(a, c) = nv; q.push({nv, c * gw + a}); } } } return d; };
  F32 dl = jalar(bl), dt = jalar(bt), m(gw, gh); for (size_t i = 0; i < m.d.size(); i++) m.d[i] = dl.d[i] <= dt.d[i] ? 1.f : 0.f;
  // Lubang kecil dirapikan, lalu tepinya mengikuti siluet asli.
  for (int k2 = 0; k2 < 2; k2++) { F32 t; kotak(m, t, 2); for (size_t i = 0; i < m.d.size(); i++) m.d[i] = t.d[i] > 0.5f ? 1.f : 0.f; }
  double isi = 0; for (float v : m.d) isi += v; isi /= m.d.size(); if (isi > 0.985 && mode != 1) { return; }
  // Pucuk pohon dan celah antar daun ditentukan dari terang setempat, langit selalu lebih terang daripada siluet.
  const int c3 = 3; F32 kl = kecilkan(L, c3); F32 kh; gauss(kl, kh, 0.8f); int kw = kl.w, kt = kl.h; for (auto &v : kh.d) v = std::log(v + dasar * 0.5f);
  F32 lb = besarkan(m, kw, kt); for (auto &v : lb.d) v = v > 0.5f ? 1.f : 0.f; F32 ls, lg, bs, bg2, t1(kw, kt), t2(kw, kt);
  int pita = std::max(6, kt / 9);
  for (int ulang = 0; ulang < 4; ulang++) { int rj = std::max(8, kw / (ulang < 2 ? 18 : 30)); F32 dalam; kotak(lb, dalam, 2);
    for (size_t i = 0; i < t1.d.size(); i++) { t1.d[i] = dalam.d[i] > 0.99f ? 1.f : 0.f; t2.d[i] = dalam.d[i] < 0.01f ? 1.f : 0.f; } kotak(t1, bs, rj); kotak(t2, bg2, rj);
    F32 a1(kw, kt), a2(kw, kt); for (size_t i = 0; i < t1.d.size(); i++) { a1.d[i] = t1.d[i] * kh.d[i]; a2.d[i] = t2.d[i] * std::min(kh.d[i], 99.f); } kotak(a1, ls, rj); kotak(a2, lg, rj);
    F32 dk; kotak(lb, dk, pita); F32 br = lb; 
    for (size_t i = 0; i < t1.d.size(); i++) { float q = bs.d[i] > 0.01f ? ls.d[i] / bs.d[i] : 0, r = bg2.d[i] > 0.01f ? lg.d[i] / bg2.d[i] : 0; bool sah = bs.d[i] > 0.01f && bg2.d[i] > 0.01f && q - r > 0.35f; ls.d[i] = q; lg.d[i] = r; if (sah && dk.d[i] > 0.02f && dk.d[i] < 0.98f) br.d[i] = (kh.d[i] - r) / (q - r) > 0.5f ? 1.f : 0.f; }
    // Hanya yang tersambung ke pemandangan utama atau langit utama yang diterima.
    Bidang<uint8_t> yakin(kw, kt, 0); vector<int> tumpukan; for (int y = 0; y < kt; y++) for (int x = 0; x < kw; x++) if (br(x, y) < 0.5f && (y == kt - 1 || (lb(x, y) < 0.5f && dalam(x, y) < 0.01f))) { yakin(x, y) = 1; tumpukan.push_back(y * kw + x); }
    while (!tumpukan.empty()) { int i = tumpukan.back(); tumpukan.pop_back(); int x = i % kw, y = i / kw; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { int X = x + a, Y = y + b; if (X < 0 || Y < 0 || X >= kw || Y >= kt || yakin(X, Y) || br(X, Y) > 0.5f) continue; yakin(X, Y) = 1; tumpukan.push_back(Y * kw + X); } }
    for (size_t i = 0; i < lb.d.size(); i++) lb.d[i] = yakin.d[i] ? 0.f : 1.f;
    // Lampu rumah bukan langit. Yang diterima hanya daerah terang yang luas.
    Bidang<int> no(kw, kt, 0); int cap = 0; vector<vector<int>> pulau; size_t terluas = 0; for (int i0 = 0; i0 < kw * kt; i0++) { if (no.d[i0] || lb.d[i0] < 0.5f) continue; cap++; vector<int> isi_{i0}; no.d[i0] = cap; for (size_t q = 0; q < isi_.size(); q++) { int x = isi_[q] % kw, y = isi_[q] / kw; const int X[] = {1, -1, 0, 0}, Y[] = {0, 0, 1, -1}; for (int t = 0; t < 4; t++) { int a = x + X[t], b = y + Y[t]; if (a < 0 || b < 0 || a >= kw || b >= kt || no(a, b) || lb(a, b) < 0.5f) continue; no(a, b) = cap; isi_.push_back(b * kw + a); } } terluas = std::max(terluas, isi_.size()); pulau.push_back(std::move(isi_)); } for (auto &u : pulau) if (u.size() < std::max((size_t)kw * kt / 400, terluas / 16)) for (int q : u) lb.d[q] = 0.f; }
  // Batas yang benar selalu punya beda terang. Kalau tidak ada, seluruh gambar memang langit.
  { F32 d2; kotak(lb, d2, 2); vector<float> beda; for (int x = 2; x < kw - 2; x++) for (int y = 8; y < kt - 8; y++) if (lb(x, y - 1) > 0.5f && lb(x, y) < 0.5f) beda.push_back(kh(x, y - 5) - kh(x, std::min(kt - 1, y + 5))); if (mode != 1 && (beda.size() < (size_t)kw / 12 || persen(beda, 0.5f) < 0.3f)) { topeng = F32(w, h, 1.f); return; } }
  // Tepi halus dari perbandingan terang pada ukuran penuh.
  F32 H1 = besarkan(lb, w, h), Hs = besarkan(ls, w, h), Hg = besarkan(lg, w, h), tp, Lh; kotak(H1, tp, 4); gauss(L, Lh, 0.7f);
  bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) { float v = H1(x, y) > 0.5f ? 1.f : 0.f; float e = tp(x, y), q = Hs(x, y), r = Hg(x, y); if (e > 0.02f && e < 0.98f && q - r > 0.35f) { float u = (std::log(Lh(x, y) + dasar * 0.5f) - r) / (q - r); v = std::min(1.f, std::max(0.f, (u - 0.35f) * 2.6f)); } topeng(x, y) = v; } });
}

// Permukaan halus untuk cahaya kota dan kabut. Bima Sakti yang lebih terang dari sekitarnya sengaja tidak ikut.
static void modelLatar(const F32 *b, const F32 &m, vector<double> *koef, double yb) {
  int w = b[0].w, h = b[0].h; auto dasar = [&](double x, double y, double *o) { o[0] = 1; o[1] = x; o[2] = y; o[3] = x * x; o[4] = x * y; o[5] = y * y; o[6] = std::exp((y - 1) * 3.0); o[7] = x * o[6]; };
  const int N = 8; F32 L(w, h); for (size_t i = 0; i < L.d.size(); i++) L.d[i] = luma(b[0].d[i], b[1].d[i], b[2].d[i]); vector<float> bo(L.d.size()); for (size_t i = 0; i < bo.size(); i++) bo[i] = m.d[i] > 0.92f ? 1.f : 0.f;
  vector<float> asal = bo;
  auto cocok = [&](const F32 &v, vector<double> &k) { vector<double> A(N * N, 0), B(N, 0); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float q = bo[y * w + x]; if (q <= 0) continue; double o[N]; dasar(2.0 * x / w - 1, 2.0 * y / yb - 1, o); for (int i = 0; i < N; i++) { for (int j = 0; j < N; j++) A[i * N + j] += q * o[i] * o[j]; B[i] += q * o[i] * v(x, y); } } double t = 0; for (int i = 0; i < N; i++) t += A[i * N + i]; for (int i = 1; i < N; i++) A[i * N + i] += t * 2e-4; if (!pecahkan(A, B, N)) { B.assign(N, 0); } k = B; };
  for (int p = 0; p < 10; p++) { vector<double> k; cocok(L, k); vector<float> e; vector<float> sisa(bo.size()); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { double o[N], v = 0; dasar(2.0 * x / w - 1, 2.0 * y / yb - 1, o); for (int i = 0; i < N; i++) v += k[i] * o[i]; sisa[y * w + x] = (float)(L(x, y) - v); if (asal[y * w + x] > 0) e.push_back(sisa[y * w + x]); } if (e.empty()) break; float tg = persen(e, 0.35f), sb = std::max(1e-3f, tg - persen(e, 0.08f)); float atas = p < 5 ? 6.f - p : 1.2f; for (size_t i = 0; i < bo.size(); i++) { if (asal[i] <= 0) continue; float d = (sisa[i] - tg) / sb; bo[i] = d > atas ? 0.02f : (d < -4 ? 0.2f : 1.f); } }
  for (int c = 0; c < 3; c++) cocok(b[c], koef[c]);
}

// Mengisi bagian yang kosong dari sekitarnya, mulai dari yang dekat sampai yang jauh.
static void isi(F32 *c, int nc, const U8 &sah, std::initializer_list<int> jari) {
  int w = c[0].w, h = c[0].h; F32 m(w, h); for (size_t i = 0; i < m.d.size(); i++) m.d[i] = sah.d[i] ? 1.f : 0.f; U8 sudah = sah; F32 t(w, h), b, a;
  for (int r : jari) { kotak(m, b, r); bool sisa = false; vector<F32> baru(nc); for (int k = 0; k < nc; k++) { for (size_t i = 0; i < t.d.size(); i++) t.d[i] = sah.d[i] ? c[k].d[i] : 0.f; kotak(t, baru[k], r); }
    for (size_t i = 0; i < t.d.size(); i++) { if (sudah.d[i]) continue; if (b.d[i] > 0.08f) { for (int k = 0; k < nc; k++) c[k].d[i] = baru[k].d[i] / b.d[i]; sudah.d[i] = 1; } else sisa = true; } if (!sisa) return; }
}

void TumpukBintang::jadi(Tumpukan &t) {
  t.w = w; t.h = h; t.dipakai = dipakai; t.topeng = U8(w, h); t.masuk = U8(w, h);
  for (size_t i = 0; i < t.topeng.d.size(); i++) t.topeng.d[i] = (uint8_t)std::lround(topeng.d[i] * 255.f); topeng.lepas();
  if (dipakai < 2) { t.langit = diam; std::fill(t.masuk.d.begin(), t.masuk.d.end(), 255); }
  else { rata(sj, sL, sL2, smaxL, smax, &masuk, dipakai, t.langit); vector<float> q; for (size_t i = 0; i < masuk.d.size(); i += 31) q.push_back(masuk.d[i]); float penuh = std::max(1e-3f, persen(q, 0.8f)); for (size_t i = 0; i < masuk.d.size(); i++) t.masuk.d[i] = (uint8_t)std::lround(std::min(1.f, masuk.d[i] / penuh) * 255.f);
    // Bagian langit yang tidak kebagian foto sama sekali memakai tumpukan diam.
    for (int k = 0; k < 3; k++) for (size_t i = 0; i < masuk.d.size(); i++) if (masuk.d[i] < 0.5f) { t.langit.c[k].d[i] = diam.c[k].d[i]; if (k == 2) t.masuk.d[i] = boleh.d[i] ? 60 : 0; } }
  for (auto &x : sj) x.lepas(); for (auto &x : gj) x.lepas(); sL.lepas(); sL2.lepas(); smaxL.lepas(); smax.lepas(); masuk.lepas(); boleh.lepas(); larang.lepas(); t.diam = std::move(diam);
}

bool Tumpukan::simpan(const std::string &p) const {
  FILE *f = fopen(p.c_str(), "wb"); if (!f) return false; int kep[4] = {0x4d484331, w, h, dipakai}; bool ok = fwrite(kep, 4, 4, f) == 4; size_t n = (size_t)w * h;
  for (const Foto *x : {&langit, &diam}) for (int k = 0; k < 3; k++) ok = ok && fwrite(x->c[k].d.data(), 2, n, f) == n; ok = ok && fwrite(topeng.d.data(), 1, n, f) == n && fwrite(masuk.d.data(), 1, n, f) == n; return fclose(f) == 0 && ok;
}
bool Tumpukan::muat(const std::string &p, int kecil) {
  FILE *f = fopen(p.c_str(), "rb"); if (!f) return false; int kep[4]; if (fread(kep, 4, 4, f) != 4 || kep[0] != 0x4d484331 || kep[1] < 16 || kep[2] < 16 || kep[1] > 20000 || kep[2] > 20000) { fclose(f); return false; }
  int W = kep[1], H = kep[2], q = std::max(1, kecil); w = W / q; h = H / q; dipakai = kep[3]; langit = Foto(w, h); diam = Foto(w, h); topeng = U8(w, h); masuk = U8(w, h); bool ok = true;
  auto baca16 = [&](U16 &o) { vector<uint16_t> b((size_t)W * q); for (int y = 0; y < h && ok; y++) { ok = fread(b.data(), 2, b.size(), f) == b.size(); for (int x = 0; x < w; x++) { uint32_t s = 0; for (int j = 0; j < q; j++) for (int i = 0; i < q; i++) s += b[(size_t)j * W + x * q + i]; o(x, y) = (uint16_t)(s / (q * q)); } } fseek(f, (long)((size_t)(H - h * q) * W * 2), SEEK_CUR); };
  auto baca8 = [&](U8 &o) { vector<uint8_t> b((size_t)W * q); for (int y = 0; y < h && ok; y++) { ok = fread(b.data(), 1, b.size(), f) == b.size(); for (int x = 0; x < w; x++) { uint32_t s = 0; for (int j = 0; j < q; j++) for (int i = 0; i < q; i++) s += b[(size_t)j * W + x * q + i]; o(x, y) = (uint8_t)(s / (q * q)); } } fseek(f, (long)((size_t)(H - h * q) * W), SEEK_CUR); };
  for (Foto *x : {&langit, &diam}) for (int k = 0; k < 3; k++) baca16(x->c[k]); baca8(topeng); baca8(masuk); fclose(f); return ok;
}
bool Tumpukan::tulisTiff(const std::string &p) const {
  FILE *f = fopen(p.c_str(), "wb"); if (!f) return false; uint32_t data = (uint32_t)w * h * 6, mulai = 256; vector<uint8_t> k(mulai, 0);
  auto t16 = [&](int o, uint32_t v) { k[o] = v & 255; k[o + 1] = v >> 8 & 255; }; auto t32 = [&](int o, uint32_t v) { for (int i = 0; i < 4; i++) k[o + i] = v >> (8 * i) & 255; };
  k[0] = k[1] = 'I'; t16(2, 42); t32(4, 8); int o = 10, n = 0; auto isian = [&](int tag, int jenis, uint32_t c, uint32_t v) { t16(o, tag); t16(o + 2, jenis); t32(o + 4, c); t32(o + 8, v); o += 12; n++; };
  isian(256, 4, 1, w); isian(257, 4, 1, h); isian(258, 3, 3, 200); isian(259, 3, 1, 1); isian(262, 3, 1, 2); isian(273, 4, 1, mulai); isian(277, 3, 1, 3); isian(278, 4, 1, h); isian(279, 4, 1, data); isian(284, 3, 1, 1); t16(8, n); t16(200, 16); t16(202, 16); t16(204, 16);
  bool ok = fwrite(k.data(), 1, k.size(), f) == k.size(); vector<uint16_t> lut16(65536); bagi(65536, [&](int a, int z) { for (int i = a; i < z; i++) lut16[i] = (uint16_t)std::lround(keSandi(i / 65535.f) * 65535.f); }, 4096); vector<uint16_t> b((size_t)w * 3);
  for (int y = 0; y < h && ok; y++) { for (int x = 0; x < w; x++) { int m = topeng(x, y); for (int c = 0; c < 3; c++) b[x * 3 + c] = lut16[(langit.c[c](x, y) * m + diam.c[c](x, y) * (255 - m)) / 255]; } ok = fwrite(b.data(), 2, b.size(), f) == b.size(); } return fclose(f) == 0 && ok;
}

// Mengubah tumpukan linear menjadi foto jadi.
void olah(Tumpukan &T, const AturanBintang &A, vector<uint8_t> &out) {
  const int w = T.w, h = T.h; F32 topeng(w, h); for (size_t i = 0; i < topeng.d.size(); i++) topeng.d[i] = T.topeng.d[i] / 255.f; const U8 &masuk = T.masuk; Foto &diam = T.diam;
  // Warna pemandangan di tepi siluet diisi dari dalam, supaya cahaya langit asli tidak menjadi garis terang.
  { U8 s(w, h); bool ada = false; for (size_t i = 0; i < s.d.size(); i++) { s.d[i] = topeng.d[i] < 0.04f; ada |= s.d[i] != 0; } if (ada) { F32 P[3]; for (int k = 0; k < 3; k++) { P[k] = F32(w, h); for (size_t i = 0; i < s.d.size(); i++) P[k].d[i] = diam.c[k].d[i]; } isi(P, 3, s, {5, 14, 40}); for (int k = 0; k < 3; k++) for (size_t i = 0; i < s.d.size(); i++) diam.c[k].d[i] = (uint16_t)std::min(65535.f, std::max(0.f, P[k].d[i])); } }
  F32 C[3]; for (int k = 0; k < 3; k++) { C[k] = F32(w, h); for (size_t i = 0; i < C[k].d.size(); i++) C[k].d[i] = T.langit.c[k].d[i]; T.langit.c[k].lepas(); }
  if (T.dipakai > 1) { U8 s(w, h); for (size_t i = 0; i < s.d.size(); i++) s.d[i] = masuk.d[i] > 30; isi(C, 3, s, {8, 30, 110, 400}); }
  // Polusi cahaya.
  F32 kabut;
  { int p = 48; int gw = std::max(8, w / p), gh = std::max(8, h / p); F32 b[3], mk(gw, gh); for (auto &x : b) x = F32(gw, gh);
    bagi(gh, [&](int a, int z) { vector<float> v; for (int j = a; j < z; j++) for (int i = 0; i < gw; i++) { int x0 = (int)((int64_t)i * w / gw), x1 = (int)((int64_t)(i + 1) * w / gw), y0 = (int)((int64_t)j * h / gh), y1 = (int)((int64_t)(j + 1) * h / gh); double t = 0; int c = 0; for (int k = 0; k < 3; k++) { v.clear(); for (int y = y0; y < y1; y += 3) for (int x = x0; x < x1; x += 3) v.push_back(C[k](x, y)); b[k](i, j) = persen(v, 0.4f); } for (int y = y0; y < y1; y += 3) for (int x = x0; x < x1; x += 3) { t += topeng(x, y) * (masuk(x, y) > 76 ? 1 : 0); c++; } mk(i, j) = (float)(t / c); } }, 2);
    double yb = gh; { int bw = 0; for (int y = 0; y < gh; y++) { int c = 0; for (int x = 0; x < gw; x++) c += mk(x, y) > 0.9f; if (c > gw / 12) bw = y + 1; } yb = std::max(4, bw); } vector<double> K[3]; modelLatar(b, mk, K, yb); float lant[3]; 
    // Tinggi dasar yang disisakan supaya langit tidak hitam mati.
    F32 md[3]; for (int k = 0; k < 3; k++) { md[k] = F32(gw, gh); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { double X = 2.0 * x / gw - 1, Y = std::min(1.0, 2.0 * y / yb - 1); double v = K[k][0] + K[k][1] * X + K[k][2] * Y + K[k][3] * X * X + K[k][4] * X * Y + K[k][5] * Y * Y + (K[k][6] + K[k][7] * X) * std::exp((Y - 1) * 3.0); md[k](x, y) = (float)std::max(0.0, v); } vector<float> q; for (size_t i = 0; i < md[k].d.size(); i++) if (mk.d[i] > 0.9f) q.push_back(md[k].d[i]); lant[k] = persen(q, 0.1f); }
    float ll = luma(lant[0], lant[1], lant[2]), netral[3] = {ll * 0.92f, ll * 0.97f, ll * 1.22f}; float ku = std::min(1.f, std::max(0.f, A.polusi));
    for (int k = 0; k < 3; k++) { F32 B = besarkan(md[k], w, h); if (k == 1) kabut = md[1]; bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) C[k](x, y) = C[k](x, y) - ku * (B(x, y) - 0.45f * netral[k]); }); } }
  // Bintang dipisah dari latar, supaya latar bisa dibersihkan kuat tanpa merusak bintang.
  F32 L(w, h); for (size_t i = 0; i < L.d.size(); i++) L.d[i] = luma(C[0].d[i], C[1].d[i], C[2].d[i]);
  F32 sisa(w, h, 1.f); { F32 S; gauss(L, S, 1.0f); F32 lk, dk; latarKasar(S, lk, dk, 24); F32 bg = besarkan(lk, w, h), sg = besarkan(dk, w, h); U8 m(w, h);
    bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) m(x, y) = S(x, y) - bg(x, y) > 3.2f * sg(x, y) ? 1 : 0; });
    bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) { int s = 0; for (int j = -2; j <= 2 && !s; j++) for (int i = -2; i <= 2; i++) if (m.jepit(x + i, y + j)) { s = 1; break; } if (s) sisa(x, y) = 0; } }); }
  F32 dasar[3]; { F32 g1, g2, t(w, h); for (int s = 0; s < 1; s++) kotak(sisa, g1, 9); kotak(sisa, g2, 40); for (int k = 0; k < 3; k++) { for (size_t i = 0; i < t.d.size(); i++) t.d[i] = C[k].d[i] * sisa.d[i]; F32 a1, a2; kotak(t, a1, 9); kotak(t, a2, 40); dasar[k] = F32(w, h); for (size_t i = 0; i < t.d.size(); i++) dasar[k].d[i] = sisa.d[i] > 0 ? C[k].d[i] : (g1.d[i] > 0.15f ? a1.d[i] / g1.d[i] : (g2.d[i] > 1e-3f ? a2.d[i] / g2.d[i] : C[k].d[i])); } }
  // Pembersih bintik bertingkat. Warna dibersihkan lebih kuat daripada terang.
  F32 dl(w, h); for (size_t i = 0; i < dl.d.size(); i++) dl.d[i] = luma(dasar[0].d[i], dasar[1].d[i], dasar[2].d[i]);
  for (int k = 0; k < 3; k++) for (size_t i = 0; i < dl.d.size(); i++) { C[k].d[i] = std::max(0.f, C[k].d[i] - dasar[k].d[i]); dasar[k].d[i] -= dl.d[i]; } L.lepas();
  int lewati = std::min(3, std::max(0, (int)std::lround(std::log2(2016.0 / w))));
  F32 bl(w, h); { F32 naik = dl, hal, kum(w, h); const float ks[] = {2.9f, 2.6f, 2.0f, 1.3f, 0.7f, 0.3f}, tj[] = {1.f, 1.f, 1.15f, 1.35f, 1.5f, 1.35f}; float sg[] = {0.8f, 1.6f, 3.2f, 6.4f, 12.8f, 25.6f};
    for (int t = lewati; t < 6; t++) { float s0 = sg[t] / (1 << lewati); if (s0 < 4) gauss(naik, hal, s0); else halus(naik, hal, s0); vector<float> v; for (size_t i = 0; i < naik.d.size(); i += 13) if (topeng.d[i] > 0.95f && sisa.d[i] > 0) v.push_back(std::fabs(naik.d[i] - hal.d[i])); float s = persen(v, 0.5f) * 1.4826f, th = ks[t] * s * A.bersih; float gn = 1 + (tj[t] - 1) * A.tonjol; bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) { float d = naik(x, y) - hal(x, y), m = std::fabs(d); float q = m <= th ? 0.1f * d : (d > 0 ? m - 0.9f * th : 0.9f * th - m); kum(x, y) += gn * q; } }); naik = hal; }
    for (size_t i = 0; i < bl.d.size(); i++) bl.d[i] = kum.d[i] + naik.d[i]; }
  dl.lepas(); F32 wr[3]; for (int k = 0; k < 3; k++) { halus(dasar[k], wr[k], std::max(1.5f, (5.f + 4.f * A.bersih) / (1 << lewati))); dasar[k].lepas(); }
  // Regangan. Langit biasa dibuat gelap, Bima Sakti diangkat.
  vector<float> v, kb; auto kbAt = [&](size_t i) { int x = (int)(i % w), y = (int)(i / w); return kabut(std::min(kabut.w - 1, x * kabut.w / w), std::min(kabut.h - 1, y * kabut.h / h)); }; for (size_t i = 0; i < bl.d.size(); i += 17) if (topeng.d[i] > 0.95f) kb.push_back(kbAt(i)); float kbt = persen(kb, 0.5f) * 1.5f; for (size_t i = 0; i < bl.d.size(); i += 17) if (topeng.d[i] > 0.95f && kbAt(i) <= kbt) v.push_back(bl.d[i]); float lo = persen(v, 0.02f), md = persen(v, 0.35f), hi = persen(v, 0.992f); // Satu tingkat foto 8 bit di dekat hitam setara 20. Rentang di bawah empat tingkat hanya berisi pola sensor, jadi tidak diregangkan habis-habisan.
  float rn = std::max(hi - lo, 80.f); float hitam = lo - 0.18f * rn, titik = (md - hitam) / rn; (void)titik; float putih = hi + 0.8f * rn;
  auto kurva = [&](float q) { q = std::max(0.f, q); return std::asinh(6.f * q) / std::asinh(6.f); }; float tgt = 0.115f * A.cerah; float g0 = kurva((md - hitam) / (putih - hitam)); float pk = std::log(std::min(0.6f, std::max(0.03f, tgt))) / std::log(std::min(0.95f, std::max(0.02f, g0))); pk = std::min(3.0f, std::max(0.6f, pk));
  // Pemandangan diterangkan secukupnya.
  float pg = 1, lt0 = 0; { vector<float> q; for (size_t i = 0; i < topeng.d.size(); i += 17) if (topeng.d[i] < 0.1f) q.push_back(luma(diam.c[0].d[i], diam.c[1].d[i], diam.c[2].d[i])); if (!q.empty()) { lt0 = persen(q, 0.01f) * 0.8f; float m = persen(q, 0.6f) - lt0; pg = std::min(8.f, std::max(1.f, 0.0095f * 65535.f / std::max(1.f, m))) * A.cerah; } }
  float skB = 1.f / (putih - hitam); out.resize((size_t)w * h * 4);
  bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; float xb = bl.d[i] - hitam, bx = 1.25f * rn; if (xb > bx) xb = bx + 0.22f * rn * std::log1p((xb - bx) / (0.22f * rn)); float q = std::pow(std::min(1.3f, kurva(xb * skB)), pk); if (q > 0.55f) q = 0.55f + 0.3f * (1 - std::exp(-(q - 0.55f) / 0.3f)); float base = std::max(1e-3f, bl.d[i] - hitam); float o[3];
      float jn = 1.35f * A.warna; for (int k = 0; k < 3; k++) o[k] = q * std::max(0.f, 1 + jn * wr[k].d[i] / (base + 0.25f * rn));
      // Bintang ditambahkan kembali dengan warnanya sendiri.
      float sL_ = luma(C[0].d[i], C[1].d[i], C[2].d[i]); if (sisa.d[i] <= 0 && sL_ > 0) { float e = std::asinh(sL_ * skB * 5.f) / std::asinh(5.f * 12.f); e = std::min(1.f, e * 1.25f); for (int k = 0; k < 3; k++) { float ck = C[k].d[i] / sL_; ck = 1 + (ck - 1) * 0.75f; float s = std::min(1.f, e * std::max(0.f, ck)); o[k] = 1 - (1 - std::min(1.f, o[k])) * (1 - s); } }
      float m = topeng.d[i]; if (m < 0.999f) for (int k = 0; k < 3; k++) { float t = std::max(0.f, diam.c[k].d[i] - lt0) * pg / 65535.f; t = t / (1 + 0.6f * t); o[k] = m * o[k] + (1 - m) * keSandi(t); }
      for (int k = 0; k < 3; k++) out[i * 4 + k] = (uint8_t)std::min(255.f, std::max(0.f, o[k] * 255.f + 0.5f)); out[i * 4 + 3] = 255; } });
}

}  // namespace mc
