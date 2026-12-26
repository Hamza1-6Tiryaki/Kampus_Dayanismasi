# Dosyadan toplu veri yükleme

Programda **Dosyadan Veri Yükle…** düğmesine basıp dosyaları seç. Öğrenci ve talep dosyasını Ctrl ile birlikte seçebilirsin; program önce öğrencileri yükler.

Bu klasördeki `ogrenciler.csv` ve `talepler.csv` sentetik örnektir. Kendi verin için bunları Excel'de açıp değiştir ve **Farklı Kaydet → CSV UTF-8** ile kaydet. `.xlsx` doğrudan yüklenmez.

## Öğrenci dosyası

| Sütun | Değer | Zorunlu |
|---|---|---|
| `ogrenci_no` | En çok 9 basamaklı sayı | Evet |
| `bina` | 0–8 (veya B0–B8) | Evet |
| `donem` | 1–12 | Evet |
| `yetkinlik` | `kitap`, `lab`, `not`, `mentorluk`, `yemek`, `refakat`; birden fazlaysa `kitap \| not`; `hepsi`; yoksa `-` | Evet |
| `bos_saat` | `Pzt 08-12 \| Çar 13-17`; günler Pzt–Cum, saatler 8–24; `hepsi`; boş bırakılırsa boş saati yok sayılır | Evet |
| `sinav_gunu` | `Sal` veya `Sal \| Per` | Hayır |
| `lab_yetkisi` | `evet` / `hayır` | Hayır |
| `teklif`, `kabul`, `tamamlanan` | Geçmiş sayıları; tamamlanan ≤ kabul ≤ teklif | Hayır |
| `deneyim` | Tamamlananların konusu: `not:3 \| lab:1` | Hayır |

Kayıtlı bir öğrenci dosyada yeniden geçerse profili güncellenir, geçmişi korunur.

## Talep dosyası

| Sütun | Değer | Zorunlu |
|---|---|---|
| `ogrenci_no` | Kayıtlı bir öğrenci | Evet |
| `kategori` | Yukarıdaki altı addan biri | Evet |
| `aciliyet` | 1–15 | Evet |
| `bina` | 0–8 | Evet |
| `donem` | 1–12 | Hayır |
| `bekleme_gunu` | Talep kaç gün önce açıldı | Hayır |

Aynı talep dosyası iki kez eklenirse talepler de iki kez açılır.

## Kurallar

- Ayırıcı noktalı virgül, virgül veya sekme olabilir. Sütun sırası önemli değildir.
- Hatalı satır atlanır; sonuç penceresi satır numarasını ve nedenini gösterir.
- En fazla 4.095 talep tutulabilir (12 bitlik talep numarası).
- Örnekler 20.000 öğrenci ve 4.000 talep içerir; geçmişler uydurmadır. Yalnız geçmişi yeniden yazmak için: `python -X utf8 uret.py gecmis`. Başka sayıda üretmek için (mevcut örneklerin üzerine yazar): `python -X utf8 uret.py 500 300`

**Açılışta yükleme:** Grafik program açılırken bu klasördeki `ogrenciler.csv` ve `talepler.csv` dosyalarını kendiliğinden ekler. Klasör programın yanında veya en çok üç üst klasörde aranır. Programı başka bilgisayara taşırken `ornek_veri` klasörünü de yanına koy.
