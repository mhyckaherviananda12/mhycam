package app.mhycam;

import android.graphics.ImageFormat;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraExtensionCharacteristics;
import android.hardware.camera2.CameraMetadata;
import android.hardware.camera2.CaptureRequest;
import android.os.Build;
import android.util.Range;
import android.util.Size;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import org.json.JSONArray;
import org.json.JSONObject;

/**
 * Mencari jalan memakai rana panjang. Daftar kemampuan dari HP hanya dicatat, yang dipercaya adalah hasil pengukuran,
 * yaitu apakah sensor sungguh menahan rana selama yang diminta.
 */
final class UjiRana {
    interface Kabar { void tulis(String s, int persen); }
    private final Kamera k;
    private final Kabar kabar;
    private final StringBuilder lap = new StringBuilder();
    volatile boolean batal;

    UjiRana(Kamera k, Kabar kabar) { this.k = k; this.kabar = kabar; }

    private void catat(String s) { lap.append(s).append('\n'); }

    JSONObject jalankan() throws Exception {
        JSONObject o = new JSONObject();
        catat("Laporan kamera MhyCam " + BuildConfigLokal.VERSI);
        catat("HP " + Build.MANUFACTURER + " " + Build.MODEL + ", Android " + Build.VERSION.RELEASE + ", " + Build.DISPLAY);
        List<String> ids = new ArrayList<>();
        kabar.tulis("Mencari semua kamera", 2);
        for (String s : k.cm.getCameraIdList()) ids.add(s);
        int resmi = ids.size();
        // Sebagian HP Samsung punya nomor kamera yang tidak ikut terdaftar.
        for (int i = 0; i < 130 && !batal; i++) { String s = String.valueOf(i); if (ids.contains(s)) continue; try { if (k.cm.getCameraCharacteristics(s) != null) ids.add(s); } catch (Exception e) { /* nomor kosong */ } }
        catat("Kamera terdaftar " + resmi + ", ditemukan " + ids.size() + " (" + String.join(" ", ids) + ")");
        List<String> calon = new ArrayList<>();
        for (String s : ids) { try { keterangan(s, calon); } catch (Exception e) { catat("Kamera " + s + " tidak terbaca"); } }
        if (calon.isEmpty() && k.belakang() != null) calon.add(k.belakang());
        ekstensi(ids);
        String terbaikId = null; int terbaikCara = -1; double terbaikRana = 0; int isoMaks = 3200;
        int total = Math.max(1, calon.size() * Kamera.CARA), ke = 0;
        cari:
        for (String s : calon) {
            CameraCharacteristics c = k.cm.getCameraCharacteristics(s);
            Size u = Kamera.ukuran(c, ImageFormat.JPEG, 13_500_000L);
            if (u == null) continue;
            for (int cara = 0; cara < Kamera.CARA && !batal; cara++) {
                kabar.tulis("Kamera " + s + ", cara " + (cara + 1) + " dari " + Kamera.CARA, 8 + 88 * ke++ / total);
                if (!k.buka(s)) { catat("Kamera " + s + " tidak bisa dibuka"); continue; }
                CaptureRequest titip = null;
                if (cara == 3) { CaptureRequest.Builder t = k.paksa(0, 1_000_000_000L, 800, true); titip = t == null ? null : t.build(); }
                if (!k.sesi(null, u, ImageFormat.JPEG, 2, titip)) { catat("Kamera " + s + " cara " + (cara + 1) + " sesi ditolak"); continue; }
                Range<Integer> ri = c.get(CameraCharacteristics.SENSOR_INFO_SENSITIVITY_RANGE); int iso = ri == null ? 100 : Math.max(50, ri.getLower());
                lalu = 0.03; terangPendek = -1;
                ukur(s, cara, 0.1, iso);
                // Di ruangan gelap ISO dinaikkan, supaya beda rana pendek dan panjang tetap terlihat di fotonya.
                if (terangPendek >= 0 && terangPendek < 30 && ri != null) { int pendekIso = iso; iso = ri.getUpper(); ukur(s, cara, 0.1, iso); if (terangPendek > 130) { iso = (int) Math.sqrt((double) pendekIso * iso); ukur(s, cara, 0.1, iso); } }
                double capai = ukur(s, cara, 1.0, iso);
                // Setengah detik pun sudah jauh lebih bersih untuk Mode Malam.
                if (capai <= 0) { capai = ukur(s, cara, 0.5, iso); if (capai <= 0) continue; }
                if (capai >= 1) for (double d : new double[] {4, 10}) { if (batal) break; kabar.tulis("Rana " + (int) d + " detik di kamera " + s, 8 + 88 * ke / total); if (ukur(s, cara, d, iso) > 0) capai = d; else break; }
                if (capai > terbaikRana) { terbaikRana = capai; terbaikId = s; terbaikCara = cara; Range<Integer> r = c.get(CameraCharacteristics.SENSOR_INFO_SENSITIVITY_RANGE); if (r != null) isoMaks = r.getUpper(); cahayaTerbaik = cahaya; }
                if (capai >= 10) break cari;
            }
        }
        k.tutup();
        boolean bisa = terbaikRana >= 4;
        String bukti = cahayaTerbaik > 0 ? ", fotonya terbukti makin terang" : ", tempatnya terlalu gelap atau terlalu terang untuk membuktikan cahayanya";
        catat(bisa ? String.format(Locale.ROOT, "HASIL rana panjang bisa, paling lama %.0f detik di kamera %s dengan cara %d%s", terbaikRana, terbaikId, terbaikCara + 1, bukti)
                : terbaikRana > 0 ? String.format(Locale.ROOT, "HASIL rana hanya sampai %.1f detik di kamera %s%s", terbaikRana, terbaikId, bukti) : "HASIL rana tidak bisa dipaksa dari aplikasi lain");
        o.put("v", 2).put("cahaya", cahayaTerbaik).put("bisa", bisa).put("id", terbaikId == null ? "" : terbaikId).put("cara", terbaikCara).put("rana", terbaikRana).put("iso", isoMaks).put("laporan", lap.toString()).put("selesai", !batal).put("hp", Build.MODEL);
        return o;
    }

