package app.mhycam;

import android.annotation.SuppressLint;
import android.content.Context;
import android.graphics.Rect;
import android.graphics.SurfaceTexture;
import android.hardware.camera2.CameraAccessException;
import android.hardware.camera2.CameraCaptureSession;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraDevice;
import android.hardware.camera2.CameraManager;
import android.hardware.camera2.CameraMetadata;
import android.hardware.camera2.CaptureFailure;
import android.hardware.camera2.CaptureRequest;
import android.hardware.camera2.CaptureResult;
import android.hardware.camera2.TotalCaptureResult;
import android.hardware.camera2.params.MeteringRectangle;
import android.hardware.camera2.params.StreamConfigurationMap;
import android.media.Image;
import android.media.ImageReader;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import android.util.Log;
import android.util.Range;
import android.util.Size;
import android.view.Surface;
import java.io.File;
import java.io.FileOutputStream;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;

/**
 * Kendali kamera lewat Camera2. Semua fungsi dipanggil dari satu utas kerja, bukan utas layar.
 * Cara paksa 0 memakai templat foto, 1 templat manual, 2 kendali dimatikan total, 3 setelan dititipkan saat sesi dibuat.
 */
final class Kamera {
    static final String LOG = "MhyCam";
    static final int CARA = 4;

    interface SaatFoto { void foto(int ke, Image g, TotalCaptureResult r); }

    final CameraManager cm;
    private final HandlerThread utas = new HandlerThread("kamera");
    private final Handler hd;
    CameraDevice dev;
    CameraCaptureSession ses;
    ImageReader baca;
    Surface layar;
    String id = "";
    CameraCharacteristics c;
    volatile TotalCaptureResult akhir, akhirFoto;
    private CaptureRequest.Builder pratinjau;
    float perbesar = 1f;
    int putarJpeg;   // dititipkan ke JPEG supaya foto tegak
    String fokusnya = ""; // keterangan fokus foto terakhir, untuk laporan

    Kamera(Context x) {
        cm = (CameraManager) x.getSystemService(Context.CAMERA_SERVICE);
        utas.start();
        hd = new Handler(utas.getLooper());
    }

    /* ---------- Keterangan kamera ---------- */

    String belakang() {
        try {
            for (String s : cm.getCameraIdList()) {
                Integer a = cm.getCameraCharacteristics(s).get(CameraCharacteristics.LENS_FACING);
                if (a != null && a == CameraMetadata.LENS_FACING_BACK) return s;
            }
            String[] l = cm.getCameraIdList();
            return l.length > 0 ? l[0] : null;
        } catch (CameraAccessException | RuntimeException e) { return null; }
    }

    static boolean punya(int[] a, int v) { if (a != null) for (int x : a) if (x == v) return true; return false; }

    /** Ukuran foto 4 banding 3 terbesar yang masih wajar diolah (paling besar sekitar 13 MP). */
    static Size ukuran(CameraCharacteristics c, int format, long paling) {
        StreamConfigurationMap m = c.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
        if (m == null) return null;
        Size[] s = m.getOutputSizes(format);
        if (s == null) return null;
        Size o = null;
        for (int putaran = 0; putaran < 2 && o == null; putaran++) for (Size x : s) {
            long l = (long) x.getWidth() * x.getHeight();
            if (l > paling || putaran == 0 && Math.abs(x.getWidth() * 3 - x.getHeight() * 4) > x.getHeight() / 20) continue;
            if (o == null || l > (long) o.getWidth() * o.getHeight()) o = x;
        }
        return o;
    }

    static Size ukuranLayar(CameraCharacteristics c) {
        StreamConfigurationMap m = c.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
        Size o = new Size(640, 480);
        if (m == null) return o;
        Size[] s = m.getOutputSizes(SurfaceTexture.class);
        if (s != null) for (Size x : s) {
            if (Math.abs(x.getWidth() * 3 - x.getHeight() * 4) > x.getHeight() / 20 || x.getWidth() > 1600) continue;
            if (x.getWidth() > o.getWidth()) o = x;
        }
        return o;
    }

