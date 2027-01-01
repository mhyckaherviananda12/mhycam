package app.mhycam;

import android.graphics.Bitmap;
import java.nio.ByteBuffer;

/** Pintu ke mesin pengolah foto (C++). */
final class Mesin {
    static { System.loadLibrary("mhycam"); }
    static native long bintangBaru(int w, int h);
    static native void bintangHapus(long p);
    static native int bintangLihat(long p, Bitmap b, int putar);
    static native boolean bintangIkut(long p, int i);
    static native boolean bintangSejajar(long p, int pemandangan);
    static native boolean bintangTumpuk(long p, int i, Bitmap b, int putar);
    static native float[] bintangKabar(long p);
    static native boolean bintangSimpan(long p, String jalur);
    static native int[] ukuran(String jalur);
    static native boolean olah(String jalur, int kecil, float[] aturan, Bitmap b);
    static native boolean tiff(String jalur, String tujuan);
    static native long malamBaru(int w, int h);
    static native void malamHapus(long p);
    static native boolean malamYuv(long p, ByteBuffer y, int ly, ByteBuffer u, ByteBuffer v, int luv, int lp);
    static native boolean malamBitmap(long p, Bitmap b);
    static native void malamPantau(long p);
    static native boolean malamIntip(long p, int dari, float cerah, int putar, Bitmap b);
    static native String malamSelesai(long p, float[] aturan, int putar, Bitmap b);
    private Mesin() {}
}
