// test/test_veri_yapilari.cpp
// Amac: Veri yapilari birim testleri (Gorev 2.2: Zincirlemeli Hash Tablosu vb.)

#include <cstdio>
#include <cassert>
#include "../src/paket.h"
#include "../src/hash.h"
#include "../src/heap.h"
#include "../src/yigin_kuyruk.h"
#include "../src/listeler.h"
#include "../src/agac.h"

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

void TekYonluListeTestleriniCalistir() {
    TekYonluListe liste;
    unsigned bulunanPaket = 0;

    // 1. Bos listede Sil(99) ve Ara(99) cokmeden false dondurmeli
    assert(liste.BosMu() == true);
    assert(liste.Sil(99u) == false);
    assert(liste.Ara(99u, bulunanPaket) == false);

    // 2. EkleSona ve EkleBasa birlikte kullanilarak 10 -> 20 -> 30 -> 40 -> 50 sirasinda 5 dugum olustur
    unsigned p10 = KodlaCpp(1, 5, 10, 1, BAYRAK_A_BOLGE);
    unsigned p20 = KodlaCpp(2, 7, 20, 2, BAYRAK_B_YETKIN);
    unsigned p30 = KodlaCpp(3, 9, 30, 3, BAYRAK_C_BOS_SAAT);
    unsigned p40 = KodlaCpp(4, 11, 40, 4, BAYRAK_UST_DONEM);
    unsigned p50 = KodlaCpp(5, 13, 50, 5, BAYRAK_REFAKAT);

    liste.EkleSona(30u, p30); // [30]
    liste.EkleBasa(20u, p20); // [20 -> 30]
    liste.EkleBasa(10u, p10); // [10 -> 20 -> 30]
    liste.EkleSona(40u, p40); // [10 -> 20 -> 30 -> 40]
    liste.EkleSona(50u, p50); // [10 -> 20 -> 30 -> 40 -> 50]
    assert(liste.Boyut() == 5);

    printf("\n[Tek Yonlu Liste - Baslangic (5 dugum: 10, 20, 30, 40, 50)]\n");
    liste.Yazdir();

    // 3. Bastaki dugumu (10) sil ve yazdir
    assert(liste.Sil(10u) == true);
    printf("[Bastaki dugum (10) silindikten sonra]\n");
    liste.Yazdir();

    // Ortadaki dugumu (30) sil ve yazdir
    assert(liste.Sil(30u) == true);
    printf("[Ortadaki dugum (30) silindikten sonra]\n");
    liste.Yazdir();

    // Sondaki dugumu (50) sil ve yazdir
    assert(liste.Sil(50u) == true);
    printf("[Sondaki dugum (50) silindikten sonra]\n");
    liste.Yazdir();

    // Olmayan bir kimligi silmeye calismak false dondurmeli
    assert(liste.Sil(999u) == false);
    assert(liste.Boyut() == 2);

    // 4. Kalan elemanlarin (20 ve 40) Ara ile bulundugunu, silinenlerin (10, 30, 50) bulunamadigini dogrula
    assert(liste.Ara(20u, bulunanPaket) == true && bulunanPaket == p20);
    assert(liste.Ara(40u, bulunanPaket) == true && bulunanPaket == p40);

    assert(liste.Ara(10u, bulunanPaket) == false);
    assert(liste.Ara(30u, bulunanPaket) == false);
    assert(liste.Ara(50u, bulunanPaket) == false);

    printf("[BASARILI] Gorev 3.1: Tek yonlu bagli liste bas-orta-son silme testleri gecti!\n");
}

