# GERÇEKLEŞTİRME VE TEST RAPORU

Bu rapor, Sistem Analizi ve Tasarımı belgesinde anlatılan sistemin uygulama ve ölçüm sonuçlarını verir. Test, gereksinim ve hedef kodları (T, YZ, FG, NG, H) o belgede tanımlıdır; üç haneli bölüm numaraları da o belgeye aittir.

## 1. UYGULAMANIN DURUMU

Uygulama tamamlanmıştır. Aşağıdaki sonuçlar çalışan C++ sürümünden alınmıştır.

**Gereksinimlerin son durumu**

| Gereksinim | Durum | Kanıt |
|---|---|---|
| FG-01 – FG-03 | Tamam | Hesabım ve Yardım İste ekranları, `test_gui` |
| FG-04, FG-05 | Tamam | T-03, T-10, T-22 |
| FG-06 – FG-09 | Tamam | T-17, T-18, `test_motor` |
| FG-10, FG-13 | Tamam | YZ-8: 297 geri almanın tamamı önceki duruma bayt bayt döndü |
| FG-11, FG-12 | Tamam; yeniden eğitimin ek kazancı yok | YZ-7 ve bölüm 4 |
| FG-14 | Tamam | T-21, YZ-4, YZ-9 |
| FG-15, FG-16 | Tamam | YZ-1, KDA-S ekranı, bölüm 5 |
| FG-17 | Tamam | Bekleme sırasının uzunluğu konsol istatistiklerinde, başa sarma T-07'de; dairesel liste yalnız testlerde (T-08) |
| FG-19 | Tamam | Dosya seçme penceresi, `test_gui` |
| FG-20 | Tamam; gerçek öğrenci mesajıyla denenmedi | YZ-11, bölüm 3 |
| FG-21, FG-22 | Tamam | YZ-12: `test_anlam`, `test_gui` |
| FG-23 | Tamam; şifre yok | `test_gui`: başkasının teklifi cevaplanamıyor |
| FG-24 – FG-28 | Tamam | `test_gui`: üstlenme, uygun işler, tamamlananlar, bildirim ve onay, talep arama |
| FG-18 | Yapılmadı | İsteğe bağlıydı; eğitim grafiği arayüze eklenmedi |

Kaynak kod Git ile izlenmektedir. Arayüz, `.bin` sürüm 2 ve bağımsız testler Antigravity; sürüm 3, hesap çekirdeği, simülatör, Anlam Ağı ve eşleştirme motoru Claude Code yardımıyla geliştirilmiştir. Anlam Ağı'nın doğal eğitim ve sınav cümleleri, kod gösterilmeden Antigravity üzerinden farklı modellere yazdırılmıştır. İki araç birbirinin kodunu sınamış, bütün parçalar birlikte derlenip test edilmiştir.

## 2. TEST SONUÇLARI

**Win32 test programlarının sonuçları**

| Program | Kapsam | Geçen | Kalan |
|---|---|---|---|
| `test_faz1_agy` | Assembly çekirdeği | Tamamı | 0 |
| `test_veri_yapilari` | MYM203 yapıları | 1.194 | 0 |
| `test_kabul` | T-01 – T-16 ve dayanıklılık | 17 | 0 |
| `test_derleyici_opt`, `test_pipeline` | KDA-32 | 144 ve tamamı | 0 |
| `test_kalicilik_log` | Sürüm 1 dosyası ve günlük | 45 | 0 |
| `test_kalicilik_v2` | Sürüm 2 ve 3 dosyaları | 114 | 0 |
| `test_kda_s` | KDA-S ve yeni Assembly yordamları | 1.070 | 0 |
| `test_motor` | Talepten geri bildirime bütün akış ve geçmişten öğrenme | 1.897 | 0 |
| `test_anlam` | Anlam Ağı, kelime kuralları, teklif, ret, geri alma, dosyadan dönen teklif ve kapatma testi | 32 | 0 |
| `test_gui` | Düğmeler, cümleden talep, dosyadan yükleme, kayıt, giriş ve hesap, üstlenme, talep arama, otomatik eşleştirme, açılış verisi, günlük, 40.000 rastgele tıklama | 111 | 0 |

Derleme `/W4` düzeyinde uyarısızdır. `test_kda_s`, KDA-S'nin kaynak kodu görülmeden yalnızca analiz belgesindeki tasarımdan yazılmıştır ve ilk çalıştırmada geçmiştir.

Testlerin gerçekten hata yakaladığını görmek için koda bilerek yedi hata yerleştirilmiştir. Altısı ilk denemede yakalanmıştır. Kaçan hata yedi günlük görev sınırının son günüyle ilgiliydi; bunun için yeni bir sınır testi eklenmiş ve hatayı yakaladığı doğrulanmıştır. Güncel ağ eklendikten sonra geçmiş, dosya ve çıkarım koduna sekiz hata daha yerleştirilmiş, sekizi de yakalanmıştır. Kendiliğinden eşleştirme kurallarına yerleştirilen üç hata da yakalanmıştır.

Sürüm 2 dosyasının açılması, ağ değişmeden önceki programla üretilen gerçek bir dosyayla sınanmıştır.

## 3. YAPAY ZEKA ÖLÇÜMLERİ

