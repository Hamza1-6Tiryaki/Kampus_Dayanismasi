#include <cassert>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "../src/ortak/turler.h"
#include "../src/asm_cekirdek/paket_asm.h"
#include "../src/asm_cekirdek/boole_asm.h"
#include "../src/asm_cekirdek/oncelik_asm.h"
#include "../src/asm_cekirdek/mux_sayac_asm.h"
#include "../src/asm_cekirdek/onbellek_l1.h"

namespace {

int g_hataSayisi = 0;

void Kontrol(bool kosul, const char* mesaj) {
    if (!kosul) {
        std::cerr << "[BASARISIZ] " << mesaj << '\n';
        ++g_hataSayisi;
    }
}

void TestPaket() {
    const std::uint32_t pAsm = kampus::asm_cekirdek::Paketle_ASM(3, 12, 45, 6, 5);
    const std::uint32_t pCpp = kampus::asm_cekirdek::Paketle_CPP(3, 12, 45, 6, 5);
    Kontrol(pAsm == 0x3C2D0605u, "Paketle_ASM(3,12,45,6,5) == 0x3C2D0605");
    Kontrol(pAsm == pCpp, "Paketle_ASM == Paketle_CPP");

    std::uint8_t katA = 0, acilA = 0, binaA = 0, donemA = 0, bayrakA = 0;
    std::uint8_t katC = 0, acilC = 0, binaC = 0, donemC = 0, bayrakC = 0;
    kampus::asm_cekirdek::Coz_ASM(pAsm, katA, acilA, binaA, donemA, bayrakA);
    kampus::asm_cekirdek::Coz_CPP(pAsm, katC, acilC, binaC, donemC, bayrakC);

    Kontrol(katA == 3 && acilA == 12 && binaA == 45 && donemA == 6 && bayrakA == 5,
            "Coz_ASM alanlari birebir cozuldu");
    Kontrol(katA == katC && acilA == acilC && binaA == binaC && donemA == donemC && bayrakA == bayrakC,
            "Coz_ASM == Coz_CPP");

    // Sinir durumlari: ust bit kirpma ve tum maksimum degerler
    const std::uint32_t maxAsm = kampus::asm_cekirdek::Paketle_ASM(15, 15, 255, 255, 255);
    const std::uint32_t maxCpp = kampus::asm_cekirdek::Paketle_CPP(15, 15, 255, 255, 255);
    Kontrol(maxAsm == 0xFFFFFFFFu && maxAsm == maxCpp, "Paketle maksimum 0xFFFFFFFF");

    const std::uint32_t maskAsm = kampus::asm_cekirdek::Paketle_ASM(0x13, 0x2C, 45, 6, 0x40);
    const std::uint32_t maskCpp = kampus::asm_cekirdek::Paketle_CPP(0x13, 0x2C, 45, 6, 0x40);
    Kontrol(maskAsm == maskCpp && maskAsm == 0x3C2D0640u, "Paketle 4-bit alan maskeleme");

    std::cout << "[OK] Paketle/Coz testleri gecti.\n";
}

void TestBoole() {
    Kontrol(kampus::asm_cekirdek::Boole16DurumDogrula(), "Boole 16 durum ASM == CPP == Ham");

    std::ostringstream oss;
    kampus::asm_cekirdek::KarnaughHaritasiYazdir(oss);
    const std::string tablo = oss.str();
    Kontrol(tablo.find("Karnaugh Haritasi") != std::string::npos, "Karnaugh ciktisi olusturuldu");

    // Ust bitler (4..7) sonucu degistirmemeli
    Kontrol(kampus::asm_cekirdek::EslesmeUygunMu_ASM(0x03 | kampus::BAYRAK_REFAKAT) == true,
            "Boole ust bayraklardan bagimsiz (A=1, B=1, refakat=1 -> true)");
    Kontrol(kampus::asm_cekirdek::EslesmeUygunMu_ASM(0x0C | kampus::BAYRAK_LAB_YETKI) == false,
            "Boole B=0 iken false");

    std::cout << tablo;
    std::cout << "[OK] Boole 16 durum ve Karnaugh testleri gecti.\n";
}

void TestOncelik() {
    const std::int32_t sAsm = kampus::asm_cekirdek::OncelikPuani_ASM(12, 3, false, 45, 40);
    const std::int32_t sCpp = kampus::asm_cekirdek::OncelikPuani_CPP(12, 3, false, 45, 40);
    Kontrol(sAsm == 118 && sAsm == sCpp, "OncelikPuani(12,3,false,45,40) == 118");

    // Refakat bonusu (+30) ve ters bina farki (|40 - 45|)
    const std::int32_t rAsm = kampus::asm_cekirdek::OncelikPuani_ASM(10, 2, true, 40, 45);
    const std::int32_t rCpp = kampus::asm_cekirdek::OncelikPuani_CPP(10, 2, true, 40, 45);
    Kontrol(rAsm == 127 && rAsm == rCpp, "OncelikPuani refakat bonusu ve ters bina farki == 127");

    // Negatif sonuc 0'a kirpilmali
    const std::int32_t nAsm = kampus::asm_cekirdek::OncelikPuani_ASM(1, 0, false, 0, 200);
    const std::int32_t nCpp = kampus::asm_cekirdek::OncelikPuani_CPP(1, 0, false, 0, 200);
    Kontrol(nAsm == 0 && nCpp == 0, "OncelikPuani negatif -> 0 kirpma");

    // 64-bit ADD/ADC elde bayragi testi (alt 32-bit tasma -> ust 32-bit +1)
    const std::uint64_t a = 0x00000001FFFFFFFFULL;
    const std::uint64_t b = 0x0000000200000005ULL;
    const std::uint64_t sumAsm = kampus::asm_cekirdek::ToplamBonus64_ASM(a, b);
    const std::uint64_t sumCpp = kampus::asm_cekirdek::ToplamBonus64_CPP(a, b);
    Kontrol(sumAsm == sumCpp && sumAsm == 0x0000000400000004ULL,
            "ToplamBonus64_ASM ADD/ADC elde bayragi");

    std::cout << "[OK] Oncelik puani ve 64-bit ADD/ADC testleri gecti.\n";
}

void TestMuxSayac() {
    const std::uint32_t kAsm = kampus::asm_cekirdek::KomutPaketle_ASM(
        static_cast<std::uint8_t>(kampus::UygulamaOpcode::ESLESTIR),
        1234, 567,
        static_cast<std::uint8_t>(kampus::KaynakDurumu::ODUNC_VERILDI));
    const std::uint32_t kCpp = kampus::asm_cekirdek::KomutPaketle_CPP(
        static_cast<std::uint8_t>(kampus::UygulamaOpcode::ESLESTIR),
        1234, 567,
        static_cast<std::uint8_t>(kampus::KaynakDurumu::ODUNC_VERILDI));
    Kontrol(kAsm == kCpp, "KomutPaketle_ASM == KomutPaketle_CPP");

    const kampus::UygulamaKomutAlanlari aAsm = kampus::asm_cekirdek::KomutCoz_ASM(kAsm);
    const kampus::UygulamaKomutAlanlari aCpp = kampus::asm_cekirdek::KomutCoz_CPP(kAsm);
    Kontrol(aAsm.opcode == aCpp.opcode && aAsm.ogrId == 1234 &&
            aAsm.kaynakId == 567 && aAsm.durum == 1,
            "KomutCoz_ASM == KomutCoz_CPP");

    // 2-1 MUX
    Kontrol(kampus::asm_cekirdek::Mux2_ASM(11, 22, 0) == 11, "Mux2_ASM sec=0 -> a");
    Kontrol(kampus::asm_cekirdek::Mux2_ASM(11, 22, 1) == 22, "Mux2_ASM sec=1 -> b");
    Kontrol(kampus::asm_cekirdek::Mux2_ASM(11, 22, 1) == kampus::asm_cekirdek::Mux2_CPP(11, 22, 1),
            "Mux2_ASM == Mux2_CPP");

    // 1-4 DEMUX
    for (std::uint8_t sec = 0; sec < 5; ++sec) {
        std::uint32_t cAsm[4]{};
        std::uint32_t cCpp[4]{};
        kampus::asm_cekirdek::Demux4_ASM(0xABCDu, sec, cAsm);
        kampus::asm_cekirdek::Demux4_CPP(0xABCDu, sec, cCpp);
        for (int i = 0; i < 4; ++i) {
            Kontrol(cAsm[i] == cCpp[i], "Demux4_ASM == Demux4_CPP");
        }
    }

    // Opcode yonlendirme (0..6 gecerli, 7..15 gecersiz)
    for (std::uint8_t op = 0; op < 16; ++op) {
        Kontrol(kampus::asm_cekirdek::OpcodeYonlendir_ASM(op) ==
                kampus::asm_cekirdek::OpcodeYonlendir_CPP(op),
                "OpcodeYonlendir_ASM == OpcodeYonlendir_CPP");
    }

    // Flip-Flop INC/DEC sayaclar ve 0 alti korumasi
    std::uint32_t syc = 0;
    kampus::asm_cekirdek::SayacAzalt_ASM(syc);
    Kontrol(syc == 0, "SayacAzalt_ASM 0'in altina inmez");
    kampus::asm_cekirdek::SayacArtir_ASM(syc);
    kampus::asm_cekirdek::SayacArtir_ASM(syc);
    kampus::asm_cekirdek::SayacAzalt_ASM(syc);
    Kontrol(syc == 1, "SayacArtir/SayacAzalt ASM == 1");

    kampus::asm_cekirdek::IslemSayaclari sAsm{}, sCpp{};
    kampus::asm_cekirdek::SayaclariSifirla(sAsm);
    kampus::asm_cekirdek::SayaclariSifirla(sCpp);
    const std::uint8_t dizi[] = {0, 0, 1, 2, 2, 2, 3, 6};
    for (std::uint8_t op : dizi) {
        kampus::asm_cekirdek::SayacGuncelle_ASM(sAsm, op);
        kampus::asm_cekirdek::SayacGuncelle_CPP(sCpp, op);
    }
    Kontrol(sAsm.toplamTalep == sCpp.toplamTalep &&
            sAsm.aktifOdunc == sCpp.aktifOdunc &&
            sAsm.toplamEslesme == sCpp.toplamEslesme &&
            sAsm.geriAlSayisi == sCpp.geriAlSayisi,
            "SayacGuncelle_ASM == SayacGuncelle_CPP");

    std::cout << "[OK] Komut kelimesi, MUX/DEMUX ve Flip-Flop sayac testleri gecti.\n";
}

void TestOnBellekL1() {
    kampus::asm_cekirdek::L1OnBellek l1;
    std::uint32_t veri = 0;

    // Ilk okuma -> miss
    Kontrol(!l1.Oku(5u, veri), "L1 bos okuma miss");
    Kontrol(l1.HitSayisi() == 0u && l1.MissSayisi() == 1u, "L1 sayac miss=1");

    // Yaz ve tekrar oku -> hit
    l1.Yaz(5u, 0x3C2D0605u);
    Kontrol(l1.Oku(5u, veri) && veri == 0x3C2D0605u, "L1 yazma sonrasi hit");
    Kontrol(l1.HitSayisi() == 1u && l1.MissSayisi() == 1u, "L1 sayac hit=1, miss=1");

    // Catisma (conflict): id=21 -> indeks=21&0x0F=5, etiket=21>>4=1
    Kontrol(kampus::asm_cekirdek::L1OnBellek::IndeksHesapla_ASM(21u) == 5u, "L1 indeks 21 -> 5");
    Kontrol(kampus::asm_cekirdek::L1OnBellek::EtiketHesapla_ASM(21u) == 1u, "L1 etiket 21 -> 1");
    Kontrol(!l1.Oku(21u, veri), "L1 farkli etiket miss");

    // 21 yazilinca 5 satiri degisir
    l1.Yaz(21u, 0xDEADBEEFu);
    Kontrol(!l1.Oku(5u, veri), "L1 conflict eviction sonrasi eski id miss");
    Kontrol(l1.Oku(21u, veri) && veri == 0xDEADBEEFu, "L1 yeni id hit");

    // Gecersiz kilma
    Kontrol(l1.GecersizKil(21u), "L1 invalidate basarili");
    Kontrol(!l1.Oku(21u, veri), "L1 invalidate sonrasi miss");

    std::cout << "[OK] L1 dogrudan eslemeli on bellek testleri gecti. (Hit orani: "
              << std::fixed << std::setprecision(2) << (l1.HitOrani() * 100.0) << "%)\n";
}

} // namespace

int main() {
    std::cout << "=== Faz 1 ASM Cekirdek ve L1 On Bellek Dogrulama ===\n";
    TestPaket();
    TestBoole();
    TestOncelik();
    TestMuxSayac();
    TestOnBellekL1();

    if (g_hataSayisi != 0) {
        std::cerr << "\nTOPLAM HATA: " << g_hataSayisi << '\n';
        return 1;
    }
    std::cout << "\nTUM FAZ 1 ASM CEKIRDEK TESTLERI BASARIYLA GECTI.\n";
    return 0;
}
