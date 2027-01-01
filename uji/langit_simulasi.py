"""Membuat foto langit tiruan yang mendekati sensor A56, yaitu rana 10 detik, ISO tinggi, derau foton dan derau baca,
bintik panas, polusi cahaya, siluet pemandangan, garis satelit, pengolahan foto HP, dan kompresi JPEG."""
import sys, os, numpy as np, cv2
out, n, W, H = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
rana = float(sys.argv[5]) if len(sys.argv) > 5 else 10.0
jeda = float(sys.argv[6]) if len(sys.argv) > 6 else 13.0
polusi = float(sys.argv[7]) if len(sys.argv) > 7 else 1.0
tanah = int(sys.argv[8]) if len(sys.argv) > 8 else 1
os.makedirs(out, exist_ok=True); rng = np.random.default_rng(7)
f = W / 2 / np.tan(np.radians(33)); K = np.array([[f, 0, W / 2], [0, f, H / 2], [0, 0, 1.0]]); Ki = np.linalg.inv(K)
kutub = np.array([0.55, 0.25, 0.35]); kutub /= np.linalg.norm(kutub)
def putar(d):
    a = np.radians(d); x, y, z = kutub; C = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]]); return np.eye(3) + np.sin(a) * C + (1 - np.cos(a)) * C @ C