Ölçümler, eğitimde kullanılmayan 30 sanal kampüste yapılmıştır. İlk 16-8-1 ağı da aynı kampüslerde ölçülmüştü; sabit yöntemlerin sonuçları bire bir aynı çıktığından iki ağ doğrudan karşılaştırılabilir. Güncel ağ 941.571 öneriyle eğitilmiştir. Beş farklı başlangıçtan doğrulama hatası en düşük olan model seçilmiştir.

**YZ-2: İlk önerilen adayın ortalama başarı olasılığı (C++)**

| Yöntem | Başarı |
|---|---|
| Rastgele | %37,8 |
| Bina kodu farkı | %48,9 |
| En kısa mesafe | %48,9 |
| Geçmiş oranı en yüksek aday | %58,1 |
| İlk Uyum Ağı (16-8-1, 42.317 örnek) | %66,9 |
| **Güncel Uyum Ağı (32-32-2), int8** | **%68,3** |
| Üst sınır | %77,0 |

Beş modelin sonuçları %68,2 ile %68,4 arasındadır. Bu ölçümde kişilerin geçmişi rastgele seçimlerle oluşur. Kayan noktalı ve int8 sürümlerin farkı 0,1 puandan küçüktür; 2 puanlık sınır sağlanmıştır.

**YZ-6 ve YZ-10: Sistemin tamamı (C++)**

| Destekçi seçimi | Karşılanan talep | Refakat | Yük payı |
|---|---|---|---|
| En yakın | %74,6 | %87,7 | %31 |
| İlk Uyum Ağı, haftada 2 görev | %77,7 | %88,9 | %58 |
| Güncel Uyum Ağı, sınırsız | %79,5 | %89,8 | %82 |
| **Güncel Uyum Ağı, haftada 2 görev** | **%79,0** | **%89,9** | **%55** |
| Güncel Uyum Ağı, haftada 1 görev | %77,7 | %89,0 | %32 |

Uyum Ağı, karşılanan talepleri en yakın yöntemine göre 4,4 puan artırmıştır (%95 güven aralığı ±0,5). İlk ağda bu kazanç 3,1 puandı. Refakat taleplerindeki artış 2,3 puandır (±0,9). İki yöntem aynı taleplerle ve aynı rastlantı değerleriyle karşılaştırılmıştır.

Kazanç, Python ön denemesindeki 6,0 puandan düşüktür. Ön denemede kişilerin boş saatleri gerçekçi olmayan biçimde azdı. Boş saatler artınca "en yakın" yöntemi de daha sık başarılı olmaktadır. Geçerli sonuç 4,4 puandır.

YZ-10 sağlanmıştır: %55, %60 sınırının altındadır. Haftada 2 görev sınırı, sınırsız duruma göre karşılanan talepte 0,5 puan (±0,3) kayba yol açar; yükü dengelemek için bu kayıp kabul edilmiştir. Haftada 1 görev sınırı payı %32'ye indirir, ancak kaybı 1,8 puana çıkarır.

**Varsayımlar değiştiğinde ilk öneri başarısı (C++)**

| Değişen varsayım | En yakın | Geçmiş oranı | Uyum Ağı | Üst sınır |
|---|---|---|---|---|
| Temel kurallar | %49,0 | %58,7 | %67,9 | %76,6 |
| Yürüme toleransı 3 kat | %48,8 | %65,5 | %69,8 | %78,5 |
| Yürüme toleransı yarı | %48,7 | %49,7 | %64,8 | %73,7 |
| Kişilik farkı yarı | %50,4 | %51,4 | %63,9 | %70,0 |
| Kişilik farkı 2 kat | %45,5 | %70,8 | %76,9 | %86,3 |
| Kabulde görev etkisi 2 kat | %48,9 | %57,8 | %67,9 | %76,5 |
| Davranış daha rastgele | %37,5 | %39,8 | %46,0 | %53,4 |
| Boş saatler az | %36,7 | %47,0 | %60,4 | %68,5 |
| Boş saatler çok | %54,4 | %60,7 | %69,5 | %78,6 |
| Eğitim aralığının dışında | %39,6 | %33,9 | %45,5 | %54,9 |

Uyum Ağı on durumun hepsinde iki sabit yöntemi geçmiştir. Son satırda üç varsayım birlikte değiştirilmiştir; yürüme toleransı, görev etkisi ve rastlantı düzeyi eğitimde görülen aralıkların dışındadır. En küçük üstünlük 4,3 puandır: yürüme toleransı üç kat arttığında mesafenin önemi azalır ve geçmiş oranı tek başına güçlü bir gösterge olur.

**YZ-11: Anlam Ağı'nın cümle anlama başarısı**

| Yöntem (kapalı sınav, 300 cümle) | Kategori | Aciliyet | Bina | Üçü birden | Doğru talep |
|---|---|---|---|---|---|
| **Ağ ve kurallar birlikte (programdaki)** | **%94,7** | **%91,0** | **%99,0** | **%86,3** | **%87,7** |
| Yalnız Anlam Ağı | %94,7 | %84,7 | %96,7 | %78,0 | %79,0 |
| Yalnız kelime kuralları | %74,0 | %87,7 | %98,7 | %63,0 | %67,7 |
| Programın önceki sürümü | %82,7 | %87,3 | %98,3 | %70,7 | %75,3 |

