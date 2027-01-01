// Alat dasar mesin MhyCam, yaitu gambar, kerja paralel, kurva sRGB, dan saringan. Tanpa pustaka luar.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <numeric>
#include <thread>
#include <vector>

namespace mc {

using std::vector;

inline int inti() { int n = (int)std::thread::hardware_concurrency(); return n < 1 ? 2 : (n > 8 ? 8 : n); }

// Membagi baris 0..n ke semua inti.
template <class F> void bagi(int n, F f, int kecil = 16) {
  int t = std::min(inti(), std::max(1, n / std::max(1, kecil)));
  if (t <= 1) { f(0, n); return; }
  std::atomic<int> maju{0};
  int potong = std::max(1, n / (t * 4));
  vector<std::thread> v;
  for (int k = 0; k < t; k++) v.emplace_back([&] {
    for (;;) { int a = maju.fetch_add(potong); if (a >= n) return; f(a, std::min(n, a + potong)); }
  });
  for (auto &x : v) x.join();
}

// Satu bidang gambar.
template <class T> struct Bidang {
  int w = 0, h = 0;
  vector<T> d;
  Bidang() {}
  Bidang(int w_, int h_, T v = T()) : w(w_), h(h_), d((size_t)w_ * h_, v) {}
  T *b(int y) { return d.data() + (size_t)y * w; }
  const T *b(int y) const { return d.data() + (size_t)y * w; }
  T &operator()(int x, int y) { return d[(size_t)y * w + x]; }
  T operator()(int x, int y) const { return d[(size_t)y * w + x]; }
  T jepit(int x, int y) const { return (*this)(std::min(std::max(x, 0), w - 1), std::min(std::max(y, 0), h - 1)); }
  void lepas() { w = h = 0; vector<T>().swap(d); }
};
using F32 = Bidang<float>;
using U16 = Bidang<uint16_t>;
using U8 = Bidang<uint8_t>;

// Satu foto linear, tiga bidang 16 bit (0 sampai 65535).
struct Foto {
  int w = 0, h = 0;
  U16 c[3];
  Foto() {}
  Foto(int w_, int h_) : w(w_), h(h_) { for (auto &x : c) x = U16(w_, h_); }
};

inline float keLinear(float s) { return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f); }
inline float keSandi(float l) {
  if (l <= 0.f) return 0.f;
  if (l >= 1.f) return 1.f;
  return l <= 0.0031308f ? l * 12.92f : 1.055f * std::pow(l, 1.f / 2.4f) - 0.055f;
}
struct Lut {
  uint16_t lin[256];
  Lut() { for (int i = 0; i < 256; i++) lin[i] = (uint16_t)std::lround(keLinear(i / 255.f) * 65535.f); }
};
inline const Lut &lut() { static Lut l; return l; }

inline float luma(float r, float g, float b) { return 0.25f * r + 0.6f * g + 0.15f * b; }

// Rata-rata kotak memisah (radius r), tepi dicerminkan dengan menjepit.
inline void kotak(const F32 &in, F32 &out, int r) {
  int w = in.w, h = in.h;
  F32 t(w, h);
  bagi(h, [&](int a, int z) {
    for (int y = a; y < z; y++) {
      const float *s = in.b(y); float *o = t.b(y);
      double q = 0; float k = 1.f / (2 * r + 1);
      for (int i = -r; i <= r; i++) q += s[std::min(std::max(i, 0), w - 1)];
      for (int x = 0; x < w; x++) {
        o[x] = (float)(q * k);
        q += s[std::min(x + r + 1, w - 1)] - s[std::max(x - r, 0)];
      }
    }
  });
  if (out.w != w || out.h != h) out = F32(w, h);
  int lajur = 64;
  bagi((w + lajur - 1) / lajur, [&](int a, int z) {
    for (int g = a; g < z; g++) {
      int x0 = g * lajur, x1 = std::min(w, x0 + lajur);
      double q[64]; float k = 1.f / (2 * r + 1);
      for (int x = x0; x < x1; x++) q[x - x0] = 0;
      for (int i = -r; i <= r; i++) { const float *s = t.b(std::min(std::max(i, 0), h - 1)); for (int x = x0; x < x1; x++) q[x - x0] += s[x]; }
      for (int y = 0; y < h; y++) {
        float *o = out.b(y);
        const float *tambah = t.b(std::min(y + r + 1, h - 1)), *kurang = t.b(std::max(y - r, 0));
        for (int x = x0; x < x1; x++) { o[x] = (float)(q[x - x0] * k); q[x - x0] += tambah[x] - kurang[x]; }
      }
    }
  }, 1);
}
// Pendekatan Gauss, tiga kali kotak.
inline void halus(const F32 &in, F32 &out, float sigma) {
  int r = std::max(1, (int)std::lround(std::sqrt(sigma * sigma * 4 + 1) * 0.5 - 0.5 + 0.35));
  F32 a; kotak(in, a, r); kotak(a, out, r); kotak(out, a, r); out.d.swap(a.d); out.w = in.w; out.h = in.h;
}
// Gauss kecil persis (kernel memisah).
inline void gauss(const F32 &in, F32 &out, float sigma) {
  int r = std::max(1, (int)std::ceil(sigma * 2.5f));
  vector<float> k(2 * r + 1); float s = 0;
  for (int i = -r; i <= r; i++) s += k[i + r] = std::exp(-0.5f * i * i / (sigma * sigma));
  for (auto &v : k) v /= s;
  int w = in.w, h = in.h; F32 t(w, h);
  bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) { const float *q = in.b(y); float *o = t.b(y);
    for (int x = 0; x < w; x++) { float v = 0; for (int i = -r; i <= r; i++) v += k[i + r] * q[std::min(std::max(x + i, 0), w - 1)]; o[x] = v; } } });
  if (out.w != w || out.h != h) out = F32(w, h);
  bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) { float *o = out.b(y); std::fill(o, o + w, 0.f);
    for (int i = -r; i <= r; i++) { const float *q = t.b(std::min(std::max(y + i, 0), h - 1)); float kk = k[i + r]; for (int x = 0; x < w; x++) o[x] += kk * q[x]; } } });
}

