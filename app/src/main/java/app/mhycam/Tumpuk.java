package app.mhycam;

import android.content.Context;
import android.graphics.Bitmap;
import android.net.Uri;
import java.io.File;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/** Menumpuk semua foto satu sesi menjadi tumpukan.bin lalu membuat hasil.jpg. */
final class Tumpuk {
    interface Kabar { void tulis(String s, int persen); boolean batal(); }
    static final float[] BAKU = {1, 1, 1, 1, 1};

    static String jalankan(Context c, Sesi s, Kabar k) {
        List<Uri> semua = s.daftarFoto(), l = new ArrayList<>();
        List<int[]> uk = new ArrayList<>(); Map<Long, Integer> suara = new HashMap<>();
        for (Uri u : semua) {
            int[] z = Sesi.ukuran(c, u); int p = Sesi.arah(c, u); boolean b = p == 90 || p == 270;
            int w = b ? z[1] : z[0], h = b ? z[0] : z[1]; uk.add(new int[] {w, h, p});
            if (w > 0) suara.merge((long) w << 32 | h, 1, Integer::sum);
        }
        long juara = 0; int n = 0; for (Map.Entry<Long, Integer> e : suara.entrySet()) if (e.getValue() > n) { n = e.getValue(); juara = e.getKey(); }
        if (n < 2) return "Butuh paling sedikit dua foto dengan ukuran yang sama";
        int w = (int) (juara >> 32), h = (int) juara;
        List<Integer> putar = new ArrayList<>();
        for (int i = 0; i < semua.size(); i++) if (uk.get(i)[0] == w && uk.get(i)[1] == h) { l.add(semua.get(i)); putar.add(uk.get(i)[2]); }
        if ((long) w * h > 26_000_000L) return "Fotonya terlalu besar. Pakai foto 12 megapiksel, bukan 50 megapiksel";
        long p = 0; Bitmap b = null;
        try {
            p = Mesin.bintangBaru(w, h);
            List<Integer> ada = new ArrayList<>();
            for (int i = 0; i < l.size(); i++) {
                if (k.batal()) return "Dibatalkan";
                k.tulis("Mencari bintang di foto " + (i + 1) + " dari " + l.size(), 2 + 42 * i / l.size());
                b = Sesi.baca(c, l.get(i), 1, b);
                if (b != null && Mesin.bintangLihat(p, b, putar.get(i)) >= 0) ada.add(i);
            }
            if (ada.size() < 2) return "Fotonya tidak terbaca";
            k.tulis("Menyejajarkan bintang", 45);
            boolean ikut = Mesin.bintangSejajar(p, s.info.optInt("pemandangan", -1));
            if (ikut) for (int j = 0; j < ada.size(); j++) {
                if (k.batal()) return "Dibatalkan";
                if (!Mesin.bintangIkut(p, j)) continue;
                k.tulis("Menumpuk foto " + (j + 1) + " dari " + ada.size(), 48 + 40 * j / ada.size());
                b = Sesi.baca(c, l.get(ada.get(j)), 1, b);
                if (b != null) Mesin.bintangTumpuk(p, j, b, putar.get(ada.get(j)));
            }
            float[] v = Mesin.bintangKabar(p);
            s.taruh("jumlah", ada.size()); s.taruh("dipakai", ikut ? (int) v[1] : ada.size()); s.taruh("bintang", (int) v[2]); s.taruh("sejajar", ikut); s.taruh("panas", (int) v[4]);
            if (b != null) { b.recycle(); b = null; }
            k.tulis("Menyatukan langit dan pemandangan", 89);
            File f = s.f("tumpukan.bin");
            if (!Mesin.bintangSimpan(p, f.getPath())) return "Memori penyimpanan HP penuh";
            Mesin.bintangHapus(p); p = 0;
            k.tulis("Memunculkan Bima Sakti", 93);
            if (!olah(s, BAKU, 1, s.f("hasil.jpg"))) return "Hasil tidak bisa dibuat";
            k.tulis("Menyimpan", 98);
            s.simpan();
            return null;
        } catch (OutOfMemoryError | RuntimeException e) {
            android.util.Log.w(Kamera.LOG, "Penumpukan gagal", e);
            return "Gagal menumpuk, " + (e.getMessage() == null ? "memori HP tidak cukup" : e.getMessage());
        } finally { if (p != 0) Mesin.bintangHapus(p); if (b != null) b.recycle(); }
    }

    /** Tumpukan cepat berukuran seperempat dari n foto pertama. */
    static boolean intip(Context c, Sesi s, int n, File tujuan, java.util.function.BooleanSupplier batal) {
        List<File> l = s.mentah(); if (l.size() < 2) return false; if (l.size() > n) l = l.subList(0, n);
        int p = Sesi.arah(c, Uri.fromFile(l.get(0))); long m = 0; Bitmap b = Sesi.baca(c, Uri.fromFile(l.get(0)), 4, null); if (b == null) return false;
        boolean lain = p == 90 || p == 270; int w = lain ? b.getHeight() : b.getWidth(), h = lain ? b.getWidth() : b.getHeight(); File t = s.f("langsung.bin"); Bitmap o = null;
        try {
            m = Mesin.bintangBaru(w, h); int ada = 0;
            for (File f : l) { if (batal.getAsBoolean()) return false; b = Sesi.baca(c, Uri.fromFile(f), 4, b); if (b == null || Mesin.bintangLihat(m, b, p) < 0) return false; ada++; }
            if (Mesin.bintangSejajar(m, s.info.optInt("pemandangan", -1))) for (int i = 0; i < ada; i++) { if (batal.getAsBoolean()) return false; if (!Mesin.bintangIkut(m, i)) continue; b = Sesi.baca(c, Uri.fromFile(l.get(i)), 4, b); if (b != null) Mesin.bintangTumpuk(m, i, b, p); }
            if (!Mesin.bintangSimpan(m, t.getPath())) return false;
            o = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888); return Mesin.olah(t.getPath(), 1, BAKU, o) && Sesi.tulis(o, tujuan, 86);
        } finally { if (m != 0) Mesin.bintangHapus(m); if (b != null) b.recycle(); if (o != null) o.recycle(); t.delete(); }
    }

    /** kecil 1 untuk ukuran penuh, 2 sampai 4 untuk pratinjau cepat. */
    static boolean olah(Sesi s, float[] aturan, int kecil, File tujuan) {
        String t = s.f("tumpukan.bin").getPath(); int[] u = Mesin.ukuran(t); if (u[0] <= 0) return false;
        Bitmap b = Bitmap.createBitmap(u[0] / kecil, u[1] / kecil, Bitmap.Config.ARGB_8888);
        try { return Mesin.olah(t, kecil, aturan, b) && Sesi.tulis(b, tujuan, kecil == 1 ? 96 : 88); } finally { b.recycle(); }
    }
    private Tumpuk() {}
}
