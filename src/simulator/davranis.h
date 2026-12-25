#ifndef KAMPUS_DAVRANIS_H
#define KAMPUS_DAVRANIS_H
// Ogrenci davranisi simulatoru (analiz 3.6.6). Sayilar GELISTIRICI VARSAYIMIDIR; gercek veri degildir.
// Kurallar egitimden once sabitlenmistir, model daha iyi gorunsun diye degistirilmez.
#include <cstdint>
#include <vector>
#include "../yapay_zeka/uyum_agi.h"

namespace kampus::simulator {

enum class Secim : std::uint8_t { RASTGELE, KOD_FARKI, EN_YAKIN, GECMIS_ORAN, UYUM_KAYAN, UYUM_INT8, UST_SINIR, SAYI };
const char* SecimAdi(Secim s);

// saatAlt/saatUst: bir kisinin haftalik saatlerinin bos olma olasiligi bu aralikta secilir.
struct Varsayim { double tolerans = 1.0, kisilik = 1.0, gorevEki = 0.0, belirginlik = 1.0, saatAlt = 0.05, saatUst = 0.55; };

Varsayim CesitliVarsayim(std::uint32_t tohum);   // egitim icin: her sanal kampus farkli davranir

// Her aday kumesinde ilk siradaki adayin GERCEK basari olasiligi toplanir.
struct IlkOneriOlcumu { double toplam[static_cast<int>(Secim::SAYI)] = {}; std::uint64_t kume = 0u, esitlik = 0u; };  // esitlik: int8 puaninda ilk iki aday ayni

struct SimAyar {
    std::uint32_t tohum = 1u;
    int gun = 120, isinma = 30, gunlukKapasite = 8;
    bool rastgeleSira = false;                    // false: Assembly oncelik puani + acilis sirasi
    Secim secim = Secim::EN_YAKIN;
    int haftalikSinir = 99;                       // 1, 2 veya sinirsiz
    const yz::UyumModeli* model = nullptr;
    Varsayim varsayim{};
    std::vector<yz::Ornek>* ornekler = nullptr;   // egitim verisi toplama
    int ornekGunu = 30;                           // ornekler bu gunden baslar
    double kesif = 0.0;                           // bu olasilikla rastgele aday secilir (yalnizca veri toplarken)
    bool gecmisYok = false;                       // kisi ve kampus gecmisi oznitelikleri bilinmiyor
    IlkOneriOlcumu* ilk = nullptr;
};

struct SimSonuc {
    int talep = 0, karsilanan = 0, refakat = 0, refakatKarsilanan = 0;
    double ilkBasari = 0.0;                       // gercekten yapilan ilk onerilerin ortalama basari olasiligi
    double yukPayi = 0.0;                         // en yogun %10 destekcinin tamamlanan islerdeki payi
    std::uint32_t ozet = 0u;                      // tekrarlanabilirlik denetimi
};

SimSonuc Calistir(const SimAyar& ayar);

} // namespace kampus::simulator
#endif
