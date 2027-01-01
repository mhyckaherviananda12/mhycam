package app.mhycam;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.ImageFormat;
import android.graphics.SurfaceTexture;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CaptureRequest;
import android.hardware.camera2.TotalCaptureResult;
import android.media.ExifInterface;
import android.media.Image;
import android.net.Uri;
import android.os.Build;
import android.util.Log;
import android.util.Range;
import android.util.Size;
import android.view.Surface;
import java.io.File;
import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONException;
import org.json.JSONObject;

/** Urutan kerja kamera dan pengolahan. Satu utas untuk kamera, satu utas untuk mengolah. */
final class Kerja {
    interface Kabar { void kirim(String jenis, JSONObject o); }

    private final Context c;
    private final Kabar kabar;
    final Kamera k;
    private final Gerak gerak;
    private final ExecutorService kam = Executors.newSingleThreadExecutor(), olah = Executors.newSingleThreadExecutor();
    private final SharedPreferences pref;
    private SurfaceTexture st;
    private Surface muka;
    private volatile boolean depan, batal, batalTumpuk, sibuk, mengolah, menumpuk;
    private volatile UjiRana uji;
    private volatile int mintaOlah;
    private int format;
    Size layar = new Size(4, 3);

    Kerja(Context c, Kabar kabar) { this.c = c.getApplicationContext(); this.kabar = kabar; k = new Kamera(this.c); pref = c.getSharedPreferences("setelan", Context.MODE_PRIVATE); gerak = new Gerak(this.c, d -> kabar.kirim("diam", o("ya", d))); olah.execute(() -> Sesi.rapikan(this.c)); }

    static JSONObject o(Object... a) { JSONObject j = new JSONObject(); try { for (int i = 0; i + 1 < a.length; i += 2) j.put((String) a[i], a[i + 1] == null ? JSONObject.NULL : a[i + 1]); } catch (JSONException e) { /* tidak mungkin */ } return j; }
    private void kemajuan(String s, int p) { kabar.kirim("kemajuan", o("teks", s, "persen", p)); }
    private void galat(String s) { kabar.kirim("galat", o("teks", s)); }
    boolean sedangSibuk() { return sibuk || mengolah; }

    JSONObject rana() { String s = pref.getString("rana", null); try { if (s == null) return null; JSONObject r = new JSONObject(s); return r.optInt("v") < 2 ? null : r; } catch (JSONException e) { return null; } }

    /* ---------- Pratinjau ---------- */

    void permukaan(SurfaceTexture t) { kam.execute(() -> { if (muka != null) { k.tutup(); muka.release(); muka = null; } st = t; if (t != null) nyalakan(); }); }
    void keDepan() { depan = true; gerak.mulai(); kam.execute(this::nyalakan); }
    void keBelakang() { gerak.berhenti(); depan = false; batal = true; UjiRana u = uji; if (u != null) u.batal = true; k.batalkan(); kam.execute(k::tutup); }

    private void nyalakan() {
        if (!depan || menumpuk || st == null || c.checkSelfPermission(android.Manifest.permission.CAMERA) != android.content.pm.PackageManager.PERMISSION_GRANTED) return;
        if (k.dev != null && k.ses != null && k.layar != null) return;
        String id = k.belakang();
        if (id == null) { galat("Kamera belakang tidak ditemukan"); return; }
        // Foto mentah ukuran penuh dicoba dulu, kalau HP menolak dipakai JPEG ukuran penuh.
        int[] urut = pref.getBoolean("tanpaYuv", false) ? new int[] {ImageFormat.JPEG} : new int[] {ImageFormat.YUV_420_888, ImageFormat.JPEG};
        for (int f : urut) {
            if (!k.buka(id)) { galat("Kamera sedang dipakai aplikasi lain"); return; }
            layar = Kamera.ukuranLayar(k.c);
            st.setDefaultBufferSize(layar.getWidth(), layar.getHeight());
            if (muka == null) muka = new Surface(st);
            if (k.sesi(muka, Kamera.ukuran(k.c, f, 13_500_000L), f, 4, null)) { format = f; k.mulaiPratinjau(); kabar.kirim("siap", o("lebar", layar.getWidth(), "tinggi", layar.getHeight(), "arah", k.arah(), "foto", k.baca.getWidth() + " x " + k.baca.getHeight(), "format", f == ImageFormat.JPEG ? "JPEG" : "YUV")); return; }
        }
        galat("Kamera HP ini menolak dinyalakan");
    }

