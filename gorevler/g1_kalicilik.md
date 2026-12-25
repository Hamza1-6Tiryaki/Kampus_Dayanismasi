# Gorev 1: .bin surum 2
Once `gorevler/ortak_kurallar.md`, `src/kalicilik/kalicilik_v2.h`, `src/kalicilik/kalicilik_bin.h/.cpp`, `src/yapay_zeka/yz_turler.h`, `test/test_kalicilik_log.cpp`, `test/test_ortak.h` oku.
Olustur: `src/kalicilik/kalicilik_v2.cpp` ve `test/test_kalicilik_v2.cpp`. Baska dosyaya dokunma.

Bayt duzeni (hepsi little-endian uint32):
- Baslik 7 sozcuk: SIHIRLI_IMZA, 2, P, T, K, G, M
- P x profil: ogrNo, paket32
- T x talep: komut32, paket32, acilisGun, ogrNo, destekciNo, geriBildirimSirasi
- K x destekci (11 sozcuk): [0] ogrNo; [1-3] saat; [4] yetkinlik<<16 | (sinavGun & 0x7F)<<9 | aktifGorev; [5] kabulGun[0]<<16 | kabulGun[1]; [6] oneri; [7] kabul; [8] tamam; [9-10] deneyim: 16 x 4 bit, deneyim[0] sozcuk 9'un en dusuk 4 biti, deneyim[8] sozcuk 10'un en dusuk 4 biti
- G x geri bildirim (7 sozcuk): talepNo; ogrNo; sonuc | kategori<<8; oz[0..15] 4 sozcukte, oz[0] en dusuk bayt
- M x model (194 sozcuk): surum; tohum; w1 satir oncelikli 32 sozcuk (w1[0][0] en dusuk bayt); w2 2 sozcuk; q1 8; q2 1; carpan[0], kaydirma[0], carpan[1], kaydirma[1]; sonra float bit desenleri (memcpy ile): W1 satir oncelikli 128, b1 8, W2 8, b2 1
- Son sozcuk: onceki BUTUN baytlarin fnv1a32 degeri

Dogrulama (hepsi hedefe dokunmadan once): imza; surum 1 veya 2 (1 ise mevcut anlikGoruntuCoz ile coz, talepleri Talep2Kaydi'na tasi: acilisGun = 0, ogrNo = komuttaki OGR_ID, surum1denGeldi = true); sayi sinirlari (P,K <= MAKS_KAYIT_SAYISI; T <= MAKS_TALEP2; G <= MAKS_GERIBILDIRIM; M <= MAKS_MODEL) BELLEK AYRILMADAN once ve 64 bit aritmetikle; tam boyut esitligi; saglama toplami; alanlar: tamam <= kabul <= oneri, aktifGorev <= 255, sonuc <= 3, kategori <= 15, durum bitleri 0..3, saat[2]'nin ust 16 biti 0, float'lar sonlu (std::isfinite), kaydirma 0..31, talep no (KAYNAK_ID) 1..4095 ve TEKRARSIZ, destekci ogrNo tekrarsiz, ESLESTI durumundaki talebin destekcisi K icinde var. serilestir2 de ayni alan kurallarina uymayan veriyi reddeder.
Dosya yazma: kalicilik_bin.cpp'deki atomik .tmp + donen yedek davranisinin aynisi. O dosyadaki yardimcilar anonim namespace'te ise ayni mantigi kendi dosyanda kur; kalicilik_bin.cpp'yi degistirme.
Testler (test_kalicilik_v2.cpp, kendi main'i; basarisizlikta cikis kodu 1; son satir "test_kalicilik_v2 -> Gecen: X, Kalan: Y"): dolu gidis-donus alan alan esit; bos veri; her bolumde tek bayt bozma; yari kesik dosya; imza/surum bozma; asiri buyuk sayaclar; surum 1 dosyasi acma (T-21); hata halinde hedefin degismemesi; tekrarli talep no; NaN agirlik; dosyaya kaydet/yukle ve yedek olusumu. Test dosyalari yalnizca calisma klasorundeki "veri/" altina yazilsin.
