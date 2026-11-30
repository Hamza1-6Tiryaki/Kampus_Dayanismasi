// test/test_veri_yapilari.cpp
// Amac: Veri yapilari birim testleri (Gorev 2.2: Zincirlemeli Hash Tablosu vb.)

#include <cstdio>
#include <cassert>
#include "../src/paket.h"
#include "../src/hash.h"

// Yardimci: Belirli bir kovadaki dugum sayisini sayar (guncelleme sirasinda yeni dugum eklenmedigini dogrulamak icin)
static int KovaDugumSayisi(const HashTablosu& tablo, int indis) {
    int sayac = 0;
    const HashDugum* gecici = tablo.kova[indis];
    while (gecici != nullptr) {
        ++sayac;
        gecici = gecici->sonraki;
    }
    return sayac;
}

void HashTestleriniCalistir() {
    HashTablosu tablo;
    const unsigned baslangicNo = 20260000u;

    // 1. 1000 adet benzersiz ogrenci numarasi (20260000 - 20260999) ve 32-bit paket ekle
    // Tablo boyutu N=101 oldugu icin her kovada ortalama ~10 dugumluk zincir (cakisma) olusur.
    for (unsigned i = 0; i < 1000; ++i) {
        unsigned ogrNo = baslangicNo + i;
        unsigned paket = KodlaCpp(i % 16u, (i * 3u) % 16u, (i * 7u) % 256u, (i % 8u) + 1u, i % 128u);
        tablo.Ekle(ogrNo, paket);
    }

    // 2. Eklenen 1000 kaydin tamaminin Bul ile bulundugunu ve paketlerinin eslestigini dogrula
    for (unsigned i = 0; i < 1000; ++i) {
        unsigned ogrNo = baslangicNo + i;
        unsigned beklenenPaket = KodlaCpp(i % 16u, (i * 3u) % 16u, (i * 7u) % 256u, (i % 8u) + 1u, i % 128u);
        unsigned bulunanPaket = 0;

        assert(tablo.Bul(ogrNo, bulunanPaket) == true);
        assert(bulunanPaket == beklenenPaket);
    }

    // 3. Ayni numaraya yeni paketle Ekle cagrildiginda guncelleme yapildigini (yeni dugum eklemedigini) dogrula
    unsigned guncellenecekNo = baslangicNo + 500u;
    int kovaIndisi = tablo.HashIndis(guncellenecekNo);
    int oncekiUzunluk = KovaDugumSayisi(tablo, kovaIndisi);

    unsigned yeniPaket = KodlaCpp(15, 15, 250, 8, BAYRAK_A_BOLGE | BAYRAK_REFAKAT);
    tablo.Ekle(guncellenecekNo, yeniPaket);

    int sonrakiUzunluk = KovaDugumSayisi(tablo, kovaIndisi);
    assert(oncekiUzunluk == sonrakiUzunluk); // Yeni dugum eklenmemeli!

    unsigned kontrolPaketi = 0;
    assert(tablo.Bul(guncellenecekNo, kontrolPaketi) == true);
    assert(kontrolPaketi == yeniPaket);

    // Sonraki toplu kontrol icin 500. ogrencinin orijinal paketini geri yukle (yine dugum sayisi degismemeli)
    unsigned orijinalPaket500 = KodlaCpp(500u % 16u, (500u * 3u) % 16u, (500u * 7u) % 256u, (500u % 8u) + 1u, 500u % 128u);
    tablo.Ekle(guncellenecekNo, orijinalPaket500);
    assert(KovaDugumSayisi(tablo, kovaIndisi) == oncekiUzunluk);

    // 4. Ilk 100 kaydi (20260000 - 20260099) Sil ile sil
    for (unsigned i = 0; i < 100; ++i) {
        unsigned ogrNo = baslangicNo + i;
        assert(tablo.Sil(ogrNo) == true);
    }

    // Silinen ilk 100 kaydin artik bulunamadigini (!Bul) dogrula
    for (unsigned i = 0; i < 100; ++i) {
        unsigned ogrNo = baslangicNo + i;
        unsigned geciciPaket = 0;
        assert(!tablo.Bul(ogrNo, geciciPaket));
    }

    // Kalan 900 kaydin (20260100 - 20260999) hala eksiksiz bulundugunu ve paketlerinin korundugunu dogrula
    for (unsigned i = 100; i < 1000; ++i) {
        unsigned ogrNo = baslangicNo + i;
        unsigned beklenenPaket = KodlaCpp(i % 16u, (i * 3u) % 16u, (i * 7u) % 256u, (i % 8u) + 1u, i % 128u);
        unsigned bulunanPaket = 0;

        assert(tablo.Bul(ogrNo, bulunanPaket) == true);
        assert(bulunanPaket == beklenenPaket);
    }

    // Hic eklenmemis bir numaranin (99999999) Bul ve Sil icin false dondurdugunu dogrula
    unsigned sahtePaket = 0;
    assert(tablo.Bul(99999999u, sahtePaket) == false);
    assert(tablo.Sil(99999999u) == false);

    // Ayrica kovalarin en basindaki (head) dugumlerin silinmesini de (son eklenen 999. kayit) dogrula
    assert(tablo.Sil(baslangicNo + 999u) == true);
    assert(!tablo.Bul(baslangicNo + 999u, sahtePaket));

    printf("[BASARILI] Gorev 2.2: 1000 ogrencilik zincirlemeli Hash tablosu testi gecti!\n");
}