M = 260; WW, HH = W + 2 * M, H + 2 * M
def fraktal(w, h, bawah, atas):
    o = np.zeros((h, w), np.float32); a = 1.0
    for s in range(bawah, atas):
        k = 2 ** s; g = rng.normal(size=(k * h // w + 3, k + 3)).astype(np.float32); o += a * cv2.resize(g, (w, h), interpolation=cv2.INTER_CUBIC); a *= 0.62
    return o / o.std()
yy, xx = np.mgrid[0:HH, 0:WW].astype(np.float32); d = ((xx - WW * 0.52) * 0.83 + (yy - HH * 0.42) * 0.56) / (W * 0.13)
awan = np.exp(-0.5 * d ** 2 * (1 + 0.15 * fraktal(WW, HH, 2, 5)) ** 2); u1, u2 = fraktal(WW, HH, 2, 9), fraktal(WW, HH, 3, 9)
inti = np.exp(-(((xx - WW * 0.40) / (W * 0.2)) ** 2 + ((yy - HH * 0.60) / (H * 0.2)) ** 2))
celah = np.clip(1 - 0.85 * np.exp(-0.5 * ((d + 0.12 + 0.28 * u2) / 0.24) ** 2), 0, 1)
bs = awan * (0.75 + 0.9 * inti) * np.clip(1 + 0.28 * u1, 0.2, 2) * celah
BS = np.stack([bs * 1.15, bs * 1.0, bs * 0.95], -1) * 0.42   # elektron per detik tiap piksel
ns = int(5200 * (W * H) / (2016 * 1512)) ; mag = 2.0 + np.log10(rng.random(ns) * (10 ** (0.52 * 7.2) - 1) + 1) / 0.52
px = rng.random(ns * 3) * WW; py = rng.random(ns * 3) * HH; kep = rng.random(ns * 3) < 0.28 + 0.72 * np.clip(bs[py.astype(int), px.astype(int)], 0, 1); px, py = px[kep][:ns], py[kep][:ns]; mag = mag[:len(px)]
fl = 2300 * 10 ** (-0.4 * mag); bv = rng.normal(0, 0.16, len(px)); wr = np.stack([1 + bv, np.ones_like(bv), 1 - bv * 1.2], -1)
if tanah:
    gx = np.arange(W); g = H * 0.80 - 0.07 * H * np.sin(gx / W * 5.1 + 0.6) - 0.05 * H * np.sin(gx / W * 13 + 2) ; r = fraktal(W, 8, 4, 9)[3] * H * 0.006; g = g + r
    for c in rng.integers(0, W, 26):
        t = rng.uniform(0.03, 0.09) * H; l = t * 0.28; k = np.clip(1 - np.abs(gx - c) / l, 0, 1); g = np.where(k > 0, np.minimum(g, g + 0 - t * k * (0.85 + 0.15 * np.abs(np.sin(gx * 0.5)))), g)
    Y = np.arange(H)[:, None]; G = np.clip(Y - g[None, :] + 0.5, 0, 1).astype(np.float32); tk = np.clip(1 + 0.5 * fraktal(W, H, 5, 10), 0.1, 3)[..., None] * np.array([0.10, 0.115, 0.07]) 
    lampu = np.zeros((H, W, 3), np.float32)
    for _ in range(5): a, b = rng.integers(W * 0.1, W * 0.9), 0; b = int(min(H - 12, g[a] + rng.uniform(0.04, 0.1) * H)); cv2.circle(lampu, (int(a), b), 2, (60, 42, 16), -1)
    lampu = cv2.GaussianBlur(lampu, (0, 0), 1.2)
else: G = np.zeros((H, W), np.float32); tk = np.zeros((H, W, 3)); lampu = np.zeros((H, W, 3), np.float32)
yl = np.arange(H)[:, None] / H; xl = np.arange(W)[None, :] / W
pol = np.stack([(0.45 + polusi * (0.25 * yl + 1.9 * np.exp((yl - 0.85) * 5) * (0.55 + 0.7 * xl))) * k for k in (1.05, 0.85, 0.62)], -1)
panas = rng.random((H, W)) < 2.5e-4; kuat = np.where(panas, rng.exponential(5.0, (H, W)) + 0.6, 0); kn = rng.integers(0, 3, (H, W)); HP = np.stack([kuat * (kn == k) for k in range(3)], -1)
BACA, PENUH = 1.8, 620.0
def sRGB(l): l = np.clip(l, 0, 1); return np.where(l <= 0.0031308, 12.92 * l, 1.055 * l ** (1 / 2.4) - 0.055)
def bintang(R, dt, gbr):
    for s in range(3):
        Q = K @ putar((R + dt * (s + 0.5) / 3) * 15.041 / 3600) @ Ki; p = Q @ np.stack([px - M, py - M, np.ones_like(px)]); u, v = p[0] / p[2], p[1] / p[2]; ok = (u > 4) & (v > 4) & (u < W - 5) & (v < H - 5)
        for a, b, e, c in zip(u[ok], v[ok], fl[ok], wr[ok]):
            i, j = int(a), int(b); q = np.arange(-3, 4); kx = np.exp(-0.5 * ((q + i - a) / 0.85) ** 2); ky = np.exp(-0.5 * ((q + j - b) / 0.85) ** 2); w = np.outer(ky, kx); gbr[j - 3:j + 4, i - 3:i + 4] += (w / (2 * np.pi * 0.7225) * e / 3)[..., None] * c
def foto(t, i, bersih=False):
    Q = K @ putar((t + rana / 2) * 15.041 / 3600) @ Ki; T = np.array([[1, 0, -M], [0, 1, -M], [0, 0, 1.0]]); l = cv2.warpPerspective(BS.astype(np.float32), Q @ T, (W, H), flags=cv2.INTER_LINEAR)
    b = np.zeros((H, W, 3)); bintang(t, rana, b); lg = l + b
    if not bersih and i % 19 == 7: a = np.zeros((H, W, 3), np.float32); cv2.line(a, (int(W * 0.1), int(H * (0.1 + 0.01 * i))), (int(W * 0.9), int(H * 0.5)), (1.5, 1.5, 1.6), 2, cv2.LINE_AA); lg = lg + a * 3
    if bersih: return lg * (1 - G[..., None])
    e = (lg + pol) * (1 - G[..., None]) + (tk + lampu) * G[..., None] + HP; e = rng.poisson(np.clip(e * rana, 0, None)) + rng.normal(0, BACA, e.shape); l = np.clip(e, 0, None) / PENUH
    s = sRGB(l).astype(np.float32); s = 0.55 * cv2.GaussianBlur(s, (0, 0), 0.75) + 0.45 * cv2.bilateralFilter(s, 5, 0.06, 1.5)   # pembersih bintik bawaan HP
    return np.clip(s * 255 + 0.5, 0, 255).astype(np.uint8)
for i in range(n):
    s = foto(i * jeda, i); ok, j = cv2.imencode('.jpg', s[..., ::-1], [cv2.IMWRITE_JPEG_QUALITY, 95]); s = cv2.imdecode(j, 1)[..., ::-1]; s.tofile(f'{out}/f{i:03d}.rgb')
    if i in (0, n // 2): cv2.imwrite(f'{out}/satu_{i:03d}.jpg', s[..., ::-1], [cv2.IMWRITE_JPEG_QUALITY, 95])
np.save(f'{out}/benar.npy', foto((n // 2) * jeda, 0, True).astype(np.float32)); np.save(f'{out}/tanah.npy', G); open(f'{out}/info.txt', 'w').write(f'{n} {W} {H}\n'); print('selesai', n, 'foto', len(px), 'bintang')
