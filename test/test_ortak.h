#pragma once

#include <iostream>

namespace kampus::veri
{
    inline int testGecenSayisi = 0;
    inline int testKalanSayisi = 0;

    inline void testKosulDogrula(bool kosul, const char* ifade, const char* dosya, int satir)
    {
        if (kosul)
        {
            ++testGecenSayisi;
        }
        else
        {
            ++testKalanSayisi;
            std::cerr << dosya << ":" << satir << ": basarisiz: " << ifade << '\n';
        }
    }

    template <typename Beklenen, typename Gercek>
    inline void testEsitDogrula(const Beklenen& beklenen, const Gercek& gercek,
                                const char* ifade, const char* dosya, int satir)
    {
        testKosulDogrula(beklenen == gercek, ifade, dosya, satir);
    }

    inline int testRaporuYazdir()
    {
        std::cout << "Gecen: " << testGecenSayisi
                  << ", kalan: " << testKalanSayisi << '\n';
        return testKalanSayisi == 0 ? 0 : 1;
    }
}

#define TEST_DOGRULA(kosul) \
    ::kampus::veri::testKosulDogrula(static_cast<bool>(kosul), #kosul, __FILE__, __LINE__)

#define TEST_ESIT(beklenen, gercek) \
    ::kampus::veri::testEsitDogrula((beklenen), (gercek), #beklenen " == " #gercek, __FILE__, __LINE__)