    private double lalu, terangPendek; private int cahaya, cahayaTerbaik;

    /** Mengembalikan rana yang terbukti ditahan, atau 0. */
    private double ukur(String s, int cara, double detik, int iso) throws Exception {
        CaptureRequest.Builder b = k.paksa(cara, (long) (detik * 1e9), iso, true);
        if (b == null) { catat("Kamera " + s + " cara " + (cara + 1) + " templat tidak ada"); return 0; }
        // Tiga foto dengan setelan sebelumnya harus lewat dulu, baru setelan baru dipakai.
        Kamera.Hasil h = k.satu(b, (long) ((detik * 2 + lalu * 5) * 1000) + 9000);
        Long r = Kamera.rana(h.data); Integer q = Kamera.iso(h.data);
        Float jarak = h.data == null ? null : h.data.get(android.hardware.camera2.CaptureResult.LENS_FOCUS_DISTANCE);
        double[] w = h.gambar == null ? new double[] {-1, -1, -1, -1} : Kamera.rataJpeg(h.gambar); double terang = w[3];
        h.lepas();
        // Kamera kadang hanya mengulang angka yang diminta, jadi waktu nyata dan terang fotonya ikut diperiksa.
        double nyata = h.total / 1000.0; boolean pendek = detik < 0.3, tahan = h.galat == null && nyata >= detik * 0.95, cocok = r == null || r >= detik * 0.8e9; String catatan = "";
        if (pendek) { terangPendek = terang; cahaya = 0; }
        else if (tahan && terangPendek >= 0 && terangPendek < 190 && terang >= 8) {
            if (terang > terangPendek + Math.max(5, terangPendek * 0.3)) cahaya = 1; else if (cahaya == 0) { tahan = false; catatan = ", tidak bertambah terang"; }
        }
        if (!pendek && !tahan && catatan.isEmpty() && h.galat == null) catatan = ", tidak ditahan";
        lalu = detik;
        catat(String.format(Locale.ROOT, "Kamera %s cara %d minta %.1f detik, tercatat %s detik, ISO %s, fokus %s, waktu nyata %.1f detik, terang %.0f, merah %.0f hijau %.0f biru %.0f%s", s, cara + 1, detik,
                r == null ? "kosong" : String.format(Locale.ROOT, "%.3f", r / 1e9), q == null ? "kosong" : q.toString(), jarak == null ? "kosong" : jarak.toString(), nyata, terang, w[0], w[1], w[2], h.galat != null ? ", " + h.galat : catatan));
        return tahan && cocok ? detik : 0;
    }

