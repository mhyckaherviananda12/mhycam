// Menjalankan mesin di komputer untuk pengujian.
#include "../app/src/main/cpp/bintang.h"
#include <chrono>
#include <cstdio>
using namespace mc;
static double kini() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static bool baca(const std::string &p, Foto &f) { FILE *q = fopen(p.c_str(), "rb"); if (!q) return false; vector<uint8_t> b((size_t)f.w * f.h * 3); size_t n = fread(b.data(), 1, b.size(), q); fclose(q); if (n != b.size()) return false; for (size_t i = 0; i < (size_t)f.w * f.h; i++) for (int k = 0; k < 3; k++) f.c[k].d[i] = lut().lin[b[i * 3 + k]]; return true; }
int main(int c, char **v) {
  std::string d = v[1]; int n, w, h; FILE *q = fopen((d + "/info.txt").c_str(), "r"); if (!q || fscanf(q, "%d %d %d", &n, &w, &h) != 3) return 1; fclose(q); if (c > 3) n = std::min(n, atoi(v[3]));
  Foto f(w, h); TumpukBintang t(w, h); double t0 = kini(); for (int i = 0; i < n; i++) { if (!baca(d + "/" + std::string(1, 'f') + (i < 10 ? "00" : i < 100 ? "0" : "") + std::to_string(i) + ".rgb", f)) return 2; t.lihat(f); }
  double t1 = kini(); bool ok = t.sejajarkan(); double t2 = kini(); printf("sejajar %s, dipakai %d dari %d, bintang acuan %d, galat %.3f piksel, bintik panas %d %s\n", ok ? "ya" : "tidak", t.dipakai, n, t.bintangAcuan, t.galatRata, t.panas, t.catatan.c_str());
  for (int i = 0; i < n; i++) { if (!baca(d + "/" + std::string(1, 'f') + (i < 10 ? "00" : i < 100 ? "0" : "") + std::to_string(i) + ".rgb", f)) return 2; t.tumpuk(i, f); } double t3 = kini();
  Tumpukan T; t.jadi(T); int kc = c > 4 ? atoi(v[4]) : 1; if (!T.simpan("/tmp/tumpukan.bin") || !T.muat("/tmp/tumpukan.bin", kc)) return 3; T.tulisTiff(std::string(v[2]) + ".tif"); U8 tp = T.topeng; w = T.w; h = T.h; vector<uint8_t> o; olah(T, AturanBintang(), o); double t4 = kini(); { FILE *z = fopen("/proc/self/status", "r"); char b[200]; while (z && fgets(b, 200, z)) if (!strncmp(b, "VmHWM", 5)) printf("%s", b); if (z) fclose(z); } printf("waktu lihat %.1f, sejajar %.1f, tumpuk %.1f, selesai %.1f detik\n", t1 - t0, t2 - t1, t3 - t2, t4 - t3);
  q = fopen(v[2], "wb"); fprintf(q, "P6\n%d %d\n255\n", w, h); for (size_t i = 0; i < (size_t)w * h; i++) fwrite(&o[i * 4], 1, 3, q); fclose(q);
  q = fopen((std::string(v[2]) + ".mask").c_str(), "wb"); fwrite(tp.d.data(), 1, tp.d.size(), q); fclose(q); return 0;
}
