// Mode Bintang. Banyak foto langit disejajarkan mengikuti gerak bintang, lalu ditumpuk.
#pragma once
#include "dasar.h"
#include <memory>
#include <random>
#include <string>

namespace mc {

struct Bintangnya { float x, y, terang; };
struct Homo { double m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  void pakai(double x, double y, double &u, double &v) const { double q = m[6] * x + m[7] * y + m[8]; u = (m[0] * x + m[1] * y + m[2]) / q; v = (m[3] * x + m[4] * y + m[5]) / q; } };

// Mencari bintang pada satu bidang luma linear. Piksel tunggal yang menyala (bintik panas) dilewati.
vector<Bintangnya> cariBintang(const F32 &L, int paling = 500, const U8 *larang = nullptr, float ambang = 5.f);
// Homografi dari titik a ke titik b.
bool cocokkan(const vector<Bintangnya> &a, const vector<Bintangnya> &b, const Homo &awal, double jarak, Homo &hasil, int &cocok, double &galat);

struct AturanBintang {
  float cerah = 1.f;       // 0.5 sampai 2
  float warna = 1.f;       // kejenuhan
  float polusi = 1.f;      // kekuatan pembersih polusi cahaya, 0 mati
  float bersih = 1.f;      // kekuatan pembersih bintik
  float tonjol = 1.f;      // penonjol struktur Bima Sakti
  int pemandangan = -1;    // -1 otomatis, 0 hanya langit, 1 ada pemandangan
};

// Hasil tumpukan sebelum diolah. Bisa disimpan lalu diolah ulang dengan setelan lain tanpa menumpuk lagi.
struct Tumpukan {
  int w = 0, h = 0, dipakai = 0;
  Foto langit, diam; U8 topeng, masuk;   // topeng 255 langit, masuk 255 kebagian semua foto
  bool simpan(const std::string &p) const;
  bool muat(const std::string &p, int kecil = 1);
  bool tulisTiff(const std::string &p) const;  // 16 bit, untuk disunting di Lightroom
};
void olah(Tumpukan &t, const AturanBintang &a, vector<uint8_t> &rgba);

class TumpukBintang {
 public:
  TumpukBintang(int w, int h);
  // Langkah satu, semua foto dilihat sekali untuk mencari bintang dan menumpuk diam (pemandangan).
  void lihat(const Foto &f);
  void gelap(const Foto &f);          // foto lensa tertutup, boleh tidak ada
  bool sejajarkan(int pemandangan = -1); // false bila bintangnya terlalu sedikit
  // Langkah dua, foto yang sama urutannya ditumpuk mengikuti bintang.
  void tumpuk(int i, Foto &f);
  void jadi(Tumpukan &t);

  int w, h, n = 0, dipakai = 0, bintangAcuan = 0, acuan = 0, panas = 0;
  double galatRata = 0;
  std::string catatan;
  vector<vector<Bintangnya>> daftar;
  vector<Homo> ubah;                  // dari acuan ke foto i
  vector<float> bobot;

 private:
  F32 topeng;                         // 1 langit, 0 pemandangan
  Foto diam;
  F32 masuk;                          // jumlah bobot tiap piksel langit
  F32 dj[3], dL, dL2, dmaxL; Bidang<uint32_t> dmax;
  F32 gj[3]; int ng = 0;              // foto gelap
  F32 sj[3], sL, sL2, smaxL; Bidang<uint32_t> smax;
  struct Noda { uint32_t i; float d[3]; };
  vector<Noda> noda; U8 larang, boleh;
  void siapkanNoda();
  void buatTopeng(int mode);
};

}  // namespace mc
