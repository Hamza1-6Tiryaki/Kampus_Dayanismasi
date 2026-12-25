#include "boole_asm.h"

namespace kampus::asm_cekirdek {

bool EslesmeUygunMu_ASM(std::uint8_t bayrak) {
    // F(A,B,C,D) = B * (A + C * D')
    // Bit 0: A, Bit 1: B, Bit 2: C, Bit 3: D
    const std::uint32_t uBayrak = static_cast<std::uint32_t>(bayrak);
    std::uint32_t sonuc = 0;

    __asm {
        mov eax, uBayrak

        // Once B kontrol edilir; B == 0 ise sonuc kesinlikle 0.
        test eax, 02h
        jz   uygun_degil

        // A == 1 ise B * (1 + ...) = 1.
        test eax, 01h
        jnz  uygun

        // A == 0 iken C == 1 ve D == 0 olmali.
        test eax, 04h
        jz   uygun_degil
        test eax, 08h
        jnz  uygun_degil

    uygun:
        mov sonuc, 1
        jmp bitir

    uygun_degil:
        mov sonuc, 0

    bitir:
    }

    return sonuc != 0u;
}

bool EslesmeUygunMu_CPP(std::uint8_t bayrak) {
    const bool a = (bayrak & BAYRAK_A) != 0u;
    const bool b = (bayrak & BAYRAK_B) != 0u;
    const bool c = (bayrak & BAYRAK_C) != 0u;
    const bool d = (bayrak & BAYRAK_D) != 0u;
    return b && (a || (c && !d));
}

bool EslesmeUygunMu_Ham(std::uint8_t bayrak) {
    const bool a = (bayrak & BAYRAK_A) != 0u;
    const bool b = (bayrak & BAYRAK_B) != 0u;
    const bool c = (bayrak & BAYRAK_C) != 0u;
    const bool d = (bayrak & BAYRAK_D) != 0u;
    return (a && b && d) || (a && b && !d) || (c && b && !d);
}

bool Boole16DurumDogrula() {
    for (std::uint32_t durum = 0u; durum < 16u; ++durum) {
        const auto bayrak = static_cast<std::uint8_t>(durum);
        const bool rAsm = EslesmeUygunMu_ASM(bayrak);
        const bool rCpp = EslesmeUygunMu_CPP(bayrak);
        const bool rHam = EslesmeUygunMu_Ham(bayrak);
        if (rAsm != rCpp || rCpp != rHam) {
            return false;
        }
    }
    return true;
}

void KarnaughHaritasiYazdir(std::ostream& os) {
    os << "=== Akran Eslestirme Boole Dogruluk Tablosu (F = B*(A + C*D')) ===\n";
    os << "A B C D | Ham CPP ASM\n";
    os << "--------+------------\n";
    for (std::uint32_t durum = 0u; durum < 16u; ++durum) {
        const auto bayrak = static_cast<std::uint8_t>(durum);
        const int a = (durum & 0x1u) ? 1 : 0;
        const int b = (durum & 0x2u) ? 1 : 0;
        const int c = (durum & 0x4u) ? 1 : 0;
        const int d = (durum & 0x8u) ? 1 : 0;
        os << a << ' ' << b << ' ' << c << ' ' << d << " |  "
           << (EslesmeUygunMu_Ham(bayrak) ? 1 : 0) << "   "
           << (EslesmeUygunMu_CPP(bayrak) ? 1 : 0) << "   "
           << (EslesmeUygunMu_ASM(bayrak) ? 1 : 0) << '\n';
    }

    // Gray kod sirasi: 00, 01, 11, 10
    constexpr int gray[4] = {0, 1, 3, 2};
    os << "\n=== Karnaugh Haritasi (Satir: AB, Sutun: CD) ===\n";
    os << "AB\\CD | 00 01 11 10\n";
    os << "------+------------\n";
    for (int r = 0; r < 4; ++r) {
        const int ab = gray[r];
        const int a = (ab >> 1) & 1;
        const int b = ab & 1;
        os << "  " << a << b << "  | ";
        for (int col = 0; col < 4; ++col) {
            const int cd = gray[col];
            const int c = (cd >> 1) & 1;
            const int d = cd & 1;
            const auto bayrak = static_cast<std::uint8_t>(
                (a ? BAYRAK_A : 0) |
                (b ? BAYRAK_B : 0) |
                (c ? BAYRAK_C : 0) |
                (d ? BAYRAK_D : 0));
            os << ' ' << (EslesmeUygunMu_ASM(bayrak) ? 1 : 0) << ' ';
        }
        os << '\n';
    }
}

} // namespace kampus::asm_cekirdek
