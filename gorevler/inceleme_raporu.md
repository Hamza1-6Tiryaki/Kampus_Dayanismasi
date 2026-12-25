# Hata Avı İnceleme Raporu (`INCELEME.md`)

**İnceleme türü:** Yalnızca statik kod ve tasarım analizi incelemesi (derleme ve test çalıştırılmadı; kaynak kodlarda hiçbir değişiklik yapılmadı).  
**Referans belgeler:** `gorevler/ortak_kurallar.md`, `gorevler/g5_inceleme.md`, `sistem_analizi_v2.md` (özellikle 2.1.1.6 iş kuralları ve 3.2–3.6 bölümleri).  
**İncelenen dosyalar:**
- `src/uygulama/dayanisma_motoru.cpp`
- `src/uygulama/kontrol_birimi.cpp`
- `src/yapay_zeka/adaylar.cpp`, `src/yapay_zeka/uyum_agi.cpp`, `src/yapay_zeka/yeniden_egitim.cpp`, `src/yapay_zeka/baslangic_model.cpp`
- `src/simulator/davranis.cpp`
- `src/kda_s/sistolik.cpp`
- `src/kalicilik/kalicilik_v2.cpp`
- `test/test_motor.cpp`
- `test/olcum_yz.cpp`

---

## Özet Tablo

| Kod | Önem | Kategori | Konum | Kısa Açıklama |
|---|---|---|---|---|
| B-01 | kritik | Bellek/taşma, Kaydet-yükle | `src/kalicilik/kalicilik_v2.cpp:555-580`, `src/uygulama/dayanisma_motoru.cpp:278-279, 571-589` | Sürüm 1 dosyasında `kaynakId == 0` bulunan talep `oner(r, 0)` içinde sonsuz özyineleme ile yığın taşmasına yol açar |
| B-02 | kritik | Kaydet-yükle, Kod-analiz (T-21) | `src/uygulama/dayanisma_motoru.cpp:549-558, 578-582`, `src/kalicilik/kalicilik_v2.cpp:562-575` | Sürüm 1 dosyasında `ODUNC_VERILDI` (`durum == 1`) talebi varsa `anlikYukle` tüm dosyayı reddeder |
| B-03 | yuksek | İş kuralı (9), Geri alma | `src/uygulama/dayanisma_motoru.cpp:271-285, 441`, `src/uygulama/kontrol_birimi.cpp:314-340` | `ONERILDI` durumundaki en öncelikli talep `oner(r, 0)` ve `ESLESTIR` tarafından atlanır; geri alma sonrası kuyruktan düşer |
| B-04 | yuksek | İş kuralları (3, 4, 5) | `src/uygulama/dayanisma_motoru.cpp:336-354` | `sec()` Boole kapısı, yetkinlik ve engelsiz yolu yeniden denetlemez; bayat öznitelikleri geri bildirime yazar |
| B-05 | yuksek | Kapasite/durum tutarsızlığı | `src/uygulama/dayanisma_motoru.cpp:94-108` | `gb[0]` `BEKLIYOR` iken 4096 sınırı dolunca defter kalıcı kilitlenir; sıkıştırmada `katOneri`/`katTamam` güncellenmez |
| B-06 | yuksek | Eğitim/test sızıntısı, İş kuralı (12) | `src/yapay_zeka/yeniden_egitim.cpp:18-23`, `src/uygulama/dayanisma_motoru.cpp:486-492` | `BEKLIYOR` atlanması ve `i % 5` bölünmesi eğitim kayıtlarını `ayrilmis` kabul kümesine sızdırır; ret sonrası aynı tohumlar tekrarlanır |
| B-07 | yuksek | Kaydet-yükle / yedekleme | `src/kalicilik/kalicilik_v2.cpp:336-375` | Aynı saniyedeki 8.+ kayıtta yeni yedek `.bin` adıyla yazılıp sözlük sırası yüzünden anında silinir |
| B-08 | yuksek | Eğitim/çıkarım uyumu, Simülatör | `src/simulator/davranis.cpp:245-258`, `src/uygulama/dayanisma_motoru.cpp:113-120, 355` | Simülatörde tamamlama 2 gün erken işleniyor (gelecekten bilgi); canlı motorda `BEKLIYOR` görevler tamamlama oranını yapay düşürüyor |
| B-09 | yuksek | İş kuralları (7, 9), Kod-analiz (3.4.5) | `src/uygulama/dayanisma_motoru.cpp:133-135` | `listele()` 255 adayda kesiliyor; 256+ aday varken çoklu yığın yapılmıyor, en yakın aday ve haftalık sınır dışı aday atlanabiliyor |
| B-10 | yuksek | Geri alma, Kaydet-yükle | `src/uygulama/kontrol_birimi.cpp:367-377, 495-506` | `GERI_AL` ve `Yukle` sonrasında `sayaclar_`, `beklemeSirasi_` ve L1 önbellek motorla tutarsız kalıyor |
| B-11 | yuksek | İş kuralı (13), Kaydet-yükle (6.5.4) | `src/uygulama/dayanisma_motoru.cpp:544-590`, `src/kalicilik/kalicilik_v2.cpp:159-244, 562-575` | `anlikYukle` eksik ön doğrulamayla `sifirla()` çağırır; eksik profil/aktif görev/referans kontrolleri yok; sürüm 1 `beklemeGunu` ve `TAMAM` kaybolur |
| B-12 | orta | Simülatör 3.6.6.1 sapması | `src/simulator/davranis.cpp:69-79` | Paralel kenarlar nedeniyle karşılıklı komşu yolların engelsiz oranı %80 yerine ~%96'ya çıkar |
| B-13 | orta | İş kuralı (12), Kod-analiz | `src/yapay_zeka/uyum_agi.cpp:220-251`, `src/yapay_zeka/yeniden_egitim.cpp:30-31` | `ModelKabul` yalnızca kayan nokta kaybını ölçer, KDA-S'deki int8 modeli doğrulamaz; `Int8Donustur` hatada `m`'yi yarım bırakır |
| B-14 | orta | İş kuralı (7), Kod-analiz (3.6.3) | `src/yapay_zeka/adaylar.cpp:65-73`, `src/uygulama/dayanisma_motoru.cpp:293-329`, `src/simulator/davranis.cpp:239-240` | Tüm adaylar haftalık sınırdayken en az görevi olandan sıralama ve yoğunluk uyarısı yok |
| B-15 | orta | Kod-analiz (3.5.2) | `src/kda_s/sistolik.cpp:99-103, 135-140` | KDA-S durum makinesi `AKIT → BOSALT` geçişini son girdi satırı verilmeden en fazla 7 çevrim erken yapıyor |
| B-16 | orta | Kaydet-yükle, İş kuralı (8, FG-11) | `src/uygulama/dayanisma_motoru.cpp:524-542, 575, 584-585, 603` | `egitilenSonuc` ve `gun_` saklanmıyor; yüklemede `yeniSonuc` şişiyor, `t.acilis` kırpılabiliyor, defter taşması `denenen`'i unutturabiliyor |
| B-17 | orta | Durum tutarsızlığı, Geri alma | `src/uygulama/kontrol_birimi.cpp:142-161, 290-298` | `TALEP_EKLE` 12-bit kimlik çakışmasında mevcut profili ezer; `ogrNo == 0` `profiller_`/`l1_`'i bozar; otomatik profil geri alınmaz |
| B-18 | orta | Kapasite, Geri alma | `src/uygulama/dayanisma_motoru.cpp:218-224, 428-433` | `sonrakiNo` geri almada güncellenmediği için 4095 ekle-geri al sonrası boş sistemde yeni talep açılamaz |
| B-19 | orta | Karşılaştırma/ölçüm adaleti | `test/olcum_yz.cpp:30-35, 55, 72-88`, `src/simulator/davranis.cpp:118-126, 164` | YZ-6/duyarlılık tek modelle ölçülüyor, `"gorev etkisi 2 kat"` `pTamam`'ı değiştirmiyor, eşitlikler hep en küçük indekse gidiyor |
| B-20 | orta | Kod-analiz (3.2.2, 3.2.3, 6.5.7) | `src/kalicilik/kalicilik_v2.h:14-18`, `src/kalicilik/kalicilik_v2.cpp:433-533` | `.bin` sürüm 2 kayıt boyutları (Talep 24B vs 12B, Model 776B vs 196B) ve geri bildirim sözcük 2 düzeni analizle farklı |
| B-21 | dusuk | Taşma / sınır hatası | `src/uygulama/dayanisma_motoru.cpp:128, 161, 357`, `src/uygulama/kontrol_birimi.cpp:16-24` | `gun_ == 65535` `kabulGun`'ı `GUN_YOK` yapar; `gun < t.acilis` alttan taşar; 2019 öncesi sistem saatinde UB |
| B-22 | dusuk | İş kuralı (10), Kod-analiz (3.2.2, 3.7.1) | `src/uygulama/kontrol_birimi.cpp:191, 344-351` | `OneriYazdir` uyum puanını koşulsuz basıyor; `GERIBILDIRIM` `durum & 3u` ile geçersiz kodları geçerli gibi işliyor |
| B-23 | dusuk | Kaydet-yükle tutarsızlığı | `src/kalicilik/kalicilik_v2.cpp:173-191, 448`, `src/uygulama/dayanisma_motoru.cpp:190-196` | `sinavGun` 7. biti sessizce kesiliyor; `destekciKaydet` `saat[2]` üst 16 biti ve `deneyim > 15` değerlerini engellemiyor |
| B-24 | dusuk | Test kusuru, Kod-analiz (4.0) | `test/test_motor.cpp:54-71, 216, 220-249` | `C = 0` testi gerçekte `C = 1` ile çalışıyor; FG-12 testi koşula bağlı atlanabiliyor; test dosyaları `veri/` altında bırakılıyor |
| B-25 | dusuk | Kod-analiz (3.2, 3.6.7, 3.6.9) | `src/yapay_zeka/uyum_agi.cpp:220-264`, `src/yapay_zeka/adaylar.cpp:18-23`, `src/simulator/davranis.cpp:143` | ReLU/ölçekleme KDA-S dışında x86'da; kırpılma oranı raporlanmıyor; `haftalikSinir >= 3` sınırsızla aynı |

---

## Kesin Bulgular