    void sentuh(float x, float y) { kam.execute(() -> k.sentuh(x, y)); }
    void perbesar(float z) { kam.execute(() -> k.besar(z)); }

    void berhenti() { batal = batalTumpuk = true; UjiRana u = uji; if (u != null) u.batal = true; k.batalkan(); }

    /* ---------- Mode Foto dan Mode Malam ---------- */

    /** terang adalah rata-rata gambar pratinjau 0 sampai 255, dipakai menaksir seberapa kurang cahayanya. sorot adalah bagian gambar yang sudah putih polos. */
    void jepret(boolean malam, boolean tripod, int miring, double terang, double sorot) {
        if (sibuk) return;
        if (mengolah) { kabar.kirim("pesan", o("teks", "Foto sebelumnya masih diolah")); return; }
        sibuk = true;
        // Goyangan dibaca saat tombol ditekan, bukan saat kamera mulai.
        final float goyang = gerak.rata(); final boolean statis = tripod || malam && goyang >= 0 && goyang < Gerak.DIAM, sandar = goyang >= 0 && goyang < Gerak.SANDAR;
        final double redup = malam ? Math.max(1, Math.min(1.8, 1 + 8 * (sorot - 0.03))) : Math.max(1, Math.min(2.6, 1 + 12 * (sorot - 0.015)));
        kam.execute(() -> {
            long g = 0;
            try {
                if (k.ses == null) nyalakan();
                if (k.ses == null) { galat("Kamera belum siap"); return; }
                long ns = 0; int iso = 0;
                Long e = Kamera.rana(k.akhir); Integer i = Kamera.iso(k.akhir); JSONObject r = rana();
                // Makin gelap makin banyak fotonya, sebab cahaya yang terkumpul menentukan bersihnya hasil.
                boolean gelap = e != null && i != null && (double) e * i > 3e10 || i != null && i >= 1000;
                int n = !malam ? (redup > 1.05 ? 10 : 8) : gelap ? (statis ? 30 : 24) : 15;
                if (malam && e != null && i != null && r != null && r.optDouble("rana", 0) >= 0.5 && k.id.equals(r.optString("id"))) {
                    // Rana lebih panjang dengan ISO lebih kecil menghasilkan foto malam yang jauh lebih bersih.
                    // Kalau kamera otomatis sudah mentok dan gambarnya tetap gelap, kekurangannya ditaksir dari terang pratinjau.
                    int isoMaks = r.optInt("iso", 3200); boolean mentok = i >= isoMaks * 0.8 && e > 6e7;
                    double kali = mentok && terang >= 0 ? Math.max(1, Math.min(200, 0.06 / Math.pow(Math.max(0.8, terang) / 255, 2.2))) : 1, perlu = (double) e * i * kali, mau;
                    perlu /= redup;
                    // Batas rana mengikuti goyangan. Dipegang paling lama sepertiga detik, diam sampai satu detik, dan di tripod sampai empat detik.
                    double batasPegang = goyang < 0 ? (kali > 2 ? 0.333 : gelap ? 0.2 : 0.125) : sandar ? 0.333 : Math.max(0.1, Math.min(0.333, 0.006 / goyang * (kali > 2 ? 1.4 : 1)));
                    if (statis) mau = Math.max(2.5e8, Math.min(Math.min(tripod ? 4 : 1, r.optDouble("rana")) * 1e9, perlu / 800)); else mau = Math.min(batasPegang * 1e9, perlu / 100);
                    // Tiga foto pertama biasanya masih memakai setelan lama, jadi dilebihkan. Mesin penggabung membuangnya sendiri.
                    if (mau > e * 1.3) { ns = (long) mau; iso = (int) Math.max(50, Math.min(isoMaks, perlu / mau)); n = 3 + (statis ? (int) Math.max(6, Math.min(15, Math.round((tripod ? 2.4e10 : 1e10) / mau))) : 15); }
                    if (kali > 6 && !statis) kabar.kirim("saran", o("teks", "Tempatnya sangat gelap. Sandarkan HP di benda yang diam, hasilnya jauh lebih terang"));
                }
                final int banyak = n; final long[] p = {0}; final int lebar = k.baca.getWidth(), tinggi = k.baca.getHeight();
                p[0] = g = Mesin.malamBaru(lebar, tinggi);
                if (malam) Mesin.malamPantau(p[0]);
                final double tiap = (ns > 0 ? ns : e == null ? 6e7 : e) / 1e6;
                kabar.kirim("jepret", o("jumlah", n, "lama", Math.max(900, n * tiap + (ns > 0 ? ns / 1e6 + 400 : 300)), "rana", tiap / 1000, "diam", statis));
                final int tegak = (k.arah() + miring + 360) % 360; final long[] gambarPada = {0}; final Bitmap[] sementara = {null};
                final boolean jpg = format == ImageFormat.JPEG; final int[] masuk = {0}; final Bitmap[] b = {null};
                Kamera.SaatFoto terima = (ke, im, h) -> {
                    boolean ok;
                    if (jpg) { b[0] = baca(im, b[0]); ok = b[0] != null && Mesin.malamBitmap(p[0], b[0]); }
                    else { Image.Plane[] q = im.getPlanes(); ok = Mesin.malamYuv(p[0], q[0].getBuffer(), q[0].getRowStride(), q[1].getBuffer(), q[2].getBuffer(), q[1].getRowStride(), q[1].getPixelStride()); }
                    if (!ok) return;
                    masuk[0]++; boolean tampil = false; long kini = android.os.SystemClock.elapsedRealtime();
                    // Gambar sementara dibuat paling cepat tiap seperempat detik supaya pemotretan tidak tertahan.
                    if (malam && (kini - gambarPada[0] > 260 || masuk[0] == banyak)) {
                        gambarPada[0] = kini; boolean lain = tegak == 90 || tegak == 270; int kw = lebar / 2 * 2 / 4, kh = tinggi / 2 * 2 / 4;
                        if (sementara[0] == null) sementara[0] = Bitmap.createBitmap(lain ? kh : kw, lain ? kw : kh, Bitmap.Config.ARGB_8888);
                        File f = new File(c.getCacheDir(), "kini.tmp"); tampil = Mesin.malamIntip(p[0], banyak, 1.1f, tegak, sementara[0]) && Sesi.tulis(sementara[0], f, 84) && f.renameTo(new File(c.getCacheDir(), "kini.jpg"));
                    }
                    kabar.kirim("foto", o("ke", masuk[0], "dari", banyak, "gambar", tampil));
                };
                int dapat = k.rentetan(n, ns, iso, r == null ? 0 : Math.max(0, r.optInt("cara")), redup, statis, terima, 12_000 + n * Math.max(900, ns / 1_000_000L * 2));
                if (ns > 0 && masuk[0] < 2) {
                    // Rana paksa ditolak di susunan ini, jadi diulang dengan pengatur otomatis.
                    Log.w(Kamera.LOG, "Rana paksa gagal di Mode Malam"); k.batalkan(); Mesin.malamHapus(p[0]); masuk[0] = 0; ns = 0; iso = 0; p[0] = g = Mesin.malamBaru(lebar, tinggi); Mesin.malamPantau(p[0]);
                    dapat = k.rentetan(n, 0, 0, 0, redup, statis, terima, 12_000 + n * 900L);
                }
                if (b[0] != null) b[0].recycle(); if (sementara[0] != null) sementara[0].recycle();
                if (masuk[0] < 2) {
                    if (!jpg && depan) { pref.edit().putBoolean("tanpaYuv", true).apply(); k.tutup(); nyalakan(); galat("Kamera menolak foto mentah. Cara lain sudah disiapkan, coba tekan sekali lagi"); }
                    else galat("Kamera tidak memberi foto (" + dapat + "). Coba sekali lagi");
                    return;
                }
                k.mulaiPratinjau();
                final int putar = (k.arah() + miring + 360) % 360; final long ranaNs = ns > 0 ? ns : e == null ? 0 : e; final int isoPakai = iso > 0 ? iso : i == null ? 0 : i;
                mengolah = true; g = 0;
                olah.execute(() -> {
                    Bitmap h = null; long m = p[0];
                    try {
                        kabar.kirim("olah", o("teks", "Menggabungkan " + masuk[0] + " foto"));
                        boolean lain = putar == 90 || putar == 270; int w = lebar & ~1, t = tinggi & ~1;
                        h = Bitmap.createBitmap(lain ? t : w, lain ? w : t, Bitmap.Config.ARGB_8888);
                        String cat = Mesin.malamSelesai(m, malam ? new float[] {1.1f, 1, 1, 1} : new float[] {1, 1, 1, 0.8f}, putar, h);
                        Mesin.malamHapus(m); m = 0;
                        if (cat == null) { galat("Foto gagal digabung"); return; }
                        Sesi s = Sesi.baru(c, malam ? "malam" : "foto"); File f = s.f("hasil.jpg");
                        if (!Sesi.tulis(h, f, 96)) { s.hapus(); galat("Penyimpanan HP penuh"); return; }
                        s.taruh("jumlah", masuk[0]); s.taruh("catatan", cat); s.taruh("rana", ranaNs / 1e9); s.taruh("iso", isoPakai); s.taruh("layar", Math.round(terang)); s.taruh("goyang", Math.round(goyang * 1e4) / 1e4); s.taruh("redup", Math.round(redup * 100) / 100.0); s.taruh("fokus", k.fokusnya); TotalCaptureResult af = k.akhirFoto; if (af != null && Kamera.rana(af) != null) s.taruh("tercatat", Kamera.rana(af) / 1e9 + " detik ISO " + Kamera.iso(af)); tandai(f, ranaNs / 1e9, isoPakai);
                        kecilkan(s); simpanGaleri(s, f, "jpg", "image/jpeg"); s.simpan(); Sesi.rapikan(c);
                        kabar.kirim("hasil", ringkas(s));
                    } catch (OutOfMemoryError | RuntimeException x) { Log.w(Kamera.LOG, "Foto gagal diolah", x); galat("Foto gagal diolah, memori HP tidak cukup"); }
                    finally { if (m != 0) Mesin.malamHapus(m); if (h != null) h.recycle(); mengolah = false; kabar.kirim("selesaiOlah", o()); }
                });
            } catch (OutOfMemoryError | RuntimeException x) { Log.w(Kamera.LOG, "Foto gagal", x); galat("Foto gagal diambil"); }
            finally { if (g != 0) Mesin.malamHapus(g); sibuk = false; }
        });
    }

