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

if [ "$(js "!!(JSON.parse(Android.keadaan()).rana||{}).bisa")" = "true" ]; then
  kosongkan
  js "document.querySelector('#bRana').click();'ok'" >/dev/null; sleep 1
  js "[].slice.call(document.querySelectorAll('#isiLembar button')).pop().click();'ok'" >/dev/null
  tunggu_js "$(kabar_ada foto)" 90 && lulus "foto bintang pertama masuk ($(terakhir mulaiBintang))" || gagal "foto bintang pertama masuk ($(js 'JSON.stringify(window.catatan)'))"
  sleep 1; layar 23_bintang_memotret
  tunggu_js "window.catatan.filter(function(x){return x[0]==='foto'}).length>=3" 90
  js "document.querySelector('#bRana').click();'ok'" >/dev/null
  tunggu_js "$(kabar_ada hasil)" 150 && lulus "dihentikan lalu ditumpuk ($(terakhir hasil))" || gagal "dihentikan lalu ditumpuk ($(js 'JSON.stringify(window.catatan)'))"
  sleep 1; layar 24_bintang_hasil
  js "window.kembali();window.kembali();'ok'" >/dev/null
  sleep 2
else catat "Mode bintang langsung dilewati, kamera emulator tidak menahan rana panjang"; fi

# Foto langit tiruan dengan bintang sungguhan bergerak
S=20270101_010101
adb shell rm -rf /data/local/tmp/foto; adb push /tmp/foto /data/local/tmp/foto >/dev/null; adb shell chmod -R 777 /data/local/tmp/foto
adb shell "run-as $PKG mkdir -p files/sesi/$S"
for f in $(ls /tmp/foto); do adb shell "cat /data/local/tmp/foto/$f | run-as $PKG sh -c 'cat > files/sesi/$S/$f'"; done
adb shell "run-as $PKG sh -c 'echo {\\\"jenis\\\":\\\"bintang\\\",\\\"rana\\\":10,\\\"waktu\\\":1798800000000} > files/sesi/$S/info.json'"
catat "isi sesi $(adb shell "run-as $PKG ls files/sesi/$S | wc -l" | tr -d '\r') berkas"
kosongkan
js "Android.tumpuk('$S');'ok'" >/dev/null
sleep 6; layar 30_menumpuk
tunggu_js "$(kabar_ada hasil)||$(kabar_ada gagalTumpuk)" 240
h=$(terakhir hasil)
echo "$h" | grep -q '"dipakai":14' && echo "$h" | grep -q '"sejajar":true' && lulus "14 foto langit disejajarkan dan ditumpuk ($h)" || gagal "14 foto langit disejajarkan dan ditumpuk ($h $(terakhir gagalTumpuk))"
echo "$h" | grep -q '"lebar":1512,"tinggi":2016' && lulus "hasil tegak sesuai tanda arah" || gagal "hasil tegak sesuai tanda arah"
sleep 2; layar 31_bintang_hasil
adb exec-out run-as $PKG cat files/sesi/$S/hasil.jpg > "$OUT/bintang.jpg"
js "(function(){var r=document.querySelector('#g1');r.value=1.6;r.dispatchEvent(new Event('input'));return 'ok'})()" >/dev/null
tunggu_js "$(kabar_ada coba)" 40 && lulus "geseran mengubah pratinjau" || gagal "geseran mengubah pratinjau"
sleep 1; layar 32_digeser
js "document.querySelector('#bSimpan').click();'ok'" >/dev/null
tunggu_js "$(kabar_ada tersimpan)" 60 && lulus "simpan ukuran penuh" || gagal "simpan ukuran penuh"
kosongkan; js "document.querySelector('#bTiff').click();'ok'" >/dev/null
tunggu_js "$(kabar_ada pesan)" 60 && lulus "TIFF tersimpan ($(terakhir pesan))" || gagal "TIFF tersimpan ($(terakhir galat))"
js "window.kembali();'ok'" >/dev/null; sleep 1; layar 33_album
js "window.kembali();'ok'" >/dev/null

# Tekan otomatis, memakai kamera bawaan emulator
adb shell pm grant $PKG android.permission.READ_MEDIA_IMAGES
for p in CAMERA ACCESS_FINE_LOCATION ACCESS_COARSE_LOCATION RECORD_AUDIO; do adb shell pm grant com.android.camera2 android.permission.$p >/dev/null 2>&1; done
adb shell am start -a android.media.action.STILL_IMAGE_CAMERA -p com.android.camera2 >/dev/null 2>&1
sleep 8
for t in "^(NEXT|Next)$" "No thanks|Deny|DENY" "^(NEXT|Next|OK|Got it|Done)$"; do python3 ci/ui.py has "$t" >/dev/null 2>&1 && python3 ci/ui.py tap "$t"; sleep 2; done
layar 40_kamera_bawaan
python3 ci/ui.py texts > "$OUT/kamera-bawaan.txt" 2>&1
adb shell am start -n $PKG/.MainActivity >/dev/null; sleep 4
adb shell settings put secure enabled_accessibility_services $PKG/$PKG.LayananTekan
adb shell settings put secure accessibility_enabled 1
sleep 4
sambung_devtools >/dev/null 2>&1
periksa "layanan tekan otomatis menyala" "JSON.parse(Android.keadaan()).layanan" "true"
kosongkan
periksa "kamera bawaan dipanggil" "Android.kameraBawaan(3,2,-1)" "true"
sleep 6; layar 41_papan
xy=$(adb logcat -d -s MhyCam | grep -o "papan siap [0-9]* [0-9]*" | tail -1 | awk '{print $3, $4}')
catat "tombol mulai di $xy"
[ -n "$xy" ] && adb shell input tap $xy
sleep 9; layar 42_menekan
for i in $(seq 1 60); do di_depan && break; sleep 2; done
di_depan && lulus "kembali ke MhyCam sesudah memotret" || gagal "kembali ke MhyCam sesudah memotret"
sambung_devtools >/dev/null 2>&1
tunggu_js "$(kabar_ada hasil)||$(kabar_ada gagalTumpuk)||$(kabar_ada galat)" 120
h=$(terakhir hasil)
echo "$h" | grep -q '"jumlah":3' && lulus "tiga foto kamera bawaan ditumpuk ($h)" || gagal "tiga foto kamera bawaan ditumpuk ($(js 'JSON.stringify(window.catatan)'))"
layar 43_hasil_bawaan
adb shell settings put secure enabled_accessibility_services '""'
js "window.kembali();window.kembali();document.querySelector('#bSetelan').click();'ok'" >/dev/null; sleep 1; layar 50_setelan
js "window.kembali();document.querySelector('#bMerah').click();'ok'" >/dev/null; sleep 1; layar 51_merah
js "document.querySelector('#bMerah').click();'ok'" >/dev/null
adb shell dumpsys package $PKG | grep -q "android.permission.INTERNET" && gagal "tanpa izin internet" || lulus "tanpa izin internet"