    int arah() { Integer a = c == null ? null : c.get(CameraCharacteristics.SENSOR_ORIENTATION); return a == null ? 90 : a; }

    /* ---------- Buka dan tutup ---------- */

    @SuppressLint("MissingPermission")
    boolean buka(String s) {
        tutup();
        final CountDownLatch l = new CountDownLatch(1);
        final CameraDevice[] d = new CameraDevice[1];
        try {
            c = cm.getCameraCharacteristics(s);
            cm.openCamera(s, new CameraDevice.StateCallback() {
                @Override public void onOpened(CameraDevice x) { d[0] = x; l.countDown(); }
                @Override public void onDisconnected(CameraDevice x) { x.close(); if (dev == x) { dev = null; ses = null; } l.countDown(); }
                @Override public void onError(CameraDevice x, int e) { Log.w(LOG, "Kamera " + s + " galat " + e); x.close(); if (dev == x) { dev = null; ses = null; } l.countDown(); }
            }, hd);
            if (!l.await(6, TimeUnit.SECONDS) || d[0] == null) return false;
        } catch (Exception e) { Log.w(LOG, "Kamera " + s + " tidak terbuka", e); return false; }
        dev = d[0]; id = s;
        return true;
    }

    void tutup() {
        try { if (ses != null) ses.close(); } catch (RuntimeException e) { /* sudah tertutup */ }
        ses = null; pratinjau = null;
        try { if (dev != null) dev.close(); } catch (RuntimeException e) { /* sudah tertutup */ }
        dev = null;
        if (baca != null) { baca.close(); baca = null; }
    }

    void selesai() { tutup(); utas.quitSafely(); }

    /** Menghentikan foto yang sedang berjalan. Boleh dipanggil dari utas mana pun. */
    void batalkan() { CameraCaptureSession s = ses; try { if (s != null) s.abortCaptures(); } catch (CameraAccessException | RuntimeException e) { /* sudah berhenti */ } }

    /** Membuat sesi berisi pratinjau (boleh kosong) dan satu keluaran foto. */
    boolean sesi(Surface lihat, Size u, int format, int simpanan, CaptureRequest titipan) {
        if (dev == null || u == null) return false;
        try { if (ses != null) ses.close(); } catch (RuntimeException e) { /* sudah tertutup */ }
        ses = null; pratinjau = null;
        if (baca != null) baca.close();
        baca = ImageReader.newInstance(u.getWidth(), u.getHeight(), format, simpanan);
        layar = lihat;
        List<Surface> k = new ArrayList<>();
        if (lihat != null) k.add(lihat);
        k.add(baca.getSurface());
        final CountDownLatch l = new CountDownLatch(1);
        final CameraCaptureSession[] h = new CameraCaptureSession[1];
        CameraCaptureSession.StateCallback b = new CameraCaptureSession.StateCallback() {
            @Override public void onConfigured(CameraCaptureSession s) { h[0] = s; l.countDown(); }
            @Override public void onConfigureFailed(CameraCaptureSession s) { l.countDown(); }
        };
        try {
            if (titipan != null && android.os.Build.VERSION.SDK_INT >= 28) {
                List<android.hardware.camera2.params.OutputConfiguration> o = new ArrayList<>();
                for (Surface s : k) o.add(new android.hardware.camera2.params.OutputConfiguration(s));
                android.hardware.camera2.params.SessionConfiguration q = new android.hardware.camera2.params.SessionConfiguration(
                        android.hardware.camera2.params.SessionConfiguration.SESSION_REGULAR, o, hd::post, b);
                q.setSessionParameters(titipan);
                dev.createCaptureSession(q);
            } else dev.createCaptureSession(k, b, hd);
            if (!l.await(6, TimeUnit.SECONDS) || h[0] == null) return false;
        } catch (Exception e) { Log.w(LOG, "Sesi kamera gagal", e); return false; }
        ses = h[0];
        return true;
    }