"Doğru talep" sütununda, yardım isteği olmayan mesajın yalnızca ayırt edilmesi yeterlidir; öyle bir mesajda aciliyet ve bina kullanılmaz. Birleşik yöntem yalnız kurallardan (75'e 5 cümle) ve yalnız ağdan (33'e 8 cümle) anlamlı biçimde iyidir (eşleştirilmiş işaret sınaması, ikisinde de p < 0,001).

**Cümleler nereden geldi?** Hiçbiri gerçek öğrenci mesajı değildir. Arkadaşlardan mesaj toplamak için bir form hazırlanmış, katılan olmamıştır. Bunun yerine cümleler farklı yapay zeka modellerine, farklı öğrenci tiplerinin ağzından yazdırılmıştır. Yazan modellere programın kuralları veya önceki cümleler gösterilmemiştir. Sınavdaki dört tip (yeni gelen, çalışarak okuyan, Türkçeyi sonradan öğrenen, kulüpçü öğrenci) eğitimde yoktur.

**Geliştirme sırası ve sonuçları**

| Adım | Ölçüm | Doğru talep |
|---|---|---|
| Yalnız ağ, kalıptan üretilen cümlelerle eğitim | 240 cümle; ağ kurallardan iyi değildi | – |
| Kurallar ağa eklendi | Başka 240 cümle | %93,3 |
| Aynı program daha doğal cümlelerle denendi | 300 cümle, dört öğrenci tipi | %76,7 |
| Eğitime 1.380 doğal cümle katıldı | Görülmemiş cümlelerde çapraz sınama | %90,7 |
| **Program donduruldu, yeni sınav açıldı** | **300 cümle, dört yeni öğrenci tipi** | **%87,7** |

Üçüncü adım en öğretici olandır. %93,3'lük sonuç, sınav cümleleri istekleri açık söylediği için yüksekti. Yeni kümede ise 264 yardım isteğinin 35'i, çoğu dolaylı anlatıldığı için, "yardım isteği değil" sanılmıştı. O 300 cümle bu yüzden eğitime alınmış ve ölçüm için yenileri yazdırılmıştır.

**Güvenilirlik.** Sınav, kod dondurulduktan sonra bir kez açılmış, sonuç görüldükten sonra hiçbir şey değiştirilmemiştir. Hiçbir sınav cümlesi eğitim cümlelerine %70'ten fazla benzemez. Etiketleri ikinci bir model ilk etiketi görmeden vermiş, 300 cümlenin hepsinde aynı sonuca varmıştır; bu uyum etiketlerin tutarlı olduğunu gösterir, ancak yazanların ve denetleyenin aynı model ailesinden olması uyumu artırmış olabilir.

**Uygulamadaki karşılığı.** Kategoride %60 ve üzeri güven verilen 274 cümlede doğruluk %97,8'dir; kalan 26 cümlede alan sarı gösterilir. En sık kalan hata aciliyettedir: "on gün sonra" veya "birazdan" gibi ifadeler bazen kaçmaktadır. Kullanıcı her durumda sonucu talep açılmadan görür ve düzeltebilir.

**Kalan sınır.** Gerçek öğrenci mesajlarındaki başarı bilinmemektedir. %87,7, yapay zekanın yazdığı mesajlara ait bir sonuçtur.

Bir cümle KDA-S'de 23.816 çevrim sürmüş, analizdeki hesapla aynı çıkmıştır. Rastgele 40 girdide KDA-S ve x86 sonuçları aynıdır. Yazılım benzetimi bir cümleyi yaklaşık 3,5 ms'de, x86 yordamı 0,07 ms'de çözer.

**YZ-12: Kendiliğinden eşleştirme.** 40 talebe tek işlemde 40 farklı kişi seçilmiştir. 4.000 rastgele teklif, kabul, ret, sonuç ve geri alma adımının hiçbirinde bir kişide iki bekleyen teklif oluşmamıştır. Yapay zeka kapatıldığında hiçbir cümle çözülmemiş, sistem hiçbir talebi eşleştirmemiştir.

Eşleştirme için düğmeye basılmaz. Program açılınca bütün açık talepler arka planda sırayla eşleştirilir. 20.500 öğrenci ve 4.006 talepte bu iş arayüz kullanılırken yaklaşık 80 saniyede bitmiş, her talebe bir teklif gitmiştir (Release). KDA-S benzetimi bu miktarda talep için yavaş kaldığından (talep başına yaklaşık 35 ms) toplu eşleştirmede aynı hesabı yapan x86 yordamı kullanılır; talep başına 13 ms sürer. İki yolun aynı kişileri aynı puanla seçtiği beş örnek talepte sınanmıştır. Yeni açılan talep ve ret sonrasındaki eşleştirme KDA-S'de yapılır.

## 4. KULLANIRKEN ÖĞRENME

İlk 16-8-1 ağı kullanım sırasında neredeyse hiç öğrenmiyordu. Yeniden eğitim, bütün denemelerde en çok 0,2 puan kazandırmıştı. Nedenleri araştırılmış ve ağ yapısı bu sonuçlara göre değiştirilmiştir.

