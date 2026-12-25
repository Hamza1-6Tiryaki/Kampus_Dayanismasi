#ifndef KAMPUS_ASM_PAKET_ASM_H
#define KAMPUS_ASM_PAKET_ASM_H

#include <cstdint>
#include "../ortak/turler.h"

namespace kampus::asm_cekirdek {

// (kategori, aciliyet, bina, donem, bayrak) -> 32-bit paket
// Ornek: (3, 12, 45, 6, 5) -> 0x3C2D0605
std::uint32_t Paketle_ASM(
    std::uint8_t kategori,
    std::uint8_t aciliyet,
    std::uint8_t bina,
    std::uint8_t donem,
    std::uint8_t bayrak);

std::uint32_t Paketle_CPP(
    std::uint8_t kategori,
    std::uint8_t aciliyet,
    std::uint8_t bina,
    std::uint8_t donem,
    std::uint8_t bayrak);

// 32-bit paket -> alanlara cozumleme
void Coz_ASM(
    std::uint32_t paket,
    std::uint8_t& kategori,
    std::uint8_t& aciliyet,
    std::uint8_t& bina,
    std::uint8_t& donem,
    std::uint8_t& bayrak);

void Coz_CPP(
    std::uint32_t paket,
    std::uint8_t& kategori,
    std::uint8_t& aciliyet,
    std::uint8_t& bina,
    std::uint8_t& donem,
    std::uint8_t& bayrak);

// PaketVerisi yapisina yardimci sarmalayicilar
inline std::uint32_t Paketle_ASM(const PaketVerisi& v) {
    return Paketle_ASM(v.kategori, v.aciliyet, v.bina, v.donem, v.bayrak);
}

inline PaketVerisi Coz_ASM(std::uint32_t paket) {
    PaketVerisi v{};
    Coz_ASM(paket, v.kategori, v.aciliyet, v.bina, v.donem, v.bayrak);
    return v;
}

inline PaketVerisi Coz_CPP(std::uint32_t paket) {
    PaketVerisi v{};
    Coz_CPP(paket, v.kategori, v.aciliyet, v.bina, v.donem, v.bayrak);
    return v;
}

} // namespace kampus::asm_cekirdek

#endif // KAMPUS_ASM_PAKET_ASM_H
