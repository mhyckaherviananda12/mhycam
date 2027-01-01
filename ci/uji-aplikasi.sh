# Uji kamera dan penumpukan di emulator. Kameranya kamera tiruan emulator, jadi yang diuji adalah alurnya.
kabar_ada() { echo "window.catatan.some(function(x){return x[0]==='$1'})"; }
terakhir() { js "JSON.stringify((window.catatan.filter(function(x){return x[0]==='$1'}).pop()||[])[1]||null)"; }
kosongkan() { js "window.catatan.length=0;'ok'" >/dev/null; }

tunggu_js "$(kabar_ada siap)" 30 && lulus "kamera menyala ($(terakhir siap))" || gagal "kamera menyala ($(js 'JSON.stringify(window.catatan)'))"
sleep 2
layar 10_pratinjau
catat "Tingkat kamera emulator $(adb shell dumpsys media.camera | grep -m1 -A1 'android.info.supportedHardwareLevel' | tr -d '\r' | tr '\n' ' ')"

for m in foto malam; do
  kosongkan
  js "document.querySelector('[data-mode=$m]').click();document.querySelector('#bRana').click();'ok'" >/dev/null
  sleep 1; layar 11_${m}_memotret
  tunggu_js "$(kabar_ada hasil)" 90 && lulus "mode $m menghasilkan foto ($(terakhir hasil))" || gagal "mode $m menghasilkan foto ($(js 'JSON.stringify(window.catatan)'))"
  sleep 1