**Ulaşılabilir sınır.** Tablolardaki "üst sınır", kişilerin gizli özelliklerini doğrudan bilir. Gerçek bir sistem bunu yapamaz. Bu yüzden ayrı bir sınır da hesaplanmıştır: simülatörün kurallarını bilen, kişileri ise yalnızca geçmiş sonuçlarından tanıyan bir öğrenici. Bu değer örneklemeyle hesaplandığı için yaklaşıktır.

**Denenen yöntemler (ön deney; 5 farklı davranış × 40 kampüs, 120 gün)**

| Yöntem | İlk öneri başarısı | Karşılanan talep |
|---|---|---|
| İlk ağ (16-8-1) | %54,8 | %73,9 |
| Aynı boyut, daha çok veri ve daha iyi eğitim | %58,8 | %75,4 |
| + kabul ve tamamlama ayrı | %59,0 | %75,3 |
| + ek girdiler, 16 nöron | %59,4 | %75,6 |
| + kişi ve kampüs geçmişi, çeşitli kampüsler | %59,9 | %76,0 |
| **+ 32 nöron, int8 (seçilen yapı)** | **%60,9** | **%76,4** |
| Ulaşılabilir sınır | %61,5 | %76,7 |
| Üst sınır (gizli özellikler bilinseydi) | %69,2 | %78,7 |

Seçilen yapı, ulaşılabilir kazancın %91'ini almıştır. En büyük adım ağın büyütülmesi değil, daha iyi eğitilmesidir. Ön deneydeki ağın 33 girdisi vardı; programda girdiler dört tam karoya sığsın diye kişinin tamamlama sayısı çıkarılmıştır. Bu girdinin katkısı ayrıca ölçülmemiştir.

İki seçenek elenmiştir. Bilerek farklı kişileri önermek (keşif) belirgin kazanç sağlamamıştır. Kişilere yürüme sınırını sormak ise yalnızca 0,3 puan eklemiş, uzun sürede farkı kaybolmuştur.

**Geçmişin tek başına katkısı (C++, 24 yeni kampüs, haftada 2 görev, puan)**

| Gerçek davranış | İlk öneri, 120 gün | Karşılanan, 120 gün | İlk öneri, 240 gün | Karşılanan, 240 gün |
|---|---|---|---|---|
| Temel kurallar | +0,9 ± 0,6 | +0,6 ± 0,4 | +0,9 ± 0,4 | +0,5 ± 0,2 |
| Yürüme toleransı yarı | +3,0 ± 0,6 | +1,5 ± 0,5 | +2,8 ± 0,6 | +1,2 ± 0,3 |
| Kişilik farkı 2 kat | +0,7 ± 0,7 | +0,4 ± 0,4 | +0,9 ± 0,6 | +0,4 ± 0,2 |
| Boş saatler az | +0,1 ± 0,4 | +0,4 ± 0,5 | +0,3 ± 0,4 | +0,4 ± 0,3 |
| Eğitim aralığının dışında | +2,6 ± 0,4 | +2,2 ± 0,6 | +2,3 ± 0,4 | +2,0 ± 0,4 |

Burada aynı ağ iki kez çalıştırılmıştır: birinde yeni geçmiş girdileri gizlenmiş, diğerinde açık bırakılmıştır. Genel kabul ve tamamlama oranı iki durumda da açıktır. Geçmiş, en çok kampüs simülatörden farklı davrandığında işe yaramaktadır. Kampüs beklendiği gibi davrandığında katkısı küçüktür; boş saatlerin az olduğu durumda ilk öneride anlamlı bir fark yoktur.

**Örnek.** 900 metre uzaktaki bir talep için aynı kişi her öneride reddettiğinde puanı 255 üzerinden 79, 52, 40, 33 ve 30 olmuştur. Toplam kabul oranı aynı olan iki kişiden uzağı reddeden, uzak talepte 93; yakını reddeden 133 puan almıştır. İki örnek de `test_motor` içinde sınanmaktadır.

**Yeniden eğitim.** İlk kabul kuralı yalnızca ayrılmış verideki hataya bakıyordu ve 1,7 puana kadar kötüleşen modelleri kabul edebiliyordu. Nedeni **seçim yanlılığıdır**: geri bildirim yalnızca ağın önerdiği kişilerden gelir. Kural iki koşula bağlanmıştır:

1. Ayrılmış gerçek sonuçlarda istatistiksel olarak anlamlı iyileşme olmalıdır.
2. Davranışları farklı altı yansız sanal kampüste ilk önerinin başarısı düşmemelidir.

Güncel ağla deney yinelenmiştir: 32, 512, 2.048 ve 4.096 sonuçla, dört davranışta sekizer tekrar. İlk öneri başarısı hiçbir durumda 0,1 puandan fazla değişmemiştir. **Yeniden eğitim güvenlidir, ancak ek kazanç göstermemiştir.** Kullanım sırasındaki öğrenmeyi geçmiş girdileri sağlamaktadır.

## 5. MİMARİ VE HIZ KARŞILAŞTIRMASI

**Aynı matris işinin KDA-32 ve KDA-S'deki çevrimleri**

| Aday × girdi × çıktı | Çarp-topla | KDA-32 | KDA-S | Oran |
|---|---|---|---|---|
| 1 × 8 × 1 | 8 | 516 | 16 | 32 |
| 1 × 16 × 8 | 128 | 7.406 | 46 | 161 |
| 4 × 8 × 8 | 256 | 14.653 | 26 | 564 |
| 4 × 16 × 8 | 512 | 29.229 | 52 | 562 |

