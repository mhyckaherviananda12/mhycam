// Jembatan antara Java dan mesin pengolah foto.
#include <android/bitmap.h>
#include <jni.h>
#include <mutex>
#include <new>
#include <string>
#include "bintang.h"
#include "malam.h"

using namespace mc;

static std::string teks(JNIEnv *e, jstring s) { if (!s) return ""; const char *c = e->GetStringUTFChars(s, nullptr); std::string o(c ? c : ""); if (c) e->ReleaseStringUTFChars(s, c); return o; }
static void galat(JNIEnv *e, const char *p) { jclass c = e->FindClass("java/lang/RuntimeException"); if (c) e->ThrowNew(c, p); }

struct Kunci {  // memegang piksel bitmap selama dipakai
  JNIEnv *e; jobject b; AndroidBitmapInfo i{}; uint8_t *p = nullptr;
  Kunci(JNIEnv *e_, jobject b_) : e(e_), b(b_) { void *q = nullptr; if (b && AndroidBitmap_getInfo(e, b, &i) == 0 && i.format == ANDROID_BITMAP_FORMAT_RGBA_8888 && AndroidBitmap_lockPixels(e, b, &q) == 0) p = (uint8_t *)q; }
  ~Kunci() { if (p) AndroidBitmap_unlockPixels(e, b); }
};

// Bitmap menjadi foto linear yang sudah tegak. putar 0, 90, 180, atau 270 searah jarum jam.
static bool keFoto(Kunci &k, int putar, Foto &f) {
  int W = k.i.width, H = k.i.height; bool lain = putar == 90 || putar == 270; if (!k.p || f.w != (lain ? H : W) || f.h != (lain ? W : H)) return false; const uint16_t *l = lut().lin;
  bagi(f.h, [&](int a, int z) { for (int y = a; y < z; y++) { uint16_t *r = f.c[0].b(y), *g = f.c[1].b(y), *b = f.c[2].b(y); for (int x = 0; x < f.w; x++) { int X = x, Y = y; if (putar == 90) { X = y; Y = H - 1 - x; } else if (putar == 180) { X = W - 1 - x; Y = H - 1 - y; } else if (putar == 270) { X = W - 1 - y; Y = x; } const uint8_t *p = k.p + (size_t)Y * k.i.stride + X * 4; r[x] = l[p[0]]; g[x] = l[p[1]]; b[x] = l[p[2]]; } } });
  return true;
}
static bool keBitmap(const vector<uint8_t> &o, int w, int h, int putar, Kunci &k) {
  bool lain = putar == 90 || putar == 270; if (!k.p || (int)k.i.width != (lain ? h : w) || (int)k.i.height != (lain ? w : h)) return false;
  bagi(k.i.height, [&](int a, int z) { for (int y = a; y < z; y++) { uint32_t *q = (uint32_t *)(k.p + (size_t)y * k.i.stride); for (int x = 0; x < (int)k.i.width; x++) { int X = x, Y = y; if (putar == 90) { X = y; Y = h - 1 - x; } else if (putar == 180) { X = w - 1 - x; Y = h - 1 - y; } else if (putar == 270) { X = w - 1 - y; Y = x; } memcpy(q + x, &o[((size_t)Y * w + X) * 4], 4); } } });
  return true;
}
static AturanBintang aturan(JNIEnv *e, jfloatArray a) { AturanBintang r; if (!a) return r; float v[5] = {1, 1, 1, 1, 1}; e->GetFloatArrayRegion(a, 0, std::min<jsize>(5, e->GetArrayLength(a)), v); r.cerah = v[0]; r.tonjol = v[1]; r.warna = v[2]; r.polusi = v[3]; r.bersih = v[4]; return r; }

struct SesiBintang { TumpukBintang t; Foto f; SesiBintang(int w, int h) : t(w, h), f(w, h) {} };

#define AMAN(...) try { __VA_ARGS__ } catch (const std::bad_alloc &) { galat(e, "memori HP tidak cukup"); } catch (const std::exception &x) { galat(e, x.what()); }