    /* ---------- Permintaan foto ---------- */

    private static <T> void isi(CaptureRequest.Builder b, CaptureRequest.Key<T> k, T v) { try { b.set(k, v); } catch (RuntimeException e) { /* HP ini tidak mengenalnya */ } }

    private void mentah(CaptureRequest.Builder b, boolean bintang) {
        // Foto biasa tetap memakai peredam derau ringan dari kamera. Hanya foto bintang yang memerlukan gambar mentah.
        if (!bintang) { isi(b, CaptureRequest.NOISE_REDUCTION_MODE, CameraMetadata.NOISE_REDUCTION_MODE_FAST); isi(b, CaptureRequest.EDGE_MODE, CameraMetadata.EDGE_MODE_OFF); return; }
        // Pembersih bintik bawaan dimatikan bila boleh, sebab ia ikut menghapus bintang redup.
        int[] n = c.get(CameraCharacteristics.NOISE_REDUCTION_AVAILABLE_NOISE_REDUCTION_MODES);
        if (punya(n, CameraMetadata.NOISE_REDUCTION_MODE_MINIMAL)) isi(b, CaptureRequest.NOISE_REDUCTION_MODE, CameraMetadata.NOISE_REDUCTION_MODE_MINIMAL);
        else if (punya(n, CameraMetadata.NOISE_REDUCTION_MODE_OFF)) isi(b, CaptureRequest.NOISE_REDUCTION_MODE, CameraMetadata.NOISE_REDUCTION_MODE_OFF);
        if (punya(c.get(CameraCharacteristics.EDGE_AVAILABLE_EDGE_MODES), CameraMetadata.EDGE_MODE_OFF)) isi(b, CaptureRequest.EDGE_MODE, CameraMetadata.EDGE_MODE_OFF);
    }

    /** Permintaan dengan rana dan ISO yang dipaksa, walau HP mengaku tidak mendukung. */
    CaptureRequest.Builder paksa(int cara, long ns, int iso, boolean jauh) throws CameraAccessException {
        CaptureRequest.Builder b;
        if (cara == 1) { try { b = dev.createCaptureRequest(CameraDevice.TEMPLATE_MANUAL); } catch (IllegalArgumentException e) { return null; } }
        else b = dev.createCaptureRequest(CameraDevice.TEMPLATE_STILL_CAPTURE);
        isi(b, CaptureRequest.CONTROL_MODE, cara == 2 ? CameraMetadata.CONTROL_MODE_OFF : CameraMetadata.CONTROL_MODE_AUTO);
        isi(b, CaptureRequest.CONTROL_AE_MODE, CameraMetadata.CONTROL_AE_MODE_OFF);
        isi(b, CaptureRequest.SENSOR_EXPOSURE_TIME, ns);
        isi(b, CaptureRequest.SENSOR_FRAME_DURATION, ns + 30_000_000L);
        isi(b, CaptureRequest.SENSOR_SENSITIVITY, iso);
        isi(b, CaptureRequest.FLASH_MODE, CameraMetadata.FLASH_MODE_OFF);
        if (jauh) {
            isi(b, CaptureRequest.CONTROL_AF_MODE, CameraMetadata.CONTROL_AF_MODE_OFF);
            isi(b, CaptureRequest.LENS_FOCUS_DISTANCE, 0f);
            if (cara != 2) isi(b, CaptureRequest.CONTROL_AWB_MODE, CameraMetadata.CONTROL_AWB_MODE_DAYLIGHT);
            isi(b, CaptureRequest.LENS_OPTICAL_STABILIZATION_MODE, CameraMetadata.LENS_OPTICAL_STABILIZATION_MODE_OFF);
        } else if (cara != 2) { isi(b, CaptureRequest.CONTROL_AWB_MODE, CameraMetadata.CONTROL_AWB_MODE_AUTO); isi(b, CaptureRequest.CONTROL_AWB_LOCK, true); }
        TotalCaptureResult a = akhir;
        if (cara == 2 && a != null && a.get(CaptureResult.COLOR_CORRECTION_GAINS) != null && a.get(CaptureResult.COLOR_CORRECTION_TRANSFORM) != null) {
            // Semua pengatur otomatis mati di cara ini, jadi warnanya dititipkan dari gambar pratinjau. Tanpa ini fotonya kehijauan.
            isi(b, CaptureRequest.CONTROL_AWB_MODE, CameraMetadata.CONTROL_AWB_MODE_OFF); isi(b, CaptureRequest.COLOR_CORRECTION_MODE, CameraMetadata.COLOR_CORRECTION_MODE_TRANSFORM_MATRIX);
            isi(b, CaptureRequest.COLOR_CORRECTION_GAINS, a.get(CaptureResult.COLOR_CORRECTION_GAINS)); isi(b, CaptureRequest.COLOR_CORRECTION_TRANSFORM, a.get(CaptureResult.COLOR_CORRECTION_TRANSFORM));
        }
        mentah(b, jauh);
        isi(b, CaptureRequest.JPEG_QUALITY, (byte) 98);
        isi(b, CaptureRequest.JPEG_ORIENTATION, putarJpeg);
        potong(b);
        return b;
    }

