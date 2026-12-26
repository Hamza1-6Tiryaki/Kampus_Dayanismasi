// test/test_paket.cpp
#include <cstdio>
#include <cassert>
#include "../src/paket.h"

void PaketTestleriniCalistir() {
    // 1. Sprint 0 Elle Ornek 1: kat=3, acil=12, bina=45, donem=6, bayrak=5 -> 0x3C2D0605
    unsigned p1 = KodlaCpp(3, 12, 45, 6, 5);
    assert(p1 == 0x3C2D0605u);

    // 2. Sprint 0 Elle Ornek 2: kat=1, acil=15, bina=200, donem=255, bayrak=0xFF -> 0x1FC8FFFF
    unsigned p2 = KodlaCpp(1, 15, 200, 255, 0xFF);
    assert(p2 == 0x1FC8FFFFu);

    // 3. Tasma (Overflow) Testi: kategori 4 bit (0-15) alir. 20 verilirse (20 & 0x0F = 4) olmali
    // ve yandaki aciliyet/bina alanlarina tasmamali.
    unsigned pTasma = KodlaCpp(20, 10, 100, 5, 3);
    assert(Kategori(pTasma) == 4u);
    assert(Aciliyet(pTasma) == 10u);

    // 4. Gidis-Donus (Round-Trip) Testi: Kodla -> Coz, orijinal degerler geri donmeli
    unsigned p3 = KodlaCpp(7, 9, 142, 12, BAYRAK_A_BOLGE | BAYRAK_B_YETKIN | BAYRAK_REFAKAT);
    assert(Kategori(p3) == 7u); 
    assert(Aciliyet(p3) == 9u);
    assert(Bina(p3) == 142u);
    assert(Donem(p3) == 12u);
    assert(Bayrak(p3) == (BAYRAK_A_BOLGE | BAYRAK_B_YETKIN | BAYRAK_REFAKAT));

    printf("[BASARILI] Gorev 1.1: Tum C++ paket kodlayici ve cozucu testleri gecti!\n");
}

void AsmKarsilastirmaTesti() {
    unsigned toplamTest = 0;

    for (unsigned kat = 0; kat <= 15; ++kat) {
        for (unsigned acil = 0; acil <= 15; ++acil) {
            for (unsigned bina = 0; bina <= 255; bina += 17) {
                // Farkli donem ve bayrak kombinasyonlari uret (0..255 araliginda)
                unsigned donem = (kat * 17 + acil * 13 + bina) & 0xFFu;
                unsigned bayrak = ((kat << 4) ^ (acil * 15) ^ bina) & 0xFFu;

                unsigned pCpp = KodlaCpp(kat, acil, bina, donem, bayrak);
                unsigned pAsm = KampusVeriKodla_ASM(kat, acil, bina, donem, bayrak);

                if (pCpp != pAsm) {
                    printf("FARK! kat=%u acil=%u bina=%u donem=%u bayrak=%u -> Cpp=0x%08X, ASM=0x%08X\n",
                        kat, acil, bina, donem, bayrak, pCpp, pAsm);
                    assert(pCpp == pAsm);
                }

                // ASM cozucu fonksiyonlarla gidis-donus (round-trip) dogrulamasi
                assert(Kategori_ASM(pAsm) == kat);
                assert(Aciliyet_ASM(pAsm) == acil);
                assert(Bina_ASM(pAsm) == bina);
                assert(Donem_ASM(pAsm) == donem);
                assert(Bayrak_ASM(pAsm) == bayrak);

                ++toplamTest;
            }
        }
    }

    // Ek tasma (overflow) kontrolu: C++ ve ASM ayni maskelemeyi yapmali
    unsigned pTasmaCpp = KodlaCpp(20, 31, 300, 511, 0x1FF);
    unsigned pTasmaAsm = KampusVeriKodla_ASM(20, 31, 300, 511, 0x1FF);
    if (pTasmaCpp != pTasmaAsm) {
        printf("FARK (Tasma Testi)! Cpp=0x%08X, ASM=0x%08X\n", pTasmaCpp, pTasmaAsm);
        assert(pTasmaCpp == pTasmaAsm);
    }
    assert(Kategori_ASM(pTasmaAsm) == 4u);
    assert(Aciliyet_ASM(pTasmaAsm) == 15u);
    assert(Bina_ASM(pTasmaAsm) == (300u & 0xFFu));
    assert(Donem_ASM(pTasmaAsm) == 255u);
    assert(Bayrak_ASM(pTasmaAsm) == 0xFFu);

    printf("[BASARILI] Gorev 1.2: %u kombinasyon icin C++ ve x86 ASM kodlayici/cozucu birebir eslesti!\n", toplamTest);
}

void PuanTestleriniCalistir() {
    // Test 1: aciliyet=12, bekleme=3, refakat=yok, binaTalep=45, binaDestekci=40 -> 12*10 + 3 + 0 - |45-40| = 118
    unsigned talep1 = KodlaCpp(2, 12, 45, 4, BAYRAK_A_BOLGE | BAYRAK_B_YETKIN);
    unsigned destekci1 = KodlaCpp(2, 0, 40, 6, BAYRAK_A_BOLGE | BAYRAK_B_YETKIN);
    int p1Cpp = OncelikPuaniCpp(talep1, destekci1, 3);
    int p1Asm = OncelikPuani_ASM(talep1, destekci1, 3);
    assert(p1Cpp == 118);
    assert(p1Cpp == p1Asm);

    // Test 2: Binalar ters sirada (40 ve 45) -> 40 - 45 = -5, NEG ile +5 -> sonuc yine 118 olmali
    unsigned talep2 = KodlaCpp(2, 12, 40, 4, BAYRAK_A_BOLGE | BAYRAK_B_YETKIN);
    unsigned destekci2 = KodlaCpp(2, 0, 45, 6, BAYRAK_A_BOLGE | BAYRAK_B_YETKIN);
    int p2Cpp = OncelikPuaniCpp(talep2, destekci2, 3);
    int p2Asm = OncelikPuani_ASM(talep2, destekci2, 3);
    assert(p2Cpp == 118);
    assert(p2Cpp == p2Asm);

    // Test 3: Cok uzak binalar (aciliyet=1, bekleme=0, refakat=yok, binaTalep=250, binaDestekci=10) -> 10 - 240 = -230 -> 0'a kirpilmali
    unsigned talep3 = KodlaCpp(1, 1, 250, 2, 0);
    unsigned destekci3 = KodlaCpp(1, 0, 10, 4, 0);
    int p3Cpp = OncelikPuaniCpp(talep3, destekci3, 0);
    int p3Asm = OncelikPuani_ASM(talep3, destekci3, 0);
    assert(p3Cpp == 0);
    assert(p3Cpp == p3Asm);

    // Ek Kontrol: Engelsiz refakat (BAYRAK_REFAKAT) aktifken +30 bonus (118 + 30 = 148)
    unsigned talepRefakat = KodlaCpp(2, 12, 45, 4, BAYRAK_REFAKAT);
    assert(OncelikPuaniCpp(talepRefakat, destekci1, 3) == 148);
    assert(OncelikPuaniCpp(talepRefakat, destekci1, 3) == OncelikPuani_ASM(talepRefakat, destekci1, 3));

    // Bonus Test: 64-bit ADD + ADC elde (Carry Flag) aktarimi testi (0x1FFFFFFFF + 1 = 0x200000000)
    assert(Topla64_ASM(0xFFFFFFFFu, 1u, 1u, 0u) == 0x200000000ULL);

    printf("[BASARILI] Oncelik puani (C++ == ASM) ve 64-bit ADD/ADC testleri gecti!\n");
}

