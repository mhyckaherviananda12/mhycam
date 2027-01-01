package app.mhycam;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.ClipData;
import android.content.ContentUris;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.graphics.ColorMatrix;
import android.graphics.ColorMatrixColorFilter;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.SurfaceTexture;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.VibrationEffect;
import android.os.Vibrator;
import android.provider.MediaStore;
import android.provider.Settings;
import android.view.OrientationEventListener;
import android.view.TextureView;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.webkit.ConsoleMessage;
import android.webkit.JavascriptInterface;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import java.io.ByteArrayInputStream;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import org.json.JSONArray;
import org.json.JSONObject;

/** Satu layar. Gambar kamera di bawah, antarmuka web tembus pandang di atasnya. */
public final class MainActivity extends Activity implements TextureView.SurfaceTextureListener {
    private static final String ASAL = "https://appassets.androidplatform.net/";
    private static final int PILIH = 7, IZIN_KAMERA = 1, IZIN_FOTO = 2;
    private TextureView kaca;
    private WebView web;
    private Kerja kerja;
    private OrientationEventListener miring;
    private volatile int derajat;
    private boolean siap;
    private final List<String> tertunda = new ArrayList<>();
    private int atas, bawah;

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        try { BuildConfigLokal.VERSI = getPackageManager().getPackageInfo(getPackageName(), 0).versionName; } catch (PackageManager.NameNotFoundException e) { /* tidak mungkin */ }
        Window w = getWindow();
        w.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        w.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        kerja = new Kerja(this, (j, o) -> kirim("kabar", "\"" + j + "\"," + o));
        FrameLayout f = new FrameLayout(this); f.setBackgroundColor(0xFF000000);
        kaca = new TextureView(this); kaca.setSurfaceTextureListener(this); f.addView(kaca, new FrameLayout.LayoutParams(1, 1));
        web = new WebView(this); web.setBackgroundColor(0); siapkanWeb(); f.addView(web, new FrameLayout.LayoutParams(-1, -1));
        setContentView(f);
        f.setOnApplyWindowInsetsListener((v, i) -> { float d = getResources().getDisplayMetrics().density; atas = Math.round(i.getSystemWindowInsetTop() / d); bawah = Math.round(i.getSystemWindowInsetBottom() / d); kirim("tepi", atas + "," + bawah); return i; });
        miring = new OrientationEventListener(this) { @Override public void onOrientationChanged(int o) { if (o >= 0) derajat = (o + 45) / 90 * 90 % 360; } };
        web.loadUrl(ASAL + "assets/index.html");
    }

    /* ---------- Kamera bawaan ---------- */

    private String pabrik() { return getString(R.string.kamera_pabrik); }
    private SharedPreferences pref() { return getSharedPreferences("bawaan", MODE_PRIVATE); }

    /** Nomor foto galeri sesudah nomor tertentu, tidak termasuk hasil MhyCam sendiri. */
    private List<Long> fotoSejak(long id) {
        List<Long> l = new ArrayList<>(); String di = MediaStore.MediaColumns._ID + ">?";
        if (Build.VERSION.SDK_INT >= 29) di += " AND " + MediaStore.MediaColumns.IS_PENDING + "=0 AND " + MediaStore.MediaColumns.RELATIVE_PATH + " NOT LIKE 'Pictures/MhyCam/%'";
        try (Cursor q = getContentResolver().query(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, new String[] {MediaStore.MediaColumns._ID}, di, new String[] {String.valueOf(id)}, MediaStore.MediaColumns._ID)) {
            while (q != null && q.moveToNext()) l.add(q.getLong(0));
        } catch (RuntimeException e) { android.util.Log.w(Kamera.LOG, "Galeri tidak terbaca", e); }
        return l;
    }

    private void bukaBawaan(int pemandangan) {
        List<Long> l = fotoSejak(0); long akhir = l.isEmpty() ? 0 : l.get(l.size() - 1);
        // Kalau pemotretan sebelumnya belum ditumpuk, foto lamanya tetap ikut dihitung.
        if (pref().contains("sejak") && System.currentTimeMillis() - pref().getLong("waktu", 0) < 12 * 3600_000L) akhir = pref().getLong("sejak", akhir);
        pref().edit().putLong("sejak", akhir).putLong("waktu", System.currentTimeMillis()).putInt("tanah", pemandangan).commit();
        Intent i = getPackageManager().getLaunchIntentForPackage(pabrik()); if (i == null) i = new Intent(MediaStore.INTENT_ACTION_STILL_IMAGE_CAMERA).setPackage(pabrik());
        try { startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); } catch (RuntimeException e) { pref().edit().clear().apply(); kirim("kabar", "\"galat\"," + Kerja.o("teks", "Kamera bawaan tidak bisa dibuka")); }
    }

    /** Sepulang dari kamera bawaan, foto barunya dihitung lalu ditawarkan untuk ditumpuk. */
    private void periksaBawaan() {
        if (!pref().contains("sejak") || !boleh(izinFoto())) return;
        if (System.currentTimeMillis() - pref().getLong("waktu", 0) > 12 * 3600_000L) { pref().edit().clear().apply(); return; }
        int n = fotoSejak(pref().getLong("sejak", 0)).size(); if (n >= 2) kirim("kabar", "\"bawaan\"," + Kerja.o("jumlah", n));
    }

    private void tumpukBawaan() {
        List<Long> l = fotoSejak(pref().getLong("sejak", Long.MAX_VALUE)); int tanah = pref().getInt("tanah", -1); pref().edit().clear().apply(); if (l.size() < 2) return;
        JSONArray a = new JSONArray(); for (long x : l) a.put(ContentUris.withAppendedId(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, x).toString());
        Sesi s = Sesi.baru(this, "bintang"); s.taruh("foto", a); s.taruh("pemandangan", tanah); s.taruh("lewat", "kamera bawaan"); s.simpan(); kerja.tumpuk(s.id);
    }

    @Override protected void onResume() { super.onResume(); if (miring.canDetectOrientation()) miring.enable(); kerja.keDepan(); web.onResume(); tampil = true; kaca.removeCallbacks(pantulan); kaca.post(pantulan); kirim("kabar", "\"segar\",{}"); periksaBawaan(); }
    @Override protected void onPause() { tampil = false; miring.disable(); kerja.keBelakang(); super.onPause(); }
    @Override protected void onDestroy() { kerja.tutup(); web.destroy(); super.onDestroy(); }
    @Override public void onBackPressed() { web.evaluateJavascript("window.kembali?window.kembali():false", v -> { if (!"true".equals(v)) moveTaskToBack(true); }); }

    private void kirim(String fungsi, String isi) {
        String s = "window." + fungsi + "&&window." + fungsi + "(" + isi.replace("\u2028", " ").replace("\u2029", " ") + ")";
        runOnUiThread(() -> { if (siap) web.evaluateJavascript(s, null); else tertunda.add(s); });
    }

    /* ---------- Gambar kamera ---------- */

    private void luruskan() {
        // Hanya perlu bila layar bawaan perangkat bukan tegak, misalnya tablet.
        int r = getWindowManager().getDefaultDisplay().getRotation(), w = kaca.getWidth(), h = kaca.getHeight(); if (w == 0 || h == 0) return;
        Matrix m = new Matrix();
        if (r == 1 || r == 3) { m.postScale((float) h / w, (float) w / h, w / 2f, h / 2f); m.postRotate(r == 1 ? -90 : 90, w / 2f, h / 2f); } else if (r == 2) m.postRotate(180, w / 2f, h / 2f);
        kaca.setTransform(m);
    }
    @Override public void onSurfaceTextureAvailable(SurfaceTexture s, int w, int h) { luruskan(); kerja.permukaan(s); }
    @Override public void onSurfaceTextureSizeChanged(SurfaceTexture s, int w, int h) { luruskan(); }
    @Override public boolean onSurfaceTextureDestroyed(SurfaceTexture s) { kerja.permukaan(null); return true; }
    @Override public void onSurfaceTextureUpdated(SurfaceTexture s) { }

    /** Salinan sangat kecil dari gambar kamera, dikirim ke halaman sebagai bahan efek kaca buram. */
    private final Runnable pantulan = new Runnable() {
        private final int[] p = new int[24 * 32]; private final byte[] d = new byte[24 * 32 * 3]; private android.graphics.Bitmap b;
        @Override public void run() {
            if (!tampil) return;
            kaca.postDelayed(this, 110); if (!siap || !kaca.isAvailable() || kaca.getAlpha() < 0.5f || !pakaiKaca) return;
            if (b == null) b = android.graphics.Bitmap.createBitmap(24, 32, android.graphics.Bitmap.Config.ARGB_8888);
            kaca.getBitmap(b); b.getPixels(p, 0, 24, 0, 0, 24, 32); for (int i = 0; i < p.length; i++) { d[i * 3] = (byte) (p[i] >> 16); d[i * 3 + 1] = (byte) (p[i] >> 8); d[i * 3 + 2] = (byte) p[i]; }
            web.evaluateJavascript("window.pantul&&pantul('" + android.util.Base64.encodeToString(d, android.util.Base64.NO_WRAP) + "')", null);
        }
    };
    private boolean tampil; private volatile boolean pakaiKaca = true;

    /* ---------- Halaman antarmuka ---------- */

    @SuppressLint("SetJavaScriptEnabled")
    private void siapkanWeb() {
        WebSettings s = web.getSettings(); s.setJavaScriptEnabled(true); s.setDomStorageEnabled(true); s.setAllowFileAccess(false); s.setAllowContentAccess(false); s.setTextZoom(100);
        web.setOverScrollMode(View.OVER_SCROLL_NEVER); web.setHapticFeedbackEnabled(false); web.setOnLongClickListener(v -> true);
        WebView.setWebContentsDebuggingEnabled((getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0);
        web.addJavascriptInterface(new Jembatan(), "Android");
        web.setWebChromeClient(new WebChromeClient() { @Override public boolean onConsoleMessage(ConsoleMessage m) { android.util.Log.i(Kamera.LOG, "layar " + m.message() + " " + m.lineNumber()); return true; } });
        web.setWebViewClient(new WebViewClient() {
            @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest r) { return sajikan(r.getUrl()); }
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return !r.getUrl().toString().startsWith(ASAL); }
            @Override public void onPageFinished(WebView v, String u) { siap = true; kirim("tepi", atas + "," + bawah); for (String t : tertunda) v.evaluateJavascript(t, null); tertunda.clear(); }
            @Override public boolean onRenderProcessGone(WebView v, android.webkit.RenderProcessGoneDetail d) { recreate(); return true; }
        });
    }

    /** Semua isi halaman datang dari dalam aplikasi. Selain itu dijawab kosong, jadi tidak ada yang keluar ke internet. */
    private WebResourceResponse sajikan(Uri u) {
        List<String> p = u.getPathSegments(); InputStream i = null; String jenis = "text/plain"; String n = u.getLastPathSegment(); if (n == null) n = "";
        try {
            if ("appassets.androidplatform.net".equals(u.getHost()) && p.size() >= 2) {
                if ("assets".equals(p.get(0))) i = getAssets().open(String.join("/", p.subList(1, p.size())));
                else if ("kini".equals(p.get(0))) i = new FileInputStream(new java.io.File(getCacheDir(), "kini.jpg"));
                else if ("sesi".equals(p.get(0)) && p.size() == 3 && n.matches("[a-z]+\\d{0,4}\\.jpg")) { Sesi s = Sesi.buka(this, p.get(1)); if (s != null) i = new FileInputStream(s.f(n)); }
            }
        } catch (IOException e) { i = null; }
        jenis = n.endsWith(".html") ? "text/html" : n.endsWith(".css") ? "text/css" : n.endsWith(".js") ? "text/javascript" : n.endsWith(".jpg") ? "image/jpeg" : n.endsWith(".svg") ? "image/svg+xml" : n.endsWith(".woff2") ? "font/woff2" : jenis;
        Map<String, String> h = new HashMap<>(); h.put("Cache-Control", "no-store");
        return i == null ? new WebResourceResponse("text/plain", "utf-8", 404, "Tidak ada", h, new ByteArrayInputStream(new byte[0])) : new WebResourceResponse(jenis, jenis.startsWith("text") ? "utf-8" : null, 200, "OK", h, i);
    }

    private boolean boleh(String s) { return checkSelfPermission(s) == PackageManager.PERMISSION_GRANTED; }
    private static String izinFoto() { return Build.VERSION.SDK_INT >= 33 ? Manifest.permission.READ_MEDIA_IMAGES : Manifest.permission.READ_EXTERNAL_STORAGE; }

    @Override public void onRequestPermissionsResult(int k, String[] p, int[] r) {
        super.onRequestPermissionsResult(k, p, r);
        boolean ok = r.length > 0 && r[0] == PackageManager.PERMISSION_GRANTED;
        if (k == IZIN_KAMERA && ok) kerja.keDepan();
        kirim("kabar", "\"izin\"," + Kerja.o("jenis", k == IZIN_KAMERA ? "kamera" : "foto", "boleh", ok, "tanyaLagi", p.length > 0 && shouldShowRequestPermissionRationale(p[0])));
    }

    @Override protected void onActivityResult(int k, int hasil, Intent d) {
        super.onActivityResult(k, hasil, d);
        if (k != PILIH || hasil != RESULT_OK || d == null) return;
        List<Uri> l = new ArrayList<>(); ClipData c = d.getClipData(); if (c != null) for (int i = 0; i < c.getItemCount(); i++) l.add(c.getItemAt(i).getUri()); else if (d.getData() != null) l.add(d.getData());
        if (l.size() < 2) { kirim("kabar", "\"galat\"," + Kerja.o("teks", "Pilih paling sedikit dua foto")); return; }
        JSONArray a = new JSONArray(); for (Uri u : l) { try { getContentResolver().takePersistableUriPermission(u, Intent.FLAG_GRANT_READ_URI_PERMISSION); } catch (SecurityException e) { /* izinnya cukup untuk sekarang */ } a.put(u.toString()); }
        Sesi s = Sesi.baru(this, "bintang"); s.taruh("foto", a); s.taruh("lewat", "galeri"); s.simpan(); kerja.tumpuk(s.id);
    }

    /* ---------- Jembatan ke halaman ---------- */

    private final class Jembatan {
        @JavascriptInterface public String keadaan() {
            JSONObject r = kerja.rana(); boolean ada; try { getPackageManager().getPackageInfo(MainActivity.this.pabrik(), 0); ada = true; } catch (PackageManager.NameNotFoundException e) { ada = false; }
            return Kerja.o("kamera", boleh(Manifest.permission.CAMERA), "foto", boleh(MainActivity.izinFoto()), "pabrik", ada, "rana", r, "versi", BuildConfigLokal.VERSI, "hp", Build.MODEL, "sibuk", kerja.sedangSibuk()).toString();
        }
        @JavascriptInterface public void izinKamera() { runOnUiThread(() -> requestPermissions(new String[] {Manifest.permission.CAMERA}, IZIN_KAMERA)); }
        @JavascriptInterface public void izinFoto() { runOnUiThread(() -> requestPermissions(new String[] {MainActivity.izinFoto()}, IZIN_FOTO)); }
        @JavascriptInterface public void setelanAplikasi() { buka(new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:" + getPackageName()))); }
        private void buka(Intent i) { runOnUiThread(() -> { try { startActivity(i); } catch (RuntimeException e) { /* tidak ada */ } }); }

        /** Letak gambar kamera di layar, dalam satuan CSS. */
        @JavascriptInterface public void bidang(float x, float y, float w, float h) {
            runOnUiThread(() -> { float d = getResources().getDisplayMetrics().density; FrameLayout.LayoutParams l = new FrameLayout.LayoutParams(Math.round(w * d), Math.round(h * d)); l.leftMargin = Math.round(x * d); l.topMargin = Math.round(y * d); kaca.setLayoutParams(l); });
        }
        @JavascriptInterface public void pantulkan(boolean v) { pakaiKaca = v; }
        @JavascriptInterface public void tampilkanKaca(boolean v) { runOnUiThread(() -> kaca.setAlpha(v ? 1f : 0f)); }
        @JavascriptInterface public void sentuh(float x, float y) { kerja.sentuh(x, y); }
        @JavascriptInterface public void perbesar(float z) { kerja.perbesar(z); }
        @JavascriptInterface public void jepret(boolean malam, boolean statis) { runOnUiThread(() -> {
            double t = -1; android.graphics.Bitmap b = kaca.isAvailable() ? kaca.getBitmap(24, 32) : null;
            if (b != null) { t = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 24; x++) { int p = b.getPixel(x, y); t += 0.3 * (p >> 16 & 255) + 0.59 * (p >> 8 & 255) + 0.11 * (p & 255); } t /= 24 * 32; b.recycle(); }
            kerja.jepret(malam, statis, derajat, t);
        }); }
        @JavascriptInterface public void bintang(double menit, int tunda, int pemandangan) { kerja.bintang(menit, tunda, pemandangan, derajat); }
        @JavascriptInterface public void berhenti() { kerja.berhenti(); }
        @JavascriptInterface public void ujiRana() { kerja.ujiRana(); }
        @JavascriptInterface public void kameraBawaan(int pemandangan) { runOnUiThread(() -> bukaBawaan(pemandangan)); }
        @JavascriptInterface public void tumpukBawaan() { runOnUiThread(MainActivity.this::tumpukBawaan); }
        @JavascriptInterface public void lupakanBawaan() { pref().edit().clear().apply(); }

        @JavascriptInterface public void pilihGaleri() {
            runOnUiThread(() -> { Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("image/*").putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true); try { startActivityForResult(i, PILIH); } catch (RuntimeException e) { kirim("kabar", "\"galat\"," + Kerja.o("teks", "Pemilih foto tidak ada")); } });
        }
        @JavascriptInterface public String daftar() { JSONArray a = new JSONArray(); for (Sesi s : Sesi.semua(MainActivity.this)) a.put(kerja.ringkas(s)); return a.toString(); }
        @JavascriptInterface public void tumpuk(String id) { kerja.tumpuk(id); }
        @JavascriptInterface public void coba(String id, String aturan) { kerja.pratinjauOlah(id, aturan); }
        @JavascriptInterface public void simpan(String id, String aturan, boolean tiff) { kerja.simpanOlah(id, aturan, tiff); }
        @JavascriptInterface public void hapus(String id) { Sesi s = Sesi.buka(MainActivity.this, id); if (s != null) s.hapus(); }
        @JavascriptInterface public void bagikan(String id) {
            Sesi s = Sesi.buka(MainActivity.this, id); String u = s == null ? "" : s.info.optString("galeri"); if (u.isEmpty()) return;
            buka(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("image/jpeg").putExtra(Intent.EXTRA_STREAM, Uri.parse(u)).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), "Bagikan foto"));
        }
        @JavascriptInterface public void bukaGaleri(String id) { Sesi s = Sesi.buka(MainActivity.this, id); String u = s == null ? "" : s.info.optString("galeri"); if (!u.isEmpty()) buka(new Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse(u), "image/jpeg").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)); }
        @JavascriptInterface public void bagikanLaporan() { buka(Intent.createChooser(new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT, kerja.laporan()), "Bagikan laporan")); }
        @JavascriptInterface public void getar(int ms) { Vibrator v = (Vibrator) getSystemService(VIBRATOR_SERVICE); if (v != null) v.vibrate(VibrationEffect.createOneShot(Math.max(1, Math.min(200, ms)), VibrationEffect.DEFAULT_AMPLITUDE)); }

        /** Layar merah dan redup supaya mata tetap terbiasa gelap. */
        @JavascriptInterface public void merah(boolean v) {
            runOnUiThread(() -> {
                Paint p = null; if (v) { p = new Paint(); p.setColorFilter(new ColorMatrixColorFilter(new ColorMatrix(new float[] {0.3f, 0.5f, 0.2f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0}))); }
                kaca.setLayerType(View.LAYER_TYPE_HARDWARE, p);
                WindowManager.LayoutParams l = getWindow().getAttributes(); l.screenBrightness = v ? 0.03f : WindowManager.LayoutParams.BRIGHTNESS_OVERRIDE_NONE; getWindow().setAttributes(l);
            });
        }
    }
}