// Diperkecil dengan rata-rata blok n x n.
inline F32 kecilkan(const F32 &in, int n) {
  int w = std::max(1, in.w / n), h = std::max(1, in.h / n); F32 o(w, h); float k = 1.f / (n * n);
  bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) for (int x = 0; x < w; x++) { float v = 0; for (int j = 0; j < n; j++) { const float *s = in.b(y * n + j) + x * n; for (int i = 0; i < n; i++) v += s[i]; } o(x, y) = v * k; } }, 4);
  return o;
}
// Contoh bilinear, koordinat dalam piksel.
inline float contoh(const F32 &g, float x, float y) {
  x = std::min(std::max(x, 0.f), (float)g.w - 1.001f); y = std::min(std::max(y, 0.f), (float)g.h - 1.001f);
  if (g.w < 2 || g.h < 2) return g.jepit((int)x, (int)y);
  int i = (int)x, j = (int)y; float u = x - i, v = y - j; const float *a = g.b(j) + i, *b = g.b(j + 1) + i;
  return (a[0] * (1 - u) + a[1] * u) * (1 - v) + (b[0] * (1 - u) + b[1] * u) * v;
}
inline F32 besarkan(const F32 &g, int w, int h) {
  F32 o(w, h); float sx = (float)g.w / w, sy = (float)g.h / h;
  bagi(h, [&](int a, int z) { for (int y = a; y < z; y++) { float *q = o.b(y); for (int x = 0; x < w; x++) q[x] = contoh(g, (x + 0.5f) * sx - 0.5f, (y + 0.5f) * sy - 0.5f); } });
  return o;
}
inline float persen(vector<float> v, float p) {
  if (v.empty()) return 0; size_t k = (size_t)std::min<double>(v.size() - 1, std::max<double>(0, p * (v.size() - 1)));
  std::nth_element(v.begin(), v.begin() + k, v.end()); return v[k];
}
// Saringan terpandu, menjaga tepi.
inline F32 terpandu(const F32 &I, const F32 &p, int r, float eps) {
  int w = I.w, h = I.h; F32 mI, mp, a(w, h), b(w, h), t(w, h);
  kotak(I, mI, r); kotak(p, mp, r);
  for (size_t i = 0; i < t.d.size(); i++) t.d[i] = I.d[i] * p.d[i]; F32 cIp; kotak(t, cIp, r);
  for (size_t i = 0; i < t.d.size(); i++) t.d[i] = I.d[i] * I.d[i]; F32 vI; kotak(t, vI, r);
  for (size_t i = 0; i < t.d.size(); i++) { float q = (cIp.d[i] - mI.d[i] * mp.d[i]) / (std::max(0.f, vI.d[i] - mI.d[i] * mI.d[i]) + eps); a.d[i] = q; b.d[i] = mp.d[i] - q * mI.d[i]; }
  F32 A, B; kotak(a, A, r); kotak(b, B, r);
  for (size_t i = 0; i < t.d.size(); i++) t.d[i] = A.d[i] * I.d[i] + B.d[i];
  return t;
}

using Kabar = std::function<void(float, const char *)>;

}  // namespace mc