void CiftYonluListeTestleriniCalistir() {
    CiftYonluListe liste;

    // Bos liste guvenlik kontrolu
    assert(liste.BosMu() == true);
    assert(liste.Sil(999u) == false);
    assert(liste.IleriGez().empty());
    assert(liste.GeriGez().empty());

    // 1. 5 kayit ekle (kimlikler: 100, 200, 300, 400, 500)
    liste.EkleSona(100u, KodlaCpp(1, 5, 10, 2, 1));
    liste.EkleSona(200u, KodlaCpp(2, 6, 20, 3, 2));
    liste.EkleSona(300u, KodlaCpp(3, 7, 30, 4, 4));
    liste.EkleSona(400u, KodlaCpp(4, 8, 40, 5, 8));
    liste.EkleSona(500u, KodlaCpp(5, 9, 50, 6, 16));

    // 2. IleriGez ve GeriGez ciktilarinin birbirinin tam tersi oldugunu dogrula
    assert((liste.IleriGez() == std::vector<unsigned>{100u, 200u, 300u, 400u, 500u}));
    assert((liste.GeriGez() == std::vector<unsigned>{500u, 400u, 300u, 200u, 100u}));

    // 3. Ortadaki kaydi (300) sil; iki yonlu baglantilarin da bozulmadigini dogrula
    assert(liste.Sil(300u) == true);
    assert((liste.IleriGez() == std::vector<unsigned>{100u, 200u, 400u, 500u}));
    assert((liste.GeriGez() == std::vector<unsigned>{500u, 400u, 200u, 100u}));

    // 4. Bastaki (100) ve sondaki (500) kayitlari da silip kalan iki yonlu baglantilari dogrula
    assert(liste.Sil(100u) == true);
    assert(liste.Sil(500u) == true);
    assert((liste.IleriGez() == std::vector<unsigned>{200u, 400u}));
    assert((liste.GeriGez() == std::vector<unsigned>{400u, 200u}));
    assert(liste.bas != nullptr && liste.bas->onceki == nullptr);
    assert(liste.son != nullptr && liste.son->sonraki == nullptr);

    // Olmayan kayit silme denemesi false dondurmeli
    assert(liste.Sil(300u) == false);

    printf("[BASARILI] Gorev 3.2: Cift yonlu bagli liste ileri-geri gezinti ve silme testleri gecti!\n");
}

void DaireselListeTestleriniCalistir() {
    DaireselListe halka;
    unsigned nobetci = 0;

    // 1. Bos listede SiradakiNobetci ve ElemanSayisi cokmeden dogru donmeli
    assert(halka.BosMu() == true);
    assert(halka.ElemanSayisi() == 0);
    assert(halka.SiradakiNobetci(nobetci) == false);

    // 2. Sirasiyla 3 gonullu ekle (1, 2, 3)
    halka.Ekle(1u, KodlaCpp(1, 0, 10, 4, BAYRAK_A_BOLGE | BAYRAK_B_YETKIN));
    assert(halka.ElemanSayisi() == 1);
    assert(halka.bas->sonraki == halka.bas); // Tek dugumde kendine isaret kontrolu

    halka.Ekle(2u, KodlaCpp(2, 0, 20, 6, BAYRAK_B_YETKIN | BAYRAK_C_BOS_SAAT));
    halka.Ekle(3u, KodlaCpp(3, 0, 30, 8, BAYRAK_A_BOLGE | BAYRAK_UST_DONEM));

    // 3. ElemanSayisi() == 3 ve dairesel halka baglantisi kontrolu
    assert(halka.ElemanSayisi() == 3);
    assert(halka.son != nullptr && halka.son->sonraki == halka.bas);

    // 4. 7 kez art arda SiradakiNobetci cagir; donen siranin {1, 2, 3, 1, 2, 3, 1} oldugunu dogrula
    const unsigned beklenenSira[7] = { 1u, 2u, 3u, 1u, 2u, 3u, 1u };
    for (int i = 0; i < 7; ++i) {
        assert(halka.SiradakiNobetci(nobetci) == true);
        assert(nobetci == beklenenSira[i]);
    }

    printf("[BASARILI] Gorev 3.3: Dairesel bagli liste (1,2,3,1,2,3,1 nobet sirasi) testi gecti!\n");
}

void BstTestleriniCalistir() {
    IkiliAramaAgaci bst;
    unsigned bulunanPaket = 0;

    // Bos agac guvenlik kontrolu
    assert(bst.BosMu() == true);
    assert(bst.Yukseklik() == 0);
    assert(bst.Ara(50u, bulunanPaket) == false);

    // 1. Rehberdeki ornek sirayla 50, 30, 70, 20, 40, 60, 80 anahtarlarini ekle
    const unsigned anahtarlar[7] = { 50u, 30u, 70u, 20u, 40u, 60u, 80u };
    for (int i = 0; i < 7; ++i) {
        unsigned k = anahtarlar[i];
        unsigned p = KodlaCpp(static_cast<unsigned>(i + 1), 8u, k, 3u, BAYRAK_B_YETKIN);
        bst.Ekle(k, p);
    }

    // 2. Uc dolasma (Inorder, Preorder, Postorder) ciktilarini dogrula
    assert((bst.Inorder() == std::vector<unsigned>{20u, 30u, 40u, 50u, 60u, 70u, 80u}));
    assert((bst.Preorder() == std::vector<unsigned>{50u, 30u, 20u, 40u, 70u, 60u, 80u}));
    assert((bst.Postorder() == std::vector<unsigned>{20u, 40u, 30u, 60u, 80u, 70u, 50u}));

    // 3. Yukseklik, AralikSay ve Ara testlerini dogrula
    assert(bst.Yukseklik() == 3);
    assert(bst.AralikSay(30u, 70u) == 5); // {30, 40, 50, 60, 70}

    assert(bst.Ara(40u, bulunanPaket) == true);
    assert(Bina(bulunanPaket) == 40u);
    assert(bst.Ara(999u, bulunanPaket) == false);

    // Ayni anahtarla Ekle cagrildiginda paket guncellenmeli ve yukseklik degismemeli
    unsigned guncelPaket = KodlaCpp(9u, 15u, 40u, 7u, BAYRAK_REFAKAT);
    bst.Ekle(40u, guncelPaket);
    assert(bst.Yukseklik() == 3);
    assert(bst.Ara(40u, bulunanPaket) == true && bulunanPaket == guncelPaket);

    printf("[BASARILI] Gorev 3.4: BST ekleme, arama ve Inorder/Preorder/Postorder testleri gecti!\n");
}