İki mimari de C++ ile aynı sonucu vermiştir. Farkın iki nedeni vardır: KDA-32'de donanım çarpıcısı yoktur ve KDA-S'de 64 PE aynı anda çalışır. Bu nedenle oran yalnızca "sistolik dizinin kazancı" olarak okunmamalıdır.

**Assembly ve C++ sürelerinin karşılaştırılması (Release, çağrı başına)**

| Yordam | Assembly | C++ | Hızlı olan |
|---|---|---|---|
| Paketleme | 4,1 ns | 2,6 ns | C++ |
| Boole kapısı | 2,8 ns | 1,8 ns | C++ |
| Öncelik puanı | 3,5 ns | 2,3 ns | C++ |
| Nöron (16 girdi) | 11,2 ns | 10,9 ns | Yaklaşık eşit |
| Ortak saat | 12,2 ns | 10,4 ns | C++ |

Elle yazılan Assembly yordamları doğrudur, fakat derleyicinin ürettiği koddan **hızlı değildir**. Satır içi `__asm` blokları, derleyicinin işlevi çağrı yerine yerleştirmesini ve değerleri yazmaçta tutmasını sınırlar. Bu projede Assembly'nin katkısı hız değil, yazmaç, bayrak ve sayı gösterimi düzeyindeki işlemlerin açıkça gösterilmesidir.

**Hızlandırma denemesi.** Üç yordamın özel işlemci komutları kullanan sürümleri proje kodunun dışında denenmiştir. Sonuçlar 200.000 rastgele girdide (Boole için 16 durumun tamamında) C++ ile aynı çıkmıştır.

**Özel komutlarla hızlandırma denemesi (çağrı başına)**

| Yordam | Projedeki Assembly | Denenen Assembly | C++ | Kullanılan yöntem |
|---|---|---|---|---|
| Ortak saat | 22,6 ns | 2,4 ns | 21,1 ns | `POPCNT` |
| Boole eşleşme | 14,8 ns | 3,6 ns | 11,5 ns | Doğruluk tablosu ve `BT` |
| Nöron (16 girdi) | 17,0 ns | 7,1 ns | 6,1 ns | SSE2, `PMADDWD` |

Bu denemenin girdileri ve ölçüm döngüsü farklı olduğundan süreler önceki tabloyla doğrudan karşılaştırılmamalıdır. Kazanç, Assembly kullanılmasından değil, işe uygun komutun seçilmesinden gelmiştir; C++ da aynı komutları kullanabilir. Öneri süresi sınırın çok altında olduğu için bu sürümler projeye alınmamıştır.

NG-04 sağlanmıştır: 256 bina, 200 destekçi ve 50 açık talep varken en öncelikli talebin seçilip 100 adayın puanlanması yaklaşık 1,1 ms sürmüştür; sınır 1.000 ms idi. 32 adayın KDA-S benzetiminde puanlanması 213 µs, aynı hesabın x86 Assembly yordamıyla yapılması 25 µs almıştır. Puanlama süreleri ilk ağa göre artmıştır, çünkü çarp-topla sayısı sekiz katına çıkmıştır. Yazılım benzetimi, benzettiği donanım kadar hızlı değildir.

**Büyük veri.** Dosyadan toplu yükleme eklenince, listenin her yenilenişinde her talep için bütün destekçilerin tarandığı görülmüştür: 2.000 destekçi ve 1.000 talepte bir yenileme 244 ms sürüyordu. Tarama yukarıda anlatılan yönteme çevrilince 0,8 ms'ye inmiştir. Yeni hesap, 7.869 talepte bütün adayları tarayan yalın hesapla aynı öncelik puanını vermiştir. Çalışan arayüzde 10.000 sentetik öğrenci ve 4.000 talep hatasız yüklenmiş, liste sayfalara bölünerek gösterilmiştir. 20.000 öğrenci ve 4.095 taleplik iki dosya yaklaşık 0,2 saniyede yüklenmektedir (Release).

## 6. GELİŞTİRME SIRASINDA BULUNAN HATALAR

Tasarım bölümlerindeki denetlenebilir ifadeler son olarak kodla karşılaştırılmıştır. Karşılaştırmada arayüzdeki öneri, ret ve eğitim olaylarının günlük dosyasına yazılmadığı görülmüş ve düzeltilmiştir. Koddan farklı kalan işlev adları, paketleme adımları, geri alma akışı ve bakım kuralları analiz belgesinde güncellenmiştir.

**Bulunan önemli hatalar ve sonuçları**