    private static Bitmap baca(Image im, Bitmap pakai) {
        java.nio.ByteBuffer b = im.getPlanes()[0].getBuffer(); byte[] d = new byte[b.remaining()]; b.get(d);
        BitmapFactory.Options q = new BitmapFactory.Options(); q.inMutable = true; q.inBitmap = pakai;
        try { return BitmapFactory.decodeByteArray(d, 0, d.length, q); } catch (IllegalArgumentException e) { q.inBitmap = null; return BitmapFactory.decodeByteArray(d, 0, d.length, q); }
    }

    /* ---------- Mode Bintang ---------- */

    /** Memotret terus selama beberapa menit dengan rana panjang, lalu menumpuk semuanya. */
    void bintang(double menit, int tunda, int pemandangan, int miring) {
        if (sibuk || mengolah) return;
        sibuk = true; batal = false;
        kam.execute(() -> {
            Sesi s = null; boolean tumpuk = false;
            try {
                JSONObject r = rana();
                if (r == null || !r.optBoolean("bisa")) { galat("Rana panjang belum tersedia"); return; }
                String id = r.optString("id"); int cara = r.optInt("cara"), iso = Math.min(1600, r.optInt("iso", 1600)); double detik = Math.min(10, r.optDouble("rana", 4));
                for (int i = tunda; i > 0 && !batal; i--) { kabar.kirim("tunda", o("sisa", i)); tidur(1000); }
                if (batal) return;
                k.putarJpeg = 0;
                if (!k.buka(id)) { galat("Kamera tidak bisa dibuka"); return; }
                Size u = Kamera.ukuran(k.c, ImageFormat.JPEG, 13_500_000L); CaptureRequest titip = null;
                if (cara == 3) { CaptureRequest.Builder t = k.paksa(0, (long) (detik * 1e9), iso, true); titip = t == null ? null : t.build(); }
                if (!k.sesi(null, u, ImageFormat.JPEG, 3, titip)) { galat("Kamera menolak rana panjang"); return; }
                Integer arah = k.c.get(CameraCharacteristics.SENSOR_ORIENTATION); k.putarJpeg = ((arah == null ? 90 : arah) + miring + 360) % 360;
                Range<Integer> ri = k.c.get(CameraCharacteristics.SENSOR_INFO_SENSITIVITY_RANGE); int rendah = ri == null ? 100 : ri.getLower();
                // Foto percobaan singkat menentukan ISO dan rana supaya langit tidak gosong.
                kabar.kirim("atur", o("teks", "Mengukur terang langit"));
                double coba = Math.min(2, detik); Kamera.Hasil h = k.satu(k.paksa(cara, (long) (coba * 1e9), iso, true), 20_000);
                double t = h.gambar == null ? -1 : Kamera.rataJpeg(h.gambar)[3]; h.lepas();
                if (batal) return;
                if (t < 0) { galat("Kamera tidak menjawab"); return; }
                double linear = Math.pow(t / 255, 2.2) * detik / coba;
                if (linear > 0.16) { double kurang = 0.1 / linear; int baru = (int) Math.max(rendah, iso * kurang); kurang *= (double) iso / baru; iso = baru; if (kurang < 0.9) detik = Math.max(0.1, detik * kurang); }
                s = Sesi.baru(c, "bintang"); s.taruh("pemandangan", pemandangan); s.taruh("rana", detik); s.taruh("iso", iso); s.simpan();
                final int n = Math.max(4, (int) Math.round(menit * 60 / (detik + 0.05))); int dapat = 0; long mulai = System.currentTimeMillis();
                kabar.kirim("mulaiBintang", o("jumlah", n, "rana", detik, "iso", iso, "total", Math.round(menit * 60), "awal", Math.round(detik + coba * 3)));
                final java.util.concurrent.LinkedBlockingQueue<File> jadi = new java.util.concurrent.LinkedBlockingQueue<>(); final java.util.concurrent.atomic.AtomicInteger gagal = new java.util.concurrent.atomic.AtomicInteger(); final Sesi ini = s;
                k.terus(k.pakai(k.paksa(cara, (long) (detik * 1e9), iso, true)), n, (ke, g) -> {
                    File f = ini.f(String.format(Locale.ROOT, "f_%04d.jpg", ke)); if (Kamera.tulisJpeg(g, f)) { jadi.add(f); return true; } f.delete(); gagal.addAndGet(1000); return false;
                }, gagal);
                int berikut = 2; intipSelesai = 0; lamaIntip = 0; long akhir = System.currentTimeMillis(), pertama = 0; double batas = (detik + coba) * 4000 + 15_000;
                while (dapat < n && !batal) {
                    File f = null; try { f = jadi.poll(400, java.util.concurrent.TimeUnit.MILLISECONDS); } catch (InterruptedException e) { Thread.currentThread().interrupt(); break; }
                    long kini = System.currentTimeMillis();
                    if (f == null) {
                        if (gagal.get() >= 1000) { galat("Penyimpanan HP penuh, memakai foto yang sudah ada"); break; }
                        if (gagal.get() >= 100 || kini - akhir > batas) { galat("Kamera berhenti menjawab"); break; }
                        continue;
                    }
                    akhir = kini; dapat++; if (pertama == 0) pertama = kini; lihatan(s, Uri.fromFile(f));
                    double tiap = dapat > 1 ? (kini - pertama) / 1000.0 / (dapat - 1) : detik;
                    int dari = (int) Math.min(n, Math.max(dapat, dapat + Math.round((menit * 60 - (kini - pertama) / 1000.0) / Math.max(0.05, tiap))));
                    kabar.kirim("foto", o("ke", dapat, "dari", dari, "sesi", s.id, "sisa", Math.max(0, Math.round((dari - dapat) * tiap))));
                    // Jaraknya makin renggang, sebab perubahan di awal paling terasa.
                    // Di antaranya gambar tetap disegarkan, asalkan prosesor sempat beristirahat.
                    if (!sedangIntip && (dapat >= berikut || kini - intipSelesai > Math.max(8000, lamaIntip * 3))) { boolean simpan = dapat >= berikut; if (simpan) berikut = Math.max(dapat + 2, (int) Math.round(dapat * 1.45)); sementara(s, dapat, detik, simpan); }
                    if (dapat >= dari && dapat >= 4) break;
                }
                k.batalkan(); s.taruh("lama", (System.currentTimeMillis() - mulai) / 1000);
                tumpuk = dapat >= 2; if (!tumpuk) { s.hapus(); if (batal) kabar.kirim("batal", o()); }
            } catch (Exception x) { Log.w(Kamera.LOG, "Mode Bintang gagal", x); galat("Pemotretan gagal"); tumpuk = s != null && s.mentah().size() >= 2; }
            finally { k.tutup(); sibuk = false; if (!tumpuk) { kabar.kirim("selesaiBintang", o()); nyalakan(); } }
            if (tumpuk) tumpuk(s.id);
        });
    }

