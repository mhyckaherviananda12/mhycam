(function () {
  'use strict';
  var A = window.Android || new Proxy({}, { get: function () { return function () { return ''; }; } });
  var $ = function (s) { return document.querySelector(s); }, $$ = function (s) { return Array.prototype.slice.call(document.querySelectorAll(s)); };
  function baca(s, b) { try { return JSON.parse(s) || b; } catch (e) { return b; } }
  function ingat(k, v) { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) { return null; } }
  function el(t, k, isi) { var e = document.createElement(t); if (k) e.className = k; if (isi != null) e.textContent = isi; return e; }

  var K = baca(A.keadaan(), { kamera: !window.Android }), mode = ingat('mode') || 'malam', menit = +(ingat('menit') || 10), tanah = ingat('tanah') !== '0', tripod = false;
  var kerja = null;      // null, 'jepret', 'bintang', 'tumpuk'
  var buka = null;       // sesi yang sedang dilihat
  var aturan = [1, 1, 1, 1, 1], lanjut = false, rotiJam = 0, maju = 0, saran = '';

  /* ---------- Tata letak ---------- */
  function tata() {
    var r = $('#ruang').getBoundingClientRect(), w = Math.min(r.width, r.height * 3 / 4), h = w * 4 / 3, b = $('#bidang');
    b.style.width = w + 'px'; b.style.height = h + 'px';
    var q = b.getBoundingClientRect(); if (q.width > 0) A.bidang(q.left, q.top, q.width, q.height);
  }
  window.tepi = function (a, b) { document.documentElement.style.setProperty('--atas', a + 'px'); document.documentElement.style.setProperty('--bawah', b + 'px'); tata(); };
  window.addEventListener('resize', tata);

  function layar(id) { $$('.layar').forEach(function (l) { l.classList.toggle('tampil', l.id === id); }); if (id === 'kamera') tata(); }
  function kini() { return $('.layar.tampil').id; }
  function roti(s) { var r = $('#roti'); r.textContent = s; r.classList.add('ya'); clearTimeout(rotiJam); rotiJam = setTimeout(function () { r.classList.remove('ya'); }, Math.max(2600, s.length * 65)); }

  /* ---------- Lembar bawah ---------- */
  function lembar(isi) { var l = $('#isiLembar'); l.textContent = ''; isi.forEach(function (x) { if (x) l.appendChild(x); }); $('#lembar').hidden = false; }
  function tutupLembar() { $('#lembar').hidden = true; }
  function deret(a) { var d = el('div', 'deret'); a.forEach(function (x) { var b = el('button', x[2] ? 'utama' : 'datar', x[0]); b.onclick = x[1]; d.appendChild(b); }); return d; }
  $('#lembar').onclick = function (e) { if (e.target.id === 'lembar' && !$('#majuUji')) tutupLembar(); };

  /* ---------- Jejak bintang di sekeliling tombol, panjangnya mengikuti kemajuan ---------- */
  var ekor = []; (function () { var a = 7; function acak() { a = (a * 16807) % 2147483647; return a / 2147483647; } for (var i = 0; i < 26; i++) ekor.push([62 + acak() * 66, acak() * Math.PI * 2, 0.35 + acak() * 0.65, 1.2 + acak() * 1.8]); })();
  function jejak(p) {
    maju = p; var c = $('#jejak'), x = c.getContext('2d'); x.clearRect(0, 0, 264, 264); if (p == null) return; x.lineCap = 'round';
    ekor.forEach(function (e) { x.beginPath(); x.strokeStyle = 'rgba(243,243,241,' + e[2] + ')'; x.lineWidth = e[3]; x.arc(132, 132, e[0], e[1], e[1] + 0.02 + Math.min(1, p) * Math.PI * 2 * 0.98); x.stroke(); });
  }

  /* ---------- Kamera ---------- */
  function segarkan() {
    K = baca(A.keadaan(), K); $('#izin').hidden = !!K.kamera;
    $$('#mode button').forEach(function (b) { b.classList.toggle('ya', b.dataset.mode === mode); });
    $$('#rMenit button').forEach(function (b) { b.classList.toggle('ya', +b.dataset.m === menit); });
    $('#cTanah').setAttribute('aria-pressed', tanah); $('#cTripod').setAttribute('aria-pressed', tripod); $('#cPeriksa').hidden = !!K.rana || !K.kamera;
    $$('#pilihan .baris').forEach(function (b) { b.style.display = b.dataset.untuk === mode ? 'flex' : 'none'; });
    var bintang = mode === 'bintang', t = bintang && !kerja ? Langit.kabar(Date.now()) : '';
    $('#kapan').hidden = !t; $('#kapan').textContent = t; $('#zum').hidden = bintang;
    $('#ket').textContent = !K.kamera ? '' : bintang ? (!K.rana ? 'Kamera belum diperiksa' : K.rana.bisa ? 'Rana ' + Math.min(10, K.rana.rana) + ' detik' : 'Lewat kamera bawaan') : mode === 'malam' ? (tripod ? 'HP jangan digerakkan' : 'Tahan HP sampai selesai') : '8 foto digabung';
  }
  function bekerja(j) {
    kerja = j; $('#kamera').classList.toggle('bekerja', !!j); $('#pilihan').hidden = !!j; $('#status').hidden = !j;
    $('#bRana').disabled = j === 'jepret'; $('#bRana').setAttribute('aria-label', j ? 'Berhenti' : 'Ambil foto');
    if (!j) { jejak(null); $('#terakhir').hidden = true; A.tampilkanKaca(true); } else jejak(0);
    segarkan();
  }
  function status(a, b) { $('#sBesar').textContent = a; $('#sKecil').textContent = b || ''; }
  function gantiMode(m) { if (kerja) return; mode = m; ingat('mode', m); segarkan(); }

  $('#mode').onclick = function (e) { if (e.target.dataset.mode) { A.getar(8); gantiMode(e.target.dataset.mode); } };
  $('#rMenit').onclick = function (e) { if (e.target.dataset.m) { menit = +e.target.dataset.m; ingat('menit', menit); segarkan(); } };
  $('#cTanah').onclick = function () { tanah = !tanah; ingat('tanah', tanah ? 1 : 0); segarkan(); roti(tanah ? 'Langit mengikuti bintang, pemandangan tetap tajam' : 'Seluruh foto dianggap langit'); };
  $('#cPeriksa').onclick = function () { tanyaUji(false); };
  $('#cTripod').onclick = function () { tripod = !tripod; segarkan(); };
  $('#zum').onclick = function (e) { var z = +e.target.dataset.z; if (!z) return; $$('#zum button').forEach(function (b) { b.classList.toggle('ya', b === e.target); }); A.perbesar(z); };
  $('#bIzin').onclick = function () { A.izinKamera(); };
  $('#bMerah').onclick = function () { var v = !document.documentElement.classList.contains('merah'); document.documentElement.classList.toggle('merah', v); this.setAttribute('aria-pressed', v); A.merah(v); };
  $('#bidang').onclick = function (e) {
    if (kerja || mode === 'bintang' || e.target !== this) return; var q = this.getBoundingClientRect(), x = e.clientX - q.left, y = e.clientY - q.top, f = $('#fokus');
    f.style.left = x + 'px'; f.style.top = y + 'px'; f.classList.remove('ya'); void f.offsetWidth; f.classList.add('ya'); A.sentuh(x / q.width, y / q.height);
  };
  $('#bRana').onclick = function () {
    A.getar(18);
    if (kerja === 'bintang' || kerja === 'tumpuk') { A.berhenti(); status('Menghentikan', 'Menunggu foto terakhir selesai'); return; }
    if (kerja) return;
    if (!K.kamera) return A.izinKamera();
    if (mode !== 'bintang') { bekerja('jepret'); status(mode === 'malam' ? 'Tahan HP' : 'Memotret'); A.jepret(mode === 'malam', tripod); return; }
    mulaiBintang();
  };
  $('#bAlbum').onclick = function () { album(); };
  $('#bGabung').onclick = $('#bGabung2').onclick = jelaskanGabung;

  function jelaskanGabung() {
    lembar([el('h2', '', 'Gabungkan foto dari galeri'), el('p', '', 'Pilih foto langit yang diambil berurutan dari tripod dengan arah yang sama, misalnya 20 sampai 60 foto mode Pro. MhyCam menyejajarkan bintangnya lalu menumpuk semuanya.'),
      deret([['Batal', tutupLembar], ['Pilih foto', function () { tutupLembar(); A.pilihGaleri(); }, 1]])]);
  }

  /* ---------- Mode Bintang ---------- */
  function mulaiBintang() {
    K = baca(A.keadaan(), K);
    if (!K.rana) return tanyaUji(true);
    if (!K.rana.bisa) return lewatBawaan();
    lembar([el('h2', '', 'Taruh HP di tripod'), el('p', '', 'Arahkan ke langit, lalu jangan disentuh selama ' + menit + ' menit. Pemotretan mulai 5 detik setelah kamu menekan Mulai. Cari tempat gelap, jauh dari lampu kota.'),
      deret([['Batal', tutupLembar], ['Mulai', function () { tutupLembar(); bekerja('bintang'); status('Bersiap'); A.bintang(menit, 5, tanah ? -1 : 0); }, 1]]), K.pabrik ? tombolBawaan() : null]);
  }
  function tombolBawaan() { var b = el('button', 'teks', 'Pakai kamera bawaan saja'); b.onclick = lewatBawaan; return b; }
  function tanyaUji(terus) {
    lanjut = terus;
    lembar([el('h2', '', 'Periksa kamera dulu'), el('p', '', 'MhyCam mencoba semua cara membuka rana panjang di HP ini dan mengukur mana yang berhasil. Cukup sekali, lamanya sekitar satu menit. Sandarkan HP menghadap ruangan yang lampunya menyala, jangan ditelungkupkan, dan jangan pindah aplikasi.'),
      deret([['Nanti', tutupLembar], ['Periksa', function () {
        var p = el('p', '', 'Membuka kamera'), m = el('div', 'maju'), i = el('i'); p.id = 'teksUji'; i.id = 'majuUji'; m.appendChild(i);
        lembar([el('h2', '', 'Memeriksa kamera'), m, p, deret([['Berhenti', function () { A.berhenti(); }]])]); A.ujiRana();
      }, 1]])]);
  }
  function langkah(judul, ket, ok, tombol, aksi) { var d = el('div', 'langkah'), t = el('div', '', judul); t.appendChild(el('small', '', ket)); d.appendChild(t); if (ok) d.appendChild(el('em', '', 'Siap')); else { var b = el('button', 'datar', tombol); b.onclick = aksi; d.appendChild(b); } return d; }
  function lupakan() { var b = el('button', 'teks', 'Abaikan foto ini'); b.onclick = function () { A.lupakanBawaan(); tutupLembar(); }; return b; }
  function petunjuk(a, b) { var d = el('div', 'langkah'), t = el('div', '', a); t.appendChild(el('small', '', b)); d.appendChild(t); return d; }
  function lewatBawaan() {
    K = baca(A.keadaan(), K);
    if (!K.pabrik) { lembar([el('h2', '', 'Rana panjang tidak tersedia'), el('p', '', 'Kamera HP ini menolak rana panjang dari aplikasi lain. Kamu tetap bisa memotret dengan kamera bawaan lalu menggabungkan fotonya di sini.'), deret([['Tutup', tutupLembar], ['Gabungkan foto', function () { tutupLembar(); A.pilihGaleri(); }, 1]])]); return; }
    var n = Math.round(menit * 60 / 12.5), d = deret([['Batal', tutupLembar], ['Buka kamera', function () { tutupLembar(); A.kameraBawaan(tanah ? -1 : 0); }, 1]]);
    d.lastChild.disabled = !K.foto;
    lembar([el('h2', '', 'Potret lewat kamera bawaan'), el('p', '', (K.rana && K.rana.bisa ? '' : 'Di HP ini rana 10 detik hanya dibuka untuk kamera bawaan. ') + 'Ambil sekitar ' + n + ' foto dari tripod, lalu kembali ke sini. MhyCam menemukan foto barunya dan menumpuk semuanya.'),
      K.foto ? null : langkah('Izin membaca foto', 'Pilih izinkan semua, supaya foto baru langsung terbaca', false, 'Izinkan', function () { A.izinFoto(); }),
      petunjuk('Mode Pro', 'ISO 1600, rana 10 detik, fokus manual ke gambar gunung'), petunjuk('Jangan sampai goyang', 'Pasang timer 2 detik, atau potret dengan remote foto Bluetooth'), petunjuk('Arah tetap', 'HP tidak digeser dari foto pertama sampai terakhir'), d]);
    $('#isiLembar').dataset.jenis = 'bawaan';
  }

  /* ---------- Album dan hasil ---------- */
  function daftar() { return baca(A.daftar(), []); }
  function gambar(s, n) { return '/sesi/' + s.sesi + '/' + n + '?v=' + (s.versi || 0); }
  function nama(s) { var t = new Date(s.waktu || Date.now()); return ({ bintang: 'Bintang', malam: 'Malam', foto: 'Foto' }[s.jenis] || 'Foto') + ' ' + t.getDate() + '/' + (t.getMonth() + 1) + ' ' + ('0' + t.getHours()).slice(-2) + '.' + ('0' + t.getMinutes()).slice(-2); }
  function sampul() { var s = daftar().filter(function (x) { return x.ada; })[0], i = $('#iAlbum'); i.hidden = !s; if (s) i.src = gambar(s, 'kecil.jpg'); }
  function album() {
    var k = $('#kisi'), l = daftar(); k.textContent = ''; $('#kosong').hidden = l.length > 0;
    l.forEach(function (s) {
      if (!s.ada && s.mentah < 2) return; var b = el('button'); if (s.ada || s.satu) { var i = el('img'); i.src = gambar(s, s.ada ? 'kecil.jpg' : 'terakhir.jpg'); i.alt = ''; b.appendChild(i); }
      b.appendChild(el('span', '', s.ada ? nama(s) : 'Belum ditumpuk')); b.onclick = function () { s.ada ? lihat(s) : tanyaTumpuk(s); }; k.appendChild(b);
    });
    layar('album');
  }
  function tanyaTumpuk(s) { lembar([el('h2', '', 'Foto ini belum ditumpuk'), el('p', '', 'Ada ' + s.mentah + ' foto yang siap digabung.'), deret([['Hapus', function () { A.hapus(s.sesi); tutupLembar(); album(); }], ['Tumpuk', function () { tutupLembar(); layar('kamera'); A.tumpuk(s.sesi); }, 1]])]); }

  var GESER = [['Terang', 0.4, 2], ['Bima Sakti', 0, 2], ['Warna', 0, 2], ['Polusi cahaya', 0, 1.5], ['Halus', 0, 2]];
  (function () {
    GESER.forEach(function (g, i) {
      var d = el('label', 'geser', g[0]), r = el('input'); r.type = 'range'; r.min = g[1]; r.max = g[2]; r.step = 0.05; r.id = 'g' + i;
      r.oninput = function () { aturan[i] = +r.value; isi(r); clearTimeout(r.jam); r.jam = setTimeout(function () { A.coba(buka.sesi, JSON.stringify(aturan)); }, 120); }; d.appendChild(r); $('#sunting').appendChild(d);
    });
  })();
  function isi(r) { r.style.setProperty('--p', (r.value - r.min) / (r.max - r.min) * 100 + '%'); }
  function lihat(s) {
    buka = s; aturan = (s.aturan || [1, 1, 1, 1, 1]).slice(); GESER.forEach(function (g, i) { var r = $('#g' + i); r.value = aturan[i]; isi(r); });
    $('#gambar').src = gambar(s, 'layar.jpg'); var bisa = !!s.tumpukan;
    $('#sunting').hidden = !bisa; $('#bSimpan').hidden = !bisa; $('#bTiff').hidden = !bisa; $('#bSimpan').disabled = false;
    $('#hKet').textContent = s.jenis === 'bintang' ? (s.sejajar === false ? 'Bintang tidak ditemukan, ditumpuk diam' : s.dipakai + ' foto, setara rana ' + lama((s.rana || 0) * s.dipakai)) : (s.jumlah || '') + ' foto' + (s.rana ? ', rana ' + rana(s.rana) : '') + (s.iso ? ', ISO ' + s.iso : '');
    layar('hasil');
  }
  function rana(d) { return d >= 0.3 ? String(Math.round(d * 10) / 10).replace('.', ',') + ' detik' : '1/' + Math.round(1 / d) + ' detik'; }
  function lama(d) { return !d ? 'panjang' : d < 90 ? Math.round(d) + ' detik' : (Math.round(d / 6) / 10 + ' menit').replace('.', ','); }
  // Tahan gambar untuk membandingkan dengan satu foto aslinya.
  (function () {
    var g = $('#bingkai'), dulu = ''; function lepas() { if (dulu) { $('#gambar').src = dulu; dulu = ''; $('#tanda').hidden = true; } }
    g.addEventListener('pointerdown', function () { if (!buka || !buka.satu || dulu) return; dulu = $('#gambar').src; $('#gambar').src = gambar(buka, 'terakhir.jpg'); $('#tanda').hidden = false; });
    ['pointerup', 'pointercancel', 'pointerleave'].forEach(function (e) { g.addEventListener(e, lepas); });
  })();
  $('#bBagi').onclick = function () { A.bagikan(buka.sesi); };
  $('#bGaleri').onclick = function () { A.bukaGaleri(buka.sesi); };
  $('#bSimpan').onclick = function () { this.disabled = true; roti('Menyimpan ukuran penuh'); A.simpan(buka.sesi, JSON.stringify(aturan), false); };
  $('#bTiff').onclick = function () { roti('Menyiapkan TIFF 16 bit'); A.simpan(buka.sesi, JSON.stringify(aturan), true); };
  $('#bHapus').onclick = function () { lembar([el('h2', '', 'Hapus hasil ini dari MhyCam'), el('p', '', 'Foto yang sudah masuk galeri tidak ikut terhapus.'), deret([['Batal', tutupLembar], ['Hapus', function () { A.hapus(buka.sesi); tutupLembar(); sampul(); album(); }, 1]])]); };

  /* ---------- Setelan ---------- */
  $('#bSetelan').onclick = function () { if (!kerja) setelan(); };
  function setelan() {
    K = baca(A.keadaan(), K); var s = $('#isiSetelan'); s.textContent = ''; function tambah(j, p, d) { s.appendChild(el('h2', '', j)); s.appendChild(el('p', '', p)); if (d) s.appendChild(deret(d)); }
    var r = K.rana;
    tambah('Rana panjang', !r ? 'Belum diperiksa. Pemeriksaan ini menentukan cara MhyCam memotret Bima Sakti di HP ini.' : r.bisa ? 'Berhasil. Rana sampai ' + r.rana + ' detik lewat kamera ' + r.id + ', cara ' + (r.cara + 1) + '.' : 'Kamera HP ini menolak rana panjang dari aplikasi lain, jadi Mode Bintang memakai kamera bawaan.',
      r ? [['Periksa lagi', function () { tanyaUji(false); }], ['Bagikan laporan', function () { A.bagikanLaporan(); }]] : [['Periksa', function () { tanyaUji(false); }, 1]]);
    tambah('Privasi', 'MhyCam tidak punya izin internet. Foto hanya ada di HP ini.'); tambah('Versi', K.versi ? K.versi + ' untuk ' + K.hp : '');
    layar('setelan');
  }

  $$('[data-kembali]').forEach(function (b) { b.onclick = function () { window.kembali(); }; });
  window.kembali = function () {
    if (!$('#lembar').hidden) { if ($('#majuUji')) A.berhenti(); else tutupLembar(); return true; }
    var l = kini(); if (l === 'hasil') { buka = null; album(); return true; }
    if (l !== 'kamera') { layar('kamera'); sampul(); return true; }
    if (kerja) { roti('Tekan tombol berhenti untuk mengakhiri'); return true; } return false;
  };

  /* ---------- Kabar dari kamera dan mesin ---------- */
  var H = {
    siap: function () { K.kamera = true; $('#izin').hidden = true; },
    galat: function (o) { roti(o.teks); if (kerja === 'jepret') bekerja(null); $('#bSimpan').disabled = false; },
    pesan: function (o) { roti(o.teks); if (kerja === 'jepret' && !maju) bekerja(null); },
    saran: function (o) { saran = o.teks; },
    jepret: function (o) { status(mode === 'malam' ? 'Tahan HP' : 'Memotret', o.jumlah + ' foto'); },
    foto: function (o) {
      jejak(o.ke / o.dari);
      if (kerja !== 'bintang') return; status(o.ke + ' dari ' + o.dari + ' foto', o.sisa > 50 ? 'Sisa sekitar ' + Math.max(1, Math.round(o.sisa / 60)) + ' menit' : o.sisa > 0 ? 'Sebentar lagi' : 'Selesai memotret');
      var t = $('#terakhir'); t.src = '/sesi/' + o.sesi + '/terakhir.jpg?v=' + o.ke; t.hidden = false;
    },
    olah: function (o) { status('Mengolah', o.teks); },
    tunda: function (o) { status(String(o.sisa), 'Lepaskan HP sekarang'); A.getar(o.sisa === 1 ? 60 : 12); },
    atur: function (o) { status(o.teks, 'HP jangan disentuh'); },
    mulaiBintang: function (o) { jejak(0); status('0 dari ' + o.jumlah + ' foto', 'Rana ' + rana(o.rana) + ', ISO ' + o.iso + '. Foto pertama sekitar ' + Math.max(1, o.awal || 1) + ' detik lagi'); },
    batal: function () { roti('Dibatalkan'); }, selesaiBintang: function () { if (kerja === 'bintang') bekerja(null); },
    mulaiTumpuk: function (o) { tutupLembar(); layar('kamera'); bekerja('tumpuk'); status('Menumpuk', 'Menyiapkan'); var t = $('#terakhir'); t.src = '/sesi/' + o.sesi + '/terakhir.jpg?v=t'; t.hidden = false; },
    kemajuan: function (o) { if (kerja !== 'tumpuk') return; jejak(o.persen / 100); status(o.persen + ' persen', o.teks); },
    gagalTumpuk: function (o) { bekerja(null); roti(o.teks); },
    hasil: function (o) { var b = kerja === 'tumpuk'; if (saran) { roti(saran); saran = ''; } bekerja(null); sampul(); A.getar(30); if (b) { lihat(o); if (o.sejajar === false) roti('Bintang tidak cukup terlihat, jadi fotonya ditumpuk tanpa mengikuti bintang'); } },
    selesaiOlah: function () { if (kerja === 'jepret' || kerja === 'tumpuk') bekerja(null); $('#bSimpan').disabled = false; },
    coba: function (o) { if (buka && buka.sesi === o.sesi) $('#gambar').src = '/sesi/' + o.sesi + '/coba.jpg?v=' + o.no; },
    tersimpan: function (o) { roti('Tersimpan di galeri, folder MhyCam'); if (buka && buka.sesi === o.sesi) buka = o; },
    uji: function (o) { var i = $('#majuUji'); if (i) { i.style.width = o.persen + '%'; $('#teksUji').textContent = o.teks; } },
    ujiSelesai: function (o) {
      K = baca(A.keadaan(), K); segarkan(); tutupLembar(); if (kini() === 'setelan') setelan();
      if (!o.selesai) { roti('Pemeriksaan dihentikan'); return; }
      lembar([el('h2', '', o.bisa ? 'Rana ' + o.rana + ' detik bisa dipakai' : 'Rana panjang ditolak'), el('p', '', o.bisa ? 'MhyCam bisa memotret Bima Sakti langsung di HP ini, tanpa kamera bawaan.' : 'Kamera HP ini hanya membuka rana panjang untuk kamera bawaan. Kamu tetap bisa memotret di sana, lalu MhyCam menumpuk fotonya.'),
        deret([['Bagikan laporan', function () { A.bagikanLaporan(); }], [lanjut ? 'Lanjut' : 'Selesai', function () { tutupLembar(); if (lanjut) mulaiBintang(); }, 1]])]);
    },
    izin: function (o) { K = baca(A.keadaan(), K); segarkan(); if (o.jenis === 'foto' && $('#isiLembar').dataset.jenis === 'bawaan' && !$('#lembar').hidden) lewatBawaan(); if (!o.boleh && !o.tanyaLagi) A.setelanAplikasi(); },
    bawaan: function (o) { if (kerja) return; layar('kamera'); lembar([el('h2', '', 'Ada ' + o.jumlah + ' foto baru'), el('p', '', 'Foto dari kamera bawaan siap ditumpuk. Kalau belum selesai memotret, pilih Nanti lalu buka kamera lagi.'), deret([['Nanti', tutupLembar], ['Tumpuk', function () { tutupLembar(); A.tumpukBawaan(); }, 1]]), lupakan()]); },
    segar: function () { segarkan(); if (!$('#lembar').hidden && $('#isiLembar').dataset.jenis === 'bawaan') lewatBawaan(); if (kini() === 'setelan') setelan(); if (kerja && kerja !== 'tumpuk' && !K.sibuk) bekerja(null); sampul(); }
  };
  window.catatan = [];
  window.kabar = function (j, o) { window.catatan.push([j, o]); if (window.catatan.length > 200) window.catatan.shift(); if (H[j]) H[j](o || {}); };
  var lembarLama = lembar; lembar = function (x) { delete $('#isiLembar').dataset.jenis; lembarLama(x); };

  segarkan(); sampul(); tata(); if (window.Android && !K.kamera) A.izinKamera();
})();
