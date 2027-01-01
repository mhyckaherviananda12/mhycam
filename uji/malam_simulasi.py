"""Rentetan foto malam tiruan, gambar asli digelapkan, digoyang tangan, diberi derau foton, benda bergerak, lalu YUV 420."""
import sys, os, numpy as np, cv2
src, out, n, gelap = sys.argv[1], sys.argv[2], int(sys.argv[3]), float(sys.argv[4]); os.makedirs(out, exist_ok=True); rng = np.random.default_rng(3)
a = cv2.imread(src); a = cv2.resize(a, None, fx=1.6, fy=1.6, interpolation=cv2.INTER_CUBIC) if max(a.shape) < 1400 else a; a = cv2.GaussianBlur(a, (0, 0), 0.6)
H0, W0 = a.shape[:2]; M = 50; W, H = (W0 - 2 * M) & ~15, (H0 - 2 * M) & ~15
lin = lambda s: np.where(s <= .04045, s / 12.92, ((s + .055) / 1.055) ** 2.4); sr = lambda l: np.where(l <= .0031308, l * 12.92, 1.055 * np.clip(l, 0, 1) ** (1 / 2.4) - .055)
L = lin(a[..., ::-1] / 255.); PEN = 900.; x = y = r = 0.
for i in range(n):
    x += rng.normal(0, 3.2); y += rng.normal(0, 3.2); r += rng.normal(0, .06); T = cv2.getRotationMatrix2D((W0 / 2, H0 / 2), r, 1); T[:, 2] += [x - M, y - M]; f = cv2.warpAffine(L, T, (W, H), flags=cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE)
    c = (int(W * .25 + i * 17), int(H * .62)); cv2.circle(f, c, int(H * .05), (0.9, 0.2, 0.12), -1, cv2.LINE_AA)
    e = np.clip(f, 0, 1) * gelap * PEN; e = rng.poisson(np.clip(e, 0, None)) + rng.normal(0, 1.6, e.shape); s = sr(np.clip(e / PEN, 0, 1)); s = np.clip(s * 255 + .5, 0, 255).astype(np.uint8); yuv = cv2.cvtColor(s, cv2.COLOR_RGB2YCrCb); Y = yuv[..., 0]; U = cv2.resize(yuv[..., 2], (W // 2, H // 2), interpolation=cv2.INTER_AREA); V = cv2.resize(yuv[..., 1], (W // 2, H // 2), interpolation=cv2.INTER_AREA)
    np.concatenate([Y.ravel(), U.ravel(), V.ravel()]).tofile(f'{out}/m{i:02d}.yuv')
    if i == 0: cv2.imwrite(f'{out}/satu.png', s[..., ::-1])
open(f'{out}/info.txt', 'w').write(f'{n} {W} {H}\n'); print(W, H)