    /** Menumpuk foto yang sudah ada dalam ukuran kecil, supaya kemajuannya bisa dilihat selagi kamera terus memotret. */
    private void sementara(Sesi s, int n, double detik, boolean simpan) {
        sedangIntip = true; final long mulai = System.currentTimeMillis();
        olah.execute(() -> {
            try {
                if (batal || menumpuk) return;
                android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_BACKGROUND);
                String nama = simpan ? "langsung" + n + ".jpg" : "sekarang.jpg"; if (Tumpuk.intip(c, s, n, s.f(nama), () -> batal)) kabar.kirim("langsung", o("sesi", s.id, "foto", n, "detik", Math.round(n * detik), "nama", nama, "simpan", simpan));
            } catch (OutOfMemoryError | RuntimeException e) { Log.w(Kamera.LOG, "Hasil sementara gagal", e); }
            finally { intipSelesai = System.currentTimeMillis(); lamaIntip = intipSelesai - mulai; sedangIntip = false; android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_DEFAULT); }
        });
    }
    private volatile boolean sedangIntip; private volatile long intipSelesai, lamaIntip;

    private static void tidur(long ms) { try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); } }

    /** Salinan kecil satu foto asli, untuk dilihat saat memotret dan dibandingkan dengan hasilnya. */
    private void lihatan(Sesi s, Uri u) {
        Bitmap b = Sesi.baca(c, u, 2, null); if (b == null) return; int p = Sesi.arah(c, u);
        if (p != 0) { android.graphics.Matrix m = new android.graphics.Matrix(); m.postRotate(p); Bitmap d = Bitmap.createBitmap(b, 0, 0, b.getWidth(), b.getHeight(), m, true); if (d != b) b.recycle(); b = d; }
        Sesi.tulis(b, s.f("terakhir.jpg"), 85); b.recycle();
    }

    /* ---------- Menumpuk dan menyunting ---------- */

    void tumpuk(String id) {
        if (mengolah) return;
        // Kamera dimatikan selama menumpuk supaya memori dan baterai dipakai untuk mengolah saja.
        mengolah = menumpuk = true; batalTumpuk = false; kam.execute(k::tutup);
        olah.execute(() -> {
            try {
                Sesi s = Sesi.buka(c, id); if (s == null) { galat("Sesi tidak ditemukan"); return; }
                kabar.kirim("mulaiTumpuk", o("sesi", id));
                if (!s.f("terakhir.jpg").exists() && !s.daftarFoto().isEmpty()) lihatan(s, s.daftarFoto().get(0));
                String e = Tumpuk.jalankan(c, s, new Tumpuk.Kabar() {
                    @Override public void tulis(String t, int p) { kemajuan(t, p); }
                    @Override public boolean batal() { return batalTumpuk; }
                });
                if (e != null) { kabar.kirim("gagalTumpuk", o("teks", e, "sesi", id)); return; }
                s.taruh("aturan", new org.json.JSONArray(java.util.Arrays.asList(1, 1, 1, 1, 1)));
                tandai(s.f("hasil.jpg"), s.info.optDouble("rana", 0) * s.info.optInt("dipakai", 1), s.info.optInt("iso", 0));
                kecilkan(s); simpanGaleri(s, s.f("hasil.jpg"), "jpg", "image/jpeg"); s.simpan(); s.bersihkan(); Sesi.rapikan(c);
                kabar.kirim("hasil", ringkas(s));
            } finally { mengolah = menumpuk = false; kabar.kirim("selesaiOlah", o()); kam.execute(this::nyalakan); }
        });
    }

    private static float[] aturan(String j) { float[] v = Tumpuk.BAKU.clone(); try { org.json.JSONArray a = new org.json.JSONArray(j); for (int i = 0; i < 5; i++) v[i] = (float) Math.max(0, Math.min(3, a.optDouble(i, 1))); } catch (JSONException e) { /* pakai bawaan */ } return v; }

    /** Pratinjau cepat saat geseran digerakkan. Permintaan lama dilewati bila sudah ada yang baru. */
    void pratinjauOlah(String id, String at) {
        final int no = ++mintaOlah;
        olah.execute(() -> {
            if (no != mintaOlah) return;
            Sesi s = Sesi.buka(c, id); if (s == null) return;
            int[] u = Mesin.ukuran(s.f("tumpukan.bin").getPath()); int q = Math.max(1, Math.round(Math.max(u[0], u[1]) / 1400f));
            try { if (Tumpuk.olah(s, aturan(at), q, s.f("coba.jpg"))) kabar.kirim("coba", o("sesi", id, "no", no)); } catch (OutOfMemoryError | RuntimeException e) { galat("Memori HP tidak cukup"); }
        });
    }

    void simpanOlah(String id, String at, boolean tiff) {
        olah.execute(() -> {
            Sesi s = Sesi.buka(c, id); if (s == null) return;
            try {
                if (tiff) {
                    File f = s.f("hasil.tif"); boolean ok = Mesin.tiff(s.f("tumpukan.bin").getPath(), f.getPath()) && Sesi.keGaleri(c, f, "MhyCam_" + id + ".tif", "image/tiff") != null; f.delete();
                    if (ok) kabar.kirim("pesan", o("teks", "TIFF 16 bit tersimpan di Pictures, folder MhyCam")); else galat("TIFF gagal disimpan");
                } else {
                    if (!Tumpuk.olah(s, aturan(at), 1, s.f("hasil.jpg"))) { galat("Gagal menyimpan"); return; }
                    tandai(s.f("hasil.jpg"), s.info.optDouble("rana", 0) * s.info.optInt("dipakai", 1), s.info.optInt("iso", 0));
                    try { s.info.put("aturan", new org.json.JSONArray(at)); } catch (JSONException e) { /* biarkan */ }
                    kecilkan(s); simpanGaleri(s, s.f("hasil.jpg"), "jpg", "image/jpeg"); s.simpan(); s.bersihkan(); kabar.kirim("tersimpan", ringkas(s));
                }
            } catch (OutOfMemoryError | RuntimeException e) { Log.w(Kamera.LOG, "Simpan gagal", e); galat("Memori HP tidak cukup"); }
            finally { kabar.kirim("selesaiOlah", o()); }
        });
    }

    private void kecilkan(Sesi s) {
        File f = s.f("hasil.jpg"); int[] u = Sesi.ukuran(c, Uri.fromFile(f)); s.taruh("lebar", u[0]); s.taruh("tinggi", u[1]);
        for (String[] q : new String[][] {{"layar.jpg", "1600", "88"}, {"kecil.jpg", "320", "80"}}) {
            int paling = Integer.parseInt(q[1]), t = 1; while (Math.max(u[0], u[1]) / (t * 2) >= paling) t *= 2;
            Bitmap b = Sesi.baca(c, Uri.fromFile(f), t, null); if (b == null) continue;
            float z = Math.min(1f, paling / (float) Math.max(b.getWidth(), b.getHeight())); Bitmap d = Bitmap.createScaledBitmap(b, Math.max(1, Math.round(b.getWidth() * z)), Math.max(1, Math.round(b.getHeight() * z)), true);
            Sesi.tulis(d, s.f(q[0]), Integer.parseInt(q[2])); if (d != b) d.recycle(); b.recycle();
        }
    }

    private void simpanGaleri(Sesi s, File f, String akhiran, String jenis) {
        Uri u = Sesi.keGaleri(c, f, "MhyCam_" + s.id + "_" + new SimpleDateFormat("HHmmss", Locale.ROOT).format(new Date()) + "." + akhiran, jenis);
        if (u == null) galat("Hasil ada di aplikasi tapi gagal masuk galeri"); else s.taruh("galeri", u.toString());
    }

    private void tandai(File f, double rana, int iso) {
        try {
            ExifInterface e = new ExifInterface(f.getPath());
            e.setAttribute(ExifInterface.TAG_SOFTWARE, "MhyCam"); e.setAttribute(ExifInterface.TAG_MAKE, Build.MANUFACTURER); e.setAttribute(ExifInterface.TAG_MODEL, Build.MODEL);
            e.setAttribute(ExifInterface.TAG_DATETIME, new SimpleDateFormat("yyyy:MM:dd HH:mm:ss", Locale.ROOT).format(new Date()));
            if (rana > 0) e.setAttribute(ExifInterface.TAG_EXPOSURE_TIME, String.valueOf(rana));
            if (iso > 0) e.setAttribute(ExifInterface.TAG_ISO_SPEED_RATINGS, String.valueOf(iso));
            e.saveAttributes();
        } catch (IOException | RuntimeException x) { Log.w(Kamera.LOG, "Keterangan foto tidak tertulis", x); }
    }

    JSONObject ringkas(Sesi s) {
        JSONObject j = o("sesi", s.id, "ada", s.f("hasil.jpg").exists(), "satu", s.f("terakhir.jpg").exists(), "tumpukan", s.f("tumpukan.bin").exists(), "mentah", s.daftarFoto().size(), "versi", s.f("layar.jpg").lastModified());
        try { java.util.Iterator<String> i = s.info.keys(); while (i.hasNext()) { String q = i.next(); if (!q.equals("foto")) j.put(q, s.info.get(q)); } } catch (JSONException e) { /* tidak mungkin */ }
        return j;
    }

    /** Laporan kamera ditambah catatan lima foto terakhir, supaya penyebab hasil yang kurang bagus bisa dilacak. */
    String laporan() {
        StringBuilder b = new StringBuilder(); JSONObject r = rana(); b.append(r == null ? "MhyCam " + BuildConfigLokal.VERSI + ", kamera belum diperiksa\n" : r.optString("laporan")); int n = 0;
        for (Sesi s : Sesi.semua(c)) { if (++n > 5) break; JSONObject i = s.info; b.append("Foto ").append(s.id).append(' ').append(i.optString("jenis")).append(", ").append(i.optInt("jumlah")).append(" foto, rana ").append(i.optDouble("rana", 0)).append(" ISO ").append(i.optInt("iso")).append(", tercatat ").append(i.optString("tercatat", "kosong")).append(", terang layar ").append(i.optInt("layar", -1)).append(", goyang ").append(i.optDouble("goyang", -1)).append(", diredupkan ").append(i.optDouble("redup", 1)).append(", fokus ").append(i.optString("fokus", "kosong")).append(", ").append(i.optString("catatan")).append(i.has("dipakai") ? " dipakai " + i.optInt("dipakai") + " bintang " + i.optInt("bintang") + " lama " + i.optInt("lama") : "").append('\n'); }
        return b.toString();
    }

    /* ---------- Uji rana ---------- */

    void ujiRana() {
        if (sibuk) return;
        sibuk = true; batal = false;
        kam.execute(() -> {
            JSONObject h = null;
            try { uji = new UjiRana(k, (s, p) -> kabar.kirim("uji", o("teks", s, "persen", p))); h = uji.jalankan(); if (h.optBoolean("selesai")) pref.edit().putString("rana", h.toString()).apply(); }
            catch (Exception e) { Log.w(Kamera.LOG, "Uji rana gagal", e); }
            finally { uji = null; k.tutup(); sibuk = false; }
            if (h == null) galat("Pemeriksaan kamera gagal"); else if (!h.optBoolean("selesai")) h = o("selesai", false);
            kabar.kirim("ujiSelesai", h == null ? o("selesai", false) : h);
            nyalakan();
        });
    }

    void tutup() { keBelakang(); kam.execute(k::selesai); kam.shutdown(); olah.shutdown(); }
}