done
periksa "mode malam menampilkan gambar sementara" "window.catatan.filter(function(x){return x[0]==='foto'&&x[1].gambar}).length" "^[1-9]"
layar 12_sesudah_malam
n=$(adb shell content query --uri content://media/external/images/media --projection _display_name:relative_path | grep -c "MhyCam")
[ "$n" -ge 2 ] && lulus "foto masuk galeri ($n)" || gagal "foto masuk galeri ($n)"

# Pemeriksaan rana
kosongkan
js "document.querySelector('[data-mode=bintang]').click();document.querySelector('#bRana').click();'ok'" >/dev/null
sleep 1; layar 20_periksa
js "[].slice.call(document.querySelectorAll('#isiLembar button')).filter(function(b){return b.textContent==='Periksa'})[0].click();'ok'" >/dev/null
sleep 6; layar 21_memeriksa
tunggu_js "$(kabar_ada ujiSelesai)" 420 && lulus "pemeriksaan rana selesai" || gagal "pemeriksaan rana selesai"
js "(JSON.parse(Android.keadaan()).rana||{}).laporan||'kosong'" > "$OUT/laporan-rana.txt"
catat "$(grep HASIL "$OUT/laporan-rana.txt")"
layar 22_hasil_periksa
js "window.kembali();'ok'" >/dev/null
sleep 3

# Kamera emulator hanya sanggup rana 0,3 detik, jadi alur Mode Bintang diuji dengan rana pendek
ID=$(grep -oE "^Kamera [0-9]+ belakang|nKamera [0-9]+ belakang" "$OUT/laporan-rana.txt" | grep -oE "[0-9]+" | head -1)
printf '<?xml version="1.0" encoding="utf-8" standalone="yes" ?>\n<map><string name="rana">{&quot;v&quot;:2,&quot;bisa&quot;:true,&quot;id&quot;:&quot;%s&quot;,&quot;cara&quot;:0,&quot;rana&quot;:0.25,&quot;iso&quot;:1600}</string></map>\n' "$ID" > /tmp/setelan.xml
adb push /tmp/setelan.xml /data/local/tmp/setelan.xml >/dev/null; adb shell chmod 666 /data/local/tmp/setelan.xml
adb shell am force-stop $PKG
adb shell "cat /data/local/tmp/setelan.xml | run-as $PKG sh -c 'cat > shared_prefs/setelan.xml'"
adb shell am start -n $PKG/.MainActivity >/dev/null; sleep 6; sambung_devtools >/dev/null 2>&1
tunggu_js "$(kabar_ada siap)" 30
js "document.querySelector('[data-mode=bintang]').click();document.querySelector('#rMenit [data-m=\"2\"]').click();document.querySelector('#bRana').click();'ok'" >/dev/null; sleep 1; layar 23_mulai
js "[].slice.call(document.querySelectorAll('#isiLembar button')).filter(function(b){return b.textContent==='Mulai'})[0].click();'ok'" >/dev/null
sleep 2; layar 23_tunda
tunggu_js "window.catatan.filter(function(x){return x[0]==='foto'}).length>=6" 90 && lulus "foto bintang masuk ($(terakhir mulaiBintang) $(terakhir foto))" || gagal "foto bintang masuk ($(js 'JSON.stringify(window.catatan)'))"
tunggu_js "$(kabar_ada langsung)" 60 && lulus "hasil sementara muncul selagi memotret ($(terakhir langsung))" || gagal "hasil sementara muncul selagi memotret"
sleep 2
layar 24_bintang_memotret
js "document.querySelector('#bRana').click();'ok'" >/dev/null
tunggu_js "$(kabar_ada hasil)" 150 && lulus "dihentikan lalu ditumpuk ($(terakhir hasil))" || gagal "dihentikan lalu ditumpuk ($(js 'JSON.stringify(window.catatan)'))"
sleep 1; layar 25_bintang_hasil
sisa=$(adb shell "run-as $PKG sh -c 'ls files/sesi/*/'" | tr -d '\r' | grep -cE 'langsung|sekarang|terakhir')
[ "$sisa" = 0 ] && lulus "gambar sementara dibuang sesudah hasilnya jadi" || gagal "gambar sementara dibuang sesudah hasilnya jadi ($sisa)"
js "window.kembali();window.kembali();'ok'" >/dev/null
tunggu_js "window.catatan.slice(-6).some(function(x){return x[0]==='siap'})" 20 && lulus "kamera menyala lagi sesudah menumpuk" || gagal "kamera menyala lagi sesudah menumpuk ($(js 'JSON.stringify(window.catatan.slice(-6))'))"

# Foto langit tiruan dengan bintang sungguhan bergerak
S=20270101_010101
adb shell rm -rf /data/local/tmp/foto; adb push /tmp/foto /data/local/tmp/foto >/dev/null; adb shell chmod -R 777 /data/local/tmp/foto
adb shell "run-as $PKG mkdir -p files/sesi/$S"
for f in $(ls /tmp/foto); do adb shell "cat /data/local/tmp/foto/$f | run-as $PKG sh -c 'cat > files/sesi/$S/$f'"; done
catat "isi sesi $(adb shell "run-as $PKG ls files/sesi/$S | wc -l" | tr -d '\r') berkas"
kosongkan
js "Android.tumpuk('$S');'ok'" >/dev/null
sleep 6; layar 30_menumpuk
tunggu_js "$(kabar_ada hasil)||$(kabar_ada gagalTumpuk)" 240
h=$(terakhir hasil)
echo "$h" | grep -q '"dipakai":14' && echo "$h" | grep -q '"sejajar":true' && lulus "14 foto langit disejajarkan dan ditumpuk ($h)" || gagal "14 foto langit disejajarkan dan ditumpuk ($h $(terakhir gagalTumpuk))"
echo "$h" | grep -q '"lebar":2016,"tinggi":1512' && lulus "hasil tegak sesuai tanda arah" || gagal "hasil tegak sesuai tanda arah"
sleep 2; layar 31_bintang_hasil
adb exec-out run-as $PKG cat files/sesi/$S/hasil.jpg > "$OUT/bintang.jpg"
js "document.querySelector('#bEdit').click();'ok'" >/dev/null
js "(function(){var r=document.querySelector('#g1');r.value=1.6;r.dispatchEvent(new Event('input'));return 'ok'})()" >/dev/null
tunggu_js "$(kabar_ada coba)" 40 && lulus "geseran mengubah pratinjau" || gagal "geseran mengubah pratinjau"
sleep 1; layar 32_digeser
js "document.querySelector('#bSimpan').click();'ok'" >/dev/null
tunggu_js "$(kabar_ada tersimpan)" 60 && lulus "simpan ukuran penuh" || gagal "simpan ukuran penuh"
sleep 1; layar 32b_tersimpan
kosongkan; js "document.querySelector('#bEdit').click();document.querySelector('#bTiff').click();'ok'" >/dev/null
tunggu_js "$(kabar_ada pesan)" 60 && lulus "TIFF tersimpan ($(terakhir pesan))" || gagal "TIFF tersimpan ($(terakhir galat))"
js "window.kembali();document.querySelector('#bSemua').click();'ok'" >/dev/null; sleep 2; layar 33_album
js "window.kembali();'ok'" >/dev/null

# Memotret dengan kamera bawaan emulator lalu kembali
adb shell pm grant $PKG android.permission.READ_MEDIA_IMAGES
for p in READ_MEDIA_IMAGES READ_MEDIA_VIDEO READ_EXTERNAL_STORAGE WRITE_EXTERNAL_STORAGE CAMERA ACCESS_FINE_LOCATION ACCESS_COARSE_LOCATION RECORD_AUDIO; do adb shell pm grant com.android.camera2 android.permission.$p >/dev/null 2>&1; done
adb shell am start -a android.media.action.STILL_IMAGE_CAMERA -p com.android.camera2 >/dev/null 2>&1
sleep 8
for t in "^(NEXT|Next)$" "No thanks|Deny|DENY" "^(NEXT|Next|OK|Got it|Done)$"; do python3 ci/ui.py has "$t" >/dev/null 2>&1 && python3 ci/ui.py tap "$t"; sleep 2; done
layar 40_kamera_bawaan
python3 ci/ui.py texts > "$OUT/kamera-bawaan.txt" 2>&1
adb shell am start -n $PKG/.MainActivity >/dev/null; sleep 4
sambung_devtools >/dev/null 2>&1
kosongkan
js "document.querySelector('[data-mode=bintang]').click();Android.kameraBawaan(-1);'ok'" >/dev/null
sleep 7; layar 41_kamera_bawaan
for i in 1 2 3; do python3 ci/ui.py tap "Shutter"; sleep 4; done
layar 42_sesudah_memotret
adb shell am start -n $PKG/.MainActivity >/dev/null; sleep 4
sambung_devtools >/dev/null 2>&1
tunggu_js "$(kabar_ada bawaan)" 15 && lulus "foto baru dari kamera bawaan ditemukan ($(terakhir bawaan))" || gagal "foto baru dari kamera bawaan ditemukan ($(js 'JSON.stringify(window.catatan)'))"
layar 42_tawaran
js "[].slice.call(document.querySelectorAll('#isiLembar button')).filter(function(b){return b.textContent==='Tumpuk'})[0].click();'ok'" >/dev/null
tunggu_js "$(kabar_ada hasil)||$(kabar_ada gagalTumpuk)||$(kabar_ada galat)" 120
h=$(terakhir hasil)
echo "$h" | grep -q '"jumlah":3' && lulus "tiga foto kamera bawaan ditumpuk ($h)" || gagal "tiga foto kamera bawaan ditumpuk ($(js 'JSON.stringify(window.catatan)'))"
layar 43_hasil_bawaan
{ adb shell content query --uri content://media/external/images/media --projection _id:_display_name:relative_path:is_pending; adb shell ls -la /sdcard/DCIM /sdcard/DCIM/Camera; adb shell dumpsys package $PKG | grep -A25 "runtime permissions"; adb logcat -d | grep -iE "CAM_|camera2" | tail -80; } > "$OUT/galeri.txt" 2>&1
js "window.kembali();window.kembali();document.querySelector('#bSetelan').click();'ok'" >/dev/null; sleep 1; layar 50_setelan
js "window.kembali();document.querySelector('#bMerah').click();'ok'" >/dev/null; sleep 1; layar 51_merah
js "document.querySelector('#bMerah').click();'ok'" >/dev/null
adb shell dumpsys package $PKG | grep -q "android.permission.INTERNET" && gagal "tanpa izin internet" || lulus "tanpa izin internet"
adb shell dumpsys package $PKG | grep -qiE "BIND_ACCESSIBILITY|READ_SMS|RECEIVE_SMS|NOTIFICATION_LISTENER" && gagal "tanpa izin yang diblokir Play Protect" || lulus "tanpa izin yang diblokir Play Protect"