| Hata | Nasıl bulundu? | Etkisi | Çözüm |
|---|---|---|---|
| İlk model, boş saati çok olan kişileri ayırt edemiyordu | Arayüz testinde üç adayın puanı aynı çıktı | Durumların %73'ünde ilk iki aday eşitti | Simülatöre boş saati az ve çok olan kişiler eklendi; eşitlik %2'ye indi |
| Yeniden eğitim kötü modeli kabul edebiliyordu | Uyum sağlama deneyi | 1,7 puana kadar kayıp | İki koşullu kabul kuralı |
| İlk ağ yetersiz veriyle eğitilmişti | Ulaşılabilir sınırla karşılaştırma | Aynı boyuttaki ağ 4 puan daha başarılı olabiliyordu | Yaklaşık 940 bin örnek ve yeni eğitim yöntemi |
| Simülatör, işi bitmeden tamamlanmış sayıyordu | Bağımsız kod incelemesi | Ağ, geleceğe ait bilgi görüyordu | Sonuç, bitiş gününde kaydediliyor |
| Süren görevler başarısız sayılıyordu | Bağımsız kod incelemesi | Yoğun destekçiler haksız yere düşük puan alıyordu | Oranda yalnızca sonuçlanan işler kullanılıyor |
| Eski sürüm dosyadaki numarasız talep sonsuz döngü oluşturuyordu | Bağımsız kod incelemesi | Program çöküyordu | Yeni numara veriliyor |
| Öneri ile seçim arasında uygunluğu kaybeden kişi seçilebiliyordu | Bağımsız kod incelemesi | Sınavı olan veya yetkinliği kalkan kişi eşleşebiliyordu | Kurallar seçim anında yeniden denetleniyor |
| Geri alma, eski teklifi de geri getiriyordu | Rastgele adımlı eşleştirme testi | Bir kişide iki bekleyen teklif oluşabiliyordu | Geri almada bekleyen teklif siliniyor |
| Dosyadan dönen teklif görünüyor ama kabul edilemiyordu | Hesap testi | Program yeniden açılınca teklif kilitleniyordu | Kişinin girdileri cevap anında yeniden hesaplanıyor |
| Yeni ekran eklenince harita yerine L1 ekranı açılıyordu | Ekranların gözle denetimi | Rota haritası görünmüyordu | Elle yazılmış ekran numarası sabitle değiştirildi |
| Aynı saniyedeki kayıtlarda en yeni yedek siliniyordu | Bağımsız kod incelemesi | Son yedek kaybolabiliyordu | Yedek sırası düzeltildi |

Kod incelemesi, kodu yazandan farklı bir yapay zeka aracına yaptırılmıştır. 25 bulgudan kod hatası olanlar düzeltilmiş, davranışı etkileyenler için test eklenmiştir. Kod ile rapor arasındaki farklar ise raporda düzeltilmiştir. Bilinen bir sınır bırakılmıştır: dosya yeniden açıldığında, daha önce eğitimde kullanılmış sonuçlar da "yeni" sayılır. Bu durum gereksiz bir eğitim denemesine yol açabilir, kabul kuralını etkilemez. Bu düzeltmelerden sonra model yeniden eğitilmiş ve ölçümler yenilenmiştir.

## 7. ÇALIŞAN PROGRAMIN EKRANLARI

Program açılırken `ornek_veri` klasöründeki sentetik dosyaları yükler: 20.000 öğrenci ve 4.000 talep. Yardım edebileceği konu olan 18.429 öğrenciye sentetik bir yardım geçmişi yazılmıştır; konusu olmayan 1.571 öğrencinin geçmişi boştur. Bu veriler elle hazırlanan 500 destekçinin ve 6 talebin üzerine eklenir; toplam 20.500 öğrenci ve 4.006 açık talep olur. Yükleme Release sürümünde yaklaşık 0,5 saniye sürer. Klasör bulunamazsa program yalnızca 500 destekçiyle açılır. Aşağıdaki görüntüler okunaklı olması için bu küçük veriyle alınmıştır.

500 destekçinin 14'ü elle yazılmış, 486'sı farklı yetkinlik, haftalık program, sınav günü ve geçmişle üretilmiştir; yaklaşık beşte biri hiç görev almamış yeni gönüllüdür. Görüntüler bu veriyle çalışan programdan alınmıştır.

@@RESIM 00b_yardim_anlasildi_aydinlik|Yardım İste ekranı: cümleden talep (sunum modu)

Program bu ekranla açılır. Öğrenci ihtiyacını yazar, Anlam Ağı üç alanı güven yüzdesiyle gösterir. Yanlış alan oklarla düzeltilir. Numarası kayıtlı olmayan öğrenci aynı yerdeki "Kaydol" düğmesiyle profilini açar ve cümlesine geri döner. Düğmeye basılınca talep açılır ve teklif, seçilen kişiye kendiliğinden gider.

@@RESIM 02_profil_aydinlik|Hesabım ekranı, Profilim sekmesi

Profilim sekmesinde bina, dönem, yardım konuları, haftalık boş saatler ve sınav günleri girilir. A, B, C ve D bayrakları bu bilgilerden her aday için ayrı hesaplanır.

@@RESIM 05b_oneriler_sunum_aydinlik|Eşleştirme Ayrıntısı ekranı (yalnızca sunum modunda)

Görüntüdeki talepte 500 öğrenciden 363'ü elenmiştir: 313'ünde yetkinlik yoktur, 38'i haftalık sınırdadır, 10'u Boole kapısından geçmemiştir, 1'i görev sınırındadır, 1'i talebin sahibidir. Uyum Ağı kalan 137 adayı puanlamıştır. Teklif #1353'e gönderilmiştir. Bu kişi 480 metre uzaktadır; 100 metredeki #1026 üçüncüdür. #1353'ün 12 ortak saati ve %100 kabul geçmişi, #1026'nın 4 ortak saati ve %85 kabul geçmişi vardır. En yakın aday her zaman en uygun aday değildir.

