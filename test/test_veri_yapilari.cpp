#include "../src/veri_yapilari/yigin_kuyruk.h"
#include "../src/veri_yapilari/bagli_listeler.h"
#include "../src/veri_yapilari/agaclar.h"
#include "../src/veri_yapilari/max_heap.h"
#include "../src/veri_yapilari/hash_tablosu.h"
#include "../src/veri_yapilari/kampus_grafi.h"
#include "test_ortak.h"

#include <cstdint>
#include <string>
#include <utility>

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif

int main()
{
#if defined(_MSC_VER) && defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    using namespace kampus::veri;

    Yigin<int> yigin;
    TEST_DOGRULA(yigin.bosMu());
    int deger = 0;
    TEST_DOGRULA(!yigin.cikar(deger));
    yigin.push(7);
    TEST_DOGRULA(yigin.peek() != nullptr);
    TEST_ESIT(7, *yigin.peek());
    Yigin<int> yiginKopya(yigin);
    Yigin<int> yiginAtama;
    yiginAtama = yiginKopya;
    TEST_ESIT(1U, yiginAtama.boyut());
    TEST_DOGRULA(yiginAtama.cikar(deger));
    TEST_ESIT(7, deger);
    TEST_DOGRULA(yiginAtama.bosMu());
    yigin.temizle();

    DaireselQueue<int> kuyruk(3);
    TEST_DOGRULA(kuyruk.bosMu());
    TEST_DOGRULA(!kuyruk.doluMu());
    TEST_DOGRULA(!kuyruk.cikar(deger));
    kuyruk.enqueue(4);
    kuyruk.ekle(5);
    TEST_DOGRULA(kuyruk.front() != nullptr);
    TEST_ESIT(4, *kuyruk.front());
    TEST_DOGRULA(kuyruk.cikar(deger));
    TEST_ESIT(4, deger);
    kuyruk.enqueue(6);
    kuyruk.enqueue(7);
    TEST_DOGRULA(kuyruk.doluMu());
    TEST_DOGRULA(kuyruk.cikar(deger));
    TEST_ESIT(5, deger);
    TEST_DOGRULA(kuyruk.cikar(deger));
    TEST_ESIT(6, deger);
    TEST_DOGRULA(kuyruk.cikar(deger));
    TEST_ESIT(7, deger);
    TEST_DOGRULA(kuyruk.bosMu());
    kuyruk.temizle();

    TekYonluListe tek;
    tek.basaEkle(ListeOgesi{ 1U, 10U });
    tek.sonaEkle(ListeOgesi{ 2U, 20U });
    TEST_DOGRULA(tek.bul(1U));
    TEST_DOGRULA(tek.sil(2U));
    TekYonluListe tekKopya(tek);
    TekYonluListe tekAtama;
    tekAtama = tekKopya;
    TEST_ESIT(1U, tekAtama.boyut());
    tek.temizle();
    tekKopya.temizle();
    tekAtama.temizle();

    CiftYonluListe cift;
    cift.basaEkle(ListeOgesi{ 3U, 30U });
    cift.sonaEkle(ListeOgesi{ 4U, 40U });
    TEST_DOGRULA(cift.bul(4U));
    TEST_DOGRULA(cift.sil(3U));
    CiftYonluListe ciftKopya(cift);
    CiftYonluListe ciftAtama;
    ciftAtama = ciftKopya;
    TEST_ESIT(1U, ciftAtama.boyut());
    cift.temizle();
    ciftKopya.temizle();
    ciftAtama.temizle();

    DaireselListe dairesel;
    dairesel.sonaEkle(ListeOgesi{ 5U, 50U });
    dairesel.basaEkle(ListeOgesi{ 6U, 60U });
    TEST_DOGRULA(dairesel.bul(5U));
    TEST_DOGRULA(dairesel.sil(6U));
    DaireselListe daireselKopya(dairesel);
    DaireselListe daireselAtama;
    daireselAtama = daireselKopya;
    TEST_ESIT(1U, daireselAtama.boyut());
    dairesel.temizle();
    daireselKopya.temizle();
    daireselAtama.temizle();

    HiyerarsikAgac hiyerarsi;
    hiyerarsi.kokAyarla(1U, "kok");
    hiyerarsi.ekle(1U, 2U, "cocuk");
    TEST_DOGRULA(hiyerarsi.bul(2U) != nullptr);
    TEST_DOGRULA(hiyerarsi.dugumSayisi() >= 2U);

    BSTAgaci bst;
    AVLAgaci avl;
    for (uint32_t id = 1U; id <= 100U; ++id)
    {
        bst.ekle(static_cast<int>(id), id * 10U);
        avl.ekle(static_cast<int>(id), id * 10U);
    }
    TEST_ESIT(100, bst.yukseklik());
    TEST_ESIT(7, avl.yukseklik());
    TEST_DOGRULA(avl.dengeliMi());
    TEST_DOGRULA(bst.varMi(50));
    TEST_DOGRULA(avl.varMi(50));
    TEST_DOGRULA(bst.bul(50) != nullptr);
    TEST_ESIT(500U, *bst.bul(50));
    TEST_DOGRULA(avl.bul(50) != nullptr);
    TEST_ESIT(500U, *avl.bul(50));
    bst.sil(50);
    avl.sil(50);
    TEST_DOGRULA(!bst.varMi(50));
    TEST_DOGRULA(!avl.varMi(50));
    TEST_DOGRULA(avl.dengeliMi());

    HeapOgesi oge{ 8, 1U };
    HeapOgesi cikan{};
    MaxHeap maxHeap;
    MinHeap minHeap;
    TEST_DOGRULA(!maxHeap.cikarMax(cikan));
    TEST_DOGRULA(!minHeap.cikarMin(cikan));
    maxHeap.ekle(oge);
    minHeap.ekle(oge);
    TEST_DOGRULA(maxHeap.ust(cikan));
    TEST_ESIT(8, cikan.oncelik);
    TEST_DOGRULA(minHeap.ust(cikan));
    TEST_ESIT(8, cikan.oncelik);
    TEST_DOGRULA(maxHeap.cikarMax(cikan));
    TEST_ESIT(1U, cikan.id);
    TEST_DOGRULA(minHeap.cikarMin(cikan));
    TEST_ESIT(1U, cikan.id);
    TEST_DOGRULA(maxHeap.bosMu());
    TEST_DOGRULA(minHeap.bosMu());

    for (int i = 1; i <= 50; ++i)
    {
        TEST_DOGRULA(maxHeap.ekle(i, static_cast<uint32_t>(i)));
        TEST_DOGRULA(minHeap.ekle(i, static_cast<uint32_t>(i)));
    }
    TEST_DOGRULA(maxHeap.cikarMax(cikan));
    TEST_ESIT(50, cikan.oncelik);
    TEST_DOGRULA(minHeap.cikarMin(cikan));
    TEST_ESIT(1, cikan.oncelik);

    HashTablosu<uint32_t, uint32_t> hash;
    TEST_ESIT(101U, hash.kovaSayisi());
    for (uint32_t id = 0U; id < 1000U; ++id)
    {
        TEST_DOGRULA(hash.ekle(id, id + 100U));
    }
    TEST_ESIT(1000U, hash.boyut());
    TEST_DOGRULA(hash.varMi(500U));
    TEST_DOGRULA(hash.bul(500U) != nullptr);
    TEST_ESIT(600U, *hash.bul(500U));
    TEST_DOGRULA(hash.guncelle(500U, 900U));
    TEST_DOGRULA(hash.bul(500U) != nullptr);
    TEST_ESIT(900U, *hash.bul(500U));
    TEST_DOGRULA(hash.sil(500U));
    TEST_DOGRULA(!hash.varMi(500U));
    hash.yenidenIndeksle(211U);
    TEST_DOGRULA(hash.kovaSayisi() == 211U);

    HashTablosu<std::string, int> metinHash;
    TEST_DOGRULA(metinHash.ekle(std::string("ogrenci"), 42));
    TEST_DOGRULA(metinHash.varMi(std::string("ogrenci")));
    TEST_DOGRULA(metinHash.bul(std::string("ogrenci")) != nullptr);
    TEST_ESIT(42, *metinHash.bul(std::string("ogrenci")));

    KampusGrafi graf;
    TEST_DOGRULA(graf.kenarEkle(0, 1, 2, true));
    TEST_DOGRULA(graf.kenarEkle(1, 2, 2, false));
    TEST_DOGRULA(graf.kenarEkle(0, 2, 9, true));
    YolSonucu yol{};
    TEST_DOGRULA(graf.engelsizDijkstra(0, 2, yol));
    TEST_ESIT(2, yol.yolUzunlugu);
    TEST_ESIT(9, yol.toplamMesafe);
    TEST_DOGRULA(graf.bfs(0, 2, yol));
    TEST_ESIT(2, yol.yolUzunlugu);
    TEST_DOGRULA(graf.engelsizDijkstra(1, 2, yol));
    TEST_ESIT(11, yol.toplamMesafe);
    TEST_DOGRULA(graf.bfs(1, 2, yol));
    TEST_DOGRULA(graf.bfs(1, 2, yol, true));
    TEST_DOGRULA(graf.kenarEkle(10, 11, 3, false));
    TEST_DOGRULA(!graf.engelsizDijkstra(10, 11, yol));
    TEST_DOGRULA(graf.bfs(10, 11, yol));
    TEST_DOGRULA(!graf.bfs(10, 11, yol, true));
    graf.temizle();
    TEST_DOGRULA(!graf.bfs(0, 1, yol));

    return testRaporuYazdir();
}
