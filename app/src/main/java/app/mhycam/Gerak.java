package app.mhycam;

import android.content.Context;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;

/**
 * Mengukur goyangan HP lewat giroskop. Dari sini ditentukan seberapa panjang rana yang masih tajam,
 * jadi HP yang disandarkan atau dipasang di tripod dikenali sendiri. Sensor ini tidak memerlukan izin.
 */
final class Gerak implements SensorEventListener {
    interface Kabar { void diam(boolean ya); }
    static final float DIAM = 0.004f, SANDAR = 0.012f;   // radian per detik
    private static final int N = 128;
    private final SensorManager sm;
    private final Sensor s;
    private final Kabar kabar;
    private final long[] t = new long[N];
    private final float[][] v = new float[N][3];
    private int n;
    private boolean nyala, diam;

    Gerak(Context c, Kabar k) { sm = (SensorManager) c.getSystemService(Context.SENSOR_SERVICE); s = sm == null ? null : sm.getDefaultSensor(Sensor.TYPE_GYROSCOPE); kabar = k; }

    void mulai() { if (s == null || nyala) return; synchronized (this) { n = 0; } nyala = sm.registerListener(this, s, 20_000); }
    void berhenti() { if (nyala) sm.unregisterListener(this); nyala = false; if (diam) { diam = false; kabar.diam(false); } }

    @Override public void onAccuracyChanged(Sensor x, int a) { }
    @Override public void onSensorChanged(SensorEvent e) {
        float g;
        synchronized (this) { int i = n++ % N; t[i] = e.timestamp; System.arraycopy(e.values, 0, v[i], 0, 3); if (n % 15 != 0) return; g = hitung(0); }
        if (g < 0) return;
        boolean baru = diam ? g < DIAM * 1.8f : g < DIAM; if (baru != diam) { diam = baru; kabar.diam(baru); }
    }

    /** Goyangan rata-rata sesaat sebelum tombol ditekan. Bagian paling akhir dilewati karena terguncang jari. Hasilnya -1 bila sensornya tidak ada. */
    synchronized float rata() { return nyala ? hitung(400_000_000L) : -1; }

    private float hitung(long lewati) {
        if (n < 20) return -1; long akhir = t[(n - 1) % N] - lewati, awal = akhir - 1_466_000_000L; int c = 0; double[] m = new double[3]; double q = 0;
        for (int i = 0; i < Math.min(n, N); i++) { if (t[i] < awal || t[i] > akhir) continue; c++; for (int j = 0; j < 3; j++) { m[j] += v[i][j]; q += v[i][j] * v[i][j]; } }
        if (c < 10) return -1; double r = 0; for (int j = 0; j < 3; j++) { m[j] /= c; r += m[j] * m[j]; }
        // Giroskop punya geseran tetap yang kecil, jadi yang dihitung goyangannya. Putaran yang nyata tetap ikut dihitung.
        return (float) (Math.sqrt(Math.max(0, q / c - r)) + Math.max(0, Math.sqrt(r) - 0.01));
    }
}