### B-01 — Sürüm 1 dosyasında `kaynakId == 0` bulunan talep `oner(r, 0)` içinde sonsuz özyineleme ve yığın taşmasına (stack overflow) yol açıyor
- **Konum:** `src/kalicilik/kalicilik_v2.cpp:555-580`, `src/uygulama/dayanisma_motoru.cpp:271-285`, `src/uygulama/dayanisma_motoru.cpp:571-589`
- **Önem:** `kritik`
- **Somut girdi / durum:** Geçerli bir sürüm 1 `.bin` dosyasında `komut32` içinde `KAYNAK_ID = 0` bulunan bir talep kaydı (`KomutPaketle_ASM(0, 1001, 0, 0)`) yer alır (`kalicilik_bin.cpp:anlikGoruntuCoz` bunu geçerli sayar). Dosya `KontrolBirimi::Yukle()` → `yukle2()` → `coz2()` → `DayanismaMotoru::anlikYukle()` yoluyla yüklenip ardından `motor.oner(r, 0u)` (veya `ONER`/`ESLESTIR` komutu `kaynakId = 0`) çağrılır.
- **Yanlış sonuç:** `coz2()` sürüm 1 dalında `anlik2AlanlariniDogrula()` çağırmaz ve `kaynakId == 0` kaydını kabul eder. `anlikYukle()` de `t.no == 0` denetimi yapmadan talebi `s.talepler` ve `s.acik` listesine ekler. Ardından `oner(r, 0u)` çağrıldığında `acikTalepler()` `l[i].no == 0u` döndürür ve 279. satırdaki `oner(r, l[i].no)` çağrısı tekrar `oner(r, 0u)` olarak kendini çağırarak sonsuz özyineleme ile stack overflow çökmesine neden olur.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/kalicilik/kalicilik_v2.cpp:555-579
    if (surum == FORMAT_SURUMU) {
        BellekAnlikGoruntu v1;
        const KalicilikSonuc v1Sonuc = anlikGoruntuCoz(tampon, v1);
        ...
        for (const TalepKaydi& eski : v1.talepler) {
            Talep2Kaydi yeni;
            yeni.komut32 = eski.komut32;
            ...
            gecici.talepler.push_back(yeni);
        }
        gecici.surum1denGeldi = true;
        hedef = std::move(gecici);
        return sonucYap(KalicilikDurum::Basarili, ...); // anlik2AlanlariniDogrula cagrilmiyor
    }
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:571-588
    for (const kalicilik::Talep2Kaydi& k : a.talepler) {
        const UygulamaKomutAlanlari c = asm_cekirdek::KomutCoz_ASM(k.komut32);
        Talep t;
        t.no = c.kaynakId; // 0 olabilir
        ...
        s.talepler.ekle(t.no, t);
        if (t.durum == TalepDurumu::TAMAM) s.gecmis.sonaEkle(veri::ListeOgesi{t.no, t.paket});
        else s.acik.sonaEkle(veri::ListeOgesi{t.no, t.paket});
    }
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:271-281
    if (talepNo == 0u) {
        std::vector<TalepBilgisi> l(s.acik.boyut());
        const int n = l.empty() ? 0 : acikTalepler(l.data(), static_cast<int>(l.size()));
        ...
        for (int i = 0; i < n; ++i) {
            if (l[static_cast<std::size_t>(i)].durum != TalepDurumu::ACIK) continue;
            if (oner(r, l[static_cast<std::size_t>(i)].no)) return true; // no == 0 -> sonsuz ozyineleme
```

---

### B-02 — Sürüm 1 `.bin` dosyasında eşleşmiş (`ODUNC_VERILDI`, durum=1) talep varsa yükleme tamamen reddediliyor (T-21 kırılıyor)
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:549-558`, `src/uygulama/dayanisma_motoru.cpp:578-582`, `src/kalicilik/kalicilik_v2.cpp:562-575`
- **Önem:** `kritik`
- **Somut girdi / durum:** Sürüm 1 formatında kaydedilmiş ve içinde `durum == 1` (`KaynakDurumu::ODUNC_VERILDI`) olan en az bir talep bulunan geçerli bir `.bin` dosyası (ör. `test_kalicilik_v2.cpp:378`'deki `komutKur(1u, 0x456u, 8u, 1u)`) `KontrolBirimi::Yukle()` veya `DayanismaMotoru::anlikYukle()` ile yüklenir.
- **Yanlış sonuç:** `coz2()` sürüm 1 taleplerinin `komut32` değerini koruyarak `destekciNo = 0`, `geriBildirimSirasi = 0xFFFFFFFFu`, `geriBildirimler = {}` ve `surum1denGeldi = true` üretir. Ancak `anlikYukle()` 549–558. satırlarda `!a.surum1denGeldi` kontrolü yapmadan `c.durum == ESLESTI (1)` için `geriBildirimSirasi < a.geriBildirimler.size()` denetimi uygular; `0xFFFFFFFFu >= 0` olduğundan 578. satırdaki sürüm 1 dönüşümüne hiç ulaşamadan `"Eşleşmiş talebin geri bildirim kaydı tutarsız."` hatasıyla geçerli sürüm 1 dosyasını reddeder. (`test/test_motor.cpp:245` yalnızca `durum = 0u` sınadığı için bu hatayı gizlemiştir.)
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:549-558
    for (const kalicilik::Talep2Kaydi& k : a.talepler) {
        const UygulamaKomutAlanlari c = asm_cekirdek::KomutCoz_ASM(k.komut32);
        if (static_cast<TalepDurumu>(c.durum) != TalepDurumu::ESLESTI) continue;
        const std::uint32_t i = k.geriBildirimSirasi;
        if (i >= a.geriBildirimler.size() || a.geriBildirimler[i].sonuc != Sonuc::BEKLIYOR ||
            a.geriBildirimler[i].ogrNo != k.destekciNo || a.geriBildirimler[i].talepNo != c.kaynakId) {
            hata_ = "Eşleşmiş talebin geri bildirim kaydı tutarsız.";
            return false;
        }
    }
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:578-582 (hic ulasilamiyor)
        if (a.surum1denGeldi) {
            if (const std::uint32_t tam = numaraBul(k.ogrNo & 0x0FFFu)) t.ogrNo = tam;
            t.acilis = gun_;
            t.durum = TalepDurumu::ACIK;
        }
```

---

### B-03 — `ONERILDI` durumundaki en öncelikli talep `oner(r, 0)` ve `ESLESTIR` (`kaynakId=0`) tarafından atlanıyor; geri alma sonrası kuyruktan düşüyor
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:271-285`, `src/uygulama/dayanisma_motoru.cpp:441`, `src/uygulama/kontrol_birimi.cpp:314-340`
- **Önem:** `yuksek`
- **Somut girdi / durum:**
  1. En yüksek öncelikli Talep #1 için `ONER` (`kaynakId = 0` veya `1`) çalıştırılır (`t->durum` `ONERILDI` olur). Kullanıcı öneri ekranını kapatır veya `ESLESTIR` (`kaynakId = 0`) / tekrar `ONER` (`kaynakId = 0`) çalıştırır.
  2. Veya `sec(1, d)` / `reddet(1, d)` ardından `geriAl()` çalıştırılır (`*t = u.talep` ile `t->durum` tekrar `ONERILDI` olur) ve ardından `oner(r, 0)` çağrılır.
  3. Veya `KontrolBirimi::KomutCalistir(ESLESTIR)` geçersiz bir `ogrId` ile çağrıldığında önce `motor_.oner(r, ...)` çalışıp talebi `ONERILDI` yapar, ardından `motor_.sec(...)` başarısız olur.
- **Yanlış sonuç:** `oner(r, 0)` 278. satırda `durum != TalepDurumu::ACIK` koşuluyla `ONERILDI` durumundaki en öncelikli talebi atlar. Başka açık talep yoksa `"Bekleyen açık talep yok."` hatası döner; varsa daha düşük öncelikli talebi öne geçirir (İş Kuralı 9 ihlali). Analiz 3.2.5 ("Öneri işlemi sırasında hiçbir kalıcı kayıt değişmez; ekran kapatılırsa yarım işlem kalmaz") ve `oner(r, talepNo)`'nun `ONERILDI`'ya izin vermesi (288. satır) ile çelişir. `test/test_motor.cpp:131-155` bu farkı yakalamaz çünkü `anlikAl()` 524. satırda `ONERILDI`'yı `ACIK` olarak serileştirir.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:277-281
        for (int i = 0; i < n; ++i) {
            if (l[static_cast<std::size_t>(i)].durum != TalepDurumu::ACIK) continue;
            if (oner(r, l[static_cast<std::size_t>(i)].no)) return true;
            if (!ilkVar) { ilk = r; ilkVar = true; }
        }
```
```cpp
// src/uygulama/kontrol_birimi.cpp:316-332
        case UygulamaOpcode::ONER:
        case UygulamaOpcode::ESLESTIR: {
            OneriSonucu r;
            basarili = motor_.oner(r, alan.kaynakId);
            ...
            const std::uint32_t secilen = alan.ogrId == 0u ? r.kartlar[0].ogrNo : motor_.numaraBul(alan.ogrId);
            basarili = motor_.sec(r.talepNo, secilen);
```

---

### B-04 — `sec()` aşamasında Boole kapısı, yetkinlik ve engelsiz yol yeniden denetlenmiyor; bayat öznitelikler geri bildirime yazılıyor
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:336-354`
- **Önem:** `yuksek`
- **Somut girdi / durum:** Gün `g`'de `oner(r, t)` çağrılıp `d` önerilir (`t->kart` doludur). `sec(t, d)` çağrılmadan önce:
  - `gunAyarla(g + 1)` ile `d`'nin sınav gününe (`D = 1`) geçilir ve `d` farklı bölgededir (`A = 0`, dolayısıyla `F = 0`), veya
  - `destekciKaydet()` ile `d`'nin yetkinliği kaldırılır (`B = 0`) ya da refakat talebinde `d` engelsiz ulaşılamayan bir binaya taşınır, veya
  - `d` arada başka talepleri kabul edip/tamamlayarak sayaçlarını değiştirir.
- **Yanlış sonuç:** `sec()` yalnızca `d->k.aktifGorev >= AKTIF_GOREV_SINIRI` denetimi yapar; `B = 0`, `F = 0` (sınav + farklı bölge) veya engelsiz yol yokken destekçiyi talebe eşleştirir (2.1.1.6 İş Kuralları 3, 4 ve 5 ihlali). Ayrıca arada gün veya destekçi sayaçları değişmişse `t->kart` içindeki bayat `oz` dizisi olduğu gibi `GeriBildirim` defterine yazılır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:340-350
    if (t == nullptr || t->durum != TalepDurumu::ONERILDI) { hata_ = "Önce öneri alınmalı."; return false; }
    const Kart* k = nullptr;
    for (int i = 0; i < t->kartSayisi; ++i) if (t->kart[i].ogrNo == destekciNo) k = &t->kart[i];
    if (k == nullptr || d == nullptr) { hata_ = "Bu kişi önerilenler arasında değil."; return false; }
    if (d->k.aktifGorev >= yz::AKTIF_GOREV_SINIRI) { hata_ = "Destekçinin görev sınırı doldu; öneriyi yenile."; return false; }
    ...
    std::copy(k->oz, k->oz + yz::OZNITELIK_SAYISI, g.oz);
```

---

### B-05 — Geri bildirim defteri dolduğunda `gb[0]` `BEKLIYOR` ise kalıcı kilitlenme ve sıkıştırmada kategori sayaçlarının bozulması
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:94-108`
- **Önem:** `yuksek`
- **Somut girdi / durum:**
  1. İlk eşleşme (`gb[0]`) hâlâ `Sonuc::BEKLIYOR` durumunda iken başka talepler üzerinden toplam 4096 geri bildirim birikir (`gbSayi == 4096`) ve 4097. `sec()` veya `reddet()` çağrılır.
  2. Veya `gb[0..1023]` sonuçlanmış kayıtlar olup `gbEkle()` bunları silerek defteri sıkıştırır (`k > 0`).
- **Yanlış sonuç:**
  1. `while (k < 1024 && gb[k].sonuc != Sonuc::BEKLIYOR) ++k;` ilk elemanda (`k = 0`) durur ve `if (k == 0) return YOK;` döner. Diğer 4095 kayıt tamamlanmış/reddedilmiş olsa bile `gb[0]` sonuçlanana kadar sistemdeki tüm `sec()` ve `reddet()` işlemleri `"Geri bildirim defteri dolu."` hatasıyla kilitlenir.
  2. `k > 0` ile kayıt silindiğinde `sayaclariKur()` çağrılmadığı için `katOneri` ve `katTamam` silinen `k` kaydı saymaya devam eder; `KategoriZorlugu` defterle (ve sonraki `geriAl`/`anlikYukle` ile) tutarsız hâle gelir.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:94-108
    std::uint32_t gbEkle(const GeriBildirim& g) {
        if (gbSayi == GB_KAPASITE) {
            int k = 0;
            while (k < 1024 && gb[k].sonuc != Sonuc::BEKLIYOR) ++k;
            if (k == 0) return YOK;
            std::copy(gb + k, gb + gbSayi, gb);
            gbSayi -= k;
            gbTaban += static_cast<std::uint32_t>(k);
            egitilenSonuc = (std::max)(0, egitilenSonuc - k);
            undo.temizle(); // sayaclariKur() cagrilmiyor
        }
        gb[gbSayi] = g;
        return gbTaban + static_cast<std::uint32_t>(gbSayi++);
    }
```

---

### B-06 — Yeniden eğitimde gerçek sonuçların dizi indeksine (`i % 5`) göre bölünmesi nedeniyle eğitim → ayrılmış test sızıntısı ve ret sonrası tohum tekrarı
- **Konum:** `src/yapay_zeka/yeniden_egitim.cpp:18-23`, `src/uygulama/dayanisma_motoru.cpp:486-492`, `src/uygulama/dayanisma_motoru.cpp:494-505`
- **Önem:** `yuksek`
- **Somut girdi / durum:**
  1. `gb[0]` ve `gb[1]` `Sonuc::BEKLIYOR` iken `gb[2..33]` etiketli 32 sonuçla 1. yeniden eğitim çalışır: `sonuclar[2]` (`gb[4]`) `2 % 5 == 2` ile `egitim` kümesine (8 kopya hâlinde) girer ve yeni model buna göre eğitilir. Ardından `gb[0]` ve `gb[1]` `sonuclandir()` ile tamamlanır ve yeni sonuçlarla 2. yeniden eğitim çalıştırılır. (Aynı kayma `gbEkle()` diziyi 1024 kayıt sola kaydırdığında da oluşur: `1024 % 5 == 4`.)
  2. Aday model reddedildiğinde (`r.kabulEdildi == false`), 32 yeni sonuç birikince yeniden eğitim tekrar çalıştırılır.
- **Yanlış sonuç:**
  1. `dayanisma_motoru.cpp:488` `BEKLIYOR` kayıtlarını atlayarak `sonuclar` vektörünü oluşturduğu için, önceden `BEKLIYOR` olan iki kayıt tamamlandığında sonraki tüm kayıtların indeksi `+2` kayar. 1. eğitimde `egitim` kümesinde (8 kez tekrarlanarak) öğrenilmiş `gb[4]`, 2. eğitimde `sonuclar[4]` (`4 % 5 == 4`) konumuna geçerek `ayrilmis` kabul-test kümesine (8 kez tekrarlanarak) sızar (İş Kuralı 12 ve YZ-3 ruhuna aykırı).
  2. Aday reddedilince `mevcut.surum` artmadığından `t = 40000u + 100u * mevcut.surum` bir sonraki yeniden eğitimde birebir aynı simülatör eğitim (`t`), doğrulama (`t + 20`) ve ayrılmış (`t + 40`) tohumlarını tekrar kullanır; aynı ayrılmış küme üzerinde defalarca model seçimi yapılır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:486-492
    std::vector<yz::Ornek> sonuclar;
    for (int i = 0; i < s.gbSayi; ++i) {
        if (s.gb[i].sonuc == Sonuc::BEKLIYOR) continue;
        yz::Ornek o;
        std::copy(s.gb[i].oz, s.gb[i].oz + yz::OZNITELIK_SAYISI, o.oz);
        o.etiket = s.gb[i].sonuc == Sonuc::TAMAMLANDI ? 1u : 0u;
        sonuclar.push_back(o);
    }
```
```cpp
// src/yapay_zeka/yeniden_egitim.cpp:18-23
    const std::uint32_t t = 40000u + 100u * mevcut.surum;
    std::vector<Ornek> egitim = Sim(t, 4000u), dogrulama = Sim(t + 20u, 1000u), ayrilmis = Sim(t + 40u, 1000u);
    for (std::size_t i = 0u; i < sonuclar.size(); ++i) {
        std::vector<Ornek>& h = i % 5u == 4u ? ayrilmis : i % 5u == 3u ? dogrulama : egitim;
        h.insert(h.end(), static_cast<std::size_t>(ayar.agirlik), sonuclar[i]);
    }
```

---

### B-07 — Aynı saniye içinde 8. ve sonraki `kaydet2` çağrılarında yedek rotasyonu yeni oluşturulan yedeği anında siliyor
- **Konum:** `src/kalicilik/kalicilik_v2.cpp:336-375`
- **Önem:** `yuksek`
- **Somut girdi / durum:** Varsayılan `maksYedek = 5` ile aynı saniye içinde art arda 8 kez `kaydet2()` çağrılır (ör. hızlı otomasyon veya test akışı; `test_kalicilik_v2.cpp:696` 7 kez çağırarak bir adım öncesinde durmuştur).
- **Yanlış sonuç:** 7. kayıtta dizinde `kampus_dayanisma_<damga>.bin` ve `_01.bin`..`_05.bin` (6 dosya) oluşur; ASCII sıralamasında `'.'` (46) `<` `'_'` (95) olduğundan `.bin` silinir ve `_01`..`_05` kalır. 8. kayıtta 337. satır tekrar soneksiz `kampus_dayanisma_<damga>.bin` adını dener; dosya silindiği için `fs::exists` `false` döner ve **en yeni yedek** `.bin` adıyla yazılır. 366–375. satırlardaki sıralama + silme döngüsü bu en yeni `.bin` dosyasını `yedekler.front()` seçip **oluşturulduğu anda siler**, daha eski `_01.bin` kalır. Aynı saniyedeki sonraki tüm kayıtlarda yeni yedekler kaybolur.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/kalicilik/kalicilik_v2.cpp:336-343
    const std::string damga = zamanDamgasiUret();
    fs::path hedef = yedekKlasor / ("kampus_dayanisma_" + damga + ".bin");
    int ek = 1;
    while (fs::exists(hedef, ec) && !ec) {
        char ekBuf[16]{};
        std::snprintf(ekBuf, sizeof(ekBuf), "_%02d", ek++);
        hedef = yedekKlasor / ("kampus_dayanisma_" + damga + ekBuf + ".bin");
    }
```
```cpp
// src/kalicilik/kalicilik_v2.cpp:366-375
    std::sort(yedekler.begin(), yedekler.end(),
              [](const fs::path& a, const fs::path& b) {
                  return a.filename().string() < b.filename().string();
              });

    while (yedekler.size() > maksYedek) {
        std::error_code silEc;
        fs::remove(yedekler.front(), silEc);
        yedekler.erase(yedekler.begin());
    }
```

---

### B-08 — Simülatörde tamamlama sonucu 2 gün erken işleniyor (zamansal sızıntı) ve canlı motorla `OZ_TAMAM_ORANI` / `KategoriZorlugu` öznitelik kayması oluşuyor
- **Konum:** `src/simulator/davranis.cpp:242-258`, `src/uygulama/dayanisma_motoru.cpp:113-120`, `src/uygulama/dayanisma_motoru.cpp:355`
- **Önem:** `yuksek`
- **Somut girdi / durum:**
  1. Simülatörde destekçi `q`, `g` gününde 2 gün sürecek bir görevi kabul edip (`q.bitis.push_back(g + 2)`) aynı gün veya `g + 1` gününde başka bir talep için aday listesine girer.
  2. Canlı `DayanismaMotoru`'nda geçmişi olmayan bir destekçi 2 talebi kabul eder (`sec()`) ve henüz tamamlamadan (`Sonuc::BEKLIYOR`) 3. bir talep için puanlanır.
- **Yanlış sonuç:**
  1. `davranis.cpp:254-257` görev `g + 2`'de bitecek olmasına rağmen `q.k.tamam`, `D.katTamam[k]` ve `q.k.deneyim[k]` sayaçlarını **aynı gün (`g`)** anında artırır; destekçi `g` ve `g + 1`'deki sonraki taleplerde henüz bitmemiş görevin gelecekteki tamamlama/deneyim sonucunu taşır. Ayrıca `kabul && !tamam` (yarıda kaldı) durumunda talep aynı gün (`d + 1`) başka destekçiye geçerken ilk destekçinin `aktifGorev` yükü 2 gün boyunca tutulmaya devam eder (canlı motorda `YARIDA` anında `aktifGorev`'i düşürür).
  2. Canlı `dayanisma_motoru.cpp:355` ve `117`'de `BEKLIYOR` durumundaki görevler `d->k.kabul` ve `katOneri`'yi hemen artırıp `tamam`'ı artırmadığı için, aktif görevi olan destekçinin `OZ_TAMAM_ORANI = Oran127(tamam, kabul)` özniteliği görevleri yarıda bırakmış gibi düşer (ör. 2 aktif yeni görevde `Oran127(0, 2) = 32`, ~%25). Simülatörde hiç `BEKLIYOR` durumu oluşmadığından ağ bu dağılımla eğitilmemiştir; canlı çıkarımda aktif destekçiler haksız yere cezalandırılır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/simulator/davranis.cpp:246-257
                ++q.k.oneri; ++D.katOneri[k];
                if (kabul) {
                    ++q.k.kabul;
                    q.bitis.push_back(g + 2);
                    q.k.aktifGorev = static_cast<std::uint8_t>(q.bitis.size());
                    q.k.kabulGun[0] = q.k.kabulGun[1];
                    q.k.kabulGun[1] = static_cast<std::uint16_t>(g);
                }
                if (tamam) {
                    ++q.k.tamam; ++D.katTamam[k];
                    if (q.k.deneyim[k] < 15) ++q.k.deneyim[k];
                }
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:113-120 ve 355
    void sayaclariKur() {
        std::fill(katOneri, katOneri + 16, 0u);
        std::fill(katTamam, katTamam + 16, 0u);
        for (int i = 0; i < gbSayi; ++i) {
            ++katOneri[gb[i].kategori & 15u]; // BEKLIYOR kayitlari da paydaya ekleniyor
            katTamam[gb[i].kategori & 15u] += gb[i].sonuc == Sonuc::TAMAMLANDI;
        }
    }
    // sec() sat. 355:
    ++d->k.oneri; ++d->k.kabul; ++d->k.aktifGorev; ++s.katOneri[g.kategori];
```

---

### B-09 — `listele()` 255 adayda taramayı kestiği için 256+ destekçide aday kaybı, yanlış öncelik puanı ve Kural 7 ihlali oluşuyor
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:133-135`, `src/uygulama/dayanisma_motoru.cpp:290-307`
- **Önem:** `yuksek`
- **Somut girdi / durum:** Bir talep için Boole kapısından geçen 256 veya daha fazla uygun destekçi kayıtlıdır; 256. destekçi talep binasına en yakın kişi veya ilk 255 aday haftalık sınırda (`haftalikSinirda == true`) iken 256. aday haftalık sınırda değildir.
- **Yanlış sonuç:** Analiz 3.4.5 "Aday sayısı 255'i aşarsa liste birden çok yığın hâlinde puanlanacaktır" demesine karşın `listele()` 134. satırda `if (n == yz::MAKS_ADAY) break;` ile taramayı keser. 256. ve sonraki destekçiler hiç değerlendirilmez: (a) `oncelik()` daha yakın binayı kaçırarak `OncelikPuani_ASM`'yi yanlış hesaplar (Kural 9), (b) `HaftalikSinirUygula()` 256. destekçiyi göremediği için haftalık sınırdaki destekçilerden birini önerir (Kural 7), (c) elenme sayıları eksik kalır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:132-135
        int n = 0;
        for (std::uint32_t id : kimlikler(destekciSirasi)) {
            if (n == yz::MAKS_ADAY) break;
            const Destekci* d = destekciler.bul(id);
```

---

### B-10 — `KontrolBirimi` geri alma (`GERI_AL`) ve yükleme (`Yukle`) işlemlerinde sayaçlar, `beklemeSirasi_` ve L1 önbellek motorla senkronize kalmıyor
- **Konum:** `src/uygulama/kontrol_birimi.cpp:367-377`, `src/uygulama/kontrol_birimi.cpp:495-506`
- **Önem:** `yuksek`
- **Somut girdi / durum:**
  1. `TALEP_EKLE`, `ESLESTIR` veya `GERIBILDIRIM` komutu çalıştırılıp ardından `GERI_AL` komutu verilir.
  2. Açık, eşleşmiş ve tamamlanmış talepler varken `Kaydet()` ardından `Yukle()` çağrılır.
- **Yanlış sonuç:**
  1. `GERI_AL` yalnızca `sayaclar_.geriAlSayisi`'nı artırır; geri alınan işlemin türüne göre `toplamTalep`, `toplamEslesme`, `aktifOdunc`, `toplamTeslim` sayaçlarını eski hâline getirmez, `TALEP_EKLE` geri alınınca `beklemeSirasi_`'ndan talebi çıkarmaz ve analiz 3.4.1'deki `L1'de ilgili destekçi satırını geçersiz kıl` adımını uygulamaz.
  2. `Yukle()` `sayaclar_`'ı sıfırlar ve `beklemeSirasi_`'nı temizler ancak yüklenen `anlik.talepler`'den bunları yeniden kurmaz; yükleme sonrası açık/eşleşmiş talepler mevcutken `toplamTalep = 0`, `aktifOdunc = 0`, `beklemeSirasi_.boyut() = 0` kalır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/kontrol_birimi.cpp:367-377
        case UygulamaOpcode::GERI_AL: {
            std::string ozet;
            basarili = motor_.geriAl(ozet);
            os << (basarili ? "[OK] " : "[BILGI] ") << ozet << '\n';
            ozetAkisi << ozet;
            if (basarili) {
                asm_cekirdek::SayacArtir_ASM(sayaclar_.geriAlSayisi);
                gunluk_.bilgi("GERI_AL: " + ozet);
            }
            break;
        }
```
```cpp
// src/uygulama/kontrol_birimi.cpp:495-506
    l1_.Temizle();
    asm_cekirdek::SayaclariSifirla(sayaclar_);
    profiller_.temizle();
    nobetSirasi_.temizle();
    beklemeSirasi_.temizle();
    for (const kalicilik::ProfilKaydi& p : anlik.profiller) {
        profiller_.ekle(p.ogrNo, p.paket32);
        l1_.Yaz(p.ogrNo, p.paket32);
        nobetSirasi_.sonaEkle(veri::ListeOgesi{p.ogrNo, asm_cekirdek::Coz_ASM(p.paket32).bina});
    }
```

---

### B-11 — `anlikYukle` ve `anlik2AlanlariniDogrula` eksik bütünlük denetimleriyle tutarsız dosyaları yüklüyor; sürüm 1 geçişinde `beklemeGunu` ve `TAMAM` durumu kayboluyor
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:544-590`, `src/kalicilik/kalicilik_v2.cpp:159-244`, `src/kalicilik/kalicilik_v2.cpp:562-575`
- **Önem:** `yuksek`
- **Somut girdi / durum:**
  1. Geçerli sağlama toplamlı bir sürüm 2 dosyasında destekçi `D` `a.destekciler` listesinde mevcut fakat `a.profiller` listesinde eksiktir ve bir `ESLESTI` talep `destekciNo = D` taşımaktadır.
  2. Sürüm 2 dosyasında `a.profiller` içinde `ogrNo == 0` veya tekrarlı `ogrNo`, ya da `d.aktifGorev = 200` (eşleşen talep sayısına uymayan / 5 üstü), ya da `model.carpan[0] <= 0` bulunur.
  3. Sürüm 1 dosyasında `durum == 2` (`TESLIM_EDILDI`) ve `beklemeGunu == 5` olan bir talep yüklenir (veya `T > 4095` / tekrarlı `talepNo` bulunur).
- **Yanlış sonuç:**
  1. `anlik2AlanlariniDogrula()` `ESLESTI` destekçisini yalnızca `destekciNolari` içinde arar, `profiller`'i denetlemez. `anlikYukle()` 559. satırda `sifirla()` ile mevcut sağlam belleği siler, 560–570'te ise yalnızca `a.profiller` üzerinde döndüğü için `D` hiç eklenmez; yüklü `ESLESTI` talep sonradan `sonuclandir()` çağrısında `"Eşleşme kaydı eksik."` hatası verir (İş Kuralı 13 ve analiz 6.5.4 ihlali).
  2. `anlik2AlanlariniDogrula()` analiz 6.5.4'te istenen `aktifGorev == ESLESTI sayısı`, `aktifGorev <= 5`, `geriBildirim` içindeki `ogrNo`/`talepNo` varlığı, `profiller` tekrarsızlığı/`ogrNo != 0` ve `model.carpan > 0` kontrollerini yapmaz. `ogrNo == 0` profili `motor_` tarafından atlanırken `KontrolBirimi::Yukle` onu `profiller_`/`l1_`/`nobetSirasi_`'na ekler; negatif `carpan` ise `GizliOlcek`/`SigmoidTablo` çıktısını bozar.
  3. `kalicilik_v2.cpp:569` sürüm 1'deki `eski.beklemeGunu` bilgisini atıp `acilisGun = 0u` yazar ve `dayanisma_motoru.cpp:580-581` tüm sürüm 1 taleplerini `t.acilis = gun_` (bekleme 0) ve `t.durum = ACIK` yapar; tamamlanmış talepler açık talebe dönüşür ve bekleme günleri silinir. Ayrıca sürüm 1'de tekrarlı `talepNo` varsa `s.talepler.ekle` `false` döndürür ama dönüş değeri denetlenmediğinden `s.acik` içine tekrarlı kimlik eklenir.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/kalicilik/kalicilik_v2.cpp:209-215
        if (durum == static_cast<std::uint32_t>(yz::TalepDurumu::ESLESTI)) {
            if (destekciNolari.find(t.destekciNo) == destekciNolari.end()) {
                return sonucYap(KalicilikDurum::AlanHatasi,
                                "ESLESTI durumundaki talebin destekcisi destekci listesinde yok.");
            }
        }
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:559-589
    sifirla();
    for (std::size_t i = 0u; i < a.profiller.size(); ++i) {
        const kalicilik::ProfilKaydi& p = a.profiller[i];
        ...
        if (k.ogrNo != 0u) destekciKaydet(k, p.paket32); // profiller'de olmayan destekci atlanir
    }
    for (const kalicilik::Talep2Kaydi& k : a.talepler) {
        ...
        if (a.surum1denGeldi) {
            if (const std::uint32_t tam = numaraBul(k.ogrNo & 0x0FFFu)) t.ogrNo = tam;
            t.acilis = gun_;          // eski beklemeGunu kaybolur
            t.durum = TalepDurumu::ACIK; // TESLIM_EDILDI (2) de ACIK yapilir
        }
        ...
        s.talepler.ekle(t.no, t); // donus degeri kontrol edilmiyor
```

---

### B-12 — Simülatör grafında paralel kenarlar nedeniyle engelsiz yol oranı %80 yerine ~%96'ya çıkıyor (3.6.6.1 sapması)
- **Konum:** `src/simulator/davranis.cpp:69-79`
- **Önem:** `orta`
- **Somut girdi / durum:** Herhangi bir `tohum` ile `Dunya` sanal kampüsü kurulduğunda.
- **Yanlış sonuç:** Her bina `i`, en yakın 3 komşusuna (`sira[1..3]`) ve `i - 1`'e yönsüz (`true`) kenar ekler. `KampusGrafi::kenarEkle` mevcut kenar tekrarına bakmadığı için karşılıklı en yakın komşu çiftleri `(i, j)` arasına (ve `i - 1` çakışmalarında) bağımsız `r.birim() < 0.8` çekilişleriyle 2 (bazen 3) paralel kenar eklenir. Engelsiz Dijkstra paralel kenarlardan *herhangi biri* engelsizse geçebildiğinden, bu çiftler arasındaki yolun engelsiz olma olasılığı analiz 3.6.6.1'deki `%80` yerine `1 - 0.2² = %96` (3 paralel kenarda `%99.2`) olur.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/simulator/davranis.cpp:74-78
            const auto ekle = [&](int j) {
                graf.kenarEkle(i, j, (std::max)(1, static_cast<int>(d(j) * 1.2 + 0.5)), r.birim() < 0.8, true);
            };
            for (int n = 1; n < 4; ++n) ekle(sira[n]);
            if (i > 0) ekle(i - 1);
```

---

### B-13 — `ModelKabul` yalnızca kayan noktalı kayba bakıyor; KDA-S'de çalışan int8 modeli doğrulamıyor ve `Int8Donustur` hatada modeli kısmen bozuyor
- **Konum:** `src/yapay_zeka/uyum_agi.cpp:220-251`, `src/yapay_zeka/yeniden_egitim.cpp:30-31`
- **Önem:** `orta`
- **Somut girdi / durum:**
  1. Kayan noktalı ağırlıkları (`W1, b1, W2, b2`) mevcut modelden daha düşük kayıp veren, ancak tam sayı (`w1, w2, q1, q2, carpan, kaydirma`) dönüşümü yüksek kırpılma/kuantalama kaybı oluşturan veya tam sayı ağırlıkları bozulmuş bir `aday` model `ModelKabul` ile sınandığında.
  2. `Int8Donustur` içinde `q2` taşması (`std::fabs(q2) > 1e9`) veya ikinci `Olcekle` çağrısı başarısız olup `false` döndüğünde.
- **Yanlış sonuç:**
  1. `ModelKabul` yalnızca `AgKayip` (kayan nokta) karşılaştırır ve `aday.carpan[0] > 0 && aday.carpan[1] > 0` ile yetinir; KDA-S'de gerçek çıkarımı yapan int8 modelin ayrılmış verideki kaybını/sıralamasını doğrulamaz (İş Kuralı 12 ve 1.5.1.1 int8 kayıp sınırı).
  2. `Int8Donustur` doğrudan `m` üzerinde çalıştığından yarıda `false` dönerse `m.w1`, `m.w2`, `m.q1` ve `m.carpan[0]` kısmen üzerine yazılmış tutarsız durumda kalır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/yapay_zeka/uyum_agi.cpp:234-251
    for (int i = 0; i < G; ++i) for (int j = 0; j < H; ++j) m.w1[i][j] = static_cast<std::int8_t>(yuv(m.W1[i][j] / s1));
    for (int j = 0; j < H; ++j) {
        m.w2[j] = static_cast<std::int8_t>(yuv(m.W2[j] / s2));
        const double q = yuv(m.b1[j] / (sx * s1));
        if (std::fabs(q) > 1e9) return false; // m.w1 ve q1[0..j-1] kismen degisti
        m.q1[j] = static_cast<std::int32_t>(q);
    }
    ...
    return Olcekle(sx * s1 / sh, m.carpan[0], m.kaydirma[0]) && Olcekle(sh * s2 * 16.0, m.carpan[1], m.kaydirma[1]);
}

bool ModelKabul(const UyumModeli& mevcut, const UyumModeli& aday, const std::vector<Ornek>& v, double& eski, double& yeni) {
    eski = AgKayip(mevcut, v);
    yeni = AgKayip(aday, v);
    return !v.empty() && std::isfinite(yeni) && yeni < eski && aday.carpan[0] > 0 && aday.carpan[1] > 0;
}
```

---

### B-14 — Tüm adaylar haftalık sınırı aşmışken en az görevi olandan sıralama ve yoğunluk uyarısı uygulanmıyor (3.6.3 sapması)
- **Konum:** `src/yapay_zeka/adaylar.cpp:65-73`, `src/uygulama/dayanisma_motoru.cpp:293-331`, `src/simulator/davranis.cpp:239-240`
- **Önem:** `orta`
- **Somut girdi / durum:** Bir talep için uygun tüm adaylar (`n > 0`) son 7 günde 2 görev kabul etmiştir (`haftalikSinirda == true`), ancak aktif görev sayıları farklıdır (ör. Aday 1'in `aktifGorev = 4` ve `z` yüksek, Aday 2'nin `aktifGorev = 0` ve `z` biraz daha düşük).
- **Yanlış sonuç:** Analiz 3.6.3 tablosu `"Bütün adaylar haftalık sınırı aşmış → En az görevi olandan başlanarak önerilir, yoğunluk uyarısı gösterilir"` der. Kodda `HaftalikSinirUygula` `uygun == 0` için `0` döndürür; hem `dayanisma_motoru.cpp` hem `davranis.cpp` adayları görev sayısına göre değil yalnızca `z` puanına göre sıralar ve `r.mesaj` boş kalır (yoğunluk uyarısı üretilmez).
- **Kanıtlayan kod alıntısı:**
```cpp
// src/yapay_zeka/adaylar.cpp:65-73
int HaftalikSinirUygula(Aday* a, int& n) {
    int uygun = 0;
    for (int i = 0; i < n; ++i) uygun += a[i].haftalikSinirda ? 0 : 1;
    if (uygun == 0 || uygun == n) return 0; // hepsi sinirda ise hic isaret/siralama yok
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:312-315
        int en = -1;
        for (int i = 0; i < n; ++i)
            if (!alindi[i] && (en < 0 || z[i] > z[en] || (z[i] == z[en] && a[i].mesafe < a[en].mesafe))) en = i;
```

---

### B-15 — KDA-S durum makinesi `AKIT → BOSALT` geçişini son girdi satırı verilmeden en fazla 7 çevrim erken yapıyor
- **Konum:** `src/kda_s/sistolik.cpp:99-103`, `src/kda_s/sistolik.cpp:135-140`
- **Önem:** `orta`
- **Somut girdi / durum:** `yigin = 1, giris = 8, cikis = 8` (veya `giris >= 2` herhangi bir iş) ile `SistolikDizi::baslat()` ve ardından `cevrimIlerle()` çağrılır.
- **Yanlış sonuç:** `akisCevrimi()` `i`. satırı `i` çevrim gecikmeli (`b = t - i`) besler; dolayısıyla `i = 7` satırının son girdisi `t = yigin + 6` çevriminde verilir. Ancak `cevrimIlerle()` 137–138. satırlarda `sayac_ == is_.yigin` olur olmaz (yalnızca 0. satır bittiğinde) `durum_ = Durum::BOSALT` yapar. `yigin = 1` için 1. akış çevriminin hemen ardından `pe_[1..7][0]` henüz yeni girdi almaya devam ederken durum makinesi 7 çevrim boyunca `BOSALT` raporlar (analiz 3.5.2: `AKIT → BOSALT` geçişi `"Son girdi satırı verildiğinde"`). Sayısal matris sonucu doğru kalır, ancak durum/görselleştirme (FG-15) yanlıştır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/kda_s/sistolik.cpp:99-103
                const int b = t - i;                 // i. satir i cevrim gecikmeli beslenir
                const int k = karo_ * BOYUT + i;
                if (b >= 0 && b < is_.yigin && k < is_.giris) g = girdi_[b * is_.giris + k];
```
```cpp
// src/kda_s/sistolik.cpp:135-140
    akisCevrimi();
    ++sayac_;
    if (sayac_ < is_.yigin) return true;                                 // AKIT surer
    durum_ = Durum::BOSALT;
    if (sayac_ < is_.yigin + BOYUT + is_.cikis - 2) return true;
```

---

### B-16 — Kaydet-yükle sonrasında `egitilenSonuc` sıfırlanıyor, `t.acilis` kırpılabiliyor ve defter sıkışması `denenen` listesini kaybettirebiliyor
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:524-542`, `src/uygulama/dayanisma_motoru.cpp:575`, `src/uygulama/dayanisma_motoru.cpp:584-585`, `src/uygulama/dayanisma_motoru.cpp:603`
- **Önem:** `orta`
- **Somut girdi / durum:**
  1. 32 geri bildirimle `yenidenEgit()` çalıştırılır (`yeniSonuc == 0`), anlık görüntü kaydedilip yeniden yüklenir.
  2. Yeni oluşturulan bir `DayanismaMotoru` üzerinde `gunAyarla()` çağrılmadan (`gun_ == 0u`) veya dosyadaki `acilisGun`'den küçük bir günle `anlikYukle()` çağrılır.
  3. 4096 geri bildirim sınırı aşılıp `gbEkle()` en eski 1024 kaydı sildikten sonra kaydet-yükle yapılır; silinen kayıtlar arasında hâlâ açık bir talebin `RET`/`YARIDA` kaydı vardır.
- **Yanlış sonuç:**
  1. 603. satır `s.egitilenSonuc = 0` yaptığı için daha önce eğitilmiş tüm sonuçlar yeniden "yeni" sayılır (`yeniSonuc` 0'dan 32+'ya sıçrar) ve yeni sonuç gelmeden yeniden eğitim açılır (FG-11 / KS-8 tutarsızlığı).
  2. 575. satır `t.acilis = (std::min)(k.acilisGun, gun_)` yüzünden `gun_ == 0` iken tüm taleplerin açılış günleri sessizce `0`'a çekilir; sonradan `gunAyarla(700)` yapıldığında bekleme günleri 700 gün gibi hesaplanır.
  3. `t->denenen` dosyada ayrı saklanmayıp `a.geriBildirimler`'den yeniden kurulduğu için, `gbEkle()` ile düşmüş bir `RET`/`YARIDA` kaydının destekçisi kaydet-yükle sonrası unutulur ve aynı talebe tekrar önerilebilir (İş Kuralı 8).
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:575, 584-585, 603
        t.acilis = (std::min)(k.acilisGun, gun_);
        ...
        for (const GeriBildirim& g : a.geriBildirimler)
            if (g.talepNo == t.no && (g.sonuc == Sonuc::RET || g.sonuc == Sonuc::YARIDA)) t.denenen.sonaEkle(veri::ListeOgesi{g.ogrNo, 0u});
    ...
    s.egitilenSonuc = 0;                           // egitim siniri dosyada tutulmaz: hepsi yeni sayilir
```

---

### B-17 — `TALEP_EKLE` 12-bit kimlik çakışmasında mevcut profili eziyor; `ProfilEkleVeyaGuncelle` `ogrNo == 0` hatasını yutuyor; otomatik profil geri alınmıyor
- **Konum:** `src/uygulama/kontrol_birimi.cpp:142-161`, `src/uygulama/kontrol_birimi.cpp:290-298`
- **Önem:** `orta`
- **Somut girdi / durum:**
  1. Alt 12 biti aynı iki öğrenci (`1001` ve `5097 = 1001 + 4096`) kayıtlıyken `TALEP_EKLE` komutu `ogrId = 1001` ile çağrılır.
  2. `ogrId = 0` ile `TALEP_EKLE` veya `ProfilEkleVeyaGuncelle(0u, pkt)` çağrılır.
  3. Kayıtlı olmayan bir `ogrId` ile `TALEP_EKLE` ardından `GERI_AL` yapılır.
- **Yanlış sonuç:**
  1. `motor_.numaraBul(1001)` çakışma nedeniyle `0u` döndürür; `kontrol_birimi.cpp:291` bunu "profil yok" sanarak `ProfilEkleVeyaGuncelle(1001, ...)` çağırır ve mevcut `1001` öğrencisinin paket bayraklarını `0` ile ezer.
  2. `ogrNo == 0` için `ProfilEkleVeyaGuncelle` `profiller_` ve `l1_`'e `0` ekler, `motor_.destekciKaydet`'in `false` dönüşünü yok sayar ve `true` döner; `profiller_` ile `motor_` tutarsız hâle gelir.
  3. Kayıtlı olmayan öğrenci için otomatik açılan profil (`saat` tamamen boş) KS-2 ön koşuluna ("Öğrencinin profili kayıtlıdır") aykırıdır ve `GERI_AL` ile silinmez.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/kontrol_birimi.cpp:290-297
            std::uint32_t ogrNo = motor_.numaraBul(alan.ogrId);
            if (ogrNo == 0u) {
                PaketVerisi p = paket;
                p.bayrak = 0u;
                ProfilEkleVeyaGuncelle(alan.ogrId, asm_cekirdek::Paketle_ASM(p));
                ogrNo = alan.ogrId;
            }
```
```cpp
// src/uygulama/kontrol_birimi.cpp:159-161
    motor_.destekciKaydet(k, paket32); // false donusu denetlenmiyor
    l1_.Yaz(ogrNo, paket32);
    return true;
```

---

### B-18 — `sonrakiNo` geri almada sıfırlanmadığı için 4095 ekle-geri al sonrasında boş sistemde yeni talep açılamıyor
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:218-224`, `src/uygulama/dayanisma_motoru.cpp:428-433`
- **Önem:** `orta`
- **Somut girdi / durum:** Art arda 2 talep açılıp ikisi de `geriAl()` ile geri alınır (`sonrakiNo` 2'de kalır) ve bu işlem 4095 kez tekrarlanır.
- **Yanlış sonuç:** `geriAl()` `Is::EKLE` dalında talebi `s.talepler`'den siler fakat `s.sonrakiNo`'yu geri çekmez; `talepAc()` de yalnızca `s.sonrakiNo`'dan ileri tarar. Sistemde 0 talep bulunduğu hâlde `s.sonrakiNo > 4095` olduğunda `"Talep numarası sınırı (4095) doldu."` hatası verilerek yeni talep açılması kalıcı olarak engellenir (ancak kaydet-yükle ile `sonrakiNo = 1` sıfırlanır).
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:218-223
    std::uint32_t no = istenen;
    if (no == 0u) {
        while (s.sonrakiNo <= MAKS_TALEP_NO && s.talepler.varMi(s.sonrakiNo)) ++s.sonrakiNo;
        no = s.sonrakiNo;
    }
    if (no > MAKS_TALEP_NO) { hata_ = "Talep numarası sınırı (4095) doldu."; return 0u; }
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:428-433
    if (u.tur == Is::EKLE) {
        s.talepler.sil(u.talepNo);
        s.acik.sil(u.talepNo);
        ozet = ad + " silindi.";
        return true;
    }
```

---

### B-19 — `olcum_yz.cpp` ve `davranis.cpp` ölçüm/karşılaştırma kusurları: tek model seçimi, yarım kalan duyarlılık parametresi ve deterministik indeks eşitlik kırma
- **Konum:** `test/olcum_yz.cpp:30-35`, `test/olcum_yz.cpp:54-56`, `test/olcum_yz.cpp:72-88`, `src/simulator/davranis.cpp:118-126`, `src/simulator/davranis.cpp:164`
- **Önem:** `orta`
- **Somut girdi / durum:** `olcum_yz` ölçüm programı çalıştırıldığında:
  1. YZ-6 / YZ-10 (`olcum_yz.cpp:75`) ve varsayım duyarlılığı (`olcum_yz.cpp:87`) için 5 model yerine yalnızca tek model (`m[en]`) çalıştırılır.
  2. Duyarlılık tablosundaki `"gorev etkisi 2 kat"` (`{1, 1, .5, 1}`) satırı çalıştırılır.
  3. `Int8Donustur(m[i], dg)` `false` döndürdüğünde yürütme devam eder.
  4. `EN_YAKIN`, `KOD_FARKI` veya `GECMIS_ORAN` yönteminde iki veya daha fazla adayın puanı eşit olur (ör. aynı binada `mesafe == 0` veya yeni destekçilerde `64 * 64`).
  5. `Fark()` 30 kampüs için `%95 GA` hesaplar.
- **Yanlış sonuç:**
  1. Analiz 2.4.8 ("en az 5 farklı rastgelelik tohumuyla ölçülecektir") ve 3.6.11 ("Her ağ üç başlangıç tohumuyla eğitilmiştir") ile uyumsuzdur; YZ-6/YZ-10 ve duyarlılık sonuçları yalnızca tek başlangıç tohumuna (`m[en]`) dayanır.
  2. `davranis.cpp:118` `gorevEki`'ni `pKabul`'e eklerken `pTamam` (`davranis.cpp:126`) `-0.6 * max(0, aktifGorev - 2)` sabitini değiştirmez; dolayısıyla `"gorev etkisi 2 kat"` senaryosu tamamlama üzerindeki görev etkisini ikiye katlamaz.
  3. `olcum_yz.cpp:55` başarısız `Int8Donustur` sonucunu yalnızca ekrana yazar, modeli elemez; `en` yalnızca kayan nokta `hata[i]` ile seçildiğinden int8 dönüşümü bozuk bir model seçilebilir.
  4. `davranis.cpp:164` `if (d > ed)` ile tüm eşitlikleri hep en küçük destekçi indeksine (`0, 1, ...`) verir; bu, eşitliğin çok sık olduğu sabit yöntemlerde (özellikle `EN_YAKIN`, `GECMIS_ORAN`) yükü yapay biçimde küçük indeksli destekçilerde toplar.
  5. `Fark()` `df = 29` için `t = 2.045` yerine `1.96` çarpanını kullanarak güven aralığını ~%4 daraltır; ayrıca tablo satırı birleşik (micro) oran (`kr / t`) basarken `Fark()` kampüs ortalaması (macro) farkını hesaplar.
- **Kanıtlayan kod alıntısı:**
```cpp
// test/olcum_yz.cpp:34, 55, 75, 86-87
    std::printf("  fark %-34s %+.4f  %%95 GA +-%.4f\n", ad, o, 1.96 * std::sqrt(v / n));
    ...
    Paralel(5, [&](int i) { ... if (!yz::Int8Donustur(m[i], dg)) std::printf("int8 HATASI\n"); m[i].surum = 1u; });
    ...
    Paralel(5 * TN, [&](int i) { ... a.model = &m[en]; r[static_cast<std::size_t>(i)] = simulator::Calistir(a); });
    ...
    const std::pair<const char*, simulator::Varsayim> V[] = { ..., {"gorev etkisi 2 kat", {1, 1, .5, 1}}, ... };
    for (auto& v : V) { const auto t = ilk(TD, 12, m[en], v.second); ... }
```
```cpp
// src/simulator/davranis.cpp:118, 126, 164
        z -= (0.5 + A.varsayim.gorevEki) * q.k.aktifGorev;
        ...
        double z = 1.2 + q.guven - 0.6 * (std::max)(0, q.k.aktifGorev - 2); // gorevEki uygulanmiyor
        ...
            if (d > ed) { ed = d; en = i; }
```

---

### B-20 — `.bin` sürüm 2 dosya biçimi ve kayıt boyutları analiz 3.2.2 / 3.2.3 / 6.5.7 ile uyuşmuyor
- **Konum:** `src/kalicilik/kalicilik_v2.h:14-18`, `src/kalicilik/kalicilik_v2.cpp:433-533`, `src/kalicilik/kalicilik_v2.cpp:733-741`
- **Önem:** `orta`
- **Somut girdi / durum:** Herhangi bir sürüm 2 `.bin` dosyası serileştirildiğinde veya çözüldüğünde.
- **Yanlış sonuç:** Kodun ikili düzeni analiz metnindeki (3.2.2, 3.2.3) sözcük tablolarından üç noktada farklıdır:
  - **Talep kaydı:** Analiz 3.2.2'de **12 bayt (3 sözcük)** (`komut, paket, bekleme günü`), kodda **24 bayt (6 sözcük)** (`komut32, paket32, acilisGun, ogrNo, destekciNo, geriBildirimSirasi`).
  - **Model kaydı:** Analiz 3.2.2–3.2.3'te **196 bayt (49 sözcük)** (yalnızca tam sayı), kodda **776 bayt (194 sözcük)** (49 tam sayı + 145 IEEE-754 float).
  - **Geri bildirim sözcük 2:** Analiz 3.2.3'te yalnızca `Sonuç (0..2)`, kodda alt 8 bitte `sonuc (0..3, BEKLIYOR=3 dahil)` ve 15–8. bitlerde `kategori (0..15)`.
  Bu nedenle analiz 6.5.7'deki ~137 KB dosya boyutu tahmini yerine 200 destekçi + 1000 talep + 4096 geri bildirim + 2 model yaklaşık 151 KB tutar.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/kalicilik/kalicilik_v2.h:14-18
constexpr std::size_t PROFIL_SOZCUK = 2u;
constexpr std::size_t TALEP2_SOZCUK = 6u;
constexpr std::size_t DESTEKCI_SOZCUK = 11u;
constexpr std::size_t GERIBILDIRIM_SOZCUK = 7u;
constexpr std::size_t MODEL_SOZCUK = 194u;        // 49 tam sayi + 145 kayan nokta
```

---

### B-21 — `gun_` daraltması (`uint16_t`), geriye tarih ayarlama ve 2019 öncesi sistem saatinde taşma/UB
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:128`, `src/uygulama/dayanisma_motoru.cpp:161`, `src/uygulama/dayanisma_motoru.cpp:357`, `src/uygulama/kontrol_birimi.cpp:16-24`
- **Önem:** `dusuk`
- **Somut girdi / durum:**
  1. `motor.gunAyarla(65535u)` iken `sec()` çağrılır (veya `gun_ >= 65536u`).
  2. Talep `gun_ = 100` iken açılıp sonra `motor.gunAyarla(90)` çağrılır.
  3. Sistem saati 30 Aralık 2019'dan öncesine ayarlıyken `KontrolBirimi` oluşturulur (`BugunGunu()`).
- **Yanlış sonuç:**
  1. `static_cast<std::uint16_t>(65535u)` `GUN_YOK (0xFFFFu)` değerini yazar; `SonYediGunKabul` bunu "kabul yok" sayarak haftalık sınır denetimini atlar (`gun_ >= 65536u` ise mod 65536 sarılır).
  2. `gun - t.acilis` işaretsiz çıkarımı alttan taşar ve `static_cast<int>` ile negatif `bekleme` (`-10`) üretir; bu da `OncelikPuani_ASM` puanını düşürür.
  3. `std::difftime(...)` negatif olduğunda `static_cast<std::uint32_t>(negatif_double)` C++ standardına göre tanımsız davranıştır (UB).
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:128, 357
        g.bekleme = static_cast<int>(gun - t.acilis);
        ...
    d->k.kabulGun[1] = static_cast<std::uint16_t>(gun_);
```
```cpp
// src/uygulama/kontrol_birimi.cpp:23
    return static_cast<std::uint32_t>(std::difftime(std::mktime(&y), std::mktime(&b)) / 86400.0 + 0.5);
```

---

### B-22 — `KontrolBirimi` konsolda uyum puanını koşulsuz yazdırıyor (Kural 10 / 3.7.1) ve `GERIBILDIRIM` geçersiz durum kodlarını maskeliyor
- **Konum:** `src/uygulama/kontrol_birimi.cpp:190-194`, `src/uygulama/kontrol_birimi.cpp:342-352`
- **Önem:** `dusuk`
- **Somut girdi / durum:**
  1. Konsol akışında `ONER` veya `ESLESTIR` komutu çalıştırılır.
  2. `GERIBILDIRIM` komutu 4-bitlik durum alanında geçersiz `durum = 4` (veya `3`, `5`, `6`) değeriyle çağrılır.
- **Yanlış sonuç:**
  1. `OneriYazdir` 191. satırda sayısal `puan=X/255` bilgisini sunum/öğrenci ayrımı yapmaksızın her öneride yazdırır (analiz 2.1.1.6 Kural 10 ve 3.7.1: öğrenci ekranında yüksek/orta/düşük uyum gösterilir, sayısal puan yalnızca sunum modunda yer alır).
  2. `const std::uint8_t d = alan.durum & 3u;` nedeniyle geçersiz `durum = 4` sessizce `0` (RET), `5 → YARIDA`, `6 → TAMAM` olarak yürütülür; `durum = 3` (`BEKLIYOR`) ise başarısız olmasına karşın 350. satırdaki üçlü ifade yüzünden özet/günlüğe `" tamam KAYDEDILEMEDI"` yazar.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/kontrol_birimi.cpp:191
        os << "  " << (i + 1) << ". oneri: Ogrenci #" << k.ogrNo << "  puan=" << k.puan << "/255  mesafe=" << k.mesafe
```
```cpp
// src/uygulama/kontrol_birimi.cpp:344-350
            const std::uint8_t d = alan.durum & 3u;
            basarili = d == 0u ? motor_.reddet(alan.kaynakId, motor_.numaraBul(alan.ogrId))
                               : (d <= 2u && motor_.sonuclandir(alan.kaynakId, d == 2u));
            ...
            ozetAkisi << "Talep#" << alan.kaynakId << (d == 0u ? " ret" : d == 1u ? " yarida" : " tamam") << (basarili ? "" : " KAYDEDILEMEDI");
```

---

### B-23 — `sinavGun` 7. biti serileştirmede sessizce kesiliyor; `destekciKaydet` geçersiz `saat[2]` üst bitlerini ve `deneyim > 15` değerlerini engellemiyor
- **Konum:** `src/kalicilik/kalicilik_v2.cpp:173-191`, `src/kalicilik/kalicilik_v2.cpp:447-450`, `src/uygulama/dayanisma_motoru.cpp:190-196`
- **Önem:** `dusuk`
- **Somut girdi / durum:**
  1. `DestekciKaydi::sinavGun = 0x80` ile `serilestir2()` → `coz2()` çalıştırılır.
  2. `destekciKaydet()` çağrısında `k.saat[2] = 0x00010000u` veya `k.deneyim[0] = 20u` verilir, ardından `Kaydet()` çağrılır.
- **Yanlış sonuç:**
  1. `anlik2AlanlariniDogrula()` `sinavGun >= 128` değerini reddetmez; `serilestir2()` `& 0x7Fu` ile 7. biti sessizce düşürdüğünden çözülen kayıt kaynakla eşleşmez.
  2. `destekciKaydet()` `saat[2]` üst 16 bitini ve `deneyim <= 15` sınırını denetlemez; `OrtakSaat_ASM` bu geçersiz bitleri gerçek ortak saat gibi sayar ve ardından `Kaydet()` çağrıldığında `serilestir2()` `AlanHatasi` ile başarısız olur.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/kalicilik/kalicilik_v2.cpp:447-450
        const std::uint32_t w4 =
            (static_cast<std::uint32_t>(d.yetkinlik) << 16u) |
            ((static_cast<std::uint32_t>(d.sinavGun) & 0x7Fu) << 9u) |
            static_cast<std::uint32_t>(d.aktifGorev);
```
```cpp
// src/uygulama/dayanisma_motoru.cpp:190-196
bool DayanismaMotoru::destekciKaydet(const DestekciKaydi& k, std::uint32_t paket32) {
    if (k.ogrNo == 0u) { hata_ = "Öğrenci numarası 0 olamaz."; return false; }
    if (k.tamam > k.kabul || k.kabul > k.oneri) { hata_ = "Destekçi sayaçları tutarsız."; return false; }
    const Destekci d{k, paket32};
```

---

### B-24 — `test/test_motor.cpp` içindeki yanlış senaryolu `C = 0` testi, atlanabilen FG-12 testi ve temizlenmeyen paylaşımlı dosyalar
- **Konum:** `test/test_motor.cpp:17`, `test/test_motor.cpp:54-71`, `test/test_motor.cpp:216`, `test/test_motor.cpp:220-249`
- **Önem:** `dusuk`
- **Somut girdi / durum:** `test_motor` çalıştırıldığında.
- **Yanlış sonuç:**
  1. 17. satırdaki yardımcı `D(no, yetkinlik, saat = 0xFFFFFFFFu)` varsayılan olarak 32 boş saat atar; 54. satırda `D(1u, 0)` kullanıldığı için 68. satırdaki `"gorev siniri ve Boole kapisi (saat yok, bolge farkli)"` testi gerçekte `C = 0` durumunu değil `C = 1, D = 1, A = 0` durumunu (70. satırla aynı durumu) test eder; `C = 0` hiç sınanmaz.
  2. 216. satırda `if (s.kabulEdildi) K(m.modelGeri() ...)` yalnızca aday kabul edilirse çalışır; aday reddedilirse FG-12 hiç test edilmeden test başarılı biter.
  3. 220, 234 ve 246. satırlar doğrudan paylaşımlı `veri/test_motor.log`, `veri/test_motor.bin` ve `veri/test_motor_v1.bin` yollarını kullanır (`Kaydet` ayrıca varsayılan `veri/yedek/` dizinine yedek yazar) ve çıkışta silmez (analiz 4.0: "Dosyaya yazan testler farklı geçici klasör kullanacaktır.").
- **Kanıtlayan kod alıntısı:**
```cpp
// test/test_motor.cpp:54, 66-70
    m.destekciKaydet(D(1u, 0), asm_cekirdek::Paketle_ASM(P(0, 0, 0))); // saat[0] = 0xFFFFFFFFu!
    ...
    yz::DestekciKaydi sinav = D(4u, 1 << 2); sinav.sinavGun = 1 << 1;
    m.destekciKaydet(sinav, asm_cekirdek::Paketle_ASM(P(0, 0, 3)));
    K(!m.oner(r, t) && r.elenen.gorevSiniri == 1 && r.elenen.uygunluk == 1, "gorev siniri ve Boole kapisi (saat yok, bolge farkli)");
```
```cpp
// test/test_motor.cpp:216
    if (s.kabulEdildi) K(m.modelGeri() && m.model().surum == 1u && m.model().w1[0][0] == onceki.w1[0][0] && !m.modelGeri(), "FG-12 onceki surume donulur");
```

---

### B-25 — Analiz metni ile kod arasındaki diğer mimari/işlevsel farklar (ReLU/ölçekleme yeri, kırpılma oranı, `haftalikSinir >= 3`)
- **Konum:** `src/yapay_zeka/uyum_agi.cpp:220-264`, `src/yapay_zeka/adaylar.cpp:18-23`, `src/simulator/davranis.cpp:143`
- **Önem:** `dusuk`
- **Somut girdi / durum:** (a) `AgPuanla()` çalıştırıldığında; (b) `Int8Donustur()` çalıştırıldığında; (c) Simülatörde `SimAyar::haftalikSinir = 3` verildiğinde (analiz 3.6.7 tablosundaki "3 görev" satırı).
- **Yanlış sonuç:**
  1. Analiz 3.2 tablosunda `Bias ekleme, ReLU, ölçekleme` KDA-S dizi çıkış birimine atanmışken, `SistolikDizi` yalnızca bias eklemeli matris çarpımı yapar; `GizliOlcek` (ReLU + yeniden ölçekleme) ve `SigmoidTablo` `uyum_agi.cpp:261-264`'te x86 üzerinde çalışır.
  2. Analiz 3.6.9 gizli katman 127'ye kırpılma oranının raporlanacağını belirtir; `Int8Donustur` bunu ölçmez ve raporlamaz.
  3. `DestekciKaydi::kabulGun` yalnızca son 2 günü sakladığından `SonYediGunKabul` en fazla `2` dönebilir; bu nedenle `A.haftalikSinir = 3` (veya daha büyük bir sınır) sınırsızla birebir aynı davranır.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/yapay_zeka/adaylar.cpp:18-23
int SonYediGunKabul(const DestekciKaydi& d, std::uint32_t gun) {
    int n = 0;
    for (std::uint16_t k : d.kabulGun) // yalnizca 2 eleman -> en fazla 2 doner
        if (k != GUN_YOK && k <= gun && gun - k < 7u) ++n;
    return n;
}
```
```cpp
// src/yapay_zeka/uyum_agi.cpp:260-264
    for (int i = 0; i < n * H; ++i) h[i] = GizliOlcek(m, a[i]);
    is.katman = 1; is.giris = H; is.cikis = 1;
    if (dizi.calistir(kda_s::IsPaketle(is), h, m.w2, &m.q2, z) != kda_s::Hata::YOK) return false;
    for (int i = 0; i < n; ++i) puan[i] = SigmoidTablo(m, z[i]);
```

---

## Şüpheli Bulgular

Aşağıdaki noktalar mevcut iç çağırıcılar veya varsayılan veriyle doğrudan tetiklenmeyen, ancak dış çağrılarda, gelecekteki değişikliklerde veya yoruma açık noktalarda sorun çıkarabilecek durumlardır:

### S-01 — `listele()` ve `rota()` zıt yönlerde Dijkstra çalıştırıyor
- **Konum:** `src/uygulama/dayanisma_motoru.cpp:131`, `src/uygulama/dayanisma_motoru.cpp:458`
- **Durum ve etki:** `listele()` talep binasından destekçi binasına (`uzakliklar(g.paket.bina, ...)`), `rota()` ise destekçi binasından talep binasına (`dijkstra(destekci.bina, p.bina, ...)`) en kısa yolu hesaplıyor. Mevcut kampüs grafları tüm kenarları yönsüz (`yonsuz = true`) eklediğinden bugün aynı sonucu verir; ancak `KampusGrafi::kenarEkle(..., yonsuz = false)` ile tek yönlü yol eklenirse önerilen mesafe ile çizilen rota (hatta ulaşılabilirlik) çelişir.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/uygulama/dayanisma_motoru.cpp:131 ve 458
const int* m = uzakliklar(g.paket.bina, (g.paket.bayrak & BAYRAK_REFAKAT) != 0u);
...
return ic_->graf.dijkstra(asm_cekirdek::Coz_ASM(d->paket).bina, p.bina, yol, (p.bayrak & BAYRAK_REFAKAT) != 0u);
```

### S-02 — Simülatörde `S.yukPayi` ısınma (`isinma = 30`) günlerindeki tamamlamaları da kapsıyor
- **Konum:** `src/simulator/davranis.cpp:254-257`, `src/simulator/davranis.cpp:275-281`
- **Durum ve etki:** `S.talep` ve `S.karsilanan` yalnızca `t.acilis >= A.isinma` taleplerini sayarken, `S.yukPayi` tüm 120 günün kümülatif `q.k.tamam` değerlerinden hesaplanıyor. Tüm yöntemler aynı ısınma penceresini paylaştığından karşılaştırmayı bozmaz, ancak ilk 30 günkü başlangıç (soğuk başlatma) dağılımı kararlı hâldeki YZ-10 yük payını bir miktar yumuşatabilir.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/simulator/davranis.cpp:275-280
    std::vector<std::uint32_t> is;
    double top = 0.0, ust = 0.0;
    for (const Kisi& q : D.kisi) { is.push_back(q.k.tamam); top += q.k.tamam; }
    std::sort(is.begin(), is.end(), std::greater<std::uint32_t>());
    for (int i = 0; i < DESTEKCI / 10; ++i) ust += is[static_cast<std::size_t>(i)];
    S.yukPayi = top > 0.0 ? ust / top : 0.0;
```

### S-03 — Halka açık yapay zeka ve simülatör fonksiyonlarında savunmasız sınır/boş işaretçi parametreleri
- **Konum:** `src/yapay_zeka/adaylar.cpp:8-15, 32`, `src/yapay_zeka/uyum_agi.cpp:159, 166`, `src/yapay_zeka/yeniden_egitim.cpp:22`, `src/simulator/davranis.cpp:151, 160`
- **Durum ve etki:** Mevcut iç çağırıcılar geçerli değerler geçirdiği için doğrudan tetiklenmez; ancak dışarıdan çağrılırsa:
  - `Olcek127(deger, ust)` `ust <= 0` için sıfıra bölme yapar.
  - `Oran127(basari, deneme)` `basari > deneme` için `> 127` değerini `int8_t`'ye taşırır.
  - `AdayDegerlendir` `t.saat == nullptr` için boş işaretçi okur.
  - `AgEgit` `ayar.grup <= 0` için sonsuz döngü/taşma yapar; `dogrulama.empty()` iken hiçbir ağırlık güncellemesini kaydetmez (`h < 0.0` daima yanlış).
  - `YenidenEgit` `ayar.agirlik < 0` için işaretsiz sarma (`std::bad_alloc`) üretir.
  - `Calistir` `A.secim` `UYUM_KAYAN`/`UYUM_INT8` iken `A.model == nullptr` için boş işaretçi okur.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/yapay_zeka/adaylar.cpp:8-15, 32
std::int8_t Olcek127(int deger, int ust) {
    const int d = deger < 0 ? 0 : (deger > ust ? ust : deger);
    return static_cast<std::int8_t>((d * 254 + ust) / (2 * ust));
}
...
    for (int i = 0; i < 3; ++i) ortak += asm_cekirdek::OrtakSaat_ASM(t.saat[i], d.saat[i]);
```
```cpp
// src/yapay_zeka/uyum_agi.cpp:159, 166
    double enHata = AgKayip(m, dogrulama);
    ...
        for (std::size_t bas = 0u; bas < sira.size(); bas += static_cast<std::size_t>(ayar.grup)) {
```

### S-04 — `AgEgit` ağırlık küçültmeyi bias'lara da uyguluyor; `olcum_yz.cpp` doğrusal taban çizgisini ölçmüyor
- **Konum:** `src/yapay_zeka/uyum_agi.cpp:171-174`, `test/olcum_yz.cpp:69-70`
- **Durum ve etki:** `AgEgit` `ayar.kucultme * p.v[k]` terimini 9 bias parametresine (`b1`, `b2`) de uygular (`1e-4` küçük olduğundan pratik etkisi muhtemelen ihmal edilebilir). Ayrıca `olcum_yz.cpp` analiz 3.6.7'deki `"Doğrusal model (gizli katman yok)"` kıyas satırını içermediğinden C++ sürümünde gizli katmanın net katkısı raporlanmaz.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/yapay_zeka/uyum_agi.cpp:171-174
            for (int k = 0; k < PARAMETRE; ++k) {
                hiz.v[k] = ayar.momentum * hiz.v[k] - ayar.ogrenme * (gr.v[k] / n + ayar.kucultme * p.v[k]);
                p.v[k] += hiz.v[k];
            }
```

### S-05 — `UyumModeli::tohum` alanının semantik tutarsızlığı
- **Konum:** `src/yapay_zeka/baslangic_model.cpp:7`, `test/olcum_yz.cpp:39, 55`, `src/yapay_zeka/yeniden_egitim.cpp:25`
- **Durum ve etki:** Analiz 3.2.3 model kaydında sözcük 1'i `"Veri tohumu"` olarak tanımlar. `olcum_yz.cpp` başlangıç modeline ağırlık başlatma tohumunu (`1..5`, `baslangic_model.cpp:7`'de `m.tohum = 1u`) yazarken, `yeniden_egitim.cpp:25` aynı alana simülatör veri tohumunu (`40000u + 100u * mevcut.surum`) yazar.
- **Kanıtlayan kod alıntısı:**
```cpp
// src/yapay_zeka/baslangic_model.cpp:7
    m.surum = 1u; m.tohum = 1u;
// src/yapay_zeka/yeniden_egitim.cpp:25
    aday.tohum = t;
```

### S-06 — `src/yapay_zeka/*.cpp` dosya kapsamı sınırlaması
- **Durum ve etki:** Ortamda dizin listeleme aracı bulunmadığından ve terminal komutları yasak olduğundan `src/yapay_zeka/` dizinindeki kaynak dosyalar başlık sözleşmeleri ve `#include` bağlantıları üzerinden tespit edilmiştir (`adaylar.cpp`, `uyum_agi.cpp`, `yeniden_egitim.cpp`, `baslangic_model.cpp`). Bu dört dosya tüm `src/yapay_zeka/*.h` bildirimlerini eksiksiz karşılamaktadır; ancak bu başlıklar dışında eklenmiş bağımsız bir `.cpp` dosyası varsa inceleme dışında kalmış olabilir.