// Yardimci: AVL agacindaki her dugumun |DengeFaktoru| <= 1 kuralina uydugunu ozyinelemeli dogrular
static bool AvlDengeliMiRec(const AVLAgaci& avl, AVLDugum* dugum) {
    if (dugum == nullptr) {
        return true;
    }
    int denge = avl.DengeFaktoru(dugum);
    if (denge < -1 || denge > 1) {
        return false;
    }
    return AvlDengeliMiRec(avl, dugum->sol) && AvlDengeliMiRec(avl, dugum->sag);
}

void AvlTestleriniCalistir() {
    // Dort rotasyon tipini de (LL, RR, LR, RL) tek tek dogrula
    {
        AVLAgaci llAgac, lrAgac, rlAgac;
        // LL (30 -> 20 -> 10): SagaDondur ile kok 20 olmali
        llAgac.Ekle(30u, 1u); llAgac.Ekle(20u, 2u); llAgac.Ekle(10u, 3u);
        assert(llAgac.kok != nullptr && llAgac.kok->anahtar == 20u && llAgac.Yukseklik() == 2);

        // LR (30 -> 10 -> 20): SolaDondur + SagaDondur ile kok 20 olmali
        lrAgac.Ekle(30u, 1u); lrAgac.Ekle(10u, 2u); lrAgac.Ekle(20u, 3u);
        assert(lrAgac.kok != nullptr && lrAgac.kok->anahtar == 20u && lrAgac.Yukseklik() == 2);

        // RL (10 -> 30 -> 20): SagaDondur + SolaDondur ile kok 20 olmali
        rlAgac.Ekle(10u, 1u); rlAgac.Ekle(30u, 2u); rlAgac.Ekle(20u, 3u);
        assert(rlAgac.kok != nullptr && rlAgac.kok->anahtar == 20u && rlAgac.Yukseklik() == 2);
    }

    // 1. Sade BST ve AVL Agaci nesnelerini olustur
    IkiliAramaAgaci bst;
    AVLAgaci avl;

    // 2. 1'den 100'e kadar sirali anahtarlari her iki agaca da ekle
    for (unsigned i = 1; i <= 100; ++i) {
        unsigned paket = KodlaCpp(i % 16u, (i * 5u) % 16u, i % 256u, (i % 8u) + 1u, BAYRAK_A_BOLGE | BAYRAK_B_YETKIN);
        bst.Ekle(i, paket);
        avl.Ekle(i, paket);

        // Her ekleme adimindan sonra avl.Inorder() ciktisinin kucukten buyuge sirali kaldigini dogrula
        std::vector<unsigned> sirali = avl.Inorder();
        assert(sirali.size() == i);
        for (unsigned j = 0; j < i; ++j) {
            assert(sirali[j] == j + 1u);
        }
    }

    // 3. Yukseklik karsilastirmasi: Sade BST = 100 (dejenere bagli liste), AVL = 7 (<= 8, dengeli O(log N))
    int bstYuk = bst.Yukseklik();
    int avlYuk = avl.Yukseklik();
    assert(bstYuk == 100);
    assert(avlYuk == 7 && avlYuk <= 8);
    assert(AvlDengeliMiRec(avl, avl.kok) == true);

    printf("Sade BST Yuksekligi: %d | AVL Agaci Yuksekligi: %d\n", bstYuk, avlYuk);

    // 4. Ara fonksiyonuyla mevcut (1, 50, 100) ve olmayan (101) anahtarlari dogrula
    unsigned bulunan = 0;
    assert(avl.Ara(1u, bulunan) == true && Bina(bulunan) == 1u);
    assert(avl.Ara(50u, bulunan) == true && Bina(bulunan) == 50u);
    assert(avl.Ara(100u, bulunan) == true && Bina(bulunan) == 100u);
    assert(avl.Ara(101u, bulunan) == false);

    printf("[BASARILI] Gorev 3.5: AVL agaci rotasyon ve 1-100 denge testi gecti!\n");
}








