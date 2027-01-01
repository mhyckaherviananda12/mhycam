(function () {
  'use strict';
  var A = window.Android || new Proxy({}, { get: function () { return function () { return ''; }; } });
  var $ = function (s) { return document.querySelector(s); }, $$ = function (s) { return Array.prototype.slice.call(document.querySelectorAll(s)); };
  function baca(s, b) { try { return JSON.parse(s) || b; } catch (e) { return b; } }
  function ingat(k, v) { try { if (v === undefined) return localStorage.getItem(k); localStorage.setItem(k, v); } catch (e) { return null; } }
  function el(t, k, isi) { var e = document.createElement(t); if (k) e.className = k; if (isi != null) e.textContent = isi; return e; }

  var K = baca(A.keadaan(), { kamera: !window.Android }), mode = ingat('mode') || 'malam', menit = +(ingat('menit') || 10), tanah = ingat('tanah') !== '0', tripod = false, diam = false;
  var kerja = null;      // null, 'jepret', 'bintang', 'tumpuk'
  var buka = null;       // sesi yang sedang dilihat
  var aturan = [1, 1, 1, 1, 1], lanjut = false, rotiJam = 0, maju = 0, saran = '', langsung = [], kiniLangsung = null, dipilih = null;

  /* ---------- Tata letak ---------- */
  function tata() {
    var r = $('#ruang').getBoundingClientRect(), w = Math.min(r.width, r.height * 3 / 4), h = w * 4 / 3, b = $('#bidang');
    b.style.width = w + 'px'; b.style.height = h + 'px';
    var q = b.getBoundingClientRect(); if (q.width > 0) { A.bidang(q.left, q.top, q.width, q.height); lubangi(q); }
  }
  window.tepi = function (a, b) { document.documentElement.style.setProperty('--atas', a + 'px'); document.documentElement.style.setProperty('--bawah', b + 'px'); tata(); };
  window.addEventListener('resize', tata);

  /* ---------- Kaca. Gambar kamera versi sangat kecil dipakai sebagai cahaya di balik tombol ---------- */
  var pantulan = document.createElement('canvas'), kecil = document.createElement('canvas'), kotakKaca = null, adaPantulan = false;
  pantulan.width = kecil.width = 24; pantulan.height = kecil.height = 32;
  $$('.gambar').forEach(function (e) { var c = el('canvas', 'buram'); c.width = 24; c.height = 12; e.insertBefore(c, e.firstChild); });
  function lubangi(q) {
    kotakKaca = q; var r = 26, W = innerWidth, H = innerHeight, x = q.left, y = q.top, X = q.right, Y = q.bottom, l = $('#latar');
    l.style.clipPath = 'path(evenodd,"M0 0H' + W + 'V' + H + 'H0Z M' + (x + r) + ' ' + y + 'H' + (X - r) + 'A' + r + ' ' + r + ' 0 0 1 ' + X + ' ' + (y + r) + 'V' + (Y - r) + 'A' + r + ' ' + r + ' 0 0 1 ' + (X - r) + ' ' + Y + 'H' + (x + r) + 'A' + r + ' ' + r + ' 0 0 1 ' + x + ' ' + (Y - r) + 'V' + (y + r) + 'A' + r + ' ' + r + ' 0 0 1 ' + (x + r) + ' ' + y + 'Z")';
    lukisLatar();
  }
  function lukisLatar() {
    if (!kotakKaca) return; var l = $('#latar'), x = l.getContext('2d'), k = 52 / innerHeight, kx = 24 / innerWidth, q = kotakKaca, a = q.top * k, h = q.height * k, kiri = q.left * kx, w = q.width * kx;
    x.globalAlpha = 1; x.fillStyle = '#000'; x.fillRect(0, 0, 24, 52);
    if (adaPantulan) {
      x.imageSmoothingQuality = 'high'; x.drawImage(pantulan, kiri - 1, a, w + 2, h);
      x.save(); x.translate(0, a * 2); x.scale(1, -1); x.drawImage(pantulan, kiri - 1, a, w + 2, h); x.restore();
      x.save(); x.translate(0, (a + h) * 2); x.scale(1, -1); x.drawImage(pantulan, kiri - 1, a, w + 2, h); x.restore();
      var g = x.createLinearGradient(0, 0, 0, 52), t = a / 52, b = (a + h) / 52; g.addColorStop(0, 'rgba(0,0,0,.82)'); g.addColorStop(t, 'rgba(0,0,0,.5)'); g.addColorStop(b, 'rgba(0,0,0,.5)'); g.addColorStop(1, 'rgba(0,0,0,.86)'); x.fillStyle = g; x.fillRect(0, 0, 24, 52);
    }
  }
  window.pantul = function (s) {
    if (kini() !== 'kamera') return; var d = atob(s), c = kecil.getContext('2d'), im = c.createImageData(24, 32), p = im.data; for (var i = 0, j = 0; i < d.length; i += 3, j += 4) { p[j] = d.charCodeAt(i); p[j + 1] = d.charCodeAt(i + 1); p[j + 2] = d.charCodeAt(i + 2); p[j + 3] = 255; }
    c.putImageData(im, 0, 0); var x = pantulan.getContext('2d'); x.globalAlpha = adaPantulan ? 0.4 : 1; x.drawImage(kecil, 0, 0); adaPantulan = true; lukisLatar();
    $$('.gambar').forEach(function (e) { if (e.hidden || !kotakKaca) return; var q = e.getBoundingClientRect(), b = kotakKaca, t = e.firstChild.getContext('2d'); if (!q.width) return; t.imageSmoothingQuality = 'high'; t.drawImage(pantulan, (q.left - b.left) / b.width * 24, (q.top - b.top) / b.height * 32, Math.max(1, q.width / b.width * 24), Math.max(1, q.height / b.height * 32), 0, 0, 24, 12); });
  };

  function layar(id) { $$('.layar').forEach(function (l) { l.classList.toggle('tampil', l.id === id); }); if (id === 'kamera') tata(); A.pantulkan(id === 'kamera'); }
  function kini() { return $('.layar.tampil').id; }
  function roti(s) { var r = $('#roti'); r.textContent = s; r.classList.add('ya'); clearTimeout(rotiJam); rotiJam = setTimeout(function () { r.classList.remove('ya'); }, Math.max(2600, s.length * 65)); }

  /* ---------- Lembar bawah ---------- */
  function lembar(isi) { var l = $('#isiLembar'); l.textContent = ''; isi.forEach(function (x) { if (x) l.appendChild(x); }); $('#lembar').hidden = false; }
  function tutupLembar() { $('#lembar').hidden = true; }
  function deret(a) { var d = el('div', 'deret'); a.forEach(function (x) { var b = el('button', x[2] ? 'utama' : 'datar', x[0]); b.onclick = x[1]; d.appendChild(b); }); return d; }
  $('#lembar').onclick = function (e) { if (e.target.id === 'lembar' && !$('#majuUji')) tutupLembar(); };

  /* ---------- Cincin kemajuan di sekeliling tombol ---------- */
  function cincin(p) { maju = p; $('#isiCincin').style.strokeDasharray = p == null ? '' : Math.max(0.01, Math.min(1, p) * 100) + ' 100'; }
  function mengolah(v) { $('#kamera').classList.toggle('mengolah', v); if (v) { $('#isiCincin').style.strokeDasharray = ''; $('#detik').textContent = ''; } }

  /* ---------- Kamera ---------- */
  function segarkan() {
    K = baca(A.keadaan(), K); $('#izin').hidden = !!K.kamera;
    $$('#mode button').forEach(function (b, i) { var y = b.dataset.mode === mode; b.classList.toggle('ya', y); if (y) $('#pilih').style.transform = 'translateX(' + i * 86 + 'px)'; });
    $$('#rMenit button').forEach(function (b) { b.classList.toggle('ya', +b.dataset.m === menit); });
    $('#cTanah').setAttribute('aria-pressed', tanah); $('#cTripod').setAttribute('aria-pressed', tripod || diam); $('#cTripod').textContent = diam && !tripod ? 'HP diam' : 'HP di tripod'; $('#cPeriksa').hidden = !!K.rana || !K.kamera;
    $$('#pilihan .baris').forEach(function (b) { b.style.display = b.dataset.untuk === mode ? 'flex' : 'none'; });
    var bintang = mode === 'bintang', t = bintang && !kerja ? Langit.kabar(Date.now()) : '';
    $('#kapan').hidden = !t; if ($('#kapan').dataset.t !== t) { $('#kapan').dataset.t = t; while ($('#kapan').childNodes.length > 1) $('#kapan').removeChild($('#kapan').lastChild); $('#kapan').appendChild(document.createTextNode(t)); } $('#zum').hidden = bintang;
    $('#ket').textContent = !K.kamera ? '' : bintang ? (!K.rana ? 'Kamera belum diperiksa' : K.rana.bisa ? 'Rana ' + Math.min(10, K.rana.rana) + ' detik' : 'Lewat kamera bawaan') : mode === 'malam' ? (tripod ? 'Rana paling panjang' : diam ? 'HP diam, rana dipanjangkan' : 'Sandarkan HP supaya lebih terang') : '8 foto digabung';
  }
  function bekerja(j) {
    var cepat = j === 'jepret' && mode === 'foto', penuh = !!j && !cepat; kerja = j; if (j === 'jepret') tutupGambar(); $('#kamera').classList.toggle('bekerja', penuh); $('#kamera').classList.toggle('cepat', cepat); $('#bAlbum').classList.toggle('tunggu', cepat); mengolah(false); $('#detik').textContent = ''; $('#pilihan').hidden = penuh; $('#status').hidden = !penuh;
    $('#bRana').disabled = j === 'jepret'; $('#bRana').setAttribute('aria-label', j ? 'Berhenti' : 'Ambil foto');
    if (j !== 'bintang' || !langsung.length) { $('#waktu').hidden = true; } if (!j) { langsung = []; kiniLangsung = null; dipilih = null; jalan = null; cincin(null); tutupGambar(); A.tampilkanKaca(true); } else cincin(0);
    segarkan();
  }
  /* Gambar baru dimuat dulu baru ditimpakan pelan, jadi tidak pernah berkedip hitam. */
  var urutGambar = 0, jamPudar = 0;
  function tampilGambar(url, mentah) {
    var n = new Image(), no = ++urutGambar; n.alt = ''; n.className = 'masuk' + (mentah ? ' mentah' : '');
    n.onload = function () { if (no !== urutGambar) return; var w = $('#lihat'), lama = $$('#lihat img'); lama.forEach(function (l) { l.id = ''; }); n.id = 'terakhir'; clearTimeout(jamPudar); w.classList.remove('terbang'); w.style.transform = ''; w.hidden = false; w.appendChild(n); setTimeout(function () { lama.forEach(function (l) { l.remove(); }); }, 480); };
    n.src = url;
  }
  function tutupGambar() { urutGambar++; clearTimeout(jamPudar); var w = $('#lihat'); w.hidden = true; w.classList.remove('terbang'); w.style.transform = ''; }
  /* Foto yang sudah jadi mengecil masuk ke kotak hasil, supaya jelas perginya ke mana. */
  function terbang() {
    var w = $('#lihat'); if (w.hidden) return; var a = w.getBoundingClientRect(), b = $('#bAlbum').getBoundingClientRect();
    w.classList.add('terbang'); w.style.transform = 'translate(' + (b.left - a.left) + 'px,' + (b.top - a.top) + 'px) scale(' + b.width / a.width + ',' + b.height / a.height + ')';
    setTimeout(muncul, 380); jamPudar = setTimeout(tutupGambar, 540);
  }
  function muncul() { var b = $('#bAlbum'); b.classList.remove('baru'); void b.offsetWidth; b.classList.add('baru'); }
  function kedip() { var k = $('#kedip'); k.classList.remove('ya'); void k.offsetWidth; k.classList.add('ya'); }

  /* Kemajuan berjalan terus di antara dua foto, sebab satu foto bisa makan 10 detik. */
  var jalan = null;
  function detikan() {
    if (!jalan) return; var t = (Date.now() - jalan.mulai) / 1000;
    if (jalan.bintang) { var d = Math.min(jalan.total, t); cincin(d / jalan.total); $('#sBesar').textContent = waktuPanjang(d) + ' dari ' + waktuPanjang(jalan.total); }
    else if (jalan.lama > 2.5) { var p = Math.max(jalan.ke / jalan.dari, Math.min((jalan.ke + 0.95) / jalan.dari, t / jalan.lama)); cincin(p); $('#detik').textContent = Math.max(1, Math.ceil(jalan.lama - t)); $('#sKecil').textContent = jalan.ke + ' dari ' + jalan.dari + ' foto'; }
  }
  setInterval(detikan, 250);
  function waktuPanjang(d) { d = Math.round(d); var m = Math.floor(d / 60), s = d % 60; return m ? m + ' mnt' + (s ? ' ' + s + ' dtk' : '') : s + ' dtk'; }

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
    if (kerja === 'bintang' || kerja === 'tumpuk') { A.berhenti(); jalan = null; status('Menghentikan', 'Menunggu foto terakhir selesai'); return; }
    if (kerja) return;
    if (!K.kamera) return A.izinKamera();
    if (mode !== 'bintang') { bekerja('jepret'); kedip(); status(tripod ? 'Jangan disentuh' : 'Tahan HP'); A.jepret(mode === 'malam', tripod); return; }
    mulaiBintang();
  };
  $('#bAlbum').onclick = function () { var l = jadi(); if (l.length) lihat(l[0], 'kamera'); else album(); };
  $('#bSemua').onclick = function () { album(); };
  $('#bGabung').onclick = $('#bGabung2').onclick = jelaskanGabung;

  function jelaskanGabung() {
    lembar([el('h2', '', 'Gabungkan foto dari galeri'), el('p', '', 'Pilih foto langit yang diambil berurutan dari tripod dengan arah yang sama, misalnya 20 sampai 60 foto mode Pro. MhyCam menyejajarkan bintangnya lalu menumpuk semuanya.'),
      deret([['Batal', tutupLembar], ['Pilih foto', function () { tutupLembar(); A.pilihGaleri(); }, 1]])]);
  }

  /* ---------- Perjalanan hasil dari menit ke menit ---------- */
  function label(d) { return d < 60 ? Math.round(d) + ' dtk' : String(Math.round(d / 6) / 10).replace('.', ',') + ' mnt'; }
  function deretWaktu(wadah, isi, aktif, aksi) {
    wadah.textContent = ''; isi.forEach(function (x) { var b = el('button', x[0] === aktif ? 'ya' : '', x[1]); b.onclick = function (e) { e.stopPropagation(); aksi(x[0]); }; wadah.appendChild(b); });
    wadah.hidden = isi.length < 2; var y = wadah.querySelector('.ya'); if (y) wadah.scrollLeft = y.offsetLeft - wadah.clientWidth / 2 + y.offsetWidth / 2;
  }
  function tampilLangsung() {
    var akhir = kiniLangsung, lama = langsung.filter(function (l) { return l.foto === dipilih; })[0]; if (!akhir) return;
    tampilGambar(dipilih === 0 ? '/sesi/' + akhir.sesi + '/terakhir.jpg?v=s' + akhir.foto : '/sesi/' + akhir.sesi + '/' + (lama || akhir).nama + '?v=' + (lama || akhir).foto, dipilih === 0);
    deretWaktu($('#waktu'), [[0, 'Satu foto']].concat(langsung.filter(function (l) { return l.foto !== akhir.foto; }).map(function (l) { return [l.foto, label(l.detik)]; }), [[-1, 'Sekarang']]), dipilih === null ? -1 : dipilih, function (n) { dipilih = n < 0 ? null : n; tampilLangsung(); });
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
  var BULAN = ['Januari', 'Februari', 'Maret', 'April', 'Mei', 'Juni', 'Juli', 'Agustus', 'September', 'Oktober', 'November', 'Desember'];
  function hari(w) { var t = new Date(w || Date.now()), k = new Date(), h = Math.round((new Date(k.getFullYear(), k.getMonth(), k.getDate()) - new Date(t.getFullYear(), t.getMonth(), t.getDate())) / 864e5); return h === 0 ? 'Hari ini' : h === 1 ? 'Kemarin' : t.getDate() + ' ' + BULAN[t.getMonth()] + (t.getFullYear() === k.getFullYear() ? '' : ' ' + t.getFullYear()); }
  function jam(w) { var t = new Date(w || Date.now()); return ('0' + t.getHours()).slice(-2) + '.' + ('0' + t.getMinutes()).slice(-2); }
  function jadi() { return daftar().filter(function (s) { return s.ada; }); }
  function sampul() { var s = jadi()[0], i = $('#iAlbum'); i.hidden = !s; if (s) i.src = gambar(s, 'kecil.jpg'); }
  function album() {
    var k = $('#kisi'), l = daftar(), akhir = ''; k.textContent = ''; $('#kosong').hidden = l.length > 0;
    l.forEach(function (s) {
      if (!s.ada && s.mentah < 2) return; var h = hari(s.waktu); if (h !== akhir) { akhir = h; k.appendChild(el('h2', '', h)); }
      var b = el('button'); b.setAttribute('aria-label', 'Foto ' + h + ' ' + jam(s.waktu)); if (s.ada || s.satu) { var i = el('img'); i.src = gambar(s, s.ada ? 'kecil.jpg' : 'terakhir.jpg'); i.alt = ''; b.appendChild(i); }
      if (!s.ada) b.appendChild(el('span', '', 'Belum ditumpuk')); b.onclick = function () { s.ada ? lihat(s, 'album') : tanyaTumpuk(s); }; k.appendChild(b);
    });
    layar('album');
  }
  function tanyaTumpuk(s) { lembar([el('h2', '', 'Foto ini belum ditumpuk'), el('p', '', 'Ada ' + s.mentah + ' foto yang siap digabung.'), deret([['Hapus', function () { A.hapus(s.sesi); tutupLembar(); album(); }], ['Tumpuk', function () { tutupLembar(); layar('kamera'); A.tumpuk(s.sesi); }, 1]])]); }

  var GESER = [['Terang', 0.4, 2], ['Bima Sakti', 0, 2], ['Warna', 0, 2], ['Polusi cahaya', 0, 1.5], ['Halus', 0, 2]];
  (function () {
    GESER.forEach(function (g, i) {
      var d = el('label', 'geser'), r = el('input'); r.setAttribute('aria-label', g[0]); r.type = 'range'; r.min = g[1]; r.max = g[2]; r.step = 0.05; r.id = 'g' + i;
      var t = el('button', i ? '' : 'ya', g[0]); t.onclick = function () { pilihGeser(i); }; $('#tab').appendChild(t); d.id = 'd' + i; if (!i) d.classList.add('ya');
      r.oninput = function () { aturan[i] = +r.value; pilihGeser(i); isi(r); clearTimeout(r.jam); r.jam = setTimeout(function () { A.coba(buka.sesi, JSON.stringify(aturan)); }, 120); }; d.appendChild(r); $('#sunting').appendChild(d);
    });
  })();
  function pilihGeser(i) { $$('#tab button').forEach(function (b, j) { b.classList.toggle('ya', i === j); }); $$('.geser').forEach(function (b, j) { b.classList.toggle('ya', i === j); }); }
  function isi(r) { r.style.setProperty('--p', (r.value - r.min) / (r.max - r.min) * 100 + '%'); }
  var deretan = [], ke = 0, dari = 'kamera';
  function lihat(s, asal) {
    if (asal) dari = asal; deretan = jadi(); ke = Math.max(0, deretan.map(function (x) { return x.sesi; }).indexOf(s.sesi)); if (!deretan.length) deretan = [s];
    $('#hasil').classList.remove('edit', 'polos'); layar('hasil'); pasang();
  }
  /* Keterangan foto yang sedang tampil, tombolnya, lalu foto di kiri dan kanannya. */
  function pasang() {
    var s = buka = deretan[ke]; aturan = (s.aturan || [1, 1, 1, 1, 1]).slice(); GESER.forEach(function (g, i) { var r = $('#g' + i); r.value = aturan[i]; isi(r); });
    $('#hJudul').textContent = hari(s.waktu); $('#hKet').textContent = jam(s.waktu) + ', ' + (s.jenis === 'bintang' ? (s.sejajar === false ? 'ditumpuk tanpa mengikuti bintang' : 'setara rana ' + lama((s.rana || 0) * s.dipakai)) : (s.jumlah || '') + ' foto digabung');
    $('#bEdit').hidden = !s.tumpukan; $('#bSimpan').disabled = false; Galeri.isi();
  }
  /* Penampil foto. Geser ke samping untuk foto lain, cubit atau ketuk dua kali untuk memperbesar, tarik ke bawah untuk menutup. */
  var Galeri = (function () {
    var rel = $('#rel'), L = [-1, 0, 1].map(function () { var d = el('div', 'lembaran'), i = el('img'); i.alt = ''; i.draggable = false; d.appendChild(i); rel.appendChild(d); return d; });
    var z = 1, x = 0, y = 0, jari = {}, mulai = null, arah = '', ketuk = 0, jamKetuk = 0, sibuk = false;
    function im(k) { return L[k].firstChild; }
    function muat(i, u) { if (i.dataset.u === u) return; i.dataset.u = u; i.dataset.penuh = ''; if (u) i.src = u; else i.removeAttribute('src'); }
    function letak(dx, luncur) { L.forEach(function (d, k) { d.classList.toggle('luncur', !!luncur); d.style.transform = 'translateX(' + ((k - 1) * (rel.clientWidth + 16) + dx) + 'px)'; }); }
    function isiSemua() { normal(); letak(0); [-1, 0, 1].forEach(function (d) { var s = deretan[ke + d], i = im(d + 1); i.hidden = !s; muat(i, s ? gambar(s, 'layar.jpg') : ''); }); im(1).alt = 'Hasil foto'; }
    function batas() { var i = im(1), W = rel.clientWidth, H = rel.clientHeight, k = i.naturalWidth ? Math.min(W / i.naturalWidth, H / i.naturalHeight) : 1, w = i.naturalWidth * k * z, h = i.naturalHeight * k * z, mx = Math.max(0, (w - W) / 2), my = Math.max(0, (h - H) / 2); x = Math.max(-mx, Math.min(mx, x)); y = Math.max(-my, Math.min(my, y)); }
    function terap(luncur) { var i = im(1); i.classList.toggle('luncur', !!luncur); i.style.transform = z === 1 && !x && !y ? '' : 'translate(' + x + 'px,' + y + 'px) scale(' + z + ')'; }
    function normal(luncur) { z = 1; x = y = 0; terap(luncur); }
    // Ukuran penuh baru dimuat saat diperbesar, supaya berpindah foto tetap ringan.
    function tajam() { var i = im(1), s = buka, u = i.dataset.u; if (z < 1.3 || i.dataset.penuh || $('#hasil').classList.contains('edit')) return; i.dataset.penuh = '1'; var n = new Image(); n.onload = function () { if (i.dataset.u === u && i === im(1) && !$('#hasil').classList.contains('edit')) i.src = n.src; }; n.src = gambar(s, 'hasil.jpg'); }
    function besar(px, py, baru, luncur) { var cx = px - rel.clientWidth / 2, cy = py - rel.clientHeight / 2; baru = Math.max(1, Math.min(8, baru)); x = cx - (cx - x) * baru / z; y = cy - (cy - y) * baru / z; z = baru; if (z < 1.02) { z = 1; x = y = 0; } batas(); terap(luncur); tajam(); }
    function pindah(d) {
      if (!deretan[ke + d]) return letak(0, true); sibuk = true; letak(-d * (rel.clientWidth + 16), true);
      setTimeout(function () { ke += d; if (d > 0) L.push(L.shift()); else L.unshift(L.pop()); L.forEach(function (q) { q.firstChild.style.transform = ''; }); sibuk = false; pasang(); }, 300);
    }
    function daftarJari() { return Object.keys(jari).map(function (k) { return jari[k]; }); }
    function awali() { var j = daftarJari(); mulai = j.length === 2 ? { dua: true, jarak: Math.hypot(j[0].x - j[1].x, j[0].y - j[1].y), z: z } : j.length === 1 ? { x: j[0].x, y: j[0].y, ax: x, ay: y, t: Date.now() } : null; }
    function di(e) { var q = rel.getBoundingClientRect(); return { x: e.clientX - q.left, y: e.clientY - q.top }; }
    rel.addEventListener('pointerdown', function (e) { if (sibuk) return; jari[e.pointerId] = di(e); try { rel.setPointerCapture(e.pointerId); } catch (x) { /* jari sudah diangkat */ } if (daftarJari().length === 1) arah = ''; else arah = 'cubit'; awali(); });
    rel.addEventListener('pointermove', function (e) {
      if (!jari[e.pointerId] || !mulai) return; jari[e.pointerId] = di(e); var j = daftarJari();
      if (mulai.dua && j.length === 2) { besar((j[0].x + j[1].x) / 2, (j[0].y + j[1].y) / 2, mulai.z * Math.hypot(j[0].x - j[1].x, j[0].y - j[1].y) / Math.max(20, mulai.jarak)); return; }
      if (mulai.dua) return; var dx = j[0].x - mulai.x, dy = j[0].y - mulai.y; if (!arah && Math.hypot(dx, dy) > 9) arah = z > 1 ? 'geser' : Math.abs(dx) > Math.abs(dy) ? 'samping' : 'bawah';
      if (arah === 'geser') { x = mulai.ax + dx; y = mulai.ay + dy; batas(); terap(); } else if (arah === 'samping' && !$('#hasil').classList.contains('edit')) letak(deretan[ke + (dx < 0 ? 1 : -1)] ? dx : dx * 0.3);
    });
    function lepas(e) {
      if (!jari[e.pointerId]) return; var p = jari[e.pointerId], m = mulai; delete jari[e.pointerId]; if (daftarJari().length) { awali(); return; } mulai = null; if (!m || m.dua || e.type === 'pointercancel') { if (arah === 'samping') letak(0, true); return; }
      var dx = p.x - m.x, dy = p.y - m.y, cepat = Math.abs(dx) / Math.max(1, Date.now() - m.t) > 0.45, edit = $('#hasil').classList.contains('edit');
      if (arah === 'samping') { if (!edit && (Math.abs(dx) > rel.clientWidth * 0.3 || cepat && Math.abs(dx) > 24)) pindah(dx < 0 ? 1 : -1); else letak(0, true); return; }
      if (arah === 'bawah') { if (!edit && dy > 90) window.kembali(); return; } if (arah) return;
      if (Date.now() - ketuk < 280) { clearTimeout(jamKetuk); ketuk = 0; besar(p.x, p.y, z > 1 ? 1 : 2.6, true); return; }
      ketuk = Date.now(); jamKetuk = setTimeout(function () { if (!edit) $('#hasil').classList.toggle('polos'); }, 285);
    }
    rel.addEventListener('pointerup', lepas); rel.addEventListener('pointercancel', lepas);
    window.addEventListener('resize', function () { letak(0); });
    return { isi: isiSemua, ganti: function (u) { var i = im(1); i.dataset.penuh = ''; i.src = u; i.dataset.u = u; }, kini: function () { return im(1); }, tata: function () { normal(); letak(0); }, pindah: pindah, skala: function () { return z; } };
  })();
  window.galeri = Galeri;
  function edit(v) { $('#hasil').classList.toggle('edit', v); $('#hasil').classList.remove('polos'); Galeri.tata(); }
  function batalEdit() { edit(false); pasang(); }
  function rana(d) { return d >= 0.3 ? String(Math.round(d * 10) / 10).replace('.', ',') + ' detik' : '1/' + Math.round(1 / d) + ' detik'; }
  function lama(d) { return !d ? 'panjang' : d < 90 ? Math.round(d) + ' detik' : (Math.round(d / 6) / 10 + ' menit').replace('.', ','); }
  $('#bBagi').onclick = function () { A.bagikan(buka.sesi); };
  $('#bEdit').onclick = function () { edit(true); };
  $('#bBatal').onclick = batalEdit;
  $('#bSimpan').onclick = function () { this.disabled = true; roti('Menyimpan ukuran penuh'); A.simpan(buka.sesi, JSON.stringify(aturan), false); };
  $('#bTiff').onclick = function () { roti('Menyiapkan TIFF 16 bit'); A.simpan(buka.sesi, JSON.stringify(aturan), true); };
  $('#bHapus').onclick = function () { lembar([el('h2', '', 'Hapus foto ini dari MhyCam'), el('p', '', 'Foto yang sudah masuk galeri tidak ikut terhapus.'), deret([['Batal', tutupLembar], ['Hapus', function () { A.hapus(buka.sesi); tutupLembar(); sampul(); var l = jadi(); if (l.length) lihat(l[Math.min(ke, l.length - 1)]); else { buka = null; layar('kamera'); } }, 1]])]); };

  /* ---------- Setelan ---------- */
  $('#bSetelan').onclick = function () { if (!kerja) setelan(); };
  function setelan() {
    K = baca(A.keadaan(), K); var s = $('#isiSetelan'); s.textContent = ''; function tambah(j, p, d) { var k = el('div', 'kartu'); k.appendChild(el('h2', '', j)); k.appendChild(el('p', '', p)); if (d) k.appendChild(deret(d)); s.appendChild(k); }
    var r = K.rana;
    tambah('Rana panjang', !r ? 'Belum diperiksa. Pemeriksaan ini menentukan cara MhyCam memotret Bima Sakti di HP ini.' : r.bisa ? 'Berhasil. Rana sampai ' + r.rana + ' detik lewat kamera ' + r.id + ', cara ' + (r.cara + 1) + '.' : 'Kamera HP ini menolak rana panjang dari aplikasi lain, jadi Mode Bintang memakai kamera bawaan.',
      r ? [['Periksa lagi', function () { tanyaUji(false); }], ['Bagikan laporan', function () { A.bagikanLaporan(); }]] : [['Periksa', function () { tanyaUji(false); }, 1]]);
    tambah('Privasi', 'MhyCam tidak punya izin internet. Foto hanya ada di HP ini.'); tambah('Versi', K.versi ? K.versi + ' untuk ' + K.hp : '');
    layar('setelan');
  }

  $$('[data-kembali]').forEach(function (b) { b.onclick = function () { window.kembali(); }; });
  window.kembali = function () {
    if (!$('#lembar').hidden) { if ($('#majuUji')) A.berhenti(); else tutupLembar(); return true; }
    var l = kini(); if (l === 'hasil') { if ($('#hasil').classList.contains('edit')) { batalEdit(); return true; } buka = null; if (dari === 'album') album(); else { layar('kamera'); sampul(); } return true; }
    if (l !== 'kamera') { layar('kamera'); sampul(); return true; }
    if (kerja) { roti('Tekan tombol berhenti untuk mengakhiri'); return true; } return false;
  };

  /* ---------- Kabar dari kamera dan mesin ---------- */
  var jamKilas = 0;
  var H = {
    siap: function () { K.kamera = true; $('#izin').hidden = true; },
    galat: function (o) { roti(o.teks); if (kerja === 'jepret') bekerja(null); $('#bSimpan').disabled = false; },
    pesan: function (o) { roti(o.teks); if (kerja === 'jepret' && !maju) bekerja(null); },
    saran: function (o) { saran = o.teks; },
    diam: function (o) { diam = !!o.ya; if (!kerja) segarkan(); },
    jepret: function (o) { status(o.diam || tripod ? 'Jangan disentuh' : 'Tahan HP', o.jumlah + ' foto'); jalan = { mulai: Date.now(), lama: (o.lama || 0) / 1000, ke: 0, dari: o.jumlah }; },
    foto: function (o) {
      if (kerja === 'jepret') { if (jalan) jalan.ke = o.ke; if (!jalan || jalan.lama <= 2.5) { cincin(o.ke / o.dari); $('#sKecil').textContent = o.ke + ' dari ' + o.dari + ' foto'; } if (o.gambar) tampilGambar('/kini/kini.jpg?v=' + Date.now(), false); return; }
      if (kerja !== 'bintang') return;
      $('#sKecil').textContent = o.ke + ' dari ' + o.dari + ' foto' + (o.sisa > 50 ? ', sisa sekitar ' + Math.max(1, Math.round(o.sisa / 60)) + ' menit' : o.sisa > 0 ? ', sebentar lagi' : ', selesai memotret');
      if (!kiniLangsung) tampilGambar('/sesi/' + o.sesi + '/terakhir.jpg?v=' + o.ke, true);
    },
    langsung: function (o) { if (kerja !== 'bintang') return; kiniLangsung = o; if (o.simpan !== false) langsung.push(o); tampilLangsung(); },
    olah: function (o) { jalan = null; if (kerja === 'jepret' && mode === 'foto') return; mengolah(true); status('Mengolah', o.teks); },
    tunda: function (o) { status(String(o.sisa), 'Lepaskan HP sekarang'); A.getar(o.sisa === 1 ? 60 : 12); },
    atur: function (o) { status(o.teks, 'HP jangan disentuh'); },
    mulaiBintang: function (o) { cincin(0); jalan = { bintang: true, mulai: Date.now(), total: o.total || o.jumlah * o.rana }; status('0 dtk dari ' + waktuPanjang(jalan.total), 'Rana ' + rana(o.rana) + ', ISO ' + o.iso + '. Foto pertama sekitar ' + Math.max(1, o.awal || 1) + ' detik lagi'); },
    batal: function () { roti('Dibatalkan'); }, selesaiBintang: function () { if (kerja === 'bintang') bekerja(null); },
    mulaiTumpuk: function (o) { tutupLembar(); layar('kamera'); bekerja('tumpuk'); jalan = null; status('Menumpuk', 'Menyiapkan'); if (!kiniLangsung) tampilGambar('/sesi/' + o.sesi + '/terakhir.jpg?v=t', true); },
    kemajuan: function (o) { if (kerja !== 'tumpuk') return; cincin(o.persen / 100); status(o.persen + ' persen', o.teks); },
    gagalTumpuk: function (o) { bekerja(null); roti(o.teks); },
    hasil: function (o) { var b = kerja === 'tumpuk'; if (saran) { roti(saran); saran = ''; } bekerja(null); sampul(); A.getar(30); if (!b && o.jenis === 'malam' && kini() === 'kamera') { tampilGambar(gambar(o, 'layar.jpg'), false); clearTimeout(jamKilas); jamKilas = setTimeout(function () { if (!kerja) terbang(); }, 1300); } else if (!b) muncul(); if (b) { lihat(o, 'kamera'); if (o.sejajar === false) roti('Bintang tidak cukup terlihat, jadi fotonya ditumpuk tanpa mengikuti bintang'); } },
    selesaiOlah: function () { if (kerja === 'jepret' || kerja === 'tumpuk') bekerja(null); $('#bSimpan').disabled = false; },
    coba: function (o) { if (buka && buka.sesi === o.sesi) Galeri.ganti('/sesi/' + o.sesi + '/coba.jpg?v=' + o.no); },
    tersimpan: function (o) { roti('Tersimpan di galeri, folder MhyCam'); sampul(); if (buka && buka.sesi === o.sesi && kini() === 'hasil') { deretan[ke] = o; edit(false); pasang(); } },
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