    private void keterangan(String s, List<String> calon) throws Exception {
        CameraCharacteristics c = k.cm.getCameraCharacteristics(s);
        Integer a = c.get(CameraCharacteristics.LENS_FACING);
        Range<Long> e = c.get(CameraCharacteristics.SENSOR_INFO_EXPOSURE_TIME_RANGE); Range<Integer> i = c.get(CameraCharacteristics.SENSOR_INFO_SENSITIVITY_RANGE);
        int[] m = c.get(CameraCharacteristics.REQUEST_AVAILABLE_CAPABILITIES);
        float[] f = c.get(CameraCharacteristics.LENS_INFO_AVAILABLE_FOCAL_LENGTHS), t = c.get(CameraCharacteristics.LENS_INFO_AVAILABLE_APERTURES);
        Size j = Kamera.ukuran(c, ImageFormat.JPEG, 400_000_000L), y = Kamera.ukuran(c, ImageFormat.YUV_420_888, 400_000_000L), w = Kamera.ukuran(c, ImageFormat.RAW_SENSOR, 400_000_000L), w10 = Kamera.ukuran(c, ImageFormat.RAW10, 400_000_000L);
        boolean belakang = a != null && a == CameraMetadata.LENS_FACING_BACK;
        catat("Kamera " + s + (belakang ? " belakang" : " bukan belakang") + ", tingkat " + Kamera.tingkat(c.get(CameraCharacteristics.INFO_SUPPORTED_HARDWARE_LEVEL)) + ", kemampuan " + Kamera.daftar(m)
                + ", manual " + (Kamera.punya(m, 1) ? "ya" : "tidak") + ", RAW " + (Kamera.punya(m, 3) ? "ya" : "tidak") + " " + (w == null ? "" : w) + " " + (w10 == null ? "" : w10)
                + ", rana " + (e == null ? "kosong" : String.format(Locale.ROOT, "%.5f sampai %.2f detik", e.getLower() / 1e9, e.getUpper() / 1e9)) + ", ISO " + (i == null ? "kosong" : i.getLower() + " sampai " + i.getUpper())
                + ", lensa " + (f == null || f.length == 0 ? "kosong" : f[0] + " mm") + " " + (t == null || t.length == 0 ? "" : "bukaan " + t[0]) + ", JPEG " + j + ", YUV " + y + ", laju " + java.util.Arrays.toString(c.get(CameraCharacteristics.CONTROL_AE_AVAILABLE_TARGET_FPS_RANGES)));
        StringBuilder v = new StringBuilder(); int n = 0;
        try { for (CaptureRequest.Key<?> q : c.getAvailableCaptureRequestKeys()) if (!q.getName().startsWith("android.")) { v.append(q.getName()).append(' '); n++; } } catch (RuntimeException x) { /* tidak tersedia */ }
        if (n > 0) catat("Kunci khusus pabrik di kamera " + s + " ada " + n + ", " + v);
        // Keterangan tambahan dari pabrik sering memuat batas rana yang sebenarnya.
        StringBuilder z = new StringBuilder();
        try {
            for (CameraCharacteristics.Key<?> q : c.getKeys()) {
                if (q.getName().startsWith("android.") || z.length() > 6000) continue;
                Object x; try { x = c.get(q); } catch (RuntimeException g) { continue; }
                String n2 = x == null ? "kosong" : x.getClass().isArray() ? java.util.Arrays.deepToString(new Object[] {x}) : String.valueOf(x);
                z.append(q.getName()).append(' ').append(n2.length() > 140 ? n2.substring(0, 140) : n2).append("; ");
            }
        } catch (RuntimeException x) { /* tidak tersedia */ }
        if (z.length() > 0) catat("Keterangan pabrik kamera " + s + " " + z);
        // Lensa makro dan pengukur jarak dilewati, yang dicoba lensa utama dulu.
        if (belakang && j != null && (long) j.getWidth() * j.getHeight() > 7_000_000L && calon.size() < 6) calon.add(s);
    }

    private void ekstensi(List<String> ids) {
        if (Build.VERSION.SDK_INT < 31) return;
        for (String s : ids) { try { CameraExtensionCharacteristics x = k.cm.getCameraExtensionCharacteristics(s); List<Integer> e = x.getSupportedExtensions(); if (!e.isEmpty()) catat("Mode bawaan pabrik di kamera " + s + " nomor " + e + ", malam " + (e.contains(CameraExtensionCharacteristics.EXTENSION_NIGHT) ? "ya" : "tidak")); } catch (Exception e) { /* tidak ada */ } }
    }
}