    private void potong(CaptureRequest.Builder b) {
        Rect r = c.get(CameraCharacteristics.SENSOR_INFO_ACTIVE_ARRAY_SIZE);
        if (r == null || perbesar <= 1.01f) return;
        int w = Math.round(r.width() / perbesar), h = Math.round(r.height() / perbesar);
        int x = r.left + (r.width() - w) / 2, y = r.top + (r.height() - h) / 2;
        isi(b, CaptureRequest.SCALER_CROP_REGION, new Rect(x, y, x + w, y + h));
    }

    Range<Integer> lajuPelan() {
        Range<Integer>[] a = c.get(CameraCharacteristics.CONTROL_AE_AVAILABLE_TARGET_FPS_RANGES);
        Range<Integer> o = null;
        if (a != null) for (Range<Integer> r : a) if (o == null || r.getLower() < o.getLower() || r.getLower().equals(o.getLower()) && r.getUpper() > o.getUpper()) o = r;
        return o;
    }

    void mulaiPratinjau() {
        if (ses == null || layar == null) return;
        try {
            CaptureRequest.Builder b = dev.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);
            b.addTarget(layar);
            if (punya(c.get(CameraCharacteristics.CONTROL_AF_AVAILABLE_MODES), CameraMetadata.CONTROL_AF_MODE_CONTINUOUS_PICTURE)) isi(b, CaptureRequest.CONTROL_AF_MODE, CameraMetadata.CONTROL_AF_MODE_CONTINUOUS_PICTURE);
            Range<Integer> r = lajuPelan();
            if (r != null) isi(b, CaptureRequest.CONTROL_AE_TARGET_FPS_RANGE, r);
            potong(b);
            pratinjau = b;
            ses.setRepeatingRequest(b.build(), new CameraCaptureSession.CaptureCallback() {
                @Override public void onCaptureCompleted(CameraCaptureSession s, CaptureRequest q, TotalCaptureResult h) { akhir = h; }
            }, hd);
        } catch (CameraAccessException | RuntimeException e) { Log.w(LOG, "Pratinjau gagal", e); }
    }

    void hentiPratinjau() { try { if (ses != null) { ses.stopRepeating(); } } catch (CameraAccessException | RuntimeException e) { /* tidak apa */ } }

    /** Fokus dan ukur cahaya di titik yang disentuh, koordinat 0 sampai 1 pada gambar tegak. */
    void sentuh(float x, float y) {
        if (ses == null || pratinjau == null) return;
        Rect r = c.get(CameraCharacteristics.SENSOR_INFO_ACTIVE_ARRAY_SIZE);
        if (r == null) return;
        float sx = y, sy = 1 - x; // sensor belakang biasanya terputar 90 derajat
        if (arah() == 270) { sx = 1 - y; sy = x; } else if (arah() == 0) { sx = x; sy = y; }
        int s = r.width() / 9, cx = r.left + Math.round(sx * r.width()), cy = r.top + Math.round(sy * r.height());
        cx = Math.max(r.left, Math.min(r.right - s, cx - s / 2)); cy = Math.max(r.top, Math.min(r.bottom - s, cy - s / 2));
        MeteringRectangle[] m = {new MeteringRectangle(new Rect(cx, cy, cx + s, cy + s), 1000)};
        try {
            Integer af = c.get(CameraCharacteristics.CONTROL_MAX_REGIONS_AF), ae = c.get(CameraCharacteristics.CONTROL_MAX_REGIONS_AE);
            if (ae != null && ae > 0) isi(pratinjau, CaptureRequest.CONTROL_AE_REGIONS, m);
            if (af != null && af > 0) {
                isi(pratinjau, CaptureRequest.CONTROL_AF_REGIONS, m);
                isi(pratinjau, CaptureRequest.CONTROL_AF_MODE, CameraMetadata.CONTROL_AF_MODE_AUTO);
                isi(pratinjau, CaptureRequest.CONTROL_AF_TRIGGER, CameraMetadata.CONTROL_AF_TRIGGER_START);
                ses.capture(pratinjau.build(), null, hd);
                isi(pratinjau, CaptureRequest.CONTROL_AF_TRIGGER, CameraMetadata.CONTROL_AF_TRIGGER_IDLE);
            }
            ses.setRepeatingRequest(pratinjau.build(), new CameraCaptureSession.CaptureCallback() {
                @Override public void onCaptureCompleted(CameraCaptureSession q, CaptureRequest w, TotalCaptureResult h) { akhir = h; }
            }, hd);
        } catch (CameraAccessException | RuntimeException e) { Log.w(LOG, "Fokus gagal", e); }
    }

    void besar(float z) {
        perbesar = Math.max(1f, Math.min(8f, z));
        if (ses == null || pratinjau == null) return;
        Rect r = c.get(CameraCharacteristics.SENSOR_INFO_ACTIVE_ARRAY_SIZE);
        if (r != null && perbesar <= 1.01f) isi(pratinjau, CaptureRequest.SCALER_CROP_REGION, r); else potong(pratinjau);
        try { ses.setRepeatingRequest(pratinjau.build(), new CameraCaptureSession.CaptureCallback() {
            @Override public void onCaptureCompleted(CameraCaptureSession q, CaptureRequest w, TotalCaptureResult h) { akhir = h; }
        }, hd); } catch (CameraAccessException | RuntimeException e) { /* kamera sedang ditutup */ }
    }

    /* ---------- Mengambil foto ---------- */

    static final class Hasil { Image gambar; TotalCaptureResult data; long lama, total; String galat; void lepas() { if (gambar != null) { gambar.close(); gambar = null; } } }

    /** Satu foto, menunggu sampai selesai. lama dihitung sejak sensor mulai, total sejak diminta (milidetik). */
    Hasil satu(CaptureRequest.Builder b, long batasMs) {
        final Hasil h = new Hasil();
        final CountDownLatch l = new CountDownLatch(2);
        final long minta = SystemClock.elapsedRealtime(); final long[] mulai = {minta};
        try {
            Image sisa; while ((sisa = baca.acquireNextImage()) != null) sisa.close();
        } catch (RuntimeException e) { /* kosong */ }
        baca.setOnImageAvailableListener(r -> { try { if (h.gambar == null) { h.gambar = r.acquireNextImage(); l.countDown(); } else { Image x = r.acquireNextImage(); if (x != null) x.close(); } } catch (RuntimeException e) { h.galat = "foto tidak terbaca"; l.countDown(); } }, hd);
        b.addTarget(baca.getSurface());
        try {
            ses.capture(b.build(), new CameraCaptureSession.CaptureCallback() {
                @Override public void onCaptureStarted(CameraCaptureSession s, CaptureRequest q, long t, long f) { mulai[0] = SystemClock.elapsedRealtime(); }
                @Override public void onCaptureCompleted(CameraCaptureSession s, CaptureRequest q, TotalCaptureResult r) { h.data = r; h.lama = SystemClock.elapsedRealtime() - mulai[0]; h.total = SystemClock.elapsedRealtime() - minta; l.countDown(); }
                @Override public void onCaptureFailed(CameraCaptureSession s, CaptureRequest q, CaptureFailure f) { h.galat = "ditolak kamera"; l.countDown(); l.countDown(); }
            }, hd);
            if (!l.await(batasMs, TimeUnit.MILLISECONDS) && h.galat == null) h.galat = "kamera tidak menjawab";
        } catch (Exception e) { h.galat = e.getClass().getSimpleName(); }
        return h;
    }

    private void picu(int v) {
        if (ses == null || pratinjau == null) return;
        try { isi(pratinjau, CaptureRequest.CONTROL_AF_TRIGGER, v); ses.capture(pratinjau.build(), null, hd); } catch (CameraAccessException | RuntimeException e) { Log.w(LOG, "Fokus tidak terkunci", e); }
        finally { isi(pratinjau, CaptureRequest.CONTROL_AF_TRIGGER, CameraMetadata.CONTROL_AF_TRIGGER_IDLE); }
    }

    /**
     * Fokus dikunci selama satu rentetan. Titik yang disentuh pengguna tetap dipakai. Kalau tempatnya terlalu gelap untuk fokus otomatis,
     * lensa ditaruh di jarak yang membuat benda sekitar dua meter sampai jauh sama tajamnya. Hasilnya true bila fokus otomatis perlu dikunci.
     */
    private boolean fokus(CaptureRequest.Builder b) {
        int[] ada = c.get(CameraCharacteristics.CONTROL_AF_AVAILABLE_MODES); TotalCaptureResult a = akhir; Integer st = a == null ? null : a.get(CaptureResult.CONTROL_AF_STATE); Float j = a == null ? null : a.get(CaptureResult.LENS_FOCUS_DISTANCE), dekat = c.get(CameraCharacteristics.LENS_INFO_MINIMUM_FOCUS_DISTANCE);
        Integer m = pratinjau == null ? null : pratinjau.get(CaptureRequest.CONTROL_AF_MODE); fokusnya = "keadaan " + st + " jarak " + j + " terdekat " + dekat;
        boolean gagal = st != null && (st == CameraMetadata.CONTROL_AF_STATE_PASSIVE_UNFOCUSED || st == CameraMetadata.CONTROL_AF_STATE_NOT_FOCUSED_LOCKED), disentuh = m != null && m == CameraMetadata.CONTROL_AF_MODE_AUTO;
        if (gagal && dekat != null && dekat > 0 && punya(ada, CameraMetadata.CONTROL_AF_MODE_OFF)) { isi(b, CaptureRequest.CONTROL_AF_MODE, CameraMetadata.CONTROL_AF_MODE_OFF); isi(b, CaptureRequest.LENS_FOCUS_DISTANCE, 0.25f); fokusnya += " dipindah ke jauh"; return false; }
        if (disentuh) { isi(b, CaptureRequest.CONTROL_AF_MODE, CameraMetadata.CONTROL_AF_MODE_AUTO); MeteringRectangle[] r = pratinjau.get(CaptureRequest.CONTROL_AF_REGIONS); if (r != null) isi(b, CaptureRequest.CONTROL_AF_REGIONS, r); return false; }
        if (!punya(ada, CameraMetadata.CONTROL_AF_MODE_CONTINUOUS_PICTURE)) return false;
        isi(b, CaptureRequest.CONTROL_AF_MODE, CameraMetadata.CONTROL_AF_MODE_CONTINUOUS_PICTURE); return true;
    }

    /** Rentetan n foto YUV atau JPEG untuk Mode Malam. Mengembalikan banyaknya foto yang diterima. */
    /** lebihGelap di atas 1 membuat foto sengaja lebih gelap supaya lampu dan langit tidak putih polos. diam berarti HP tidak dipegang. */
    int rentetan(int n, long ns, int iso, int cara, double lebihGelap, boolean diam, final SaatFoto t, long batasMs) {
        final int[] ke = {0};
        final CountDownLatch l = new CountDownLatch(n);
        baca.setOnImageAvailableListener(r -> {
            Image g = null;
            try { g = r.acquireNextImage(); if (g != null && ke[0] < n) { t.foto(ke[0]++, g, null); l.countDown(); } } catch (RuntimeException e) { Log.w(LOG, "Foto rentetan gagal", e); } finally { if (g != null) g.close(); }
        }, hd);
        try {
            List<CaptureRequest> q = new ArrayList<>();
            CaptureRequest.Builder b;
            if (ns > 0) { int p = putarJpeg; putarJpeg = 0; b = paksa(cara, ns, iso, false); putarJpeg = p; }
            else {
                b = dev.createCaptureRequest(CameraDevice.TEMPLATE_STILL_CAPTURE);
                isi(b, CaptureRequest.CONTROL_AE_MODE, CameraMetadata.CONTROL_AE_MODE_ON);
                isi(b, CaptureRequest.CONTROL_AE_LOCK, true);
                isi(b, CaptureRequest.CONTROL_AWB_LOCK, true);
                Range<Integer> r = lajuPelan(); if (r != null) isi(b, CaptureRequest.CONTROL_AE_TARGET_FPS_RANGE, r);
                Range<Integer> ev = c.get(CameraCharacteristics.CONTROL_AE_COMPENSATION_RANGE); android.util.Rational lk = c.get(CameraCharacteristics.CONTROL_AE_COMPENSATION_STEP);
                if (lebihGelap > 1.05 && ev != null && lk != null && lk.floatValue() > 0) isi(b, CaptureRequest.CONTROL_AE_EXPOSURE_COMPENSATION, Math.max(ev.getLower(), (int) -Math.round(Math.log(lebihGelap) / Math.log(2) / lk.floatValue())));
                mentah(b, false); isi(b, CaptureRequest.JPEG_QUALITY, (byte) 97); isi(b, CaptureRequest.JPEG_ORIENTATION, 0); potong(b);
            }
            if (b == null) return 0;
            boolean kunci = fokus(b);
            if (punya(c.get(CameraCharacteristics.LENS_INFO_AVAILABLE_OPTICAL_STABILIZATION), CameraMetadata.LENS_OPTICAL_STABILIZATION_MODE_ON)) isi(b, CaptureRequest.LENS_OPTICAL_STABILIZATION_MODE, diam ? CameraMetadata.LENS_OPTICAL_STABILIZATION_MODE_OFF : CameraMetadata.LENS_OPTICAL_STABILIZATION_MODE_ON);
            if (kunci) picu(CameraMetadata.CONTROL_AF_TRIGGER_START);
            b.addTarget(baca.getSurface());
            for (int i = 0; i < n; i++) q.add(b.build());
            ses.captureBurst(q, new CameraCaptureSession.CaptureCallback() {
                @Override public void onCaptureCompleted(CameraCaptureSession s, CaptureRequest w, TotalCaptureResult h) { akhirFoto = h; }
                @Override public void onCaptureFailed(CameraCaptureSession s, CaptureRequest w, CaptureFailure f) { l.countDown(); }
            }, hd);
            l.await(batasMs, TimeUnit.MILLISECONDS);
            if (kunci) picu(CameraMetadata.CONTROL_AF_TRIGGER_CANCEL);
        } catch (Exception e) { Log.w(LOG, "Rentetan gagal", e); }
        baca.setOnImageAvailableListener(null, null);
        return ke[0];
    }

    /** Permintaan siap kirim dengan tujuan foto yang sedang terbuka. */
    CaptureRequest pakai(CaptureRequest.Builder b) { b.addTarget(baca.getSurface()); return b.build(); }

    interface Terima { boolean foto(int ke, Image g); }

    /**
     * Memotret terus tanpa jeda. Kamera baru memakai setelan baru setelah tiga foto lewat, jadi antreannya dijaga selalu terisi
     * supaya rana berikutnya langsung membuka. Kalau diminta satu per satu, tiap foto menunggu empat kali lebih lama.
     */
    void terus(final CaptureRequest q, final int n, final Terima t, final java.util.concurrent.atomic.AtomicInteger gagal) throws CameraAccessException {
        final int[] kirim = {0}, ke = {0};
        baca.setOnImageAvailableListener(r -> {
            Image g = null;
            try { g = r.acquireNextImage(); if (g != null && !t.foto(ke[0]++, g)) kirim[0] = n; } catch (RuntimeException e) { Log.w(LOG, "Foto tidak terbaca", e); gagal.incrementAndGet(); } finally { if (g != null) g.close(); }
        }, hd);
        final CameraCaptureSession s = ses;
        final CameraCaptureSession.CaptureCallback[] c = new CameraCaptureSession.CaptureCallback[1];
        c[0] = new CameraCaptureSession.CaptureCallback() {
            private void lagi() { if (kirim[0] >= n || ses != s) return; kirim[0]++; try { s.capture(q, c[0], hd); } catch (CameraAccessException | RuntimeException e) { gagal.addAndGet(100); } }
            @Override public void onCaptureCompleted(CameraCaptureSession x, CaptureRequest w, TotalCaptureResult h) { akhir = h; lagi(); }
            @Override public void onCaptureFailed(CameraCaptureSession x, CaptureRequest w, CaptureFailure f) { gagal.incrementAndGet(); lagi(); }
        };
        for (int i = 0; i < 6 && kirim[0] < n; i++) { kirim[0]++; s.capture(q, c[0], hd); }
    }

    static boolean tulisJpeg(Image g, File f) {
        ByteBuffer b = g.getPlanes()[0].getBuffer(); byte[] d = new byte[b.remaining()]; b.get(d);
        try (FileOutputStream o = new FileOutputStream(f)) { o.write(d); return true; } catch (Exception e) { Log.w(LOG, "Foto tidak tersimpan", e); return false; }
    }

    /** Rata-rata merah, hijau, biru, lalu terang, 0 sampai 255. */
    static double[] rataJpeg(Image g) {
        ByteBuffer b = g.getPlanes()[0].getBuffer(); byte[] d = new byte[b.remaining()]; b.get(d); b.rewind();
        android.graphics.BitmapFactory.Options o = new android.graphics.BitmapFactory.Options(); o.inSampleSize = 16;
        android.graphics.Bitmap m = android.graphics.BitmapFactory.decodeByteArray(d, 0, d.length, o); if (m == null) return new double[] {-1, -1, -1, -1};
        double[] t = new double[4]; int[] p = new int[m.getWidth() * m.getHeight()]; m.getPixels(p, 0, m.getWidth(), 0, 0, m.getWidth(), m.getHeight());
        for (int v : p) { t[0] += v >> 16 & 255; t[1] += v >> 8 & 255; t[2] += v & 255; } m.recycle(); for (int i = 0; i < 3; i++) t[i] /= p.length; t[3] = 0.3 * t[0] + 0.59 * t[1] + 0.11 * t[2]; return t;
    }

    static String tingkat(Integer v) { if (v == null) return "tidak diketahui"; String[] n = {"LIMITED", "FULL", "LEGACY", "LEVEL 3", "EXTERNAL"}; return v >= 0 && v < n.length ? n[v] : "nomor " + v; }
    static String daftar(int[] a) { return a == null ? "kosong" : Arrays.toString(a).replace("[", "").replace("]", ""); }
    static Long rana(CaptureResult r) { return r == null ? null : r.get(CaptureResult.SENSOR_EXPOSURE_TIME); }
    static Integer iso(CaptureResult r) { return r == null ? null : r.get(CaptureResult.SENSOR_SENSITIVITY); }
}
