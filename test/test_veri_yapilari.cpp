// test/test_veri_yapilari.cpp
// Amac: Veri yapilari birim testleri (Gorev 2.2: Zincirlemeli Hash Tablosu vb.)

#include <cstdio>
#include <cassert>
#include "../src/paket.h"
#include "../src/hash.h"
#include "../src/heap.h"
#include "../src/yigin_kuyruk.h"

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

void HeapTestleriniCalistir() {
    MaxHeap heap;
    HeapDugum gecici;

    // 1. Bos heap kontrolu: Cek ve Tepe cokmeden false dondurmeli
    assert(heap.BosMu() == true);
    assert(heap.Boyut() == 0);
    assert(heap.Cek(gecici) == false);
    assert(heap.Tepe(gecici) == false);

    // 2. 50 adet rastgele puanli talep uretip Ekle ile Max-Heap'e at
    unsigned tohum = 20261130u;
    for (unsigned i = 0; i < 50; ++i) {
        tohum = tohum * 1664525u + 1013904223u; // Tekrarlanabilir sozde rastgele sayi uretici (LCG)
        int rastgelePuan = static_cast<int>((tohum >> 16) % 250u);
        unsigned paket = KodlaCpp(i % 16u, (tohum >> 8) % 16u, tohum % 256u, (i % 8u) + 1u, i % 128u);

        heap.Ekle(1000u + i, paket, rastgelePuan);
    }

    assert(heap.BosMu() == false);
    assert(heap.Boyut() == 50);

    // 3. 50 talebin tamamini Cek ile cikar; her cikan eleman bir oncekinden kucuk veya esit olmali
    HeapDugum ilk;
    assert(heap.Tepe(ilk) == true);
    int oncekiPuan = ilk.puan;

    for (int sayac = 0; sayac < 50; ++sayac) {
        HeapDugum cikan;
        assert(heap.Cek(cikan) == true);
        assert(cikan.puan <= oncekiPuan);
        oncekiPuan = cikan.puan;
    }

    // Tamami cikarildiktan sonra heap tekrar bos olmali
    assert(heap.BosMu() == true);
    assert(heap.Boyut() == 0);
    assert(heap.Cek(gecici) == false);

    printf("[BASARILI] Gorev 2.3: Max-Heap 50 talep siralama ve bos heap testleri gecti!\n");
}

void StackTestleriniCalistir() {
    IslemYigini yigin;
    IslemKaydi cikti;

    // 1. Bos yigin kontrolu: Pop ve Tepe cokmeden false dondurmeli
    assert(yigin.BosMu() == true);
    assert(yigin.DoluMu() == false);
    assert(yigin.Pop(cikti) == false);
    assert(yigin.Tepe(cikti) == false);

    // 2. Sirasiyla 3 farkli IslemKaydi (ogrenci numaralari 101, 102, 103) Push et
    assert(yigin.Push(IslemKaydi(1, KodlaCpp(1, 5, 10, 2, 1), 101u)) == true);
    assert(yigin.Push(IslemKaydi(2, KodlaCpp(2, 8, 20, 4, 2), 102u)) == true);
    assert(yigin.Push(IslemKaydi(3, KodlaCpp(3, 12, 30, 6, 4), 103u)) == true);
    assert(yigin.Boyut() == 3);

    // 3. Tepe fonksiyonunun en son eklenen 103 kaydini gosterdigini ve boyutu degistirmedigini dogrula
    assert(yigin.Tepe(cikti) == true);
    assert(cikti.ogrNo == 103u);
    assert(cikti.islemTuru == 3);
    assert(yigin.Boyut() == 3);

    // 4. 3 kez Pop cagirarak kayitlarin LIFO ters sirada (103 -> 102 -> 101) geldigini dogrula
    assert(yigin.Pop(cikti) == true);
    assert(cikti.ogrNo == 103u);

    assert(yigin.Pop(cikti) == true);
    assert(cikti.ogrNo == 102u);

    assert(yigin.Pop(cikti) == true);
    assert(cikti.ogrNo == 101u);

    assert(yigin.BosMu() == true);
    assert(yigin.Pop(cikti) == false);

    // 5. Kapasite siniri testi: 64 elemani tamamen doldur, 65. elemanda false dondugunu dogrula
    for (int i = 0; i < IslemYigini::KAPASITE; ++i) {
        assert(yigin.Push(IslemKaydi(1, static_cast<unsigned>(i), 1000u + static_cast<unsigned>(i))) == true);
    }
    assert(yigin.DoluMu() == true);
    assert(yigin.Boyut() == IslemYigini::KAPASITE);

    // 65. eleman eklenmeye calisildiginda uyari yazip false dondurmeli
    assert(yigin.Push(IslemKaydi(1, 999u, 9999u)) == false);

    printf("[BASARILI] Gorev 2.4: Dizi tabanli Stack (LIFO) ve sinir testleri gecti!\n");
}

void QueueTestleriniCalistir() {
    DaireselKuyruk<4> q;
    unsigned cikan = 0;

    // Baslangicta bos olmali
    assert(q.BosMu() == true);
    assert(q.DoluMu() == false);

    // 1. Sirasiyla 10, 20, 30, 40 ekle; 5. eleman (50) dolu oldugu icin false donmeli
    assert(q.Ekle(10u) == true);
    assert(q.Ekle(20u) == true);
    assert(q.Ekle(30u) == true);
    assert(q.Ekle(40u) == true);
    assert(q.DoluMu() == true);
    assert(q.Ekle(50u) == false);

    // 2. 2 eleman cikar (10 ve 20 cikmali; bas indeksi 2'ye ilerler)
    assert(q.Cikar(cikan) == true && cikan == 10u);
    assert(q.Cikar(cikan) == true && cikan == 20u);
    assert(q.Boyut() == 2);

    // 3. Simdi 50 ve 60 ekle (son indeksi mod 4 ile dizinin 0. ve 1. gozune dairesel sarar)
    assert(q.Ekle(50u) == true);
    assert(q.Ekle(60u) == true);
    assert(q.DoluMu() == true);

    // 4. Tum elemanlari tek tek cikar; siranin bozulmadan 30, 40, 50, 60 (FIFO) geldigini dogrula
    assert(q.Cikar(cikan) == true && cikan == 30u);
    assert(q.Cikar(cikan) == true && cikan == 40u);
    assert(q.Cikar(cikan) == true && cikan == 50u);
    assert(q.Cikar(cikan) == true && cikan == 60u);

    // 5. Bos kuyruktan tekrar Cikar cagrildiginda cokmemeli ve false dondurmeli
    assert(q.BosMu() == true);
    assert(q.Cikar(cikan) == false);

    printf("[BASARILI] Gorev 2.5: Dairesel Queue (FIFO) ve bas-son sarma testleri gecti!\n");
}



