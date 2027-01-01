"""Rentetan foto malam tiruan yang meniru jalur kamera HP, yaitu derau pada sensor Bayer, demosaik, matriks warna, peredam derau ringan, lalu YUV 420.
Karena lewat demosaik, deraunya menggumpal dan berwarna seperti foto HP sungguhan, bukan bintik acak per piksel."""
import sys, os, numpy as np, cv2
src, out, n, gelap = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]); redam = float(sys.argv[5]) if len(sys.argv) > 5 else 0.5; gumpal = float(sys.argv[6]) if len(sys.argv) > 6 else 0.; kisi = float(sys.argv[7]) if len(sys.argv) > 7 else 0.; diam = len(sys.argv) > 8
os.makedirs(out, exist_ok=True); rng = np.random.default_rng(3)
a = cv2.imread(src); a = cv2.resize(a, None, fx=1.6, fy=1.6, interpolation=cv2.INTER_CUBIC) if max(a.shape) < 1400 else a; a = cv2.GaussianBlur(a, (0, 0), 0.6)
H0, W0 = a.shape[:2]; M = 50; W, H = (W0 - 2 * M) & ~15, (H0 - 2 * M) & ~15
lin = lambda s: np.where(s <= .04045, s / 12.92, ((s + .055) / 1.055) ** 2.4); sr = lambda l: np.where(l <= .0031308, np.clip(l, 0, 1) * 12.92, 1.055 * np.clip(l, 0, 1) ** (1 / 2.4) - .055)
L = lin(a[..., ::-1] / 255.); PEN = 900.; x = y = r = 0.
CCM = np.array([[1.75, -.62, -.13], [-.24, 1.55, -.31], [.02, -.58, 1.56]]); INV = np.linalg.inv(CCM); WB = np.array([1.9, 1.0, 1.7])
POTONG = float(os.environ.get('POTONG', 0))  # hitam yang dipotong kamera, membuat hampir semua piksel nol dengan sedikit lonjakan
def yuv(s):
    q = cv2.cvtColor(s, cv2.COLOR_RGB2YCrCb); k = (W // 2, H // 2); return q[..., 0], cv2.resize(q[..., 2], k, interpolation=cv2.INTER_AREA), cv2.resize(q[..., 1], k, interpolation=cv2.INTER_AREA)
for i in range(n):
    if i and not diam: x += rng.normal(0, 3.2); y += rng.normal(0, 3.2); r += rng.normal(0, .06)
    T = cv2.getRotationMatrix2D((W0 / 2, H0 / 2), r, 1); T[:, 2] += [x - M, y - M]; f = cv2.warpAffine(L, T, (W, H), flags=cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE)
    c = (int(W * .25 + i * 17), int(H * .62)); cv2.circle(f, c, int(H * .05), (0.9, 0.2, 0.12), -1, cv2.LINE_AA)
    if i == 0: cv2.imwrite(f'{out}/benar.png', np.clip(sr(np.clip(f, 0, 1)) * 255 + .5, 0, 255).astype(np.uint8)[..., ::-1])
    s = np.clip(np.clip(f, 0, 1) @ INV.T, 0, None) / WB * gelap * PEN
    b = np.empty((H, W)); b[0::2, 0::2] = s[0::2, 0::2, 0]; b[0::2, 1::2] = s[0::2, 1::2, 1]; b[1::2, 0::2] = s[1::2, 0::2, 1]; b[1::2, 1::2] = s[1::2, 1::2, 2]
    b = rng.poisson(b) + rng.normal(0, 1.7, b.shape); g = np.tile(np.array([[WB[0], 1], [1, WB[2]]]), (H // 2, W // 2)); b = np.clip(b * g + 64, 0, 65535).astype(np.uint16)
    d = cv2.cvtColor(b, cv2.COLOR_BayerBG2RGB_EA).astype(np.float64) - 64; s = np.clip(sr(np.clip((d @ CCM.T - POTONG) / PEN, 0, 1)) * 255 + .5, 0, 255).astype(np.uint8)
    Y, U, V = yuv(s)
    if gumpal > 0:  # gumpalan warna sisa pengolahan kamera, sebagian kecil sangat kuat
        gelapnya = gumpal * (1.3 - Y / 255.)[::2, ::2]
        def g1():
            o = 0
            for sg in (2.5, 6, 14): q = cv2.GaussianBlur(rng.normal(size=(H // 2, W // 2)).astype(np.float32), (0, 0), sg); q /= q.std(); o = o + q * (0.55 + 0.25 * np.abs(q) ** 1.3)
            return o * gelapnya
        U = np.clip(U + g1(), 0, 255).astype(np.uint8); V = np.clip(V + g1(), 0, 255).astype(np.uint8)
    if redam > 0: Y = cv2.bilateralFilter(Y, 7, 22 * redam, 1.6); U = cv2.bilateralFilter(U, 7, 14 * redam, 2); V = cv2.bilateralFilter(V, 7, 14 * redam, 2)
    if kisi > 0:  # pola tetap dua piksel dari pembacaan sensor, baru terlihat di tempat hampir hitam
        q = Y.astype(np.float32); q[0::2] += kisi; q[0::2, 0::2] += kisi * .6; q[1::2, 1::2] += kisi * .6; Y = np.clip(q + .2, 0, 255).astype(np.uint8)
    np.concatenate([Y.ravel(), U.ravel(), V.ravel()]).tofile(f'{out}/m{i:02d}.yuv')
    if i == 0: cv2.imwrite(f'{out}/satu.png', cv2.cvtColor(np.dstack([Y, cv2.resize(V, (W, H)), cv2.resize(U, (W, H))]), cv2.COLOR_YCrCb2BGR))
open(f'{out}/info.txt', 'w').write(f'{n} {W} {H}\n'); print(W, H)