extern "C" {
JNIEXPORT jlong JNICALL Java_app_mhycam_Mesin_bintangBaru(JNIEnv *e, jclass, jint w, jint h) { AMAN(return (jlong) new SesiBintang(w, h);) return 0; }
JNIEXPORT void JNICALL Java_app_mhycam_Mesin_bintangHapus(JNIEnv *, jclass, jlong p) { delete (SesiBintang *)p; }
JNIEXPORT jint JNICALL Java_app_mhycam_Mesin_bintangLihat(JNIEnv *e, jclass, jlong p, jobject b, jint putar) { AMAN(auto *s = (SesiBintang *)p; Kunci k(e, b); if (!keFoto(k, putar, s->f)) return -1; s->t.lihat(s->f); return (jint)s->t.daftar.back().size();) return -1; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_bintangSejajar(JNIEnv *e, jclass, jlong p, jint pemandangan) { AMAN(return ((SesiBintang *)p)->t.sejajarkan(pemandangan);) return JNI_FALSE; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_bintangTumpuk(JNIEnv *e, jclass, jlong p, jint i, jobject b, jint putar) { AMAN(auto *s = (SesiBintang *)p; if (i < 0 || i >= (int)s->t.bobot.size()) return JNI_FALSE; if (s->t.bobot[i] <= 0) return JNI_TRUE; Kunci k(e, b); if (!keFoto(k, putar, s->f)) return JNI_FALSE; s->t.tumpuk(i, s->f); return JNI_TRUE;) return JNI_FALSE; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_bintangIkut(JNIEnv *, jclass, jlong p, jint i) { auto &b = ((SesiBintang *)p)->t.bobot; return i >= 0 && i < (int)b.size() && b[i] > 0; }
JNIEXPORT jfloatArray JNICALL Java_app_mhycam_Mesin_bintangKabar(JNIEnv *e, jclass, jlong p) { auto &t = ((SesiBintang *)p)->t; float v[6] = {(float)t.n, (float)t.dipakai, (float)t.bintangAcuan, (float)t.galatRata, (float)t.panas, (float)t.acuan}; jfloatArray a = e->NewFloatArray(6); e->SetFloatArrayRegion(a, 0, 6, v); return a; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_bintangSimpan(JNIEnv *e, jclass, jlong p, jstring jalur) { AMAN(auto *s = (SesiBintang *)p; for (auto &c : s->f.c) c.lepas(); Tumpukan t; s->t.jadi(t); return t.simpan(teks(e, jalur));) return JNI_FALSE; }
JNIEXPORT jintArray JNICALL Java_app_mhycam_Mesin_ukuran(JNIEnv *e, jclass, jstring jalur) { int k[4] = {0, 0, 0, 0}; FILE *f = fopen(teks(e, jalur).c_str(), "rb"); if (f) { if (fread(k, 4, 4, f) != 4) k[1] = k[2] = 0; fclose(f); } jintArray a = e->NewIntArray(3); jint v[3] = {k[1], k[2], k[3]}; e->SetIntArrayRegion(a, 0, 3, v); return a; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_olah(JNIEnv *e, jclass, jstring jalur, jint kecil, jfloatArray a, jobject b) { AMAN(Tumpukan t; if (!t.muat(teks(e, jalur), kecil)) return JNI_FALSE; int w = t.w, h = t.h; vector<uint8_t> o; olah(t, aturan(e, a), o); Kunci k(e, b); return keBitmap(o, w, h, 0, k);) return JNI_FALSE; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_tiff(JNIEnv *e, jclass, jstring jalur, jstring tujuan) { AMAN(Tumpukan t; return t.muat(teks(e, jalur)) && t.tulisTiff(teks(e, tujuan));) return JNI_FALSE; }

JNIEXPORT jlong JNICALL Java_app_mhycam_Mesin_malamBaru(JNIEnv *e, jclass, jint w, jint h) { AMAN(return (jlong) new GabungMalam(w, h);) return 0; }
JNIEXPORT void JNICALL Java_app_mhycam_Mesin_malamHapus(JNIEnv *, jclass, jlong p) { delete (GabungMalam *)p; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_malamYuv(JNIEnv *e, jclass, jlong p, jobject y, jint ly, jobject u, jobject v, jint luv, jint lp) { AMAN(auto *g = (GabungMalam *)p; auto *a = (const uint8_t *)e->GetDirectBufferAddress(y), *b = (const uint8_t *)e->GetDirectBufferAddress(u), *c = (const uint8_t *)e->GetDirectBufferAddress(v); if (!a || !b || !c) return JNI_FALSE; if (e->GetDirectBufferCapacity(y) < (jlong)ly * (g->h - 1) + g->w || e->GetDirectBufferCapacity(u) < (jlong)luv * (g->h / 2 - 1) + (g->w / 2 - 1) * lp + 1 || e->GetDirectBufferCapacity(v) < (jlong)luv * (g->h / 2 - 1) + (g->w / 2 - 1) * lp + 1) return JNI_FALSE; g->tambah(a, ly, b, c, luv, lp); return JNI_TRUE;) return JNI_FALSE; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_malamBitmap(JNIEnv *e, jclass, jlong p, jobject bm) { AMAN(auto *g = (GabungMalam *)p; Kunci k(e, bm); int w = g->w, h = g->h; if (!k.p || (int)k.i.width < w || (int)k.i.height < h) return JNI_FALSE; vector<uint8_t> y((size_t)w * h), u((size_t)w * h / 4), v((size_t)w * h / 4);
  bagi(h / 2, [&](int a, int z) { for (int j = a; j < z; j++) for (int i = 0; i < w / 2; i++) { int R = 0, G = 0, B = 0; for (int q = 0; q < 2; q++) for (int r = 0; r < 2; r++) { const uint8_t *s = k.p + (size_t)(j * 2 + q) * k.i.stride + (i * 2 + r) * 4; R += s[0]; G += s[1]; B += s[2]; y[(size_t)(j * 2 + q) * w + i * 2 + r] = (uint8_t)((77 * s[0] + 150 * s[1] + 29 * s[2] + 128) >> 8); } float Y = (0.299f * R + 0.587f * G + 0.114f * B) / 4; u[(size_t)j * w / 2 + i] = (uint8_t)std::min(255.f, std::max(0.f, (B / 4.f - Y) / 1.772f + 128.5f)); v[(size_t)j * w / 2 + i] = (uint8_t)std::min(255.f, std::max(0.f, (R / 4.f - Y) / 1.402f + 128.5f)); } });
  g->tambah(y.data(), w, u.data(), v.data(), w / 2, 1); return JNI_TRUE;) return JNI_FALSE; }
JNIEXPORT void JNICALL Java_app_mhycam_Mesin_malamPantau(JNIEnv *, jclass, jlong p) { ((GabungMalam *)p)->pantau = true; }
JNIEXPORT jboolean JNICALL Java_app_mhycam_Mesin_malamIntip(JNIEnv *e, jclass, jlong p, jint dari, jfloat cerah, jint putar, jobject b) { AMAN(vector<uint8_t> o; int w = 0, h = 0; if (!((GabungMalam *)p)->intip(dari, cerah, o, w, h)) return JNI_FALSE; Kunci k(e, b); return keBitmap(o, w, h, putar, k);) return JNI_FALSE; }
JNIEXPORT jstring JNICALL Java_app_mhycam_Mesin_malamSelesai(JNIEnv *e, jclass, jlong p, jfloatArray a, jint putar, jobject b) { AMAN(auto *g = (GabungMalam *)p; AturanMalam r; if (a) { float v[4] = {1, 1, 1, 1}; e->GetFloatArrayRegion(a, 0, std::min<jsize>(4, e->GetArrayLength(a)), v); r.cerah = v[0]; r.warna = v[1]; r.tajam = v[2]; r.bersih = v[3]; } vector<uint8_t> o; g->selesai(r, o); Kunci k(e, b); if (!keBitmap(o, g->w, g->h, putar, k)) return nullptr; return e->NewStringUTF(g->catatan.c_str());) return nullptr; }
}
