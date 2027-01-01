// Menghitung kapan inti Bima Sakti terlihat. Ketelitian sekitar setengah derajat, cukup untuk merencanakan foto.
(function (g) {
  var R = Math.PI / 180, LINTANG = -7.8, BUJUR = 110.37; // Yogyakarta
  function hari(t) { return t / 86400000 + 2440587.5 - 2451545; }
  function tinggi(ra, dek, d) {
    var gst = (280.46061837 + 360.98564736629 * d) % 360, ha = (gst + BUJUR - ra) * R;
    return Math.asin(Math.sin(LINTANG * R) * Math.sin(dek * R) + Math.cos(LINTANG * R) * Math.cos(dek * R) * Math.cos(ha)) / R;
  }
  function keKhatulistiwa(l, b) {
    var e = 23.4393 * R; l *= R; b *= R;
    return [Math.atan2(Math.sin(l) * Math.cos(e) - Math.tan(b) * Math.sin(e), Math.cos(l)) / R, Math.asin(Math.sin(b) * Math.cos(e) + Math.cos(b) * Math.sin(e) * Math.sin(l)) / R];
  }
  function bujurMatahari(d) { var m = (357.529 + 0.98560028 * d) * R; return 280.459 + 0.98564736 * d + 1.915 * Math.sin(m) + 0.02 * Math.sin(2 * m); }
  function matahari(d) { var q = keKhatulistiwa(bujurMatahari(d), 0); return tinggi(q[0], q[1], d); }
  function bulan(d) {
    var l = 218.316 + 13.176396 * d, m = (134.963 + 13.064993 * d) * R, f = (93.272 + 13.22935 * d) * R, e = (297.850 + 12.190749 * d) * R, ms = (357.529 + 0.98560028 * d) * R;
    var b = l + 6.289 * Math.sin(m) + 1.274 * Math.sin(2 * e - m) + 0.658 * Math.sin(2 * e) - 0.186 * Math.sin(ms), q = keKhatulistiwa(b, 5.128 * Math.sin(f));
    return { tinggi: tinggi(q[0], q[1], d), terang: (1 - Math.cos((b - bujurMatahari(d)) * R)) / 2 };
  }
  // Satu malam dihitung dari jam 18 sampai jam 6 WIB. Inti di asensio rekta 266,4 dan deklinasi minus 29.
  function malam(awal) {
    var o = { mulai: 0, akhir: 0, gelap: 0 };
    for (var t = awal; t <= awal + 12 * 3600e3; t += 600e3) {
      var d = hari(t); if (matahari(d) > -15 || tinggi(266.4, -29, d) < 12) continue;
      if (!o.mulai) o.mulai = t; o.akhir = t; var b = bulan(d); if (b.tinggi < 0 || b.terang < 0.15) o.gelap += 10;
    }
    o.lama = o.mulai ? (o.akhir - o.mulai) / 60000 : 0; return o;
  }
  function jam18(t) { var h = new Date(t + 7 * 3600e3); var s = Date.UTC(h.getUTCFullYear(), h.getUTCMonth(), h.getUTCDate(), 11); return h.getUTCHours() < 6 ? s - 86400e3 : s; }
  var BULAN = 'Januari Februari Maret April Mei Juni Juli Agustus September Oktober November Desember'.split(' ');
  function jam(t) { var d = new Date(t + 7 * 3600e3); return ('0' + d.getUTCHours()).slice(-2) + '.' + ('0' + d.getUTCMinutes()).slice(-2); }
  function tanggal(t) { var d = new Date(t + 7 * 3600e3); return d.getUTCDate() + ' ' + BULAN[d.getUTCMonth()]; }
  g.Langit = {
    malam: malam, jam18: jam18, bulan: function (t) { return bulan(hari(t)); },
    kabar: function (kini) {
      var a = jam18(kini), m = malam(a);
      if (m.lama >= 40 && kini < m.akhir) return 'Inti Bima Sakti terlihat malam ini pukul ' + jam(m.mulai) + ' sampai ' + jam(m.akhir) + ' di Yogyakarta' + (m.gelap < m.lama / 2 ? ', tapi cahaya bulan mengganggu.' : '.');
      for (var i = 1; i < 200; i++) { m = malam(a + i * 86400e3); if (m.lama >= 40 && m.gelap >= 40) return 'Malam ini inti Bima Sakti tidak terlihat dari Yogyakarta. Paling dekat tanggal ' + tanggal(m.mulai) + ' mulai pukul ' + jam(m.mulai) + '. Bintang lain tetap bisa difoto.'; }
      return '';
    }
  };
})(window);
