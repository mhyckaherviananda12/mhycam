package app.mhycam;

import android.accessibilityservice.AccessibilityService;
import android.accessibilityservice.GestureDescription;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Path;
import android.graphics.PixelFormat;
import android.graphics.Point;
import android.graphics.Rect;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.provider.MediaStore;
import android.util.Log;
import android.view.Gravity;
import android.view.WindowManager;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityNodeInfo;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.regex.Pattern;
import org.json.JSONArray;

/**
 * Menekan tombol foto di kamera bawaan berulang kali, untuk HP yang rana panjangnya hanya dibuka bagi kamera bawaan.
 * Sistem Android membatasi layanan ini ke aplikasi kamera bawaan saja (lihat res/xml/layanan.xml).
 */
public final class LayananTekan extends AccessibilityService {
    private static LayananTekan aktif;
    private static final Pattern TOMBOL = Pattern.compile("shutter|take (a )?(picture|photo)|capture|ambil (gambar|foto)|rana|normal_center_button|center_button", Pattern.CASE_INSENSITIVE);
    private final Handler h = new Handler(Looper.getMainLooper());
    private WindowManager wm;
    private LinearLayout papan;
    private TextView tulisan;
    private Button tombol;
    private boolean jalan;
    private int mau, dapat, gagal, pemandangan, detik;
    private long terakhir, tekanPada;
    private boolean pakaiKetukan;
    private JSONArray foto;

    static boolean hidup() { return aktif != null; }
    static String paket(Context c) { return c.getString(R.string.kamera_pabrik); }

    /** Membuka kamera bawaan dan menampilkan papan kecil berisi petunjuk dan tombol mulai. */
    static boolean siapkan(int jumlah, int detik, int pemandangan) { LayananTekan l = aktif; if (l == null) return false; l.h.post(() -> l.pasang(jumlah, detik, pemandangan)); return true; }

    @Override protected void onServiceConnected() { aktif = this; wm = (WindowManager) getSystemService(WINDOW_SERVICE); }
    @Override public boolean onUnbind(Intent i) { bersih(); aktif = null; return super.onUnbind(i); }
    @Override public void onDestroy() { bersih(); aktif = null; super.onDestroy(); }
    @Override public void onInterrupt() { }
    @Override public void onAccessibilityEvent(AccessibilityEvent e) { }

