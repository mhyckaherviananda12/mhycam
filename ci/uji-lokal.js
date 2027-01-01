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
  await js(() => { S0.unshift({ sesi: '20270101_210000', ada: true, satu: true, tumpukan: true, jenis: 'bintang', waktu: Date.now(), versi: 2, dipakai: 56, jumlah: 56, rana: 10, sejajar: true, bintang: 300, langkah: [2, 4, 6, 9, 13, 21, 30, 44] }); kabar('hasil', S0[0]); kabar('selesaiOlah', {}); }); await tunggu(500); await lihat('12_hasil');
  await js(() => { const r = document.querySelector('#g1'); r.value = 1.5; r.dispatchEvent(new Event('input')); }); await tunggu(250);
  catat(await js(() => { const x = panggil.find(x => x[0] === 'coba'); return x && JSON.parse(x[2])[1] === 1.5; }), 'geseran Bima Sakti mengirim pratinjau');
  await klik('#bSimpan'); catat(await js(() => panggil.some(x => x[0] === 'simpan' && x[3] === false)), 'simpan ukuran penuh');
  await js(() => window.kembali()); await tunggu(300); await lihat('13_album');
  await js(() => window.kembali()); await klik('#bSetelan'); await tunggu(200); await lihat('14_setelan');
  await js(() => window.kembali()); catat(await js(() => window.kembali() === false), 'tombol kembali keluar dari layar utama');
  await klik('#bMerah'); await tunggu(150); await lihat('15_merah');
  for (const [w, h] of [[360, 640], [412, 915], [800, 1280]]) { await page.setViewport({ width: w, height: h, deviceScaleFactor: 1, isMobile: true, hasTouch: true }); await tunggu(200); const r = await js(() => { const q = document.querySelector('#rana').getBoundingClientRect(), b = document.querySelector('#bidang').getBoundingClientRect(); return q.bottom <= innerHeight + 1 && b.height > 200 && document.documentElement.scrollWidth <= innerWidth; }); catat(r, 'muat di layar ' + w + ' kali ' + h); }
  catat(await js(() => (window.__errs || []).length === 0), 'catatan kesalahan kosong', await js(() => JSON.stringify(window.__errs)));
};