İlk kart teklif gönderilen kişidir, diğer ikisi sıradaki adaylardır. Arayüzde kullanıcı kişi seçemez; konsoldaki `ESLESTIR` komutu yalnızca deneme için korunmuştur ve yapay zeka kapalıyken o da çalışmaz. Ret gelirse kalan adaylar yeniden puanlanır ve teklif kendiliğinden yeni kişiye gider. Talep sahibi burada yalnızca kimin cevabının beklendiğini görür; kabul ve ret, teklifi alan kişinin hesabındadır. Her kartta mesafe, ortak saat ve geçmişe ilişkin kısa bir gerekçe yer alır. Kesin bir başarı oranı yerine "yüksek", "orta" veya "düşük" uyum ifadesi gösterilir. Sayısal puan yalnızca sunum modunda görünür. Böylece sentetik veriyle eğitilmiş modelin olasılığı gerçek bir ölçüm gibi sunulmaz.

@@RESIM 00d_hesap_teklif_aydinlik|Hesabım ekranı: teklifi alan öğrencinin gördüğü

Öğrenci numarasıyla giriş yapar. Kendisine gelen teklifi, yapay zekanın ona orta veya yüksek uyumlu bulduğu diğer işleri, üstlendiği yardımları ve kendi taleplerinin durumunu görür. Teklif gelmemiş bir işi de üstlenebilir. Teklif başka bir hesaptan veya giriş yapılmadan cevaplanamaz. Bekleyen teklif `.bin` dosyasında saklanır. Girişte şifre yoktur; numarayı bilen herkes hesaba girebilir. Bu bir ders sürümü sınırıdır.

@@RESIM 00g_hesap_onay_aydinlik|Hesabım ekranı: yardım isteyenin onayını bekleyen iş

Yardım eden, işi bitirince kendi hesabında "Yardım Ettim" düğmesine basar. Talep hemen tamamlanmış sayılmaz; yardım isteyen "Onayla" dediğinde iki tarafın Tamamlanan Talepler ekranına geçer. Bildirim `.bin` dosyasında saklanır ve geri alınabilir. İsteyen onaylamazsa iş, yardım edenin aktif görevlerinden sayılmaya devam eder.

@@RESIM 01b_talepler_arama_aydinlik|Talepler ekranı: arama

Talepler ekranındaki kutu, yazıldıkça listeyi daraltır. Talep numarası, öğrenci numarası, yardım türü ve bina adı aranabilir; "kutuphane" yazmak Kütüphane'yi bulur. Birden çok kelime yazılırsa hepsine uyan talepler kalır. Arama, kategori düğmeleriyle birlikte çalışır ve sonuç sayısı listenin üstünde yazar.

@@RESIM 05f_oneriler_sonra_aydinlik|Geçmişten öğrenme: dört hafta sonra aynı türden talep

Bu görüntüden önce aynı türden taleplerde #1256 birinci, #1349 ikinci sıradaydı. Teklif önce #1256'ya gitmiş, ret gelince kendiliğinden #1349'a geçmiştir. #1349 bu talebi ve sonraki haftalarda gelen iki talebi tamamlamıştır. Sonuçta #1349 birinci olmuş, #1256 ilk üçün dışında kalmıştır. Bu sırada yeniden eğitim yapılmamıştır; puan değişimleri aşağıdaki model ekranında görülmektedir.

@@RESIM 09_kdas_aydinlik|KDA-S ekranı: çalışan PE'ler koyu gösterilir

KDA-S ekranında kullanıcı çevrimleri tek tek ilerletir. O anda çalışan PE'ler koyu gösterilir, seçilen PE'nin ağırlığı, girdisi ve toplamı yan panelde okunur. Alt bölümde KDA-S sonucu ile C++ sonucu karşılaştırılır.

@@RESIM 10_model_aydinlik|Uyum Ağı model ekranı

Model ekranı, kayıtlı sonuçların kişilerin puanını nasıl değiştirdiğini gösterir. Her kişi son önerisiyle aynı koşullarda iki kez puanlanır: sonuçlar hiç olmasaydı ve şimdi. Örnekte #1256'nın puanı bir ret sonrasında 208'den 199'a inmiş, #1349'un puanı üç tamamlanan işle 211'den 218'e çıkmıştır. Yeniden eğitim, ek kazancı ölçülemediği için ekranda ikincil bir bölümdür. "Önceki Sürüme Dön" işlemi onay ister. Sağ üstteki düğme yapay zekayı kapatır; kapatma testi buradan gösterilir.

## 8. HEDEFLERE ULAŞMA DURUMU

| Hedef | Ölçüt | Python ön denemesi | C++ sonucu |
|---|---|---|---|
| H-1 | T-06, T-17 | – | Sağlandı |
| H-2 | T-03, T-10, T-22 | – | Sağlandı |
| H-3 | YZ-2, YZ-6 | Sağlandı | Sağlandı: +19,4 puan ilk öneri, +4,4 puan karşılanan talep |
| H-3 | YZ-10 | %55 (sınır %60) | Sağlandı: %55 |
| H-3 | YZ-11 | – | Ölçüldü: doğru talep %87,7; yalnız ağ %79,0, yalnız kurallar %67,7 |
| H-3 | YZ-12 | – | Sağlandı |
| H-4 | YZ-7, YZ-8 | Denenmedi | Sağlandı: geçmişten öğrenme +0,4 – +2,2 puan karşılanan talep |
| H-5 | YZ-1 | Ön modelde sağlandı | Sağlandı |
| H-6 | 3.6.5 ve T-01 – T-16 | – | Sağlandı |

