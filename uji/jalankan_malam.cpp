#include "../app/src/main/cpp/malam.h"
#include <chrono>
#include <cstdio>
using namespace mc;
int main(int c, char **v) { std::string d = v[1]; int n, w, h; FILE *q = fopen((d + "/info.txt").c_str(), "r"); if (!q || fscanf(q, "%d %d %d", &n, &w, &h) != 3) return 1; fclose(q); if (c > 3) n = std::min(n, atoi(v[3])); GabungMalam g(w, h); vector<uint8_t> b((size_t)w * h * 3 / 2);
  for (int i = 0; i < n; i++) { char p[300]; snprintf(p, 300, "%s/m%02d.yuv", d.c_str(), i); q = fopen(p, "rb"); if (!q || fread(b.data(), 1, b.size(), q) != b.size()) return 2; fclose(q); g.tambah(b.data(), w, b.data() + w * h, b.data() + w * h + w * h / 4, w / 2, 1); }
  auto t = std::chrono::steady_clock::now(); vector<uint8_t> o; g.selesai(AturanMalam(), o); printf("%s, acuan %d, %.1f detik\n", g.catatan.c_str(), g.acuan, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count()); q = fopen(v[2], "wb"); fprintf(q, "P6\n%d %d\n255\n", g.w, g.h); for (size_t i = 0; i < (size_t)g.w * g.h; i++) fwrite(&o[i * 4], 1, 3, q); fclose(q); return 0; }
