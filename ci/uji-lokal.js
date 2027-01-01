// Uji antarmuka di Chrome biasa dengan kamera tiruan. Alurnya sama dengan yang dijalani pengguna.
const fs = require('fs'), path = require('path');
module.exports = async (page, catat, out) => {
  const tunggu = ms => new Promise(r => setTimeout(r, ms)), lihat = n => page.screenshot({ path: path.join(out, n + '.png') });
  const js = s => page.evaluate(s), klik = s => page.evaluate(q => { const e = document.querySelector(q); if (!e) throw new Error('tidak ada ' + q); e.click(); }, s);
  const klikTeks = t => page.evaluate(q => { const e = [...document.querySelectorAll('button')].find(b => b.textContent.trim() === q && b.offsetParent); if (!e) throw new Error('tidak ada tombol ' + q); e.click(); }, t);
  const foto = process.env.FOTO_UJI && fs.existsSync(process.env.FOTO_UJI) ? fs.readFileSync(process.env.FOTO_UJI) : Buffer.from('/9j/4AAQSkZJRgABAQEASABIAAD/2wBDAP//////////////////////////////////////////////////////////////////////////////////////wgALCAABAAEBAREA/8QAFBABAAAAAAAAAAAAAAAAAAAAAP/aAAgBAQABPxA=', 'base64');
  await page.setRequestInterception(true);
  page.on('request', r => /\/(sesi|kini)\//.test(r.url()) ? r.respond({ status: 200, contentType: 'image/jpeg', body: foto }) : r.continue());
  await page.evaluateOnNewDocument(() => {
    const p = window.panggil = [], K = window.K0 = { kamera: true, foto: false, pabrik: true, rana: null, versi: '1.0.1', hp: 'SM-A566B' }, S = window.S0 = [];
    const a = { keadaan: () => JSON.stringify(K), daftar: () => JSON.stringify(S) };
    window.Android = new Proxy(a, { get: (t, k) => t[k] || ((...x) => { p.push([k, ...x]); }) });
    localStorage.clear();
    document.addEventListener('DOMContentLoaded', () => { document.documentElement.style.background = 'linear-gradient(#35506b,#8b7a63 60%,#33402f)'; });
  });
  await page.setViewport({ width: 384, height: 832, deviceScaleFactor: 2, isMobile: true, hasTouch: true });
  await page.reload({ waitUntil: 'networkidle0' });
  const cahaya = () => js(() => { let s = ''; for (let y = 0; y < 32; y++) for (let x = 0; x < 24; x++) { const t = y / 32, k = Math.sin(x / 3) * 18; s += String.fromCharCode(...[53 + 90 * t + k, 80 + 40 * t, 107 - 50 * t].map(v => Math.max(0, Math.min(255, v | 0)))); } for (let i = 0; i < 6; i++) pantul(btoa(s)); });
  await js(() => tepi(32, 20)); await cahaya(); await tunggu(200); await lihat('01_malam');
  const b = await js(() => { const q = document.querySelector('#bidang').getBoundingClientRect(), r = document.querySelector('#rana').getBoundingClientRect(); return [q.width / q.height, q.top, q.width, r.bottom, innerHeight]; });
  catat(Math.abs(b[0] - 0.75) < 0.01 && b[2] > 300 && b[3] <= b[4], 'gambar kamera 3 banding 4 dan tombol muat di layar', b.map(x => +x.toFixed(2)).join(' '));
  catat(await js(() => panggil.some(x => x[0] === 'bidang' && x[3] > 300)), 'letak kamera dikirim ke Android');

  await js(() => kabar('diam', { ya: true })); await tunggu(150); catat(await js(() => document.querySelector('#cTripod').textContent === 'HP diam' && document.querySelector('#cTripod').getAttribute('aria-pressed') === 'true' && /dipanjangkan/.test(document.querySelector('#ket').textContent)), 'HP yang diam dikenali sendiri'); await lihat('01b_diam'); await js(() => kabar('diam', { ya: false }));
  await klik('#bRana'); catat(await js(() => panggil.some(x => x[0] === 'jepret' && x[1] === true)), 'tombol memotret mode malam');
  await js(() => { kabar('jepret', { jumlah: 15, lama: 18000, rana: 1 }); for (let i = 1; i < 7; i++) kabar('foto', { ke: i, dari: 15, gambar: true }); }); await tunggu(900);
  catat(await js(() => !document.querySelector('#lihat').hidden && /^1[5-8]$/.test(document.querySelector('#detik').textContent) && /6 dari 15 foto/.test(document.querySelector('#sKecil').textContent)), 'mode malam menampilkan gambar sementara dan kemajuan', await js(() => document.querySelector('#status').textContent));
  await lihat('02a_menghitung'); await js(() => kabar('olah', { teks: 'Menggabungkan 15 foto' })); await tunggu(300); await lihat('02b_mengolah'); await lihat('02_malam_memotret');
  await js(() => { S0.unshift({ sesi: '20270101_200000', ada: true, jenis: 'malam', waktu: Date.now(), versi: 1, jumlah: 15 }); kabar('hasil', S0[0]); kabar('selesaiOlah', {}); }); await tunggu(1560); await lihat('02c_masuk_album'); await tunggu(700); catat(await js(() => document.querySelector('#lihat').hidden), 'hasil meluncur masuk ke album');
  catat(await js(() => !document.querySelector('#kamera').classList.contains('bekerja') && !document.querySelector('#iAlbum').hidden), 'kembali siap dan sampul muncul');

  await klik('[data-mode=bintang]'); await tunggu(450); await cahaya(); await lihat('03_bintang');
  await klik('#bRana'); await tunggu(150); await lihat('04_periksa'); await klikTeks('Periksa');
  catat(await js(() => panggil.some(x => x[0] === 'ujiRana')), 'pemeriksaan kamera dimulai');
  await js(() => kabar('uji', { teks: 'Rana 10 detik di kamera 0', persen: 42 })); await tunggu(400); await lihat('05_memeriksa');
  await js(() => { K0.rana = { bisa: false, rana: 0, id: '', cara: -1, selesai: true }; kabar('ujiSelesai', K0.rana); }); await tunggu(150); await lihat('06_ditolak');
  await klikTeks('Lanjut'); await tunggu(150); await lihat('07_bawaan');
  catat(await js(() => [...document.querySelectorAll('#isiLembar button')].find(b => b.textContent === 'Buka kamera').disabled), 'kamera bawaan menunggu izin lengkap');
  await js(() => { K0.foto = true; kabar('segar', {}); }); await klikTeks('Buka kamera');
  catat(await js(() => { const x = panggil.find(x => x[0] === 'kameraBawaan'); return x && x[1] === -1; }), 'kamera bawaan dibuka');
  await js(() => kabar('bawaan', { jumlah: 48 })); await tunggu(150); await lihat('07b_foto_baru'); await klikTeks('Tumpuk'); catat(await js(() => panggil.some(x => x[0] === 'tumpukBawaan')), 'foto baru ditumpuk');

  await js(() => { K0.rana = { bisa: true, rana: 30, id: '0', cara: 0, selesai: true, laporan: 'x' }; kabar('segar', {}); }); await klik('#bRana'); await tunggu(150); await lihat('08_mulai'); await klikTeks('Mulai');
  catat(await js(() => panggil.some(x => x[0] === 'bintang' && x[1] === 10)), 'mode bintang dimulai 10 menit');
  await js(() => kabar('tunda', { sisa: 3 })); await lihat('09_tunda');
  await js(() => { kabar('mulaiBintang', { jumlah: 56, rana: 10, iso: 1600, total: 600 }); kabar('foto', { ke: 21, dari: 56, sesi: '20270101_210000', sisa: 378 }); }); await tunggu(400); await lihat('10_memotret');
  await js(() => [2, 4, 6, 9, 13, 21].forEach(n => kabar('langsung', { sesi: '20270101_210000', foto: n, detik: n * 10, nama: 'langsung' + n + '.jpg' }))); await tunggu(400); await lihat('10b_menit');
  catat(await js(() => [...document.querySelectorAll('#waktu button')].map(b => b.textContent).join(' ') === 'Satu foto 20 dtk 40 dtk 1 mnt 1,5 mnt 2,2 mnt Sekarang'), 'hasil per menit tampil selagi memotret');
  await js(() => document.querySelectorAll('#waktu button')[2].click()); await tunggu(700); catat(await js(() => document.querySelector('#terakhir').src.includes('langsung4.jpg')), 'menit sebelumnya bisa dilihat lagi');
  catat(/21 dari 56/.test(await js(() => document.querySelector('#sKecil').textContent)), 'hitungan foto tampil');
  await klik('#bRana'); catat(await js(() => panggil.some(x => x[0] === 'berhenti')), 'tombol berhenti bekerja');
  await js(() => { kabar('mulaiTumpuk', { sesi: '20270101_210000' }); kabar('kemajuan', { teks: 'Menumpuk foto 20 dari 56', persen: 62 }); }); await tunggu(200); await lihat('11_menumpuk');
  await js(() => { const j = 864e5; for (let i = 3; i < 9; i++) S0.push({ sesi: '2026123' + i % 2 + '_2' + i + '0000', ada: true, jenis: i % 3 ? 'foto' : 'malam', waktu: Date.now() - j * (i < 6 ? 1 : 3), versi: 1, jumlah: 8 }); S0.unshift({ sesi: '20270101_210000', ada: true, tumpukan: true, jenis: 'bintang', waktu: Date.now(), versi: 2, dipakai: 56, jumlah: 56, rana: 10, sejajar: true, bintang: 300 }); kabar('hasil', S0[0]); kabar('selesaiOlah', {}); }); await tunggu(500); await lihat('12_hasil');
  catat(await js(() => document.querySelectorAll('#hasil .waktu').length === 0 && !/Satu foto|dtk/.test(document.querySelector('#hasil').textContent)), 'halaman hasil hanya berisi foto jadinya');
  const kiniSrc = () => js(() => galeri.kini().src), sesi = s => (s.match(/sesi\/(\d+_\d+)/) || [])[1];
  // Sentuhan sungguhan lewat protokol Chrome, sama dengan jari di layar.
  const cdp = await page.target().createCDPSession(), jari = (t, p) => cdp.send('Input.dispatchTouchEvent', { type: t, touchPoints: p.map((q, i) => ({ x: q[0], y: q[1], id: i })) });
  const geser = async (a, b) => { await jari('touchStart', [a]); for (let i = 1; i <= 6; i++) { await jari('touchMove', [[a[0] + (b[0] - a[0]) * i / 6, a[1] + (b[1] - a[1]) * i / 6]]); await tunggu(16); } await jari('touchEnd', []); await tunggu(480); };
  const ketuk = async p => { await jari('touchStart', [p]); await jari('touchEnd', []); };
  await geser([300, 420], [60, 430]); catat(sesi(await kiniSrc()) === '20270101_200000' && await js(() => document.querySelector('#bEdit').hidden), 'geser ke kiri membuka foto berikutnya', await kiniSrc()); await lihat('12b_geser');
  await geser([60, 420], [320, 430]); catat(sesi(await kiniSrc()) === '20270101_210000', 'geser ke kanan kembali ke foto sebelumnya');
  await geser([60, 420], [320, 430]); catat(sesi(await kiniSrc()) === '20270101_210000', 'di foto pertama tidak bisa digeser lagi');
  await ketuk([190, 400]); await tunggu(60); await ketuk([190, 400]); await tunggu(500); catat(await js(() => galeri.skala() > 2 && /hasil\.jpg/.test(galeri.kini().src)), 'ketuk dua kali memperbesar dengan ukuran penuh', await js(() => galeri.skala() + ' ' + galeri.kini().src)); await lihat('12c_besar');
  await ketuk([190, 400]); await tunggu(60); await ketuk([190, 400]); await tunggu(500); catat(await js(() => galeri.skala() === 1), 'ketuk dua kali lagi kembali utuh');
  await jari('touchStart', [[150, 400], [230, 400]]); for (let i = 1; i < 6; i++) await jari('touchMove', [[150 - i * 12, 400], [230 + i * 12, 400]]); await jari('touchEnd', []); await tunggu(200); catat(await js(() => galeri.skala() > 1.8), 'cubit memperbesar', String(await js(() => galeri.skala()))); await ketuk([190, 400]); await tunggu(60); await ketuk([190, 400]); await tunggu(450);
  await ketuk([190, 400]); await tunggu(600); catat(await js(() => document.querySelector('#hasil').classList.contains('polos')), 'sekali ketuk menyembunyikan tombol'); await lihat('12d_polos'); await ketuk([190, 400]); await tunggu(600);
  await klik('#bBagi'); catat(await js(() => panggil.some(x => x[0] === 'bagikan' && x[1] === '20270101_210000')), 'bagikan foto yang tampil');
  await klik('#bEdit'); await tunggu(250); await lihat('12e_edit');
  await js(() => { const r = document.querySelector('#g1'); r.value = 1.5; r.dispatchEvent(new Event('input')); }); await tunggu(250);
  catat(await js(() => { const x = panggil.find(x => x[0] === 'coba'); return x && JSON.parse(x[2])[1] === 1.5; }), 'geseran Bima Sakti mengirim pratinjau');
  await js(() => window.kembali()); catat(await js(() => document.querySelector('.layar.tampil').id === 'hasil' && !document.querySelector('#hasil').classList.contains('edit') && +document.querySelector('#g1').value === 1), 'tombol kembali membatalkan edit');
  await klik('#bEdit'); await klik('#bSimpan'); catat(await js(() => panggil.some(x => x[0] === 'simpan' && x[3] === false)), 'simpan ukuran penuh'); await js(() => { S0[0].versi = 3; kabar('tersimpan', S0[0]); kabar('selesaiOlah', {}); }); await tunggu(200); catat(await js(() => !document.querySelector('#hasil').classList.contains('edit') && /v=3/.test(galeri.kini().src)), 'sesudah disimpan kembali ke foto');
  await geser([190, 300], [195, 520]); catat(await js(() => document.querySelector('.layar.tampil').id === 'kamera'), 'tarik ke bawah menutup foto');
  await klik('#bAlbum'); await tunggu(200); catat(sesi(await kiniSrc()) === '20270101_210000', 'kotak hasil langsung membuka foto terbaru');
  await klik('#bSemua'); await tunggu(300); await lihat('13_album'); catat(await js(() => document.querySelectorAll('#kisi button').length === 8 && [...document.querySelectorAll('#kisi h2')].map(e => e.textContent)[0] === 'Hari ini'), 'semua foto dikelompokkan menurut hari', await js(() => [...document.querySelectorAll('#kisi h2')].map(e => e.textContent).join(', ')));
  await js(() => document.querySelectorAll('#kisi button')[3].click()); await tunggu(200); await js(() => { Android.hapus = id => { S0.splice(S0.findIndex(s => s.sesi === id), 1); }; }); await js(() => { const h = S0[3].sesi; window.hapusIni = h; }); await klik('#bHapus'); await tunggu(150); await lihat('13b_hapus'); await js(() => { [...document.querySelectorAll('#isiLembar button')].find(b => b.textContent === 'Hapus').click(); }); await tunggu(200);
  catat(await js(() => S0.length === 7 && !S0.some(s => s.sesi === hapusIni) && document.querySelector('.layar.tampil').id === 'hasil'), 'hapus berpindah ke foto berikutnya'); await js(() => window.kembali()); catat(await js(() => document.querySelector('.layar.tampil').id === 'album'), 'kembali ke semua foto');
  await js(() => window.kembali()); await klik('#bSetelan'); await tunggu(200); await lihat('14_setelan');
  await js(() => window.kembali()); catat(await js(() => window.kembali() === false), 'tombol kembali keluar dari layar utama');
  await klik('#bMerah'); await tunggu(150); await lihat('15_merah');
  for (const [w, h] of [[360, 640], [412, 915], [800, 1280]]) { await page.setViewport({ width: w, height: h, deviceScaleFactor: 1, isMobile: true, hasTouch: true }); await tunggu(200); const r = await js(() => { const q = document.querySelector('#rana').getBoundingClientRect(), b = document.querySelector('#bidang').getBoundingClientRect(); return q.bottom <= innerHeight + 1 && b.height > 200 && document.documentElement.scrollWidth <= innerWidth; }); catat(r, 'muat di layar ' + w + ' kali ' + h); }
  catat(await js(() => (window.__errs || []).length === 0), 'catatan kesalahan kosong', await js(() => JSON.stringify(window.__errs)));
};
