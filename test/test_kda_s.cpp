#include "../src/kda_s/sistolik.h"
#include "../src/asm_cekirdek/noron_asm.h"
#include "test_ortak.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#if defined(_MSC_VER)
#pragma warning(push, 3)
#endif
#include <windows.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#endif

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif

namespace
{
using namespace kampus::kda_s;
using namespace kampus::asm_cekirdek;

// Bagimsiz naif int64 matris carpimi (sozlesme: girdi[yigin x giris], agirlik[giris x cikis], cikti[yigin x cikis]).
std::vector<std::int32_t> naifMatrisCarp(int yigin, int giris, int cikis,
                                         const std::int8_t* girdi,
                                         const std::int8_t* agirlik,
                                         const std::int32_t* bias)
{
    std::vector<std::int32_t> sonuc(static_cast<std::size_t>(yigin) * static_cast<std::size_t>(cikis), 0);
    for (int b = 0; b < yigin; ++b)
    {
        for (int c = 0; c < cikis; ++c)
        {
            std::int64_t toplam = (bias != nullptr) ? static_cast<std::int64_t>(bias[c]) : 0;
            for (int g = 0; g < giris; ++g)
            {
                const std::size_t gIndeks = static_cast<std::size_t>(b) * static_cast<std::size_t>(giris) +
                                            static_cast<std::size_t>(g);
                const std::size_t wIndeks = static_cast<std::size_t>(g) * static_cast<std::size_t>(cikis) +
                                            static_cast<std::size_t>(c);
                toplam += static_cast<std::int64_t>(girdi[gIndeks]) *
                          static_cast<std::int64_t>(agirlik[wIndeks]);
            }
            const std::size_t cIndeks = static_cast<std::size_t>(b) * static_cast<std::size_t>(cikis) +
                                        static_cast<std::size_t>(c);
            sonuc[cIndeks] = static_cast<std::int32_t>(toplam);
        }
    }
    return sonuc;
}

// Bagimsiz naif int64 noron ic carpimi.
std::int32_t naifNoronTopla(const std::int8_t* girdi, const std::int8_t* agirlik,
                            std::int32_t adet, std::int32_t bias)
{
    std::int64_t toplam = static_cast<std::int64_t>(bias);
    if (adet > 0)
    {
        for (std::int32_t i = 0; i < adet; ++i)
        {
            toplam += static_cast<std::int64_t>(girdi[i]) *
                      static_cast<std::int64_t>(agirlik[i]);
        }
    }
    return static_cast<std::int32_t>(toplam);
}

// Bagimsiz naif 32-bit ortak 1-bit sayaci.
std::uint32_t naifOrtakSaat(std::uint32_t a, std::uint32_t b)
{
    const std::uint32_t ortak = a & b;
    std::uint32_t sayac = 0U;
    for (int bit = 0; bit < 32; ++bit)
    {
        if ((ortak & (1U << bit)) != 0U)
        {
            ++sayac;
        }
    }
    return sayac;
}

// 3.5.3 sozlesmesine gore beklenen cevrim hesabi.
std::uint32_t naifBeklenenCevrim(int yigin, int giris, int cikis)
{
    const std::uint32_t karo = static_cast<std::uint32_t>((giris + BOYUT - 1) / BOYUT);
    const std::uint32_t karoCevrimi = static_cast<std::uint32_t>(8 + yigin + 8 + cikis - 2);
    return karo * karoCevrimi;
}

bool vektorEsitMi(const std::vector<std::int32_t>& a, const std::vector<std::int32_t>& b)
{
    return a.size() == b.size() && a == b;
}

// 1. 1000 rastgele is: yigin {1,8,32,64,255 ve rastgele}, giris 1..64, cikis 1..8, int8 tam aralik, bias'li ve bias'siz.
void testRastgeleIsler()
{
    std::mt19937 rng(20261225U);
    std::uniform_int_distribution<int> yiginDagilim(1, MAKS_YIGIN);
    std::uniform_int_distribution<int> girisDagilim(1, MAKS_GIRIS);
    std::uniform_int_distribution<int> cikisDagilim(1, MAKS_CIKIS);
    std::uniform_int_distribution<int> int8Dagilim(-128, 127);
    std::uniform_int_distribution<int> biasDagilim(-100000, 100000);

    constexpr int SABIT_YIGINLAR[5] = { 1, 8, 32, 64, 255 };
    constexpr int TOPLAM_IS = 1000;
    constexpr std::int32_t BEKCI_DEGER = 0x5A5A5A5A;

    SistolikDizi dizi;
    int kdaHataSayisi = 0;
    int cppHataSayisi = 0;
    int cevrimHataSayisi = 0;
    int hataDonusSayisi = 0;

    for (int i = 0; i < TOPLAM_IS; ++i)
    {
        const int yigin = (i % 10 < 5) ? SABIT_YIGINLAR[i % 10] : yiginDagilim(rng);
        const int giris = (i < MAKS_GIRIS) ? (i + 1) : girisDagilim(rng);
        const int cikis = (i < MAKS_CIKIS) ? (i + 1) : cikisDagilim(rng);
        const int katman = i & 1;
        const bool biasli = (((i / 2) & 1) == 0);

        std::vector<std::int8_t> girdi(static_cast<std::size_t>(yigin) * static_cast<std::size_t>(giris));
        std::vector<std::int8_t> agirlik(static_cast<std::size_t>(giris) * static_cast<std::size_t>(cikis));
        std::vector<std::int32_t> bias(static_cast<std::size_t>(cikis));

        for (std::int8_t& v : girdi)
        {
            v = static_cast<std::int8_t>(int8Dagilim(rng));
        }
        for (std::int8_t& w : agirlik)
        {
            w = static_cast<std::int8_t>(int8Dagilim(rng));
        }
        for (std::int32_t& b : bias)
        {
            b = static_cast<std::int32_t>(biasDagilim(rng));
        }

        const std::int32_t* biasPtr = biasli ? bias.data() : nullptr;
        const std::vector<std::int32_t> beklenen = naifMatrisCarp(yigin, giris, cikis, girdi.data(), agirlik.data(), biasPtr);

        std::vector<std::int32_t> ciktiCpp(beklenen.size(), BEKCI_DEGER);
        MatrisCarp_CPP(yigin, giris, cikis, girdi.data(), agirlik.data(), biasPtr, ciktiCpp.data());
        if (!vektorEsitMi(beklenen, ciktiCpp))
        {
            if (cppHataSayisi < 5)
            {
                std::cerr << "Rastgele is " << i << " MatrisCarp_CPP uyusmadi (B=" << yigin
                          << ", G=" << giris << ", C=" << cikis << ")\n";
            }
            ++cppHataSayisi;
        }

        const std::uint32_t tanimlayici = IsPaketle(IsAlanlari{ 0, katman, yigin, giris, cikis });
        std::vector<std::int32_t> ciktiKda(beklenen.size(), BEKCI_DEGER);
        const Hata h = dizi.calistir(tanimlayici, girdi.data(), agirlik.data(), biasPtr, ciktiKda.data());
        if (h != Hata::YOK || dizi.durum() != Durum::BITTI)
        {
            if (hataDonusSayisi < 5)
            {
                std::cerr << "Rastgele is " << i << " calistir hatasi: " << static_cast<int>(h) << '\n';
            }
            ++hataDonusSayisi;
        }
        if (!vektorEsitMi(beklenen, ciktiKda))
        {
            if (kdaHataSayisi < 5)
            {
                std::cerr << "Rastgele is " << i << " KDA-S cikti uyusmadi (B=" << yigin
                          << ", G=" << giris << ", C=" << cikis << ", bias=" << biasli << ")\n";
            }
            ++kdaHataSayisi;
        }
        const std::uint32_t beklenenCev = BeklenenCevrim(yigin, giris, cikis);
        if (dizi.olcum().cevrim != beklenenCev || beklenenCev != naifBeklenenCevrim(yigin, giris, cikis))
        {
            if (cevrimHataSayisi < 5)
            {
                std::cerr << "Rastgele is " << i << " cevrim uyusmadi: gercek=" << dizi.olcum().cevrim
                          << ", beklenen=" << beklenenCev << '\n';
            }
            ++cevrimHataSayisi;
        }
    }

    TEST_ESIT(0, hataDonusSayisi);
    TEST_ESIT(0, cppHataSayisi);
    TEST_ESIT(0, kdaHataSayisi);
    TEST_ESIT(0, cevrimHataSayisi);
}

// 2. Uc degerler: hepsi -128, hepsi 127, karisik; giris 64.
void testUcDegerler()
{
    constexpr int GIRIS = 64;
    constexpr int CIKIS = 8;
    constexpr int YIGIN = 12;

    SistolikDizi dizi;
    const std::uint32_t tanim = IsPaketle(IsAlanlari{ 0, 0, YIGIN, GIRIS, CIKIS });

    auto dene = [&](const std::vector<std::int8_t>& girdi,
                    const std::vector<std::int8_t>& agirlik,
                    const std::int32_t* bias)
    {
        const std::vector<std::int32_t> beklenen = naifMatrisCarp(YIGIN, GIRIS, CIKIS, girdi.data(), agirlik.data(), bias);
        std::vector<std::int32_t> ciktiCpp(beklenen.size(), -999999);
        std::vector<std::int32_t> ciktiKda(beklenen.size(), -999999);

        MatrisCarp_CPP(YIGIN, GIRIS, CIKIS, girdi.data(), agirlik.data(), bias, ciktiCpp.data());
        const Hata h = dizi.calistir(tanim, girdi.data(), agirlik.data(), bias, ciktiKda.data());

        TEST_ESIT(Hata::YOK, h);
        TEST_ESIT(Durum::BITTI, dizi.durum());
        TEST_DOGRULA(vektorEsitMi(beklenen, ciktiCpp));
        TEST_DOGRULA(vektorEsitMi(beklenen, ciktiKda));
    };

    const std::size_t girdiBoyut = static_cast<std::size_t>(YIGIN) * static_cast<std::size_t>(GIRIS);
    const std::size_t agirlikBoyut = static_cast<std::size_t>(GIRIS) * static_cast<std::size_t>(CIKIS);
    const std::int32_t biasOrnek[CIKIS] = { -1048576, -128, -1, 0, 1, 127, 50000, 1048576 };

    // Hepsi -128 -> her eleman 64 * (-128) * (-128) = +1048576
    std::vector<std::int8_t> hepsiMinGirdi(girdiBoyut, static_cast<std::int8_t>(-128));
    std::vector<std::int8_t> hepsiMinAgirlik(agirlikBoyut, static_cast<std::int8_t>(-128));
    dene(hepsiMinGirdi, hepsiMinAgirlik, nullptr);
    dene(hepsiMinGirdi, hepsiMinAgirlik, biasOrnek);

    // Hepsi 127 -> her eleman 64 * 127 * 127 = +1032256
    std::vector<std::int8_t> hepsiMaksGirdi(girdiBoyut, static_cast<std::int8_t>(127));
    std::vector<std::int8_t> hepsiMaksAgirlik(agirlikBoyut, static_cast<std::int8_t>(127));
    dene(hepsiMaksGirdi, hepsiMaksAgirlik, nullptr);
    dene(hepsiMaksGirdi, hepsiMaksAgirlik, biasOrnek);

    // Zit uclar (-128 x 127 ve 127 x -128 -> -1040384)
    dene(hepsiMinGirdi, hepsiMaksAgirlik, nullptr);
    dene(hepsiMaksGirdi, hepsiMinAgirlik, biasOrnek);

    // Hepsi 0 (yalnizca bias kalmali)
    std::vector<std::int8_t> hepsiSifirGirdi(girdiBoyut, static_cast<std::int8_t>(0));
    std::vector<std::int8_t> hepsiSifirAgirlik(agirlikBoyut, static_cast<std::int8_t>(0));
    dene(hepsiSifirGirdi, hepsiSifirAgirlik, nullptr);
    dene(hepsiSifirGirdi, hepsiSifirAgirlik, biasOrnek);

    // Karisik uc degerler: {-128, 127, 0, -1, 1}
    constexpr std::int8_t ORUNTU[5] = { -128, 127, 0, -1, 1 };
    std::vector<std::int8_t> karisikGirdi(girdiBoyut);
    std::vector<std::int8_t> karisikAgirlik(agirlikBoyut);
    for (std::size_t i = 0; i < girdiBoyut; ++i)
    {
        karisikGirdi[i] = ORUNTU[i % 5U];
    }
    for (std::size_t i = 0; i < agirlikBoyut; ++i)
    {
        karisikAgirlik[i] = ORUNTU[(i * 3U + 1U) % 5U];
    }
    dene(karisikGirdi, karisikAgirlik, nullptr);
    dene(karisikGirdi, karisikAgirlik, biasOrnek);
}

// 3. 3.5.4'teki 3x3 ornek: X=[[5,2,1],[3,4,2]], W=[[1,2,0],[3,-1,2],[0,4,1]] -> [[11,12,5],[15,10,10]].
void testOrnek3x3()
{
    const std::int8_t X[6] = {
        5, 2, 1,
        3, 4, 2
    };
    const std::int8_t W[9] = {
        1,  2, 0,
        3, -1, 2,
        0,  4, 1
    };
    const std::vector<std::int32_t> beklenen = {
        11, 12,  5,
        15, 10, 10
    };

    const std::vector<std::int32_t> naifSonuc = naifMatrisCarp(2, 3, 3, X, W, nullptr);
    TEST_DOGRULA(vektorEsitMi(beklenen, naifSonuc));

    std::vector<std::int32_t> ciktiCpp(6, -1);
    MatrisCarp_CPP(2, 3, 3, X, W, nullptr, ciktiCpp.data());
    TEST_DOGRULA(vektorEsitMi(beklenen, ciktiCpp));

    SistolikDizi dizi;
    const std::uint32_t tanim = IsPaketle(IsAlanlari{ 0, 0, 2, 3, 3 });
    std::vector<std::int32_t> ciktiKda(6, -1);
    TEST_ESIT(Hata::YOK, dizi.calistir(tanim, X, W, nullptr, ciktiKda.data()));
    TEST_DOGRULA(vektorEsitMi(beklenen, ciktiKda));
    TEST_ESIT(19U, BeklenenCevrim(2, 3, 3));
    TEST_ESIT(19U, dizi.olcum().cevrim);

    // Ayni ornek bias eklenerek de dogrulanir.
    const std::int32_t bias[3] = { 100, -50, 7 };
    const std::vector<std::int32_t> beklenenBiasli = {
        111, -38, 12,
        115, -40, 17
    };
    std::vector<std::int32_t> ciktiKdaBiasli(6, 0);
    std::vector<std::int32_t> ciktiCppBiasli(6, 0);
    MatrisCarp_CPP(2, 3, 3, X, W, bias, ciktiCppBiasli.data());
    TEST_ESIT(Hata::YOK, dizi.calistir(tanim, X, W, bias, ciktiKdaBiasli.data()));
    TEST_DOGRULA(vektorEsitMi(beklenenBiasli, ciktiCppBiasli));
    TEST_DOGRULA(vektorEsitMi(beklenenBiasli, ciktiKdaBiasli));
}

// 4. Cevrim: BeklenenCevrim == olcum().cevrim ve Uyum Agi 32-32-2 icin yigin 1/8/32/64 -> 436/576/1056/1696.
void testCevrimVeUyumAgi()
{
    struct UyumDurumu
    {
        int yigin;
        std::uint32_t beklenenToplamCevrim;
        std::uint64_t beklenenToplamCarpTopla;
    };

    constexpr UyumDurumu DURUMLAR[4] = {
        {  1,  436U,  1088ULL },
        {  8,  576U,  8704ULL },
        { 32, 1056U, 34816ULL },
        { 64, 1696U, 69632ULL }
    };

    SistolikDizi dizi;
    for (const UyumDurumu& d : DURUMLAR)
    {
        const std::uint32_t beklenenK0 = BeklenenCevrim(d.yigin, 32, 8);   // gizli katman: 8 noronluk 4 is
        const std::uint32_t beklenenK1 = BeklenenCevrim(d.yigin, 32, 2);
        TEST_ESIT(naifBeklenenCevrim(d.yigin, 32, 8), beklenenK0);
        TEST_ESIT(naifBeklenenCevrim(d.yigin, 32, 2), beklenenK1);
        TEST_ESIT(d.beklenenToplamCevrim, 4U * beklenenK0 + beklenenK1);

        // Katman 0'in bir isi: yigin x 32 * 32 x 8
        std::vector<std::int8_t> girdi0(static_cast<std::size_t>(d.yigin) * 32U, static_cast<std::int8_t>(2));
        std::vector<std::int8_t> agirlik0(32U * 8U, static_cast<std::int8_t>(3));
        std::vector<std::int32_t> cikti0(static_cast<std::size_t>(d.yigin) * 8U, 0);
        const std::uint32_t tanim0 = IsPaketle(IsAlanlari{ 0, 0, d.yigin, 32, 8 });
        TEST_ESIT(Hata::YOK, dizi.calistir(tanim0, girdi0.data(), agirlik0.data(), nullptr, cikti0.data()));
        const Olcum olcum0 = dizi.olcum();
        TEST_ESIT(beklenenK0, olcum0.cevrim);

        // Katman 1: yigin x 32 * 32 x 2
        std::vector<std::int8_t> girdi1(static_cast<std::size_t>(d.yigin) * 32U, static_cast<std::int8_t>(4));
        std::vector<std::int8_t> agirlik1(32U * 2U, static_cast<std::int8_t>(-5));
        std::vector<std::int32_t> cikti1(static_cast<std::size_t>(d.yigin) * 2U, 0);
        const std::uint32_t tanim1 = IsPaketle(IsAlanlari{ 0, 1, d.yigin, 32, 2 });
        TEST_ESIT(Hata::YOK, dizi.calistir(tanim1, girdi1.data(), agirlik1.data(), nullptr, cikti1.data()));
        const Olcum olcum1 = dizi.olcum();
        TEST_ESIT(beklenenK1, olcum1.cevrim);

        TEST_ESIT(d.beklenenToplamCevrim, 4U * olcum0.cevrim + olcum1.cevrim);
        TEST_ESIT(d.beklenenToplamCarpTopla, 4ULL * olcum0.yararliCarpTopla + olcum1.yararliCarpTopla);
    }
}

// 5. baslat + cevrimIlerle dongusu ile calistir ayni cikti ve cevrim; durum sirasi ve AKIT hic atlanmaz.
void testAdimAdimVeDurumMakinesi()
{
    // DurumMetni bos veya nullptr donmemeli.
    const Durum tumDurumlar[5] = {
        Durum::BOSTA, Durum::AGIRLIK_YUKLE, Durum::AKIT, Durum::BOSALT, Durum::BITTI
    };
    for (Durum d : tumDurumlar)
    {
        const char* metin = DurumMetni(d);
        TEST_DOGRULA(metin != nullptr && metin[0] != '\0');
    }

    // Yeni nesne BOSTA olmali; BOSTA iken cevrimIlerle false donmeli.
    {
        SistolikDizi bosDizi;
        TEST_ESIT(Durum::BOSTA, bosDizi.durum());
        TEST_DOGRULA(!bosDizi.cevrimIlerle());
        TEST_ESIT(Durum::BOSTA, bosDizi.durum());
        TEST_ESIT(0U, bosDizi.olcum().cevrim);
    }

    struct Senaryo
    {
        int yigin;
        int giris;
        int cikis;
        bool biasli;
    };

    // Tek karo ve cok karo, yigin=1 (AKIT atlanmamali!) ve daha buyuk yiginlar.
    constexpr Senaryo SENARYOLAR[] = {
        { 1,  1, 1, false },
        { 1,  8, 1, true  },
        { 1,  8, 8, false },
        { 2,  3, 3, true  },
        { 8,  8, 8, false },
        { 1, 16, 8, true  },
        { 4, 16, 4, false },
        { 1, 25, 3, true  },
        { 6, 64, 8, true  }
    };

    std::mt19937 rng(777123U);
    std::uniform_int_distribution<int> int8Dagilim(-128, 127);
    std::uniform_int_distribution<int> biasDagilim(-5000, 5000);

    for (const Senaryo& s : SENARYOLAR)
    {
        std::vector<std::int8_t> girdi(static_cast<std::size_t>(s.yigin) * static_cast<std::size_t>(s.giris));
        std::vector<std::int8_t> agirlik(static_cast<std::size_t>(s.giris) * static_cast<std::size_t>(s.cikis));
        std::vector<std::int32_t> bias(static_cast<std::size_t>(s.cikis));
        for (std::int8_t& v : girdi)
        {
            v = static_cast<std::int8_t>(int8Dagilim(rng));
        }
        for (std::int8_t& w : agirlik)
        {
            w = static_cast<std::int8_t>(int8Dagilim(rng));
        }
        for (std::int32_t& b : bias)
        {
            b = static_cast<std::int32_t>(biasDagilim(rng));
        }

        const std::int32_t* biasPtr = s.biasli ? bias.data() : nullptr;
        const std::uint32_t tanim = IsPaketle(IsAlanlari{ 0, 0, s.yigin, s.giris, s.cikis });
        const std::vector<std::int32_t> beklenen = naifMatrisCarp(s.yigin, s.giris, s.cikis, girdi.data(), agirlik.data(), biasPtr);

        SistolikDizi diziCalistir;
        std::vector<std::int32_t> ciktiCalistir(beklenen.size(), 0x11223344);
        TEST_ESIT(Hata::YOK, diziCalistir.calistir(tanim, girdi.data(), agirlik.data(), biasPtr, ciktiCalistir.data()));
        TEST_DOGRULA(vektorEsitMi(beklenen, ciktiCalistir));

        SistolikDizi diziAdim;
        std::vector<std::int32_t> ciktiAdim(beklenen.size(), 0x11223344);
        TEST_ESIT(Hata::YOK, diziAdim.baslat(tanim, girdi.data(), agirlik.data(), biasPtr, ciktiAdim.data()));
        TEST_ESIT(Durum::AGIRLIK_YUKLE, diziAdim.durum());
        TEST_ESIT(0, diziAdim.aktifKaro());

        std::vector<Durum> gecisler;
        gecisler.push_back(diziAdim.durum());

        std::uint32_t adimSayisi = 0U;
        constexpr std::uint32_t MAKS_ADIM = 100000U;
        bool aktifKaroAralikta = true;
        const int beklenenKaroSayisi = (s.giris + BOYUT - 1) / BOYUT;

        while (diziAdim.cevrimIlerle())
        {
            ++adimSayisi;
            const Durum simdiki = diziAdim.durum();
            if (simdiki != Durum::BITTI)
            {
                const int k = diziAdim.aktifKaro();
                if (k < 0 || k >= beklenenKaroSayisi)
                {
                    aktifKaroAralikta = false;
                }
            }
            if (gecisler.back() != simdiki)
            {
                gecisler.push_back(simdiki);
            }
            if (adimSayisi >= MAKS_ADIM)
            {
                break;
            }
        }
        if (gecisler.back() != diziAdim.durum())
        {
            gecisler.push_back(diziAdim.durum());
        }

        TEST_DOGRULA(aktifKaroAralikta);
        TEST_ESIT(Durum::BITTI, diziAdim.durum());
        TEST_DOGRULA(vektorEsitMi(ciktiCalistir, ciktiAdim));
        TEST_ESIT(diziCalistir.olcum().cevrim, diziAdim.olcum().cevrim);
        TEST_ESIT(diziCalistir.olcum().yuklemeCevrimi, diziAdim.olcum().yuklemeCevrimi);
        TEST_ESIT(diziCalistir.olcum().karo, diziAdim.olcum().karo);
        TEST_ESIT(diziCalistir.olcum().yararliCarpTopla, diziAdim.olcum().yararliCarpTopla);
        TEST_DOGRULA(adimSayisi == diziAdim.olcum().cevrim ||
                     adimSayisi + 1U == diziAdim.olcum().cevrim);

        // BITTI durumundayken tekrar cevrimIlerle false donmeli ve cevrimi artirmamali.
        const std::uint32_t bitisCevrimi = diziAdim.olcum().cevrim;
        TEST_DOGRULA(!diziAdim.cevrimIlerle());
        TEST_ESIT(Durum::BITTI, diziAdim.durum());
        TEST_ESIT(bitisCevrimi, diziAdim.olcum().cevrim);

        // Beklenen durum sirasi: her karo icin (AGIRLIK_YUKLE, AKIT, BOSALT), sonunda BITTI.
        std::vector<Durum> beklenenGecisler;
        beklenenGecisler.reserve(static_cast<std::size_t>(beklenenKaroSayisi) * 3U + 1U);
        for (int k = 0; k < beklenenKaroSayisi; ++k)
        {
            beklenenGecisler.push_back(Durum::AGIRLIK_YUKLE);
            beklenenGecisler.push_back(Durum::AKIT);
            beklenenGecisler.push_back(Durum::BOSALT);
        }
        beklenenGecisler.push_back(Durum::BITTI);

        TEST_ESIT(beklenenGecisler.size(), gecisler.size());
        TEST_DOGRULA(gecisler == beklenenGecisler);
    }
}

// 6. Ayni nesneyle art arda buyuk is sonra kucuk is: eski agirliklar ve bias sizmamali.
void testArtArdaBuyukSonraKucuk()
{
    SistolikDizi dizi;

    // 1. Buyuk is: 8x8 tum PE'leri 127 ile dolduran 64 girisli, 8 cikisli, bias'li is.
    {
        constexpr int B = 16, G = 64, C = 8;
        std::vector<std::int8_t> girdi(static_cast<std::size_t>(B * G), static_cast<std::int8_t>(127));
        std::vector<std::int8_t> agirlik(static_cast<std::size_t>(G * C), static_cast<std::int8_t>(127));
        const std::int32_t bias[C] = { 10000, -20000, 30000, -40000, 50000, -60000, 70000, -80000 };
        std::vector<std::int32_t> cikti(static_cast<std::size_t>(B * C), 0);
        const std::vector<std::int32_t> beklenen = naifMatrisCarp(B, G, C, girdi.data(), agirlik.data(), bias);

        const std::uint32_t tanim = IsPaketle(IsAlanlari{ 0, 0, B, G, C });
        TEST_ESIT(Hata::YOK, dizi.calistir(tanim, girdi.data(), agirlik.data(), bias, cikti.data()));
        TEST_DOGRULA(vektorEsitMi(beklenen, cikti));
    }

    // 2. sifirla() cagirmadan hemen ardindan 1x1x1 kucuk is (bias'siz).
    {
        const std::int8_t girdi[1] = { 5 };
        const std::int8_t agirlik[1] = { 3 };
        std::int32_t cikti[1] = { -12345 };
        const std::uint32_t tanim = IsPaketle(IsAlanlari{ 0, 1, 1, 1, 1 });
        TEST_ESIT(Hata::YOK, dizi.calistir(tanim, girdi, agirlik, nullptr, cikti));
        TEST_ESIT(15, cikti[0]);

        // Kullanilmayan PE satir/sutunlarinda eski agirlik kalmamali.
        bool sizmaYok = true;
        for (int r = 0; r < BOYUT; ++r)
        {
            for (int c = 0; c < BOYUT; ++c)
            {
                if ((r >= 1 || c >= 1) && dizi.pe(r, c).agirlik != 0)
                {
                    sizmaYok = false;
                }
            }
        }
        TEST_DOGRULA(sizmaYok);
    }

    // 3. Tum PE'leri -128 yapan 16x8 is, hemen ardindan kismi 2. karolu 11x3 is.
    {
        constexpr int B1 = 8, G1 = 16, C1 = 8;
        std::vector<std::int8_t> girdi1(static_cast<std::size_t>(B1 * G1), static_cast<std::int8_t>(-128));
        std::vector<std::int8_t> agirlik1(static_cast<std::size_t>(G1 * C1), static_cast<std::int8_t>(-128));
        std::vector<std::int32_t> cikti1(static_cast<std::size_t>(B1 * C1), 0);
        const std::uint32_t tanim1 = IsPaketle(IsAlanlari{ 0, 0, B1, G1, C1 });
        TEST_ESIT(Hata::YOK, dizi.calistir(tanim1, girdi1.data(), agirlik1.data(), nullptr, cikti1.data()));

        constexpr int B2 = 5, G2 = 11, C2 = 3;
        std::vector<std::int8_t> girdi2(static_cast<std::size_t>(B2 * G2));
        std::vector<std::int8_t> agirlik2(static_cast<std::size_t>(G2 * C2));
        for (std::size_t i = 0; i < girdi2.size(); ++i)
        {
            girdi2[i] = static_cast<std::int8_t>(static_cast<int>((i * 19U) % 25U) - 12);
        }
        for (std::size_t i = 0; i < agirlik2.size(); ++i)
        {
            agirlik2[i] = static_cast<std::int8_t>(static_cast<int>((i * 13U) % 21U) - 10);
        }
        const std::vector<std::int32_t> beklenen2 = naifMatrisCarp(B2, G2, C2, girdi2.data(), agirlik2.data(), nullptr);
        std::vector<std::int32_t> cikti2(beklenen2.size(), 0x77777777);
        const std::uint32_t tanim2 = IsPaketle(IsAlanlari{ 0, 0, B2, G2, C2 });
        TEST_ESIT(Hata::YOK, dizi.calistir(tanim2, girdi2.data(), agirlik2.data(), nullptr, cikti2.data()));
        TEST_DOGRULA(vektorEsitMi(beklenen2, cikti2));
    }

    // 4. sifirla() BOSTA durumuna donmeli ve PE'leri temizlemeli.
    dizi.sifirla();
    TEST_ESIT(Durum::BOSTA, dizi.durum());
    bool peTemiz = true;
    for (int r = 0; r < BOYUT; ++r)
    {
        for (int c = 0; c < BOYUT; ++c)
        {
            const PeDurumu& p = dizi.pe(r, c);
            if (p.agirlik != 0 || p.girdi != 0 || p.toplam != 0 || p.etkin)
            {
                peTemiz = false;
            }
        }
    }
    TEST_DOGRULA(peTemiz);
}

// 7. Tanimlayici, hata kodlari, nullptr, MESGUL ve hatada ciktiya yazilmamasi.
void testTanimlayiciVeHatalar()
{
    // HataMetni bos veya nullptr donmemeli.
    const Hata tumHatalar[7] = {
        Hata::YOK, Hata::GECERSIZ_AG, Hata::GECERSIZ_KATMAN,
        Hata::GECERSIZ_YIGIN, Hata::GECERSIZ_BOYUT, Hata::BOS_ISARETCI, Hata::MESGUL
    };
    for (Hata h : tumHatalar)
    {
        const char* metin = HataMetni(h);
        TEST_DOGRULA(metin != nullptr && metin[0] != '\0');
    }

    // 0x00201008 cozumu: ag 0, katman 0, yigin 32, giris 16, cikis 8
    {
        const IsAlanlari a = IsCoz(0x00201008U);
        TEST_ESIT(0, a.ag);
        TEST_ESIT(0, a.katman);
        TEST_ESIT(32, a.yigin);
        TEST_ESIT(16, a.giris);
        TEST_ESIT(8, a.cikis);
        TEST_ESIT(0x00201008U, IsPaketle(a));
        TEST_ESIT(Hata::YOK, IsDenetle(0x00201008U));
    }

    // Gidis-donus (IsPaketle <-> IsCoz)
    {
        struct PaketOrnek
        {
            IsAlanlari alan;
            std::uint32_t beklenenKelime;
        };
        const PaketOrnek ornekler[] = {
            { IsAlanlari{  0,  0,   0,   0,   0 }, 0x00000000U },
            { IsAlanlari{  0,  0,   1,   1,   1 }, 0x00010101U },
            { IsAlanlari{  0,  1, 255,  64,   8 }, 0x01FF4008U },
            { IsAlanlari{  0,  1,  32,   8,   1 }, 0x01200801U },
            { IsAlanlari{  5, 10, 171, 205, 239 }, 0x5AABCDEFU },
            { IsAlanlari{ 15, 15, 255, 255, 255 }, 0xFFFFFFFFU }
        };
        for (const PaketOrnek& o : ornekler)
        {
            const std::uint32_t paket = IsPaketle(o.alan);
            TEST_ESIT(o.beklenenKelime, paket);
            const IsAlanlari cozulmus = IsCoz(paket);
            TEST_ESIT(o.alan.ag, cozulmus.ag);
            TEST_ESIT(o.alan.katman, cozulmus.katman);
            TEST_ESIT(o.alan.yigin, cozulmus.yigin);
            TEST_ESIT(o.alan.giris, cozulmus.giris);
            TEST_ESIT(o.alan.cikis, cozulmus.cikis);
        }
    }

    // Gecerli sinir tanimlayicilari
    TEST_ESIT(Hata::YOK, IsDenetle(IsPaketle(IsAlanlari{ 0, 0,   1,  1, 1 })));
    TEST_ESIT(Hata::YOK, IsDenetle(IsPaketle(IsAlanlari{ 0, 1, 255, 64, 8 })));

    // Gecersiz tanimlayicilar: IsDenetle + baslat + calistir + ciktiya yazilmamasi
    struct GecersizDurum
    {
        IsAlanlari alan;
        Hata beklenenHata;
    };
    const GecersizDurum gecersizler[] = {
        { IsAlanlari{  2,  0, 1,  1, 1 }, Hata::GECERSIZ_AG },
        { IsAlanlari{ 15,  0, 1,  1, 1 }, Hata::GECERSIZ_AG },
        { IsAlanlari{  0,  2, 1,  1, 1 }, Hata::GECERSIZ_KATMAN },
        { IsAlanlari{  0, 15, 1,  1, 1 }, Hata::GECERSIZ_KATMAN },
        { IsAlanlari{  0,  0, 0,  1, 1 }, Hata::GECERSIZ_YIGIN },
        { IsAlanlari{  0,  0, 1,  0, 1 }, Hata::GECERSIZ_BOYUT },
        { IsAlanlari{  0,  0, 1, 65, 1 }, Hata::GECERSIZ_BOYUT },
        { IsAlanlari{  0,  0, 1,255, 1 }, Hata::GECERSIZ_BOYUT },
        { IsAlanlari{  0,  0, 1,  1, 0 }, Hata::GECERSIZ_BOYUT },
        { IsAlanlari{  0,  0, 1,  1, 9 }, Hata::GECERSIZ_BOYUT },
        { IsAlanlari{  0,  0, 1,  1,255}, Hata::GECERSIZ_BOYUT }
    };

    const std::int8_t ornekGirdi[64] = {};
    const std::int8_t ornekAgirlik[512] = {};
    const std::vector<std::int32_t> bekciSablon = { 0x13572468, -987654321, 424242, -13579, 777, 888, 999, -555 };

    SistolikDizi dizi;
    for (const GecersizDurum& g : gecersizler)
    {
        const std::uint32_t tanim = IsPaketle(g.alan);
        TEST_ESIT(g.beklenenHata, IsDenetle(tanim));

        std::vector<std::int32_t> cikti = bekciSablon;
        TEST_ESIT(g.beklenenHata, dizi.baslat(tanim, ornekGirdi, ornekAgirlik, nullptr, cikti.data()));
        TEST_ESIT(Durum::BOSTA, dizi.durum());
        TEST_DOGRULA(vektorEsitMi(bekciSablon, cikti));

        TEST_ESIT(g.beklenenHata, dizi.calistir(tanim, ornekGirdi, ornekAgirlik, nullptr, cikti.data()));
        TEST_ESIT(Durum::BOSTA, dizi.durum());
        TEST_DOGRULA(vektorEsitMi(bekciSablon, cikti));
    }

    // nullptr isaretciler -> BOS_ISARETCI ve ciktiya yazilmamasi
    {
        const std::uint32_t gecerliTanim = IsPaketle(IsAlanlari{ 0, 0, 2, 3, 3 });
        std::vector<std::int32_t> cikti = bekciSablon;

        TEST_ESIT(Hata::BOS_ISARETCI, dizi.baslat(gecerliTanim, nullptr, ornekAgirlik, nullptr, cikti.data()));
        TEST_DOGRULA(vektorEsitMi(bekciSablon, cikti));
        TEST_ESIT(Hata::BOS_ISARETCI, dizi.calistir(gecerliTanim, nullptr, ornekAgirlik, nullptr, cikti.data()));
        TEST_DOGRULA(vektorEsitMi(bekciSablon, cikti));

        TEST_ESIT(Hata::BOS_ISARETCI, dizi.baslat(gecerliTanim, ornekGirdi, nullptr, nullptr, cikti.data()));
        TEST_DOGRULA(vektorEsitMi(bekciSablon, cikti));
        TEST_ESIT(Hata::BOS_ISARETCI, dizi.calistir(gecerliTanim, ornekGirdi, nullptr, nullptr, cikti.data()));
        TEST_DOGRULA(vektorEsitMi(bekciSablon, cikti));

        TEST_ESIT(Hata::BOS_ISARETCI, dizi.baslat(gecerliTanim, ornekGirdi, ornekAgirlik, nullptr, nullptr));
        TEST_ESIT(Hata::BOS_ISARETCI, dizi.calistir(gecerliTanim, ornekGirdi, ornekAgirlik, nullptr, nullptr));
        TEST_ESIT(Durum::BOSTA, dizi.durum());
    }

    // Is surerken ikinci baslat/calistir -> MESGUL, ikinci ciktiya yazilmaz ve ilk is bozulmaz.
    {
        constexpr int B1 = 4, G1 = 16, C1 = 4;
        std::vector<std::int8_t> girdi1(static_cast<std::size_t>(B1 * G1));
        std::vector<std::int8_t> agirlik1(static_cast<std::size_t>(G1 * C1));
        const std::int32_t bias1[C1] = { 17, -23, 5, 101 };
        for (std::size_t i = 0; i < girdi1.size(); ++i)
        {
            girdi1[i] = static_cast<std::int8_t>(static_cast<int>((i * 11U) % 100U) - 50);
        }
        for (std::size_t i = 0; i < agirlik1.size(); ++i)
        {
            agirlik1[i] = static_cast<std::int8_t>(static_cast<int>((i * 7U) % 90U) - 45);
        }
        const std::vector<std::int32_t> beklenen1 = naifMatrisCarp(B1, G1, C1, girdi1.data(), agirlik1.data(), bias1);
        std::vector<std::int32_t> cikti1(beklenen1.size(), -77777);

        const std::int8_t girdi2[4] = { 9, 8, 7, 6 };
        const std::int8_t agirlik2[4] = { 5, 4, 3, 2 };
        std::vector<std::int32_t> cikti2 = { 0x11111111, 0x22222222, 0x33333333, 0x44444444 };
        const std::vector<std::int32_t> bekci2 = cikti2;

        const std::uint32_t tanim1 = IsPaketle(IsAlanlari{ 0, 0, B1, G1, C1 });
        const std::uint32_t tanim2 = IsPaketle(IsAlanlari{ 0, 1, 2, 2, 2 });

        SistolikDizi mesgulDizi;
        TEST_ESIT(Hata::YOK, mesgulDizi.baslat(tanim1, girdi1.data(), agirlik1.data(), bias1, cikti1.data()));

        bool yuklemedeDenendi = false;
        bool akistaDenendi = false;
        bool bosaltmadaDenendi = false;

        // AGIRLIK_YUKLE durumunda iken ikinci baslat ve calistir
        if (mesgulDizi.durum() == Durum::AGIRLIK_YUKLE)
        {
            yuklemedeDenendi = true;
            TEST_ESIT(Hata::MESGUL, mesgulDizi.baslat(tanim2, girdi2, agirlik2, nullptr, cikti2.data()));
            TEST_ESIT(Hata::MESGUL, mesgulDizi.calistir(tanim2, girdi2, agirlik2, nullptr, cikti2.data()));
            TEST_DOGRULA(vektorEsitMi(bekci2, cikti2));
        }

        std::uint32_t emniyet = 0U;
        while (mesgulDizi.cevrimIlerle() && emniyet < 10000U)
        {
            ++emniyet;
            if (!akistaDenendi && mesgulDizi.durum() == Durum::AKIT)
            {
                akistaDenendi = true;
                TEST_ESIT(Hata::MESGUL, mesgulDizi.baslat(tanim2, girdi2, agirlik2, nullptr, cikti2.data()));
                TEST_DOGRULA(vektorEsitMi(bekci2, cikti2));
            }
            if (!bosaltmadaDenendi && mesgulDizi.durum() == Durum::BOSALT)
            {
                bosaltmadaDenendi = true;
                TEST_ESIT(Hata::MESGUL, mesgulDizi.calistir(tanim2, girdi2, agirlik2, nullptr, cikti2.data()));
                TEST_DOGRULA(vektorEsitMi(bekci2, cikti2));
            }
        }

        TEST_DOGRULA(yuklemedeDenendi);
        TEST_DOGRULA(akistaDenendi);
        TEST_DOGRULA(bosaltmadaDenendi);
        TEST_ESIT(Durum::BITTI, mesgulDizi.durum());
        TEST_DOGRULA(vektorEsitMi(beklenen1, cikti1));
        TEST_ESIT(BeklenenCevrim(B1, G1, C1), mesgulDizi.olcum().cevrim);
        TEST_DOGRULA(vektorEsitMi(bekci2, cikti2));
    }
}

// 8. Olcum: karo, yuklemeCevrimi (8 x karo), yararliCarpTopla, doluluk (0, 1].
void testOlcum()
{
    // Varsayilan bos Olcum
    const Olcum bosOlcum{};
    TEST_ESIT(0U, bosOlcum.cevrim);
    TEST_ESIT(0U, bosOlcum.yuklemeCevrimi);
    TEST_ESIT(0U, bosOlcum.karo);
    TEST_ESIT(0ULL, bosOlcum.yararliCarpTopla);
    TEST_DOGRULA(bosOlcum.doluluk() == 0.0);

    struct Sekil
    {
        int yigin;
        int giris;
        int cikis;
    };
    constexpr Sekil SEKILLER[] = {
        {   1,  1, 1 },
        {   1,  7, 4 },
        {   1,  8, 8 },
        {   8,  9, 3 },
        {  16, 16, 8 },
        {  32, 17, 5 },
        {  64, 24, 8 },
        {  64, 63, 7 },
        { 255, 64, 8 }
    };

    SistolikDizi dizi;
    for (const Sekil& s : SEKILLER)
    {
        std::vector<std::int8_t> girdi(static_cast<std::size_t>(s.yigin) * static_cast<std::size_t>(s.giris), static_cast<std::int8_t>(1));
        std::vector<std::int8_t> agirlik(static_cast<std::size_t>(s.giris) * static_cast<std::size_t>(s.cikis), static_cast<std::int8_t>(1));
        std::vector<std::int32_t> cikti(static_cast<std::size_t>(s.yigin) * static_cast<std::size_t>(s.cikis), 0);

        const std::uint32_t tanim = IsPaketle(IsAlanlari{ 0, 0, s.yigin, s.giris, s.cikis });
        TEST_ESIT(Hata::YOK, dizi.calistir(tanim, girdi.data(), agirlik.data(), nullptr, cikti.data()));

        const Olcum& o = dizi.olcum();
        const std::uint32_t beklenenKaro = static_cast<std::uint32_t>((s.giris + BOYUT - 1) / BOYUT);
        const std::uint32_t beklenenYukleme = 8U * beklenenKaro;
        const std::uint64_t beklenenCarpTopla = static_cast<std::uint64_t>(s.yigin) *
                                                static_cast<std::uint64_t>(s.giris) *
                                                static_cast<std::uint64_t>(s.cikis);
        const std::uint32_t beklenenCev = BeklenenCevrim(s.yigin, s.giris, s.cikis);

        TEST_ESIT(beklenenKaro, o.karo);
        TEST_ESIT(beklenenYukleme, o.yuklemeCevrimi);
        TEST_ESIT(beklenenCarpTopla, o.yararliCarpTopla);
        TEST_ESIT(beklenenCev, o.cevrim);

        const double d = o.doluluk();
        const double beklenenDoluluk = static_cast<double>(beklenenCarpTopla) /
                                       (64.0 * static_cast<double>(beklenenCev));
        TEST_DOGRULA(d > 0.0 && d <= 1.0);
        TEST_DOGRULA(std::fabs(d - beklenenDoluluk) < 1e-12);
    }
}

// 9. NoronTopla ve OrtakSaat: 100000 rastgele ASM == CPP == naif, adet <= 0, uc degerler, tasma okumasi testi.
void testNoronVeOrtakSaat()
{
    std::mt19937 rng(20260909U);
    std::uniform_int_distribution<int> adetDagilim(1, 64);
    std::uniform_int_distribution<int> int8Dagilim(-128, 127);
    std::uniform_int_distribution<int> biasDagilim(-1000000, 1000000);
    std::uniform_int_distribution<std::uint32_t> maskeDagilim(0U, 0xFFFFFFFFU);

    // 9a. NoronTopla: 100000 rastgele ASM == CPP == naif
    {
        constexpr int DENEME = 100000;
        std::int8_t girdi[64]{};
        std::int8_t agirlik[64]{};
        int hataSayisi = 0;

        for (int i = 0; i < DENEME; ++i)
        {
            const std::int32_t adet = static_cast<std::int32_t>(adetDagilim(rng));
            const std::int32_t bias = static_cast<std::int32_t>(biasDagilim(rng));
            for (std::int32_t k = 0; k < adet; ++k)
            {
                girdi[k] = static_cast<std::int8_t>(int8Dagilim(rng));
                agirlik[k] = static_cast<std::int8_t>(int8Dagilim(rng));
            }
            const std::int32_t beklenen = naifNoronTopla(girdi, agirlik, adet, bias);
            const std::int32_t cppSonuc = NoronTopla_CPP(girdi, agirlik, adet, bias);
            const std::int32_t asmSonuc = NoronTopla_ASM(girdi, agirlik, adet, bias);

            if (cppSonuc != beklenen || asmSonuc != beklenen)
            {
                if (hataSayisi < 5)
                {
                    std::cerr << "NoronTopla rastgele " << i << " uyusmadi: naif=" << beklenen
                              << ", cpp=" << cppSonuc << ", asm=" << asmSonuc
                              << " (adet=" << adet << ", bias=" << bias << ")\n";
                }
                ++hataSayisi;
            }
        }
        TEST_ESIT(0, hataSayisi);
    }

    // 9b. NoronTopla: adet == 0 ve negatif adetler
    {
        const std::int8_t doluGirdi[4] = { 100, -100, 50, -50 };
        const std::int8_t doluAgirlik[4] = { 127, -128, 64, -64 };
        const std::int32_t gecersizAdetler[] = {
            0, -1, -7, -64, std::numeric_limits<std::int32_t>::min()
        };
        const std::int32_t testBiaslari[] = {
            0, 1, -1, 123456, -987654,
            std::numeric_limits<std::int32_t>::max(),
            std::numeric_limits<std::int32_t>::min()
        };

        for (std::int32_t adet : gecersizAdetler)
        {
            for (std::int32_t bias : testBiaslari)
            {
                TEST_ESIT(bias, NoronTopla_CPP(doluGirdi, doluAgirlik, adet, bias));
                TEST_ESIT(bias, NoronTopla_ASM(doluGirdi, doluAgirlik, adet, bias));
                TEST_ESIT(bias, NoronTopla_CPP(nullptr, nullptr, adet, bias));
                TEST_ESIT(bias, NoronTopla_ASM(nullptr, nullptr, adet, bias));
            }
        }
    }

    // 9c. NoronTopla: uc degerler
    {
        // 3.3.5 ornegi: 16 * (-128) * (-128) = 262144
        std::vector<std::int8_t> g16(16, static_cast<std::int8_t>(-128));
        std::vector<std::int8_t> w16(16, static_cast<std::int8_t>(-128));
        TEST_ESIT(262144, NoronTopla_CPP(g16.data(), w16.data(), 16, 0));
        TEST_ESIT(262144, NoronTopla_ASM(g16.data(), w16.data(), 16, 0));

        // 64 elemanli uc kombinasyonlar
        std::vector<std::int8_t> gMin64(64, static_cast<std::int8_t>(-128));
        std::vector<std::int8_t> gMax64(64, static_cast<std::int8_t>(127));
        std::vector<std::int8_t> gSifir64(64, static_cast<std::int8_t>(0));

        TEST_ESIT(1048576, NoronTopla_CPP(gMin64.data(), gMin64.data(), 64, 0));
        TEST_ESIT(1048576, NoronTopla_ASM(gMin64.data(), gMin64.data(), 64, 0));

        TEST_ESIT(1032256, NoronTopla_CPP(gMax64.data(), gMax64.data(), 64, 0));
        TEST_ESIT(1032256, NoronTopla_ASM(gMax64.data(), gMax64.data(), 64, 0));

        TEST_ESIT(-1040384, NoronTopla_CPP(gMin64.data(), gMax64.data(), 64, 0));
        TEST_ESIT(-1040384, NoronTopla_ASM(gMin64.data(), gMax64.data(), 64, 0));

        TEST_ESIT(-1040384, NoronTopla_CPP(gMax64.data(), gMin64.data(), 64, 0));
        TEST_ESIT(-1040384, NoronTopla_ASM(gMax64.data(), gMin64.data(), 64, 0));

        TEST_ESIT(std::numeric_limits<std::int32_t>::max(),
                  NoronTopla_CPP(gSifir64.data(), gMax64.data(), 64, std::numeric_limits<std::int32_t>::max()));
        TEST_ESIT(std::numeric_limits<std::int32_t>::max(),
                  NoronTopla_ASM(gSifir64.data(), gMax64.data(), 64, std::numeric_limits<std::int32_t>::max()));

        TEST_ESIT(std::numeric_limits<std::int32_t>::min(),
                  NoronTopla_CPP(gMin64.data(), gSifir64.data(), 64, std::numeric_limits<std::int32_t>::min()));
        TEST_ESIT(std::numeric_limits<std::int32_t>::min(),
                  NoronTopla_ASM(gMin64.data(), gSifir64.data(), 64, std::numeric_limits<std::int32_t>::min()));

        // 256 elemanli uzun vektor (16-bit tasma veya sayac siniri olmadigini dogrula)
        std::vector<std::int8_t> g256(256, static_cast<std::int8_t>(-128));
        std::vector<std::int8_t> w256(256, static_cast<std::int8_t>(-128));
        TEST_ESIT(4194304, NoronTopla_CPP(g256.data(), w256.data(), 256, 0));
        TEST_ESIT(4194304, NoronTopla_ASM(g256.data(), w256.data(), 256, 0));
    }

    // 9d. NoronTopla: tam boyutlu heap tamponlari + bekci kuyruk + (Win32) koruma sayfasi ile tasma okumasi testi
    {
        constexpr std::int32_t ADETLER[] = { 1, 2, 3, 4, 5, 7, 8, 9, 13, 15, 16, 17, 31, 32, 33, 63, 64 };

        // 1) Tam boyutlu heap tamponlari (std::unique_ptr<std::int8_t[]>, tam olarak adet bayt)
        for (std::int32_t adet : ADETLER)
        {
            const std::size_t n = static_cast<std::size_t>(adet);
            std::unique_ptr<std::int8_t[]> gHeap(new std::int8_t[n]);
            std::unique_ptr<std::int8_t[]> wHeap(new std::int8_t[n]);
            for (std::size_t k = 0; k < n; ++k)
            {
                gHeap[k] = static_cast<std::int8_t>(int8Dagilim(rng));
                wHeap[k] = static_cast<std::int8_t>(int8Dagilim(rng));
            }
            const std::int32_t bias = static_cast<std::int32_t>(biasDagilim(rng));
            const std::int32_t beklenen = naifNoronTopla(gHeap.get(), wHeap.get(), adet, bias);
            TEST_ESIT(beklenen, NoronTopla_CPP(gHeap.get(), wHeap.get(), adet, bias));
            TEST_ESIT(beklenen, NoronTopla_ASM(gHeap.get(), wHeap.get(), adet, bias));

            // 2) Dizinin hemen ardina uc degerli bekci baytlar koyarak fazladan eleman toplanmadigini dogrula
            std::vector<std::int8_t> gBekcili(n + 16U, static_cast<std::int8_t>(-128));
            std::vector<std::int8_t> wBekcili(n + 16U, static_cast<std::int8_t>(-128));
            std::memcpy(gBekcili.data(), gHeap.get(), n);
            std::memcpy(wBekcili.data(), wHeap.get(), n);
            TEST_ESIT(beklenen, NoronTopla_CPP(gBekcili.data(), wBekcili.data(), adet, bias));
            TEST_ESIT(beklenen, NoronTopla_ASM(gBekcili.data(), wBekcili.data(), adet, bias));
        }

#if defined(_WIN32)
        // 3) Win32 PAGE_NOACCESS koruma sayfasi: son baytin hemen sonrasi erisilemez bellek
        SYSTEM_INFO si{};
        GetSystemInfo(&si);
        const std::size_t sayfaBoyutu = static_cast<std::size_t>(si.dwPageSize);
        if (sayfaBoyutu >= 1024U)
        {
            auto* gBlok = static_cast<std::int8_t*>(
                VirtualAlloc(nullptr, sayfaBoyutu * 2U, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
            auto* wBlok = static_cast<std::int8_t*>(
                VirtualAlloc(nullptr, sayfaBoyutu * 2U, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));

            if (gBlok != nullptr && wBlok != nullptr)
            {
                DWORD eskiG = 0U;
                DWORD eskiW = 0U;
                const BOOL gKorundu = VirtualProtect(gBlok + sayfaBoyutu, sayfaBoyutu, PAGE_NOACCESS, &eskiG);
                const BOOL wKorundu = VirtualProtect(wBlok + sayfaBoyutu, sayfaBoyutu, PAGE_NOACCESS, &eskiW);
                TEST_DOGRULA(gKorundu != 0 && wKorundu != 0);

                if (gKorundu != 0 && wKorundu != 0)
                {
                    for (std::int32_t adet : ADETLER)
                    {
                        const std::size_t n = static_cast<std::size_t>(adet);
                        std::int8_t* gUc = gBlok + sayfaBoyutu - n;
                        std::int8_t* wUc = wBlok + sayfaBoyutu - n;
                        for (std::size_t k = 0; k < n; ++k)
                        {
                            gUc[k] = static_cast<std::int8_t>(int8Dagilim(rng));
                            wUc[k] = static_cast<std::int8_t>(int8Dagilim(rng));
                        }
                        const std::int32_t bias = static_cast<std::int32_t>(biasDagilim(rng));
                        const std::int32_t beklenen = naifNoronTopla(gUc, wUc, adet, bias);
                        TEST_ESIT(beklenen, NoronTopla_CPP(gUc, wUc, adet, bias));
                        TEST_ESIT(beklenen, NoronTopla_ASM(gUc, wUc, adet, bias));
                    }
                }
            }

            if (gBlok != nullptr)
            {
                VirtualFree(gBlok, 0U, MEM_RELEASE);
            }
            if (wBlok != nullptr)
            {
                VirtualFree(wBlok, 0U, MEM_RELEASE);
            }
        }
#endif
    }

    // 9e. OrtakSaat: uc degerler ve tek-bit taramasi
    {
        struct MaskeDurum
        {
            std::uint32_t a;
            std::uint32_t b;
            std::uint32_t beklenen;
        };
        constexpr MaskeDurum UCMASKELER[] = {
            { 0x00000000U, 0x00000000U,  0U },
            { 0xFFFFFFFFU, 0xFFFFFFFFU, 32U },
            { 0xFFFFFFFFU, 0x00000000U,  0U },
            { 0x00000000U, 0xFFFFFFFFU,  0U },
            { 0xAAAAAAAAU, 0x55555555U,  0U },
            { 0xAAAAAAAAU, 0xAAAAAAAAU, 16U },
            { 0x55555555U, 0x55555555U, 16U },
            { 0x80000000U, 0x80000000U,  1U },
            { 0x00000001U, 0x00000001U,  1U },
            { 0x80000001U, 0x80000001U,  2U },
            { 0xF0F0F0F0U, 0x0F0F0F0FU,  0U },
            { 0xFFFF0000U, 0x00FFFF00U,  8U }
        };

        for (const MaskeDurum& m : UCMASKELER)
        {
            TEST_ESIT(m.beklenen, naifOrtakSaat(m.a, m.b));
            TEST_ESIT(m.beklenen, OrtakSaat_CPP(m.a, m.b));
            TEST_ESIT(m.beklenen, OrtakSaat_ASM(m.a, m.b));
            TEST_ESIT(m.beklenen, OrtakSaat_CPP(m.b, m.a));
            TEST_ESIT(m.beklenen, OrtakSaat_ASM(m.b, m.a));
        }

        for (int bit = 0; bit < 32; ++bit)
        {
            const std::uint32_t tekBit = 1U << bit;
            TEST_ESIT(1U, OrtakSaat_CPP(tekBit, tekBit));
            TEST_ESIT(1U, OrtakSaat_ASM(tekBit, tekBit));
            TEST_ESIT(0U, OrtakSaat_CPP(tekBit, ~tekBit));
            TEST_ESIT(0U, OrtakSaat_ASM(tekBit, ~tekBit));
            TEST_ESIT(1U, OrtakSaat_CPP(0xFFFFFFFFU, tekBit));
            TEST_ESIT(1U, OrtakSaat_ASM(0xFFFFFFFFU, tekBit));

            const std::uint32_t onEk = 0xFFFFFFFFU >> bit;
            const std::uint32_t beklenenOnEk = static_cast<std::uint32_t>(32 - bit);
            TEST_ESIT(beklenenOnEk, OrtakSaat_CPP(onEk, 0xFFFFFFFFU));
            TEST_ESIT(beklenenOnEk, OrtakSaat_ASM(onEk, 0xFFFFFFFFU));
        }
    }

    // 9f. OrtakSaat: 100000 rastgele ASM == CPP == naif
    {
        constexpr int DENEME = 100000;
        int hataSayisi = 0;
        for (int i = 0; i < DENEME; ++i)
        {
            const std::uint32_t a = maskeDagilim(rng);
            const std::uint32_t b = maskeDagilim(rng);
            const std::uint32_t beklenen = naifOrtakSaat(a, b);
            const std::uint32_t cppSonuc = OrtakSaat_CPP(a, b);
            const std::uint32_t asmSonuc = OrtakSaat_ASM(a, b);

            if (cppSonuc != beklenen || asmSonuc != beklenen)
            {
                if (hataSayisi < 5)
                {
                    std::cerr << "OrtakSaat rastgele " << i << " uyusmadi: a=0x" << std::hex << a
                              << ", b=0x" << b << std::dec << ", naif=" << beklenen
                              << ", cpp=" << cppSonuc << ", asm=" << asmSonuc << '\n';
                }
                ++hataSayisi;
            }
        }
        TEST_ESIT(0, hataSayisi);
    }
}

} // namespace

int main()
{
#if defined(_MSC_VER) && defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    testRastgeleIsler();
    testUcDegerler();
    testOrnek3x3();
    testCevrimVeUyumAgi();
    testAdimAdimVeDurumMakinesi();
    testArtArdaBuyukSonraKucuk();
    testTanimlayiciVeHatalar();
    testOlcum();
    testNoronVeOrtakSaat();

    std::cout << "test_kda_s -> Gecen: " << kampus::veri::testGecenSayisi
              << ", Kalan: " << kampus::veri::testKalanSayisi << '\n';
    return kampus::veri::testKalanSayisi == 0 ? 0 : 1;
}
