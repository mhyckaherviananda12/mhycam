package app.mhycam;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.media.ExifInterface;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.MediaStore;
import android.util.Log;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** Satu kali pemotretan berikut hasilnya, disimpan di folder aplikasi. */
final class Sesi {
    // Bahan mentah dan tumpukan besar hanya disimpan untuk beberapa sesi terakhir supaya memori HP tidak penuh.
    static final int SISA_TUMPUKAN = 3, SISA = 24;
    final File folder;
    final String id;
    JSONObject info = new JSONObject();

    Sesi(File f) { folder = f; id = f.getName(); try { info = new JSONObject(new String(Files.readAllBytes(new File(f, "info.json").toPath()), StandardCharsets.UTF_8)); } catch (IOException | JSONException e) { info = new JSONObject(); } }

    static File akar(Context c) { File f = new File(c.getFilesDir(), "sesi"); f.mkdirs(); return f; }
    static Sesi baru(Context c, String jenis) {
        File f = new File(akar(c), new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.ROOT).format(new Date())); f.mkdirs();
        Sesi s = new Sesi(f); s.taruh("jenis", jenis); s.taruh("waktu", System.currentTimeMillis()); return s;
    }
    static Sesi buka(Context c, String id) { if (id == null || !id.matches("[0-9_]{5,20}")) return null; File f = new File(akar(c), id); return f.isDirectory() ? new Sesi(f) : null; }
    static List<Sesi> semua(Context c) { List<Sesi> o = new ArrayList<>(); File[] l = akar(c).listFiles(File::isDirectory); if (l != null) { Arrays.sort(l, Collections.reverseOrder()); for (File f : l) o.add(new Sesi(f)); } return o; }
    static void rapikan(Context c) {
        int n = 0, t = 0;
        for (Sesi s : semua(c)) { if (++n > SISA) { s.hapus(); continue; } if (s.f("hasil.jpg").exists()) s.bersihkan(); File f = s.f("tumpukan.bin"); if (!f.exists()) continue; if (++t > 1) for (File m : s.mentah()) m.delete(); if (t > SISA_TUMPUKAN) f.delete(); }
    }

    File f(String n) { return new File(folder, n); }
    List<File> mentah() { File[] l = folder.listFiles((d, n) -> n.matches("f_\\d+\\.jpg")); if (l == null) return new ArrayList<>(); Arrays.sort(l); return new ArrayList<>(Arrays.asList(l)); }
    void taruh(String k, Object v) { try { info.put(k, v); } catch (JSONException e) { /* tidak mungkin */ } }
    void simpan() { try (FileOutputStream o = new FileOutputStream(f("info.json"))) { o.write(info.toString().getBytes(StandardCharsets.UTF_8)); } catch (IOException e) { Log.w(Kamera.LOG, "Catatan sesi gagal", e); } }
    /** Sesudah hasilnya jadi, gambar sementara dari waktu memotret tidak disimpan lagi. */
    void bersihkan() { File[] l = folder.listFiles((d, n) -> n.matches("(langsung\\d*|sekarang|terakhir|coba)\\.jpg|langsung\\.bin")); if (l != null) for (File x : l) x.delete(); }
    void hapus() { File[] l = folder.listFiles(); if (l != null) for (File x : l) x.delete(); folder.delete(); }

    /** Semua foto sesi ini, baik yang dijepret sendiri maupun yang diambil dari galeri. */
    List<Uri> daftarFoto() {
        List<Uri> o = new ArrayList<>(); for (File f : mentah()) o.add(Uri.fromFile(f));
        JSONArray a = info.optJSONArray("foto"); if (a != null) for (int i = 0; i < a.length(); i++) o.add(Uri.parse(a.optString(i)));
        return o;
    }

    /* ---------- Gambar ---------- */

    static int arah(Context c, Uri u) {
        try (InputStream i = masuk(c, u)) { int o = new ExifInterface(i).getAttributeInt(ExifInterface.TAG_ORIENTATION, 1); return o == 6 ? 90 : o == 3 ? 180 : o == 8 ? 270 : 0; } catch (IOException | RuntimeException e) { return 0; }
    }
    static InputStream masuk(Context c, Uri u) throws IOException { InputStream i = "file".equals(u.getScheme()) ? new FileInputStream(u.getPath()) : c.getContentResolver().openInputStream(u); if (i == null) throw new IOException("foto tidak ada"); return i; }
    static int[] ukuran(Context c, Uri u) { BitmapFactory.Options o = new BitmapFactory.Options(); o.inJustDecodeBounds = true; try (InputStream i = masuk(c, u)) { BitmapFactory.decodeStream(i, null, o); } catch (IOException | RuntimeException e) { return new int[] {0, 0}; } return new int[] {o.outWidth, o.outHeight}; }
    static Bitmap baca(Context c, Uri u, int kecil, Bitmap pakai) {
        BitmapFactory.Options o = new BitmapFactory.Options(); o.inPreferredConfig = Bitmap.Config.ARGB_8888; o.inMutable = true; o.inSampleSize = Math.max(1, kecil); o.inBitmap = pakai;
        try (InputStream i = new java.io.BufferedInputStream(masuk(c, u), 1 << 16)) { Bitmap b = BitmapFactory.decodeStream(i, null, o); if (b != null && b.getConfig() != Bitmap.Config.ARGB_8888) { Bitmap d = b.copy(Bitmap.Config.ARGB_8888, true); b.recycle(); b = d; } return b; }
        catch (IllegalArgumentException e) { return pakai == null ? null : baca(c, u, kecil, null); } catch (IOException e) { return null; }
    }
    static boolean tulis(Bitmap b, File f, int mutu) { try (FileOutputStream o = new FileOutputStream(f)) { return b.compress(Bitmap.CompressFormat.JPEG, mutu, o); } catch (IOException e) { return false; } }

    /** Menaruh berkas ke galeri, di folder Pictures dan MhyCam. */
    static Uri keGaleri(Context c, File f, String nama, String jenis) {
        ContentResolver r = c.getContentResolver(); ContentValues v = new ContentValues();
        v.put(MediaStore.Images.Media.DISPLAY_NAME, nama); v.put(MediaStore.Images.Media.MIME_TYPE, jenis); v.put(MediaStore.Images.Media.DATE_TAKEN, System.currentTimeMillis());
        if (Build.VERSION.SDK_INT >= 29) { v.put(MediaStore.Images.Media.RELATIVE_PATH, Environment.DIRECTORY_PICTURES + "/MhyCam"); v.put(MediaStore.Images.Media.IS_PENDING, 1); }
        Uri u = null;
        try {
            u = r.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, v); if (u == null) return null;
            try (InputStream i = new FileInputStream(f); OutputStream o = r.openOutputStream(u)) { if (o == null) throw new IOException("galeri menolak"); byte[] b = new byte[1 << 17]; int n; while ((n = i.read(b)) > 0) o.write(b, 0, n); }
            if (Build.VERSION.SDK_INT >= 29) { v.clear(); v.put(MediaStore.Images.Media.IS_PENDING, 0); r.update(u, v, null, null); }
            return u;
        } catch (IOException | RuntimeException e) { Log.w(Kamera.LOG, "Gagal ke galeri", e); if (u != null) r.delete(u, null, null); return null; }
    }
}