    private void pasang(int jumlah, int d, int p) {
        bersih(); mau = jumlah; detik = d; pemandangan = p; dapat = gagal = 0; foto = new JSONArray(); pakaiKetukan = false;
        Intent i = getPackageManager().getLaunchIntentForPackage(paket(this));
        if (i == null) i = new Intent(MediaStore.INTENT_ACTION_STILL_IMAGE_CAMERA).setPackage(paket(this));
        try { startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); } catch (RuntimeException e) { Log.w(Kamera.LOG, "Kamera bawaan tidak terbuka", e); pulang(null); return; }
        float s = getResources().getDisplayMetrics().density; int r = Math.round(14 * s);
        papan = new LinearLayout(this); papan.setOrientation(LinearLayout.VERTICAL); papan.setPadding(r, r, r, r);
        GradientDrawable g = new GradientDrawable(); g.setColor(0xF0121212); g.setCornerRadius(18 * s); papan.setBackground(g);
        tulisan = new TextView(this); tulisan.setTextColor(0xFFF2F2F2); tulisan.setTextSize(14);
        tulisan.setText("Pilih mode Pro. Atur ISO 1600, rana " + d + " detik, fokus manual ke gambar gunung, lalu tekan Mulai. Setelah itu HP jangan disentuh.");
        papan.addView(tulisan);
        LinearLayout b = new LinearLayout(this); b.setGravity(Gravity.END); b.setPadding(0, r / 2, 0, 0);
        Button tutup = tombolnya("Batal", 0xFF2A2A2A, Color.WHITE); tutup.setOnClickListener(v -> berhenti()); b.addView(tutup);
        tombol = tombolnya("Mulai", 0xFFF4C542, 0xFF161616); tombol.setOnClickListener(v -> mulai()); b.addView(tombol); papan.addView(b);
        WindowManager.LayoutParams l = new WindowManager.LayoutParams(WindowManager.LayoutParams.MATCH_PARENT, WindowManager.LayoutParams.WRAP_CONTENT, WindowManager.LayoutParams.TYPE_ACCESSIBILITY_OVERLAY,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL | WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON, PixelFormat.TRANSLUCENT);
        l.gravity = Gravity.TOP; l.horizontalMargin = 0.02f; l.y = Math.round(64 * s); wm.addView(papan, l);
        final Button m = tombol; m.postDelayed(() -> { int[] q = new int[2]; m.getLocationOnScreen(q); Log.i(Kamera.LOG, "papan siap " + (q[0] + m.getWidth() / 2) + " " + (q[1] + m.getHeight() / 2)); }, 600);
    }

    private Button tombolnya(String t, int latar, int tinta) {
        float s = getResources().getDisplayMetrics().density; Button b = new Button(this); b.setText(t); b.setAllCaps(false); b.setTextColor(tinta); b.setTextSize(15); b.setStateListAnimator(null);
        GradientDrawable g = new GradientDrawable(); g.setColor(latar); g.setCornerRadius(24 * s); b.setBackground(g); b.setPadding(Math.round(20 * s), 0, Math.round(20 * s), 0);
        LinearLayout.LayoutParams l = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, Math.round(46 * s)); l.leftMargin = Math.round(8 * s); b.setLayoutParams(l); return b;
    }

    private void mulai() {
        if (jalan) return;
        jalan = true; tombol.setVisibility(android.view.View.GONE); terakhir = fotoTerbaru(0)[0];
        hitung(3);
    }

    private void hitung(int n) { if (!jalan) return; if (n == 0) { tekan(); return; } tulisan.setText("Mulai dalam " + n + ". Lepaskan HP sekarang."); h.postDelayed(() -> hitung(n - 1), 1000); }

    private void tekan() {
        if (!jalan) return;
        AccessibilityNodeInfo akar = getRootInActiveWindow();
        // Hanya menekan bila kamera bawaan benar ada di depan.
        if (akar == null || !paket(this).contentEquals(akar.getPackageName() == null ? "" : akar.getPackageName())) { if (++gagal > 8) selesai("Kamera bawaan tidak ada di depan"); else h.postDelayed(this::tekan, 1500); return; }
        AccessibilityNodeInfo t = cari(akar, 0); Rect r = new Rect(); boolean ok = false;
        if (t != null) { t.getBoundsInScreen(r); if (!pakaiKetukan) ok = t.performAction(AccessibilityNodeInfo.ACTION_CLICK); }
        if (!ok) {
            if (r.isEmpty()) { Point p = new Point(); wm.getDefaultDisplay().getRealSize(p); r.set(p.x / 2, Math.round(p.y * 0.83f), p.x / 2 + 1, Math.round(p.y * 0.83f) + 1); }
            Path j = new Path(); j.moveTo(r.exactCenterX(), r.exactCenterY());
            dispatchGesture(new GestureDescription.Builder().addStroke(new GestureDescription.StrokeDescription(j, 0, 60)).build(), null, null);
        }
        tekanPada = System.currentTimeMillis();
        tulisan.setText(dapat == 0 ? "Foto pertama sedang diambil. Jangan sentuh HP." : kabarnya());
        h.postDelayed(this::tunggu, Math.max(600, detik * 1000L - 500));
    }

    private String kabarnya() { int sisa = Math.round((mau - dapat) * (detik + 2.5f) / 60f); return dapat + " dari " + mau + " foto" + (sisa > 0 ? ", sekitar " + sisa + " menit lagi" : ", hampir selesai"); }

    private void tunggu() {
        if (!jalan) return;
        long[] f = fotoTerbaru(terakhir);
        if (f[0] > terakhir) {
            terakhir = f[0]; dapat++; gagal = 0;
            foto.put(Uri.withAppendedPath(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, String.valueOf(f[0])).toString());
            tulisan.setText(kabarnya());
            if (dapat >= mau) selesai(null); else h.postDelayed(this::tekan, 350);
        } else if (System.currentTimeMillis() - tekanPada > detik * 1600L + 12_000) {
            // Tombolnya mungkin tidak menanggapi klik, jadi berikutnya dicoba ketukan jari.
            pakaiKetukan = !pakaiKetukan; if (++gagal >= 4) selesai("Kamera bawaan tidak mengambil foto"); else tekan();
        } else h.postDelayed(this::tunggu, 400);
    }

    private AccessibilityNodeInfo cari(AccessibilityNodeInfo n, int dalam) {
        if (n == null || dalam > 40) return null;
        CharSequence d = n.getContentDescription(); String id = n.getViewIdResourceName();
        boolean cocok = id != null && TOMBOL.matcher(id.substring(id.indexOf('/') + 1)).find() || d != null && TOMBOL.matcher(d).find();
        if (cocok && n.isVisibleToUser() && n.isClickable()) return n;
        for (int i = 0; i < n.getChildCount(); i++) { AccessibilityNodeInfo a = cari(n.getChild(i), dalam + 1); if (a != null) return a; }
        return null;
    }

    /** Nomor foto terbaru di galeri sesudah nomor tertentu. */
    private long[] fotoTerbaru(long sesudah) {
        String di = Build.VERSION.SDK_INT >= 29 ? MediaStore.MediaColumns._ID + ">? AND " + MediaStore.MediaColumns.IS_PENDING + "=0 AND " + MediaStore.MediaColumns.RELATIVE_PATH + " NOT LIKE 'Pictures/MhyCam/%'" : MediaStore.MediaColumns._ID + ">?";
        try (Cursor q = getContentResolver().query(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, new String[] {MediaStore.MediaColumns._ID}, di, new String[] {String.valueOf(sesudah)}, MediaStore.MediaColumns._ID + (sesudah == 0 ? " DESC" : " ASC"))) {
            if (q != null && q.moveToFirst()) return new long[] {q.getLong(0)};
        } catch (RuntimeException e) { Log.w(Kamera.LOG, "Galeri tidak terbaca", e); }
        return new long[] {sesudah};
    }

    private void berhenti() { if (jalan && dapat >= 2) selesai(null); else pulang(null); }

    private void selesai(String sebab) {
        jalan = false;
        if (dapat < 2) { pulang(sebab == null ? "Fotonya kurang dari dua" : sebab); return; }
        Sesi s = Sesi.baru(this, "bintang"); s.taruh("foto", foto); s.taruh("pemandangan", pemandangan); s.taruh("rana", detik); s.taruh("lewat", "kamera bawaan"); s.simpan();
        pulang(null, s.id);
    }

    private void pulang(String sebab) { pulang(sebab, null); }
    private void pulang(String sebab, String sesi) {
        bersih();
        startActivity(new Intent(this, MainActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP).putExtra("sesi", sesi).putExtra("sebab", sebab));
    }

    private void bersih() { jalan = false; h.removeCallbacksAndMessages(null); if (papan != null) { try { wm.removeView(papan); } catch (RuntimeException e) { /* sudah hilang */ } papan = null; } }
}
