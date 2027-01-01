// Mode Malam. Rentetan foto yang dipegang tangan disejajarkan per petak, digabung, lalu diterangkan.
#pragma once
#include "dasar.h"
#include <string>

namespace mc {

struct AturanMalam { float cerah = 1.f, warna = 1.f, tajam = 1.f, bersih = 1.f; bool statis = false; };

class GabungMalam {
 public:
  GabungMalam(int w, int h) : w(w & ~1), h(h & ~1) {}
  // Foto YUV 420 dari kamera. lp adalah jarak antar contoh warna (1 atau 2).
  void tambah(const uint8_t *y, int ly, const uint8_t *u, const uint8_t *v, int luv, int lp);
  void selesai(const AturanMalam &a, vector<uint8_t> &rgba);
  int w, h, acuan = 0; float rataGabung = 1; std::string catatan;
  // Gambar sementara berukuran seperempat. Terangnya mengikuti banyaknya cahaya yang sudah terkumpul.
  bool pantau = false; bool intip(int dari, float cerah, vector<uint8_t> &rgba, int &iw, int &ih) const;
  int banyak() const { return (int)Y.size(); }
 private:
  vector<U8> Y, U, V; vector<float> tajamnya; vector<char> pakai; int samakan();
  F32 kY, kU, kV, k0; int nk = 0; void kumpulkan(const U8 &y, const U8 &u, const U8 &v);
};

}  // namespace mc