H-4 karşılanmıştır: sistem her sonuçtan sonra kişi ve kampüs geçmişini güncellemekte, önerileri buna göre değişmektedir. Ağırlıkları değiştiren yeniden eğitim ise güvenlidir, fakat ek kazanç göstermemiştir (bölüm 4).

## 9. SONUÇLARLA İLGİLİ SORULAR

**Sistem yapay zekalı mı, yapay zeka destekli mi?** Yapay zekalıdır. Cümleyi Anlam Ağı, kelime kurallarının desteğiyle çözer; kişiyi Uyum Ağı seçer, teklifi ve ret sonrasındaki yeni teklifi sistem gönderir. Yapay zeka kapatıldığında sistem kimseyi eşleştirmez; geriye, öğrencilerin listeden kendi istekleriyle iş aldığı bir ilan panosu kalır. Talep sırası ve güvenlik sınırları bilerek formül ve kurallarda, kabul kararı destekçide bırakılmıştır.

**Cümleyi ağ mı anlıyor, kelime araması mı?** İkisi birlikte, ama asıl iş ağdadır. Kapalı sınavda yalnız ağ %79,0, yalnız kelime araması %67,7, ikisi birlikte %87,7 doğru talep vermiştir. Kişi seçimini ise yalnızca Uyum Ağı yapar; ilk seçimde en yakın yöntemden 19,4 puan daha başarılıdır.

**Gerçek öğrenci verisi kullandınız mı?** Hayır. Mesaj toplamak için form hazırlanmış, katılan olmamıştır. Cümleler yapay zeka modellerine yazdırılmıştır; sonuçlar bu yüzden gerçek kampüs başarısı olarak sunulmamaktadır.

**Neden yalnızca en yakın kişi seçilmiyor?** Yakın kişinin saati, isteği veya geçmişi uygun olmayabilir. C++ ölçümünde en yakın yöntem %48,9, Uyum Ağı %68,3 ilk öneri başarısına ulaşmıştır.

**Doğrusal model yeterli değil mi?** İlk ağ için neredeyse yeterliydi; gizli katmanın ön deneydeki katkısı 1 puandı. Güncel 32 nöronlu ağ için ayrıca doğrusal karşılaştırma yapılmamıştır. Gizli katman, sistolik dizide çok katmanlı bir ağın çalışmasını da göstermektedir.

**33 kat hızlanma gerçek mi?** Hayır. Çevrim başına tek çarp-topla yapan varsayımsal bir birime göre benzetim çevrimlerinin oranıdır. Bilgisayardaki süreyi göstermez.

**Neden int8 kullanılıyor?** Çarpıcıları küçültür, veri miktarını azaltır ve MYM205'teki sayı gösterimi konusunu uygular. C++ ölçümünde int8 ile kayan nokta arasındaki başarı farkı 0,1 puandan küçüktür.

**Aynı güvenilir kişiler sürekli seçilmez mi?** Sınır olmadığında bu sorun görülmüştür. Haftada 2 görev sınırı, en yoğun %10'un iş payını %82'den %55'e indirmiştir.

**Assembly programı hızlandırdı mı?** Hayır. Ölçümde C++ sürümleri çoğu yordamda daha hızlıdır. Proje dışındaki bir denemede özel komutlar iki yordamı C++ sürümünden hızlı yapmıştır (bölüm 5). Assembly, yazmaç ve bayrak düzeyindeki işlemleri göstermek için kullanılmıştır.

**Sistem gerçekten öğreniyor mu?** Evet, iki aşamada. Ağırlıklar eğitimde öğrenilir. Kullanım sırasında ağ, kişinin ve kampüsün geçmişini okur; bir kişi uzak talepleri reddettikçe uzak talepteki puanı 79'dan 30'a düşmüştür. Ağırlıkları değiştiren yeniden eğitim ise güvenlidir, fakat ek kazanç göstermemiştir (bölüm 4).

**32 sonuç toplandı, yeni model neden kabul edilmedi?** 32, denemeyi başlatan en küçük sayıdır; iyileşme garantisi değildir. Sonuçların yaklaşık 19'u eğitime, 6'sı doğrulamaya, 6'sı kabul kararına ayrılır. Mevcut model yaklaşık 940 bin örnekle eğitilmiştir ve 6 sonuç, küçük bir farkın rastlantı olmadığını göstermeye yetmez. Ölçümde 32 sonuçla yapılan 32 denemenin hiçbirinde aday model kabul edilmemiştir. Bu sonuçlar yine de kullanılır: ağın okuduğu kişi geçmişini hemen değiştirir.

**Kodu siz mi yazdınız?** Kod, yapay zeka araçlarının yardımıyla geliştirilmiştir. Tasarım kararları, varsayımlar, test sonuçları ve bilinen sınırlar bu raporda açıklanmıştır.
